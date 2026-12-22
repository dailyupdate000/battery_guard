#!/usr/bin/env python3
"""Battery Guardian carrier PCB: generate the Altium Designer 15 package.

The board is a carrier for a Blue Pill (STM32F103C8 module in two 1x20
sockets) with the power path, the measurement circuits and the connectors of
docs/04_hardware_guide.md. This script is the single source of truth for the
board: parts, values, footprints and nets are defined below, checked, and
written into hardware/altium/:

  BatteryGuardian.NET          netlist, Protel format (as Altium's example
                               script ScripterProtelNetlist.pas writes it):
                               [ designator / footprint / comment / 3 empty / ]
                               ( net / DESIGNATOR-PAD lines / )
  BatteryGuardian_board.dxf    board outline, holes, placement guide, notes;
                               AutoCAD R12 DXF, mm, origin bottom-left, Y up
  footprints.csv               every footprint name used, how to make it in AD15,
                               the pads it must have
  pin_map.csv                  pin name -> pad for every multi-pin part, with
                               the source (datasheet page or "UNCONFIRMED")
  net_classes.csv              net class of every net
  bom_altium.csv               BOM with the class A / B / C value variants
  report.txt                   what the checks found

Standard library only; offline.   Usage:  python tools/gen_altium.py
Explained in hardware/altium/README.md.
"""
import csv
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
OUT = os.path.join(ROOT, 'hardware', 'altium')

# ------------------------------------------------------------ board shape
BW, BH, R = 100.0, 80.0, 3.0                         # mm, corner radius
HOLES = [(4.0, 4.0), (96.0, 4.0), (4.0, 76.0), (96.0, 76.0)]   # M3: 3.2 mm drill, 6.0 mm pad
# placement guide (x0, y0, x1, y1 in mm, Y up), label
ZONES = [
    ((9, 57, 91, 80), 'POWER PATH: J1 - TVS1 - Q1 Q2 (heatsink) - J2; Q5 Q6 - J3 (option). WIDE COPPER'),
    ((0, 41, 22, 56), 'SHUNT RS1, NT1 NT2 + U4 INA180 (Kelvin)'),
    ((23, 41, 46, 56), 'LM5164 U2, L1, D1 D2 D4, JP1, J11'),
    ((47, 41, 75, 56), 'DIP SW3'),
    ((76, 41, 99, 56), 'MPU-6050 J10 (rigid)'),
    ((40, 13, 99, 40), 'BLUE PILL U1 (sockets, USB end free)'),
    ((1, 13, 39, 40), 'LM393 U5, TL431 U6, dividers, NTC/water'),
    ((9, 0, 91, 12), 'CONNECTORS J4..J9, J11 along the bottom edge (cable glands below)'),
]

# ------------------------------------------------------------ footprints
# name: (pads, how to make it in AD15)
FP = {
    'RES_0805': ('1 2', 'IPC wizard: CHIP, resistor 0805'),
    'RES_1206': ('1 2', 'IPC wizard: CHIP, resistor 1206 (high-voltage dividers: longer creepage)'),
    'RES_2512': ('1 2', 'IPC wizard: CHIP, resistor 2512; widen the pads for the current, Kelvin traces from the inner pad edges'),
    'CAP_0805': ('1 2', 'IPC wizard: CHIP, capacitor 0805'),
    'CAP_1210': ('1 2', 'IPC wizard: CHIP, capacitor 1210'),
    'SMA': ('K A', 'IPC wizard: SODFL/MOLDED (DO-214AC, SMA); name the pads K (cathode, band) and A'),
    'SMB': ('K A', 'IPC wizard: MOLDED (DO-214AA, SMB); name the pads K (cathode, band) and A'),
    'SOD123': ('K A', 'IPC wizard: SOD123; name the pads K (cathode) and A'),
    'SO8_PP': ('1 2 3 4 5 6 7 8 9', 'IPC wizard: SOIC 8 leads with thermal pad = pad 9 (LM5164 DDA, datasheet land pattern)'),
    'SOIC8': ('1 2 3 4 5 6 7 8', 'IPC wizard: SOIC, 8 leads, 1.27 mm'),
    'SOT23_5': ('1 2 3 4 5', 'IPC wizard: SOT23, 5 leads'),
    'SOT23_3': ('1 2 3', 'IPC wizard: SOT23, 3 leads'),
    'SOP4_VOM': ('1 2 3 4', 'by hand from the VOM1271 datasheet package drawing (SOP-4)'),
    'TO220_V': ('1 2 3', 'by hand: TO-220 vertical, 3 pads 2.54 mm, 1.2 mm drill, clip-on heatsink outline'),
    'IND_PWR': ('1 2', 'from the drawing of the inductor you buy (68 uH, >= 0.5 A saturation, shielded) [part UNCONFIRMED]'),
    'TB2_7.62': ('1 2', 'by hand from the terminal block drawing: 2 poles, 7.62 mm, rated >= 1.25 x charge current'),
    'JST_XH_2': ('1 2', 'by hand: JST B2B-XH-A, 2.50 mm'),
    'JST_XH_4': ('1 2 3 4', 'by hand: JST B4B-XH-A, 2.50 mm'),
    'JST_XH_8': ('1 2 3 4 5 6 7 8', 'by hand: JST B8B-XH-A, 2.50 mm'),
    'HDR1X2': ('1 2', 'by hand: 1 x 2 pin header 2.54 mm (jumper)'),
    'HDR1X3': ('1 2 3', 'by hand: 1 x 3 pin header 2.54 mm'),
    'HDR1X8_F': ('1 2 3 4 5 6 7 8', 'by hand: 1 x 8 female header 2.54 mm (GY-521 module)'),
    'BLUEPILL_SKT': (' '.join(str(i) for i in range(1, 41)),
                     'by hand: two 1 x 20 female headers, 2.54 mm pitch, rows 15.24 mm apart [MEASURE your board]; '
                     'pads 1-20 = header with VB...G, pads 21-40 = header with 3.3...B12; both rows run the same way: '
                     'pad k faces pad 20+k (VB faces 3.3, G faces B12 at the USB end)'),
    'DIP20_SW': (' '.join(str(i) for i in range(1, 21)), 'IPC wizard: DIP, 20 pins, 7.62 mm rows (10-position DIP switch)'),
    'NETTIE': ('1 2', 'by hand: net tie, two 1 x 1 mm pads joined by a short track on the footprint; '
               'Component Type = Net Tie (No BOM). Place it touching RS1 pad 2'),
    'SW_VIB': ('1 2', 'by hand from the SW-18010P drawing (2 leads) [drawing not in the folder]'),
}

