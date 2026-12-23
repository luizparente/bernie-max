"""The Frost Courtier: a tall ice figure in a porcelain mask, an icicle powdered wig, a frosted tailcoat over a gown, white gloves and a glittering cravat. Facing right."""
import math

from halls_art_lib import Frame, rotate

W, H, MID = 58, 66, 29

VARIANTS = {
    # coat ramp, gown ramp, lining/accent: lilac, silver, pale blue
    "lilac": {"coat": [0xf4e8ff, 0xd0b0f4, 0xa67ede, 0x7a52b0, 0x4e3280], "gown": [0xffffff, 0xf0e4fc, 0xd4c0f4, 0xaa94dc, 0x7a64b4]},
    "silver": {"coat": [0xffffff, 0xd2dcee, 0x9caac8, 0x6c789c, 0x444c74], "gown": [0xffffff, 0xeef2fc, 0xccd4ec, 0x9ea8cc, 0x6c749e]},
    "blue": {"coat": [0xeafcff, 0xa4def8, 0x62aee6, 0x3a7cc0, 0x24528e], "gown": [0xffffff, 0xe2f6ff, 0xbadcf8, 0x86b2e2, 0x5880bc]},
}

RAMPS = {
    "porcelain": [0xfffef8, 0xfaf0e6, 0xe8d8dc, 0xb8a2c0, 0x7c6494],
    "wig": [0xeef4ff, 0xc8d4f4, 0x9ea8da, 0x767cb4, 0x525688],
    "gold": [0xfff6c8, 0xffdc6c, 0xe2a834, 0xa26c1e, 0x664012],
    "ice": [0xffffff, 0xdcf8ff, 0xa0dcfa, 0x64a8ea, 0x386cbc],
    "red": [0xffb0a0, 0xff4434, 0xd41a2c, 0x8e0c28, 0x560620],
    "rose": [0xffe4f0, 0xffaad0, 0xee6ca2, 0xb43e7a, 0x7a2458],
    "ink": [0x1c1640, 0x1c1640, 0x1c1640, 0x1c1640, 0x1c1640],
    "bounce": [0xa8d0ff, 0x7ea4ec, 0x5c80d0, 0x4464b0, 0x2c4488],
}

# The mask, hand placed (9 wide, 11 tall): an ivory porcelain face, two narrow slits with a small red glow in them, a fine gold filigree on the brow and down the temple, a thin closed smile in a muted
# violet. No red on the mouth, nothing on the cheeks.
MASK = [
    "..YGGGY..",
    ".GWWYWWG.",
    "YWYWGWYWL",
    "GYWWWWWWL",
    "GKrKWWKrK",
    "YWWWWWWWL",
    "GWWWWWMWL",
    ".GWWWWMWM",
    ".YWvWWWvM",
    "..MWvvvM.",
    "...MWWD..",
]
MASK_FRONT = [
    "...YGGY...",
    ".YGWYYWGY.",
    "GWYWGGWYWL",
    "GWWWWWWWWL",
    "GKrKWWKrKL",
    "YWWWWWWWWL",
    "GWWWMMWWWL",
    ".GWWWWWWL.",
    ".YWvWWvWL.",
    "..MWvvWM..",
    "....MD....",
]
MASK_HURT = [
    "..YGGGY..",
    ".GWWYWKG.",
    "YWYWGKYWL",
    "GWWWKWWWL",
    "GKKKWKKKK",
    "YWWWWKWWL",
    "GWWWKWMWL",
    ".GWWWKMWM",
    ".YWWvvvWM",
    "..MvWWWv.",
    "...MWWD..",
]
KEYS = {
    "W": ("porcelain", 0), "L": ("porcelain", 1), "M": ("porcelain", 2), "D": ("porcelain", 3), "K": ("ink", 0), "r": ("red", 1),
    "v": ("porcelain", 4), "G": ("gold", 2), "Y": ("gold", 1),
}


def mask(f, ahead, up, front=False, crack=False, flare=False):
    f.stamp(ahead, up, MASK_HURT if crack else (MASK_FRONT if front else MASK), KEYS)
    if flare:                                               # the telegraph: the glow fills the slits
        for dx in ((1, 2, 3, 6, 7, 8) if front else (1, 2, 3, 6, 7, 8)):
            f.dot(ahead + dx, up - 4, "red", 0 if dx in (2, 7) else 1, True)


