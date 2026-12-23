"""The Hot Springs' furniture and ground detail, each anchored at the middle of its foot (the coin and charm too, so they can be set on a ledge or in the air)."""
import math
from engine import Picture, ellipse, stroke, poly, rect, tufts, h2

WOOD = (0xf4c084, 0xcc8a50, 0x9a5c3a, 0x643430)
WOOD_D = (0xc88a58, 0x9a5c3a, 0x6e3c30, 0x44222a)
RED = (0xff8c62, 0xd83c30, 0x9c2030, 0x601228)
STONE = (0xc4b6cc, 0x8c7ea0, 0x625678, 0x403656)
STONE_D = (0x8c7ea0, 0x625678, 0x403656, 0x261e3c)
IRON = (0x93a0bc, 0x59627e, 0x39405a, 0x22263a)
GOLD = (0xfff0a0, 0xf0c048, 0xb07c24, 0x6c4612)
BRASS = GOLD
BAM = (0xf8eaa4, 0xd2b058, 0x9a7834, 0x5e4620)
BAMG = (0xd0e890, 0x8cb85c, 0x55864c, 0x2e5444)
CLOTH = (0xffffff, 0xeef0f8, 0xc0c8e0, 0x848cb4)
BLUECLOTH = (0x9ad0f8, 0x4c94d8, 0x2c64a8, 0x1a3c70)
SNOW = (0xffffff, 0xf2f0fc, 0xc4c8ea, 0x8e9aca)
PINE = (0x6a9a86, 0x3c6c6c, 0x264a58, 0x162c44)
CREAM = (0xfff4d8, 0xf6d8a4, 0xd8a46c, 0x9a6440)
PLUM = (0xd07ac8, 0x93479c, 0x66306e, 0x3e1c48)
ROOF = (0x8296bc, 0x566890, 0x3a4668, 0x252c48)
PAPER = (0xfff0c0, 0xffd47c, 0xf0a050, 0xb86838)
INK = 0x0e1622


def bucket():
    p = Picture(18, 17)
    p.part(poly([(3, 6), (15, 6), (13.5, 17), (4.5, 17)]), WOOD, radius=5.0)
    for x in (6, 9, 12):
        p.dots([(x, y) for y in range(7, 16)], WOOD[3])
    p.dots([(x, 8) for x in range(3, 15)], IRON[2])
    p.dots([(x, 9) for x in range(9, 15)], IRON[0])
    p.dots([(x, 13) for x in range(4, 14)], IRON[2])
    p.dots([(x, 14) for x in range(9, 14)], IRON[1])
    p.part(ellipse(9, 6, 6.2, 2.2), WOOD_D, radius=1.5, line=True)
    p.part(ellipse(9, 6, 4.8, 1.4), (0xd8fce4, 0x78ceb4, 0x4aa49c, 0x2e6c78), radius=1.0)
    p.dots([(7, 5), (8, 5)], 0xffffff)
    p.part(stroke([(3, 6), (5, 2), (9, 0.8), (13, 2), (15, 6)], [1.4] * 5), IRON, radius=0.8)
    return p


def ladle():
    p = Picture(20, 14)
    p.part(stroke([(8, 9), (18, 1.5)], [2.2, 2.0]), BAM, radius=1.2)
    p.dots([(12, 6), (13, 5)], BAM[3])
    p.part(poly([(2, 7), (10, 7), (9, 14), (3, 14)]), WOOD, radius=3.0, line=True)
    p.part(ellipse(6, 7.5, 4.0, 1.6), WOOD_D, radius=1.2)
    p.dots([(x, 11) for x in range(3, 9)], RED[1])
    return p


def towels():
    p = Picture(22, 14)
    p.part(poly([(1, 14), (2, 9), (19, 9), (20, 14)]), CLOTH, radius=2.5)
    p.part(poly([(2, 10), (3, 5), (18, 5), (19, 10)]), BLUECLOTH, radius=2.5, line=True)
    p.part(poly([(4, 6), (5, 2), (16, 1), (17, 6)]), CLOTH, radius=2.5, line=True)
    p.dots([(x, 3) for x in range(6, 16)], RED[1])
    p.dots([(x, 12) for x in range(3, 19, 1)], CLOTH[2])
    p.dots([(13, 7), (13, 8), (14, 7), (14, 8)], 0xfff4d8)
    return p


