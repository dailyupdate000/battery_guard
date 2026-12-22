#!/usr/bin/env python3
"""Generate the circuit diagrams and wiring pictures in docs/images/ (SVG).

Run:  python tools/gen_diagrams.py        (standard library only, offline)

The drawings follow docs/04_hardware_guide.md, hardware/bom.csv and
hardware/pinmap.csv. If you change a part value there, change it here too
and run the script again. SVG opens in any browser, in VS Code and on
GitHub/GitLab.
"""
import math
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'docs', 'images')

INK = '#1b1b1b'
RED = '#c62828'
NEG = '#263238'
BLUE = '#1565c0'
GREEN = '#2e7d32'
GREY = '#666666'
ORANGE = '#e65100'
PURPLE = '#6a1b9a'
FILL = '#f4f6f9'
YEL = '#fff8e1'


def esc(t):
    return str(t).replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')


def tf(px, py, x, y, rot, mirror):
    """local symbol coordinates -> page: mirror (y -> -y) first, then rotate."""
    if mirror:
        py = -py
    a = math.radians(rot)
    c, s = round(math.cos(a)), round(math.sin(a))
    return (x + px * c - py * s, y + px * s + py * c)


# ----------------------------------------------------------------- symbols
# Each symbol: (svg drawn in local coordinates, {pin: (x, y)}).
def s_res():
    return ('<path d="M-30 0H-15M15 0H30"/><rect x="-15" y="-6" width="30" height="12" fill="#fff"/>',
            {'a': (-30, 0), 'b': (30, 0)})


def s_ntc():
    d, p = s_res()
    return (d + '<path d="M-17 9L13 -9H19"/>', p)


def s_cap():
    return ('<path d="M-20 0H-4M4 0H20"/><path d="M-4 -12V12M4 -12V12" stroke-width="2.4"/>',
            {'a': (-20, 0), 'b': (20, 0)})


def s_diode(schottky=False, led=False):
    d = '<path d="M-25 0H-9M9 0H25"/><path d="M-9 -9L9 0L-9 9Z" fill="#fff"/>'
    d += '<path d="M5 -6V-9H9V9H13V6"/>' if schottky else '<path d="M9 -9V9"/>'
    if led:
        d += '<path d="M0 -12L8 -20M4 -20H8V-16M7 -10L15 -18M11 -18H15V-14"/>'
    return d, {'a': (-25, 0), 'k': (25, 0)}


def s_ind():
    return ('<path d="M-30 0H-20a5 5 0 0 1 10 0a5 5 0 0 1 10 0a5 5 0 0 1 10 0a5 5 0 0 1 10 0H30"/>',
            {'a': (-30, 0), 'b': (30, 0)})


def s_fuse():
    return ('<rect x="-15" y="-6" width="30" height="12" fill="#fff"/><path d="M-30 0H30"/>',
            {'a': (-30, 0), 'b': (30, 0)})


def s_button():
    return ('<path d="M-25 0H-12M12 0H25"/><circle cx="-10" cy="0" r="2.5" fill="#fff"/>'
            '<circle cx="10" cy="0" r="2.5" fill="#fff"/><path d="M-12 -8H12M0 -8V-16M-6 -16H6"/>',
            {'a': (-25, 0), 'b': (25, 0)})


def s_thermo():
    # normally closed contact with a bimetal mark
    return ('<path d="M-25 0H-10M10 0H25"/><circle cx="-10" cy="0" r="2.5" fill="#fff"/>'
            '<circle cx="10" cy="0" r="2.5" fill="#fff"/><path d="M-10 3H12"/>'
            '<path d="M-6 9H0V15H6" />',
            {'a': (-25, 0), 'b': (25, 0)})


def s_jumper():
    return ('<path d="M-20 0H-9M9 0H20"/><circle cx="-6" cy="0" r="3" fill="#fff"/>'
            '<circle cx="6" cy="0" r="3" fill="#fff"/><rect x="-11" y="-7" width="22" height="9" fill="none"/>',
            {'a': (-20, 0), 'b': (20, 0)})


def s_nmos():
    d = ('<path d="M-30 0H-8M-8 -14V14"/>'
         '<path d="M-2 -16V-8M-2 -4V4M-2 8V16" stroke-width="2.2"/>'
         '<path d="M-2 -12H15V-30M-2 12H15V30M-2 0H15V12"/>'
         '<path d="M-1 0L7 -4V4Z" fill="#1b1b1b"/>'
         '<path d="M15 -22H28V-6M28 6V22H15"/>'
         '<path d="M22 6H34L28 -5Z" fill="#fff"/><path d="M22 -5H34"/>')
    return d, {'g': (-30, 0), 'd': (15, -30), 's': (15, 30)}


def s_npn():
    d = ('<path d="M-25 0H-5M-5 -13V13" /><path d="M-5 -6L15 -17V-25M-5 6L15 17V25"/>'
         '<path d="M15 17L5 15L10 9Z" fill="#1b1b1b"/>')
    return d, {'b': (-25, 0), 'c': (15, -25), 'e': (15, 25)}


def s_tl431():
    d = ('<path d="M0 -30V-8M0 8V30"/><path d="M-10 8H10L0 -8Z" fill="#fff"/>'
         '<path d="M-10 -8H10V-3"/><path d="M-30 0H-5"/>')
    return d, {'k': (0, -30), 'a': (0, 30), 'ref': (-30, 0)}


def s_comp():
    d = ('<path d="M-30 -35V35L35 0Z" fill="#fff"/><path d="M-50 -15H-30M-50 15H-30M35 0H55"/>'
         '<path d="M0 -19V-45M0 19V45"/>'
         '<path d="M-24 -15H-16M-24 15H-16M-20 11V19"/>')
    return d, {'m': (-50, -15), 'p': (-50, 15), 'o': (55, 0), 'v': (0, -45), 'g': (0, 45)}


SYM = {'res': s_res, 'ntc': s_ntc, 'cap': s_cap, 'ind': s_ind, 'fuse': s_fuse,
       'button': s_button, 'thermo': s_thermo, 'jumper': s_jumper, 'nmos': s_nmos,
       'npn': s_npn, 'tl431': s_tl431, 'comp': s_comp,
       'diode': lambda: s_diode(), 'schottky': lambda: s_diode(True), 'led': lambda: s_diode(led=True)}


