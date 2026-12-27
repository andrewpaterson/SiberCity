# What stands in the rooms people live in.  Its back is to the north, and nothing is more than 7 fine cells across or deep, as
# a room's game cell may have a wall a fine cell thick on two of its sides.
import random
from iso import *
from roofs import *
WOOD = (86, 96, 91); WALNUT = (69, 75, 79); SHEET = (150, 152, 138); BLANKET = (74, 98, 112); RUST_CLOTH = (138, 80, 58); MUSTARD = (152, 122, 66)
ENAMEL = (166, 172, 160); STEELTOP = (118, 134, 130); CREAM = (160, 152, 124); SCREEN = (118, 214, 206); GREENGLOW = (112, 214, 132); TILE = (112, 130, 128)


def room(x0, y0, z0, x1, y1, z1, fk): return Box(x0, y0, z0, x1, y1, z1, lambda p, n: None, fk)     #Fine cells for what's too thin to have its own.


def legs(x0, y0, x1, y1, h, col=DARK, fk="FK_Desk", w=.5): return [Box(x, y, 0, x + w, y + w, h, col, fk) for x in (x0, x1 - w) for y in (y0, y1 - w)]


def grain(col):
    """Sheet steel: a seam now and then, and a rivet each side of it."""
    def f(p, n):
        a, b = (p[0], p[1]) if n[2] > .5 else (p[0] + p[1], p[2])
        if a % 3.1 < .16: return mul(col, .72)
        if n[2] > .5 and b % 1.5 < .28 and (a % 3.1 < .5 or a % 3.1 > 2.8): return mul(col, 1.3)
        return col
    return f


def doors(col, at, dark=.55, knob=(176, 166, 130), z0=.4):
    """A cupboard's front, with a gap at each of at and a knob beside it."""
    def f(p, n):
        if n[1] < .5: return col
        if p[2] < z0 or any(abs(p[0] - a) < .13 for a in at): return mul(col, dark)
        if any(.25 < p[0] - a < .6 for a in at) and p[2] % 4 > 3.3: return knob
        return col
    return f


def blanket(col, y0, stripe=None): return lambda p, n: (stripe if stripe and 1.2 < p[1] - y0 < 1.7 else (mul(col, .85) if (p[0] + p[1] * .4) % 2.3 < .3 else col))


def bed(x1, col, frame, h=1.5, pillows=1, stripe=None):
    w = (x1 - .6) / pillows
    return [Box(0, 0, 0, x1, .5, 4, frame, "FK_Bunk"), Box(0, .5, .5, x1, 7, h, mul(frame, .8), "FK_Bunk"), Box(.15, .5, h, x1 - .15, 6.9, h + .9, SHEET, "FK_Bunk"), Box(.05, 2.7, h + .1, x1 - .05, 7, h + 1.15, blanket(col, 2.7, stripe), "FK_Bunk"),
            [Box(.4 + i * w, .7, h + .9, .1 + (i + 1) * w, 2.2, h + 1.5, (188, 188, 172), "FK_Bunk") for i in range(pillows)], legs(0, 0, x1, 7, .6, DARK, "FK_Bunk")]


def tv(x0, y0, z, w, h, d, case=WALNUT, glow=SCREEN):
    """A set in a wooden case, its screen lit."""
    def f(p, n):
        if n[1] < .5: return (44, 40, 38) if n[1] < -.5 else case
        u, v = p[0] - x0, p[2] - z
        if u > w - 1.1: return (196, 178, 128) if v % 1 < .45 and u < w - .3 else mul(case, .7)
        return case
    def g(p, n): return mul(glow, .78 if p[2] % .7 < .28 else 1)
    return [Box(x0, y0, z, x0 + w, y0 + d, z + h, f, "FK_CRTTelevision"), Box(x0 + .35, y0 + d, z + .4, x0 + w - 1.3, y0 + d + .15, z + h - .4, g, keep=True), Wire((x0 + w * .4, y0 + .6, z + h), (x0 + w * .15, y0 + .5, z + h + 1.8), PALE, thin=True), Wire((x0 + w * .45, y0 + .6, z + h), (x0 + w * .75, y0 + .5, z + h + 1.7), PALE, thin=True)]


def crate(x, y, z, w, d, h, c=WOOD): return Box(x, y, z, x + w, y + d, z + h, lambda p, n: mul(c, .62) if abs(n[2]) < .5 and (p[2] - z) % 1.1 < .25 else (mul(c, .85) if n[2] > .5 and p[0] % 1.1 < .2 else c), "FK_CardboardBox")


def chair(x, y, col, seat=2, back=4.4, w=2): return [room(x, y, 0, x + w, y + w, seat, "FK_SwivelChair"), room(x, y, seat, x + w, y + 1, 5, "FK_SwivelChair"), legs(x, y, x + w, y + w, seat, mul(col, .6), "FK_SwivelChair", .35), Box(x, y, seat, x + w, y + w, seat + .45, col, "FK_SwivelChair"), Box(x, y, seat + .4, x + w, y + .4, back, mul(col, .9), "FK_SwivelChair")]


def sofa(x1, d, col, seats, h=4, arm=.9):
    w = (x1 - 2 * arm) / seats
    return [Box(0, 0, 0, x1, d, 1.2, mul(col, .6), "FK_BoothSeat"), Box(0, 0, 1, x1, 1.2, h, col, "FK_BoothSeat"), [Box(x, .4, 1, x + arm, d, 3, mul(col, .92), "FK_BoothSeat") for x in (0, x1 - arm)],
            [Box(arm + i * w + .06, 1.1, 1.2, arm + (i + 1) * w - .06, d + .1, 2.2, mul(col, 1.14), "FK_BoothSeat") for i in range(seats)]]


def plant(x, y, h, pot=(150, 92, 66), leaf=(74, 118, 82), seed=1):
    r = random.Random(seed)
    return [Cyl(2, (x, y), (.7, .95), 0, 1.5, pot, "FK_PottedPlant"), [Ball((x + r.uniform(-.8, .8), y + r.uniform(-.8, .8), 1.7 + r.random() * (h - 2.2)), r.uniform(.5, .85), mul(leaf, r.uniform(.8, 1.25)), "FK_PottedPlant") for i in range(int(h * 2.4))]]