# ------------------------------------------------------------ parts
# ref: (value class B / comment, footprint, part number or note, variant note, fitted)
PARTS = {
    # power path
    'J1': ('CHARGER (1 = +, 2 = -)', 'TB2_7.62', 'terminal block 7.62 mm', '', True),
    'J2': ('BATTERY (1 = +, 2 = -)', 'TB2_7.62', 'terminal block 7.62 mm', '', True),
    'J3': ('LOAD (1 = +, 2 = -)', 'TB2_7.62', 'terminal block 7.62 mm', 'option: load switch', False),
    'TVS1': ('SMBJ33A', 'SMB', 'SMBJ33A', 'A: SMBJ18A, B: SMBJ33A, C: SMBJ100A (class C: see README 7)', True),
    'Q1': ('IRLZ44N', 'TO220_V', 'IRLZ44NPbF', 'A, B: IRLZ44N; C: IRL540N', True),
    'Q2': ('IRLZ44N', 'TO220_V', 'IRLZ44NPbF', 'A, B: IRLZ44N; C: IRL540N', True),
    'RS1': ('5 mOhm 2 W', 'RES_2512', 'shunt 2512', '3 A: 20 mOhm, 6 A: 10 mOhm, 13 A: 5 mOhm', True),
    'NT1': ('net tie BAT_N-GND', 'NETTIE', 'copper only (Net Tie, No BOM)', 'GND star point at RS1 pad 2', True),
    'NT2': ('net tie BAT_N-ISNS_P', 'NETTIE', 'copper only (Net Tie, No BOM)', 'Kelvin sense at RS1 pad 2', True),
    # power supply
    'D1': ('SS110', 'SMA', 'SS110', '', True),
    'D2': ('SS110', 'SMA', 'SS110', '', True),
    'D4': ('SS14', 'SMA', 'SS14 (low Vf)', 'AUX 5 V input', True),
    'JP1': ('battery supply jumper', 'HDR1X2', '2-pin header + jumper', 'removed = charger only', True),
    'J11': ('AUX 5 V IN (1 = +5 V, 2 = GND)', 'JST_XH_2', 'B2B-XH-A', 'needed below 7 V battery voltage', True),
    'U2': ('LM5164', 'SO8_PP', 'LM5164DDAR', '', True),
    'C1': ('2.2 uF 100 V X7R', 'CAP_1210', '', '', True),
    'C2': ('2.2 uF 100 V X7R', 'CAP_1210', '', '', True),
    'C3': ('22 uF 25 V X7R', 'CAP_1210', '', '', True),
    'C4': ('22 uF 25 V X7R', 'CAP_1210', '', '', True),
    'C13': ('2.2 nF 50 V X7R', 'CAP_0805', 'C_BST', '', True),
    'C14': ('3300 pF', 'CAP_0805', 'C_A ripple', '', True),
    'C15': ('56 pF C0G', 'CAP_0805', 'C_B ripple', '', True),
    'L1': ('68 uH', 'IND_PWR', 'shielded power inductor', '', True),
    'R1': ('158 k 1 %', 'RES_0805', 'R_FB1', '', True),
    'R2': ('49.9 k 1 %', 'RES_0805', 'R_FB2', '', True),
    'R3': ('42.2 k 1 %', 'RES_0805', 'R_RON', '', True),
    'R30': ('453 k', 'RES_0805', 'R_A ripple', '', True),
    # charger switch driver
    'U3': ('VOM1271', 'SOP4_VOM', 'VOM1271T', '', True),
    'Q3': ('MMBT3904', 'SOT23_3', 'MMBT3904', '', True),
    'R4': ('180 R', 'RES_0805', '', '', True),
    'R5': ('1 k', 'RES_0805', '', '', True),
    'R6': ('100 k', 'RES_0805', '', '', True),
    'R7': ('10 M', 'RES_0805', '', 'VOM1271 Isc only 6 uA min: do not use 1 M', True),
    'R8': ('100 R', 'RES_0805', '', '', True),
    'J5': ('TH1 thermostat KSD9700 70 C NC (2 wires)', 'JST_XH_2', 'B2B-XH-A', 'no thermostat: plug a shorting link', True),
    # hardware over-voltage
    'U5': ('LM393', 'SOIC8', 'LM393DR', '', True),
    'U6': ('TL431B', 'SOT23_3', 'TL431BIDBZR (DBZ)', '', True),
    'R9': ('1 k', 'RES_0805', '', '', True),
    'R10A': ('118 k 1 %', 'RES_1206', 'R_a part 1', 'table in docs/04 4.6 (24 V AGM: 118 k)', True),
    'R10B': ('0 R', 'RES_1206', 'R_a part 2', '0 R, or 169 k for 20S Li-ion (2 x 169 k)', True),
    'R11': ('10 k 1 %', 'RES_0805', 'R_b', '', True),
    'C11': ('100 nF', 'CAP_0805', 'LM393 decoupling', '', True),
    # measurement
    'U4': ('INA180A2', 'SOT23_5', 'INA180A2IDBVR', '', True),
    'C12': ('100 nF', 'CAP_0805', 'INA180 decoupling', '', True),
    'R12A': ('100 k 1 %', 'RES_1206', 'VBAT R_top part 1', 'A, B: 100 k; C: 165 k', True),
    'R12B': ('0 R', 'RES_1206', 'VBAT R_top part 2', 'A, B: 0 R; C: 165 k', True),
    'R13': ('10 k 1 %', 'RES_0805', 'VBAT R_bottom', 'A: 22 k; B, C: 10 k', True),
    'R14A': ('100 k 1 %', 'RES_1206', 'VCHG R_top part 1', 'A, B: 100 k; C: 165 k', True),
    'R14B': ('0 R', 'RES_1206', 'VCHG R_top part 2', 'A, B: 0 R; C: 165 k', True),
    'R15': ('10 k 1 %', 'RES_0805', 'VCHG R_bottom', 'A: 22 k; B, C: 10 k', True),
    'C5': ('100 nF', 'CAP_0805', 'PA0', '', True),
    'C6': ('100 nF', 'CAP_0805', 'PA1', '', True),
    'C7': ('100 nF', 'CAP_0805', 'PA2', '', True),
    'C8': ('100 nF', 'CAP_0805', 'PA3', '', True),
    'C9': ('100 nF', 'CAP_0805', 'PA4', '', True),
    'C10': ('100 nF', 'CAP_0805', 'PA5', '', True),
    'R16': ('10 k 1 %', 'RES_0805', 'NTC1 pull-up', '', True),
    'R17': ('10 k 1 %', 'RES_0805', 'NTC2 pull-up', '', True),
    'R18': ('1 M', 'RES_0805', 'water pull-up', '', True),
    'J4': ('NTC1, NTC2 (1 NTC1, 2 GND, 3 NTC2, 4 GND)', 'JST_XH_4', 'B4B-XH-A', '', True),
    'J6': ('WATER PROBE (1 probe A, 2 probe B = GND)', 'JST_XH_2', 'B2B-XH-A', '', True),
    # MCU and user interface
    'U1': ('Blue Pill STM32F103C8T6', 'BLUEPILL_SKT', '2 x 1x20 female header', 'NUCLEO-F429ZI: wire by pin name', True),
    'SW3': ('DIP switch 10 positions', 'DIP20_SW', '', '', True),
    'SW1': ('SW-18010P vibration switch', 'SW_VIB', 'SW-18010P', 'option, if no MPU-6050', False),
    'J7': ('PANEL (1 BTN, 2 GND, 3 LED red, 4 LED green, 5 GND, 6 +5V buzzer, 7 buzzer -, 8 GND)', 'JST_XH_8',
           'B8B-XH-A', '', True),
    'R23': ('330 R', 'RES_0805', 'red LED', '', True),
    'R24': ('330 R', 'RES_0805', 'green LED', '', True),
    'Q4': ('MMBT3904', 'SOT23_3', 'MMBT3904', '', True),
    'R21': ('1 k', 'RES_0805', '', '', True),
    'R22': ('100 k', 'RES_0805', '', '', True),
    'D3': ('1N4148W', 'SOD123', '1N4148W', '', True),
    'J8': ('UART (1 GND, 2 TX = PA9, 3 RX = PA10)', 'HDR1X3', '', '', True),
    'J9': ('BME280 (1 VIN 3.3 V, 2 GND, 3 SCL, 4 SDA)', 'JST_XH_4', 'B4B-XH-A', 'match the order of YOUR module', True),
    'J10': ('MPU-6050 GY-521 (VCC GND SCL SDA XDA XCL AD0 INT)', 'HDR1X8_F', '', 'option', True),
    'R19': ('4.7 k', 'RES_0805', 'I2C SCL pull-up', 'fit only if the modules have none', False),
    'R20': ('4.7 k', 'RES_0805', 'I2C SDA pull-up', 'fit only if the modules have none', False),
    # load switch (option)
    'U7': ('VOM1271', 'SOP4_VOM', 'VOM1271T', 'option: load switch', False),
    'Q5': ('IRLZ44N', 'TO220_V', 'IRLZ44NPbF', 'option; class C: IRL540N', False),
    'Q6': ('IRLZ44N', 'TO220_V', 'IRLZ44NPbF', 'option; class C: IRL540N', False),
    'Q7': ('MMBT3904', 'SOT23_3', 'MMBT3904', 'option', False),
    'R25': ('180 R', 'RES_0805', '', 'option', False),
    'R26': ('1 k', 'RES_0805', '', 'option', False),
    'R27': ('100 k', 'RES_0805', '', 'option', False),
    'R28': ('10 M', 'RES_0805', '', 'option', False),
    'R29': ('100 R', 'RES_0805', '', 'option', False),
}

