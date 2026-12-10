# ESP32 station: UART ⇄ Firebase bridge

ESP-IDF firmware for the **Seeed XIAO ESP32-C5** that sits on the controller board.
It reads the Master's UART v1 frames and publishes them to Firebase Realtime Database.
It also applies the fan settings the app writes back to Firebase.
In the demo it ran against `firmware/master`. It also parses the reference `FrostKernST` firmware's frames, which have no battery frame (`0x15`).

See [docs/ARCHITECTURE.md](../../../docs/ARCHITECTURE.md) for the frame list and the Firebase layout.

## What it does

| Task | Job |
|---|---|
| `uart_task` | Parses frames from UART0 (GPIO11/12 ↔ Master USART2, 115200 8N1). Keeps the latest temperature, flow and battery per slave, keyed by IEEE, plus Master air temperature and fan status |
| `upload_task` | Every 2 s: PATCHes changed slaves to `/slaves/{IEEE}/telemetry` and `/battery`. Updates `/master` (at most every 5 s, immediately on a fan change) and `/bridge` (every 30 s). Reads `/config` every 2 s and drives the Master's fans to match it with `SET_AC_FAN` / `SET_AUTO_FAN`. Writes the outcome to `/configStatus`. Uses one HTTPS keep-alive connection |
| `console_task` | USB serial console for bench work: `AC ON 40`, `AC OFF 40`, `AUTO off_cC on_cC full_cC min_pct`, `AUTO OFF`, `BENCH pct`, `BENCH OFF`. A console command pauses `/config` sync for a while |
| Wi-Fi | Station mode, normally a phone's hotspot. Reconnects forever. The UART keeps running without Wi-Fi |

| File | Contents |
|---|---|
| `main/frostkern_main.c` | Tasks, Wi-Fi, HTTP, JSON |
| `main/config_sync.c/.h` | Pure logic for `/config` ⇄ fan frames ⇄ `FAN_STATUS` (parse, validate, encode, compare). Host-tested |
| `main/app_uart_protocol.c/.h` | UART v1 codec. Keep it identical to `firmware/common` and `FrostKernST` |
| `main/Kconfig.projbuild` | `menuconfig` options (below) |
| `sdkconfig.defaults` | Target `esp32c5`, 8 MB flash, large app partition, console on USB Serial/JTAG (UART0 is the STM32 link), TLS certificate bundle |
| `test/` | Host test for `config_sync` (`sh test/run.sh`, needs only gcc) |

## Build and flash

Needs ESP-IDF 6.1 (see `dependencies.lock`).

```bash
cd firmware/esp32/station
idf.py set-target esp32c5
idf.py menuconfig
idf.py build flash monitor
```

In `menuconfig`, set the following. They are stored in the local `sdkconfig`, which git ignores:

| Option | Value |
|---|---|
| WiFi SSID / WiFi Password | Hotspot credentials |
| Realtime Database URL | `https://<project>-default-rtdb.firebaseio.com`, no trailing `/` |
| Database secret | Firebase console → Project settings → Service accounts → Database secrets |

Never commit `sdkconfig`, `sdkconfig.old` or `sdkconfig.secrets`.

## Wiring

On the `wba55_v1` controller the XIAO plugs into its socket. WBA_TX (PA12) goes to XIAO D7, WBA_RX (PA11) to D6, and power is switched by PB7.
For a bench setup outside the socket, connect Master PA12 → XIAO RX and GND → GND, and power the XIAO from USB. Don't tie the supplies together.
