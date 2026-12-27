# The streets', alleys' and yards' props.
import random
import homes, lines, neon, offices, shops, works, trees, parks, ground, walls, indoors
from iso import *
from roofs import *
CLOTH = (96, 74, 78); BLUE = (62, 82, 100); TARP = (66, 84, 86); WOOD = (83, 95, 93); PAPER = (156, 150, 128); BAG = (30, 36, 40)


def bag(x, y, r, col=BAG): return [Ball((x, y, r * .75), r, col, "FK_Rubbish"), Cyl(2, (x, y), (.3, .5), r * 1.6, r * 1.6 + .6, mul(col, 1.3), None)]


def cloth(x, w, y, z, h, col): return Quad((x, y, z - h), (x + w, y, z - h), (x, y, z), lambda u, v: mul(col, .86 if u % 1.1 < .3 else 1), "FK_CardboardBox")


def stripes(a, b, w=1.2):
    return lambda p, n: a if ((p[0] + p[1] + p[2]) / w) % 2 < 1 else b


def stool(x, y): return [pole(x, y, 0, 2.4, .2, STEEL, "FK_BarStool"), Cyl(2, (x, y), .75, 2.4, 2.9, (150, 74, 62), "FK_BarStool")]


def stall(name, awn, awn2, goods, lantern):
    def aw(u, v): return awn if u % 2.6 < 1.3 else awn2
    r = random.Random(name)
    g = [Box(1.2 + i * 1.35, 3.8 + j * 1.0, 4.2, 2.2 + i * 1.35, 4.6 + j * 1.0, 4.5 + r.random() * .5, r.choice(goods)) for i in range(10) for j in range(2)]
    return Prop(name, [Box(.6, 3.4, 0, 15.4, 5.8, 4.2, lambda p, n: (52, 64, 64) if n[1] > .5 and p[0] % 3 < .3 else ((112, 104, 82) if n[2] > .5 else (74, 84, 78)), "FK_Counter"), g,
            [pole(x, y, 0, 10 if y < 3 else 8.6, .25, MID, "FK_Pole") for x in (1, 15) for y in (1, 6)], Box(1, .8, 0, 15, 1.2, 8, (46, 58, 60), "FK_CorrugatedSteel"),
            Quad((.2, 7.4, 8.4), (15.8, 7.4, 8.4), (.2, .6, 10.6), aw, "FK_PatchedSheet"), Quad((.2, 7.4, 7.5), (15.8, 7.4, 7.5), (.2, 7.4, 8.4), aw),
            Box(1.4, 1.25, 6.6, 14.6, 1.6, 7.2, (255, 226, 150), "FK_FluorescentTube", keep=True), [Ball((x, 7, 6.6), .8, lantern, "FK_StreetLamp", keep=True) for x in (3, 13)]], 2, 1, 4)