def desk(x1, d, col, h=3.5): return [Box(0, 0, h - .5, x1, d, h, grain(col), "FK_Desk"), Box(x1 - 2, .3, .2, x1 - .2, d - .3, h - .5, lambda p, n: mul(col, .55) if n[1] > .5 and p[2] % 1.05 < .2 else mul(col, .86), "FK_Desk"), legs(.1, .2, 1, d - .2, h - .5, DARK), Box(.3, .2, .4, x1 - 2, .45, h - .5, mul(col, .7), "FK_Desk")]


def terminal(x, y, z, glow=GREENGLOW):
    """A screen and keyboard all of a piece, in cream plastic."""
    def f(p, n): return CREAM if abs(n[2]) > .5 or p[2] - z > .5 else mul(CREAM, .75)
    return [Box(x, y, z, x + 3, y + 2, z + 2.7, f, "FK_ComputerTerminalDisplay"), Box(x + .35, y + 2, z + .7, x + 2.65, y + 2.12, z + 2.35, lambda p, n: glow if (p[2] - z) % .5 > .2 and (p[0] * 1.7 + int(p[2] / .5) * .9) % 2.6 > .5 else (22, 46, 38), keep=True),
            Box(x - .1, y + 2.1, z, x + 3.1, y + 3.2, z + .5, lambda p, n: (62, 66, 62) if n[2] > .5 and p[0] % .5 < .3 and p[1] % .45 < .28 else CREAM, "FK_Keyboard")]


def books(x0, x1, y0, y1, z, seed, h=1.5):
    r = random.Random(seed); o = []; x = x0
    while x < x1 - .3:
        w = r.uniform(.25, .6)
        if r.random() < .86: o.append(Box(x, y0, z, min(x1, x + w), y1, z + h * r.uniform(.65, 1), r.choice([(126, 76, 62), (86, 104, 108), (152, 136, 98), (70, 82, 84), (112, 116, 96), (146, 108, 62)]), "FK_Shelf"))
        x += w + .04
    return o


def shelves(x1, d, h, n, col, seed=1, load=books):
    s = h / n
    return [Box(0, 0, 0, x1, .25, h, mul(col, .55), "FK_Shelf"), [Box(x, 0, 0, x + .3, d, h, col, "FK_Shelf") for x in (0, x1 - .3)], [Box(0, 0, i * s, x1, d, i * s + .28, col, "FK_Shelf") for i in range(n + 1)], [load(.35, x1 - .35, .3, d - .25, i * s + .28, seed * 10 + i, s - .5) for i in range(n)]]


def bottles(x0, x1, y, z, seed, h=1.1):
    r = random.Random(seed); o = []; x = x0
    while x < x1:
        o.append(Cyl(2, (x, y), .2, z, z + h * r.uniform(.6, 1), r.choice([(96, 150, 104), (176, 120, 62), (120, 170, 176), (170, 80, 66), (190, 180, 140)]), None)); x += r.uniform(.5, .9)
    return o


def counter(x1, col, h=4, top=STEELTOP, at=(2.3, 4.6)): return [Box(0, 0, 0, x1, 2.8, h - .4, doors(col, at), "FK_Counter"), Box(0, 0, h - .4, x1, 3, h, top, "FK_Counter")]


def tap(x, y, z): return [Wire((x, y, z), (x, y, z + 1.1), PALE, thin=True, wide=2), Wire((x, y, z + 1.1), (x, y + .8, z + 1.1), PALE, thin=True)]


def basin(x, y, z, w=1.9, d=1.5): return Quad((x, y, z + .03), (x + w, y, z + .03), (x, y + d, z + .03), lambda u, v: PALE if u < .15 or v < .15 or u > w - .15 or v > d - .15 else (46, 60, 64))


def ringtop(x, y, z, r=.6, lit=False): return Cyl(2, (x, y), r, z, z + .12, (232, 108, 62) if lit else (32, 36, 38), None, keep=lit)


