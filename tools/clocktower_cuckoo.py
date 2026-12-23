"""clocktower_cuckoo.py - the Cuckoo Sentry, a carved and painted wooden bird with a wind-up key, and the little clock door it comes out of. The bird faces right.
Every pose is composed afresh: a pitched body is its own drawing (the shapes' points are turned BEFORE they are pixelled, never the picture after)."""
import math

from clocktower_kit import Art, GLINT, LIT, MID, SHADE, DEEP

W, H = 54, 52
CX, CY = 25.0, 26.0         # the bird's middle: where it is placed in the game


class Turn:
    """Turns points about the bird's middle by `pitch` degrees (positive: nose down)."""

    def __init__(self, pitch, dx=0.0, dy=0.0):
        self.c, self.s = math.cos(math.radians(pitch)), math.sin(math.radians(pitch))
        self.dx, self.dy = dx, dy

    def __call__(self, x, y):
        return (CX + x * self.c - y * self.s + self.dx, CY + x * self.s + y * self.c + self.dy)

    def pts(self, lst):
        return [self(x, y) for x, y in lst]


def feather(a, T, sx, sy, ang, length, width, mat, tip="cream"):
    """One painted wooden slat of a wing or tail: a long rounded blade from (sx, sy) at `ang` degrees (180 straight back, 90 up is negative y), a painted tip."""
    r = math.radians(ang)
    ux, uy = math.cos(r), -math.sin(r)
    nx, ny = -uy, ux
    base = width * 0.75
    pts = [(sx + nx * base / 2, sy + ny * base / 2),
           (sx + ux * length * 0.72 + nx * width / 2, sy + uy * length * 0.72 + ny * width / 2),
           (sx + ux * length + nx * width * 0.1, sy + uy * length + ny * width * 0.1),
           (sx + ux * length * 0.82 - nx * width / 2, sy + uy * length * 0.82 - ny * width / 2),
           (sx - nx * base / 2, sy - ny * base / 2)]
    blade = a.poly(T.pts(pts))
    a.part(blade, mat)
    cap = a.ellipse(*T(sx + ux * length * 0.86, sy + uy * length * 0.86), width * 0.55, width * 0.55)
    a.recolour(blade & cap, tip)
    a.line([T(sx + ux * 2.0, sy + uy * 2.0), T(sx + ux * length * 0.62, sy + uy * length * 0.62)], mat, SHADE, only_on=True)


def wing(a, T, lift, far=False, span=1.0):
    """The wooden wing on its brass pin, carved as one broad blade with a scalloped edge of painted slats. `lift` is the way it points (90 straight up, 180 straight back, 255 down and
    back): oak coverts at the root, a teal field, a gold bead, a crimson band, then cream slat tips cut apart by dark kerfs."""
    px_, py_ = (-2.0, -1.2) if not far else (1.0, -3.0)
    r = math.radians(lift)
    ux, uy = math.cos(r), -math.sin(r)
    side = math.radians(lift + 90 if lift <= 200 else lift - 90)
    vx, vy = math.cos(side), -math.sin(side)
    L = 18.5 * span * (0.86 if far else 1.0)

    def at(s, t):
        return (px_ + ux * s + vx * t, py_ + uy * s + vy * t)

    outline = [at(-1.5, -2.0), at(L * 0.45, -2.8), at(L * 0.86, -2.0), at(L + 0.5, 0.2),
               at(L * 0.95, 2.6), at(L * 0.85, 1.9), at(L * 0.82, 5.0), at(L * 0.69, 4.0), at(L * 0.63, 7.0), at(L * 0.50, 5.8), at(L * 0.42, 8.0),
               at(L * 0.26, 6.6), at(L * 0.10, 6.2), at(-1.5, 3.2)]
    blade = a.poly(T.pts(outline))
    a.part(blade, "teal")
    tux, tuy = ux * T.c - uy * T.s, ux * T.s + uy * T.c
    ox, oy = T(px_, py_)
    for x, y in blade:
        s_ = (x + 0.5 - ox) * tux + (y + 0.5 - oy) * tuy
        if s_ > L * 0.72:
            a.recolour({(x, y)}, "cream")
        elif s_ > L * 0.52:
            a.recolour({(x, y)}, "crimson")
        elif s_ > L * 0.46:
            a.recolour({(x, y)}, "gold", -1)
        elif s_ < L * 0.22:
            a.recolour({(x, y)}, "oak")
    for s0, s1, t1 in ((L * 0.62, L * 0.84, 5.0), (L * 0.44, L * 0.63, 7.0), (L * 0.24, L * 0.42, 7.6), (L * 0.76, L * 0.95, 2.4)):
        a.line([T(*at(s0, 0.8)), T(*at(s1, t1 - 0.6))], "ink", SHADE, only_on=True)
    a.line([T(*at(0.5, -1.6)), T(*at(L * 0.5, -2.0)), T(*at(L * 0.9, -1.0))], "oak", GLINT, only_on=True)            # the leading edge, a bright bead of bare wood
    if not far:
        a.part(a.ellipse(*T(px_ + 0.6, py_ + 0.6), 2.2, 2.2), "brass", contour=False)
        a.px(*T(px_ + 1.0, py_ - 0.2), "brass", GLINT)
        a.px(*T(px_ + 0.2, py_ + 1.0), "brass", DEEP)


