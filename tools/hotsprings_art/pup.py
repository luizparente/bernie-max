"""The captive baby snow monkeys: round heads, big wet eyes and a soft pink face (no red eyes: they are friends), in a bamboo-and-lacquer cage; freed, they hop and splash."""
from engine import Picture, ellipse, stroke, poly, rect, tufts

W, H = 26, 26
FUR = (0xfffaea, 0xfce2b4, 0xdcae88, 0x9c7064)
FACE = (0xffd8c4, 0xf4ac9c, 0xd07c80, 0x925064)
SKIN = (0xf0b0ac, 0xcc8088, 0x985a70, 0x664058)
BAMBOO = (0xf6e49c, 0xd0ac54, 0x9a7430, 0x5e461c)
LACQUER = (0xff8c62, 0xd83c30, 0x9c2030, 0x601228)
SNOW = (0xffffff, 0xeef4fc, 0xc4d4ee, 0x8ea2c8)
EYE, GLINT, INK = 0x241430, 0xffffff, 0x241430
C = {"e": EYE, "w": GLINT, "b": 0x925064, "m": 0x6e2a40, "p": 0xff9c9c, "t": 0x7ac8ff}


# Hand placed, pixel by pixel (at this size shading by rounding only muddies a face). Light from the upper right: F lit fur, f half, d shade; P face, Q its shade; S skin.
HEAD = [                      # a monkey before anything else: big round ears standing clear, a fur cap dipping to a peak, a heart-shaped pink face
    "......kkkk......",
    "....kkfFFFkk....",
    "...kdfffFFFFk...",
    ".kkkdPPffPPFkkk.",
    "kSSkfPPPPPPFkSSk",
    "kSskfPPPPPPFksSk",
    "kSSkfPPPPPPFkSSk",
    ".kkkdQPnnPQfkkk.",
    "..kddQPPPPQfk...",
    "...kddQQQQffk...",
    "....kkdfffkk....",
]
BODY = [
    "...kdfFccFFfk...",
    "..kdffFccFFFfk..",
    "..kdfdfFFFfdfk..",
    "..kdddffFffddk..",
    ".kSSsdddfddsSSk.",
    ".kkkkkkkkkkkkkk.",
]
EYES = {   # rows 4..6 of the head, over columns 4..11
    "sad":   ["ePPPPPPe", "PewPPewP", "PeePPeeP"],
    "blink": ["PPPPPPPP", "PPPPPPPP", "PeePPeeP"],
    "happy": ["PPPPPPPP", "PePPPPeP", "ePePPePe"],
    "wide":  ["PewPPewP", "PeePPeeP", "PeePPeeP"],
}
MOUTHS = {"small": [(7, 8, "mm")], "open": [(6, 8, "mmmm"), (7, 9, "tt")], "grin": [(6, 8, "m"), (9, 8, "m"), (7, 9, "mm")]}
PK = {"k": 0x241430, "F": 0xecca9c, "f": 0xc09670, "d": 0x886450, "P": 0xffb0a0, "Q": 0xdc7874, "c": 0xf8e6c8, "S": 0xe098a0, "s": 0xa8647c, "e": 0x1c1030, "w": 0xffffff, "n": 0xa84c64, "m": 0x6e2040,
      "t": 0xff8090, "b": 0xff8890}
HAND = [".kkk.", "kSSSk", "kssSk", ".kkk."]


def pup(p, x, y, eyes="sad", mouth="small", arms="down"):
    """A baby monkey sitting with its seat at (x, y)."""
    left, top = int(x) - 8, int(y) - 16
    tail = [(x + 4, y - 2), (x + 8, y - 2), (x + 9.5, y - 5), (x + 8, y - 7)]        # a curled brush beside its seat
    p.part(stroke(tail, [2.8, 2.6, 2.4, 1.8]), (0xecca9c, 0xc09670, 0x886450, 0x563c34), radius=1.4, line=True)
    p.stamp(left, top + 11, BODY, PK)
    p.stamp(left, top, HEAD, PK)
    p.stamp(left + 6, top - 2, ["..k.", ".kFk", "kfFk"], PK)          # the tuft
    p.stamp(left + 4, top + 4, EYES[eyes], PK)
    for mx, my, row in MOUTHS[mouth]:
        p.stamp(left + mx, top + my, [row], PK)
    if arms == "up":                                  # both arms thrown up and out, clear of its ears
        for side in (-1, 1):
            p.part(stroke([(x + side * 4.5, y - 5), (x + side * 8.5, y - 9), (x + side * 9.5, y - 15)], [2.8, 2.4, 2.2]), (0xecca9c, 0xc09670, 0x886450, 0x563c34), radius=1.4, line=True)
            p.stamp(int(x) + side * 10 - 2 - (1 if side < 0 else 0), int(y) - 19, HAND, PK)
    elif arms == "bars":                              # little hands gripping the bars
        p.stamp(left + 1, top + 11, HAND, PK)
        p.stamp(left + 10, top + 11, HAND, PK)


