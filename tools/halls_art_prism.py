"""The Prism Sprite: a floating cluster of crystal shards round a faceted core that throws rainbow light, two small fierce eyes. Facing right; the core is at the middle of the box."""
import math

from halls_art_lib import Frame

W, H, MID = 48, 48, 24
CY = 24         # the core's height over the box's bottom

RAMPS = {
    "clear": [0xffffff, 0xe4f6ff, 0xb4e0fc, 0x76b4f0, 0x4478c8],
    "lilac": [0xffffff, 0xf0e0ff, 0xccaaf6, 0x9a74d8, 0x6248a8],
    "rose": [0xffffff, 0xffdcee, 0xff9cc8, 0xe05c9c, 0x983870],
    "deep": [0xcce8ff, 0x8cc0f8, 0x5488dc, 0x3458a8, 0x223478],
    "gold": [0xfffce0, 0xffe88c, 0xf4bc44, 0xb87c24, 0x784c18],
    "mint": [0xffffff, 0xd4fff0, 0x8ceccc, 0x48b4a0, 0x2c7474],
    "red": [0xffc8b8, 0xff4c38, 0xd81830, 0x900c2c, 0x580620],
    "ink": [0x1c1640, 0x1c1640, 0x1c1640, 0x1c1640, 0x1c1640],
    "flash": [0xffffff, 0xffe4f2, 0xff9ccc, 0xf05c9c, 0xb83878],
    "bounce": [0xb8d8ff, 0x8cb4f4, 0x6890dc, 0x4c70bc, 0x324c90],
}


def shard(f, a, u, ang, length, width, role, back=False):
    """A long cut crystal pointing outward at angle `ang` (radians, counter-clockwise from ahead): two facets, the one toward the light bright."""
    ca, sa = math.cos(ang), math.sin(ang)
    px, py = -sa, ca
    tip = (a + ca * length * 0.62, u + sa * length * 0.62)
    tail = (a - ca * length * 0.38, u - sa * length * 0.38)
    s1 = (a + px * width, u + py * width)
    s2 = (a - px * width, u - py * width)
    # which side faces up and right?
    lit1 = px * 0.6 + py * 0.7
    t1, t2 = (1, 3) if lit1 > 0 else (3, 1)
    if back:
        t1, t2 = min(4, t1 + 1), min(4, t2 + 1)
    f.facet([(tip[0], tip[1]), s1, tail], role, t1, line=True)
    f.facet([(tip[0], tip[1]), s2, tail], role, t2)
    f.line(tail[0], tail[1], tip[0], tip[1], role, 0 if not back else 2, True)
    f.dot(tip[0] - 0.5, tip[1] - 0.5, role, 0 if not back else 1)


