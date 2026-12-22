**English** | [简体中文](README.zh-CN.md)

# Battery Guardian carrier PCB in Altium Designer 15

This folder lets you lay out the Battery Guardian PCB (rev 0.1) in **Altium
Designer 15** (AD15.0 / 15.1).

The board is a **carrier for a Blue Pill**: the STM32F103C8 module plugs into
two 1 × 20 sockets. The carrier holds everything else from
[../../docs/04_hardware_guide.md](../../docs/04_hardware_guide.md):
- the charger switch, shunt and current sensor;
- the 5 V supply;
- the hardware over-voltage cut-off;
- the dividers;
- all connectors.

A carrier was chosen over putting the STM32 chip on the board for two
reasons. It keeps the cheap, tested Blue Pill (USB-free programming over its
SWD header). And it makes the board easy to solder by hand: no LQFP, only
0805 and larger parts.

Nothing here has been opened in a real AD15, and no board has been made.
**Do every import on a copy first** and read the ECO list before executing it.

| File | What it is |
|---|---|
| `BatteryGuardian.NET` | Netlist, Protel format: 85 parts (72 fitted, 13 options; NT1/NT2 are copper-only net ties), 66 nets |
| `BatteryGuardian_board.dxf` | Board outline 100 × 80 mm (R 3 mm), 4 × M3 holes, placement guide, notes. AutoCAD R12 DXF in mm. |
| `placement_guide.svg` | The same placement guide as a picture (top view) |
| `footprints.csv` | The 26 footprint names, the pads each must have, how to make it in AD15 |
| `pin_map.csv` | Pin **names** used in the generator → pad **numbers**, each with its source (datasheet page, or UNCONFIRMED) |
| `net_classes.csv` | Net class of every net: POWER, HV_SENSE, DEFAULT |
| `bom_altium.csv` | BOM with the class A / B / C value variants and the fitted / option column |
| `report.txt` | What the generator checked |

Everything is made by `tools/gen_altium.py`. That script is the single source
of truth for parts, values and connections. Regenerate it with the standard
library only, offline:

```
python tools\gen_altium.py
```

The generator stops with an error if:
- a node names a pad its footprint does not have;
- a pad is in two nets;
- a pad of any part is neither connected nor listed as deliberately open;
- one of the 27 MCU pins the firmware uses is not connected;
- one of 26 circuit rules is broken (for example, INA180 IN+ on the wrong
  side of the shunt, or the LM393 inputs swapped).

Each kind of mistake was tried on purpose, and each was caught.

---

## 1. What you get, and what you still make yourself

AD15's `.SchDoc` and `.PcbDoc` formats are not something a script can safely
write. So this package gives Altium what it **can** import, and the guide
covers the rest:

| Item | How it gets into AD15 |
|---|---|
| Parts and connections | `BatteryGuardian.NET` → Show Differences → ECO (step 3) |
| Board shape, holes, placement guide | `BatteryGuardian_board.dxf` → File » Import (step 2) |
| Footprints | **You make them** in a PcbLib (step 3.1): most with the IPC Compliant Footprint Wizard, the connectors and the Blue Pill socket by hand |
| Net classes, rules, stackup | Entered by hand from the tables in steps 4–5 |
| Schematic | Not generated. The reference drawings are [../../docs/images/](../../docs/images/README.md) (block diagram, power supply, charger switch, over-voltage, measurement, user interface, Blue Pill wiring). A netlist-driven PCB works without a schematic. If you want an Altium schematic, capture it from those drawings and `tools/gen_altium.py`, then use Design » Update PCB Document instead of step 3. |

---

## 2. Board shape from the DXF

AD15.1 help page *Defining the Board Shape*.

1. File » New » Project » **PCB Project**, save it as
   `BatteryGuardian.PrjPcb`. Add a new PCB (`BatteryGuardian.PcbDoc`) and a
   new PCB library (`BatteryGuardian.PcbLib`).
2. In the PcbDoc: Design » Board Options → units **metric**.
3. File » Import, file type **AutoCAD (*.DXF, *.DWG)**, open
   `BatteryGuardian_board.dxf`. Scale: **1 AutoCAD unit = 1 mm**. Layer
   mapping:

   | DXF layer | PCB layer |
   |---|---|
   | `BOARD_OUTLINE` | Mechanical 1 |
   | `MOUNTING_HOLES` | Mechanical 2 (a guide for step 3.4) |
   | `PLACE_GUIDE` | Mechanical 13 |
   | `NOTES` | Mechanical 16 (or Not Imported) |
   | `0` | Not Imported |

   The DXF origin is the **bottom-left board corner**, Y up, top view. Set
   the PCB origin there (Edit » Origin » Set).
