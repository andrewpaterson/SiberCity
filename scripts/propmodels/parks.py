# What parks and streets have beside trees of their own: small trees in steel planters, flower beds, fountains, lamps, reeds.
import random
from iso import *
from roofs import *
import trees
from trees import Clump, dice, blend, STAGES

STEEL_EDGE = (124, 142, 136); PLATE = (78, 98, 98)


def flat(o):
    for s in o:
        if isinstance(s, (list, tuple)): yield from flat(s)
        else: yield s


def smaller(o, k, up, high):
    """A tree of 2 by 2 game cells on one, up from the ground.  Its colours stay as they were, a pixel for a pixel."""
    P = lambda p: (4 + (p[0] - 8) * k, 4 + (p[1] - 8) * k, up + p[2] * high)
    for s in flat(o):
        if isinstance(s, Clump): c, r = s.c, s.r; s.crown = P(s.crown); s.c, s.r = P(c), r * (k + high) / 2 * 1.1
        elif isinstance(s, Ball): s.c, s.r = P(s.c), max(.3, s.r * k * 1.1)
        elif isinstance(s, Wire): s.p, s.q = P(s.p), P(s.q)
        elif isinstance(s, Cyl) and s.x == 2: s.c = P((s.c[0], s.c[1], 0))[:2]; s.a, s.b = up + s.a * high, up + s.b * high; s.r = tuple(q * k * 1.1 for q in s.r)
        else: continue
        yield s


def planter(high=2.2, rust=False):
    """Riveted plate, with an edge that catches the light and earth in it."""
    def side(p, n):
        if n[2] > .5: return STEEL_EDGE
        u = p[0] if abs(n[1]) > .5 else p[1]
        if p[2] > high - .45: return STEEL_EDGE
        if u % 1.5 < .22 and p[2] % .9 < .3: return (150, 166, 158)
        return mul(PLATE, .8 if p[2] < .5 else 1)
    soil = lambda p, n: mul((64, 56, 48), .75 + .5 * dice(p[0] * 2.4, p[1] * 2.4, 2))
    return [Box(1, 1, 0, 7, 7, high, side, "FK_PlanterBox"), Box(1.5, 1.5, high - .2, 6.5, 6.5, high + .03, soil, None)]


def street_trees():
    P = []
    for kind, seed in (("plane", 1), ("ginkgo", 1), ("cherry", 1)):
        for s in STAGES: P.append(Prop("street %s %s" % (kind, s), [planter(), list(smaller(trees.tree(kind, s, seed), .5, 2, .86))]))
    P.append(Prop("planter shrub", [planter(1.8), list(smaller([[Clump((8 + math.cos(i * 1.9) * (2.6 if i else 0), 8 + math.sin(i * 1.9) * (2.6 if i else 0), 2.2 + (i % 3) * .9), 2.6, (66, 112, 80), .05, i, (8, 8, 1))] for i in range(9)], .62, 1.8, .7))]))
    P.append(Prop("planter empty", [planter(1.8), [Wire((x, y, 1.8), (x + .3, y, 2.9), (110, 98, 66), thin=True) for x, y in ((2.6, 3), (4, 5), (5.4, 3.6))], Box(4.4, 2.2, 1.8, 5, 2.8, 2.6, (214, 92, 70)), Box(2.4, 5, 1.8, 3.3, 5.4, 2.1, (150, 168, 170))]))
    return P


