"""The Geyser Toad: a massive warty toad half sunk in a hot pool, heavy-lidded red eyes, a torn brow and an old scar, a tuft of moss and a toadstool growing on its back,
a throat sac that balloons before it spits scalding water."""
import math
from engine import Picture, ellipse, stroke, poly, rect, tufts, h2

W, H = 72, 70
WL = H - 1                 # the waterline: in a sitting frame nothing is drawn below it

SKIN = (0xc6d066, 0x8a9e46, 0x57743c, 0x2f4c3a, 0xf4fcb4)
SKIN_FAR = (0x72884a, 0x506a3e, 0x364e38, 0x20322e)
SPOT = (0x78883a, 0x5c7234, 0x405a30, 0x283e2e)
BELLY = (0xfff2bc, 0xf2ce7e, 0xcc9656, 0x8a5a44, 0xfffff0)
HOTSAC = (0xffe8b0, 0xffb46a, 0xe06c48, 0x9a3c40, 0xfffff0)
LIP = (0xe6dc8a, 0xbcae60, 0x867c46, 0x585232)
MOSS = (0x9ae08a, 0x56ac6a, 0x2e7854, 0x1c4c40)
CAP = (0xff9670, 0xe4402e, 0xa82030, 0x6a1028)
STALK = (0xfff4dc, 0xe8d0b0, 0xb89880, 0x846858)
MOUTH = (0xc0404c, 0x8a1e34, 0x5c0c24, 0x3a0418)
TONGUE = (0xffa0a0, 0xee6a7c, 0xc04060, 0x8a2848)
INK = 0x1a2a22
LINE = 0x0e1a1a        # the legs' line: the same as the outline the game draws round the whole toad (draw_geyser_toads.c)
C = {"k": 0x141008, "o": 0xff8a1e, "r": 0xe62a12, "y": 0xffd040, "w": 0xffffff, "d": 0x2f4c3a, "D": 0x1f3428, "g": 0x8a9e46, "G": 0xc6d066,
     "s": 0xd8a890, "S": 0xa8705c, "l": 0xf4fcb4, "m": 0x57743c}


def wart(p, x, y, size=1):
    """A wart: a little dome with a lit upper right and a shadow under it."""
    x, y = int(round(x)), int(round(y))
    if size >= 2:
        p.stamp(x - 2, y - 2, [".gGl.",
                               "gGGlG",
                               "mgGGg",
                               ".mmm.",
                               "..D.."], C)
    else:
        p.stamp(x - 1, y - 1, ["gGl",
                               "mgG",
                               ".D."], C)


EYE_NEAR = {
    # a big golden-to-red eye with a level slit pupil; the heavy lid slants down to the nose in a scowl
    "heavy": ["...DDDDD...",
              ".DDgGGGlDD.",
              "DggGGGGGllD",
              "DDDDGGGGgGD",
              "DyywDDDGGgD",
              "DyoooooDDDD",
              "DookkkkkooD",
              ".DrrrrrroD.",
              "..DDDDDDD.."],
    "open": ["...DDDDD...",
             ".DDgGGGlDD.",
             "DDDDGGGGllD",
             "DyywDDDGGgD",
             "DyyyywwDDDD",
             "DyooooooooD",
             "DrkkkkkkkoD",
             ".DrrrrrroD.",
             "..DDDDDDD.."],
    "squint": ["...DDDDD...",
               ".DDgGGGlDD.",
               "DggGGGGGllD",
               "DDgGGGGGGgD",
               "DmDDDGGGGgD",
               "DyywwDDDGgD",
               "DokkkkkkDDD",
               ".DDooooooD.",
               "..DDDDDDD.."],
    "shut": ["...DDDDD...",
             ".DDgGGGlDD.",
             "DggGGGGGllD",
             "DmggggggggD",
             "DmgggggggmD",
             "DmmmmmmmmmD",
             "DDDDDDDDDDD",
             ".DmgggggmD.",
             "..DDDDDDD.."],
    "hurt": ["...DDDDD...",
             ".DDgGGGlDD.",
             "DgDggggDggD",
             "DggDggDggGD",
             "DgggDDggggD",
             "DgggDDggggD",
             "DggDggDgggD",
             ".DDggggDgD.",
             "..DDDDDDD.."],
}
EYE_FAR = {
    "heavy": [".DDDDD..",
              "DgGGGlD.",
              "DDGGGGgD",
              "DywDDGgD",
              "DooooDDD",
              "DkkkkooD",
              ".DDDDDD."],
    "open": [".DDDDD..",
             "DDGGGlD.",
             "DywDDggD",
             "DyywoDDD",
             "DkkkkkoD",
             "DrooooyD",
             ".DDDDDD."],
    "squint": [".DDDDD..",
               "DgGGGlD.",
               "DmggggmD",
               "DDDDggmD",
               "DywoDDDD",
               "DkkkkkoD",
               ".DDDDDD."],
    "shut": [".DDDDD..",
             "DgGGGlD.",
             "DmggggmD",
             "DmggggmD",
             "DDDDDDDD",
             ".mmmmmm.",
             "........"],
    "hurt": [".DDDDD..",
             "DDgggDD.",
             "DgDggDgD",
             "DggDDggD",
             "DggDDggD",
             "DgDggDgD",
             ".DggggD."],
}


