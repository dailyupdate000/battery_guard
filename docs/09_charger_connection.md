**English** | [简体中文](09_charger_connection.zh-CN.md)

# 09 — Connecting to real chargers: safety, compatibility and ease of use

This chapter answers three practical questions:
1. Where exactly does Battery Guardian go between charger and battery, and
   which wiring mistakes are dangerous?
2. Which real chargers work with it, which need a setting, and which must not
   be used with it?
3. How easy is it to use in practice, and what still needs a technician?

Items marked **[UNCONFIRMED]** have not been tried with real chargers. They
are also listed in [07_unconfirmed.md](07_unconfirmed.md).

---

## 1. Where the guardian goes

### 1.1 Correct position

![Installation wiring: charger, guardian, battery, loads, sensor cable; wiring mistakes to avoid](images/08_installation_wiring.svg)

```
 mains ──► CHARGER ──► (+)──F1──[ Battery Guardian switch ]──F2──(+) BATTERY
                       (−)──────[ shunt ]────────────────────────(−) BATTERY
                                                                  │
                                         LOADS (lamp, inverter) ──┘ connected at the
                                                                    BATTERY terminals
```

The rules:
- **The charger's two wires go only to the guardian's CHARGER connector.**
  Nothing else connects to the charger output.
- **Loads connect at the battery side**, or at the optional LOAD output
  (PB13 load switch). A load connected on the charger side loses its supply
  every time the guardian opens the switch.
- **There must be exactly one connection between charger "−" and battery
  "−": through the shunt.** Any second path bypasses the shunt (see 1.3).
- Fuse F2 sits **at the battery terminal**. It protects the wire against a
  short circuit. Fuse F1 protects the charger lead.

### 1.2 Connection order

| Step | Do | Why |
|---|---|---|
| 1 | Connect the **battery** to the guardian (charger unplugged) | The device starts up and measures the battery before any charger is present |
| 2 | Wait about 2 s, until the green LED gives a short flash every 3 s (IDLE) | Start-up, sensor check, current-sensor zero |
| 3 | Plug the charger output into the guardian | The switch is **open**, so the plug carries no battery voltage: **no spark at the plug**. This matters for lead-acid batteries, which give off hydrogen. |
| 4 | Switch the charger on at the mains | The guardian looks at the charger with the switch open for 2.5 s, then closes it if everything is right |
| To finish | Switch the charger off at the mains, then unplug it | Unplugging under current makes a small spark; the guardian cannot prevent that |

### 1.3 Dangerous wiring mistakes

| Mistake | What happens | How to avoid it |
|---|---|---|
| Charger "+" and "−" swapped | The open switch blocks the charger, but D1 and the INA180 see reverse voltage ([04](04_hardware_guide.md) §4.1) | Keyed connectors (XT60, Anderson SB50) |
| Battery swapped | D2 blocks the supply and the open switch blocks the power path, but the dividers and the INA180 see reverse voltage. The full effect has not been analysed **[UNCONFIRMED]**. | Keyed connector on the battery lead; red/black wire colours; F2 at the battery |
| **Second "−" path** (charger "−" joined to battery "−" elsewhere: vehicle chassis, a shared bus bar, an earthed charger output plus an earthed laptop on the console) | Part or all of the current bypasses the shunt. **The charger is still switched correctly** (the switch is in the "+" line), but current, Ah, over-current and "switch stuck" checks see too little current. A typical sign is that charging always ends after about 30 s with DONE. | One "−" path only. During commissioning compare `status` current with a clamp meter (`cal i`). Use a laptop running on its battery, or an isolated USB-UART adapter, when the console is connected while charging. |
| Load on the charger side | The load drops out whenever the switch opens | Loads on the battery side |
| Fuse far from the battery | A short in the wire is not protected | F2 within about 20 cm of the battery terminal |
| Box with a lead-acid battery inside, no vent | Hydrogen collects | Lead-acid batteries stay outside the electronics box, or the box is vented to the outside ([01](01_overview_and_safety.md)) |

---

