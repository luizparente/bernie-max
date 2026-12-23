"""The Silver Crane Fan: silver sticks, ivory guards, indigo silk painted with a crane in flight before a red sun, a red tassel. Hand-laid from polar geometry, the crane placed pixel by pixel."""
import math
from engine import Picture, ellipse, stroke, poly

SILK = [0x5a8ad0, 0x3a62ac, 0x284480, 0x1a2c58]
SILVER = [0xffffff, 0xd2dcea, 0x93a2bc, 0x5a6888]
IVORY = [0xfffbe8, 0xf0dcb4, 0xc4a478, 0x8a6a50]
GOLD = [0xfff0a0, 0xf0c048, 0xb07c24, 0x6c4612]
RED = [0xff8c62, 0xe43a30, 0xa81c2c, 0x660e22]

CRANE = [
    "..kk............",
    "..kWkk..........",
    "...kWWk.........",
    "....WWWWk...rr..",
    ".....WWWWw..WWyy",
    "......WWWWw.W...",
    ".wwWWWWWWWWWW...",
    "dd.wwWWWWWww....",
    "..dd..www.......",
    "dd..............",
]
CRANE_KEYS = {"k": 0x141c34, "W": 0xffffff, "w": 0xc8d4ea, "n": 0x2a3050, "r": 0xff3a2a, "y": 0xffc838, "d": 0x39414f}


def silk_sector(p, cx, cy, radius, spread, squash=1.0, paint=True, ribs=9, turn=False):
    """An open fan with its pivot at (cx, cy): the silk from `spread` degrees to 180 - spread, pleated, the bare sticks under it."""
    a0, a1 = math.radians(spread), math.radians(180 - spread)
    inner = radius * 0.40
    for y in range(p.h):
        for x in range(p.w):
            dx, dy = x + 0.5 - cx, (cy - y - 0.5) / squash
            r = math.hypot(dx, dy)
            sun_x = dx
            if turn:                                                # swung forward: the fan's own "up" points the way he faces
                dx, dy = -dy, dx
            if r > radius + 0.3 or r < 1.0 or dy < -0.6:
                continue
            a = math.atan2(max(dy, 0.0), dx)
            if a < a0 - 0.02 or a > a1 + 0.02:
                continue
            u = (a - a0) / max(a1 - a0, 0.01) * (ribs - 1)          # which pleat, and how far across it
            f = u - math.floor(u)
            if r >= inner:
                if r > radius - 1.0:                               # the silver edge
                    dx = sun_x if turn else dx
                    p.dots([(x, y)], SILVER[0] if dx > -radius * 0.2 else SILVER[1] if dx > -radius * 0.7 else SILVER[2])
                elif r > radius - 2.0:
                    p.dots([(x, y)], GOLD[1] if dx > -radius * 0.4 else GOLD[2])
                else:
                    tone = 0 if f < 0.34 else (1 if f < 0.72 else 2)
                    if dx > radius * 0.3 and tone > 0:
                        tone -= 1
                    if dx < -radius * 0.45:
                        tone += 1
                    if r < inner + 1.0:
                        tone += 1
                    p.dots([(x, y)], SILK[min(tone, 3)])
            else:                                                   # sticks: silver, parted by gaps
                if f < 0.30 or f > 0.82:
                    p.dots([(x, y)], SILVER[1] if dx >= 0 else SILVER[2])
                elif r < inner * 0.45:
                    p.dots([(x, y)], SILVER[3])
    for a, lit in ((a0, True), (a1, False)):                        # the two ivory guard sticks
        for i in range(int(radius * 2) + 1):
            r = i / 2.0
            x, y = cx + math.cos(a) * r - 0.5, cy - math.sin(a) * r * squash - 0.5
            if turn:
                x, y = cx + math.sin(a) * r - 0.5, cy + math.cos(a) * r - 0.5
            p.dots([(x, y)], IVORY[1] if lit else IVORY[2])
            p.dots([(x + (-1 if lit else 1), y)], IVORY[0] if lit else IVORY[3])


