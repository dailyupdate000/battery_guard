**English** | [简体中文](04_hardware_guide.zh-CN.md)

# 04 — Hardware guide

This chapter explains every part of the circuit: what it does, how the values
were calculated, and which document the numbers come from. All datasheets
named here are in [datasheets/](datasheets/), and the values read from them,
with page numbers, are in [datasheets/FACTS.md](datasheets/FACTS.md).

Items marked **[UNCONFIRMED]** have not been built and measured. They are all
listed again in [07_unconfirmed.md](07_unconfirmed.md).

> **Safety first.** Battery packs above 60 V DC (for example 72 V e-scooter
> packs, or six 12 V batteries in series) can give a dangerous electric
> shock. Build and test the electronics with a bench power supply at
> 12 V before you connect a real battery. Put a fuse at every battery
> connection. Never work on a lead-acid battery near sparks or flames:
> it can give off hydrogen.

---

## 1. Block diagram

![Block diagram: charger, switch, shunt, battery, MCU, sensors and outputs](images/01_block_diagram.svg)

The same in text form:

```
                      +----------------- CHARGER SWITCH ----------------+
 CHARGER +  ──F1──┬──►│ Q1 ◄─┐ ┌─► Q2   (2 N-MOSFETs back to back,     │──┬──► BATTERY +  ──F2──
                  │   │      └─┘        driven by U3 VOM1271 photo-   │  │
                  │   │       gate      voltaic driver: floating gate │  │
                  │   +-----------------------------------------------+  │
                  │                                                      │
          VCHG divider ─► PA1                            VBAT divider ─► PA0
                  │                                     HW over-voltage ─► U5 LM393 + U6 TL431
                  │                                                      │
                  └──D1──┐                                     ┌──D2────┘
                         ▼                                     ▼
                     ┌──────── U1 LM5164 buck 6-100 V -> 5 V ────────┐
                     └───────────────┬───────────────────────────────┘
                                     5 V ──► Blue Pill (STM32F103C8, own 3.3 V regulator)
                                         ──► buzzer, LM393

 CHARGER −  ──── R_SHUNT ────┬──── BATTERY − (= GND of the whole circuit)
                  │          │
                  └─ U2 INA180A2 (G = 50) ─► PA2

 Sensors: NTC1 + NTC2 on the battery (PA3, PA4), water probe (PA5),
          BME280 air sensor + MPU-6050 motion sensor on I2C (PB6/PB7),
          vibration switch (PA7), button (PA8), 10-way DIP switch.
 Outputs: buzzer (PB14), red LED (PB0), green LED (PB1), optional load switch (PB13).
 Console: USB-UART adapter on PA9/PA10.
```

**Why the switch is in the "+" line and the shunt in the "−" line.**
- The "+" switch disconnects the charger completely. When it is off, the
  charger terminals carry no battery voltage, so a cable shorted by rain
  cannot spark.
- The shunt on the "−" side lets a cheap amplifier (INA180) measure the
  current at almost 0 V common mode.
- The circuit ground is the battery "−". It is therefore always present,
  even when the charger is unplugged.

---

## 2. The three protection layers

A single microcontroller must never be the only thing between a charger and
a fire. This design has three independent layers:

| Layer | What | Works when the MCU is dead? |
|---|---|---|
| 1 | The **charger itself** (CC/CV with the right voltage for the chemistry) and, for lithium packs, the pack's own **BMS** (cell-level protection) | yes |
| 2 | **Hardware cut-off** in this circuit: (a) bimetal thermostat KSD9700, normally closed, opens at 70 °C, in series with the switch driver; (b) LM393 comparator + TL431 reference that removes the switch drive above a fixed battery voltage | yes |
| 3 | **Firmware** (this project): voltage, current, temperature, rate of rise, Ah counter, time, water, shock, tilt, pressure; latched alarms; long-life charge limits | no; then the switch falls OFF (pull-down resistor + watchdog reset) |

**Fail-safe default.** Every failure we could think of leaves the charger
switch OFF:

| Failure | Result |
|---|---|
| MCU unpowered | Q1 base has a 100 kΩ pull-down, so the VOM1271 LED is off and the MOSFETs are off. |
| MCU hangs | The watchdog resets it (about 2 s). `hal_init()` turns the switch off first. |
| Broken NTC wire | `F_NTC1`: the switch turns off. |
| Missing configuration | `F_CONFIG` / `F_UNCAL`: the switch stays off. |

**MOSFETs usually fail as a short circuit.** The firmware watches for this.
If current flows while the switch is commanded off, it raises
`D_SWITCH_STUCK` and sounds the alarm: "SWITCH STUCK ON - UNPLUG CHARGER".

