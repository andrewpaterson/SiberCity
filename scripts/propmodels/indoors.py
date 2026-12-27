# More of what stands in rooms: what lies on their floors, pipes and power, old electronics, lights, what homes and children have,
# schools, clinics, shops and police stations.  And other designs of what every flat has, called "sofa 2" and so on: each has its cells
# in the same places on the floor as the first, so that it goes wherever that one does and is used as it is (gasDesigns, Props.cpp).
import random, math
from iso import *
from roofs import *
from homes import *
STEELBLUE = (84, 104, 116); GUN = (70, 84, 88); OLIVE = (98, 108, 84); ORANGE = (206, 112, 58); TEAL = (66, 118, 118); PLUM = (104, 72, 110); BONE = (170, 168, 148); INK = (30, 38, 44); RUBBER = (44, 52, 56)
RED2 = (178, 62, 54); LIME = (150, 214, 92); GLOWPINK = (255, 96, 180); GLOWCYAN = (96, 232, 246); GLOWAMBER = (255, 188, 92)


def lit(x0, y0, z0, x1, y1, z1, c, fk=None): return Box(x0, y0, z0, x1, y1, z1, c, fk, keep=True)


def scope(col, back=(16, 40, 36), waves=1.5, high=.5):
    """A trace across a dark tube.  It's made for what's from (0, 0)."""
    return lambda u, v, w, h: col if abs(v - h / 2 - math.sin(u * waves * 2.2) * h * high * .6) < .2 else (mul(back, 1.5) if u % .8 < .1 or v % .8 < .1 else back)


def face(x0, z0, w, h, y, f, keep=True): return Quad((x0, y, z0), (x0 + w, y, z0), (x0, y, z0 + h), lambda u, v: f(u, v, w, h), keep=keep)


def knobs(x0, x1, z, y, n, c=(196, 190, 160)): return [Box(x0 + (x1 - x0) * (i + .5) / n - .14, y, z - .14, x0 + (x1 - x0) * (i + .5) / n + .14, y + .14, z + .14, c) for i in range(n)]


def floors():
    """What's walked over (IsFlat, Props.cpp)."""
    P = []
    flat = lambda x1, y1, f: [Box(0, 0, 0, x1, y1, .16, f), room(0, 0, 0, x1, y1, 1, "FK_PatternedCarpet")]

    def stripes(p, n):
        if n[2] < .5: return (52, 46, 58)
        if p[1] < .35 or p[1] > 6.65: return (150, 140, 116) if p[0] % .5 < .25 else (60, 52, 64)
        return ((112, 58, 62), (66, 56, 82), (150, 104, 62), (66, 56, 82), (58, 88, 94))[int(p[1] / .66) % 5]

    def diamonds(p, n):
        if n[2] < .5: return (34, 50, 56)
        if min(p[0], p[1], 7 - p[0], 5 - p[1]) < .4: return (138, 118, 78)
        d = abs((p[0] - .4) % 2.07 - 1.03) + abs((p[1] - .4) % 2.1 - 1.05)
        return (176, 102, 66) if d < .45 else ((44, 78, 84) if d < .95 else (62, 98, 100))
    P.append(Prop("rug stripes", flat(7, 7, stripes), sides=2))
    P.append(Prop("rug diamonds", flat(7, 5, diamonds), sides=2))
    P.append(Prop("rug round", [Cyl(2, (3.5, 3.5), 3.4, 0, .16, lambda p, n: ((116, 66, 74), (74, 58, 88), (154, 116, 74), (74, 58, 88))[int(math.hypot(p[0] - 3.5, p[1] - 3.5) / .85) % 4]), room(0, 0, 0, 7, 7, 1, "FK_PatternedCarpet")], sides=1))
    P.append(Prop("rubber mat", flat(5, 3, lambda p, n: mul(RUBBER, 1.5) if n[2] > .5 and p[0] % .7 < .3 and p[1] % .7 < .3 else RUBBER), sides=2))
    r = random.Random(4); cab = []
    for i, c in enumerate(((58, 66, 70), (150, 82, 56), (58, 66, 70), (74, 110, 116))):
        q = [(0, 2.2 + i * .7, .5)] + [(x, 2.2 + i * .7 + r.uniform(-.8, .8), .5) for x in (1.6, 3.4, 5.2)] + [(7, 2.4 + i * .6, .5)]
        cab += [Wire(a, b, c, thin=True, wide=2) for a, b in zip(q, q[1:])]
    P.append(Prop("floor cables", [room(0, 2, 0, 7, 5, .7, "FK_CableTray"), cab, Box(2.8, 2.9, 0, 4.2, 3.8, .8, (92, 104, 100), "FK_CableTray"), lit(3, 3.8, .3, 3.3, 3.9, .5, RED)], sides=2))
    P.append(Prop("floor grate", flat(6, 4, lambda p, n: (118, 132, 126) if min(p[0], p[1], 6 - p[0], 4 - p[1]) < .35 else ((96, 112, 108) if p[0] % .6 < .28 or p[1] % 2 < .2 else (14, 20, 24))), sides=2))
    P.append(Prop("floor drain", flat(3, 3, lambda p, n: (122, 134, 128) if 1.05 < math.hypot(p[0] - 1.5, p[1] - 1.5) < 1.35 else ((18, 24, 28) if math.hypot(p[0] - 1.5, p[1] - 1.5) < 1.05 and p[0] % .5 < .26 else (92, 106, 104))), sides=1))
    P.append(Prop("robot vacuum", [Cyl(2, (1.5, 1.5), 1.35, 0, .9, lambda p, n: (92, 104, 106) if n[2] > .5 and math.hypot(p[0] - 1.5, p[1] - 1.5) < .7 else (56, 66, 72), "FK_CableTray"), lit(1.3, 1.3, .9, 1.7, 1.7, 1.1, GLOWCYAN), Wire((.6, .7, .9), (.6, .7, 2), PALE, thin=True)], sides=1))
    P.append(Prop("food tray", [Box(0, 0, 0, 2.6, 1.8, .6, lambda p, n: (110, 124, 124) if min(p[0], p[1], 2.6 - p[0], 1.8 - p[1]) < .15 else (76, 90, 94), "FK_CableTray"), Cyl(2, (.8, .9), .5, .6, .8, (150, 116, 74)), Cyl(2, (1.9, .8), .3, .6, 1.2, BONE)], sides=1))
    return P