def street():
    P = []
    P.append(stall("food stall", (150, 122, 74), (62, 72, 70), [(168, 96, 62), (182, 148, 82), (108, 128, 84), (150, 70, 58)], (244, 150, 74)))
    r = random.Random(3)

    def vend(p, n):
        if n[1] > .5:
            x, z = p[0], p[2]
            if 1.9 < x < 4.9 and 3 < z < 8.4: return None
            if 5.2 < x < 6 and 4 < z < 6.6: return (28, 36, 40)
            if 2 < x < 5 and .9 < z < 1.9: return (22, 28, 32)
        return (66, 86, 92) if abs(n[2]) < .5 else (84, 104, 106)
    P.append(Prop("vending machine", [Box(1.4, .6, 0, 6.6, 4.6, 9.2, vend, "FK_VendingMachine"), Box(1.8, 4.0, 2.8, 5, 4.4, 8.6, lambda p, n: (118, 212, 216) if (p[2] % 1.8) > .5 else (46, 74, 80), keep=True),
             [Box(2.1 + i * .72, 4.3, 3.6 + j * 1.8, 2.55 + i * .72, 4.55, 4.7 + j * 1.8, r.choice([(206, 144, 82), (190, 84, 72), (228, 226, 190), (70, 110, 120)]), keep=True) for i in range(4) for j in range(3)],
             Box(5.4, 4.6, 5.6, 5.8, 4.7, 6.2, AMBER, keep=True)]))
    booth = lambda u, v: (150, 168, 156) if u < .35 or v < .35 or v > 9.2 or abs(v - 3.4) < .2 else ((250, 198, 120) if (u * 2 + v) % 6 < 3.6 else (232, 170, 92))
    P.append(Prop("phone booth", [Box(1.2, .8, 0, 6.8, 6.4, .5, DARK, "FK_PhoneBooth"), Quad((1.4, 6.2, .5), (6.6, 6.2, .5), (1.4, 6.2, 10), lambda u, v: None if .35 <= u <= 4.85 and .35 < v < 9.2 and abs(v - 3.4) > .2 else (86, 104, 102)),
             Quad((6.6, 6.2, .5), (6.6, 1, .5), (6.6, 6.2, 10), lambda u, v: (120, 88, 54) if .35 <= u <= 4.85 and .35 < v < 9.2 and abs(v - 3.4) > .2 else (86, 104, 102), "FK_PhoneBooth"),
             Box(1.4, 1, .5, 6.6, 1.3, 10, (212, 158, 92), "FK_PhoneBooth", keep=True), Box(1.4, 1, .5, 1.7, 6.2, 10, (170, 122, 72), "FK_PhoneBooth"), Box(3, 1.3, 4, 5, 2.2, 7, (30, 38, 42), "FK_Payphone"), Box(5.2, 1.3, 4.2, 5.6, 2, 6.4, (150, 60, 52)),
             Box(1.1, .7, 10, 6.9, 6.5, 11, lambda p, n: (240, 196, 120) if abs(n[2]) < .5 and 10.25 < p[2] < 10.8 else (78, 96, 94), "FK_PhoneBooth")]))

    def cab(p, n):
        if n[1] > .5:
            if abs(p[0] - 4) < .12 or p[2] < .6: return DARK
            if 1.6 < p[0] < 3.4 and 3.6 < p[2] < 5: return (46, 58, 58) if p[2] % .5 < .25 else (92, 108, 100)
            if 4.6 < p[0] < 5.8 and 3.4 < p[2] < 4.6: return (190, 146, 72)
        return (92, 108, 100)
    P.append(Prop("junction box", [Box(1, .8, 0, 7, 3.8, 6, cab, "FK_JunctionBox"), Box(.8, .6, 6, 7.2, 4, 6.4, MID, "FK_JunctionBox"), Cyl(2, (6.4, 1.6), .4, 6.4, 9, COPPER, "FK_Conduit"), Wire((1.4, 3.8, .8), (.4, 6, .1), BLACK, wide=2)]))
    P.append(Prop("bag pile", [bag(2.6, 2.6, 1.9), bag(5.4, 2.4, 1.7, (40, 48, 52)), bag(3.9, 4.8, 1.8, (36, 42, 46)), bag(6.4, 4.9, 1.3), bag(1.6, 5.4, 1.2, (46, 54, 56)), Ball((4, 3, 3), 1.6, (34, 40, 44), "FK_Rubbish"), Box(5.6, 6, 0, 7.2, 7.2, 1.1, WOOD, "FK_CardboardBox")], sides=1))
    P.append(Prop("road barrier", [Box(.2, 3.4, 3, 7.8, 4, 4.8, stripes((206, 146, 72), (30, 34, 38)), "FK_ConcreteBarrier"), Box(.4, 3.5, 1.4, 7.6, 3.9, 2.2, stripes((206, 146, 72), (30, 34, 38)), "FK_ConcreteBarrier"),
             [q for x in (1, 7) for q in (Wire((x, 2.2, 0), (x, 3.7, 4.6), PALE, "FK_Pole", wide=2), Wire((x, 5.2, 0), (x, 3.7, 4.6), PALE, "FK_Pole", wide=2))], [Ball((x, 3.7, 5.4), .6, (250, 176, 76), "FK_WarningBeacon", keep=True) for x in (1, 7)]], sides=2))
    hole = lambda u, v: (112, 118, 104) if u < .5 or u > 7.1 or v < .5 or v > 6.1 else ((176, 112, 60) if abs(v - 2 - .3 * math.sin(u)) < .3 else ((64, 112, 116) if abs(v - 3.4 + .3 * math.sin(u * .8)) < .3 else ((96, 100, 96) if abs(v - 4.6) < .35 else (12, 16, 18))))
    cone = lambda x, y: [Box(x - .8, y - .8, 0, x + .8, y + .8, .3, (30, 34, 38)), Cyl(2, (x, y), (.6, .15), .3, 2.6, lambda p, n: (226, 210, 180) if 1.1 < p[2] < 1.6 else (206, 104, 60), "FK_Bollard")]
    P.append(Prop("cable trench", [Quad((.2, .6, .3), (7.8, .6, .3), (.2, 7.2, .3), hole, "FK_CableTrenchCover"), Box(.2, .6, 0, 7.8, 7.2, .28, (90, 96, 88), "FK_CableTrenchCover"), cone(1.2, 6.6), cone(6.8, 1.4), Box(4.6, .4, .3, 7.6, 2.2, 1.0, (92, 84, 70), "FK_Earth")], sides=2))
    glass = lambda u, v: (118, 140, 138) if u % 5 < .25 or v < .3 or v > 8.4 else ((46, 66, 72) if (u + v) % 5 > .6 else (84, 110, 114))
    P.append(Prop("bus shelter", [Quad((.6, 1, 1), (15.4, 1, 1), (.6, 1, 9.8), glass, "FK_BusShelter"), [pole(x, y, 0, 10, .3, STEEL, "FK_BusShelter") for x in (.8, 15.2) for y in (1, 5.8)], Box(0, .4, 10, 16, 7.2, 10.8, lambda p, n: (110, 206, 210) if n[1] > .5 and 10.2 < p[2] < 10.6 else (68, 86, 88), "FK_BusShelter"),
             Box(1.4, 1.8, 2.2, 8.4, 3.6, 2.7, WOOD, "FK_Bench"), [Box(x, 2, 0, x + .4, 3.4, 2.2, DARK, "FK_Bench") for x in (2, 7.4)], Box(9.4, 1.2, 1.2, 12.4, 1.7, 8.4, lambda p, n: (236, 176, 104) if p[2] > 4.6 else (190, 116, 92), "FK_BacklitSignBox", keep=True),
             Box(13, 1.6, 0, 14.8, 3.4, 6, lambda p, n: (120, 214, 160) if n[1] > .5 and 4 < p[2] < 5.2 and 13.3 < p[0] < 14.5 else (96, 108, 98), "FK_TicketMachine"), Box(1.6, 5, 8.6, 6.4, 5.4, 9.8, (250, 224, 160), "FK_FluorescentTube", keep=True)], 2, 1, 4))

    def kiosk(p, n):
        if n[1] > .5 and .9 < p[0] < 7.1 and 4 < p[2] < 8.2: return None
        return panels((74, 90, 84), 4)(p, n)
    P.append(Prop("newsstand", [Box(.4, .4, 0, 7.6, 5, 9.4, kiosk, "FK_PublicTerminalBooth"), Box(.8, 3, 4, 7.2, 3.4, 8.3, lambda p, n: (240, 186, 104) if (p[2] % 1.4) > .3 else (58, 72, 75), "FK_LitGlassPane", keep=True),
             Box(.2, 5, 3.4, 7.8, 6.6, 3.9, (112, 98, 72), "FK_Counter"), [Box(.6 + i * 1.15, 5.2, 3.9, 1.5 + i * 1.15, 6.3, 4.2, (PAPER, (128, 86, 78), PAPER, (84, 108, 112), (160, 140, 92), PAPER)[i]) for i in range(6)],
             [Quad((.5 + i * 1.8, 5.1, .6), (2 + i * 1.8, 5.1, .6), (.5 + i * 1.8, 5.1, 2.9), lambda u, v, c=c: c if v % 1.2 > .3 else (40, 48, 50)) for i, c in enumerate((PAPER, (150, 124, 84), (110, 124, 122), PAPER))],
             Box(0, 0, 9.4, 8, 6.8, 10, (60, 76, 78), "FK_CorrugatedSteel"), Box(1, 4.9, 8.4, 7, 5.3, 9.3, (111, 208, 212), "FK_BacklitSignBox", keep=True)]))
    noren = lambda u, v: None if u % 2.4 < .3 else ((180, 156, 116) if .9 < u % 2.4 < 1.8 and .5 < v < 1.4 else (112, 58, 54))
    P.append(Prop("noodle bar", [Box(.4, .4, 0, 15.6, 1, 10, (58, 70, 70), "FK_CorrugatedSteel"), Box(.4, .4, 0, 1, 4.4, 10, (68, 82, 80), "FK_CorrugatedSteel"), Box(15, .4, 0, 15.6, 4.4, 10, (68, 82, 80), "FK_CorrugatedSteel"),
             Box(1, 1, 3.6, 15, 1.4, 9.4, lambda p, n: (246, 178, 92) if p[2] > 5 else (178, 112, 62), "FK_LitGlassPane", keep=True), [Cyl(2, (x, 2.4), .9, 4, 5.4, (120, 128, 118), "FK_NoodleStandHotplate") for x in (4, 7, 11)],
             Box(.4, 3.6, 0, 15.6, 5.2, 4, lambda p, n: (122, 98, 70) if n[2] > .5 else ((58, 48, 42) if p[0] % 2 < .25 else (88, 70, 54)), "FK_Counter"), [Cyl(2, (x, 4.4), (.35, .6), 4, 4.6, (196, 188, 160)) for x in (3.4, 8, 12)],
             Quad((1, 5, 7.4), (15, 5, 7.4), (1, 5, 9.8), noren, "FK_Poster"), Box(0, 0, 10, 16, 6.4, 10.8, (62, 76, 78), "FK_CorrugatedSteel"), Box(5.6, 3, 10.8, 10.4, 3.6, 12.8, (56, 40, 36), "FK_BacklitSignBox"),
             Quad((6, 3.7, 11.1), (10, 3.7, 11.1), (6, 3.7, 12.6), letters("bdf", (250, 170, 84), 4, 1.5, .3), keep=True), [stool(x, 6.8) for x in (3, 6, 9.6, 12.8)], Cyl(2, (13.6, 1.8), .6, 10.8, 13.4, STEEL, "FK_SteamPipe")], 2, 1, 4))
    P.append(Prop("taxi post", [Box(3.2, .8, 0, 4.8, 2.4, .5, DARK, "FK_Pole"), pole(4, 1.6, .5, 9, .3, STEEL), Box(2.4, 1.1, 9, 5.6, 2.1, 11.4, lambda p, n: (30, 32, 34) if 9.5 < p[2] < 10 and p[0] % .9 < .45 else (244, 190, 92), "FK_BacklitSignBox", keep=True), Box(3.3, 1.9, 4.4, 4.7, 2.7, 6.4, (150, 116, 60), "FK_Phone")]))
    P.append(Prop("lamps across", [[Wire((i, 4, 2.6 - .5 * (1 - ((i - 4) / 4) ** 2)), (i + 1, 4, 2.6 - .5 * (1 - ((i - 3) / 4) ** 2)), (14, 18, 22), "FK_OverheadCable") for i in range(8)], [Wire((i, 4.6, 3 - .4 * (1 - ((i - 4) / 4) ** 2)), (i + 1, 4.6, 3 - .4 * (1 - ((i - 3) / 4) ** 2)), (48, 62, 66), thin=True) for i in range(8)],
             Cyl(2, (4, 4), (1.3, .4), 1.2, 1.9, (70, 88, 88), "FK_StreetLamp"), Ball((4, 4, 1), .8, (255, 224, 150), "FK_StreetLamp", keep=True)], sides=2))

    def skip(p, n):
        if abs(n[2]) > .5: return (52, 68, 66)
        q = p[0] if abs(n[1]) > .5 else p[1]
        return (40, 54, 54) if q % 1.9 < .3 or p[2] < .8 else (70, 90, 84)
    P.append(Prop("skip", [Box(.4, 1, .5, 7.6, 6, 5.4, skip, "FK_Bin"), Quad((.4, 6, 5.5), (3.9, 6, 5.5), (.4, 1, 6.4), (44, 56, 58), "FK_Bin"), Quad((4.1, 6, 5.5), (7.6, 6, 5.5), (4.1, 1, 6.4), (50, 62, 64), "FK_Bin"), [Cyl(0, (y, .5), .5, x, x + .5, BLACK) for x in (.8, 6.7) for y in (1.6, 5.4)], bag(5.6, 7, 1), Box(.8, 6.3, 0, 2.6, 7.6, 1.3, WOOD, "FK_CardboardBox")]))
    crate = lambda x, y, z, s, c: Box(x, y, z, x + s, y + s, z + s, lambda p, n: mul(c, .7) if (p[2] - z) % 1.3 < .25 else c, "FK_CardboardBox")
    P.append(Prop("crate stack", [crate(.6, .8, 0, 3.4, WOOD), crate(4.2, .6, 0, 3, (96, 92, 74)), crate(1, 1, 3.4, 3, (75, 93, 97)), crate(4.4, 4, 0, 2.6, (84, 92, 88)), crate(1.2, 4.6, 0, 2.4, WOOD), crate(4.3, .8, 3, 2.6, (74, 81, 85))], sides=1))
    slats = lambda p, n: (44, 54, 58) if n[2] > .5 and p[0] % 1.5 < .3 else ((36, 44, 48) if abs(n[2]) < .5 and p[2] % 1 < .4 else (92, 106, 108))
    P.append(Prop("pallets", [Box(.8, 1, 0, 7.2, 6.8, 2.9, slats, "FK_WoodenFloor"), Quad((1, 7.6, 0), (6.4, 7.6, 0), (1.4, 7, 5.6), lambda u, v: None if v % 1.4 < .5 else (73, 90, 93), "FK_WoodenFloor")], sides=2))
    wheel = lambda x, y, r=1.45: [Wire((x + r * math.cos(a), y, r + r * math.sin(a)), (x + r * math.cos(a + .4), y, r + r * math.sin(a + .4)), (96, 108, 104), "FK_BikeRack", thin=True) for a in [i * .4 for i in range(16)]]
    bike = lambda y, c: [wheel(1.8, y), wheel(6, y), [Wire(a, b, c, "FK_BikeRack") for a, b in (((1.8, y, 1.45), (3.2, y, 1.4)), ((3.2, y, 1.4), (5.2, y, 3.4)), ((1.8, y, 1.45), (2.8, y, 3.4)), ((2.8, y, 3.4), (3.2, y, 1.4)), ((2.8, y, 3.4), (5.2, y, 3.4)), ((6, y, 1.45), (5.1, y, 4.2)))], Wire((2.3, y, 3.9), (3.2, y, 3.9), (30, 34, 38), wide=2), Wire((5, y - .7, 4.3), (5, y + .7, 4.3), (140, 150, 140))]
    P.append(Prop("bicycles", [bike(2.4, (92, 140, 142)), bike(4.6, (172, 122, 72)), Wire((.4, 3.4, 0), (.4, 3.4, 3.4), STEEL, "FK_BikeRack", wide=2), Wire((7.6, 3.4, 0), (7.6, 3.4, 3.4), STEEL, "FK_BikeRack", wide=2), Wire((.4, 3.4, 3.4), (7.6, 3.4, 3.4), STEEL, "FK_BikeRack", wide=2)], sides=2))
    tarp = lambda u, v: mul(TARP, .82) if u % 2.6 < .25 or v % 3.4 < .2 else TARP
    P.append(Prop("tarp shelter", [Quad((.2, 6.6, 3.4), (7.8, 6.6, 4), (.2, .6, 7), tarp, "FK_PatchedSheet"), Quad((.2, 6.6, 3.4), (.2, .6, 7), (.2, 6.6, 0), (50, 66, 70), "FK_PatchedSheet"), Box(.4, .6, 0, 7.6, 1, 6.6, (54, 62, 58), "FK_CardboardBox"), [pole(x, 6.4, 0, h, .2, WOOD) for x, h in ((.5, 3.5), (7.5, 4))],
             Box(1, 1.8, 0, 6, 4.6, .9, (110, 104, 88), "FK_Bunk"), Box(1, 1.8, .9, 2.4, 4.6, 1.4, (140, 136, 118)), Ball((6.6, 5.4, .8), .7, (250, 176, 90), "FK_StreetLamp", keep=True), crate(5.4, 6.6, 0, 1.4, WOOD)]))
    tyre = lambda x, y, z, c=(34, 40, 44): Cyl(2, (x, y), 1.8, z, z + .95, lambda p, n: ((10, 13, 15) if math.hypot(p[0] - x, p[1] - y) < .95 else mul(c, 1.25)) if n[2] > .5 else (mul(c, .7) if p[2] - z < .16 else c), "FK_Wheel")
    P.append(Prop("tyre stack", [[tyre(2.2 + .1 * (i % 2), 2.4, i) for i in range(5)], [tyre(5.8, 2.6 - .1 * (i % 2), i, (42, 48, 50)) for i in range(3)], [tyre(3.8, 5.8, i) for i in range(2)]], sides=1))
    P.append(Prop("engine hoist", [[Wire(a, b, (176, 128, 66), "FK_SteelGirder", wide=2) for a, b in (((1, 1.4, .3), (1, 6.6, .3)), ((6.4, 1.4, .3), (6.4, 6.6, .3)), ((1, 1.4, .3), (6.4, 1.4, .3)), ((3.7, 1.4, .3), (3.7, 1.4, 8)), ((3.7, 1.4, 8), (3.7, 6.2, 9)), ((3.7, 1.4, 4), (3.7, 4, 8.4)))], Wire((3.7, 6, 8.9), (3.7, 6, 5.2), PALE), Box(2.4, 5, 3.2, 5.1, 7, 5.2, lambda p, n: (52, 60, 60) if p[0] % .8 < .3 else (108, 116, 108), "FK_Machine" if False else "FK_Generator"),
             Cyl(1, (2.6, 3.4), .5, 4.6, 7.2, COPPER), Quad((2, 4.4, .06), (5.6, 4.4, .06), (2, 7.6, .06), (22, 26, 28))]))
    P.append(Prop("welding bench", [Box(.6, 1.4, 3.2, 7.4, 4.6, 3.8, (96, 100, 92), "FK_Desk"), [Box(x, y, 0, x + .5, y + .5, 3.2, DARK, "FK_Desk") for x in (.8, 6.7) for y in (1.6, 3.9)], Box(1, 1.8, .4, 7, 4.2, .8, MID, "FK_Desk"), Box(1.2, 2, 3.8, 3, 3.4, 5, (120, 72, 58), "FK_FuseBox"), Cyl(2, (6.2, 5.8), .75, 0, 5.4, (72, 104, 106), "FK_HalonCylinder"), Cyl(2, (4.6, 6), .75, 0, 5, (150, 100, 60), "FK_HalonCylinder"),
             Box(4.2, 2.4, 3.8, 5.6, 3.2, 4.4, STEEL, "FK_ValveWheel"), Ball((5.9, 3, 4.2), .45, (190, 236, 255), "FK_PilotLight", keep=True), Wire((3, 3, 4.4), (4.8, 3, 4.5), BLACK), Box(1, .9, .4, 7, 1.2, 6.6, (62, 74, 74), "FK_CorrugatedSteel")]))
    for name, cols, c in (("market table", [(150, 86, 60), (176, 142, 80), (104, 122, 78), (134, 74, 70)], (118, 92, 70)), ("market electronics", [(84, 108, 112), (146, 144, 124), (60, 72, 76), (110, 120, 108)], (62, 80, 88))):
        rr = random.Random(name)
        P.append(Prop(name, [Box(.4, 1.4, 2.6, 7.6, 5.6, 3.2, (104, 90, 68), "FK_Counter"), Box(.5, 1.5, .8, 7.5, 5.5, 2.6, lambda p, n, c=c: mul(c, .8) if (p[0] + p[1]) % 1.6 < .5 else c, "FK_Counter"), [Box(.8 + i * 1.12, 1.8 + j * 1.25, 3.2, 1.7 + i * 1.12, 2.8 + j * 1.25, 3.5 + rr.random() * .9, rr.choice(cols), "FK_CardboardBox") for i in range(6) for j in range(3)],
                 [pole(x, 1.2, 0, 9, .2, STEEL) for x in (.6, 7.4)], Wire((.6, 1.2, 9), (7.4, 1.2, 9), STEEL, "FK_Pole"), Wire((4, 1.2, 9), (4, 3, 8.2), BLACK), Ball((4, 3, 7.8), .75, (255, 222, 146), "FK_StreetLamp", keep=True)]))
    P.append(Prop("scrap climber", [[Wire(a, b, c, "FK_Railing", wide=2) for a, b, c in [((x, y, 0), (x, y, 9), STEEL) for x in (2, 8) for y in (3, 9)] + [((2, y, z), (8, y, z), (150, 108, 64)) for y in (3, 9) for z in (3, 6, 9)] + [((x, 3, z), (x, 9, z), (96, 142, 144)) for x in (2, 8) for z in (3, 6, 9)]],
             Box(2, 3, 5.6, 8, 9, 6, (92, 84, 68), "FK_CatwalkGrating"), Quad((8, 4, 6), (8, 7, 6), (14.6, 4, .4), lambda u, v: (150, 160, 148) if .3 < u < 2.7 else (92, 108, 104), "FK_CorrugatedSteel"), [Wire((3 + .001, 9 + i * .4, 6 - i), (6, 9 + i * .4, 6 - i), PALE, "FK_LadderRung") for i in range(6)],
             [Wire((x, 9, 6), (x, 11.4, 0), PALE, "FK_LadderRung") for x in (3, 6)], [Wire(a, b, (176, 128, 66), "FK_Railing", wide=2) for a, b in (((11, 10, 0), (11, 12, 8)), ((11, 14, 0), (11, 12, 8)), ((11, 12, 8), (15.4, 12, 8)), ((15.4, 10, 0), (15.4, 12, 8)), ((15.4, 14, 0), (15.4, 12, 8)))],
             Wire((13.2, 12, 8), (13.2, 12, 3), BLACK), Cyl(2, (13.2, 12), 1.5, 1.9, 2.8, lambda p, n: (12, 14, 16) if n[2] > .5 and math.hypot(p[0] - 13.2, p[1] - 12) < .8 else (44, 50, 54), "FK_Wheel")], 2, 2, 1))
    board = lambda p, n: ((196, 104, 66) if (2.2 < p[0] < 5.8 and 10.6 < p[2] < 13.2 and not (2.6 < p[0] < 5.4 and 11 < p[2] < 12.8)) else (138, 142, 126)) if n[1] > .5 else (84, 92, 86)
    P.append(Prop("basketball hoop", [pole(4, 1, 0, 12, .35, STEEL), Box(3, .4, 0, 5, 1.8, .6, DARK, "FK_Concrete"), Wire((4, 1, 11), (4, 2.6, 12), STEEL, wide=2), Box(.6, 2.6, 9.8, 7.4, 3, 14.4, board, "FK_Poster"), ring((4, 4.7, 10.6), 1.4, (222, 116, 66), "FK_Railing"), [Wire((4 + 1.4 * math.cos(a), 4.7 + 1.4 * math.sin(a), 10.6), (4 + .8 * math.cos(a + .5), 4.7 + .8 * math.sin(a + .5), 8.6), (170, 172, 156), thin=True) for a in [i * .8 for i in range(8)]]]))
    P.append(Prop("washing line", [Wire((.5, 4.5, 0), (.5, 4.5, 9), STEEL, "FK_Pole", wide=2), Wire((7.5, 4.5, 0), (7.5, 4.5, 9), STEEL, "FK_Pole", wide=2), Wire((.4, 4, 8.8), (7.6, 4, 8.8), (150, 156, 144), "FK_Pole"), cloth(1, 1.8, 4, 8.7, 3.6, (128, 126, 112)), cloth(3, 1.2, 4, 8.7, 2.6, CLOTH), cloth(4.4, 2, 4, 8.7, 4.4, (78, 100, 108)), cloth(6.6, .8, 4, 8.7, 2.2, (150, 120, 78))], sides=2))
    P.append(Prop("shrine", [Box(1, 1, 0, 7, 5.6, 1.2, (84, 92, 86), "FK_Concrete"), Box(1.8, 1.4, 1.2, 6.2, 4, 6, lambda p, n: None if n[1] > .5 and 2.4 < p[0] < 5.6 and 1.8 < p[2] < 5.4 else (96, 62, 56), "FK_Concrete"), Box(2.4, 1.6, 1.8, 5.6, 2, 5.4, (236, 160, 84), "FK_LitGlassPane", keep=True), Ball((4, 2.6, 3.2), .8, (120, 116, 96), "FK_Concrete"), Cyl(2, (4, 2.6), (1, .5), 1.4, 2.8, (110, 106, 90)),
             Quad((.6, 5, 5.8), (7.4, 5, 5.8), (.6, 2.6, 8), (74, 90, 92), "FK_CorrugatedSteel"), Quad((.6, .6, 5.8), (7.4, .6, 5.8), (.6, 2.6, 8), (74, 90, 92), "FK_CorrugatedSteel"), [q for x in (1.6, 2.6, 5.4, 6.4) for q in (Box(x - .25, 4.7, 1.2, x + .25, 5.1, 2, (196, 188, 160)), Ball((x, 4.9, 2.4), .35, (255, 214, 120), "FK_PilotLight", keep=True))]]))

    def guard(p, n):
        if abs(n[2]) > .5: return (74, 90, 90)
        q = p[0] if abs(n[1]) > .5 else p[1]
        if 5 < p[2] < 8.4 and 1.2 < q < 6.8 and abs(q - 4) > .2: return (232, 172, 96)
        if n[1] > .5 and p[2] < 1.6: return stripes((190, 140, 70), (32, 36, 40))(p, n)
        return (94, 108, 102)
    P.append(Prop("guard booth", [Box(.6, .6, 0, 7.4, 7.4, 9.4, guard, "FK_GuardBooth"), Box(0, 0, 9.4, 8, 8, 10.2, (56, 70, 72), "FK_GuardBooth"), Ball((4, 4, 10.8), .7, (250, 170, 80), "FK_WarningBeacon", keep=True), Box(6.4, 6.8, 7, 7.8, 7.8, 7.8, (128, 142, 132), "FK_CCTVCamera")]))
    P.append(Prop("bollards", [[q for x in (1.4, 4, 6.6) for q in (Cyl(2, (x, 1.6), .65, 0, 3.8, lambda p, n: (206, 150, 76) if 2.6 < p[2] < 3.2 else (84, 98, 96), "FK_Bollard"), Ball((x, 1.6, 3.8), .65, (96, 112, 108)))], [Wire((a, 1.6, 2.4), (a + 2.6, 1.6, 2.4), (40, 50, 54)) for a in (1.4, 4)]], sides=2))
    P.append(Prop("camera pole", [Box(3, .8, 0, 5, 2.4, .6, DARK, "FK_Pole"), pole(4, 1.6, .6, 15, .3, STEEL), Wire((4, 1.6, 14.6), (4, 4.2, 15), STEEL, "FK_Pole"), Box(3.4, 3.6, 13.6, 4.6, 6.4, 14.6, lambda p, n: (24, 30, 34) if n[1] > .5 else (140, 152, 142), "FK_CCTVCamera"), Box(6, 1.1, 12.4, 7.8, 2.1, 13.3, (140, 152, 142), "FK_CCTVCamera"), Wire((4, 1.6, 13), (6, 1.6, 13), STEEL), lamp(4, 5.2, 14.8, .28), Box(3.2, 1.8, 4, 4.8, 2.6, 6.6, (90, 104, 98), "FK_JunctionBox")]))
    horn = lambda c, a, r: Cyl(a, c[0], r, c[1], c[2], lambda p, n: (30, 36, 40) if abs(n[a]) > .9 else (134, 142, 128), "FK_LoudspeakerHorn")
    P.append(Prop("loudspeakers", [Box(3, .8, 0, 5, 2.4, .6, DARK, "FK_Pole"), pole(4, 1.6, .6, 15, .3, STEEL), horn(((4, 13.6), 1.8, 4.8), 1, (.4, 1.5)), horn(((1.6, 11.8), 4.4, 7.4), 0, (.4, 1.4)), horn(((1.6, 13.4), 3.6, .8), 0, (.4, 1.3)) if False else Box(3.4, 1.2, 9.6, 4.6, 2.2, 10.6, MID, "FK_JunctionBox")]))

    def cash(p, n):
        if n[1] > .5:
            x, z = p[0], p[2]
            if 2.2 < x < 5 and 5 < z < 7.2: return (232, 160, 72) if (z * 2.2) % 1 > .35 or x < 2.6 else (120, 78, 40)
            if 2.2 < x < 5 and 3.4 < z < 4.6: return (28, 34, 38) if (x * 2) % 1 < .5 or (z * 2.4) % 1 < .5 else (150, 152, 134)
            if 5.4 < x < 6.2 and 3.4 < z < 6.8: return (30, 36, 40)
        return (88, 100, 94)
    P.append(Prop("cash machine", [Box(1.2, .6, 0, 6.8, 4.4, 8.4, cash, "FK_CashMachine"), Box(1, .4, 8.4, 7, 5.2, 9.6, lambda p, n: (240, 182, 92) if n[1] > .5 and 8.7 < p[2] < 9.3 else (56, 70, 72), "FK_CashMachine"), Box(5.5, 4.4, 6, 6.1, 4.6, 6.4, GREEN, keep=True)]))

    def exch(p, n):
        if n[1] > .5 and 4 < p[0] < 7 and 1 < p[2] < 8: return (170, 110, 62) if (p[0] * 2.3 + p[2] * .5) % 1 < .3 else ((92, 150, 150) if (p[0] * 1.7 - p[2] * .8) % 1 < .25 else ((160, 160, 140) if p[2] % 1.2 < .25 else (26, 32, 36)))
        return panels((104, 114, 102), 4)(p, n)
    P.append(Prop("exchange cabinet", [Box(.8, .6, 0, 7.2, 4.2, 9, exch, "FK_PatchPanel"), Box(.6, .4, 9, 7.4, 4.4, 9.5, MID, "FK_JunctionBox"), Quad((7, 4.2, .6), (7.8, 7, .6), (7, 4.2, 8.4), (92, 104, 94), "FK_JunctionBox"), [Wire((x, 4.3, 2 + x * .3), (x + 1, 6.6, .1), c) for x, c in ((4.4, (170, 110, 62)), (5.2, (92, 150, 150)), (5.8, BLACK))]]))
    link = lambda u, v: (112, 130, 124) if v > 7.6 or v < .25 or u % 5.2 < .3 else ((70, 88, 88) if (u + v) % 1 < .2 or (u - v) % 1 < .2 else None)
    fins = lambda p, n: (50, 64, 66) if abs(n[2]) < .5 and (p[0] + p[1]) % .9 < .4 else (98, 112, 104)
    P.append(Prop("substation", [Box(.4, .4, 0, 15.6, 15.6, .6, (72, 80, 76), "FK_Concrete"), Box(3, 4, .6, 8, 11, 7, fins, "FK_Transformer"), Box(10, 4, .6, 13, 8, 5.6, cab, "FK_FuseBox"), [q for x in (4, 5.5, 7) for q in (Cyl(2, (x, 6), .4, 7, 9.6, lambda p, n: (106, 117, 122) if p[2] % .8 < .5 else (64, 70, 74), "FK_Insulator"), Wire((x, 6, 9.6), (11.4, 6, 5.8 + (x - 4) * .2), BLACK))],
             Quad((.4, 15.4, .6), (15.6, 15.4, .6), (.4, 15.4, 8.6), link, "FK_SubstationFence"), Quad((15.4, .6, .6), (15.4, 15.4, .6), (15.4, .6, 8.6), link, "FK_SubstationFence"), Quad((.6, .6, .6), (15.4, .6, .6), (.6, .6, 8.6), link, "FK_SubstationFence"), Quad((.6, .6, .6), (.6, 15.4, .6), (.6, .6, 8.6), link, "FK_SubstationFence"),
             Box(6.8, 15.45, 4, 9.2, 15.6, 6, lambda p, n: (32, 34, 36) if abs(p[0] - 8) + abs(p[2] - 5) < .6 else (226, 172, 72)), Wire((10, 9, .8), (8, 9, 3), BLACK, wide=2)], 2, 2, 1))
    return P