---

## 3. Choosing your build class

One board design covers all the batteries the project was asked for. Only a
few parts change with the battery voltage:

| Class | Highest battery voltage while charging | Examples | Divider (top/bottom) | `set vdiv` | MOSFETs Q1, Q2 |
|---|---|---|---|---|---|
| **A** | ≤ 16 V | 1–3S Li-ion (12.6 V), 1–4S LiFePO4 (14.6 V), 6 V / 12 V lead-acid (up to 15.6 V), ≤ 9 NiMH cells | 100 k / 22 k | 5.545 | 2 × IRLZ44N (55 V) |
| **B** | ≤ 33 V | 24 V lead-acid (up to 31.2 V), 4–7S Li-ion, 5–8S LiFePO4 | 100 k / 10 k | 11.000 (default) | 2 × IRLZ44N (55 V) |
| **C** | ≤ 100 V | 36 / 48 / 72 V packs: 10–20S Li-ion (84 V), 12–24S LiFePO4, 3–6 × 12 V lead-acid | 330 k / 10 k (top: 2 × 165 k in series) | 34.000 | 2 × IRL540N (100 V) for up to 84 V; above that see note **[UNCONFIRMED]** |

How the full-scale voltage is calculated: the ADC reads 0…3.3 V, so the
full scale is 3.3 V × (R_top + R_bottom) / R_bottom.
- Class A: 3.3 × 122/22 = 18.3 V.
- Class B: 3.3 × 110/10 = 36.3 V.
- Class C: 3.3 × 340/10 = 112 V.

Each class leaves at least 10 % headroom above the highest charging voltage.

**Batteries below about 7 V** (1–2S Li-ion, 1–2S LiFePO4, 6 V lead-acid,
4–5 NiMH cells) are inside class A for measuring, but they cannot run the
power supply. The LM5164 needs at least 6 V in (FACTS §11), plus the diode
drop.
- Power the electronics from a 5 V adapter on the AUX 5 V input instead (J11
  and D4 on the PCB, [../hardware/altium/README.md](../hardware/altium/README.md) §7).
- The low-voltage load cut-off then works only while that adapter is powered
  **[UNCONFIRMED: docs/07 B24]**.

**Class C over-voltage limits.** The SMBJ100A clamps a surge at about
160 V, but the LM5164 (VIN, EN, SW) and the IRL540N are rated 100 V. The
TVS therefore does **not** keep a class C board inside its ratings during a
surge; it only absorbs the energy.
- Classes A and B are fine.
- For class C, add a 150 V-rated front end before you trust the board: a
  150 V MOSFET pair and a buck rated above the TVS clamp (for example a
  120 V part) **[UNCONFIRMED: no part chosen or checked; docs/07 B27]**.

**Note for class C, 72 V lead-acid banks.** 36 cells × 2.6 V (`v_max`) is
93.6 V. That is too close to the 100 V rating of the IRL540N.
- Use a 150 V MOSFET whose R_DS(on) is specified at V_GS ≤ 8 V.
- No part has been selected or checked for this yet **[UNCONFIRMED]**.
- Check the actual charger voltage with a multimeter before you build.

---

## 4. Circuit blocks, values and reasons

Reference designators match [../hardware/bom.csv](../hardware/bom.csv).

### 4.1 Fuses and reverse polarity

- **F1 (charger +) and F2 (battery +).** Use automotive blade fuses (ATO/ATC)
  with an in-line holder. Pick 1.25 × the highest charge current, for
  example 10 A for an 8 A charger. Blade fuses are rated 32 V DC.
  - For class C use a fuse rated for the DC voltage: a 125 V DC or higher
    midget fuse, or an 80 V DC MIDI fuse **[UNCONFIRMED part number]**.
  - The battery fuse must be **as close to the battery terminal as
    possible**. It protects the wire, not the electronics.
- **Surge.** Put a TVS diode across the charger input:
  - class A: SMBJ18A;
  - class B: SMBJ33A (its clamp voltage must stay below the 55 V of the
    IRLZ44N; the SMBJ36A clamps at about 58 V);
  - class C: SMBJ100A.

  Stand-off voltages are chosen just above the class maximum
  **[UNCONFIRMED: TVS datasheets not in the folder]**.
- **Reverse polarity.** Charger − is joined to battery − through the shunt,
  so a reversed charger drives CHARGER + negative:
  - TVS1 conducts and clamps it (the charger fuse may blow);
  - D1 blocks it, so the electronics stay powered from the battery;
  - PA1 sees about −1 V through its 100 k divider resistor, which limits the
    current to roughly 0.1 mA;
  - the switch MOSFET Q2 must block charger voltage + battery voltage.

  Use keyed connectors (XT60 or Anderson SB50) so that a reversed
  connection is impossible.