def services():
    P = []
    r = random.Random(9)
    P.append(Prop("clothes pile", [Ball((r.uniform(.8, 2.6), r.uniform(.8, 2.2), r.uniform(.2, .9)), r.uniform(.5, .8), c, "FK_Rubbish") for c in ((86, 98, 116), (146, 84, 62), (150, 148, 132), (76, 84, 70), (110, 74, 104), (60, 66, 72), (156, 122, 70))], sides=1))
    P.append(Prop("radiator", [Box(.3, .2, .7, 5.7, 1, 4.2, lambda p, n: mul(BONE, .55) if n[2] < .5 and p[0] % .7 < .24 else mul(BONE, .92), "FK_CoolingPipe"), Wire((.5, .6, 0), (.5, .6, 1), COPPER, wide=2), Wire((5.5, .6, 0), (5.5, .6, 1), COPPER, wide=2), Box(5.6, .4, 3.2, 6, .9, 3.7, RED2)]))
    P.append(Prop("pipe stack", [Cyl(2, (1, 1), .8, 0, 13, lambda p, n: mul(TEAL, 1.35 if p[2] % 4 < .4 else .8), "FK_CoolingPipe"), Cyl(2, (2.7, .9), .55, 0, 13, lambda p, n: mul(COPPER, 1.3 if p[2] % 5 < .4 else .85), "FK_CoolingPipe"), Cyl(2, (3.9, .8), .4, 0, 13, STEEL, "FK_CoolingPipe"), Cyl(1, (2.7, 5), .75, 1.5, 1.9, RED2), Box(.4, 0, 8.5, 4.4, .5, 9.1, DARK)]))
    P.append(Prop("fuse cabinet", [Box(0, 0, 3, 3.4, 1.2, 8, lambda p, n: mul(GUN, 1.25) if n[1] < .5 else ((36, 46, 50) if .4 < p[0] < 3 and 3.6 < p[2] < 7.4 else mul(GUN, 1.25)), "FK_FuseBox"), [Box(.6 + i * .6, 1.2, 4 + j * 1.1, .95 + i * .6, 1.4, 4.7 + j * 1.1, (206, 196, 160) if (i + j) % 3 else RED2) for i in range(4) for j in range(3)], [Wire((x, .5, 0), (x, .5, 3), c, "FK_Conduit", wide=2) for x, c in ((.8, STEEL), (2.4, (150, 82, 56)))], lit(1.5, 1.2, 7.5, 1.9, 1.35, 7.8, GREENGLOW)]))
    P.append(Prop("air duct", [Box(0, 0, 0, 5.6, 2.6, 8, lambda p, n: mul(STEELBLUE, .6) if n[1] > .5 and 4.6 < p[2] < 7.4 and .7 < p[0] < 4.9 and p[2] % .6 < .3 else ((44, 56, 62) if p[2] % 4 < .15 else STEELBLUE), "FK_VentGrille"), Box(1, .3, 8, 4.6, 2.2, 13, lambda p, n: mul(STEEL, .7) if p[2] % 1.6 < .2 else STEEL, "FK_VentGrille"), Box(.8, 2.6, 1.6, 2.2, 2.8, 3, INK), lit(1, 2.8, 2.4, 1.3, 2.9, 2.7, AMBER), lit(1.6, 2.8, 2.4, 1.9, 2.9, 2.7, GREENGLOW)]))
    P.append(Prop("dehumidifier", [Box(.2, 0, .5, 3, 2.2, 4.6, lambda p, n: mul(CREAM, .5) if n[1] > .5 and 1.8 < p[2] < 4 and p[2] % .5 < .24 else CREAM, "FK_CoolingPipe"), [Ball((x, y, .3), .3, DARK) for x in (.5, 2.7) for y in (.4, 1.8)], lit(2.3, 2.2, 1, 2.6, 2.3, 1.3, GLOWCYAN), Wire((1.6, .4, 4.6), (1.6, .4, 5.6), DARK, thin=True), Wire((1.6, .4, 5.6), (1.6, 1.6, 5.6), DARK, thin=True)]))
    P.append(Prop("drip bucket", [Cyl(2, (1.2, 1.2), (.75, 1.05), 0, 1.9, (112, 126, 130), "FK_Bin"), Cyl(2, (1.2, 1.2), .85, 1.9, 1.95, (60, 92, 108), None), Wire((1.2, 1.2, 1.9), (1.2, 1.2, 13), (92, 122, 134), thin=True)], sides=1))
    return P


