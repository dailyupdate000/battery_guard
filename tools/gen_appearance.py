#!/usr/bin/env python3
"""Expected-appearance illustrations of a finished Battery Guardian (carrier-PCB build).

Writes three SVG files to docs/images/:
  11_device_closed.svg   closed box, three-quarter view, lid label, LEDs, button, glands
  12_device_open.svg     box open: carrier PCB, Blue Pill, cables, BME280, silica gel, inside of the lid
  13_pcb_top.svg         the assembled carrier PCB from above, to scale (100 x 80 mm)

These are ILLUSTRATIONS drawn from the design (tools/gen_altium.py zones, real package sizes),
not photographs: no unit has been built yet. Replace them with photos of the first build.
Run:  python tools/gen_appearance.py
"""
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'docs', 'images')
FONT = "Segoe UI, 'Microsoft YaHei', 'PingFang SC', 'Noto Sans CJK SC', Arial, sans-serif"
MONO = "Consolas, 'Courier New', monospace"
INK, GREY, RED = '#1b1b1b', '#5f6b73', '#c62828'
MASK, MASK_D, COPPER, SILK, GOLD = '#1f6b35', '#154d26', '#2f8a4a', '#f4f4f4', '#d4a72c'


def esc(t):
    return str(t).replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')


class Svg:
    def __init__(self, w, h):
        self.w, self.h, self.el = w, h, []

    def raw(self, s):
        self.el.append(s)

    def rect(self, x, y, w, h, fill, stroke='none', sw=1, rx=0, extra=''):
        self.raw(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="{rx}" fill="{fill}" '
                 f'stroke="{stroke}" stroke-width="{sw}" {extra}/>')

    def circ(self, x, y, r, fill, stroke='none', sw=1, extra=''):
        self.raw(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{fill}" stroke="{stroke}" '
                 f'stroke-width="{sw}" {extra}/>')

    def poly(self, pts, fill, stroke='none', sw=1, extra=''):
        p = ' '.join(f'{a:.1f},{b:.1f}' for a, b in pts)
        self.raw(f'<polygon points="{p}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" '
                 f'stroke-linejoin="round" {extra}/>')

    def path(self, d, stroke, sw=1, fill='none', extra=''):
        self.raw(f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" stroke-linecap="round" '
                 f'stroke-linejoin="round" {extra}/>')

    def text(self, x, y, t, size=12, anchor='start', color=INK, weight='normal', font=FONT, extra=''):
        self.raw(f'<text x="{x:.1f}" y="{y:.1f}" font-family="{font}" font-size="{size}" text-anchor="{anchor}" '
                 f'fill="{color}" font-weight="{weight}" {extra}>{esc(t)}</text>')

    def header(self, en, zh):
        self.text(24, 34, en, 19, weight='bold')
        self.text(24, 58, zh, 15, color=GREY)
        self.rect(self.w - 330, 16, 306, 44, '#fff8e1', '#e0b400', 1.2, 6)
        self.text(self.w - 177, 34, 'ILLUSTRATION - not a photo of a built unit', 11.5, 'middle', '#7a5b00', 'bold')
        self.text(self.w - 177, 52, '示意图 —— 非实物照片（尚未制作样机）', 11.5, 'middle', '#7a5b00')

    def callout(self, px, py, tx, ty, en, zh, anchor='start'):
        """Leader from a point on the drawing to a two-line (English / Chinese) note."""
        ex = tx - 6 if anchor == 'start' else tx + 6
        self.path(f'M{px:.1f} {py:.1f}L{ex:.1f} {ty - 4:.1f}', GREY, 1, extra='stroke-dasharray="3 3"')
        self.circ(px, py, 3, GREY)
        self.text(tx, ty, en, 12.5, anchor, INK, '600')
        self.text(tx, ty + 17, zh, 11.5, anchor, GREY)

    def footer(self, t):
        self.text(24, self.h - 14, t, 11, color=GREY)

    def save(self, name):
        body = '\n'.join(self.el)
        svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w}" height="{self.h}" '
               f'viewBox="0 0 {self.w} {self.h}">\n<rect width="100%" height="100%" fill="#ffffff"/>\n{body}\n</svg>\n')
        with open(os.path.join(OUT, name), 'w', encoding='utf-8', newline='\n') as f:
            f.write(svg)
        print('wrote', name)