### 4.2 Power supply (U1, D1, D2)

On the carrier PCB the LM5164 is **U2** (U1 is the Blue Pill socket); see
[../hardware/altium/](../hardware/altium/README.md).

![Power supply schematic: D1/D2 diode-OR, JP1, LM5164 with all part values](images/02_power_supply.svg)

The electronics take power from **the charger OR the battery**, through two
diodes:
- D1 and D2: SS110, 1 A, 100 V Schottky.

Whichever source is higher feeds the regulator.

| Option | Input range | No-load current | Use for |
|---|---|---|---|
| **LM5164** (TI) buck, 6–100 V in, 1 A | 6–100 V (FACTS §11) | 10.5 µA typ in sleep (FACTS §11) | all classes; recommended (low drain on the battery) |
| LM2596-5.0 module | 4.5–40 V (FACTS §11) | several mA **[UNCONFIRMED]** | classes A and B only, cheapest |

**LM5164 values for 5 V out.** These are calculated from the datasheet
formulas (FACTS §11). The datasheet's own example is 12 V out, so the 5 V
values **[UNCONFIRMED — build and measure]**:
- Feedback (V_REF = 1.2 V): V_OUT = 1.2 V × (1 + R_FB1 / R_FB2). With
  R_FB2 = 49.9 kΩ, R_FB1 = 49.9 × (5 / 1.2 − 1) = 158 kΩ (E96: 158 kΩ).
- On-time resistor: R_RON (kΩ) = V_OUT × 2500 / f_SW (kHz). At 300 kHz,
  R_RON = 5 × 2500 / 300 = 41.7 kΩ (E96: 42.2 kΩ).
- Keep the datasheet example's other parts:
  - C_IN 2 × 2.2 µF / 100 V X7R;
  - C_OUT 2 × 22 µF / 25 V X7R;
  - L 68 µH;
  - C_BST 2.2 nF;
  - ripple network R_A 453 kΩ, C_A 3300 pF, C_B 56 pF.
- The ripple network was designed for 12 V out. Check the output ripple
  with an oscilloscope.

**Current drawn from the battery.** This matters for battery life.
- An STM32F103 at 8 MHz with the Blue Pill board, BME280 and INA180 is
  estimated at 5–10 mA at 3.3 V.
  - Remove the Blue Pill power LED; it uses 1–3 mA.
  - Do not fit the MPU-6050 if you do not need it; it uses about 0.5 mA with
    the gyro off.
- Through the LM5164 from a 12 V battery that is roughly 2–4 mA, which is
  50–100 mAh per day **[UNCONFIRMED — measure]**.
  - For a 7 Ah battery this is about 1 % per day: too much for a battery
    that sits for months without a charger.
  - In that case fit **jumper JP1 = "charger only"**: D2 is not fitted or is
    unplugged, so the electronics run only while a charger is connected.
    The low-voltage load cut-off then does not work. A lower-power firmware
    mode is listed in [08_roadmap.md](08_roadmap.md).

### 4.3 Battery and charger voltage dividers (PA0, PA1)

All measurement circuits (sections 4.3, 4.4, 4.7 and 4.9) in one drawing:

![Measurement circuits: dividers, shunt with INA180, NTC inputs, water probe](images/05_measurement.svg)

```
 BATTERY + ──[R_top]──┬──[R_bottom]── GND
                      ├──[100 nF]──── GND       (C right at the MCU pin)
                      └──────────────── PA0
```

Use **1 % metal-film resistors** (or 0.1 % for better accuracy) and the
**same values on both dividers**. The firmware uses one ratio `vdiv` for
both, with separate calibration factors `cal v` and `cal c`.

**Why the 100 nF capacitor is needed.** The STM32F103 datasheet only
guarantees ADC accuracy for a source impedance up to 50 kΩ, and that only at
sampling times up to 55.5 cycles. Its table shows "NA" for longer sampling
times (DS5319 Table 48, FACTS §1). Our divider's source impedance is
R_top ∥ R_bottom ≈ 9.1 kΩ (class B). With the capacitor at the pin:
- The ADC's internal 8 pF sampling capacitor (FACTS §1) is charged from
  100 nF. That takes only 8 pF / 100 nF = 0.008 % of the charge per
  sample, which is below 1/3 LSB.
- The capacitor recharges through 9.1 kΩ with a time constant of 0.9 ms.
  That is fast compared with the 100 ms measurement period.