def machines():
    P = []

    def bench(x1, d, c=GUN, h=3.4): return [Box(0, 0, h - .5, x1, d, h, grain(c), "FK_Desk"), legs(.1, .1, x1 - .1, d - .1, h - .5, DARK)]
    P.append(Prop("home computer", [bench(6.6, 3.4), Box(.5, .3, 3.4, 5.9, 1.9, 4.9, lambda p, n: (150, 154, 140) if n[1] < .5 or p[2] > 4.6 else (44, 52, 56), "FK_ComputerTerminalDisplay"), [lit(.9 + i * .55, 1.9, 4 + j * .4, 1.15 + i * .55, 2, 4.18 + j * .4, (RED, AMBER)[(i * 3 + j) % 2] if (i * 5 + j * 3) % 4 else (70, 30, 30)) for i in range(8) for j in range(2)],
             Box(1.4, .3, 4.9, 4.2, 1.8, 7, (112, 118, 110), "FK_CRTTelevision"), face(1.7, 5.2, 2.2, 1.5, 1.82, lambda u, v, w, h: GREENGLOW if v % .4 > .18 and (u * 1.9 + int(v / .4) * 1.1) % 2.3 > .7 else (18, 44, 34)), Box(4.6, .5, 4.9, 5.6, 1.7, 5.7, (150, 84, 56)), Box(1.2, 2.2, 3.4, 4.4, 3.2, 3.8, lambda p, n: (50, 56, 58) if p[0] % .5 < .32 else (164, 160, 140), "FK_Keyboard")]))
    P.append(Prop("reel recorder", [Box(0, .1, 0, 4.4, 2.3, 2.6, doors(GUN, (2.2,)), "FK_Shelf"), Box(.2, .3, 2.6, 4.2, 2, 6.4, lambda p, n: (62, 72, 76) if n[1] > .5 else (110, 120, 116), "FK_ReelTapeRecorder"), [[Cyl(1, (x, 5.2), .85, 2, 2.2, (176, 180, 164) if i else (150, 96, 62)), Cyl(1, (x, 5.2), .3, 2.2, 2.3, INK)] for i, x in enumerate((1.25, 3.15))], knobs(.6, 2.4, 3.4, 2, 3), lit(2.7, 2, 3.1, 3.9, 2.1, 3.7, GLOWAMBER)]))
    P.append(Prop("synthesiser", [[Wire((x, .6, 0), (x + d, 2.4, 3), PALE, "FK_Pole", wide=2) for x, d in ((.8, .6), (6, -.6))], [Wire((x, 2.4, 0), (x + d, .6, 3), PALE, "FK_Pole", wide=2) for x, d in ((.8, .6), (6, -.6))], Box(0, .3, 3, 7, 3, 3.8, (54, 62, 68), "FK_Desk"), Box(0, .2, 3.8, 7, 1.4, 6, lambda p, n: (40, 48, 54) if n[1] > .5 else (90, 100, 100), "FK_Desk"),
             [Box(.3 + i * .42, 1.8, 3.8, .3 + i * .42 + .36, 3, 4, (196, 192, 172) if i % 7 not in (1, 3, 5) else (28, 30, 34)) for i in range(15)], [Box(.5 + i * .55, 1.4, 4.3 + j * .7, .7 + i * .55, 1.6, 4.5 + j * .7, ((206, 116, 60), (110, 190, 186), (196, 188, 150))[(i + j) % 3]) for i in range(9) for j in range(2)], [Wire((1 + i, 1.5, 4.4), (2.2 + i * 1.1, 1.5, 5.4), (214, 122, 62) if i % 2 else (90, 170, 170), thin=True) for i in range(4)], lit(5.7, 1.4, 4.4, 6.6, 1.5, 5.2, GLOWPINK)]))
    P.append(Prop("ham radio", [bench(6, 3), Box(.4, .3, 3.4, 3.6, 2, 5.6, lambda p, n: (52, 62, 62) if n[1] > .5 else (98, 110, 102), "FK_RadioSet"), lit(.7, 2, 4.6, 2.2, 2.1, 5.2, GLOWAMBER), Cyl(1, (2.9, 4.9), .45, 2, 2.2, (170, 172, 156)), knobs(.6, 3.4, 4, 2, 5), Box(3.9, .4, 3.4, 5.6, 1.8, 4.8, (78, 90, 96), "FK_RadioSet"), Cyl(1, (4.75, 4.1), .5, 1.8, 1.9, INK), Wire((5, 1, 4.8), (5.3, .5, 9.5), PALE, thin=True),
             Wire((4.2, 2.6, 3.4), (4.2, 2.6, 4.7), DARK, thin=True, wide=2), Ball((4.2, 2.6, 4.9), .3, (132, 140, 132)), Box(1, 2.2, 3.4, 2.4, 2.9, 3.6, (164, 158, 134))]))
    P.append(Prop("oscilloscope", [[Wire((x, y, .4), (x, y, 5), PALE, "FK_Pole", wide=2) for x in (.3, 2.9) for y in (.3, 2.3)], Box(.1, .1, 1, 3.1, 2.5, 1.4, GUN, "FK_Shelf"), Box(.4, .4, 1.4, 2.7, 2.2, 2.6, (116, 84, 60)), Box(.1, .1, 3.4, 3.1, 2.5, 3.8, GUN, "FK_Shelf"), Box(.2, .2, 3.8, 3, 2.3, 6.2, (104, 122, 122), "FK_MonitorBank"), face(.4, 4.2, 1.5, 1.6, 2.32, scope(GREENGLOW)), knobs(2, 2.9, 4.5, 2.3, 2), knobs(2, 2.9, 5.4, 2.3, 2), [Ball((x, y, .25), .25, INK) for x in (.4, 2.8) for y in (.4, 2.2)]]))
    P.append(Prop("dead sets", [[[Box(x, y, z, x + w, y + 2, z + h, lambda p, n, c=c: c, "FK_CRTTelevision"), Quad((x + .3, y + 2.02, z + .35), (x + w - .8, y + 2.02, z + .35), (x + .3, y + 2.02, z + h - .35), lambda u, v: (74, 88, 92) if abs(u - v) < .3 else (30, 40, 44))] for x, y, z, w, h, c in ((0, .2, 0, 3.4, 2.8, (92, 100, 98)), (3.5, .1, 0, 3, 2.4, (116, 112, 96)), (.4, 0, 2.8, 2.9, 2.3, (72, 84, 90)), (3.6, .2, 2.4, 2.7, 2.2, (100, 92, 84)), (1.6, .1, 5.1, 2.8, 2.2, (84, 98, 98)))], Wire((2.6, .8, 7.3), (1.6, .8, 8.9), PALE, thin=True), Wire((2.8, .8, 7.3), (4, .8, 8.7), PALE, thin=True)]))
    return P