def cairn():
    p = Picture(20, 24)
    p.part(ellipse(10, 20.5, 8.5, 3.8), STONE_D, radius=3.0)
    p.part(ellipse(9.5, 15.5, 6.5, 3.2), STONE, radius=2.6, line=True)
    p.part(ellipse(11, 11, 5.0, 2.8), STONE_D, radius=2.4, line=True)
    p.part(ellipse(10, 7, 3.6, 2.4), STONE, radius=2.0, line=True)
    p.part(ellipse(10.5, 3.6, 2.2, 1.8), STONE, radius=1.6, line=True)
    p.dots([(8, 13), (9, 13), (10, 13), (11, 13), (12, 13)], SNOW[1])
    p.dots([(10, 2), (11, 2)], SNOW[0])
    p.dots([(4, 20), (5, 19), (6, 19)], 0x6eb466)
    return p


def sign():
    p = Picture(24, 26)
    p.part(rect(10, 12, 14, 26), WOOD_D, radius=2.0)
    p.part(poly([(2, 5), (22, 3), (22, 15), (2, 16)]), WOOD, radius=3.0, line=True)
    p.dots([(x, 9) for x in range(3, 21)], WOOD[2])
    for y, a, b in ((0, 6, 12), (1, 5, 13), (2, 8, 10)):              # three curls of steam painted on it: hot water ahead
        pass
    for x0 in (6, 11, 16):
        p.dots([(x0 + 1, 5), (x0, 6), (x0, 7), (x0 + 1, 8), (x0 + 1, 9), (x0, 10)], RED[1])
    p.dots([(x, 12) for x in range(5, 20)], RED[2])
    p.dots([(x, 13) for x in range(7, 18)], RED[1])
    p.part(poly([(1, 5), (6, 2), (14, 1.5), (23, 3), (22, 4), (2, 6)]), SNOW, radius=1.5, line=True)
    p.dots([(3, 14), (20, 5), (3, 7), (20, 13)], IRON[0])
    return p


