# my-drone-one

## Notes

ESP32 - C/C++

PlatformIO + framework Arduino, later ESP-IDF

Core 1: flight loop (500 Hz), core 0: WiFi/comm

COMM:
WiFi access point. Start with WebSocket (TCP), later switch to UDP (React Native app)

CONTROL:
start with Web App served from ESP (joysticks), full control state + sequence number per frame, failsafe: no frame for ~300 ms = motors off

## BOM: final drone (what flies)

| Component               | Part                                              | Qty       | Notes                                                                                                          | Have                |
| ----------------------- | ------------------------------------------------- | --------- | -------------------------------------------------------------------------------------------------------------- | ------------------- |
| MCU                     | ESP32-S3 Zero Mini (or similar small ESP32 board) | 1         | Light; check onboard regulator input range and pin map; code currently uses classic ESP32 pins (SDA 21/SCL 22) | 0                   |
| IMU                     | MPU-6050 (GY-521)                                 | 1         | WHO_AM_I = 0x68 verified                                                                                       | 1                   |
| Motors                  | Brushed coreless 8520                             | 4         | 2x CW, 2x CCW; pick the best-matched four after thrust tests (see motors.md)                                   | 6 (incl. 2 spares)  |
| Propellers              | 55 mm, 1.0 mm hole                                | 4         | 2x CW, 2x CCW                                                                                                  | 10 (incl. 6 spares) |
| Motor switches          | AO3400A (SOT-23)                                  | 4         | One per channel; logic-level, 5.7 A                                                                            | 10 (incl. 6 spares) |
| Flyback diodes          | SS34A (SMA, 3 A Schottky)                         | 4         | One per motor; cathode to battery +                                                                            | 10                  |
| Gate resistors          | 100 Ω                                             | 4         | GPIO to MOSFET gate                                                                                            | 10                  |
| Pull-down resistors     | 10 kΩ                                             | 4         | Gate to GND; keeps motors off during boot                                                                      | 10                  |
| 3.3 V supply            | AP2112K-3.3 (600 mA) or buck-boost >=1 A          | 1         | Not MCP1700 (250 mA is too little for ESP32 WiFi); devkit AMS1117 cannot run from 1S                           | 0                   |
| Battery                 | 1S LiPo 500 mAh 95C, BT2.0 (Tattu R-Line)         | 1         | ~14 g per listing; planned: 2 pcs from avifly                                                                  | 0                   |
| Battery connector       | BT2.0 set (BetaFPV, 5 male + 5 female, solder)    | 1 pair    | 9 A cont. / 15 A peak per listing; check which type the battery has; check wire fits the solder cups           | 0                   |
| Bulk capacitor          | 220-470 µF electrolytic                           | 1-2       | Near the ESP32 supply, against brownouts                                                                       | 4x 220 µF           |
| Decoupling capacitors   | 100 nF ceramic                                    | 5         | 4 across motors, 1 on the ADC divider                                                                          | 10                  |
| Battery voltage divider | 56 kΩ                                             | 2         | To ADC1 pin, plus the 100 nF above                                                                             | 10                  |
| Board                   | Perfboard 50x70 cut to size, or custom PCB        | 1         | Flight electronics                                                                                             | 4                   |
| Pin headers             | 2.54 mm male/female                               | as needed | Removable MCU and IMU                                                                                          | couple              |
| Power wire              | Silicone 0.5 mm², red + black                     | ~0.5 m    | Battery to MOSFETs only                                                                                        | 5 m                 |
| Thin wire               | Silicone 0.14-0.25 mm² (24-26 AWG)                | ~1 m      | BT2.0 solder cups, signals                                                                                     | 0                   |
| Frame                   | Custom: 3D printed, carbon rods                   | 1         | Target total weight below ~40-50 g                                                                             | no                  |

## BOM: prototyping, testing, optional