def icicle(f, a0, u0, a1, u1, width=1.6, role="ice"):
    """A thin spike from a base (a0, u0) to a tip."""
    f.limb([(a0, u0, width), (a1, u1, 0.55)], role)


def wig(f, T, back=False, broken=False):
    """The powdered wig: a high swept-up coiffure of curls with icicle points, a long queue down the back tied with a rose bow. `T` moves (ahead, up) points with the pose."""
    def b(a, u, rx, ry, **kw):
        (pa, pu), = T([(a, u)])
        f.ball(pa, pu, rx, ry, "wig", **kw)

    def sp(a0, u0, a1, u1, w=1.5):
        (p0, q0), (p1, q1) = T([(a0, u0), (a1, u1)])
        icicle(f, p0, q0, p1, q1, w)

    # the queue hanging behind, ringlet on ringlet, ending in icicle points
    sp(-7, 44, -10, 34, 2.4)
    sp(-6, 41, -8, 31, 1.6)
    b(-7, 45, 3.4, 3.4, line=True)
    b(-7.5, 41, 2.8, 2.8, line=True)
    b(-8, 37.5, 2.2, 2.2, line=True)
    # the crown
    b(-1.5, 51, 7.0, 5.6)
    if not broken:
        sp(-5, 53, -12, 57, 1.8)
        sp(-3, 55, -7, 61, 1.7)
    sp(1, 56, 0, 62, 1.6)
    b(-3, 54.5, 4.2, 3.4, line=True)
    b(2, 53.5, 4.0, 3.2, line=True)
    b(4.5, 51, 2.8, 2.6, line=True)
    # the side rolls before the ear
    b(-4.5, 46.5, 2.8, 2.4, line=True)
    b(-3.5, 43, 2.4, 2.0, line=True)
    for a, u in ((-4.5, 46.5), (-7, 45), (-7.5, 41), (-1, 53)):
        (pa, pu), = T([(a, u)])
        for dx, du, t in ((0, 0, 3), (1, 0, 3), (0, 1, 3), (-1, 0, 0), (-1, -1, 0)):
            f.dot(round(pa) + dx, round(pu) + du, "wig", t, True)
    # curl lines and frost glints
    for a, u in ((-3, 52), (-2, 53), (-1, 53), (2, 52), (3, 52), (-6, 50), (-5, 49), (0, 57), (-4, 56)):
        (pa, pu), = T([(a, u)])
        f.dot(round(pa), round(pu), "wig", 3, True)
    for a, u in ((0, 55), (3, 54), (-4, 57), (5, 52), (-8, 46)):
        (pa, pu), = T([(a, u)])
        f.dot(round(pa), round(pu), "ice", 0, True)
    # a little tiara of gold with a rose stone
    for a, u, r in ((2, 57, "gold"), (3, 58, "gold"), (4, 57, "gold"), (3, 59, "rose"), (5, 56, "gold"), (1, 57, "gold")):
        (pa, pu), = T([(a, u)])
        f.dot(round(pa), round(pu), r, 1)
    # the bow at the nape
    for a, u, t in ((-9, 44, 1), (-10, 45, 1), (-10, 43, 2), (-9, 43, 2), (-11, 45, 2), (-9, 45, 0), (-10, 41, 2), (-11, 40, 3), (-8, 42, 2), (-8, 41, 3)):
        (pa, pu), = T([(a, u)])
        f.dot(round(pa), round(pu), "rose", t)


def glove(f, a, u, fan=0, up_fan=False):
    f.ball(a, u, 2.1, 2.1, "porcelain", line=True)
    f.dot(int(a) + 2, int(u), "porcelain", 2)
    f.dot(int(a) - 1, int(u) - 1, "gold", 2, True)


def closed_fan(f, a, u, da, du):
    """A folded silver fan held in the glove, pointing along (da, du)."""
    f.limb([(a + da * 0.2, u + du * 0.2, 1.3), (a + da, u + du, 1.0)], "ice", line=True)
    f.dot(int(a + da), int(u + du), "rose", 1)
    f.dot(int(a + da * 0.5), int(u + du * 0.5), "gold", 1, True)