# ----------------------------------------------------------------- canvas
class Svg:
    def __init__(self, w, h, title):
        self.w, self.h, self.title, self.el = w, h, title, []

    def raw(self, s):
        self.el.append(s)

    def place(self, kind, x, y, rot=0, mirror=False, color=INK):
        d, pins = SYM[kind]()
        t = f'translate({x} {y}) rotate({rot})' + (' scale(1 -1)' if mirror else '')
        self.raw(f'<g transform="{t}" stroke="{color}" stroke-width="1.6" fill="none">{d}</g>')
        return {k: tf(px, py, x, y, rot, mirror) for k, (px, py) in pins.items()}

    def wire(self, pts, color=INK, w=1.6, dash=None, arrow=False):
        p = ' '.join(f'{a},{b}' for a, b in pts)
        da = f' stroke-dasharray="{dash}"' if dash else ''
        self.raw(f'<polyline points="{p}" fill="none" stroke="{color}" stroke-width="{w}"'
                 f' stroke-linejoin="round" stroke-linecap="round"{da}/>')
        if arrow:
            (x1, y1), (x2, y2) = pts[-2], pts[-1]
            a = math.atan2(y2 - y1, x2 - x1)
            l, h = 10, 4.5
            q = [(x2, y2), (x2 - l * math.cos(a) + h * math.sin(a), y2 - l * math.sin(a) - h * math.cos(a)),
                 (x2 - l * math.cos(a) - h * math.sin(a), y2 - l * math.sin(a) + h * math.cos(a))]
            self.raw('<polygon points="' + ' '.join(f'{u:.1f},{v:.1f}' for u, v in q) + f'" fill="{color}"/>')

    def vhop(self, x, y1, y2, hops, color=INK, w=1.6):
        """vertical wire from y1 down to y2 that jumps over horizontal wires at y in hops"""
        d = f'M{x} {y1}'
        for hy in sorted(hops):
            d += f'V{hy - 6}a6 6 0 0 1 0 12'
        d += f'V{y2}'
        self.raw(f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{w}"/>')

    def dot(self, x, y, color=INK):
        self.raw(f'<circle cx="{x}" cy="{y}" r="3.2" fill="{color}"/>')

    def term(self, x, y, color=INK):
        self.raw(f'<circle cx="{x}" cy="{y}" r="4.5" fill="#fff" stroke="{color}" stroke-width="1.8"/>')

    def text(self, x, y, t, size=12, anchor='start', color=INK, weight='normal', italic=False):
        st = ' font-style="italic"' if italic else ''
        self.raw(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" fill="{color}"'
                 f' font-weight="{weight}"{st}>{esc(t)}</text>')

    def lines(self, x, y, rows, size=12, lh=None, anchor='start', color=INK, weight='normal'):
        lh = lh or size + 4
        for i, r in enumerate(rows):
            if isinstance(r, tuple):
                self.text(x, y + i * lh, r[0], size, anchor, r[1], 'bold' if len(r) > 2 else weight)
            else:
                self.text(x, y + i * lh, r, size, anchor, color, weight)

    def gnd(self, x, y, color=INK):
        self.raw(f'<path d="M{x} {y}V{y + 8}M{x - 10} {y + 8}H{x + 10}M{x - 6} {y + 12}H{x + 6}'
                 f'M{x - 2} {y + 16}H{x + 2}" stroke="{color}" stroke-width="1.6" fill="none"/>')

    def flag(self, x, y, label, color=RED):
        """supply rail: wire end at (x, y), bar above it, label on top"""
        self.raw(f'<path d="M{x} {y}V{y - 14}M{x - 10} {y - 14}H{x + 10}" stroke="{color}" stroke-width="1.8"/>')
        self.text(x, y - 19, label, 11, 'middle', color, 'bold')

    def rect(self, x, y, w, h, fill=FILL, stroke=INK, rx=6, sw=1.4, dash=None):
        da = f' stroke-dasharray="{dash}"' if dash else ''
        self.raw(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}"'
                 f' stroke="{stroke}" stroke-width="{sw}"{da}/>')

    def box(self, x, y, w, h, rows, fill=FILL, stroke=INK, size=12, dash=None):
        self.rect(x, y, w, h, fill, stroke, dash=dash)
        lh = size + 4
        y0 = y + h / 2 - (len(rows) - 1) * lh / 2 + size * 0.35
        for i, r in enumerate(rows):
            bold = i == 0
            t, c = (r, INK) if not isinstance(r, tuple) else (r[0], r[1])
            self.text(x + w / 2, y0 + i * lh, t, size if not bold else size + 1, 'middle', c,
                      'bold' if bold else 'normal')

    def ic(self, x, y, w, h, title, pins, sub=None):
        """pins: (key, label, side l/r/t/b, position along the side, pin number or '')"""
        self.rect(x, y, w, h, '#fff', INK, rx=3, sw=1.8)
        self.text(x + w / 2, y + h / 2 - (6 if sub else -4), title, 13, 'middle', INK, 'bold')
        if sub:
            self.text(x + w / 2, y + h / 2 + 12, sub, 11, 'middle', GREY)
        out = {}
        for key, lab, side, pos, num in pins:
            if side == 'l':
                p0, p1, tx, anc, nx = (x, pos), (x - 20, pos), (x + 5, pos + 4), 'start', (x - 10, pos - 4)
            elif side == 'r':
                p0, p1, tx, anc, nx = (x + w, pos), (x + w + 20, pos), (x + w - 5, pos + 4), 'end', (x + w + 10, pos - 4)
            elif side == 't':
                p0, p1, tx, anc, nx = (pos, y), (pos, y - 20), (pos, y + 14), 'middle', (pos + 7, y - 6)
            else:
                p0, p1, tx, anc, nx = (pos, y + h), (pos, y + h + 20), (pos, y + h - 6), 'middle', (pos + 7, y + h + 14)
            self.wire([p0, p1])
            self.text(tx[0], tx[1], lab, 10.5, anc, INK)
            if num != '':
                self.text(nx[0], nx[1], str(num), 9.5, 'middle', GREY)
            out[key] = p1
        return out

    def note(self, x, y, w, h, rows, size=11.5, fill=YEL):
        self.rect(x, y, w, h, fill, '#c9b26b', rx=6, sw=1)
        self.lines(x + 10, y + 18, rows, size)

    def save(self, name):
        os.makedirs(OUT, exist_ok=True)
        body = '\n'.join(self.el)
        svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w}" height="{self.h}" '
               f'viewBox="0 0 {self.w} {self.h}" font-family="Segoe UI, Arial, Helvetica, sans-serif">\n'
               f'<title>{esc(self.title)}</title>\n'
               f'<rect width="{self.w}" height="{self.h}" fill="#ffffff"/>\n{body}\n'
               f'<text x="{self.w - 8}" y="{self.h - 8}" font-size="10" text-anchor="end" fill="#999">'
               f'Battery Guardian - {esc(self.title)} - tools/gen_diagrams.py</text>\n</svg>\n')
        with open(os.path.join(OUT, name), 'w', encoding='utf-8', newline='\n') as f:
            f.write(svg)
        print('wrote', name)


# ================================================================ diagrams
def d_block():
    s = Svg(1040, 660, 'Block diagram')
    yp, yn = 100, 160
    # charger, switch, shunt, battery
    s.box(20, 60, 130, 130, ['CHARGER', 'CC/CV, correct', 'type and voltage', 'for the battery'])
    s.text(140, yp - 6, '+', 14, 'middle', RED, 'bold'); s.text(140, yn - 6, '−', 14, 'middle', NEG, 'bold')
    f1 = s.place('fuse', 195, yp, color=RED)
    s.text(195, yp - 12, 'F1', 11, 'middle', RED, 'bold')
    s.wire([(150, yp), f1['a']], RED, 2.6)
    s.wire([f1['b'], (290, yp)], RED, 2.6)
    s.box(290, 62, 190, 76, ['CHARGER SWITCH', 'Q1 + Q2 back to back', 'VOM1271 gate driver', ('◄ PB12 CHG_EN', BLUE)],
          fill='#fdecea', stroke=RED, size=11)
    s.wire([(480, yp), (550, yp)], RED, 2.6)
    f2 = s.place('fuse', 580, yp, color=RED)
    s.text(580, yp - 12, 'F2 (at the battery)', 11, 'middle', RED, 'bold')
    s.wire([(610, yp), (670, yp)], RED, 2.6)
    s.box(670, 50, 140, 150, ['BATTERY', 'lithium: own BMS', 'lead-acid: vented', '', 'NTC1, NTC2 and', 'TH1 glued on it'])
    s.text(682, yp - 6, '+', 14, 'middle', RED, 'bold'); s.text(682, yn - 6, '−', 14, 'middle', NEG, 'bold')
    s.wire([(150, yn), (290, yn)], NEG, 2.6)
    s.box(290, yn - 16, 190, 32, ['SHUNT 5 mΩ + INA180 ► PA2'], fill='#eceff1', stroke=NEG, size=11)
    s.wire([(480, yn), (670, yn)], NEG, 2.6)
    s.dot(520, yn, NEG); s.text(526, yn + 16, 'GND = battery −', 11, 'start', NEG)
    # loads
    s.box(860, 60, 160, 70, ['LOADS', 'on the battery side,', 'or via load switch PB13'], size=11)
    s.wire([(810, 85), (860, 85)], RED, 2.2); s.wire([(810, 115), (860, 115)], NEG, 2.2)
    # thermostat + hardware OV into the driver
    s.wire([(760, 50), (760, 42), (420, 42), (420, 62)], ORANGE, 1.6, '6 4', True)
    s.text(590, 37, 'TH1 70 °C thermostat (on the battery) in series with the driver LED', 11, 'middle', ORANGE)
    s.wire([(990, 262), (1025, 262), (1025, 22), (340, 22), (340, 62)], PURPLE, 1.6, '6 4', True)
    s.text(680, 17, 'hardware over-voltage: LM393 output pulls Q3 base low = switch OFF', 11, 'middle', PURPLE)
    # taps
    s.dot(250, yp, RED); s.vhop(250, yp, 215, [yn], RED, 1.8)
    s.dot(520, yp, RED); s.vhop(520, yp, 215, [yn], RED, 1.8)
    s.wire([(205, 215), (430, 215)], RED, 1.8); s.dot(250, 215, RED)
    s.wire([(520, 215), (890, 215)], RED, 1.8); s.dot(520, 215, RED)
    for x in (205, 430):
        s.wire([(x, 215), (x, 235)], RED, 1.8, arrow=True)
    for x in (545, 690, 890):
        s.wire([(x, 215), (x, 235)], RED, 1.8, arrow=True)
    s.dot(545, 215, RED); s.dot(690, 215, RED)
    s.text(437, 230, 'D1', 10.5, 'start', RED); s.text(552, 230, 'D2, JP1', 10.5, 'start', RED)
    s.box(140, 236, 130, 52, ['charger divider', '► PA1 (VCHG)'], size=11)
    s.box(380, 236, 200, 52, ['POWER SUPPLY', 'diode-OR, LM5164 → 5 V'], size=11)
    s.box(610, 236, 160, 52, ['battery divider', '► PA0 (VBAT)'], size=11)
    s.box(790, 236, 200, 52, ['HW OVER-VOLTAGE', 'LM393 + TL431'], fill='#f3e5f5', stroke=PURPLE, size=11)
    # MCU
    s.rect(380, 340, 280, 190, '#e3f2fd', BLUE, sw=2)
    s.lines(520, 368, [('STM32F103C8 "Blue Pill"', BLUE, 1), 'or STM32F429 (same pins)', '',
                       'protection engine every 100 ms', 'fault latch + statistics in flash',
                       'serial console 115200 8N1'], 12, 18, 'middle')
    s.wire([(205, 288), (205, 316), (420, 316), (420, 340)], BLUE, 1.6, arrow=True)
    s.wire([(480, 288), (480, 340)], RED, 1.8, arrow=True); s.text(486, 322, '5 V', 11, 'start', RED)
    s.wire([(690, 288), (690, 316), (620, 316), (620, 340)], BLUE, 1.6, arrow=True)
    left = [('NTC1, NTC2 on the battery', 'PA3, PA4'), ('water probe (box bottom)', 'PA5'),
            ('BME280 air T / RH / pressure', 'I2C PB6/PB7'), ('MPU-6050 impact/fall/tilt', 'I2C PB6/PB7'),
            ('vibration switch (option)', 'PA7')]
    for i, (a, b) in enumerate(left):
        y = 360 + i * 44
        s.box(20, y, 250, 34, [a], size=11)
        s.wire([(270, y + 17), (380, y + 17)], BLUE, 1.5, arrow=True)
        s.text(325, y + 12, b, 10.5, 'middle', BLUE)
    right = [('PB14', 'buzzer (active 5 V, via NPN)'), ('PB0 / PB1', 'red / green LED'),
             ('PA8', 'button: mute / 3 s clear'), ('10 pins', 'DIP switch ×10'),
             ('PA9 / PA10', 'USB-UART console'), ('PB13', 'load switch (option)')]
    for i, (a, b) in enumerate(right):
        y = 352 + i * 40
        s.box(770, y, 250, 30, [b], size=11)
        s.wire([(660, y + 15), (770, y + 15)], BLUE, 1.5, arrow=(i not in (2, 3)))
        if i in (2, 3):
            s.wire([(770, y + 15), (660, y + 15)], BLUE, 1.5, arrow=True)
        s.text(715, y + 10, a, 10.5, 'middle', BLUE)
    s.lines(20, 600, [('Red = charger / battery "+"   dark = "−" / GND   blue = signals   dashed = hardware '
                       'cut-offs that work without the MCU', GREY)], 11)
    s.lines(20, 620, [('Details: docs/04_hardware_guide.md §1 and §4. Values: hardware/bom.csv.', GREY)], 11)
    s.save('01_block_diagram.svg')


