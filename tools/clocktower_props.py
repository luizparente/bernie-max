"""clocktower_props.py - the clock tower's floor clutter, machines and set pieces that hold still: loose cogs, a spring, screws, a sprocket, an oil can, a wrench, a small hammer, a spare clock
hand leaning, the Baron's warning on a valve, a lever box, a winding key, a mail tube, the brass panel door, the great bell and its frame, and the cog coin.
Every floor thing has its lowest pixels on the bottom row."""
import math

from clocktower_kit import Art, GLINT, LIT, MID, SHADE, DEEP


def cog(a, cx, cy, r, teeth, mat="brass", sq=1.0, turn=0.0, holes=True):
    """A cog seen face on (sq 1) or lying / leaning (sq < 1)."""
    for k in range(teeth):
        ang = math.radians(k * 360.0 / teeth + turn)
        a.part(a.ellipse(cx + math.cos(ang) * r, cy - math.sin(ang) * r * sq, 1.5, 1.5 * max(sq, 0.7)), mat, contour=False)
    a.part(a.ellipse(cx, cy, r, r * sq), mat, contour=False)
    if holes and r >= 4:
        for k in range(4):
            ang = math.radians(k * 90 + 45 + turn)
            a.part(a.ellipse(cx + math.cos(ang) * r * 0.55, cy - math.sin(ang) * r * 0.55 * sq, r * 0.2, r * 0.2 * max(sq, 0.6)), mat, mode="flat", bias=2, contour=False)
    a.part(a.ellipse(cx, cy, max(1.2, r * 0.28), max(1.0, r * 0.28 * sq)), "steel")


def cogs():
    under, over = Art(24, 13), Art(24, 13)
    cog(under, 8.5, 9.0, 6.6, 9, "bronze", 0.5, 8)
    cog(over, 17.0, 6.8, 4.6, 8, "brass", 0.95, 22)
    return [under, over]


def spring():
    a = Art(12, 14)
    a.part(a.rect(1, 12, 11, 14), "bronze", mode="bevel")
    for i in range(4):
        y = 11 - i * 2.8
        a.part(a.stroke(2.0, y, 10.0, y - 1.6, 1.8), "steel", contour=False)
        if i < 3:
            a.line([(10, y - 2), (2, y - 2.8)], "steel", SHADE)
    a.px(9, 2, "steel", GLINT)
    return [a]


def screws():
    """Two screws and a hex nut: one stood on its point in a crack of the floor, one lying, their threads notched."""
    a = Art(22, 11)
    a.part(a.poly([(3, 3), (7, 3), (6.4, 9), (5, 11), (3.6, 9)]), "steel")
    for y in (4, 6, 8):
        a.line([(3, y + 1), (6, y)], "steel", DEEP, only_on=True)
    a.part(a.rect(1, 0, 9, 3), "brass", mode="bevel")
    a.px(4, 0, "ink", SHADE).px(5, 1, "ink", SHADE)
    a.part(a.poly([(9, 8), (17, 7), (21.5, 9.5), (17, 11), (9, 11)]), "steel")
    for x in (11, 13, 15, 17):
        a.line([(x, 7), (x - 1, 10)], "steel", DEEP, only_on=True)
    a.part(a.rect(7, 6, 10, 11), "brass", mode="bevel")
    a.part(a.ellipse(15.0, 3.8, 3.2, 2.6) - a.ellipse(15.0, 3.8, 1.2, 1.0), "bronze")
    a.part(a.rect(13, 5, 18, 7), "bronze", mode="bevel", contour=False)
    return [a]


def sprocket():
    a = Art(17, 17)
    cog(a, 8.5, 8.5, 6.4, 10, "bronze", 1.0, 5)
    a.line([(3, 5), (6, 3)], "bronze", GLINT, only_on=True)
    a.recolour({p for p in a.cells if p[0] < 7 and p[1] > 10}, "verdigris")
    return [a]


