# The ornaments of the rich: what a burglar with any sense comes for.  The big ones stand by themselves or on a plinth of dark
# steel.  The small ones are on their own little stand, and it goes when they go.  A room here is cells for legs too thin to
# have any, or one cell that's only at the front, so that what's alike before and behind has pictures of both.
import random
from iso import *
from homes import *
GOLD = (222, 176, 84); BRASS = (190, 148, 78); CHROME = (176, 194, 204); SILVER = (190, 200, 206); LACQUER = (120, 34, 40); JADE = (74, 168, 122)
PLINTH = (58, 70, 80); PLINTH2 = (84, 100, 112); LIT = (120, 226, 232); WARM = (250, 206, 130); PINK = (246, 92, 170); BLACKED = (26, 30, 36); GLASS = (150, 214, 224)


def shiny(col, up=1.45, down=.55):
    """Metal: light from above, dark under it."""
    return lambda p, n: mul(col, up if n[2] > .55 else (down if n[2] < -.2 else 1 + .35 * n[1] - .25 * n[0]))


def plinth(w, d, h, lit=LIT):
    return [Box(0, 0, 0, w, d, .5, mul(PLINTH, .7), "FK_Counter"), Box(.25, .25, .5, w - .25, d - .25, h - .4, lambda p, n: mul(PLINTH, .8) if abs(n[0]) > .5 else PLINTH, "FK_Counter"),
            Box(0, 0, h - .4, w, d, h, PLINTH2, "FK_Counter"), Box(.25, d - .25, h - .75, w - .25, d - .2, h - .5, lit, keep=True)]


def case(x0, y0, z0, x1, y1, z1, col=(150, 176, 184)):
    """A glass case: only its edges, with some light along them."""
    c = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    return [[Wire((x, y, z0), (x, y, z1), col, thin=True) for x, y in c], [Wire(a + (z,), b + (z,), col if z == z0 else GLASS, thin=True) for z in (z0, z1) for a, b in zip(c, c[1:] + c[:1])], room(x0, y0, z0, x1, y1, z1, "FK_Shelf")]


def tilted(c, r, tip, way, col, n=18, **k):
    """A ring that leans: tip degrees from level, towards way."""
    a, b = math.radians(tip), math.radians(way); P = []
    for i in range(n + 1):
        t = i * 2 * math.pi / n; x, y = r * math.cos(t), r * math.sin(t)
        x, z = x * math.cos(a), x * math.sin(a)
        P.append((c[0] + x * math.cos(b) - y * math.sin(b), c[1] + x * math.sin(b) + y * math.cos(b), c[2] + z))
    return [Wire(p, q, col, **k) for p, q in zip(P, P[1:])]