# ------------------------------------------------------------------ the assembled carrier PCB (board mm)
def draw_pcb(s, ox, oy, k, labels=True):
    """Draw the 100 x 80 mm carrier PCB, origin bottom-left in board mm, k = px per mm.
    Positions follow the placement zones in tools/gen_altium.py (ZONES); sizes are the real package sizes."""
    X = lambda x: ox + x * k
    Y = lambda y: oy + (80 - y) * k

    def R(x, y, w, h, fill, stroke='none', sw=0.8, rx=0.0, extra=''):     # x, y = bottom-left in mm
        s.rect(X(x), Y(y + h), w * k, h * k, fill, stroke, sw, rx * k, extra)

    def silk(x, y, t, mm=1.3, anchor='start', weight='600', color=SILK):
        if labels or mm >= 2.0:
            s.text(X(x), Y(y), t, max(mm * k, 6.5), anchor, color, weight)

    def chip0805(x, y, vertical=False, cap=False):
        w, h = (1.25, 2.0) if vertical else (2.0, 1.25)
        R(x, y, w, h, '#c9a66b' if cap else '#222', rx=0.15)
        e = 0.45
        if vertical:
            R(x, y, w, e, '#cfd3d6'); R(x, y + h - e, w, e, '#cfd3d6')
        else:
            R(x, y, e, h, '#cfd3d6'); R(x + w - e, y, e, h, '#cfd3d6')

    def chip(x, y, w, h, body='#222', ends='#cfd3d6', e=0.6, text=None):
        R(x, y, w, h, body, rx=0.2)
        R(x, y, e, h, ends); R(x + w - e, y, e, h, ends)
        if text and labels:
            s.text(X(x + w / 2), Y(y + h / 2) + 0.35 * k, text, 0.9 * k, 'middle', '#ddd', font=MONO)

    def soic(x, y, w=4.9, h=3.9, n=4, text=''):
        for i in range(n):
            px = x + 0.4 + i * (w - 0.8) / (n - 1) - 0.2
            R(px, y - 1.0, 0.42, 1.0, '#cfd3d6'); R(px, y + h, 0.42, 1.0, '#cfd3d6')
        R(x, y, w, h, '#1d1d1d', rx=0.25)
        s.circ(X(x + 0.7), Y(y + 0.7), 0.3 * k, '#444')
        if text and labels:
            s.text(X(x + w / 2), Y(y + h / 2) + 0.35 * k, text, 0.95 * k, 'middle', '#bbb', font=MONO)

    def sot23(x, y):
        R(x + 0.3, y - 0.6, 0.4, 0.6, '#cfd3d6'); R(x + 2.2, y - 0.6, 0.4, 0.6, '#cfd3d6')
        R(x + 1.25, y + 1.3, 0.4, 0.6, '#cfd3d6')
        R(x, y, 2.9, 1.3, '#1d1d1d', rx=0.15)

    def jst(x, y, n, name):
        w = (n - 1) * 2.5 + 4.9
        R(x, y, w, 5.75, '#f3efe4', '#b9b2a0', 0.6, 0.3)
        R(x + 0.6, y + 0.6, w - 1.2, 3.6, '#e6e0cf', rx=0.2)
        for i in range(n):
            R(x + 2.45 + i * 2.5 - 0.32, y + 2.1, 0.64, 0.64, GOLD)
        silk(x + w / 2, y + 6.6, name, 1.25, 'middle')

    def terminal(x, y, name, plus_left=True):
        R(x, y, 15.5, 9.5, '#2e8b57', '#1e5e3a', 0.8, 0.5)
        for i in range(2):
            cx = x + 3.9 + i * 7.62
            s.circ(X(cx), Y(y + 5.6), 2.4 * k, '#c8ccd0', '#8a9096', 0.8)
            s.path(f'M{X(cx - 1.6):.1f} {Y(y + 5.6):.1f}H{X(cx + 1.6):.1f}', '#6b7177', max(0.5 * k, 1.2))
            R(cx - 2.2, y + 0.6, 4.4, 1.6, '#1e5e3a', rx=0.3)
        silk(x + 3.9, y - 1.8, '+', 2.2, 'middle', 'bold')
        silk(x + 11.5, y - 1.8, '−', 2.2, 'middle', 'bold')
        silk(x + 7.75, y + 10.6, name, 1.5, 'middle', 'bold')

    def to220_heatsink(x, y, name):
        R(x, y, 18, 12, '#3b4248', '#22272b', 0.8, 0.4)
        for i in range(1, 9):
            R(x + i * 2.0 - 0.35, y + 0.6, 0.7, 10.8, '#59626a')
        R(x + 4, y + 4.2, 10, 3.6, '#111', rx=0.2)               # the TO-220 body seen from the top
        silk(x + 9, y + 12.9, name, 1.4, 'middle', 'bold')

    # --- board
    s.rect(X(0) + 0.9 * k, Y(80) + 1.2 * k, 100 * k, 80 * k, '#000', rx=3 * k, extra='opacity="0.18"')
    R(0, 0, 100, 80, MASK, MASK_D, 1.2, 3)
    # wide copper of the charge path (under the mask, both layers)
    R(25, 69, 51, 6, COPPER, rx=1)
    R(4, 47, 7, 22, COPPER, rx=1)
    # mounting holes
    for hx, hy in ((4, 4), (96, 4), (4, 76), (96, 76)):
        s.circ(X(hx), Y(hy), 3.0 * k, GOLD)
        s.circ(X(hx), Y(hy), 1.6 * k, '#0f1a12')

    # --- power path (top)
    terminal(9.5, 67.5, 'J1 CHARGER')
    terminal(75.5, 67.5, 'J2 BATTERY')
    chip(27, 74.5, 4.6, 3.6, '#2a2a2a', '#cfd3d6', 0.9, 'TVS')
    silk(29.3, 72.9, 'TVS1', 1.1, 'middle')
    to220_heatsink(33, 64.5, 'Q1')
    to220_heatsink(53, 64.5, 'Q2')
    soic(48.5, 58.8, 4.4, 4.1, 2, 'VOM')
    silk(50.7, 57.2, 'U3', 1.1, 'middle')
    chip0805(44.5, 59.4); chip0805(55.5, 59.4)
    silk(45.5, 58.3, 'R8', 1.0, 'middle'); silk(56.5, 58.3, 'R7 10M', 1.0, 'middle')
    R(75.5, 58.2, 15.5, 7.6, 'none', SILK, 0.7, 0.4, 'stroke-dasharray="4 3"')
    silk(83.25, 61.2, 'J3 LOAD', 1.2, 'middle')
    silk(83.25, 59.4, '(option)', 1.0, 'middle', 'normal')

    # --- shunt + INA180 (top-left)
    chip(3.5, 49.5, 6.4, 3.2, '#202020', '#d9dde0', 1.1, 'R005')
    silk(6.7, 47.7, 'RS1 shunt', 1.1, 'middle')
    s.circ(X(10.6), Y(50.2), 0.45 * k, GOLD); s.circ(X(10.6), Y(52.4), 0.45 * k, GOLD)
    silk(11.6, 53.4, 'NT1 NT2', 0.95)
    sot23(13.5, 44.8); chip0805(17.5, 44.7, cap=True)
    silk(14.9, 42.3, 'U4 INA180', 1.0, 'middle')
    s.path(f'M{X(9.2):.1f} {Y(51.6):.1f}C{X(12):.1f} {Y(51.6):.1f} {X(13):.1f} {Y(47):.1f} {X(14.2):.1f} {Y(46.8):.1f}',
           '#3ea35c', max(0.25 * k, 1))
    s.path(f'M{X(4.2):.1f} {Y(51.0):.1f}C{X(2.5):.1f} {Y(47):.1f} {X(10):.1f} {Y(44.6):.1f} {X(15.6):.1f} {Y(44.6):.1f}',
           '#3ea35c', max(0.25 * k, 1))

    # --- LM5164 buck (middle-left)
    chip(23.5, 52.5, 3.2, 2.5, '#c9a66b', '#cfd3d6', 0.5); chip(27.5, 52.5, 3.2, 2.5, '#c9a66b', '#cfd3d6', 0.5)
    soic(24, 46, 4.9, 3.9, 4, 'LM5164')
    silk(26.4, 50.8, 'U2', 1.0, 'middle')
    R(31, 45, 7, 7, '#2c2f33', '#15171a', 0.6, 1.4)
    s.circ(X(34.5), Y(48.5), 2.6 * k, '#3a3e43')
    if labels:
        s.text(X(34.5), Y(48.5) + 0.4 * k, '680', 1.2 * k, 'middle', '#c8c8c8', font=MONO)
    silk(34.5, 43.6, 'L1', 1.0, 'middle')
    chip(23.5, 41.5, 4.3, 2.6, '#2a2a2a', '#cfd3d6', 0.8); chip(29, 41.5, 4.3, 2.6, '#2a2a2a', '#cfd3d6', 0.8)
    silk(25.6, 40.3, 'D1', 0.95, 'middle'); silk(31.1, 40.3, 'D2', 0.95, 'middle')
    chip(34.5, 42, 2.7, 1.6, '#2a2a2a', '#cfd3d6', 0.5)
    chip(39, 47, 3.2, 2.5, '#c9a66b', '#cfd3d6', 0.5); chip(39, 44, 3.2, 2.5, '#c9a66b', '#cfd3d6', 0.5)
    for yy in (45.5, 47.8, 50.1):
        chip0805(29.4, yy, vertical=True)
    chip0805(24, 44.4); chip0805(26.6, 44.4, cap=True)
    jst(38.5, 50, 2, 'J11 AUX 5V')
    R(43.2, 41.5, 2.54, 5.08, '#111', rx=0.2)
    R(43.4, 41.8, 2.14, 4.48, '#262626', rx=0.3)
    silk(44.5, 40.3, 'JP1', 0.95, 'middle')

    # --- DIP switch (middle)
    R(47.5, 44.2, 26.5, 9.6, '#c62828', '#8e1b1b', 0.8, 0.6)
    for i in range(10):
        cx = 48.9 + i * 2.54
        R(cx - 0.75, 46.0, 1.5, 6.0, '#7a1313', rx=0.2)
        R(cx - 0.7, 49.2, 1.4, 2.6, '#ffffff', rx=0.2)
        if labels:
            s.text(X(cx), Y(45.0), str(i + 1), 0.95 * k, 'middle', '#fff', font=MONO)
    if labels:
        s.text(X(49), Y(52.7), 'ON', 0.95 * k, 'start', '#fff', 'bold')
    silk(60.75, 54.7, 'SW3  1-3 CHEM · 4-9 CELLS · 10 LONG-LIFE', 1.05, 'middle')

    # --- MPU-6050 module on J10 (middle-right)
    R(77, 41.6, 20.3, 2.54, '#111', rx=0.2)
    R(77, 42.4, 21, 15.6, '#1e4fa3', '#163b7a', 0.8, 0.6)
    R(84.5, 47.6, 4, 4, '#121212', rx=0.2)
    s.circ(X(94.5), Y(54.8), 1.5 * k, '#cfd3d6'); s.circ(X(94.5), Y(54.8), 0.9 * k, '#0f1a12')
    for i in range(8):
        s.circ(X(78.3 + i * 2.54), Y(43.7), 0.45 * k, GOLD)
    if labels:
        s.text(X(87.5), Y(46.0), 'GY-521', 1.1 * k, 'middle', '#e6eefc', 'bold')
    silk(87.0, 40.2, 'J10 MPU-6050', 1.05, 'middle')

    # --- Blue Pill in its sockets (bottom-right)
    for ry in (18.5, 33.74):
        R(43.3, ry - 1.27, 50.8, 2.54, '#111', rx=0.2)
    R(43, 15, 53, 22.8, '#1565c0', '#0d47a1', 0.8, 0.5)
    for ry in (17.2, 35.6):
        for i in range(20):
            s.circ(X(44.6 + i * 2.54), Y(ry), 0.5 * k, GOLD)
    s.poly([(X(66), Y(30.6)), (X(70.6), Y(26)), (X(66), Y(21.4)), (X(61.4), Y(26))], '#1a1a1a')
    s.circ(X(64), Y(26), 0.35 * k, '#333')
    R(73.5, 23.8, 7.6, 3.0, '#d9dde0', '#9aa1a8', 0.5, 1.4)
    R(93.2, 23.0, 5.5, 7.6, '#cfd3d6', '#8a9096', 0.6, 0.4)                   # micro-USB at the free end
    R(50.5, 30.0, 2.5, 3.6, '#f2c200', rx=0.2); R(54, 30.0, 2.5, 3.6, '#f2c200', rx=0.2)
    R(83.2, 19.3, 3.6, 3.6, '#e8e8e8', '#9aa1a8', 0.5, 0.3)
    s.circ(X(85), Y(21.1), 1.0 * k, '#c0c0c0')
    R(43.6, 20.6, 2.54, 10.16, '#111', rx=0.2)                               # SWD header at the far end
    R(88.5, 31, 1.6, 0.9, '#ff5252')
    if labels:
        s.text(X(68), Y(18.7) + 0.3 * k, 'STM32F103C8T6 "Blue Pill"', 1.25 * k, 'middle', '#e3f0ff', 'bold')
        s.text(X(45), Y(32.0), 'SWD', 1.0 * k, 'start', '#e3f0ff', 'bold')
        s.text(X(95.9), Y(32.0), 'USB', 1.0 * k, 'middle', '#e3f0ff', 'bold')
    silk(69.5, 12.6, 'U1  NO USB WHEN MOUNTED', 1.25, 'middle', 'bold')

    # --- comparator, reference, dividers, small parts (bottom-left)
    for i, ref in enumerate(('R10A', 'R10B', 'R12A', 'R12B', 'R14A', 'R14B')):
        chip(3 + i * 5.6, 36.2, 3.2, 1.6, '#202020', '#cfd3d6', 0.5)
        silk(4.6 + i * 5.6, 38.4, ref, 0.95, 'middle')
    for i in range(9):
        chip0805(3 + i * 3.6, 32.6, cap=i >= 3)
    silk(3, 31.0, 'R11 R13 R15   C5-C10 at the ADC pins', 0.95)
    soic(3, 23.5, 4.9, 3.9, 4, 'LM393')
    silk(5.4, 21.0, 'U5', 0.95, 'middle')
    sot23(10.5, 25.0); silk(12.0, 22.9, 'U6', 0.95, 'middle')
    sot23(15.5, 25.0); silk(17.0, 22.9, 'Q3', 0.95, 'middle')
    sot23(20.5, 25.0); silk(22.0, 22.9, 'Q4', 0.95, 'middle')
    chip(25.5, 25.2, 2.7, 1.6, '#2a2a2a', '#cfd3d6', 0.5); silk(26.8, 22.9, 'D3', 0.95, 'middle')
    chip0805(30, 25.4, cap=True); chip0805(33, 25.4)
    for i in range(10):
        chip0805(3 + i * 3.4, 17.8)
    silk(3, 16.2, 'R5 R6 R9 R16-R18 R21-R24', 0.95)
    R(2.2, 12.6, 22, 2.6, 'none', SILK, 0.6, 0.3)
    silk(3, 13.3, 'CLASS  □A  ☑B  □C', 1.15, 'start', 'bold')

    # --- connectors along the bottom edge
    jst(10, 1.5, 4, 'J4 NTC')
    jst(24, 1.5, 2, 'J5 TH')
    jst(33, 1.5, 2, 'J6 WATER')
    jst(42, 1.5, 8, 'J7 PANEL')
    jst(66, 1.5, 4, 'J9 BME280')
    R(81, 3.0, 7.62, 2.54, '#111', rx=0.2)
    for i in range(3):
        R(82.0 + i * 2.54, 3.95, 0.64, 0.64, GOLD)
    silk(84.8, 7.0, 'J8 UART', 1.25, 'middle')

    silk(41.5, 38.3, 'BATTERY GUARDIAN  carrier rev 0.1', 1.5, 'start', 'bold')
    return X, Y


