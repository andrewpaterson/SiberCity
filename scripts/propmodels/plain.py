# The oldest props, whose cells are in Props.cpp and not PropBoxes.cpp, so that models.py doesn't know them: smooth models to paint
# over, standing exactly where their cells do.
# plain.py look <out.png>        : all their views, three times as large, as they'd be finished now.
# plain.py sheets <strip.png>    : the guides to paint: "painted/again plain <a, b...> guide.png".  pictures.py says what comes of them.
# plain.py finish                : Pictures/Props/<name> <hash>.png.
import sys, math
from iso import *
import pictures
from png import writea
DARK = (40, 50, 56); STEEL = (92, 108, 114); PALE = (150, 166, 168); BODY = (66, 84, 92); PANEL = (40, 52, 60); CREAM = (190, 186, 166); ORANGE = (204, 110, 54)
GREEN = (96, 226, 120); AMBER = (244, 176, 72); CYAN = (84, 222, 232); PINK = (240, 84, 160)
CLOTH = (58, 90, 100)


def chair():
    """It faces north, to its desk."""
    seat = lambda p, n: mul(CLOTH, 1.25) if n[2] > .5 else mul(CLOTH, .7)
    back = lambda p, n: mul(CLOTH, .75) if abs(n[1]) > .5 and (p[2] % .75 < .14) else (mul(CLOTH, 1.35) if n[2] > .5 else CLOTH)
    feet = [(4 + math.cos(a) * 1.05, 7 + math.sin(a) * 1.05) for a in (math.radians(18 + 72 * i) for i in range(5))]
    return [[Wire((4, 7, .45), (x, y, .15), STEEL, wide=2) for x, y in feet], [Ball((x, y, .15), .2, DARK) for x, y in feet],
            Cyl(2, (4, 7), .24, .3, 1.5, PALE), Box(3, 6, 1.45, 5, 7.7, 2.05, seat), Box(3.8, 7.6, 1.6, 4.2, 7.95, 2.8, STEEL),
            Box(3.05, 7.35, 2.45, 4.95, 7.85, 4.5, back), [Box(x, 6.4, 2.6, x + .25, 7.5, 2.8, DARK) for x in (2.9, 4.85)],
            [Box(x, 6.9, 2, x + .22, 7.1, 2.6, STEEL) for x in (2.9, 4.88)]]


def cabinet(front):
    """Three bays of steel, 6 by 3 and 7 high, with louvres behind and vents on top."""
    def f(p, n):
        x, y, z = p[0] - 1, p[1] - 3, p[2]
        if n[2] > .5: return PANEL if .35 < x % 2 < 1.65 and .6 < y < 2.4 and y % .5 < .24 else mul(BODY, 1.2)
        if z < .4: return DARK
        if abs(n[0]) > .5: return PANEL if .5 < y < 2.5 and 1 < z < 2.4 and z % .4 < .2 else (mul(BODY, .72) if z > 6.7 or abs(y - 1.5) < .06 else BODY)
        if x % 2 < .09 or x % 2 > 1.91: return mul(BODY, .5)
        if n[1] < -.5: return PANEL if .4 < x % 2 < 1.6 and (1 < z < 2.4 or 4.8 < z < 6.2) and z % .4 < .2 else BODY
        return front(x, z) or BODY
    return Box(1, 3, 0, 7, 6, 7, f)


def mainframe():
    def front(x, z):
        if 1 < x < 5:
            if 5 < z < 6: return (14, 24, 26)
            if 3 < z < 5: return (CREAM if (z % .66) < .33 else ORANGE) if x % .4 < .2 and .12 < z % .66 < .5 else mul(PANEL, .9)
        if z > 6.55: return PALE
        if .8 < z < 2.4 and .3 < x % 2 < 1.7: return PANEL if z % .4 < .2 else None
        if (x < 1 or x > 5) and 3 < z < 6 and .3 < x % 2 < 1.7: return mul(STEEL, 1.1) if z % 1 < .8 else PANEL
    lamp = lambda u, v: (None if u % .4 > .24 or v % .33 > .2 else (AMBER, GREEN, GREEN, None, GREEN, CYAN, None)[(int(u / .4) * 5 + int(v / .33) * 3) % 7])
    return [cabinet(front), Quad((2, 6.03, 5), (6, 6.03, 5), (2, 6.03, 6), lamp, keep=True)]


def tapes():
    def front(x, z):
        u = x % 3
        if z > 6.55: return PALE
        if 2.9 < z < 6.3 and .2 < u < 2.8:
            for c in (.85, 2.15):
                r = math.hypot(u - c, z - 5.35)
                if r < .6: return DARK if r < .13 else (PALE if r < .27 else (ORANGE if c < 1 else CREAM))
                if r < .66: return DARK
            if 3.1 < z < 4.4: return (18, 28, 34) if .4 < u < 1.2 or 1.8 < u < 2.6 else (STEEL if abs(u - 1.5) < .2 else (120, 134, 134))
            return (120, 134, 134)
        if 1 < z < 2 and .2 < u < 2.8: return DARK if z % 1 < .15 or z % 1 > .85 else ((206, 190, 140) if u > 2.2 and .4 < z % 1 < .65 else STEEL)
    lamp = lambda u, v: None if v > .16 or u % .3 > .18 else (GREEN, AMBER, GREEN)[int(u / .3) % 3]
    return [cabinet(front), [Quad((1 + a, 6.03, 2.4), (2 + a, 6.03, 2.4), (1 + a, 6.03, 2.6), lamp, keep=True) for a in (.4, 3.4)]]