# ------------------------------------------------------------ pin names -> pads
# (ref or footprint-wide key, pin name) -> (pad, source)
BP1 = ['VB', 'C13', 'C14', 'C15', 'A0', 'A1', 'A2', 'A3', 'A4', 'A5', 'A6', 'A7', 'B0', 'B1', 'B10', 'B11', 'R',
       '3V3_1', 'G1', 'G2']
BP2 = ['3V3_2', 'G3', '5V', 'B9', 'B8', 'B7', 'B6', 'B5', 'B4', 'B3', 'A15', 'A12', 'A11', 'A10', 'A9', 'A8', 'B15',
       'B14', 'B13', 'B12']
SRC_BP = ('stm32-base.org board page "STM32F103C8T6 Blue Pill" (header lists, pin 1..20); '
          'physical pin 1 end and 15.24 mm row spacing UNCONFIRMED: check against your board')
PINMAP = {}
for i, n in enumerate(BP1):
    PINMAP[('U1', n)] = (str(i + 1), SRC_BP)
for i, n in enumerate(BP2):
    PINMAP[('U1', n)] = (str(21 + i), SRC_BP)
for ref in ('U3', 'U7'):
    for n, p in (('A', '1'), ('K', '2'), ('VON', '3'), ('VOP', '4')):
        PINMAP[(ref, n)] = (p, 'VOM1271 datasheet rev 1.9 p.1 pin figure: LED 1 anode -> 2 cathode; '
                               'output diode string anode at pin 4 (+, to the gates), pin 3 (-, to the sources)')
