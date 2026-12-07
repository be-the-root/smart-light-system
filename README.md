# Smart Occupancy-Based Lighting System

## 📌 Project Overview
This project is an automated lighting solution built on the **Arduino Uno**. It uses dual HC-SR04 ultrasonic sensors to detect the directional movement of people (entering or leaving a room). 

Unlike traditional motion sensors (PIR) that turn off lights when a person sits still, this system maintains a live **occupancy count**. The lights remain in the desired state as long as the count reflects the actual number of people in the room.

## ✨ Features
*   **Directional Tracking:** Uses two sensors to determine if a person is entering or leaving based on the sequence of triggers.
*   **State-Machine Logic:** A custom "Wait Mechanism" with a 3-second timeout prevents false counts if someone just stands in the doorway or reaches through.
*   **Cooldown Timer:** A 2-second cooldown prevents the same person from being counted twice.
*   **Single-Button Control:** A single push-button handles both manual overrides and resetting the count.
*   **Visual Feedback:** The relay state is mirrored on both an external LED and the Arduino's built-in LED for easy debugging.

## 🛠️ Hardware Requirements
*   Arduino Uno (or compatible board)
*   2x HC-SR04 Ultrasonic Sensors
*   1x 5V Relay Module
*   1x Push Button
*   2x LEDs (1 external, 1 built-in on the Arduino)
*   Jumper wires and breadboard

## 🔌 Wiring & Pinout
| Component | Pin | Arduino Uno Pin |
| :--- | :--- | :--- |
| **Outside Sensor** | TRIG | Digital 2 |
| | ECHO | Digital 3 |
| **Inside Sensor** | TRIG | Digital 7 |
| | ECHO | Digital 8 |
| **Relay Module** | IN | Digital 5 |
| **External LED** | Anode (+) | Digital 10 |
| **Built-in LED** | - | Digital 13 |
| **Push Button** | Leg 1 | Digital 9 |
| | Leg 2 | GND |

*(Note: The push-button uses the Arduino's internal pull-up resistor, so no external resistor is needed. One leg goes to Pin 9, the other to GND).*

## ⚙️ How It Works (The Logic)

### 1. Entering the Room
When a person walks in from the hallway:
1. The **Outside** sensor triggers first.
2. The system enters a `WAIT_INSIDE` state and starts a 3-second timer.
3. If the **Inside** sensor triggers within 3 seconds, the count increases by `+1` (Person Entered).

### 2. Leaving the Room
When a person walks out of the room:
1. The **Inside** sensor triggers first.
2. The system enters a `WAIT_OUTSIDE` state and starts a 3-second timer.
3. If the **Outside** sensor triggers within 3 seconds, the count decreases by `-1` (Person Left).

### 3. Timeout & Cooldown
*   If the second sensor is *not* triggered within 3 seconds, the event is ignored (prevents false counts from people standing in the doorway).
*   After a successful count, the system waits for 2 seconds before accepting new inputs to prevent double-counting.

## 🔘 Button Controls
Because there is only one button, it uses short and long presses:
*   **Short Press (Tap):** Cycles through three modes:
    *   **AUTO:** Normal sensor counting.
    *   **FORCE ON:** Manually turns the light ON, ignoring sensors.
    *   **FORCE OFF:** Manually turns the light OFF, ignoring sensors.
*   **Long Press (Hold for 1 second):** Resets the occupancy count to `0`.

## 🚦 Current Configuration
*   **Flipped Logic:** The code is currently set to `LIGHT_ON_WHEN_EMPTY = true`. This means the light turns **ON** when the count is 0, and turns **OFF** when people are inside. 
*   To revert to standard logic (Light ON when people are inside), change `#define LIGHT_ON_WHEN_EMPTY true` to `false` in `main.cpp`.

## 🚀 Future Scope
*   Migrating from Arduino Uno to **ESP32** to host a local Wi-Fi web server.
*   Adding a web dashboard to view live occupancy counts and control the lights remotely.
*   Data logging to track room usage over time.