def hung():
    """On a wall, that's behind them at y = 0."""
    P = []
    face = lambda u, v: None

    def poster(cols, seed):
        r = random.Random(seed)
        out = []
        for x, z, w, h in ((.5, 4.2, 2.6, 3.6), (3.4, 4.6, 2.2, 3), (.8, .8, 2.2, 3), (3.4, .6, 2.8, 3.6), (5.9, 3.6, 1.8, 2.8)):
            c = r.choice(cols); d = r.choice(cols)
            k = r.randrange(3)
            out.append(Quad((x, .15, z), (x + w, .15, z), (x, .15, z + h), lambda u, v, c=c, d=d, w=w, h=h, k=k: (24, 30, 34) if (v < h * .3 and v % .5 < .22 and u % 1.3 < 1) else (d if (math.hypot(u - w / 2, v - h * .62) < w * .3 if k == 0 else (u + v) % 1.6 < .7 if k == 1 else h * .45 < v < h * .8) else c), "FK_Poster"))
        return out
    P.append(Prop("posters", [poster([(132, 124, 100), (88, 108, 108), (124, 78, 66), (150, 118, 72)], 4), Box(.4, 0, .6, 7.8, .1, 7.8, (40, 52, 54), "FK_Poster")], sides=2))
    P.append(Prop("posters torn", [poster([(112, 112, 96), (74, 90, 96), (120, 92, 110)], 9)[1:4], Box(.6, 0, .6, 7.2, .1, 7.4, lambda p, n: (120, 118, 100) if math.sin(p[0] * 3.1) + math.sin(p[2] * 2.3) > 1 else (46, 58, 60), "FK_Poster")], sides=2))
    for name, text, c, e in (("graffiti one", "bd", (118, 176, 178), (36, 60, 66)), ("graffiti two", "ace", (178, 128, 172), (58, 40, 62))):
        g = letters(text, 1, 6.6, 4)
        P.append(Prop(name, [Quad((.6, .12, 1.4), (7.2, .12, 1.4), (.6, .12, 5.4), lambda u, v, g=g, c=c, e=e: c if g(u, v) else (e if any(g(u + a, v + b) for a in (-.35, .35) for b in (-.35, .35)) else None), "FK_Graffiti")], sides=2))
    return P


