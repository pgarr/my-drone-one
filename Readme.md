# my-drone-one

## Notes

ESP32 - C/C++

PlatformIO + framework Arduino, later ESP-IDF

First core for flight loop, second core for WIFI/comm

COMM:
WIFI + UDP

CONTROL:
start with Web App served from ESP, communication over websocket (TCP). Later switch to React Native app (UDP)

## BOM

| Component             | Suggested part                                    | Qty | Notes                                                        |
| --------------------- | ------------------------------------------------- | --- | ------------------------------------------------------------ |
| MCU                   | ESP32-S3 (small dev board)                        | 1   | Dual core; weight matters. Keep the ESP32-C3 for bench tests |
| IMU                   | MPU-6050 (GY-521)                                 | 1   | Cheap, well documented; upgrade later to ICM-42688 over SPI  |
| Motors                | Brushed coreless 8520 (or 720)                    | 4   | 2x CW, 2x CCW                                                |
| Propellers            | 55 mm                                             | 4+  | 2x CW, 2x CCW; buy spares                                    |
| Motor switches        | Logic-level N-channel MOSFET (AO3400A, IRLML6244) | 4   | Must fully turn on at 3.3 V gate drive                       |
| Flyback diodes        | Schottky (SS14 / 1N5819)                          | 4   | In parallel with each motor                                  |
| Gate resistors        | 100 Ω                                             | 4   | Between GPIO and MOSFET gate                                 |
| Pull-down resistors   | 100 kΩ                                            | 4   | Keeps motors off during ESP boot                             |
| Battery               | 1S LiPo, 450-600 mAh, 30C+                        | 1   | JST-PH2.0 or mCX connector                                   |
| Voltage regulator     | Low-dropout 3.3 V LDO (MCP1700, AP2112K)          | 1   | Use buck-boost if the LDO drops out under load               |
| Bulk capacitor        | 100-470 µF                                        | 1-2 | Near the ESP32 supply, against brownouts                     |
| Decoupling capacitors | 100 nF ceramic                                    | 4+  | One across each motor                                        |
| Voltage divider       | 2 resistors for ADC                               | 1   | Battery voltage monitoring                                   |
| Frame                 | Custom: 3D printed, carbon rods or light PCB      | 1   | Target total weight below ~40-50 g                           |
| Charger               | Dedicated 1S LiPo charger                         | 1   | Charge current ≤ 1C                                          |
| Tools                 | Soldering iron, multimeter, kitchen scale         | -   | Scale is for thrust tests                                    |
