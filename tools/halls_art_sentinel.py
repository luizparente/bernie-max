"""The Glass Sentinel: a towering statue of cut glass, painted solid: flat facets of deep blue-teal glass, a white arris on the edges that catch the light, hard white streaks across it, gold leaf, a pale light
in its chest, two red eyes in a dark visor, a glass halberd with one small window through its blade. Facing right."""
import math

from halls_art_lib import Frame, rotate

W, H, MID = 126, 122, 50

# Deep saturated blue-teal glass (not the blue plate of the Snow Fort's knights, and dark enough to stand off the halls' pale windows): "frost" is the lighter cut of the head and the blade, "deep" the far limbs.
# "hole" is left unpainted, so the hall shows through (render/shape_canvas.h SHAPE_SEE_THROUGH): one small window only.
RAMPS = {
    "glass": [0xffffff, 0x8cf4e4, 0x1cb8b4, 0x0c8290, 0x08546c],
    "frost": [0xffffff, 0xdcfff6, 0x6ce6d6, 0x2aaab0, 0x10707e],
    "deep": [0x78ecdc, 0x22a4ac, 0x107488, 0x0a5070, 0x083652],
    "gold": [0xfff6c4, 0xffd868, 0xdea232, 0x9c681c, 0x603c10],
    "glow": [0xffffff, 0xfffce4, 0xffeeac, 0xd2f2d8, 0x98dce8],
    "red": [0xffc0b0, 0xff4434, 0xd41830, 0x8c0c2c, 0x540620],
    "ink": [0x1c1640, 0x1c1640, 0x1c1640, 0x1c1640, 0x1c1640],
    "hole": [0xfffffffe] * 5,
    "bounce": [0x48d0c8, 0x22949c, 0x167080, 0x0e5468, 0x083c50],
}

GLASS = ("glass", "frost", "deep")


def pane(f, pts, role="glass", tone=2, line=False):
    """One cut pane of glass, solid: two flat faces split along the diagonal (the lower left one a tone down), a bright arris on its upper right edge and a darker one elsewhere. `line`: it lies in front of what
    it crosses, which gets a dark seam round it."""
    pix = f.facet(pts, role, tone, line=line)
    have = set(pix)
    if not have:
        return have
    cx = sum(x for x, _ in have) / len(have)
    cy = sum(y for _, y in have) / len(have)
    for (x, y) in have:
        if not (0 <= x < f.w and 0 <= y < f.h):
            continue
        if (x, y - 1) not in have or (x + 1, y) not in have:
            f.px[(x, y)] = (role, max(0, tone - 2))
        elif (x, y + 1) not in have or (x - 1, y) not in have:
            f.px[(x, y)] = (role, min(4, tone + 1))
        else:
            f.px[(x, y)] = (role, min(4, tone + (1 if (x - cx) - (y - cy) < -1.0 else 0)))
    return have


def window(f, pts):
    """A thin place in the glass: the hall shows through every other pixel of it (only ever a few pixels across)."""
    for (x, y) in f.poly_pixels(pts):
        if (x, y) in f.px and (x + y) % 2 == 0:
            f.px[(x, y)] = ("hole", 0)


def streak(f, a0, u0, a1, u1):
    """A hard specular streak: two pixels of pure white, a pale one beside them after a gap; only across the glass."""
    for off, tone in ((0, 0), (1, 0), (4, 1)):
        x0, y0, x1, y1 = f.icol(a0) + off, f.irow(u0), f.icol(a1) + off, f.irow(u1)
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            p = (round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n))
            if p in f.px and f.px[p][0] in GLASS:
                f.px[p] = ("glass", tone)


