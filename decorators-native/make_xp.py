#!/usr/bin/env python3
# Makes the xfwm4 themes "xp" and "xp-dark": window frames in the look of Windows XP, light and dark, to go with hDesktop's
# "XP style" themes (hDesktop changes between the two decorators with its theme). All pictures are drawn here, pixel by
# pixel; nothing of Microsoft's is used.
#   python3 make_xp.py ../ablyss/xfwm4-themes-4.10.0/themes
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_qnx import canvas, mix, rgb, write_xpm

H = 28                   # the title bar
BW = 4                   # the borders
END = 10                 # the width of the two ends of the title bar
ROUND = 7                # the radius of the top corners
SIDE = 21                # a button's square


def ramp(stops, y):
    for (y0, c0), (y1, c1) in zip(stops, stops[1:]):
        if y <= y1:
            return mix(rgb(c0), rgb(c1), (y - y0) / (y1 - y0))
    return rgb(stops[-1][1])


VARIANTS = {
    'xp': dict(
        title=[(0, '0A3CC8'), (1, '4C9CFF'), (3, '2C86F8'), (6, '0660EA'), (17, '0A66F0'), (22, '0C62E4'), (25, '0450CC'),
               (27, '0038A8')],
        inactive=[(0, '6078C0'), (1, 'A8C0F0'), (3, '90A8E4'), (6, '7C96DC'), (17, '84A0E4'), (22, '809CDE'), (25, '7490D4'),
                  (27, '6280C4')],
        border='0024B4 1460EC 2470F0 0A50D8', inactive_border='5A74B8 8098DC 8AA4E4 7088D0',
        button=('6AA0FA', '2056C8'), close=('F09068', 'B8341A'), rim='FFFFFF', glyph='FFFFFF',
        text='FFFFFF', inactive_text='DCE4F8', shadow='0A2878'),
    'xp-dark': dict(
        title=[(0, '000000'), (1, '5C5C62'), (3, '46464B'), (6, '303034'), (17, '2A2A2E'), (22, '242427'), (25, '1C1C1F'),
               (27, '101012')],
        inactive=[(0, '141416'), (1, '48484C'), (3, '3C3C40'), (6, '333337'), (17, '303033'), (22, '2D2D30'), (25, '28282B'),
                  (27, '1E1E20')],
        border='000000 2C2C30 36363A 1C1C1F', inactive_border='101012 303033 37373A 252528',
        button=('55555C', '2A2A2F'), close=('E8505E', 'A8142A'), rim='A8A8B0', glyph='FFFFFF',
        text='F0F0F0', inactive_text='9A9AA0', shadow='000000'),
}


def colours(v, state):
    stops = v['title'] if state == 'active' else v['inactive']
    border = [rgb(c) for c in (v['border'] if state == 'active' else v['inactive_border']).split()]
    return stops, border                 # (the border from the outside to the window)


def top_end(v, state, right):
    stops, border = colours(v, state)
    p = canvas(END, H)
    for y in range(H):
        for x in range(END):
            side = END - 1 - x if right else x               # how far in from the outer side
            c = ramp(stops, y)
            if side < BW and y >= 6:
                c = mix(border[side], c, max(0.0, (10 - y) / 6.0))
            if side < ROUND and y < ROUND:
                d = math.hypot(ROUND - side - 0.5, ROUND - y - 0.5)
                if d > ROUND:
                    c = None
                elif d > ROUND - 1.2:
                    c = border[0]
            elif side == 0:
                c = border[0]
            p[y][x] = c
    return p


def title(v, state, width):
    stops, _ = colours(v, state)
    return [[ramp(stops, y)] * width for y in range(H)]


def glyph(name):
    g = set()

    def rect(x0, y0, x1, y1):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                g.add((x, y))
    if name == 'hide':
        rect(5, 13, 11, 15)
    elif name == 'maximize':
        rect(5, 5, 15, 7)
        rect(5, 8, 5, 15)
        rect(15, 8, 15, 15)
        rect(5, 15, 15, 15)
    else:
        for i in range(10):
            for d in (0, 1):
                g.add((5 + i + d, 5 + i))
                g.add((15 - i - d, 5 + i))
    return g