def core(f, a, u, mode="calm", bob=0):
    """The faceted heart: a cut gem of eight facets, rainbow caught in the lower ones, a brow of crystal over two red eyes and a little fanged grin."""
    flash = mode in ("chime", "fire")
    top, up_l, up_r = (a, u + 11), (a - 8, u + 4), (a + 8, u + 4)
    lo_l, lo_r, bot = (a - 7, u - 4), (a + 7, u - 4), (a, u - 11)
    mid_t, mid_b = (a, u + 5), (a + 0.5, u - 5)
    r = "flash" if flash else None
    f.facet([top, up_l, mid_t], r or "clear", 2, line=True, edge=1)
    f.facet([top, mid_t, up_r], r or "clear", 1, edge=0)
    f.facet([up_l, mid_t, mid_b, lo_l], r or "deep", 2 if not r else 3)
    f.facet([up_r, mid_t, mid_b, lo_r], r or "lilac", 1, edge=0)
    f.facet([lo_l, mid_b, bot], r or "deep", 3 if not r else 4)
    f.facet([lo_r, mid_b, bot], r or "rose", 2)
    # the cut ridges catching the light
    f.line(top[0], top[1] - 1, mid_t[0], mid_t[1], r or "clear", 0, True)
    f.line(mid_t[0], mid_t[1], up_r[0] - 1, up_r[1], r or "clear", 0, True)
    f.line(mid_t[0], mid_t[1], up_l[0] + 1, up_l[1], r or "clear", 1, True)
    f.line(mid_b[0], mid_b[1], bot[0], bot[1] + 2, r or "lilac", 0, True)
    # rainbow refractions in the lower facets
    for k, (dx, du, role) in enumerate(((2, -6, "gold"), (3, -5, "mint"), (4, -4, "clear"), (5, -3, "lilac"), (-4, -5, "rose"), (-3, -6, "gold"), (1, -8, "mint"))):
        f.dot(a + dx, u + du, role, 1 if not flash else 0, True)
    f.dot(a + 3, u + 7, "clear", 0, True)
    f.dot(a + 4, u + 6, "clear", 0, True)
    f.dot(a + 3, u + 6, "clear", 0, True)
    f.dot(a - 5, u + 3, "clear", 0, True)
    # the face (it looks ahead, so it sits right of the middle)
    ex, eu = a + 0, u + 1
    if mode == "hurt":
        for dx, du in ((-3, 2), (-2, 1), (-1, 0), (-2, 0), (-2, -1), (-3, -2), (6, 2), (5, 1), (4, 0), (5, 0), (5, -1), (6, -2)):
            f.dot(ex + dx, eu + du, "ink", 0)
        for dx, du in ((0, -4), (1, -3), (2, -3), (3, -4), (1, -5), (2, -5)):
            f.dot(ex + dx, eu + du, "ink", 0)
        for dx, du in ((2, 10), (1, 9), (1, 8), (2, 7), (2, 6), (1, 5), (-5, -4), (-4, -5), (-4, -6)):
            f.dot(a + dx, u + du, "deep", 3, True)
        return
    # brows: two heavy strokes slanting down to the middle
    for dx, du in ((-5, 4), (-4, 4), (-4, 3), (-3, 3), (-2, 3), (-2, 2), (-1, 2), (3, 2), (4, 2), (4, 3), (5, 3), (6, 3), (6, 4), (7, 4)):
        f.dot(ex + dx, eu + du, "ink", 0)
    wide = mode in ("chime", "fire")
    for base in (-4, 3):
        for dx, du in ((0, 0), (1, 0), (2, 0), (3, 0), (1, 1), (2, 1), (1, -1), (2, -1)):
            f.dot(ex + base + dx, eu + du, "ink", 0)
        f.dot(ex + base + 1, eu, "red", 0 if wide else 2)
        f.dot(ex + base + 2, eu, "red", 0 if wide else 1)
        f.dot(ex + base + 1, eu + 1, "red", 1)
        f.dot(ex + base + 2, eu + 1, "clear", 0)
        if wide:
            f.dot(ex + base, eu, "red", 1)
            f.dot(ex + base + 3, eu, "red", 1)
    # the mischievous grin, two fangs of crystal in it
    for dx, du in ((-2, -3), (-1, -4), (0, -4), (1, -4), (2, -4), (3, -4), (4, -4), (5, -3), (0, -5), (1, -5), (2, -5), (3, -5)):
        f.dot(ex + dx, eu + du, "ink", 0)
    if mode == "fire":
        for dx in (0, 1, 2, 3):
            f.dot(ex + dx, eu - 6, "ink", 0)
        f.dot(ex + 1, eu - 5, "rose", 1)
        f.dot(ex + 2, eu - 5, "rose", 1)
    f.dot(ex + 0, eu - 4, "clear", 0)
    f.dot(ex + 3, eu - 4, "clear", 0)


SHARD_ROLES = ("clear", "lilac", "rose", "clear", "lilac", "deep")


def cluster(f, bob, angles, radius_a, radius_u, sizes, mode, tilt=0.0):
    """Shards round the core: those above and behind are drawn first, those below and in front after it."""
    items = []
    for i, ang in enumerate(angles):
        a = math.cos(ang) * radius_a[i]
        u = CY + bob + math.sin(ang) * radius_u[i] + tilt * math.cos(ang)
        items.append((math.sin(ang) > 0.25, a, u, ang, sizes[i], SHARD_ROLES[i % 6]))
    for back, a, u, ang, (ln, wd), role in items:
        if back:
            shard(f, a, u, ang, ln, wd, role, True)
    core(f, 0, CY + bob, mode)
    for back, a, u, ang, (ln, wd), role in items:
        if not back:
            shard(f, a, u, ang, ln, wd, role)


