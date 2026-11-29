#!/usr/bin/env python3
# Makes the xfwm4 themes "11" and "11-dark": window frames in the look of Windows 11, light and dark, to go with
# hDesktop's "11 style" themes (hDesktop changes between the two decorators with its theme). All pictures are drawn here,
# pixel by pixel; nothing of Microsoft's is used.
#   python3 make_11.py ../ablyss/xfwm4-themes-4.10.0/themes
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_qnx import canvas, mix, rgb, write_xpm

H = 32                   # the title bar
BW = 3                   # the borders
END = 12                 # the width of the two ends of the title bar
ROUND = 8                # the radius of the top corners
WIDE = 38                # a button's width

VARIANTS = {
    '11': dict(bar='F3F3F5', inactive_bar='F9F9FA', rim='B4B8C0', inner='F3F3F5', glyph='1A1A1A', inactive_glyph='9A9CA2',
               hover='E2E3E7', pressed='D2D3D8', text='1A1A1A', inactive_text='8A8C92'),
    '11-dark': dict(bar='202022', inactive_bar='2B2B2D', rim='56575E', inner='202022', glyph='F2F2F4',
                    inactive_glyph='808288', hover='37373B', pressed='2D2D31', text='F2F2F4', inactive_text='8C8E94'),
}


def bar_of(v, state):
    return rgb(v['bar'] if state == 'active' else v['inactive_bar'])


def top_end(v, state, right):
    bar, rim = bar_of(v, state), rgb(v['rim'])
    p = canvas(END, H)
    for y in range(H):
        for x in range(END):
            side = END - 1 - x if right else x
            c = bar
            if side < ROUND and y < ROUND:
                d = math.hypot(ROUND - side - 0.5, ROUND - y - 0.5)
                if d > ROUND:
                    c = None
                elif d > ROUND - 1.0:
                    c = rim
            elif side == 0 or y == 0:
                c = rim
            p[y][x] = c
    return p


def title(v, state, width):
    return [[rgb(v['rim']) if y == 0 else bar_of(v, state)] * width for y in range(H)]


def glyph(name):
    g = set()
    cx, cy = WIDE // 2, H // 2
    if name == 'hide':
        for x in range(cx - 5, cx + 5):
            g.add((x, cy))
    elif name == 'maximize':
        for i in range(1, 9):
            g.update({(cx - 5 + i, cy - 5), (cx - 5 + i, cy + 4), (cx - 5, cy - 5 + i), (cx + 4, cy - 5 + i)})
    else:
        for i in range(10):
            g.update({(cx - 5 + i, cy - 5 + i), (cx + 4 - i, cy - 5 + i)})
    return g


def button(v, name, state):
    inactive = state in ('inactive', 'prelight-inactive')
    ground = bar_of(v, 'inactive' if inactive else 'active')
    mark = rgb(v['inactive_glyph'] if state == 'inactive' else v['glyph'])
    if state.startswith('prelight') or state == 'pressed':
        if name == 'close':
            ground = rgb('C42B1C' if state != 'pressed' else 'A42418')
            mark = rgb('FFFFFF')
        else:
            ground = rgb(v['pressed' if state == 'pressed' else 'hover'])
    # (opaque all over, so that the whole of it can be clicked)
    p = [[rgb(v['rim']) if y == 0 else ground for _ in range(WIDE)] for y in range(H)]
    for x, y in glyph(name):
        p[y][x] = mark
    return p


THEMERC = """full_width_title=true
title_vertical_offset_active=0
title_vertical_offset_inactive=0
title_alignment=left
title_horizontal_offset=6
shadow_delta_x=-10
shadow_delta_y=-10
button_offset=4
button_spacing=0
button_layout=|HMC
buttons_in_tab=false
haiku_stacked_tabs=false
active_text_color=#%(text)s
inactive_text_color=#%(inactive_text)s
"""

README = """%s
%s

A window frame in the look of Windows 11, to go with hDesktop's %s theme: a flat title bar with round corners and the
minimize, zoom and close buttons at its right. Drawn by decorators-native/make_11.py; not made by or connected with
Microsoft.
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
        rim, inner = rgb(v['rim']), bar_of(v, state)
        side = [rim] + [inner] * (BW - 1)                     # from the outside to the window
        save('left-' + state, [list(side) for _ in range(8)], True)
        save('right-' + state, [list(reversed(side)) for _ in range(8)], True)
        save('bottom-' + state, [[list(reversed(side))[y]] * 8 for y in range(BW)], True)
        for corner, mirror in (('bottom-left-', False), ('bottom-right-', True)):
            p = canvas(6, BW)
            for y in range(BW):
                for x in range(6):
                    out = 5 - x if mirror else x
                    p[y][x] = rim if out == 0 or y == BW - 1 else inner
            save(corner + state, p, True)
    for piece in ('close', 'hide', 'maximize'):
        for state in ('active', 'inactive', 'pressed', 'prelight', 'prelight-inactive'):
            save('%s-%s' % (piece, state), button(v, piece, state))
    open(os.path.join(folder, 'themerc'), 'w').write(THEMERC % v)
    open(os.path.join(folder, 'README'), 'w').write(
        README % (name, '-' * len(name), '11 style' if name == '11' else '11 style (dark)'))
    print('made', folder)


if __name__ == '__main__':
    for variant in VARIANTS:
        make(sys.argv[1], variant)