# ------------------------------------------------------------------ 11: closed box
def d_closed():
    s = Svg(1120, 760)
    s.header('Expected appearance: the closed box (three-quarter view)', '预期外观：关闭的外壳（斜视图）')
    k = 2.9                     # px per mm; box about 160 x 120 x 70 mm, mounted upright, glands down
    fx, fy, W, H = 110, 150, 160 * k, 120 * k
    dx, dy = 70 * k * 0.42, -70 * k * 0.30
    bx = fy + H
    # shadow
    # glands + vent on the bottom face (drawn before the box so the box hides their tops)
    glands = [(0.20, '#c62828', 'charger'), (0.40, '#263238', 'battery'), (0.60, '#78909c', 'sensors'),
              (0.80, None, 'spare')]
    for gpos, col, _ in glands:
        gx, gy = fx + W * gpos + dx * 0.25, bx + dy * 0.25
        s.rect(gx - 13, gy, 26, 30, '#9aa5ad', '#5c666d', 1, 3)
        s.poly([(gx - 15, gy + 30), (gx + 15, gy + 30), (gx + 12, gy + 46), (gx - 12, gy + 46)], '#b5bec4', '#5c666d', 1)
        if col:
            # drip loop: the cable sags below the gland, so water drips off before it reaches the gland
            s.path(f'M{gx:.0f} {gy + 46:.0f}V{gy + 80:.0f}q0 34 -26 34q-24 0 -24 -26V{gy + 70:.0f}'
                   f'q0 -12 -12 -12', col, 9)
            s.raw(f'<path d="M{gx - 26:.0f} {gy + 122:.0f}q-4 7 0 11q4 -4 0 -11Z" fill="#4fc3f7"/>')
        else:
            s.rect(gx - 9, gy + 46, 18, 6, '#5c666d', rx=2)
    vx, vy = fx + W * 0.07 + dx * 0.25, bx + dy * 0.25
    s.rect(vx - 10, vy, 20, 24, '#eceff1', '#5c666d', 1, 4)
    s.path(f'M{vx - 5:.0f} {vy + 30:.0f}v8M{vx:.0f} {vy + 30:.0f}v11M{vx + 5:.0f} {vy + 30:.0f}v8', '#90caf9', 2)
    # body: top and right faces
    s.poly([(fx, fy), (fx + W, fy), (fx + W + dx, fy + dy), (fx + dx, fy + dy)], '#dfe4e8', '#8c979f', 1.5)
    s.poly([(fx + W, fy), (fx + W + dx, fy + dy), (fx + W + dx, bx + dy), (fx + W, bx)], '#c3cbd1', '#8c979f', 1.5)
    # mounting flanges on the side
    for t in (0.18, 0.82):
        yy = fy + H * t
        s.poly([(fx + W + dx * 0.55, yy + dy * 0.55 - 10), (fx + W + dx * 0.55 + 26, yy + dy * 0.55 - 14),
                (fx + W + dx * 0.55 + 26, yy + dy * 0.55 + 12), (fx + W + dx * 0.55, yy + dy * 0.55 + 16)],
               '#b4bdc4', '#8c979f', 1)
        s.circ(fx + W + dx * 0.55 + 15, yy + dy * 0.55 + 1, 4, '#7d878f')
    # lid (front face) with gasket seam
    s.rect(fx, fy, W, H, '#f1f3f5', '#8c979f', 1.8, 10)
    s.rect(fx + 7, fy + 7, W - 14, H - 14, '#f7f8f9', '#c5ccd1', 1, 7)
    for cx, cy in ((fx + 18, fy + 18), (fx + W - 18, fy + 18), (fx + 18, fy + H - 18), (fx + W - 18, fy + H - 18)):
        s.circ(cx, cy, 6.5, '#d5dadf', '#7d878f', 1)
        s.path(f'M{cx - 3.5:.1f} {cy:.1f}H{cx + 3.5:.1f}M{cx:.1f} {cy - 3.5:.1f}V{cy + 3.5:.1f}', '#6b747b', 1.2)
    # lid label (docs/09 section 6, shortened)
    lx, ly, lw, lh = fx + 34, fy + 36, 300, 268
    s.rect(lx + 3, ly + 4, lw, lh, '#000', rx=4, extra='opacity="0.10"')
    s.rect(lx, ly, lw, lh, '#ffffff', '#b8c0c6', 1, 4)
    s.rect(lx, ly, lw, 30, '#263238', rx=4)
    s.text(lx + 12, ly + 21, 'BATTERY GUARDIAN', 15, 'start', '#ffffff', 'bold')
    s.text(lx + lw - 10, ly + 21, 'class B · 24 V AGM', 10, 'end', '#cfd8dc')
    rows = ['battery: 24V AGM 100Ah  cells: 12', '', 'GREEN steady ......... charging', 'GREEN slow blink ..... full',
            'RED blinks ........... fault code', 'BEEP every 2 s ....... FAULT, paused',
            'CONTINUOUS BEEP ...... DANGER, STOPPED', '  move away; mains OFF if safe', '',
            'short press .. silence (charge OFF)', 'hold 3 s ..... reset after DANGER', '',
            'battery first > charger plug > mains', 'codes: 20 over-V · 21 over-T · 25 water']
    for i, r in enumerate(rows):
        col = RED if 'DANGER' in r else INK
        s.text(lx + 12, ly + 50 + i * 15.5, r, 10.2, 'start', col, 'bold' if 'DANGER' in r else 'normal', MONO)
    # LEDs and button
    px = fx + W - 64
    for i, (col, glow, lab) in enumerate((('#2e7d32', '#a5d6a7', 'CHARGE'), ('#c62828', '#ef9a9a', 'FAULT'))):
        cy = fy + 74 + i * 62
        s.circ(px, cy, 14, '#cfd5da', '#7d878f', 1)
        if i == 0:
            s.circ(px, cy, 20, glow, extra='opacity="0.45"')
        s.circ(px, cy, 8, col, '#333', 0.8)
        s.circ(px - 2.5, cy - 2.5, 2.5, '#ffffff', extra='opacity="0.7"')
        s.text(px, cy + 30, lab, 10, 'middle', GREY, 'bold')
    by = fy + 252
    s.circ(px, by, 26, '#cfd5da', '#7d878f', 1.2)
    s.circ(px, by, 19, '#37474f', '#263238', 1)
    s.circ(px - 5, by - 6, 6, '#ffffff', extra='opacity="0.18"')
    s.text(px, by + 42, 'MUTE / RESET', 10, 'middle', GREY, 'bold')
    # callouts
    tx = 735
    s.callout(lx + lw - 30, ly + 15, tx, 118, 'Laminated lid label: lights, sounds, codes', '覆膜面板标签：指示灯、声音、故障代码')
    s.callout(px + 10, fy + 74, tx, 172, 'Green LED: charging / full / waiting', '绿灯：充电中 / 已充满 / 等待充电器')
    s.callout(px + 10, fy + 136, tx, 226, 'Red LED: blinks the fault code', '红灯：闪烁显示故障代码')
    s.callout(px + 22, by, tx, 280, 'IP67 button: short = mute, hold 3 s = reset', 'IP67 按钮：短按静音，长按 3 秒复位')
    s.callout(fx + W + dx * 0.55 + 15, fy + H * 0.18 + dy * 0.55, tx, 334, 'Wall flanges, rubber pads behind (bumps)',
              '安装耳固定在墙上，背后垫橡胶减震垫（防颠簸）')
    s.callout(fx + W * 0.4 + dx * 0.25, bx + 60, tx, 388, 'Glands ONLY at the bottom, with drip loops',
              '电缆密封接头只装在底部，导线留滴水弯')
    s.callout(vx, vy + 34, tx, 442, 'ePTFE breather vent (M12)', 'ePTFE 透气阀（M12）：平衡气压与湿度')
    s.callout(fx + W + dx, fy + dy + 30, tx, 496, 'IP65 ABS box, light grey (less sun heat)',
              'IP65 ABS 外壳，浅灰色（减少日晒升温）')
    s.text(tx, 530, 'about 160 × 120 × 70 mm for the PCB build', 12.5, 'start', INK, '600')
    s.text(tx, 547, 'PCB 版本约 160 × 120 × 70 mm', 11.5, 'start', GREY)
    # cable labels
    zh = {'charger': '充电器', 'battery': '电池', 'sensors': 'NTC + 温控', 'spare': '备用（堵头）'}
    for gpos, col, lab in glands:
        gx = fx + W * gpos + dx * 0.25
        s.text(gx - 20, bx + 168, lab, 11, 'middle', INK, '600')
        s.text(gx - 20, bx + 184, zh[lab], 10.5, 'middle', GREY)
    s.footer('Drawn from docs/04 §5-6, docs/09 §6 and the BOM; sizes approximate. Replace with a photo of the first '
             'unit. tools/gen_appearance.py')
    s.save('11_device_closed.svg')


