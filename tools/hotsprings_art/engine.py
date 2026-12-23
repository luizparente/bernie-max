"""engine.py - the shading engine of the Hot Springs' hand-shaded art (tools/hotsprings_art/).

A picture is a stack of PARTS (ellipses, strokes, polygons) painted back to front into a grid, then hand-placed DETAILS (small ASCII stamps: eyes, brows, mouths) on top.
Every part is given volume: a dome-shaped height field grown from its own outline, lit from the UPPER RIGHT (the project's light), quantised to the part's four tones. A part
in front casts a one-pixel seam of the deeper tone onto the part behind it. A limb also gets a true line (`limb_line`), open where it joins the body. A picture is described facing RIGHT; its
left-facing twin is made by mirroring the SHAPES and shading again, so the light stays upper right whichever way a creature looks.
"""
import math

LIGHT = (0.52, -0.66, 0.54)          # towards the light: right, up, and toward the viewer
_n = math.sqrt(sum(c * c for c in LIGHT))
LIGHT = tuple(c / _n for c in LIGHT)


def h2(x, y, s=0):
    """A small deterministic hash."""
    v = (x * 73856093) ^ (y * 19349663) ^ (s * 83492791)
    v &= 0xffffffff
    v ^= v >> 13
    v = (v * 0x5bd1e995) & 0xffffffff
    return v ^ (v >> 15)


BAYER = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))


def bayer(x, y):
    return BAYER[y & 3][x & 3]


# ---------------------------------------------------------------- shapes (sets of pixels) ----------------------------------------------------------------

def ellipse(cx, cy, rx, ry, tilt=0.0):
    out = set()
    c, s = math.cos(tilt), math.sin(tilt)
    r = int(max(rx, ry)) + 2
    for y in range(int(cy) - r, int(cy) + r + 1):
        for x in range(int(cx) - r, int(cx) + r + 1):
            dx, dy = x + 0.5 - cx, y + 0.5 - cy
            u, v = dx * c + dy * s, -dx * s + dy * c
            if (u / rx) ** 2 + (v / ry) ** 2 <= 1.0:
                out.add((x, y))
    return out


