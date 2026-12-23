**English** | [简体中文](10_functions_explained.zh-CN.md)

# 10 — Every function: principle and facts

This chapter takes each function of Battery Guardian in turn and answers five
questions:

- **What:** what the function does, in plain words.
- **Principle:** why it works (the physics or the logic).
- **Facts:** the numbers the firmware uses, and where each number comes from.
- **Where:** the code and the circuit part.
- **Tested:** which PC tests check it, and what is still unconfirmed.

The numbers are copied from the code (`firmware/core/chem.c`,
`firmware/core/protect.c`, `firmware/app/app.c`) as of version 1.0.0. If
the code and this page ever disagree, the code is right and this page is
out of date.

**Source labels used below:**

| Label | Meaning |
|---|---|
| **[DS]** | From a datasheet or manufacturer document in `docs/datasheets/`; the § number points into [FACTS.md](datasheets/FACTS.md), which gives the page |
| **[CALC]** | Worked out from other facts; the calculation is shown |
| **[CHOICE]** | An engineering choice made for this project, with the reason |
| **[UNCONFIRMED]** | Not checked against a document or on real hardware; listed in [07_unconfirmed.md](07_unconfirmed.md) |

All voltages are **per cell**. The firmware multiplies by the cell count from
the DIP switch: a 12 V lead-acid battery has 6 cells, a "12 V" LiFePO4 pack
has 4, a 3S Li-ion pack has 3.

## Contents

