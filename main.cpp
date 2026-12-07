#include <Arduino.h>

/*
 * Project: Smart Occupancy-Based Lighting System
 * Board: Arduino Uno
 * 
 * Description: 
 * This system uses two HC-SR04 ultrasonic sensors to track the direction 
 * of people entering and leaving a room. It maintains an occupancy count 
 * and controls a relay (or LEDs) based on that count. It includes a single 
 * button for manual override and resetting the count.
 * 
 * Pinout:
 * - Outside Sensor: TRIG = 2, ECHO = 3
 * - Inside Sensor:  TRIG = 7, ECHO = 8
 * - Relay Module:   IN   = 5
 * - External LED:   Anode= 10
 * - Built-in LED:   Pin 13
 * - Push Button:    Pin 9 (to GND, uses internal pull-up)
 */

// ---- PIN SETUP ----
#define TRIG_OUTSIDE 2
#define ECHO_OUTSIDE 3
#define TRIG_INSIDE  7  
#define ECHO_INSIDE  8  
#define RELAY_PIN    5  
#define LED_PIN      10 
#define LED_BUILTIN  13 
#define BTN_PIN      9  

// ---- OUTPUT CONFIGURATION ----
// Relay is Active-LOW (LOW turns it ON)
#define RELAY_ON   LOW
#define RELAY_OFF  HIGH

// LEDs are Active-HIGH (HIGH turns them ON)
#define LED_ON     HIGH
#define LED_OFF    LOW

// Set to true: Light turns ON when room is EMPTY (as requested)
// Set to false: Light turns ON when people are INSIDE
#define LIGHT_ON_WHEN_EMPTY true 

// ---- SENSITIVITY & TIMING ----
#define DETECT_CM 150                     // Max distance to detect a person (cm)
const unsigned long SECOND_SENSOR_TIMEOUT = 3000; // Time to wait for second sensor (ms)
const unsigned long COOLDOWN_TIME         = 2000; // Delay before next count (ms)
const unsigned long SENSOR_GAP            = 40;   // Delay between reading sensors (ms)
const unsigned long LOOP_INTERVAL         = 50;   // Main loop speed (ms)

int count = 0;
int lightMode = 0; // 0 = Auto, 1 = Force ON, 2 = Force OFF

// Button state variables
bool lastBtnState = HIGH;
unsigned long btnPressTime = 0;
bool isPressing = false;

enum State { IDLE, WAIT_INSIDE, WAIT_OUTSIDE, COOLDOWN };
State state = IDLE;
unsigned long stateStart = 0;

bool outsidePrev = false;
bool insidePrev  = false;
unsigned long lastSensorRead = 0;

long readDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);  
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); 
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long d = pulseIn(echoPin, HIGH, 30000); 
  if (d == 0) return 400;                 
  long cm = d * 0.034 / 2;
  if (cm > 400) cm = 400;                 
  return cm;
}

void setup() {
  Serial.begin(9600); 

  pinMode(TRIG_OUTSIDE, OUTPUT);
  pinMode(ECHO_OUTSIDE, INPUT);
  pinMode(TRIG_INSIDE,  OUTPUT);
  pinMode(ECHO_INSIDE,  INPUT);
  
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  
  // Start with relay off to be safe
  digitalWrite(RELAY_PIN, RELAY_OFF); 
  digitalWrite(LED_PIN, LED_OFF); 
  digitalWrite(LED_BUILTIN, LED_OFF);
  
  Serial.println("System Started! Waiting for sequence...");
}

