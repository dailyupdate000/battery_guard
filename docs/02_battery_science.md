**English** | [简体中文](02_battery_science.zh-CN.md)

# 02 — Battery science: why batteries fail, and every number the firmware uses

This chapter explains, without needing the internet:
- why a battery can catch fire or explode while charging;
- what shortens its life;
- where each limit in [../firmware/core/chem.c](../firmware/core/chem.c) comes from.

The sources are the manufacturer documents in [datasheets/](datasheets/).
[datasheets/FACTS.md](datasheets/FACTS.md) quotes each value with its page
number. Where the documents disagree, both values are given and the more
careful one is used.

---

## 1. Why lithium batteries catch fire ("thermal runaway")

A lithium-ion cell stores energy in a thin sandwich:
- a graphite anode;
- a metal-oxide cathode;
- a plastic separator a few micrometres thick between them;
- a flammable organic electrolyte.

A fire starts when heat in the cell produces more heat faster than it can
escape. This chain reaction is called **thermal runaway**:

1. Something heats the cell, or shorts it inside. Examples: overcharge,
   charging in the cold, a crash, a manufacturing particle, too much current.
2. Above roughly 80–120 °C, the protective film on the anode (the SEI)
   breaks down and gives off heat.
3. The separator melts or shrinks. The anode and cathode touch, and a large
   internal short forms.
4. The cathode releases oxygen and the electrolyte burns. The cell
   **vents**: gas pushes out through the safety vent, or the pouch swells.
   Then it may ignite. Neighbouring cells heat up and follow.

(The temperature steps above are general textbook knowledge. They are not
quoted from a document in the folder **[UNCONFIRMED values]**.)

**What can be detected early, and what this project watches:**

| Early sign | Sensor | Firmware code |
|---|---|---|
| Voltage above the maximum (overcharge) | divider + ADC; hardware comparator | `D_OVERVOLT` (latched) |
| Charge put in > capacity (current keeps flowing because energy is being burned inside) | current × time (Ah counter) | `D_OVERCHARGE` (latched at 130 % for lithium) |
| Cell heats up faster than the air around it | 2 NTCs + BME280 air temperature | `D_DTDT` (latched, ≥ 1 °C/min above air for 30 s) |
| Cell too hot | NTC | `F_WARM` (pause) at 45 °C, `D_OVERTEMP` (latched) at 60 °C |
| One spot much hotter than another | two NTCs | `F_HOTSPOT` |
| Gas released into a closed box | BME280 pressure | `F_PRESSURE`; with heating at the same time `D_VENT` (latched) |
| Mechanical damage (drop, crash) | MPU-6050 | `D_SHOCK` (latched for lithium) |
| Charging below 0 °C (lithium plating) | NTC | `F_COLD` (pause), `F_COLD_CURRENT` |
| Charging a deeply discharged cell (copper dissolves and can short the cell later) | voltage | `D_DEEP` (latched); after inspection only small pre-charge current is allowed (`F_PRECHARGE`) |
| Charger keeps charging although the switch is off (failed MOSFET) | current | `D_SWITCH_STUCK` (latched, alarm "unplug charger") |
| Water in the box (short circuits, corrosion) | water probe | `D_WATER` (latched) |

**What this project CANNOT detect: individual cells in a series pack.**
- The firmware measures the **whole pack voltage** and divides it by the
  number of cells. In a 4S pack where one cell is at 4.35 V and three are
  at 4.15 V, the average is 4.20 V, which looks fine.
- Only a cell-level **BMS** sees the 4.35 V cell. Every multi-cell lithium
  pack must therefore have its own BMS. This project is an extra layer on
  top of it, not a replacement.

---

## 2. What shortens battery life, and what the firmware does about it