def oilcan():
    a = Art(22, 17)
    a.part(a.chain_of([(12, 9), (17, 5), (21.0, 2)], 2.6, 1.2), "brass")
    a.part(a.poly([(3, 17), (3, 9), (6, 6), (12, 6), (14, 9), (14, 17)]), "brass")
    a.part(a.rect(2, 15, 15, 17), "brass", mode="bevel", contour=False)
    a.part(a.rect(7, 4, 11, 6), "bronze", mode="bevel")
    a.part(a.chain_of([(3.5, 8), (1.0, 9), (1.0, 13), (3.5, 14)], 1.6), "bronze", contour=False)
    a.line([(4, 11), (13, 11)], "brass", SHADE, only_on=True)
    a.line([(4, 12), (13, 12)], "brass", GLINT, only_on=True)
    a.px(21, 4, "ink", MID).px(21, 5, "ink", SHADE)
    return [a]


def wrench():
    a = Art(20, 9)
    a.part(a.stroke(5, 6.5, 15, 4.0, 2.6), "steel")
    a.part(a.ellipse(4.0, 6.0, 3.6, 3.0) - a.poly([(0, 3), (4, 5), (4, 7), (0, 8)]), "steel")
    a.part(a.ellipse(16.0, 4.0, 3.6, 3.4) - a.ellipse(16.0, 4.0, 1.4, 1.3), "steel")
    a.line([(7, 5), (13, 4)], "steel", GLINT, only_on=True)
    return [a]


def hammer_prop():
    """A clockmaker's little ball-pein hammer standing on its head, the haft leaning."""
    a = Art(16, 19)
    a.part(a.stroke(6.0, 14.0, 13.0, 2.0, 2.4), "walnut")
    a.part(a.stroke(11.4, 4.8, 13.0, 2.0, 3.2), "leather", contour=False)
    a.part(a.rect(2, 13, 11, 19), "steel", mode="bevel")
    a.part(a.rect(1, 12, 4, 19), "steel", mode="bevel")
    a.part(a.ellipse(12.0, 16.0, 2.6, 2.8), "steel")
    a.part(a.rect(5, 12, 9, 15), "brass", mode="bevel", contour=False)
    a.px(2, 13, "white", GLINT).px(3, 13, "steel", GLINT)
    return [a]


def spare_hand():
    """An hour hand off its arbor, leaning on the wall: blued steel with a gold edge, a pierced heart and a spear point."""
    a = Art(22, 46)
    a.part(a.stroke(4, 43, 16, 12, 3.6, 2.6), "blued")
    a.part(a.ellipse(13.0, 20.0, 4.6, 5.4, 22) - a.ellipse(13.0, 20.0, 2.0, 2.6, 22), "blued")
    a.part(a.poly([(15, 14), (13, 8), (20.5, 0.5), (21, 10), (18, 14)]), "blued")
    a.part(a.ellipse(4.5, 41.5, 4.4, 4.4) - a.ellipse(4.5, 41.5, 1.6, 1.6), "blued")
    a.line([(5, 40), (15, 14)], "gold", LIT, only_on=True)
    a.line([(15, 13), (20, 2)], "gold", GLINT, only_on=True)
    a.px(19, 4, "white", GLINT)
    return [a]


def valve():
    """A steam valve off a standing pipe, with a red wheel, and the Baron's warning nailed over it: a plum crowned on a cream board."""
    pipe, board = Art(26, 36), Art(26, 36)
    pipe.part(pipe.rect(4, 14, 11, 36), "bronze")
    pipe.part(pipe.rect(2, 32, 13, 36), "brass", mode="bevel")
    pipe.part(pipe.rect(3, 22, 12, 25), "brass", mode="bevel")
    pipe.part(pipe.ellipse(7.5, 13.0, 4.6, 3.4), "bronze")
    pipe.part(pipe.stroke(9, 29, 19, 29, 3.0), "bronze")
    pipe.part(pipe.ellipse(19.0, 29.0, 5.6, 5.6) - pipe.ellipse(19.0, 29.0, 3.4, 3.4), "crimson")
    for k in range(4):
        ang = math.radians(k * 90 + 30)
        pipe.line([(19, 29), (19 + math.cos(ang) * 4, 29 - math.sin(ang) * 4)], "crimson", LIT)
    pipe.part(pipe.ellipse(19.0, 29.0, 1.6, 1.6), "brass")
    board.part(board.poly([(3, 2), (22, 0), (24, 18), (5, 20)]), "cream", mode="bevel")
    board.part(board.ellipse(13.5, 11.5, 5.0, 5.0), "plum")
    board.part(board.poly([(9, 7), (9, 3), (11.5, 5), (13.5, 2), (15.5, 5), (18, 3), (18, 7)]), "gold", contour=False)
    board.dots([(11, 10), (15, 10)], "white", GLINT)
    board.line([(10, 9), (12, 10)], "ink", DEEP)
    board.line([(17, 9), (15, 10)], "ink", DEEP)
    board.line([(11, 14), (13, 13), (16, 14)], "ink", DEEP)
    for p in ((5, 4), (21, 3), (7, 18), (22, 16)):
        board.px(p[0], p[1], "iron", MID).px(p[0] + 1, p[1], "iron", GLINT)
    return [pipe, board]