for ref in ('Q1', 'Q2', 'Q5', 'Q6'):
    for n, p in (('G', '1'), ('D', '2'), ('S', '3')):
        PINMAP[(ref, n)] = (p, 'IR/Infineon TO-220AB lead order 1 G, 2 D, 3 S (tab = D); the datasheet in the folder '
                               '(rev 2.1 p.8) numbers leads 1-3 but does not name them: CHECK the part you buy')
for ref in ('Q3', 'Q4', 'Q7'):
    for n, p in (('B', '1'), ('E', '2'), ('C', '3')):
        PINMAP[(ref, n)] = (p, 'MMBT3904 SOT-23 standard 1 B, 2 E, 3 C [UNCONFIRMED: no datasheet in the folder]')
for n, p in (('GND', '1'), ('VIN', '2'), ('EN', '3'), ('RON', '4'), ('FB', '5'), ('PGOOD', '6'), ('BST', '7'),
             ('SW', '8'), ('EP', '9')):
    PINMAP[('U2', n)] = (p, 'LM5164 datasheet SNVSAU4D p.3 Table 4-1 (DDA); EP -> GND')
for n, p in (('1OUT', '1'), ('1IN-', '2'), ('1IN+', '3'), ('GND', '4'), ('2IN+', '5'), ('2IN-', '6'), ('2OUT', '7'),
             ('VCC', '8')):
    PINMAP[('U5', n)] = (p, 'LM393 datasheet SLCS005AH p.3 Pin Functions (SOIC)')
for n, p in (('OUT', '1'), ('GND', '2'), ('IN+', '3'), ('IN-', '4'), ('VS', '5')):
    PINMAP[('U4', n)] = (p, 'INA180 datasheet SBOS741H p.4 Figure 6-1 / Table 6-1, SOT-23 Pinout A (INA180Ax)')
for n, p in (('K', '1'), ('REF', '2'), ('A', '3')):
    PINMAP[('U6', n)] = (p, 'TL431 datasheet SLVS543S p.4 Pin Functions, TL431x DBZ (SOT-23-3)')

