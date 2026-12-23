"""clocktower_gargoyle.py - the Chime Gargoyle: a weathered stone gargoyle with chipped, moss-cracked wings, a dented brass bell strapped to its back and a heavy clapper-hammer. Faces right.

Six layers back to front (the game inks a line where each passes over the one behind): far limbs and far wing, the near wing, the bell, the body, the head, the near arm with the hammer."""
import math

from clocktower_kit import Art, GLINT, LIT, MID, SHADE, DEEP

W, H = 102, 82
DX, DY = 4, 6             # the poses were composed on a 96x76 card
MID_COL = 50            # the column of the hips: where it is placed


def speckle(a, seed, mat="stone"):
    """Pitted weathering: a scatter of one-tone darker and lighter pits over the stone, fixed by the pixel (it does not crawl)."""
    for (x, y), (m, t) in list(a.cells.items()):
        if m != mat:
            continue
        h = ((x * 73856093) ^ (y * 19349663) ^ (seed * 83492791)) % 97
        if h < 5 and t < DEEP:
            a.cells[(x, y)] = (m, t + 1)
        elif h < 7 and t > LIT:
            a.cells[(x, y)] = (m, t - 1)


def moss(a, pts, mat="stone"):
    for cx, cy, r in pts:
        blob = a.ellipse(cx, cy, r, r * 0.7)
        for p in blob:
            if p in a.cells and a.cells[p][0] == mat and ((p[0] * 7 + p[1] * 13) % 5) != 0:
                a.cells[p] = ("moss", max(0, a.cells[p][1] - (1 if (p[0] + p[1]) % 3 == 0 else 0)))


def crack(a, pts, mossy=True):
    """A crack running through the stone: a dark hair line with its lower lip catching the light, moss gathering in it."""
    for i in range(len(pts) - 1):
        for j, (x, y) in enumerate(Art.line_px(*pts[i], *pts[i + 1])):
            if (x, y) in a.cells:
                a.cells[(x, y)] = (a.cells[(x, y)][0], DEEP)
                if (x + 1, y) in a.cells and j % 2 == 0:
                    a.cells[(x + 1, y)] = (a.cells[(x + 1, y)][0], LIT)
                if mossy and j % 3 == 1 and (x, y + 1) in a.cells:
                    a.cells[(x, y + 1)] = ("moss", MID)