def sleeping():
    P = []
    P.append(Prop("mattress", [Box(0, .2, 0, 4, 7, 1, lambda p, n: mul(SHEET, .7) if n[2] > .5 and (p[0] % 1.3 < .15 or p[1] % 1.4 < .15) else mul(SHEET, .8), "FK_Bunk"), Box(.5, .5, 1, 3.5, 1.8, 1.5, (152, 146, 124), "FK_Bunk"),
             Quad((-.0, 3.2, 1.12), (4, 2.8, 1.12), (.3, 6.6, 1.12), lambda u, v: mul(RUST_CLOTH, .82 if (u + v) % 1.6 < .3 else 1)), Box(.4, 3.4, 1, 3.6, 6.4, 1.5, blanket(RUST_CLOTH, 3.4), "FK_Bunk")]))
    P.append(Prop("single bed", bed(4, BLANKET, (92, 104, 100), stripe=(168, 168, 146))))
    P.append(Prop("double bed", bed(6.6, RUST_CLOTH, WALNUT, pillows=2)))
    P.append(Prop("big bed", [Box(0, 0, 0, 7, 7, 1.2, (44, 50, 54), "FK_Bunk"), Box(0, 0, 0, 7, .7, 5, lambda p, n: (62, 50, 74) if p[0] % 1.4 > .12 else (40, 34, 50), "FK_Bunk"), Box(.4, .7, 1.2, 6.6, 6.8, 2.5, (92, 74, 112), "FK_Bunk"), Box(.4, .7, 2.5, 6.6, 2.7, 2.7, (176, 172, 180)),
             [Box(x, .9, 2.6, x + 2.5, 2.2, 3.2, (196, 192, 196), "FK_Bunk") for x in (.8, 3.7)], Quad((.05, 7.02, .2), (6.95, 7.02, .2), (.05, 7.02, .7), PINK, keep=True)]))
    P.append(Prop("cot", [Box(0, 0, .8, 3, 5, 1.8, (166, 162, 140), "FK_Bunk"), Box(.2, 2.2, 1.8, 2.8, 4.8, 2.1, (120, 146, 142), "FK_Bunk"), [Wire((x, y, 0), (x, y, 3.8), CREAM, "FK_Bunk", wide=2) for x in (.1, 2.9) for y in (.1, 4.9)], [Wire((x, .1 + i * .8, 1.6), (x, .1 + i * .8, 3.7), CREAM, thin=True) for x in (.1, 2.9) for i in range(7)],
             [Wire(a, b, CREAM, "FK_Bunk") for a, b in (((.1, .1, 3.7), (2.9, .1, 3.7)), ((.1, 4.9, 3.7), (2.9, 4.9, 3.7)), ((.1, .1, 3.7), (.1, 4.9, 3.7)), ((2.9, .1, 3.7), (2.9, 4.9, 3.7)))]]))
    tier = lambda z, c: [Box(0, .2, z, 4, 7, z + .4, STEEL, "FK_Bunk"), Box(.2, .3, z + .4, 3.8, 6.9, z + 1.2, mul(SHEET, .9), "FK_Bunk"), Box(.1, 2.6, z + .5, 3.9, 7, z + 1.4, blanket(c, 2.6), "FK_Bunk"), Box(.6, .5, z + 1.2, 3.4, 1.8, z + 1.7, (178, 176, 158), "FK_Bunk")]
    P.append(Prop("bunk bed", [room(0, 0, 0, 4, 7, 9, "FK_Bunk"), tier(1.2, (96, 96, 78)), tier(5.6, (76, 92, 104)), [Box(x, y, 0, x + .4, y + .4, 8, STEEL, "FK_Bunk") for x in (0, 3.6) for y in (.1, 6.7)], [Wire((1.1, 7.1, z), (2.9, 7.1, z), PALE, thin=True, wide=1) for z in (1.6, 2.8, 4, 5.2)], [Wire((x, 7.1, 0), (x, 7.1, 7.4), PALE, thin=True) for x in (1.1, 2.9)]]))

    def pod(p, n):
        if n[1] < .5: return (112, 122, 114) if n[2] > .5 else ((86, 98, 94) if p[1] % 2.4 > .2 else (60, 72, 70))
        z = p[2] % 5.6
        if .9 < p[0] < 6.1 and 1 < z < 4.8: return None
        return (196, 186, 148) if .5 < p[0] < 6.5 and .6 < z < 5.2 else (124, 132, 122)
    inside = lambda z, c, shut: Box(.9, 1 if not shut else 6.6, z + 1, 6.1, 1.2 if not shut else 6.8, z + 4.8, (lambda p, n: mul(c, .75) if p[0] % 1.1 < .35 else c) if shut else (lambda p, n: (246, 196, 116) if p[2] - z > 2.3 else (176, 170, 150)), None, keep=not shut)
    P.append(Prop("sleeping pods", [Box(0, 0, 0, 7, 7, 11.2, pod, "FK_CapsuleShell"), inside(0, (110, 86, 78), False), Box(.9, 1.2, 1, 6.1, 6.9, 1.7, (150, 150, 140)), inside(5.6, (92, 118, 122), True), [Box(6.3, 7, z + 2, 6.6, 7.12, z + 2.5, c, keep=True) for z, c in ((0, AMBER), (5.6, CYAN))],
             [Wire((.35, 7.1, z), (.85, 7.1, z), PALE, thin=True, wide=2) for z in (1.4, 2.8, 4.2, 5.6)]]))
    return P


def sitting():
    P = []
    P.append(Prop("kitchen stool", [room(0, 0, 0, 2, 2, 3, "FK_BarStool"), legs(0, 0, 2, 2, 2.2, STEEL, "FK_BarStool", .3), Cyl(2, (1, 1), 1, 2.1, 2.6, (156, 84, 62), "FK_BarStool")], sides=1))
    P.append(Prop("kitchen chair", chair(0, 0, (109, 124, 121))))
    P.append(Prop("steel chair", chair(0, 0, (104, 124, 128))))
    P.append(Prop("armchair", sofa(3.8, 3.6, MUSTARD, 1, 4.2, .8)))
    P.append(Prop("sofa", sofa(7, 3.4, RUST_CLOTH, 2)))
    P.append(Prop("sunken sofa", [sofa(7, 3.2, (104, 84, 124), 3, 3.4), Box(0, 3, 0, 2.4, 7, 2.2, (104, 84, 124), "FK_BoothSeat"), Box(0, 3, 1, .9, 7, 3.4, (92, 74, 112), "FK_BoothSeat"), Box(5, 1.2, 2.2, 6, 1.9, 3.1, PINK)]))
    P.append(Prop("lounger", [room(0, 0, 0, 3, 7, 1, "FK_Bench"), room(0, 0, 1, 3, 2, 4, "FK_Bench"), Box(0, 1.6, .9, 2.8, 7, 1.4, (138, 146, 134), "FK_Bench"), Quad((0, 1.6, 1.4), (2.8, 1.6, 1.4), (0, 0, 3.6), lambda u, v: (92, 120, 122) if u % .9 < .45 else (150, 154, 138), "FK_Bench"), Quad((0, 1.6, 1.42), (2.8, 1.6, 1.42), (0, 7, 1.42), lambda u, v: (92, 120, 122) if u % .9 < .45 else (150, 154, 138)), legs(0, 1.6, 2.8, 7, .9, PALE, "FK_Bench", .35)]))
    return P