def open_fan(f, a, u, tilt=0):
    """The fan snapped open over the hand: a half disc of ice ribs edged in rose."""
    for k in range(-6, 7):
        ang = math.radians(k * 14.0 + tilt)
        x1, y1 = a + math.sin(ang) * 9.0, u + math.cos(ang) * 8.0
        f.line(a, u + 1, round(x1), round(y1), "ice", 1 if k % 2 == 0 else 2)
    for k in range(-30, 31):
        ang = math.radians(k * 2.8 + tilt)
        f.dot(round(a + math.sin(ang) * 9.4), round(u + math.cos(ang) * 8.4), "rose", 1 if k < 8 else 2)
        if k % 6 == 0:
            f.dot(round(a + math.sin(ang) * 7.6), round(u + math.cos(ang) * 6.8), "ice", 0, True)
    f.dot(int(a), int(u) + 1, "gold", 0)


def arm(f, shoulder, elbow, hand, role_bias=0, cuff=True):
    """A coat sleeve with a lace cuff, ending in a white glove."""
    (sa, su), (ea, eu), (ha, hu) = shoulder, elbow, hand
    f.limb([(sa, su, 2.6), (ea, eu, 2.0)], "coat", line=True, bias=role_bias)
    f.limb([(ea, eu, 2.0), (ha, hu, 1.6)], "coat", bias=role_bias)
    if cuff:
        ca, cu = ea + (ha - ea) * 0.72, eu + (hu - eu) * 0.72
        f.ball(ca, cu, 2.3, 2.3, "porcelain", line=True, bias=role_bias)
        f.dot(int(ca), int(cu) - 1, "gold", 1, True)
    glove(f, ha, hu)


def skirt(f, waist_u, hem_l, hem_r, hem_u=1, phase=0.0, lift_l=0, lift_r=0):
    """The gown: a bell from the waist to a hem of ice lace, deep folds that turn with `phase`, gold thread and embroidered snowflakes."""
    mid_u = (waist_u + hem_u) / 2.0
    pts = [(-4, waist_u), (4, waist_u), (6, waist_u - 4), (hem_r * 0.62 + 2, mid_u), (hem_r, hem_u + lift_r), (hem_r * 0.4, hem_u - 1 + lift_r * 0.3), (0, hem_u - 1),
           (hem_l * 0.4, hem_u - 1 + lift_l * 0.3), (hem_l, hem_u + lift_l), (hem_l * 0.66 - 2, mid_u), (-6, waist_u - 4)]
    out = f.cloth(pts, "gown", line=True)
    rows = {}
    for x, y in out:
        rows.setdefault(y, []).append(x)
    bottom = max(rows)
    top = min(rows)
    for y, xs in rows.items():
        lo, hi = min(xs), max(xs)
        depth = (y - top) / max(1, bottom - top)
        if depth < 0.18:
            continue
        for k in range(4):                                  # four folds that open as they fall, sliding round with the phase
            at = -0.78 + ((k * 0.52 + phase * 0.52) % 2.08)
            at *= 0.55 + 0.45 * depth
            x = int(round((lo + hi) / 2.0 + at * (hi - lo) / 2.0))
            if (x, y) in out and lo + 1 < x < hi - 1:
                r, t = f.px[(x, y)]
                f.px[(x, y)] = (r, min(4, t + 1))
                if depth > 0.45 and (x + 1, y) in out and x + 1 < hi:
                    r2, t2 = f.px[(x + 1, y)]
                    f.px[(x + 1, y)] = (r2, max(0, t2 - 1))
    # the underskirt showing at the front, in the coat's colour, edged in gold and tied with two bows
    panel = f.cloth([(0, waist_u - 1), (3, waist_u - 1), (hem_r * 0.62 + 1, hem_u + 2 + lift_r), (-2 + phase * 2, hem_u + 1)], "coat", line=False)
    edge = {}
    for x, y in panel:
        lo, hi = edge.get(y, (x, x))
        edge[y] = (min(lo, x), max(hi, x))
    for y, (lo, hi) in edge.items():
        f.px[(lo, y)] = ("gold", 3)
        f.px[(hi, y)] = ("gold", 1)
    for k, up_at in enumerate((waist_u - 7, waist_u - 16)):
        row = f.h - 1 - int(up_at)
        if row in edge:
            mid_x = (edge[row][0] + edge[row][1]) // 2
            for dx, dy, t in ((0, 0, 1), (-1, -1, 2), (1, -1, 0), (-1, 1, 3), (1, 1, 2), (-2, 0, 2), (2, 0, 1)):
                if (mid_x + dx, row + dy) in f.px:
                    f.px[(mid_x + dx, row + dy)] = ("rose", t)
    # the hem: a gold thread, then a fringe of ice lace in points
    cols = {}
    for x, y in out:
        cols[x] = max(y, cols.get(x, 0))
    xs = sorted(cols)
    for i, x in enumerate(xs):
        y = cols[x]
        u = f.h - 1 - y
        f.px[(x, y)] = ("ice", 1 if (i + int(phase * 2)) % 3 else 0)
        if (i + int(phase * 2)) % 3 == 0:
            f.px[(x, y - 1)] = ("ice", 1)
        if (x, y - 2) in f.px and (x, y - 3) in f.px:
            f.px[(x, y - 3)] = ("gold", 1 if x > f.mid else 2)
        if (i + int(phase * 2)) % 6 == 3 and u > 0:
            f.px[(x, min(f.h - 1, y + 1))] = ("ice", 2)
    # embroidered snowflakes (a gold heart, four pale points), turning with the folds
    for k, (fa, fu) in enumerate(((-6, 8), (3, 11), (8, 6), (-1, 6), (-9, 4))):
        sa = fa + int(round(math.sin(phase * 3.14159 + k) * 1.0))
        p = (f.col(sa), f.row(fu))
        if p in out:
            f.px[p] = ("gold", 1)
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                n = (p[0] + dx, p[1] + dy)
                if n in out:
                    f.px[n] = ("ice", 1)