def wing(a, root, spread, far=False):
    """A stone bat wing: a thick arm of bone up to a clawed wrist, three fingers fanning back and down from it, dark membrane with deep scallops between, chipped, with a moss crack.
    `spread` 0 folded .. 1 flung wide."""
    rx, ry = root
    wrist = (rx - 9 - spread * 4, ry - 26 - spread * 4)
    tips = [(wrist[0] - 21 - spread * 5, wrist[1] + 7 - spread * 5), (wrist[0] - 20 - spread * 7, wrist[1] + 22 - spread * 6), (wrist[0] - 9 - spread * 9, wrist[1] + 33 - spread * 5)]
    foot = (rx - 2, ry + 9)

    def mid(p, q, pull):
        mx, my = (p[0] + q[0]) / 2.0, (p[1] + q[1]) / 2.0
        return (mx + (wrist[0] - mx) * pull, my + (wrist[1] - my) * pull)

    membrane = [(rx, ry - 2), wrist, tips[0], mid(tips[0], tips[1], 0.46), tips[1], mid(tips[1], tips[2], 0.50), tips[2], mid(tips[2], foot, 0.42), foot]
    skin = a.poly(membrane)
    bite = a.ellipse(mid(tips[0], tips[1], 0.20)[0] - 1.0, mid(tips[0], tips[1], 0.20)[1] - 1.0, 2.6, 2.6) | a.ellipse(tips[1][0] + 7.0, tips[1][1] + 1.0, 1.7, 1.7)
    skin -= bite
    a.part(skin, "membrane", mode="flat", contour=False, bias=1)
    # the skin catches the light along each finger's underside, then falls into shadow
    for t in tips:
        for k, tone in ((2, SHADE - 1), (3, SHADE - 1)):
            a.line([(wrist[0], wrist[1] + k), (t[0] + 1, t[1] + k)], "membrane", tone, only_on=True)
    for t in tips:
        a.line([(wrist[0], wrist[1] + 1), ((wrist[0] + t[0]) / 2.0 + 0.5, (wrist[1] + t[1]) / 2.0 - 1.5), (t[0], t[1] + 1)], "stone", SHADE, only_on=False)
        knee = ((wrist[0] + t[0]) / 2.0 + 0.5, (wrist[1] + t[1]) / 2.0 - 2.5)
        a.line([wrist, knee, t], "stone", LIT, only_on=False)
        a.px(t[0], t[1], "stone", GLINT)
    a.part(a.chain_of([(rx, ry), (rx - 9, ry - 13 - spread * 2), wrist], 4.0 if far else 6.0, 2.6 if far else 3.8), "stone")
    a.part(a.ellipse(wrist[0], wrist[1], 1.8 if far else 2.8, 1.8 if far else 2.8), "stone")
    if not far:
        a.part(a.poly([(wrist[0] - 1.0, wrist[1] - 1.5), (wrist[0] + 2.0, wrist[1] - 5.0), (wrist[0] + 6.5, wrist[1] - 4.0), (wrist[0] + 3.5, wrist[1] - 3.0), (wrist[0] + 2.0, wrist[1])]), "cream", contour=False)
    if not far:
        mx, my = int(wrist[0]), int(wrist[1])
        crack(a, [(mx - 7, my + 4), (mx - 11, my + 8), (mx - 9, my + 12), (mx - 14, my + 17)])
        crack(a, [(mx - 11, my + 8), (mx - 17, my + 9)])
        moss(a, [(mx - 12, my + 14, 4.2), (mx - 19, my + 4, 3.0)], "membrane")
        moss(a, [(wrist[0] - 1, wrist[1] + 1, 3.0), (rx - 8, ry - 13, 3.2)])
    speckle(a, 3 if far else 1)


def bell(a, cx, cy, tilt=0.0, flash=0, ring=0):
    """The dented brass bell, its crown loop, engraved bands, a verdigris weep and the clapper showing under the lip. (cx, cy) is its middle; `tilt` leans it (degrees)."""
    c, s = math.cos(math.radians(tilt)), math.sin(math.radians(tilt))

    def T(x, y):
        return (cx + x * c - y * s, cy + x * s + y * c)

    def P(lst):
        return [T(x, y) for x, y in lst]

    a.part(a.ellipse(*T(0.0, 11.5), 3.0, 3.0), "iron")                                             # the clapper, under the lip
    a.part(a.ellipse(*T(0.0, -12.5), 4.0, 3.6) - a.ellipse(*T(0.0, -12.5), 1.6, 1.4), "brass")    # the crown loop
    body = a.poly(P([(-4.5, -11), (4.5, -11), (7.2, -8), (8.0, -2), (9.4, 4), (12.6, 8.4), (-12.6, 8.4), (-9.4, 4), (-8.0, -2), (-7.2, -8)]))
    a.part(body, "brass")
    lip = a.poly(P([(-13.4, 7.6), (13.4, 7.6), (13.0, 10.4), (-13.0, 10.4)]))
    a.part(lip, "brass", mode="bevel")
    for yy, t in ((-7.0, SHADE), (-6.0, LIT), (3.0, SHADE), (4.0, LIT)):                            # two engraved hoops
        a.line(P([(-8.6, yy), (0, yy + 0.8), (8.6, yy)]), "brass", t, only_on=True)
    for i, x in enumerate((-6, -3, 0, 3, 6)):                                                      # Roman strokes between them
        a.line(P([(x, -3.6), (x, -0.4)]), "brass", DEEP, only_on=True)
        if i in (1, 3):
            a.line(P([(x - 1, -3.6), (x + 1, -0.4)]), "brass", DEEP, only_on=True)
    dent = a.ellipse(*T(-5.2, -1.5), 2.6, 3.0)                                                     # the dent: a shadow hollow with a bright lower rim
    a.shade(dent & body, 1)
    for p in dent & body:
        if (p[0], p[1] + 1) not in dent and (p[0], p[1] + 1) in body:
            a.cells[p] = ("brass", GLINT)
    for x, y0, y1 in ((5, 4.5, 8.0), (6, 5.0, 10.0), (-8, 2.0, 7.0), (-2, -10.0, -8.0)):           # verdigris weeping down it
        a.recolour({(int(px_), int(py_)) for px_, py_ in Art.line_px(*T(x, y0), *T(x, y1))} & set(a.cells), "verdigris", 0)
    for yy in range(-9, 6, 2):                                                                     # the long glint down its lit side
        a.px(*T(5.6 + max(0, yy) * 0.25, yy), "brass", GLINT)
        a.px(*T(5.6 + max(0, yy) * 0.25, yy + 1), "brass", GLINT)
    if flash:
        for p, (m, t) in list(a.cells.items()):
            if m in ("brass", "verdigris"):
                a.cells[p] = ("gold", max(0, t - flash))