def tables():
    P = []
    mug = lambda x, y, z, c=(182, 176, 150): Cyl(2, (x, y), .28, z, z + .55, c, None)
    plate = lambda x, y, z: Cyl(2, (x, y), .55, z, z + .1, (184, 182, 164), None)
    P.append(Prop("low table", [Box(0, 0, 1.4, 5, 3, 1.8, grain(WALNUT), "FK_Desk"), legs(.1, .1, 4.9, 2.9, 1.4, mul(WALNUT, .6)), mug(1.4, 1, 1.8), Box(2.6, .8, 1.8, 4.2, 2, 1.95, (164, 156, 130)), Cyl(2, (3.8, 2.3), .4, 1.8, 2, (80, 96, 98), None)], sides=2))
    P.append(Prop("kitchen table", [Box(0, 0, 3, 4, 4, 3.4, lambda p, n: (150, 158, 142) if n[2] > .5 else (112, 122, 114), "FK_Desk"), legs(.1, .1, 3.9, 3.9, 3, STEEL), plate(1.2, 1.4, 3.4), mug(2.8, 1.1, 3.4, (196, 120, 78)), mug(2.4, 2.8, 3.4)], sides=1))
    P.append(Prop("dining table", [room(0, 0, 0, 7, 4, 1, "FK_Desk"), Box(0, 0, 3, 7, 4, 3.5, grain(WOOD), "FK_Desk"), legs(.2, .2, 6.8, 3.8, 3, mul(WOOD, .6), "FK_Desk", .6), [plate(x, y, 3.5) for x in (1.6, 5.2) for y in (.9, 3.1)], Cyl(2, (3.4, 2), .5, 3.5, 4.3, (110, 138, 132), None)], sides=2))
    P.append(Prop("long table", [Box(.6, 1, 3, 15.4, 5, 3.4, lambda p, n: (126, 132, 118) if n[2] > .5 and p[0] % 5 > .15 else (92, 100, 92), "FK_Desk"), [legs(x, 1.2, x + .8, 4.8, 3, DARK) for x in (1, 7.4, 14)], [plate(x, y, 3.4) for x, y in ((2.6, 2), (5.8, 4), (12.2, 2))], [mug(x, y, 3.4, c) for x, y, c in ((4, 2.2, CREAM), (9, 3.8, (190, 112, 72)), (13.2, 3.6, CREAM))]], 2, 1, 2))
    P.append(Prop("crate table", [crate(0, 0, 0, 3, 3, 2.6), mug(1, 1, 2.6), Cyl(2, (2.1, 1.9), .3, 2.6, 3.8, (104, 156, 108), None)], sides=1))
    P.append(Prop("study desk", [desk(6, 3, WOOD), Box(1, .5, 3.5, 2.8, 1.8, 3.8, (154, 148, 124)), Wire((4.8, .6, 3.5), (4.6, .8, 5.6), PALE, thin=True, wide=2), Wire((4.6, .8, 5.6), (3.8, 1.4, 5.7), PALE, thin=True), Ball((3.6, 1.5, 5.4), .5, (252, 208, 130), keep=True), books(.4, 1.8, .2, .9, 3.5, 4)]))
    P.append(Prop("home terminal", [desk(6.6, 3.8, (112, 108, 92)), terminal(1, .2, 3.5), Box(4.7, .5, 3.5, 6.3, 2, 4.4, lambda p, n: (40, 46, 48) if n[1] > .5 and p[0] % .5 < .25 else CREAM, "FK_AcousticCoupler"), mug(5.4, 2.9, 3.5, (188, 104, 70))]))
    P.append(Prop("dressing table", [desk(5, 2.6, (95, 108, 106), 3.2), Box(.8, 0, 3.2, 4.2, .3, 6.6, WALNUT, "FK_Desk"), Quad((1.1, .32, 3.5), (3.9, .32, 3.5), (1.1, .32, 6.3), lambda u, v: (138, 164, 166) if (u + v) % 3 > .8 else (174, 194, 190), keep=True), bottles(.5, 1.4, 1.4, 3.2, 3, .8), bottles(3.8, 4.7, 1.5, 3.2, 5, .8)]))
    return P


def storing():
    P = []
    P.append(Prop("wardrobe", [Box(0, 0, 0, 5.4, 2.8, 8.6, doors(WALNUT, (2.7,)), "FK_Locker"), Box(-.0, 0, 8.6, 5.6, 3, 9, mul(WALNUT, 1.2), "FK_Locker"), crate(1, .5, 9, 2.6, 1.8, 1.2, (90, 111, 115))]))
    P.append(Prop("bookshelf", shelves(5, 1.9, 7.6, 4, (75, 83, 93), 3)))
    P.append(Prop("sideboard", [Box(0, 0, .6, 7, 2.4, 3.6, doors((81, 92, 89), (1.75, 3.5, 5.25)), "FK_Shelf"), legs(.2, .2, 6.8, 2.2, .6, DARK), Cyl(2, (1.4, 1.1), (.35, .55), 3.6, 4.7, (92, 138, 134), None), Box(3, .7, 3.6, 4.6, 1, 4.8, (168, 156, 120)), Ball((6, 1.2, 4.3), .7, (250, 198, 118), keep=True)]))

    def lock(p, n):
        if n[1] < .5: return (84, 104, 104)
        u = p[0] % 1.75
        if u < .14 or p[2] < .3: return (40, 52, 54)
        if .5 < u < 1.35 and 6 < p[2] < 7 and p[2] % .4 < .2: return (44, 58, 60)
        return (196, 158, 86) if 1.3 < u < 1.55 and 3.8 < p[2] < 4.3 else ((102, 126, 122), (102, 126, 122), (112, 134, 126), (134, 92, 68))[int(p[0] / 1.75) % 4]
    P.append(Prop("lockers", [Box(0, 0, 0, 7, 2.4, 8, lock, "FK_Locker")]))

    def shoes(x0, x1, y0, y1, z, seed, h):
        r = random.Random(seed)
        return [Box(x0 + i * .95, y0 + .2, z, x0 + i * .95 + .65, y1, z + .55, r.choice([(52, 48, 48), (120, 84, 60), (150, 146, 128), (76, 92, 98)]), None) for i in range(int((x1 - x0) / .95)) if r.random() < .8]
    P.append(Prop("shoe rack", shelves(5, 1.8, 3.4, 3, (76, 94, 98), 5, shoes)))
    P.append(Prop("coat hooks", [Box(0, 0, 6.4, 5, .4, 7, WALNUT, "FK_Shelf"), [Box(x, .3, 3, x + 1.2, 1.1, 6.6, c, "FK_Shelf") for x, c in ((.3, (78, 92, 100)), (1.9, (134, 110, 66)), (3.5, (92, 64, 62)))]]))
    P.append(Prop("cupboard", [Box(0, 0, 0, 4, 2.4, 7, doors((116, 122, 104), (2,)), "FK_Shelf")]))
    P.append(Prop("key board", [Box(0, 0, 3.6, 5, .4, 7, lambda p, n: (212, 178, 96) if n[1] > .5 and p[0] % .8 < .3 and p[2] % .9 < .5 else (73, 81, 84), "FK_Shelf")]))
    P.append(Prop("moving boxes", [crate(0, 0, 0, 3.2, 2.8, 2.4, (140, 116, 82)), crate(3.4, .3, 0, 2.6, 2.4, 2, (128, 106, 76)), crate(.4, .3, 2.4, 2.4, 2.2, 1.8, (148, 124, 88))], sides=2))
    P.append(Prop("bottles", [bottles(.3, 2.6, .5, 0, 2, 1.3), bottles(.5, 2.8, 1.3, 0, 7, 1.2), Box(0, 0, 0, 3, 2, 1, (74, 84, 82), "FK_CardboardBox")], sides=1))
    return P