def living():
    P = []; r = random.Random(5)
    glow = lambda p, n: (150, 250, 190) if math.sin(p[0] * 5 + p[2] * 7) + math.cos(p[1] * 6 - p[2] * 3) > .7 else ((70, 190, 140) if n[2] > .2 else (40, 128, 108))
    trunk = (((1.8, 1.6, 3.9), (1.4, 1.6, 4.8)), ((1.4, 1.6, 4.8), (2.1, 1.6, 5.6)), ((2.1, 1.6, 5.6), (1.9, 1.6, 6.5)), ((1.7, 1.6, 5.1), (.9, 1.6, 5.5)))
    P.append(Prop("glowing bonsai", [plinth(3.6, 3.2, 3.2), Box(.7, .7, 3.2, 2.9, 2.5, 3.9, (52, 74, 92), "FK_PottedPlant"), [Wire(a, b, (120, 96, 84), "FK_PottedPlant", wide=2) for a, b in trunk],
        [Ball(c, q, glow, "FK_PottedPlant", keep=True) for c, q in (((.95, 1.6, 5.9), .6), ((2.6, 1.7, 6.1), .62), ((1.8, 1.5, 6.9), .75))], case(.2, .2, 3.2, 3.4, 3, 8)], sides=1))

    def tank(p, n):
        a = math.atan2(n[1], n[0]) * 1.9; z = p[2]
        for i, (x, y) in enumerate(((-1.2, 8.3), (.4, 6.2), (2.2, 9), (1.4, 4), (3.6, 7.2), (-.4, 3.2), (4.6, 4.6), (2.7, 2.6))):
            u, v = a - x, z - y; c = (PINK, (250, 170, 220), (170, 250, 250))[i % 3]
            if 0 <= v < .75 and u * u + (v * 1.1) ** 2 < .5: return c
            if -1.5 < v < 0 and abs(u) < .55 and (u * 4 + math.sin(v * 5)) % 1.5 < .45: return mul(c, .7)
        return (24, 78, 128) if (z * 1.7 + a) % 2.4 > .5 else (30, 96, 146)
    P.append(Prop("jellyfish column", [Cyl(2, (1.9, 1.9), 1.85, 0, 1, PLINTH, "FK_Counter"), Cyl(2, (1.9, 1.9), 1.9, 1, 1.25, LIT, keep=True), Cyl(2, (1.9, 1.9), 1.6, 1.2, 10.2, tank, "FK_Counter", keep=True), Cyl(2, (1.9, 1.9), 1.85, 10.2, 11, shiny(PLINTH2), "FK_Counter")], sides=1))

    def orchids(p, n):
        x, z = p[0], p[2]
        if n[1] < .5: return mul(PLINTH, .8)
        if x < .25 or x > 4.75 or z < 3 or z > 7.7: return PLINTH2
        for i, (a, b) in enumerate(((1, 6.6), (2.1, 5.6), (3.2, 6.9), (4.1, 5.8), (1.4, 4.9), (3, 4.7))):
            q = math.hypot(x - a, (z - b) * 1.15)
            if q < .16: return (255, 226, 120)
            if q < .52: return (PINK, (240, 236, 250), (196, 120, 250))[i % 3]
            if abs(x - a - (z - b) * .1) < .09 and z < b: return (74, 158, 96)
        return (52, 110, 82) if z < 3.7 + .4 * math.sin(x * 5) else ((38, 58, 80) if (x + z) % 1.6 > .3 else (48, 72, 94))
    P.append(Prop("orchid case", [Box(0, 0, 0, 5, 2.4, 2.8, lambda p, n: mul(PLINTH, .75) if n[1] > .5 and (p[0] % 2.5 < .12 or p[2] < .4) else PLINTH, "FK_Counter"), Box(0, 0, 2.8, 5, 2.4, 7.9, orchids, "FK_Counter", keep=True), Box(0, 0, 7.9, 5, 2.4, 8.3, PLINTH2, "FK_Counter")]))

    def moss(p, n):
        x, z = p[0], p[2]
        if n[1] < .5 or x < .3 or x > 6.3 or z < 4.3 or z > 8.5: return BLACKED
        h = math.sin(x * 1.9 + 1) * 1.1 + z - 6.6
        return (84, 176, 104) if h > .5 else ((196, 206, 96) if h > -.1 else ((54, 132, 112) if math.cos(x * 1.3) + z - 5.4 > 0 else (38, 88, 98)))
    P.append(Prop("moss picture", [Box(0, 0, 4, 6.6, .5, 8.8, moss, "FK_Poster"), [Ball((.6 + r.random() * 5.4, .5, 4.6 + r.random() * 3.6), .28, r.choice([(120, 200, 110), (70, 160, 120), (210, 214, 110)])) for i in range(14)], Wire((.4, .7, 9.1), (6.2, .7, 9.1), LIT, wide=2, keep=True)]))
    return P