def blades(seed, n, x0, y0, x1, y1, low, high, cols, lean=1.2, thick=1):
    """Grass and stalks, each a line from the ground."""
    r = random.Random(seed); o = []
    for _ in range(n):
        x, y, h = r.uniform(x0, x1), r.uniform(y0, y1), r.uniform(low, high)
        a, b = r.uniform(-lean, lean), r.uniform(-lean, lean)
        c = mul(r.choice(cols), r.uniform(.8, 1.15))
        p, q = (x + a * .35, y + b * .35, h * .6), (x + a, y + b, h * r.uniform(.82, 1))
        o += [Wire((x, y, 0), p, mul(c, .72), wide=thick), Wire(p, q, c)]
    return o


def room(x0, y0, z0, x1, y1, z1, fk): return Box(x0, y0, z0, x1, y1, z1, lambda p, n: None, fk)      #Fine cells with nothing to see but what's drawn there.


GRASS = [(74, 96, 66), (92, 108, 70), (60, 84, 66), (112, 114, 74)]; STRAW = [(118, 108, 76), (104, 94, 68), (92, 88, 66)]


def wild():
    leaf = lambda x, y, z, r, c: Ball((x, y, z), r, lambda p, n: mul(c, .7) if (p[0] * 3.1 + p[1] * 2.3 + p[2] * 4.1) % 1.7 < .6 else c)
    return [Prop("weeds", [room(1, 1, 0, 5, 4, 2, "FK_Weed"), room(4, 4, 0, 7, 7, 2, "FK_Weed"), blades(5, 34, .8, .8, 5, 4.2, 1.2, 3, GRASS), blades(6, 26, 3.6, 3.8, 7.2, 7.2, 1, 2.6, GRASS), blades(7, 6, 2, 2, 6, 6, 2.6, 4, STRAW, .8),
                           leaf(2.4, 5.6, .3, .9, (72, 96, 70)), leaf(5.8, 2.4, .3, .8, (84, 100, 66)), [Ball(q, .22, (138, 126, 84)) for q in ((2.2, 2, 3), (4.8, 5.4, 2.7), (6.2, 4.6, 2.2))]]),
            Prop("tall weeds", [room(1, 1, 0, 6, 5, 4, "FK_Weed"), room(2, 1, 4, 5, 4, 7, "FK_Weed"), room(4, 5, 0, 7, 7, 3, "FK_Weed"), blades(15, 44, .8, .8, 6.4, 5, 2, 5.4, GRASS, 1.6), blades(16, 14, 1.4, 1, 5.6, 4.4, 5, 8.4, STRAW, 1.8), blades(17, 22, 3.4, 4.6, 7.2, 7.2, 1.4, 3.6, GRASS),
                                leaf(3, 2.4, 1, 1.5, (62, 86, 66)), leaf(4.9, 3.4, .8, 1.3, (74, 92, 64)), Box(5.4, 5.4, 0, 7, 6.4, .7, (104, 96, 78)), [Ball(q, .3, (128, 112, 78)) for q in ((2.6, 1.8, 7.2), (4.2, 2.6, 7.8), (3.4, 3.6, 6.6))]])]