def d_power():
    s = Svg(1000, 560, 'Power supply (U1 LM5164, D1, D2, JP1)')
    # inputs
    s.term(60, 120, RED); s.lines(52, 96, [('CHARGER + (after F1)', RED, 1)], 11, anchor='start')
    d1 = s.place('schottky', 150, 120, color=RED)
    s.text(150, 106, 'D1 SS110', 11, 'middle', RED)
    s.wire([(60, 120), d1['a']], RED); s.wire([d1['k'], (230, 120), (230, 180)], RED)
    s.term(60, 240, RED); s.lines(52, 266, [('BATTERY + (after F2)', RED, 1)], 11)
    jp = s.place('jumper', 120, 240, color=RED)
    s.text(120, 226, 'JP1', 11, 'middle', RED, 'bold')
    d2 = s.place('schottky', 190, 240, color=RED)
    s.text(190, 226, 'D2 SS110', 11, 'middle', RED)
    s.wire([(60, 240), jp['a']], RED); s.wire([jp['b'], d2['a']], RED)
    s.wire([d2['k'], (230, 240), (230, 180)], RED)
    s.dot(230, 180, RED)
    # IC
    p = s.ic(420, 150, 160, 200, 'U1 LM5164', [
        ('vin', 'VIN', 'l', 180, 2), ('en', 'EN/UVLO', 'l', 220, 3), ('ron', 'RON', 'l', 260, 4),
        ('gnd', 'GND', 'l', 320, 1), ('bst', 'BST', 'r', 180, 7), ('sw', 'SW', 'r', 220, 8),
        ('pg', 'PGOOD', 'r', 290, 6), ('fb', 'FB', 'r', 320, 5)], sub='6-100 V buck, 1 A')
    s.text(500, 345, 'EP to GND copper', 9.5, 'middle', GREY)
    s.wire([(230, 180), p['vin']], RED)
    s.dot(290, 180, RED); s.dot(370, 180, RED)
    c = s.place('cap', 290, 200, 90); s.gnd(290, 220)
    s.lines(250, 250, ['C_IN', '2 × 2.2 µF', '100 V X7R'], 10.5, 13, 'middle')
    s.wire([p['en'], (370, 220), (370, 180)])
    s.text(372, 236, 'EN to VIN', 9.5, 'start', GREY)
    s.wire([p['ron'], (340, 260), (340, 270)])
    r = s.place('res', 340, 300, 90); s.gnd(340, 330)
    s.lines(300, 296, ['R_RON', '42.2 k'], 10.5, 13, 'end')
    s.wire([p['gnd'], (390, 320), (390, 360)]); s.gnd(390, 360)
    # right side
    s.wire([p['bst'], (610, 180)])
    cb = s.place('cap', 610, 200, 90)
    s.lines(622, 196, ['C_BST', '2.2 nF'], 10.5, 13)
    s.wire([p['sw'], (650, 220)]); s.dot(610, 220); s.dot(640, 220)
    ind = s.place('ind', 680, 220)
    s.text(680, 206, 'L 68 µH', 11, 'middle')
    s.wire([(710, 220), (960, 220)], RED, 1.8)
    for x in (760, 800, 900):
        s.dot(x, 220, RED)
    # ripple network (type 3, LM5164 datasheet section 6/7)
    s.wire([(640, 220), (640, 230)])
    ra = s.place('res', 640, 260, 90)
    s.lines(652, 252, ['R_A 453 k'], 10.5)
    s.dot(640, 290)
    ca = s.place('cap', 700, 290)
    s.text(704, 312, 'C_A 3300 pF', 10.5, 'middle')
    s.wire([(640, 290), ca['a']]); s.wire([ca['b'], (760, 290), (760, 220)])
    s.wire([(640, 290), (640, 310)])
    cbb = s.place('cap', 640, 330, 90)
    s.lines(652, 338, ['C_B 56 pF'], 10.5)
    s.text(604, 286, 'n.c.', 10, 'start', GREY)
    s.wire([p['fb'], (610, 320), (610, 370), (800, 370)]); s.wire([(640, 350), (640, 370)]); s.dot(640, 370)
    # feedback divider + output caps
    s.wire([(800, 220), (800, 250)])
    s.place('res', 800, 280, 90); s.lines(814, 276, ['R_FB1', '158 k'], 10.5, 13)
    s.wire([(800, 310), (800, 340)]); s.dot(800, 370)
    s.place('res', 800, 400, 90); s.wire([(800, 340), (800, 370)])
    s.lines(814, 396, ['R_FB2', '49.9 k'], 10.5, 13); s.gnd(800, 430)
    s.place('cap', 900, 240, 90); s.gnd(900, 260)
    s.lines(912, 236, ['C_OUT', '2 × 22 µF', '25 V X7R'], 10.5, 13)
    s.term(960, 220, RED); s.lines(958, 200, [('5 V', RED, 1)], 12, anchor='end')
    s.note(20, 410, 740, 130, [
        ('Where the 5 V goes: Blue Pill "5V" pin (its own regulator makes 3.3 V), buzzer, LM393.', INK, 1),
        'V_OUT = 1.2 V × (1 + R_FB1 / R_FB2) = 1.2 × (1 + 158/49.9) = 5.0 V.   R_RON = V_OUT × 2500 / f_SW(kHz) → 300 kHz.',
        'Ripple network "type 3" (R_A, C_A, C_B) and the other parts: from the LM5164 datasheet 12 V example',
        '→ check the 5 V ripple and stability with an oscilloscope [UNCONFIRMED, docs/07 B2].',
        'JP1 removed = electronics powered from the charger only (no drain on a stored battery; load cut-off inactive).',
        'Cheaper for classes A/B: LM2596-5.0 module instead of U1 (4.5-40 V, higher no-load current).'], 11)
    s.save('02_power_supply.svg')


