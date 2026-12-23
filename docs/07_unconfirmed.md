**English** | [简体中文](07_unconfirmed.zh-CN.md)

# 07 — What is NOT confirmed

Everything in this list was designed or calculated but **not proven**:
- not built;
- not measured;
- or not checked against a document in [datasheets/](datasheets/).

Treat each item as a test you must do before trusting the device with a real
battery.

## A. Your request: interpretations I had to make

| # | Item | What I assumed |
|---|---|---|
| A1 | "aid battery" | **acid** = lead-acid (AGM, flooded, gel). If you meant something else (for example a hearing-aid battery, which is a Zn-air primary cell and must not be charged at all), tell me. |
| A2 | "70+ battery" | 72 V class packs: 20S Li-ion (84 V full) or 6 × 12 V lead-acid (≈ 88 V while charging). That is hardware class C. |
| A3 | "save battery life span" | long-life charge limits, no lithium float, temperature limits, temperature compensation, current limits, deep-discharge cut-off, statistics. The device does **not** balance cells and does **not** regulate charge current: it switches the charger on/off. A suitable charger (CC/CV, correct voltage) is still required. |
| A4 | "power is supplied by charger or battery" | diode-OR of both into one regulator. The jumper JP1 lets you power it from the charger only, to avoid draining small batteries. |
| A5 | "user can turn off alarm but charger must stopped" | short press = mute, the charger stays off; a DANGER stays latched (even after power loss) until a long press **and** the cause is gone |
| A6 | Budget | STM32F103 (Blue Pill) is the main target. STM32F429 is supported with the same pins, but it costs more and is not needed. |

## B. Hardware: not built, not measured

| # | Item |
|---|---|
| B1 | **The whole circuit has never been built.** No PCB layout exists, only the circuit descriptions in chapter 04. |
| B2 | LM5164 at 5 V out: R_FB1 / R_RON calculated from the datasheet formulas; the ripple network was copied from the 12 V example. Measure the ripple and the stability. |
| B3 | No-load current from the battery (estimated 2–4 mA at 12 V). Measure it. |
| B4 | VOM1271 + 2 × IRLZ44N: turn-on ≈ 6 ms (calculated); turn-off time not known. Measure it with an oscilloscope, under load. |
| B5 | MOSFET for 72 V lead-acid banks (> 84 V): not selected. IRL540N (100 V) is too close. |
| B6 | KSD9700 thermostat: no manufacturer datasheet found; the opening tolerance is unknown. |
| B7 | TVS diode part numbers (SMBJ18A / 36A / 100A): datasheets not in the folder. |
| B8 | DC-rated fuse for class C: no part number chosen. |
| B9 | Water probe: detection of very clean water (snow melt) not tested. |
| B10 | Pressure "venting" detection with a breather membrane in the box: not tested with a real venting cell. The 300 Pa/min threshold is an engineering guess. |
| B11 | Blue Pill clone chips (CKS32, GD32 …): ADC and flash behaviour not tested. The device ID 0x410 for genuine F103 medium density is from memory. |
| B12 | Price estimates in the BOM and in docs/04 §8, including the PCB order (20–40 USD for 5 boards) and the class C extra (5–15 USD): from memory, not from quotes. |
| B13 | Hardware over-voltage comparator: no hysteresis; chatter near the trip point is expected. Confirm the firmware latches first. |
| B14 | **No real charger has been connected.** Charger compatibility in [09](09_charger_connection.md) §3 is reasoning, not testing. In particular, test these with each charger model: how its display reacts when the switch opens; whether it restarts its cycle; whether it needs `probe`; and its reverse drain when the mains is off and the switch is closed. |
| B15 | Inrush when the switch closes onto a charger: limited by the 6 ms MOSFET turn-on and the 95 % rule, but not measured. |
| B16 | Solar charge controllers: whether a given controller tolerates the battery being disconnected while the panel is live depends on the model. v1 does not support this position. |
| B17 | Reversed battery connection: effect on the dividers and the INA180 not analysed in detail. Use keyed connectors. |
| B18 | Drift of the Blue Pill's 3.3 V regulator (it is the ADC reference: DS5319 p.74 note 3) with temperature after calibration: not measured. |
| B19 | XT60 current rating and wire sizes in [09](09_charger_connection.md) §4: rules of thumb; no connector datasheet in the folder. |
| B20 | The drawings in [images/](images/README.md) show the circuit as described in chapter 04; they are not a checked PCB schematic. The Blue Pill header order in `07_bluepill_wiring.svg` is the common board layout, not from a document in the folder: follow the labels printed on your board. The appearance pictures 11–13 are illustrations drawn from the design, not photos of a built unit. |
| B21 | **Carrier PCB** ([../hardware/altium/](../hardware/altium/README.md)): never opened in Altium Designer 15, never manufactured or tested. The netlist is machine-checked (pads exist, no double use, all firmware pins connected, 26 circuit rules) and was read once by an independent reviewer, but it is not proven on a board. |
| B22 | Blue Pill socket: the 15.24 mm (600 mil) row spacing, and the orientation (both headers run the same way: VB faces 3.3, B12 faces G at the USB end; from a published pinout table, not from a document in the folder). Check both with a caliper on your board. |
| B23 | TO-220 lead order 1 G, 2 D, 3 S (standard IR/Infineon; the datasheet in the folder numbers the leads but does not name them) and MMBT3904 SOT-23 1 B, 2 E, 3 C (no datasheet in the folder). |
| B24 | Batteries below about 7 V (1–2S lithium, 6 V lead-acid, 4–5 NiMH cells): the LM5164 needs ≥ 6 V in, so the PCB has an AUX 5 V input (J11, D4). Whether every Blue Pill regulator still makes 3.3 V from about 4.6 V depends on the regulator fitted. |
| B25 | Clearance of 0.6 mm for class C (IPC-2221, 31–150 V, from memory; the standard is not in the folder). |
| B26 | Footprints for the inductor L1, the power terminal blocks and the SW-18010P: no drawings in the folder; take them from the parts you buy. |
| B27 | **Class C surge ratings**: the SMBJ100A clamps at about 160 V, above the 100 V rating of the LM5164 and the IRL540N. A 150 V front end (MOSFETs and a buck rated above the clamp) is needed and has not been chosen. TVS clamp voltages (SMBJ33A ≈ 53 V, SMBJ36A ≈ 58 V, SMBJ100A ≈ 162 V) are from memory: no TVS datasheet in the folder. |
| B28 | Hardware over-voltage comparator when the board runs from AUX 5 V (≈ 4.5 V supply): the LM393 input range then ends near the 2.495 V reference. Test the trip on the bench in this mode. |