The firmware samples each channel 16 times at 239.5 cycles
(`hal_stm32f1.c`, `adc_init`).

Over-voltage on the pin: R_top limits the current into the MCU's protection
diode. With 330 kΩ, even a 1000 V spike gives only 3 mA.

### 4.4 Charge current (U2 INA180A2, R_SHUNT, PA2)

The INA180 is a current-sense amplifier with a fixed gain.
- The A2 version has gain 50.
- Its input common-mode range is −0.2 V to +26 V, and its supply range is
  2.7–5.5 V (FACTS §7).

Supply it from **3.3 V**, so that its output can never exceed the ADC input
range (output swing up to V_S − 0.03 V).

| Charger current | R_SHUNT | Power in shunt at max | Full scale | `set rshunt` |
|---|---|---|---|---|
| up to 3 A | 20 mΩ, 1 W (2512) | 0.18 W | 3.3 A | 20 |
| up to 6 A | 10 mΩ, 1 W | 0.36 W | 6.5 A | 10 |
| up to 13 A | 5 mΩ, 2 W (default) | 0.85 W | 13 A | 5 |

How the full scale is calculated: (3.3 V − 0.03 V) / (50 × R_SHUNT). For
5 mΩ: 3.27 / 0.25 = 13 A.

Connect the INA180 with **Kelvin connections**: two thin sense wires
straight from the shunt pads, not from the thick current path.
- IN+ goes to the battery "−" side.
- IN− goes to the charger "−" side.

The INA180 measures one direction only (FACTS §7). That is enough here: the
firmware only needs the charge current.

### 4.5 Charger switch (U3 VOM1271, Q1/Q2, Q3, KSD9700)

![Charger switch schematic: back-to-back MOSFETs, VOM1271 driver, Q3, thermostat TH1](images/03_charger_switch.svg)

```
 3.3 V ──[180 Ω]──►|── U3 LED ──o KSD9700 o──┐            U3 output (floating, 8 V):
                    (pins 1-2)   70 °C NC     │              + ──[100 Ω]──┬── gates of Q1, Q2
                                              C                           │
 PB12 ──[1 kΩ]──┬────────────────────────── B  Q3 MMBT3904              [10 MΩ]
                │                             E                           │
              [100 kΩ]                        │              − ───────────┴── sources of Q1, Q2 (joined)
                │                            GND
               GND           LM393 output (open collector) ── also to Q3 base (pulls it LOW = OFF)

 CHARGER + ── D(Q1) S(Q1) ── S(Q2) D(Q2) ── BATTERY +     (the sources are joined: back to back)
```

How it works:
- PB12 drives Q3, which lets about 10 mA flow through the VOM1271 LED:
  (3.3 V − 1.4 V − 0.1 V) / 180 Ω ≈ 10 mA.
- The VOM1271 is a **photovoltaic** driver. Its output is a tiny isolated
  solar cell that gives about 8.4 V typical (7.8 V minimum) at 10 mA LED
  current (FACTS §8). That voltage drives the MOSFET gates relative to their
  own sources, so the switch works at any battery voltage. No charge pump
  and no high-side driver chip are needed.
- With **two N-MOSFETs back to back** (sources joined), the body diodes
  point in opposite directions. When the switch is off, no current flows
  in either direction. A single MOSFET would let current through its body
  diode.
- **The KSD9700 thermostat** is glued to the battery. It is a normally
  closed bimetal disc that opens at its rated temperature; use the 70 °C
  version. When it opens, the LED circuit is broken and the switch turns
  off, whatever the firmware does. **[UNCONFIRMED: no manufacturer datasheet
  could be found; buy from a supplier that states the opening tolerance.]**
- **Q3's base resistor (100 kΩ to GND)** keeps the switch OFF while the MCU
  is in reset, unprogrammed or unpowered.
- The 10 MΩ resistor from gate to source (R7) only keeps the gates defined;
  the VOM1271 has its own turn-off circuit. Do **not** use 1 MΩ: the
  VOM1271 gives only 6 µA minimum at 10 mA LED current (FACTS §8), and
  1 MΩ would load a weak part down to about 6 V of gate drive.

**Switching speed.** The VOM1271's output current is only about 15 µA
(FACTS §8).
- With two IRLZ44N (48 nC gate charge each, FACTS §9), switching on takes
  about 96 nC / 15 µA ≈ 6 ms (my arithmetic).
- Switching off is faster: the VOM1271 has an internal turn-off circuit. The
  exact time with this gate load is **[UNCONFIRMED — measure with an
  oscilloscope]**.
- Either way, this is fine: the switch changes state only a few times per
  charge. It is not a PWM switch.