def d_switch():
    s = Svg(1000, 560, 'Charger switch (U3 VOM1271, Q1/Q2, Q3, TH1)')
    y = 80
    s.term(60, y, RED); s.text(52, y - 14, 'CHARGER +', 12, 'start', RED, 'bold')
    f1 = s.place('fuse', 150, y, color=RED); s.text(150, y - 12, 'F1', 11, 'middle', RED, 'bold')
    s.wire([(60, y), f1['a']], RED, 2.4)
    q1 = s.place('nmos', 400, y + 15, -90)
    q2 = s.place('nmos', 520, y + 15, -90, mirror=True)
    s.wire([f1['b'], q1['d']], RED, 2.4)
    s.wire([q1['s'], q2['s']], RED, 2.4)
    f2 = s.place('fuse', 780, y, color=RED); s.text(780, y - 12, 'F2 (at the battery)', 11, 'middle', RED, 'bold')
    s.wire([q2['d'], f2['a']], RED, 2.4)
    s.wire([f2['b'], (900, y)], RED, 2.4); s.term(900, y, RED)
    s.text(908, y - 14, 'BATTERY +', 12, 'end', RED, 'bold')
    s.text(400, y - 26, 'Q1', 12, 'middle', INK, 'bold'); s.text(520, y - 26, 'Q2', 12, 'middle', INK, 'bold')
    s.text(460, y - 42, 'IRLZ44N ×2 (class C: IRL540N)', 11, 'middle', GREY)
    s.text(335, y + 18, 'D', 10, 'middle', GREY); s.text(430, y + 18, 'S', 10, 'middle', GREY)
    s.text(490, y + 18, 'S', 10, 'middle', GREY); s.text(585, y + 18, 'D', 10, 'middle', GREY)
    s.dot(460, y)
    s.text(600, 128, 'sources joined: the body diodes face each other,', 10.5, 'start', GREY)
    s.text(600, 142, 'so nothing flows in either direction when OFF', 10.5, 'start', GREY)
    # gates
    s.wire([q1['g'], (400, 150), (520, 150), q2['g']])
    s.vhop(460, y, 290, [150])
    # VOM1271
    v = s.ic(200, 220, 120, 100, 'U3 VOM1271', [
        ('a', 'LED A', 'l', 250, 1), ('k', 'LED K', 'l', 290, 2),
        ('op', 'OUT +', 'r', 250, ''), ('om', 'OUT −', 'r', 290, '')], sub='photovoltaic')
    s.text(260, 336, '8.4 V typ. open circuit at 10 mA', 9.5, 'middle', GREY)
    r8 = s.place('res', 380, 250)
    s.text(380, 240, 'R8 100 Ω', 10.5, 'middle')
    s.wire([v['op'], r8['a']]); s.wire([r8['b'], (430, 250), (430, 150)]); s.dot(430, 150)
    s.wire([(500, 150), (500, 190)]); s.dot(500, 150)
    s.place('res', 500, 220, 90); s.lines(512, 216, ['R7 10 M', 'gate-', 'source'], 10.5, 13)
    s.wire([(500, 250), (500, 290)])
    s.wire([v['om'], (500, 290)]); s.dot(460, 290)
    # LED side
    s.flag(80, 250, '3.3 V')
    r4 = s.place('res', 130, 250); s.text(130, 240, 'R4 180 Ω', 10.5, 'middle')
    s.wire([(80, 250), r4['a']]); s.wire([r4['b'], v['a']])
    s.wire([v['k'], (170, 290), (170, 335)])
    th = s.place('thermo', 170, 360, 90, color=ORANGE)
    s.lines(186, 352, [('TH1 KSD9700 70 °C, normally closed', ORANGE, 1),
                       ('glued ON THE BATTERY (2 wires);', ORANGE), ('opens = LED off = switch OFF', ORANGE)], 10.5, 13)
    s.wire([(170, 385), (170, 410)])
    q3 = s.place('npn', 155, 435)
    s.text(196, 440, 'Q3 MMBT3904', 10.5, 'start')
    s.wire([q3['e'], (170, 470)]); s.gnd(170, 470)
    r5 = s.place('res', 70, 435); s.text(70, 425, 'R5 1 k', 10.5, 'middle')
    s.text(36, 439, 'PB12', 12, 'end', BLUE, 'bold')
    s.wire([r5['b'], q3['b']]); s.dot(115, 435)
    s.wire([(115, 435), (115, 450)])
    s.place('res', 115, 480, 90); s.gnd(115, 510)
    s.lines(60, 476, ['R6', '100 k'], 10.5, 13)
    s.wire([(120, 435), (120, 400), (20, 400)], PURPLE); s.dot(120, 435)
    s.text(22, 394, 'LM393 OUT (pin 1)', 10.5, 'start', PURPLE, 'bold')
    s.note(600, 190, 385, 330, [
        ('How it works', INK, 1),
        'PB12 high → Q3 on → about 10 mA through the VOM1271 LED',
        '   (3.3 − 1.4 − 0.1) V / 180 Ω.',
        'The VOM1271 output is an isolated solar cell: it lifts the',
        '   gates about 8 V above the sources at ANY battery voltage.',
        'Turn-on ≈ 6 ms (96 nC / 15 µA): a gentle soft start.',
        '',
        ('Three ways to OFF, each enough on its own:', INK, 1),
        '• PB12 low, or the MCU in reset / unpowered (R6 pull-down)',
        '• TH1 opens at 70 °C (no firmware involved)',
        '• LM393 output pulls Q3 base low (battery over-voltage)',
        '',
        ('Heat:', INK, 1),
        '   P = I² × R_DS(on) per MOSFET: 25 mΩ (IRLZ44N, V_GS 5 V)',
        '   → heatsink above about 4 A (docs/04 §4.5)',
        'Turn-off time with this gate load: [UNCONFIRMED, measure]'], 11)
    s.save('03_charger_switch.svg')


def d_ov():
    s = Svg(980, 470, 'Hardware over-voltage cut-off (U5 LM393, U6 TL431)')
    cmp = s.place('comp', 500, 220)
    s.text(545, 185, 'U5A LM393', 12, 'start', INK, 'bold')
    s.text(445, 200, '2', 9.5, 'middle', GREY); s.text(445, 230, '3', 9.5, 'middle', GREY)
    s.text(548, 214, '1', 9.5, 'middle', GREY); s.text(508, 186, '8', 9.5, 'middle', GREY)
    s.text(508, 262, '4', 9.5, 'middle', GREY)
    s.wire([cmp['v'], (500, 130)]); s.flag(500, 130, '5 V')
    s.wire([cmp['g'], (500, 275)]); s.gnd(500, 275)
    # battery divider
    s.term(60, 320, RED); s.text(52, 306, 'BATTERY +', 12, 'start', RED, 'bold')
    ra = s.place('res', 150, 320); s.text(150, 344, 'R10 = R_a (table)', 10.5, 'middle')
    s.wire([(60, 320), ra['a']], RED); s.wire([ra['b'], (260, 320), (400, 320), (400, 205), cmp['m']])
    s.dot(260, 320)
    s.wire([(260, 320), (260, 340)])
    s.place('res', 260, 370, 90); s.lines(274, 366, ['R11 = R_b', '10 k 1 %'], 10.5, 13); s.gnd(260, 400)
    # reference
    s.flag(330, 70, '5 V')
    s.place('res', 330, 100, 90); s.lines(316, 96, ['R9', '1 k'], 10.5, 13, 'end')
    s.wire([(330, 130), (330, 160)]); s.dot(330, 150)
    t = s.place('tl431', 330, 190)
    s.lines(344, 200, ['U6 TL431B', '2.495 V'], 10.5, 13)
    s.wire([t['ref'], (290, 190), (290, 150), (330, 150)])
    s.wire([t['a'], (330, 230)]); s.gnd(330, 230)
    s.wire([(330, 150), (420, 150), (420, 235), cmp['p']])  # crosses the divider wire: no dot, no joint
    # output
    s.wire([cmp['o'], (700, 220)], PURPLE, 1.8, arrow=True)
    s.lines(560, 244, [('to Q3 base (charger switch, docs/04 §4.5)', PURPLE, 1),
                       ('open collector: LOW = switch OFF', PURPLE)], 11, 15)
    s.note(600, 30, 360, 140, [
        ('Trip voltage', INK, 1),
        'V_trip = 2.495 V × (1 + R_a / R_b)',
        'R_a = 10 k × (V_trip / 2.495 − 1)',
        'about 3 % above the firmware latch (v_max × cells),',
        'so the firmware normally acts first.',
        'No hysteresis: chatter near the trip point is expected.'], 11)
    rows = [('Battery', 'trip', 'R_a (E96)'), ('3S Li-ion', '13.1 V', '42.2 k'), ('4S LiFePO4', '15.5 V', '52.3 k'),
            ('12 V AGM', '16.1 V', '54.9 k'), ('24 V AGM', '32.1 V', '118 k'), ('7S Li-ion', '30.6 V', '113 k'),
            ('20S Li-ion', '87.5 V', '2 × 169 k')]
    x0, y0 = 600, 290
    s.rect(x0, y0 - 16, 360, 22 * len(rows) + 6, '#fff', '#bbb', rx=4, sw=1)
    for i, r in enumerate(rows):
        w = 'bold' if i == 0 else 'normal'
        s.text(x0 + 10, y0 + i * 22, r[0], 11, 'start', INK, w)
        s.text(x0 + 170, y0 + i * 22, r[1], 11, 'start', INK, w)
        s.text(x0 + 260, y0 + i * 22, r[2], 11, 'start', INK, w)
    s.note(20, 420, 540, 36, ['Spare channel U5B: IN+ to GND, IN− to VREF (output low, not connected).'], 11)
    s.save('04_hw_overvoltage.svg')