BIG, SMALL = (12, 2.8), (9, 2.2)
SIZES = [BIG, SMALL, BIG, SMALL, BIG, SMALL]


def orbit(i):
    """Six drawings of the slow orbit (the shards alternate big and small, so six steps of 20 degrees close the loop), bobbing."""
    f = Frame(W, H, MID)
    bob = (0, 1, 1, 0, -1, -1)[i]
    angles = [math.radians(10 + 60 * k + 20 * i) for k in range(6)]
    cluster(f, bob, angles, [12, 10, 12, 10, 12, 10], [13, 12, 13, 12, 13, 12], SIZES, "calm")
    f.finish(bounce=False)
    return f


def chime(i):
    """Three drawings of the rising chime: the shards draw in and point at the heart, which flashes rose."""
    f = Frame(W, H, MID)
    r = (11, 10, 9)[i]
    angles = [math.radians(30 + 60 * k + (0, 8, 15)[i]) for k in range(6)]
    sizes = [[(12, 2.8), (10, 2.4)], [(12, 2.6), (11, 2.4)], [(11, 2.6), (11, 2.6)]][i]
    cluster(f, (0, 1, 1)[i], angles, [r + 1] * 6, [r + 2] * 6, [sizes[k % 2] for k in range(6)], "chime")
    f.finish(bounce=False)
    return f


def fire(i):
    """Four drawings of the shot: the shards sweep back behind it and two close round the muzzle like a lens; the recoil kicks and settles."""
    f = Frame(W, H, MID)
    kick = (-1, -3, -2, -1)[i]
    spread = (0, 2, 1, 1)[i]
    for ang, ln, wd, role, dist in ((140, 12, 2.8, "clear", 11), (180, 11, 2.4, "lilac", 11), (220, 12, 2.8, "rose", 11), (100, 9, 2.2, "deep", 12), (262, 9, 2.2, "clear", 12)):
        a = math.radians(ang)
        shard(f, math.cos(a) * (dist + spread * 0.6) + kick, CY + math.sin(a) * (dist + spread * 0.6), a, ln, wd, role, True)
    core(f, kick, CY, "fire")
    shard(f, 9 + kick, CY + 8 + spread, math.radians(24), 11, 2.4, "lilac")
    shard(f, 9 + kick, CY - 8 - spread, math.radians(-24), 11, 2.4, "clear")
    f.finish(bounce=False)
    # the mouth of light at its right flank
    n = (3, 5, 4, 3)[i]
    mx = 9 + kick
    for dx in range(-n + 1, n):
        for du in range(-n + 1, n):
            d = abs(dx) + abs(du) + (abs(dx * du) > 0) * 1
            if d < n:
                f.dot(mx + dx, CY + du, "flash", 0 if d < 2 else 1)
    return f


def hit(i):
    """Two drawings struck: knocked back, the shards jolted out and askew in their places, the gem cracked across and its eyes screwed shut."""
    f = Frame(W, H, MID)
    angles = [math.radians(10 + 60 * k + (14, 34)[i] + (9, -11, 6, -8, 12, -6)[k]) for k in range(6)]
    radius = (11.5, 12.5)[i]
    items = [(math.sin(a) > 0.25, a, k) for k, a in enumerate(angles)]
    kick = (-2, -1)[i]
    for back, a, k in items:
        if back:
            shard(f, kick + math.cos(a) * radius, CY + math.sin(a) * radius, a + (0.35 if k % 2 else -0.35), *SIZES[k], SHARD_ROLES[k], True)
    core(f, kick, CY, "hurt")
    for back, a, k in items:
        if not back:
            shard(f, kick + math.cos(a) * radius, CY + math.sin(a) * radius, a + (0.35 if k % 2 else -0.35), *SIZES[k], SHARD_ROLES[k])
    f.finish(bounce=False)
    return f


FRAMES = ([("orbit%d" % i, (lambda i=i: orbit(i))) for i in range(6)] +
          [("chime%d" % i, (lambda i=i: chime(i))) for i in range(3)] +
          [("fire%d" % i, (lambda i=i: fire(i))) for i in range(4)] +
          [("hit%d" % i, (lambda i=i: hit(i))) for i in range(2)])