# ------------------------------------------------------------ nets
# Pins: 'REF.PIN' with PIN a pad number or a name from PINMAP.
DIP_PINS = ['A6', 'A15', 'B3', 'B4', 'B5', 'B8', 'B9', 'B10', 'B11', 'B15']     # DIP 1..10 (board_pins.h)
NETS = [
    # power path (class POWER)
    ('CHG_P', 'POWER', 'J1.1 TVS1.K D1.A Q1.D R14A.1'),
    ('CHG_N', 'POWER', 'J1.2 TVS1.A RS1.1 U4.IN-'),
    ('SRC', 'POWER', 'Q1.S Q2.S R7.2 U3.VON'),
    ('BAT_P', 'POWER', 'Q2.D J2.1 JP1.1 R12A.1 R10A.1 Q5.D'),
    ('LOAD_P', 'POWER', 'Q6.D J3.1'),
    ('LD_SRC', 'POWER', 'Q5.S Q6.S R28.2 U7.VON'),
    ('BAT_N', 'POWER', 'J2.2 RS1.2 J3.2 NT1.1 NT2.1'),
    ('ISNS_P', 'DEFAULT', 'NT2.2 U4.IN+'),
    ('GND', 'POWER', 'NT1.2 U4.GND J11.2 C1.2 C2.2 C3.2 C4.2 U2.GND U2.EP R3.2 R2.2 Q3.E R6.2 '
                     'U5.GND U6.A R11.2 C11.2 C12.2 R13.2 R15.2 C5.2 C6.2 C7.2 C8.2 C9.2 C10.2 J4.2 J4.4 J6.2 '
                     'U1.G1 U1.G2 U1.G3 J7.2 J7.5 J7.8 Q4.E R22.2 J8.1 J9.2 J10.2 Q7.E R27.2 U5.2IN+ '
                     'SW1.2 ' + ' '.join(f'SW3.{21 - k}' for k in range(1, 11))),
    # supply
    ('VIN', 'POWER', 'D1.K D2.K C1.1 C2.1 U2.VIN U2.EN'),
    ('BAT_JP', 'POWER', 'JP1.2 D2.A'),
    ('SW_NODE', 'POWER', 'U2.SW C13.2 L1.1 R30.1'),
    ('BST', 'DEFAULT', 'U2.BST C13.1'),
    ('RIPPLE', 'DEFAULT', 'R30.2 C14.1 C15.1'),
    ('FB', 'DEFAULT', 'U2.FB R1.2 R2.1 C15.2'),
    ('RON', 'DEFAULT', 'U2.RON R3.1'),
    ('+5V', 'POWER', 'L1.2 C3.1 C4.1 R1.1 C14.2 U1.5V U5.VCC C11.1 R9.1 J7.6 D3.K D4.K'),
    ('AUX_5V', 'POWER', 'J11.1 D4.A'),
    ('+3V3', 'POWER', 'U1.3V3_1 U1.3V3_2 U4.VS C12.1 R4.1 R16.1 R17.1 R18.1 J9.1 J10.1 R19.1 R20.1 R25.1'),
    # charger switch driver
    ('GATE', 'DEFAULT', 'Q1.G Q2.G R8.2 R7.1'),
    ('VOP', 'DEFAULT', 'U3.VOP R8.1'),
    ('LED_A', 'DEFAULT', 'R4.2 U3.A'),
    ('LED_K', 'DEFAULT', 'U3.K J5.1'),
    ('TH_RET', 'DEFAULT', 'J5.2 Q3.C'),
    ('CHG_EN_B', 'DEFAULT', 'Q3.B R5.2 R6.1 U5.1OUT'),
    ('PB12_CHG_EN', 'DEFAULT', 'R5.1 U1.B12'),
    # hardware over-voltage
    ('OV_MID', 'HV_SENSE', 'R10A.2 R10B.1'),
    ('OV_SENSE', 'DEFAULT', 'R10B.2 R11.1 U5.1IN-'),
    ('VREF', 'DEFAULT', 'R9.2 U6.K U6.REF U5.1IN+ U5.2IN-'),
    # measurement
    ('VB_MID', 'HV_SENSE', 'R12A.2 R12B.1'),
    ('PA0_VBAT', 'DEFAULT', 'R12B.2 R13.1 C5.1 U1.A0'),
    ('VC_MID', 'HV_SENSE', 'R14A.2 R14B.1'),
    ('PA1_VCHG', 'DEFAULT', 'R14B.2 R15.1 C6.1 U1.A1'),
    ('PA2_ICHG', 'DEFAULT', 'U4.OUT C7.1 U1.A2'),
    ('PA3_NTC1', 'DEFAULT', 'R16.2 J4.1 C8.1 U1.A3'),
    ('PA4_NTC2', 'DEFAULT', 'R17.2 J4.3 C9.1 U1.A4'),
    ('PA5_WATER', 'DEFAULT', 'R18.2 J6.1 C10.1 U1.A5'),
    # user interface
    ('PA7_SHOCK', 'DEFAULT', 'SW1.1 U1.A7'),
    ('PA8_BTN', 'DEFAULT', 'J7.1 U1.A8'),
    ('PB0_LED_R', 'DEFAULT', 'R23.1 U1.B0'),
    ('LED_R_A', 'DEFAULT', 'R23.2 J7.3'),
    ('PB1_LED_G', 'DEFAULT', 'R24.1 U1.B1'),
    ('LED_G_A', 'DEFAULT', 'R24.2 J7.4'),
    ('PB14_BUZ', 'DEFAULT', 'R21.1 U1.B14'),
    ('BUZ_B', 'DEFAULT', 'R21.2 R22.1 Q4.B'),
    ('BUZ_N', 'DEFAULT', 'Q4.C D3.A J7.7'),
    ('PA9_TX', 'DEFAULT', 'J8.2 U1.A9'),
    ('PA10_RX', 'DEFAULT', 'J8.3 U1.A10'),
    ('PB6_SCL', 'DEFAULT', 'J9.3 J10.3 R19.2 U1.B6'),
    ('PB7_SDA', 'DEFAULT', 'J9.4 J10.4 R20.2 U1.B7'),
    # load switch (option)
    ('LD_A', 'DEFAULT', 'R25.2 U7.A'),
    ('LD_K', 'DEFAULT', 'U7.K Q7.C'),
    ('LD_B', 'DEFAULT', 'Q7.B R26.2 R27.1'),
    ('PB13_LOAD', 'DEFAULT', 'R26.1 U1.B13'),
    ('LD_VOP', 'DEFAULT', 'U7.VOP R29.1'),
    ('LD_GATE', 'DEFAULT', 'R29.2 Q5.G Q6.G R28.1'),
] + [(f'DIP{k}_{DIP_PINS[k - 1]}', 'DEFAULT', f'SW3.{k} U1.{DIP_PINS[k - 1]}') for k in range(1, 11)]

# pads deliberately left open
NO_CONNECT = {('U2', '6'): 'PGOOD not used', ('U5', '7'): 'LM393 2OUT (spare channel)'}
for _n, _why in (('VB', 'VBAT pin, not used'), ('C13', 'on-board heartbeat LED only'), ('C14', '32 kHz crystal'),
                 ('C15', '32 kHz crystal'), ('R', 'reset (Blue Pill has its own button)'),
                 ('A11', 'USB D- (USB not used)'), ('A12', 'USB D+ (USB not used)')):
    NO_CONNECT[('U1', PINMAP[('U1', _n)][0])] = _n + ': ' + _why
for k in range(5, 9):
    NO_CONNECT[('J10', str(k))] = 'GY-521 XDA / XCL / AD0 / INT not used'

# MCU pins the firmware uses (hardware/pinmap.csv) -> must be on a net
FIRMWARE_PINS = ['A0', 'A1', 'A2', 'A3', 'A4', 'A5', 'A6', 'A7', 'A8', 'A9', 'A10', 'A15', 'B0', 'B1', 'B3', 'B4',
                 'B5', 'B6', 'B7', 'B8', 'B9', 'B10', 'B11', 'B12', 'B13', 'B14', 'B15']


def sort_key(r):
    m = re.match(r'([A-Z]+)(\d+)([A-Z]?)', r)
    return (m.group(1), int(m.group(2)), m.group(3))