def lever(on):
    a, stick = Art(24, 24), Art(24, 24)
    a.part(a.rect(2, 13, 22, 24), "walnut", mode="bevel")
    a.part(a.rect(1, 12, 23, 15), "brass", mode="bevel")
    a.part(a.rect(1, 22, 23, 24), "brass", mode="bevel", contour=False)
    a.part(a.rect(6, 12, 18, 14), "ink", mode="flat", contour=False)
    for x in (4, 19):
        a.px(x, 18, "brass", GLINT).px(x, 19, "brass", DEEP)
    a.part(a.ellipse(12, 18.5, 2.6, 2.6), "teal" if on else "crimson")
    a.px(13, 17, "white", GLINT)
    end = (19.5, 3.5) if on else (4.5, 3.5)
    stick.part(stick.stroke(12, 14, end[0], end[1], 2.6, 2.2), "steel")
    stick.part(stick.ellipse(end[0], end[1], 3.2, 3.2), "teal" if on else "crimson")
    stick.px(end[0] + 1, end[1] - 2, "white", GLINT)
    stick.part(stick.ellipse(12, 13.6, 2.6, 2.0), "brass", contour=False)
    return [a, stick]


def windkey(turn):
    """The great winding key standing in its floor socket; `turn` 0..3: its two loops seen broad, three quarter, edge on, three quarter."""
    base, k = Art(24, 28), Art(24, 28)
    base.part(base.poly([(3, 28), (5, 22), (19, 22), (21, 28)]), "bronze")
    base.part(base.rect(4, 21, 20, 23), "brass", mode="bevel")
    for x in (7, 12, 16):
        base.px(x, 25, "brass", GLINT).px(x, 26, "bronze", DEEP)
    k.part(k.rect(10, 12, 14, 22), "brass")
    k.part(k.rect(9, 17, 15, 19), "gold", mode="bevel")
    w = (1.0, 0.68, 0.22, 0.68)[turn]
    for side in (-1, 1):
        cx = 12 + side * 6.2 * w
        rx = max(1.4, 5.4 * w)
        loop = k.ellipse(cx, 8.0, rx, 6.4)
        if w > 0.3:
            loop -= k.ellipse(cx, 8.0, rx * 0.45, 3.0)
        k.part(loop, "gold", bias=1 if (turn == 3 and side > 0) or (turn == 1 and side < 0) else 0)
    k.part(k.ellipse(12, 10.5, 2.8, 3.2), "brass")
    k.px(13, 9, "brass", GLINT)
    return [base, k]


def mailtube():
    """A pneumatic mail tube's mouth on a standing elbow: a red and cream striped collar round the dark."""
    pipe, mouth = Art(30, 34), Art(30, 34)
    pipe.part(pipe.rect(3, 30, 17, 34), "bronze", mode="bevel")
    pipe.part(pipe.chain_of([(10, 31), (10, 17), (12, 12), (18, 10)], 10.0), "brass")
    for y in (26, 19):
        pipe.part(pipe.rect(4, y, 16, y + 2), "bronze", mode="bevel", contour=False)
    pipe.line([(13, 29), (13, 18), (16, 13)], "brass", GLINT, only_on=True)
    rim = mouth.ellipse(21.0, 10.0, 7.0, 10.0)
    mouth.part(rim, "cream")
    for x, y in rim:
        if int((math.atan2(y + 0.5 - 10.0, (x + 0.5 - 21.0) * 1.4) + math.pi) / (math.pi / 5.0)) % 2 == 0:
            mouth.recolour({(x, y)}, "crimson")
    mouth.part(mouth.ellipse(21.5, 10.0, 4.4, 7.2), "brass", bias=1)
    mouth.part(mouth.ellipse(22.0, 10.0, 3.2, 5.8), "ink", mode="flat", bias=2, contour=False)
    mouth.line([(20, 7), (20, 12)], "umber", SHADE)
    return [pipe, mouth]


