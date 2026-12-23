"""The Kettle Wisp: a fussy old iron tea kettle that floats on its own steam, with a red-lacquered grip, a hinged lid that rattles and two hot little eyes."""
import math
from engine import Picture, ellipse, stroke, poly, arc

W, H = 48, 46
IRON = (0x93a0bc, 0x59627e, 0x39405a, 0x22263a, 0xe8f0ff)
IRON_FAR = (0x59627e, 0x3f4560, 0x2a2e44, 0x1a1c2c)
BRASS = (0xffe9a0, 0xe0ac48, 0xa87028, 0x6a4018, 0xfffbe0)
RED = (0xff8a60, 0xd83c30, 0x9c2030, 0x601228)
CORD = 0xf4d898
RUST = (0xd8805a, 0xaa5538, 0x7a3428, 0x501c20)
HEAT = [(0x8a4434, 0x6a3030), (0xd86030, 0xa03c2c), (0xffa838, 0xe05a2a)]
GLOW = 0xffb030
HOT = 0xfff4c0
EYE = 0xff4a20
DEEP = 0x14101c
C = {"k": DEEP, "r": EYE, "o": GLOW, "y": HOT, "b": IRON[0], "d": IRON[3], "w": 0xffffff, "h": 0x93a0bc, "m": 0xff7a28, "R": 0xb01c10}

EYES = {
    "glare": ["kk...........kk",
              "hkkk.......kkkh",
              ".hhkkk...kkkhh.",
              ".kyyokk.kkoyyk.",
              ".koorrk.krrook.",
              "..kkkk...kkkk.."],
    "blink": ["kk...........kk",
              "hkkk.......kkkh",
              ".hhkkk...kkkhh.",
              ".kkkkkk.kkkkkk.",
              "..oooo...oooo..",
              "..............."],
    "wide":  ["kkkk.......kkkk",
              ".kkkkk...kkkkk.",
              ".koyyok.koyyok.",
              ".kywwyk.kywwyk.",
              ".koyyok.koyyok.",
              "..kkkk...kkkk.."],
    "squeeze": ["kk...........kk",
                "kkkk.......kkkk",
                ".kkkkk...kkkkk.",
                ".kyyyyk.kyyyyk.",
                "..koook.koook..",
                "...kk.....kk..."],
    "hurt":  [".y..y.....y..y.",
              "..yy.......yy..",
              "..yy.......yy..",
              ".y..y.....y..y.",
              "...............",
              "..............."],
}
MOUTHS = {
    "purse": ["..kkkk..",
              ".kkhhkk.",
              "kk....kk"],
    "open":  [".kkkkkk.",
              "kyoooyyk",
              "komrrmok",
              "komrrmok",
              ".kkkkkk."],
    "grit":  ["kkkkkkkk",
              "kywkwykk",
              "kwkywkyk",
              ".kkkkkk."],
    "wail":  ["..kkkk..",
              ".krRRrk.",
              ".krRRrk.",
              "..kkkk.."],
}