def tail(a, T, wag):
    """A little coil spring and a fan of three painted slats that wags on it."""
    base = (-9.0, 0.5)
    end = (-12.5, -0.5 + wag * 0.3)
    for i in range(5):
        u = i / 4.0
        x = base[0] + (end[0] - base[0]) * u
        y = base[1] + (end[1] - base[1]) * u + (1.2 if i % 2 else -1.2)
        a.px(*T(x, y), "steel", LIT if i % 2 == 0 else SHADE)
        a.px(*T(x, y + 1), "steel", MID)
    for off, mat, ln in ((28, "teal", 7.5), (2, "crimson", 8.5), (-26, "walnut", 7.5)):
        feather(a, T, end[0] + 0.5, end[1] + 0.2, 180 - off - wag * 4.0, ln, 3.4, mat)


def key(a, T, turn):
    """The brass wind-up key in its back: a shaft and a two-eared bow, face on (turn 0), three-quarter (1) or edge on (2)."""
    for i in range(4):
        a.px(*T(-4.5 - i * 0.6, -4.5 - i * 1.2), "brass", LIT)
        a.px(*T(-3.5 - i * 0.6, -4.5 - i * 1.2), "brass", SHADE)
    top = (-7.0, -10.0)
    if turn == 2:
        a.part(a.ellipse(*T(top[0], top[1]), 1.5, 3.2, -25), "brass", contour=False)
        a.px(*T(top[0] + 0.5, top[1] - 2), "brass", GLINT)
        return
    k = 1.0 if turn == 0 else 0.7
    for ox, oy in ((-2.7 * k, 0.9), (2.3 * k, -1.3)):
        p = T(top[0] + ox, top[1] + oy)
        a.part(a.ellipse(p[0], p[1], 2.5 * k + 0.4, 2.5), "brass", contour=False)
        a.px(p[0], p[1], "ink", DEEP)
        a.px(p[0] + 1, p[1] - 2, "brass", GLINT)
    a.part(a.ellipse(*T(top[0], top[1] + 0.6), 1.3, 1.3), "gold", contour=False)