def strap(a, pts):
    a.part(a.chain_of(pts, 3.0), "leather")
    for i in range(len(pts) - 1):
        x, y = (pts[i][0] + pts[i + 1][0]) / 2.0, (pts[i][1] + pts[i + 1][1]) / 2.0
        a.part(a.rect(x - 1, y - 1, x + 2, y + 2), "brass", mode="bevel", contour=False)
        a.px(x, y, "leather", DEEP)


def foot(a, x, ground, mat="stone", bias=0):
    """A three-clawed foot gripping the floor; its claws rest on the last row."""
    a.part(a.ellipse(x, ground - 2.0, 5.0, 2.8), mat, bias=bias)
    for i, dx in enumerate((-3, 1, 5)):
        a.part(a.poly([(x + dx - 1.6, ground - 2), (x + dx + 1.2, ground - 2.2), (x + dx + 2.2, ground + 1), (x + dx + 0.4, ground + 1)]), mat, bias=bias, contour=True)
        a.px(x + dx + 1, ground, "iron", LIT)


def leg(a, hip, knee, ankle, ground, mat="stone", bias=0):
    """A squatting haunch: a great thigh up and forward to a high spurred knee, the shin back down to a broad foot."""
    a.part(a.stroke(hip[0], hip[1], knee[0], knee[1], 14.0, 9.0), mat, bias=bias)
    a.part(a.stroke(knee[0], knee[1] + 1, ankle[0], ankle[1], 8.0, 5.6), mat, bias=bias)
    a.part(a.poly([(knee[0] + 1, knee[1] - 4), (knee[0] + 8, knee[1] - 3), (knee[0] + 2, knee[1] + 3)]), mat, bias=bias, contour=False)
    foot(a, ankle[0] + 1, ground, mat, bias)


