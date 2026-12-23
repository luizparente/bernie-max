"""clocktower_watch.py - the Chrono Pocket Watch: heavy gold, engraved case, glass face, blued hands, a fine chain and a red ribbon. Hanging from a gear hub's hook, its 16x16 icon,
in Bernie's hand, and opening."""
import math

from clocktower_kit import Art, GLINT, LIT, MID, SHADE, DEEP


def face(a, cx, cy, r, hands=(-60, 90)):
    """The gold case, the cream face under glass with its hour marks and two blued hands (degrees clockwise from XII)."""
    a.part(a.ellipse(cx, cy, r, r), "gold")
    a.part(a.ellipse(cx, cy, r - 1.4, r - 1.4), "white", mode="flat", bias=-1, contour=True)      # white enamel inside a dark ring: a face at any size
    for k in range(12):
        ang = math.radians(k * 30)
        if r < 6 and k % 3:
            continue
        a.px(cx + math.sin(ang) * (r - 2.5) - 0.5, cy - math.cos(ang) * (r - 2.5) - 0.5, "ink", SHADE if k % 3 == 0 else MID)
    for deg, ln, tone in ((hands[0], r - 3.6, MID), (hands[1], r - 2.6, LIT)):
        ang = math.radians(deg)
        a.line([(cx - 0.5, cy - 0.5), (cx - 0.5 + math.sin(ang) * ln, cy - 0.5 - math.cos(ang) * ln)], "blued", tone)
    a.px(cx - 0.5, cy - 0.5, "ruby", MID)
    a.px(cx + (r - 3.0), cy - (r - 3.0), "white", GLINT)                  # the glass catches the light
    if r >= 6:
        a.px(cx + (r - 4.2), cy - (r - 2.6), "white", GLINT)


def crown(a, cx, top):
    a.part(a.rect(cx - 2, top - 2, cx + 2, top), "gold", mode="bevel", contour=False)
    a.part(a.ellipse(cx, top - 4.0, 2.6, 2.4) - a.ellipse(cx, top - 4.0, 1.0, 1.0), "gold", contour=False)


def ribbon(a, x, y, flick=0):
    for side in (-1, 1):
        pts = [(x, y), (x + side * 3.0 + flick, y + 2.5), (x + side * 3.5 + flick * 2, y + 6.0)]
        a.part(a.chain_of(pts, 2.6, 2.0), "crimson", contour=False)
    a.part(a.ellipse(x, y, 2.0, 1.6), "crimson")
    a.px(x + 1, y - 1, "crimson", GLINT)


def chain(a, pts):
    for i in range(len(pts) - 1):
        for j, (x, y) in enumerate(Art.line_px(*pts[i], *pts[i + 1])):
            a.px(x, y, "gold", (GLINT, LIT, SHADE)[j % 3])
            if j % 3 == 1:
                a.px(x + 1, y, "gold", MID)


def icon():
    a = Art(16, 16)
    chain(a, [(8, 3), (12, 1), (14, 3), (14, 7)])
    ribbon(a, 3, 4)
    face(a, 8.0, 9.5, 6.4)
    a.part(a.rect(7, 2, 10, 3), "gold", mode="bevel", contour=False)
    return [a]


HW, HH = 30, 46


def hanging(sway=0, hands=(-60, 90)):
    """The world sprite: a brass post on a foot, a gear for a hub at its head with a hook, and the watch swinging from the hook on its chain."""
    post, gear, watch = Art(HW, HH), Art(HW, HH), Art(HW, HH)
    post.part(post.poly([(1, HH), (3, HH - 4), (13, HH - 4), (15, HH)]), "bronze")
    post.part(post.rect(6, 8, 10, HH - 4), "bronze", mode="bevel")
    for y in (16, 30, 38):
        post.part(post.rect(5, y, 11, y + 2), "brass", mode="bevel", contour=False)
    for k in range(8):
        ang = math.radians(k * 45 + 10)
        gear.part(gear.ellipse(8 + math.cos(ang) * 6.4, 8 - math.sin(ang) * 6.4, 1.7, 1.7), "brass", contour=False)
    gear.part(gear.ellipse(8, 8, 5.8, 5.8), "brass", contour=False)
    for k in range(4):
        ang = math.radians(k * 90 + 45)
        gear.part(gear.ellipse(8 + math.cos(ang) * 3.0, 8 - math.sin(ang) * 3.0, 1.1, 1.1), "bronze", mode="flat", bias=1, contour=False)
    gear.part(gear.ellipse(8, 8, 1.8, 1.8), "steel")
    gear.part(gear.chain_of([(9, 8), (16, 5), (20.0, 6), (20.0, 10)], 2.4, 1.6), "iron", contour=False)       # the hook
    cx = 20.0 + sway
    chain(watch, [(20, 10), (cx, 20)])
    ribbon(watch, cx - 0.5, 19, flick=-sway * 0.3)
    crown(watch, cx, 24)
    face(watch, cx, 31.0, 7.6, hands)
    for k in range(10):                                       # the engraved bezel
        ang = math.radians(k * 36 + 15)
        watch.px(cx + math.cos(ang) * 6.7 - 0.5, 31 - math.sin(ang) * 6.7 - 0.5, "gold", SHADE)
    return [post, gear, watch]


def held(frame=0):
    """In the hand (drawn at the fist, pixel (4, 4)): 0 the lid shut, 1 ajar, 2 wide open. The chain loops back to the wrist."""
    a = Art(15, 18)
    chain(a, [(4, 5), (1, 7), (1, 11), (4, 14)])
    cx, cy = 8.0, 10.0
    if frame == 0:
        a.part(a.ellipse(cx, cy, 4.8, 4.8), "gold")
        a.part(a.ellipse(cx, cy, 2.6, 2.6), "gold", contour=True)
        a.dots([(cx - 1, cy - 1), (cx, cy), (cx - 1, cy), (cx, cy - 1)], "gold", GLINT)
        a.px(cx + 2, cy - 3, "gold", GLINT)
    else:
        face(a, cx, cy, 4.8, (-60, 90))
        if frame == 1:
            a.part(a.poly([(cx - 3, cy - 4), (cx + 4, cy - 8), (cx + 6, cy - 6), (cx + 2, cy - 3)]), "gold")
        else:
            a.part(a.ellipse(cx + 1.0, cy - 6.6, 4.4, 2.6, -12), "gold")
            a.part(a.ellipse(cx + 1.0, cy - 6.6, 2.6, 1.3, -12), "gold", bias=1)
    a.part(a.rect(cx - 6, cy + 4, cx - 4, cy + 6), "crimson", mode="flat", contour=False)
    crown_x = cx - 5
    a.part(a.rect(crown_x, cy - 1, crown_x + 1, cy + 1), "gold", mode="bevel", contour=False)
    return [a]


def frames():
    return [("icon", icon()), ("hang_0", hanging(0)), ("hang_1", hanging(1, (-30, 120))), ("hang_2", hanging(-1, (-90, 60))),
            ("held_0", held(0)), ("held_1", held(1)), ("held_2", held(2))]
