# What's done to the ground: banks against the foot of a drop, what runs along an edge, and what lies about.
#
# A bank is in pieces of a game cell, each as high at its back as its name says in fine cells: "bank" goes down to its front, "bank corner"
# goes round the outside of a corner, its high one at its north west, "bank nook" the inside of one, and "bank fill" is level and goes
# under one that's farther up.
import random
from iso import *
from roofs import *
from trees import Clump, blend, dice

HEIGHTS = (2, 4, 6, 8)
GRASS = (62, 92, 68); DRY = (104, 102, 66); EARTH = (74, 68, 58); STONE = (104, 116, 112)


class Fill(Solid):
    """Fine cells with nothing to see: inside is a function of a point."""
    def __init__(s, f, fk, box): super().__init__((0, 0, 0), fk); s.f, s.box = f, box
    def hits(s, o, d): return []
    def inside(s, p): return s.f(p)


def turf(col, seed):
    """Grass from above: tufts, and bare places."""
    def f(p, n):
        a = dice(p[0] * 1.9, p[1] * 1.9 - p[2] * 1.7, 5, seed); b = dice(p[0] * .7, p[1] * .7 - p[2] * .6, 9, seed)
        c = blend(col, EARTH, .55) if b > .9 else blend(col, DRY, .2) if b < .16 else col
        return mul(c, (.8, .92, 1, 1.05, 1.18)[int(a * 5)])
    return f


def rubble(seed):
    def f(p, n):
        a = dice(p[0] * 1.3, p[1] * 1.3 - p[2] * 1.2, 3, seed); b = dice(p[0] * 3, p[1] * 3 - p[2] * 2.7, 4, seed)
        return mul((92, 94, 88) if a > .86 else (64, 70, 70) if a > .78 else EARTH, .8 + .36 * b)
    return f


def concrete(seed):
    """Slabs with stains that run down from their seams."""
    def f(p, n):
        u, v = (p[0] + p[1]) if abs(n[2]) < .3 else p[0], math.hypot(p[1], p[2]) if abs(n[2]) >= .3 else p[2]
        if u % 4 < .16 or v % 4 < .18: return (52, 64, 66)
        a = dice(u * 1.6, seed, 2); b = dice(p[0] * 2.4, p[1] * 2.4, p[2] * 2.4, seed)
        return mul(STONE, (.84 if a < .3 and v % 4 < 1 + a * 9 else 1) * (.94 + .12 * b))
    return f


FACES = {"grass": (turf(GRASS, 1), "FK_Grass"), "dry": (turf(DRY, 2), "FK_Grass"), "rubble": (rubble(3), "FK_Earth"), "concrete": (concrete(4), "FK_Concrete")}


def face(face, z, box, seed=0, tufts=True):
    """The top of a height given by place, in strips too fine to be seen as such, and the two sides that show."""
    col, fk = FACES[face]; n = 24; o = [Fill(lambda p: p[2] <= z(p[0], p[1]) + .55 and 0 <= p[0] <= 8 and 0 <= p[1] <= 8, fk, box)]
    q = 8 / n
    side = lambda p, m: mul(col(p, (0, 0, 1)), .9)
    for i in range(n):
        for j in range(n):
            x, y = i * q, j * q
            h = z(x + q / 2, y + q / 2)
            if h > .05: o.append(Box(x, y, max(0, h - .75), x + q, y + q, h, Shade(col, z, x + q / 2, y + q / 2), None))
    for i in range(n):      #The skirts.
        a = i * q; h = z(8, a + q / 2); g = z(a + q / 2, 8)
        if h > .4: o.append(Box(7.9, a, 0, 8, a + q, h - .1, side, None))
        if g > .4: o.append(Box(a, 7.9, 0, a + q, 8, g - .1, side, None))
        h = z(0, a + q / 2); g = z(a + q / 2, 0)
        if h > .4: o.append(Box(0, a, 0, .1, a + q, h - .1, side, None))
        if g > .4: o.append(Box(a, 0, 0, a + q, .1, g - .1, side, None))
    if tufts and face in ("grass", "dry"):
        r = random.Random(face + str(seed))
        for i in range(12):
            x, y = r.uniform(.5, 7.5), r.uniform(.5, 7.5); h = z(x, y)
            o.append(Wire((x, y, h), (x + r.uniform(-.3, .3), y, h + r.uniform(.4, 1)), mul(GRASS if face == "grass" else DRY, r.uniform(.9, 1.5)), None, thin=True))
    if face == "rubble":
        r = random.Random(seed + 5)
        for i in range(6):
            x, y = r.uniform(1, 7), r.uniform(1, 7); h = z(x, y); w = r.uniform(.3, .7); o.append(Box(x - w, y - w, h - .3, x + w, y + w, h + w, mul((96, 104, 100), r.uniform(.7, 1.1)), None))
    return o


