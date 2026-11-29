#!/usr/bin/env python3
# Makes the xfwm4 themes "qnx" and "qnx-dark": a window frame in the look of the QNX Neutrino 6 desktop, light and dark,
# to go with hDesktop's two QNX themes (hDesktop changes between the two decorators with its theme).
# All pictures are drawn here, pixel by pixel; the emblem in the box at the left end of the title bar is a small compass
# rose of its own.
#   python3 make_qnx.py ../ablyss/xfwm4-themes-4.10.0/themes
import math, os, sys

H = 23                                  # the title bar
TL, TR, BW, CORNER = 31, 89, 5, 18      # widths: the left box, the right end; the borders; the bottom corners
BUTTON = 21


def rgb(text):
    return tuple(int(text[i:i + 2], 16) for i in (0, 2, 4))


def grey(colour, lift=0):
    v = int(min(255, 0.299 * colour[0] + 0.587 * colour[1] + 0.114 * colour[2] + lift))
    return (v, v, v)


def mix(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


# the blue of the title bar, a colour for every row
BLUE = [rgb(c) for c in ('000412 30404D B5D8F4 5984A4 B4DAF1 95BED4 8EC1DE 88BDDD 8CB8DB 8DB4DB 89B3DB 86B0D8 82ADD7 '
                         '7DAAD4 7BA7D4 7AA6D3 78A4D1 6F9AC7 759ECA 6F96C1 7095BF 6F92BC 51729B').split()]

# the colours that differ between the two: the border from the outside to the window, and the boxes
VARIANTS = {
    'qnx': dict(border='000308 38404A FFFFFF D8D8D8 9A9C9E', face_top='E2E1DD', face_bottom='CBCCCE',
                face_light='FFFFFF', face_foot='8A8E92', box_edge='8C8E90', box_gap='2A3540', divide='A6A8AA',
                divide_pressed='9A9C9E', text='000000', inactive_text='303030', ridge=0.45),
    'qnx-dark': dict(border='000000 15171B 5A5F68 3A3D43 222428', face_top='45484E', face_bottom='303237',
                face_light='646973', face_foot='1B1C20', box_edge='202226', box_gap='0C0E12', divide='1E2024',
                divide_pressed='17181B', text='EEF2F8', inactive_text='9A9EA8', ridge=0.28),
}
V = None                 # the one being made
OUTLINE = DARK = LEFT = RIGHT = None


def choose(name):
    global V, OUTLINE, DARK, LEFT, RIGHT
    V = VARIANTS[name]
    LEFT = [rgb(c) for c in V['border'].split()]                     # from the outside to the window
    RIGHT = [LEFT[2], LEFT[3], LEFT[4], LEFT[1], LEFT[0]]            # from the window to the outside; the bottom too
    OUTLINE, DARK = LEFT[0], LEFT[1]


def blue(state, y):
    c = BLUE[y]
    if y < 2:
        return (OUTLINE, DARK)[y]
    if V is VARIANTS['qnx']:
        return c if state == 'active' else grey(c, 24)
    # at night: the same ramp, deep, its light lines not far above it
    c = mix((10, 18, 30), c, 0.46)
    if y in (2, 4):
        c = mix(c, blue_flat(8), 0.4)
    return c if state == 'active' else grey(c, 0)


def blue_flat(y):
    return mix((10, 18, 30), BLUE[y], 0.46)


def face(y, shade=0):
    """The light grey of the boxes."""
    if y == 0:
        return OUTLINE
    if y == 1:
        return DARK
    if y == H - 1:
        return rgb(V['face_foot'])
    if y == 2:
        c = rgb(V['face_light'])
    else:
        c = mix(rgb(V['face_top']), rgb(V['face_bottom']), (y - 3) / (H - 5))
    return tuple(max(0, min(255, v + shade)) for v in c)


def canvas(width, height, colour=None):
    return [[colour] * width for _ in range(height)]


def write_xpm(path, pixels, keep=False):
    """keep: a symbol the decorator does not know, which tells it that the colours are meant as they are (it darkens a
    light frame on a dark desktop otherwise, and the sides would no longer match the title bar)."""
    height, width = len(pixels), len(pixels[0])
    colours = []
    for row in pixels:
        for p in row:
            if p not in colours:
                colours.append(p)
    alphabet = '.+@#$%&*=-;>,\')!~{]^/(_:<[}|123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ'
    chars = 1 if len(colours) <= len(alphabet) else 2

    def code(i):
        return alphabet[i] if chars == 1 else alphabet[i // len(alphabet)] + alphabet[i % len(alphabet)]
    name = os.path.basename(path)[:-4].replace('-', '_')
    lines = ['/* XPM */', 'static char * %s_xpm[] = {' % name, '"%d %d %d %d",' % (width, height, len(colours), chars)]
    for i, c in enumerate(colours):
        value = 'None' if c is None else '#%02X%02X%02X' % c
        if keep and i == 0:
            value += ' s %s_keep_2' % ('inactive' if '-inactive' in path else 'active')
        lines.append('"%s c %s",' % (code(i), value))
    for y, row in enumerate(pixels):
        lines.append('"%s"%s' % (''.join(code(colours.index(p)) for p in row), ',' if y < height - 1 else ''))
    open(path, 'w').write('\n'.join(lines) + '\n};\n')


# ---- the emblem: a compass rose, drawn four times the size and averaged down ----
def inside(poly, x, y):
    result = False
    for i in range(len(poly)):
        (x1, y1), (x2, y2) = poly[i], poly[i - 1]
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1) + x1:
            result = not result
    return result


def emblem(size):
    c = 32.0

    def at(r, a):
        return (c + r * math.sin(a), c - r * math.cos(a))

    def disc(r, x=c, y=c):
        return [(x + r * math.cos(2 * math.pi * i / 40), y + r * math.sin(2 * math.pi * i / 40)) for i in range(40)]
    shapes = [(rgb('1C2230'), disc(31)), (rgb('285694'), disc(28)), (rgb('5C92CE'), disc(17, 27, 27))]
    for start, length, half, light, dark in ((math.pi / 4, 23, 12, 'FFCE3A', 'DEA01A'), (0, 30, 13, 'FFEC78', 'F4B820')):
        for i in range(4):
            a = start + i * math.pi / 2
            shapes.append((rgb(light), [at(length, a), (c, c), at(half, a - math.pi / 4)]))
            shapes.append((rgb(dark), [at(length, a), at(half, a + math.pi / 4), (c, c)]))
    shapes += [(rgb('463006'), disc(6)), (rgb('FFF0AA'), disc(3.2))]
    out = []
    n = 4
    for py in range(size):
        row = []
        for px in range(size):
            total, hits = [0, 0, 0], 0
            for sy in range(n):
                for sx in range(n):
                    x = (px + (sx + 0.5) / n) * 64 / size
                    y = (py + (sy + 0.5) / n) * 64 / size
                    for colour, poly in reversed(shapes):
                        if inside(poly, x, y):
                            total = [total[i] + colour[i] for i in range(3)]
                            hits += 1
                            break
            row.append((tuple(v // hits for v in total), hits / (n * n)) if hits else None)
        out.append(row)
    return out


# ---- the title bar ----
def top_left(state):
    p = canvas(TL, H)
    for y in range(H):
        for x in range(TL):
            if y < 2:
                c = (OUTLINE, DARK)[y]
                if x == 0:
                    c = OUTLINE
            elif x < 2:
                c = (OUTLINE, DARK)[x]
            elif x == 2:
                c = rgb(V['face_light'])
            elif x >= 29:
                c = rgb(V['box_gap'])
            elif x == 28:
                c = rgb(V['box_edge'])
            else:
                c = face(y)
            p[y][x] = c
    size = 20
    for ey, row in enumerate(emblem(size)):
        for ex, value in enumerate(row):
            if value is None:
                continue
            colour, cover = value
            x, y = 5 + ex, 2 + ey
            if state != 'active':
                colour = (mix(colour, grey(colour, 40), 0.8) if V is VARIANTS['qnx']
                          else mix(grey(colour, 0), rgb('3A3D43'), 0.35))
            p[y][x] = mix(p[y][x], colour, cover)
    return p


def title(state, width, left_edge=False):
    p = canvas(width, H)
    for y in range(H):
        for x in range(width):
            c = blue(state, y)
            if left_edge and 2 <= y < H - 1:     # the inset line round the blue, at its left end
                if x == 0:
                    c = blue(state, 2)
                elif x == 1 and y >= 3:
                    c = blue(state, 3)
                elif x == 2 and y >= 4:
                    c = blue(state, 4)
            p[y][x] = c
    return p


def top_right(state):
    p = canvas(TR, H)
    # where the black line between the blue and the buttons is, row by row
    notch = {y: 17 for y in range(H)}
    notch.update({2: 19, 3: 18, 19: 18, 20: 19, 21: 19, 22: 19})
    for y in range(H):
        for x in range(TR):
            if y < 2:
                c = (OUTLINE, DARK)[y]
            elif x < notch[y]:
                c = blue(state, y)
            elif x <= notch[y] + (1 if y in (3, 19) else 0):
                c = OUTLINE
            else:
                c = face(y)
                if x == 21:
                    c = rgb(V['face_light'])
            if x >= TR - BW:
                c = RIGHT[x - (TR - BW)]
                if y == 0:
                    c = OUTLINE
                elif y == 1 and x < TR - 1:
                    c = DARK
            p[y][x] = c
    for left, top in ((1, 12), (6, 8), (11, 5)):        # three ridges, each taller than the one before
        for y in range(top, H - 1):
            p[y][left] = mix(blue(state, y), rgb('FFFFFF'), V['ridge'])
            p[y][left + 1] = mix(blue(state, y), rgb('FFFFFF'), V['ridge'] / 3)
            p[y][left + 2] = mix(blue(state, y), (0, 0, 40), 0.18)
        p[top - 1][left] = mix(blue(state, top - 1), rgb('FFFFFF'), V['ridge'] * 0.66)
    return p


# ---- the buttons ----
def glyph(button):
    """{(x, y): colour} on the button."""
    g = {}

    def rect(x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                g[(x, y)] = rgb(c)
    if button == 'hide':
        rect(4, 13, 15, 13, '7CD4F4')
        rect(4, 14, 4, 16, '5AB0E0')
        rect(5, 14, 16, 16, '0E4C86')
        rect(5, 15, 15, 15, '2878BC')
        rect(5, 17, 16, 17, '06244A')
    elif button == 'maximize':
        rect(4, 5, 16, 17, '0E4C74')
        rect(4, 5, 15, 5, '84E0FA')
        rect(4, 6, 4, 16, '60C4F0')
        rect(16, 6, 16, 17, '0A2E40')
        rect(5, 17, 16, 17, '0A2E40')
        rect(6, 7, 14, 15, '2A7CB4')
        rect(7, 8, 13, 14, 'D8DCDE')
        rect(7, 8, 13, 8, 'FFFFFF')
    else:
        cross = set()
        for i in range(11):
            for d in (-1, 0, 1):
                for x, y in ((5 + i + d, 6 + i), (15 - i + d, 6 + i)):
                    if 4 <= x <= 16:
                        cross.add((x, y))
        for x, y in cross:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                if (x + dx, y + dy) not in cross:
                    g[(x + dx, y + dy)] = rgb('3C0A04')
        for x, y in cross:
            g[(x, y)] = mix(rgb('FF9478'), rgb('C8240C'), min(1.0, max(0.0, (x + y - 14) / 14.0)))
        for x, y in ((10, 11), (9, 11), (10, 10), (11, 11), (10, 12)):
            g[(x, y)] = rgb('F23C1E')
    return g


def button(name, state):
    shade = {'pressed': -34, 'prelight': 16, 'prelight-inactive': 12}.get(state, 0)
    p = canvas(BUTTON, H)
    for y in range(H):
        for x in range(BUTTON):
            c = face(y, shade if 2 <= y < H - 1 else 0)
            if 2 <= y < H - 1:
                if x == 0:
                    c = rgb(V['divide_pressed']) if state == 'pressed' else rgb(V['face_light'])
                elif x == BUTTON - 1:
                    c = rgb(V['face_light']) if state == 'pressed' else rgb(V['divide'])
            p[y][x] = c
    off = 1 if state == 'pressed' else 0
    for (x, y), c in glyph(name).items():
        if V is VARIANTS['qnx-dark'] and name != 'close':
            c = mix(c, rgb('BFE6FF'), 0.35)          # (the dark blues would be lost on the dark boxes)
        if state == 'inactive' and V is VARIANTS['qnx-dark']:
            c = mix(grey(c, 0), rgb('3A3D43'), 0.35)
        elif state == 'inactive':
            c = mix(c, grey(c, 50), 0.85)
        elif state == 'prelight-inactive':
            c = mix(c, grey(c, 30), 0.4)
        p[y + off][x + off] = c
    return p


# ---- the borders ----
def corner(right):
    p = canvas(CORNER, BW)
    for y in range(BW):
        for x in range(CORNER):
            side = CORNER - 1 - x if right else x          # how far in from the outer side
            under = BW - 1 - y                             # how far up from the outer bottom
            if side < BW and side <= under:
                c = RIGHT[BW - 1 - side] if right else LEFT[side]
            else:
                c = RIGHT[y]
            p[y][x] = c
    return p


THEMERC = """full_width_title=true
title_vertical_offset_active=0
title_vertical_offset_inactive=0
title_alignment=center
shadow_delta_x=-10
shadow_delta_y=-10
button_offset=0
button_spacing=0
button_layout=|HMC
buttons_in_tab=false
haiku_stacked_tabs=false
active_text_color=#%s
inactive_text_color=#%s
"""

README = """%s
%s

A window frame in the look of the QNX Neutrino 6 desktop, to go with hDesktop's %s theme: a blue title bar between a box
at its left end and the minimize, zoom and close buttons at its right. Drawn by decorators-native/make_qnx.py; not made by
or connected with QNX or BlackBerry.
"""


def main(themes):
    for variant in VARIANTS:
        make(themes, variant)


def make(themes, variant):
    choose(variant)
    folder = os.path.join(themes, variant)
    os.makedirs(folder, exist_ok=True)

    def save(name, pixels, keep=False):
        write_xpm(os.path.join(folder, name + '.xpm'), pixels, keep)
    for state in ('active', 'inactive'):
        save('top-left-' + state, top_left(state))
        save('title-1-' + state, title(state, 4, True))
        for part, width in ((2, 4), (3, 8), (4, 2), (5, 8)):
            save('title-%d-%s' % (part, state), title(state, width))
        save('top-right-' + state, top_right(state))
        save('left-' + state, [list(LEFT) for _ in range(8)], True)
        save('right-' + state, [list(RIGHT) for _ in range(8)], True)
        save('bottom-' + state, [[RIGHT[y]] * 8 for y in range(BW)], True)
        save('bottom-left-' + state, corner(False), True)
        save('bottom-right-' + state, corner(True), True)
    for name in ('close', 'hide', 'maximize'):
        for state in ('active', 'inactive', 'pressed', 'prelight', 'prelight-inactive'):
            save('%s-%s' % (name, state), button(name, state))
    open(os.path.join(folder, 'themerc'), 'w').write(THEMERC % (V['text'], V['inactive_text']))
    open(os.path.join(folder, 'README'), 'w').write(README % (variant, '-' * len(variant),
        'QNX' if variant == 'qnx' else 'QNX (dark)'))
    print('made', folder)


if __name__ == '__main__':
    main(sys.argv[1])