4. Edit » Select » All on Layer (Mechanical 1), then **Design » Board Shape »
   Define from selected objects**. The outline is 4 lines and 4 corner arcs
   whose end points meet exactly (the generator checks this).

---

## 3. Parts and connections from the netlist

### 3.1 Footprints first

An ECO fails when a footprint name is not in the available libraries, or a
pad does not exist on the footprint (AD15.1 help, *Keeping the Schematics &
PCB Synchronized*). So before importing, make every footprint in
`footprints.csv` in `BatteryGuardian.PcbLib`, **with exactly that name** and
**with exactly the pads listed**.

- **IPC Compliant Footprint Wizard** (Tools menu of the PCB Library editor)
  for the CHIP resistors and capacitors, SMA, SMB, SOD123, SOIC8, SOT23
  (3 and 5 leads), the SO-8 PowerPAD and the DIP switch. Use the body
  dimensions from the datasheets in
  [../../docs/datasheets/](../../docs/datasheets/), then rename the result to
  the name in the CSV.
- **Diodes use pad names `K` and `A`**, not 1 and 2, so the polarity cannot
  be mixed up. Type them as the pad *Designator* (D1, D2, D3, D4, TVS1).
  Put the cathode band on the silkscreen at `K`.
- **LM5164 (`SO8_PP`)**: pads 1–8 plus the exposed pad as pad **9**,
  connected to GND, with thermal vias. Use the land pattern from the LM5164
  datasheet.
- **By hand**:
  - `TB2_7.62`: power terminal blocks; pick one rated ≥ 1.25 × your charge
    current.
  - `JST_XH_2/4/8`.
  - `HDR1X2`, `HDR1X3`, `HDR1X8_F`.
  - `TO220_V`: vertical, 1.2 mm drill, with room for a clip-on heatsink.
  - `SOP4_VOM`: from the VOM1271 package drawing.
  - `IND_PWR`: from the drawing of the inductor you buy.
  - `SW_VIB`.
  - `BLUEPILL_SKT` (see 3.2).

### 3.2 The Blue Pill socket (read this before ordering)

`BLUEPILL_SKT` is two 1 × 20 female headers, 2.54 mm pitch.

| Pads | Header | Pin names in order (as printed on the Blue Pill) |
|---|---|---|
| 1–20 | first long header | VB, C13, C14, C15, A0, A1, A2, A3, A4, A5, A6, A7, B0, B1, B10, B11, R, 3.3, G, G |
| 21–40 | second long header | 3.3, G, 5V, B9, B8, B7, B6, B5, B4, B3, A15, A12, A11, A10, A9, A8, B15, B14, B13, B12 |

- The order of names along each header is from the stm32-base.org page
  "STM32F103C8T6 Blue Pill". That page gives the header lists but not which
  end is which.
- Both headers run **the same way**: in the footprint, pad k faces pad
  20 + k. So **pad 1 (VB) faces pad 21 (3.3)** at the end away from USB, and
  **pad 20 (G) faces pad 40 (B12)** at the USB end. (This follows a
  published pinout table, position 1 VBAT / 3.3 V, position 20 GND / PB12;
  an earlier version of this guide had the rows mirrored.)
- **Row spacing 15.24 mm (600 mil)**: the breadboard-width Blue Pill.
  mikrocontroller.net describes 600 mil and 1300 mil board widths; 600 mil is
  15.24 mm by arithmetic.
- **Check both against your own board with a caliper before ordering.** Put
  the module on paper and mark the pins: VB must face 3.3 (second
  header), and B12 must face G.
- Leave the Blue Pill's **USB end free** (or overhanging). Its 5 V pin is
  tied straight to the USB VBUS, so **never plug USB into a Blue Pill that
  sits on this board**: the USB supply and the LM5164 would fight. Program it
  through its SWD header.

### 3.3 Import the netlist

AD15.1 help, *Keeping the Schematics & PCB Synchronized* (Advanced Mode lets
you "compare any document to any document ... a netlist to a PCB").

1. Copy `BatteryGuardian.NET` next to the project and add it (right-click
   the project » Add Existing to Project).
2. Project » **Show Differences**, tick **Advanced Mode**, and pick
   `BatteryGuardian.NET` on one side and `BatteryGuardian.PcbDoc` on the
   other.
3. Right-click in the differences list » **Update All** in the direction of
   the PCB document.
4. **Create Engineering Change Order** → **Validate Changes**. Every line
   needs a green tick:
   - a red cross on "Add component" = footprint name missing;
   - a red cross on "Add pin to net" = pad designator missing on the
     footprint.
