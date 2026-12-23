"""The Steam Macaque: a snow monkey on all fours. A head of its own (a cream ruff round a small flushed face with red eyes, round ears), a darker back over a cream belly, four separate
limbs with daylight between them, a curled tail, and a folded towel slipping off the top of its head."""
from engine import Picture, ellipse, stroke, tufts

W, H = 40, 42
FLOOR = 33                                 # the row its knuckles and feet stand on, before the picture is moved down

BACK = (0xa08478, 0x765a58, 0x584250, 0x3c2a40)      # the coat on its back: a dark taupe...
LIMB = (0xe4ccae, 0xb89880, 0x866a62, 0x56404e)      # ...the near limbs a step lighter, so they stand off it...
FUR = (0xfaead0, 0xdcc09c, 0xa88470, 0x6c5058)       # ...the pale ruff and limbs' fronts...
BELLY = (0xfff6e2, 0xf0dcbc, 0xc8a890, 0x8c6c68)     # ...and the cream underside
FAR = (0x8a6e6c, 0x6a525c, 0x503c4c, 0x36283c)
SKIN = (0xf0a8a4, 0xc87478, 0x90485c, 0x5c2c48)
SKIN_FAR = (0xa86c78, 0x865064, 0x623a50, 0x40263c)
CLOTH = (0x9ad8ff, 0x4c9cdc, 0x2c64ac, 0x1c3c74)    # keyed per variant in C: the towel's lit, mid, shade and crease

C = {"k": 0x3a2030, "H": FUR[0], "h": FUR[1], "j": FUR[2], "E": SKIN[0], "e": SKIN[2], "L": 0xff9a80, "R": 0xe2524a, "D": 0xa82c40, "n": 0x5a1430, "m": 0x4a0e24,
     "B": 0x42101e, "r": 0xff2418, "y": 0xfff2a0, "w": 0xffffff, "f": 0xfff4e4, "M": 0x8c1c34, "T": 0xd85a6a,
     "l": CLOTH[0], "W": CLOTH[1], "g": CLOTH[2], "G": CLOTH[3], "v": 0xb8c4e0, "Y": 0xfffcf0}

# The head, hand placed, facing right: the ear stands clear at the back, the ruff frames a small face.
HEAD = [
    "......kkkk.....",
    "....kkHHHHkk...",
    "...khHHHHHHHk..",
    "..khhHHHHHHHHk.",
    ".khkkkHRRHRRHk.",
    "khkEEkRRRRRRRHk",
    "khkEekRRRRRRRHk",
    "khkEekRRRRRRRHk",
    ".khkkhhRRLLRRk.",
    ".kjhhHhRLnLnLk.",
    "..kjhhHHRRRRhk.",
    "..kkjhHhhhhhk..",
    "....kkjkkkkk...",
]
EYES = {        # rows 4..7, from column 6
    "glare": ["RRRHRRR", "BBBRBBB", "kryRkry", "RkkDRkk"],
    "wide":  ["RRRHRRR", "kkkRkkk", "kwrRkwr", "kkkRkkk"],
    "shut":  ["RRRHRRR", "RRRRRRR", "BBBRBBB", "kkRRRkk"],
    "hurt":  ["RRRHRRR", "kRRRRRk", "RkkRkkR", "kRRRRRk"],
}
MOUTHS = {      # rows 9..10, from column 6
    "frown": ["hRLnLnL", "hDmmmDh"],
    "open":  ["hRLnLnL", "DmfMfmD"],
    "grit":  ["hRLnLnL", "DfwfwfD"],
}
TOWEL = [       # a towel folded in three and laid flat: two layers with the fold between, its end over the back
    ".lllllllllll.",
    "lWWwWwWWWWWWg",
    ".GGGGGGGGGGGl",
    "lWWwWwWWWWWg.",
]
DRAPE = [
    ".lW",
    "lWg",
    "lWg",
    "wwv",
    "Wg.",
    "w.w",
]


def limb(p, root, joint, end, far, paw=True):
    """One leg or arm, from the body through its joint to the paw, edged so it parts from whatever it crosses."""
    coat = FAR if far else LIMB
    p.part(stroke([root, joint, end], [5.2, 3.6, 2.8] if not far else [4.6, 3.4, 2.6]), coat, radius=2.2, line=not far, joint=(root[0], root[1], 2.4))
    if not far:                                                             # a paler front edge: which way it is bent reads at a glance
        p.dots([(joint[0] + 1, joint[1]), (joint[0] + 1, joint[1] - 1)], FUR[1])
    if paw:
        p.part(ellipse(end[0] + 1.0, end[1] + 0.4, 2.7 if not far else 2.4, 1.5), SKIN_FAR if far else SKIN, radius=1.5, line=not far)