def resolve(rep):
    """nets -> [(net, class, [(ref, pad)])]; checks every node."""
    out, seen = [], {}
    for net, cls, nodes in NETS:
        pads = []
        for tok in nodes.split():
            ref, pin = tok.split('.', 1)
            if ref not in PARTS:
                raise SystemExit(f'net {net}: unknown part {ref}')
            fp = PARTS[ref][1]
            if (ref, pin) in PINMAP:
                pad = PINMAP[(ref, pin)][0]
            else:
                pad = pin
            if pad not in FP[fp][0].split():
                raise SystemExit(f'net {net}: {ref} ({fp}) has no pad {pad!r} (from {tok})')
            if (ref, pad) in seen:
                raise SystemExit(f'{ref}.{pad} is in two nets: {seen[(ref, pad)]} and {net}')
            seen[(ref, pad)] = net
            pads.append((ref, pad))
        out.append((net, cls, pads))
    # every pad of every part must be on a net or deliberately open
    for ref, (_, fp, *_r) in PARTS.items():
        for pad in FP[fp][0].split():
            if (ref, pad) not in seen and (ref, pad) not in NO_CONNECT:
                rep.append(f'OPEN PAD: {ref}.{pad} ({fp}) is on no net and not listed as no-connect')
    for pin in FIRMWARE_PINS:
        if ('U1', PINMAP[('U1', pin)][0]) not in seen:
            rep.append(f'FIRMWARE PIN P{pin[0]}{pin[1:]} is not connected')
    return out, seen


def checks(nets, rep):
    by = {n: [p for p in pads] for n, _, pads in nets}
    must = [  # (net, pad that must be on it, why)
        ('ISNS_P', ('U4', '3'), 'INA180 IN+ to the battery side of the shunt (low side), datasheet p.4, Kelvin via NT2'),
        ('BAT_N', ('RS1', '2'), 'shunt battery side on the battery - terminal'),
        ('BAT_N', ('J2', '2'), 'battery - terminal carries the charge current, not the GND plane'),
        ('GND', ('NT1', '2'), 'signal GND joins BAT_N only at the net tie on RS1 pad 2'),
        ('OV_SENSE', ('U5', '2'), 'battery divider to LM393 1IN-: output OFF below trip, pulls Q3 base LOW above'),
        ('VREF', ('U5', '3'), '2.495 V reference to LM393 1IN+'),
        ('CHG_N', ('U4', '4'), 'INA180 IN- to the charger side of the shunt'),
        ('+3V3', ('U4', '5'), 'INA180 supplied from 3.3 V so OUT never exceeds the ADC range (docs/04 4.4)'),
        ('VREF', ('U6', '2'), 'TL431 REF tied to cathode = 2.495 V reference'),
        ('VIN', ('U2', '3'), 'LM5164 EN/UVLO tied to VIN (datasheet p.14 allows it)'),
        ('SRC', ('U3', '3'), 'VOM1271 output - to the joined sources'),
        ('GATE', ('Q2', '1'), 'both gates on one net'),
        ('+5V', ('U5', '8'), 'LM393 supply 5 V (docs/04 4.6)'),
        ('VREF', ('U5', '6'), 'spare LM393 channel: IN- to VREF (inside the input range)'),
        ('GND', ('U5', '5'), 'spare LM393 channel: IN+ to GND'),
        ('CHG_EN_B', ('U5', '1'), 'LM393 output pulls the Q3 base low'),
    ]
    for net, pad, why in must:
        if pad not in by[net]:
            rep.append(f'CHECK FAILED: {pad[0]}.{pad[1]} not on {net}: {why}')
    # the power path must be broken by the switch: CHG_P and BAT_P are different nets
    assert 'CHG_P' in by and 'BAT_P' in by
    # DIP switch k: pin k to the MCU, pin 21-k to GND
    for k in range(1, 11):
        if ('SW3', str(21 - k)) not in by['GND']:
            rep.append(f'CHECK FAILED: SW3 pin {21 - k} (switch {k}) not on GND')
    return len(must) + 10


def write_netlist(nets, rep):
    lines = []
    for ref in sorted(PARTS, key=sort_key):
        v, fp, *_ = PARTS[ref]
        lines += ['[', ref, fp, v[:60], '', '', '', ']']
    for net, _, pads in nets:
        if len(pads) < 2:
            rep.append(f'net {net}: only {len(pads)} pad, left out (as Altium\'s netlister does)')
            continue
        lines += ['(', net] + [f'{r}-{p}' for r, p in pads] + [')']
    with open(os.path.join(OUT, 'BatteryGuardian.NET'), 'w', encoding='ascii', newline='\r\n') as f:
        f.write('\n'.join(lines) + '\n')


def write_tables(nets):
    with open(os.path.join(OUT, 'footprints.csv'), 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['footprint', 'pads', 'how_to_make_in_AD15', 'used_by'])
        for fp in sorted(FP):
            refs = sorted((r for r, p in PARTS.items() if p[1] == fp), key=sort_key)
            if refs:
                w.writerow([fp, FP[fp][0], FP[fp][1], ' '.join(refs)])
    with open(os.path.join(OUT, 'pin_map.csv'), 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['ref', 'pin_name', 'pad', 'source'])
        for (ref, n), (pad, src) in sorted(PINMAP.items(), key=lambda k: (sort_key(k[0][0]), int(k[1][0]))):
            w.writerow([ref, n, pad, src])
    with open(os.path.join(OUT, 'net_classes.csv'), 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['net_class', 'net', 'pads'])
        for net, cls, pads in sorted(nets, key=lambda n: (n[1], n[0])):
            w.writerow([cls, net, len(pads)])
    with open(os.path.join(OUT, 'bom_altium.csv'), 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f)
        w.writerow(['Designator', 'Quantity', 'Comment', 'Footprint', 'Part / note', 'Class A/B/C variant', 'Fitted'])
        groups = {}
        for ref in sorted(PARTS, key=sort_key):
            v, fp, mpn, var, fit = PARTS[ref]
            groups.setdefault((v, fp, mpn, var, fit), []).append(ref)
        for (v, fp, mpn, var, fit), refs in groups.items():
            w.writerow([', '.join(refs), len(refs), v, fp, mpn, var, 'yes' if fit else 'option (DNP by default)'])