def bent(f, pts, T):
    """Internal refraction: an edge of what is behind, seen through the body as a single line of another tone, broken and set aside where it crosses a facet."""
    q = T(pts)
    for i in range(len(q) - 1):
        (a0, u0), (a1, u1) = q[i], q[i + 1]
        shift = (3, -2, 2)[i % 3]
        x0, y0, x1, y1 = f.icol(a0) + shift, f.irow(u0), f.icol(a1) + shift, f.irow(u1)
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for k in range(n + 1):
            p = (round(x0 + (x1 - x0) * k / n), round(y0 + (y1 - y0) * k / n))
            if p in f.px and f.px[p][0] in GLASS:
                f.px[p] = ("deep", 1)


def skirt(f, T, sway, raised=0):
    """The long coat of glass panes, hung from the waist: five tall slats with light between them and the far leg showing through, gold leaf along the hem and drops of glass under it."""
    r = raised
    slats = (
        ([(-10, 39), (-4, 39), (-9 + sway, 15), (-17 + sway, 17), (-13, 30)], "deep", 2),
        ([(-4, 39), (1, 39), (-1 + sway, 13), (-9 + sway, 15)], "glass", 3),
        ([(1, 39), (6, 39), (8 + sway + r * 0.4, 13 + r), (0 + sway, 9 + r * 0.5)], "glass", 1),
        ([(6, 39), (11, 39), (15 + sway + r * 0.6, 18 + r), (8 + sway + r * 0.4, 13 + r)], "glass", 2),
    )
    for pts, role, tone in slats:
        q = T(pts)
        pane(f, q, role, tone)
        hem = q[2:4] if len(q) == 4 else q[2:4]
        (a0, u0), (a1, u1) = hem
        f.line(a0, u0 + 1, a1, u1 + 1, "gold", 1)
        f.line(a0, u0, a1, u1, "gold", 3)
        a, u = (a0 + a1) / 2.0, (u0 + u1) / 2.0                  # a drop of glass under the hem
        f.line(a, u - 1, a, u - 2, "glass", 1)
        f.dot(a, u - 3, "glass", 0)


def leg(f, hip, foot, lift, back):
    """A thick glass leg: thigh, a gold knee cop, a greave of two panes, a broad boot."""
    hx, hu = hip
    fx, fu = foot, lift
    kx, ku = (hx + fx) / 2.0 + 2.5 + lift * 0.45, (hu + fu + 6) / 2.0 + lift * 0.3
    role, tone = ("deep", 2) if back else ("glass", 2)
    for (a0, u0, w0), (a1, u1, w1) in (((hx, hu, 5.5), (kx, ku, 4.6)), ((kx, ku, 4.8), (fx, fu + 6, 4.0))):
        dx, du = a1 - a0, u1 - u0
        ln = math.hypot(dx, du) or 1.0
        px, pu = -du / ln, dx / ln
        pane(f, [(a0 + px * w0, u0 + pu * w0), (a0 - px * w0, u0 - pu * w0), (a1 - px * w1, u1 - pu * w1), (a1 + px * w1, u1 + pu * w1)], role, tone, line=not back)
    f.facet([(kx - 2, ku + 3), (kx + 4, ku + 1), (kx + 2, ku - 3), (kx - 2, ku - 1)], "gold", 2 + (1 if back else 0), line=True, edge=1)
    f.facet([(fx - 6, fu), (fx + 10, fu), (fx + 7, fu + 5), (fx + 3, fu + 8), (fx - 5, fu + 8)], role, tone, line=True, edge=0 if not back else 2)
    f.line(fx - 5, fu + 8, fx + 3, fu + 8, "gold", 1 + (1 if back else 0))
    f.line(fx - 6, fu + 1, fx + 9, fu + 1, "deep", 4, True)
    if not back:
        f.line(fx - 3, fu + 6, fx + 4, fu + 2, "glass", 0, True)