def lights():
    P = []
    P.append(Prop("floor neon", [Box(.4, .2, 0, 4.6, 1.6, .5, DARK, "FK_LampPost"), Wire((1, .8, .5), (1, .8, 6), (92, 104, 104), "FK_LampPost", wide=2), Wire((4, .8, .5), (4, .8, 6), (92, 104, 104), "FK_LampPost", wide=2), face(.3, 1.6, 4.4, 4.6, .95, lambda u, v, w, h: GLOWPINK if abs(math.hypot(u - 2.2, v - 2.5) - 1.7) < .22 else (GLOWCYAN if (abs(v - 2.5 - (u - 2.2) * .8) < .24 or abs(v - 2.5 + (u - 2.2) * .8) < .24) and math.hypot(u - 2.2, v - 2.5) < 1.2 else None))]))
    P.append(Prop("lava lamp", [Box(0, 0, 0, 2.2, 2.2, 2.4, grain((86, 98, 98)), "FK_Shelf"), Cyl(2, (1.1, 1.1), (.55, .4), 2.4, 3.1, (150, 152, 140)), Cyl(2, (1.1, 1.1), (.5, .3), 3.1, 5.3, lambda p, n: (255, 120, 70) if math.sin(p[2] * 3.1 + p[0]) > .25 else (188, 70, 128), "FK_StreetLamp", keep=True), Cyl(2, (1.1, 1.1), (.32, .2), 5.3, 5.8, (150, 152, 140))], sides=1))
    r = random.Random(3)
    P.append(Prop("fish tank", [Box(0, .1, 0, 5, 2.3, 2.8, doors(GUN, (1.7, 3.4)), "FK_Shelf"), Box(.1, .2, 2.8, 4.9, 2.2, 5.6, lambda p, n: (96, 206, 214) if n[2] > .5 else ((58, 120, 92) if (p[0] * 2.1) % 1.5 < .28 and p[2] < 4.4 + math.sin(p[0] * 5) * .5 else ((150, 132, 96) if p[2] < 3.2 else ((255, 154, 76) if (p[0] * 1.3 + p[2] * 2.7) % 3.4 < .3 and p[2] > 3.6 else (40, 122, 146)))), "FK_Water", keep=True), Box(.1, .2, 5.6, 4.9, 2.2, 6, DARK, "FK_Shelf"), lit(.4, 2.2, 5.5, 4.6, 2.3, 5.7, (190, 246, 246))]))
    P.append(Prop("grow shelf", [[Box(x, y, 0, x + .3, y + .3, 7.6, STEEL, "FK_Shelf") for x in (0, 4.5) for y in (0, 1.7)], [[Box(0, 0, z, 4.8, 2, z + .25, STEEL, "FK_Shelf"), Box(.3, .3, z + .25, 4.5, 1.8, z + .8, (70, 62, 56), "FK_PottedPlant"), [Ball((.7 + i * .62, .7 + (i % 2) * .6, z + 1.1 + r.random() * .4), .42, mul((86, 156, 84), r.uniform(.75, 1.25)), "FK_PottedPlant") for i in range(6)], lit(.4, .8, z + 2.1, 4.4, 1.2, z + 2.3, (214, 120, 255))] for z in (.6, 2.9, 5.2)], Box(0, 0, 7.4, 4.8, 2, 7.6, STEEL, "FK_Shelf")]))
    P.append(Prop("paper lamp", [Box(.2, .2, 0, 2, 2, .3, DARK, "FK_LampPost"), Box(.3, .3, .3, 1.9, 1.9, 5, lambda p, n: (62, 70, 72) if min(p[0] - .3, 1.9 - p[0]) < .14 and min(p[1] - .3, 1.9 - p[1]) < .14 or (p[2] - .3) % 1.55 < .14 else (255, 214, 142), "FK_StreetLamp", keep=True), Box(.2, .2, 5, 2, 2, 5.3, DARK)], sides=1))
    return P


def household():
    P = []
    P.append(Prop("laundry basket", [Cyl(2, (1.3, 1.3), (.95, 1.2), 0, 2.8, lambda p, n: (52, 66, 72) if p[2] % .7 < .24 and (p[0] - p[1]) % .7 < .4 else (112, 130, 134), "FK_Bin"), Ball((1, 1.2, 2.9), .7, (150, 148, 132)), Ball((1.8, 1.5, 2.8), .55, (146, 84, 62)), Wire((2.2, 2.2, 2.8), (2.5, 2.6, 1.2), (86, 98, 116), thin=True, wide=2)], sides=1))
    P.append(Prop("ironing board", [Wire((1, 1, 0), (5, 1, 3.4), PALE, "FK_Pole", wide=2), Wire((5, 1, 0), (1, 1, 3.4), PALE, "FK_Pole", wide=2), Box(.2, .3, 3.4, 5.9, 1.8, 3.8, lambda p, n: (92, 118, 126) if (p[0] + p[1]) % 1.2 < .6 else (150, 154, 142), "FK_Bench"), Box(4.4, .6, 3.8, 5.7, 1.4, 4.2, STEEL), Box(4.6, .8, 4.2, 5.6, 1.2, 4.8, RED2), Wire((5.6, 1, 4.6), (6, .4, 6.4), DARK, thin=True)], sides=2))
    P.append(Prop("vacuum cleaner", [Cyl(0, (1.2, 1.1), 1, .4, 3.2, (170, 76, 52), "FK_Bin"), Cyl(0, (1.2, 1.1), .75, 3.2, 3.6, PALE), Box(.8, .3, 0, 2.8, 2.1, .4, DARK), Wire((3.6, 1.2, 1.2), (4.4, 1.2, 2.6), INK, thin=True, wide=2), Wire((4.4, 1.2, 2.6), (4.2, .6, 5), INK, thin=True, wide=2), Wire((4.2, .6, 5), (4.6, 1.8, .4), PALE, thin=True, wide=2), Box(3.9, 1.6, 0, 5, 2.3, .4, INK, "FK_Bin")]))
    P.append(Prop("rubbish bin", [Cyl(2, (1, 1), (.8, .95), 0, 3, lambda p, n: mul((86, 100, 104), .7) if p[2] > 2.6 else (86, 100, 104), "FK_Bin"), Cyl(2, (1, 1), .95, 3, 3.3, (116, 130, 130)), Box(.7, 1.8, .1, 1.3, 2.2, .4, INK), Box(1.2, .8, 3.3, 1.9, 1.4, 3.6, (162, 156, 134))], sides=1))

    def panel(p, n): return (76, 84, 86) if p[2] < .5 or p[2] > 8 or p[2] % 2.6 < .22 or p[0] % 2.2 < .25 else ((108, 78, 92) if (p[0] + p[2]) % 2.4 < .7 else (148, 142, 124))
    P.append(Prop("folding screen", [Box(0, 0, 0, 2.3, .5, 8.4, panel, "FK_InsidePartition"), Box(2.3, .5, 0, 4.6, 1, 8.4, panel, "FK_InsidePartition"), Box(4.6, 0, 0, 6.9, .5, 8.4, panel, "FK_InsidePartition"), room(0, 0, 0, 7, 1, 8, "FK_InsidePartition")]))
    P.append(Prop("bathroom cabinet", [Box(0, 0, 5.4, 3, 1, 8.2, ENAMEL, "FK_MirroredGlass"), Quad((.2, 1.02, 5.6), (2.8, 1.02, 5.6), (.2, 1.02, 8), lambda u, v: (62, 74, 78) if abs(u - 1.3) < .08 else ((184, 202, 198) if (u + v) % 2.4 < .5 else (132, 158, 162))), lit(.4, .4, 8.2, 2.6, .9, 8.5, (246, 240, 206)), Box(.2, 0, 4.4, 2.8, .8, 4.7, STEEL), bottles(.5, 2.5, .4, 4.7, 5, .6)]))
    P.append(Prop("weights bench", [Box(1.4, .6, 1.6, 3.2, 6, 2.1, (44, 50, 56), "FK_Bench"), Box(2, 1, 0, 2.6, 1.6, 1.6, STEEL, "FK_Bench"), Box(2, 5, 0, 2.6, 5.6, 1.6, STEEL, "FK_Bench"), [Box(x, 1, 0, x + .35, 1.4, 4.4, STEEL, "FK_Pole") for x in (.9, 3.4)], Wire((-.0, 1.2, 4.5), (4.6, 1.2, 4.5), PALE, wide=2), [Cyl(0, (1.2, 4.5), 1.1, x, x + .4, INK) for x in (.1, 4.1)], Cyl(2, (4, 4.6), .7, 0, .5, INK, "FK_Bench")]))
    P.append(Prop("sewing machine", [Box(0, 0, 2.8, 5, 2.6, 3.2, grain((98, 110, 108)), "FK_Desk"), legs(.1, .1, 4.9, 2.5, 2.8, INK), Wire((.8, 1.3, .5), (4.2, 1.3, .5), INK, wide=2), Box(1, .8, 3.2, 1.8, 1.6, 4.9, (52, 62, 66), "FK_Desk"), Box(1, .8, 4.6, 3.8, 1.6, 5.2, (52, 62, 66), "FK_Desk"), Box(3.2, .8, 3.2, 3.8, 1.6, 4.6, (52, 62, 66)), Cyl(0, (1.2, 4.6), .6, .7, .95, STEEL), Quad((2, 1, 3.25), (4.8, 1, 3.25), (2, 2.6, 3.25), RUST_CLOTH), Quad((3, 2.62, 1.6), (4.8, 2.62, 1.6), (3, 2.62, 3.2), mul(RUST_CLOTH, .8)), lit(3.3, 1.6, 4.3, 3.7, 1.7, 4.5, (255, 226, 150))]))
    return P