def button(v, name, state):
    top, foot = v['close'] if name == 'close' else v['button']
    top, foot, rim, mark = rgb(top), rgb(foot), rgb(v['rim']), rgb(v['glyph'])
    if state.startswith('prelight'):
        top, foot = mix(top, (255, 255, 255), 0.22), mix(foot, (255, 255, 255), 0.18)
    if state == 'pressed':
        top, foot = mix(foot, (0, 0, 0), 0.2), mix(top, (0, 0, 0), 0.25)
    if state in ('inactive', 'prelight-inactive'):
        back = colours(v, 'inactive')[0]
        away = ramp(back, 14)
        keep = 0.45 if state == 'inactive' else 0.15
        top, foot, rim, mark = (mix(top, away, keep), mix(foot, away, keep), mix(rim, away, keep), mix(mark, away, keep * 0.6))
    p = canvas(SIDE, H)
    offset = (H - SIDE) // 2 - 1
    for y in range(SIDE):
        for x in range(SIDE):
            corner = min(x, SIDE - 1 - x) + min(y, SIDE - 1 - y)
            if corner < 2:
                continue
            c = mix(top, foot, min(1.0, (y + x * 0.35) / (SIDE * 1.25)))
            if x in (0, SIDE - 1) or y in (0, SIDE - 1) or corner == 2:
                c = rim
            p[offset + y][x] = c
    shift = 1 if state == 'pressed' else 0
    marks = glyph(name)
    for x, y in marks:
        p[offset + y + shift][x + shift] = mark
    return p


def borders(v, state):
    stops, border = colours(v, state)
    left = [list(border) for _ in range(8)]
    right = [list(reversed(border)) for _ in range(8)]
    from_window = list(reversed(border))                 # the bottom, from the window down
    bottom = [[from_window[y]] * 8 for y in range(BW)]

    def corner(mirror):
        width = 6
        p = canvas(width, BW)
        for y in range(BW):
            for x in range(width):
                side = width - 1 - x if mirror else x
                under = BW - 1 - y
                p[y][x] = border[min(side, under)] if min(side, under) < BW else border[-1]
        return p
    return left, right, bottom, corner(False), corner(True)


THEMERC = """full_width_title=true
title_vertical_offset_active=0
title_vertical_offset_inactive=0
title_alignment=left
title_horizontal_offset=3
title_shadow_active=true
title_shadow_inactive=false
active_text_shadow_color=#%(shadow)s
shadow_delta_x=-10
shadow_delta_y=-10
button_offset=1
button_spacing=2
button_layout=|HMC
buttons_in_tab=false
haiku_stacked_tabs=false
active_text_color=#%(text)s
inactive_text_color=#%(inactive_text)s
"""

README = """%s
%s

A window frame in the look of Windows XP, to go with hDesktop's %s theme: a rounded title bar with the minimize, zoom and
close buttons at its right. Drawn by decorators-native/make_xp.py; not made by or connected with Microsoft.
"""


def make(themes, name):
    v = VARIANTS[name]
    folder = os.path.join(themes, name)
    os.makedirs(folder, exist_ok=True)

    def save(piece, pixels, keep=False):
        write_xpm(os.path.join(folder, piece + '.xpm'), pixels, keep)
    for state in ('active', 'inactive'):
        save('top-left-' + state, top_end(v, state, False))
        save('top-right-' + state, top_end(v, state, True))
        for part, width in ((1, 2), (2, 2), (3, 8), (4, 2), (5, 8)):
            save('title-%d-%s' % (part, state), title(v, state, width))
        left, right, bottom, corner_left, corner_right = borders(v, state)
        save('left-' + state, left, True)
        save('right-' + state, right, True)
        save('bottom-' + state, bottom, True)
        save('bottom-left-' + state, corner_left, True)
        save('bottom-right-' + state, corner_right, True)
    for piece in ('close', 'hide', 'maximize'):
        for state in ('active', 'inactive', 'pressed', 'prelight', 'prelight-inactive'):
            save('%s-%s' % (piece, state), button(v, piece, state))
    open(os.path.join(folder, 'themerc'), 'w').write(THEMERC % v)
    open(os.path.join(folder, 'README'), 'w').write(
        README % (name, '-' * len(name), 'XP style' if name == 'xp' else 'XP style (dark)'))
    print('made', folder)


if __name__ == '__main__':
    for variant in VARIANTS:
        make(sys.argv[1], variant)