def d_measure():
    s = Svg(1000, 640, 'Measurement circuits (dividers, current, NTC, water)')
    s.text(20, 28, 'A. Voltage dividers (same values on both)', 14, 'start', INK, 'bold')
    for x, top, pin, lab in ((90, 'BATTERY +', 'PA0', 'VBAT'), (330, 'CHARGER + (switch side)', 'PA1', 'VCHG')):
        s.term(x, 60, RED); s.text(x + 10, 56, top, 11, 'start', RED, 'bold')
        s.wire([(x, 60), (x, 75)], RED)
        s.place('res', x, 105, 90); s.lines(x - 14, 100, ['R_top'], 10.5, anchor='end')
        s.wire([(x, 135), (x, 185)]); s.dot(x, 160)
        s.place('res', x, 215, 90); s.lines(x - 14, 210, ['R_bottom'], 10.5, anchor='end'); s.gnd(x, 245)
        s.wire([(x, 160), (x + 130, 160)]); s.dot(x + 70, 160)
        s.place('cap', x + 70, 180, 90); s.gnd(x + 70, 200)
        s.lines(x + 80, 196, ['100 nF', 'at the pin'], 10, 12)
        s.text(x + 134, 164, f'{pin} ({lab})', 12, 'start', BLUE, 'bold')
    rows = [('Class', 'R_top / R_bottom', 'full scale', 'set vdiv'), ('A ≤ 16 V', '100 k / 22 k', '18.3 V', '5.545'),
            ('B ≤ 33 V', '100 k / 10 k', '36.3 V', '11.0'), ('C ≤ 100 V', '2 × 165 k / 10 k', '112 V', '34.0')]
    s.rect(30, 282, 470, 96, '#fff', '#bbb', rx=4, sw=1)
    for i, r in enumerate(rows):
        w = 'bold' if i == 0 else 'normal'
        for j, xx in enumerate((40, 130, 290, 400)):
            s.text(xx, 302 + i * 22, r[j], 11, 'start', INK, w)

    s.text(540, 28, 'B. Charge current (low side)', 14, 'start', INK, 'bold')
    p = s.ic(720, 90, 110, 70, 'U2 INA180A2', [
        ('vs', 'VS', 't', 775, ''), ('m', 'IN−', 'b', 745, ''), ('p', 'IN+', 'b', 805, ''),
        ('g', 'GND', 'l', 140, ''), ('o', 'OUT', 'r', 125, '')], sub='gain 50')
    s.wire([p['vs'], (775, 60)]); s.flag(775, 60, '3.3 V')
    s.wire([p['g'], (690, 160)]); s.gnd(690, 160)
    s.wire([p['o'], (900, 125)], BLUE); s.text(905, 129, 'PA2 (ICHG)', 12, 'start', BLUE, 'bold')
    s.term(580, 250, NEG); s.text(572, 276, 'CHARGER −', 11, 'start', NEG, 'bold')
    sh = s.place('res', 775, 250, color=NEG)
    s.text(775, 278, 'R_SHUNT 5 mΩ 2 W (2512)', 10.5, 'middle', NEG)
    s.wire([(580, 250), sh['a']], NEG, 2.4); s.wire([sh['b'], (960, 250)], NEG, 2.4); s.term(960, 250, NEG)
    s.text(968, 276, 'BATTERY − = GND', 11, 'end', NEG, 'bold')
    s.dot(900, 250, NEG); s.gnd(900, 250, NEG)
    s.wire([p['m'], (745, 250)], ORANGE, 1.2); s.dot(745, 250, ORANGE)
    s.wire([p['p'], (805, 250)], ORANGE, 1.2); s.dot(805, 250, ORANGE)
    s.text(740, 232, 'Kelvin', 10, 'end', ORANGE); s.text(810, 232, 'sense', 10, 'start', ORANGE)
    s.wire([(700, 300), (620, 300)], NEG, 1.4, arrow=True)
    s.text(705, 304, 'charge current returns to the charger', 10.5, 'start', NEG)
    s.lines(560, 330, ['Full scale = (3.3 − 0.03) V / (50 × R_SHUNT): 5 mΩ → 13 A, 10 mΩ → 6.5 A, 20 mΩ → 3.3 A.',
                       'One direction only (charge current). Sense wires straight from the shunt pads.'], 10.5, 15)

    s.text(20, 418, 'C. Battery temperature (NTC1 PA3, NTC2 PA4)', 14, 'start', INK, 'bold')
    for x, pin, n in ((90, 'PA3', 'NTC1'), (300, 'PA4', 'NTC2')):
        s.flag(x, 450, '3.3 V'); s.wire([(x, 450), (x, 465)])
        s.place('res', x, 495, 90); s.lines(x - 14, 490, ['10 k 1 %'], 10.5, anchor='end')
        s.wire([(x, 525), (x, 545)]); s.dot(x, 535)
        s.place('ntc', x, 575, 90, color=ORANGE); s.gnd(x, 605)
        s.lines(x - 14, 570, [(n, ORANGE, 1), ('10 k B3950', ORANGE)], 10.5, 13, 'end')
        s.wire([(x, 535), (x + 110, 535)]); s.dot(x + 60, 535)
        s.place('cap', x + 60, 555, 90); s.gnd(x + 60, 575)
        s.text(x + 114, 539, pin, 12, 'start', BLUE, 'bold')
    s.lines(20, 628, [('NTC on the cell surface, insulated with heat-shrink (cans are live).', GREY)], 10.5)

    s.text(540, 418, 'D. Water probe (PA5)', 14, 'start', INK, 'bold')
    s.flag(600, 450, '3.3 V'); s.wire([(600, 450), (600, 465)])
    s.place('res', 600, 495, 90); s.lines(586, 490, ['1 M'], 10.5, anchor='end')
    s.wire([(600, 525), (600, 560)]); s.dot(600, 535)
    s.wire([(600, 535), (730, 535)]); s.dot(670, 535)
    s.place('cap', 670, 555, 90); s.gnd(670, 575)
    s.text(734, 539, 'PA5 (WATER)', 12, 'start', BLUE, 'bold')
    s.rect(585, 560, 30, 6, '#b0bec5', NEG, rx=1, sw=1); s.rect(585, 574, 30, 6, '#b0bec5', NEG, rx=1, sw=1)
    s.wire([(600, 580), (600, 595)]); s.gnd(600, 595)
    s.raw('<path d="M628 566q4 6 0 9q-4 -3 0 -9Z" fill="#4fc3f7"/>')
    s.lines(692, 586, ['probe A / probe B: two bare traces or two stainless', 'screws, 1-2 mm apart, at the LOWEST point of the box.',
                       'Dry = 1000 ‰. Below 500 ‰ (set water) → DANGER 25.'], 10.5, 13)
    s.save('05_measurement.svg')