| Cause | Effect | What the firmware does |
|---|---|---|
| **Lithium held at 100 % (4.20 V) for a long time** | faster capacity loss | **Long-life mode** (DIP switch 10 ON, default): charge only to 4.10 V/cell (Li-ion) or 3.45 V/cell (LiFePO4). Start again only below 3.95 / 3.30 V/cell, and not sooner than 30 minutes after the end of charge. Statistics count the hours at full voltage (`stats`: "hours at full"). |
| **Trickle / float charging lithium** | lithium must not be "topped up" all the time | After DONE the switch stays **off**. There is no float for lithium (`v_float = 0`). |
| **Heat** | ageing roughly doubles for every 10 °C | Charging pauses above 45 °C. Above 40 °C the lithium target is lowered by 0.1 V (`warm_dv`). Statistics count the "hours >40C". |
| **Charging cold** | lithium plating (permanent) | No charge below 0 °C. Between 0 and 10 °C at most 0.25 C (Panasonic NCR18650B: "At temperatures below 10 °C, charge at a 0.25C rate", FACTS §14). |
| **High charge current** | heating, plating | Limit 0.5 C for Li-ion (both cell specs give 0.5 C as the standard charge), 1 C for LiFePO4, 0.25 C for lead-acid. You can change it with `set imax`. |
| **Deep discharge** | lithium: copper dissolution; lead-acid: sulphation | Optional load switch: cuts the load at the cut-off voltage. Statistics count "empty events". |
| **Lead-acid left partly charged** | sulphation; freezing in winter | Lead-acid always charges fully (the long-life switch does not lower its target) and is then held at float voltage. |
| **Lead-acid overcharged when hot** | water loss, dry-out; thermal runaway in VRLA batteries | Temperature compensation of −4 mV/°C/cell (AGM, gel) or −3 mV/°C/cell (flooded), referred to 20 °C. |

---

## 3. The chemistries, value by value

All voltages are **per cell**.
- For lead-acid, one cell is 2 V nominal: a 12 V battery has 6 cells, a
  24 V battery 12 cells, and a 72 V bank 36 cells.
- Temperatures are at the battery surface.

### 3.1 Li-ion (NMC / NCA / LCO): chemistry 0

| Firmware value | Setting | Source / reason |
|---|---|---|
| Full charge `v_full` | 4.20 V | Panasonic NCR18650B: CC-CV 4.20 V. Samsung INR18650-35E: charging voltage 4.2 V (FACTS §14). |
| Long-life `v_long` | 4.10 V | 0.1 V below full; a common long-life practice (not a datasheet value). It gives about 85–90 % of capacity **[UNCONFIRMED percentage]**. |
| Over-voltage latch `v_max` | 4.25 V | 50 mV above the charge voltage, to allow for measuring error **[design choice]**. |
| Restart | 4.05 V (100 %) / 3.95 V (long-life) | design choice: avoids topping up after every small use |
| Pre-charge below | 3.00 V, at most 0.1 C | design choice (common charger practice) |
| Deep-discharge danger | 2.00 V | below the cut-offs in the specs (2.50 V Panasonic, 2.65 V Samsung, FACTS §14) **[design choice]** |
| Load cut-off / reconnect | 3.00 / 3.40 V | above the specs' cut-offs, for longer life |
| Charge temperature | 0…45 °C | both cell specs (FACTS §14) |
| Reduced current | below 10 °C: 0.25 C | NCR18650B footnote (FACTS §14) |
| Critical temperature (latched) | 60 °C | equals the upper discharge limit in both specs (60 °C, FACTS §14) |
| Max charge current | 0.5 C | both specs give 0.5 C as the standard charge. The 35E's 2 A maximum is "not for cycle life". |
| End-of-charge current | C/20 | NCR18650B 65 mA cut-off ≈ C/50; 35E 0.02 C. C/20 ends a little earlier, which is gentler. |
| Ah limit | 130 % of capacity | a healthy cell cannot take more than about 105 %; the margin allows for a wrong capacity setting |
| Rate of rise alarm | 1.0 °C/min above air | design choice **[UNCONFIRMED — tune on your battery]** |

Cycle life for comparison: the INR18650-35E keeps ≥ 60 % of its capacity
after 500 cycles under its standard test (FACTS §14).

### 3.2 LiFePO4: chemistry 1

