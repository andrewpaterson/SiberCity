# The neon: shops' signs, blades that stand out over the pavement, tubes along walls and round doors.  Each design is made in
# every one of COLOURS, one prop after another, so that a design's number and then a colour's says which (Props.h).
import math
from iso import *
COLOURS = (("pink", (255, 74, 172)), ("cyan", (84, 232, 250)), ("violet", (168, 96, 255)), ("green", (136, 250, 96)), ("red", (255, 66, 62)), ("amber", (255, 172, 66)))
#A second colour that goes with each, for the part of a sign that's another tube.
OTHER = {"pink": (84, 232, 250), "cyan": (255, 74, 172), "violet": (255, 172, 66), "green": (255, 74, 172), "red": (255, 172, 66), "amber": (84, 232, 250)}
BOARD = (17, 24, 30); FRAME = (54, 68, 72); DULL = (34, 44, 50)


def arc(cx, cy, rx, ry, a, b, n=14):
    return [(cx + rx * math.cos(math.radians(a + (b - a) * i / n)), cy + ry * math.sin(math.radians(a + (b - a) * i / n))) for i in range(n + 1)]


def far(p, line):
    """How far a point is from a line of points."""
    best = 1e9
    for (ax, ay), (bx, by) in zip(line, line[1:]):
        dx, dy = bx - ax, by - ay
        l = dx * dx + dy * dy
        k = max(0, min(1, ((p[0] - ax) * dx + (p[1] - ay) * dy) / l)) if l else 0
        best = min(best, math.hypot(p[0] - ax - k * dx, p[1] - ay - k * dy))
    return best


def mix(a, b, k): return tuple(int(i + (j - i) * k) for i, j in zip(a, b))


def tubes(u, v, first, second, c, o, back):
    """The colour of a place on a sign: a tube is nearly white along its middle, and its board is lit beside it."""
    d, e = min([far((u, v), l) for l in first] or [9]), min([far((u, v), l) for l in second] or [9])
    n, k = (d, c) if d <= e else (e, o)
    if n < .11: return mix(k, (255, 255, 255), .62)
    if n < .27: return k
    if back is None: return None
    return mix(back, k, .34 if n < .55 else (.16 if n < 1 else .05))


#Strokes of letters that nobody can read, each on 2 by 2.
GLYPHS = ([[(0, 2), (2, 2)], [(1, 2), (1, .8), (.2, 0)], [(0, 1.1), (2, 1.1)]], [[(0, 1.9), (2, 1.9), (1.7, .8), (.6, 0)], [(.9, 1.3), (.9, .9)]], [[(.2, 2), (0, 1)], [(.2, 1.7), (1.9, 1.7), (1.5, .6), (.6, 0)]],
          [[(0, 1.6), (2, 1.6)], [(.6, 2.1), (.6, .8)], [(1.5, 2.1), (1.5, .9), (.7, 0)]], [[(0, 2), (2, 2), (2, 0), (0, 0), (0, 2)], [(0, 1), (2, 1)]], [[(.1, 1.9), (1.9, 1.9)], [(1, 1.9), (1, 0)], [(.1, 0), (1.9, 0)]],
          [[(0, 0), (1, 2), (2, 0)], [(.5, .8), (1.5, .8)]], [[(1, 2.1), (1, 0)], [(0, 1.4), (2, 1.4)], [(.2, .2), (.2, .8)], [(1.8, .2), (1.8, .8)]], [[(0, 2), (.4, 1.3)], [(.9, 2), (1.2, 1.4)], [(2, 2), (1.6, .8), (.4, 0)]])


def letters(which, x, y, across, down, k=1.0):
    return [[(x + i * across + a * k, y + i * down + b * k) for a, b in l] for i, g in enumerate(which) for l in GLYPHS[g]]


