# FrostKern

FrostKern is a battery-powered wireless monitor for a liquid cooling loop. The demo rig is a simulated car engine coolant loop.
Small sensor boards on the loop measure coolant temperature and flow and send the readings over Zigbee to a controller board.
The controller drives the radiator and A/C fans and forwards everything through an ESP32 to Firebase.
A mobile app shows live readings and changes the fan settings.

```
 Target boards (Zigbee sleepy end devices)        Controller board (Zigbee coordinator)
 ┌───────────────────────────┐   Zigbee 802.15.4  ┌────────────────────────────────┐
 │ STM32WBA55 on wba55_v1    │ ─────────────────▶ │ STM32WBA55 on wba55_v1         │
 │ NTC temperature           │                    │ DS18B20 A/C air temperature    │
 │ YF-B7 flow sensor         │                    │ Radiator + A/C fans (L298N PWM)│
 │ 4×AA battery              │                    └───────────────┬────────────────┘
 └───────────────────────────┘                                    │ UART v1 (USART2, 115200)
                                                                  ▼
                                                   ┌────────────────────────────────┐
                                                   │ XIAO ESP32-C5 (station mode)   │
                                                   └───────────────┬────────────────┘
                                                                   │ HTTPS (RTDB REST)
                                                                   ▼
                                                   ┌────────────────────────────────┐
                                                   │ Firebase Realtime Database     │
                                                   └───────────────┬────────────────┘
                                                                   │ Firebase SDK
                                                                   ▼
                                                   ┌────────────────────────────────┐
                                                   │ frostkernApp (Expo / RN)       │
                                                   └────────────────────────────────┘
```

The code and docs also call the controller the **Master** and the target boards the **Slaves**.

## Repository layout

| Folder | What it is | Docs |
|---|---|---|
| [`hardware/wba55_v1`](hardware/wba55_v1) | KiCad 10 project for the custom STM32WBA55 board used as both controller and target: schematic, PCB, footprints, JLCPCB fabrication files, BOM | [README](hardware/wba55_v1/README.md) |
| [`firmware/master`](firmware/master), [`firmware/slave`](firmware/slave), [`firmware/common`](firmware/common) | **STM32 firmware used in the demo.** CubeMX + CMake, one project per role plus shared code | [README](firmware/README.md) |
| [`FrostKernST`](FrostKernST) | Earlier STM32CubeIDE implementation (Master and Slave build profiles in one project), with host-side unit tests. Source of the UART protocol, fan policy and DS18B20 driver that the demo firmware ported. Kept as a reference | [README (es)](FrostKernST/README.md), [UART protocol](FrostKernST/docs/UART_PROTOCOL.md) |
| [`firmware/esp32/station`](firmware/esp32/station) | ESP-IDF firmware for the XIAO ESP32-C5. Bridges the Master's UART to Firebase and syncs fan settings from the app | [README](firmware/esp32/station/README.md) |
| [`ESP32/FrostKern_UART_Receiver`](ESP32/FrostKern_UART_Receiver) | Earlier Arduino receiver for the same UART link (serial console only). Kept as a reference and bench tool | [FrostKernST README (es)](FrostKernST/README.md) |
| [`frostkernApp`](frostkernApp) | Mobile app (Expo / React Native, iOS, Android, web) | [README](frostkernApp/README.md) |
| [`firmware/docs`](firmware/docs) | Design documents: FreeRTOS runtime plan, pin map, roadmap | |
| [`docs`](docs) | System architecture: data flow, UART frames, Zigbee link, Firebase layout | [ARCHITECTURE](docs/ARCHITECTURE.md) |

### Which STM32 firmware to use

**`firmware/master` + `firmware/slave` is the firmware that ran in the demo** and the one to build and flash.

`FrostKernST` is a second implementation the team wrote in parallel on the same `wba55_v1` board. The demo firmware took over its UART v1 protocol, fan policy and DS18B20 driver, and added the rest.
It is kept as a reference. Because both speak the same UART v1 contract, the ESP32 station also works with it, but the app's battery readings need frame `0x15`, which only the demo firmware sends.

| | `firmware/master` + `firmware/slave` (demo) | `FrostKernST` (reference) |
|---|---|---|
| Tooling | STM32CubeMX → CMake, VS Code + STM32CubeCLT, one project per role | STM32CubeIDE project, one `.ioc`, Master/Slave build configurations |
| Base | ST `Zigbee_OnOff_*_FreeRtos` examples | ST Zigbee FreeRTOS examples |
| Slave → Master | One manufacturer-specific APS frame (cluster `0xFC00`) carrying temperature, flow, battery, faults, mode | Standard ZCL attribute reporting (temperature, flow) |
| Features | DS18B20 A/C air sensor, fan PWM and AUTO policy (ported from FrostKernST), Zigbee persistence, slave battery (`0x15` frame), Idle/Active sampling with power-gated sensors, per-board NTC calibration | DS18B20, fan PWM, Zigbee persistence and recovery, large host test suite |

## Quick start

| Goal | Steps |
|---|---|
| Open the board | Open `hardware/wba55_v1/wba55_v1.kicad_pro` in KiCad 10 |
| Build STM32 firmware (demo) | See [firmware/README.md](firmware/README.md) |
| Build the reference CubeIDE firmware | See [FrostKernST/README.md](FrostKernST/README.md) |
| Build ESP32 station | See [firmware/esp32/station/README.md](firmware/esp32/station/README.md) |
| Run the app | See [frostkernApp/README.md](frostkernApp/README.md) |

## Tests that run on a PC

These simulate the HAL, Zigbee stack and radio. They don't replace testing on the boards.

```bash
sh firmware/common/test/run.sh                 # demo firmware, shared code
python3 FrostKernST/tests/run_all_tests.py     # reference CubeIDE firmware
sh firmware/esp32/station/test/run.sh          # ESP32 config sync
bash ESP32/tests/run.sh                        # Arduino receiver
```

## Secrets

The repository contains no credentials. Each component reads them from a local file that git ignores:

| Component | File | Contents |
|---|---|---|
| ESP32 station | `firmware/esp32/station/sdkconfig` (via `idf.py menuconfig`) | Wi-Fi SSID/password, Firebase URL, database secret |
| Arduino receiver | `ESP32/FrostKern_UART_Receiver/wifi_config.h` (copy of `wifi_config.example.h`) | Wi-Fi, Firebase |
| App | `frostkernApp/.env.local` (copy of `.env.example`) | Firebase web config |