def cage(p, broken=0):
    """Bamboo bars between two lacquered boards, roped at the corners, snow on the lid."""
    base = p.h - 1
    bars = [3, 7, 19, 22] if not broken else [3, 22]
    if broken:
        bars = [3, 22] + ([7] if broken == 1 else [])
    for bx in bars:
        p.part(stroke([(bx + 0.5, base - 19), (bx + 0.5, base - 2)], [1.8, 1.8]), BAMBOO, radius=1.2, line=True)
        p.dots([(bx, base - 12), (bx + 1, base - 12)], BAMBOO[3])
    if broken:                                      # snapped stubs
        for bx, top in ((13, 5), (18, 4)):
            p.part(stroke([(bx + 0.5, base - 2), (bx + 0.5 + (broken - 1), base - 2 - top)], [1.8, 1.4]), BAMBOO, radius=1.0, line=True)
    p.part(poly([(1, base - 2.5), (25, base - 2.5), (25, base + 1), (1, base + 1)]), LACQUER, radius=1.8, line=True)
    p.part(poly([(2, base - 22), (24, base - 22), (25, base - 18.5), (1, base - 18.5)]), LACQUER, radius=1.8, line=True)
    for x in (3, 4, 22, 23):
        p.dots([(x, base - 21), (x, base - 19), (x, base - 1)], BAMBOO[1])
    p.part(poly([(3, base - 22), (6, base - 24), (12, base - 23.5), (18, base - 25), (23, base - 22)]), SNOW, radius=2.0, line=True)
    if not broken:                                  # a brass latch
        p.part(ellipse(13.5, base - 2.5, 1.8, 1.8), (0xffe9a0, 0xe0ac48, 0xa87028, 0x6a4018), radius=1.4, line=True)


def backing(p):
    """The shaded inside of the cage, so the little one stands out."""
    base = p.h - 1
    p.part(rect(4, base - 19, 23, base - 1), (0x4a2c48, 0x3a2040, 0x2c1834, 0x20102a), radius=1.0, seam=False, flat=2)


def caged(k):
    p = Picture(W, H)
    backing(p)
    pup(p, 13, 23, eyes="blink" if k == 1 else "sad", arms="bars")
    cage(p)
    return p


def cracking(k):
    p = Picture(W, H)
    backing(p)
    pup(p, 13, 23, eyes="wide", arms="bars", mouth="open")
    cage(p, broken=k + 1)
    return p


def free(k):
    p = Picture(W, H)
    if k == 0:
        pup(p, 13, 25, eyes="happy", mouth="grin", arms="up")
    else:
        pup(p, 13, 25, eyes="happy", mouth="grin", arms="down")
    return p


# The big one in the glimpse's pool, drawn at its own size (never stretched): the same ears, cap and heart face, with room for real eyes.
BIG_HEAD = [
    "........kkkkkk........",
    ".......kfFFFFFk.......",
    ".....kkfFFFFFFFkk.....",
    "....kdffFFFFFFFFFk....",
    "...kdffPPFFFFPPFFFk...",
    ".kkkdfPPPPFFPPPPFFkkk.",
    "kSSSkfPPPPPPPPPPFkSSSk",
    "kSsSkfPPPPPPPPPPFkSsSk",
    "kSssSfPPPPPPPPPPFSssSk",
    "kSSsSfPPPPPPPPPPFSsSSk",
    ".kSSkQPPPPPPPPPPQkSSk.",
    "..kkdQPPPPnnPPPPQkkk..",
    "...kdQPPPPPPPPPPQfk...",
    "....kdQPPPPPPPPQfk....",
    ".....kddQQQQQQffk.....",
    "......kkddfffkkk......",
]
BIG_EYES = {"open": ["eew", "eee", "eee"], "happy": ["PPP", "PeP", "ePe"]}


def bather(k):
    """Waist up, for the pool: one paw up waving (0), then both thrown up in a splash (1)."""
    p = Picture(34, 32)
    coat = (0xecca9c, 0xc09670, 0x886450, 0x563c34)
    p.part(ellipse(17, 24, 9.5, 8.5), coat, radius=6.0)
    p.part(ellipse(17, 25, 5.5, 6.5), (0xfff4dc, 0xf8e6c8, 0xd4b490, 0x9a7058), radius=4.0, seam=False)
    paws = [((10, 23), (4, 21), (4, 15)), ((24, 23), (29, 27), (30, 30))] if k == 0 else [((10, 23), (4, 19), (3, 12)), ((24, 23), (30, 19), (31, 12))]
    for root, elbow, paw in paws:
        p.part(stroke([root, elbow, paw], [5.0, 3.8, 3.4]), coat, radius=2.2, line=True)
        p.part(ellipse(paw[0], paw[1] - 1, 2.8, 2.6), SKIN, radius=2.0, line=True)
    p.stamp(6, 4, BIG_HEAD, PK)
    p.stamp(15, 1, ["..kk", ".kFk", "kfFk"], PK)
    for x in (13, 19):
        p.stamp(x, 10, BIG_EYES["open" if k == 0 else "happy"], PK)
    p.stamp(10, 14, ["bb"], PK)
    p.stamp(22, 14, ["bb"], PK)
    p.stamp(14, 16, ["mPPPPm", ".mttm."], PK)
    return p


FRAMES = [("bath0", lambda: bather(0)), ("bath1", lambda: bather(1)), ("caged0", lambda: caged(0)), ("caged1", lambda: caged(1)), ("crack0", lambda: cracking(0)), ("crack1", lambda: cracking(1)), ("free0", lambda: free(0)), ("free1", lambda: free(1))]