| Firmware value | Setting | Source / reason |
|---|---|---|
| Full charge | 3.60 V | A123 ANR26650M1-B: "2.5 A to 3.6 V CCCV" (FACTS §14). Many chargers use 3.65 V; the firmware then stops at 3.60 V. |
| Long-life | 3.45 V | design choice: the voltage curve is flat; 3.45 V is near full **[UNCONFIRMED %]** |
| Over-voltage latch | 3.75 V | design choice |
| Cut-off / reconnect | 2.80 / 3.20 V | A123 gives no cut-off in its text (FACTS §14); 2.8 V is above the 2.0 V shown in its graph |
| Temperature | charge 0…45 °C | A123 gives only "operating −30 to 55 °C". 0 °C is used because the lithium-plating risk applies to all graphite anodes **[design choice]**. |
| Max current | 1 C | A123 standard charge is 1 C (2.5 A for 2.5 Ah) |
| Cycle life | — | A123: > 1000 cycles at 100 % depth of discharge |

### 3.3 Lead-acid AGM / VRLA (chemistry 2), flooded (3), gel (4)

| Firmware value | AGM | Flooded | Gel | Source |
|---|---|---|---|---|
| Absorption / cyclic `v_full` at 20 °C | 2.45 V | 2.45 V | 2.35 V | Yuasa NP: 1st step 2.45 V/cell (2.35–2.47); Panasonic: 2.45 V/cell (FACTS §14). Gel: lower, by common practice **[UNCONFIRMED — no gel datasheet in folder]**. |
| Float `v_float` at 20 °C | 2.275 V | 2.25 V | 2.25 V | Yuasa NP: 2.25–2.30 V/cell, brochure 2.275 V; Panasonic: 13.6–13.8 V per 12 V = 2.27–2.30 V/cell |
| Float restart | 2.20 V | 2.17 V | 2.18 V | design choice (switching float) |
| Full recharge when below | 2.10 V (12.6 V) | same | same | design choice |
| Temperature compensation | −4 mV/°C | −3 mV/°C | −4 mV/°C | Yuasa NP: −3 (standby), −4 (cyclic), centre 20 °C. Panasonic table ≈ −5 (cycle), −2.9 (trickle) (FACTS §14). Applied between 0 and 40 °C only. |
| Over-voltage latch | 2.60 V | 2.65 V | 2.50 V | above the highest compensated target (2.45 + 0.08 at 0 °C = 2.53 V) |
| Charge temperature | −15…45 °C | same | same | Yuasa NP brochure: charge −15…50 °C. Panasonic: 0…40 °C. 45 °C is used as the upper limit (between the two). **Check your battery's datasheet; set chemistry 7 (custom) if it says 0 °C.** |
| Max initial current | 0.25 C | 0.25 C | 0.20 C | Yuasa NP: "normally limited to 0.25CA". Panasonic: 0.4 CA (cycle) (FACTS §14). |
| End of absorption | current < C/50 | same | same | Yuasa NP switches to float at 0.05 CA (0.04–0.08). C/50 is more complete. |
| Timer | 24 h latched | same | same | Panasonic: "do not charge for 24 h or longer" in cyclic use (FACTS §14) |
| Load cut-off | 1.94 V (11.6 V) | same | same | design choice for longer life |

Special warnings:
- **Flooded** batteries give off **hydrogen** while charging, especially near
  full charge. The battery box needs ventilation at the top. Keep the
  electronics box and any sparks away from it. The MOSFET switch does not
  spark, which is one reason it was chosen over a relay.
- **Flooded** batteries spill acid when tipped: the tilt alarm `D_TILT` is
  active for chemistry 3.
- Lead-acid lasts longest when it is **kept full**. Long-life mode
  therefore does not lower the lead-acid charge target.
- Float life: Yuasa NP about 5 years at 2.25–2.30 V/cell and 20 °C (FACTS §14).

### 3.4 NiMH / NiCd: chemistry 5

NiMH cannot be stopped by voltage alone. The voltage peaks at full charge
and then falls slightly (−ΔV), while the temperature rises quickly (dT/dt).