def chest_glow(f, T, level):
    """The pale light inside its chest: a cut diamond, brighter with `level` (0..3), its light caught in the glass round it and thrown out in rays."""
    (cx, cu), = T([(3, 52)])
    cx, cu = round(cx), round(cu)
    reach = (7, 9, 11, 14)[level]
    for (x, y), (r, t) in list(f.px.items()):
        dx, du = x - f.icol(cx), (f.h - 1 - y) - cu
        d = abs(dx) + abs(du) * 0.9
        if r in GLASS and d < reach:
            if d < reach * 0.7:
                f.px[(x, y)] = ("glow", 3 if d < reach * 0.45 else 4)
    size = (4, 5, 6, 8)[level]
    f.facet([(cx, cu + size + 2), (cx + size + 1, cu), (cx, cu - size - 2), (cx - size - 1, cu)], "gold", 2, line=True, edge=1)
    f.facet([(cx, cu + size), (cx + size - 1, cu), (cx, cu - size), (cx - size + 1, cu)], "glow", 4 if level == 0 else 2, edge=2)
    inner = (1, 3, 4, 6)[level]
    f.facet([(cx, cu + inner), (cx + inner - 1, cu), (cx, cu - inner), (cx - inner + 1, cu)], "glow", 1 if level < 3 else 0)
    f.dot(cx, cu, "glow", 0)
    if level >= 2:
        n = size + (10 if level == 3 else 5)
        for k in range(size + 3, n + 2):
            for dx, du in ((k, 0), (-k, 0), (0, k), (0, -k)):
                f.dot(cx + dx, cu + du, "glow", 0 if k < size + 6 else 1, True)
        if level == 3:
            for k in range(size, size + 6):
                for dx, du in ((k, k), (-k, k), (k, -k), (-k, -k)):
                    f.dot(cx + dx * 0.7, cu + du * 0.7, "glow", 1, True)


def torso(f, T, glow):
    def P(pts, role, tone):
        pane(f, T(pts), role, tone)
    P([(-11, 39), (-2, 39), (-3, 63), (-12, 62), (-15, 53)], "deep", 2)
    P([(-2, 39), (11, 39), (3, 52)], "glass", 3)
    P([(11, 39), (16, 54), (3, 52)], "glass", 2)
    P([(3, 52), (16, 54), (13, 62)], "glass", 1)
    P([(3, 52), (13, 62), (-2, 64)], "glass", 2)
    P([(-2, 39), (3, 52), (-3, 63)], "glass", 3)
    for u0, role, tone in ((39, "gold", 2), (37, "gold", 3)):      # a thin gold girdle, not a soldier's belt
        (p0, q0), (p1, q1) = T([(-11, u0), (11, u0)])
        f.line(p0, q0, p1, q1, role, tone)
    (p, q), = T([(4, 38)])
    f.facet([(p, q + 3), (p + 3, q), (p, q - 3), (p - 3, q)], "gold", 1, line=True, edge=0)
    chest_glow(f, T, glow)