**MOSFET heating.** Power per MOSFET = I² × R_DS(on). Use the R_DS(on)
value at V_GS = 5 V as a safe figure for the 8 V gate drive (FACTS §9):

| Current | IRLZ44N (25 mΩ) each | Heatsink? | IRL540N (53 mΩ) each | Heatsink? |
|---|---|---|---|---|
| 3 A | 0.23 W (+14 °C) | no | 0.48 W (+30 °C) | no |
| 5 A | 0.63 W (+39 °C) | small clip-on | 1.3 W (+82 °C) | **yes** |
| 10 A | 2.5 W | **yes, ≤ 10 °C/W** | 5.3 W | large, or use a better MOSFET |

The temperature rise in brackets is calculated from R_θJA = 62 °C/W without
a heatsink (FACTS §9). Remember that the enclosure air may already be 50 °C
in summer sun.

### 4.6 Hardware over-voltage cut-off (U5 LM393, U6 TL431)

![Hardware over-voltage schematic: LM393 comparator, TL431 reference, divider table](images/04_hw_overvoltage.svg)

This is a second, independent over-voltage limit. It trips about 3 % above
the firmware's latched over-voltage level, so in normal operation the
firmware acts first.

```
 BATTERY + ──[R_a]──┬──[R_b = 10 k]── GND          5 V ──[1 kΩ]──┬── TL431 cathode + REF
                    └── LM393 IN− (pin 2)                        └── LM393 IN+ (pin 3)   (2.495 V)
                         LM393 OUT (pin 1, open collector) ──► Q3 base  (pulls the switch OFF)
                         LM393 supply: 5 V (pin 8), GND (pin 4)
```

- **Reference.** The TL431 with its REF pin joined to its cathode is a
  2.495 V reference. Use the B grade (±0.5 %) or A grade (±1 %); it needs at
  least 1 mA (FACTS §10): (5 V − 2.495 V) / 1 kΩ = 2.5 mA.
- **Input range.** The LM393's input common-mode range is 0 to V_CC − 2 V
  over temperature (FACTS §10). With a 5 V supply, inputs up to 3.0 V are
  valid, so 2.495 V is inside the range.
- **Which input is which.** The LM393 output transistor turns on (output
  LOW) when IN+ is below IN−. The battery divider is therefore on **IN−**
  and the reference on **IN+**: below the trip voltage the output is off and
  the MCU controls Q3; above it the output pulls the Q3 base LOW and the
  switch opens. (An earlier version of this guide had the inputs the other
  way round, which would have held the switch off all the time.)
- **Trip voltage.** V_trip = 2.495 V × (1 + R_a / R_b), so
  **R_a = R_b × (V_trip / 2.495 − 1)**.

| Battery | Firmware latch (`v_max` × cells) | Hardware trip (≈ +3 %) | R_a (R_b = 10 k) | E96 value |
|---|---|---|---|---|
| 3S Li-ion | 12.75 V | 13.1 V | 42.5 k | 42.2 k |
| 4S LiFePO4 | 15.0 V | 15.5 V | 52.1 k | 52.3 k |
| 12 V AGM (6 cells) | 15.6 V | 16.1 V | 54.5 k | 54.9 k |
| 24 V AGM (12 cells) | 31.2 V | 32.1 V | 118.7 k | 118 k |
| 7S Li-ion | 29.75 V | 30.6 V | 112.6 k | 113 k |
| 20S Li-ion (72 V) | 85.0 V | 87.5 V | 340.7 k | 2 × 169 k |

There is no hysteresis. Near the trip point the switch may chatter, but the
firmware latches the over-voltage danger first (`D_OVERVOLT`) and keeps the
switch off. The comparator is the back-up for a dead MCU.

The other LM393 channel is spare: connect its IN+ to GND and its IN− to
the 2.495 V reference. Both inputs are then inside the input range; the
output sits LOW and is not connected to anything.

**Running from AUX 5 V.** Through D4 the supply is only about 4.5–4.6 V, so
the input range ends near 2.5 V, right at the reference. The comparator
still works because one input stays in range, but the margin is small
**[UNCONFIRMED: test the trip on the bench in AUX mode; docs/07 B28]**.

### 4.7 Temperature sensors (NTC1, NTC2 on PA3, PA4)

- Use 10 kΩ NTC thermistors with B = 3950 K, in waterproof probes. If you
  use the Vishay NTCLE100E3103 (B = 3977 K, R/T table in FACTS §12),
  regenerate the table with `python tools/gen_ntc_table.py --b 3977`, or
  give it the table as a CSV file.