def tails(f, T, flare=0.0, flutter=0, wide=0):
    """The coat's swallow tails sweeping out behind, lined in rose and edged in gold."""
    for i, (la, lu, w) in enumerate(((-15 - flare, 11 + flare + flutter, 0), (-11 - flare * 0.6, 7 + flare * 0.5 - flutter, 1))):
        pts = T([(-3, 30), (0, 27)]) + [(-6 - flare * 0.4, 20 + flare * 0.3), (la + 3, lu - 1), (la, lu), (la + 1, lu + 3), (-9 - flare * 0.5, 22 + flare * 0.4), (-6, 29)]
        f.cloth(pts, "coat", line=True, lift=1 if i == 0 else 0, round_=False)
        f.line(round(la) + 1, round(lu) + 3, -8, 24 + int(flare * 0.3), "coat", 1, True)
        f.line(la, round(lu), la + 3, round(lu) - 1, "gold", 1)
        f.line(la + 3, round(lu) - 1, -6, 20, "rose", 2, True)
        f.dot(int(la), int(lu), "gold", 0)
    for a, u in ((-10, 14), (-8, 19), (-12, 12)):
        f.dot(int(a - flare * 0.5), int(u + flare * 0.3), "ice", 0, True)


def torso(f, T, buttons=True, back=False):
    def poly(pts):
        return T(pts)
    # the high collar standing behind the neck
    f.facet(poly([(-6, 37), (-8, 46), (-4, 43), (-1, 40), (-2, 36)]), "coat", 2, line=True, edge=1)
    f.cloth(poly([(-4, 29), (4, 29), (6, 33), (7, 37), (4, 40), (-4, 40), (-6, 37), (-4, 33)]), "coat", line=True, lift=1)
    # the peplum at the waist
    f.cloth(poly([(-4, 30), (4, 30), (7, 23), (2, 26), (-6, 23)]), "coat", line=True, lift=1)
    if not back:
        f.facet(poly([(1, 40), (6, 37), (4, 30), (2, 33)]), "porcelain", 2, edge=1)         # the white lapel
    if not back:
        for a, u in ((3, 28), (3, 31), (-1, 27)):
            (pa, pu), = T([(a, u)])
            f.dot(round(pa), round(pu), "gold", 1)
            f.dot(round(pa) - 1, round(pu), "gold", 3)
        for a0, u0, a1, u1 in ((7, 37, 5, 30), (7, 23, 3, 26), (-6, 23, -2, 26)):
            (p0, q0), (p1, q1) = T([(a0, u0), (a1, u1)])
            f.line(round(p0), round(q0), round(p1), round(q1), "gold", 2, True)
        # the cravat: three tiers of lace and a rose stone
        (ja, ju), = T([(4, 37)])
        f.ball(ja, ju, 2.9, 2.0, "porcelain", line=True)
        f.ball(ja + 0.3, ju - 2.4, 2.4, 1.8, "porcelain", line=True)
        f.ball(ja + 0.4, ju - 4.4, 1.7, 1.6, "porcelain", line=True)
        (ga, gu), = T([(4, 39)])
        f.dot(round(ga), round(gu), "rose", 0)
        f.dot(round(ga) + 1, round(gu), "rose", 2)
        f.dot(round(ga), round(gu) - 1, "rose", 2)
        f.dot(round(ga) + 1, round(gu) - 1, "rose", 3)
    else:
        f.line(0, 39, 0, 27, "coat", 3, True)
        for u in (31, 28):
            f.dot(-2, u, "gold", 1)
            f.dot(2, u, "gold", 1)
    # an epaulette of frost on the shoulder
    (ea, eu), = T([(-4, 39)])
    f.ball(ea, eu, 2.6, 1.8, "gold", line=True)
    for dx in (-1, 1):
        f.dot(round(ea) + dx, round(eu) - 2, "ice", 1)
        f.dot(round(ea) + dx, round(eu) - 3, "ice", 2)