1. [Basics that every function relies on](#1-basics-that-every-function-relies-on)
2. [Charging: when the switch closes and when it opens](#2-charging-when-the-switch-closes-and-when-it-opens)
3. [Voltage protection](#3-voltage-protection)
4. [Temperature protection](#4-temperature-protection)
5. [Current, charge and time protection](#5-current-charge-and-time-protection)
6. [Switch and sensor health](#6-switch-and-sensor-health)
7. [Weather and accident detection](#7-weather-and-accident-detection)
8. [Battery life and the load switch](#8-battery-life-and-the-load-switch)
9. [Alarm, button, LEDs and console](#9-alarm-button-leds-and-console)
10. [Memory, watchdog and start-up](#10-memory-watchdog-and-start-up)
11. [Values per chemistry](#11-values-per-chemistry)
12. [What has no dedicated test yet](#12-what-has-no-dedicated-test-yet)

---

## 1. Basics that every function relies on

### 1.1 The 100 ms protection cycle

- **What:** every 100 ms the firmware measures everything, decides whether
  the charger switch may be on, and sets the alarm and LEDs.
- **Principle:** a battery becomes dangerous over seconds to minutes, not
  microseconds, so ten decisions per second is fast enough. One fixed cycle
  also makes the behaviour easy to repeat exactly in a PC test.
- **Facts:**
  - Tick: 100 ms (`BG_TICK_MS`) [CHOICE].
  - The cycle has seven stages: derive values, check conditions, debounce
    and latch, charge state machine, load switch, statistics, alarm and LEDs.
  - Only integer maths is used. The STM32F103 has no floating-point unit,
    and integer results are identical on the PC and on the chip [CHOICE].
- **Where:** `protect_step()` in `firmware/core/protect.c`; called from
  `firmware/app/app.c`.
- **Tested:** every one of the 472 tests drives this cycle. After **every**
  step the test program checks rule R1 (the switch is never on while
  anything blocks it) and counts violations: currently 0.

### 1.2 Fault levels: INFO, HOLD, FAULT, DANGER

- **What:** every problem has a code (1–31) and one of four levels.
  - **INFO:** shown, nothing stops.
  - **HOLD:** charging pauses and resumes by itself when the condition goes
    away (for example "too cold").
  - **FAULT:** charging stops, the alarm chirps, and charging resumes when the
    condition is gone (some faults are held for a fixed time).
  - **DANGER:** charging stops, the alarm sounds, and the charger stays off
    until a person clears it, even after a power cut.
- **Principle:** a battery that was too cold is fine once it warms up. A
  battery that reached its maximum voltage or heated up fast may be damaged
  inside, and a person should look at it before it is charged again.
- **Facts:**
  - Each code must be present for a minimum time before it counts
    ("debounce"), typically 1–5 s. This ignores electrical noise and
    short spikes [CHOICE].
  - Codes 20–31 are DANGER. Their "latched" bits are written to flash at
    once, so a power cut does not clear them.
  - Most limits have hysteresis: the limit to go back to normal is a little
    lower than the limit to trip, so the state does not flicker [CHOICE].
- **Where:** table `k_f[]` and functions `debounce()` and `latch()` in
  `protect.c`.
- **Tested:** `test_overvoltage_latch`, `test_persist_latch` (the latch
  survives a simulated power cut).

### 1.3 Safety rules R1, R2, R3

- **What:** three rules that the code must never break.
  - **R1:** the charger switch is on only while charging (or in lead-acid
    float, or during a short "probe"), and **never** while any HOLD, FAULT or
    DANGER is active.
  - **R2:** a DANGER latch is cleared only by a long button press (or the
    `clear` command), and only if its cause has gone. Muting the alarm never
    clears it.
  - **R3:** unknown means unsafe. A missing temperature or a missing setting
    stops charging.
- **Principle:** a protection device must fail towards "off". If it does not
  know, it must not charge.
- **Facts:** R1 is checked twice in the code: inside the state machine, and
  again just before the switch output is set ("belt and braces").
- **Where:** comment at the top of `protect.c`; function `blocked()`.
- **Tested:** R1 after every step of every test (see 1.1).

### 1.4 Three independent protection layers

- **What:** the firmware is not the only thing between the charger and a
  fire. There are three layers:
  1. the charger itself, and for lithium packs the pack's own BMS;
  2. hardware in this circuit that works without the microcontroller: a 70 °C
     bimetal thermostat (KSD9700) and an over-voltage comparator (LM393 +
     TL431);
  3. the firmware.
- **Principle:** any one part can fail. A crashed microcontroller, a stuck
  MOSFET or a wrong setting must not be enough on its own to cause a fire.
- **Facts:**
  - If the microcontroller is unpowered, a 100 kΩ pull-down keeps the
    switch off.
  - If it hangs, the watchdog resets it (see 10.2), and start-up turns the
    switch off first.
  - The KSD9700 opens at 70 °C. Its tolerance is unknown, because no
    manufacturer datasheet was found [UNCONFIRMED, B6].
- **Where:** [04_hardware_guide.md](04_hardware_guide.md) §2, §4.5, §4.6.
- **Tested:** the firmware layer only. The hardware layers have never been
  built [UNCONFIRMED, B1].

### 1.5 Measurements

- **What:** the firmware reads six analog inputs: battery voltage, charger
  voltage, charge current, two battery temperatures and the water probe.
- **Principle:**
  - A voltage divider scales the battery voltage down to the 0–3.3 V range
    of the ADC (the analog-to-digital converter).
  - A small resistor (the shunt) in the charge path produces a tiny voltage
    proportional to the current; an amplifier (INA180) makes it large
    enough to measure.
  - A thermistor (NTC) changes its resistance with temperature; a table
    converts resistance to °C.
  - Each input is read 16 times and averaged, which reduces noise.
- **Facts:**
  - ADC: 12 bit, 0–4095 for 0–3.3 V.
  - Divider: 1:11 by default (100 kΩ / 10 kΩ); change it with `set vdiv`
    for higher voltage classes.
  - Shunt 5 mΩ, amplifier INA180**A2**, gain **50 V/V** [DS §7]. The
    INA180 output cannot go below ground, so it measures **one direction
    only** [DS §7]. Reverse current is therefore prevented, not measured
    (see 2.1).
  - NTC: 10 kΩ at 25 °C with a 10 kΩ pull-up. Above 4060 counts the wire is
    broken; below 60 counts it is shorted. Both are faults, never
    temperatures.
  - The STM32F103 ADC is specified only up to 50 kΩ source impedance
    [DS §1], which is why the board adds a hold capacitor on each
    divider.
- **Where:** `firmware/core/sense.c`, `hal_adc_read()` in the two ports;
  circuit in [04](04_hardware_guide.md) §4.3, §4.4, §4.7.
- **Tested:** `test_sense` (conversion maths), `test_sensors` (broken and
  shorted NTCs).

---

## 2. Charging: when the switch closes and when it opens

### 2.1 Charger check before the switch closes

- **What:** before it connects the charger to the battery, the firmware
  looks at the charger with the switch **open** and closes it only if the
  charger voltage is at least 95 % of the battery voltage.
- **Principle:** a charger lower than the battery (for example a 12 V charger
  on a 24 V battery) delivers nothing. Worse, a charger without an output
  diode would be fed **backwards** by the battery. The current sensor
  measures one direction only, so this reverse current would be invisible.
  It must be prevented before the switch closes.
- **Facts:**
  - Close only if charger ≥ 95 % of the battery voltage; 5 % is allowed
    for an uncalibrated charger divider [CHOICE].
  - The charger counts as "present" above 1 V and above half the battery
    voltage.
  - The charger is watched with the switch open for **2.5 s** before the
    first close. This gives the other "switch-open" checks time to debounce.
- **Where:** `protect_charger_ok()` and the `ST_IDLE` case of
  `charge_step()` in `protect.c`.
- **Tested:** `test_uncal_and_config`, `test_charger_removed`. No real
  charger has been connected yet [UNCONFIRMED, B14].

### 2.2 Charge state machine

- **What:** the device is always in one of five states.
  - **IDLE:** no charger, or waiting.
  - **CHARGING:** switch on.
  - **DONE:** the battery is full; waiting until it drops below the restart
    voltage.
  - **FLOAT:** lead-acid only; the battery is held at a lower float voltage.
  - **STOPPED:** a HOLD, FAULT or DANGER is active.
- **Principle:** the device does not make the charge current itself. It is a
  switch between a normal charger and the battery. It decides only **when**
  the charger may be connected.
- **Facts:** the diagram is in [03_firmware_guide.md](03_firmware_guide.md)
  §4.3.
- **Where:** `charge_step()` in `protect.c`.
- **Tested:** `test_li_full_taper`, `test_restart`, `test_lead_agm`,
  `test_nimh`, `test_charger_removed`.

### 2.3 End of charge (lithium and lead-acid)

- **What:** charging ends when the battery reaches its target voltage, or
  when the current has tapered off near the target.
- **Principle:** lithium and lead-acid batteries are charged "constant
  current, then constant voltage" (CC-CV). In the constant-voltage phase
  the current falls; when it is small, the battery is full.
- **Facts:**
  - Target reached for **3 s** → full.
  - Or current ≤ the end current (lithium **C/20**, lead-acid **C/50**) and
    the voltage within 50 mV (lithium) / 100 mV (lead-acid) of the target,
    for **10 s** → full.
    - "C" means the capacity in amperes: for a 10 Ah battery, C/20 = 0.5 A.
    - Panasonic NCR18650B uses 65 mA cut-off on a 3250 mAh cell (≈ C/50);
      Samsung 35E uses 0.02C [DS §14]. C/20 ends a little earlier, which is
      gentler on the cell [CHOICE].
  - If no current flows for **30 s**, the switch opens for 1 s to look at
    the charger. If the charger is still there but gives nothing, it has
    finished by itself, and the state becomes DONE.
- **Where:** `ST_CHARGING` case of `charge_step()`; targets from
  `chem_target_mv()` in `chem.c`.
- **Tested:** `test_li_full_taper`, `test_li_longlife`, `test_lead_agm`.

### 2.4 Temperature-compensated target voltage

- **What:**
  - **Lead-acid:** the target voltage goes down when the battery is warm and
    up when it is cold.
  - **Lithium:** the target is lowered by a fixed step when the battery is
    warm.
- **Principle:**
  - A lead-acid battery needs a lower voltage when warm; otherwise it gasses
    and dries out.
  - A warm lithium cell ages faster at high voltage, so it is charged a
    little less.
- **Facts:**
  - Lead-acid AGM and gel: **−4 mV/°C per cell**; flooded **−3 mV/°C per
    cell**, both around **20 °C**. Yuasa gives −3 (standby) and −4
    (cyclic) mV/°C/cell with a 20 °C centre point [DS §14].
  - The compensation is clamped to 0–40 °C. Outside that range the
    temperature limits stop charging anyway, and an unlimited slope would
    ask for dangerous voltages in deep cold [CHOICE].
  - Li-ion: −100 mV/cell above 40 °C; LiFePO4: −50 mV/cell [CHOICE].
  - The target is never closer than 10 mV to the over-voltage trip level.
- **Where:** `chem_target_mv()`, `chem_float_mv()`, `tcomp_mv()` in
  `chem.c`.
- **Tested:** `test_chem`, `test_lead_agm`.

### 2.5 Restart after a full charge

- **What:** after DONE, charging starts again only when the battery has
  dropped clearly below full.
- **Principle:** topping up after every small use adds stress for little
  gain, especially for lithium.
- **Facts:**
  - Wait at least **30 min** in DONE, then the voltage must stay below the
    restart level for **60 s**.
  - Restart levels: Li-ion 4.05 V (100 % mode) or 3.95 V (long-life);
    LiFePO4 3.35 / 3.30 V; lead-acid 2.10 V [CHOICE].
- **Where:** `ST_DONE` case of `charge_step()`.
- **Tested:** `test_restart`.

### 2.6 Lead-acid float

- **What:** after a full charge, a lead-acid battery is held at a lower
  "float" voltage instead of being left alone.
- **Principle:** a lead-acid battery left partly charged forms lead sulphate
  crystals (sulphation) and loses capacity. Float keeps it at 100 %.
- **Facts:**
  - AGM float **2.275 V/cell**, matching Yuasa NP (2.275 V/cell continuous;
    range 2.25–2.30) [DS §14].
  - Flooded 2.25 V/cell, gel 2.25 V/cell [CHOICE; no gel datasheet:
    UNCONFIRMED, C8].
  - The switch turns on below the float-restart level (AGM 2.20, flooded
    2.17, gel 2.18 V/cell) and off at the float voltage. Both levels are
    temperature-compensated.
  - Under a heavy load (below 2.10 V/cell for 60 s) a full charge starts
    again.
- **Where:** `ST_FLOAT` case of `charge_step()`.
- **Tested:** `test_lead_agm`.

### 2.7 NiMH end of charge: −ΔV and dT/dt

- **What:** a NiMH charge ends when the voltage dips slightly or the battery
  starts to warm up quickly.
- **Principle:** when a NiMH cell is full, the charging energy turns into
  heat. The cell warms up, and its voltage drops a little. Both are signs
  of "full". NiMH has no constant-voltage phase, so the taper method of 2.3
  does not work.
- **Facts:**
  - −ΔV: **10 mV per cell** below the session peak, for 5 s. Panasonic's cell
    chart shows "−dV = 10 mV" [DS §14]. Energizer gives 15 mV as an example,
    without saying per cell or per pack [DS §14].
  - dT/dt: **1.0 °C/min** above the air temperature. Both handbooks name the
    method but give **no number** [UNCONFIRMED, C6].
  - Neither check starts in the first **10 min**: a cold cell can show a
    small dip right at the start.
  - NiMH is never trickle-charged after DONE. Panasonic: "Trickle charging
    cannot be used with Ni-MH batteries" except special cells [DS §14].
- **Where:** `ST_CHARGING` case of `charge_step()`, `is_nimh()` branch.
- **Tested:** `test_nimh`.

### 2.8 Probe for "smart" chargers

- **What:** optional. Every N × 10 s the switch closes for up to 5 s to
  wake a charger that starts only when it sees a battery.
- **Principle:** some chargers measure the battery before they switch on. With
  the switch open they see 0 V and stay off, so nothing ever starts.
- **Facts:** off by default (`probe_s = 0`); turn it on with `set probe`. If
  current flows within the 5 s, a normal charge session starts. The probe is
  also blocked by any HOLD, FAULT or DANGER (rule R1).
- **Where:** `ST_IDLE` case of `charge_step()`.
- **Tested:** `test_probe`.

---

## 3. Voltage protection

### 3.1 Battery over-voltage (code 20, DANGER)

- **What:** if the battery voltage reaches the chemistry's maximum, the
  switch opens and the device latches DANGER.
- **Principle:**
  - A lithium cell above its maximum voltage starts to plate lithium metal
    and decompose its electrolyte. This is the first step towards thermal
    runaway ([02](02_battery_science.md) §1).
  - A lead-acid battery above its maximum voltage gasses heavily.
- **Facts:**
  - Trip levels per cell: Li-ion **4.25 V** (specs: charge to 4.20 V
    [DS §14]); LiFePO4 **3.75 V** (A123: charge to 3.6 V [DS §14]); AGM
    2.60, flooded 2.65, gel 2.50, NiMH 1.70 V [CHOICE: margin above the
    charge voltage].
  - Debounce 1 s.
  - The hardware comparator (LM393) trips independently, about **3 % higher**,
    in case the microcontroller is dead ([04](04_hardware_guide.md) §4.6).
    That trip is calculated as V_trip = 2.495 V × (1 + R_a / R_b) [CALC,
    TL431 reference DS §10]. It has no hysteresis [UNCONFIRMED, B13].
- **Where:** `conditions()` in `protect.c`; circuit U5/U6.
- **Tested:** `test_overvoltage_latch`.

### 3.2 Charger voltage too high (code 5, FAULT)

- **What:** if the charger voltage (seen with the switch open) is far above
  what this battery may ever reach, the switch stays open.
- **Principle:** the wrong charger (for example a 24 V charger on a 12 V
  battery) would push the battery over its limit within minutes. It is
  better never to connect it.
- **Facts:**
  - Trip above **115 %** of cells × maximum voltage; back to normal below
    **110 %** [CHOICE]. Many chargers show a higher open-circuit voltage than
    their charge voltage, hence the margin.
  - Debounce 1 s; checked only after the switch has been open for 1 s.
- **Where:** `conditions()` in `protect.c`.
- **Tested:** `test_uncal_and_config`.

### 3.3 Deep-discharged lithium (code 31, DANGER)

- **What:** if a lithium cell is below its deep-discharge voltage, the
  device refuses to charge it until a person has looked at it.
- **Principle:** a lithium cell left far below its minimum voltage can grow
  copper "dendrites" inside. Charging it normally could cause an internal
  short circuit.
- **Facts:**
  - Li-ion and LiFePO4: below **2.0 V/cell** [CHOICE: Samsung 35E's discharge
    cut-off is 2.65 V, Panasonic's test cut-off 2.50 V; DS §14].
  - Debounce 5 s.
  - When a person clears it with a long press, the battery may be charged,
    but **only at the pre-charge current** (see 5.3).
- **Where:** `conditions()` and `protect_clear()` in `protect.c`.
- **Tested:** `test_deep`.

### 3.4 Setting does not fit the battery (code 1, FAULT)

- **What:** if the measured voltage is impossible for the chosen chemistry
  and cell count, charging is refused.
- **Principle:** a wrong DIP setting is the most likely user error. A 12 V
  lead-acid battery set as "6 cells Li-ion" would be charged to 25 V.
- **Facts:**
  - "Impossible" means below the plausibility minimum: Li-ion and LiFePO4
    1.0 V/cell, lead-acid 1.5 V/cell, NiMH 0.5 V/cell [CHOICE].
  - The DIP setting must also be valid: 1–63 cells and a known chemistry.
  - **What it cannot catch:** too **few** cells set. A 24 V battery set as
    12 V reads as over-voltage (code 20), which still stops charging.
- **Where:** `conditions()` in `protect.c`; DIP decoding in `app.c`.
- **Tested:** `test_uncal_and_config`.

---

## 4. Temperature protection

### 4.1 Too cold to charge (code 6, HOLD)

- **What:** below the minimum charge temperature, charging pauses.
- **Principle:** charging a lithium cell below 0 °C plates metallic lithium
  on the anode instead of storing it inside. The damage is permanent and
  can later cause an internal short.
- **Facts:**
  - Lithium and NiMH: below **0 °C**; resume above 2 °C. Panasonic NCR18650B
    and Samsung 35E both give **charge 0 to 45 °C** [DS §14].
  - Lead-acid: below **−15 °C**. Yuasa NP: charge −15 to 50 °C [DS §14].
    Panasonic is stricter, 0–40 °C [DS §14].
  - The **coldest** of the two battery sensors is used.
- **Where:** `conditions()` in `protect.c`.
- **Tested:** `test_cold_hot`.

### 4.2 Reduced current when cool (code 9, FAULT)

- **What:** between 0 °C and 10 °C a lithium battery may be charged, but only
  slowly. If the charger is too strong, the switch opens for 10 min.
- **Principle:** lithium plating starts gradually as the temperature drops.
  A lower current reduces it.
- **Facts:**
  - Li-ion: below **10 °C**, at most **0.25 C**. Panasonic NCR18650B: "At
    temperatures below 10 °C, charge at a 0.25C rate" [DS §14].
  - LiFePO4 0.2 C, NiMH 0.3 C [CHOICE].
  - Trip at the limit +10 %, for 3 s; held for 10 min.
  - The device cannot reduce the current itself. It can only open the switch,
    so a charger that is too strong for winter is stopped.
- **Where:** `conditions()` and `protect_imax_ma()` in `protect.c`.
- **Tested:** `test_cold_hot`.

### 4.3 Too warm to charge (code 7, HOLD)

- **What:** above the maximum charge temperature, charging pauses.
- **Principle:** heat speeds up every ageing reaction in a battery, and
  charging adds heat.
- **Facts:**
  - All chemistries: above **45 °C**; resume below 42 °C.
  - Lithium specs give 45 °C [DS §14]. For lead-acid, Yuasa allows 50 °C
    and Panasonic 40 °C [DS §14]; 45 °C is in between [CHOICE].
  - The **hottest** of the two battery sensors is used.
- **Where:** `conditions()` in `protect.c`.
- **Tested:** `test_cold_hot`.

### 4.4 Over-temperature (code 21, DANGER)

- **What:** if the battery reaches a critical temperature, DANGER is latched,
  even when it is not charging.
- **Principle:** a battery this hot is outside every specification and may
  be close to thermal runaway.
- **Facts:**
  - Lithium (Li-ion, LiFePO4): **60 °C**, the top of the discharge range in
    both lithium specs [DS §14].
  - Lead-acid and NiMH: **55 °C** [CHOICE: Yuasa allows 50 °C charging,
    60 °C discharging].
  - Debounce 1 s.
  - The KSD9700 thermostat cuts the switch drive in hardware at 70 °C (1.4).
- **Where:** `conditions()` in `protect.c`.
- **Tested:** `test_cold_hot`.

### 4.5 Battery heating faster than the air (code 22, DANGER)

- **What:** if the battery warms up much faster than the air around it,
  DANGER is latched.
- **Principle:** a healthy battery charged at a normal rate warms up slowly.
  A fast rise is an early sign of an internal short or of the start of
  thermal runaway, and it often comes **before** the temperature itself is
  high. Subtracting the air temperature rise means sunshine or a warm room
  does not trigger it.
- **Facts:**
  - The battery rise minus the air rise is measured over **60 s** (one
    sample every 10 s). DANGER at **≥ 1.0 °C/min** for 30 s for lithium
    and lead-acid, and **3.0 °C/min** for NiMH, which warms up normally at
    the end of a charge [CHOICE; UNCONFIRMED, C6].
  - Without the air sensor, the battery rise alone is used (stricter).
- **Where:** `derive()` and `conditions()` in `protect.c`.
- **Tested:** `test_dtdt`.

### 4.6 Lead-acid may be frozen (code 11, HOLD)

- **What:** a lead-acid battery that is cold **and** discharged is not
  charged until it has warmed above 0 °C.
- **Principle:** the electrolyte of a discharged lead-acid battery is mostly
  water and freezes near 0 °C. Charging a frozen battery can crack the case
  or warp the plates.
- **Facts:**
  - Trip when the battery is below **−10 °C** and below **2.0 V/cell**, judged
    with the switch open. Stays active until the battery is above **0 °C**.
  - Yuasa: a discharged battery freezes at 27 °F (−3 °C) (p.24) or "as high
    as 32 °F (0 °C)" (p.7); a full one at about −59 °C [DS §14].
- **Where:** `conditions()` in `protect.c`.
- **Tested:** `test_frozen`.

---

## 5. Current, charge and time protection

### 5.1 Charge current too high (code 10, FAULT; code 29, DANGER)

- **What:** if the charger pushes more current than the battery should take,
  the switch opens for 1 min. The third time within one hour, DANGER is
  latched.
- **Principle:** too much current heats the battery and, for lithium, causes
  plating. A charger that does this again and again is unsuitable or faulty.
- **Facts:**
  - Limits: Li-ion **0.5 C**; both cell specs give 0.5 C as the standard
    charge, and Samsung's 2 A maximum is "not for cycle life" [DS §14].
  - LiFePO4 **1 C** (A123: 2.5 A on a 2.5 Ah cell [DS §14]).
  - Lead-acid 0.25 C (gel 0.2 C). Yuasa: "limited to 0.25CA" [DS §14].
  - NiMH 1 C (Panasonic: −ΔV and dT/dt methods at 0.5–1 It [DS §14]).
  - A fixed limit can be set with `set imax`.
  - Trip at the limit **+10 %** for 2 s; held for 1 min.
  - **3 times within 1 hour** → code 29 (DANGER) [CHOICE].
- **Where:** `conditions()`, `debounce()`, `protect_imax_ma()` in
  `protect.c`.
- **Tested:** `test_repeat_oc`.

### 5.2 Too much charge in (code 26, DANGER)

- **What:** the firmware counts the charge that goes into the battery
  (current × time). If one session puts in clearly more than the battery can
  hold, DANGER is latched.
- **Principle:** a healthy battery cannot store more than about 105 % of its
  capacity. If current keeps flowing beyond that, the energy is turning into
  heat or gas inside: a damaged cell, or a voltage sensor that reads too low.
- **Facts:**
  - Lithium **130 %** of the rated capacity; lead-acid and NiMH **150 %**
    [CHOICE: the margin allows for a wrong capacity setting and for
    lead-acid charge losses].
  - The capacity must be entered (`set cap`); without it charging is refused
    (see 9.4).
- **Where:** coulomb counting in `protect_step()`, check in `conditions()`.
- **Tested:** `test_overcharge`.

### 5.3 Too much current into an empty lithium cell (code 17, FAULT)

- **What:** while a lithium cell is below its pre-charge voltage, only a small
  current is allowed.
- **Principle:** a deeply discharged cell must first be brought up gently.
  Its protective layer on the anode may be damaged, and full current could
  heat it locally.
- **Facts:**
  - Below **3.0 V/cell** (Li-ion) or **2.5 V/cell** (LiFePO4), at most
    **0.1 C** [CHOICE].
  - Trip at +10 % for 3 s; held for 10 min.
- **Where:** `conditions()` in `protect.c`.
- **Tested:** `test_deep`.

### 5.4 Charge longer than 24 hours (code 27, DANGER)

- **What:** if one charge session lasts longer than 24 h, DANGER is
  latched.
- **Principle:** any normal charge finishes well within a day. A session that
  never ends means the end-of-charge detection has failed.
- **Facts:** 24 h for all chemistries. Panasonic VRLA: "do not charge for
  24 h or longer" in cyclic use, and use a charging timer [DS §14].
- **Where:** `conditions()` in `protect.c`.
- **Tested:** no dedicated test yet (see section 12).

---

## 6. Switch and sensor health

### 6.1 Switch stuck on (code 28, DANGER)

- **What:** if current flows into the battery although the switch is off,
  DANGER is latched, and the alarm says "SWITCH STUCK ON - UNPLUG CHARGER".
- **Principle:** MOSFETs usually fail as a **short circuit**. The device then
  cannot stop the charger, so the only thing left is to tell a person loudly.
- **Facts:**
  - Current above **C/50** (at least 100 mA) with the switch off for 1 s,
    for 3 s.
- **Where:** `conditions()` in `protect.c`.
- **Tested:** `test_switch_stuck`.

### 6.2 Hardware cut-off open (code 13, INFO)

- **What:** if the switch is commanded on but no current flows although the
  charger is clearly higher than the battery, the device shows this as
  information.
- **Principle:** the KSD9700 thermostat or the LM393 comparator (1.4) can
  open the switch without the microcontroller. While they do, the firmware
  waits and does not fight them.
- **Facts:** switch on for more than 5 s, current below 30 mA, and charger more
  than 0.5 V above the battery, for 10 s.
- **Where:** `conditions()` and `ST_CHARGING` in `protect.c`.
- **Tested:** no dedicated test yet (see section 12).

### 6.3 Battery temperature sensors (codes 3, 4, 18)

- **What:**
  - A broken or shorted sensor 1 stops charging (code 3).
  - Sensor 2 is optional (code 4).
  - If the two sensors differ a lot, a hot spot is reported (code 18).
- **Principle:** rule R3: without a temperature, every temperature protection
  above is blind. Two sensors on different cells can find one cell that
  heats up alone.
- **Facts:**
  - Broken means ADC > 4060 (colder than about −55 °C); shorted means < 60
    (hotter than about 150 °C). Debounce 0.5 s.
  - Sensor 2 has three modes: not fitted, required, or auto. Auto, the
    default, raises code 4 only if the sensor worked once since power-up and
    is then lost.
  - Hot spot: difference above **15 °C**, cleared below 12 °C, for 5 s
    [CHOICE].
  - The Vishay NTCLE100E3 runs from −40 to +125 °C and has a 15 s thermal
    time constant [DS §12]. Its coating "has no specified insulation
    properties", so it must be insulated from battery terminals [DS §12].
- **Where:** `sense_ntc_dc()` in `sense.c`; `conditions()` in `protect.c`.
- **Tested:** `test_sensors` (codes 3 and 4). Hot spot has no dedicated test
  (section 12).

### 6.4 Air and motion sensor missing (code 19, INFO)

- **What:** if the BME280 (air) does not answer, this is shown as
  information. Charging continues.
- **Principle:** the air sensor improves several checks but is not needed for
  the basic protection. Without it, the rate-of-rise check (4.5) is
  stricter, and the pressure, ambient and condensation checks are off.
- **Facts:** debounce 5 s. The BME280 is identified by chip ID **0x60**. A
  BMP280 (0x58) has no humidity sensor, so the condensation check is off
  [DS §5].
- **Where:** `app.c`, `firmware/drivers/bme280.c`.
- **Tested:** `test_bme280_math` (driver maths); the "missing" path has no
  dedicated test (section 12).

---

## 7. Weather and accident detection

### 7.1 Enclosure air too hot or too cold (code 8, HOLD)

- **What:** if the air inside the box is outside −30…+50 °C, charging pauses.
- **Principle:** the electronics have their own limits. The STM32F103
  (suffix 6) is specified for −40 to 85 °C [DS §1], but the battery sensors
  and wiring may be cooler or hotter than the electronics.
- **Facts:** trip above **50 °C** or below **−30 °C**; clear below 47 °C /
  above −27 °C; debounce 5 s [CHOICE]. The BME280 works from −40 to
  +85 °C [DS §5].
- **Where:** `conditions()` in `protect.c`.
- **Tested:** no dedicated test yet (section 12).

### 7.2 Condensation risk (code 12, INFO)

- **What:** if the battery is colder than the dew point of the air plus 2 °C,
  water may condense on it. This is shown as information.
- **Principle:** warm humid air on a cold battery leaves water on the
  terminals, which causes corrosion and leakage currents.
- **Facts:**
  - Dew point by the Magnus formula (b = 17.62, c = 243.12 °C).
  - Margin 2 °C, debounce 10 s [CHOICE].
  - BME280 humidity accuracy **±3 %RH** (20–80 %RH), and it is specified only
    for a **non-condensing** environment [DS §5].
- **Where:** `sense_dewpoint_dc()` in `sense.c`; `conditions()`.
- **Tested:** `test_sense` (dew-point maths). The alarm itself has no
  dedicated test (section 12).

### 7.3 Impact, drop and vibration (codes 15 and 23)

- **What:** a strong impact or a fall is detected.
  - **Lithium:** DANGER, latched (code 23).
  - **Other chemistries:** FAULT, held for 10 min (code 15).
  - The separate vibration switch always gives code 15.
- **Principle:** a dropped lithium cell can have an internal short that shows
  up only later, while charging. Lead-acid and NiMH are much less sensitive.
- **Facts:**
  - Accelerometer MPU-6050 at ±16 g range (2048 LSB/g) [DS §6].
  - Impact: more than **2.5 g** above gravity [CHOICE, `set shock`]. The
    sensor's 94 Hz filter and 50 Hz sampling see only part of a hard
    impact, so the threshold is modest.
  - Free fall: below **0.3 g** for **150 ms**. A fall of only 11 cm already
    lasts 150 ms [CALC: t = √(2h/g)], and is easier to catch than the
    impact itself.
  - Vibration switch: 3 or more pulses within one 100 ms cycle; each pulse is
    debounced 5 ms.
- **Where:** `firmware/core/motion.c`; `conditions()` in `protect.c`.
- **Tested:** `test_motion`, `test_env_dangers`.

### 7.4 Tipped over (code 24, DANGER, flooded lead-acid only)

- **What:** if a flooded lead-acid battery tilts by more than 45°, DANGER is
  latched.
- **Principle:** a flooded battery has liquid acid and open vents. Tipped
  over, it leaks sulphuric acid. Sealed AGM and gel batteries may lie on
  their side, so for them this check is off.
- **Facts:**
  - The "up" direction is learned at power-up (average of 25 samples =
    0.5 s).
  - Tilt is measured only when the battery is roughly at rest (0.8–1.2 g).
  - Trip at **45°** [CHOICE, `set tilt`], for 5 s.
- **Where:** `motion.c`; `conditions()` in `protect.c`.
- **Tested:** `test_env_dangers` (flooded trips; AGM does not).

### 7.5 Water in the box (code 25, DANGER)

- **What:** if the water probe at the bottom of the box gets wet, DANGER is
  latched.
- **Principle:** water bridges battery terminals and wiring. With a
  high-voltage pack this causes electrolysis, corrosion and, with salt water,
  real short circuits.
- **Facts:**
  - Two bare contacts with a 1 MΩ pull-up. Wet means the reading is below
    **500 ‰** of full scale, which is a water resistance below about
    1 MΩ [CALC].
  - Debounce 2 s.
  - Very clean water (melted snow) conducts poorly and may not be detected
    [UNCONFIRMED, B9].
- **Where:** `sense_water_pm()` in `sense.c`; circuit
  [04](04_hardware_guide.md) §4.9.
- **Tested:** `test_env_dangers`, `test_app`, `test_persist_latch`.

### 7.6 Pressure rise and venting (codes 16 and 30)

- **What:**
  - A fast pressure rise in the closed box is a FAULT, held for 10 min
    (code 16).
  - The same rise together with a battery heating up is DANGER, latched
    (code 30, "cell venting suspected").
- **Principle:**
  - Weather changes the air pressure slowly, a few hPa per hour.
  - A cell that vents gas into a closed box raises it within seconds.
  - Gas plus heat is the typical start of a lithium failure.
- **Facts:**
  - Rise of at least **300 Pa (3 hPa) within 60 s** [CHOICE, `set press`];
    with a rate of rise of at least **0.3 °C/min** → venting.
  - The BME280 measures 300–1100 hPa [DS §5].
  - A breather membrane in the box lets pressure escape slowly. Whether a real
    venting cell is still detected through it has not been tested
    [UNCONFIRMED, B10].
- **Where:** `derive()` and `conditions()` in `protect.c`.
- **Tested:** `test_env_dangers`.

---

## 8. Battery life and the load switch

### 8.1 Long-life mode (DIP switch 10)

- **What:** lithium batteries are charged to a slightly lower voltage, which
  makes them last more cycles. It is on by default.
- **Principle:** a lithium cell held at 100 % (4.20 V) ages faster: high
  voltage speeds up the side reactions at both electrodes. Stopping at about
  90 % reduces this a lot for little loss of capacity.
- **Facts:**
  - Li-ion **4.10 V/cell** instead of 4.20; LiFePO4 **3.45 V/cell** instead
    of 3.60. This is common practice, not a datasheet value [CHOICE;
    the capacity percentage is UNCONFIRMED, C7].
  - Lead-acid always charges fully: a partly charged lead-acid battery
    sulphates (see 2.6). For lead-acid the long-life switch changes nothing.
- **Where:** `chem_target_mv()`, `chem_restart_mv()` in `chem.c`; DIP
  decoding in `app.c`.
- **Tested:** `test_li_longlife`.

### 8.2 Load disconnect (code 14, INFO)

- **What:** an optional second switch cuts the load (lights, inverter) when
  the battery is empty, and reconnects it after recovery.
- **Principle:** deep discharge damages both lithium (copper dissolution) and
  lead-acid (sulphation). Cutting the load in time protects the battery.
- **Facts:**
  - Cut at the cut-off voltage for **10 s**: Li-ion 3.0, LiFePO4 2.8,
    lead-acid 1.94, NiMH 1.0 V/cell.
  - Reconnect above 3.4 / 3.2 / 2.10 / 1.2 V/cell for **30 s**, or when
    charging current flows.
  - It also cuts the load on over-temperature and on venting. That is the
    default (`set loadcut`); cutting on water is optional.
- **Where:** `load_step()` in `protect.c`; load switch on PB13
  ([04](04_hardware_guide.md) §4.11).
- **Tested:** `test_load_cut`.

### 8.3 Life statistics

- **What:** the device records operating minutes, sessions, completed
  charges, Ah charged, minutes hot / cold / at full, temperature extremes,
  deep-discharge events, a count per fault code and the last events.
- **Principle:** these numbers show whether a battery is treated well (few
  hot minutes, few empty events) and help find the cause after a problem.
- **Facts:** "hot" means above 40 °C and "cold" means below 0 °C [CHOICE].
  Show them with `stats` and `log`.
- **Where:** `stats_step()` and `log_event()` in `protect.c`.
- **Tested:** `test_app`, `test_storage`.

---

## 9. Alarm, button, LEDs and console

### 9.1 Alarm and mute

- **What:**
  - **DANGER:** the buzzer beeps 0.5 s on, 0.5 s off.
  - **FAULT:** one short chirp every 2 s.
  - A short press mutes it, but **the charger stays off**.
- **Principle:** a person must notice a danger, but an alarm that cannot be
  silenced gets disconnected. Muting therefore silences the sound only and
  never changes what the protection does (rule R2).
- **Facts:**
  - A **new** fault after muting sounds the alarm again.
  - Optional reminder: a muted DANGER chirps every N minutes (`set remind`;
    off by default).
- **Where:** `outputs()`, `evaluate_worst()`, `protect_mute()` in
  `protect.c`.
- **Tested:** `test_mute_rearm`.

### 9.2 Clearing a DANGER (long press)

- **What:** a 3 s button press (or `clear`) unlatches every DANGER whose cause
  has gone.
- **Principle:** a person has seen the problem and taken responsibility. The
  device still checks that the cause is really gone.
- **Facts:**
  - Long press: **3 s**. A short press is at least 30 ms (button debounce).
  - Nothing is cleared while the battery is above its maximum charge
    temperature.
  - Deep discharge (3.3) is the exception: clearing it means "I accept this
    battery", and it is then charged only at pre-charge current.
- **Where:** `protect_clear()` in `protect.c`; button logic in `app.c`.
- **Tested:** `test_overvoltage_latch`, `test_deep`, `test_persist_latch`.

### 9.3 LED codes

- **What:**
  - **Red LED:** blinks the code of the worst active problem (tens as long
    flashes, units as short flashes, then a pause).
  - **Green LED:** shows the charge state.
- **Principle:** the device must be usable without a computer, so the code
  can be read in the field and looked up in the user manual.
- **Facts:**
  - Long flash 600 ms, short flash 150 ms, pause 2 s. Example: code 21 =
    2 long + 1 short.
  - Green: on while charging, slow blink when full or in float, a short flash
    every 3 s when idle.
- **Where:** `blink_code()` and `outputs()` in `protect.c`; code list in
  [05_user_manual.md](05_user_manual.md).
- **Tested:** indirectly, through the output checks in many tests.

### 9.4 Commissioning (code 2, HOLD)

- **What:** a new device refuses to charge until its voltage reading is
  calibrated (`cal v`) and the battery capacity is entered (`set cap`).
- **Principle:** rule R3 again. An uncalibrated divider can be several percent
  off, which matters near 4.20 V. Without the capacity, none of the current
  limits or the charge counter mean anything.
- **Facts:** checked from the first cycle, with no delay.
- **Where:** `conditions()` in `protect.c`; `cmd_cal()` in
  `firmware/app/cli.c`.
- **Tested:** `test_uncal_and_config`, `test_app`.

### 9.5 Serial console

- **What:** a text console (115200 baud) to see the state, change settings and
  read the log.
- **Principle:** everything that the DIP switch cannot set (capacity,
  calibration, thresholds, custom chemistry) is set here, and saved in flash.
- **Facts:** commands `help`, `status`, `stats`, `log`, `cfg`, `raw`, `set`,
  `cal`, `mute`, `clear`, `defaults`, `erase yes`.
  [05_user_manual.md](05_user_manual.md) lists every setting.
- **Where:** `firmware/app/cli.c`; UART in the ports.
- **Tested:** `test_app` (through a simulated serial line).

---

## 10. Memory, watchdog and start-up

### 10.1 Settings and statistics in flash

- **What:** settings, statistics and DANGER latches are saved in the
  microcontroller's flash and survive power loss.
- **Principle:**
  - Flash can be erased only in large blocks, and only a limited number of
    times. Records are therefore appended one after another into one bank.
  - When the bank is full, the newest records are copied to the second bank,
    and only then is the old bank erased (a "ping-pong" scheme).
  - Each record has a sequence number and a checksum. After a power cut in
    the middle of a write, the last complete record is used.
- **Facts:**
  - Records of 256 bytes with a CRC-16-CCITT checksum.
  - F103: two banks of 2 KB at the end of the 64 KB flash; F429: two 128 KB
    sectors.
  - Flash endurance: at least **10 000 erase cycles** (F103) [DS §1].
  - Statistics are saved at most every 10 min and at least every 6 h. A new
    DANGER latch is saved at once.
  - Flash erase on real chips has not been timed [UNCONFIRMED, C4].
- **Where:** `firmware/core/storage.c`; `hal_flash_*()` in the ports.
- **Tested:** `test_storage` (including a simulated power cut during a write),
  `test_persist_latch`.

### 10.2 Watchdog

- **What:** if the firmware ever stops running, a hardware timer resets the
  microcontroller.
- **Principle:** a program can hang (a bug, an electrical disturbance). The
  watchdog runs from its own oscillator and resets the chip if it is not
  "kicked" in time. Start-up then turns the switch off first.
- **Facts:**
  - F103: prescaler /64, reload 1250 → 2.0 s at 40 kHz. The LSI is 30–60 kHz
    [DS §1], so **1.3–2.7 s** [CALC].
  - F429: /64, reload 4000 → 8 s at 32 kHz. The LSI is 17–47 kHz [DS §4a],
    so **5.4–15 s** [CALC].
  - Not measured [UNCONFIRMED, C5].
- **Where:** `iwdg_init()` in the two ports.
- **Tested:** not testable on the PC.

### 10.3 Start-up

- **What:** at power-up the firmware turns every output off, reads the DIP
  switch, loads the settings and the latches, and measures the
  current-sensor zero.
- **Principle:** the outputs are made safe **before** anything else runs. A
  DANGER from before the power cut is restored before the first decision.
- **Facts:**
  - The current-sensor zero is the average of 8 readings. If it reads more
    than about 160 mV, current may already be flowing, so no zero is taken.
  - The DIP switch is read only at power-up.
- **Where:** `hal_init()` in the ports; `app_init()` in `app.c`.
- **Tested:** `test_app`, `test_persist_latch`.

---

## 11. Values per chemistry

All voltages are per cell. Temperatures are battery temperatures. "C" is the
capacity in amperes. Sources for each value are given in
[02_battery_science.md](02_battery_science.md) §3 and in the sections above.

| Value | Li-ion | LiFePO4 | Lead AGM | Lead flooded | Lead gel | NiMH | LTO* |
|---|---|---|---|---|---|---|---|
| Full charge (100 % mode) | 4.20 V | 3.60 V | 2.45 V | 2.45 V | 2.35 V | 1.60 V | 2.80 V |
| Long-life target | 4.10 V | 3.45 V | (full) | (full) | (full) | (full) | 2.70 V |
| Over-voltage DANGER | 4.25 V | 3.75 V | 2.60 V | 2.65 V | 2.50 V | 1.70 V | 2.90 V |
| Float | — | — | 2.275 V | 2.25 V | 2.25 V | — | — |
| Temperature compensation | — | — | −4 mV/°C | −3 mV/°C | −4 mV/°C | — | — |
| Deep-discharge DANGER | 2.0 V | 2.0 V | — | — | — | — | 1.5 V |
| Load cut-off / reconnect | 3.0 / 3.4 V | 2.8 / 3.2 V | 1.94 / 2.10 V | 1.94 / 2.10 V | 1.94 / 2.10 V | 1.0 / 1.2 V | 1.8 / 2.2 V |
| Charge temperature | 0…45 °C | 0…45 °C | −15…45 °C | −15…45 °C | −15…45 °C | 0…45 °C | −20…55 °C |
| Over-temperature DANGER | 60 °C | 60 °C | 55 °C | 55 °C | 55 °C | 55 °C | 65 °C |
| Max charge current | 0.5 C | 1 C | 0.25 C | 0.25 C | 0.2 C | 1 C | 1 C |
| Charge limit (Ah counter) | 130 % | 130 % | 150 % | 150 % | 150 % | 150 % | 130 % |
| Heating-rate DANGER | 1.0 °C/min | 1.0 °C/min | 1.0 °C/min | 1.0 °C/min | 1.0 °C/min | 3.0 °C/min | 1.0 °C/min |

\* LTO values are **not verified**: no LTO datasheet is in the folder
[UNCONFIRMED, C9]. Use the custom chemistry (`set chem 7`) with the values
from your own battery's datasheet whenever it says something different. The
datasheet always wins.

---

## 12. What has no dedicated test yet

These functions are in the code and are covered by the R1 check like
everything else, but no test drives them on purpose yet:

| Function | Code | Section |
|---|---|---|
| Charge longer than 24 h | 27 | 5.4 |
| Hardware cut-off open | 13 | 6.2 |
| Hot spot between the two sensors | 18 | 6.3 |
| Air and motion sensor missing | 19 | 6.4 |
| Enclosure air too hot or cold | 8 | 7.1 |
| Condensation alarm (the dew-point maths is tested) | 12 | 7.2 |

Everything in this chapter has been tested **only on the PC**. The firmware
has never run on a real board, and the circuit has never been built
([07_unconfirmed.md](07_unconfirmed.md) B1, C1).