def head(f, T, ht, flare=False, cracked=False):
    """The faceted head: a crown of shards, a thin gold circlet, a dark slit with two red eyes, a chin like a cut stone."""
    def P(pts):
        return T([(a, u + ht) for a, u in pts])

    def pn(pts, role, tone, seam=False):
        pane(f, P(pts), role, tone, line=seam)

    def line(a0, u0, a1, u1, role, tone, only=True):
        (p0, q0), (p1, q1) = P([(a0, u0), (a1, u1)])
        f.line(round(p0), round(q0), round(p1), round(q1), role, tone, only)

    def dot(a, u, role, tone, only=False):
        (p, q), = P([(a, u)])
        f.dot(round(p), round(q), role, tone, only)
    pn([(-2, 80), (-19, 87), (-12, 79), (-4, 74)], "glass", 1, True)
    pn([(-3, 76), (-20, 76), (-13, 72), (-4, 70)], "glass", 2, True)
    pn([(1, 84), (-9, 93), (-7, 84), (-3, 80)], "frost", 1, True)
    pn([(-6, 66), (-7, 77), (-2, 83), (3, 66)], "frost", 3, True)
    pn([(-2, 83), (3, 87), (3, 66)], "frost", 2)
    pn([(3, 87), (10, 82), (3, 66)], "frost", 1)
    pn([(10, 82), (13, 74), (10, 65), (3, 66)], "frost", 2)
    pn([(1, 85), (4, 93), (6, 85)], "frost", 1)
    pn([(5, 84), (11, 90), (9, 82)], "frost", 1)
    line(-7, 75, 13, 75, "gold", 1, False)
    line(-7, 74, 13, 74, "gold", 3, False)
    f.facet(P([(0, 73), (13, 73), (12, 69), (2, 69)]), "ink", 0)
    pn([(1, 69), (13, 69), (9, 61), (3, 63)], "frost", 2, True)
    line(3, 66, 9, 66, "frost", 4)
    line(3, 73, 6, 72, "glass", 0, False)
    line(12, 73, 9, 72, "glass", 0, False)
    for a, u, t in ((4, 71, 1), (5, 71, 0), (6, 71, 0), (5, 70, 2), (6, 70, 1), (9, 71, 0), (10, 71, 0), (11, 71, 1), (9, 70, 1), (10, 70, 2)):
        dot(a, u, "red", t)
    if flare:
        for a in (2, 3, 7, 12, 13):
            dot(a, 71, "red", 1)
    if cracked:
        for a, u in ((8, 84), (7, 83), (8, 82), (6, 81), (6, 80), (5, 79), (6, 78), (5, 77)):
            dot(a, u, "ink", 0, True)
            dot(a + 1, u, "glass", 0, True)
    line(-7, 62, 13, 62, "gold", 2, False)


def pauldron_back(f, T):
    def pn(pts, role, tone, seam=False):
        pane(f, T(pts), role, tone, line=seam)
    pn([(-19, 66), (-24, 79), (-14, 68)], "frost", 1)             # upright spikes on one shoulder only: it is lopsided
    pn([(-14, 67), (-15, 74), (-9, 66)], "frost", 2)
    pn([(-8, 66), (-18, 68), (-25, 61), (-7, 58)], "frost", 2, True)
    pn([(-25, 61), (-23, 52), (-13, 52), (-7, 58)], "glass", 2, True)
    f.line(*(T([(-24, 52)])[0] + T([(-13, 51)])[0]), "gold", 2)
    for a, ln in ((-22, 5), (-16, 3)):
        (p, q), = T([(a, 51)])
        f.line(p, q, p, q - ln, "glass", 1)
        f.dot(p, q - ln, "glass", 0)


def pauldron_front(f, T):
    def pn(pts, role, tone, seam=False):
        pane(f, T(pts), role, tone, line=seam)
    pn([(8, 64), (16, 67), (21, 60), (10, 57)], "frost", 2, True)
    pn([(10, 57), (21, 60), (18, 53), (10, 54)], "glass", 2)
    pn([(15, 65), (21, 72), (20, 62)], "frost", 1)


def halberd(f, bx, bu, ang):
    """The glass halberd, its butt at (bx, bu), leaning `ang` degrees forward (90: held level, the butt behind)."""
    def R(pts):
        return rotate([(a + bx, u + bu) for a, u in pts], (bx, bu), ang)
    a, b = R([(0, 0), (0, 74)])
    f.limb([(a[0], a[1], 1.7), (b[0], b[1], 1.7)], "frost", line=True)
    for u in (14, 40, 46, 58):
        p, q = R([(-2, u), (2, u)])
        f.line(p[0], p[1], q[0], q[1], "gold", 1)
    f.limb([(a0, u0, 1.7) for a0, u0 in R([(0, 20), (0, 37)])], "deep")
    f.facet(R([(-2, 3), (2, 3), (0, -1)]), "gold", 2, line=True, edge=1)
    pane(f, R([(1, 60), (9, 56), (16, 62), (19, 71), (15, 81), (7, 85), (10, 74), (7, 68), (1, 69)]), "frost", 2, line=True)
    window(f, R([(11, 66), (15, 71), (12, 77), (10, 72)]))
    edge = R([(10, 58), (16, 64), (18, 72), (14, 80), (9, 83)])
    for i in range(4):
        f.line(edge[i][0], edge[i][1], edge[i + 1][0], edge[i + 1][1], "glass", 0, True)
    pane(f, R([(-1, 68), (-11, 73), (-6, 65), (-1, 63)]), "frost", 2, line=True)
    pane(f, R([(-3, 73), (0, 88), (3, 73)]), "frost", 2, line=True)
    f.facet(R([(-3, 73), (4, 73), (4, 69), (-3, 69)]), "gold", 2, line=True, edge=1)
    p, = R([(0, 71)])
    f.dot(p[0], p[1], "red", 1)