def children():
    P = []
    P.append(Prop("toy box", [Box(0, 0, 0, 4, 2.4, 2.2, lambda p, n: (62, 74, 82) if p[2] > 1.9 else ((ORANGE, TEAL, (176, 150, 70))[int(p[0] / 1.35) % 3] if n[1] > .5 and .5 < p[2] < 1.5 else (84, 100, 110)), "FK_CardboardBox"), Ball((1, 1.2, 2.5), .6, RED2), Box(1.9, .7, 2, 2.9, 1.7, 3, (96, 176, 170)), Cyl(2, (3.3, 1.3), .3, 2, 3.4, (206, 170, 76)), Box(4.3, .8, 0, 5.4, 1.5, .7, ORANGE, "FK_CardboardBox"), [Ball((x, 1.5, .2), .22, INK) for x in (4.6, 5.2)]]))
    P.append(Prop("high chair", [legs(.1, .1, 2.5, 2.5, 3.4, STEEL, "FK_SwivelChair", .35), Box(.4, .4, 3.2, 2.2, 2, 3.6, TEAL, "FK_SwivelChair"), Box(.4, .3, 3.6, 2.2, .6, 6, TEAL, "FK_SwivelChair"), Box(.1, 1.8, 4.4, 2.5, 2.9, 4.7, BONE, "FK_SwivelChair"), Cyl(2, (1, 2.3), .3, 4.7, 5, ORANGE)]))
    P.append(Prop("pram", [[Cyl(0, (y, .7), .65, x, x + .2, lambda p, n: INK, "FK_Pole") for x in (.3, 2.4) for y in (1, 3.8)], Box(.4, .6, 1.4, 2.5, 4.2, 2.8, (74, 84, 116), "FK_Bench"), Box(.4, .6, 2.8, 2.5, 2, 4.2, lambda p, n: (92, 102, 136) if p[1] % .7 > .15 else (58, 66, 92), "FK_Bench"), Box(.6, 2.2, 2.8, 2.3, 4, 3, (176, 172, 150)), Wire((.6, 4.2, 2.6), (.6, 5.4, 4.2), PALE, thin=True, wide=2), Wire((2.3, 4.2, 2.6), (2.3, 5.4, 4.2), PALE, thin=True, wide=2), Wire((.6, 5.4, 4.2), (2.3, 5.4, 4.2), PALE, thin=True, wide=2)]))
    return P