- Circuit: 10 kΩ (1 %) from 3.3 V to the pin, NTC from the pin to GND,
  100 nF at the pin.
- Fix the probes **on the cell surface**, in the middle of the pack, with
  thermally conductive tape or epoxy. For two probes, put one in the middle
  and one at the hottest place: near the terminals or the charger-side
  cables.
- The Vishay NTC's coating "has no specified insulation properties" (FACTS
  §12). Insulate it with heat-shrink tube before it touches a cell can,
  because Li-ion cans are live.
- The firmware detects a broken wire and a shorted sensor (`sense.c`) and
  then stops charging.

### 4.8 Air sensor BME280 and motion sensor MPU-6050 (I2C, PB6/PB7)

- **BME280 (Bosch):**
  - measures temperature, humidity (±3 %RH) and pressure (300–1100 hPa)
    over −40…85 °C (FACTS §5);
  - address 0x76 or 0x77, chosen by the module's SDO pin;
  - cheap modules sometimes carry a **BMP280** (no humidity, chip ID 0x58).
    The firmware detects this and then shows "--" for humidity.
- **MPU-6050** module (GY-521):
  - optional; address 0x68 or 0x69;
  - used at ±16 g, 2048 LSB/g (FACTS §6).
- I2C pull-ups: 4.7 kΩ to 3.3 V on SCL and SDA. Most modules already have
  them; with two modules, check that the parallel result is not below
  about 2 kΩ.
- Keep the I2C cable shorter than 30 cm.
- Mount the BME280 **inside** the sealed enclosure (section 6). Do not cover
  its sensor opening with conformal coating.

### 4.9 Water probe (PA5)

```
 3.3 V ──[1 MΩ]──┬──[100 nF]── GND
                 ├────────────── PA5
                 └── probe A    probe B ── GND     (two bare traces / two stainless screws,
                                                     1-2 mm apart, at the LOWEST point of the box)
```

- Dry, the pin reads full scale (1000 ‰).
- Water between the traces pulls the reading down. Below `set water` (default
  500 ‰, that is a water resistance below about 1 MΩ) the firmware raises
  `D_WATER`.
- Very clean water (fresh snow melt) may have a high resistance and be
  detected late **[UNCONFIRMED]**. Test the probe with local rain water.
- A disconnected probe reads "dry". The firmware cannot detect that, so
  check it during commissioning: touch the probe with a wet finger and watch
  `status`.

### 4.10 Vibration switch (PA7), button (PA8), DIP switch, LEDs, buzzer

![Buzzer driver, LEDs, button, vibration switch, DIP switch and I2C modules](images/06_ui_circuits.svg)

| Part | Connection | Notes |
|---|---|---|
| Vibration switch SW-18010P (spring type, optional) | between PA7 and GND | Internal pull-up. 3 or more pulses within one 100 ms tick give `F_SHOCK_SW`. Use it when no MPU-6050 is fitted. |
| Push button (IP67 type, e.g. 12 mm metal) | between PA8 and GND | short press = mute, 3 s press = clear latched alarm |
| 10-way DIP switch | each switch between its pin and GND (pins in [../firmware/port/common/board_pins.h](../firmware/port/common/board_pins.h)) | ON = closed = 1 |
| Red / green LED | PB0 / PB1, through 330 Ω to GND | high = on |
| Buzzer, active 5 V type | 5 V ── buzzer ── collector of an NPN (MMBT3904); base via 1 kΩ to PB14, 100 kΩ to GND; diode 1N4148 across the buzzer | high = sound |

### 4.11 Optional load switch (PB13)

This is the same circuit as the charger switch (VOM1271 + two MOSFETs), in
the battery "+" line to the load. It is needed for:
- deep-discharge protection (`v_cutoff`);
- cutting the load at very high battery temperature.

It is worth adding for lithium packs, where deep discharge destroys the
cells.

**Warning.** Cutting the load can itself be dangerous, for example a car's
lights or a medical device. Decide with `set loadcut`, and leave the load
switch out where an unexpected power cut is not acceptable.

---

## 5. Pin map (both MCUs)

![Blue Pill wiring, pin by pin](images/07_bluepill_wiring.svg)

The full table is in [../firmware/port/common/board_pins.h](../firmware/port/common/board_pins.h)
and [../hardware/pinmap.csv](../hardware/pinmap.csv).

- **STM32F103C8 "Blue Pill".**
  - Use the 5 V pin for the supply. The board has its own 3.3 V regulator.
  - Program it with an ST-Link through the 4-pin SWD header.
  - Many cheap "Blue Pill" boards carry a clone chip: CKS32, CS32, GD32 or
    APM32. The firmware uses only basic peripherals, but clones differ in
    ADC and flash behaviour **[UNCONFIRMED on clones]**. Buy from a
    supplier that states "genuine STM32", or check the marking (section 7).