def head(a, T, hx, hy, beak=0.0, eye="open"):
    """A big carved head: a crest of three painted slats, a cream face, a glassy red eye under a carved frowning brow, the red beak (`beak` 0 shut .. 1 crowing)."""
    for ang, ln, mat in ((128, 6.5, "crimson"), (105, 7.0, "crimson"), (150, 5.5, "teal")):
        feather(a, T, hx - 0.5, hy - 3.0, ang, ln, 2.8, mat, "gold")
    a.part(a.ellipse(*T(hx, hy), 6.0, 5.7), "oak")
    face = a.ellipse(*T(hx + 1.6, hy - 0.2), 3.3, 3.2)
    a.recolour(face & set(a.cells), "cream")
    a.line([T(hx - 3.5, hy + 0.5), T(hx - 2.0, hy + 2.8), T(hx + 0.5, hy + 3.8)], "oak", SHADE, only_on=True)     # a carved cheek groove
    a.line([T(hx - 4.2, hy - 1.0), T(hx - 3.0, hy - 3.2)], "oak", LIT, only_on=True)
    ex, ey = T(hx + 1.6, hy - 0.8)
    ex, ey = int(ex), int(ey)
    if eye == "open":
        a.dots([(ex - 2, ey), (ex - 1, ey), (ex, ey), (ex + 1, ey), (ex + 2, ey), (ex - 2, ey + 1), (ex + 2, ey + 1), (ex - 1, ey + 2), (ex, ey + 2), (ex + 1, ey + 2)], "ink", DEEP)
        a.dots([(ex - 1, ey), (ex, ey), (ex + 1, ey), (ex - 1, ey + 1), (ex, ey + 1), (ex + 1, ey + 1)], "ruby", MID)
        a.dots([(ex, ey), (ex + 1, ey)], "ruby", LIT)
        a.px(ex + 1, ey, "ruby", GLINT).px(ex - 1, ey + 1, "ruby", SHADE)
        a.line([(ex - 3, ey - 3), (ex - 1, ey - 2), (ex + 3, ey)], "walnut", DEEP)                     # the carved brow, slanting hard over it
        a.line([(ex - 3, ey - 2), (ex - 1, ey - 1), (ex + 1, ey - 0.2)], "walnut", SHADE)
        a.line([(ex - 3, ey - 4), (ex - 1, ey - 3), (ex + 3, ey - 1)], "oak", LIT)
    elif eye == "dizzy":
        a.dots([(ex - 1, ey - 1), (ex + 1, ey + 1), (ex + 1, ey - 1), (ex - 1, ey + 1), (ex, ey)], "ink", DEEP)
    # the beak: an upper hook and a lower jaw that drops
    g = beak * 3.2
    upper = [(hx + 4.0, hy - 1.8 - g * 0.25), (hx + 8.6, hy - 0.6 - g * 0.45), (hx + 11.2, hy + 1.2 - g * 0.5), (hx + 10.2, hy + 2.4 - g * 0.5),
             (hx + 9.2, hy + 1.3 - g * 0.4), (hx + 4.2, hy + 1.4)]
    lower = [(hx + 3.8, hy + 1.6), (hx + 8.8, hy + 1.8 + g * 0.7), (hx + 8.2, hy + 3.0 + g * 0.7), (hx + 3.0, hy + 3.4 + g * 0.2)]
    if beak > 0.2:
        a.part(a.poly(T.pts([(hx + 3.6, hy + 0.6), (hx + 8.0, hy + 0.6 - g * 0.3), (hx + 7.6, hy + 2.0 + g * 0.6), (hx + 3.6, hy + 2.6)])), "ink", mode="flat", bias=1, contour=False)
    a.part(a.poly(T.pts(lower)), "crimson", bias=1)
    a.part(a.poly(T.pts(upper)), "crimson")
    a.px(*T(hx + 6.0, hy - 1.2 - g * 0.35), "crimson", GLINT)
    a.px(*T(hx + 7.0, hy - 0.9 - g * 0.38), "crimson", GLINT)
    a.px(*T(hx + 5.0, hy - 0.4 - g * 0.2), "crimson", DEEP)                                               # a nostril


def body(a, T, breast=True):
    """A turned wooden teardrop with carved grooves, a cream breast painted with a row of chevrons."""
    a.part(a.ellipse(*T(-1.5, 1.0), 9.6, 6.6, math.degrees(math.atan2(T.s, T.c))), "oak")
    if breast:
        bib = a.ellipse(*T(3.4, 2.4), 5.0, 4.2)
        a.recolour(bib & set(a.cells), "cream")
        for i, mat in enumerate(("crimson", "teal", "crimson")):
            x = 1.6 + i * 2.1
            y = 1.4 + i * 0.3
            a.line([T(x - 1.0, y), T(x, y + 1.4), T(x + 1.0, y)], mat, MID, only_on=True)
            a.line([T(x - 1.0, y + 2.4), T(x, y + 3.6), T(x + 1.0, y + 2.4)], mat, LIT, only_on=True)
    a.line([T(-7.5, -1.0), T(-4.0, -3.6), T(-0.5, -4.6)], "oak", LIT, only_on=True)                      # carved grain
    a.line([T(-8.0, 2.0), T(-5.0, 3.8), T(-1.5, 4.6)], "oak", DEEP, only_on=True)
    a.line([T(-6.5, 0.2), T(-3.5, 1.8)], "oak", SHADE, only_on=True)


def feet(a, T, grip=False):
    for x in (-1.0, 3.0):
        a.line([T(x, 6.0), T(x + 0.5, 7.8 if grip else 7.0)], "brass", MID)
        a.px(*T(x - 0.5, 8.0 if grip else 7.6), "brass", SHADE)
        a.px(*T(x + 1.6, 8.0 if grip else 7.6), "brass", LIT)