## 2. How the guardian and the charger work together

The guardian is **not a charger**. It is a supervised switch. The charger
still decides the current and the voltage; the guardian decides **whether**
the charger may be connected at all.

```
 charger plugged in
      │  switch OPEN, look at charger voltage for 2.5 s
      │    - above the battery maximum + 15 %  → FAULT 5 "charger voltage too high", switch stays open
      │    - below 95 % of the battery voltage → switch stays open (wrong charger), console NOTE
      ▼
 switch CLOSED → the charger works normally (CC, then CV)
      │  every 100 ms: voltage, temperatures, current, Ah, timer, sensors
      ▼
 battery reaches the guardian's target (e.g. 4.10 V/cell long-life)  → switch OPEN → DONE
 or current tapers below C/20 near the target                       → switch OPEN → DONE
 or the charger stops by itself (no current for 30 s)                → open 1 s, look → DONE or IDLE
 or any danger                                                       → switch OPEN → alarm
```

What the user sees on the **charger**:
- When the guardian opens the switch, the charger suddenly sees **no
  battery**. Depending on the model it shows "full", "no battery", an error
  LED, or nothing.
- When the guardian closes the switch again (restart, float), many smart
  chargers **start their cycle from the beginning**.
- This is normal. **The guardian's LEDs are the ones to trust.** Write this
  on the label (section 6).

**Back-feeding protection.**
- Before closing the switch, the guardian checks that the charger voltage,
  measured with the switch open, is **at least 95 % of the battery
  voltage**. The firmware function is `protect_charger_ok`.
- Without this check, a wrong charger with a lower voltage (for example a
  12 V charger on a 24 V battery) would be **fed backwards** by the battery.
  The INA180 measures one direction only, so the firmware could not see that
  current.
- The PC test "not commissioned / wrong cell count / wrong charger" checks
  this case.

**When the charger loses mains power while the switch is closed.**
- The battery may discharge into the charger's output stage. Most chargers
  have an output diode and draw almost nothing **[UNCONFIRMED per model]**.
- The guardian sees no charge current. After 30 s it opens the switch for
  1 s, sees no charger, and goes to IDLE with the switch open.
- So any reverse drain lasts at most about 30 s.

**Closing the switch.**
- The VOM1271 driver closes the MOSFETs slowly, in about 6 ms
  ([04](04_hardware_guide.md) §4.5). This acts as a soft start.
- The charger's output capacitor is at or above the battery voltage (the
  95 % rule), so it only discharges *into* the battery.
- The inrush is therefore limited by the charger itself
  **[UNCONFIRMED: not measured]**.

---

## 3. Which chargers work