def flag():
    p = Picture(32, 44)
    p.dx, p.dy = 2, 2
    p.part(stroke([(5.5, 40), (5.5, 3)], [2.6, 2.4]), IRON, radius=1.4)
    p.part(ellipse(5.5, 2.5, 2.0, 2.0), GOLD, radius=1.6)
    cloth = poly([(6, 4), (26, 6), (22, 11), (27, 16), (16, 15), (6, 18)])
    p.part(cloth, PLUM, radius=4.0, line=True)
    p.dots([(x, 5 + (x - 6) // 9) for x in range(7, 25)], GOLD[1])
    p.stamp(10, 7, ["..y.y.y..",
                    "..yyyyy..",
                    "...rrr...",
                    "..ryrrr..",
                    "..rrrrr..",
                    "...rrr..."], {"y": GOLD[1], "r": 0xe8548c})          # the Baron's crowned sugar plum
    p.part(poly([(1, 40), (3, 36), (9, 36), (11, 40)]), STONE_D, radius=2.0, line=True)
    return p


def lantern():
    """A lantern post: a lacquered post with a little roof over a lit paper lantern hung from its arm: a safe resting place."""
    p = Picture(20, 42)
    p.part(rect(3, 6, 7, 42), RED, radius=2.0)
    p.part(rect(1, 38, 9, 42), STONE_D, radius=1.5, line=True)
    p.part(rect(3, 6, 17, 9), RED, radius=1.5, line=True)
    p.part(stroke([(7, 14), (12, 9)], [1.6, 1.6]), RED, radius=1.0)
    p.part(poly([(0, 7), (3, 4), (10, 2), (17, 4), (20, 7)]), ROOF, radius=2.0, line=True)
    p.dots([(x, 3) for x in range(6, 15)], SNOW[0])
    p.dots([(x, 4) for x in range(3, 18, 1)], SNOW[2])
    p.dots([(14, 9), (14, 10), (14, 11)], INK)
    p.dots([(x, 12) for x in range(12, 17)], WOOD_D[2])
    p.part(ellipse(14, 17.5, 4.6, 5.4), PAPER, radius=4.5, bias=-0.2)
    for y in (15, 18, 20):
        p.dots([(x, y) for x in range(10, 19)], 0xd87840)
    p.stamp(12, 15, ["..w..", ".www.", ".www.", "..w.."], {"w": 0xfffbe0})
    p.dots([(x, 23) for x in range(12, 17)], WOOD_D[2])
    p.dots([(14, 24), (14, 25)], RED[1])
    p.dots([(13, 26), (14, 26), (15, 26), (13, 27), (15, 27)], GOLD[1])
    return p


def spout():
    """A bamboo spout on two crossed stakes: the water it pours is painted moving."""
    p = Picture(34, 34)
    p.dx, p.dy = 2, 2
    p.part(stroke([(5, 30), (12, 8)], [3.0, 2.6]), BAMG, radius=1.6)
    p.part(stroke([(15, 30), (8, 8)], [3.0, 2.6]), BAMG, radius=1.6, line=True)
    p.part(stroke([(1, 7), (27, 14)], [5.0, 5.0]), BAM, radius=2.6, line=True)
    for x, y in ((7, 8), (17, 11)):
        p.dots([(x, y + k) for k in range(-1, 4)], BAM[3])
        p.dots([(x + 1, y + k) for k in range(-1, 3)], BAM[0])
    p.part(ellipse(27, 14.3, 1.8, 2.6), (0x5e4620, 0x3c2c14, 0x2a1e10, 0x1a1208), radius=1.6, line=True)
    p.dots([(9, 9), (10, 8), (10, 10), (11, 9), (11, 11)], 0xe8d4a0)
    p.dots([(x, 4 + x // 4) for x in range(3, 14)], SNOW[0])
    return p


def pipe():
    """The bamboo pipe he can ride: one great cane standing upright, round in the light, with collared nodes and a red-and-gold striped rim."""
    p = Picture(34, 40)
    tones = [(1, BAMG[3]), (3, BAMG[2]), (4, BAMG[2]), (5, BAMG[1]), (4, BAMG[1]), (3, BAMG[0]), (2, 0xf0ffc0), (2, BAMG[0]), (2, BAMG[1])]
    x = 4
    for wide, colour in tones:
        for i in range(wide):
            p.dots([(x + i, y) for y in range(8, 40)], colour)
        x += wide
    for y in (19, 31):                                                  # the collars
        for i in range(2, 32):
            lit = BAM[0] if i > 20 else (BAM[1] if i > 10 else BAM[2])
            p.dots([(i, y - 1)], lit)
            p.dots([(i, y)], BAM[2] if i > 10 else BAM[3])
            p.dots([(i, y + 1)], INK)
            p.dots([(i, y - 2)], INK)
    p.dots([(22, y) for y in range(10, 16)] + [(22, y) for y in range(23, 28)] + [(10, y) for y in range(34, 39)], BAMG[0])
    p.part(rect(1, 3, 33, 11), RED, radius=3.0, line=True)
    for x in range(1, 33):
        if ((x + 2) // 5) % 2 == 0:
            for y in range(4, 10):
                p.dots([(x, y)], GOLD[0] if y == 4 else (GOLD[1] if y < 8 else GOLD[2]))
    p.part(ellipse(17, 3.6, 15.5, 2.8), GOLD, radius=1.6, line=True)
    p.part(ellipse(17, 3.6, 12.5, 1.7), (0x1a1030, 0x120a24, 0x0c0618, 0x0c0618), radius=1.0, flat=0)
    return p


def lever(on):
    p = Picture(18, 22)
    p.part(rect(2, 13, 16, 22), WOOD, radius=3.0)
    p.part(rect(1, 11, 17, 14), IRON, radius=1.5, line=True)
    p.dots([(x, 17) for x in range(3, 15)], WOOD[2])
    p.dots([(4, 16), (13, 16), (4, 20), (13, 20)], GOLD[1])
    tip = (14, 3) if on else (4, 3)
    p.part(stroke([(9, 12), tip], [2.4, 2.2]), IRON, radius=1.2, line=True)
    p.part(ellipse(tip[0], tip[1], 2.8, 2.8), (0x9affb0, 0x3cc874, 0x1e8a58, 0x0e503c) if on else RED, radius=2.4, line=True)
    p.dots([(tip[0] + 1, tip[1] - 1)], 0xffffff)
    return p


def pine():
    p = Picture(36, 56)
    p.part(rect(16, 44, 21, 56), WOOD_D, radius=2.0)
    tiers = [(44, 17, 14), (35, 15, 13), (27, 13, 12), (19, 11, 11), (12, 8, 10)]
    for bottom, half, tall in tiers:
        body = poly([(18.5 - half, bottom + 1), (18.5 - half * 0.45, bottom - tall * 0.55), (18.5, bottom - tall), (18.5 + half * 0.45, bottom - tall * 0.55), (18.5 + half, bottom + 1), (18.5, bottom - 2)])
        body = tufts(body, 3, bottom, directions=((0, 1), (-1, 1), (1, 1)), length=2)
        p.part(body, PINE, radius=4.0, fur=bottom, line=True)
        cap = poly([(18.5 - half * 0.8, bottom - tall * 0.2), (18.5 - half * 0.3, bottom - tall * 0.65), (18.5, bottom - tall - 0.5), (18.5 + half * 0.35, bottom - tall * 0.65),
                    (18.5 + half * 0.82, bottom - tall * 0.2), (18.5 + half * 0.4, bottom - tall * 0.35), (18.5, bottom - tall * 0.45), (18.5 - half * 0.45, bottom - tall * 0.28)])
        p.part(cap, SNOW, radius=2.5, seam=False)
    return p


def bamboo():
    p = Picture(42, 62)
    p.dx, p.dy = 4, 2
    for x, top, lean in ((8, 8, -2), (16, 2, 1), (22, 14, 4)):
        p.part(stroke([(x, 58), (x + lean, top)], [3.6, 2.8]), BAMG, radius=2.0, line=True)
        for y in range(top + 6, 56, 10):
            f = (58 - y) / (58 - top)
            cx = int(round(x + lean * f))
            p.dots([(cx - 1, y), (cx, y), (cx + 1, y)], BAMG[3])
            p.dots([(cx, y - 1), (cx + 1, y - 1)], BAMG[0])
    for bx, by, dx in ((6, 10, -1), (11, 22, -1), (17, 4, 1), (18, 17, 1), (26, 16, 1), (21, 30, -1), (25, 34, 1), (9, 36, -1)):
        p.part(poly([(bx, by), (bx + dx * 5, by - 1), (bx + dx * 9, by + 4), (bx + dx * 4, by + 2)]), BAMG, radius=1.4, line=True)
    p.part(ellipse(15, 57, 13, 3.4) & rect(0, 0, 34, 58), STONE, radius=2.5, line=True)    # the mossy stone they spring from
    p.part(ellipse(10, 55.5, 6, 1.6), SNOW, radius=1.2)
    for x in (4, 13, 20, 25):
        p.dots([(x, 54), (x + 1, 55), (x - 1, 55)], 0x6eb466)
    return p


def bathhouse():
    """The front of the old bathhouse: a stone footing, red pillars, lit paper doors, a blue curtain with a steam sign and a great snowy roof with upswept eaves."""
    p = Picture(104, 80)
    p.part(rect(8, 72, 96, 80), STONE, radius=3.0)
    for x in range(14, 92, 13):
        p.dots([(x, y) for y in range(74, 79)], STONE[3])
    p.part(rect(12, 34, 92, 73), (0x8a4458, 0x6a2e44, 0x4c1e36, 0x341428), radius=2.0)
    for x0 in (17, 67):
        p.part(rect(x0, 42, x0 + 20, 68), PAPER, radius=8.0, line=True, bias=-0.1)
        for x in (x0 + 5, x0 + 10, x0 + 15):
            p.dots([(x, y) for y in range(42, 68)], 0x8a4030)
        for y in (50, 59):
            p.dots([(x, y) for x in range(x0, x0 + 20)], 0x8a4030)
    p.part(rect(41, 42, 63, 72), (0x241030, 0x1c0c28, 0x140820, 0x100618), radius=1.0, line=True)
    for i, x0 in enumerate((41, 49, 56)):                              # the three flaps of the curtain
        p.part(poly([(x0, 42), (x0 + 7, 42), (x0 + 7, 58 + (i % 2)), (x0 + 4, 56), (x0, 59)]), BLUECLOTH, radius=2.5, line=True)
    p.stamp(46, 45, ["..w...w...w..",
                     "...w...w...w.",
                     "..w...w...w..",
                     ".w...w...w...",
                     "..w...w...w..",
                     ".............",
                     "wwwwwwwwwwwww",
                     ".wwwwwwwwwww."], {"w": 0xf4f8ff})
    for x in (12, 38, 63, 89):
        p.part(rect(x, 34, x + 4, 73), RED, radius=2.0, line=True)
    p.part(rect(9, 66, 40, 68), RED, radius=1.0, line=True)
    p.part(rect(65, 66, 95, 68), RED, radius=1.0, line=True)
    for x in range(12, 40, 5):
        p.dots([(x, y) for y in range(68, 72)], RED[2])
        p.dots([(x + 55, y) for y in range(68, 72)], RED[2])
    p.part(rect(8, 33, 96, 37), WOOD_D, radius=1.5, line=True)
    roof = poly([(0, 24), (5, 30), (14, 33), (90, 33), (99, 30), (104, 24), (97, 27), (88, 26), (74, 14), (30, 14), (16, 26), (7, 27)])
    p.part(roof, ROOF, radius=6.0, line=True)
    for x in range(18, 88, 6):
        p.dots([(x, y) for y in range(17, 32) if (x, y) in roof], ROOF[3])
        p.dots([(x + 1, y) for y in range(19, 31) if (x + 1, y) in roof], ROOF[0])
    p.dots([(x, 32) for x in range(12, 93, 3)], GOLD[1])
    cap = poly([(1, 24.5), (7, 26), (16, 24), (29, 13), (75, 13), (88, 24), (97, 25.5), (103, 24), (96, 28.5), (86, 28), (72, 18), (66, 20), (58, 17), (48, 20), (40, 17), (33, 19), (18, 28), (8, 29)])
    p.part(cap, SNOW, radius=3.0)
    p.part(poly([(34, 14), (40, 6), (64, 6), (70, 14)]), ROOF, radius=3.0, line=True)
    p.part(poly([(32, 9), (38, 3), (52, 2), (66, 3), (72, 9), (64, 7), (52, 6), (40, 7)]), SNOW, radius=2.5, line=True)
    p.part(ellipse(52, 2.5, 2.4, 2.4), GOLD, radius=2.0, line=True)
    for x in (22, 82):                                                  # paper lanterns hung under the eaves
        p.dots([(x, 37), (x, 38), (x, 39)], INK)
        p.part(ellipse(x, 45, 4.2, 5.2), (0xffc070, 0xf47838, 0xd04830, 0x8a2428), radius=4.0, line=True, bias=-0.15)
        p.dots([(x + dx, 40) for dx in range(-2, 3)], GOLD[2])
        p.dots([(x + dx, 50) for dx in range(-2, 3)], GOLD[2])
        p.stamp(x - 1, 43, [".w.", "www", ".w."], {"w": 0xffe8a0})
        p.dots([(x, 51), (x, 52), (x, 53)], GOLD[1])
    return p


def cave():
    """The mouth of the hidden cave spring: a rock arch with a glowing hollow; the veil of steam across it is painted moving."""
    p = Picture(68, 56)
    p.dx, p.dy = 2, 2
    outer = poly([(0, 52), (2, 28), (9, 14), (20, 5), (34, 1), (48, 6), (58, 17), (63, 34), (64, 52)])
    p.part(outer, STONE_D, radius=9.0)
    mouth = ellipse(32, 38, 20, 24) & rect(0, 0, 64, 52)
    p.part(mouth, (0x1c3a5c, 0x142a48, 0x0c1c36, 0x081228), radius=6.0, line=True)
    p.part(ellipse(32, 46, 16, 10) & mouth, (0x6fd0b8, 0x3c9c98, 0x24707c, 0x164c64), radius=9.0, seam=False, soft=True)
    p.part(ellipse(32, 50, 17, 3.5) & mouth, (0xe0fff0, 0x8ae8cc, 0x4ab8a8, 0x2a8088), radius=2.0, seam=False)
    for x, y in ((14, 24), (17, 19), (46, 20), (50, 28), (12, 38), (52, 42), (24, 14)):
        p.dots([(x, y), (x + 1, y)], 0x8affd4)
        p.dots([(x, y + 1)], 0x2f8088)
    for x, tall in ((19, 6), (26, 9), (38, 5), (45, 8)):                # icicles under the lip, tapering to a point
        top = int(38 - 24 * math.sqrt(max(0.0, 1 - ((x - 32) / 20.0) ** 2)))
        for k in range(tall):
            wide = 3 if k < tall // 3 else (2 if k < tall * 2 // 3 else 1)
            for i in range(wide):
                p.dots([(x - (wide // 2) + i, top + k)], 0xffffff if (i == wide - 1 and k % 3 != 2) else 0x9cc0ec)
        p.dots([(x, top + tall)], 0xd8ecff)
    for cx, cy, rx, ry, tone in ((9, 32, 5, 7, STONE), (10, 45, 6, 5, STONE_D), (55, 30, 5, 7, STONE), (54, 42, 6, 5, STONE_D), (16, 14, 6, 4, STONE), (48, 13, 6, 4, STONE_D)):
        p.part(ellipse(cx, cy, rx, ry), tone, radius=3.5, line=True)   # boulders that make the arch rough
    p.part(poly([(5, 20), (11, 11), (21, 4), (34, 0), (48, 5), (57, 15), (52, 14), (45, 9), (34, 6), (23, 9), (14, 16)]), SNOW, radius=2.5, line=True)
    p.part(ellipse(5, 49, 6, 4), STONE, radius=3.0, line=True)
    p.part(ellipse(58, 48, 7, 5), STONE, radius=3.0, line=True)
    return p


def bun():
    """The coin of this stage: a round steamed bun with a pinched top and a gold rim of glaze."""
    p = Picture(12, 12)
    p.part(ellipse(6, 7, 5.2, 4.6), CREAM, radius=4.5, bias=-0.18)
    p.dots([(x, 11) for x in range(3, 9)], GOLD[2])
    p.dots([(5, 3), (6, 3), (6, 2)], CREAM[2])
    p.dots([(4, 4), (3, 5), (7, 4), (8, 5), (6, 4), (6, 5)], CREAM[2])
    p.dots([(8, 4), (9, 5)], 0xffffff)
    return p


def charm():
    """A hidden charm: a small brocade good-luck pouch on a red cord."""
    p = Picture(12, 16)
    p.part(stroke([(3, 3), (6, 1), (9, 3), (6, 5)], [1.4] * 4), RED, radius=0.8)
    p.part(poly([(2, 6), (4, 4), (8, 4), (10, 6), (10, 15), (2, 15)]), PLUM, radius=3.0, line=True)
    p.dots([(x, 7) for x in range(3, 9)], GOLD[1])
    p.stamp(4, 9, [".yy.", "yyyy", ".yy.", "y..y"], {"y": GOLD[1]})
    return p


FRAMES = [("bucket", bucket), ("ladle", ladle), ("towels", towels), ("cairn", cairn), ("sign", sign), ("flag", flag), ("lantern", lantern), ("spout", spout), ("pipe", pipe),
          ("lever_off", lambda: lever(False)), ("lever_on", lambda: lever(True)), ("pine", pine), ("bamboo", bamboo), ("bathhouse", bathhouse), ("cave", cave), ("bun", bun), ("charm", charm)]