def water():
    P = []
    P.append(Prop("toilet", [Box(.3, 0, 2, 2.7, 1.1, 4.2, ENAMEL, "FK_Toilet"), Cyl(2, (1.5, 2.2), (.8, 1.2), 0, 1.9, ENAMEL, "FK_Toilet"), Cyl(2, (1.5, 2.2), 1.25, 1.9, 2.15, lambda p, n: (54, 66, 70) if math.hypot(p[0] - 1.5, p[1] - 2.2) < .75 else (86, 106, 110), "FK_Toilet"), Box(1.2, .3, 4.2, 1.8, .8, 4.4, PALE)]))
    P.append(Prop("wash basin", [room(0, 0, 0, 3, 2, 1, "FK_Sink"), room(0, 0, 8, 3, 1, 9, "FK_Sink"), Cyl(2, (1.6, 1), .45, 0, 3, mul(ENAMEL, .85), "FK_Sink"), Box(0, 0, 3, 3.2, 2.2, 3.8, ENAMEL, "FK_Sink"), basin(.5, .6, 3.8, 2.2, 1.3), tap(1.6, .3, 3.8), Quad((.4, .1, 5), (2.8, .1, 5), (.4, .1, 8), lambda u, v: (142, 166, 168) if (u + v) % 2.6 > .6 else (178, 196, 192), "FK_MirroredGlass"), Box(.4, .1, 8, 2.8, .5, 8.4, (252, 236, 190), "FK_FluorescentTube", keep=True)]))
    glass = lambda u, v: None if .3 < u and (u + v) % 1.9 > .35 and v < 8.6 else (134, 164, 162)
    P.append(Prop("shower", [Box(0, 0, 0, 4, 4, .7, lambda p, n: (52, 64, 66) if n[2] > .5 and math.hypot(p[0] - 2, p[1] - 2) < .4 else ENAMEL, "FK_ShowerTray"), Box(0, 0, .7, 4, .25, 9, lambda p, n: mul(TILE, .8) if p[0] % 1 < .12 or p[2] % 1 < .12 else TILE, "FK_ShowerTray"), Box(0, .2, .7, .25, 4, 9, lambda p, n: mul(TILE, .8) if p[1] % 1 < .12 or p[2] % 1 < .12 else TILE, "FK_ShowerTray"),
             Quad((0, 4, .7), (4, 4, .7), (0, 4, 9), glass), Quad((4, 4, .7), (4, 0, .7), (4, 4, 9), glass), Wire((2, .4, 3), (2, .4, 8), PALE, thin=True, wide=2), Wire((2, .4, 8), (2, 1.6, 8.2), PALE, thin=True, wide=2), Cyl(2, (2, 1.7), .5, 7.8, 8.1, PALE, None), Wire((4, 4, .7), (4, 4, 9), PALE, "FK_ShowerTray", wide=2)]))
    P.append(Prop("bath", [Box(0, 0, 0, 3.6, 7, 2.6, lambda p, n: (92, 124, 130) if n[2] > .5 and .5 < p[0] < 3.1 and .5 < p[1] < 6.5 else ENAMEL, "FK_ShowerTray"), Quad((.5, .5, 2.62), (3.1, .5, 2.62), (.5, 6.5, 2.62), lambda u, v: (122, 164, 168) if (u * 2 + v) % 2.7 < .4 else (72, 108, 116)), tap(1.8, .2, 2.6)]))

    def wash(p, n):
        if n[1] < .5: return ENAMEL if n[2] < .5 else mul(ENAMEL, 1.08)
        r = math.hypot(p[0] - 1.7, p[2] - 1.8)
        return (58, 82, 90) if r < .8 else (PALE if r < 1.1 else ((60, 68, 66) if p[2] > 3.3 and p[0] < 1.8 else ((214, 150, 80) if p[2] > 3.4 and p[0] > 2.6 and p[0] < 2.9 else ENAMEL)))
    P.append(Prop("washing machine", [Box(0, 0, 0, 3.4, 3, 4, wash, "FK_Sink"), Box(.6, .5, 4, 2, 1.6, 4.9, (106, 138, 148))]))
    P.append(Prop("water heater", [Cyl(2, (1.5, 1.4), 1.35, 1.2, 7.6, (158, 150, 122), "FK_CoolingPipe"), legs(.4, .3, 2.6, 2.5, 1.2, DARK, "FK_CoolingPipe"), Wire((1.5, 1.2, 7.6), (1.5, .3, 9.4), COPPER, thin=True, wide=2), Box(1, 2.6, 1.8, 2, 2.9, 2.6, DARK), Box(1.3, 2.9, 2, 1.7, 3, 2.3, (242, 122, 62), keep=True)]))
    P.append(Prop("water drum", [Cyl(2, (1.7, 1.7), 1.6, 0, 4.4, lambda p, n: mul((72, 108, 128), .75) if p[2] % 1.5 < .2 else (72, 108, 128), "FK_Water"), Cyl(2, (1.7, 1.7), 1.2, 4.4, 4.45, (44, 66, 78), None), Wire((1.7, 3.3, 1), (1.7, 3.9, 1), PALE, thin=True, wide=2), Box(1.1, 3.4, 0, 2.3, 4.4, .8, (101, 111, 116))]))
    P.append(Prop("row of basins", [room(0, 0, 0, 7, 2, 1, "FK_Sink"), room(0, 0, 8, 7, 1, 9, "FK_Sink"), Box(0, 0, 2.8, 7, 2.2, 3.7, ENAMEL, "FK_Sink"), legs(.2, .4, 6.8, 2, 2.8, STEEL, "FK_Sink"), [[basin(x, .5, 3.7, 1.7, 1.3), tap(x + .85, .2, 3.7)] for x in (.4, 2.65, 4.9)], Quad((.3, .1, 4.9), (6.7, .1, 4.9), (.3, .1, 7.6), lambda u, v: (142, 166, 168) if (u + v) % 3 > .6 else (178, 196, 192), "FK_MirroredGlass"), Box(.3, .1, 7.7, 6.7, .5, 8.1, (252, 236, 190), "FK_FluorescentTube", keep=True)]))
    return P