def art():
    P = []; c = shiny(CHROME, 1.35, .45)
    arms = (((.8, 1.4, 6.8), (.2, 1.6, 8.2)), ((.2, 1.6, 8.2), (.7, 1.6, 9.4)), ((2.2, 1.4, 6.8), (2.8, 1.7, 8)), ((2.8, 1.7, 8), (2.2, 1.7, 9.4)))
    P.append(Prop("chrome figure", [room(1, 2, 7, 2, 3, 8, "FK_LampPost"), plinth(3, 3, 1.6), Cyl(2, (1.2, 1.5), (.3, .42), 1.6, 4, c, "FK_LampPost"), Cyl(2, (1.9, 1.4), (.25, .4), 1.6, 4, c, "FK_LampPost"), Ball((1.5, 1.45, 4.5), .72, c, "FK_LampPost"), Cyl(2, (1.5, 1.45), (.45, .8), 4.6, 6.6, c, "FK_LampPost"), Ball((1.5, 1.45, 6.6), .78, c), Ball((1.6, 1.5, 7.9), .52, c, "FK_LampPost"),
        [Wire(a, b, CHROME, "FK_LampPost", wide=2) for a, b in arms], tilted((1.45, 1.6, 9.5), .75, 20, 30, (230, 240, 244), 12)]))
    P.append(Prop("neon sculpture", [plinth(3.8, 3.4, 1.4, PINK), [Wire((x, 1.7, 1.4), (x, 1.7, 2.4), CHROME, "FK_LampPost") for x in (1.2, 2.6)], tilted((1.9, 1.7, 4.6), 1.9, 78, 0, PINK, wide=2, keep=True), tilted((1.9, 1.7, 5.4), 1.6, 62, 50, (110, 240, 250), wide=2, keep=True), tilted((1.9, 1.7, 6.4), 1.1, 84, 100, (250, 226, 120), wide=2, keep=True), room(1, 1, 2, 3, 3, 8, "FK_StreetLamp")]))
    P.append(Prop("brass rings", [plinth(3.6, 3.6, 1.6, WARM), Cyl(2, (1.8, 1.8), (.7, .25), 1.6, 2.6, shiny(BRASS), "FK_LampPost"), [tilted((1.8, 1.8, 4.9), q, t, w, k, wide=2) for q, t, w, k in ((2.1, 90, 20, BRASS), (1.75, 55, 70, GOLD), (1.4, 20, 130, (240, 206, 130)))], Ball((1.8, 1.8, 4.9), .62, shiny(GOLD), "FK_LampPost"), room(1, 1, 2, 3, 3, 7, "FK_LampPost")]))

    def paint(p, n):
        x, z = p[0], p[2]
        if n[1] < .5 or x < .22 or x > 6.78 or z < 3.4 or z > 10.2: return BLACKED
        if math.hypot(x - 4.9, z - 8.2) < 1.15: return (236, 96, 70)
        if abs(z - 5.2 - .55 * x) < .28: return (240, 214, 140)
        if z < 4.8 + .4 * math.sin(x * 1.4): return (30, 44, 62)
        if x < 2.2 and z > 6.8: return (54, 160, 168)
        if 2 < x < 3.6 and 4.9 < z < 7.4: return (224, 176, 70)
        return (188, 180, 160) if x > 3 else (92, 112, 140)
    P.append(Prop("big painting", [room(0, 0, 11, 1, 1, 12, "FK_Poster"), Box(0, 0, 3.2, 7, .5, 10.4, paint, "FK_Poster"), Wire((1.6, .9, 10.9), (5.4, .9, 10.9), (250, 226, 170), wide=2, keep=True)]))
    stone = lambda p, n: mul((126, 134, 128), (1.2 if n[2] > .4 else 1) * (.82 if (math.sin(p[0] * 9) + math.cos(p[2] * 8 + p[1] * 5)) > 1.2 else 1))
    P.append(Prop("stone head", [plinth(4, 4, 1.8, WARM), Box(.8, .8, 1.8, 3.2, 3, 5, stone, "FK_Counter"), Ball((2, 1.9, 5.3), 1.42, stone, "FK_Counter"), Box(1.7, 3, 3.5, 2.3, 3.55, 4.9, stone), [Box(x, 3, 4.6, x + .55, 3.06, 5, (52, 60, 60)) for x in (1, 2.45)], Box(.85, 2.98, 5, 3.15, 3.35, 5.35, stone), Box(1.35, 3, 2.7, 2.65, 3.08, 2.95, (62, 70, 68)),
        [Box(x, 1.4, 3, x + .3, 2.4, 5, stone) for x in (.5, 3.2)], Wire((2.6, 3.1, 6.2), (3, 3.1, 4.9), (70, 78, 76), thin=True)]))
    return P