| Component                 | Part                     | Qty   | Notes                                                                         | Have   |
| ------------------------- | ------------------------ | ----- | ----------------------------------------------------------------------------- | ------ |
| Bench MCU                 | ESP32 DevKit             | 1     | USB-powered test rig                                                          | 1      |
| Bench MOSFETs             | IRLZ44N (TO-220)         | 4     | Breadboard-friendly; one per channel                                          | 6      |
| Bench diodes              | 1N5822 (3 A Schottky)    | 4     | Through-hole version of the flyback diode                                     | 10     |
| SOT-23 adapters           | SOT-23 to DIP            | 4     | Optional: only to test AO3400A on a breadboard                                | 0      |
| Breadboard + jumper wires | -                        | 1 set | Signals only, not motor current                                               | couple |
| Throttle potentiometer    | 5-20 kΩ                  | 1     | Motor speed test before the phone app exists                                  | 2x 5kΩ |
| AA battery holder         | 2xAA (3 V)               | 1     | Direction and no-load tests, without propeller                                | 1      |
| Current logger            | INA219 module            | 1     | Optional; 0.1 Ω shunt drops 0.2-0.3 V at 2-3 A: for logging, not thrust tests | 0      |
| TP4056 module             | Protected version, USB-C | 2     | DIY 1S charger, RPROG ~5 kΩ for ~240 mA (separate project)                    | 0      |
| Spare motors              | 8520                     | 2     | Brushes wear out; part of the 6 above                                         | 2      |
| Spare propellers          | 55 mm, 1.0 mm hole       | 4     | They break during tests; part of the 10 above                                 | 6      |
| Spare IMU                 | MPU-6050 (GY-521)        | 1     | In case of a soldering mistake                                                | 0      |
| Spare MOSFETs             | AO3400A                  | 2     | Part of the 10 above                                                          | 6      |
| Second battery            | 1S LiPo, BT2.0           | 1     | Handy for test sessions                                                       | 0      |

## Tools and equipment

| Item                      | Notes                                                                                                       |
| ------------------------- | ----------------------------------------------------------------------------------------------------------- |
| Soldering iron + fine tip | Needed for SOT-23 and SMA parts                                                                             |
| Solder 0.5-0.8 mm + flux  | Flux for tinning short, twisted motor wires                                                                 |
| Heat-shrink tubing 2-3 mm | Motor wires and joints                                                                                      |
| Wire cutters / stripper   |                                                                                                             |
| Tweezers                  | For SMD parts                                                                                               |
| Multimeter                | Rebel RB-30D (have)                                                                                         |
| Scale, 0.1 g resolution   | Weighing parts and thrust tests                                                                             |
| Calipers (optional)       | Shaft diameter check                                                                                        |
| 1S LiPo charger           | DIY TP4056 (protected) with reduced current (see separate project); B6AC as alternative; B3AC is 2S/3S only |
| BT2.0 charge lead         | BT2.0 connector on a short lead to the charger                                                              |
| LiPo safety bag           | Charging and storage                                                                                        |
| USB cable                 | Programming the board                                                                                       |

## Firmware

- platform: espressif32@6.12.0 (Arduino core 2.0.17)
- libs: AsyncTCP 3.6.1, ESPAsyncWebServer 3.12.1; AsyncTCP pinned to core 0
- Flight task: 8 kB stack, state shared via spinlock, logging in loop()
- AP: my-drone-one, 192.168.4.1, 1 client; credentials in include/secrets.h (gitignored)
- Test: AP + phone connected, flight loop late 0, i2c err 0, max gap ~2010 us

## Control protocol (WebSocket /ws)

- Text frame: `seq,throttle(0..1000),roll,pitch,yaw(-500..500),arm(0|1)`
- Stale/malformed frames rejected; newest client takes control
- Failsafe: no valid frame for 300 ms or disconnect
- Test: tools/ws_test.py passed (1650 ok, 100 stale rejected, failsafe on silence and disconnect, flight loop late 0)
- Observed: occasional bursty delivery, gap est. 100-200 ms

## Web UI

- data/index.html on LittleFS, upload with `pio run -t uploadfs`
- Frames at 50 Hz; throttle holds, arm only at zero throttle
- Phone test passed, max rxgap 40 ms
- Page load delays flight loop to ~2.5 ms (likely flash read); harmless while disarmed
- The `index.html.gz does not exist` log error is expected