def cooking():
    P = []
    P.append(Prop("kitchen sink", [counter(5, (126, 134, 112), at=(1.7, 3.4)), basin(.6, .7, 4, 2, 1.7), tap(1.6, .4, 4), Box(3.1, .7, 4, 4.6, 2.2, 4.4, lambda p, n: (182, 180, 162) if p[0] % .5 < .3 else (96, 110, 108))]))
    P.append(Prop("cooker", [Box(0, 0, 0, 3.2, 2.9, 4, lambda p, n: (36, 40, 42) if n[1] > .5 and .5 < p[0] < 2.7 and .8 < p[2] < 2.8 else ((206, 190, 150) if n[1] > .5 and 3.2 < p[2] < 3.6 and p[0] % .7 < .3 else ENAMEL), "FK_NoodleStandHotplate"), [ringtop(x, y, 4) for x, y in ((.9, .9), (2.3, 2.1), (.9, 2.1))], ringtop(2.3, .9, 4, .6, True), Cyl(2, (.9, .9), .65, 4.1, 5.1, (142, 74, 58), None), Box(0, 0, 4, 3.2, .2, 5, ENAMEL)]))
    P.append(Prop("kitchen counter", [counter(5, (126, 134, 112), at=(1.7, 3.4)), Cyl(2, (1.2, 1.2), .75, 4, 5.2, (176, 170, 146), None), Box(2.6, .6, 4, 4.4, 1.8, 4.2, (142, 112, 76)), Box(0, 0, 6.6, 5, 1.6, 9, doors((126, 134, 112), (1.7, 3.4)), "FK_Shelf")]))
    P.append(Prop("kitchenette", [counter(7, (98, 112, 109), at=(2.3, 4.6)), basin(.5, .7, 4, 1.8, 1.6), tap(1.4, .4, 4), Box(3, .7, 4, 5, 2.3, 4.5, DARK, "FK_NoodleStandHotplate"), ringtop(3.6, 1.5, 4.5, .45), ringtop(4.5, 1.5, 4.5, .45, True), Cyl(2, (6.1, 1.3), .7, 4, 5.1, (186, 182, 162), None), Box(0, 0, 6.8, 7, 1.4, 7.1, WALNUT, "FK_Shelf"), bottles(.6, 4, .7, 7.1, 11, 1), Box(4.6, .2, 7.1, 6.2, 1.1, 8, (150, 84, 62))]))
    P.append(Prop("hot plate", [crate(0, 0, 0, 3.2, 2.4, 2.4, (83, 92, 96)), Box(.4, .4, 2.4, 2.8, 2, 2.9, (58, 66, 66), "FK_NoodleStandHotplate"), ringtop(1.6, 1.2, 2.9, .65, True), Cyl(2, (1.6, 1.2), .55, 3, 3.9, (112, 122, 116), None)]))

    def fr(split):
        def f(p, n):
            if n[1] < .5: return mul(ENAMEL, .96)
            if abs(p[2] - split) < .13 or p[2] < .4: return (66, 76, 74)
            return (70, 84, 84) if 2.5 < p[0] < 2.8 and (split + .4 < p[2] < split + 1.4 or split - 1.8 < p[2] < split - .4) else ENAMEL
        return f
    P.append(Prop("fridge", [Box(0, 0, 0, 3.2, 3, 7.2, fr(4.9), "FK_Fridge"), Box(.6, .5, 7.2, 2.4, 2, 7.9, (158, 98, 66)), Box(.7, 3, 5.6, 1.4, 3.08, 6.3, AMBER)]))
    P.append(Prop("small fridge", [Box(0, 0, 0, 2.8, 2.7, 3.8, fr(2.9), "FK_Fridge"), Cyl(2, (1.4, 1.3), .75, 3.8, 4.8, (186, 180, 158), None), Cyl(2, (1.4, 1.3), .4, 4.8, 5, DARK, None)]))
    P.append(Prop("kitchen island", [Box(.3, .3, 0, 6.7, 3.7, 3.6, doors((72, 88, 94), (2.4, 4.6)), "FK_Counter"), Box(0, 0, 3.6, 7, 4, 4, lambda p, n: (166, 160, 138) if n[2] > .5 else (128, 122, 104), "FK_Counter"), basin(.8, .9, 4, 1.9, 1.7), tap(1.7, .6, 4), Box(4, 1.2, 4, 5.8, 2.6, 4.2, (106, 117, 122)), Cyl(2, (6.2, 1), .35, 4, 5.4, (104, 156, 108), None)]))
    return P