def designs():
    P = []
    #Sofas on 7 by 4: a black vinyl one with steel ends, and one in a patched green cord.
    a = sofa(7, 3.4, (58, 66, 74), 3, 3.8, .5); P.append(Prop("sofa 2", [a, [Box(x, .3, 0, x + .25, 3.4, 3.3, PALE, "FK_BoothSeat") for x in (-.0, 6.75)], Box(4.6, 1.3, 2.2, 5.9, 2, 3.2, (190, 102, 64))]))
    P.append(Prop("sofa 3", [sofa(7, 3.4, (92, 116, 100), 2, 4.2, 1), Quad((1.4, 1.1, 2.4), (3.2, 1.1, 2.4), (1.4, 1.25, 4.24), lambda u, v: (150, 120, 76) if (int(u * 2) + int(v * 2)) % 2 else (112, 70, 74)), Quad((3.7, 3.52, 1.3), (5, 3.52, 1.3), (3.7, 3.52, 2.2), (124, 112, 78))]))
    P.append(Prop("armchair 2", [sofa(3.8, 3.6, (86, 78, 116), 1, 4.4, .8), Box(1.1, 1.3, 2.2, 2.6, 1.9, 3.4, (170, 154, 90))]))
    P.append(Prop("armchair 3", [sofa(3.8, 3.6, (72, 104, 110), 1, 4.2, .6), [Box(x, .3, 0, x + .3, 3.6, 3.3, PALE, "FK_BoothSeat") for x in (0, 3.5)], Box(0, 0, 3.6, 3.8, .6, 4.4, (72, 104, 110), "FK_BoothSeat")]))

    P.append(Prop("single bed 2", [bed(4, (112, 72, 78), (56, 64, 70)), Quad((.05, 3.4, 2.7), (3.95, 3.4, 2.7), (.05, 6.4, 2.7), lambda u, v: (150, 132, 96) if (int(u) + int(v)) % 2 else (112, 72, 78))]))
    P.append(Prop("single bed 3", [bed(4, (90, 110, 86), (104, 114, 118), stripe=(66, 80, 70)), [Wire((x, .2, 1), (x, .2, 5), PALE, wide=1) for x in (.5, 1.5, 2.5, 3.5)], Wire((0, .2, 5), (4, .2, 5), PALE, wide=2)]))
    P.append(Prop("single bed 4", [bed(4, (58, 74, 122), (176, 88, 54)), Quad((.05, 2.9, 2.7), (3.95, 2.9, 2.7), (.05, 6.9, 2.7), lambda u, v: (240, 214, 130) if math.hypot(u % 1.3 - .6, v % 1.3 - .6) < .2 else None), Box(.2, .1, 4, 1, .45, 5.4, (196, 190, 164), "FK_Bunk"), Box(3, .1, 4, 3.8, .45, 5.4, (196, 190, 164), "FK_Bunk"), Ball((3.2, 1.9, 3.4), .45, (150, 104, 66))]))

    mug = lambda x, y, z, c=(182, 176, 150): Cyl(2, (x, y), .28, z, z + .55, c, None)
    P.append(Prop("kitchen table 2", [Box(0, 0, 3, 4, 4, 3.4, lambda p, n: ((62, 72, 78) if (int(p[0] * 1.5) + int(p[1] * 1.5)) % 2 else (142, 148, 138)) if n[2] > .5 else PALE, "FK_Desk"), legs(.1, .1, 3.9, 3.9, 3, PALE), Box(.6, 2.4, 3.4, 2, 3.4, 3.5, (164, 158, 134)), mug(2.9, 1.2, 3.4, TEAL), Cyl(2, (1.4, 1.1), .3, 3.4, 4.6, (96, 150, 104), None)], sides=1))
    P.append(Prop("kitchen table 3", [Box(0, 0, 3, 4, 4, 3.4, lambda p, n: (158, 82, 60) if n[2] > .5 and min(p[0], p[1], 4 - p[0], 4 - p[1]) > .3 else (74, 84, 88), "FK_Desk"), legs(.1, .1, 3.9, 3.9, 3, DARK), Cyl(2, (2, 2), .7, 3.4, 4.3, (118, 134, 130), None), mug(.9, 2.9, 3.4), mug(3.1, 1, 3.4)], sides=1))
    P.append(Prop("kitchen chair 2", [chair(0, 0, (168, 84, 56)), Box(.3, 0, 2.8, 1.7, .42, 4, (120, 58, 44))]))
    P.append(Prop("kitchen chair 3", [chair(0, 0, (82, 96, 72)), Quad((.05, .05, 2.5), (1.95, .05, 2.5), (.05, 1.95, 2.5), (152, 142, 104))]))

    def shell(col, h=8.6): return [Box(0, 0, 0, 5.4, 2.8, h, col, "FK_Locker"), Box(0, 0, h, 5.6, 3, 9, GUN, "FK_Locker")]
    P.append(Prop("wardrobe 2", [shell(lambda p, n: mul((96, 116, 112), .55) if n[1] > .5 and (abs(p[0] - 1.8) < .12 or abs(p[0] - 3.6) < .12 or p[2] < .4) else ((44, 56, 60) if n[1] > .5 and 6.6 < p[2] < 7.8 and p[2] % .4 < .2 and .4 < p[0] % 1.8 < 1.4 else (96, 116, 112))), [Box(1.35 + i * 1.8, 2.8, 4, 1.55 + i * 1.8, 3, 4.8, PALE) for i in range(3)], room(1, 0, 9, 4, 3, 10, "FK_CardboardBox"), Box(1, .4, 9, 3.6, 2.4, 9.9, (112, 82, 62)), room(1, 1, 10, 3, 2, 11, "FK_CardboardBox")]))
    P.append(Prop("wardrobe 3", [shell(doors((84, 66, 84), (2.7,))), Quad((.4, 2.83, 1), (2.4, 2.83, 1), (.4, 2.83, 8), lambda u, v: (178, 198, 198) if (u + v) % 3 < .5 else (116, 142, 150)), Quad((3, 2.83, 5.4), (4.6, 2.83, 5.4), (3, 2.83, 7.6), lambda u, v: (GLOWPINK if (u + v) % 1.4 < .3 else (60, 44, 76))), room(1, 0, 9, 4, 3, 10, "FK_CardboardBox"), Box(.8, .5, 9, 3.4, 2.2, 10.4, (116, 126, 128)), room(1, 1, 10, 3, 2, 11, "FK_CardboardBox")]))
    P.append(Prop("study desk 2", [desk(6, 3, (74, 88, 98)), Box(.6, .3, 3.5, 3.4, 1.8, 5.6, (104, 112, 108), "FK_Desk"), face(.9, 3.9, 1.8, 1.4, 1.82, lambda u, v, w, h: GLOWAMBER if v % .4 > .18 and (u * 2 + int(v / .4)) % 2.1 > .6 else (46, 32, 22)), Box(1, 2, 3.5, 3, 2.8, 3.8, INK), books(4, 5.8, .2, .9, 3.5, 8)]))
    P.append(Prop("study desk 3", [desk(6, 3, (92, 88, 84)), Quad((.6, .8, 3.54), (3.8, .8, 3.54), (.6, 2.7, 3.54), lambda u, v: (118, 164, 178) if u % .5 < .07 or v % .5 < .07 else (52, 92, 116)), Box(4.3, .4, 3.5, 5.6, 1.6, 4.4, (150, 74, 58)), Wire((.6, .4, 3.5), (.9, .5, 5.6), PALE, thin=True, wide=2), Ball((1.3, .9, 5.5), .45, (206, 236, 240), keep=True), Cyl(2, (4.6, 2.4), .25, 3.5, 4.2, (170, 164, 140), None)]))

    def fridge(c, split, trim): return Box(0, 0, 0, 3.2, 3, 7.2, lambda p, n: mul(c, .95) if n[1] < .5 else ((52, 62, 64) if abs(p[2] - split) < .13 or p[2] < .4 else (trim if 2.5 < p[0] < 2.8 and split - 2 < p[2] < split + 1.2 and abs(p[2] - split) > .4 else c)), "FK_Fridge")
    P.append(Prop("fridge 2", [fridge((86, 116, 116), 5.2, PALE), Box(.5, .4, 7.2, 1.6, 1.6, 8.2, (164, 158, 134)), Cyl(2, (2.3, 1.2), .45, 7.2, 8, (150, 92, 62), None), room(0, 0, 7, 3, 3, 8, "FK_Fridge")]))
    P.append(Prop("fridge 3", [fridge((160, 92, 58), 4.6, (210, 196, 150)), Box(.4, 3, 5.4, 1.2, 3.06, 6.3, PAPER), Box(1.4, 3, 5.8, 2, 3.06, 6.4, (120, 170, 176)), Box(.5, .4, 7.2, 2.6, 1.8, 7.8, INK), room(0, 0, 7, 3, 3, 8, "FK_Fridge")]))
    P.append(Prop("television 2", [Box(0, .1, .8, 4.6, 2.3, 1.4, PALE, "FK_Shelf"), legs(.1, .2, 4.5, 2.2, .8, PALE, "FK_Shelf"), tv(.2, 0, 1.4, 4.2, 3, 2, (170, 84, 56), (150, 206, 236))]))
    P.append(Prop("television 3", [Box(0, .1, 0, 4.6, 2.3, 1.4, (72, 84, 88), "FK_Shelf"), tv(.2, 0, 1.4, 4.2, 3, 2, (150, 150, 136), (150, 226, 150)), Box(.4, .4, 4.4, 2, 1.4, 4.9, INK)]))
    return P