def sag(x, n, deep): return -deep * 4 * (x / n) * (1 - x / n)


def overhead():
    """A pole by the kerb, that's to its north, and the wires from one to the next: six game cells."""
    P = []
    W1, W2, W3 = 18.6, 17.0, 15.2
    WIRES = ((.5, W1 + .5, 1.5, (18, 24, 28), 1), (.6, W2 + .5, 1.9, (98, 116, 116), 1), (.5, W3, 1.7, (18, 24, 28), 2))
    line = lambda a, b: [Wire((x, y, z + sag((x + 4) % 56, 56, d)), (x + 2, y, z + sag((x + 4) % 56 + 2, 56, d)), c, "FK_OverheadCable", wide=k) for y, z, d, c, k in WIRES for x in range(a, b, 2)]
    at = lambda o, x: [setattr(w, "p", (w.p[0] + x,) + w.p[1:]) or setattr(w, "q", (w.q[0] + x,) + w.q[1:]) or w for w in o]
    coil = lambda z: [Wire((4 + 1.3 * math.cos(a), 1.7, z + 1.3 * math.sin(a)), (4 + 1.3 * math.cos(a + .5), 1.7, z + 1.3 * math.sin(a + .5)), (20, 26, 30), wide=2, thin=True) for a in [i * .5 for i in range(13)]]
    body = lambda: [Box(3.2, .2, 0, 4.8, 1.8, .7, DARK, "FK_Pole"), pole(4, 1, .7, 21, .42, (76, 94, 94)), [Cyl(2, (4, 1), .55, z, z + .35, (52, 68, 70)) for z in (4, 8, 12)],
             [Box(3.7, .1, z - .5, 4.3, 3.2, z - .1, STEEL, "FK_Pole") for z in (W1, W2)], [Cyl(2, (4, y), .3, z - .1, z + .7, (158, 134, 108)) for z in (W1, W2) for y in (.5, 2.8)],
             Cyl(2, (4, 2.6), 1.15, 9.8, 13.4, lambda p, n: (62, 78, 78) if n[2] < .5 and p[2] % 1.2 < .3 else (108, 122, 114), "FK_Transformer"), Cyl(2, (4, 2.6), .3, 13.4, 14.3, (158, 104, 74)), Wire((4, 2.6, 14.3), (4, 2.8, W2), BLACK),
             Box(3.1, 1.3, 4.6, 4.9, 2.3, 7, lambda p, n: (46, 58, 60) if n[1] > .5 and p[2] % .6 < .2 and p[2] > 5.6 else (92, 106, 98), "FK_JunctionBox"), Ball((3.5, 2.35, 5), .22, CYAN, keep=True), coil(15.4)]
    east, west = lambda: at(line(-4, 0), 8), lambda: at(line(48, 52), -48)      #To the next, and from the last.
    P += [Prop("wire pole", [body(), east(), west()]), Prop("wire pole first", [body(), east()]), Prop("wire pole last", [body(), west()])]
    low = lambda x: W3 + sag(x + 4, 56, 1.7)
    ties = [Box(x, .3, low(x) - .3, x + .5, .8, low(x) + .4, (128, 116, 92)) for x in range(5, 48, 9)]
    ends = [room(x, 1, int(low(x)), x + 1, 2, int(low(x)) + 1, "FK_OverheadCable") for x in range(0, 48, 8)]      #A piece turned right round is another shape, or it'd be given the same picture.
    P.append(Prop("street wires", [line(0, 48), ends, ties, Box(30, .2, low(31) - .7, 32.2, .95, low(31) + .5, (92, 108, 102), "FK_OverheadCable")], 6, 1))
    return P