def neck(f, T):
    (a, u), (a1, u1) = T([(0, 39), (1, 42)])
    f.limb([(a, u, 1.7), (a1, u1, 1.7)], "porcelain", line=True, bias=1)


def slipper(f, a, u=0):
    f.limb([(a - 2, u + 1, 1.3), (a + 2, u + 0.6, 0.9)], "coat", line=True, bias=1)
    f.dot(int(a) + 1, int(u) + 1, "gold", 1, True)


# ---------------------------------------------------------------------------------------------------------------- poses

def leg(f, hip, ankle, far):
    """A stockinged leg from under the gown to its pointed slipper (the far one in shade)."""
    (ha, hu), (aa, au) = hip, ankle
    ka, ku = (ha + aa) / 2.0 + 1.5, (hu + au) / 2.0 + 1.0
    b = 2 if far else 0
    f.limb([(ha, hu, 2.4), (ka, ku, 1.9)], "porcelain", line=True, bias=b)
    f.limb([(ka, ku, 1.9), (aa, au + 2, 1.3)], "porcelain", bias=b)
    f.limb([(aa - 1.5, au + 1.2, 1.4), (aa + 2.0, au + 0.8, 1.2), (aa + 5.0, au + 0.3, 0.6)], "coat", line=True, bias=1 + far)
    f.dot(int(aa) + 1, int(au) + 2, "gold", 1 + far, True)


# Each stride drawing: lean, rise, gown hem left/right, lift of the hem left/right, near ankle, far ankle, back hand, fan hand, coat tails' sweep.
STRIDE = [
    (2, 0, -10, 17, 1, 8, (15, 0), (-9, 0), (-12, 24), (10, 33), 1.0),      # the long reach forward
    (5, -2, -13, 14, 0, 4, (10, 0), (-13, 2), (-15, 27), (13, 30), 3.0),    # down onto it
    (9, -1, -19, 9, 5, 1, (3, 0), (-17, 6), (-16, 34), (15, 27), 6.0),      # the push: the far foot trails high
    (6, 1, -16, 11, 7, 0, (-3, 0), (-9, 9), (-14, 31), (13, 31), 5.0),      # drawing it through
    (1, 1, -9, 15, 2, 5, (-7, 1), (6, 3), (-9, 24), (9, 36), 2.0),          # it passes: the far foot comes forward
    (0, 0, -8, 18, 0, 9, (-10, 3), (13, 1), (-10, 21), (8, 37), 0.0),       # reaching again
]


def glide(i):
    """The gliding stride, six drawings: a skater's push and reach under the gown: it leans into the push and rises out of it, the bell of the gown swings from one side to the other, its hem flies up off
    the leading and then the trailing leg, the tails stream, the fan hand conducts."""
    f = Frame(W, H, MID)
    lean, rise, hem_l, hem_r, lift_l, lift_r, near, far, back_hand, fan_hand, flare = STRIDE[i]

    def T(pts):
        return rotate([(p[0], p[1] + rise) + tuple(p[2:]) for p in pts], (0, 27 + rise), lean)

    tails(f, T, flare=flare, flutter=(0, 1, 2, 0, -2, -1)[i])
    arm(f, T([(-2, 37)])[0], T([((back_hand[0] - 2) / 2.0 - 3, (37 + back_hand[1]) / 2.0)])[0], (back_hand[0], back_hand[1] + rise), role_bias=1)
    leg(f, (-2, 20 + rise), far, 1)
    leg(f, (2, 20 + rise), near, 0)
    skirt(f, 27 + rise, hem_l, hem_r, hem_u=5 + max(0, rise), phase=i / 6.0, lift_l=lift_l, lift_r=lift_r)
    torso(f, T)
    neck(f, T)
    wig(f, T)
    (ma, mu), = T([(-2, 52)])
    mask(f, round(ma), round(mu))
    hand = (fan_hand[0], fan_hand[1] + rise)
    closed_fan(f, hand[0], hand[1], 5, 6)
    arm(f, T([(0, 37)])[0], T([((fan_hand[0]) / 2.0 - 1, 28)])[0], hand)
    f.finish()
    return f