def d_ui():
    s = Svg(1000, 470, 'Buzzer, LEDs, button, vibration switch, DIP switch, I2C')
    s.text(20, 28, 'Buzzer (PB14)', 14, 'start', INK, 'bold')
    s.flag(160, 70, '5 V'); s.wire([(160, 70), (160, 85)])
    s.rect(140, 85, 40, 34, '#fff', INK, rx=3, sw=1.6); s.text(160, 107, 'BZ1', 11, 'middle', INK, 'bold')
    s.lines(132, 96, ['active 5 V', 'buzzer'], 10.5, 13, 'end')
    s.wire([(160, 119), (160, 155)])
    s.wire([(160, 75), (230, 75), (230, 87)]); s.dot(160, 75)
    d = s.place('diode', 230, 120, -90); s.text(240, 124, '1N4148', 10.5)
    s.wire([(230, 145), (230, 150), (160, 150)]); s.dot(160, 150)
    q = s.place('npn', 145, 180); s.text(172, 200, 'MMBT3904', 10.5, 'start')
    s.wire([q['e'], (160, 215)]); s.gnd(160, 215)
    r = s.place('res', 70, 180); s.text(70, 170, '1 k', 10.5, 'middle')
    s.text(36, 184, 'PB14', 12, 'end', BLUE, 'bold')
    s.wire([r['b'], q['b']]); s.dot(108, 180)
    s.wire([(108, 180), (108, 195)]); s.place('res', 108, 225, 90); s.gnd(108, 255)
    s.text(96, 230, '100 k', 10.5, 'end')

    s.text(330, 28, 'LEDs (PB0 red, PB1 green)', 14, 'start', INK, 'bold')
    for i, (pin, col, name) in enumerate((('PB0', RED, 'red'), ('PB1', GREEN, 'green'))):
        y = 70 + i * 60
        s.text(366, y + 4, pin, 12, 'end', BLUE, 'bold')
        rr = s.place('res', 410, y); s.text(410, y - 10, '330 Ω', 10.5, 'middle')
        l = s.place('led', 495, y, color=col); s.text(495, y + 22, name, 10.5, 'middle', col)
        s.wire([rr['b'], l['a']]); s.wire([l['k'], (540, y), (540, y + 10)]); s.gnd(540, y + 10)
    s.text(330, 200, 'high = on. PC13 = Blue Pill on-board LED (heartbeat, low = on).', 10.5, 'start', GREY)

    s.text(640, 28, 'Button (PA8), vibration switch (PA7)', 14, 'start', INK, 'bold')
    for i, (pin, kind, name) in enumerate((('PA8', 'button', 'SW2 IP67 push button'),
                                           ('PA7', 'button', 'SW1 SW-18010P (option)'))):
        y = 75 + i * 70
        s.text(676, y + 4, pin, 12, 'end', BLUE, 'bold')
        s.wire([(680, y), (705, y)])
        b = s.place(kind, 730, y)
        s.wire([b['b'], (790, y), (790, y + 8)]); s.gnd(790, y + 8)
        s.text(810, y + 4, name, 10.5)
    s.text(640, 205, 'internal pull-ups; switch to GND.', 10.5, 'start', GREY)
    s.text(640, 220, 'short = mute, 3 s = clear (PA8). PA7 interrupt on falling edge.', 10.5, 'start', GREY)

    s.text(20, 290, 'DIP switch SW3 (10 positions, each to GND, ON = 1)', 14, 'start', INK, 'bold')
    pins = ['PA6', 'PA15', 'PB3', 'PB4', 'PB5', 'PB8', 'PB9', 'PB10', 'PB11', 'PB15']
    use = ['chem', 'chem', 'chem', 'cells', 'cells', 'cells', 'cells', 'cells', 'cells', 'long-life']
    bit = ['bit 0', 'bit 1', 'bit 2', 'bit 0', 'bit 1', 'bit 2', 'bit 3', 'bit 4', 'bit 5', '']
    s.rect(30, 330, 520, 70, '#e53935', '#b71c1c', rx=4, sw=1.4)
    for i in range(10):
        x = 50 + i * 50
        s.rect(x, 342, 30, 46, '#fff', '#b71c1c', rx=2, sw=1)
        s.rect(x + 6, 346, 18, 18, '#424242', '#424242', rx=1, sw=1)
        s.text(x + 15, 324, str(i + 1), 11, 'middle', INK, 'bold')
        s.text(x + 15, 416, pins[i], 10.5, 'middle', BLUE, 'bold')
        s.text(x + 15, 431, use[i], 9.5, 'middle', GREY)
        s.text(x + 15, 444, bit[i], 9.5, 'middle', GREY)
    s.text(560, 340, 'ON', 11, 'start', INK, 'bold'); s.text(560, 396, 'OFF', 11, 'start', INK)
    s.lines(600, 290, [('I2C bus (PB6 SCL, PB7 SDA)', INK, 1)], 14)
    s.rect(600, 310, 150, 80, '#7b1fa2', '#4a148c', rx=4)
    s.lines(675, 334, [('BME280', '#fff', 1), ('module', '#fff'), ('0x76 / 0x77', '#fff')], 11, 15, 'middle')
    s.rect(780, 310, 150, 80, '#1976d2', '#0d47a1', rx=4)
    s.lines(855, 334, [('MPU-6050', '#fff', 1), ('GY-521 (option)', '#fff'), ('0x68 / 0x69', '#fff')], 11, 15, 'middle')
    s.lines(600, 412, ['VIN/VCC → 3.3 V, GND → GND, SCL → PB6, SDA → PB7.',
                       '4.7 k pull-ups to 3.3 V (usually on the modules; with both',
                       'modules the parallel value must stay above about 2 k). Cable < 30 cm.'], 10.5, 14)
    s.save('06_ui_circuits.svg')


def d_bluepill():
    s = Svg(1060, 840, 'Blue Pill wiring (pin by pin)')
    left = ['B12', 'B13', 'B14', 'B15', 'A8', 'A9', 'A10', 'A11', 'A12', 'A15', 'B3', 'B4', 'B5', 'B6', 'B7',
            'B8', 'B9', '5V', 'G', '3.3']
    right = ['VB', 'C13', 'C14', 'C15', 'A0', 'A1', 'A2', 'A3', 'A4', 'A5', 'A6', 'A7', 'B0', 'B1', 'B10',
             'B11', 'R', '3.3', 'G', 'G']
    lconn = {'B12': ('Q3 base via R5 1 k (R6 100 k to GND) - CHARGER SWITCH', RED),
             'B13': ('load switch driver (option)', INK), 'B14': ('buzzer NPN base via 1 k', INK),
             'B15': ('DIP 10 - long-life', GREY), 'A8': ('button SW2 → GND', INK),
             'A9': ('TX → USB-UART RX', PURPLE), 'A10': ('RX ← USB-UART TX', PURPLE),
             'A11': ('- (not used)', '#aaa'), 'A12': ('- (not used)', '#aaa'),
             'A15': ('DIP 2 - chemistry bit 1', GREY), 'B3': ('DIP 3 - chemistry bit 2', GREY),
             'B4': ('DIP 4 - cells bit 0', GREY), 'B5': ('DIP 5 - cells bit 1', GREY),
             'B6': ('I2C SCL → BME280, MPU-6050', BLUE), 'B7': ('I2C SDA → BME280, MPU-6050', BLUE),
             'B8': ('DIP 6 - cells bit 2', GREY), 'B9': ('DIP 7 - cells bit 3', GREY),
             '5V': ('5 V in from the LM5164', RED), 'G': ('GND (battery −)', NEG),
             '3.3': ('3.3 V out → INA180, NTC/water pull-ups, I2C modules', ORANGE)}
    rconn = {'VB': ('- (not used)', '#aaa'), 'C13': ('on-board LED: heartbeat', INK),
             'C14': ('- (32 kHz crystal pins)', '#aaa'), 'C15': ('- (32 kHz crystal pins)', '#aaa'),
             'A0': ('VBAT divider + 100 nF', BLUE), 'A1': ('VCHG divider + 100 nF', BLUE),
             'A2': ('INA180 OUT', BLUE), 'A3': ('NTC1 + 10 k to 3.3 V, 100 nF', BLUE),
             'A4': ('NTC2 + 10 k to 3.3 V, 100 nF', BLUE), 'A5': ('water probe + 1 M to 3.3 V, 100 nF', BLUE),
             'A6': ('DIP 1 - chemistry bit 0', GREY), 'A7': ('vibration switch → GND (option)', INK),
             'B0': ('red LED via 330 Ω', RED), 'B1': ('green LED via 330 Ω', GREEN),
             'B10': ('DIP 8 - cells bit 4', GREY), 'B11': ('DIP 9 - cells bit 5', GREY),
             'R': ('- (reset)', '#aaa'), '3.3': ('- (3.3 V, use the other pin)', '#aaa'),
             'G': ('GND', NEG)}
    bx, by, bw = 430, 70, 200
    pitch = 28
    s.rect(bx, by, bw, pitch * 20 + 30, '#1565c0', '#0d47a1', rx=8, sw=2)
    s.rect(bx + 50, by + 200, 100, 100, '#263238', '#000', rx=3)
    s.lines(bx + 100, by + 245, [('STM32', '#fff', 1), ('F103C8T6', '#fff')], 11, 15, 'middle')
    s.text(bx + bw / 2, by - 30, 'Blue Pill, top view - pins named as on its silkscreen', 13, 'middle', INK, 'bold')
    s.text(bx + bw / 2, by - 12, 'Follow the printed labels on YOUR board; the drawing is not to scale.', 11, 'middle', GREY)
    for i, n in enumerate(left):
        y = by + 25 + i * pitch
        s.rect(bx + 6, y - 7, 14, 14, '#ffd54f', '#8d6e00', rx=2, sw=1)
        s.text(bx + 26, y + 4, n, 10.5, 'start', '#fff', 'bold')
        lab, col = lconn[n]
        s.wire([(bx + 6, y), (bx - 40, y)], col if col != '#aaa' else '#ccc', 1.6)
        s.text(bx - 46, y + 4, lab, 11, 'end', col)
    for i, n in enumerate(right):
        y = by + 25 + i * pitch
        s.rect(bx + bw - 20, y - 7, 14, 14, '#ffd54f', '#8d6e00', rx=2, sw=1)
        s.text(bx + bw - 26, y + 4, n, 10.5, 'end', '#fff', 'bold')
        lab, col = rconn[n]
        s.wire([(bx + bw - 6, y), (bx + bw + 40, y)], col if col != '#aaa' else '#ccc', 1.6)
        s.text(bx + bw + 46, y + 4, lab, 11, 'start', col)
    s.box(bx + 20, by + pitch * 20 + 50, bw - 40, 56, ['SWD header', 'to ST-Link V2:', '3.3 · DIO · CLK · GND'],
          size=10.5)
    s.note(20, 760, 1020, 52, [
        'Also on the F429 build: the same port pins (PA0, PB12 …) on a NUCLEO-F429ZI Morpho header. Full list: hardware/pinmap.csv.',
        'USB-UART: 3.3 V levels, GND to G. Programming: ST-Link SWDIO/SWCLK/GND (+3.3 V sense). JTAG is disabled in firmware to free PA15/PB3/PB4.'],
        11)
    s.save('07_bluepill_wiring.svg')