def showpieces():
    P = []; g = shiny(GOLD)
    scale = lambda a, b: lambda p, n: a if p[2] % .62 < .4 else b
    P.append(Prop("samurai armour", [Box(.3, .3, 0, 4.3, 3, 1.6, lambda p, n: GOLD if p[2] > 1.3 or p[2] < .25 else LACQUER, "FK_Counter"), [Box(x, 1, 1.6, x + .8, 2, 3.4, scale(GOLD, LACQUER), "FK_LampPost") for x in (1.2, 2.6)], [Box(x, .7, 3, x + .9, 2.4, 4.5, scale(GOLD, LACQUER), "FK_LampPost") for x in (.8, 1.85, 2.9)],
        Box(1.1, .8, 4.4, 3.5, 2.2, 6.9, scale(GOLD, (70, 26, 34)), "FK_LampPost"), [Box(x, .8, 5, x + .85, 2.2, 7, scale(GOLD, LACQUER), "FK_LampPost") for x in (.15, 3.6)], Ball((2.3, 1.5, 8), .85, lambda p, n: g(p, n) if p[2] > 7.8 else (BLACKED if n[1] > .3 else LACQUER), "FK_LampPost"), Box(1.2, .7, 7.6, 3.4, 2.1, 7.9, LACQUER),
        [Wire(a, b, (250, 214, 120), wide=2) for a, b in (((2.1, 2.2, 8.6), (1.2, 2.2, 9.8)), ((2.5, 2.2, 8.6), (3.4, 2.2, 9.8)))], [Box(x, 2.3, 7.75, x + .25, 2.4, 7.95, (255, 96, 70), keep=True) for x in (1.8, 2.55)]]))
    sword = lambda z, c: [Wire((.3, 1.5, z), (4.4, 1.5, z + .35), c, "FK_Pole", wide=2), Wire((4.4, 1.5, z + .35), (6.5, 1.5, z + .1), (220, 190, 120), wide=2), Box(4.2, 1.3, z, 4.5, 1.8, z + .7, GOLD), Wire((.3, 1.6, z + .3), (3.9, 1.6, z + .6), (236, 240, 244), thin=True)]
    P.append(Prop("old swords", [Box(.2, .2, 0, 6.4, 2.2, 3.4, lambda p, n: GOLD if p[2] > 3.1 or (n[1] > .5 and p[0] % 2.1 < .12) else (LACQUER if n[1] > .5 else mul(LACQUER, .7)), "FK_Counter"), [Box(x, .7, 3.4, x + .4, 1.6, 6.6, BLACKED, "FK_Pole") for x in (1.3, 4.9)], sword(4.3, (60, 70, 96)), sword(5.8, (128, 40, 44))]))
    ink = lambda p, n: (62, 74, 92) if n[2] > .5 else BLACKED
    P.append(Prop("grand piano", [room(0, 0, 0, 7, 7, 1, "FK_Counter"), Box(.1, 2.9, 2.6, 6.9, 5.4, 3.9, ink, "FK_Counter"), Box(.1, .6, 2.6, 4.6, 2.9, 3.9, ink, "FK_Counter"), Cyl(2, (4.4, 2.9), 2.4, 2.6, 3.9, ink), Box(.1, 5.4, 2.6, 6.9, 6.6, 3.2, BLACKED, "FK_Counter"), Box(.4, 5.45, 3.2, 6.6, 6.5, 3.3, lambda p, n: BLACKED if n[2] > .5 and p[0] % .42 < .16 and p[1] < 6.1 else (232, 228, 214)),
        Box(.4, .9, 3.9, 4.4, 4.8, 3.95, lambda p, n: GOLD if p[0] % .5 < .2 else (120, 84, 50)), Quad((.1, .6, 4), (.1, 5, 4), (3.4, .6, 7.6), lambda u, v: (78, 94, 116) if u < .3 or v > 4.6 else (40, 48, 60)), Wire((4.4, 3.4, 3.9), (2.4, 3.4, 6.3), CHROME, thin=True), [Cyl(2, q, .3, 0, 2.6, shiny((70, 82, 98)), "FK_LampPost") for q in ((.7, 5.8), (6.3, 5.8), (3, 1.2))], Wire((3.5, 5.6, 2.6), (3.5, 5.6, .4), GOLD, thin=True, wide=2)]))
    drops = [[Ball((3.5 + q * math.cos(a), 3.5 + q * math.sin(a), z), .27, (250, 246, 220) if i % 2 else (170, 226, 250), keep=True) for i, a in enumerate(k * 2 * math.pi / m for k in range(m))] for q, z, m in ((2.7, 10.7, 14), (1.9, 10, 10), (1.1, 9.3, 6), (.2, 8.8, 1), (1.6, 12, 8))]
    P.append(Prop("crystal chandelier", [Wire((3.5, 3.5, 12), (3.5, 3.5, 14), GOLD, wide=2), Cyl(2, (3.5, 3.5), (.3, .7), 10.4, 12.4, shiny(GOLD)), ring((3.5, 3.5, 11.1), 2.7, GOLD, wide=2), ring((3.5, 3.5, 12.3), 1.6, GOLD), drops, room(1, 1, 10, 6, 6, 12, "FK_StreetLamp")], sides=1))
    arm = lambda a, q, z: (2.2 + q * math.cos(math.radians(a)), 2.2 + q * math.sin(math.radians(a)), z)
    P.append(Prop("brass planetarium", [Cyl(2, (2.2, 2.2), (1.9, 1.5), 0, .8, shiny(PLINTH2), "FK_Counter"), Cyl(2, (2.2, 2.2), 1.2, .8, 2.4, lambda p, n: BRASS if (math.atan2(n[1], n[0]) * 4) % 1 < .6 else mul(BRASS, .5), "FK_LampPost"), Cyl(2, (2.2, 2.2), .3, 2.4, 5, shiny(BRASS), "FK_LampPost"), Ball((2.2, 2.2, 5.6), .8, (255, 214, 110), "FK_StreetLamp", keep=True), ring((2.2, 2.2, 4.4), 2, BRASS),
        [[Wire((2.2, 2.2, z), arm(a, q, z), GOLD, thin=True), Wire(arm(a, q, z), arm(a, q, z + .8), GOLD, thin=True), Ball(arm(a, q, z + 1.1), s, c)] for a, q, z, s, c in ((20, 1.5, 4.3, .3, (190, 120, 80)), (110, 1.9, 4, .38, (90, 160, 200)), (200, 1.7, 4.6, .34, (206, 100, 70)), (300, 1.9, 3.7, .5, (226, 196, 140)))], ring(arm(300, 1.9, 4.8), .8, (246, 226, 170), n=10)], sides=2))
    return P


