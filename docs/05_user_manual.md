**English** | [简体中文](05_user_manual.zh-CN.md)

# 05 — User manual

## 1. What you see and hear

| Signal | Meaning |
|---|---|
| Green LED **on** | charging |
| Green LED **slow blink** (1 s on, 1 s off) | battery full (DONE), or lead-acid float maintenance (FLOAT) |
| Green LED **short flash every 3 s** | waiting, no charger seen (IDLE) |
| Green LED off | charging stopped by a fault (STOPPED) |
| Red LED **blink code** | the most serious active fault. **Long** flashes = tens, **short** flashes = units, then a 2 s pause. Example: 2 long + 1 short = code **21** (over-temperature). |
| Buzzer **beep every 2 s** | FAULT: charging stopped, will resume by itself when the cause is gone |
| Buzzer **beeping continuously** (0.5 s on, 0.5 s off) | **DANGER**: charging stopped and **latched**; it will NOT resume by itself |
| No buzzer, red code shown | HOLD (for example too cold to charge): normal pause, no action needed |
| Blue Pill on-board LED, short flash every second | the firmware is running (heartbeat) |

## 2. The button

| Press | Effect |
|---|---|
| **Short** (< 3 s) | **Mute** the alarm. The charger **stays off**. If a *new*, different fault appears later, the alarm sounds again. |
| **Long** (hold 3 s) | **Clear** latched DANGER alarms, but **only if the cause is gone**. If the cause is still there, the clear is refused, and the console shows "REFUSED". A latch survives power loss: unplugging the device does not clear it. |

For a deep-discharged lithium battery (code 31), a long press means "I have
inspected this battery and accept it". The firmware then allows charging,
but only at pre-charge current (0.1 C) until the voltage is normal again.

## 3. DIP switch

Switches 1–3 select the chemistry, 4–9 the number of cells in series (binary),
and 10 long-life mode. ON = 1.

**Chemistry (switches 1, 2, 3):**

| SW1 | SW2 | SW3 | Chemistry |
|---|---|---|---|
| off | off | off | 0 Li-ion (NMC/NCA/LCO, 4.2 V) |
| ON | off | off | 1 LiFePO4 (3.6 V) |
| off | ON | off | 2 Lead-acid AGM / sealed (VRLA) |
| ON | ON | off | 3 Lead-acid flooded (car battery) |
| off | off | ON | 4 Lead-acid gel |
| ON | off | ON | 5 NiMH / NiCd |
| off | ON | ON | 6 LTO (values unconfirmed) |
| ON | ON | ON | 7 Custom (console values) |

**Cells in series (switches 4–9, values 1, 2, 4, 8, 16, 32: add up the ON switches):**

| Battery | Cells | Switches ON |
|---|---|---|
| 1 Li-ion cell | 1 | 4 |
| 3S Li-ion (11.1 V) | 3 | 4, 5 |
| 4S LiFePO4 "12 V lithium" | 4 | 6 |
| 6 V lead-acid | 3 | 4, 5 |
| 12 V lead-acid | 6 | 5, 6 |
| 24 V lead-acid | 12 | 6, 7 |
| 7S Li-ion "24 V" | 7 | 4, 5, 6 |
| 13S Li-ion "48 V" | 13 | 4, 6, 7 |
| 20S Li-ion "72 V" | 20 | 6, 8 |
| 72 V lead-acid (6 × 12 V) | 36 | 6, 9 |
| all off (0) | — | use the cell count saved with the console (`set cells`, `set chem`, `set long`) |

**Long-life mode (switch 10 ON).** Lithium is charged only to about 85–90 %
(4.10 V/cell Li-ion, 3.45 V/cell LiFePO4). The battery gives a little less
energy per charge but lasts many more years. Lead-acid and NiMH ignore this
switch.

The DIP switch is read **at power-up**. After changing it, unplug the device
and plug it in again.

## 4. First start (commissioning)

Wiring pictures:
- how to connect charger, guardian and battery: [images/08_installation_wiring.svg](images/08_installation_wiring.svg);
- every Blue Pill pin: [images/07_bluepill_wiring.svg](images/07_bluepill_wiring.svg);
- the DIP switch: [images/06_ui_circuits.svg](images/06_ui_circuits.svg).

Charging is **blocked** until steps 4–6 are done. The console shows
"NOT COMMISSIONED", and the red LED blinks code 2.

You need:
- a USB-UART adapter (3.3 V levels): adapter TX → PA10, adapter RX → PA9,
  GND → GND;
- a terminal program on the PC, set to 115200 baud, 8N1, for example PuTTY,
  Tera Term or the Arduino serial monitor (all work offline);
- a multimeter.

1. Build the board for your **voltage class** (chapter 04, section 3) and set
   the DIP switch.
2. First power it from a **bench power supply** set to your battery's
   nominal voltage, with no charger connected. Type `status`. You should see
   the voltage and both temperatures, and no "broken sensor" faults.