def panel():
    """The loose brass panel that hides the escapement room: a riveted plate with an engraved clock rose, set a little ajar over a dark gap."""
    back, plate = Art(36, 46), Art(36, 46)
    back.part(back.rect(2, 3, 36, 46), "ink", mode="flat", bias=1)
    back.part(back.rect(0, 0, 36, 4), "bronze", mode="bevel")
    plate.part(plate.poly([(1, 4), (31, 5), (31, 46), (1, 46)]), "bronze", mode="bevel")
    for y in range(8, 44, 7):
        for x in (4, 28):
            plate.px(x, y, "brass", GLINT).px(x, y + 1, "brass", DEEP)
    for r, t in ((11.0, SHADE), (10.0, LIT), (6.0, SHADE), (5.0, LIT)):
        for k in range(72):
            ang = math.radians(k * 5)
            plate.px(16 + math.cos(ang) * r - 0.5, 24 + math.sin(ang) * r - 0.5, "brass", t)
    for k in range(12):
        ang = math.radians(k * 30)
        plate.line([(15.5 + math.cos(ang) * 7, 23.5 + math.sin(ang) * 7), (15.5 + math.cos(ang) * 9, 23.5 + math.sin(ang) * 9)], "brass", DEEP)
    plate.part(plate.ellipse(16, 24, 2.4, 2.4), "gold")
    plate.line([(16, 24), (16, 20)], "blued", MID)
    plate.line([(16, 24), (19, 25)], "blued", MID)
    patina = [(2, 45), (3, 45), (4, 45), (5, 45), (6, 45), (2, 44), (3, 44), (4, 44), (2, 43), (3, 43), (2, 42), (2, 41), (8, 45), (9, 45), (9, 44), (27, 6), (28, 6), (29, 6), (29, 7), (29, 8)]
    plate.recolour({p for p in patina if p in plate.cells}, "verdigris")
    return [back, plate]


class Swing:
    def __init__(self, deg, px, py):
        self.c, self.s, self.px, self.py = math.cos(math.radians(deg)), math.sin(math.radians(deg)), px, py

    def __call__(self, x, y):
        return (self.px + x * self.c - y * self.s, self.py + x * self.s + y * self.c)

    def pts(self, lst):
        return [self(x, y) for x, y in lst]


BW, BH = 80, 80