def head(a, hx, hy, eye="open", mouth=0.0, tilt=0.0):
    """The head, jutting forward: two curved horns, a pointed ear, a heavy overhanging brow over a glowing red eye, a blunt snout and an underbite with two fangs."""
    c, s = math.cos(math.radians(tilt)), math.sin(math.radians(tilt))

    def T(x, y):
        return (hx + x * c - y * s, hy + x * s + y * c)

    def P(lst):
        return [T(x, y) for x, y in lst]

    # the far horn (chipped short), then the ear
    a.part(a.chain_of([T(1.0, -5.0), T(0.0, -10.0), T(-3.0, -12.5)], 3.6, 2.2), "stone", bias=1)
    a.px(*T(-3.6, -13.0), "stone", GLINT)
    a.part(a.poly(P([(-5, -3), (-13.5, -7), (-10, -1.5), (-6, 2)])), "stone")
    a.line(P([(-11, -5.5), (-7, -1.5)]), "stone", DEEP, only_on=True)
    # skull, jaw, snout
    a.part(a.ellipse(*T(-0.5, 0.0), 8.4, 7.8, tilt), "stone")
    jaw_drop = mouth * 3.0
    if mouth > 0.15:
        a.part(a.poly(P([(0.5, 3.0), (10.0, 3.0), (9.0, 5.5 + jaw_drop), (1.0, 5.5 + jaw_drop * 0.6)])), "ink", mode="flat", bias=1, contour=False)
        a.line(P([(3, 5 + jaw_drop * 0.7), (6, 5.5 + jaw_drop * 0.8)]), "crimson", SHADE)
    a.part(a.poly(P([(-1, 5.0 + jaw_drop), (10.6, 4.4 + jaw_drop), (10.0, 7.4 + jaw_drop), (6.0, 9.4 + jaw_drop), (0.0, 8.2 + jaw_drop * 0.7)])), "stone", bias=0)
    a.part(a.ellipse(*T(6.8, 1.4), 6.2, 4.2, tilt), "stone")
    a.px(*T(10.5, 0.6), "ink", DEEP).px(*T(10.5, 1.6), "stone", SHADE)                            # the nostril
    a.line(P([(2, 3.8), (6, 4.2), (11, 3.0)]), "stone", DEEP)                                     # the sneer
    for fx, fy in ((4.0, 4.6), (9.2, 3.8)):                                                       # two fangs standing up out of the underbite
        a.part(a.poly(P([(fx - 1.3, fy + 1.6 + jaw_drop), (fx + 1.3, fy + 1.6 + jaw_drop), (fx + 0.3, fy - 2.2 + jaw_drop)])), "cream", contour=False)
    # the near horn: a long ribbed curve sweeping back
    horn = [T(-2.0, -5.5), T(-4.5, -10.5), T(-9.5, -13.0), T(-13.5, -11.0)]
    a.part(a.chain_of(horn, 4.6, 1.4), "umber")
    for k in range(3):
        px_, py_ = horn[k]
        qx, qy = horn[k + 1]
        a.line([((px_ + qx) / 2 - 1, (py_ + qy) / 2 + 1), ((px_ + qx) / 2 + 1, (py_ + qy) / 2 - 1)], "umber", DEEP, only_on=True)
    a.line([T(-2.0, -7.5), T(-5.0, -11.5), T(-10.0, -13.8)], "umber", LIT, only_on=True)
    # the eye deep under the brow
    ex, ey = T(3.0, -1.6)
    ex, ey = int(ex), int(ey)
    a.dots([(ex + i, ey + j) for i in range(-2, 4) for j in range(-1, 3) if not (abs(i - 0.5) > 2 and j in (-1, 2))], "ink", DEEP)
    if eye in ("open", "flare"):
        a.dots([(ex - 1, ey), (ex, ey), (ex + 1, ey), (ex + 2, ey), (ex, ey + 1), (ex + 1, ey + 1), (ex + 2, ey + 1)], "ruby", MID)
        a.px(ex + 1, ey, "ruby", GLINT).px(ex, ey, "ruby", LIT).px(ex - 1, ey, "ruby", SHADE).px(ex + 2, ey, "ruby", LIT)
        if eye == "flare":
            a.dots([(ex, ey), (ex + 2, ey + 1), (ex, ey + 1), (ex + 1, ey + 1)], "ruby", LIT)
            a.dots([(ex - 2, ey), (ex + 3, ey), (ex - 1, ey + 1), (ex + 1, ey + 2)], "ruby", SHADE)
    elif eye == "half":
        a.dots([(ex - 1, ey + 1), (ex, ey + 1), (ex + 1, ey + 1), (ex + 2, ey + 1)], "ruby", SHADE)
        a.px(ex + 1, ey + 1, "ruby", MID)
    else:
        a.line([(ex - 2, ey), (ex, ey + 1), (ex + 3, ey)], "stone", LIT)
    # the brow: a slab slanting down to the snout, lit on top
    brow = a.poly(P([(-3.5, -5.6), (3.0, -5.6), (8.6, -2.0), (7.6, -0.6), (2.0, -2.6), (-3.0, -3.0)]))
    a.part(brow, "stone", bias=0)
    a.line(P([(-3, -5.6), (2.6, -5.4), (8.0, -2.0)]), "stone", GLINT, only_on=True)
    a.line(P([(-3, -2.6), (2.0, -2.2), (7.4, -0.2)]), "stone", DEEP, only_on=True)
    moss(a, [(*T(-4.0, -5.5), 2.6)])


