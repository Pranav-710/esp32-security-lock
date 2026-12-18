# ESP32 Security Lock

A small embedded project for a password-controlled lock using an ESP32, 4x4 keypad, 20x4 LCD, servo motor and buzzer. Optional Blynk integration sends an alert after five incorrect password attempts.

## How it works

- On startup, enter a four-character password using the keypad. The servo moves to 90° to lock.
- Enter the correct password to move the servo back to 0° and unlock.
- While unlocked, press **#** to lock again or **A** to set a new password.
- Wrong entries trigger a short beep and display the number of attempts remaining.
- After five wrong attempts, the system enters a lockout state, sounds the buzzer and sends a `security_alert` event if connected to Blynk.

## Hardware

| Component | ESP32 GPIO connections |
|---|---|
| 4x4 keypad rows R1–R4 | 16, 17, 5, 18 |
| 4x4 keypad columns C1–C4 | 33, 32, 0, 12 |
| LCD RS, E, D4, D5, D6, D7 | 23, 22, 21, 19, 4, 2 |
| Servo signal | 15 |
| Buzzer signal | 13 |

Connect all grounds together. Use the correct voltage and a suitable separate servo supply; ESP32 GPIOs are 3.3 V logic. Some of the original pin assignments are boot-strapping pins on a classic ESP32, so check them if the board fails to boot.

## Run the project

1. Open `ESP32SecurityLock/ESP32SecurityLock.ino` in Arduino IDE and select your ESP32 board.
2. Install **Keypad**, **LiquidCrystal** (usually included with Arduino IDE), and **ESP32Servo**.
3. Wire the hardware as shown above, upload and open the keypad interface.

The lock works locally without Wi-Fi. To enable alerts, install the **Blynk** library, copy `ESP32SecurityLock/secrets.example.h` to `ESP32SecurityLock/secrets.h`, enter your own Blynk template/device token and Wi-Fi details, and create an event named `security_alert` in Blynk. That local secrets file is ignored by Git.

This is a learning prototype, not a production access-control system. The password and lockout are stored in RAM and resetting the ESP32 clears them. No physical lock position feedback is implemented.

## What I learned

Keypad scanning, LCD interfacing, PWM servo control, password comparison, attempt counting, and IoT event notifications.