def cuckoo(pitch=0.0, lift=100.0, beak=0.0, eye="open", wag=0, turn=0, far_lift=None, dx=0.0, dy=0.0, grip=False, folded=False, spread=1.0):
    """Three layers, back to front: the far wing, the bird, the near wing (the game inks a line where each passes over the one behind)."""
    far, a, near = Art(W, H), Art(W, H), Art(W, H)
    T = Turn(pitch, dx, dy)
    if not folded:
        wing(far, T, lift - 20 if far_lift is None else far_lift, far=True, span=spread)
        for p, (m, t) in list(far.cells.items()):
            far.cells[p] = (m, min(4, t + 1))
    tail(a, T, wag)
    key(a, T, turn)
    feet(a, T, grip)
    body(a, T)
    head(a, T, 8.5, -5.5, beak, eye)
    if folded:
        wing(near, T, 188, span=0.74)
    else:
        wing(near, T, lift, span=spread)
    jx, jy = T(-2.0, -1.2)                                      # the pin the wing swings on: the line round the wing stays open there
    near.joint = (int(jx), int(jy), 3)
    return [far, a, near]


def frames():
    out = []
    # the dive's flap cycle, pitching down into the room and pulling up
    for i, (pitch, lift, wag, beak) in enumerate(((6, 112, 2, 0.6), (20, 138, 1, 0.4), (32, 172, -1, 0.2), (30, 206, -2, 0.2), (12, 244, -1, 0.4), (-12, 150, 1, 0.3))):
        out.append(("dive_%d" % i, cuckoo(pitch=pitch, lift=lift, wag=wag, beak=beak, turn=i % 3)))
    out.append(("launch", cuckoo(pitch=-8, lift=112, beak=1.0, wag=3, spread=1.2)))
    out.append(("home_0", cuckoo(pitch=-18, lift=125, beak=0.0, wag=-2, turn=1)))
    out.append(("home_1", cuckoo(pitch=-12, lift=215, beak=0.0, wag=1, turn=2)))
    # perched in its doorway: a clack of the beak and a wag
    out.append(("perch_0", cuckoo(folded=True, grip=True, wag=1, beak=0.0)))
    out.append(("perch_1", cuckoo(folded=True, grip=True, wag=-2, beak=1.0, turn=2, dy=-1)))
    out.append(("flap", cuckoo(grip=True, lift=118, beak=0.9, wag=2, turn=1, spread=1.15)))
    # struck: knocked over backwards, slats splayed
    out.append(("hit_0", cuckoo(pitch=-32, lift=80, far_lift=235, beak=1.0, eye="dizzy", wag=4, turn=2, spread=1.45, dy=1)))
    out.append(("hit_1", cuckoo(pitch=-48, lift=225, far_lift=95, beak=0.7, eye="dizzy", wag=-4, turn=1, spread=1.5, dy=1)))
    return out


# ------------------------------------------------------------------------ the clock door
DW, DH = 40, 46