def electrics():
    P = []
    P.append(Prop("television", [Box(0, .1, .8, 4.6, 2.3, 1.4, WALNUT, "FK_Shelf"), legs(.1, .2, 4.5, 2.2, .8, DARK, "FK_Shelf"), tv(.2, 0, 1.4, 4.2, 3, 2)]))
    P.append(Prop("television crate", [crate(0, 0, 0, 3.4, 2.4, 2, (81, 92, 90)), tv(.2, .1, 2, 3, 2.3, 1.8, (112, 112, 98))]))
    P.append(Prop("big television", [Box(0, 0, 0, 7, 2.6, 1, WALNUT, "FK_Shelf"), tv(.2, 0, 1, 6.6, 4.4, 2.3, (56, 70, 72), (134, 196, 224))]))

    def rack(p, n):
        if n[1] < .5: return (70, 62, 54)
        z = p[2] % 1.5
        if z < .15: return (24, 26, 28)
        return (200, 190, 158) if p[0] % .7 < .3 and .5 < z < .9 else (92, 98, 94)
    P.append(Prop("hi fi", [Box(2.2, .2, 0, 4.8, 2.2, 4.5, rack, "FK_ReelTapeRecorder"), [[Box(x, .2, 0, x + 1.9, 2.1, 4.6, WALNUT, "FK_LoudspeakerHorn"), Cyl(1, (x + .95, 1.5), .75, 2.1, 2.2, (38, 40, 42), None), Cyl(1, (x + .95, 3.5), .4, 2.1, 2.2, (38, 40, 42), None)] for x in (0, 5.1)], Box(2.6, 2.2, 3.3, 4.4, 2.3, 3.9, (246, 186, 98), keep=True), Box(2.4, .4, 4.5, 4.6, 2, 5, (54, 58, 60)), Cyl(2, (3.4, 1.2), .7, 5, 5.12, (22, 24, 26), None)]))
    P.append(Prop("radio", [crate(0, 0, 0, 2.8, 2.2, 2.4, (82, 92, 103)), Box(.3, .4, 2.4, 2.5, 1.4, 3.8, lambda p, n: (54, 46, 42) if n[1] > .5 and p[0] < 1.4 and p[0] % .4 < .2 else (156, 98, 62), "FK_RadioSet"), Box(1.5, 1.4, 3, 2.3, 1.5, 3.5, (250, 204, 118), keep=True), Wire((2.3, .8, 3.8), (2.9, .4, 6), PALE, thin=True)]))
    P.append(Prop("telephone table", [Box(0, 0, 2.6, 2.6, 2.2, 3, WALNUT, "FK_Shelf"), legs(.1, .1, 2.5, 2.1, 2.6, mul(WALNUT, .7), "FK_Shelf"), Box(.5, .6, 3, 2.1, 1.7, 3.7, (166, 82, 62), "FK_Phone"), Box(.3, .7, 3.8, 2.3, 1.1, 4.2, (138, 64, 50), "FK_Phone"), Box(.2, .2, 1, 2.4, 1.6, 1.4, (150, 144, 118))]))
    P.append(Prop("wall telephone", [Box(0, 0, 4.6, 1.6, .8, 7, (150, 144, 116), "FK_Phone"), Box(.2, .8, 6.2, 1.4, 1.2, 6.7, (52, 54, 54)), Cyl(1, (.8, 5.4), .4, .8, .9, (62, 64, 62), None), Wire((.2, 1, 6.2), (.4, .9, 4), (52, 54, 54), thin=True)]))
    P.append(Prop("wall of screens", [Box(0, 0, 0, 7, 2.2, 8.4, lambda p, n: (52, 62, 66) if p[2] % 2.8 > .2 else (30, 38, 42), "FK_WallOfCRTs"),
             [Box(.3 + i * 2.25, 2.2, .5 + j * 2.75, 2.2 + i * 2.25, 2.32, 2.5 + j * 2.75, lambda p, n, c=((118, 214, 206), (240, 170, 92), (120, 150, 214), (207, 144, 200), (118, 214, 206), (112, 214, 132), (120, 150, 214), (118, 214, 206), (240, 170, 92))[i + j * 3]: mul(c, .72 if p[2] % .6 < .22 else .95), keep=True) for i in range(3) for j in range(3)]]))
    P.append(Prop("caretaker monitors", [desk(6.6, 3.2, (94, 104, 98)), [[Box(x, .2, z, x + 2.1, 1.8, z + 1.9, (112, 116, 104), "FK_MonitorBank"), Box(x + .25, 1.8, z + .3, x + 1.6, 1.92, z + 1.6, lambda p, n: (150, 172, 164) if p[2] % .5 > .2 else (92, 112, 108), keep=True)] for x, z in ((.2, 3.5), (2.4, 3.5), (4.4, 3.5), (1.2, 5.4), (3.4, 5.4))], Box(4.6, 2.2, 3.5, 6, 3, 3.8, (164, 158, 130))]))
    P.append(Prop("standing fan", [room(0, 0, 0, 3, 3, 1, "FK_DeskFan"), room(0, 1, 4, 3, 2, 8, "FK_DeskFan"), Cyl(2, (1.4, 1.4), 1, 0, .4, DARK, "FK_DeskFan"), Wire((1.4, 1.4, .4), (1.4, 1.4, 4.8), PALE, "FK_DeskFan", wide=2), Cyl(1, (1.4, 5.8), 1.35, 1.6, 2, lambda p, n: ((92, 128, 132) if (math.atan2(p[2] - 5.8, p[0] - 1.4) * 1.6) % 2 < 1 else (40, 54, 58)) if math.hypot(p[0] - 1.4, p[2] - 5.8) < 1.1 else PALE, "FK_DeskFan"), Cyl(1, (1.4, 5.8), .4, .8, 1.6, STEEL, None)]))
    P.append(Prop("floor lamp", [Cyl(2, (1, 1), .7, 0, .3, DARK, "FK_LampPost"), Wire((1, 1, .3), (1, 1, 6), (150, 140, 110), "FK_LampPost", wide=2), Cyl(2, (1, 1), (1, .6), 6, 7.4, (250, 202, 124), "FK_StreetLamp", keep=True)], sides=1))
    P.append(Prop("bare bulb", [Wire((.8, .8, 0), (.8, .8, 5.6), WOOD, "FK_LampPost", wide=2), Wire((.8, .8, 5.6), (1.6, 1.4, 5.4), WOOD, thin=True), Wire((1.6, 1.4, 5.4), (1.6, 1.4, 4.7), BLACK, thin=True), Ball((1.6, 1.4, 4.4), .42, (255, 226, 150), "FK_StreetLamp", keep=True)], sides=1))
    return P