class Shade:
    """The colour of a slope's strip, as light as the slope is, whichever side of the strip is seen."""
    def __init__(s, col, z, x, y):
        e = .05; dx, dy = (z(x + e, y) - z(x - e, y)) / (2 * e), (z(x, y + e) - z(x, y - e)) / (2 * e); l = math.sqrt(dx * dx + dy * dy + 1); s.k = bright((-dx / l, -dy / l, 1 / l)); s.col = col
    def __call__(s, p, n): return mul(s.col(p, (0, 0, 1)), s.k / max(.3, bright(n)))


SHAPES = {"bank": lambda h: lambda x, y: h * (1 - y / 8), "bank corner": lambda h: lambda x, y: h * (1 - max(x, y) / 8), "bank nook": lambda h: lambda x, y: h * (1 - min(x, y) / 8), "bank fill": lambda h: lambda x, y: h}


def banks():
    P = []
    for f in FACES:
        for s, z in SHAPES.items():
            for h in HEIGHTS: P.append(Prop("%s %s %d" % (s, f, h), face(f, z(h), (8, 8, h), h, s != "bank fill"), 1, 1))
    for h in HEIGHTS:       #Steps up a bank, with a rail, and a path that feet have made.
        z = SHAPES["bank"](h); n = h + 1
        st = [Box(2, 8 - (i + 1) * 8 / n, 0, 6, 8 - i * 8 / n, min(h, (i + 1) * h / n + .15), lambda p, m: mul((116, 126, 120), 1.12 if m[2] > .5 else .8), None) for i in range(n)]
        rail = lambda x: [Wire((x, .2, h), (x, .2, h + 3), (104, 122, 116), None, wide=2, thin=True), Wire((x, 7.6, .3), (x, 7.6, 3.4), (104, 122, 116), None, wide=2, thin=True), Wire((x, .2, h + 3), (x, 7.6, 3.4), (150, 166, 156), None, wide=2, thin=True),
                          Wire((x, .2, h + 1.6), (x, 7.6, 1.9), (96, 112, 108), None, thin=True)]
        P.append(Prop("bank steps %d" % h, [face("grass", z, (8, 8, h), h), st, rail(2), rail(6)]))
        P.append(Prop("bank path %d" % h, face("grass", z, (8, 8, h), h) + [Quad((3 + math.sin(i) * .7, 8 - (i + 1) * 8 / 6, h * (i + 1) / 6 + .12), (5.4 + math.sin(i) * .7, 8 - (i + 1) * 8 / 6, h * (i + 1) / 6 + .12), (3 + math.sin(i) * .7, 8 - i * 8 / 6, h * i / 6 + .12), lambda u, v: mul((106, 94, 76), .8 + .35 * dice(u * 2, v * 2, 7))) for i in range(6)]))
    return P