def fences():
    """Of wire, along the north side of its game cell; the corner has its west side too."""
    link = lambda u, v: (118, 136, 128) if v > 7.7 or v < .25 or u % 3.96 < .28 else ((82, 100, 98) if (u + v) % 1 < .2 or (u - v) % 1 < .2 else None)
    barb = lambda a, b: [Wire((a[0], a[1], z), (b[0], b[1], z), (112, 128, 122), thin=True) for z in (8.6, 9.3)]
    side = lambda a, b: [Quad((a[0], a[1], 0), (b[0], b[1], 0), (a[0], a[1], 8), link, "FK_SubstationFence"), barb(a, b)]
    post = lambda x, y: pole(x, y, 0, 9.6, .25, (104, 120, 114), "FK_SubstationFence")
    N = [side((0, .5), (8, .5)), post(4, .5)]
    warn = Box(2.4, .55, 3.6, 5.6, .75, 6.2, lambda p, n: (30, 34, 38) if abs(p[0] - 4) < .35 and 4.2 < p[2] < 5.8 or p[2] < 3.8 or p[2] > 6 else (206, 150, 76), "FK_SubstationFence")
    gate = [Quad((.2, .5, .2), (7.8, .5, .2), (.2, .5, 7.4), lambda u, v: (132, 146, 136) if u < .35 or u > 7.25 or v < .35 or v > 6.9 or abs(u - 3.8) < .3 or abs(v - 3.6) < .15 else ((82, 100, 98) if (u + v) % 1 < .2 or (u - v) % 1 < .2 else None), "FK_SubstationFence"),
            pole(.3, .5, 0, 9.6, .35, STEEL, "FK_SubstationFence"), pole(7.7, .5, 0, 9.6, .35, STEEL, "FK_SubstationFence"), Box(3.4, .5, 3, 4.6, 1, 4.2, (60, 74, 74)), warn, Ball((7.7, .5, 9.9), .4, AMBER, keep=True)]
    return [Prop("wire fence", N), Prop("wire fence corner", [side((0, .5), (8, .5)), side((.5, 0), (.5, 8)), post(.5, .5), post(4, .5), post(.5, 4)]), Prop("wire fence gate", gate)]


