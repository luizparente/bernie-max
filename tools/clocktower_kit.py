"""clocktower_kit.py - the small drawing kit behind tools/clocktower_art.py.

A picture is a stack of PARTS painted back to front into a grid. Every part belongs to a MATERIAL (a five-tone ramp: glint, lit, mid, shade, deep) and is shaded by itself,
always from the upper right: how far a pixel is from its part's lit edge, against how far from its shadow edge, picks the tone. A part may also CONTOUR what is under it
(the pixels it touches go to their own deep tone), which separates limbs without black lines; the game adds the one ink outline round the whole creature (shape_canvas).
Single pixels and 1 px lines are hand-placed on top (rivets, engravings, glints).
"""
import math

GLINT, LIT, MID, SHADE, DEEP = 0, 1, 2, 3, 4

MATERIALS = {
    "brass":     [0xfff6bc, 0xf4c654, 0xcb8a2a, 0x8c5418, 0x50300e],
    "shell":     [0xfff6bc, 0xf4c654, 0xcb8a2a, 0x8c5418, 0x50300e],     # the beetle's wheel (swapped for its variants)
    "shellrim":  [0xf0c090, 0xc8844c, 0x9a5832, 0x683420, 0x3c1c12],
    "gold":      [0xfffce0, 0xffdc6a, 0xe0a42c, 0xa46a14, 0x603a08],
    "bronze":    [0xf0c090, 0xc8844c, 0x9a5832, 0x683420, 0x3c1c12],
    "umber":     [0xc89c78, 0x9c6c4a, 0x704630, 0x4c2a1e, 0x2c1610],
    "verdigris": [0xd0f8e2, 0x74ceb2, 0x419a88, 0x276a62, 0x144240],
    "steel":     [0xfbfdff, 0xc4cce0, 0x8c96b0, 0x5a627e, 0x343a52],
    "blued":     [0xb8d8ff, 0x5c8ce0, 0x3458b0, 0x223678, 0x121c48],
    "ruby":      [0xffe0d0, 0xff6a50, 0xe8241c, 0x9a1012, 0x52060c],
    "oak":       [0xffe0a8, 0xeaac60, 0xc07636, 0x8c4a22, 0x562a14],
    "vest":      [0xff9a88, 0xe8483c, 0xb41e26, 0x7c0e1e, 0x480812],
    "walnut":    [0xdca870, 0xb07440, 0x84502a, 0x5a321a, 0x32180c],
    "chestnut":  [0xeca060, 0xc4683a, 0x9a4426, 0x6c2a18, 0x40160c],
    "cream":     [0xfffdf0, 0xf6e8c4, 0xdcc494, 0xae9468, 0x766046],
    "teal":      [0x9cecd8, 0x3cbca4, 0x1e8c80, 0x125c5c, 0x0a3638],
    "crimson":   [0xff9a84, 0xe4483a, 0xb42028, 0x7c101e, 0x480812],
    "plum":      [0xdcb0f0, 0xa068c8, 0x744298, 0x4c2868, 0x2c1440],
    "stone":     [0xfaf2dc, 0xcec2ac, 0x9a9092, 0x675c78, 0x423656],
    "membrane":  [0xd8c4b4, 0xa89294, 0x7c6680, 0x564466, 0x362846],
    "moss":      [0xd0e470, 0x94b84c, 0x628c38, 0x40642c, 0x263e20],
    "leather":   [0xd09458, 0xa06634, 0x744420, 0x4c2a14, 0x2c160a],
    "iron":      [0xdce0ea, 0x9a9eb2, 0x6a6c84, 0x46465c, 0x2a2838],
    "fur":       [0xece4e4, 0xc4b4b8, 0x988690, 0x6c5a6a, 0x46364a],
    "pink":      [0xffe4e0, 0xffb4b0, 0xe8848e, 0xb45a6c, 0x763648],
    "glass":     [0xffffff, 0xe0f6ff, 0xa8d8ee, 0x6ea4c8, 0x44709c],
    "ink":       [0x6a4634, 0x44281c, 0x2e1a12, 0x1c0e0a, 0x100806],
    "white":     [0xffffff, 0xfdfaf0, 0xe8e2d8, 0xbcb4b4, 0x847c88],
    "amber":     [0xfffbe0, 0xffe27a, 0xffb430, 0xd87818, 0x8a4410],
}


