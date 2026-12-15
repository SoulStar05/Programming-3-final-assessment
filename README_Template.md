# Programming 3 (`243-CD3-HR`) — Smart Authentication System

> \*\*Instructions for Students:\*\* Rename this file to `README.md` in the root of your GitHub repository and replace all `\[bracketed placeholders]` with your own project details. Keep it clean, accurate, and easy to read!

\---

## 1\. Student Information

|Field|Details|
|-|-|
|**Student Name**|`Amir Clarke`|
|**Course \& Semester**|Programming 3 (`243-CD3-HR`) — Fall 2026|
|**Board \& Framework**|ESP32-S3-DevKitC-1 (ESP-IDF in VS Code, C / FreeRTOS)|

\---

## 2\. Project Overview

*(Write 3–4 concise sentences describing what your system does: 4-digit keypad authentication, RGB LED indicators, shared I²C bus on GPIO 38/37 with MPU-6050 and 5 V LCD1602 using a 2N7000 MOSFET level shifter, and multi-file HAL firmware.)*

`A 4-digit keypad authentication system on an ESP32-S3-DevKitC-1 using ESP-IDF. An RGB LED shows the state: blue for ready, green for access granted and red for access denied. The 3.3 V MPU-6050 and the 5 V LCD1602 share one I²C bus on GPIO 38 (SDA) and GPIO 37 (SCL) through a 2N7000 MOSFET level shifter, and after a correct PIN the LCD and serial monitor show live accelerometer, gyroscope and temperature readings. The firmware is a multi-file HAL: main.c holds the logic, i2c\_devices the bus, LCD and MPU-6050 drivers, and io\_hal the keypad and RGB LED code.

`

\---

## 3\. Hardware Components \& GPIO Pinout

Fill in the exact GPIO pins you used on your ESP32-S3-DevKitC-1:

|Component|Pin / Signal|ESP32-S3 GPIO|Power / Notes|
|-|-|-|-|
|**Shared I²C Bus**|SDA (3.3 V side)|`GPIO 38`|Shared by MPU-6050 (`0x68`) \& 2N7000 Level Shifter (`SDA\_3V3`)|
|**Shared I²C Bus**|SCL (3.3 V side)|`GPIO 37`|Shared by MPU-6050 (`0x68`) \& 2N7000 Level Shifter (`SCL\_3V3`)|
|**MPU-6050 (I²C)**|VCC / GND|—|`3.3 V` / `GND` (Address: `0x68`, AD0 → GND)|
|**LCD1602 (I²C)**|VCC / GND / SDA\_5V / SCL\_5V|via 2N7000|`5 V` / `GND` (Address: `\[0x27 or 0x3F]`)|
|**2N7000 Level Shifter**|2× 2N7000 + 4× 10 kΩ|`GPIO 38 / 37`|Gate → `3.3 V`, Source → `3.3 V` side, Drain → `5 V` side|
|**RGB LED**|Red|`GPIO \[16]`|220Ω resistor Common Cathode|
|**RGB LED**|Green|`GPIO \[17]`|220Ω resistor Common Cathode|
|**RGB LED**|Blue|`GPIO \[10]`|220Ω resistor Common Cathode|
|**4×4 Keypad**|Row 1 – Row 4|`GPIO \[5, 6, 7, 15]`|`N/A`|
|**4×4 Keypad**|Col 1 – Col 4|`GPIO \[11, 12, 13, 14]`|`N/A`|

\---

## 4\. Firmware Architecture (Multi-File HAL)

Briefly list the `.h` and `.c` files inside your `main/` folder and what each module handles:

* `main/main.c` — `System startup, main loop, PIN verification and state coordination`
* `main/io\_hal.h / .c` — `4x4 keypad GPIO initialization and key scanning and RGB LED color helper functions (Red, Green, Blue, Off)`
* `main/i2c\_devices.h / .c` — `Shared I2C init on GPIO 38/37, MPU-6050 reads, LCD1602 display helpers`
* `main/CMakeLists.txt` — Registers all `.c` source files for ESP-IDF compilation.

\---

## 5\. Circuit Photo

> Upload a clear, well-lit photo of your wired breadboard (showing the ESP32-S3, 2N7000 level shifter, LCD1602, MPU-6050, RGB LED, and Keypad) into an `images/` folder in your repo and update the filename below.

!(Images/Circuit.jpg)

\---

## 6\. Working Project Demo Video

> Record a short \*\*30–60 second\*\* working video showing:
> 1. Power-up prompt on the bright 5 V LCD (RGB Blue = Ready)
> 2. Incorrect PIN (Red LED + LCD `"Access Denied!"`)
> 3. Correct PIN (Green LED + LCD `"Access Granted!"` + MPU-6050 Accel, Gyro, and Temp readings on LCD \& Serial Monitor)
> 4. Clean reset back to `"Enter Key Code:"`
>
> \*\*How to add your video:\*\* Either drag-and-drop a short `.mp4` (≤ 10 MB) straight into the GitHub `README.md` editor, OR upload it to your \*\*Cégep OneDrive\*\* (set sharing to \*"People in Cégep Heritage College with the link can view"\*) / \*\*Unlisted YouTube\*\* and paste the link below:

* **Demo Video Link:** `https://youtu.be/8wDQsAmz-yE`

\---

## 7\. How to Build \& Flash

1. Open this project folder in **VS Code** with the **ESP-IDF Extension**.
2. Set target to **`esp32s3`**.
3. Run **Build**, **Flash**, and **Monitor** (`idf.py build flash monitor`).

\---

## 8\. Quick Test Summary \& Reflection

* **Tests Passed:** `7/8 test cases passed (Test cases 02,03 were partially passed)`
* **Biggest Challenge Solved:** `I thought the pinout of the keypad was opposite of what it was which gave early complications at first but through google I figured it out`
* **Key Takeaway:** `Separating code into .h .c main.c makes the code look a lot cleaner and much more organized making it easier to troubleshoot`

