# FrostKern system architecture

This document describes how data moves from a sensor on the coolant loop to the phone, and how a setting in the app reaches the fans.
The component READMEs cover building and flashing:

- [Repository overview](../README.md)
- [Hardware: wba55_v1](../hardware/wba55_v1/README.md)
- [STM32 firmware used in the demo (CMake)](../firmware/README.md)
- [Reference STM32 firmware (CubeIDE, in Spanish)](../FrostKernST/README.md)
- [ESP32 station](../firmware/esp32/station/README.md)
- [App](../frostkernApp/README.md)

## 1. Nodes

| Node | Hardware | Role | Power |
|---|---|---|---|
| Target ("Slave") ×2 | `wba55_v1` with STM32WBA55CG | Zigbee **sleepy end device** (RFD). Reads loop temperature (NTC) and flow (YF-B7), plus its battery | 4×AA |
| Controller ("Master") | `wba55_v1` with STM32WBA55CG | Zigbee **coordinator** (FFD). Collects slave readings, reads A/C air temperature (DS18B20), drives radiator and A/C fans | 4×AA / bench |
| Bridge | Seeed XIAO ESP32-C5 in the controller's socket | Wi-Fi station on a phone hotspot. UART ⇄ Firebase | From the controller board (load switch on PB7) |
| Cloud | Firebase Realtime Database | Shared state between bridge and app | — |
| App | Expo / React Native | Live dashboard, history graph, fan settings | Phone |

Slaves are always identified by their **IEEE (extended) address**, never by node id or short address.
The controller hands out node ids 1/2 in join order, so after a reboot the same board can get a different id.

## 2. Slave → Master (Zigbee)

- The Master forms the network and opens permit-join for 180 s at boot. Slaves search and join with backoff (1 s up to 60 s).
- Zigbee persistence is on for both roles. Network keys and the PAN live in the last 24 KiB of flash, so a reboot rejoins without permit-join. A full chip erase is the factory reset.
- The demo firmware (`firmware/slave`) sends one manufacturer-specific APS frame on cluster `0xFC00` with a fixed 20-byte payload (see `firmware/common/Inc/fk_link.h`):

    | Bytes | Field |
    |---|---|
    | 0 | version |
    | 1 | sequence |
    | 2–9 | slave IEEE |
    | 10 | valid flags |
    | 11–12 | temperature, int16, 0.01 °C |
    | 13–14 | flow, uint16, 0.01 L/min |
    | 15–16 | battery, mV |
    | 17–18 | fault flags |
    | 19 | mode (Idle/Active) |

- The reference `FrostKernST` firmware uses standard ZCL attribute reporting instead (Temperature Measurement plus a flow cluster).
- Slave sampling in `firmware/slave` (`firmware/common/Inc/fk_config.h`):
  - **Active** at ≥ 25 °C: NTC, battery and flow every 2 s.
  - **Idle** below 23 °C: every 30 s, with a 2 s flow window every 5 min.
  - The NTC bias, the 5 V boost and the YF-B7 are powered only while sampling.
  - A report goes out on a 0.5 °C or 0.5 L/min change, or at least every 30 s.
- Fail-safes:
  - Loop ≥ 80 °C raises `OVERTEMP`. It clears 5 °C below that.
  - An NTC reading out of range raises a fault.
  - No flow for 5 s in Active raises a fault.
  - A slave that loses its parent rejoins with backoff.

## 3. Master ⇄ ESP32 (UART v1)

USART2 at 115200 8N1. Master PA12 TX → ESP32 RX, PA11 RX ← ESP32 TX. The authoritative spec is [FrostKernST/docs/UART_PROTOCOL.md](../FrostKernST/docs/UART_PROTOCOL.md).

```
| SOF 0xA5 | LEN | TYPE | SEQ | PAYLOAD (0–64) | CRC16 (LSB first) |
CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF) over LEN, TYPE, SEQ, PAYLOAD.
Multi-byte integers little-endian; IEEE is sent MSB first. Temperatures int16 in 0.01 °C.
```