5. **Execute Changes.** The parts land beside the board with their
   connection lines.

The netlist file follows Altium's example script `ScripterProtelNetlist.pas`
(Protel 1 format):
- component blocks `[` designator / footprint / comment / 3 empty lines `]`;
- net blocks `(` name / `REF-PAD` lines `)`.

If your AD15 does not accept the `.NET` in Show Differences, the fallback is
to capture the schematic (section 1).

**Unfitted options** (`bom_altium.csv`, column *Fitted*) are in the netlist
too, so the copper exists:
- J3, U7, Q5–Q7, R25–R29 for the load switch;
- SW1, the vibration switch;
- R19 and R20, the I2C pull-ups.

Leave them unpopulated unless you need them.

### 3.4 Mounting holes

The 4 holes are not in the netlist. Place 4 pads (3.2 mm hole, 6.0 mm round,
plated) on the circles of Mechanical 2 at (4, 4), (96, 4), (4, 76) and
(96, 76) mm, and assign them to net GND.

---

## 4. Net classes

Design » Classes, or select the nets in the PCB panel and use Design »
Netlist » Create NetClass from Selected Nets (AD15.1 help *NetClasses*). The
members are listed in `net_classes.csv`.

| Class | Nets | Why |
|---|---|---|
| POWER | CHG_P, CHG_N, SRC, BAT_P, BAT_N, LOAD_P, LD_SRC, GND, VIN, BAT_JP, SW_NODE, +5V, AUX_5V, +3V3 | Charge current and supply rails |
| HV_SENSE | OV_MID, VB_MID, VC_MID (middle of the high-voltage dividers) | Up to 100 V in class C |
| DEFAULT | Everything else | Signals |

---

## 5. Stackup, rules and track widths

**Stackup** (Design » Layer Stack Manager):
- 2 layers, 1.6 mm FR-4;
- **2 oz (70 µm) copper** if the charge current is above about 6 A,
  otherwise 1 oz;
- solder mask on both sides.

**Rules** (Design » Rules; scope with queries such as
`InNetClass('POWER')`; AD15.1 help *Defining, Scoping & Managing PCB Design
Rules*):

| Rule | Scope | Value |
|---|---|---|
| Clearance | All | 0.20 mm |
| Clearance | Between CHG_P / BAT_P / SRC / LOAD_P / HV_SENSE and everything else | **0.6 mm** for class C (up to 100 V); 0.3 mm is enough for classes A and B. The 0.6 mm figure is the IPC-2221 external-uncoated value for 31–150 V as I remember it **[UNCONFIRMED: IPC-2221 is not in the folder]**. |
| Width | All | min 0.20 mm, preferred 0.25 mm |
| Width | `InNetClass('POWER')` | preferred 1.0 mm. **The charge path is a polygon, not a track:** see the table below. |
| Routing Via Style | All | 0.4 mm hole / 0.8 mm diameter |
| Polygon Connect Style | GND | relief, 4 spokes 0.5 mm. For J1, J2, RS1 and the TO-220 drains: **direct connect**. |

**Copper width of the charge path** (J1 → Q1 → Q2 → J2 and the "−" path
J1.2 → RS1 → J2.2). IPC-2221 external-layer formula
I = 0.048 · ΔT^0.44 · A^0.725 (A in mil²); my arithmetic:

| Charge current | 1 oz, ΔT 20 °C | 2 oz, ΔT 20 °C | 2 oz, ΔT 10 °C |
|---|---|---|---|
| 3 A | 0.9 mm | 0.4 mm | 0.7 mm |
| 6 A | 2.3 mm | 1.2 mm | 1.8 mm |
| 10 A | 4.7 mm | 2.4 mm | 3.6 mm |
| 13 A | 6.8 mm | 3.4 mm | 5.2 mm |

The enclosure may already be 50 °C in summer, so use the ΔT 10 °C column. Put
the path on **both** layers with a row of vias every few mm.

---

## 6. Layout rules for this board

![Placement guide](placement_guide.svg)

![Expected appearance of the assembled board (illustration)](../../docs/images/13_pcb_top.svg)

*Illustration of the assembled board, drawn to scale from these zones with real package sizes. It is not a photo and not the routed layout.*

The placement guide is on Mechanical 13:
- the power path along the top edge;
- shunt and INA180 at the top left;
- the LM5164 in the middle left;
- the Blue Pill at the bottom right;
- comparator and dividers at the bottom left;
- the connectors along the bottom edge (cable glands are at the bottom of the
  box: [../../docs/images/09_enclosure_layout.svg](../../docs/images/09_enclosure_layout.svg)).