def d_install():
    s = Svg(1060, 700, 'Installation wiring (charger, guardian, battery, loads)')
    s.text(20, 30, 'Correct installation', 16, 'start', GREEN, 'bold')
    # mains + charger
    s.wire([(20, 140), (70, 140)], '#555', 3)
    s.text(20, 128, 'mains', 11, 'start', GREY)
    s.rect(70, 95, 150, 110, '#eceff1', NEG, rx=10, sw=2)
    s.lines(145, 135, [('CHARGER', INK, 1), 'matching the battery', 'type and voltage'], 11.5, 16, 'middle')
    # guardian box
    s.rect(330, 60, 300, 250, '#e3f2fd', BLUE, rx=12, sw=2.5)
    s.text(480, 84, 'BATTERY GUARDIAN (IP65 box)', 13, 'middle', BLUE, 'bold')
    s.rect(350, 100, 120, 70, '#fff', BLUE, rx=4, sw=1.2); s.lines(410, 125, ['CHARGER', 'connector J1', '(XT60/Anderson)'], 10.5, 14, 'middle')
    s.rect(490, 100, 120, 70, '#fff', BLUE, rx=4, sw=1.2); s.lines(550, 125, ['BATTERY', 'connector J2', '(keyed)'], 10.5, 14, 'middle')
    s.rect(350, 185, 260, 54, '#fff', BLUE, rx=4, sw=1.2)
    s.lines(480, 205, ['switch + shunt + Blue Pill + sensors', 'LEDs and button on the lid'], 10.5, 14, 'middle')
    s.rect(350, 250, 120, 44, '#fff', BLUE, rx=4, sw=1.2); s.lines(410, 268, ['LOAD connector J3', '(option, PB13)'], 10.5, 14, 'middle')
    s.rect(490, 250, 120, 44, '#fff', BLUE, rx=4, sw=1.2); s.lines(550, 268, ['sensor cable', 'NTC1, NTC2, TH1'], 10.5, 14, 'middle')
    # charger -> J1
    s.wire([(220, 125), (290, 125), (290, 120), (350, 120)], RED, 4)
    s.wire([(220, 165), (290, 165), (290, 150), (350, 150)], NEG, 4)
    f1 = s.place('fuse', 262, 125, color=RED); s.text(262, 113, 'F1', 11, 'middle', RED, 'bold')
    s.text(226, 190, 'charger lead', 10.5, 'start', GREY)
    # battery (- terminal left, + terminal right, so the wires do not cross)
    bx, byy = 780, 110
    s.rect(bx, byy, 220, 160, '#37474f', '#263238', rx=8, sw=2)
    s.rect(bx + 30, byy - 16, 30, 16, '#212121', '#000', rx=2); s.rect(bx + 160, byy - 16, 30, 16, RED, '#8e0000', rx=2)
    s.text(bx + 45, byy + 22, '−', 18, 'middle', '#fff', 'bold'); s.text(bx + 175, byy + 22, '+', 18, 'middle', '#ff8a80', 'bold')
    s.lines(bx + 110, byy + 70, [('BATTERY', '#fff', 1), ('(lithium: with its own BMS)', '#fff')], 12, 18, 'middle')
    # J2 + -> fuse F2 right at the + terminal
    s.wire([(610, 120), (700, 120), (700, 26), (bx + 175, 26), (bx + 175, 30)], RED, 4)
    s.place('fuse', bx + 175, 60, 90, color=RED)
    s.wire([(bx + 175, 90), (bx + 175, byy - 16)], RED, 4)
    s.lines(bx + 160, 52, [('F2 ≤ 20 cm from', RED, 1), ('the + terminal', RED, 1)], 10.5, 13, 'end')
    # J2 - -> battery - (the only - connection)
    s.wire([(610, 150), (740, 150), (740, 76), (bx + 45, 76), (bx + 45, byy - 16)], NEG, 4)
    s.lines(640, 192, [('battery −: the ONLY', NEG, 1), ('connection between', NEG), ('the two "−" sides', NEG)], 10.5, 13)
    # sensors to the battery
    s.wire([(530, 294), (530, 340), (820, 340), (820, byy + 160)], ORANGE, 1.8, '6 4')
    s.wire([(550, 294), (550, 330), (880, 330), (880, byy + 160)], ORANGE, 1.8, '6 4')
    s.wire([(570, 294), (570, 320), (950, 320), (950, byy + 160)], ORANGE, 1.8, '6 4')
    s.lines(560, 362, [('NTC1 middle of the pack · NTC2 hottest spot (terminals) · TH1 thermostat, glued to the cells', ORANGE)],
            10.5)
    # load on J3
    s.rect(330, 400, 300, 70, '#fff8e1', '#c9b26b', rx=8, sw=1.5)
    s.lines(480, 422, [('LOADS (lamp, inverter, …)', INK, 1), 'on J3 (load switch), or directly at the',
                       'battery terminals with their own fuse'], 11, 15, 'middle')
    s.wire([(390, 294), (390, 400)], RED, 2.5)
    s.wire([(430, 294), (430, 400)], NEG, 2.5)
    # steps
    s.note(20, 240, 290, 170, [
        ('Connection order', INK, 1),
        '1  battery → guardian (charger unplugged)',
        '2  wait ≈ 2 s: green short flash every 3 s',
        '3  plug the charger into J1 (switch is OFF:',
        '    no spark at the plug)',
        '4  switch the charger ON at the mains',
        'End: mains OFF first, then unplug.',
        'Laptop on the console while charging:',
        'run it on battery or use an isolated adapter.'], 11)
    # wrong examples
    s.text(20, 520, 'Do NOT', 16, 'start', RED, 'bold')
    def cross(x, y):
        s.raw(f'<path d="M{x - 12} {y - 12}L{x + 12} {y + 12}M{x + 12} {y - 12}L{x - 12} {y + 12}" '
              f'stroke="{RED}" stroke-width="4" stroke-linecap="round"/>')
    wrong = [
        ('second "−" path', ['charger − also joined to battery −', '(chassis, bus bar, earthed laptop):',
                             'current bypasses the shunt']),
        ('load on the charger side', ['the load loses power every time', 'the guardian opens the switch']),
        ('fuse far from the battery', ['the wire between battery and', 'fuse is unprotected']),
        ('solar controller / alternator', ['not supported in v1', '(see docs/09 §3)']),
    ]
    for i, (h, rows) in enumerate(wrong):
        x = 20 + i * 260
        s.rect(x, 535, 245, 110, '#ffebee', RED, rx=8, sw=1.4)
        cross(x + 24, 560)
        s.text(x + 46, 565, h, 12, 'start', RED, 'bold')
        s.lines(x + 14, 592, rows, 10.5, 15)
    s.text(20, 672, 'More: docs/09_charger_connection.md (where it goes, wiring mistakes, which chargers work).',
           11, 'start', GREY)
    s.save('08_installation_wiring.svg')