3. Enter the hardware values:
   ```
   set vdiv 11.0        (5.545 class A, 11.0 class B, 34.0 class C)
   set rshunt 5.0       (shunt in milliohm)
   set cap 7.2          (battery capacity in Ah)
   ```
4. Connect the real battery. Measure its voltage at the terminals with the
   multimeter and type it in, for example: `cal v 12.71`. This also marks
   the device as commissioned.
   - A calibration that is more than 20 % off is refused. If that happens,
     check `vdiv` and the divider resistors.
5. Connect the charger, with the battery connected. While it charges,
   measure the current with a clamp meter or a multimeter in series, then
   type for example `cal i 2.35`.
6. Optional: `cal c <V>` to calibrate the charger-side divider. Use the
   charger's voltage measured while the device has the switch **off**, for
   example when it shows DONE.
7. **Test the alarms before you trust the device:**
   - Water: touch the water probe with a wet finger. You should get
     continuous beeping and code 25. Short press → silent. Dry the probe,
     then long press → "all latches cleared".
   - Cold: hold an ice cube (in a bag) against NTC1. Below 0 °C the charge
     stops with code 6 (lithium), without a beep.
   - Sensor: unplug NTC1. You should get code 3 and beeping every 2 s.
   - Motion (if an MPU-6050 is fitted): tap the box hard. Code 23 (lithium)
     or 15 should appear.
8. Type `stats` and `log`, power-cycle the device, and type them again. The
   values must be kept (this checks the flash storage).

## 5. Console commands

Type `help` for the list.

| Command | What it does |
|---|---|
| `status` (or `s`) | state, voltages, current, charge target, temperatures, air, water, motion, switches, active faults |
| `stats` | life-span statistics: operating hours, charge sessions, Ah charged, hours above 40 °C / below 0 °C / at full voltage, empty events, hottest and coldest battery temperature, fault counts |
| `log` | the last 8 FAULT/DANGER events with the operating minute and the voltage per cell |
| `cfg` | all settings with their meaning |
| `set <key> <value>` | change a setting; it is saved immediately (keys below) |
| `cal v / c / i <value>` | calibrate battery voltage / charger voltage / current with a multimeter reading |
| `mute` | the same as a short press |
| `clear` | the same as a long press |
| `raw` | raw ADC numbers and the NTC resistances (for fault finding) |
| `defaults` | reset all settings except the calibration. Commissioning is needed again. |
| `erase yes` | erase settings and statistics. **A danger latch is kept.** |

Settings (`set`):

| Key | Unit | Default | Meaning |
|---|---|---|---|
| `cap` | Ah | — | battery capacity (**required**) |
| `imax` | A | 0 | charge current limit. 0 = from the chemistry's C-rate (Li-ion 0.5 C …) |
| `vdiv` | ratio | 11.0 | voltage divider ratio (R_top + R_bottom) / R_bottom |
| `rshunt` | mΩ | 5.0 | shunt resistor |
| `ina` | V/V | 50 | INA180 gain (A1 20, A2 50, A3 100, A4 200) |
| `chem`, `cells`, `long` | — | — | used only when DIP switches 4–9 are all off |
| `ntc2` | 0/1/2 | 2 | second battery sensor: 0 = not fitted, 1 = required, 2 = automatic (a fault only if it worked before and then broke) |
| `probe` | ×10 s | 0 | wake "smart" chargers that need to see a battery voltage before they start: close the switch for 5 s every N × 10 s. **0 = off** (default, safest: otherwise the charger plug is live for 5 s at a time) |
| `shock` | g | 2.5 | impact threshold above gravity; 0 = off |
| `tilt` | degrees | 45 | tilt alarm (flooded lead-acid only); 0 = off |
| `press` | Pa per minute | 300 | pressure-rise alarm; 0 = off (use 0 in vehicles) |
| `water` | ‰ | 500 | water probe threshold; 0 = off |
| `hotspot` | °C | 15.0 | maximum difference between NTC1 and NTC2 |
| `loadcut` | bits | 7 | load switch off on: 1 = low voltage, 2 = over-temperature, 4 = venting, 8 = water. Add the values. |
| `remind` | minutes | 0 | a muted DANGER alarm chirps every N minutes; 0 = never |
| `cu.*` | | | custom chemistry values (chapter 02, section 3.6) |

## 6. Fault codes, what they mean, what to do

**HOLD**: silent pause; charging resumes by itself.
**FAULT**: beep every 2 s; resumes by itself.
**DANGER**: continuous beeping; latched; needs a long press when safe.
**info**: no action needed.