def toad(mirror=False, lift=0, head=(0, 0), sac=0.0, eyes="heavy", mouth="shut", air=None, squash=0, lean=0, blink=False, hot=0):
    """lift: the whole body raised; head: the head's offset; sac 0..1: the throat's swelling; mouth: shut | open | gape; air: None (sitting in water) or a hop pose 0..2."""
    p = Picture(W, H, mirror)
    water = None if air is not None else rect(0, 0, W, WL + 1)

    def part(pix, ramp, **kw):
        if water is not None:
            kw.setdefault("clip", {(x - p.dx, y - p.dy) for x, y in water})
        p.part(pix, ramp, **kw)

    p.dx, p.dy = lean, -lift + squash
    base = WL - 1
    hx, hy = head

    # ---- the far legs ----
    if air is None:
        part(stroke([(44 + hx, base - 13), (50, base - 7), (52, base - 1)], [8, 6, 5]), SKIN_FAR, radius=3.5)
    else:
        fx, fy = [(56, base - 12), (57, base - 6), (55, base - 2)][air]
        part(stroke([(43, base - 18), (50, base - 16), (fx, fy)], [8, 5.6, 4.0]), SKIN_FAR, radius=3.0)
        for tx, ty in ((3, 1), (3, -1), (1, 3)):
            part(stroke([(fx, fy), (fx + tx, fy + ty)], [2.4, 2.2]), SKIN_FAR, radius=1.2)

    # ---- the body: a great mound ----
    body = ellipse(27, base - 12, 20.5, 14.0) | ellipse(21, base - 16, 13.5, 12.5)
    if air is None:
        body |= ellipse(30, base - 5, 23, 9)
    part(tufts(body, 7, 3, directions=((0, -1), (-1, -1), (-1, 0))), SKIN, radius=11.0, bias=-0.03)

    # the hind leg, folded (sitting) or kicked out (hopping)
    hind = p.limb_start()
    if air is None:
        part(ellipse(15, base - 8, 11.5, 9.5, -0.3), SKIN, radius=7.0, line=True, joint=(17, base - 17, 4.5))
        shin = p.limb_start()
        part(stroke([(7, base - 8), (14, base - 1), (25, base)], [7, 5.5, 4.5]), SKIN, radius=3.0, line=True)
        p.limb_line(shin, (6, base - 10, 4.5), LINE)                  # the fold between shin and thigh, open at the heel
        p.limb_line(hind, (8, base - 15, 4.5), LINE)                  # round the thigh, open at the hip
    else:
        knee = [(5, base - 4), (4, base - 8), (8, base - 6)][air]
        foot = [(8, base + 4), (4, base), (13, base - 1)][air]
        part(stroke([(17, base - 12), knee, foot], [11, 7.0, 4.4]), SKIN, radius=4.0, line=True, joint=(17, base - 14, 4.0))
        for tx, ty in ((-3, 3), (0, 4), (3, 2)):
            part(stroke([foot, (foot[0] + tx, foot[1] + ty)], [3.4, 2.8]), SKIN, radius=1.4, line=True)
        p.limb_line(hind, (21, base - 15, 5.0), LINE)                 # open where the thigh leaves the hip

    if air is not None:
        part(ellipse(30, base - 4, 14, 6), BELLY, radius=6.0, seam=False, clip=body, bias=-0.22)
    # dark mottling on the back
    for cx, cy, rx, ry in ((19, base - 23, 4.5, 2.6), (11, base - 17, 3.0, 2.4), (28, base - 19, 3.2, 2.0), (33, base - 9, 2.4, 1.8)):
        part(ellipse(cx, cy, rx, ry), SPOT, radius=3.0, seam=False, clip=body)

    # ---- the head ----
    p.dx, p.dy = lean + hx, -lift + squash + hy
    skull = ellipse(43, base - 22, 15.0, 10.5) | ellipse(50, base - 20, 12.0, 8.0) | ellipse(36, base - 24, 9.0, 9.0)
    part(skull, SKIN, radius=8.0, line=True, bias=0.04)

    # the eye domes, standing up from the skull
    part(ellipse(35.5, base - 33.0, 6.2, 6.0), SKIN, radius=4.0, line=True)
    far_eye = EYE_FAR["shut" if blink else eyes]
    p.stamp(32, base - 36, far_eye, C)
    part(ellipse(49.5, base - 32.0, 7.8, 7.4), SKIN, radius=5.0, line=True, gloss=True)
    near_eye = EYE_NEAR["shut" if blink else eyes]
    p.stamp(45, base - 36, near_eye, C)
    # the brows: a heavy ridge over each, the near one torn by a notch and crossed by an old scar
    p.stamp(44, base - 40, ["...DDDDD....",
                            ".DDgGGlGDD..",
                            "DDgg..gGGgD.",
                            "D.........DD"], C)
    p.stamp(31, base - 40, [".DDDDD..",
                            "DgGGlgD.",
                            "D....DDD"], C)
    p.stamp(55, base - 34, ["..s",
                            ".sS",
                            "sS.",
                            "S.."], C)
    # nostrils
    p.dots([(59, base - 25), (60, base - 25), (59, base - 24)], INK)
    p.dots([(60, base - 26), (61, base - 25)], SKIN[0])
    # warts on the head
    for x, y, s in ((38, base - 27, 1), (42, base - 21, 1), (33, base - 22, 2), (56, base - 22, 1)):
        wart(p, x, y, s)

    # ---- the mouth and the throat ----
    sac_rx, sac_ry = 11.5 + 6.0 * sac, 7.0 + 8.0 * sac
    sac_cx, sac_cy = 46.5 + 1.0 * sac, base - 9.0 + 0.5 * sac
    ramp = BELLY if hot == 0 else HOTSAC
    throat = ellipse(sac_cx, sac_cy, sac_rx, sac_ry)
    if mouth == "shut":
        part(throat, ramp, radius=7.0 + 4.0 * sac, gloss=True, line=True)
        if sac > 0.45:                                              # stretched skin: veins and a second shine
            for x, y in ((-6, 3), (-5, 4), (-4, 4), (3, 6), (4, 5), (5, 5), (-1, -1), (0, 0), (1, 1)):
                part({(int(sac_cx + x * (1 + sac * 0.3)), int(sac_cy + y * (1 + sac * 0.2)))}, ramp, flat=2, seam=False)
            p.stamp(int(sac_cx + sac_rx * 0.35), int(sac_cy - sac_ry * 0.45), [".ww", "ww.", "w.."], C)
        lip = stroke([(32, base - 18), (40, base - 15), (49, base - 16.5), (57, base - 18), (62, base - 21)], [3.0, 3.4, 3.4, 3.2, 2.0])
        part(lip, LIP, radius=1.8)
        for i, x in enumerate(range(33, 63)):                                     # the long, sour line of the mouth
            y = [base - 20, base - 19, base - 19, base - 19, base - 18, base - 18, base - 18, base - 18, base - 18, base - 18, base - 18, base - 19, base - 19, base - 19,
                 base - 19, base - 19, base - 20, base - 20, base - 20, base - 20, base - 20, base - 21, base - 21, base - 21, base - 21, base - 22, base - 22, base - 23,
                 base - 23, base - 22][i]
            p.dots([(x, y)], INK)
        p.dots([(32, base - 19), (31, base - 18), (31, base - 17)], INK)          # the corner turned down
    else:
        part(throat, ramp, radius=7.0 + 4.0 * sac, gloss=True, line=True)
        deep = 1.0 if mouth == "gape" else 0.65
        jaw = poly([(32, base - 18), (44, base - 24 * deep), (62, base - 27), (63, base - 22), (54, base - 12 - 2 * (1 - deep)), (40, base - 11)])
        part(jaw, MOUTH, radius=5.0, line=True)
        part(ellipse(47, base - 15, 9.5, 3.2, -0.25), TONGUE, radius=2.6, clip=jaw)
        part(stroke([(32, base - 17), (41, base - 9.5), (54, base - 11.5), (63, base - 21)], [3.0, 3.6, 3.4, 2.4]), LIP, radius=1.8, line=True)
        part(stroke([(32, base - 19), (43, base - 23 * deep - 1), (55, base - 26), (63, base - 26.5)], [2.4, 2.8, 2.8, 2.2]), SKIN, radius=1.6)
        for x in (50, 55, 59):
            p.dots([(x, base - 24), (x, base - 23)], 0xfff4dc)                    # two or three blunt pegs of teeth

    p.dx, p.dy = lean, -lift + squash
    # ---- the near front leg, planted, with fat toes ----
    fore = p.limb_start()
    if air is None:
        p.dy = -lift                        # a crouch sinks the body, never the planted foot
        part(stroke([(30, base - 14), (29, base - 6), (33, base - 2)], [10, 7.5, 6.0]), SKIN, radius=4.0, line=True, joint=(30, base - 16, 4.0))
        for tx, ex in ((36, 39), (35, 37), (31, 31)):
            part(stroke([(33, base - 3), (tx + 1, base - 1), (ex, base)], [3.6, 2.6, 2.4]), SKIN, radius=1.6, line=True)
            p.dots([(ex, base - 1)], SKIN[0])
        p.limb_line(fore, (30, base - 17, 5.0), LINE)
    else:
        hand = [(40, base + 2), (41, base - 4), (37, base + 3)][air]
        part(stroke([(30, base - 14), (31, base - 6), hand], [11, 8.5, 6.2]), SKIN, radius=3.8, line=True, joint=(30, base - 16, 4.0))
        for tx, ty in ((4, 1), (3, 3), (0, 4)):
            part(stroke([hand, (hand[0] + tx, hand[1] + ty)], [3.8, 3.0]), SKIN, radius=1.6, line=True)
        p.limb_line(fore, (30, base - 17, 5.0), LINE)
    p.dy = -lift + squash
    # warts on the back and the leg, big and small
    for x, y, s in ((11, base - 22, 2), (15, base - 19, 1), (23, base - 26, 2), (27, base - 23, 1), (8, base - 12, 1), (17, base - 11, 2), (21, base - 8, 1), (29, base - 29, 1)):
        wart(p, x, y, s)
    # the wet shine running along the top of the back
    p.dots([(20, base - 28), (21, base - 28), (22, base - 28), (24, base - 28), (15, base - 26), (16, base - 26), (17, base - 27)], SKIN[4])
    # the moss tuft and its toadstool, growing on the back (only on one shoulder)
    part(tufts(ellipse(15.5, base - 27.5, 5.0, 2.6, -0.35), 2, 9, directions=((0, -1), (-1, -1), (1, -1))), MOSS, radius=2.4, fur=13, line=True)
    part(stroke([(13.5, base - 28), (12.5, base - 32)], [2.4, 2.0]), STALK, radius=1.4, line=True)
    part(poly([(7.5, base - 31.5), (10, base - 35.5), (14.5, base - 36.5), (17.5, base - 33.5), (16.5, base - 31.5)]), CAP, radius=3.0, line=True, gloss=True)
    p.dots([(11, base - 34), (14, base - 35), (15, base - 33)], 0xfff4dc)
    return p