def edges():
    """Each along its north side."""
    P = []
    coping = lambda p, n: mul((126, 136, 130), 1 if n[2] > .5 else .8) if p[2] > 2.9 else ((58, 70, 72) if p[2] % 1.5 < .14 or (p[0] + (2 if p[2] % 3 < 1.5 else 0)) % 4 < .16 else (92, 104, 102))
    P.append(Prop("low wall", [Box(0, .2, 0, 8, 1.4, 2.9, coping, "FK_Concrete"), Box(0, 0, 2.9, 8, 1.6, 3.5, coping, "FK_CopingStone")]))
    P.append(Prop("broken wall", [[Box(x, .2, 0, x + 1, 1.4, h, coping, "FK_Concrete") for x, h in zip(range(8), (3, 3, 2.4, 1.6, .7, .5, 1.8, 2.8))], [Box(x, y, 0, x + w, y + w, w, mul((92, 104, 102), k)) for x, y, w, k in ((3.6, 2, .9, .9), (5, 2.8, .7, 1.1), (4.4, 4, .5, .8), (6, 1.8, .6, 1))]]))
    for s, col, hole in (("well", (56, 98, 70), .05), ("thin", (88, 102, 64), .22), ("dying", (118, 92, 56), .36)):
        r = random.Random(s)
        P.append(Prop("hedge " + s, [Box(0, .8, 0, 8, 1.3, 1.6, (52, 48, 44), "FK_TreeTrunk") if s == "well" else Box(0, .9, 0, 8, 1.2, .8, (62, 58, 52), "FK_TreeTrunk"),
                 [Clump((r.uniform(.5, 7.5) if i > 8 else i * .92 + .3, 1.2 + r.uniform(-.25, .35), r.uniform(.8, 3.7)), r.uniform(.75, 1.05), mul(col, r.uniform(.85, 1.12)), hole, i, (4, 1.1, .8)) for i in range(46 if s == "well" else 30 if s == "thin" else 17)],
                 [Wire((x, 1, 0), (x + r.uniform(-.8, .8), 1.2, r.uniform(2.4, 4.2)), (74, 66, 58), None, thin=True) for x in range(1, 8)]]))
    P.append(Prop("park railing", [[Wire((x + .25, .6, .2), (x + .25, .6, 4.6), (74, 94, 92), "FK_Railing") for x in [i * .8 for i in range(10)]], Wire((0, .6, 1), (8, .6, 1), (96, 118, 112), "FK_Railing", wide=2), Wire((0, .6, 4.1), (8, .6, 4.1), (120, 140, 132), "FK_Railing", wide=2),
             pole(.4, .6, 0, 5.2, .32, (84, 104, 100), "FK_Railing"), Ball((.4, .6, 5.5), .45, (120, 140, 132), None)]))
    P.append(Prop("guard rail", [[Box(x, .8, 0, x + .5, 1.3, 3, (86, 102, 100), "FK_Pole") for x in (.8, 4.8)], Box(0, 1.3, 1.9, 8, 1.7, 3.3, lambda p, n: (150, 162, 154) if .35 < (p[2] - 1.9) % .7 < .6 else (112, 128, 122) if (p[0] % 8) > .2 else (60, 74, 76), "FK_ConcreteBarrier"),
             [Box(x, 1.7, 2.5, x + .5, 1.78, 2.8, (238, 160, 70), keep=True) for x in (1, 5)]]))
    net = lambda u, v: (112, 130, 124) if (u + v) % 1.1 < .2 or (u - v) % 1.1 < .2 else None
    P.append(Prop("razor fence", [pole(.4, .7, 0, 7.6, .28, (92, 110, 106)), Quad((0, .7, .2), (8, .7, .2), (0, .7, 6.4), net, "FK_ChainLinkFence"), Wire((0, .7, 6.4), (8, .7, 6.4), (132, 148, 140), "FK_ChainLinkFence", wide=2),
             [Wire((i * .5 + .5 * math.cos(i * 1.3), .7 + .5 * math.sin(i * 1.3), 7.1 + .5 * math.sin(i * 1.3)), ((i + 1) * .5 + .5 * math.cos(i * 1.3 + 1.3), .7 + .5 * math.sin(i * 1.3 + 1.3), 7.1 + .5 * math.sin(i * 1.3 + 1.3)), (168, 182, 174), "FK_BarbedWire", thin=i % 2 == 0) for i in range(16)]]))
    torn = lambda u, v: net(u, v) if (u < 2.2 + math.sin(v * 2) * .5 or u > 6.2 + math.cos(v * 3) * .4) else None
    P.append(Prop("torn fence", [pole(.4, .7, 0, 6.6, .28, (92, 104, 100)), Quad((0, .7, .2), (8, .7, .2), (0, .7, 6), torn, "FK_ChainLinkFence"), Wire((0, .7, 6), (3.4, .7, 5.7), (120, 134, 126), "FK_ChainLinkFence", wide=2), Wire((3.4, .7, 5.7), (5.4, 1.4, 3.8), (112, 126, 118), thin=True), Quad((2.6, .8, .1), (6, .8, .1), (3, 4, .5), net), pole(7, .7, 0, 5, .2, (104, 92, 80))]))
    return P