def places():
    P = []
    #Schools.
    P.append(Prop("blackboard", [Box(0, 0, 3, 7, .4, 8, lambda p, n: (128, 138, 130) if p[0] < .25 or p[0] > 6.75 or p[2] < 3.3 or p[2] > 7.75 else ((206, 212, 200) if (p[2] % .9 < .14 and (p[0] * 2.3 + int(p[2] / .9) * 1.7) % 3.1 > 1 and p[0] < 4.4) or abs(math.hypot(p[0] - 5.6, p[2] - 5.6) - .8) < .1 else (34, 58, 54)), "FK_Poster"), Box(.3, .4, 3, 6.7, .8, 3.2, PALE), Box(1, .4, 3.2, 1.8, .8, 3.5, (150, 116, 84))]))
    P.append(Prop("science bench", [Box(0, .2, 0, 7, 2.8, 3.6, doors((78, 98, 104), (2.3, 4.6)), "FK_Counter"), Box(0, 0, 3.6, 7, 3, 4, INK, "FK_Counter"), basin(.4, .7, 4, 1.4, 1.5), tap(1.1, .3, 4), [Cyl(2, (x, 1.2), r, 4, 4 + h, c, None) for x, r, h, c in ((2.6, .35, 1.1, (96, 190, 150)), (3.4, .28, 1.6, (150, 190, 200)), (4.1, .4, .8, (214, 130, 70)))], Wire((5, .7, 4), (5, .7, 6.4), PALE, wide=2), Wire((5, .7, 5.8), (5.8, 1, 5.8), PALE, thin=True), Ball((5.8, 1.1, 5.3), .45, (118, 176, 214)), Cyl(2, (5.8, 1.1), .15, 4, 4.5, STEEL), lit(5.7, 1, 4.5, 5.9, 1.2, 4.8, (110, 170, 255))]))
    P.append(Prop("globe", [Cyl(2, (1.3, 1.3), (.9, .4), 0, .5, GUN, "FK_LampPost"), Wire((1.3, 1.3, .5), (1.3, 1.3, 2.6), PALE, "FK_LampPost", wide=2), Ball((1.3, 1.3, 3.8), 1.2, lambda p, n: (112, 140, 92) if math.sin(p[0] * 3 + p[2] * 1.4) + math.cos(p[2] * 2.7 - p[1]) > .5 else (58, 102, 136), "FK_StreetLamp"), Wire((1.3, 1.3, 5), (1.3, 1.3, 5.3), PALE)], sides=1))
    P.append(Prop("coat pegs", [Box(0, 0, 4.6, 7, .4, 5.2, GUN, "FK_Shelf"), [[Box(.3 + i * 1.35, .3, 2.4 + (i % 2) * .4, 1.25 + i * 1.35, 1, 4.8, c, "FK_Shelf")] for i, c in enumerate((ORANGE, STEELBLUE, (156, 140, 72), PLUM, TEAL))], Box(0, 0, .7, 7, 1.2, 1, STEEL, "FK_Bench"), [Box(.5 + i * 1.5, .3, 0, 1.2 + i * 1.5, 1.1, .5, (62, 58, 56)) for i in range(4)]]))
    #Clinics.
    wheel = lambda x: Cyl(0, (1.4, 1.4), 1.35, x, x + .2, lambda p, n: INK if math.hypot(p[1] - 1.4, p[2] - 1.4) > 1.05 else ((150, 160, 156) if (math.atan2(p[2] - 1.4, p[1] - 1.4) * 2.5) % 1 < .2 else (62, 72, 76)), "FK_SwivelChair")
    P.append(Prop("wheelchair", [wheel(0), wheel(2.8), Box(.3, .6, 1.8, 2.7, 2.8, 2.2, TEAL, "FK_SwivelChair"), Box(.3, .5, 2.2, 2.7, .8, 4.6, TEAL, "FK_SwivelChair"), [Box(x, .8, 3, x + .3, 2.6, 3.2, INK) for x in (.1, 2.6)], [Wire((x, .5, 4.4), (x, -.0, 4.8), PALE, thin=True, wide=2) for x in (.5, 2.5)], [Wire((x, 2.8, 1.8), (x, 3.7, .4), PALE, thin=True, wide=2) for x in (.7, 2.3)], Box(.6, 3.4, .2, 2.4, 3.9, .5, STEEL, "FK_SwivelChair")]))
    P.append(Prop("privacy curtain", [[Wire((x, .5, 0), (x, .5, 9), PALE, "FK_Pole", wide=2) for x in (.2, 6.8)], Wire((.2, .5, 9), (6.8, .5, 9), PALE, wide=2), Box(.4, .3, 1.2, 5.4, .8, 8.8, lambda p, n: mul((92, 150, 148), .7 + .4 * abs(math.sin(p[0] * 3.4))), "FK_InsidePartition"), [Box(x - .4, 0, 0, x + .4, 1, .3, STEEL) for x in (.4, 6.6)]]))
    P.append(Prop("weighing scales", [Box(0, .4, 0, 2.4, 2.8, .6, lambda p, n: INK if n[2] > .5 and .3 < p[0] < 2.1 and .8 < p[1] < 2.6 else ENAMEL, "FK_Sink"), Box(.8, 0, .6, 1.6, .7, 6, ENAMEL, "FK_Sink"), Box(-.0, .1, 6, 2.4, .7, 7, lambda p, n: (58, 70, 72) if n[1] > .5 and p[0] % .3 < .1 else ENAMEL, "FK_Sink"), Box(1.5, .7, 6.3, 1.9, .9, 6.8, RED2)]))
    #Offices.
    r = random.Random(12)
    P.append(Prop("waste bin", [Cyl(2, (1, 1), (.7, .95), 0, 2.2, lambda p, n: (34, 42, 46) if p[2] % .5 < .2 else (108, 120, 120), "FK_Bin"), [Ball((1 + r.uniform(-.4, .4), 1 + r.uniform(-.4, .4), 2.2 + r.random() * .3), .35, mul((176, 172, 154), r.uniform(.85, 1.1))) for i in range(4)], Ball((2.2, 1.7, .3), .3, (168, 164, 146))], sides=1))
    P.append(Prop("partition screen", [Box(0, 0, .5, 7, .7, 6.6, lambda p, n: (110, 122, 120) if p[2] > 6.3 or p[0] < .2 or p[0] > 6.8 else ((164, 158, 134) if n[1] > .5 and ((1 < p[0] < 2.2 and 4 < p[2] < 5.4) or (4 < p[0] < 5 and 4.4 < p[2] < 5.2)) else (mul(STEELBLUE, .85) if (p[0] + p[2]) % .8 < .3 else mul(STEELBLUE, .75))), "FK_InsidePartition"), [Box(x, 0, 0, x + .5, 1, .5, STEEL, "FK_InsidePartition") for x in (.4, 6.1)]]))
    P.append(Prop("cable reel", [[Cyl(0, (1.5, 1.5), 1.45, x, x + .3, (96, 108, 104), "FK_CableTray") for x in (0, 2.5)], Cyl(0, (1.5, 1.5), 1, .3, 2.5, lambda p, n: (150, 82, 56) if p[0] % .4 < .26 else (92, 46, 38), "FK_CableTray"), Wire((1.4, 2.4, 1), (2.2, 3.6, .2), (150, 82, 56), thin=True, wide=2)], sides=2))
    #Shops.
    P.append(Prop("shop baskets", [[Box(.1 + (i % 2) * .15, .1, i * .55, 2.7 + (i % 2) * .15, 2.1, i * .55 + .5, lambda p, n, i=i: (40, 50, 54) if p[2] % .3 < .1 else ((178, 66, 56), (70, 118, 122))[i % 3 == 1], "FK_Shelf") for i in range(7)], Wire((.3, 1, 3.9), (2.6, 1, 4.8), PALE, thin=True)], sides=2))
    r = random.Random(21)
    P.append(Prop("sale bin", [Box(0, 0, .6, 4.6, 3.6, 3, lambda p, n: (212, 68, 58) if n[2] < .5 and 1.6 < p[2] < 2.6 else ((130, 142, 138) if p[0] % .7 < .2 or p[2] % .7 < .2 else (60, 72, 76)), "FK_Shelf"), legs(.1, .1, 4.5, 3.5, .6, STEEL, "FK_Shelf"), [Box(x, y, 2.8, x + .8, y + .7, 3.2 + r.random() * .7, r.choice([(96, 176, 170), (206, 160, 76), (150, 96, 160), (176, 84, 64), (170, 168, 148)])) for x in (.3, 1.3, 2.4, 3.4) for y in (.3, 1.3, 2.4)], Wire((.3, .2, 3), (.3, .2, 5.6), PALE, wide=2), Box(.1, .1, 5.4, 2.4, .4, 6.8, (212, 68, 58), "FK_Poster"), Box(.4, .4, 5.8, 2.1, .45, 6.4, (240, 224, 170))]))
    P.append(Prop("mannequin", [Cyl(2, (1.2, 1.2), .8, 0, .3, STEEL, "FK_LampPost"), Wire((1.2, 1.2, .3), (1.2, 1.2, 2.6), PALE, "FK_LampPost", wide=2), Cyl(2, (1.2, 1.2), (.65, .45), 2.6, 4.2, (62, 74, 92), "FK_LampPost"), Cyl(2, (1.2, 1.2), (.45, .72), 4.2, 6.2, (150, 82, 56), "FK_LampPost"), Cyl(2, (1.2, 1.2), .2, 6.2, 6.8, BONE), Ball((1.2, 1.2, 7.3), .5, BONE, "FK_LampPost"), Wire((.5, 1.2, 6), (.3, 1.5, 4.2), (150, 82, 56), thin=True, wide=2), Wire((1.9, 1.2, 6), (2.1, 1.5, 4.2), (150, 82, 56), thin=True, wide=2)], sides=1))
    #Police.
    P.append(Prop("height chart", [Box(0, 0, 0, 5, .4, 10, lambda p, n: INK if p[2] % 1 < .14 and (p[2] % 2 < .2 or p[0] < 2) else ((174, 172, 156) if p[0] > .2 and p[0] < 4.8 else STEEL), "FK_Poster"), [Box(4, .4, 1.4 + i * 2, 4.7, .45, 2 + i * 2, INK) for i in range(4)]]))
    P.append(Prop("holding bench", [Box(0, .2, 1.5, 7, 2, 1.9, lambda p, n: (120, 134, 132) if p[0] % 1.75 > .14 else (56, 68, 72), "FK_Bench"), [Box(x, .4, 0, x + .5, 1.8, 1.5, GUN, "FK_Bench") for x in (.4, 3.2, 6.1)], Wire((.4, .3, 4), (6.6, .3, 4), PALE, "FK_Pole", wide=2), [Wire((x, .3, 1.9), (x, .3, 4), PALE, wide=2) for x in (.4, 6.6)], [Wire((x, .4, 4), (x + .2, .7, 2.9), (176, 184, 178), thin=True) for x in (1.8, 3.6, 5.2)]]))
    P.append(Prop("tally marks", [Box(0, 0, 4, 4, .6, 6.4, lambda p, n: None, "FK_Poster"), Quad((.2, .12, 4), (3.8, .12, 4), (.2, .12, 6.4), lambda u, v: (166, 172, 160) if (v % 1.2 < .9 and u % .3 < .11 and u % 1.8 < 1.2) or (v % 1.2 < .9 and abs((u % 1.8) - v % 1.2 * 1.3) < .08) else None, keep=True)]))
    for n, c in (("red", (255, 70, 58)), ("green", (112, 246, 130))):
        P.append(Prop("cell lamp " + n, [Box(0, 0, 9, 1.8, .7, 10.6, INK, "FK_StreetLamp"), Ball((.9, .8, 9.8), .5, c, "FK_StreetLamp", keep=True), Wire((.9, .3, 10.6), (.9, .3, 13), STEEL, wide=2)]))
    return P




def all_indoors(): return floors() + services() + machines() + lights() + household() + children() + designs() + places()