| Firmware value | Setting | Source |
|---|---|---|
| −ΔV end of charge | 10 mV per cell | Panasonic Ni-MH handbook cell data: "−dV = 10 mV" (FACTS §14). Energizer: "e.g. 15 mV" (per cell or pack not stated). |
| dT/dt end of charge | 1.0 °C/min | Both handbooks name the method, but **neither gives a number** (FACTS §14). 1 °C/min is common industry practice **[UNCONFIRMED]**. |
| Abnormal heating latch | 3.0 °C/min | design choice **[UNCONFIRMED]** |
| Charge temperature | 0…45 °C | Panasonic 0–45 °C (rapid 0–40 °C); Energizer 0–50 °C |
| Max current | 1 C | Panasonic: −ΔV / dT/dt methods at 0.5–1 It |
| Ah limit | 150 % | Panasonic charge levels: about 100–120 % (−ΔV) |
| Safety voltage stop / latch | 1.60 / 1.70 V | design choice |
| Trickle after full | **none** | Panasonic: "Trickle charging cannot be used with Ni-MH batteries, except specific high temperature batteries" (FACTS §14) |

### 3.5 LTO (lithium titanate): chemistry 6

**[UNCONFIRMED]** No LTO datasheet is in the folder. The values (2.80 V full,
2.90 V latch, 1.80 V cut-off, charge −20…55 °C) are typical published
values. Use LTO only after checking them against **your** cell's datasheet,
and use chemistry 7 (custom) if they differ.

### 3.6 Custom: chemistry 7

Enter the values from your battery's datasheet on the console, then clear
the latch or power-cycle:

```
set chem 7
set cu.full 4.15        (full charge, V per cell)
set cu.max 4.22         (over-voltage latch, V per cell)
set cu.restart 4.00
set cu.cutoff 3.10      (empty; also sets pre-charge and deep-discharge levels)
set cu.tmin 5           (no charging below, degC)
set cu.tmax 40          (no charging above, degC; latch at tmax + 15)
set cu.crate 0.3        (max charge current, in C)
```

The custom chemistry behaves like Li-ion: no float, and a deep-discharge
check. Values left at 0 keep the Li-ion value.

---

## 4. "70+ battery", "aid battery", 12 V and 24 V: how they map

| Asked for | Most likely meaning | Setting |
|---|---|---|
| "aid battery" | **acid** (lead-acid) battery | chemistry 2 (AGM/sealed), 3 (flooded car battery) or 4 (gel) |
| 12 V battery | 12 V lead-acid (6 cells), or 4S LiFePO4 "12 V lithium" | chemistry 2/3/4 with 6 cells, or chemistry 1 with 4 cells |
| 24 V battery | 24 V lead-acid (12 cells), 8S LiFePO4, or 7S Li-ion "24 V" e-bike | 2/3/4 × 12, 1 × 8, or 0 × 7 |
| 70+ V battery | 72 V e-scooter / e-bike pack (20S Li-ion, 84 V full) or 6 × 12 V lead-acid (36 cells, about 88 V when charging) | 0 × 20 or 2/3 × 36. **Hardware class C**, high-voltage precautions (chapter 04). |

These interpretations are **unconfirmed**; see [07_unconfirmed.md](07_unconfirmed.md).

---

## 5. Air, humidity, pressure: what they mean for a battery

- **Ambient temperature.** It is used to tell "the battery heats itself"
  apart from "the sun heats everything". The firmware subtracts the air's
  rise from the battery's rise. It also pauses charging when the box air is
  above 50 °C or below −30 °C (`F_AMBIENT`).
- **Humidity and dew point.** The dew point is the temperature at which
  water condenses from the air. If the battery or board is colder than
  dew point + 2 °C, water forms on it (`F_CONDENSATION`, information only).
  - Typical case: a cold battery brought into warm humid air, or a clear
    night after a humid day.
  - The firmware calculates the dew point with the Magnus formula (b = 17.62,
    c = 243.12 °C). This integer version is accurate to 0.12 °C against the
    floating-point formula (tests).
  - The BME280 humidity reading is ±3 %RH and valid only in "non-condensing"
    air (FACTS §5). Once water has formed, the reading is no longer
    reliable; the water probe then takes over.
- **Pressure.** Weather changes the pressure slowly (hPa per hour). Altitude
  changes it by about 12 Pa per metre near sea level. Gas released by a
  venting cell into a closed box changes it fast (seconds). The firmware
  looks only at fast changes (chapter 04, section 6).