def door(state):
    """The carved clock house on its bracket: a shingled gable with a little clock face, an arched doorway. state: 0 shut, 1 ajar (two red eyes in the dark), 2 flung open."""
    a = Art(DW, DH)
    cx = DW / 2.0
    # the bracket under it, a carved scroll fixed to the wall
    a.part(a.poly([(cx - 9, 38), (cx + 9, 38), (cx + 4, 43), (cx, 45.5), (cx - 4, 43)]), "walnut")
    a.line([(cx - 5, 40), (cx - 1, 43)], "walnut", LIT, only_on=True)
    a.line([(cx + 5, 40), (cx + 1, 43)], "walnut", DEEP, only_on=True)
    a.part(a.ellipse(cx, 41, 2.0, 2.0), "brass", contour=False)
    # the body of the house
    a.part(a.rect(cx - 13, 14, cx + 13, 38), "walnut", mode="bevel")
    for x in (cx - 11, cx + 9):
        a.part(a.rect(x, 16, x + 2, 36), "chestnut", mode="bevel")
        a.px(x, 18, "brass", GLINT).px(x + 1, 33, "brass", LIT)
    a.part(a.rect(cx - 15, 36, cx + 15, 39), "umber", mode="bevel")
    for x in range(int(cx - 13), int(cx + 14), 3):
        a.px(x, 37, "walnut", LIT)
    # the roof: two shingled slopes with carved bargeboards and a finial
    roof = a.poly([(cx - 19, 17), (cx, 1), (cx + 19, 17), (cx + 15, 19), (cx, 7), (cx - 15, 19)])
    under = a.poly([(cx - 15, 19), (cx, 7), (cx + 15, 19)])
    a.part(under, "umber", mode="flat")
    a.part(roof, "chestnut")
    for row in range(3, 17, 3):
        for x in range(1, DW - 1, 4):
            p = (x + (row // 3) % 2 * 2, row)
            if p in roof:
                a.px(p[0], p[1], "chestnut", DEEP)
                if (p[0] + 1, p[1]) in roof:
                    a.px(p[0] + 1, p[1], "chestnut", SHADE)
    a.line([(cx - 18, 16), (cx - 1, 2)], "chestnut", LIT, only_on=True)
    a.line([(cx + 1, 2), (cx + 18, 16)], "chestnut", GLINT, only_on=True)
    for side in (-1, 1):                                    # carved oak leaves at the eaves
        a.part(a.ellipse(cx + side * 16.5, 18.5, 3.2, 2.2, side * 25), "verdigris", bias=1)
        a.line([(cx + side * 14.5, 17.5), (cx + side * 19, 19.5)], "verdigris", LIT, only_on=True)
    a.part(a.ellipse(cx, 2.6, 2.4, 2.4), "brass")
    a.px(cx + 1, 1, "brass", GLINT)
    # the little clock face in the gable
    a.part(a.ellipse(cx, 12.5, 5.6, 5.6), "brass")
    a.part(a.ellipse(cx, 12.5, 4.3, 4.3), "cream")
    for dx_, dy_ in ((0, -3.6), (3.4, 0), (0, 3.4), (-3.6, 0)):
        a.px(cx + dx_ - 0.5, 12.5 + dy_ - 0.5, "ink", MID)
    a.line([(cx, 12), (cx - 1, 9.5)], "blued", MID)          # five to twelve: midnight never comes
    a.line([(cx, 12), (cx + 0, 9)], "blued", SHADE)
    a.px(cx - 0.5, 12, "ruby", MID)
    # the doorway: a brass arch and the dark
    arch = a.rect(cx - 8, 24, cx + 8, 36) | a.ellipse(cx, 25, 8.0, 6.0)
    arch = {p for p in arch if p[1] < 36}
    a.part(arch, "brass")
    hole = a.rect(cx - 7, 25, cx + 7, 36) | a.ellipse(cx, 25.5, 7.0, 5.0)
    hole = {p for p in hole if p[1] < 36}
    a.part(hole, "ink", mode="flat", bias=2, contour=False)
    if state == 0:
        for side in (-1, 1):                                # two shut leaves with iron strap hinges
            leaf = {p for p in hole if (p[0] + 0.5 - cx) * side > 0}
            a.part(leaf, "chestnut", contour=False)
            for x, y in leaf:
                if (x - int(cx)) % 3 == 0:
                    a.px(x, y, "chestnut", SHADE)
            for y in (26, 33):
                for i in range(4):
                    a.px(cx + side * (6.5 - i) - 0.5, y, "iron", LIT if i == 0 else MID)
            a.px(cx + side * 1.6 - 0.5, 30, "gold", GLINT)
        a.line([(cx - 0.5, 21), (cx - 0.5, 35)], "ink", MID, only_on=True)
    else:
        if state == 1:
            for x in (-4, -3, 2, 3):
                a.px(cx + x, 27, "ruby", MID if x in (-3, 2) else LIT)
            a.line([(cx - 5, 25), (cx - 2, 26)], "umber", DEEP)
            a.line([(cx + 1, 26), (cx + 4, 25)], "umber", DEEP)
        w = 3.0 if state == 2 else 5.0
        for side in (-1, 1):                                 # the leaves swung out: seen nearly edge on when flung wide
            x0 = cx + side * 8.0
            x1 = x0 + side * w if state == 2 else cx + side * (8.0 - w)
            leaf = a.poly([(x0, 23.5), (x1, 25.0), (x1, 36.5), (x0, 35.5)])
            a.part(leaf, "chestnut", bias=0 if side > 0 else 1)
            a.line([(x0, 26), (x1, 27)], "iron", MID, only_on=True)
            a.line([(x0, 33), (x1, 34)], "iron", MID, only_on=True)
            a.px((x0 + x1) / 2, 30, "gold", LIT)
    # the sill, and the perch that the spring pushes out
    a.part(a.rect(cx - 10, 35, cx + 10, 37), "brass", mode="bevel")
    if state == 2:
        for i in range(7):
            a.px(cx - 3 + i, 34 + (i % 2), "steel", LIT if i % 2 == 0 else SHADE)
        a.part(a.rect(cx - 5, 36, cx + 8, 38), "gold", mode="bevel")
    return a


def door_frames():
    return [("shut", door(0)), ("ajar", door(1)), ("open", door(2))]