#Signs flat on a wall: how wide and high they are, the first tube's lines and the second's.  They're 7 by 6 at the most.
FLAT = {
    "bowl": (6, 6, [[(.6, 2.8), (5.4, 2.8)], arc(3, 2.8, 2.2, 2.2, 180, 360), [(2, .55), (4, .55)]], [[(1.9, 3.5), (1.6, 4.2), (2, 4.7), (1.7, 5.4)], [(3.2, 3.5), (2.9, 4.2), (3.3, 4.7), (3, 5.4)], [(4, 3.1), (5.5, 5.4)]]),
    "eye": (7, 5, [arc(3.5, .6, 3.2, 3.6, 20, 160), arc(3.5, 4.4, 3.2, 3.6, 200, 340)], [arc(3.5, 2.5, 1, 1, 0, 360), arc(3.5, 2.5, .25, .25, 0, 360)]),
    "dice": (6, 6, [[(.6, .6), (3.6, .6), (3.6, 3.6), (.6, 3.6), (.6, .6)], [(.6, 3.6), (2, 5.2), (5.2, 5.2), (3.6, 3.6)], [(5.2, 5.2), (5.2, 2), (3.6, .6)]], [arc(1.3, 1.3, .2, .2, 0, 360, 6), arc(2.1, 2.1, .2, .2, 0, 360, 6), arc(2.9, 2.9, .2, .2, 0, 360, 6), arc(4.4, 2.9, .2, .2, 0, 360, 6)]),
    "glass": (5, 6, [[(.5, 5.2), (4.5, 5.2), (2.5, 2.7), (.5, 5.2)], [(2.5, 2.7), (2.5, .6)], [(1.4, .6), (3.6, .6)]], [[(1.3, 4.3), (3.7, 4.3)], arc(3.3, 4.9, .4, .4, 0, 360, 8)]),
    "arrow": (7, 5, [[(.6, 1.7), (4, 1.7), (4, .6), (6.5, 2.5), (4, 4.4), (4, 3.3), (.6, 3.3), (.6, 1.7)]], [[(1.3, 2.5), (5, 2.5)]]),
    "bolt": (5, 6, [[(3.2, 5.5), (1, 2.7), (2.5, 2.7), (1.7, .5), (4.2, 3.4), (2.6, 3.4), (3.2, 5.5)]], []),
    "cross": (5, 5, [[(1.7, .5), (3.3, .5), (3.3, 1.7), (4.5, 1.7), (4.5, 3.3), (3.3, 3.3), (3.3, 4.5), (1.7, 4.5), (1.7, 3.3), (.5, 3.3), (.5, 1.7), (1.7, 1.7), (1.7, .5)]], [[(2.5, 1.4), (2.5, 3.6)], [(1.4, 2.5), (3.6, 2.5)]]),
    "words": (7, 4, letters((0, 1, 4), .5, 1, 2.2, 0, .85), [[(.4, .5), (6.6, .5)], [(.4, 3.5), (6.6, 3.5)]]),
    "more words": (7, 4, letters((3, 6, 2), .5, 1.1, 2.2, 0, .85), [[(.4, .4), (6.6, .4), (6.6, 3.6), (.4, 3.6), (.4, .4)]]),
}

