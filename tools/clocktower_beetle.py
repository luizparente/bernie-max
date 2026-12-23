"""clocktower_beetle.py - the Cog Beetle: a brass beetle whose shell is a cogwheel. Facing right, feet on the bottom row."""
import math

from clocktower_kit import Art, GLINT, LIT, MID, SHADE, DEEP

W, H = 40, 33
MID_COL = 18            # the column the body is centred on


def shell(a, cx, cy, spin, lift=0, tilt=0):
    """The shell is a cogwheel: five square teeth with wide gaps between them, a raised rim, an engraved groove and spokes round a slotted hub, all turning with `spin` (degrees)."""
    cy -= lift
    R = 7.2
    teeth = set()
    for k in range(-2, 10):
        ang = (k * 45.0 + spin + tilt) % 360.0
        a180 = ang if ang < 270 else ang - 360
        if not (-6.0 <= a180 <= 186.0):
            continue
        r = math.radians(ang)
        ux, uy = math.cos(r), -math.sin(r)
        nx, ny = -uy, ux
        inner, outer, half, tip = R - 0.8, R + 3.3, 2.1, 1.45
        pts = [(cx + ux * inner + nx * half, cy + uy * inner + ny * half), (cx + ux * outer + nx * tip, cy + uy * outer + ny * tip),
               (cx + ux * outer - nx * tip, cy + uy * outer - ny * tip), (cx + ux * inner - nx * half, cy + uy * inner - ny * half)]
        teeth |= a.poly(pts)
    teeth = {p for p in teeth if p[1] < cy + 2}
    wheel = {p for p in a.ellipse(cx, cy, R, R) if p[1] < cy + 3}
    a.part(teeth, "shell", contour=False)
    a.part(wheel, "shell", contour=False)
    # the wheel: a sunk face inside the rim, crossed by four raised spokes that turn
    turn = math.radians(spin * 2.0 + 45 + tilt)
    face = {(x, y) for x, y in wheel if math.hypot(x + 0.5 - cx, y + 0.5 - cy) <= 5.0}
    for x, y in face:
        u, v = x + 0.5 - cx, cy - (y + 0.5)
        a.cells[(x, y)] = ("shell", DEEP if (-u - v) < -2.2 else SHADE)
        if (-u - v) > 3.4:
            a.cells[(x, y)] = ("shell", MID)
    for k in range(4):
        ang = turn + k * math.pi / 2.0
        ux, uy = math.cos(ang), -math.sin(ang)
        for x, y in face:
            u, v = x + 0.5 - cx, y + 0.5 - cy
            along, across = u * ux + v * uy, -u * uy + v * ux
            if along > 0 and abs(across) <= 0.75:
                a.cells[(x, y)] = ("shell", LIT)
    a.part(a.ellipse(cx, cy, 2.0, 2.0), "steel")
    ang = math.radians(spin * 2.0 + 25)
    a.line([(cx - math.cos(ang) * 1.3, cy + math.sin(ang) * 1.3), (cx + math.cos(ang) * 1.0, cy - math.sin(ang) * 1.0)], "steel", DEEP)
    a.px(cx, cy - 2, "steel", GLINT)
    for p in ((cx + 2, cy - 7), (cx + 3, cy - 7), (cx + 4, cy - 6), (cx + 5, cy - 5)):
        a.px(p[0], p[1], "shell", GLINT)
    # the lower edge of the wheel: a groove above a rounded, riveted rim, verdigris running off it
    for x in range(int(cx - 7), int(cx + 7)):
        a.px(x, cy + 3, "shell", DEEP if x < cx + 3 else SHADE)
        a.px(x, cy + 4, "shell", LIT if x > cx - 2 else MID)
    for x in range(int(cx - 6), int(cx + 5)):
        a.px(x, cy + 5, "shell", SHADE)
    for i, x in enumerate((-5, -1, 3)):
        a.px(cx + x, cy + 4, "shell", GLINT)
    patina = [(cx - 7, cy + 4), (cx - 6, cy + 4), (cx - 6, cy + 5), (cx - 5, cy + 5), (cx + 1, cy + 5), (cx - 7, cy + 0), (cx - 7, cy + 1), (cx - 6, cy + 1), (cx - 6, cy + 2), (cx + 5, cy + 1)]
    a.recolour({(int(x), int(y)) for x, y in patina}, "verdigris")