def bow(i):
    """The small stiff bow, three drawings: the body tips from the waist, one glove to the heart, the other drawn out high behind."""
    f = Frame(W, H, MID)
    deg = (11, 22, 31)[i]
    dip = (0, 1, 2)[i]

    def T(pts):
        return rotate([(p[0], p[1] - dip) + tuple(p[2:]) for p in pts], (0, 27 - dip), deg)

    tails(f, lambda p: rotate([(q[0], q[1] - dip) for q in p], (0, 27 - dip), deg * 0.5), flare=2.0 + i * 1.5)
    arm(f, T([(-2, 37)])[0], (-12 - i, 36 + i * 2), (-17 - i, 40 + i * 3), role_bias=1)
    slipper(f, 9)
    skirt(f, 27 - dip, -13 - i, 12, phase=0.2)
    torso(f, T)
    neck(f, T)
    wig(f, T)
    (ma, mu), = T([(-1, 51)])
    mask(f, round(ma) - 1, round(mu) + 1)
    hand = T([(6, 34)])[0]
    arm(f, T([(1, 37)])[0], T([(11, 30)])[0], hand)
    closed_fan(f, hand[0], hand[1], -5, 4)
    f.finish()
    return f


def telegraph(i):
    """The raised arm, three drawings: the glove sweeps up past the shoulder to high over the head, where the fan snaps open and the eyes flare."""
    f = Frame(W, H, MID)
    lean = (-3, -6, -8)[i]

    def T(pts):
        return rotate(pts, (0, 27), lean)

    tails(f, T, flare=(1.0, 2.5, 3.5)[i])
    arm(f, T([(-2, 37)])[0], (-10, 30), (-14, 24 - i), role_bias=1)
    slipper(f, 8)
    skirt(f, 27, -12 - i, 11 + i, phase=0.15 * i, lift_r=i)
    torso(f, T)
    neck(f, T)
    wig(f, T)
    (ma, mu), = T([(-2, 52)])
    mask(f, round(ma), round(mu), flare=i > 0)
    sh = T([(2, 37)])[0]
    if i == 0:
        arm(f, sh, (11, 34), (15, 39))
        closed_fan(f, 15, 39, 3, 7)
    elif i == 1:
        arm(f, sh, (12, 41), (13, 49))
        closed_fan(f, 13, 49, 1, 8)
    else:
        arm(f, sh, (12, 44), (13, 53))
        open_fan(f, 13, 54, tilt=6)
        glove(f, 13, 53)
    f.finish()
    return f