def hammer(a, hand, knob):
    """The clapper-hammer: a wrapped haft through the fist and a heavy iron clapper ball with a brass collar at its far end."""
    hx, hy = hand
    kx, ky = knob
    d = math.hypot(kx - hx, ky - hy) or 1.0
    ux, uy = (kx - hx) / d, (ky - hy) / d
    butt = (hx - ux * 8.0, hy - uy * 8.0)
    a.part(a.stroke(butt[0], butt[1], kx, ky, 3.0), "walnut")
    for i in range(1, int(d), 3):                                                  # the leather wrapping's turns
        cx_, cy_ = hx + ux * i, hy + uy * i
        if i < d - 8:
            a.line([(cx_ - uy * 1.6, cy_ + ux * 1.6), (cx_ + uy * 1.6, cy_ - ux * 1.6)], "leather", DEEP, only_on=True)
    a.part(a.ellipse(butt[0], butt[1], 2.4, 2.4), "brass")
    a.part(a.stroke(kx - ux * 7.5, ky - uy * 7.5, kx - ux * 4.0, ky - uy * 4.0, 5.4), "brass")
    a.part(a.ellipse(kx, ky, 6.2, 6.2), "iron")
    a.part(a.ellipse(kx + ux * 6.0, ky + uy * 6.0, 2.2, 2.2), "iron")
    a.line([(kx - 4, ky + 1), (kx - 1, ky + 4), (kx + 3, ky + 3)], "iron", DEEP, only_on=True)
    a.px(kx + 2, ky - 4, "iron", GLINT).px(kx + 3, ky - 3, "iron", GLINT).px(kx + 2, ky - 3, "iron", LIT)


def arm(a, shoulder, elbow, hand):
    a.part(a.ellipse(shoulder[0], shoulder[1], 7.0, 6.6), "stone")
    a.part(a.stroke(shoulder[0], shoulder[1], elbow[0], elbow[1], 9.4, 6.4), "stone")
    a.part(a.stroke(elbow[0], elbow[1], hand[0], hand[1], 6.0, 7.0), "stone")
    a.part(a.poly([(elbow[0] - 2, elbow[1] + 1), (elbow[0] - 6, elbow[1] + 5), (elbow[0] + 1, elbow[1] + 3)]), "stone", contour=False)


def fist(a, hand):
    a.part(a.ellipse(hand[0], hand[1], 4.6, 4.3), "stone")
    for i in range(3):
        a.line([(hand[0] - 2 + i * 2, hand[1] - 2), (hand[0] - 2 + i * 2, hand[1] + 2)], "stone", DEEP, only_on=True)
    a.px(hand[0] + 4, hand[1] + 1, "iron", LIT).px(hand[0] + 4, hand[1] + 2, "iron", SHADE)


