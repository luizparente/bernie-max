#!/usr/bin/env python3
"""stables_art.py - the preview and generator of Reindeer Stables' hand-shaded creature art.

A creature is a stack of PARTS (shapes: ellipses, polygons, strokes) painted back to front into a grid. Every part has a tone ramp (light, mid, dark, deep); the
shading is automatic and always from the upper right: a pixel with nothing of its part up and to the right is lit, one with nothing of it down and left is dark, and what a
front part casts onto a part behind it is deep. The whole creature is ONE group in the game (no ink between the parts), so a neck joins its body with a tone, never a black line.

    python3 tools/stables_art.py preview OUT.png      # contact sheet at 6x on the night sky colour
    python3 tools/stables_art.py emit                 # writes the C data files under src/render/ (calf_art.c, scarecrow_art.c, brute_art.c)
"""
import math
import sys

TONE_KEYS = "LMDS"          # light, mid, dark, deep: one letter per tone, prefixed by the part's own letter in the key table


class Art:
    def __init__(self, w, h, shift=0):
        self.w, self.h = w, h
        self.shift = shift  # every part is moved down this many rows when the grid is made (headroom for a hat or a raised fork)
        self.parts = []     # (name, set of pixels, tones, flags)

    # ---- shapes ----
    def ellipse(self, cx, cy, rx, ry):
        out = set()
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1.0:
                    out.add((x, y))
        return out

    def poly(self, pts):
        out = set()
        n = len(pts)
        ys = [p[1] for p in pts]
        for y in range(int(min(ys)) - 1, int(max(ys)) + 2):
            fy = y + 0.5
            xs = []
            for i in range(n):
                (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % n]
                if (y0 <= fy < y1) or (y1 <= fy < y0):
                    xs.append(x0 + (fy - y0) * (x1 - x0) / (y1 - y0))
            xs.sort()
            for i in range(0, len(xs) - 1, 2):
                for x in range(int(math.floor(xs[i] + 0.5)), int(math.floor(xs[i + 1] + 0.5))):
                    out.add((x, y))
        return out

    def stroke(self, x0, y0, x1, y1, t0, t1=None):
        t1 = t0 if t1 is None else t1
        out = set()
        steps = int(max(abs(x1 - x0), abs(y1 - y0)) * 3) + 1
        for i in range(steps + 1):
            u = i / steps
            cx, cy, r = x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, (t0 + (t1 - t0) * u) / 2.0
            for y in range(int(cy - r) - 1, int(cy + r) + 2):
                for x in range(int(cx - r) - 1, int(cx + r) + 2):
                    if (x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2 <= r * r:
                        out.add((x, y))
        return out

    def rect(self, x0, y0, x1, y1):
        return {(x, y) for y in range(int(y0), int(y1)) for x in range(int(x0), int(x1))}

    # ---- parts ----
    def part(self, pixels, letter, flat=False, cast=False, inner=None):
        """letter: the key letter of the part's ramp (its tones are letter, letter.lower(), and two more in `ramp`). flat: no shading (details)."""
        self.parts.append({"px": set(pixels), "k": letter, "flat": flat, "cast": cast})
        return self

    def limb(self, pixels, letter, ink, open_at, flat=False, cast=False):
        """A part that lies in front of the body: an ink line runs round it where it crosses what is behind, except within open_at = (x, y, radius), its joint."""
        self.part(pixels, letter, flat=flat, cast=cast)
        self.parts[-1].update({"limb": True, "ink": ink, "open": open_at})
        return self

    def dots(self, pts, letter):
        return self.part({(int(math.floor(x)), int(math.floor(y))) for x, y in pts}, letter, flat=True)

    # ---- render to a grid of key characters ----
    def grid(self, ramps):
        if self.shift:
            for p in self.parts:
                p["px"] = {(x, y + self.shift) for (x, y) in p["px"]}
                if p.get("open"):
                    p["open"] = (p["open"][0], p["open"][1] + self.shift, p["open"][2])
            self.shift = 0
        owner = {}
        for i, p in enumerate(self.parts):
            for px in p["px"]:
                if 0 <= px[0] < self.w and 0 <= px[1] < self.h:
                    owner[px] = i
        rows = [["."] * self.w for _ in range(self.h)]
        for (x, y), i in owner.items():
            p = self.parts[i]
            if p["flat"]:
                rows[y][x] = p["k"]
                continue
            light, mid, dark, deep = ramps[p["k"]]
            px = p["px"]
            up_free = (x, y - 1) not in px
            ur_free = (x + 1, y - 1) not in px
            left_free = (x - 1, y) not in px
            down_free = (x, y + 1) not in px
            dl_free = (x - 1, y + 1) not in px
            dl2_free = (x - 2, y + 2) not in px
            ch = mid
            if dl_free or (dl2_free and len(px) > 90):
                ch = dark
            if (down_free and left_free) or (down_free and dl_free and (x - 1, y) in px and False):
                ch = deep
            elif down_free and (x - 1, y + 1) not in px:
                ch = deep
            if up_free or ur_free:
                ch = light if not (down_free or left_free) else mid
            for j in range(i + 1, len(self.parts)):         # what a part in front casts onto this one
                q = self.parts[j]
                if q["cast"] and ((x + 1, y - 1) in q["px"] or (x, y - 1) in q["px"] or (x + 1, y) in q["px"]) and (x, y) not in q["px"]:
                    ch = deep if ch in (dark, deep) else dark
                    break
            rows[y][x] = ch
        for i, p in enumerate(self.parts):
            if not p.get("ink"):
                continue
            (ox, oy, r) = p["open"]
            for (x, y), j in owner.items():
                if j != i or (x + 0.5 - ox) ** 2 + (y + 0.5 - oy) ** 2 <= r * r:      # not this limb, or at its joint
                    continue
                for n in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                    if n in owner and owner[n] < i and not self.parts[owner[n]].get("limb"):
                        rows[n[1]][n[0]] = p["ink"]
        return ["".join(r) for r in rows]


def sheet(frames, keys, scale=6, bg=(16, 26, 56), pad=3):
    from PIL import Image
    w = sum(len(f[0][0]) + pad for f in frames) + pad
    h = max(len(f[0]) for f in frames) + 2 * pad
    im = Image.new("RGB", (w, h), bg)
    x = pad
    for rows, kmap in frames:
        pal = {k: tuple(int(c[i:i + 2], 16) for i in (1, 3, 5)) for k, c in kmap.items()}
        for y, r in enumerate(rows):
            for xx, ch in enumerate(r):
                if ch != ".":
                    im.putpixel((x + xx, pad + y), pal.get(ch, (255, 0, 255)))
        x += len(rows[0]) + pad
    return im.resize((w * scale, h * scale), Image.NEAREST)


# ======================================================================== the reindeer calf ============================================================

COATS = {
    "tan":      [0xe0b888, 0xb8885a, 0x8c6040, 0x5c3c28],
    "chestnut": [0xc87848, 0x9a5230, 0x6e3822, 0x452216],
    "grey":     [0xc8b098, 0x9e8670, 0x726050, 0x4a3c34],
}
WHITE = [0xfffaf0, 0xf0e6d0, 0xcfc4b4, 0x9a93a0]
HOOF = [0x5a4a50, 0x3a2c30, 0x2a1e22, 0x1a1216]
ANTLER = [0xe8d8b0, 0xc4aa78, 0x8c7650, 0x5a4a30]
SCARF = [0xff6a54, 0xd8382e, 0xa02424, 0x6a1620]
FLAT = {"e": 0x0e0a10, "g": 0xffffff, "n": 0x2a1a1c, "p": 0xd89a8a}


def calf_keys(coat):
    keys = {}
    c = COATS[coat]
    far = [c[2], c[3], 0x3a2418, 0x2a1810]
    for chars, ramp in (("ABCD", c), ("EFGH", far), ("WXYZ", WHITE), ("IJKL", HOOF), ("QRST", ANTLER), ("1234", SCARF)):
        for ch, rgb in zip(chars, ramp):
            keys[ch] = "#%06x" % rgb
    for ch, rgb in FLAT.items():
        keys[ch] = "#%06x" % rgb
    return keys


CALF_RAMPS = {"coat": "ABCD", "far": "EFGH", "white": "WXYZ", "hoof": "IJKL", "antler": "QRST", "scarf": "1234"}


def calf(pose="stand", bob=0, scarf=False, W=40, H=36):
    """The calf facing right, feet on the bottom row. pose: stand | hop (legs tucked in the air) | land."""
    a = Art(W, H)
    oy = 5                                   # headroom for the antlers
    bx, by = 14.0, 21.0 + oy - 5             # the body's middle
    hb = bob                                 # head and neck bob by a pixel when it breathes

    def leg(x0, y0, kx, ky, x1, y1, t0, t1):
        return a.stroke(x0, y0, kx, ky, t0, (t0 + t1) / 2) | a.stroke(kx, ky, x1, y1, (t0 + t1) / 2, t1)

    ground = H - 1
    if pose == "stand":
        fl = (22.0, 22.0, 22.5, 27.0, 22.0, ground - 2.2)     # near fore: shoulder, knee, fetlock
        ff = (25.0, 22.0, 25.5, 27.0, 25.5, ground - 2.2)
        hl = (8.0, 22.0, 6.0, 27.0, 7.0, ground - 2.2)
        hf = (11.5, 23.0, 11.0, 27.5, 11.0, ground - 2.2)
    else:                                    # in the air: the fore legs folded, the hind legs stretched back
        fl = (22.0, 22.0, 26.0, 25.0, 23.0, 27.5)
        ff = (25.0, 22.0, 28.5, 24.5, 26.0, 26.8)
        hl = (8.0, 22.0, 3.5, 25.5, 0.8, 27.0)
        hf = (11.5, 23.0, 7.5, 26.5, 4.5, 28.0)
    # far legs first (behind the body)
    for (x0, y0, kx, ky, x1, y1), keyletter in ((ff, "far"), (hf, "far")):
        a.part(leg(x0, y0 + oy - 5, kx, ky + oy - 5, x1, y1 + oy - 5, 3.0, 2.0), keyletter)
    for (x0, y0, kx, ky, x1, y1) in (ff, hf):                                # far lower legs and hooves
        a.part(a.stroke(kx, ky + oy - 5 + 1.5, x1, y1 + oy - 5, 2.0, 1.9), "white")
    # tail tuft
    a.part(a.ellipse(2.8, by - 4.2, 2.3, 3.0), "white", cast=False)
    # far ear and far antler bud
    a.part(a.stroke(30.6, by - 13.6 + hb, 31.6, by - 18.6 + hb, 3.0, 1.6), "far")
    # body, haunch, chest, belly
    body = a.ellipse(bx + 1, by, 11.5, 6.2) | a.ellipse(bx - 5.5, by + 0.5, 6.5, 6.4) | a.ellipse(bx + 8, by + 0.8, 5.5, 6.4)
    a.part(body, "coat")
    belly = {p for p in body if p[1] >= by + 3.4}
    a.part(belly, "white")
    # the dapples of a calf
    spots = [(8, by - 4), (12, by - 5), (16, by - 4), (10, by - 2), (14, by - 2), (19, by - 3), (6, by - 1), (21, by - 5)]
    a.dots([(x, y) for x, y in spots] + [(x + 1, y) for x, y in spots[::2]], "W")
    # neck and head: a thick short neck, a big head with a blunt muzzle (a calf's proportions)
    neck = a.poly([(18.5, by - 5.5 + hb * 0.5), (24.5, by - 13.5 + hb), (30.0, by - 10.5 + hb), (28.5, by - 2), (26.5, by + 2), (19.5, by + 1)])
    a.part(neck, "coat")
    a.part({p for p in neck if p[1] > by - 1.5}, "white")                      # the white ruff at the chest
    head = a.ellipse(29.2, by - 11.2 + hb, 4.7, 4.1)
    muzzle = a.stroke(31.0, by - 10.2 + hb, 36.0, by - 8.4 + hb, 5.2, 3.8)
    a.part(head | muzzle, "coat", cast=True)
    a.part(a.stroke(32.6, by - 7.6 + hb, 36.4, by - 6.9 + hb, 1.7, 1.5), "white")   # the pale lip and chin
    nx, ny = 36, int(by - 9.6 + hb)
    a.dots([(nx, ny), (nx + 1, ny), (nx, ny + 1), (nx + 1, ny + 1), (nx, ny + 2)], "n")      # the nose
    ex, ey = 30, int(by - 12.4 + hb)                                             # the eye with its glint
    a.dots([(ex, ey), (ex + 1, ey), (ex, ey + 1), (ex + 1, ey + 1)], "e")
    a.dots([(ex + 1, ey)], "g")
    a.part(a.stroke(27.6, by - 14.4 + hb, 25.4, by - 19.6 + hb, 3.4, 1.6), "coat", cast=True)   # the near ear, pricked, pink inside
    a.dots([(26, int(by - 16.5 + hb)), (26, int(by - 17.5 + hb))], "p")
    a.part(a.stroke(29.6, by - 14.8 + hb, 28.8, by - 19.0 + hb, 1.7, 1.2), "antler")           # the antler buds
    a.part(a.stroke(29.0, by - 17.2 + hb, 27.2, by - 18.8 + hb, 1.2, 0.9), "antler")
    a.part(a.stroke(31.4, by - 15.0 + hb, 32.6, by - 18.4 + hb, 1.6, 1.1), "antler")
    if scarf:
        a.part(a.stroke(21.0, by - 3.6, 28.4, by - 6.6 + hb * 0.5, 3.8, 3.4), "scarf", cast=True)
        a.part(a.stroke(22.6, by - 2.6, 20.6, by + 3.0, 2.6, 1.8), "scarf")
    # near legs, in front of the body
    for (x0, y0, kx, ky, x1, y1), t in ((hl, 4.8), (fl, 4.0)):
        a.part(leg(x0, y0 + oy - 5, kx, ky + oy - 5, x1, y1 + oy - 5, t, 2.5), "coat", cast=True)
    for (x0, y0, kx, ky, x1, y1) in (hl, fl):
        a.part(a.stroke(kx, ky + oy - 5 + 1.2, x1, y1 + oy - 5, 2.4, 2.2), "white")
    for (x0, y0, kx, ky, x1, y1) in (hl, fl, hf, ff):
        a.part(a.ellipse(x1 + 0.4, y1 + oy - 5 + 1.4, 1.9, 1.7), "hoof")
    return a


def calf_rows(coat, **kw):
    a = calf(**kw)
    return a.grid({k: tuple(v) for k, v in CALF_RAMPS.items()} if False else {k: tuple(v) for k, v in CALF_RAMPS.items()})


def make_calf_sheet(path):
    frames = []
    for coat in ("tan", "chestnut", "grey"):
        keys = calf_keys(coat)
        for pose, kw in (("stand", {}), ("stand", {"bob": 1}), ("hop", {"scarf": True}), ("stand", {"scarf": True})):
            a = calf(pose=pose, **kw)
            frames.append((a.grid(CALF_RAMPS), keys))
    return sheet(frames, None)


# ====================================================================== the straw scarecrow ===========================================================

BURLAP = [0xf2e0b0, 0xdcc088, 0xb09462, 0x7a6238]
SHIRTS = {"blue": [0x8ac0f0, 0x5a98d8, 0x3a70b0, 0x244878], "red": [0xe0604a, 0xb8403a, 0x8a2c2e, 0x5a1c22], "green": [0x7ab060, 0x5a8a48, 0x3e6234, 0x28401f], "plum": [0xb06a9a, 0x8a4a78, 0x66325a, 0x3e1e38]}
TROUSERS = [0x8a6a4a, 0x6a4e34, 0x4a3624, 0x30221a]
PANTS = {"green": [0x8ac070, 0x5a9a48, 0x3e7034, 0x264a22], "brown": TROUSERS, "olive": [0xb0a850, 0x887e38, 0x605824, 0x403a16]}
BOOTS = [0x6a4a38, 0x4a3226, 0x32201a, 0x1e120e]
HATS = {"brown": [0x8a6a44, 0x6a4c2e, 0x4a3320, 0x2c1e14], "straw": [0xf4d878, 0xd8b050, 0xa8802c, 0x6e521c], "slate": [0x6a6478, 0x4c485c, 0x363244, 0x201e2c]}
IRON = [0xdce6f6, 0xa0acc4, 0x6e7a94, 0x3c445a]
WOOD = [0xd4a468, 0xa8763e, 0x7a5028, 0x4a2e18]
TWINE = [0xe0c88a, 0xb89e60, 0x8a7240, 0x5a4828]
SC_FLAT = {"a": 0xf08a2a, "c": 0xb8601c, "h": 0xf08030, "j": 0xd04038, "l": 0x9aa0b0, "e": 0xff3326, "E": 0xffc040, "u": 0xfff0a0, "y": 0xf0c850, "z": 0xc8962c, "k": 0x2a1a14, "b": 0x14101a, "i": 0xffffff, "t": 0x4a78b8, "s": 0x3a5a90}
SC_RAMPS = {"burlap": "ABCD", "shirt": "EFGH", "shirtfar": "IJKL", "shirtnear": "dfgq", "trousers": "MNOP", "boots": "QRST", "hat": "UVWX", "iron": "1234", "wood": "5678", "twine": "mnop"}


SC_LOOKS = (("blue", "brown", "green"), ("red", "straw", "brown"), ("plum", "slate", "olive"))   # shirt, hat, trousers: the blue one is the reference


def scarecrow_keys(shirt, hat, pants="green"):
    keys = {}
    ramps = {"ABCD": BURLAP, "EFGH": SHIRTS[shirt], "IJKL": [SHIRTS[shirt][2], SHIRTS[shirt][3], 0x3a1418, 0x24080c], "MNOP": PANTS[pants], "QRST": BOOTS, "UVWX": HATS[hat],
             "1234": IRON, "5678": WOOD, "mnop": TWINE, "dfgq": SHIRTS[shirt]}
    for chars, ramp in ramps.items():
        for ch, rgb in zip(chars, ramp):
            keys[ch] = "#%06x" % rgb
    for ch, rgb in SC_FLAT.items():
        keys[ch] = "#%06x" % rgb
    return keys


# the fork's shaft, per raise bucket: (rear x, rear y, front x, front y) in grid pixels; tines at the front end
FORK_POSES = {
    "front": (13.0, 29.0, 41.0, 20.0),     # carried low and forward
    "lift": (13.0, 31.0, 37.0, 9.0),       # coming up
    "cock": (31.0, 35.0, 33.0, 12.0),       # held high, tines up: the warning
    "half": (8.0, 24.0, 44.0, 22.0),       # driving forward
    "thrust": (8.0, 22.0, 50.0, 22.0),     # the stab
}


def patch(a, x, y, flat_letter, size=3):
    """A square patch with stitches at its corners."""
    a.part(a.rect(x, y, x + size, y + size), "shirt", flat=False)
    a.dots([(x + i, y + j) for i in range(size) for j in range(size)], flat_letter)
    a.dots([(x, y), (x + size - 1, y + size - 1)], "k")


def scarecrow(pose="front", legs="a", W=64, H=44):
    """After the reference: a big round head (button eyes, an orange nose, a stitched grin), a floppy patched hat, straw hair, a blue patchwork shirt in tatters, green trousers; evil in the eyes (red glowing buttons)."""
    a = Art(W, H + 7, 7)
    G = H - 1                                  # the ground row
    lean = 3.0 if pose == "thrust" else (1.5 if pose == "half" else 0.0)    # the body lurches into the stab
    hx = 22.0 + lean                           # the hip x
    if legs == "a":
        fx, bx = 4.0, -3.0
    elif legs == "b":
        fx, bx = -3.0, 4.0
    else:
        fx, bx = 2.5, -2.5
    r0x, r0y, f0x, f0y = FORK_POSES[pose]
    dx, dy = f0x - r0x, f0y - r0y
    ln = math.hypot(dx, dy)
    ux, uy = dx / ln, dy / ln
    def on_shaft(t):
        return (r0x + dx * t, r0y + dy * t)
    near_hand = on_shaft(0.82 if pose == "cock" else 0.64)        # where the far arm grips
    far_hand = on_shaft(0.34)
    SHY = 22.5                                 # the shoulders' row
    # legs: stuffed trousers, straw out of the cuffs, small boots
    for (lx, tag) in ((bx, "far"), (fx, "near")):
        hip = (hx + (1.6 if tag == "near" else -1.8), 31.0)
        up = 1.2 if (tag == "near" and legs == "a" and lx > 0) or (tag == "far" and legs == "b" and lx > 0) else 0
        ank = (hx + lx * 0.9 + (1.6 if tag == "near" else -1.8), G - 4.0 - up)
        a.part(a.stroke(hip[0], hip[1], ank[0], ank[1], 6.8, 5.6), "trousers", cast=(tag == "near"))
        a.dots([(int(ank[0]) + i, int(ank[1]) + 1 + (i % 2)) for i in range(-3, 4)], "y")                # straw bursting from the cuff
        a.dots([(int(ank[0]) + i, int(ank[1]) + 2 + (i % 2)) for i in (-3, -1, 1, 3)], "u")
        a.dots([(int(ank[0]) - 3, int(ank[1]) + 2), (int(ank[0]) + 3, int(ank[1]) + 3)], "z")
        a.part(a.ellipse(ank[0] + 2.2, G - 1.6, 4.2, 2.3) | a.rect(ank[0] - 1.0, G - 3, ank[0] + 4.0, G - 1), "boots", cast=(tag == "near"))
    # the fork is held in front of it in both hands; walking with it, only the far hand carries it, on the far side of the body
    two_hands = not (pose == "front" and legs != "p")
    def paint_fork():
        a.part(a.stroke(r0x, r0y, f0x, f0y, 1.8, 1.8), "wood")
        px, py = -uy, ux
        tx0, ty0 = f0x, f0y
        a.part(a.stroke(tx0 - px * 3.6, ty0 - py * 3.6, tx0 + px * 3.6, ty0 + py * 3.6, 1.6, 1.6), "iron")
        tines = set()
        for k in (-1, 0, 1):
            sx, sy = tx0 + px * k * 3.4, ty0 + py * k * 3.4
            tines |= a.stroke(sx, sy, sx + ux * 7.0, sy + uy * 7.0, 1.5, 1.0)
        a.part(tines, "iron")
    # the FAR arm (the shoulder on the side it faces), behind the torso, out to the front of the shaft
    a.part(a.stroke(hx + 4.0, SHY, near_hand[0], near_hand[1], 4.6, 3.8), "shirtfar")
    if not two_hands:
        paint_fork()
        a.part(a.ellipse(near_hand[0], near_hand[1], 2.2, 2.2), "burlap")
    # torso: a blue shirt on a post, the hem torn into points, patched
    pts = [(hx - 7.0, 19.8), (hx - 2.0, 19.0), (hx + 3.5, 19.2), (hx + 7.2, 20.6), (hx + 7.0, 26.0)]
    n = 6
    for i in range(n + 1):                                     # the ragged hem, right to left
        pts.append((hx + 7.2 - i * (14.6 / n), 32.4 if i % 2 == 0 else 30.4))
    pts.append((hx - 7.4, 25.0))
    a.part(a.poly(pts), "shirt", cast=True)
    patch(a, int(hx - 4.5), 24, "h")                           # an orange patch
    patch(a, int(hx + 1.5), 27, "j")                           # a red one, lower
    a.dots([(int(hx - 6) + i, 21) for i in range(0, 12, 3)], "k")                       # a seam of stitches across the chest
    a.dots([(int(hx - 6) + i * 2, 32 + (i % 2)) for i in range(0, 8)], "y")             # straw poking out under the hem
    a.dots([(int(hx - 5) + i * 2, 33) for i in range(0, 6)], "u")
    if two_hands:
        paint_fork()
        a.part(a.ellipse(near_hand[0], near_hand[1], 2.2, 2.2), "burlap")
    # straw collar round the neck
    for k in range(9):
        cxk = hx - 5.5 + k * 1.4
        a.dots([(int(cxk), 19 + (k % 2)), (int(cxk) + (1 if k > 4 else -1), 20 + (k % 2))], "y" if k % 2 else "u")
    # straw hair under the brim, both sides, in spikes
    for k in range(6):
        a.dots([(int(hx - 8.0 - k * 0.5), int(7 + k * 1.5)), (int(hx - 9.0 - k * 0.5), int(8 + k * 1.5))], "y" if k % 2 else "u")
        a.dots([(int(hx + 9.4 + k * 0.5), int(7 + k * 1.5)), (int(hx + 10.4 + k * 0.5), int(8 + k * 1.5))], "y" if k % 2 else "u")
    # the head: big and round, a burlap sack
    HX, HY = hx + 0.8, 11.6
    a.part(a.ellipse(HX, HY, 8.4, 7.8), "burlap", cast=True)
    ex = int(HX)
    for sgn in (-1, 1):                                        # button eyes: a dark button with a glowing red heart, under an angry brow
        bxp = ex + sgn * 4 - (1 if sgn < 0 else 0)
        a.dots([(bxp + i, 10 + j) for i in range(4) for j in range(4)], "k")
        a.dots([(bxp + 1, 11), (bxp + 2, 11), (bxp + 1, 12), (bxp + 2, 12)], "e")
        a.dots([(bxp + (2 if sgn < 0 else 1), 11)], "E")
        a.dots([(bxp - sgn + (i if sgn > 0 else 3 - i), 8 + (1 if i > 1 else 0) * (1 if sgn else 1)) for i in range(4)], "k")   # the brow: low on the inner side
    a.dots([(ex - 1, 14), (ex, 14), (ex + 1, 14), (ex, 15)], "a")                          # the orange nose, a small triangle pointing down
    a.dots([(ex - 1, 14)], "c")
    mouth = []
    for i in range(0, 13):                                                                 # the stitched grin: a wide zigzag with fangs
        mouth.append((ex - 6 + i, 16 + (1 if i % 2 else 0) - (1 if i < 2 or i > 10 else 0)))
    a.dots(mouth, "k")
    a.dots([(ex - 6 + i, 18) for i in (3, 5, 7, 9)], "i")
    a.dots([(ex - 7, 15), (ex + 7, 15)], "k")                                              # the corners of the grin, stitched up
    a.dots([(ex - 2, 5), (ex - 1, 6)], "z")                                                # a mended seam over the brow
    # the hat: a wide floppy brim, a crown bent over to one side with a patch and a band
    a.part(a.ellipse(hx + 0.6, 5.6, 12.6, 2.8) | a.ellipse(hx - 9.4, 6.6, 4.0, 1.9), "hat", cast=True)
    a.part(a.poly([(hx - 6.4, 5.5), (hx - 6.0, -0.5), (hx - 4.2, -4.6), (hx - 8.0, -8.2), (hx - 1.0, -6.6), (hx + 3.0, -2.6), (hx + 6.6, 0.6), (hx + 7.0, 5.5)]), "hat")
    a.part(a.rect(hx - 6.6, 2.4, hx + 7.4, 4.8), "hat", flat=False)
    a.dots([(int(hx - 6) + i, 3 + (i % 2)) for i in range(0, 13)], "k")                      # the dark band
    a.dots([(int(hx + 1) + i, -1 + j) for i in range(3) for j in range(3)], "l")             # a grey patch on the crown, stitched
    a.dots([(int(hx + 1), -1), (int(hx + 3), 1)], "k")
    a.dots([(int(hx + 7) + i, 0 - i) for i in range(0, 3)], "y")                              # a sprig of straw under the band
    # the NEAR arm, in front of the torso: a blue sleeve from the back shoulder, a straw tuft at the cuff, a burlap hand; a line round it, none at the shoulder
    sh = (hx - 4.6, SHY)
    if two_hands:
        cx, cy = on_shaft(0.42 if pose == "cock" else 0.2)
        elbow = (23.0, 28.0) if pose == "cock" else (min(sh[0], cx) - 2.6, (sh[1] + cy) / 2.0 + 1.6)
    else:
        elbow = (hx - 8.6, 26.5)
        cx, cy = (hx - 9.0 + (bx * 0.6), 32.6)
    joint = (sh[0] + 1.0, sh[1] - 1.0, 3.2)
    a.limb(a.stroke(sh[0], sh[1], elbow[0], elbow[1], 4.6, 4.0), "shirtnear", "b", joint)
    a.limb(a.stroke(elbow[0], elbow[1], cx, cy, 4.0, 3.4), "shirtnear", "b", joint)
    a.dots([(int(elbow[0]) + i, int(elbow[1]) + j - 1) for i in range(2) for j in range(2)], "z")      # an elbow patch
    a.dots([(int(cx) - 2, int(cy) - 2), (int(cx) + 2, int(cy) + 2), (int(cx) - 3, int(cy) + 1)], "u")     # straw bursting from the cuff
    a.limb(a.ellipse(cx, cy, 2.3, 2.3), "burlap", "b", joint)
    return a, (f0x + ux * 7.0, f0y + uy * 7.0 + 7)


def make_scarecrow_sheet(path):
    frames = []
    for shirt, hat, pants in SC_LOOKS:
        k = scarecrow_keys(shirt, hat, pants)
        for pose, legs in (("front", "a"), ("front", "b"), ("lift", "p"), ("cock", "p"), ("half", "p"), ("thrust", "p")):
            frames.append((scarecrow(pose, legs)[0].grid(SC_RAMPS), k))
        break
    return sheet(frames, None, scale=5)


# ====================================================================== the stable hand brute ========================================================

SKIN = [0xf0b090, 0xd8906c, 0xb06a4c, 0x7a4430]
CAP = [0xf4d060, 0xd8a838, 0xa87a24, 0x6e4e16]
LEATHER = [0x8a5a34, 0x6a4222, 0x4a2c16, 0x2e1a0c]
WORK = [0x8a7a68, 0x6a5c4e, 0x4c4036, 0x30281f]
BR_FLAT = {"e": 0xff3326, "E": 0xffc040, "q": 0x7a2026, "Q": 0xd05a48, "v": 0xf0d070, "m": 0x3a2414, "b": 0x14101a, "i": 0xf8f0e0, "k": 0x2a1a14, "t": 0xb8884c}
BR_RAMPS = {"skin": "ABCD", "skinfar": "fghj", "shirt": "EFGH", "shirtfar": "IJKL", "cap": "MNOP", "leather": "QRST", "work": "UVWX", "boots": "abcd", "iron": "1234"}


def brute_keys():
    keys = {}
    ramps = {"ABCD": SKIN, "EFGH": SHIRTS["red"], "IJKL": [SHIRTS["red"][2], SHIRTS["red"][3], 0x3a1418, 0x24080c], "MNOP": CAP, "QRST": LEATHER, "UVWX": WORK, "abcd": BOOTS, "1234": IRON, "fghj": [SKIN[1], SKIN[2], SKIN[3], 0x4a2418]}
    for chars, ramp in ramps.items():
        for ch, rgb in zip(chars, ramp):
            keys[ch] = "#%06x" % rgb
    for ch, rgb in BR_FLAT.items():
        keys[ch] = "#%06x" % rgb
    return keys


# hand target (x, up from the feet) and the elbow's, per pose
BRUTE_HANDS = {
    "plod": ((39.0, 15.0), (37.0, 20.0)),
    "windup": ((27.0, 46.0), (37.0, 35.0)),
    "swing": ((40.0, 27.0), (39.0, 21.0)),
    "recover": ((39.0, 11.0), (37.0, 17.0)),
}

# the free arm's elbow and fist, per pose (columns from the body's middle, up from the feet): hanging by its side, flung back against the swing
BRUTE_FREE = {
    "plod": ((-11.0, 18.0), (-8.0, 11.0)),
    "windup": ((-12.5, 20.0), (-11.0, 12.0)),
    "swing": ((-13.0, 21.0), (-14.0, 13.5)),
    "recover": ((-10.0, 17.0), (-7.0, 10.0)),
}


def brute(pose="plod", legs="a", W=52, H=52):
    a = Art(W, H)
    G = H - 1
    cx = 22.0 + (2.0 if pose == "swing" else (-1.0 if pose == "windup" else 0.0))
    lean = 2.0 if pose == "swing" else (-1.5 if pose == "windup" else (1.0 if pose == "recover" else 0.0))
    if legs == "a":
        fx, bx = 3.5, -3.5
    elif legs == "b":
        fx, bx = -3.5, 3.5
    else:
        fx, bx = 2.0, -2.0
    # legs: thick work trousers, big boots with the toe forward
    for (lx, tag) in ((bx, "far"), (fx, "near")):
        hipx = cx + (3.0 if tag == "near" else -3.2)
        ankx = hipx + lx * 0.7
        lift = 1.0 if ((tag == "near" and legs == "a") or (tag == "far" and legs == "b")) else 0.0
        a.part(a.stroke(hipx, G - 19, ankx, G - 6 - lift, 9.0, 7.0), "work", cast=(tag == "near"))
        a.part(a.ellipse(ankx + 2.6, G - 3.2 - lift, 6.0, 3.6) | a.rect(ankx - 3.0, G - 7 - lift, ankx + 4.0, G - 3 - lift), "boots", cast=(tag == "near"))
        a.dots([(int(ankx) - 3 + i, G - 7 - lift) for i in range(0, 7)], "k")                  # the cuff
    # the far arm, BEHIND the torso: it reaches out past the chest with the chain
    hand, elbow = BRUTE_HANDS[pose]
    sh = (cx + 6.0 + lean, G - 25.0)
    hx, hy = hand[0] - 22.0 + cx, G - hand[1]
    ex, ey = elbow[0] - 22.0 + cx, G - elbow[1]
    a.part(a.stroke(sh[0], sh[1], ex, ey, 8.0, 7.0), "shirtfar")
    a.part(a.stroke(ex, ey, hx, hy, 6.2, 5.2), "skinfar")
    a.part(a.ellipse(hx, hy, 3.8, 3.6), "skinfar")                                               # the fist
    a.dots([(int(hx) - 2 + i, int(hy) - 1) for i in range(0, 5)], "k")
    a.part(a.rect(hx - 2.5, hy - 1.5, hx + 2.5, hy + 1.5), "leather")                          # the grip wrapped in leather
    fist = (hx, G - hy)
    # the torso: a barrel chest and a belly under a red plaid work shirt
    torso = a.poly([(cx - 12.0 + lean, G - 26), (cx - 4 + lean, G - 30), (cx + 5 + lean, G - 30), (cx + 13.0 + lean, G - 25), (cx + 12.5, G - 20), (cx + 11.0, G - 16), (cx - 11, G - 16), (cx - 12.5, G - 21)])
    a.part(torso, "shirt", cast=True)
    plaid = [(x, y) for y in range(G - 29, G - 17) for x in range(int(cx - 12), int(cx + 13)) if (x, y) in torso and (x % 4 == 1 or y % 4 == 1)]
    a.dots(plaid, "q")
    a.dots([(x, y) for (x, y) in plaid if x % 4 == 1 and y % 4 == 1], "Q")
    a.part(a.rect(cx - 11, G - 18, cx + 11.5, G - 15), "leather", cast=True)                  # the belt, with its brass buckle
    a.dots([(int(cx) + i, G - 17 + j) for i in range(0, 3) for j in range(0, 2)], "v")
    for sgn in (-1, 1):                                                                       # the suspenders
        a.part(a.stroke(cx + sgn * 5.5 + lean, G - 29, cx + sgn * 6.5, G - 17, 2.6, 2.6), "leather")
    # the head: a small head on a thick neck, a jaw like an anvil, a flat cap with the brim forward
    a.part(a.stroke(cx + 1 + lean, G - 27, cx + 2 + lean, G - 31, 8.4, 7.0), "skin")
    a.part(a.ellipse(cx + 3.0 + lean, G - 33.4, 6.6, 5.6) | a.ellipse(cx + 4.6 + lean, G - 30.0, 5.6, 3.2), "skin", cast=True)
    a.part(a.ellipse(cx + 9.4 + lean * 0.6, G - 32.0, 1.9, 2.3), "skin")                         # the nose
    a.part(a.ellipse(cx - 3.6 + lean, G - 33.4, 1.7, 2.4), "skin")                               # the ear
    a.dots([(int(cx + 5 + lean) + i, G - 30 + (1 if i > 4 else 0)) for i in range(0, 7)], "m")       # a thick moustache over a set jaw
    a.dots([(int(cx + 6 + lean) + i, G - 31) for i in range(0, 5)], "m")
    a.dots([(int(cx + 3 + lean) + i, G - 27 + (i % 2)) for i in range(0, 8, 2)], "m")             # stubble
    a.dots([(int(cx + 6 + lean) + i, G - 28) for i in range(0, 4)], "k")                          # the line of the mouth, grim
    a.dots([(int(cx + 6.0 + lean) + i, G - 35 + j) for i in range(3) for j in range(2)], "e")      # a small red glaring eye, with a hot heart
    a.dots([(int(cx + 7.0 + lean), G - 35)], "E")
    a.dots([(int(cx + 3.5 + lean) + i, G - 37 + (i // 2)) for i in range(0, 8)], "k")             # a heavy scowling brow, slanting down to the nose, over the eye
    a.dots([(int(cx + 4.5 + lean) + i, G - 38 + (i // 2)) for i in range(0, 6)], "m")
    a.part(a.ellipse(cx + 2.0 + lean, G - 39.4, 7.6, 3.6) | a.rect(cx - 5.4 + lean, G - 40, cx + 9 + lean, G - 38), "cap", cast=True)
    a.part(a.stroke(cx + 5.0 + lean, G - 38.0, cx + 13.5 + lean, G - 36.4, 2.6, 2.0), "cap", cast=True)    # the brim, forward
    # the near arm, thick, IN FRONT of the torso: the shirt sleeve rolled to the elbow, a ruddy forearm and a fist; a line round it, none where it joins the shoulder
    step = {"a": -1.5, "b": 1.5}.get(legs, 0.0)
    sh = (cx - 7.0 + lean * 0.5, G - 25.0)
    elbow, hand = BRUTE_FREE[pose]
    ex, ey = cx + elbow[0] + step * 0.5, G - elbow[1]
    hx, hy = cx + hand[0] + step, G - hand[1]
    joint = (sh[0] + 1.5, sh[1] - 1.5, 3.8)
    a.limb(a.stroke(sh[0], sh[1], ex, ey, 7.6, 6.4), "shirt", "b", joint, cast=True)
    a.limb(a.stroke(ex, ey, hx, hy, 6.0, 5.0), "skin", "b", joint, cast=True)
    a.limb(a.rect(ex - 3, ey - 2, ex + 3, ey + 2) & a.stroke(sh[0], sh[1], ex, ey, 8.0, 6.8), "shirt", "b", joint)      # the rolled cuff
    a.limb(a.ellipse(hx, hy, 3.4, 3.2), "skin", "b", joint, cast=True)                        # the fist
    a.dots([(int(hx) - 1 + i, int(hy)) for i in range(0, 3)], "D")
    return a, fist


def make_brute_sheet(path):
    frames = []
    k = brute_keys()
    for pose, legs in (("plod", "a"), ("plod", "b"), ("windup", "p"), ("swing", "p"), ("recover", "p")):
        frames.append((brute(pose, legs)[0].grid(BR_RAMPS), k))
    return sheet(frames, None, scale=5)


# ============================================================================== the whip =====================================================================

LASH = [0xb27a44, 0x8a5a30, 0x62401f, 0x3e2812]
BRASS = [0xfff0a0, 0xe8c25a, 0xb08a2a, 0x70541a]
WH_FLAT = {"r": 0xff6a54, "R": 0xb82a2c, "k": 0x2a1a10, "i": 0xfff6d8}
WH_RAMPS = {"lash": "ABCD", "wood": "EFGH", "brass": "IJKL"}
WH_KEYS = {}
for _chars, _ramp in (("ABCD", LASH), ("EFGH", WOOD), ("IJKL", BRASS)):
    for _ch, _rgb in zip(_chars, _ramp):
        WH_KEYS[_ch] = "#%06x" % _rgb
for _ch, _rgb in WH_FLAT.items():
    WH_KEYS[_ch] = "#%06x" % _rgb


def ring_set(a, cx, cy, rx, ry, thick):
    outer = a.ellipse(cx, cy, rx, ry)
    inner = a.ellipse(cx, cy + 0.2, max(rx - thick, 0.5), max(ry - thick * 0.8, 0.4))
    return outer - inner


def coil_rings(a, cx, cy, r, loops=3):
    """A face-on coil: loops of leather, each a ring, a little off-centre, so they read as one lash wound round and round."""
    for k in range(loops):
        rr = r * (1.0 - k * 0.3)
        a.part(ring_set(a, cx + k * 0.5, cy - k * 0.4, rr, rr * 0.94, 1.9), "lash", cast=(k > 0))


def whip_pickup(W=21, H=25):
    """A coiled whip, at about the size it has in his hand (a little bigger): a face-on coil of braided leather, a handle with a brass cap going up and to the right, the tail hanging with a red popper."""
    a = Art(W, H)
    a.part(a.stroke(5.4, 17.0, 4.0, 22.0, 1.8, 1.2), "lash")                                  # the tail, hanging off the coil's bottom
    a.dots([(3, 22), (3, 23), (4, 23), (2, 23), (3, 24)], "r")                                # the popper
    coil_rings(a, 8.0, 14.0, 7.0, 3)
    a.part(a.stroke(11.0, 8.4, 17.0, 2.8, 3.0, 2.8), "wood", cast=True)                        # the handle, over the coil
    a.dots([(13, 7), (15, 5), (14, 7), (16, 5)], "k")                                          # its braided binding
    a.part(a.stroke(17.4, 3.0, 19.0, 1.6, 2.8, 2.8), "brass", cast=True)                       # the brass cap
    a.part(a.stroke(10.4, 9.0, 11.6, 8.0, 3.0, 3.0), "brass", cast=True)                       # the ferrule where the lash goes in
    return a


def whip_held(W=24, H=22):
    """In his fist, not in use: the handle points forward and up (the fist is at column 5, row 8), a coil at his hip behind it."""
    a = Art(W, H)
    coil_rings(a, 6.0, 15.0, 5.2, 2)
    a.part(a.stroke(4.0, 9.0, 13.0, 5.0, 3.0, 2.8), "wood", cast=True)
    a.dots([(7, 8), (9, 7), (11, 6)], "k")
    a.part(a.stroke(13.4, 5.0, 15.0, 4.2, 3.0, 3.0), "brass", cast=True)
    a.part(a.stroke(4.0, 10.0, 5.5, 13.0, 2.0, 2.0), "lash")
    return a


def whip_use(W=24, H=22):
    """In his fist while he cracks it: ONLY the handle (the lash is out in the air, drawn by draw_whip_lash from the handle's tip); the coil is gone from his hip. Same fist, same handle as whip_held."""
    a = Art(W, H)
    a.part(a.stroke(4.0, 9.0, 13.0, 5.0, 3.0, 2.8), "wood", cast=True)
    a.dots([(7, 8), (9, 7), (11, 6)], "k")
    a.part(a.stroke(13.4, 5.0, 15.0, 4.2, 3.0, 3.0), "brass", cast=True)
    a.part(a.stroke(3.2, 9.4, 4.6, 10.2, 2.6, 2.6), "lash")                                   # the end of the leather, wrapped round the butt
    return a


def emit_whip():
    import os
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    frames = [("whip_pickup", whip_pickup().grid(WH_RAMPS)), ("whip_held", whip_held().grid(WH_RAMPS)), ("whip_use", whip_use().grid(WH_RAMPS))]
    h, c = write_pair("whip_art", "The Whip's hand-shaded pictures: hanging coiled on its peg, and in his fist.", frames, [("whip_keys", WH_KEYS)])
    open(os.path.join(root, "include/render/whip_art.h"), "w").write(h)
    open(os.path.join(root, "src/render/whip_art.c"), "w").write(c)
    print("wrote whip_art")


# ================================================================================ emit =================================================================

def c_rows(name, rows):
    body = ",\n".join('    "%s"' % r for r in rows)
    return "static const char *const %s[%d] = {\n%s,\n};\n" % (name, len(rows), body)


def c_keys(name, keys):
    items = ", ".join("{ '%s', 0x%s }" % (ch, rgb[1:]) for ch, rgb in sorted(keys.items()))
    return "static const WreckKey %s[] = { %s, { 0, 0 } };\n" % (name, items)


def write_pair(stem, header_comment, frames, key_sets, extra_h="", extra_c=""):
    """frames: list of (c_name, rows); key_sets: list of (c_name, keys)."""
    h = "/*\n * %s.[ch] - %s Generated by tools/stables_art.py: edit the generator, not this file.\n */\n" % (stem, header_comment)
    guard = "BERNIE_%s_H" % stem.upper()
    h += "#ifndef %s\n#define %s\n\n#include \"render/shape_art.h\"\n\n" % (guard, guard)
    for name, rows in frames:
        h += "extern const ShapeArt art_%s;\n" % name
    h += "\n"
    for name, keys in key_sets:
        h += "extern const WreckKey *const k_%s;\n" % name
    h += extra_h + "\n#endif /* %s */\n" % guard
    c = "/*\n * %s.[ch] - generated by tools/stables_art.py (see %s.h).\n */\n#include \"render/%s.h\"\n\n" % (stem, stem, stem)
    for name, rows in frames:
        c += c_rows("k_%s_rows" % name, rows)
        c += "const ShapeArt art_%s = { k_%s_rows, %d, %d };\n\n" % (name, name, len(rows[0]), len(rows))
    for name, keys in key_sets:
        c += c_keys("k_%s_table" % name, keys)
        c += "const WreckKey *const k_%s = k_%s_table;\n\n" % (name, name)
    c += extra_c
    return h, c


def emit_all():
    import os
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    # ---- calf: four frames, three coats ----
    frames, key_sets = [], []
    coats = ("tan", "chestnut", "grey")
    for name, kw in (("calf_stand_a", {}), ("calf_stand_b", {"bob": 1})):
        pose = kw.get("pose", "stand")
        kw2 = {k: v for k, v in kw.items() if k != "pose"}
        frames.append((name, calf(pose=pose, **kw2).grid(CALF_RAMPS)))
    for i, coat in enumerate(coats):
        key_sets.append(("calf_keys_%d" % i, calf_keys(coat)))
    h, c = write_pair("calf_art", "The reindeer calves' hand-shaded frames: standing (two breaths), three coats (the same calf before and after it is freed).", frames, key_sets)
    open(os.path.join(root, "include/render/calf_art.h"), "w").write(h)
    open(os.path.join(root, "src/render/calf_art.c"), "w").write(c)
    # ---- scarecrow: seven frames, three looks, the tines' tip for the glint ----
    frames, key_sets = [], []
    spec = (("front_a", "front", "a"), ("front_b", "front", "b"), ("front_p", "front", "p"), ("lift", "lift", "p"), ("cock", "cock", "p"), ("half", "half", "p"), ("thrust", "thrust", "p"))
    tips = []
    for name, pose, legs in spec:
        art, tip = scarecrow(pose, legs)
        frames.append(("scarecrow_" + name, art.grid(SC_RAMPS)))
        tips.append(tip)
    for i, (shirt, hat, pants) in enumerate(SC_LOOKS):
        key_sets.append(("scarecrow_keys_%d" % i, scarecrow_keys(shirt, hat, pants)))
    extra_h = "\n/* Where each frame's tines end (column, row from the top), for the glint: front_a, front_b, front_p, lift, cock, half, thrust. */\nextern const int k_scarecrow_tip_x[7];\nextern const int k_scarecrow_tip_y[7];\n"
    extra_c = "const int k_scarecrow_tip_x[7] = { %s };\nconst int k_scarecrow_tip_y[7] = { %s };\n" % (", ".join(str(int(t[0])) for t in tips), ", ".join(str(int(t[1])) for t in tips))
    h, c = write_pair("scarecrow_art", "The Straw Scarecrow's hand-shaded frames: the shuffle (two steps and standing), the fork lifted, cocked, driven and thrust; three looks.", frames, key_sets, extra_h, extra_c)
    open(os.path.join(root, "include/render/scarecrow_art.h"), "w").write(h)
    open(os.path.join(root, "src/render/scarecrow_art.c"), "w").write(c)
    # ---- brute: five frames, the hand that holds the chain ----
    frames = []
    hands = []
    for name, pose, legs in (("plod_a", "plod", "a"), ("plod_b", "plod", "b"), ("windup", "windup", "p"), ("swing", "swing", "p"), ("recover", "recover", "p")):
        art, hand = brute(pose, legs)
        frames.append(("brute_" + name, art.grid(BR_RAMPS)))
        hands.append(hand)
    extra_h = "\n/* The fist that holds the chain, per frame (column, px up from the feet): plod_a, plod_b, windup, swing, recover. */\nextern const int k_brute_hand_x[5];\nextern const int k_brute_hand_up[5];\n"
    extra_c = "const int k_brute_hand_x[5] = { %s };\nconst int k_brute_hand_up[5] = { %s };\n" % (", ".join(str(int(round(t[0]))) for t in hands), ", ".join(str(int(round(t[1]))) for t in hands))
    h, c = write_pair("brute_art", "The Stable Hand Brute's hand-shaded frames: the plod (two steps), the wind-up, the swing and the recovery.", frames, [("brute_keys", brute_keys())], extra_h, extra_c)
    open(os.path.join(root, "include/render/brute_art.h"), "w").write(h)
    open(os.path.join(root, "src/render/brute_art.c"), "w").write(c)
    print("wrote calf_art, scarecrow_art, brute_art")


if __name__ == "__main__" and len(sys.argv) >= 2 and sys.argv[1] == "emit":
    emit_all()
    emit_whip()


if __name__ == "__main__" and len(sys.argv) >= 3 and sys.argv[1] == "preview":
    which = sys.argv[3] if len(sys.argv) > 3 else "calf"
    if which == "calf":
        frames = []
        for coat in ("tan", "chestnut", "grey"):
            keys = calf_keys(coat)
            for pose, kw in (("stand", {}), ("hop", {"scarf": True})):
                frames.append((calf(pose=pose, **kw).grid(CALF_RAMPS), keys))
        sheet(frames, None, scale=5).save(sys.argv[2])
    elif which == "whip":
        k = WH_KEYS
        sheet([(whip_pickup().grid(WH_RAMPS), k), (whip_held().grid(WH_RAMPS), k), (whip_use().grid(WH_RAMPS), k)], None, scale=10).save(sys.argv[2])
    elif which == "brute":
        make_brute_sheet(sys.argv[2]).save(sys.argv[2])
    elif which == "scarecrow":
        make_scarecrow_sheet(sys.argv[2]).save(sys.argv[2])