def stroke(pts, widths):
    """A thick polyline: `pts` [(x,y),...], `widths` one per point (diameters)."""
    out = set()
    for i in range(len(pts) - 1):
        (x0, y0), (x1, y1) = pts[i], pts[i + 1]
        t0, t1 = widths[i], widths[i + 1]
        steps = int(max(abs(x1 - x0), abs(y1 - y0)) * 3) + 1
        for k in range(steps + 1):
            u = k / steps
            cx, cy, r = x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, (t0 + (t1 - t0) * u) / 2.0
            for y in range(int(cy - r) - 1, int(cy + r) + 2):
                for x in range(int(cx - r) - 1, int(cx + r) + 2):
                    if (x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2 <= r * r:
                        out.add((x, y))
    return out


def poly(pts):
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


def rect(x0, y0, x1, y1):
    return {(x, y) for y in range(int(y0), int(y1)) for x in range(int(x0), int(x1))}


def arc(cx, cy, rx, ry, a0, a1, width):
    """A thick elliptical arc from angle a0 to a1 (radians, y down)."""
    n = 24
    pts = [(cx + math.cos(a0 + (a1 - a0) * i / n) * rx, cy + math.sin(a0 + (a1 - a0) * i / n) * ry) for i in range(n + 1)]
    return stroke(pts, [width] * len(pts))


def tufts(pixels, spacing, seed, directions=((-1, 0), (-1, 1), (0, -1), (1, -1)), length=1):
    """Fur: small spikes pushed out of a shape's edge in the given directions, about one every `spacing` edge pixels."""
    out = set(pixels)
    edge = sorted(p for p in pixels if any((p[0] + dx, p[1] + dy) not in pixels for dx, dy in directions))
    for x, y in edge:
        if h2(x, y, seed) % spacing == 0:
            for dx, dy in directions:
                if (x + dx, y + dy) not in pixels:
                    for k in range(1, length + 1):
                        out.add((x + dx * k, y + dy * k))
                    break
    return out


# ---------------------------------------------------------------- the picture ----------------------------------------------------------------

class Picture:
    def __init__(self, w, h, mirror=False):
        self.w, self.h, self.mirror = w, h, mirror
        self.items = []
        self.dx = self.dy = 0          # an offset applied to everything added from now on (bobbing, leaning)

    def _move(self, pixels):
        return {(x + self.dx, y + self.dy) for x, y in pixels}

    def part(self, pixels, ramp, radius=4.0, seam=True, fur=0, bias=0.0, gloss=False, soft=False, flat=None, clip=None, line=False, joint=None):
        """A shaded form. ramp = (light, mid, dark, deep[, shine]). radius: how round (px). fur: strand texture density (0 none). bias: darkens (+) or lights (-) it.
        gloss: a wet highlight where it faces the light most. soft: dither between the tones. flat: a tone index instead of shading.
        joint: (x, y, radius), where a limb joins the body: no seam is cast there, so its outline stays open."""
        px = self._move(pixels)
        if clip is not None:
            px &= self._move(clip)
        if joint is not None:
            joint = (joint[0] + self.dx, joint[1] + self.dy, joint[2])
        self.items.append(("part", px, ramp, radius, seam, fur, bias, gloss, soft, flat, line, joint))
        return self

    def limb_start(self):
        """A mark: the parts added from here to limb_line() are one limb."""
        return len(self.items)

    def limb_line(self, start, joint, colour):
        """The line round one limb, on whatever it lies over, in the outline's own colour. joint: (x, y, radius), where the limb joins the body: no line there.
        A part with a seam added afterwards is in front of the limb and covers its line; surface detail (stamps, dots, seamless parts) never breaks it."""
        px = set()
        for item in self.items[start:]:
            if item[0] == "part":
                px |= item[1]
        self.items.append(("limb_line", px, (joint[0] + self.dx, joint[1] + self.dy, joint[2]), colour))
        return self

    def dots(self, pts, colour):
        self.items.append(("dots", self._move(set((int(x), int(y)) for x, y in pts)), colour))
        return self

    def stamp(self, x, y, rows, colours):
        """Hand-placed detail: `rows` of characters with its top left at (x, y); '.' leaves what is there; `colours` maps a character to 0xRRGGBB."""
        cells = {}
        for j, row in enumerate(rows):
            for i, ch in enumerate(row):
                if ch != ".":
                    cells[(int(x) + i + self.dx, int(y) + j + self.dy)] = colours[ch]
        self.items.append(("stamp", cells))
        return self

    # ---- rendering ----
    @staticmethod
    def _heights(px, radius):
        """Distance of every pixel of the part to its outside, then a dome profile."""
        outside = set()
        for x, y in px:
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    if (x + dx, y + dy) not in px:
                        outside.add((x + dx, y + dy))
        out = {}
        border = list(outside)
        for x, y in px:
            d2 = min((x - a) ** 2 + (y - b) ** 2 for a, b in border) if border else 1
            d = min(math.sqrt(d2) - 0.5, radius)
            out[(x, y)] = math.sqrt(max(d * (2 * radius - d), 0.0))
        return out

    def grid(self):
        flip = (lambda p: (self.w - 1 - p[0], p[1])) if self.mirror else (lambda p: p)
        colour = {}
        owner = {}
        lines = {}                     # pixel -> the colour of a limb's line there
        for index, item in enumerate(self.items):
            if item[0] == "dots":
                for p in item[1]:
                    q = flip(p)
                    colour[q] = item[2]
                    owner[q] = index
                continue
            if item[0] == "limb_line":
                _, limb, (jx, jy, jr), ink = item
                if self.mirror:
                    jx = self.w - 1 - jx
                limb = {flip(p) for p in limb}
                for x, y in limb:
                    for q in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                        if q not in limb and q in owner and self.items[owner[q]][0] == "part" and math.hypot(q[0] - jx, q[1] - jy) > jr:
                            lines[q] = ink
                            colour[q] = ink
                continue
            if item[0] == "stamp":
                for p, c in item[1].items():
                    q = flip(p)
                    colour[q] = c
                    owner[q] = index
                continue
            _, px, ramp, radius, seam, fur, bias, gloss, soft, flat, line, joint = item
            if joint is not None and self.mirror:
                joint = (self.w - 1 - joint[0], joint[1], joint[2])
            px = {flip(p) for p in px}
            if not px:
                continue
            hs = self._heights(px, radius)
            ys = [p[1] for p in px]
            y0, y1 = min(ys), max(ys)
            if seam:                                                # what it casts on what is behind it: the pixels just left of and under it
                for x, y in px:
                    for q in ((x - 1, y), (x, y + 1), (x - 1, y + 1), (x + 1, y), (x, y - 1)):
                        if joint is not None and math.hypot(q[0] - joint[0], q[1] - joint[1]) <= joint[2]:
                            continue
                        if q not in px and q in owner and self.items[owner[q]][0] == "part":
                            strong = line or q in ((x - 1, y), (x, y + 1), (x - 1, y + 1))
                            back = self.items[owner[q]][2]
                            colour[q] = back[3] if strong else back[2]
            for x, y in px:
                if flat is not None:
                    tone = flat
                    lam = 0
                else:
                    def at(a, b):
                        return hs.get((a, b), 0.0)
                    gx = (at(x + 1, y) - at(x - 1, y)) * 0.5 + (at(x + 1, y - 1) - at(x - 1, y - 1) + at(x + 1, y + 1) - at(x - 1, y + 1)) * 0.25
                    gy = (at(x, y + 1) - at(x, y - 1)) * 0.5 + (at(x - 1, y + 1) - at(x - 1, y - 1) + at(x + 1, y + 1) - at(x + 1, y - 1)) * 0.25
                    nx, ny, nz = -gx * 0.75, -gy * 0.75, 1.0
                    ln = math.sqrt(nx * nx + ny * ny + nz * nz)
                    lam = (nx * LIGHT[0] + ny * LIGHT[1] + nz * LIGHT[2]) / ln
                    lam -= bias + 0.20 * ((y - y0) / max(1, y1 - y0) - 0.45)
                    if soft:
                        lam += (bayer(x, y) - 7.5) / 110.0
                    if fur:
                        v = h2(x, (y + (x % 3)) // 2, fur)
                        if v % 7 == 0:
                            lam += 0.14
                        elif v % 7 == 1:
                            lam -= 0.13
                    tone = 0 if lam > 0.80 else (1 if lam > 0.52 else (2 if lam > 0.24 else 3))
                c = ramp[tone]
                if gloss and len(ramp) > 4 and flat is None and lam > 0.93:
                    c = ramp[4]
                colour[(x, y)] = c
                owner[(x, y)] = index
                if seam:                                            # in front of whatever line ran here
                    lines.pop((x, y), None)
        colour.update(lines)
        out = [[None] * self.w for _ in range(self.h)]
        for (x, y), c in colour.items():
            if 0 <= x < self.w and 0 <= y < self.h:
                out[y][x] = c
        return out

    def clipped(self):
        """True when something fell outside the picture (a test while designing)."""
        for item in self.items:
            keys = item[1]
            for x, y in keys:
                if not (0 <= x < self.w and 0 <= y < self.h):
                    return True
        return False


# ---------------------------------------------------------------- preview ----------------------------------------------------------------

def inked(grid, ink=0x0e1622, rim=46):
    """What the game's shape canvas does: a one pixel outline round the whole, and a warm rim on the top edges."""
    h, w = len(grid), len(grid[0])
    out = [[None] * (w + 2) for _ in range(h + 2)]
    for y in range(h):
        for x in range(w):
            c = grid[y][x]
            if c is None:
                continue
            if rim and (y == 0 or grid[y - 1][x] is None):
                c = mix(c, 0xfff4d0, rim)
            out[y + 1][x + 1] = c
    for y in range(h + 2):
        for x in range(w + 2):
            if out[y][x] is not None:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                a, b = x + dx - 1, y + dy - 1
                if 0 <= a < w and 0 <= b < h and grid[b][a] is not None:
                    out[y][x] = ink
                    break
    return out


def mix(a, b, t):
    r = ((a >> 16 & 255) * (256 - t) + (b >> 16 & 255) * t) >> 8
    g = ((a >> 8 & 255) * (256 - t) + (b >> 8 & 255) * t) >> 8
    bl = ((a & 255) * (256 - t) + (b & 255) * t) >> 8
    return (r << 16) | (g << 8) | bl


def sheet(path, rows, scale=6, grounds=(0x2a2440, 0xb8d8d0), pad=3, ink=True):
    """rows: list of lists of grids. Each row is drawn once on each ground."""
    from PIL import Image
    rows = [[inked(g) if ink else g for g in r] for r in rows]
    widths = [sum(len(g[0]) + pad for g in r) + pad for r in rows]
    heights = [max(len(g) for g in r) + pad for r in rows]
    W = max(widths)
    H = sum(heights) * len(grounds) + pad
    im = Image.new("RGB", (W, H), (60, 60, 70))
    y = 0
    for ground in grounds:
        gc = (ground >> 16 & 255, ground >> 8 & 255, ground & 255)
        for r, hh in zip(rows, heights):
            for yy in range(y, y + hh):
                for xx in range(W):
                    im.putpixel((xx, yy), gc)
            x = pad
            for g in r:
                base = y + hh - len(g)
                for j, line in enumerate(g):
                    for i, c in enumerate(line):
                        if c is not None:
                            im.putpixel((x + i, base + j), (c >> 16 & 255, c >> 8 & 255, c & 255))
                x += len(g[0]) + pad
            y += hh
    im.resize((W * scale, H * scale), Image.NEAREST).save(path)