- **STM32F429.** The same pins work on:
  - a **NUCLEO-F429ZI** (connect to its Morpho headers);
  - a custom board with any 1 MB or 2 MB STM32F429.

  The **32F429I-DISCOVERY** kit is not suitable without changing the pins:
  its LCD, SDRAM and gyroscope use many of the same pins.

---

## 6. Weather: rain, snow, cold, heat, sun, bumps

### Enclosure

![Enclosure layout: glands at the bottom with drip loops, vent, water probe, silica gel, standoffs](images/09_enclosure_layout.svg)

![Expected appearance with the lid removed: carrier PCB, cables, BME280, silica gel (illustration)](images/12_device_open.svg)

*Illustration, not a photo. The carrier-PCB build needs a box of about 160 × 120 × 70 mm, larger than the 115 × 90 × 55 mm that is enough for a perfboard build.*

| Topic | What to do | Why |
|---|---|---|
| Box | ABS or polycarbonate, rated **IP65 or IP66**, light grey or white | IP65 = dust tight + water jets; light colour = less sun heating |
| Cable entries | cable glands (PG7 / M12) **only at the bottom**, each cable with a **drip loop** below the box | water runs down the cable and drips off before the gland |
| Breathing | one **ePTFE vent membrane** (M12 screw-in "breather") at the bottom side | lets humidity and pressure out slowly, keeps liquid water out, reduces condensation |
| Condensation | a small silica-gel bag inside; renew it yearly | humid air that cools at night condenses on the PCB |
| PCB | **conformal coating** (acrylic spray) on both sides, after testing. Mask the BME280, the button, the DIP switch, connectors and the SWD header | moisture film + battery voltage = leakage current and corrosion |
| Water probe | at the lowest inside point of the box | detects water that got in (`D_WATER`) |
| Mounting | box and battery on rubber feet or vibration pads; no part hanging on its wires | bumps and vibration break solder joints and wires |
| Wires | stranded wire with **crimped ferrules** in screw terminals; strain relief at every connector; locking connectors (XT60, Anderson, JST-VH) | vibration loosens bare stranded wire in screw terminals |
| Battery fixing | strap the battery so it cannot move; foam pad between battery and box | a sliding battery is a crushed battery |

**Pressure sensing and the vent.** The pressure alarm (`F_PRESSURE` /
`D_VENT`) assumes the box is closed. When a lithium cell vents, it releases
gas within seconds, and the pressure in a closed box rises faster than the
breather membrane can let it out. Weather changes the pressure only by about
1–3 hPa per hour. The alarm threshold is 300 Pa (3 hPa) within one minute
(`set press`).
- If the box is mounted in a vehicle that drives up and down hills (about
  25 m of height per 300 Pa), switch the alarm off with `set press 0`.
- How well this works with a real venting cell is **[UNCONFIRMED]**.

### Temperature limits of the parts

| Part | Operating range | Source |
|---|---|---|
| STM32F103C8**T6** (suffix 6) | −40…85 °C | DS5319 Table 9 (FACTS §1) |
| BME280 | −40…85 °C | FACTS §5 |
| MPU-6050 | −40…85 °C | FACTS §6 |
| VOM1271 | −40…100 °C | FACTS §8 |
| LM2596 | −40…125 °C (junction) | FACTS §11 |
| NTCLE100E3 | −40…125 °C | FACTS §12 |
| Electrolytic capacitors | buy 105 °C types; avoid them where possible (the design uses ceramic capacitors) | — |
| Coin cells, displays | not used, on purpose: they fail first in the cold | — |

**Cold and snow.**
- Lithium batteries **must not be charged below 0 °C**. The NCR18650B and
  INR18650-35E specifications both say 0–45 °C (FACTS §14). Below 0 °C,
  lithium metal plates on the anode. This permanently reduces capacity and
  can cause an internal short later. The firmware holds the charge
  (`F_COLD`) and allows only 0.25 C between 0 and 10 °C (`F_COLD_CURRENT`).
- A lithium battery that must be charged in winter needs an **insulated box
  and a heater pad** that warms it above 5 °C first. This project does not
  control a heater yet ([08_roadmap.md](08_roadmap.md)).
