# wba55_v1: FrostKern node board

A 4-layer board built around the **STM32WBA55CGU** (Cortex-M33, Bluetooth LE / Zigbee / 802.15.4 radio).
The same design is used for the controller ("Master") and for the target boards ("Slaves"). The firmware decides the role.

Made in **KiCad 10**. Fabricated and assembled by JLCPCB.

## Files

| Path | Contents |
|---|---|
| `wba55_v1.kicad_pro` | Project. Open this |
| `wba55_v1.kicad_sch` | Top-level sheet **MCU**: STM32WBA55, crystals (32 MHz HSE, 32.768 kHz LSE), SWD/STDC14 debug connector, buttons, LED, headers |
| `power.kicad_sch` | Top-level sheet **Power/RF**: 4×AA input with reverse protection, 3.3 V LDO, 5 V buck-boost, load switches, RF matching filter and U.FL antenna connector |
| `esp32.kicad_sch` | Top-level sheet **Sensors/ESP32**: NTC and YF-B7 flow sensor terminals and dividers, battery sense, XIAO ESP32-C5 socket and its power switch |
| `wba55_v1.kicad_pcb` | Layout, 4 copper layers (F, In1, In2, B) |
| `wba55_v1.kicad_dru` | Custom design rules |
| `fp-lib-table`, `footprints/` | Project footprint libraries: ST MLPF RF filter, plus parts imported from LCSC/EasyEDA. Paths are project-relative |
| `fabrication/gerber/` | Gerbers and drill files as sent to JLCPCB |
| `fabrication/GERBER-wba55_v1.zip` | The same, zipped for upload |
| `fabrication/BOM-wba55_v1.csv`, `CPL-wba55_v1.csv` | JLCPCB assembly BOM (with LCSC part numbers) and pick-and-place |
| `docs/wba55_v1-schematic.pdf`, `docs/wba55_v1-pcb.pdf` | PDF exports |
| `docs/ibom.html` | Interactive BOM. Open it in a browser |

The fabrication files are the November 2026 JLCPCB export.
`wba55_v1.kicad_pcb` was last edited after that export (Nov 27), so regenerate the gerbers from the PCB before ordering again.

## Main parts

| Ref | Part | Function |
|---|---|---|
| U1 | STM32WBA55CGUx | MCU + radio |
| U5 | MLPF-WB-04D3 | RF matching / harmonic filter |
| RF1 | U.FL | External 2.4 GHz antenna |
| U2 | TPS70933 | 3.3 V LDO |
| U3 | TPS63070 | 5 V buck-boost (for the YF-B7) |
| U4, U6 | TPS22918 | 5 V load switches: ESP32 (U4, `ESP32_EN`) and YF-B7 (U6, `YFB7_EN`) |
| Q1 | AO3401A | Reverse-battery protection |
| CN2 | JST-XH 2-pin | 4×AA battery |
| CN3 | STDC14 | ST-LINK V3 debug/programming + VCP |
| CN4 | 2-pin terminal | NTC thermistor (≈50 kΩ at 25 °C), 22 kΩ divider (R19) |
| CN5 | 3-pin terminal | YF-B7 flow sensor |
| CN6–CN9 | headers | I2C, GPIO, spare pins |

## Pin map

From `firmware/docs/freertos-plan.md` §2.

| Signal | Pin | Use |
|---|---|---|
| PWM1 | PA1 | Fan PWM (A/C fan, ENA on the L298N in the current rig) |
| PWM3 | PA10 | Fan PWM (radiator fan, ENB) |
| PWM2 | PA2 | Pump (unused, pump always on) |
| YFB7_DIV | PA0 | Flow pulses (LPTIM1_IN1) |
| NTC_DIV | PA5 | NTC divider (ADC4_IN4) |
| NTC_BIAS | PB15 | Switched NTC bias, high only while sampling |
| BAT_SENS | PA6 | Battery divider (ADC4_IN3) |
| YFB7_EN | PB6 | YF-B7 load switch |
| BOOST_EN | PB5 | 5 V buck-boost enable |
| ESP32_EN | PB7 | ESP32 load switch (Master only) |
| WBA_TX / WBA_RX | PA12 / PA11 | USART2 to ESP32 |
| IRQ | PA9 | ESP32 interrupt line (not used yet) |
| LD1 | PB4 | Status LED |
| SCL / SDA | PB2 / PB1 | I2C header. PB1 is also used for the DS18B20 on the Master |
| VCP1_TX / RX | PB12 / PA8 | USART1 debug log through ST-LINK VCP |

## Known issues on v1

- **PAIR_BTN (PA7)**: wrong footprint, not fitted. Pairing is done from the app or by the Master's permit-join at boot.
- **LSE crystal**: needs High drive strength. One board needed the LSE circuit reworked before it would start.
- **3D view**: the XIAO ESP32-C5 3D model points to a local path and the AMZ library. It shows as missing on other machines. This affects only the 3D view, not the layout or fabrication files.