class Art:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.cells = {}                 # (x, y) -> (material, tone)

    # ------------------------------------------------------------------ shapes (sets of pixels)
    @staticmethod
    def ellipse(cx, cy, rx, ry, angle=0.0):
        out = set()
        c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
        r = int(max(rx, ry)) + 2
        for y in range(int(cy) - r, int(cy) + r + 1):
            for x in range(int(cx) - r, int(cx) + r + 1):
                dx, dy = x + 0.5 - cx, y + 0.5 - cy
                u, v = dx * c + dy * s, -dx * s + dy * c
                if (u / rx) ** 2 + (v / ry) ** 2 <= 1.0:
                    out.add((x, y))
        return out

    @staticmethod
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

    @staticmethod
    def stroke(x0, y0, x1, y1, t0, t1=None):
        """A thick tapering limb from (x0, y0) to (x1, y1), t0 wide at the start, t1 at the end."""
        t1 = t0 if t1 is None else t1
        out = set()
        steps = int(max(abs(x1 - x0), abs(y1 - y0)) * 4) + 1
        for i in range(steps + 1):
            u = i / steps
            cx, cy, r = x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, (t0 + (t1 - t0) * u) / 2.0
            for y in range(int(cy - r) - 1, int(cy + r) + 2):
                for x in range(int(cx - r) - 1, int(cx + r) + 2):
                    if (x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2 <= r * r:
                        out.add((x, y))
        return out

    @staticmethod
    def chain_of(pts, t0, t1=None):
        t1 = t0 if t1 is None else t1
        out = set()
        n = len(pts) - 1
        for i in range(n):
            a, b = t0 + (t1 - t0) * i / n, t0 + (t1 - t0) * (i + 1) / n
            out |= Art.stroke(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], a, b)
        return out

    @staticmethod
    def rect(x0, y0, x1, y1):
        return {(x, y) for y in range(int(y0), int(y1)) for x in range(int(x0), int(x1))}

    @staticmethod
    def line_px(x0, y0, x1, y1):
        x0, y0, x1, y1 = int(round(x0)), int(round(y0)), int(round(x1)), int(round(y1))
        out = []
        dx, dy = abs(x1 - x0), -abs(y1 - y0)
        sx, sy = 1 if x0 < x1 else -1, 1 if y0 < y1 else -1
        err = dx + dy
        while True:
            out.append((x0, y0))
            if x0 == x1 and y0 == y1:
                return out
            e2 = 2 * err
            if e2 >= dy:
                err += dy
                x0 += sx
            if e2 <= dx:
                err += dx
                y0 += sy

    # ------------------------------------------------------------------ painting
    def inside(self, x, y):
        return 0 <= x < self.w and 0 <= y < self.h

    def part(self, pixels, mat, mode="round", contour=True, bias=0):
        """Paints a shaded part. mode: round (a volume), bevel (a plate), flat (tone = 2 + bias)."""
        px = set(pixels)
        if contour:
            for (x, y) in px:
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    q = (x + dx, y + dy)
                    if q not in px and q in self.cells:
                        m, _ = self.cells[q]
                        self.cells[q] = (m, DEEP)
        for (x, y) in px:
            if not self.inside(x, y):
                continue
            if mode == "flat":
                tone = MID
            elif mode == "bevel":
                top, right = (x, y - 1) not in px, (x + 1, y) not in px
                bottom, left = (x, y + 1) not in px, (x - 1, y) not in px
                if top or (right and not bottom):
                    tone = LIT
                    if top and (x + 1, y) not in px:
                        tone = GLINT
                elif bottom or left:
                    tone = SHADE
                else:
                    tone = MID
            else:
                a = 0
                while (x + a + 1, y - a - 1) in px:
                    a += 1
                b = 0
                while (x - b - 1, y + b + 1) in px:
                    b += 1
                t = (a + 0.5) / (a + b + 1.0)
                tone = LIT if t < 0.24 else (MID if t < 0.58 else (SHADE if t < 0.84 else DEEP))
                if (x, y - 1) not in px and a == 0 and b >= 3:
                    tone = GLINT
                elif (x, y - 1) not in px and tone > LIT:
                    tone -= 1                                   # the top edge catches the light
                elif (x, y + 1) not in px and tone < DEEP:
                    tone += 1
            tone = max(0, min(4, tone + bias))
            self.cells[(x, y)] = (mat, tone)
        return self

    def px(self, x, y, mat, tone):
        x, y = int(math.floor(x)), int(math.floor(y))
        if self.inside(x, y):
            self.cells[(x, y)] = (mat, tone)
        return self

    def dots(self, pts, mat, tone):
        for x, y in pts:
            self.px(x, y, mat, tone)
        return self

    def line(self, pts, mat, tone, only_on=False):
        """A 1 px polyline; only_on keeps it to pixels already painted (an engraving)."""
        for i in range(len(pts) - 1):
            for x, y in self.line_px(*pts[i], *pts[i + 1]):
                if not only_on or (x, y) in self.cells:
                    self.px(x, y, mat, tone)
        return self

    def shade(self, pixels, delta):
        """Darkens (delta > 0) or lightens what is already painted there."""
        for p in pixels:
            if p in self.cells:
                m, t = self.cells[p]
                self.cells[p] = (m, max(0, min(4, t + delta)))
        return self

    def recolour(self, pixels, mat, delta=0):
        """What is painted there turns to another material, keeping its shading (patina, moss, paint)."""
        for p in pixels:
            if p in self.cells:
                _, t = self.cells[p]
                self.cells[p] = (mat, max(0, min(4, t + delta)))
        return self


# ---------------------------------------------------------------------- output
KEY_POOL = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!#$%&()*+,-/:;<=>@[]^_{|}~"


