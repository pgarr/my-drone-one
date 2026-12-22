# my-drone-one

## Notes

ESP32 - C/C++

PlatformIO + framework Arduino, later ESP-IDF

First core for flight loop, second core for WIFI/comm

COMM:
WIFI + UDP

CONTROL:
start with Web App served from ESP, communication over websocket (TCP). Later switch to React Native app (UDP)

## BOM: final drone (what flies)

| Component               | Part                                              | Qty       | Notes                                                              | Have      |
| ----------------------- | ------------------------------------------------- | --------- | ------------------------------------------------------------------ | --------- |
| MCU                     | ESP32-S3 Zero Mini (or similar small ESP32 board) | 1         | Light; check onboard regulator input range before powering from 1S | 0         |
| IMU                     | MPU-6050 (GY-521)                                 | 1         | Verify WHO_AM_I = 0x68 after delivery                              | 1         |
| Motors                  | Brushed coreless 8520                             | 4         | 2x CW, 2x CCW; pick the best-matched four after thrust tests       | 6         |
| Propellers              | 55 mm, 1.0 mm hole                                | 4         | 2x CW, 2x CCW                                                      | 10        |
| Motor switches          | AO3400A (SOT-23)                                  | 4         | One per channel; logic-level, 5.7 A                                | 10        |
| Flyback diodes          | SS34A (SMA, 3 A Schottky)                         | 4         | One per motor; cathode to battery +                                | 10        |
| Gate resistors          | 100 Ω                                             | 4         | GPIO to MOSFET gate                                                | 10        |
| Pull-down resistors     | 10 kΩ                                             | 4         | Gate to GND; keeps motors off during boot                          | 10        |
| 3.3 V supply            | AP2112K-3.3 or buck-boost >=1 A                   | 1         | Not MCP1700 (250 mA is too little for ESP32 WiFi)                  | 0         |
| Battery                 | 1S LiPo 600-850 mAh, 50C+                         | 1         | Buy from an RC shop                                                | 0         |
| Battery connector       | XT30 pair with silicone leads                     | 1         | Replaces JST-PH2.0 (3 A is too low)                                | 0         |
| Bulk capacitor          | 220-470 µF electrolytic                           | 1-2       | Near the ESP32 supply, against brownouts                           | 4x 220 µF |
| Decoupling capacitors   | 100 nF ceramic                                    | 5         | 4 across motors, 1 on the ADC divider                              | 10        |
| Battery voltage divider | 56 kΩ                                             | 2         | To ADC1 pin, plus the 100 nF above                                 | 10        |
| Board                   | Perfboard 50x70 cut to size, or custom PCB        | 1         | Flight electronics                                                 | 4         |
| Pin headers             | 2.54 mm male/female                               | as needed | Removable MCU and IMU                                              | couple    |
| Power wire              | Silicone 0.5 mm², red + black                     | ~0.5 m    | Battery to MOSFETs only; thin wire for signals                     | 5 m       |
| Frame                   | Custom: 3D printed, carbon rods                   | 1         | Target total weight below ~40-50 g                                 | no        |

## BOM: prototyping, testing, optional

| Component                 | Part                  | Qty   | Notes                                          | Have   |
| ------------------------- | --------------------- | ----- | ---------------------------------------------- | ------ |
| Bench MCU                 | ESP32 DevKit          | 1     | USB-powered test rig                           | 1      |
| Bench MOSFETs             | IRLZ44N (TO-220)      | 4     | Breadboard-friendly; one per channel           | 6      |
| Bench diodes              | 1N5822 (3 A Schottky) | 4     | Through-hole version of the flyback diode      | 10     |
| SOT-23 adapters           | SOT-23 to DIP         | 4     | Optional: only to test AO3400A on a breadboard | 0      |
| Breadboard + jumper wires | -                     | 1 set | Signals only, not motor current                | couple |
| Throttle potentiometer    | 5-20 kΩ               | 1     | Motor speed test before the phone app exists   | 2x 5kΩ |
| AA battery holder         | 2xAA (3 V)            | 1     | Direction and no-load tests, without propeller | 1      |
| Current logger            | INA219 module         | 1     | Optional; ready-made module, not the bare IC   | 0      |
| Spare motors              | 8520                  | 2     | Brushes wear out                               | 0      |
| Spare propellers          | 55 mm, 1.0 mm hole    | 4     | They break during tests                        | 0      |
| Spare IMU                 | MPU-6050 (GY-521)     | 1     | In case of a soldering mistake                 | 0      |
| Spare MOSFETs             | AO3400A               | 2     |                                                | 0      |
| Second battery            | 1S LiPo               | 1     | Handy for test sessions                        | 0      |

## Tools and equipment

| Item                      | Notes                                          |
| ------------------------- | ---------------------------------------------- |
| Soldering iron + fine tip | Needed for SOT-23 and SMA parts                |
| Solder 0.5-0.8 mm + flux  | Flux for tinning short, twisted motor wires    |
| Heat-shrink tubing 2-3 mm | Motor wires and joints                         |
| Wire cutters / stripper   |                                                |
| Tweezers                  | For SMD parts                                  |
| Multimeter                | Rebel RB-30D (have)                            |
| Scale, 0.1 g resolution   | Weighing parts and thrust tests                |
| Calipers (optional)       | Shaft diameter check                           |
| Dedicated 1S LiPo charger | Charge current <= 1C; avoid TP4056 default 1 A |
| LiPo safety bag           | Charging and storage                           |
| USB cable                 | Programming the board                          |
