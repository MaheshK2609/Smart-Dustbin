# Smart Dustbin using ESP8266

Level 1 | Embedded Systems & IoT

A NodeMCU ESP8266 reads the distance to waste inside a bin using an HC-SR04 sensor. It calculates the fill percentage, turns on its built-in LED when the bin is at least 85% full, and serves a local dashboard. A DHT11 also measures temperature and humidity.

The firmware is a reconstruction of my earlier IoT-based smart dustbin project. This version uses Arduino C++ and a standalone Wi-Fi access point rather than requiring an internet connection.

## Hardware

- NodeMCU ESP8266 (ESP-12E/ESP-12F development board)
- HC-SR04 ultrasonic distance sensor
- DHT11 sensor (bare four-pin version)
- 2.2 kΩ and 3.3 kΩ resistors for Echo voltage division
- 10 kΩ resistor for DHT11 data pull-up
- Regulated 5 V supply for HC-SR04, USB cable, breadboard and jumper wires

## Wiring diagram

<img width="1200" height="800" alt="wiring-diagram" src="https://github.com/user-attachments/assets/1661b4a4-c97d-4d39-9f80-27de11a609a2" />


| Component | Pin | Connection |
| --- | --- | --- |
| HC-SR04 | VCC | Regulated 5 V |
| HC-SR04 | TRIG | D5 (GPIO14) |
| HC-SR04 | ECHO | 2.2 kΩ resistor to D6 (GPIO12); 3.3 kΩ from D6 to GND |
| HC-SR04 | GND | Common GND |
| DHT11 | VCC | NodeMCU 3V3 |
| DHT11 | DATA | D2 (GPIO4), 10 kΩ pull-up to 3V3 |
| DHT11 | NC | Leave disconnected |
| DHT11 | GND | Common GND |
| NodeMCU | Built-in LED | LED_BUILTIN; no external wiring |

Power the NodeMCU over USB. Use a regulated 5 V supply for the HC-SR04 and connect the supply ground and NodeMCU GND together. Do not connect 5 V directly to a GPIO or the 3V3 pin. The Echo divider reduces a nominal 5 V pulse to approximately 3.0 V. If using a DHT11 module instead of a bare sensor, check its pin labels and whether a pull-up is already fitted. The diagram shows electrical connections, not physical pin positions on the development board.

## How to run

1. Install Arduino IDE.
2. In Preferences, add the ESP8266 boards package URL to Additional Boards Manager URLs:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
3. Open Boards Manager, install **esp8266 by ESP8266 Community**, and select **NodeMCU 1.0 (ESP-12E Module)**.
4. In Library Manager install **DHT sensor library by Adafruit** and **Adafruit Unified Sensor**. The ESP8266WiFi and ESP8266WebServer libraries are included with the board package.
5. Wire the circuit as shown. Open `Smart_Dustbin/Smart_Dustbin.ino`.
6. Mount the ultrasonic sensor facing the waste. Measure the actual empty-bin distance and adjust `EMPTY_DISTANCE_CM` if necessary. Set `FULL_DISTANCE_CM` to the chosen minimum measurable distance (at least 2 cm and less than the empty distance).
7. Connect the NodeMCU by USB, choose its serial port, and verify/upload the sketch.
8. Open Serial Monitor at 115200 baud. Read the dashboard IP address.
9. On a phone or laptop, join Wi-Fi **SmartDustbin** using password **dustbin123**. Stay connected even if the device reports no internet.
10. Open **http://192.168.4.1** (or the IP printed in Serial Monitor). The browser displays the latest readings.

The access point uses public demonstration credentials. Do not replace them with private home Wi-Fi credentials in a public repository.

## Working principle

Every 2.5 seconds, the firmware sends a 10 µs trigger pulse to the HC-SR04 and measures the returned Echo pulse. The DHT11 is read at the same interval. The browser requests cached readings through the `/data` JSON endpoint; requests do not cause additional sensor measurements.

- Distance (cm) = Echo duration (µs) × 0.0343 / 2
- Fill (%) = (empty distance − measured distance) / (empty distance − full distance) × 100

Fill is limited to 0–100%. The default calibration uses 16 cm for empty and 2 cm for full. The LED and dashboard warning activate at 85% fill or higher. A 30 ms timeout prevents the ultrasonic measurement from waiting indefinitely. If the distance is invalid, the dashboard displays an unavailable reading instead of a false fill percentage. The DHT11 readings are independent of the full-bin alert.

## Manual verification

These are expected results with the default calibration, not recorded hardware measurements:

| Target distance | Expected fill | LED | Dashboard |
| --- | --- | --- | --- |
| 16 cm | 0% | Off | Bin has space |
| 9 cm | 50% | Off | Bin has space |
| 4 cm | 85.7% | On | FULL |
| 2 cm | 100% | On | FULL |
| No valid Echo pulse | Unavailable | Off | Distance reading unavailable |

Use a flat target at these distances. Check the dashboard and LED after each new measurement; browser polling can add up to 2.5 seconds of display delay. Use Serial Monitor to confirm readings update approximately every 2.5 seconds. Repeat with the sensor disconnected (power off before rewiring) to verify the error state.

This reconstructed firmware still needs a real ESP8266 compile/upload and hardware test. No new hardware test results are claimed here.

## Assignment requirements

- Periodic sensor reading: HC-SR04 and DHT11 every 2.5 seconds.
- Responsive output: built-in LED and browser-based fill alert.
- Wiring diagram: included above.
- Source code: included as an Arduino sketch.

## Results
<img width="1303" height="862" alt="Screenshot 2025-11-26 011957" src="https://github.com/user-attachments/assets/a6b444a7-9c45-4006-8bdc-4b792280cb75" />

<img width="1306" height="855" alt="Screenshot 2025-11-26 012106" src="https://github.com/user-attachments/assets/df60ad53-e35b-426c-8511-d324b323fceb" />

<img width="1309" height="858" alt="Screenshot 2025-11-26 012127" src="https://github.com/user-attachments/assets/00c4e901-62f3-4180-8c26-1b59d6602865" />


## Repository layout

```text
Smart-Dustbin-ESP8266/
├── README.md
├── Smart_Dustbin/
│   └── Smart_Dustbin.ino
└── docs/
    └── wiring-diagram.png
```