| Charger type | Works? | What to do |
|---|---|---|
| **Lithium CC/CV charger**, 2 wires, correct voltage (4.20 V/cell Li-ion, 3.60–3.65 V/cell LiFePO4) | **Yes**, the main use case | Nothing. In long-life mode the guardian stops at 4.10 V/cell (LiFePO4 3.45 V/cell), before the charger's own end of charge. |
| **Lead-acid "smart" charger** (bulk / absorption / float) | **Yes** | Pick the charger's mode for the battery (AGM / flooded / gel). The guardian ends the charge at its own target, then handles float itself. |
| Smart charger with **"recondition", "repair", "desulfation" or "equalise"** mode (15.5–16 V on 12 V) | **Do not use those modes** | They exceed the guardian's target (it stops early) and can approach the over-voltage trip. Use the normal mode only. For a deliberate equalising charge on a flooded battery, use the custom profile (`chem 7`) with suitable limits, under supervision. |
| Charger that **outputs 0 V until it sees a battery** | Yes, with a setting | The guardian sees no charger and waits in IDLE. Set `set probe 6`: the switch closes for 5 s every 60 s to wake the charger. The charger plug then carries battery voltage during those 5 s. |
| **Lower-voltage charger** than the battery (wrong charger) | **Refused** | The switch stays open. `status` shows "NOTE: charger voltage is below the battery". |
| **Unregulated "dumb" transformer charger** (no voltage control; 17–20 V unloaded on 12 V) | Usually **refused** (FAULT 5) | Not recommended for any battery. The over-voltage check (+15 % of the maximum) is deliberate. |
| Bench power supply with a current limit | **Yes**, best for first tests | Set the CV voltage to the battery's full voltage and the current limit to 0.25–0.5 C |
| Charger with a **temperature-sensor wire** (3-pin) | Yes | Route the sensor wire directly to the battery, past the guardian. Only + and − go through the guardian. |
| Charger that **talks to the battery** (CAN, SMBus, e-bike "smart" packs, some LiFePO4 batteries with Bluetooth BMS) | **Not supported** | The pack may refuse to charge when the guardian opens and closes the line. Use the pack's own BMS and charger. |
| **Solar charge controller** (PWM or MPPT) between the controller and the battery | **Not supported in v1** | Many controller manuals say: connect the battery first and disconnect it last, because the controller can be damaged or its load output can misbehave when the battery is removed while the panel is live **[UNCONFIRMED per model; read your controller's manual]**. A solar version would switch the **panel** side instead (roadmap). |
| **Vehicle alternator** or DC-DC "battery-to-battery" charger | **Not supported** | Load-dump surges and high currents; vehicle grounding bypasses the shunt (section 1.3) |
| Chargers above about 13 A | Not with the default shunt | Use a smaller shunt and bigger MOSFETs with a heatsink ([04](04_hardware_guide.md) §4.4–4.5) |

**Match the charger to the battery.** The guardian protects against a
wrong charger in some cases (too high, too low), but not all. For example,
a 14.6 V LiFePO4 charger on a 12 V AGM battery is inside the voltage window,
so the guardian stops the charge at its own target and nothing else. The
right charger is still the first safety layer.

---

## 4. Charge current limits of the connection

| Part | Limit | Where |
|---|---|---|
| Shunt 5 mΩ / INA180A2 | 13 A full scale | [04](04_hardware_guide.md) §4.4 |
| 2 × IRLZ44N without heatsink | about 3–4 A continuous | [04](04_hardware_guide.md) §4.5 |
| Blade fuses (ATO) | 32 V DC: classes A and B only | [04](04_hardware_guide.md) §4.1 |
| XT60 connector | about 30 A **[UNCONFIRMED: no connector datasheet in the folder]** | — |
| Wire | 1.5 mm² up to about 10 A in free air, short runs **[rule of thumb]** | — |

The guardian **measures** over-current: FAULT 10 above the set limit,
DANGER 29 if it repeats. It cannot **reduce** the current. A charger that is
too strong for the battery is refused again and again; pick a smaller
charger.

---

## 5. How easy is it to use?

| Task | Who can do it | What is needed |
|---|---|---|
| Daily use: plug in, charge, read LEDs, mute the alarm | anyone | nothing. Button, two LEDs, buzzer; the label explains them. |
| Choosing the battery type | anyone with the label | DIP switch table (inside the lid) |
| **Commissioning** (first start) | a technician, once | PC with a terminal program, USB-UART adapter, multimeter. About 15 minutes ([05](05_user_manual.md) §4) |
| Understanding a fault code | anyone with the label; details in the console | blink code table |
| Changing settings | technician | serial console |

**Why commissioning cannot be skipped.**
- On the Blue Pill's STM32F103C8 (LQFP48), the ADC reference VREF+ is
  internally connected to VDDA (DS5319 Rev 20, page 74, note 3). VDDA is
  the board's 3.3 V regulator. Every voltage reading is therefore only as
  accurate as that regulator, plus the 1 % divider resistors.
- The lithium over-voltage trip is only 50 mV per cell above the charge
  voltage, about 1.2 %. An uncalibrated error of that size could stop
  charging too early, or trip too late.
- So the device refuses to charge until `cal v` has been done with a
  multimeter (HOLD 2, "not commissioned"). This is deliberate (safety rule
  R3, "unknown is unsafe").
- The regulator's drift with temperature after calibration is
  **[UNCONFIRMED]**. Using the internal reference (VREFINT) to correct it
  is on the roadmap.

**What makes it friendlier (already in the design):**
- The switch is off whenever anything is unknown, so a wrong setting never
  overcharges a battery. It only refuses to charge, and the blink code says
  why.
- Short press = silence, 3-second press = clear. There is no menu to learn.
- The DIP switch is read at power-up only, so it cannot be changed by
  accident during a charge.

**What is not friendly yet:**
- There is no display. Codes must be counted from blinks or read on the
  console.
- Commissioning needs a PC.
- Cell count on the DIP switch is binary.

Mitigations:
- Print the label below and stick it inside the lid.
- Commission the device before handing it to the user.
- A small display or a phone app over Bluetooth is listed in the roadmap.

---

## 6. Label for the lid (print and laminate)

```
 BATTERY GUARDIAN                      battery: ______________  cells: ___
 ─────────────────────────────────────────────────────────────────────────
 GREEN steady ............ charging       GREEN slow blink (1 s on/off) ... full
 GREEN short flash every 3 s ... waiting for a charger (IDLE)
 RED blinking (count) ........ fault code: long blinks = tens, short = units
 BEEP every 2 s ......... FAULT: charging paused, clears itself when OK
 CONTINUOUS BEEP ........ DANGER: charging STOPPED. Move away from the battery.
                          Unplug the charger at the mains if safe to do so.
 Button short press ..... silence the alarm (charging STAYS OFF)
 Button hold 3 s ........ reset after DANGER, only when the cause is gone
 ─────────────────────────────────────────────────────────────────────────
 Connect: battery first → charger plug → charger mains ON
 The CHARGER's own lights may say "error/no battery" when the guardian has
 stopped it. That is normal: trust the guardian.
 Never use "recondition / repair / equalise" charger modes.
 Important codes: 2 not commissioned · 5 charger voltage too high · 6 too cold
 · 20 over-voltage · 21 over-temperature · 22 heating fast · 25 water in box
```

Check the LED meanings against your build. The heartbeat and blink code are
described in [05_user_manual.md](05_user_manual.md) §1 (lights and sounds)
and §6 (fault codes).

---

## 7. Practical checklist before the first real charge

1. The battery has its own BMS (lithium packs).
2. The charger's voltage and type match the battery. Measure the charger's
   output with a multimeter before connecting it.
3. Recondition, repair and equalise modes are off.
4. Fuse F2 is at the battery. Connectors are keyed. There is exactly one
   "−" path.
5. Commissioning is done (`cal v`, `set cap`, `cal i`), and the alarm tests
   in [05](05_user_manual.md) §4 step 7 pass.
6. The first charge is watched from start to finish. Check `status`: the
   current agrees with a clamp meter and the temperatures are plausible.
7. The battery is on a non-flammable surface, away from anything that can
   burn, and lead-acid batteries have ventilation.

---

## 8. Troubleshooting by symptom

| Symptom | Likely cause | Check |
|---|---|---|
| Charger plugged in, guardian stays IDLE, no fault | Charger outputs 0 V until it sees a battery | `status`: charger side ≈ 0 V → `set probe 6` |
| IDLE, console says "charger voltage is below the battery" | Wrong charger (too low) | Use the right charger |
| FAULT 5 at once | Charger too high, or unregulated | Measure the unloaded charger voltage; check the DIP cell count |
| Charging always ends after about 30 s with DONE | Shunt bypassed by a second "−" path, or the charger is already in float | `status` current vs. clamp meter; check the wiring (section 1.3) |
| Charge ends much earlier than the charger's own "full" | Long-life mode (normal), or the charger is in a recondition mode | `status` target; DIP 10 |
| Charger restarts its cycle every few hours | Normal: the guardian reconnects for restart / float | — |
| HOLD 2 "not commissioned" | `cal v` not done, or `set cap` missing | [05](05_user_manual.md) §4 |
| Current reading wrong only while the laptop is connected | Ground loop through the USB cable | Laptop on battery, or an isolated USB-UART |