1. **Charge path short and wide**: J1 → Q1 → Q2 → J2 in a straight line.
   Q1 and Q2 side by side, with clip-on heatsinks at the top edge.
2. **Kelvin sense for the shunt.** Route U4 IN+ (net ISNS_P) and IN−
   (CHG_N) as two thin tracks from the **inner edges of the RS1 pads**, side
   by side, to U4. Do not let them share copper with the charge current.
   - ISNS_P is its own net. It meets the battery − copper (BAT_N) only
     through the net tie **NT2**, placed touching RS1 pad 2.
   - Set NT1 and NT2 to Component Type **Net Tie (No BOM)** in the PCB
     library, so DRC accepts the two nets touching there.
3. **One GND star point at RS1 pad 2.** The charge current flows
   J1.2 → RS1 → J2.2 on its own net **BAT_N** (J3.2 for the load as well).
   The signal GND plane joins BAT_N only through the net tie **NT1** at RS1
   pad 2, so amps never flow in the signal ground.
4. **LM5164 loop**: C1 and C2 right at VIN and GND (pins 2 and 1), L1 and C3
   and C4 close. Keep the SW node small, and keep it away from the dividers,
   NTC and water inputs and the INA180. Thermal vias under the exposed pad
   (pad 9).
5. **High-voltage dividers** R10A/B, R12A/B, R14A/B: 1206 parts in a straight
   line, with the HV end towards the power path. The 100 nF capacitors C5–C10
   go at the Blue Pill socket pins (PA0–PA5), not at the dividers.
6. **Gate drive**: U3 next to Q1/Q2. R8 and R7 at the gates, with the SRC
   track from the joined sources straight to U3 pin 3. The VOM1271 output is
   floating: keep its tracks short.
7. **Q3, R5, R6 and the LM393 output** close together. J5 (thermostat) is in
   the LED path of U3: keep the J5 tracks away from the power path.
8. **MPU-6050 header J10**: on the solid middle part of the board, not on a
   free edge. Fix the module with a spacer and screw as well, so it senses
   the box and not a vibrating board.
9. **BME280 (J9)**: on a cable, away from the MOSFET heatsinks
   ([../../docs/04_hardware_guide.md](../../docs/04_hardware_guide.md) §4.8).
10. **Creepage for class C**: no other copper between CHG_P / BAT_P and the
    low-voltage circuits closer than the clearance rule. Add a milled slot
    if needed.
11. **Silkscreen**:
    - the class (A / B / C) and the fitted resistor values;
    - "+" and "−" at J1, J2 and J3;
    - pin 1 of every connector;
    - "NO USB ON BLUE PILL";
    - the DIP switch functions (1–3 chemistry, 4–9 cells, 10 long-life).
12. **Conformal coating keep-outs** on Mechanical 15: the J connectors, the
    DIP switch, the Blue Pill socket, JP1 and the SWD header.

---

## 7. Values per build class

All other values are the same for every class.

| Part | Class A (≤ 16 V) | Class B (≤ 33 V, default in the BOM) | Class C (≤ 100 V) |
|---|---|---|---|
| R12A, R14A | 100 k | 100 k | 165 k |
| R12B, R14B | 0 R | 0 R | 165 k |
| R13, R15 | 22 k | 10 k | 10 k |
| R10A + R10B (R_a) | from the table in docs/04 §4.6, + 0 R | 118 k + 0 R (24 V AGM) | 169 k + 169 k (20S Li-ion) |
| TVS1 | SMBJ18A | SMBJ33A | SMBJ100A (see the warning below) |
| Q1, Q2 (Q5, Q6) | IRLZ44N | IRLZ44N | IRL540N (up to 84 V; 72 V lead-acid needs a 150 V MOSFET, not chosen) |
| Firmware `set vdiv` | 5.545 | 11.0 | 34.0 |

**Warning for class C.** The SMBJ100A clamps a surge at about 160 V, but
the LM5164 and the IRL540N are rated 100 V. On this board class C is
therefore **not protected within ratings** against surges. Before using it
on 36–72 V packs, add a 150 V front end (MOSFETs and a buck rated above the
clamp) **[UNCONFIRMED: not designed; docs/07 B27]**. In class B the SMBJ33A
(clamp about 53 V) keeps the 55 V IRLZ44N inside its rating; the earlier
SMBJ36A (about 58 V) did not.

**Batteries below about 7 V** (1–2S Li-ion, 1–2S LiFePO4, 6 V lead-acid,
4–5 NiMH cells) cannot run the LM5164: it needs at least 6 V in (LM5164
datasheet, FACTS §11), plus the diode drop.
- For these, power the board from a 5 V adapter on **J11 (AUX 5 V)**. D4
  ORs it into +5V.
