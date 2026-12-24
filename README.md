**English** | [简体中文](README.zh-CN.md)

# Battery Guardian

A charge supervisor for STM32F103 (Blue Pill) or STM32F429. It **stops the
charger before a battery becomes dangerous**, sounds an alarm the user can
mute (the charger stays off), and **limits charging to make batteries live
longer**. It works offline and supports Li-ion, LiFePO4, lead-acid (AGM /
flooded / gel), NiMH and custom batteries from 1 cell up to about 100 V
(12 V, 24 V, 72 V).

```
 CHARGER ──► [ fuse ]──[ MOSFET switch ]──[ fuse ]──► BATTERY
                              ▲
     STM32F103 ── voltage, current, 2 battery temperatures, air temperature /
                  humidity / pressure, water, impact / fall / tilt,
                  buzzer, LEDs, button, DIP switch, serial console
```

![Expected appearance of the finished device (illustration)](docs/images/11_device_closed.svg)

*Illustration of the expected finished device, drawn from the design. It is not a photo: no unit has been built yet.* Inside the box: [12_device_open.svg](docs/images/12_device_open.svg); the assembled PCB: [13_pcb_top.svg](docs/images/13_pcb_top.svg).

![Concept overview picture](docs/images/14_concept_overview.jpg)

*Concept overview picture (artist's impression, from `battery_guard_pictures.zip`). It is illustrative only and differs from the actual design: the real device has no display and no keypad, only two LEDs (red, green), one button and a DIP switch, and it switches the charger with MOSFETs, not a relay. For the real appearance use the drawings above.*

![Block diagram](docs/images/01_block_diagram.svg)

Circuit diagrams and wiring pictures: [docs/images/](docs/images/README.md).

**Start here:** [docs/01_overview_and_safety.md](docs/01_overview_and_safety.md)

**How every function works, with its principle, numbers and sources:** [docs/10_functions_explained.md](docs/10_functions_explained.md)

## Contents

1. [Requirements](#requirements): what the device must do, and how each requirement is met
2. [What you need](#what-you-need): parts, tools, software, skills
3. [Operating conditions and limits](#operating-conditions-and-limits)
   · charger connection and compatibility: [docs/09](docs/09_charger_connection.md)
4. [Status](#status-2026-12-22)
5. [Folder map](#folder-map) · [Quick commands](#quick-commands) · [Licence](#licence)

## Requirements

These are the project's original requirements. Each row says how the design
meets it and how far that has been checked.

Check levels:
- **Tested**: checked by the PC test suite (`tests/host`, 472 checks).
- **Designed**: circuit or procedure is documented with calculations, but nothing has been built yet.
- **Unconfirmed**: listed in [docs/07_unconfirmed.md](docs/07_unconfirmed.md).

### R-SAFE: stop charging before the battery becomes dangerous

| ID | Requirement | How it is met | Check |
|---|---|---|---|
| SAFE-1 | Cut the charger off before an overcharge, overheating or venting can lead to fire or explosion | A MOSFET switch in the charger "+" line, opened by 31 fault checks every 100 ms ([docs/03](docs/03_firmware_guide.md)) | Tested |
| SAFE-2 | Sound an alarm when charging is stopped for danger | Continuous buzzer and red LED blink code for DANGER. The buzzer beeps every 2 s for FAULT. | Tested |
| SAFE-3 | **The user can mute the alarm, but the charger must stay stopped** | Short press = mute only. The charger stays off until the cause is gone and the user holds the button 3 s (or types `clear`). A new fault re-arms the alarm. | Tested |
| SAFE-4 | The stop survives power loss and reset | The DANGER latch is stored in flash (CRC-checked) and restored at power-up | Tested |
| SAFE-5 | The microcontroller must not be the only protection | Hardware cut-offs that work without the MCU: a 70 °C thermostat (KSD9700) and an over-voltage comparator (LM393 + TL431). If the MCU is unpowered or resets, the switch defaults to off. | Designed. The KSD9700 is unconfirmed (no datasheet). |
| SAFE-6 | Detect a failed (stuck-on) switch | If current flows while the switch is off, the device raises `D_SWITCH_STUCK` and the alarm says "unplug charger" | Tested |
| SAFE-7 | An unknown reading counts as unsafe | A broken or shorted NTC, an implausible measurement or missing calibration blocks charging | Tested |
| SAFE-8 | Recognise the early signs of thermal runaway | The cell warms ≥ 1 °C/min faster than the air; a hot spot between the two NTCs; pressure rises in a closed box; Ah put in exceeds 130 % of capacity; 24 h timer | Tested in the simulator. Thresholds are unconfirmed on real cells. |

The danger checks and their limits:

| Danger | Sensor | Action |
|---|---|---|
| Over-voltage | divider + ADC, plus hardware comparator | latched DANGER |
| Over-temperature (60 °C lithium) | 2 × NTC | latched DANGER |
| Too warm or too cold to charge (lithium 0…45 °C) | NTC | pause, then auto-resume |
| Battery heating fast | NTC vs. BME280 air temperature | latched DANGER |
| Venting (pressure rise + heating) | BME280 pressure | latched DANGER |
| Too much charge, charge time > 24 h | current × time | latched DANGER |
| Impact, drop, tipped over | MPU-6050 (or vibration switch) | latched DANGER |
| Water in the box | water probe | latched DANGER |
| Deeply discharged cell | voltage | latched DANGER; afterwards only a small pre-charge current is allowed |
| Wrong charger (voltage too high), over-current | divider, INA180 | FAULT, auto-retry |

### R-LIFE: make the battery last longer

| ID | Requirement | How it is met | Check |
|---|---|---|---|
| LIFE-1 | Do not keep lithium at 100 % | Long-life mode (DIP 10, on by default): Li-ion to 4.10 V/cell instead of 4.20 V, LiFePO4 to 3.45 V/cell. No trickle charge, and a restart hysteresis. | Tested |
| LIFE-2 | Do not charge in heat or cold | Lithium pauses outside 0…45 °C. At 0–10 °C the current is limited to 0.25 C. Above 40 °C the target is 0.1 V lower. | Tested; values from Panasonic/Samsung cell specs |
| LIFE-3 | Gentle charge current | Limit of 0.5 C for Li-ion, 1 C for LiFePO4 and 0.25 C for lead-acid (`set imax`) | Tested |
| LIFE-4 | Correct lead-acid care | Full charge, then float. Temperature compensation of −4 mV/°C/cell (AGM, gel) or −3 mV/°C/cell (flooded), referred to 20 °C. No charging when the battery may be frozen. | Tested; values from Yuasa/EnerSys documents |
| LIFE-5 | Prevent deep discharge | Optional load switch cuts the load at a low voltage and reconnects it with hysteresis | Tested (logic); load switch hardware designed |
| LIFE-6 | Show how the battery is treated | Statistics: cycles, Ah in, hours at full voltage, hours above 40 °C, empty events and the last 8 faults (`stats`, `log`) | Tested |

### R-BATT: work with many battery types and voltages

| ID | Requirement | How it is met | Check |
|---|---|---|---|
| BATT-1 | Lithium (Li-ion / Li-po, LiFePO4, LTO) | Chemistry profiles 0, 1, 6 | Tested. LTO values are unconfirmed (no document). |
| BATT-2 | Lead-acid ("acid battery"): AGM, flooded car battery, gel | Chemistry profiles 2, 3, 4 | Tested. Gel values are unconfirmed. |
| BATT-3 | NiMH / NiCd | Profile 5: end of charge by −ΔV (10 mV/cell), dT/dt, timer and Ah | Tested |
| BATT-4 | Other batteries | Profile 7 "custom": every limit set over the serial console | Tested |
| BATT-5 | 12 V, 24 V and 72 V ("70+") systems | Three voltage classes with different divider and MOSFET parts: A ≤ 16 V, B ≤ 33 V, C ≤ 100 V | Designed. 72 V **lead-acid** (up to 94 V) needs a 150 V MOSFET that has not been chosen yet. |
| BATT-6 | Easy selection in the field | 10-way DIP switch: chemistry (1–3), cell count (4–9), long-life (10) | Tested |

### R-PWR: powered by the charger or the battery

| ID | Requirement | How it is met | Check |
|---|---|---|---|
| PWR-1 | Run from either source | Diode-OR (2 × SS110) into an LM5164 6–100 V buck to 5 V, then the Blue Pill's 3.3 V regulator | Designed. 5 V values calculated only. |
| PWR-2 | Little drain on a stored battery | About 2–4 mA from a 12 V battery (estimate). Jumper JP1 "charger only" removes the battery as a supply. | Unconfirmed; measure it |
| PWR-3 | Safe state without power | With no power the MOSFETs are off, so the charger is disconnected | Designed |

### R-CHG: safe connection to real chargers, and ease of use

| ID | Requirement | How it is met | Check |
|---|---|---|---|
| CHG-1 | No spark at the charger plug | The switch is open while the charger is plugged in; the charger is looked at for 2.5 s before the switch closes | Tested (logic) |
| CHG-2 | Refuse a charger that is too high | FAULT 5 when the unloaded charger voltage is more than 15 % above the battery maximum | Tested |
| CHG-3 | Never feed a charger backwards | The switch closes only when the charger is ≥ 95 % of the battery voltage (`protect_charger_ok`) | Tested |
| CHG-4 | Work with common chargers | CC/CV lithium chargers, smart lead-acid chargers, bench supplies; `probe` setting for chargers that need to see a battery. Solar controllers, alternators and "talking" chargers are **not** supported. ([docs/09](docs/09_charger_connection.md) §3) | Reasoned; **no real charger tested** |
| CHG-5 | Clear wiring rules | One "−" path through the shunt, loads on the battery side, connection order, fuse at the battery ([docs/09](docs/09_charger_connection.md) §1) | Documented |
| CHG-6 | Usable without a PC every day | Button, two LEDs and buzzer; printable lid label; symptom-based troubleshooting. Commissioning still needs a PC once (calibration is required for safety). | Documented |

### R-ENV: outdoor conditions (temperature, rain, snow, bumps)

| ID | Requirement | How it is met | Check |
|---|---|---|---|
| ENV-1 | Work in heat and frost | All active parts are rated −40…85 °C or better. No coin cells, displays or electrolytic capacitors. | Designed (datasheet ranges) |
| ENV-2 | Rain, snow and condensation | IP65/66 light-coloured box, glands on the bottom only, ePTFE breather vent, conformal coating, silica gel, water probe, dew-point warning | Designed |
| ENV-3 | Bumps and vibration | Battery and board mounting rules in the hardware guide. Impact, drop and tilt detection by the MPU-6050. | Designed; thresholds unconfirmed |
| ENV-4 | Weather affects charging | Ambient temperature limits and temperature compensation (LIFE-2, LIFE-4) | Tested |

### R-PRJ: project constraints

| ID | Requirement | How it is met | Check |
|---|---|---|---|
| PRJ-1 | STM32F103 or STM32F429 | One code base with two ports written with ST's HAL, and the same pin map | Both build. Not run on hardware. |
| PRJ-2 | Low budget, few resources | About 35–45 USD of parts per unit on the carrier PCB (plus a one-off 20–40 USD for 5 boards), or about 28–30 USD on perfboard. Firmware uses 35 KB flash and 1.4 KB RAM with the ST HAL (fits a 64 KB Blue Pill). Integer-only code, no RTOS, no malloc. | Measured (build) |
| PRJ-3 | Fully offline | ST HAL and CMSIS headers are vendored (no CubeMX, no download). The offline kit script fetches Keil packs and the Python wheels once. | Kit script tested |
| PRJ-4 | Rich documents and code explanations | 9 chapters (about 1,900 lines) plus commented source | Done |
| PRJ-5 | Real documents, not links | 22 original PDFs in `docs/datasheets` (the 5 STM32 manuals are not included: download from st.com), with page references in `FACTS.md` | Done |
| PRJ-6 | Say what is unconfirmed | [docs/07_unconfirmed.md](docs/07_unconfirmed.md) | Done |

## What you need

### Parts (one device, class A or B)

The full list is in [hardware/bom.csv](hardware/bom.csv). Calculations are in [docs/04](docs/04_hardware_guide.md).

| Group | Parts | ≈ USD |
|---|---|---|
| Microcontroller | STM32F103C8T6 "Blue Pill" (or NUCLEO-F429ZI) | 2.5 |
| Charger switch | VOM1271 photovoltaic driver, 2 × IRLZ44N (class C: IRL540N), MMBT3904, heatsink | 4.5 |
| Hardware cut-offs | KSD9700 70 °C NC thermostat, LM393, TL431B | 0.5 |
| Measuring | INA180A2 + 5 mΩ shunt, 1 % dividers, 2 × 10 k B3950 waterproof NTC probes, BME280 module | 5 |
| Motion (optional) | MPU-6050 (GY-521) or SW-18010P vibration switch | 1.5 / 0.1 |
| Power | LM5164 buck (or LM2596-5.0 module, classes A/B), 2 × SS110, JP1 | 3 (1) |
| Wiring safety | 2 fuses, TVS diode, XT60 or Anderson connectors | 4 |
| User interface | active buzzer, red and green LEDs, IP67 button, 10-way DIP switch | 1.5 |
| Enclosure | IP65 box, PG7/M12 glands, ePTFE vent, silica gel, conformal coating | 6 |
| Board | carrier PCB (1 of 5) + Blue Pill sockets, terminal blocks, JST connectors, 2 heatsinks | 5–8 |
| **Total per unit** | | **≈ 35–45** |

One-off: the 5-board PCB order is about 20–40 USD including shipping
(estimate). On perfboard the total is about 28–30 USD per unit. Class C
(36–72 V) costs at least 5–15 USD more. The battery and charger are not
included. Details: [docs/04](docs/04_hardware_guide.md) §8.

### Tools

| Tool | Use |
|---|---|
| ST-Link V2 (≈ 2.5 USD) | flashing and debugging over SWD |
| USB-UART 3.3 V adapter (CH340 / CP2102) | serial console, 115200 8N1 |
| Multimeter | calibration (`cal v`, `cal c`, `cal i`), checking the charger voltage |
| Bench power supply with current limit | **first tests without a real battery** |
| Soldering iron, heat-shrink, crimp tool | assembly |
| Oscilloscope (recommended) | checking the buck converter ripple |

### Software (all usable offline after one download)

| Software | Version | Needed for |
|---|---|---|
| Windows + PowerShell 5.1 | | scripts |
| Keil MDK (µVision 5, ARM Compiler 6) | MDK 5.x | build way 1 |
| Keil packs: CMSIS, STM32F1xx_DFP, STM32F4xx_DFP | 5.9.0, 2.4.1, 2.17.1 | build way 1 (fetched by `fetch_offline_kit.ps1`) |
| Python 3 + `ziglang` wheel | Python 3.13, ziglang 0.17.1 tested | PC tests and build way 2 |
| `pypdf` (optional) | 7.x | searching the datasheets |
| STM32CubeProgrammer or ST-Link utility, ST-Link driver | | flashing a `.hex` |
| PuTTY or Tera Term | | serial console |

Keil MDK, CubeProgrammer and the ST-Link driver need a login or web form, so
download them yourself ([docs/06](docs/06_keil_and_offline_build.md) §1).

### Knowledge

- Basic soldering and reading a schematic.
- Safe handling of batteries: fuse close to the battery, no shorted terminals,
  and first tests on a bench supply.
- For class C (36–72 V), DC above about 60 V is a shock risk. Work only with
  the power off.

## Operating conditions and limits

| Item | Value |
|---|---|
| Battery voltage | 1 cell up to about 100 V (classes A / B / C) |
| Charge current | set by the shunt and MOSFETs. About 4 A without a heatsink; more with a heatsink and a smaller shunt ([docs/04](docs/04_hardware_guide.md)). |
| Electronics temperature | −40…85 °C (parts' ratings). Battery charge limits are stricter, see LIFE-2. |
| Protection | IP65/66 when built as described |
| Update rate | protection check every 100 ms; motion sensor read every 20 ms; air sensor every 1 s |

What it does **not** do (by design):
- It does not measure single cells. Lithium packs still need their own BMS.
- It does not control the charge current. You still need a charger that suits
  the battery type; the device only switches that charger on and off.
- It is not certified. Do not leave a charging battery unattended near
  anything that can burn, whatever this device reports.

## Status (2026-12-22)

| Part | State |
|---|---|
| Protection logic | complete; **472 PC tests pass**; safety rule "switch never on while a fault is active" checked at every simulated step |
| Firmware images | compile and link for STM32F103C8 (35 KB flash, 1.4 KB RAM) and STM32F429, ST HAL ports |
| Keil project | generated; device entries checked against the Keil packs; **not yet opened in µVision** |
| Hardware | circuit and values documented; carrier PCB netlist for Altium Designer 15 generated and machine-checked; **not laid out, not built** |
| Real hardware test | **not done**. See [docs/07_unconfirmed.md](docs/07_unconfirmed.md) |

## Folder map

| Folder | Content |
|---|---|
| `firmware/core` | portable protection engine, chemistry profiles, measurements, flash storage |
| `firmware/app` | main loop, serial console |
| `firmware/drivers` | BME280, MPU-6050 |
| `firmware/port` | STM32F103 and STM32F429 ports written with ST HAL calls, HAL configuration, startup, linker scripts |
| `firmware/third_party` | CMSIS and ST device headers (Apache-2.0), ST HAL drivers for F1 and F4 (BSD-3-Clause): [README](firmware/third_party/README.md) |
| `keil` | µVision project + scatter files |
| `tests/host` | PC tests with a battery simulator |
| `tests/target` | cross-build script (zig) |
| `hardware` | bill of materials, pin map, **`altium/`: carrier PCB package for Altium Designer 15** (netlist, board DXF, footprints, rules, layout guide) |
| `docs` | 10 chapters, `images/` (10 circuit, wiring and state drawings + 3 appearance illustrations) + `datasheets/` (22 original PDFs, FACTS.md with page references) |
| `tools` | PCB generator (`gen_altium.py`), diagram generators (`gen_diagrams.py`, `gen_appearance.py`), NTC table generator, ELF size tool, Keil project generator, offline kit downloader |

## Quick commands

```
powershell -ExecutionPolicy Bypass -File tests\host\build.ps1        # PC tests
powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1   # firmware .hex for both MCUs
python tools\keil\gen_keil_project.py                                # regenerate the Keil project
python tools\gen_altium.py                                            # regenerate the Altium PCB package
python tools\gen_diagrams.py                                          # regenerate docs\images\*.svg
python tools\gen_appearance.py                                        # regenerate the appearance illustrations
powershell -ExecutionPolicy Bypass -File tools\offline\fetch_offline_kit.ps1   # once, while online
```

Both PowerShell scripts need Python with the `ziglang` package. Set
`$env:BG_PYTHON` to that Python if it is not the default one.

## Licence

Project files: MIT (add a LICENSE file if you publish it). CMSIS headers and
ST startup / system files: Apache-2.0 (their licence files are in
`firmware/third_party/cmsis`). ST HAL drivers: BSD-3-Clause (licence files in
`firmware/third_party/stm32f1xx_hal_driver` and `stm32f4xx_hal_driver`). Datasheets in `docs/datasheets` are the
property of their publishers and are included for offline reference only.