void loop() {
  unsigned long now = millis();

  // ---- 1. SINGLE BUTTON LOGIC (Short Press = Mode, Long Press = Reset) ----
  bool btnState = digitalRead(BTN_PIN);

  if (btnState == LOW && lastBtnState == HIGH) {
    btnPressTime = now;
    isPressing = true;
  }
  
  if (btnState == LOW && isPressing && (now - btnPressTime > 1000)) {
    count = 0;
    Serial.println(">>> LONG PRESS: Count Reset to 0");
    isPressing = false; 
  }

  if (btnState == HIGH && lastBtnState == LOW) {
    if (isPressing && (now - btnPressTime < 1000)) {
      lightMode++;
      if (lightMode > 2) lightMode = 0;
      
      if (lightMode == 0) Serial.println(">>> MODE: AUTO");
      else if (lightMode == 1) Serial.println(">>> MODE: FORCE ON");
      else if (lightMode == 2) Serial.println(">>> MODE: FORCE OFF");
    }
    isPressing = false;
  }
  lastBtnState = btnState;

  // ---- 2. READ SENSORS & SEQUENCE LOGIC ----
  if (now - lastSensorRead >= LOOP_INTERVAL) {
    lastSensorRead = now;

    long d1 = readDistance(TRIG_OUTSIDE, ECHO_OUTSIDE);
    delay(SENSOR_GAP);
    long d2 = readDistance(TRIG_INSIDE, ECHO_INSIDE);

    bool outsideDetected = (d1 < DETECT_CM);
    bool insideDetected  = (d2 < DETECT_CM);

    bool outsideJust = outsideDetected && !outsidePrev;
    bool insideJust  = insideDetected  && !insidePrev;
    
    outsidePrev = outsideDetected;
    insidePrev  = insideDetected;

    // The Wait Mechanism
    if (state == IDLE) {
      if (outsideJust && !insideJust) { 
        state = WAIT_INSIDE;  
        stateStart = now; 
        Serial.println("Outside triggered. Waiting for Inside...");
      }
      else if (insideJust && !outsideJust) { 
        state = WAIT_OUTSIDE; 
        stateStart = now; 
        Serial.println("Inside triggered. Waiting for Outside...");
      }
    }
    else if (state == WAIT_INSIDE) {
      if (insideJust) {
        count++;
        Serial.println(">>> PERSON ENTERED");
        state = COOLDOWN; 
        stateStart = now;
      } else if (now - stateStart > SECOND_SENSOR_TIMEOUT) {
        Serial.println("Timeout: Inside never triggered. Ignored.");
        state = IDLE; 
      }
    }
    else if (state == WAIT_OUTSIDE) {
      if (outsideJust) {
        if (count > 0) count--; 
        Serial.println("<<< PERSON LEFT");
        state = COOLDOWN; 
        stateStart = now;
      } else if (now - stateStart > SECOND_SENSOR_TIMEOUT) {
        Serial.println("Timeout: Outside never triggered. Ignored.");
        state = IDLE;
      }
    }
    else if (state == COOLDOWN) {
      if (now - stateStart > COOLDOWN_TIME) state = IDLE;
    }

    // Print status to Serial Monitor
    Serial.print("Out: "); Serial.print(d1);
    Serial.print(" | In: "); Serial.print(d2);
    Serial.print(" | Count: "); Serial.print(count);
    
    if (lightMode == 0) Serial.println(" | AUTO");
    else if (lightMode == 1) Serial.println(" | FORCED ON");
    else Serial.println(" | FORCED OFF");
  }

  // ---- 3. CONTROL OUTPUTS (Relay & LEDs) ----
  bool turnLightOn = false;

  if (lightMode == 1) {
    turnLightOn = true; 
  } 
  else if (lightMode == 2) {
    turnLightOn = false; 
  }
  else {
    if (LIGHT_ON_WHEN_EMPTY) {
      if (count == 0) turnLightOn = true; 
      else            turnLightOn = false;
    } else {
      if (count > 0) turnLightOn = true;  
      else           turnLightOn = false;
    }
  }

  // Apply the state to the Relay and both LEDs
  if (turnLightOn) {
    digitalWrite(RELAY_PIN, RELAY_ON);
    digitalWrite(LED_PIN, LED_ON);
    digitalWrite(LED_BUILTIN, LED_ON);
  } else {
    digitalWrite(RELAY_PIN, RELAY_OFF);
    digitalWrite(LED_PIN, LED_OFF);
    digitalWrite(LED_BUILTIN, LED_OFF);
  }
}