def small():
    P = []; r = random.Random(8); s = lambda: plinth(2.4, 2.4, 4)
    P.append(Prop("jewelled egg", [s(), Cyl(2, (1.2, 1.2), (.5, .2), 4, 4.5, shiny(GOLD), "FK_Shelf"), Ball((1.2, 1.2, 5.15), .68, lambda p, n: GOLD if abs(p[2] - 5.15) < .1 or (math.atan2(n[1], n[0]) * 2) % 1 < .14 else ((255, 120, 150) if (p[2] * 3 + math.atan2(n[1], n[0]) * 2) % 1 < .25 else (56, 92, 196)), "FK_Shelf"), Ball((1.2, 1.2, 5.75), .42, (74, 112, 214)), Ball((1.2, 1.2, 6.2), .14, (255, 240, 200), keep=True)], sides=1))
    face = lambda p, n: ((240, 234, 214) if math.hypot(p[0] - 1.2, p[2] - 5.6) < .5 else GOLD) if n[1] > .5 else mul(GOLD, 1.2)
    P.append(Prop("gold clock", [s(), Box(.35, .7, 4, 2.05, 1.7, 4.4, shiny(GOLD), "FK_Shelf"), Box(.55, .8, 4.4, 1.85, 1.6, 5.4, shiny(GOLD), "FK_Shelf"), Cyl(1, (1.2, 5.6), .72, .8, 1.65, face, "FK_Shelf"), Wire((1.2, 1.7, 5.6), (1.2, 1.7, 6), BLACKED, thin=True), Wire((1.2, 1.7, 5.6), (1.5, 1.7, 5.5), BLACKED, thin=True), Ball((1.2, 1.2, 6.5), .22, (255, 220, 130))]))
    coil = [(1.2 + (.85 - i * .035) * math.cos(i * .75), 1.2 + (.8 - i * .035) * math.sin(i * .75), 4.3 + i * .13) for i in range(15)]
    jade = lambda p, n: mul(JADE, 1.35 if n[2] > .3 else (.8 if (p[0] + p[2]) % .4 < .14 else 1))
    P.append(Prop("jade dragon", [s(), [Ball(q, .36 - i * .008, jade, "FK_Shelf") for i, q in enumerate(coil)], Ball((1.35, 1.7, 6.35), .42, mul(JADE, 1.25), "FK_Shelf"), Box(1.2, 2, 6.1, 1.6, 2.4, 6.35, mul(JADE, 1.1)), [Wire((x, 1.6, 6.6), (x - .25, 1.1, 7.1), GOLD, thin=True) for x in (1.2, 1.6)], Box(1.45, 2, 6.45, 1.6, 2.1, 6.6, (255, 90, 70), keep=True)]))
    blue = lambda p, n: (236, 238, 234) if (math.sin(math.atan2(n[1], n[0]) * 3 + p[2] * 2.4) < .35) and p[2] % 1.3 > .16 else (44, 84, 176)
    P.append(Prop("porcelain vase", [s(), Cyl(2, (1.2, 1.2), (.45, .85), 4, 5.2, blue, "FK_PottedPlant"), Cyl(2, (1.2, 1.2), (.85, .4), 5.2, 6.2, blue, "FK_PottedPlant"), Cyl(2, (1.2, 1.2), (.35, .55), 6.2, 6.9, blue, "FK_PottedPlant")], sides=1))
    pot = lambda x, y, q: [Cyl(2, (x, y), (q, q * .8), 3.6, 3.6 + q * 1.5, shiny(SILVER), "FK_Shelf"), Ball((x, y, 3.6 + q * 1.6), q * .3, (236, 242, 246)), Wire((x + q, y, 3.7 + q * .3), (x + q * 1.7, y, 3.7 + q * 1.3), SILVER, thin=True, wide=2)]
    tray = lambda p, n: (228, 236, 240) if min(p[0] - .5, 3.5 - p[0], p[1] - .4, 2.3 - p[1]) < .2 else (140, 154, 164)
    P.append(Prop("silver tea set", [room(0, 0, 0, 4, 3, 1, "FK_Desk"), Box(.1, .1, 3, 3.9, 2.5, 3.3, (72, 88, 100), "FK_Desk"), [Box(x, y, 0, x + .42, y + .42, 3, (96, 112, 124), "FK_Desk") for x in (.2, 3.4) for y in (.2, 2.05)], Box(.5, .4, 3.3, 3.5, 2.3, 3.5, tray), pot(1.4, 1.1, .72), pot(2.8, .9, .42), [Cyl(2, q, (.16, .26), 3.5, 3.9, (236, 242, 246)) for q in ((2.3, 1.9), (3, 1.8), (.9, 2))]]))
    rock = lambda p, n: (130, 122, 132) if n[2] > .4 else ((240, 140, 70) if math.sin(p[0] * 11) * math.cos(p[2] * 9) > .72 else (66, 62, 74))
    P.append(Prop("meteorite case", [s(), case(.15, .15, 4, 2.25, 2.25, 6.6), Cyl(2, (1.2, 1.2), .7, 4, 4.15, (150, 250, 190), keep=True), [Ball((1.2 + r.uniform(-.3, .3), 1.2 + r.uniform(-.3, .3), 4.9 + r.uniform(-.25, .35)), r.uniform(.38, .55), rock, "FK_Shelf") for i in range(5)]], sides=1))
    return P


def treasures(): return living() + art() + showpieces() + small()