def gauntlet(f, hx, hu, back=False):
    role = "deep" if back else "frost"
    pane(f, [(hx - 4, hu + 4), (hx + 4, hu + 4), (hx + 5, hu - 3), (hx - 3, hu - 4)], role, 1 if not back else 2, line=True)
    f.line(hx - 2, hu + 1, hx + 4, hu + 1, "deep", 3, True)
    f.line(hx - 2, hu - 1, hx + 4, hu - 1, "deep", 3, True)
    f.line(hx - 3, hu + 4, hx + 3, hu + 4, "gold", 1, True)


def arm(f, shoulder, elbow, hand, back=False):
    role = "deep" if back else "frost"
    for (a0, u0, w0), (a1, u1, w1) in (((shoulder[0], shoulder[1], 4.6), (elbow[0], elbow[1], 3.6)), ((elbow[0], elbow[1], 3.8), (hand[0], hand[1], 4.2))):
        dx, du = a1 - a0, u1 - u0
        ln = math.hypot(dx, du) or 1.0
        px, pu = -du / ln, dx / ln
        pane(f, [(a0 + px * w0, u0 + pu * w0), (a0 - px * w0, u0 - pu * w0), (a1 - px * w1, u1 - pu * w1), (a1 + px * w1, u1 + pu * w1)], role, 2 if not back else 1, line=True)
    f.ball(elbow[0], elbow[1], 3.2, 3.2, "gold", line=True, bias=1 if back else 0)
    gauntlet(f, hand[0], hand[1], back)


def cracks(f, T, big):
    """Old cracks in the glass, on one side more than the other; more when it is struck."""
    paths = [[(-9, 56), (-7, 52), (-8, 49), (-5, 45), (-6, 42)], [(-7, 52), (-4, 51)]]
    if big:
        paths += [[(13, 60), (9, 55), (11, 51), (7, 47), (9, 43), (6, 40)], [(-4, 62), (-1, 57), (-5, 52), (-9, 50)], [(9, 55), (5, 58)], [(11, 30), (8, 26), (10, 18)]]
    for path in paths:
        pts = T(path)
        for i in range(len(pts) - 1):
            (a0, u0), (a1, u1) = pts[i], pts[i + 1]
            f.line(a0, u0, a1, u1, "ink" if big else "deep", 0 if big else 4, True)
            f.line(a0 + 1, u0, a1 + 1, u1, "glass", 0 if big else 1, True)