KEY_FACE = [".LL...LL.",
            "Lg.L.Lg.M",
            "L..LMM..M",
            ".MM.MS.SS",
            "....MS...",
            "....LS..."]
KEY_EDGE = [".gL.",
            "gLMS",
            "LMMS",
            ".MS.",
            ".LS.",
            ".LS."]
KEY_TONES = {"g": GLINT, "L": LIT, "M": MID, "S": SHADE}


def key(a, x, y, wide):
    """The silver wind-up key standing up out of the back of the shell, hand pixelled: its butterfly bow seen face on or (as it turns) edge on, and a short shaft down into the shell."""
    art = KEY_FACE if wide else KEY_EDGE
    ox = int(x) - 4 if wide else int(x) - 1
    for r, row in enumerate(art):
        for c, ch in enumerate(row):
            if ch != ".":
                a.px(ox + c, y + r, "steel", KEY_TONES[ch])
    for i in range(3):
        a.px(x + 1 + i // 2 if wide else x + 1 + i // 2, y + len(art) + i, "steel", LIT)
        a.px(x + 2 + i // 2 if wide else x + 2 + i // 2, y + len(art) + i, "steel", DEEP)


def spring_leg(a, hip, knee, foot, far=False, claw=1):
    """A spring-loaded insect leg: a steel coil from under the shell out and up to a high brass knee, then a pointed bronze shin down to a steel toe."""
    d = 1 if far else 0
    hx, hy = hip
    kx, ky = knee
    fx, fy = foot
    for i, (x, y) in enumerate(Art.line_px(hx, hy, kx, ky)):
        if i % 2 == 0:
            a.px(x, y - 1, "steel", LIT + d).px(x, y, "steel", SHADE + d)
        else:
            a.px(x, y, "steel", DEEP)
    for x, y in Art.line_px(kx, ky, fx, fy):
        a.px(x, y, "bronze", LIT + d)
        if not far:
            a.px(x - claw, y, "bronze", SHADE)
    a.part(a.rect(kx - (1 if claw > 0 else 0), ky - 1, kx + (1 if claw > 0 else 2), ky + 1), "brass", mode="bevel", contour=False, bias=d)
    a.px(fx, fy, "steel", MID + d).px(fx + claw, fy, "steel", LIT + d)


def head(a, hx, hy, eyes="open", jaws=0.6):
    """A dark bronze head thrust forward: a brass brow plate slanting down over a big jewelled ruby eye, two mandibles like the tips of clock hands."""
    a.part(a.ellipse(hx, hy, 4.8, 4.5), "umber")
    a.part(a.ellipse(hx + 2.6, hy + 1.4, 3.0, 2.6), "umber", contour=False)
    ex, ey = int(hx), int(hy - 1)
    if eyes in ("open", "flare"):
        a.dots([(ex, ey), (ex + 1, ey), (ex + 2, ey), (ex, ey + 1), (ex + 1, ey + 1), (ex + 2, ey + 1)], "ruby", MID)
        a.px(ex + 2, ey, "ruby", GLINT).px(ex, ey + 1, "ruby", SHADE).px(ex + 1, ey, "ruby", LIT)
        a.px(ex + 4, ey + 1, "ruby", LIT)
        if eyes == "flare":
            a.dots([(ex, ey), (ex + 1, ey + 1), (ex + 2, ey + 1), (ex + 3, ey + 1)], "ruby", LIT)
            a.dots([(ex - 1, ey + 1), (ex + 1, ey + 2)], "ruby", SHADE)
    elif eyes == "shut":
        a.dots([(ex - 1, ey), (ex, ey + 1), (ex + 1, ey + 1), (ex + 2, ey)], "ink", DEEP)
        a.dots([(ex, ey), (ex + 1, ey)], "brass", LIT)
    elif eyes == "dizzy":
        a.dots([(ex - 1, ey - 1), (ex + 1, ey + 1), (ex + 1, ey - 1), (ex - 1, ey + 1), (ex, ey)], "cream", LIT)
    a.line([(ex - 2, ey - 3), (ex + 1, ey - 2), (ex + 3, ey - 1)], "brass", LIT)
    a.line([(ex - 2, ey - 2), (ex + 1, ey - 1), (ex + 3, ey)], "ink", DEEP)
    a.px(ex - 2, ey - 3, "brass", GLINT)
    # the mandibles: two curved prongs, a pincer that opens with `jaws`
    gap = jaws * 1.8
    mx, my = hx + 3.5, hy + 2.0
    a.line([(mx, my - 0.5 - gap * 0.3), (mx + 2.0, my - 1.0 - gap * 0.7), (mx + 4.0, my + 0.6 - gap * 0.4)], "steel", LIT)
    a.line([(mx, my - 0.5 - gap * 0.3 + 1), (mx + 2.0, my - 1.0 - gap * 0.7 + 1)], "steel", SHADE)
    a.line([(mx - 1.5, my + 2.0), (mx + 1.0, my + 3.0 + gap * 0.6), (mx + 3.2, my + 2.0 + gap * 0.3)], "steel", MID)
    a.px(mx + 4.0, my + 0.6 - gap * 0.4, "steel", GLINT).px(mx + 3.2, my + 2.0 + gap * 0.3, "steel", GLINT)


def antenna(a, x0, y0, x1, y1, phase=0):
    """A thin feeler sprung from the brow with a brass bead."""
    for i, (x, y) in enumerate(Art.line_px(x0, y0, x1, y1)):
        a.px(x, y, "steel", LIT if (i + phase) % 2 == 0 else SHADE)
    a.dots([(x1, y1 - 1), (x1 + 1, y1 - 1), (x1, y1), (x1 + 1, y1)], "brass", LIT)
    a.px(x1 + 1, y1 - 1, "brass", GLINT).px(x1, y1, "brass", SHADE)


def beetle(spin=0.0, legs=None, bob=0, head_dx=0, head_dy=0, eyes="open", jaws=0.55, key_wide=True, ant=0, lift=0, tilt=0, spread=0, pitch=0, ant_back=0):
    """legs: six (dx, lift) for near front, near mid, near back, far front, far mid, far back."""
    legs = legs or [(0, 0)] * 6
    a = Art(W, H)
    ground = H - 1
    cx, cy = MID_COL - 1.0, H - 12.0 + bob
    belly_y = cy + 5.0

    def rise(x, y):
        """Rearing: the point swung up about the hind hip by `pitch` degrees."""
        t = math.radians(pitch)
        px, py = cx - 5.0, belly_y
        u, v = x - px, py - y
        return px + u * math.cos(t) - v * math.sin(t), py - (u * math.sin(t) + v * math.cos(t))

    hips = [rise(cx + 4, belly_y), rise(cx + 0, belly_y), (cx - 4, belly_y)]
    hips_far = [rise(cx + 6, belly_y - 1), rise(cx + 2, belly_y - 1), (cx - 2, belly_y - 1)]
    out = [7.0, 0.0, -7.0]
    for i in (3, 4, 5):
        hip = hips_far[i - 3]
        dx, up = legs[i]
        ox = out[i - 3] * 0.8 + (1 if i == 4 else 0) * 1.0
        sx = ox + (1 if ox > 0 else -1) * spread
        knee = (hip[0] + sx * 0.7 + dx * 0.5, hip[1] - 2 - up * 0.5)
        foot = (hip[0] + sx + dx, ground - 1 - up)
        spring_leg(a, hip, knee, foot, far=True, claw=1 if i < 5 else -1)
    for p, (m, t) in list(a.cells.items()):
        a.cells[p] = (m, min(4, t + 1))
    hx, hy = rise(cx + 10.5 + head_dx, cy + 1.5 + head_dy)
    ex, ey = rise(cx + 11.5 + head_dx, cy - 2.0 + head_dy)
    antenna(a, int(round(ex)), int(round(ey)), int(round(ex)) + 2 - ant_back - pitch // 12, int(round(ey)) - 4 + ant_back // 2, ant)
    kx, ky = rise(cx - 5.0, cy - 4.0)
    key(a, kx - 4, ky - 6 - lift, key_wide)
    ux, uy = rise(cx + 1, belly_y + 0.5)
    a.part(a.ellipse(ux, uy, 5.5, 1.6 + pitch / 14.0), "umber", contour=False)
    sx0, sy0 = rise(cx, cy)
    shell(a, sx0, sy0, spin, lift=lift, tilt=tilt + pitch)
    head(a, hx, hy, eyes, jaws)
    for i in (2, 1, 0):
        hip = hips[i]
        dx, up = legs[i]
        ox = out[i]
        sx = ox + (1 if ox > 0 else (-1 if ox < 0 else 0)) * spread
        knee = (hip[0] + sx * 0.72 + dx * 0.5 + (1 if i == 1 else 0), hip[1] - 2 - up * 0.6 + (3 if i == 1 else 0))
        foot = (hip[0] + sx + dx + (2 if i == 1 else 0), ground - up)
        spring_leg(a, hip, knee, foot, far=False, claw=1 if i < 2 else -1)
    return a


def crawl(i):
    """Six frames of the tripod gait; the cog shell turns one tooth over them and the key turns."""
    t = i / 6.0 * 2 * math.pi
    legs = []
    for phase in (0.0, math.pi, 0.0, math.pi, 0.0, math.pi):
        dx = int(round(2.2 * math.cos(t + phase)))
        up = int(round(max(0.0, -math.sin(t + phase)) * 2.4))
        legs.append((dx, up))
    return beetle(spin=i * 5.0, legs=legs, bob=1 if i in (1, 4) else 0, key_wide=i % 2 == 0, ant=i)


def frames():
    out = [("crawl_%d" % i, crawl(i)) for i in range(6)]
    # riding a gear rim: clinging with the legs thrown wide, low to the teeth, the shell spinning, antennae swept back
    for i in range(4):
        clamp = [(1, 0), (0, 0), (-1, 0), (1, 0), (0, 0), (-1, 0)]
        if i % 2:
            clamp = [(0, 0), (1, 0), (0, 0), (0, 0), (-1, 0), (0, 0)]
        out.append(("ride_%d" % i, beetle(spin=i * 7.5, legs=clamp, bob=1, spread=1, eyes="open", jaws=0.2, key_wide=i % 2 == 0, ant=i, ant_back=2, head_dy=1)))
    # the idle tick: the head cocks, a leg taps, the key gives one click
    out.append(("idle_0", beetle(spin=0, jaws=0.4)))
    out.append(("idle_1", beetle(spin=4, head_dy=-1, jaws=0.9, key_wide=False, ant=2, legs=[(1, 2), (0, 0), (0, 0), (0, 0), (0, 0), (0, 0)])))
    out.append(("idle_2", beetle(spin=8, head_dy=1, jaws=0.0, ant=1)))
    # the warning: it rears right up on its hind legs, jaws wide, eyes flaring, the forelegs clawing the air; then it slams down forward and nips
    out.append(("rear_0", beetle(spin=12, pitch=20, eyes="flare", jaws=1.0, key_wide=False, ant_back=1, legs=[(5, 7), (3, 3), (-1, 0), (4, 8), (1, 1), (0, 0)])))
    out.append(("rear_1", beetle(spin=22, pitch=38, eyes="flare", jaws=1.7, ant=2, ant_back=2, legs=[(7, 11), (5, 7), (-1, 0), (6, 14), (2, 5), (0, 0)])))
    out.append(("nip", beetle(spin=30, head_dx=3, head_dy=2, pitch=-7, eyes="flare", jaws=0.0, key_wide=False, ant_back=3, legs=[(3, 0), (1, 0), (-1, 0), (3, 0), (0, 0), (-1, 0)])))
    # struck: the shell jolts up off its springs, the eyes cross out, every leg splays
    out.append(("hit_0", beetle(spin=15, lift=2, head_dx=-1, head_dy=-1, eyes="shut", jaws=1.3, ant_back=2, spread=1, key_wide=False, legs=[(1, 3), (0, 1), (-1, 2), (1, 2), (0, 2), (-1, 1)])))
    out.append(("hit_1", beetle(spin=45, lift=3, head_dx=-1, eyes="dizzy", jaws=0.9, ant=2, ant_back=3, spread=2, legs=[(2, 1), (0, 0), (-2, 1), (1, 0), (0, 0), (-1, 0)])))
    return out