def wisp(mirror=False, bob=0, lean=0, lid=0.0, lift=0, eyes="glare", mouth="purse", heat=0, handle=0, spout=0, dent=False):
    p = Picture(W, H, mirror)
    p.dx, p.dy = lean, bob + 7
    cx, cy = 21.0, 24.0
    # the spout, behind the belly at its root: a swan's neck rising to a brass lip
    s = [(cx + 8, cy + 2), (cx + 13, cy + 0.5), (cx + 15.5 + spout, cy - 4), (cx + 19.0 + spout, cy - 7.5)]
    p.part(stroke(s, [7.0, 5.4, 4.2, 3.4]), IRON, radius=2.6)
    p.part(stroke([s[-1], (s[-1][0] + 1.8, s[-1][1] - 1.6)], [4.6, 4.6]), BRASS, radius=1.8, line=True)
    p.dots([(s[-1][0] + 2, s[-1][1] - 2), (s[-1][0] + 3, s[-1][1] - 2), (s[-1][0] + 2, s[-1][1] - 3)], DEEP)
    # the far lug
    p.part(ellipse(cx + 8.5, cy - 7.0, 2.2, 2.4), IRON_FAR, radius=2.0)
    # the arched handle: iron, with a red-lacquered grip bound in cord
    hx = handle
    path = [(cx - 9.5, cy - 6.0), (cx - 12.5 + hx * 0.5, cy - 13), (cx - 9.5 + hx, cy - 20), (cx - 2.0 + hx, cy - 24.0), (cx + 6.0 + hx, cy - 22.5), (cx + 11.0 + hx * 0.5, cy - 15), (cx + 9.5, cy - 7.5)]
    p.part(stroke(path, [2.6] * len(path)), IRON, radius=1.4)
    grip = stroke([(cx - 7.0 + hx, cy - 22.2), (cx - 1.0 + hx, cy - 24.2), (cx + 5.0 + hx, cy - 23.0)], [4.4, 4.8, 4.4])
    p.part(grip, RED, radius=2.3, line=True)
    for gx, gy in ((-6, -22), (3, -23)):
        p.dots([(cx + gx + hx, cy + gy - 1), (cx + gx + hx, cy + gy), (cx + gx + hx + 1, cy + gy + 1)], CORD)
    p.dots([(cx - 3 + hx, cy - 25), (cx - 2 + hx, cy - 25), (cx - 1 + hx, cy - 26)], 0xffc0a0)
    # the belly: a squat round pot on a flat foot
    belly = ellipse(cx, cy + 0.5, 12.2, 10.0) | poly([(cx - 8, cy + 6), (cx + 8, cy + 6), (cx + 6, cy + 11.4), (cx - 6, cy + 11.4)])
    p.part(belly, IRON, radius=9.0, gloss=True, bias=0.06)
    foot = poly([(cx - 6.5, cy + 10.0), (cx + 6.5, cy + 10.0), (cx + 5.5, cy + 13.0), (cx - 5.5, cy + 13.0)])
    p.part(foot, IRON_FAR, radius=2.0, line=True)
    if heat:                                                        # it is coming to the boil: the foot and the belly's underside glow
        lit, sh = HEAT[heat - 1]
        for x in range(int(cx) - 8, int(cx) + 9):
            d = abs(x - cx)
            top = cy + 9.0 - (heat - 1) * 1.4 - (1.5 if (x + heat) % 3 == 0 else 0) + d * d / 26.0
            for y in range(int(top), int(cy + 11)):
                if (x, y) in belly:
                    p.dots([(x, y)], lit if (y > top + 1 and d < 6) else sh)
        p.dots([(cx - 4 + i, cy + 12) for i in range(0, 9, 2)], lit)
    # the cast iron's pimples ("hail" pattern), a row under the shoulder, and another lower on the shaded side
    for i, x in enumerate(range(int(cx) - 9, int(cx) + 10, 3)):
        if abs(x - cx - 3) < 8:
            continue
        y = int(cy - 4 + (abs(x - cx) ** 2) / 40.0)
        p.dots([(x, y)], IRON[0] if x > cx - 3 else IRON[1])
        p.dots([(x, y + 1)], IRON[3])
    for x, y in ((-9, 1), (-7, 4), (-10, -1), (-5, 7)):
        p.dots([(cx + x, cy + y)], IRON[0])
        p.dots([(cx + x, cy + y + 1)], IRON[3])
    # the brass shoulder band
    for x in range(int(cx) - 11, int(cx) + 12):
        y = int(round(cy - 6.0 + ((x - cx) ** 2) / 55.0))
        if (x, y) in belly:
            p.dots([(x, y)], BRASS[1] if x > cx + 3 else (BRASS[2] if x > cx - 6 else BRASS[3]))
            p.dots([(x, y + 1)], IRON[3])
    # wear: a dent, a rust bloom, a riveted patch
    p.dots([(cx - 8, cy + 3), (cx - 7, cy + 2), (cx - 6, cy + 3), (cx - 7, cy + 4)], IRON[3])
    p.dots([(cx - 7, cy + 3)], IRON[2])
    p.dots([(cx - 6, cy + 2), (cx - 6, cy + 4)], IRON[0])
    p.dots([(cx + 8, cy + 6), (cx + 9, cy + 5), (cx + 7, cy + 7), (cx + 8, cy + 7)], RUST[1])
    p.dots([(cx + 9, cy + 6), (cx + 10, cy + 5)], RUST[0])
    p.dots([(cx + 9, cy + 7)], RUST[2])
    if dent:
        p.dots([(cx + 2, cy - 4), (cx + 3, cy - 3), (cx + 2, cy - 2), (cx + 3, cy - 1), (cx + 4, cy - 1)], DEEP)
        p.dots([(cx + 4, cy - 2), (cx + 4, cy - 4)], IRON[4])
    # the face
    p.stamp(int(cx) - 4, int(cy) - 4, EYES[eyes], C)
    p.stamp(int(cx) - 1, int(cy) + 3, MOUTHS[mouth], C)
    # the near lug
    p.part(ellipse(cx - 9.5, cy - 6.0, 2.4, 2.6), IRON, radius=2.2, line=True)
    p.dots([(cx - 10, cy - 6)], DEEP)
    # the mouth of the pot and the lid on its hinge (at the lid's left)
    p.part(ellipse(cx, cy - 9.0, 8.0, 2.2), IRON_FAR, radius=1.6, line=True)
    p.dots([(cx + i, cy - 9) for i in range(-6, 7)], DEEP)
    p.dots([(cx + i, cy - 8) for i in range(-7, 8)], BRASS[2])
    p.dots([(cx + i, cy - 8) for i in range(1, 7)], BRASS[1])
    p.dots([(cx + i, cy - 8) for i in range(4, 6)], BRASS[0])
    hinge = (cx - 7.5, cy - 9.8 - lift)
    ca, sa = math.cos(-lid), math.sin(-lid)

    def turn(x, y):
        return (hinge[0] + x * ca - y * sa, hinge[1] + x * sa + y * ca)

    if lid > 0.05 or lift > 0:                                      # the boiling inside, seen in the gap: dark, with a hot surface
        gap = poly([(cx - 6, cy - 9.5), (cx + 6.5, cy - 9.5), turn(13, -0.4), turn(2, -0.4)])
        p.part(gap, (0x6a2418, 0x48141c, 0x300c18, 0x200814), radius=3.0, seam=False, flat=1)
        for i in range(-5, 7):
            p.dots([(cx + i, cy - 10)], HOT if i % 4 == 1 else (GLOW if i % 2 == 0 else 0xff7a28))
            if i % 3 == 0 and (lid > 0.2 or lift > 0):
                p.dots([(cx + i, cy - 11)], GLOW)
                p.dots([(cx + i + 1, cy - 12)], 0xff7a28)
    dome = [turn(0.0, 0.4), turn(1.6, -2.4), turn(5.0, -4.0), turn(10.0, -4.0), turn(13.4, -2.4), turn(15.0, 0.4)]
    p.part(poly(dome), IRON, radius=3.0, gloss=True, line=True)
    for x in range(1, 15):
        p.dots([turn(x + 0.0, -0.3)], IRON[3] if x < 8 else IRON[2])
    knob = turn(7.6, -5.4)
    p.part(ellipse(knob[0], knob[1], 2.2, 1.9), BRASS, radius=2.0, gloss=True, line=True)
    return p