# ------------------------------------------------------------ DXF (AutoCAD R12)
class Dxf:
    def __init__(self):
        self.layers, self.ents, self.count = {}, [], 0

    def layer(self, name, color):
        self.layers[name] = color

    def _g(self, *pairs):
        self.count += 1
        for code, val in pairs:
            self.ents.append(f'{code:>3}\n{val}')

    def line(self, layer, x1, y1, x2, y2):
        self._g((0, 'LINE'), (8, layer), (10, f'{x1:.4f}'), (20, f'{y1:.4f}'), (30, '0.0'),
                (11, f'{x2:.4f}'), (21, f'{y2:.4f}'), (31, '0.0'))

    def arc(self, layer, cx, cy, r, a0, a1):
        self._g((0, 'ARC'), (8, layer), (10, f'{cx:.4f}'), (20, f'{cy:.4f}'), (30, '0.0'),
                (40, f'{r:.4f}'), (50, f'{a0:.4f}'), (51, f'{a1:.4f}'))

    def circle(self, layer, cx, cy, r):
        self._g((0, 'CIRCLE'), (8, layer), (10, f'{cx:.4f}'), (20, f'{cy:.4f}'), (30, '0.0'), (40, f'{r:.4f}'))

    def rect(self, layer, x0, y0, x1, y1):
        for a, b, c, d in ((x0, y0, x1, y0), (x1, y0, x1, y1), (x1, y1, x0, y1), (x0, y1, x0, y0)):
            self.line(layer, a, b, c, d)

    def text(self, layer, x, y, h, s):
        self._g((0, 'TEXT'), (8, layer), (10, f'{x:.4f}'), (20, f'{y:.4f}'), (30, '0.0'), (40, f'{h:.4f}'),
                (1, s.encode('ascii', 'replace').decode()))

    def save(self, path):
        o = ['  0\nSECTION', '  2\nHEADER', '  9\n$ACADVER', '  1\nAC1009',
             '  9\n$EXTMIN', ' 10\n-5.0', ' 20\n-20.0', ' 30\n0.0',
             '  9\n$EXTMAX', ' 10\n105.0', ' 20\n85.0', ' 30\n0.0', '  0\nENDSEC',
             '  0\nSECTION', '  2\nTABLES',
             '  0\nTABLE', '  2\nLTYPE', ' 70\n1',
             '  0\nLTYPE', '  2\nCONTINUOUS', ' 70\n0', '  3\nSolid line', ' 72\n65', ' 73\n0', ' 40\n0.0',
             '  0\nENDTAB',
             '  0\nTABLE', '  2\nLAYER', f' 70\n{len(self.layers)}']
        for name, col in self.layers.items():
            o += ['  0\nLAYER', f'  2\n{name}', ' 70\n0', f' 62\n{col}', '  6\nCONTINUOUS']
        o += ['  0\nENDTAB', '  0\nENDSEC', '  0\nSECTION', '  2\nBLOCKS', '  0\nENDSEC',
              '  0\nSECTION', '  2\nENTITIES'] + self.ents + ['  0\nENDSEC', '  0\nEOF']
        with open(path, 'w', encoding='ascii', newline='\r\n') as f:
            f.write('\n'.join(o) + '\n')


def write_dxf():
    d = Dxf()
    for name, col in (('0', 7), ('BOARD_OUTLINE', 7), ('MOUNTING_HOLES', 3), ('PLACE_GUIDE', 5), ('NOTES', 8)):
        d.layer(name, col)
    d.line('BOARD_OUTLINE', R, 0, BW - R, 0)
    d.arc('BOARD_OUTLINE', BW - R, R, R, 270, 360)
    d.line('BOARD_OUTLINE', BW, R, BW, BH - R)
    d.arc('BOARD_OUTLINE', BW - R, BH - R, R, 0, 90)
    d.line('BOARD_OUTLINE', BW - R, BH, R, BH)
    d.arc('BOARD_OUTLINE', R, BH - R, R, 90, 180)
    d.line('BOARD_OUTLINE', 0, BH - R, 0, R)
    d.arc('BOARD_OUTLINE', R, R, R, 180, 270)
    for x, y in HOLES:
        d.circle('MOUNTING_HOLES', x, y, 1.6)
        d.circle('MOUNTING_HOLES', x, y, 3.0)
    for (x0, y0, x1, y1), lab in ZONES:
        d.rect('PLACE_GUIDE', x0 + 0.5, y0 + 0.5, x1 - 0.5, y1 - 0.5)
        d.text('PLACE_GUIDE', x0 + 1.2, y1 - 2.4, 1.2, lab)
    notes = ['BATTERY GUARDIAN carrier PCB rev 0.1 - 100 x 80 mm, R3 corners, mm, origin bottom-left, top view',
             'BOARD_OUTLINE -> Mechanical 1, then Design > Board Shape > Define from selected objects',
             'MOUNTING_HOLES: M3, 3.2 mm drill / 6.0 mm pad, GND (4x).  PLACE_GUIDE -> Mechanical 13',
             'Power path: J1 at top-left, J2 at top-right, wide copper both layers (hardware/altium/README.md 5)',
             'Source of truth: tools/gen_altium.py; see hardware/altium/README.md']
    for i, t in enumerate(notes):
        d.text('NOTES', 0, -4 - i * 2.4, 1.2, t)
    d.save(os.path.join(OUT, 'BatteryGuardian_board.dxf'))
    # outline check: every end point shared by exactly two segments
    import math
    ends = {}
    segs = [((R, 0), (BW - R, 0)), ((BW, R), (BW, BH - R)), ((BW - R, BH), (R, BH)), ((0, BH - R), (0, R))]
    for cx, cy, a0, a1 in ((BW - R, R, 270, 360), (BW - R, BH - R, 0, 90), (R, BH - R, 90, 180), (R, R, 180, 270)):
        p0 = (round(cx + R * math.cos(math.radians(a0)), 6), round(cy + R * math.sin(math.radians(a0)), 6))
        p1 = (round(cx + R * math.cos(math.radians(a1)), 6), round(cy + R * math.sin(math.radians(a1)), 6))
        segs.append((p0, p1))
    for a, b in segs:
        for p in (a, b):
            p = (round(p[0], 6) + 0.0, round(p[1], 6) + 0.0)
            ends[p] = ends.get(p, 0) + 1
    closed = all(v == 2 for v in ends.values()) and len(ends) == 8
    return d.count, closed