def beds():
    P = []
    kerb = lambda p, n: (138, 148, 142) if n[2] > .5 else (92, 104, 102)
    soil = lambda p, n: mul((66, 58, 48), .7 + .6 * dice(p[0] * 2.2, p[1] * 2.2, 4))
    base = lambda: [Box(.2, 1, 0, 7.8, 7, .9, kerb, "FK_CopingStone"), Box(.8, 1.6, .5, 7.2, 6.4, .95, soil, None)]
    for name, blooms in (("pink", ((222, 116, 160), (238, 176, 196))), ("amber", ((236, 164, 62), (236, 208, 110))), ("violet", ((142, 112, 206), (196, 170, 232)))):
        r = random.Random(name); o = [base()]
        for i in range(30):
            x, y = 1.2 + (i % 6) * 1.1 + r.uniform(-.3, .3), 2 + (i // 6) * .95 + r.uniform(-.2, .2); h = r.uniform(.6, 1.3)
            o += [Clump((x, y, 1.1), .55, (64, 108, 74), .1, i, (4, 4, 0)), Ball((x + .1, y, .95 + h), .32, r.choice(blooms))]
        P.append(Prop("flower bed " + name, o))
    r = random.Random(8)
    P.append(Prop("dead flower bed", [base(), [Wire((x, y, .9), (x + r.uniform(-.5, .5), y, r.uniform(1.4, 2.4)), mul((116, 98, 66), r.uniform(.7, 1.1)), thin=True) for x, y in ((r.uniform(1.2, 6.8), r.uniform(1.9, 6)) for _ in range(20))], Box(4.4, 3.4, .9, 5.1, 3.9, 1.4, (186, 196, 188))]))
    return P


def fountains():
    P = []
    for name in ("fountain", "dry fountain"):
        wet = name == "fountain"
        rim = lambda p, n: (150, 162, 154) if n[2] > .5 else (74, 90, 92) if math.atan2(p[1] - 8, p[0] - 8) % .52 < .06 else (104, 118, 116)
        pool = (lambda p, n: (112, 176, 186) if dice(p[0] * .9 + p[1] * .9, p[0] * 2 - p[1] * 2) > .84 else (34, 74, 88)) if wet else (lambda p, n: mul((70, 72, 66), .75 + .5 * dice(p[0] * 1.6, p[1] * 1.6, 5)))
        o = [Cyl(2, (8, 8), 7.2, 0, 2.2, rim, "FK_Concrete"), Cyl(2, (8, 8), 6.4, 2.15, 2.25, pool, None), Cyl(2, (8, 8), (1.3, .9), 2, 6, (112, 128, 122), "FK_ConcreteColumn"),
             Cyl(2, (8, 8), (1.2, 3.3), 5.6, 6.6, lambda p, n: pool(p, n) if n[2] > .5 else (96, 112, 110), "FK_Concrete"), Cyl(2, (8, 8), .7, 6.4, 8.6, (130, 146, 138), "FK_ConcreteColumn")]
        if wet:
            o += [Ball((8, 8, 8.8), .7, (190, 232, 234), keep=True), [Wire((8 + math.cos(a) * 3.2, 8 + math.sin(a) * 3.2, 6.4), (8 + math.cos(a) * 3.7, 8 + math.sin(a) * 3.7, 2.4), (176, 222, 226), thin=True) for a in [i * .42 for i in range(15)]],
                  [Ball((8 + math.cos(a) * 5.6, 8 + math.sin(a) * 5.6, 2.3), .35, (120, 226, 226), keep=True) for a in (0, 1.05, 2.1, 3.15, 4.2, 5.25)]]
        else:
            r = random.Random(3); o += [[Wire((x, y, 2.2), (x + .2, y, 3.3), (92, 112, 74), thin=True) for x, y in ((4, 9), (5, 11), (10, 12), (11.6, 9), (9, 4.4))], Box(10, 9.6, 2.2, 11, 10.3, 2.8, (186, 92, 72)), Box(5.6, 9, 2.2, 6.3, 9.5, 2.7, (110, 150, 150)), Wire((12.6, 12.4, 2.3), (13.4, 12.9, .3), (40, 50, 52), wide=2)]
        P.append(Prop(name, o, 2, 2))
    return P


def bits():
    P = []
    P.append(Prop("park lamp", [Cyl(2, (4, 4), (.9, .6), 0, 1, (84, 102, 100), "FK_Pole"), pole(4, 4, .8, 10.5, .28, (92, 112, 108)), Cyl(2, (4, 4), .55, 10, 10.6, (120, 138, 130), "FK_Pole"), Ball((4, 4, 11.7), 1.25, (250, 232, 170), "FK_FluorescentTube", keep=True), Cyl(2, (4, 4), (1.5, .4), 12.6, 13.4, (70, 88, 88), "FK_Pole")]))
    P.append(Prop("dead park lamp", [Cyl(2, (4, 4), (.9, .6), 0, 1, (84, 96, 92), "FK_Pole"), pole(4, 4, .8, 10.5, .28, (92, 100, 94)), Cyl(2, (4, 4), .55, 10, 10.6, (112, 122, 114), "FK_Pole"), Ball((4, 4, 11.5), 1.2, (54, 66, 68), "FK_Pole", ax=(-.4, -.2, -1), deg=105), Wire((4, 4, 10.6), (4.4, 4, 12.2), (120, 130, 124))]))
    r = random.Random(9)
    P.append(Prop("reeds", [[Wire((x, y, 0), (x + r.uniform(-.5, .5), y, r.uniform(2.6, 5.6)), mul(r.choice(((86, 124, 82), (112, 128, 76))), r.uniform(.75, 1.2)), "FK_Weed") for x, y in ((r.uniform(1, 7), r.uniform(1.4, 6.6)) for _ in range(34))], [Cyl(2, (x, y), .22, z, z + .9, (108, 74, 50), None) for x, y, z in ((2.4, 3, 4.4), (4.8, 2.4, 5), (5.6, 5, 4.2), (3.6, 5.2, 4.8))]]))
    P.append(Prop("lily pads", [Box(1, 1, 0, 7, 7, .6, lambda p, n: None, "FK_Weed"), [Cyl(2, (x, y), w, .1, .22, mul((72, 118, 84), k), "FK_Weed") for x, y, w, k in ((2.4, 3, .9, 1), (4.2, 4.6, 1.1, .85), (5.8, 3, .8, 1.15), (3, 5.8, .7, 1.05))], Ball((4.2, 4.4, .5), .38, (232, 160, 192)), Ball((5.7, 3, .5), .32, (236, 208, 216))]))
    bin_ = lambda p, n: (150, 166, 158) if p[2] % .8 < .16 else (70, 92, 92)
    P.append(Prop("park bin", [Cyl(2, (4, 4), 1.15, .3, 3.6, bin_, "FK_Pole"), Cyl(2, (4, 4), 1.3, 3.5, 3.9, (212, 142, 62)), Cyl(2, (4, 4), .95, 3.7, 3.92, (24, 32, 34)), Box(3.3, 4.2, 3.8, 4.1, 4.7, 4.5, (196, 204, 196)), Wire((4, 4, 0), (4, 4, .4), (60, 74, 74), wide=2)]))
    return P


def all_parks(): return street_trees() + beds() + fountains() + bits()