- **Lead-acid** batteries may be charged from −15 °C (Yuasa NP, FACTS §14).
  Panasonic says only from 0 °C, so check your own battery's datasheet. A
  **discharged** lead-acid battery freezes easily:

  | Specific gravity (≈ state of charge) | Freezes at |
  |---|---|
  | 1.265 (full) | −59 °C |
  | 1.225 | −37 °C |
  | 1.200 | −27 °C |
  | 1.150 | −15 °C |
  | 1.100 | −8 °C |
  | 1.050 (empty) | −3 °C |

  These values are from the Yuasa Powersports manual p.24 (FACTS §14). The
  same manual also says a deeply discharged battery may freeze at 0 °C.
  A frozen battery must not be charged. The firmware holds the charge when
  the battery is below −10 °C **and** below 2.0 V per cell (`F_FROZEN`),
  until it is above 0 °C again.
- **Keep lead-acid batteries fully charged in winter.** That is the best
  protection against freezing and against sulphation.

**Heat and sun.**
- Above 45 °C the firmware holds the charge (`F_WARM`).
- Above 60 °C (lithium) or 55 °C (lead-acid, NiMH) it latches a danger
  alarm.
- A dark box in direct sun can reach 60–70 °C inside. Mount it in shade, or
  give it a sun roof with an air gap.

**Bumps and drops.** A lithium battery that was dropped can have an internal
short that shows up only later, during charging.
- With an MPU-6050 fitted, an impact above 2.5 g (`set shock`) or a free
  fall of 150 ms (about 11 cm) latches `D_SHOCK` for lithium chemistries.
  The user must inspect the battery and then clear the alarm with a long
  press.
- For lead-acid and NiMH batteries the same event is only a 10-minute pause
  (`F_SHOCK_SW`).
- Flooded lead-acid batteries can spill acid when tipped. The tilt alarm
  (`D_TILT`, 45°) is active only for the "Lead flooded" chemistry.

---

## 7. Checking a "Blue Pill" for a genuine STM32

1. Read the chip marking with a magnifier. Genuine chips say "STM32F103C8T6"
   with the ST logo. Clones may say CKS32F103, CS32F103, GD32F103 or APM32.
2. In STM32CubeProgrammer, after connecting, look at the device ID shown.
   A genuine part shows device ID 0x410 for medium density
   **[UNCONFIRMED: value from memory, not from a document in the folder]**.
3. If it is a clone: the firmware is likely to work, but test the ADC
   accuracy (`cal v`) and the flash storage (`stats` after a power cycle)
   with special care.

---

## 8. Budget

See [../hardware/bom.csv](../hardware/bom.csv) for the full list. Prices are
typical small-quantity prices from online part shops and module sellers in
2025–2026, in US dollars, and are **estimates only**.

| Group | Approx. cost |
|---|---|
| Blue Pill (STM32F103C8T6) | 2.5 |
| ST-Link V2 clone (programmer, reusable) + USB-UART adapter | 4 |
| BME280 module, NTC probes ×2 | 4 |
| INA180A2 + shunt | 1 |
| VOM1271 + 2 MOSFETs + heatsink + Q3 + KSD9700 | 4.5 |
| LM393 + TL431 + resistors | 0.5 |
| LM5164 + passives (or LM2596 module) | 3 (1) |
| Fuses, holders, TVS, diodes, connectors | 4 |
| Buzzer, LEDs, button, DIP switch | 1.5 |
| IP65 box, glands, vent membrane, silica gel | 6 |
| Board: carrier PCB (1 of a 5-board order) + sockets, terminal blocks, JST connectors, 2 heatsinks | 5–8 |
| **Total, carrier PCB build** | **about 35–45 USD per unit** |
| Options: MPU-6050 (1.5), load switch (4.5), second NTC already included | |

One-off costs, not per unit:

| Item | Approx. cost |
|---|---|
| Carrier PCB order: 5 boards, 2-layer, 100 × 80 mm, plus shipping **[UNCONFIRMED: from memory; get a quote]** | 20–40 |
| ST-Link V2 clone + USB-UART adapter (reusable) | 3.5–4 |
| Multimeter, if you do not have one | 10–20 |

Not included: the battery, the charger and the cables.

**Class C (36–72 V)** costs at least 5–15 USD more: DC-rated fuses, and the
150 V front end it still needs (section 3, docs/07 B27). That front end is
not designed, so this figure is a guess.

**Perfboard build** (no PCB order): about 28–30 USD per unit with the
savings below. The LM5164 is then harder to hand-wire; the LM2596 module is
easier for classes A and B.

**Soldering the PCB.** The LM5164 has a thermal pad underneath. It is much
easier to solder with hot air or a hot plate than with an iron.

Cheaper still:
- leave out the MPU-6050 and use the 0.1 USD vibration switch;
- use the LM2596 module for classes A and B (but note its higher current
  draw);
- use one NTC (`set ntc2 0`).