# ------------------------------------------------------------------ 12: open box
def d_open():
    s = Svg(1120, 800)
    s.header('Expected appearance: the box opened (lid removed)', '预期外观：打开的外壳（已取下盖板）')
    k = 3.05
    bx0, by0, W, H = 60, 110, 160 * k, 120 * k
    s.rect(bx0 + 5, by0 + 7, W, H, '#000', rx=16, extra='opacity="0.12"')
    s.rect(bx0, by0, W, H, '#cfd6db', '#7d878f', 2, 16)
    s.rect(bx0 + 10, by0 + 10, W - 20, H - 20, '#e9edf0', '#aab3ba', 1, 10)
    for cx, cy in ((bx0 + 20, by0 + 20), (bx0 + W - 20, by0 + 20), (bx0 + 20, by0 + H - 20), (bx0 + W - 20, by0 + H - 20)):
        s.circ(cx, cy, 8, '#dfe4e8', '#9aa5ad', 1); s.circ(cx, cy, 3.5, '#6b747b')
    # PCB position inside the box (board mm -> px)
    pox, poy = bx0 + 30 * k, by0 + 12 * k
    X, Y = draw_pcb(s, pox, poy, k, labels=False)
    for hx, hy in ((4, 4), (96, 4), (4, 76), (96, 76)):
        s.circ(X(hx), Y(hy), 1.9 * k, '#b0b8be', '#6b747b', 0.8)
    # glands and vent on the bottom wall
    gy = by0 + H
    gl = [(bx0 + 62 * k, '#c62828', '#263238', 'charger'), (bx0 + 82 * k, '#c62828', '#263238', 'battery'),
          (bx0 + 102 * k, '#78909c', None, 'sensors'), (bx0 + 122 * k, None, None, 'spare')]
    for gx, c1, c2, lab in gl:
        s.rect(gx - 11, gy - 2, 22, 22, '#9aa5ad', '#5c666d', 1, 3)
        s.text(gx, gy + 38, lab, 10.5, 'middle', GREY, '600')
    vx = bx0 + 22 * k
    s.rect(vx - 9, gy - 2, 18, 18, '#eceff1', '#5c666d', 1, 4)
    # cables inside: charger pair to J1 (left side), battery pair to J2 (right side), sensors to J4/J5
    j1p, j1n = (X(13.4), Y(73.1)), (X(21.0), Y(73.1))
    j2p, j2n = (X(79.4), Y(73.1)), (X(87.0), Y(73.1))
    g1, g2, g3 = gl[0][0], gl[1][0], gl[2][0]
    s.path(f'M{g1 - 4:.0f} {gy:.0f}V{gy - 22:.0f}H{bx0 + 18:.0f}V{Y(83):.0f}H{j1p[0]:.0f}V{j1p[1]:.0f}', '#c62828', 5)
    s.path(f'M{g1 + 4:.0f} {gy:.0f}V{gy - 14:.0f}H{bx0 + 25:.0f}V{Y(85):.0f}H{j1n[0]:.0f}V{j1n[1]:.0f}', '#263238', 5)
    s.path(f'M{g2 - 4:.0f} {gy:.0f}V{gy - 22:.0f}H{bx0 + W - 18:.0f}V{Y(83):.0f}H{j2p[0]:.0f}V{j2p[1]:.0f}', '#c62828', 5)
    s.path(f'M{g2 + 4:.0f} {gy:.0f}V{gy - 14:.0f}H{bx0 + W - 25:.0f}V{Y(85):.0f}H{j2n[0]:.0f}V{j2n[1]:.0f}', '#263238', 5)
    s.path(f'M{g3:.0f} {gy:.0f}V{gy - 8:.0f}H{X(16):.0f}V{Y(1.5):.0f}', '#78909c', 4)
    s.path(f'M{g3 + 3:.0f} {gy:.0f}V{gy - 5:.0f}H{X(27.7):.0f}V{Y(1.5):.0f}', '#90a4ae', 3)
    # BME280 on its cable, on the wall away from the heatsinks; silica gel; water probe at the lowest point
    mx, my = bx0 + 37, by0 + 44 * k
    s.path(f'M{X(72):.0f} {Y(1.5):.0f}V{gy - 30:.0f}H{mx + 30:.0f}V{my + 40:.0f}', '#7e57c2', 3)
    s.rect(mx + 3, my, 34, 40, '#6a1b9a', '#4a148c', 1, 3)
    s.rect(mx + 15, my + 14, 10, 10, '#d0d0d0', '#888', 0.8, 1)
    s.rect(bx0 + W - 92, by0 + H - 74, 62, 40, '#fffde7', '#c9b26b', 1.2, 6)
    s.text(bx0 + W - 61, by0 + H - 56, 'silica gel', 10, 'middle', '#8d6e00', '600')
    s.text(bx0 + W - 61, by0 + H - 42, '硅胶干燥剂', 10, 'middle', '#8d6e00')
    wx = bx0 + 38 * k
    s.circ(wx, gy - 16, 5, '#cfd3d6', '#6b747b', 1); s.circ(wx + 18, gy - 16, 5, '#cfd3d6', '#6b747b', 1)
    s.path(f'M{X(37):.0f} {Y(1.5):.0f}V{gy - 30:.0f}H{wx + 9:.0f}V{gy - 21:.0f}', '#90a4ae', 2.5)
    # the lid, inside face, laid to the right; 8-wire cable to J7
    lk = 1.6
    lx0, ly0, lw, lh = 640, 120, 160 * lk, 120 * lk
    s.rect(lx0, ly0, lw, lh, '#e9edf0', '#7d878f', 1.6, 10)
    s.rect(lx0 + 6, ly0 + 6, lw - 12, lh - 12, 'none', '#37474f', 3, 8, 'opacity="0.55"')
    s.text(lx0 + lw / 2, ly0 - 10, 'Inside of the lid / 盖板内侧', 12, 'middle', INK, '600')
    bpx = lx0 + 50
    s.circ(bpx, ly0 + 130, 20, '#455a64', '#263238', 1)
    s.circ(bpx, ly0 + 52, 9, '#2e7d32'); s.circ(bpx, ly0 + 86, 9, '#c62828')
    s.rect(lx0 + 110, ly0 + 40, 34, 34, '#111', rx=17)
    s.text(lx0 + 127, ly0 + 92, 'buzzer', 10, 'middle', GREY)
    s.rect(lx0 + 170, ly0 + 120, 46, 14, '#f3efe4', '#b9b2a0', 0.8, 2)
    s.path(f'M{bpx + 9:.0f} {ly0 + 52:.0f}H{lx0 + 190:.0f}V{ly0 + 120:.0f}M{bpx + 9:.0f} {ly0 + 86:.0f}H{lx0 + 186:.0f}'
           f'V{ly0 + 120:.0f}M{bpx + 20:.0f} {ly0 + 130:.0f}H{lx0 + 170:.0f}M{lx0 + 144:.0f} {ly0 + 57:.0f}'
           f'H{lx0 + 196:.0f}V{ly0 + 120:.0f}', '#5d4037', 1.5)
    j7 = (X(53.2), Y(1.5))
    s.path(f'M{lx0 + 193:.0f} {ly0 + 134:.0f}C{lx0 + 190:.0f} {ly0 + 330:.0f} {j7[0] + 60:.0f} {gy + 70:.0f} '
           f'{j7[0]:.0f} {gy - 12:.0f}V{j7[1]:.0f}', '#8d6e63', 4, extra='stroke-dasharray="1 0"')
    s.text(lx0 + lw + 14, ly0 + lh - 40, '8-wire cable to J7,', 10.5, 'start', GREY)
    s.text(lx0 + lw + 14, ly0 + lh - 25, 'long enough to open', 10.5, 'start', GREY)
    s.text(lx0 + lw + 14, ly0 + lh - 10, '8 芯线接 J7，留足长度', 10.5, 'start', GREY)
    # callouts
    tx = 640
    s.callout(X(42), Y(72), tx, 380, 'Q1 Q2 with clip-on heatsinks (top edge)', 'Q1、Q2 带卡式散热片（板子上边）')
    s.callout(X(70), Y(26), tx, 432, 'Blue Pill in sockets; never plug USB in here', 'Blue Pill 插在插座上；装在板上时禁止插 USB')
    s.callout(mx + 20, my + 20, tx, 484, 'BME280 on a cable, away from the heatsinks', 'BME280 用线引出，远离散热片')
    s.callout(bx0 + 18, Y(60), tx, 536, 'Charger / battery wires run up the sides', '充电器 / 电池导线沿两侧走到上边的接线端子')
    s.callout(wx + 9, gy - 16, tx, 588, 'Water probe at the LOWEST inside point', '进水探头装在盒内最低点')
    s.callout(X(96), Y(4), tx, 640, 'PCB on 4 standoffs; conformal coated', 'PCB 用 4 根铜柱固定；涂三防漆')
    s.text(tx, 674, '(not the BME280, connectors, DIP switch)', 12.5, 'start', INK, '600')
    s.text(tx, 691, '（BME280、连接器、拨码开关不涂）', 11.5, 'start', GREY)
    s.footer('Lead-acid batteries stay OUTSIDE this box (hydrogen). Sizes approximate; PCB drawn to scale from '
             'tools/gen_altium.py. tools/gen_appearance.py')
    s.save('12_device_open.svg')


