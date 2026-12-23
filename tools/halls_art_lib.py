"""halls_art_lib.py - the little pixel rasteriser behind halls_art.py (the Snow Queen's Halls' creature art).

A frame is a grid of pixels, each a (role, tone) pair: the role names a material (porcelain, coat, gold...), the tone 0..4 runs from the specular highlight to the deep shade. Shapes are given in the creature's
own frame (x ahead of its middle, up above its feet) and shaded as solids lit from the UPPER RIGHT (the project's light). Faceted glass and ice are polygons with a tone of their own per facet. No outline is
drawn here: the game inks the whole creature (render/shape_canvas); `line=True` draws the inner seam where a part crosses one behind it, in that part's own deep tone.
"""
import math

LIGHT = (0.56, -0.62, 0.55)         # toward the light: right, up (y is down on screen), toward the viewer
_n = math.sqrt(sum(c * c for c in LIGHT))
LIGHT = tuple(c / _n for c in LIGHT)
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def tone_of(lambert, x=0, y=0, dither=0.0):
    """The tone for a surface whose cosine with the light is `lambert`; `dither` widens a checkered seam between two tones."""
    if dither:
        lambert += (BAYER[y & 3][x & 3] / 15.0 - 0.5) * dither
    if lambert > 0.955:
        return 0
    if lambert > 0.70:
        return 1
    if lambert > 0.36:
        return 2
    if lambert > 0.02:
        return 3
    return 4