def shared():
    P = []
    P.append(Prop("pot plant", plant(1.5, 1.5, 4.6, seed=4), sides=1))
    P.append(Prop("big plant", plant(1.8, 1.8, 7.4, (96, 106, 104), (64, 112, 88), 9), sides=1))
    P.append(Prop("drinks bar", [Box(0, 3.6, 0, 7, 5.2, 4.2, lambda p, n: (90, 60, 48) if p[0] % 1.4 > .2 else (56, 40, 36), "FK_Counter"), Box(0, 3.4, 4.2, 7, 5.6, 4.6, (105, 117, 131), "FK_Counter"), Box(0, 0, 0, 7, 1.2, 7.6, (58, 50, 56), "FK_Shelf"), [[Box(.2, 1, z, 6.8, 1.6, z + .2, WALNUT, "FK_Shelf"), bottles(.6, 6.6, 1.3, z + .2, int(z), 1.3)] for z in (3.4, 5.2)], Box(.3, 1.2, 7.2, 6.7, 1.4, 7.5, PINK, "FK_NeonTube", keep=True), bottles(4.6, 6, 4.4, 4.6, 8, 1)]))
    P.append(Prop("front desk", [Box(0, 2, 0, 7, 3.8, 4.6, lambda p, n: (70, 98, 100) if p[0] % 1.75 > .15 else (44, 62, 66), "FK_Counter"), Box(0, 1.8, 4.6, 7, 4, 5, (156, 146, 116), "FK_Counter"), Box(.2, 0, 3, 6.8, 2, 3.4, (112, 108, 90), "FK_Desk"), terminal(.8, .1, 3.4), Box(4.8, 2.4, 5, 6.2, 3.4, 5.5, (150, 74, 58), "FK_Phone"), Box(1, 3.8, 3, 6, 3.95, 3.6, CYAN, "FK_BlueNeonTube", keep=True)]))
    P.append(Prop("notice board", [Box(0, 0, 3.6, 6, .4, 7.6, lambda p, n: (71, 80, 78) if p[0] < .25 or p[0] > 5.75 or p[2] < 3.85 or p[2] > 7.35 else (100, 110, 115), "FK_Poster"), [Box(x, .4, z, x + w, .46, z + h, c) for x, z, w, h, c in ((.6, 5.6, 1.2, 1.4, PAPER), (2.2, 5.2, 1.4, 1.8, (110, 126, 123)), (4, 5.7, 1.4, 1.2, PAPER), (.7, 4.1, 1.5, 1.1, (108, 142, 138)), (2.7, 4, 1, .9, PAPER), (4.2, 4.1, 1.1, 1.2, (164, 96, 78)))]]))
    P.append(Prop("letterboxes", [Box(0, 0, 2.6, 7, 1.4, 7.4, lambda p, n: (52, 64, 66) if n[1] > .5 and (p[0] % 1.4 < .12 or p[2] % 1.2 < .12) else ((26, 34, 36) if n[1] > .5 and .3 < p[0] % 1.4 < 1.1 and .75 < p[2] % 1.2 < .92 else (128, 134, 120)), "FK_PostBox"), Box(3.2, 1.4, 5.2, 3.9, 1.6, 5.9, PAPER)]))
    P.append(Prop("fire hose", [Box(0, 0, 3.4, 2.8, .8, 6.4, (156, 62, 48), "FK_FireHydrant"), Cyl(1, (1.4, 4.9), 1, .8, 1, lambda p, n: (190, 170, 128) if int(math.hypot(p[0] - 1.4, p[2] - 4.9) * 4) % 2 else (113, 124, 130), None)]))
    P.append(Prop("clothes rack", [[Wire(a, b, PALE, "FK_Pole") for a, b in (((.4, 0, 0), (.4, 2.6, 4.6)), ((.4, 2.6, 0), (.4, 0, 4.6)), ((5.6, 0, 0), (5.6, 2.6, 4.6)), ((5.6, 2.6, 0), (5.6, 0, 4.6)), ((.4, 0, 4.6), (5.6, 0, 4.6)), ((.4, 2.6, 4.6), (5.6, 2.6, 4.6)))], [Quad((x, y, 2), (x + 1.3, y, 2), (x, y, 4.6), c, "FK_Poster") for x, y, c in ((.7, 2.6, (152, 96, 72)), (2.4, 2.6, (162, 160, 144)), (4.1, 2.6, (90, 122, 134)), (1.4, 0, (146, 128, 84)), (3.4, 0, (128, 142, 134)))]], sides=2))
    P.append(Prop("boiler", [Cyl(2, (3.4, 3.2), 3, .8, 9, lambda p, n: (64, 79, 82) if n[2] > .5 else ((84, 56, 46) if p[2] % 2.6 < .25 else (75, 92, 96)), "FK_SteamPipe"), Box(1, 1, 0, 5.8, 5.4, .8, DARK, "FK_SteamPipe"), Box(2.2, 5.6, 1.4, 4.6, 6.6, 3.6, (52, 54, 52), "FK_Generator"), Box(2.7, 6.6, 1.9, 4.1, 6.7, 2.8, (250, 132, 58), keep=True), Cyl(2, (3.4, 2.4), .7, 9, 13, STEEL, "FK_SteamPipe"), Cyl(1, (3.4, 6), .6, 6, 6.4, (190, 190, 168), None), Wire((5.9, 4.6, 5), (6.8, 4.6, 5), COPPER, "FK_SteamPipe", wide=2), Wire((6.8, 4.6, 5), (6.8, 4.6, 0), COPPER, "FK_SteamPipe", wide=2)]))
    P.append(Prop("generator", [Box(0, .4, .5, 5.6, 3.8, 3.8, lambda p, n: (52, 60, 56) if abs(n[2]) < .5 and 1 < p[0] < 3.4 and p[2] % .7 < .35 else (116, 129, 122), "FK_Generator"), Box(0, .2, 0, 5.6, 4, .5, DARK, "FK_Generator"), Cyl(2, (1, 1.2), .35, 3.8, 6.2, (75, 83, 86), "FK_Conduit"), Box(4, 3.8, 2, 5.2, 3.95, 3.2, (62, 72, 70)), Box(4.3, 3.95, 2.6, 4.7, 4.05, 2.9, (222, 78, 62), keep=True), Wire((5.2, 3.9, 2.2), (6.4, 5, .1), BLACK, thin=True)]))
    P.append(Prop("workbench", [desk(7, 3, (95, 104, 109), 4), Box(0, 0, 4, 7, .3, 7.4, (66, 80, 80), "FK_Shelf"), [Box(.6 + i * 1.1, .3, 5 + (i % 2) * .4, .9 + i * 1.1, .5, 6.8, (150, 156, 144) if i % 2 else (168, 96, 62)) for i in range(6)], Box(1, .9, 4, 2.4, 2, 5, (92, 118, 122), "FK_ValveWheel"), Box(3.6, 1, 4, 5.4, 2.4, 4.8, (152, 64, 50), "FK_FuseBox")]))
    P.append(Prop("gas bottle", [Cyl(2, (1, 1), .95, 0, 3.4, (170, 94, 58), "FK_HalonCylinder"), Cyl(2, (1, 1), .4, 3.4, 4, PALE, "FK_HalonCylinder")], sides=1))
    P.append(Prop("street bins", [[Box(x, .2, .3, x + 3.1, 3.2, 5, lambda p, n, c=c: mul(c, .7) if abs(n[2]) < .5 and p[2] > 4.5 else c, "FK_Bin") for x, c in ((0, (74, 96, 84)), (3.6, (88, 92, 88)))], [Box(x, 0, 5, x + 3.1, 3.4, 5.4, c, "FK_Bin") for x, c in ((0, (92, 118, 102)), (3.6, (108, 112, 104)))], Ball((3.4, 4.2, .8), 1.1, (32, 38, 42), "FK_Rubbish")]))
    return P


PAPER = (164, 158, 134)


def all_homes(): return sleeping() + sitting() + tables() + storing() + water() + cooking() + electrics() + shared()