# ------------------------------------------------------------------ 13: PCB top view
def d_pcb():
    s = Svg(1120, 760)
    s.header('Expected appearance: the assembled carrier PCB (top, to scale)', '预期外观：装配好的载板 PCB（俯视，按比例）')
    k = 6.6
    ox, oy = 30, 100
    X, Y = draw_pcb(s, ox, oy, k, labels=True)
    # scale bar
    s.path(f'M{X(0):.0f} {Y(0) + 26:.0f}H{X(20):.0f}', INK, 2)
    s.path(f'M{X(0):.0f} {Y(0) + 20:.0f}v12M{X(20):.0f} {Y(0) + 20:.0f}v12', INK, 2)
    s.text(X(10), Y(0) + 46, '20 mm', 11, 'middle')
    s.text(X(50), Y(0) + 46, 'board 100 × 80 mm, 2 layers, 4 × M3 / 板子 100 × 80 mm，2 层，4 个 M3 孔', 11, 'middle', GREY)
    tx = 720
    s.callout(X(17), Y(72), tx, 130, 'J1 CHARGER, J2 BATTERY: 7.62 mm terminals', 'J1 充电器、J2 电池：7.62 mm 接线端子')
    s.callout(X(51), Y(76), tx, 184, 'Wide copper charge path, both layers', '宽铜充电通路，双层')
    s.callout(X(62), Y(70), tx, 238, 'Q1 Q2 back to back, clip-on heatsinks', 'Q1、Q2 背靠背，卡式散热片')
    s.callout(X(7), Y(51), tx, 292, 'Shunt RS1 + INA180, Kelvin tracks', '分流电阻 RS1 + INA180，开尔文走线')
    s.callout(X(34.5), Y(48.5), tx, 346, 'LM5164 buck: 6-100 V in, 5 V out', 'LM5164 降压：输入 6-100 V，输出 5 V')
    s.callout(X(60), Y(49), tx, 400, 'DIP switch: chemistry, cells, long-life', '拨码开关：化学类型、电芯数、长寿命模式')
    s.callout(X(87), Y(50), tx, 454, 'MPU-6050 (GY-521), screwed down', 'MPU-6050（GY-521），用螺丝固定')
    s.callout(X(66), Y(26), tx, 508, 'Blue Pill in two 1 × 20 sockets', 'Blue Pill 插在两条 1 × 20 排母上')
    s.callout(X(5.4), Y(25.5), tx, 562, 'LM393 + TL431 hardware over-voltage cut-off', 'LM393 + TL431 硬件过压切断')
    s.callout(X(53), Y(4), tx, 616, 'Sensor and panel connectors along the bottom', '传感器和面板连接器在板子下边')
    s.text(tx, 660, 'Class B shown (24 V). Class A / C change only a', 11.5, 'start', GREY)
    s.text(tx, 676, 'few values: hardware/altium/README.md §7.', 11.5, 'start', GREY)
    s.text(tx, 694, '图示为 B 级（24 V）；A / C 级只换少量阻值。', 11.5, 'start', GREY)
    s.footer('Positions follow the placement zones of tools/gen_altium.py; the real layout is done in Altium. '
             'tools/gen_appearance.py')
    s.save('13_pcb_top.svg')


if __name__ == '__main__':
    d_closed()
    d_open()
    d_pcb()