#Signs that stand out from a wall, seen from both sides: how far they reach, how high they are, and their tubes.
BLADES = {
    "blade words": (3, 12, letters((0, 3, 5, 1), .6, 9.2, 0, -2.8, .9), [[(.25, .3), (.25, 11.7)], [(2.75, .3), (2.75, 11.7)]]),
    "blade bowl": (4, 12, letters((2, 4, 7), 1, 4.6, 0, 0, 1)[:0] + letters((2, 7), 1, 3.4, 0, -2.7, 1) + [[(.5, 8.4), (3.5, 8.4)], arc(2, 8.4, 1.4, 1.5, 180, 360)], [[(1.4, 9), (1.2, 9.8), (1.6, 10.4), (1.4, 11.2)], [(2.5, 9), (2.3, 9.8), (2.7, 10.4), (2.5, 11.2)]]),
    "blade arrow": (4, 12, [[(1.3, 11.3), (2.7, 11.3), (2.7, 4), (3.6, 4), (2, .7), (.4, 4), (1.3, 4), (1.3, 11.3)]], [[(2, 10.4), (2, 9.4)], [(2, 8.6), (2, 7.6)], [(2, 6.8), (2, 5.8)], [(2, 5), (2, 2.4)]]),
    "blade eye": (4, 12, letters((8, 5), 1, 3.6, 0, -2.8, 1) + [arc(2, 6.7, 1.8, 2.9, 25, 155), arc(2, 10.5, 1.8, 2.9, 205, 335)], [arc(2, 8.6, .6, .6, 0, 360, 10)]),
    "blade long": (3, 21, letters((4, 1, 0, 6, 3, 8), .6, 17.9, 0, -3.3, .9), [[(.25, .4), (2.75, .4), (2.75, 20.6), (.25, 20.6), (.25, .4)]]),
    "blade bars": (3, 21, letters((5, 2, 7), .6, 11.4, 0, -4.4, .9), [[(.4, z), (2.6, z)] for z in (15.2, 16.1, 17, 17.9, 18.8, 19.7)]),
    "banner": (7, 5, letters((1, 5, 8), .7, 1.5, 2, 0, .95), [[(.3, .4), (6.7, .4), (6.7, 4.6), (.3, 4.6), (.3, .4)]]),
}


def flat(name, c, o):
    W, H, a, b = FLAT[name]
    x = (8 - W) / 2
    return [Box(x, 0, 0, x + W, .8, H, lambda p, n: tubes(p[0] - x, p[2], a, b, c, o, BOARD) if n[1] > .5 else FRAME, "FK_NeonSign", keep=True)]


def blade(name, c, o):
    W, H, a, b = BLADES[name]

    def face(p, n):
        if abs(n[0]) > .5: return tubes(.9 + W - p[1] if n[0] > 0 else p[1] - .9, p[2], a, b, c, o, BOARD)
        return FRAME if n[2] > .5 else mix(DULL, c, .25)
    return [Box(3.55, .9, 0, 4.45, .9 + W, H, face, "FK_NeonSign", keep=True), [Box(3.5, 0, z, 4.5, 1, z + 1, FRAME, "FK_SteelGirder") for z in (int(H * .15), int(H * .8))]]


def along(c): return [Box(0, 0, 0, 8, .5, .9, lambda p, n: DULL if n[2] > .5 or p[2] < .25 else (mix(c, (255, 255, 255), .55) if .45 < p[2] < .68 else c), "FK_NeonTube", keep=True)]


def doorway(c):
    L = [[(.5, 0), (.5, 10.6), (6.5, 10.6), (6.5, 0)]]
    return [Quad((.5, .25, 0), (7.5, .25, 0), (.5, .25, 11.4), lambda u, v: tubes(u, v, L, [], c, c, None), keep=True), Box(0, 0, 0, 1, 1, 12, lambda p, n: None, "FK_NeonTube"), Box(7, 0, 0, 8, 1, 12, lambda p, n: None, "FK_NeonTube"),
            Box(1, 0, 10, 7, 1, 12, lambda p, n: None, "FK_NeonTube")]


def upright(c):
    """Up the corner of a building, a storey of it: a thin tube in clips, on a dark board."""
    def tube(p, n):
        if p[2] % 8 < .6: return FRAME
        return mix(c, (255, 255, 255), .5) if n[1] > .5 and 7.35 < p[0] < 7.6 else c
    return [Box(6.9, 0, 0, 8, .2, 16, BOARD, "FK_NeonTube", keep=True), Box(7.2, .2, 0, 7.75, .7, 16, tube, "FK_NeonTube", keep=True)]


DESIGNS = list(FLAT) + list(BLADES) + ["tube", "doorway", "upright"]


def all_neon():
    P = []
    for d in DESIGNS:
        for n, c in COLOURS:
            s = flat(d, c, OTHER[n]) if d in FLAT else blade(d, c, OTHER[n]) if d in BLADES else along(c) if d == "tube" else upright(c) if d == "upright" else doorway(c)
            P.append(Prop("neon %s %s" % (d, n), s, sides=2))
    return P