def gargoyle(rise=0.0, lean=0.0, hand=(64, 58), knob=(76, 67), head_at=(0.0, 0.0), eye="open", mouth=0.0, spread=0.0, bell_at=(0.0, 0.0), bell_tilt=-14.0,
             flash=0, elbow=None, head_tilt=0.0, breath=0.0):
    """`rise` lifts the body off its haunches, `lean` tips it forward (+) or back (-)."""
    ground = H - 1
    hip = (MID_COL - 4.0, 60.0 + DY - rise * 0.55)
    hand = (hand[0] + DX, hand[1] + DY)
    knob = (knob[0] + DX, knob[1] + DY)
    elbow = None if elbow is None else (elbow[0] + DX, elbow[1] + DY)
    chest = (hip[0] + 7.0 + lean, hip[1] - 11.0 - rise * 0.45)
    shoulder = (chest[0] + 2.0, chest[1] - 3.0)
    far, near_wing, bell_layer, body, head_layer, arm_layer = [Art(W, H) for _ in range(6)]

    wing(far, (chest[0] + 3, chest[1] - 6), spread * 0.6 + 0.45, far=True)
    for p, (m, t) in list(far.cells.items()):
        far.cells[p] = (m, min(4, t + 1))
    leg(far, (hip[0] + 7, hip[1]), (hip[0] + 20, hip[1] - 7), (hip[0] + 16, ground - 3), ground, "stone", 1)

    wing(near_wing, (chest[0] - 5, chest[1] - 2), spread)

    bell(bell_layer, chest[0] - 19.0 + bell_at[0], chest[1] - 4.0 + bell_at[1] - breath, bell_tilt, flash)

    # tail: curling back along the floor, a spade at its end
    tail = [(hip[0] - 6, hip[1] + 1), (hip[0] - 15, ground - 2), (hip[0] - 25, ground - 1), (hip[0] - 31, ground - 6)]
    body.part(body.chain_of(tail, 5.4, 2.0), "stone")
    tx, ty = tail[-1]
    body.part(body.poly([(tx - 4.5, ty - 5.5), (tx + 2.0, ty - 2.5), (tx + 1.0, ty + 2.5), (tx - 2.0, ty - 0.5)]), "stone")
    # the torso: a deep chest and a belly of carved plates
    body.part(body.stroke(hip[0], hip[1] - 2, chest[0], chest[1] + breath * 0.5, 15.0, 17.0 + breath), "stone")
    body.part(body.ellipse(chest[0] + 4.0, chest[1] + 2.0, 5.6, 6.4 + breath * 0.5, -20), "stone")
    for i in range(3):
        y = chest[1] + 9 + i * 3.4
        x = chest[0] + 2 - i * 2.4
        body.line([(x - 3, y - 1), (x + 1, y + 1), (x + 5, y - 1)], "stone", DEEP, only_on=True)
        body.line([(x - 3, y), (x + 1, y + 2), (x + 5, y)], "stone", LIT, only_on=True)
    body.line([(chest[0] - 1, chest[1] - 2), (chest[0] + 3, chest[1] + 4), (chest[0] + 8, chest[1] + 3)], "stone", DEEP, only_on=True)
    crack(body, [(int(chest[0]) - 5, int(chest[1]) + 1), (int(chest[0]) - 2, int(chest[1]) + 6), (int(chest[0]) - 5, int(chest[1]) + 10)])
    strap(body, [(chest[0] - 9, chest[1] - 7), (chest[0] - 1, chest[1] - 1), (chest[0] + 8, chest[1] + 8)])
    strap(body, [(hip[0] - 6, hip[1] - 9), (hip[0] + 2, hip[1] - 6), (chest[0] + 6, chest[1] + 9)])
    leg(body, (hip[0] - 1, hip[1] + 1), (hip[0] + 11.0, hip[1] - 7), (hip[0] + 2.0, ground - 3), ground)
    body.part(body.ellipse(hip[0] + 3.0, hip[1] - 2.0, 9.6, 7.4, -30), "stone")
    body.line([(hip[0] - 3, hip[1] + 2), (hip[0] + 2, hip[1] - 1), (hip[0] + 9, hip[1] - 7)], "stone", GLINT, only_on=True)
    body.line([(hip[0] - 2, hip[1] + 4), (hip[0] + 4, hip[1] + 2), (hip[0] + 8, hip[1] - 1)], "stone", DEEP, only_on=True)
    moss(body, [(hip[0] - 2, hip[1] - 4, 3.4), (tail[1][0], tail[1][1] - 2, 3.0), (chest[0] - 7, chest[1] - 6, 2.4)])
    speckle(body, 5)

    hx, hy = chest[0] + 14.0 + head_at[0], chest[1] - 12.0 + head_at[1]
    head(head_layer, hx, hy, eye, mouth, head_tilt)
    speckle(head_layer, 7)

    el = elbow or ((shoulder[0] + hand[0]) / 2.0 + 1.0, (shoulder[1] + hand[1]) / 2.0 + 5.0)
    hammer(arm_layer, hand, knob)
    arm(arm_layer, shoulder, el, hand)
    fist(arm_layer, hand)
    moss(arm_layer, [(shoulder[0] - 2, shoulder[1] - 4, 3.0)])
    speckle(arm_layer, 9)
    return [far, near_wing, bell_layer, body, head_layer, arm_layer]