def billboard():
    """It faces north, and is on two posts behind."""
    def ad(x, z):
        """What's on it, 8 by 4, from its left: a pink sun behind a dark city, lit cyan along the water."""
        if x < .22 or x > 7.78 or z < .22 or z > 3.78: return None
        h = (1.5, 2.1, 1.2, 1.8, 2.6, 1.6, 1.0, 1.9, 1.4, 2.3, 1.1)[int(x / .73) % 11]
        if z < .75: return (CYAN if z > .6 else ((40, 120, 140) if (x * 3 + z * 7) % 2 < .9 else (20, 48, 66)))
        if z < h: return (AMBER if (x % .73) % .3 < .13 and z % .4 < .16 and (int(x / .3) + int(z / .4) * 3) % 4 == 0 else (16, 24, 38))
        r = math.hypot(x - 4.6, z - 2.1)
        return (PINK if z % .4 > .1 or z > 2.7 else (120, 48, 100)) if r < 1.35 else ((74, 44, 92) if z < 2.4 else (44, 36, 78))
    board = lambda p, n: STEEL if n[1] < -.5 or n[2] > .5 else (mul(STEEL, .55) if n[1] > .5 and (p[0] % 2 < .2 or abs(p[2] - 4) < .12) else mul(STEEL, .8))
    return [[Box(x, 2, 0, x + .6, 2.6, 6, DARK) for x in (1.2, 6.2)], [Wire((x, 2.3, 1.8), (8 - x, 2.3, .4), STEEL) for x in (1.5, 6.5)], Box(0, 1.1, 2, 8, 2, 6, board),
            Quad((8, 1.07, 2), (0, 1.07, 2), (8, 1.07, 6), ad, keep=True), Box(0, .5, 1.75, 8, 1.1, 1.95, DARK), [Box(x, .5, 1.95, x + .9, .8, 2.15, (236, 246, 236), keep=True) for x in (1, 3.55, 6.1)]]


#Each with its cells: x, y and z, and what they go up to.
PLAIN = {"swivel chair": (chair, ((3, 6, 0, 5, 8, 2, "seat"), (3, 7, 2, 5, 8, 4, "back"))),
         "mainframe": (mainframe, ((1, 3, 0, 7, 6, 7, "steel"), (2, 5, 3, 6, 6, 5, "panel"), (2, 5, 5, 6, 6, 6, "lamp"))),
         "tape drive": (tapes, ((1, 3, 0, 7, 6, 7, "steel"), (1, 5, 3, 7, 6, 6, "reels"), (1, 5, 1, 7, 6, 2, "disks"))),
         "billboard": (billboard, ((1, 2, 0, 2, 3, 6, "post"), (6, 2, 0, 7, 3, 6, "post"), (0, 1, 2, 8, 2, 6, "board")))}


def load():
    """As pictures.py has what's in props.pickle."""
    o = {}
    for name, (f, boxes) in PLAIN.items():
        p = Prop(name, f()); c = {}
        for x0, y0, z0, x1, y1, z1, k in boxes: c.update({(x, y, z): k for x in range(x0, x1) for y in range(y0, y1) for z in range(z0, z1)})
        V = {t: {k: (col, 0, s.keep, pt, nr, isinstance(s, Wire), False) for k, (col, pt, nr, s) in view(p, t).items()} for t in range(4)}
        o[name] = {"name": name, "w": 1, "d": 1, "parts": [name], "cells": c, "views": V}
    return o


def painted(every):
    """What's been painted of them.  A tape drive's back is the mainframe's."""
    o = every("again plain ")
    for t in (1, 2):
        if ("mainframe", t) in o: o["tape drive", t] = o["mainframe", t]; pictures.REPAINTED.add(("tape drive", t))
    return o


def look(out):
    P, paint = load(), pictures.paints(); rows = []
    for p in P.values():
        (w, h), T = pictures.layout(p, 0); r = [[pictures.BACK] * w for _ in range(h)]
        for t, X, Y, tw, th, cx, cy in T:
            for k, c in pictures.colours(p, t, paint).items():
                x, y = k[0] - cx, k[1] - cy
                if 0 <= x < tw and 0 <= y < th: r[Y + y][X + x] = c
        rows += [q + [pictures.BACK] * (240 - w) for q in r]
    writea(out, [[c + (255,) for c in r for _ in range(3)] for r in rows for _ in range(3)])


if __name__ == "__main__":
    pictures.load = load; every = pictures.paints
    pictures.paints = lambda: painted(every)
    if sys.argv[1] == "look": look(sys.argv[2])
    elif sys.argv[1] == "sheets": pictures.sheets([n + (":03" if n == "tape drive" else ":0123") for n in PLAIN], "again plain", sys.argv[2])
    elif sys.argv[1] == "finish": pictures.finish(list(PLAIN))