def great_bell(deg=0.0):
    """The great bell of midnight in its timber and brass frame: two braced posts on the floor, a cross beam, and the bell swinging from its yoke (`deg`)."""
    frame, bell = Art(BW, BH), Art(BW, BH)
    for x0, x1 in ((6, 11), (74, 69)):
        frame.part(frame.stroke(x0, BH - 3, x1, 8, 5.6), "walnut")
        frame.part(frame.stroke(x0 + (12 if x0 < 40 else -12), BH - 3, (x0 + x1) / 2.0, 46, 3.6), "walnut")
        frame.part(frame.rect(x0 - 6, BH - 4, x0 + 6 + (10 if x0 < 40 else 0) - (0 if x0 < 40 else 0), BH) if x0 < 40 else frame.rect(x0 - 16, BH - 4, x0 + 6, BH), "bronze", mode="bevel")
    frame.part(frame.rect(4, 4, 76, 11), "walnut", mode="bevel")
    for x in (7, 22, 40, 57, 72):
        frame.part(frame.rect(x - 2, 3, x + 3, 12), "brass", mode="bevel", contour=False)
        frame.px(x, 5, "brass", GLINT)
    for x in (9, 71):
        frame.part(frame.ellipse(x, 2.5, 2.6, 2.6), "brass")
    T = Swing(deg, 40.0, 11.0)
    bell.part(bell.poly(T.pts([(-4, -1), (4, -1), (5, 8), (-5, 8)])), "iron")
    bell.part(bell.poly(T.pts([(-9, 6), (9, 6), (9, 11), (-9, 11)])), "walnut", mode="bevel")
    bell.part(bell.ellipse(*T(0, 52), 5.0, 5.0), "iron")
    body = bell.poly(T.pts([(-9, 10), (9, 10), (14, 14), (15.5, 26), (18, 38), (24, 47), (-24, 47), (-18, 38), (-15.5, 26), (-14, 14)]))
    bell.part(body, "brass")
    bell.part(bell.poly(T.pts([(-25.5, 45), (25.5, 45), (25, 50), (-25, 50)])), "brass", mode="bevel")
    for yy in (16.0, 34.0):
        half = 14.5 if yy < 20 else 17.0
        bell.line(T.pts([(-half, yy), (0, yy + 2), (half, yy)]), "brass", SHADE, only_on=True)
        bell.line(T.pts([(-half, yy + 1), (0, yy + 3), (half, yy + 1)]), "brass", GLINT, only_on=True)
    for x, strokes in ((-11, "X"), (-4, "I"), (0, "I"), (8, "X")):        # midnight, XII, engraved round the waist
        x = x + 1
        if strokes == "X" and x < 0:
            bell.line(T.pts([(x - 2.5, 22), (x + 2.5, 30)]), "brass", DEEP, only_on=True)
            bell.line(T.pts([(x + 2.5, 22), (x - 2.5, 30)]), "brass", DEEP, only_on=True)
        elif strokes == "I":
            bell.line(T.pts([(x + 1, 22), (x + 1, 30)]), "brass", DEEP, only_on=True)
    for x, y0, y1 in ((-19, 38, 46), (-12, 18, 26), (13, 36, 44), (-21, 41, 47)):
        bell.recolour({(int(px_), int(py_)) for px_, py_ in Art.line_px(*T(x, y0), *T(x, y1))} & set(bell.cells), "verdigris", 0)
    for y in range(13, 44, 2):
        x = 8.0 + max(0, y - 24) * 0.42
        bell.px(*T(x, y), "brass", GLINT)
        bell.px(*T(x, y + 1), "brass", GLINT)
        if y % 6 == 1:
            bell.px(*T(x + 2, y), "brass", LIT)
    return [frame, bell]


COIN_FACE = [".....gL.....",
             ".gL..LM..gL.",
             ".LLLLLMMLMM.",
             "..LLMMMMMS..",
             "..LMSSSSMM..",
             "gLLMS..LMMLM",
             "LMMMS..LMMMS",
             "..MMSLLLMS..",
             "..MMMMMMSS..",
             ".MMSSMSSMSS.",
             ".MS..MS..SS.",
             ".....SS....."]
COIN_TURN = ["....gL....",
             "..gLLMMM..",
             "..LLMMMS..",
             ".gLMSSMMS.",
             ".LMMS.LMS.",
             ".LMMS.LMS.",
             ".MMMSLMSS.",
             "..MMMMSS..",
             "..SMSSSS..",
             "....SS...."]
COIN_TONES = {"g": GLINT, "L": LIT, "M": MID, "S": SHADE}


def coin(turn):
    """The stage's coin: a little brass cog with a pierced middle, turning, hand pixelled."""
    a = Art(12, 12)
    if turn == 2:
        a.part(a.rect(5, 1, 7, 11), "gold", mode="bevel")
        return [a]
    art, ox, oy = (COIN_FACE, 0, 0) if turn == 0 else (COIN_TURN, 1, 1)
    for r, row in enumerate(art):
        for c, ch in enumerate(row):
            if ch != ".":
                a.px(ox + c, oy + r, "gold", COIN_TONES[ch])
    return [a]


def frames():
    return [("cogs", cogs()), ("spring", spring()), ("screws", screws()), ("sprocket", sprocket()), ("oilcan", oilcan()), ("wrench", wrench()), ("hammer", hammer_prop()),
            ("hand", spare_hand()), ("valve", valve()), ("lever_off", lever(False)), ("lever_on", lever(True)),
            ("key_0", windkey(0)), ("key_1", windkey(1)), ("key_2", windkey(2)), ("key_3", windkey(3)), ("tube", mailtube()), ("panel", panel()),
            ("bell_0", great_bell(0)), ("bell_1", great_bell(9)), ("bell_2", great_bell(-9)),
            ("coin_0", coin(0)), ("coin_1", coin(1)), ("coin_2", coin(2)), ("coin_3", coin(3))]