def macaque(mirror=False, body=(0, 0), head=(0, 0), arm=((18, 28), (21, 33)), farm=((21, 27), (24, 33)), leg=((14, 28), (9, 33)), fleg=((17, 28), (14, 33)),
            towel=(0, 0), flap=0, eyes="glare", mouth="frown", tail=0, sit=False, towel_off=False, reach=None):
    p = Picture(W, H, mirror)
    p.dx, p.dy = 2, 7                                          # room for the tail, and the paws down on the floor row
    bx, by = body
    shoulder = (18 + bx, 20 + by)
    hip = (9 + bx, 20 + by)
    if sit:
        shoulder, hip = (17 + bx, 21 + by), (11 + bx, 27 + by)

    # ---- the far limbs ----
    limb(p, (shoulder[0] + 1, shoulder[1]), farm[0], farm[1], True)
    limb(p, (hip[0] + 2, hip[1]), fleg[0], fleg[1], True)

    # ---- the tail: a brush curled up off the rump ----
    tx, ty = hip[0] - 3, hip[1] - 2
    path = [(tx + 1, ty + 1), (tx - 3, ty - 1), (tx - 5, ty - 5 + tail), (tx - 4, ty - 9 + tail), (tx - 1, ty - 10 + tail)]
    p.part(tufts(stroke(path, [3.8, 3.4, 3.4, 3.0, 2.4]), 3, 11), BACK, radius=2.0, line=True)

    # ---- the body: darker above, cream beneath ----
    if sit:
        trunk = ellipse(13 + bx, 25 + by, 6.4, 7.6) | ellipse(12 + bx, 28 + by, 6.6, 5.0) | ellipse(16 + bx, 21 + by, 5.0, 5.4)
        under = ellipse(19.5 + bx, 24.5 + by, 4.6, 8.0)
    else:
        trunk = ellipse(13 + bx, 19.5 + by, 7.4, 5.2) | ellipse(9.5 + bx, 19 + by, 5.6, 5.2) | ellipse(18 + bx, 20.5 + by, 5.8, 5.8)
        under = ellipse(15 + bx, 24.5 + by, 10.0, 4.4) | ellipse(22.5 + bx, 21 + by, 4.6, 6.4)
    p.part(tufts(trunk, 3, 21, directions=((-1, 0), (-1, -1), (0, -1))), BACK, radius=6.0, bias=-0.04)

    p.dots([(x, min(y for a, y in trunk if a == x) + 1) for x in range(8 + bx, 18 + bx, 2) if any(a == x for a, y in trunk)], BACK[0])

    # ---- the near hind leg: a round haunch, then the shin and foot ----
    haunch = ellipse(hip[0] + 0.5, hip[1] + (0.5 if not sit else 1.0), 4.4, 4.4)
    p.part(haunch, LIMB, radius=3.6, line=True, joint=(hip[0] + 0.5, hip[1] - 3.0, 2.4))
    p.part(under, BELLY, radius=3.0, seam=False, clip=trunk, flat=0)                 # the cream underside and chest
    p.part(under - {(x, y - 2) for x, y in under}, BELLY, radius=2.0, seam=False, clip=trunk, flat=1)
    limb(p, (hip[0] + 1, hip[1] + 2), leg[0], leg[1], False)

    # ---- the near arm ----
    if reach is None:
        p.part(ellipse(shoulder[0] - 0.5, shoulder[1] + 0.5, 3.4, 3.8), LIMB, radius=3.0, line=True, joint=(shoulder[0] - 0.5, shoulder[1] - 3.0, 2.4))
        limb(p, (shoulder[0], shoulder[1] + 1), arm[0], arm[1], False)

    # ---- the head ----
    hx, hy = 18 + head[0] + bx, 8 + head[1] + by
    if sit:
        hx, hy = 14 + head[0] + bx, 7 + head[1] + by
    rows = list(HEAD)
    for r, patch in enumerate(EYES[eyes]):
        rows[4 + r] = rows[4 + r][:6] + patch + rows[4 + r][14:]
    for r, patch in enumerate(MOUTHS[mouth]):
        rows[9 + r] = rows[9 + r][:6] + patch + rows[9 + r][14:]
    p.stamp(hx, hy, rows, C)

    # ---- the towel, folded on its head ----
    ox, oy = hx + towel[0], hy + towel[1]
    if not towel_off:
        for i, row in enumerate(DRAPE):
            p.stamp(ox - 0 - (flap * i) // 4, oy + 1 + i, [row], C)
        p.stamp(ox + 1, oy - 2, TOWEL, C)
    if reach is not None:                       # a hand up at the towel
        rx, ry = reach
        p.part(stroke([(shoulder[0] - 2, shoulder[1] + 1), (shoulder[0] - 8, shoulder[1] - 7), (rx, ry)], [4.8, 3.8, 3.0]), LIMB, radius=2.2, line=True)
        p.part(ellipse(rx + 0.4, ry, 2.3, 2.0), SKIN, radius=1.6, line=True)
    return p


# the scamper: a trot, six frames; the near arm and the far leg swing together, the other two half a stride behind
SWING = [(6, 0), (3, 0), (-1, 0), (-5, 0), (-2, 4), (3, 4)]        # how far ahead of its root a paw is, and how high it is lifted


def fore(root_x, k, bob):
    dx, up = SWING[k]
    paw = (root_x + dx, FLOOR - up)
    return ((root_x + dx // 2 - 1 - (1 if up else 0), 27 + bob - up // 2), paw)


def hind(root_x, k, bob):
    dx, up = SWING[k]
    paw = (root_x + dx, FLOOR - up)
    return ((root_x + dx // 2 + 3, 27 + bob - up // 2), paw)


def scamper(mirror, k):
    bob = [0, -1, -1, 0, -1, -1][k]
    other = (k + 3) % 6
    return macaque(mirror, body=(0, bob), head=(0, [0, 0, 1, 0, 0, 1][k]), arm=fore(19, k, bob), farm=fore(23, other, bob), leg=hind(8, other, bob), fleg=hind(13, k, bob),
                   flap=[0, 1, 2, 1, 0, -1][k], towel=(0, [0, 0, -1, 0, 0, 0][k]), tail=[0, -1, -1, 0, 1, 1][k])


def hop(mirror, k):
    if k == 0:      # the crouch: the warning
        return macaque(mirror, body=(0, 4), head=(0, 0), arm=((22, 30), (21, 33)), farm=((25, 30), (24, 33)), leg=((16, 29), (9, 33)), fleg=((18, 29), (13, 33)),
                       mouth="grit", tail=1, towel=(0, 1))
    if k == 1:      # the leap: stretched out, arms reaching, legs trailing
        return macaque(mirror, body=(1, -4), head=(0, -1), arm=((25, 21), (30, 22)), farm=((24, 16), (30, 14)), leg=((6, 24), (2, 29)), fleg=((9, 25), (6, 31)),
                       flap=2, towel=(-1, -1), mouth="open", tail=-1)
    if k == 2:      # the top of it, everything tucked
        return macaque(mirror, body=(0, -5), arm=((22, 22), (26, 24)), farm=((25, 20), (29, 21)), leg=((15, 23), (11, 27)), fleg=((18, 23), (15, 27)),
                       flap=3, towel=(-1, -2), mouth="open", tail=-2)
    return macaque(mirror, body=(0, 3), head=(0, 1), arm=((21, 29), (24, 33)), farm=((24, 29), (28, 33)), leg=((14, 29), (8, 33)), fleg=((17, 29), (13, 33)),
                   flap=-1, towel=(1, 1), eyes="shut", mouth="grit", tail=2)


def adjust(mirror, k):      # it sits back on its haunches and pushes the slipping towel up
    return macaque(mirror, sit=True, farm=((24, 27), (26, 33)), leg=((23, 26), (19, 33)), fleg=((24, 28), (23, 33)), towel=[(3, 2), (1, 0), (0, -1)][k],
                   flap=[1, 0, -1][k], eyes=["glare", "shut", "shut"][k], reach=[(13, 10), (14, 7), (15, 5)][k], tail=1)


def hurt(mirror, k):
    if k == 0:
        return macaque(mirror, body=(0, -2), head=(-1, -1), arm=((24, 18), (28, 14)), farm=((24, 15), (27, 10)), leg=((14, 27), (19, 30)), fleg=((18, 26), (23, 28)),
                       flap=3, towel=(-2, -3), eyes="wide", mouth="open", tail=-2)
    return macaque(mirror, body=(0, 2), head=(-1, 1), arm=((24, 27), (29, 30)), farm=((24, 24), (29, 25)), leg=((15, 30), (20, 33)), fleg=((17, 30), (13, 33)),
                   towel_off=True, eyes="hurt", mouth="grit")


FRAMES = ([("scamper%d" % k, lambda m, k=k: scamper(m, k)) for k in range(6)]
          + [("hop%d" % k, lambda m, k=k: hop(m, k)) for k in range(4)]
          + [("adjust%d" % k, lambda m, k=k: adjust(m, k)) for k in range(3)]
          + [("hurt%d" % k, lambda m, k=k: hurt(m, k)) for k in range(2)])