## C. Firmware: tested on the PC only

| # | Item |
|---|---|
| C1 | **The firmware has never run on a real STM32.** It compiles and links for both MCUs (zig/clang, `-Wall -Wextra -Werror`), and the vector table was checked. The ports (ADC, I2C, flash, UART, IWDG, EXTI) are written with ST's HAL (F1 v1.1.10, F4 v1.8.6) following RM0008 / RM0090 / PM0075, but are not run. |
| C2 | The **Keil project** was generated by a script and never opened in µVision. ST's Arm-syntax startup files need the "armasm" assembler option. |
| C3 | The I2C master (polling, F1/F4 "v1" peripheral) has not been tried with real BME280 / MPU-6050 modules. |
| C4 | Flash storage: tested with a simulated flash, including a power cut during a write. Real flash erase and write timing not tested. On the F429 a sector erase blocks the CPU for up to 2 s (DS9405 Table 48). |
| C5 | Watchdog timeouts calculated from the LSI range (F103: 1.3–2.7 s, F429: 5.4–15 s); not measured. |
| C6 | Thresholds that are engineering choices, not datasheet values: lithium dT/dt alarm 1.0 °C/min, NiMH dT/dt end 1.0 °C/min (neither Panasonic nor Energizer gives a number), NiMH alarm 3 °C/min, shock 2.5 g, free fall 150 ms, tilt 45°, hot-spot 15 °C, pressure 300 Pa/min, water 500 ‰, Ah limits 130 % / 150 %, restart delays. Tune them on your own battery. |
| C7 | Long-life voltages (4.10 V Li-ion, 3.45 V LiFePO4) and the capacity percentage they give: common practice, not from a document in the folder. |
| C8 | Gel lead-acid values (2.35 V absorption): no gel datasheet in the folder. |
| C9 | LTO values: no LTO datasheet in the folder (marked `CHF_UNVERIFIED` in the code). |
| C10 | The thermal-runaway temperature steps in chapter 02 §1 are textbook knowledge; no document for them in the folder. |
| C11 | The BME280 test vector is Bosch's BMP280 worked example, taken from memory (the code reproduces it exactly). |
| C12 | The F429 port was only compiled. The vector table numbers (EXTI9_5 = 23, USART1 = 37) were checked against RM0090 Table 63 for the F42x. |
| C13 | ST HAL details not tried on hardware: the F1 HAL I2C driver with the GY-521 / BME280 modules (ST's STM32F10x errata sheet lists I2C limitations; the port resets the peripheral after any error), and the HAL UART receive re-arming after an overrun. |

## D. Known limits (by design, not bugs)

- **No per-cell monitoring.** A multi-cell lithium pack must have its own
  BMS.
- **On/off control only.** The charger must already be the right type for
  the battery (CC/CV for lithium, a 3-stage charger for lead-acid). The
  device stops it; it does not regulate it.
- The current sensor measures charge current only (INA180 is
  unidirectional). Discharge Ah and state of charge are not measured.
- No real-time clock: event times are "operating minutes".
- No heater control for charging lithium in freezing weather.
- No low-power sleep when no charger is present (current draw section B3).