def drift(m, k):
    return wisp(m, bob=[0, -1, -2, -1, 0, 1][k], lid=[0.0, 0.10, 0.24, 0.10, 0.0, 0.0][k], lift=[0, 1, 2, 1, 0, 0][k],
                handle=[0, 0, 1, 1, 0, 0][k], eyes="blink" if k == 4 else "glare", mouth="purse")


def whistle(m, k):
    return wisp(m, bob=[0, 0, -1][k], lean=[1, -1, 0][k], lid=[0.16, 0.30, 0.42][k], lift=[0, 1, 1][k], heat=k + 1, eyes="wide" if k else "glare",
                mouth="grit", handle=[-1, 1, 0][k], spout=0)


def burst(m, k):
    return wisp(m, bob=[0, 0, 0, 0, 1][k], lean=[-2, -3, -2, -1, 0][k], lid=[0.55, 0.45, 0.30, 0.18, 0.06][k], lift=[2, 1, 1, 0, 0][k], heat=[3, 3, 2, 1, 1][k],
                eyes="squeeze" if k < 3 else "glare", mouth="open" if k < 4 else "purse", spout=[2, 2, 1, 0, 0][k], handle=[1, 0, 0, 0, 0][k])


def hurt(m, k):
    return wisp(m, bob=[-1, 1][k], lean=[-3, -2][k], lid=[1.25, 0.9][k], lift=[1, 0][k], eyes="hurt", mouth="wail", dent=True, handle=[-2, -1][k])


FRAMES = ([("drift%d" % k, lambda m, k=k: drift(m, k)) for k in range(6)]
          + [("whistle%d" % k, lambda m, k=k: whistle(m, k)) for k in range(3)]
          + [("burst%d" % k, lambda m, k=k: burst(m, k)) for k in range(5)]
          + [("hurt%d" % k, lambda m, k=k: hurt(m, k)) for k in range(2)])