| TYPE | Name | Direction | Notes |
|---|---|---|---|
| 0x01 | HEARTBEAT | M → E | ~1 s |
| 0x02 / 0x03 | PING / PONG | E → M / M → E | |
| 0x10 | TELEMETRY_TEMP | M → E | per slave, with valid/stale flags and age |
| 0x11 | DEVICE_JOINED | M → E | node id + IEEE, once per slave per boot |
| 0x12 | TELEMETRY_FLOW | M → E | per slave |
| 0x13 | MASTER_AIR | M → E | DS18B20 A/C air temperature |
| 0x14 | FAN_STATUS | M → E | what the fans are really doing, every 1 s |
| 0x15 | TELEMETRY_BATTERY | M → E | slave battery mV and %. **Only `firmware/master`** sends it |
| 0x20 | PERMIT_JOIN | E → M | seconds |
| 0x21 | SET_SETPOINT | E → M | reserved, always NACK |
| 0x22 | SET_AC_FAN | E → M | A/C fan on/off (sent as 100 %) |
| 0x23 | SET_AUTO_FAN | E → M | radiator AUTO: T_off, T_on, T_full, min % |
| 0x24 | FAN_BENCH | E → M | fixed duty for bench tests |
| 0x7E / 0x7F | ACK / NACK | M → E | request type + result code |

The same codec source is used in three places: `FrostKernST/Core/Src/app_uart_protocol.c`, `firmware/common/Src/app_uart_protocol.c` and `firmware/esp32/station/main/app_uart_protocol.c`.
Keep them identical.

### Fan control on the Master

- The two fans hang off an L298N driver: ENA = PA1 is the A/C fan, ENB = PA10 is the radiator fan. Both run on TIM3 at 1 kHz.
- The radiator fan in AUTO follows the inlet slave's temperature:
  - Off at or below `T_off`.
  - Starts at `T_on` with `min %`.
  - Ramps to 100 % at `T_full`.
- The pump is always on and not controlled by the MCU.

## 4. ESP32 ⇄ Firebase ⇄ App

The ESP32 uses the RTDB REST API over HTTPS with one keep-alive connection. It authenticates with the database secret (`?auth=`).
The app signs in anonymously with the Firebase SDK. Timestamps are server time (`{".sv":"timestamp"}`).

Layout as implemented (this supersedes `firmware/docs/freertos-plan.md` §9.4):

| Path | Writer | Contents |
|---|---|---|
| `/slaves/{IEEE}/info` | ESP32 | `nodeId`, `registered`, `ts` |
| `/slaves/{IEEE}/telemetry` | ESP32, when changed (checked every 2 s) | `tempC`, `flowLpm`, `nodeId`, `ts`. A missing value means no valid reading |
| `/slaves/{IEEE}/battery` | ESP32 | `volts`, `pct`, `ts` |
| `/master` | ESP32, at most every 5 s, immediately on fan change | `airC`, `acOn`, `acPct`, `autoOn`, `radiatorPct`, `radiatorReason`, `ts` |
| `/bridge` | ESP32, every 30 s | `lastSeen`, `masterSeen`, `networkStarted`, `masterUptimeMs` |
| `/config` | App | `acOn`, `autoOn`, `tOffC`, `tOnC`, `tFullC`, `minPct`, `rev` (server timestamp, new on every save) |
| `/configStatus` | ESP32 | `rev`, `state` (`applied` / `rejected` / `timeout`), `code`, `ts` |

### Settings round trip

1. The app writes the whole `/config` object with a new `rev`.
2. The ESP32 reads `/config` every 2 s. When something differs from the last `FAN_STATUS`, it sends `SET_AC_FAN` / `SET_AUTO_FAN`.
3. The ESP32 compares the next `FAN_STATUS` frames with the request and writes `/configStatus` for that `rev`. The result is `applied`, `rejected` (NACK code) or `timeout`.
4. The app shows "sending" until `/configStatus.rev` matches its `/config.rev`.

The app treats the bridge as offline when `/bridge/lastSeen` is too old.

## 5. Failure behaviour

| Failure | Effect |
|---|---|
| No internet / hotspot down | ESP32 keeps reading the UART and retries Wi-Fi forever. The app shows the bridge offline. Fans keep their last settings on the Master |
| ESP32 off | Master and slaves keep running. The fans keep running |
| Master reboot | Slaves rejoin from persisted network state. Node ids may swap, but IEEE keys in Firebase do not |
| Slave off | Its TEMP/FLOW frames are marked STALE after 180 s (`firmware/master`). The app shows it offline |