def lying():
    r = random.Random(12); P = []
    wet = lambda k: lambda p, n: (26 + int(20 * k), 42 + int(26 * k), 52 + int(30 * k)) if dice(p[0] * 1.1 + p[1] * 1.1, p[0] * .45 - p[1] * .45, 3) < .9 else (74, 104, 112)
    pool = lambda C, k=.4: [Cyl(2, (x, y), w, 0, .36, wet(k), "FK_Water") for x, y, w in C]
    P.append(Prop("puddle", pool([(3.4, 3.6, 1.9), (5.2, 4.4, 1.4), (4.4, 5, 1.2)])))
    P.append(Prop("long puddle", pool([(1.6, 3.6, 1.2), (3.3, 4, 1.5), (5.2, 4, 1.2), (6.6, 4.4, .9)])))
    P.append(Prop("oily puddle", [pool([(3.8, 4, 2), (5.4, 3.4, 1.2)], .15), [Cyl(2, (3.8 + i * .5, 3.9 - i * .1), 1.1 - i * .26, .36, .38, c, None) for i, c in enumerate(((78, 56, 104), (52, 104, 122), (124, 74, 112)))]]))
    mud = lambda p, n: mul((66, 58, 48), .72 + .6 * dice(p[0] * 1.8, p[1] * 1.8, 1)) if dice(p[0], p[1], 8) < .88 else (76, 92, 94)
    P.append(Prop("mud", [Cyl(2, (x, y), w, 0, .36, mud, "FK_Earth") for x, y, w in ((3.6, 3.8, 2.6), (5.6, 4.6, 1.9), (3, 5.6, 1.6))]))
    glass = [Box(x, y, .05, x + w, y + w * .6, .12, r.choice([(170, 206, 204), (120, 164, 166), (206, 232, 226)])) for x, y, w in ((r.uniform(1, 7), r.uniform(1.6, 6.6), r.uniform(.15, .5)) for _ in range(34))]
    P.append(Prop("broken glass", [Box(2, 3, 0, 6, 5, .36, lambda p, n: None, "FK_Rubbish"), glass]))
    slab = lambda x, y, w, d, z, t: Quad((x, y, z), (x + w, y, z + t), (x, y + d, z), lambda u, v: (150, 160, 152) if u < .14 or v < .14 else (112, 124, 120))
    P.append(Prop("broken paving", [Box(.6, .8, 0, 7.4, 7.2, .36, mud, "FK_PavingSlab"), [slab(x, y, 2.1, 2, .4 + a, b) for x, y, a, b in ((.7, 1, .1, .4), (3, .9, 0, -.0), (5.2, 1, .3, -.3), (.8, 3.2, 0, 0), (5.1, 3.4, .1, .6), (.7, 5.2, .2, -.2), (3, 5.1, .1, .3))],
             [Wire((x, y, .4), (x + .2, y, 1.4), (78, 112, 78), thin=True) for x, y in ((3.1, 3.3), (3.6, 4.2), (4.6, 3.8), (4.8, 4.8), (2.8, 5))]]))
    P.append(Prop("ditch", [Box(0, 2.4, 0, 8, 5.8, .36, lambda p, n: (22, 28, 30) if 3 < p[1] + math.sin(p[0]) * .3 < 5.2 else mul(EARTH, .8 + .4 * dice(p[0] * 2, p[1] * 2, 2)), "FK_Earth"), [Box(i * .9, 5.6 + math.sin(i) * .3, 0, i * .9 + 1, 6.6, .7 + .4 * (i % 2), mul(EARTH, 1.1), "FK_Earth") for i in range(9)],
             [Wire((0, 3.4 + i * .5, .5), (8, 3.6 + i * .5, .5), c, thin=True, wide=2) for i, c in enumerate(((150, 74, 58), (92, 120, 126), (60, 70, 74)))]]))
    P.append(Prop("dead rails", [Box(0, 1, 0, 8, 7, .6, lambda p, n: None, "FK_SteelGirder"), [Box(0, y, 0, 8, y + .4, .5, lambda p, n: (138, 124, 108) if n[2] > .5 else (78, 66, 58), None) for y in (1.6, 6)], [Box(x, 1, 0, x + .7, 7, .3, (62, 60, 56)) for x in (.6, 2.8, 5, 7)],
             [Wire((x, y, .1), (x + .2, y, 1.3), (84, 104, 72), thin=True) for x, y in ((1.8, 3), (2.2, 5), (4.2, 3.6), (4.4, 4.6), (6.4, 2.6), (6.2, 5.2))]]))
    P.append(Prop("lit grating", [Box(1, 2, 0, 7, 6, .36, lambda p, n: (34, 44, 46) if p[0] % .8 < .36 or abs(p[1] - 4) < .16 else (244, 176, 96), "FK_FluorescentTube", keep=True), [Box(1, y, 0, 7, y + .3, .45, (112, 126, 120)) for y in (1.8, 5.9)]]))
    P.append(Prop("cyan grating", [Box(1, 2, 0, 7, 6, .36, lambda p, n: (30, 42, 46) if p[0] % .8 < .36 or abs(p[1] - 4) < .16 else (104, 214, 218), "FK_FluorescentTube", keep=True), [Box(1, y, 0, 7, y + .3, .45, (112, 126, 120)) for y in (1.8, 5.9)]]))
    return P


def all_ground(): return banks() + edges() + lying()