def idle(m, k):
    return toad(m, sac=[0.0, 0.08, 0.16, 0.08][k], lift=[0, 0, 1, 0][k], blink=(k == 3))


def inflate(m, k):
    return toad(m, sac=[0.3, 0.55, 0.82, 1.0][k], lift=[0, 1, 2, 3][k], head=(0, [0, -1, -2, -3][k]), eyes=["heavy", "squint", "squint", "open"][k], hot=1 if k == 3 else 0)


def spit(m, k):
    return toad(m, sac=[0.7, 0.45, 0.2, 0.05][k], lift=[3, 2, 1, 0][k], head=((1, -4), (2, -5), (1, -2), (0, 0))[k], mouth=["open", "gape", "gape", "open"][k],
                eyes=["open", "squint", "squint", "heavy"][k], lean=[0, -2, -1, 0][k], hot=1 if k == 0 else 0)


def hop(m, k):
    if k == 0:                                  # the crouch
        return toad(m, squash=4, sac=0.15, head=(0, 1), eyes="open")
    if k == 1:
        return toad(m, air=0, lift=14, head=(1, -2), sac=0.05, eyes="open", lean=1)
    if k == 2:
        return toad(m, air=1, lift=13, sac=0.1, eyes="open")
    if k == 3:
        return toad(m, air=2, lift=9, head=(0, 2), sac=0.05, eyes="squint")
    return toad(m, squash=5, sac=0.3, head=(0, 1), eyes="shut")


def hurt(m, k):
    if k == 0:
        return toad(m, lean=-3, lift=1, head=(-2, -3), mouth="gape", sac=0.0, eyes="hurt")
    return toad(m, lean=-2, squash=2, head=(-1, 1), mouth="open", sac=0.1, eyes="hurt")


FRAMES = ([("idle%d" % k, lambda m, k=k: idle(m, k)) for k in range(4)]
          + [("inflate%d" % k, lambda m, k=k: inflate(m, k)) for k in range(4)]
          + [("spit%d" % k, lambda m, k=k: spit(m, k)) for k in range(4)]
          + [("hop%d" % k, lambda m, k=k: hop(m, k)) for k in range(5)]
          + [("hurt%d" % k, lambda m, k=k: hurt(m, k)) for k in range(2)])