def sentinel(front=(9, 0), back=(-9, 0), drop=0, lean=0.0, glow=1, hal=(29, 1, 0.0), hand=None, rear=(-19, 36), rear_front=False, ht=0, flare=False, cracked=False, sway=0.0, head_lean=0.0):
    """One drawing. `hal`: the halberd's butt and lean; `hand`: where the near fist is (by default on the grip); `rear_front`: the far arm has come across to take the shaft too."""
    f = Frame(W, H, MID)

    def T(pts):
        return rotate([(p[0], p[1] - drop) + tuple(p[2:]) for p in pts], (0, 38 - drop), lean)

    def Th(pts):
        return rotate(T(pts), (3, 64 - drop), head_lean)
    hx, hu, hang = hal
    if hand is None:
        grip = rotate([(hx, hu + 42)], (hx, hu), hang)[0]
        hand = (grip[0], grip[1])
    sh_back, = T([(-12, 58)])
    sh, = T([(13, 58)])
    rh = (rear[0], rear[1] - (0 if rear_front else drop))
    leg(f, (-5, 33 - drop), back[0], back[1], True)
    if not rear_front:
        arm(f, sh_back, ((sh_back[0] + rh[0]) / 2.0 - 6, (sh_back[1] + rh[1]) / 2.0), rh, back=True)
    leg(f, (5, 33 - drop), front[0], front[1], False)
    skirt(f, T, sway, front[1] * 0.55)
    torso(f, T, glow)
    bent(f, [(-13, 60), (-7, 52), (-11, 46)], T)                    # the far arm seen bent through the body
    cracks(f, T, cracked)
    head(f, Th, ht, flare, cracked)
    pauldron_back(f, T)
    streak(f, *(T([(-12, 44)])[0] + T([(6, 62)])[0]))
    streak(f, *(T([(-2, 16)])[0] + T([(9, 34)])[0]))
    streak(f, *(Th([(-4, 76)])[0] + Th([(3, 85)])[0]))
    halberd(f, hx, hu, hang)
    if rear_front:                                                  # the far fist on the shaft
        arm(f, sh_back, ((sh_back[0] + rh[0]) / 2.0 - 5, (sh_back[1] + rh[1]) / 2.0 - 3), rh, back=True)
    mx, mu = (sh[0] + hand[0]) / 2.0, (sh[1] + hand[1]) / 2.0
    elbow = (mx + 6, mu - 3) if hand[1] > sh[1] + 12 else (mx - 2, min(sh[1], hand[1]) - 4 + max(0, hand[1] - sh[1]) * 0.3)
    arm(f, sh, elbow, hand)
    pauldron_front(f, T)
    f.finish(rim=True, bounce=True, rim_skip=("hole",))
    despeckle(f)
    f.settle()
    return f


def despeckle(f):
    """A lone pale pixel inside the body (what is left of one pane's arris under the next) takes the tone round it: noise at game scale."""
    src = dict(f.px)
    for (x, y), (role, tone) in src.items():
        round4 = [src.get((x + dx, y + dy)) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))]
        if role not in GLASS + ("bounce",) or tone > 1 or None in round4:
            continue
        near = [src.get((x + dx, y + dy)) for dx in (-1, 0, 1) for dy in (-1, 0, 1) if dx or dy]
        if sum(1 for v in near if v == (role, tone)) == 0:
            f.px[(x, y)] = max(set(round4), key=lambda v: (round4.count(v), v))


# ---------------------------------------------------------------------------------------------------------------- poses

# The march: a high heavy tread, the halberd lifted and struck down with each step. front, back (ahead, lift), drop, lean, halberd butt/lean, far fist, sway.
MARCH = [
    ((19, 0), (-17, 0), 5, 5.0, (33, 0, 6.0), (-25, 34), -2),     # the heel lands: low and wide, the butt strikes
    ((11, 0), (-12, 7), 3, 3.0, (31, 1, 3.0), (-22, 36), -1),
    ((1, 0), (4, 18), -1, -2.0, (26, 10, -5.0), (-16, 42), 1),    # the far knee comes high, the halberd up
    ((-6, 0), (16, 12), -1, -4.0, (25, 14, -7.0), (-13, 45), 3),
    ((-15, 0), (19, 0), 5, 5.0, (33, 0, 6.0), (-10, 36), 2),      # down again, on the other foot
    ((4, 17), (-2, 0), -1, -3.0, (26, 10, -5.0), (-19, 43), -3),  # the near knee high
]


def march(i):
    front, back, drop, lean, hal, rear, sway = MARCH[i]
    return sentinel(front=front, back=back, drop=drop, lean=lean, glow=1, hal=hal, rear=rear, sway=sway)