def write_placement_svg():
    """Top view of the board outline, holes and placement zones (same data as the DXF)."""
    k, m = 9.0, 30                                   # px per mm, margin
    W, H = int(BW * k + 2 * m), int(BH * k + 2 * m + 60)
    X = lambda x: m + x * k
    Y = lambda y: m + (BH - y) * k
    cols = ['#ffcdd2', '#ffe0b2', '#fff9c4', '#dcedc8', '#c8e6c9', '#bbdefb', '#e1bee7', '#cfd8dc']
    el = [f'<rect width="{W}" height="{H}" fill="#fff"/>',
          f'<rect x="{X(0)}" y="{Y(BH)}" width="{BW * k}" height="{BH * k}" rx="{R * k}" fill="#2e7d32" '
          f'fill-opacity="0.12" stroke="#1b5e20" stroke-width="2"/>']
    for i, ((x0, y0, x1, y1), lab) in enumerate(ZONES):
        el.append(f'<rect x="{X(x0) + 3}" y="{Y(y1) + 3}" width="{(x1 - x0) * k - 6}" height="{(y1 - y0) * k - 6}" '
                  f'rx="4" fill="{cols[i % len(cols)]}" stroke="#555" stroke-width="1"/>')
        words, line, rows = lab.split(), '', []
        maxc = max(8, int((x1 - x0) * k / 6.6))
        for w_ in words:
            if len(line) + len(w_) + 1 > maxc:
                rows.append(line); line = w_
            else:
                line = (line + ' ' + w_).strip()
        rows.append(line)
        for j, r in enumerate(rows):
            el.append(f'<text x="{X(x0) + 8}" y="{Y(y1) + 20 + j * 14}" font-size="11.5" fill="#1b1b1b">'
                      f'{r.replace("&", "&amp;").replace("<", "&lt;")}</text>')
    for x, y in HOLES:
        el.append(f'<circle cx="{X(x)}" cy="{Y(y)}" r="{3.0 * k}" fill="#fff" stroke="#555"/>'
                  f'<circle cx="{X(x)}" cy="{Y(y)}" r="{1.6 * k}" fill="#555"/>')
    el.append(f'<text x="{m}" y="{H - 40}" font-size="13" font-weight="bold">Carrier PCB rev 0.1 - top view, '
              f'{BW:.0f} x {BH:.0f} mm, 4 x M3 - placement guide (Mechanical 13)</text>')
    el.append(f'<text x="{m}" y="{H - 20}" font-size="11.5" fill="#555">J1 CHARGER top-left, J2 BATTERY top-right; '
              f'charge path along the top edge; cables leave at the bottom. Generated by tools/gen_altium.py.</text>')
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
           f'font-family="Segoe UI, Arial, sans-serif">\n' + '\n'.join(el) + '\n</svg>\n')
    with open(os.path.join(OUT, 'placement_guide.svg'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(svg)


def main():
    os.makedirs(OUT, exist_ok=True)
    rep = []
    nets, seen = resolve(rep)
    nchk = checks(nets, rep)
    write_netlist(nets, rep)
    write_tables(nets)
    nent, closed = write_dxf()
    write_placement_svg()
    fitted = sum(1 for p in PARTS.values() if p[4])
    npads = sum(len(p) for _, _, p in nets)
    head = [f'Battery Guardian carrier PCB: {len(PARTS)} parts ({fitted} fitted by default, '
            f'{len(PARTS) - fitted} options), {len(nets)} nets, {npads} connected pads, '
            f'{len({p[1] for p in PARTS.values()})} footprints',
            f'DXF: {nent} entities, outline closed (8 end points, each shared by 2 segments): {closed}',
            f'Checks: every node resolves to an existing pad; no pad in two nets; every pad on a net or listed '
            f'as no-connect; all {len(FIRMWARE_PINS)} firmware pins connected; {nchk} circuit rules.',
            '', 'Findings (empty = none):']
    bad = [r for r in rep if r.startswith(('OPEN', 'FIRMWARE', 'CHECK'))]
    body = ['  ' + r for r in rep] or ['  none']
    nc = ['', 'Deliberately open pads:'] + [f'  {r}.{p}: {why}' for (r, p), why in sorted(NO_CONNECT.items())]
    txt = '\n'.join(head + body + nc) + '\n'
    with open(os.path.join(OUT, 'report.txt'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(txt)
    print(txt)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
