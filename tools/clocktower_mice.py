"""clocktower_mice.py - the trapped clock-mice: a mouse in a waistcoat under a glass dome on a little brass-bound plinth, and the same mouse set free and bouncing."""
from clocktower_kit import Art, GLINT, LIT, MID, SHADE, DEEP

W, H = 30, 36
MID = 2
CX = 15


def mouse(a, cx, floor, ears=0, look=0, mouth="worry", arms="clasp", lean=0, tail=0):
    """A mouse standing on the line `floor` (its feet on the row above it). ears: -1 drooped, 0 up, 1 pricked. arms: clasp, glass (paws up on the glass), cheer, down."""
    body_y = floor - 6
    hx, hy = cx + lean, floor - 13
    # the tail, a long pink curl behind
    pts = [(cx - 3, floor - 3), (cx - 7, floor - 1), (cx - 9, floor - 3 - tail), (cx - 8, floor - 6 - tail)]
    a.part(a.chain_of(pts, 1.7, 1.1), "pink", contour=False)
    # the ears: big and round, pink inside
    drop = 2 if ears < 0 else 0
    for side in (-1, 1):
        ex, ey = hx + side * 5.0, hy - 4.5 + drop - (1 if ears > 0 else 0)
        a.part(a.ellipse(ex, ey, 3.9, 3.9), "fur")
        a.part(a.ellipse(ex + 0.3, ey + 0.3, 2.3, 2.3), "pink", contour=False)
        a.px(ex + 1, ey - 1, "pink", GLINT)
    # feet
    for side in (-1, 1):
        a.part(a.ellipse(cx + side * 2.6, floor - 0.9, 2.2, 1.1), "pink")
    # the body in its waistcoat
    a.part(a.ellipse(cx, body_y, 4.6, 5.0), "fur")
    vest = a.poly([(cx - 4.4, body_y - 3.5), (cx + 4.4, body_y - 3.5), (cx + 5.0, body_y + 3.0), (cx + 1.0, body_y + 3.6), (cx, body_y + 2.0), (cx - 1.0, body_y + 3.6), (cx - 5.0, body_y + 3.0)])
    a.part(vest, "vest")
    a.part(a.poly([(cx - 2.2, body_y - 3.6), (cx + 2.2, body_y - 3.6), (cx, body_y + 0.4)]), "cream", contour=False)
    for i in range(2):
        a.px(cx, body_y + 1 + i * 2 - 0.5, "gold", GLINT if i == 0 else LIT)
    a.line([(cx + 1, body_y + 1), (cx + 3, body_y + 2)], "gold", MID, only_on=True)          # a tiny watch chain
    # the head
    a.part(a.ellipse(hx, hy, 5.3, 4.8), "fur")
    a.part(a.ellipse(hx + look * 0.6, hy + 2.0, 3.0, 2.2), "cream", contour=False)
    for side in (-1, 1):                                                                     # big wet eyes
        ex, ey = int(hx + side * 2.3 + look - 0.5), int(hy - 1.2)
        if mouth == "joy":
            a.dots([(ex - 1, ey + 1), (ex, ey), (ex + 1, ey + 1)], "ink", DEEP)
        else:
            a.dots([(ex, ey), (ex, ey + 1), (ex + (1 if side < 0 else -1), ey), (ex + (1 if side < 0 else -1), ey + 1)], "ink", DEEP)
            a.px(ex + (1 if side < 0 else 0), ey, "white", GLINT)
            if mouth == "worry":
                a.dots([(ex - side * 1, ey - 3), (ex, ey - 2), (ex + side * 1, ey - 2)], "ink", SHADE)        # the brows, tented with worry
    nx = int(hx + look - 0.5)
    a.dots([(nx, int(hy + 1)), (nx + 1, int(hy + 1))], "pink", SHADE)
    a.px(nx + 1, hy + 1, "pink", LIT)
    if mouth == "joy":
        a.dots([(nx - 1, int(hy + 3)), (nx, int(hy + 3)), (nx + 1, int(hy + 3)), (nx + 2, int(hy + 3))], "ink", DEEP)
        a.dots([(nx, int(hy + 4)), (nx + 1, int(hy + 4))], "crimson", LIT)
    else:
        a.dots([(nx, int(hy + 3)), (nx + 1, int(hy + 3))], "ink", SHADE)
    for side in (-1, 1):                                                                     # whiskers
        a.line([(hx + side * 4.5, hy + 1.6), (hx + side * 7.0, hy + 0.8)], "cream", LIT)
        a.line([(hx + side * 4.5, hy + 2.9), (hx + side * 6.4, hy + 3.2)], "cream", MID)
    # the arms
    for side in (-1, 1):
        if arms == "clasp":
            a.part(a.stroke(cx + side * 4.0, body_y - 2, cx + side * 1.0, body_y - 0.5, 2.4, 2.0), "fur")
            a.part(a.ellipse(cx + side * 0.9, body_y - 0.4, 1.3, 1.2), "pink", contour=False)
        elif arms == "glass":
            a.part(a.stroke(cx + side * 4.0, body_y - 2, cx + side * 8.0, body_y - 6, 2.4, 2.0), "fur")
            a.part(a.ellipse(cx + side * 8.2, body_y - 6.4, 1.6, 1.6), "pink")
        elif arms == "cheer":
            a.part(a.stroke(cx + side * 4.0, body_y - 2, cx + side * 9.6, body_y - 4.6, 2.6, 2.2), "fur")
            a.part(a.ellipse(cx + side * 10.2, body_y - 5.0, 1.7, 1.7), "pink")
        else:
            a.part(a.stroke(cx + side * 4.0, body_y - 2, cx + side * 6.0, body_y + 2, 2.4, 2.0), "fur")
            a.part(a.ellipse(cx + side * 6.0, body_y + 2.2, 1.3, 1.3), "pink", contour=False)