def tassel(p, x, y, length=5, sway=0):
    for i in range(length - 2):
        p.dots([(x + (sway * i) // length, y + i)], RED[1])
    tx = x + sway * (length - 2) // length
    p.dots([(tx - 1, y + length - 2), (tx, y + length - 2), (tx + 1, y + length - 2)], GOLD[1])
    p.dots([(tx - 1, y + length - 1), (tx, y + length - 1)], RED[1])
    p.dots([(tx + 1, y + length - 1), (tx - 1, y + length), (tx + 1, y + length)], RED[2])


def rivet(p, cx, cy):
    p.dots([(cx - 1, cy - 1), (cx, cy - 1), (cx - 1, cy), (cx, cy)], GOLD[1])
    p.dots([(cx, cy - 1)], GOLD[0])
    p.dots([(cx - 1, cy)], GOLD[2])


def crane(p, left, top, rows=CRANE):
    """The crane, with a deep blue line round it so it reads off the silk."""
    solid = {(x, y) for y, row in enumerate(rows) for x, c in enumerate(row) if c != "."}
    for x, y in solid:
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if (nx, ny) not in solid:
                p.dots([(left + nx, top + ny)], 0x16244c)
    p.stamp(left, top, rows, CRANE_KEYS)


def sun(p, x, y, r=3):
    for dx in range(-r, r + 1):
        for dy in range(-r, r + 1):
            if dx * dx + dy * dy <= r * r + 1:
                p.dots([(x + dx, y + dy)], RED[0] if dx - dy > 1 else (RED[1] if dx - dy > -3 else RED[2]))


def open_fan():
    """Wide open, as it rests and as it is swung: 40 x 27, the pivot at (20, 21)."""
    p = Picture(40, 28)
    silk_sector(p, 20, 21, 19.5, 8)
    sun(p, 9, 13, 2)
    crane(p, 11, 4)
    rivet(p, 20, 21)
    tassel(p, 19, 22, 6, -2)
    return p


def swung_fan():
    """Flicked out ahead of him to throw its wind: the same fan turned on its side, pivot in his fist at (4, 21)."""
    p = Picture(28, 42)
    silk_sector(p, 4, 21, 19.5, 14, ribs=9, turn=True)
    crane(p, 12, 14, [r[2:13] for r in CRANE[1:8]])
    rivet(p, 4, 21)
    tassel(p, 3, 23, 6, -1)
    return p


def half_fan():
    p = Picture(40, 28)
    silk_sector(p, 20, 21, 19.5, 40, ribs=7)
    crane(p, 14, 5, [r[2:13] for r in CRANE[1:8]])
    rivet(p, 20, 21)
    tassel(p, 19, 22, 6, -1)
    return p


def sliver_fan():
    p = Picture(40, 28)
    silk_sector(p, 20, 21, 19.5, 68, ribs=5)
    for i in range(3, 17):
        p.dots([(20, 20 - i)], SILVER[1])
        p.dots([(17 + (i * 0), 20 - i)], SILK[3]) if i > 9 else None
    rivet(p, 20, 21)
    tassel(p, 19, 22, 6, 0)
    return p


def closed_fan():
    """Folded, carried: a stick held low in the fist, the tassel swinging under it."""
    p = Picture(24, 24)
    p.part(stroke([(5, 15), (20, 4)], [3.6, 2.6]), (IVORY[0], IVORY[1], IVORY[2], IVORY[3]), radius=1.8)
    for i in range(12):
        p.dots([(7 + i, 14 - int(round(i * 0.72)))], SILVER[0] if i % 4 else SILVER[2])
    p.dots([(18, 6), (19, 5), (20, 4), (20, 5)], SILK[0])
    p.dots([(19, 4), (20, 3), (21, 3)], SILVER[1])
    rivet(p, 5, 16)
    tassel(p, 4, 17, 6, -2)
    return p


def canopy():
    """Held flat overhead to glide: a low wide arch on a short grip."""
    p = Picture(44, 24)
    silk_sector(p, 22, 15, 21.5, 2, squash=0.62, ribs=11)
    crane(p, 14, 3, [r for r in CRANE[1:8]])
    rivet(p, 22, 15)
    p.part(stroke([(22, 16), (22, 20)], [2.6, 2.6]), (IVORY[0], IVORY[1], IVORY[2], IVORY[3]), radius=1.4)
    tassel(p, 18, 16, 6, -3)
    return p


def icon():
    p = Picture(16, 16)
    silk_sector(p, 8, 11, 8.2, 10, ribs=7)
    p.dots([(5, 6), (6, 7), (7, 7), (8, 6), (9, 6), (10, 5)], 0xffffff)
    p.dots([(7, 8), (6, 8)], 0xc8d4ea)
    p.dots([(11, 4)], 0xff3a2a)
    rivet(p, 8, 11)
    tassel(p, 7, 12, 3, 0)
    return p


def rock():
    """The flat rock beside the pool it rests on: dark volcanic stone, a lip of snow, a tuft of moss."""
    p = Picture(36, 11)
    body = poly([(1, 11), (2, 6), (6, 3), (13, 3.5), (17, 1.5), (27, 2), (31, 4.5), (33, 4), (35, 11)])
    p.part(body, (0x8a809c, 0x564e70, 0x362e4e, 0x201a32), radius=4.0)
    p.part(poly([(20, 11), (23, 5), (30, 4.5), (35, 11)]), (0x6e6488, 0x463e60, 0x2a2442, 0x1a142a), radius=3.0, line=True)
    p.dots([(x, 4) for x in range(7, 13)] + [(x, 2) for x in range(18, 27)], 0x9e94b0)
    p.dots([(9, 6), (10, 7), (11, 7), (12, 8), (16, 5), (17, 6), (6, 8)], 0x201a32)
    p.dots([(10, 6), (17, 5), (7, 8)], 0x8a809c)
    p.dots([(29, 5), (30, 5), (31, 6), (32, 7), (32, 8)], 0x6cae6a)
    p.dots([(30, 4), (31, 5), (29, 4)], 0xa4d884)
    p.dots([(3, 6), (4, 5), (5, 4), (6, 4), (7, 4), (6, 3), (4, 6)], 0xeef4fc)
    p.dots([(3, 7), (8, 4), (5, 5)], 0xb8c4e4)
    return p


FRAMES = [("open", open_fan), ("half", half_fan), ("sliver", sliver_fan), ("closed", closed_fan), ("swung", swung_fan), ("canopy", canopy), ("icon", icon), ("rock", rock)]