def stalls():
    P = []
    r = random.Random(12)
    #Fish on ice, under plain canvas, by a cold light.
    fish = [Box(1.3 + i * 1.7, 3.9 + j * 1.0, 4.2, 2.7 + i * 1.7, 4.35 + j * 1.0, 4.65, r.choice([(128, 146, 150), (104, 126, 134), (150, 112, 98), (92, 110, 116)])) for i in range(8) for j in range(2)]
    drape = lambda u, v: None if v < .5 and abs(u % 2.6 - 1.3) > 1.0 - v else ((44, 70, 72) if u % 2.6 < .2 else (58, 90, 90))
    P.append(Prop("fish stall", [Box(.6, 3.4, 0, 15.4, 5.9, 3.6, lambda p, n: (54, 68, 70) if p[0] % 5 < .3 else (90, 106, 104), "FK_Counter"), Box(.8, 3.6, 3.6, 15.2, 5.8, 4.2, lambda p, n: (176, 194, 192) if (p[0] * 3 + p[1] * 5) % 1.3 < .9 else (140, 162, 164), "FK_Counter"), fish,
             [pole(x, y, 0, 10 if y < 3 else 9, .22, MID, "FK_Pole") for x in (1, 15) for y in (1, 6.2)], Box(1, .8, 0, 15, 1.1, 9, (40, 54, 56), "FK_CorrugatedSteel"),
             Quad((.2, 7.2, 9), (15.8, 7.2, 9), (.2, .6, 11), lambda u, v: (50, 78, 78) if u % 2.6 < .25 else (62, 96, 94), "FK_PatchedSheet"), Quad((.2, 7.25, 7.6), (15.8, 7.25, 7.6), (.2, 7.25, 9), drape),
             Box(2, 2.6, 7.2, 14, 3, 7.7, (176, 236, 238), "FK_FluorescentTube", keep=True), Box(12.6, 6.4, 0, 15.2, 7.8, 1.6, (120, 132, 128), "FK_CardboardBox"), Box(12.8, 6.6, 1.6, 15, 7.6, 1.7, (186, 202, 200)),
             Quad((4.4, 1.2, 4.8), (9.8, 1.2, 4.8), (4.4, 1.2, 7), letters("ce", (111, 208, 212), 5.4, 2.2, .5), keep=True)], 2, 1))
    #Parts of machines: a tin roof on angle iron, shelves behind, cables hung up in loops.
    ribs = lambda c, u: mul(c, .74 if u % .9 < .35 else 1)
    tin = lambda u, v: ribs((112, 88, 68) if 9 < u < 12 and v > 3 else (96, 104, 98), u)
    shelf = [Box(1 + i * 1.45, 1.5, z, 2.1 + i * 1.45, 2.5, z + r.uniform(.8, 1.7), r.choice([(104, 114, 104), (72, 84, 86), (128, 120, 96), (86, 74, 62), (54, 66, 70)]), "FK_Shelf") for i in range(9) for z in (4.6, 6.9)]
    lamps = [Box(1.3 + i * 2.9, 2.5, 5, 1.6 + i * 2.9, 2.56, 5.3, c, keep=True) for i, c in enumerate((RED, GREEN, AMBER, CYAN, RED))]
    loops = [[Wire((x + .8 * math.cos(a), 6.6, 7.4 + .9 * math.sin(a)), (x + .8 * math.cos(a + .6), 6.6, 7.4 + .9 * math.sin(a + .6)), c, wide=2, thin=True) for a in [k * .6 for k in range(11)]] for x, c in ((2.4, (24, 30, 34)), (4.4, (124, 84, 58)), (11.6, (24, 30, 34)), (13.6, (70, 112, 114)))]
    P.append(Prop("parts stall", [Box(.6, 1, 0, 15.4, 1.5, 9.4, (56, 68, 68), "FK_CorrugatedSteel"), [Box(.8, 1.5, z - .25, 14.6, 2.7, z, (84, 78, 64)) for z in (4.6, 6.9)], shelf, lamps,
             Box(.6, 4, 0, 11, 6, 3.8, lambda p, n: (64, 60, 52) if p[2] % 1.2 < .25 and n[2] < .5 else (106, 96, 76), "FK_Counter"), [Box(1 + i * 1.6, 4.3 + (i % 2) * .5, 3.8, 2.2 + i * 1.6, 5.3 + (i % 2) * .4, 4.3 + r.random() * .9, r.choice([(120, 128, 114), (70, 84, 88), (140, 106, 72), (92, 104, 98)])) for i in range(6)],
             Box(11.6, 4.4, 0, 14.8, 6.8, 4.6, (124, 120, 100), "FK_Generator"), Quad((12.3, 6.83, 2.2), (14.1, 6.83, 2.2), (12.3, 6.83, 3.8), lambda u, v: (110, 206, 150) if v % .5 < .25 and u < 1.5 else (34, 66, 58), keep=True),
             [pole(x, 6.8, 0, 9, .25, (92, 104, 98), "FK_Pole") for x in (.7, 15.3)], Quad((0, 7.6, 8.8), (16, 7.6, 8.8), (0, .6, 10.8), tin, "FK_CorrugatedSteel"), Box(0, 7.4, 8.5, 16, 7.7, 8.9, (66, 78, 76)), loops,
             Ball((8, 6.2, 7.4), .6, (255, 214, 130), "FK_StreetLamp", keep=True), Wire((8, 6.2, 8), (8, 6.2, 9.2), BLACK)], 2, 1))
    #Tea from an urn on a cart, under an umbrella.
    P.append(Prop("tea cart", [Box(1.2, 2.6, 1.6, 6.8, 5.6, 4, lambda p, n: (106, 121, 118) if n[1] > .5 and 2.2 < p[2] < 3.2 and 1.8 < p[0] < 6.2 else ((118, 124, 110) if n[2] > .5 else (70, 86, 84)), "FK_Counter"), [Cyl(1, (x, 1), 1, 5.6, 5.9, lambda p, n, x=x: (90, 100, 96) if math.hypot(p[0] - x, p[2] - 1) < .45 else (26, 30, 34), "FK_Wheel") for x in (2.2, 5.8)],
             Cyl(2, (2.6, 4), 1, 4, 6.2, lambda p, n: (88, 104, 100) if p[2] % .9 < .2 else (150, 158, 146), "FK_NoodleStandHotplate"), Cyl(2, (2.6, 4), (.8, .3), 6.2, 6.7, (120, 132, 122)), [Cyl(2, (4.4 + i * .8, 4.9), .3, 4, 4.6, c) for i, c in enumerate(((176, 160, 122), (92, 132, 134), (176, 160, 122)))],
             pole(4.6, 3.6, 4, 10.4, .2, (112, 104, 82), "FK_Pole"), Cyl(2, (4, 4), (3.9, .5), 9, 10.6, lambda p, n: (92, 64, 78) if (math.atan2(p[1] - 4, p[0] - 4) / (math.pi / 4)) % 2 < 1 else (128, 116, 96), "FK_PatchedSheet"),
             Ball((6.2, 5.4, 7.6), .6, (250, 190, 104), "FK_StreetLamp", keep=True), Wire((6.2, 5.4, 8.2), (6.2, 5.4, 9.2), BLACK), stool(1.4, 6.9), stool(6.4, 6.9), Wire((6.8, 3, 3.6), (7.8, 3, 4.2), STEEL, wide=2)]))
    #Dumplings: under half a drum of sheet steel, with stacks of steamers.
    noren = lambda u, v: None if u % 2.7 < .3 else ((150, 172, 160) if .9 < u % 2.7 < 2 and .7 < v < 1.5 else (46, 78, 82))
    at = lambda a: (3.6 + 3.4 * math.cos(a), 9 + 3 * math.sin(a))
    hood = []
    for k in range(8):
        a, b = at(k * math.pi / 8), at((k + 1) * math.pi / 8)
        hood.append(Quad((.3,) + a, (15.7,) + a, (.3,) + b, lambda u, v: mul((80, 96, 96), .74 if u % 1.6 < .3 else 1), "FK_CorrugatedSteel"))
    ends = [Cyl(0, (3.6, 9), 3.1, x, x + .3, lambda p, n: (52, 66, 68) if p[2] > 9 else None, "FK_CorrugatedSteel") for x in (.4, 15.3)]
    steam = [[Cyl(2, (x, 4.6), .8, 4 + k * .75, 4.65 + k * .75, lambda p, n: (120, 98, 66) if n[2] > .5 else (158, 134, 94), "FK_NoodleStandHotplate") for k in range(h)] for x, h in ((3, 3), (5, 2), (11.4, 4), (13.2, 2))]
    P.append(Prop("dumpling bar", [Box(.4, .4, 0, 15.6, .9, 9, (52, 64, 66), "FK_CorrugatedSteel"), Box(1, .9, 3.8, 15, 1.2, 8.8, lambda p, n: (240, 172, 92) if p[2] > 5.2 or p[0] % 3 < 2.6 else (120, 78, 50), "FK_LitGlassPane", keep=True), hood, ends, [pole(x, 6.6, 0, 9, .25, MID, "FK_Pole") for x in (.7, 15.3)],
             Box(.5, 3.6, 0, 15.5, 5.6, 4, lambda p, n: (116, 120, 104) if n[2] > .5 else ((44, 60, 62) if p[0] % 2.4 < .3 else (66, 86, 86)), "FK_Counter"), steam, Quad((1, 6.6, 7.2), (15, 6.6, 7.2), (1, 6.6, 9), noren, "FK_Poster"),
             Box(6, 6.6, 9.4, 10, 7.2, 11.6, (30, 44, 48), "FK_BacklitSignBox"), Quad((6.3, 7.25, 9.7), (9.7, 7.25, 9.7), (6.3, 7.25, 11.3), letters("fa", (111, 208, 212), 3.4, 1.6, .3), keep=True), [stool(x, 7) for x in (2.6, 5.4, 8.6, 12)], [Ball((x, 6, 7.4), .5, (250, 180, 96), "FK_StreetLamp", keep=True) for x in (1.6, 14.4)]], 2, 1))
    return P