| Code | Level | Message | What to do |
|---|---|---|---|
| 1 | FAULT | setting does not fit battery | DIP cell count or chemistry wrong, battery not connected, or wrong voltage class (`vdiv`). Check with `status`. |
| 2 | HOLD | not commissioned | Do section 4 (`set cap`, `cal v`). |
| 3 / 4 | FAULT | battery sensor 1 / 2 broken | Check the NTC wire and connector (`raw` shows the resistance; about 10 kΩ at 25 °C). |
| 5 | FAULT | charger voltage too high | **Wrong charger** for this battery. Unplug it. |
| 6 | HOLD | too cold to charge | Normal in winter. Warm the battery above the limit (lithium 0 °C, + 2 °C to restart). |
| 7 | HOLD | too warm to charge | Let it cool (restarts 3 °C below the limit). Shade the box. |
| 8 | HOLD | box air too hot / cold | Move the box out of the sun, or ventilate it. |
| 9 | FAULT | charger too strong for cold battery | Lithium between 0 and 10 °C may take only 0.25 C. Use a smaller charger in winter, or warm the battery. Retries after 10 min. |
| 10 | FAULT | charge current too high | The charger gives more than the limit (`set imax`). Retries after 1 min. 3 times within an hour → code 29. |
| 11 | HOLD | lead-acid may be frozen | **Do not charge a frozen battery.** Let it reach above 0 °C. If the case is bulged or cracked, replace it. |
| 12 | info | condensation risk | The battery is close to the dew point. Check the box seals and the silica gel. |
| 13 | info | hardware cut-off open | The KSD9700 thermostat or the hardware over-voltage comparator has opened the switch. Find out why: battery hot? voltage high? |
| 14 | info | battery empty, load off | The load is reconnected when the battery is charged again. |
| 15 | FAULT | shock / vibration | Resumes after 10 minutes. If the battery fell, inspect it. |
| 16 | FAULT | pressure rising in box | Resumes after 10 minutes. Open the box **carefully, outdoors**; smell or see swelling → see code 30. |
| 17 | FAULT | too much current into empty cell | The charger has no pre-charge stage. Use a charger that has one, or a smaller charger. |
| 18 | FAULT | battery sensors differ | One spot is much hotter. Check the probe placement, a loose terminal (hot connection) or a bad cell. |
| 19 | info | air / motion sensor missing | The BME280 or MPU-6050 does not answer: check the I2C wiring. Protection continues without it. |
| **20** | DANGER | OVER-VOLTAGE | Charger fault or wrong setting. Unplug the charger. Check the charger output with a multimeter. |
| **21** | DANGER | OVER-TEMPERATURE | Disconnect the charger. **Do not touch a hot, swollen or smoking battery.** Move people away. Let it cool **outdoors** if it is safe to move it. |
| **22** | DANGER | BATTERY HEATING FAST | As code 21: possible start of thermal runaway. Keep away and watch it from a distance. |
| **23** | DANGER | IMPACT / DROP | Inspect the battery for dents, swelling, smell or a hot spot before you clear the alarm. When in doubt, replace it. |
| **24** | DANGER | TIPPED OVER | Put the battery upright. Check for spilled acid (wear gloves and eye protection; neutralise with baking soda). |
| **25** | DANGER | WATER IN BOX | Disconnect, dry the box, find the leak (gland, lid seal), clean any corrosion. |
| **26** | DANGER | TOO MUCH CHARGE (Ah) | More charge went in than the battery holds: internal short, failing cell, or a wrong `cap` setting. Test the battery. |
| **27** | DANGER | CHARGE TIME > 24 h | The charger or battery is not behaving normally. Test both. |
| **28** | DANGER | SWITCH STUCK ON | Current flows although the switch is off: a MOSFET has failed short. **Unplug the charger now.** Repair the board. |
| **29** | DANGER | REPEATED OVER-CURRENT | The charger is too strong or faulty. |
| **30** | DANGER | CELL VENTING SUSPECTED | Pressure and temperature are rising together. **Treat as a possible fire:** keep away, ventilate, keep a fire extinguisher (and sand for lithium) ready, and do not open the box close up. |
| **31** | DANGER | DEEP DISCHARGED | A lithium cell below 2.0 V may have internal damage. Recharging it can cause a fire later. Replace it if you can. A long press accepts it (slow charge only). |

**Never ignore a DANGER alarm.** Muting stops the noise, not the danger. The
charger stays off until you clear the alarm. Battery fires produce toxic
gas: ventilate, keep people away, and call the fire service if a battery
smokes.

**Charger problems** (guardian stays IDLE, charging ends after 30 s,
"charger voltage is below the battery", which charger modes to avoid): see
[09_charger_connection.md](09_charger_connection.md) §3 and §8. A
printable lid label is in §6 of that chapter.

## 7. Everyday tips for long battery life

- Leave long-life mode on (DIP switch 10) unless you really need the last
  10 % of range.
- Do not leave lithium packs on the charger for weeks. Charge, then unplug.
- Store lithium at about 40–60 % charge (about 3.7–3.8 V/cell Li-ion) in a
  cool place.
- Keep lead-acid batteries full, especially in winter. Check them monthly.
- Avoid charging in direct sun or right after hard use. Let the battery
  cool first (the firmware also waits above 45 °C).
- Look at `stats` now and then. Rising "hours >40C" or "fault counts" mean
  the installation needs attention.