def d_enclosure():
    s = Svg(1000, 640, 'Enclosure layout for rain, snow and bumps')
    s.text(20, 30, 'Front view (lid removed)', 15, 'start', INK, 'bold')
    x0, y0, w, h = 120, 60, 420, 420
    s.rect(x0, y0, w, h, '#eceff1', '#607d8b', rx=16, sw=6)
    # PCB
    s.rect(x0 + 40, y0 + 50, 340, 230, '#2e7d32', '#1b5e20', rx=6, sw=1.5)
    s.text(x0 + 210, y0 + 72, 'perfboard / PCB, conformal coated', 11, 'middle', '#fff', 'bold')
    s.rect(x0 + 60, y0 + 90, 90, 160, '#1565c0', '#0d47a1', rx=3)
    s.lines(x0 + 105, y0 + 160, [('Blue Pill', '#fff', 1)], 11, anchor='middle')
    s.rect(x0 + 170, y0 + 90, 110, 70, '#455a64', '#263238', rx=3)
    s.lines(x0 + 225, y0 + 115, [('Q1 Q2 on', '#fff', 1), ('heatsink', '#fff')], 10.5, 14, 'middle')
    s.rect(x0 + 300, y0 + 90, 60, 50, '#7b1fa2', '#4a148c', rx=3)
    s.lines(x0 + 330, y0 + 112, [('BME280', '#fff', 1), ('uncoated', '#fff')], 9.5, 13, 'middle')
    s.rect(x0 + 170, y0 + 180, 110, 70, '#33691e', '#1b5e20', rx=3)
    s.lines(x0 + 225, y0 + 210, [('LM5164, INA180', '#fff'), ('LM393, TL431', '#fff')], 10, 14, 'middle')
    s.rect(x0 + 300, y0 + 160, 60, 40, '#1976d2', '#0d47a1', rx=3)
    s.text(x0 + 330, y0 + 184, 'MPU', 10, 'middle', '#fff', 'bold')
    s.text(x0 + 330, y0 + 222, 'standoffs', 9.5, 'middle', '#fff')
    s.text(x0 + 330, y0 + 236, 'M3 + rubber', 9.5, 'middle', '#fff')
    # silica gel
    s.rect(x0 + 40, y0 + 300, 80, 40, '#fffde7', '#c9b26b', rx=6, sw=1.2)
    s.lines(x0 + 80, y0 + 316, ['silica gel', 'renew yearly'], 9.5, 12, 'middle')
    # water probe
    s.rect(x0 + 150, y0 + h - 22, 70, 10, '#b0bec5', NEG, rx=2, sw=1)
    s.raw(f'<path d="M{x0 + 230} {y0 + h - 20}q5 7 0 11q-5 -4 0 -11Z" fill="#4fc3f7"/>')
    # glands at bottom with drip loops
    for i, (gx, lab) in enumerate(((x0 + 260, 'charger'), (x0 + 310, 'battery'), (x0 + 360, 'sensors'))):
        s.rect(gx - 10, y0 + h, 20, 16, '#90a4ae', '#455a64', rx=2, sw=1)
        col = RED if i < 2 else ORANGE
        s.raw(f'<path d="M{gx} {y0 + h + 16}V{y0 + h + 60}q0 30 -20 30q-20 0 -20 -30V{y0 + h + 40}" '
              f'fill="none" stroke="{col}" stroke-width="4"/>')
        s.text(gx - 20, y0 + h + 104, lab, 10, 'middle', GREY)
    # vent
    s.rect(x0 + 60, y0 + h, 24, 12, '#fff', '#455a64', rx=3, sw=1.2)
    s.raw(f'<path d="M{x0 + 66} {y0 + h + 18}v8M{x0 + 72} {y0 + h + 18}v10M{x0 + 78} {y0 + h + 18}v8" '
          f'stroke="#90caf9" stroke-width="2"/>')
    # callouts
    calls = [
        (x0 + w + 40, 80, x0 + w - 4, 80, 'IP65/IP66 box, light grey or white (less sun heat)'),
        (x0 + w + 40, 140, x0 + 330, y0 + 100, 'BME280 inside, not coated; senses air, humidity, pressure'),
        (x0 + w + 40, 200, x0 + 280, y0 + 120, 'MOSFETs: heatsink above about 4 A; keep away from BME280'),
        (x0 + w + 40, 260, x0 + 360, y0 + 220, 'every board on standoffs; no part hanging on its wires'),
        (x0 + w + 40, 330, x0 + 120, y0 + 320, 'silica gel against condensation at night'),
        (x0 + w + 40, 400, x0 + 225, y0 + h - 14, 'water probe at the LOWEST inside point → DANGER 25'),
        (x0 + w + 40, 470, x0 + 72, y0 + h + 6, 'ePTFE breather vent (M12) at the bottom: equalises'),
        (x0 + w + 40, 530, x0 + 360, y0 + h + 10, 'cable glands ONLY at the bottom, with drip loops'),
    ]
    for tx, ty, px, py, t in calls:
        s.wire([(px, py), (tx - 8, ty - 4)], GREY, 1, '3 3')
        s.raw(f'<circle cx="{px}" cy="{py}" r="3" fill="{GREY}"/>')
        s.text(tx, ty, t, 11.5, 'start', INK)
    s.text(x0 + w + 40, 486, 'pressure and humidity, keeps liquid water out', 11.5, 'start', INK)
    s.text(x0 + w + 40, 546, 'water runs down the cable and drips off before the gland', 11.5, 'start', INK)
    s.text(x0 + w / 2, y0 - 16, 'mounted upright, glands down; rubber / vibration pads behind the box', 10.5, 'middle', GREY)
    s.note(20, 590, 960, 40, [
        'Lid: button (IP67) and two LEDs, sealed. Lead-acid batteries stay OUTSIDE this box (hydrogen). '
        'Strap the battery so it cannot move; foam pad between battery and box.'], 11)
    s.save('09_enclosure_layout.svg')


def d_states():
    s = Svg(1000, 760, 'Charge state machine (protect.c charge_step)')
    s.raw('<defs><marker id="ah" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="8" markerHeight="8" '
          'orient="auto-start-reverse"><path d="M0 0L10 5L0 10Z" fill="#1b1b1b"/></marker>'
          '<marker id="ahr" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="8" markerHeight="8" '
          'orient="auto-start-reverse"><path d="M0 0L10 5L0 10Z" fill="#c62828"/></marker></defs>')

    def arr(d, color=INK, dash=None, w=1.8):
        m = 'ahr' if color == RED else 'ah'
        da = f' stroke-dasharray="{dash}"' if dash else ''
        s.raw(f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{w}"{da} marker-end="url(#{m})"/>')

    def state(x, y, w, name, sw, fill, stroke, tag=''):
        s.rect(x, y, w, 80, fill, stroke, rx=14, sw=2.4)
        s.text(x + w / 2, y + 34, name, 16, 'middle', stroke, 'bold')
        s.text(x + w / 2, y + 56, sw, 11.5, 'middle', INK)
        if tag:
            s.text(x + w / 2, y + 72, tag, 10, 'middle', GREY, italic=True)

    s.rect(40, 30, 920, 56, '#ffebee', RED, rx=8, sw=1.6)
    s.lines(500, 52, [('From ANY state: a HOLD, FAULT or DANGER is active  →  STOPPED (switch OFF at once)', RED, 1),
                      ('rule R1: the switch is never on while anything blocks; checked at every step of the PC tests', INK)],
            12, 18, 'middle')
    state(40, 450, 170, 'STOPPED', 'switch OFF', '#ffebee', RED)
    state(250, 230, 160, 'IDLE', 'switch OFF', '#eceff1', NEG)
    state(620, 230, 180, 'CHARGING', 'switch ON', '#e8f5e9', GREEN)
    state(450, 450, 160, 'DONE', 'switch OFF', '#e3f2fd', BLUE, 'lithium, NiMH')
    state(790, 450, 160, 'FLOAT', 'switch ON / OFF', '#f3e5f5', PURPLE, 'lead-acid only')

    arr('M125 86V446', RED)
    arr('M210 490H300V314')
    s.lines(218, 512, ['nothing blocks any more', '(a latched DANGER: cause gone', '+ 3 s press or "clear")'], 10.5, 14)
    # IDLE <-> CHARGING
    arr('M410 255H616')
    s.lines(513, 196, [('charger seen with the switch OFF ≥ 2.5 s:', INK, 1), 'Vchg > 1 V and Vchg ≥ 95 % of Vbat,',
                       'or the probe (set probe) finds current'], 10.5, 14, 'middle')
    arr('M620 290H414')
    s.lines(515, 308, ['no current for 30 s → switch off 1 s', '→ no charger voltage'], 10.5, 14, 'middle')
    # CHARGING <-> DONE
    arr('M650 310L520 446')
    arr('M560 450L690 314', BLUE)
    s.text(566, 372, '(1)', 12, 'end', INK, 'bold')
    s.text(642, 410, '(2)', 12, 'start', BLUE, 'bold')
    # CHARGING <-> FLOAT
    arr('M760 310L850 446')
    arr('M890 450L800 314', PURPLE)
    s.text(796, 392, '(1)', 12, 'end', INK, 'bold')
    s.text(862, 372, '(3)', 12, 'start', PURPLE, 'bold')
    # FLOAT self loop
    arr('M950 475C995 455 995 525 952 510', PURPLE)
    s.text(992, 545, '(5)', 12, 'end', PURPLE, 'bold')
    # charger gone -> IDLE
    arr('M450 490H390V314', GREY, '6 4')
    arr('M870 530V600H360V314', GREY, '6 4')
    s.text(420, 482, '(4)', 12, 'middle', GREY, 'bold')
    s.text(600, 594, '(4) charger gone', 11, 'middle', GREY, 'bold')

    s.note(40, 625, 920, 120, [
        ('(1) end of charge: V ≥ target for 3 s, or I ≤ C/20 near the target for 10 s, or NiMH −ΔV / dT/dt, or no current for 30 s',
         INK),
        '     while the charger is still there (it finished by itself). Target = long-life or full voltage, temperature-compensated.',
        '(2) restart: V < restart voltage for 60 s, at least 30 min after DONE, and the charger ≥ 95 % of Vbat.',
        '(3) bulk restart: V < v_restart (lead-acid 2.10 V/cell) for 60 s, e.g. under a heavy load.',
        '(4) charger gone: switch off and no charger voltage for 2 s.   (5) float: switch ON below float-restart, OFF at the float',
        '     voltage (both temperature-compensated); a FLOAT top-up also needs the charger ≥ 95 % of Vbat.'], 11)
    s.save('10_state_machine.svg')


if __name__ == '__main__':
    d_block()
    d_power()
    d_switch()
    d_ov()
    d_measure()
    d_ui()
    d_bluepill()
    d_install()
    d_enclosure()
    d_states()