def more_hung():
    """Awnings as deep as the hand made ones, and what's on the walls of what isn't homes."""
    P = []
    curve = [(.05 + 3.85 * math.cos(a), 1.9 * math.sin(a)) for a in [k * math.pi / 10 for k in range(6)]]
    P.append(Prop("awning round", [Quad((0,) + p, (8,) + p, (0,) + q, lambda u, v: (62, 48, 62) if u % 4 < .3 else (92, 70, 88), "FK_Leaves") for p, q in zip(curve, curve[1:])] + [Quad((0, 3.92, 0), (8, 3.92, 0), (0, 3.92, .6), lambda u, v: (116, 92, 108))], sides=2))
    P.append(Prop("awning lit", [Box(0, 0, 1.1, 8, 4.4, 1.9, lambda p, n: (52, 66, 68) if n[2] > .5 and p[0] % 4 < .25 else ((106, 122, 116) if n[1] > .5 else (74, 92, 90)), "FK_CorrugatedSteel"), Box(.5, 3.9, .7, 7.5, 4.45, 1.1, (180, 238, 236), "FK_FluorescentTube", keep=True)], sides=2))
    P.append(Prop("awning slats", [[Quad((0, y + .75, 1.75 - y * .4), (8, y + .75, 1.75 - y * .4), (0, y, 2.0 - y * .4), lambda u, v: (89, 101, 99) if u % 2 > .15 else (57, 65, 63), "FK_CorrugatedSteel") for y in (0, .95, 1.9, 2.85)], [Wire((x, .05, 1.9), (x, 3.8, .3), (50, 48, 42), wide=2) for x in (.3, 4, 7.6)]], sides=2))

    def box(p, n): return ((46, 60, 62) if n[1] > .5 and (p[2] < 11.3 or p[2] > 13.7 or abs(p[0] - 3.7) < .15) else (94, 108, 102))
    P.append(Prop("wall riser", [[Cyl(2, (x, .7), r, 0, 16, c, "FK_Conduit") for x, r, c in ((2.4, .5, (110, 122, 114)), (3.8, .65, (72, 90, 90)), (5.2, .4, (78, 87, 82)))], [Box(1.6, 0, z, 6, .9, z + .5, (44, 58, 60)) for z in (2, 9)], Box(1.5, .1, 11, 5.9, 1.6, 14, box, "FK_JunctionBox"), Ball((5.2, 1.65, 13.2), .22, AMBER, keep=True)], sides=2))
    P.append(Prop("wall louvres", [Box(.8, 0, 0, 7.2, 1, 7, lambda p, n: (26, 34, 38) if n[1] > .5 and 1.4 < p[0] < 6.6 and .6 < p[2] < 6.4 and p[2] % 1 < .5 else (98, 112, 106), "FK_VentGrille"), Box(.5, 0, 7, 7.5, 1.6, 7.4, (72, 88, 88), "FK_VentGrille")], sides=2))

    def units(p, n):
        if n[1] > .5:
            x, z = p[0], p[2]
            if .9 < x < 3.4 and 5.4 < z < 7.6: return (24, 32, 36) if math.hypot(x - 2.15, z - 6.5) < 1 else (120, 124, 108)
            if 4.2 < x < 7 and 5.4 < z < 7.6: return (28, 38, 42) if z % .7 < .35 else (84, 98, 94)
            if .9 < x < 7 and 1 < z < 4.4: return (40, 52, 54) if x % 2 < .25 or z < 1.2 or z > 4.2 else (122, 120, 100)
        return (104, 108, 94)
    P.append(Prop("wall machine", [Box(.4, 0, .4, 7.6, 2.4, 8.4, units, "FK_JunctionBox"), Box(.2, 0, 8.4, 7.8, 2.8, 8.8, (64, 78, 78), "FK_JunctionBox"), [Box(4.4 + i * .7, 2.4, 3, 4.7 + i * .7, 2.45, 3.4, c, keep=True) for i, c in enumerate((RED, AMBER, GREEN, CYAN))], Box(.9, 2.4, 2.6, 3, 2.45, 3.8, (232, 170, 92), keep=True),
             Cyl(2, (6.6, 1.2), .5, 8.8, 12, (74, 90, 88), "FK_Conduit"), Cyl(2, (1.6, 1.2), .35, 8.8, 12, COPPER, "FK_Conduit"), [Box(x, 0, 0, x + .5, 2, .4, MID) for x in (1, 6.4)]], sides=2))
    P.append(Prop("wall lamp", [Box(3.2, 0, .6, 4.8, .6, 2.6, (70, 86, 86), "FK_LampPost"), Wire((4, .5, 2.2), (4, 2.2, 2.6), STEEL, wide=2), Cyl(2, (4, 2.4), (1.2, .4), 1.6, 2.6, (84, 100, 98), "FK_LampPost"), Ball((4, 2.4, 1.4), .75, (255, 224, 150), "FK_StreetLamp", keep=True)], sides=2))
    rail = lambda u, v: (142, 150, 134) if v > 3.4 or v < .4 or u % 2.4 < .3 else ((64, 78, 78) if v < 1.6 else None)
    P.append(Prop("wall cradle", [Box(.3, .6, 0, 7.7, 3, .4, (96, 104, 94), "FK_CatwalkGrating"), Quad((.3, 3, .2), (7.7, 3, .2), (.3, 3, 4), rail, "FK_Railing"), Quad((7.7, .6, .2), (7.7, 3, .2), (7.7, .6, 4), rail, "FK_Railing"), Quad((.3, .6, .2), (.3, 3, .2), (.3, .6, 4), rail, "FK_Railing"),
             [Wire((x, 1.8, 0), (x, 1.8, 21.6), (24, 30, 34), "FK_OverheadCable", wide=2) for x in (.8, 7.2)], [Box(x, 1.2, 3.6, x + 1, 2.6, 5, (190, 138, 68), "FK_Generator") for x in (.3, 6.7)], Cyl(2, (3, 1.8), .7, .4, 1.8, (84, 112, 114)), Box(4.4, 1.2, .4, 6, 2.4, 1.6, (120, 104, 76)), [Box(x, 0, 1, x + 1, 1, 2, (30, 36, 40), "FK_Wheel") for x in (1, 6)], Ball((4, 3.1, 4.2), .35, AMBER, keep=True)], sides=2))
    return P


def steps():
    """Up to a door over the ground outside, as many fine cells as each is named for.  The higher have a rail each side."""
    P = []
    for name, h in (("two", 2), ("four", 4), ("six", 6), ("eight", 8)):
        high = h > 4
        run = 7.6 / max(h, 5)
        ends = [7.8 - run * i for i in range(h)]                #How far out each tread goes, the lowest first.
        def tread(p, n):
            if n[2] > .5: return (128, 134, 118) if (p[0] * 2) % 1 > .3 else (74, 88, 86)
            if n[1] > .5 and p[2] % 1 > .72: return (196, 158, 70)            #A worn yellow edge to each.
            return (52, 64, 66)
        S = [Box(1.6, 0, i if high else 0, 6.4, ends[i], i + 1, tread, "FK_StairStep") for i in range(h)]
        if high: S.append([Box(x, 0, 0, x + .3, 1, h - 1, (66, 80, 80), "FK_SteelGirder") for x in (1.6, 6.1)])
        for x in ((1.5, 6.5) if high else (6.5,)):
            top, low = (x, .3, h + 3.6), (x, ends[0] - .4, 4.6)
            S.append([Wire(top, low, (150, 156, 138), "FK_Railing", wide=2), Wire((x, .3, h), top, (112, 122, 114), wide=2), Wire((x, low[1], 1), low, (112, 122, 114), wide=2)])
        P.append(Prop("steps " + name, S))
    return P


def all_props(): return street() + wild() + overhead() + fences() + stalls() + steps() + lines.all_lines() + homes.all_homes() + offices.all_offices() + shops.all_shops() + works.all_works() + hung() + more_hung() + neon.all_neon() + walls.all_walls() + trees.all_trees() + parks.all_parks() + ground.all_ground() + indoors.all_indoors()