def plinth(a):
    a.part(a.rect(CX - 13, H - 5, CX + 13, H), "walnut", mode="bevel")
    a.part(a.rect(CX - 12, H - 8, CX + 12, H - 5), "brass", mode="bevel")
    for x in range(CX - 10, CX + 11, 5):
        a.px(x, H - 7, "brass", DEEP)
        a.px(x, H - 3, "brass", LIT)
    a.part(a.rect(CX - 4, H - 4, CX + 4, H - 1), "brass", mode="bevel", contour=False)
    a.line([(CX - 2, H - 3), (CX + 2, H - 3)], "ink", SHADE, only_on=True)


def dome_cells(a):
    d = a.ellipse(CX, 13.5, 11.5, 11.0) | a.rect(CX - 11.5, 13.5, CX + 11.5, H - 8)
    return {p for p in d if p[1] < H - 8}


def dome(crack=0):
    """The dome behind the mouse: a deep teal interior and the thick rim of the glass."""
    a = Art(W, H)
    inside = dome_cells(a)
    a.part(inside, "glass", mode="flat", bias=2, contour=False)
    for x, y in inside:
        if (x, y) not in inside:
            continue
        if x >= CX + 3 and y < 18 and (x + y) % 2 == 0:
            a.px(x, y, "glass", SHADE)
    return a


def glaze(a, crack=0):
    """What lies in front of the mouse: the lit rim of the glass, two long reflections, the brass knob on top, and the cracks."""
    inside = dome_cells(a)
    for x, y in inside:
        edge = any(q not in inside for q in ((x - 1, y), (x + 1, y), (x, y - 1)))
        if edge:
            right = x >= CX
            a.cells[(x, y)] = ("glass", GLINT if right and y < 16 else (LIT if right else MID))
    for p in ((21, 6), (22, 7), (23, 8), (24, 9), (24, 10), (24, 11), (24, 12), (24, 13), (24, 15), (24, 16), (23, 6 + 1)):
        a.px(p[0], p[1], "glass", GLINT)
    for p in ((20, 6), (21, 7), (22, 8), (23, 9), (23, 10), (6, 17), (6, 18), (6, 19), (6, 20), (6, 21), (7, 15)):
        a.px(p[0], p[1], "glass", LIT)
    a.part(a.ellipse(CX, 2.2, 2.6, 2.2), "brass")
    a.px(CX, 1, "brass", GLINT)
    if crack:
        for line in (((9, 6), (12, 10), (10, 13), (13, 16)), ((12, 10), (16, 9), (18, 12)), ((24, 18), (20, 20), (22, 23), (19, 26))):
            for i in range(len(line) - 1):
                for j, p in enumerate(Art.line_px(*line[i], *line[i + 1])):
                    a.px(p[0], p[1], "white", GLINT if j % 3 else LIT)
        for p in ((11, 12), (13, 9), (21, 21)):
            a.px(p[0], p[1], "white", GLINT)


def trapped(ears=0, look=0, mouth="worry", arms="clasp", crack=0, lean=0, tail=0):
    base, back, fig, front = Art(W, H), dome(crack), Art(W, H), Art(W, H)
    plinth(base)
    mouse(fig, CX, H - 8, ears, look, mouth, arms, lean, tail)
    glaze(front, crack)
    merged = Art(W, H)                                   # glass and mouse share one layer: no ink line where the glass crosses it
    merged.cells.update(back.cells)
    around = set()
    for x, y in fig.cells:
        around |= {(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)}
    for p in around - set(fig.cells):
        if p in merged.cells:
            merged.cells[p] = ("ink", DEEP)
    merged.cells.update(fig.cells)
    merged.cells.update(front.cells)
    return [merged, base]


def freed(up=0, arms="down", ears=0, tail=0, squat=0):
    a = Art(W, H)
    mouse(a, CX, H - up, ears, 0, "joy", arms, 0, tail)
    return [a]


def frames():
    return [("case_0", trapped(ears=-1, look=0, arms="clasp")),
            ("case_1", trapped(ears=0, look=1, arms="glass", tail=1)),
            ("case_2", trapped(ears=0, look=-1, arms="glass", tail=2)),
            ("crack", trapped(ears=1, look=0, mouth="open", arms="glass", crack=1)),
            ("free_0", freed(0, "down", 0, 0)),
            ("free_1", freed(2, "cheer", 1, 2)),
            ("free_2", freed(1, "cheer", 1, 1))]