def frames():
    out = []
    # perched, breathing: the hammer's clapper resting on the floor
    out.append(("idle_0", gargoyle(hand=(64, 56), knob=(77, 67))))
    out.append(("idle_1", gargoyle(hand=(64, 55), knob=(77, 67), breath=1.4, head_at=(0, -0.6), spread=0.06)))
    out.append(("idle_2", gargoyle(hand=(64, 56), knob=(77, 67), breath=0.6, eye="half", head_at=(0, 0.6), head_tilt=4)))
    # rearing: the hammer comes up and over, the wings unfold, the eyes flare
    out.append(("rear_0", gargoyle(rise=2, hand=(67, 48), knob=(81, 46), eye="flare", spread=0.15, head_at=(0, -1))))
    out.append(("rear_1", gargoyle(rise=6, lean=-1, hand=(68, 34), knob=(78, 21), eye="flare", mouth=0.4, spread=0.45, elbow=(64, 44), head_at=(-1, 0))))
    out.append(("rear_2", gargoyle(rise=10, lean=-2, hand=(61, 21), knob=(62, 12), eye="flare", mouth=0.8, spread=0.8, elbow=(64, 34), head_at=(-1, 2), head_tilt=-8)))
    out.append(("rear_3", gargoyle(rise=11, lean=-3, hand=(54, 18), knob=(40, 12), eye="flare", mouth=1.0, spread=1.0, elbow=(62, 28), head_at=(0, 3), head_tilt=-12)))
    # the slam: back and down onto the bell on its own back
    out.append(("slam_0", gargoyle(rise=10, lean=-1, hand=(50, 20), knob=(32, 13), eye="flare", mouth=1.0, spread=1.0, elbow=(60, 30), head_at=(0, 3))))
    out.append(("slam_1", gargoyle(rise=6, lean=2, hand=(48, 24), knob=(30, 21), eye="flare", mouth=0.7, spread=0.85, elbow=(58, 36), head_at=(1, 3), head_tilt=8)))
    out.append(("slam_2", gargoyle(rise=2, lean=4, hand=(46, 31), knob=(29, 30), eye="shut", mouth=0.9, spread=0.7, elbow=(58, 42), head_at=(2, 3), head_tilt=14, bell_at=(-2, 2),
                                   bell_tilt=-26, flash=1)))
    out.append(("slam_3", gargoyle(rise=0, lean=3, hand=(50, 34), knob=(35, 26), eye="shut", mouth=0.5, spread=0.5, elbow=(59, 44), head_at=(1, 3), head_tilt=10, bell_at=(1, 0),
                                   bell_tilt=0, flash=1)))
    out.append(("slam_4", gargoyle(rise=0, lean=3, hand=(67, 52), knob=(80, 58), eye="flare", mouth=0.3, spread=0.3, head_at=(1, 3), head_tilt=8, bell_tilt=-20)))
    # recovering: hunched over the hammer, catching its breath
    out.append(("recover_0", gargoyle(lean=3, hand=(64, 59), knob=(77, 67), eye="half", mouth=0.3, head_at=(1, 4), head_tilt=12)))
    out.append(("recover_1", gargoyle(lean=2, hand=(64, 58), knob=(77, 67), eye="half", head_at=(1, 3), head_tilt=8, breath=1.2)))
    # struck: rocked back, the eyes screwed shut, the bell swinging
    out.append(("hit_0", gargoyle(rise=3, lean=-6, hand=(65, 50), knob=(79, 60), eye="shut", mouth=1.0, spread=0.55, head_at=(-4, -1), head_tilt=-22, bell_at=(-2, 0), bell_tilt=-30)))
    out.append(("hit_1", gargoyle(rise=1, lean=-4, hand=(63, 54), knob=(76, 66), eye="shut", mouth=0.6, spread=0.3, head_at=(-3, 1), head_tilt=-12, bell_at=(1, 0), bell_tilt=-6)))
    return out