- With a Blue Pill whose regulator needs more headroom (some use an
  AMS1117), check that 3.3 V is still correct at 5 V − 0.4 V
  **[UNCONFIRMED: regulator type differs between Blue Pill boards]**.
- In this mode the low-voltage load cut-off works only while the adapter is
  powered.
- The LM393 supply is then about 4.5 V, so its input range ends near the
  2.495 V reference. Test the hardware over-voltage trip on the bench in
  this mode (docs/07 B28).
- With AUX powered and no charger or battery, +5V feeds back through L1 and
  the LM5164's high-side body diode, so VIN sits near 4 V. That is below the
  LM5164's start voltage and only costs standby current.

---

## 8. First power-up of the bare board (before fitting the Blue Pill)

1. **Bench supply** at 12 V with a 100 mA limit on J2 (battery side); J1
   open; JP1 fitted.
   - +5V must read 4.9–5.1 V.
   - The supply current must be below 10 mA.
2. +3V3 is made by the Blue Pill, so it is **absent** without it. Check the
   socket instead: 5V at pad 23, GND at pads 19, 20 and 22.
3. **Hardware over-voltage**: raise the supply slowly. U5 pin 1 must go low
   at the trip voltage of your R_a (docs/04 §4.6).
4. **Switch driver**: with the Blue Pill still out, feed 3.3 V from a second
   supply to the +3V3 net and 3.3 V through 1 k to PB12 (socket pad 40).
   - Q1/Q2 gate–source must rise to about 8 V.
   - With J5 open (thermostat open), it must stay at 0 V.
5. Fit the Blue Pill, flash the firmware ([../../docs/06_keil_and_offline_build.md](../../docs/06_keil_and_offline_build.md)),
   and do the commissioning in
   [../../docs/05_user_manual.md](../../docs/05_user_manual.md) §4.

---

## 9. Unconfirmed for this board

These are also listed in [../../docs/07_unconfirmed.md](../../docs/07_unconfirmed.md) as B21–B28.

- Never opened in AD15, never manufactured, never tested.
- Blue Pill socket: which end is pin 1, and the 15.24 mm row spacing (3.2).
- TO-220 lead order 1 G, 2 D, 3 S: the standard IR/Infineon order. The
  IRLZ44N datasheet in the folder numbers the leads 1–3 but does not name
  them. MMBT3904 SOT-23 1 B, 2 E, 3 C: no datasheet in the folder. Check both
  on the parts you buy.
- L1 part, terminal-block rating, SW-18010P footprint: no drawings in the
  folder.
- IPC-2221 clearance value for class C (from memory).
- AUX 5 V mode with Blue Pill regulators that need more headroom, and the
  comparator margin in that mode (B28).
- Class C surge ratings: needs a 150 V front end (B27).
- PB3 is JTAG TDO for the first milliseconds after reset, until the
  firmware turns JTAG off (hal_stm32f1.c). With DIP switch 3 ON it briefly
  drives into the switch's short to GND. Normally harmless; a 1 kΩ series
  resistor would remove it.
- Without R19/R20 the I2C bus relies on the modules' own pull-ups.

---

## 10. Sources

| What | Where |
|---|---|
| AD15 menu commands (Show Differences / Advanced Mode, ECO, DXF import, Board Shape from selected objects, net classes, rules, IPC Compliant Footprint Wizard) | AD15.1 help: *Keeping the Schematics & PCB Synchronized*, *Defining the Board Shape*, *Import from AutoCAD*, *NetClasses*, *Defining, Scoping & Managing PCB Design Rules*, *IPC Compliant Footprint Wizard*. Altium "Altium Designer 15.1 Documentation", Legacy Documentation (not copied here: Altium's copyright). The same steps were used for the Audio Buddy board. |
| Protel netlist format | Altium example script `ScripterProtelNetlist.pas` (AD examples) |
| Pin numbers | `pin_map.csv`: LM5164 SNVSAU4D p.3; LM393 SLCS005AH p.3; INA180 SBOS741H p.4 (Pinout A); TL431 SLVS543S p.4 (DBZ); VOM1271 rev 1.9 p.1 pin figure; all in [../../docs/datasheets/](../../docs/datasheets/) |
| Blue Pill headers | stm32-base.org, board page "STM32F103C8T6 Blue Pill"; mikrocontroller.net, article "STM32F103C8T6 Boards" (600 mil width) |
| Circuit and values | [../../docs/04_hardware_guide.md](../../docs/04_hardware_guide.md), [../bom.csv](../bom.csv), [../pinmap.csv](../pinmap.csv) |