def pirouette(i):
    """The pirouette, five drawings: front, turning away, back, turning back, front again: the gown flares into a wheel, the arms fly out, one pointed slipper on the floor."""
    f = Frame(W, H, MID)
    view = ("front", "right", "back", "left", "front2")[i]
    ident = lambda p: list(p)
    flare_l = (-18, -19, -18, -17, -19)[i]
    flare_r = (18, 17, 18, 19, 17)[i]
    lift = ((4, 4), (6, 2), (4, 4), (2, 6), (5, 3))[i]
    # the slipper en pointe
    f.limb([(0, 12, 2.4), (0, 5, 1.6)], "porcelain", bias=1)
    f.limb([(0, 4, 2.0), (1, 2, 1.4), (2, 0, 0.8)], "coat", line=True, bias=1)
    f.dot(0, 5, "gold", 1)
    f.dot(1, 5, "gold", 2)
    f.dot(-1, 5, "gold", 3)
    if view == "back":
        arm(f, (-3, 37), (-11, 40), (-18, 43))
        arm(f, (3, 37), (11, 35), (18, 32))
    elif view == "right":
        arm(f, (-2, 37), (-9, 33), (-14, 37), role_bias=1)
        tails(f, ident, flare=6.0, flutter=2)
    elif view == "left":
        tails(f, lambda p: p, flare=2.0, flutter=-2)
        arm(f, (2, 37), (10, 32), (16, 35), role_bias=1)
    skirt(f, 27, flare_l, flare_r, hem_u=7, phase=i * 0.4, lift_l=lift[0], lift_r=lift[1])
    # the flying hem's underside: the dark inside of the wheel of cloth
    f.facet([(flare_l + 4, 6 + lift[0] * 0.5), (-2, 5), (2, 5), (flare_r - 4, 6 + lift[1] * 0.5), (0, 8)], "gown", 3)
    torso(f, ident, back=(view == "back"))
    if view == "back":
        tails(f, lambda p: [(q[0], q[1]) for q in p], flare=3.0)
        for side in (-1, 1):
            f.cloth([(0, 30), (side * 5, 27), (side * 13, 13), (side * 8, 14), (side * 1, 24)], "coat", line=True, round_=False, lift=(1 if side < 0 else 0))
            f.line(side * 13, 13, side * 8, 14, "gold", 1)
    neck(f, ident)
    if view == "back":
        wig(f, ident, back=True)
        for a, u, rx in ((0, 49, 6.0), (-2, 45, 4.0), (2, 45, 4.0), (0, 42, 3.2), (0, 39, 2.4)):
            f.ball(a, u, rx, rx * 0.8, "wig", line=True)
        for a, u, t in ((0, 40, 1), (-1, 41, 1), (-2, 41, 2), (1, 41, 1), (2, 40, 2), (-2, 38, 3), (2, 38, 3), (0, 39, 0)):
            f.dot(a, u, "rose", t)
        icicle(f, -2, 37, -4, 31, 1.4)
        icicle(f, 2, 37, 3, 32, 1.4)
    else:
        wig(f, ident)
        if view in ("front", "front2"):
            f.ball(5, 47, 2.6, 3.4, "wig", line=True)
            mask(f, -4, 52, front=True)
        elif view == "right":
            mask(f, -1, 52)
        else:
            mask(f, -5, 52, front=True)
            f.ball(5.5, 48, 3.0, 4.6, "wig", line=True)
    if view == "front":
        arm(f, (-3, 37), (-11, 35), (-18, 38))
        arm(f, (3, 37), (11, 39), (18, 36))
        open_fan(f, 18, 37, tilt=55)
        glove(f, 18, 36)
    elif view == "front2":
        arm(f, (-3, 37), (-10, 42), (-9, 51))
        arm(f, (3, 37), (11, 34), (18, 33))
        open_fan(f, -9, 52, tilt=-20)
        glove(f, -9, 51)
    elif view == "right":
        arm(f, (2, 37), (11, 38), (18, 40))
        closed_fan(f, 18, 40, 6, 2)
    elif view == "left":
        arm(f, (-2, 37), (-11, 39), (-18, 37))
        closed_fan(f, -18, 37, -6, 2)
    f.finish()
    return f


def hit(i):
    """Struck, two drawings: the head snaps back, the porcelain cracks, shards of the wig break off, the arms fly up."""
    f = Frame(W, H, MID)
    deg = (-16, -27)[i]

    def T(pts):
        return rotate(pts, (0, 27), deg)

    tails(f, lambda p: rotate(p, (0, 27), deg * 0.4), flare=4.0 + i * 2, flutter=2)
    arm(f, T([(-2, 37)])[0], (-15, 41 + i), (-18, 50 + i * 2), role_bias=1)
    slipper(f, 10 + i * 2, 1 + i * 2)
    skirt(f, 27, -15 - i, 11, phase=0.5, lift_r=3 + i * 2)
    torso(f, T)
    neck(f, T)
    wig(f, T, broken=True)
    (ma, mu), = T([(-1, 52)])
    mask(f, round(ma) + 1, round(mu), crack=True)
    arm(f, T([(2, 37)])[0], (8 - i, 42), (13 - i, 50 + i))
    f.finish()
    return f


FRAMES = ([("glide%d" % i, (lambda i=i: glide(i))) for i in range(6)] +
          [("bow%d" % i, (lambda i=i: bow(i))) for i in range(3)] +
          [("raise%d" % i, (lambda i=i: telegraph(i))) for i in range(3)] +
          [("spin%d" % i, (lambda i=i: pirouette(i))) for i in range(5)] +
          [("hit%d" % i, (lambda i=i: hit(i))) for i in range(2)])


def palette(variant):
    ramps = dict(RAMPS)
    ramps.update(VARIANTS[variant])
    return ramps