class Frame:
    def __init__(self, w, h, mid):
        self.w, self.h, self.mid = w, h, mid        # `mid`: the column of the creature's middle
        self.px = {}
        self.clip_floor = True

    # ---- coordinates: ahead/up (creature) -> column/row (grid) ----
    def col(self, ahead):
        return self.mid + ahead

    def row(self, up):
        return self.h - 1 - up

    def icol(self, ahead):
        return int(math.floor(self.col(ahead) + 0.5))

    def irow(self, up):
        return int(math.floor(self.row(up) + 0.5))

    def _commit(self, pixels, role, line=False):
        """pixels: {(col,row): tone}. With `line`, what is behind and touches the new part goes to its own deep tone."""
        if line:
            for (x, y) in pixels:
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    n = (x + dx, y + dy)
                    if n not in pixels and n in self.px:
                        r, t = self.px[n]
                        self.px[n] = (r, 4)
        for (x, y), t in pixels.items():
            if 0 <= x < self.w and 0 <= y < self.h:
                self.px[(x, y)] = (role, max(0, min(4, t)))

    # ---- solids ----
    def ball(self, ahead, up, rx, ry, role, line=False, bias=0, dither=0.0, flat=None, angle=0.0):
        """An ellipsoid centred at (ahead, up) (a pixel centre is at +0.5); `angle` turns it (degrees, counter-clockwise)."""
        cx, cy = self.col(ahead) + 0.5, self.row(up) + 0.5
        ca, sa = math.cos(math.radians(angle)), math.sin(math.radians(angle))
        r = int(max(rx, ry)) + 2
        out = {}
        for y in range(int(cy) - r, int(cy) + r + 1):
            for x in range(int(cx) - r, int(cx) + r + 1):
                dx, dy = x + 0.5 - cx, y + 0.5 - cy
                u, v = dx * ca - dy * sa, dx * sa + dy * ca
                q = (u / rx) ** 2 + (v / ry) ** 2
                if q <= 1.0:
                    nx, ny = u / rx, v / ry
                    nz = math.sqrt(max(0.0, 1.0 - q))
                    sx, sy = nx * ca + ny * sa, -nx * sa + ny * ca
                    lam = sx * LIGHT[0] + sy * LIGHT[1] + nz * LIGHT[2]
                    out[(x, y)] = (flat if flat is not None else tone_of(lam, x, y, dither)) + bias
        self._commit(out, role, line)
        return out

    def limb(self, pts, role, line=False, bias=0, flat=None):
        """A tube through pts [(ahead, up, radius), ...], shaded as a cylinder."""
        out = {}
        best = {}
        for i in range(len(pts) - 1):
            a0, u0, r0 = pts[i]
            a1, u1, r1 = pts[i + 1]
            x0, y0 = self.col(a0) + 0.5, self.row(u0) + 0.5
            x1, y1 = self.col(a1) + 0.5, self.row(u1) + 0.5
            rm = max(r0, r1) + 1
            for y in range(int(min(y0, y1) - rm), int(max(y0, y1) + rm) + 1):
                for x in range(int(min(x0, x1) - rm), int(max(x0, x1) + rm) + 1):
                    vx, vy = x1 - x0, y1 - y0
                    L2 = vx * vx + vy * vy
                    t = 0.0 if L2 == 0 else max(0.0, min(1.0, ((x + 0.5 - x0) * vx + (y + 0.5 - y0) * vy) / L2))
                    px, py = x0 + vx * t, y0 + vy * t
                    r = r0 + (r1 - r0) * t
                    dx, dy = x + 0.5 - px, y + 0.5 - py
                    d = math.hypot(dx, dy)
                    if d <= r and (x, y) not in best or d <= r and d / r < best[(x, y)]:
                        best[(x, y)] = d / r
                        nx, ny = dx / r, dy / r
                        nz = math.sqrt(max(0.0, 1.0 - nx * nx - ny * ny))
                        lam = nx * LIGHT[0] + ny * LIGHT[1] + nz * LIGHT[2]
                        out[(x, y)] = (flat if flat is not None else tone_of(lam, x, y)) + bias
        self._commit(out, role, line)
        return out

    # ---- flats and cloth ----
    def poly_pixels(self, pts):
        cols = [(self.col(a) + 0.5, self.row(u) + 0.5) for a, u in pts]
        out = []
        ys = [p[1] for p in cols]
        xs_all = [p[0] for p in cols]
        for y in range(int(min(ys)) - 1, int(max(ys)) + 2):
            for x in range(int(min(xs_all)) - 1, int(max(xs_all)) + 2):
                if self._inside(x + 0.5, y + 0.5, cols):
                    out.append((x, y))
        return out

    @staticmethod
    def _inside(px, py, poly):
        inside = False
        j = len(poly) - 1
        for i in range(len(poly)):
            xi, yi = poly[i]
            xj, yj = poly[j]
            # on an edge counts
            if abs((xj - xi) * (py - yi) - (yj - yi) * (px - xi)) < 0.51 * math.hypot(xj - xi, yj - yi) and \
                    min(xi, xj) - 0.01 <= px <= max(xi, xj) + 0.01 and min(yi, yj) - 0.01 <= py <= max(yi, yj) + 0.01:
                return True
            if (yi > py) != (yj > py) and px < (xj - xi) * (py - yi) / (yj - yi) + xi:
                inside = not inside
            j = i
        return inside

    def facet(self, pts, role, tone, line=False, edge=None):
        """A flat facet of one tone; `edge`: a tone for its upper-right boundary (the glint along a cut edge)."""
        pix = {p: tone for p in self.poly_pixels(pts)}
        if edge is not None:
            for (x, y) in list(pix):
                if (x, y - 1) not in pix or (x + 1, y) not in pix:
                    pix[(x, y)] = edge
        self._commit(pix, role, line)
        return pix

    def cloth(self, pts, role, folds=(), line=False, base=None, round_=True, lift=0):
        """A cloth shape shaded across like a cylinder (lit at the right), with fold lines: folds = [(ahead_top, up_top, ahead_bottom, up_bottom, delta_tone), ...]."""
        pix = self.poly_pixels(pts)
        rows = {}
        for x, y in pix:
            rows.setdefault(y, []).append(x)
        out = {}
        for y, xs in rows.items():
            lo, hi = min(xs), max(xs)
            for x in xs:
                u = 0.0 if hi == lo else (x - lo) / (hi - lo) * 2.0 - 1.0
                if round_:
                    n = max(-0.97, min(0.97, u * 0.92))
                    lam = n * LIGHT[0] + (-0.25) * -LIGHT[1] * 0 + math.sqrt(1.0 - n * n) * LIGHT[2] + 0.22
                    t = tone_of(lam)
                    t = max(1, t)
                else:
                    t = 2
                if base is not None:
                    t = base
                out[(x, y)] = t + lift
        for (a0, u0, a1, u1, d) in folds:
            x0, y0 = self.icol(a0), self.irow(u0)
            x1, y1 = self.icol(a1), self.irow(u1)
            n = max(abs(x1 - x0), abs(y1 - y0), 1)
            for i in range(n + 1):
                p = (round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n))
                if p in out:
                    out[p] = out[p] + d
        self._commit(out, role, line)
        return out

    # ---- details ----
    def dot(self, ahead, up, role, tone, only_on=False):
        p = (self.icol(ahead), self.irow(up))
        if only_on and p not in self.px:
            return
        if 0 <= p[0] < self.w and 0 <= p[1] < self.h:
            self.px[p] = (role, tone)

    def line(self, a0, u0, a1, u1, role, tone, only_on=False):
        x0, y0, x1, y1 = self.icol(a0), self.irow(u0), self.icol(a1), self.irow(u1)
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            p = (int(math.floor(x0 + (x1 - x0) * i / n + 0.5)), int(math.floor(y0 + (y1 - y0) * i / n + 0.5)))
            if only_on and p not in self.px:
                continue
            if 0 <= p[0] < self.w and 0 <= p[1] < self.h:
                self.px[p] = (role, tone)

    def stamp(self, ahead, up, rows, keys):
        """Hand-placed pixels: rows of characters, `ahead`/`up` is the top left; keys: char -> (role, tone); '.' leaves what is there."""
        for j, r in enumerate(rows):
            for i, c in enumerate(r):
                if c != '.':
                    self.dot(ahead + i, up - j, *keys[c])

    # ---- finish ----
    def finish(self, rim=True, bounce=True, rim_skip=()):
        """A rim of light on upper-right edges, a cool bounce from the mirror floor on lower-left ones."""
        src = dict(self.px)
        for (x, y), (r, t) in src.items():
            if r in rim_skip:
                continue
            up, right = (x, y - 1) not in src, (x + 1, y) not in src
            down, left = (x, y + 1) not in src, (x - 1, y) not in src
            if rim and (up or right) and not (down and left) and t > 1:
                self.px[(x, y)] = (r, t - 1)
            elif bounce and (left or (down and y < self.h - 2)) and t >= 3 and not up:
                self.px[(x, y)] = ('bounce', 0 if t == 3 else 1)

    def settle(self):
        """No speck adrift in a see-through part: a painted island with no ink round it, touching nothing else painted, is let through too."""
        ink = {(x + dx, y + dy) for (x, y) in self.px for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))} - set(self.px)
        left = {p for p, v in self.px.items() if v[0] != "hole"} | ink
        while left:
            todo = [left.pop()]
            part = [todo[0]]
            while todo:
                x, y = todo.pop()
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        q = (x + dx, y + dy)
                        if q in left:
                            left.discard(q)
                            todo.append(q)
                            part.append(q)
            if not any(q in ink for q in part):
                for q in part:
                    self.px[q] = ("hole", 0)

    def bounds(self):
        xs = [p[0] - self.mid for p in self.px]
        ups = [self.h - 1 - p[1] for p in self.px]
        return (min(xs), max(xs), min(ups), max(ups))


def rotate(points, pivot, degrees):
    """Turns (ahead, up) points about `pivot` (degrees, positive leans forward: clockwise on screen when facing right)."""
    a = math.radians(degrees)
    out = []
    for p in points:
        dx, du = p[0] - pivot[0], p[1] - pivot[1]
        r = (pivot[0] + dx * math.cos(a) + du * math.sin(a), pivot[1] - dx * math.sin(a) + du * math.cos(a))
        out.append(r + tuple(p[2:]))
    return out