def plant(i):
    """The telegraph: the halberd heaved up, held level high over its head in both fists, then driven down butt first as the chest blazes."""
    if i == 0:      # heaved up off the floor
        return sentinel(front=(10, 0), back=(-10, 0), glow=1, hal=(29, 20, -8.0), lean=-4.0, rear=(10, 56), rear_front=True)
    if i == 1:      # level over its head
        return sentinel(front=(11, 0), back=(-11, 0), glow=2, hal=(-36, 100, 90.0), hand=(22, 99), rear=(-18, 99), rear_front=True, lean=-5.0, flare=True, ht=-2)
    if i == 2:      # at the very top, the whole of it stretched up
        return sentinel(front=(13, 0), back=(-13, 0), glow=3, drop=-3, hal=(-34, 106, 92.0), hand=(23, 104), rear=(-17, 106), rear_front=True, lean=-8.0, flare=True)
    return sentinel(front=(18, 0), back=(-18, 0), drop=12, glow=3, hal=(36, 0, 1.0), hand=(36, 36), rear=(36, 45), rear_front=True, lean=14.0, flare=True, head_lean=6.0)


def shards(f, spots):
    for a, u, t in spots:
        f.dot(a, u, "glass", t)
        f.dot(a, u + 1, "glass", 0)
        f.dot(a + 1, u, "glass", min(4, t + 1))


def stamp(i):
    """The stamp: the knee drawn up to the chest with the arms flung wide, then the whole weight brought down."""
    if i == 0:
        return sentinel(front=(14, 16), back=(-10, 0), lean=-7.0, glow=3, hal=(33, 6, 14.0), flare=True, rear=(-30, 52))
    if i == 1:
        return sentinel(front=(17, 34), back=(-8, 0), lean=-14.0, glow=3, hal=(33, 14, 18.0), flare=True, rear=(-33, 68), drop=-2)
    if i == 2:
        f = sentinel(front=(20, 0), back=(-19, 0), lean=15.0, glow=3, hal=(39, 0, -3.0), flare=True, drop=13, rear=(-32, 26), sway=-4.0, head_lean=8.0)
        shards(f, ((33, 3, 0), (37, 7, 1), (39, 13, 0), (30, 12, 1), (5, 3, 0), (3, 7, 1), (-34, 3, 0), (-32, 9, 1), (-28, 2, 0), (40, 2, 1)))
        return f
    if i == 3:
        f = sentinel(front=(19, 0), back=(-17, 0), lean=11.0, glow=2, hal=(38, 0, -2.0), drop=10, rear=(-30, 28), sway=-2.0)
        shards(f, ((38, 20, 0), (41, 12, 1), (4, 11, 1), (-36, 14, 0)))
        return f
    return sentinel(front=(15, 0), back=(-13, 0), lean=6.0, glow=1, hal=(31, 0, 0.0), drop=6, rear=(-24, 32))


def recover():
    return sentinel(front=(11, 0), back=(-11, 0), lean=10.0, glow=0, hal=(31, 0, 7.0), drop=6, rear=(-18, 28), ht=-3, head_lean=12.0)


def idle(i):
    return sentinel(glow=(1, 2)[i], hal=(29, 0, 0.0), ht=i, rear=(-19, 36 + i))


def hit(i):
    f = sentinel(front=(13 + i * 3, i * 5), back=(-11, 0), lean=(-10.0, -18.0)[i], glow=(2, 0)[i], hal=(29, 1 + i * 4, (10.0, 17.0)[i]), rear=(-28, 50 + i * 7), cracked=True, head_lean=(-10.0, -20.0)[i])
    return f


FRAMES = ([("march%d" % i, (lambda i=i: march(i))) for i in range(6)] +
          [("plant%d" % i, (lambda i=i: plant(i))) for i in range(4)] +
          [("stamp%d" % i, (lambda i=i: stamp(i))) for i in range(5)] +
          [("recover", recover)] +
          [("idle%d" % i, (lambda i=i: idle(i))) for i in range(2)] +
          [("hit%d" % i, (lambda i=i: hit(i))) for i in range(2)])