def key_table(frames):
    """The (material, tone) pairs used by the frames -> one character each."""
    used = sorted({cell for f in frames for layer in layers_of(f) for cell in layer.cells.values()})
    if len(used) > len(KEY_POOL):
        raise SystemExit("too many colours: %d" % len(used))
    return {cell: KEY_POOL[i] for i, cell in enumerate(used)}


def rows_of(layer, keys):
    return ["".join(keys[layer.cells[(x, y)]] if (x, y) in layer.cells else "." for x in range(layer.w)) for y in range(layer.h)]


def colour(cell, swap=None):
    mat, tone = cell
    if swap and mat in swap:
        mat = swap[mat]
    return MATERIALS[mat][tone]


def rgb(v):
    return ((v >> 16) & 255, (v >> 8) & 255, v & 255)


def mix(a, b, t):
    return tuple((a[i] * (256 - t) + b[i] * t) // 256 for i in range(3))


def layers_of(frame):
    """A frame is one Art, or a list of them back to front: the game inks a line round every layer where it passes over the one behind (shape_canvas groups)."""
    return frame if isinstance(frame, (list, tuple)) else [frame]


def size_of(frame):
    a = layers_of(frame)[0]
    return a.w, a.h


def render(frame, swap=None, outline=0x1c0e0a, rim=46):
    """The frame as the game draws it (shape_canvas): the cells, a one pixel ink outline round them and between layers, a rim of light on each layer's top edges. {(x, y): (r, g, b)}, offset by 1."""
    cells = {}
    for i, layer in enumerate(layers_of(frame)):
        for p, cell in layer.cells.items():
            cells[p] = (cell, i)
    out = {}
    ink = rgb(outline)
    around = set(cells)
    for x, y in cells:
        around |= {(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)}
    for x, y in around:
        here = cells.get((x, y))
        is_ink = False
        for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            n = cells.get(q)
            if n is not None and (here is None or n[1] > here[1]):
                is_ink = True
        if is_ink:
            out[(x + 1, y + 1)] = ink
        elif here is not None:
            c = rgb(colour(here[0], swap))
            above = cells.get((x, y - 1))
            if rim and (above is None or above[1] != here[1]):
                c = mix(c, (0xff, 0xf4, 0xd0), rim)
            out[(x + 1, y + 1)] = c
    return out


def contact_sheet(rows, scale=8, bgs=((20, 28, 62), (150, 116, 80)), pad=3, one_x=True):
    """rows: a list of rows, each a list of (frame, swap). Draws each row on a dark and a warm ground at `scale`, and once at 1x underneath."""
    from PIL import Image
    widths = [sum(size_of(f)[0] + 2 + pad for f, _ in r) + pad for r in rows]
    width = max(widths)
    heights = [max(size_of(f)[1] + 2 for f, _ in r) + 2 * pad for r in rows]
    big = Image.new("RGB", (width * scale, sum(h * scale for h in heights)), (60, 60, 70))
    y0 = 0
    for i, r in enumerate(rows):
        im = Image.new("RGB", (width, heights[i]), bgs[i % len(bgs)])
        x = pad
        for frame, swap in r:
            for (px_, py_), c in render(frame, swap).items():
                im.putpixel((x + px_, pad + py_), c)
            x += size_of(frame)[0] + 2 + pad
        big.paste(im.resize((width * scale, heights[i] * scale), Image.NEAREST), (0, y0))
        y0 += heights[i] * scale
    if one_x:
        small = Image.new("RGB", (width, sum(heights)), (20, 28, 62))
        y = 0
        for i, r in enumerate(rows):
            x = pad
            for frame, swap in r:
                for (px_, py_), c in render(frame, swap).items():
                    small.putpixel((x + px_, y + pad + py_), c)
                x += size_of(frame)[0] + 2 + pad
            y += heights[i]
        small = small.resize((small.width * 2, small.height * 2), Image.NEAREST)
        out = Image.new("RGB", (max(big.width, small.width), big.height + small.height + 8), (60, 60, 70))
        out.paste(big, (0, 0))
        out.paste(small, (0, big.height + 8))
        return out
    return big


# ---------------------------------------------------------------------- C files
def c_art(name, frames, keys):
    """The static rows and the ShapeArt of one frame list `name`."""
    out = []
    for fname, frame in frames:
        out.append("static const char *const k_%s_%s_rows[] = {" % (name, fname))
        for r in rows_of(frame, keys):
            out.append('    "%s",' % r)
        out.append("};")
    for fname, frame in frames:
        out.append("const ShapeArt art_%s_%s = { k_%s_%s_rows, %d, %d };" % (name, fname, name, fname, frame.w, frame.h))
    return "\n".join(out)


def c_keys(symbol, keys, swap=None):
    out = ["const WreckKey %s[] = {" % symbol]
    line = "   "
    for cell, ch in keys.items():
        item = " { '%s', 0x%06x }," % ("\\'" if ch == "'" else ch, colour(cell, swap))
        if len(line) + len(item) > 150:
            out.append(line)
            line = "   "
        line += item
    out.append(line)
    out.append("    { 0, 0 }")
    out.append("};")
    return "\n".join(out)
