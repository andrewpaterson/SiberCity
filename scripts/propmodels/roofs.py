# The roofs' props, by iso.py's solids.
from iso import *
STEEL = (92, 110, 106); PALE = (132, 146, 136); DARK = (36, 48, 52); MID = (62, 80, 80); BLACK = (18, 24, 28); RUBBER = (26, 32, 36)
COPPER = (120, 84, 60); TEAL = (54, 84, 84); OLIVE = (92, 98, 74); SAND = (128, 122, 100); NAVY = (52, 64, 80)
AMBER = (240, 176, 92); CYAN = (111, 208, 212); PINK = (207, 144, 200); RED = (222, 78, 62); WARM = (244, 170, 84); GREEN = (110, 200, 120)


def fan(cx, cy, r, blades=5, back=(24, 32, 36), blade=(84, 102, 98), rim=(118, 134, 126)):
    """The top of something with a round fan in it: colour by place."""
    def f(p, n):
        if n[2] < .9: return None
        x, y = p[0] - cx, p[1] - cy
        d = math.hypot(x, y)
        if d > r: return None
        if d > r - .35: return rim
        if d < .5: return rim
        a = (math.atan2(y, x) / (2 * math.pi) * blades + d * .16) % 1
        return blade if a < .42 else back
    return f


def grille(base, dark=(26, 34, 38), step=1.0, z0=0, z1=99, margin=0, lo=0, hi=0):
    """Dark slots on the upright sides."""
    def f(p, n):
        if abs(n[2]) > .5 or not z0 < p[2] < z1: return base
        q = p[0] if abs(n[1]) > .5 else p[1]
        if hi > lo and not lo + margin < q < hi - margin: return base
        return dark if (p[2] / step) % 1 < .5 else base
    return f


def panels(base, step=4, seam=(48, 62, 64)):
    def f(p, n):
        if abs(n[2]) > .5: return base
        q = p[0] if abs(n[1]) > .5 else p[1]
        return seam if abs(q % step) < .14 or abs(p[2] % step) < .14 else base
    return f


def pole(x, y, z0, z1, r=.35, col=STEEL, fk="FK_Pole", **k): return Cyl(2, (x, y), r, z0, z1, col, fk, **k)


def lamp(x, y, z, r=.6, col=RED, fk="FK_WarningBeacon"): return Ball((x, y, z), r, col, fk, keep=True)


def lattice(cx, cy, w0, w1, z0, z1, step, col=(104, 122, 116), back=(56, 72, 74), fk="FK_SteelGirder"):
    """A four legged mast of angle iron."""
    o = []
    leg = lambda i, j, z: (cx + i * (w0 + (w1 - w0) * (z - z0) / (z1 - z0)), cy + j * (w0 + (w1 - w0) * (z - z0) / (z1 - z0)), z)
    n = int(round((z1 - z0) / step))
    for i, j in ((-1, -1), (1, -1), (-1, 1), (1, 1)): o.append(Wire(leg(i, j, z0), leg(i, j, z1), col if (i, j) != (-1, -1) else back, fk))
    for k in range(n):
        a, b = z0 + k * step, z0 + (k + 1) * step
        for p, q, c in (((-1, 1), (1, 1), col), ((1, 1), (1, -1), back), ((-1, -1), (1, -1), back)):
            o.append(Wire(leg(*p, a), leg(*q, b), c, thin=True)); o.append(Wire(leg(*q, a), leg(*p, b), c, thin=True))
            o.append(Wire(leg(*p, b), leg(*q, b), c, thin=True))
    return o


def yagi(x, y, z, l, n, rod, col=(128, 142, 134), rot=0, tall=False):
    """A comb: a boom along x with rods across it."""
    a = math.radians(rot); c, s = math.cos(a), math.sin(a)
    o = [Wire((x - c * l / 2, y - s * l / 2, z), (x + c * l / 2, y + s * l / 2, z), col, "FK_Aerial")]
    for i in range(n):
        k = -l / 2 + l * i / (n - 1); r = rod * (1 - .4 * i / n)
        p = (x + c * k, y + s * k)
        if tall: o.append(Wire((p[0], p[1], z - r), (p[0], p[1], z + r), col, "FK_Aerial", thin=True))
        else: o.append(Wire((p[0] + s * r, p[1] - c * r, z), (p[0] - s * r, p[1] + c * r, z), col, "FK_Aerial", thin=True))
    return o


def mesh(col, back):
    """What a wide mesh dish is of: wires, and between them darker."""
    def f(p, n):
        a = math.atan2(p[1] - 4, p[0] - 4)
        return col if (p[2] * 1.5) % 1 < .34 or (p[0] * 1.2 + p[1] * .7) % 1 < .3 else back
    return f


TURNS = 0    #12 for the ways round of what turns, instead
GLYPHS = {"a": ["11111", "00001", "01101", "01010", "01000", "10000"], "b": ["01010", "11111", "01010", "01010", "00100", "11000"],
          "c": ["11111", "10001", "10101", "10001", "10001", "11111"], "d": ["00100", "11111", "10101", "10101", "00100", "00100"],
          "e": ["11110", "00010", "11110", "00010", "00100", "11000"], "f": ["10001", "11111", "00100", "01110", "10101", "00100"]}


def letters(text, col, w, h, gap=.5):
    """Glyphs across a face w by h fine cells: colour by place along it and up from its bottom."""
    n = len(text); g = (w - gap * (n - 1)) / n

    def f(u, v):
        i = int(u / (g + gap)); x = u - i * (g + gap)
        if i >= n or x >= g: return None
        r = GLYPHS[text[i]]; j = int((1 - v / h) * 6)
        return col if 0 <= j < 6 and r[j][min(4, int(x / g * 5))] == "1" else None
    return f


def roofs():
    P = []
    legs = lambda a, b, z, r=.35: [pole(x, y, 0, z, r, MID, "FK_SteelGirder") for x in (a, b) for y in (a, b)]

    def staves(p, n):
        if abs(n[2]) > .5: return (74, 88, 84)
        if min(abs(p[2] - z) for z in (9.6, 12.4, 15.2)) < .2: return (40, 52, 54)
        return (112, 116, 100) if int(math.atan2(p[1] - 8, p[0] - 8) * 6 + 40) % 2 else (100, 106, 92)
    P.append(Prop("water tank", [legs(3.5, 12.5, 8.4, .56), [Wire((4, 12, 1), (12, 12, 7), (84, 100, 98)), Wire((12, 12, 1), (4, 12, 7), (84, 100, 98)), Wire((12, 12, 1), (12, 4, 7), MID), Wire((12, 4, 1), (12, 12, 7), MID)],
             Box(3, 3, 7.4, 13, 13, 8.2, DARK, "FK_SteelGirder"), Cyl(2, (8, 8), 5.4, 8.2, 16.6, staves, "FK_CorrugatedSteel"),
             Cyl(2, (8, 8), (5.8, .4), 16.6, 19.4, (70, 88, 90), "FK_CorrugatedSteel"), pole(13, 8.6, 0, 9, .3, COPPER, "FK_CoolingPipe")], 2, 2, 1))
    body = grille(STEEL, z0=2.2, z1=6.4, step=.9, lo=2, hi=14, margin=.8)
    P.append(Prop("big cooler", [Box(1.6, 2.6, 0, 14.4, 13.4, 1, DARK, "FK_SteelGirder"), Box(2, 3, 1, 14, 13, 7.6, body, "FK_MachineRoomAirConditioner"),
             Cyl(2, (5, 8), 2.7, 7.6, 8.5, lambda p, n: fan(5, 8, 2.7)(p, n) or MID, "FK_VentGrille"), Cyl(2, (11, 8), 2.7, 7.6, 8.5, lambda p, n: fan(11, 8, 2.7)(p, n) or MID, "FK_VentGrille"),
             Cyl(1, (4, 1.4), .6, 13, 15.6, COPPER, "FK_CoolingPipe"), Cyl(1, (6, 1.4), .6, 13, 15.6, COPPER, "FK_CoolingPipe")], 2, 2, 1))

    def computer(p, n):
        if n[1] < .5: return (96, 104, 96) if abs(n[2]) > .5 else grille((84, 92, 86), z0=1, z1=3, step=.8)(p, n)
        x, z = p[0], p[2]
        for cx in (2.6, 5.4):
            d = math.hypot(x - cx, z - 7.2)
            if d < 1.1: return (24, 30, 34) if .35 < d < .55 or d < .18 else (150, 150, 134)
        if 4 < z < 5.4 and 1.4 < x < 6.6: return (24, 30, 34)
        if .8 < z < 3.4 and 1.4 < x < 6.6: return (62, 72, 70) if z % .7 < .3 else (92, 100, 92)
        return (112, 116, 102)
    lamps = [Box(1.7 + i * .8, 6.4, 4.4 + (i % 2) * .5, 2.0 + i * .8, 6.62, 4.75 + (i % 2) * .5, (AMBER, GREEN, AMBER, CYAN, AMBER, RED)[i], keep=True) for i in range(6)]
    P.append(Prop("computer cabinet", [Box(1, 1.6, 0, 7, 6.5, 9.2, computer, "FK_MainframeCabinet"), Box(.8, 1.4, 9.2, 7.2, 6.7, 9.7, DARK, "FK_MainframeCabinet"), lamps,
             Wire((7, 5.4, .3), (8, 6.4, .2), BLACK, wide=2), Wire((7, 5, .3), (8, 4.6, .2), (70, 60, 48), wide=2)]))
    glow = lambda u, v: None if u % 2.33 < .28 or v % 1.9 < .22 else WARM
    bars = lambda u, v: (54, 68, 70) if u % 2.33 < .28 or v % 1.9 < .22 else None
    P.append(Prop("skylight", [Box(.4, .8, 0, 7.6, 7.2, 1.4, (78, 94, 92), "FK_SteelGirder"),
             [q for a, b, c in (((.6, 7, 1.4), (7.4, 7, 1.4), (.6, 4, 3.6)), ((7.4, 1, 1.4), (.6, 1, 1.4), (7.4, 4, 3.6))) for q in (Quad(a, b, c, glow, "FK_LitGlassPane", keep=True), Quad(a, b, c, bars, "FK_LitGlassPane"))],
             Box(7.2, 1, 1.4, 7.4, 7, 1.5, MID), [Quad((7.4, 7, 1.4), (7.4, 1, 1.4), (7.4, 4, 3.6), lambda u, v: MID)][:0],
             Wire((.6, 4, 3.6), (7.4, 4, 3.6), (112, 126, 118)), Wire((7.4, 7, 1.4), (7.4, 4, 3.6), (112, 126, 118)), Wire((7.4, 1, 1.4), (7.4, 4, 3.6), MID)], sides=2))
    for n, text, c in (("roof neon", "ab", PINK), ("roof neon cyan", "cde", CYAN)):
        back = lambda u, v: (30, 40, 46) if (u + v) % 1.6 < .22 or (u - v) % 1.6 < .22 or v < .25 or v > 8.7 or u < .25 or u > 14.7 else None
        P.append(Prop(n, [[pole(x, 5, 0, 4, .35, MID, "FK_SteelGirder") for x in (1.4, 8, 14.6)], [Wire((x, 5, 3.6), (x, 1.4, .2), DARK, "FK_SteelGirder") for x in (1.4, 8, 14.6)],
                 Quad((.5, 5.2, 4), (15.5, 5.2, 4), (.5, 5.2, 13), back, "FK_NeonSign"), Quad((1.5, 5.6, 4.8), (14.5, 5.6, 4.8), (1.5, 5.6, 12.2), letters(text, c, 13, 7.4), keep=True)], 2, 1, 4))
    ad = lambda p, n: (34, 44, 50) if n[1] < .5 else ((26, 36, 44) if p[0] < 9 else (120, 84, 60)) if .6 < p[0] < 15.4 and 4.6 < p[2] < 12.4 else (88, 104, 100)
    P.append(Prop("big billboard", [[pole(x, 4.4, 0, 4, .4, MID, "FK_SteelGirder") for x in (2, 8, 14)], [Wire((x, 4.4, 3.8), (x, 1.2, .2), DARK, "FK_SteelGirder") for x in (2, 8, 14)],
             Box(.2, 4.2, 4, 15.8, 5.2, 13, ad, "FK_RooftopBillboard"), Box(0, 5.2, 3.2, 16, 6.8, 3.5, (60, 76, 78), "FK_CatwalkGrating"),
             [Ball((11.6, 5.3, 8.6), 2.6, (214, 176, 116), ax=(0, 1, 0), deg=1)][:0],
             [Box(x, 6.2, 3.5, x + 1, 6.9, 4.1, (250, 226, 160), "FK_FluorescentTube", keep=True) for x in (3, 7.5, 12)]], 2, 1, 4))
    for k in range(TURNS or 1):
        w = " %d" % k if TURNS else ""
        r = (30 * k, 4, 4)
        P.append(Prop("mesh dish" + w, [Cyl(2, (4, 4), 1.9, 0, 1.6, DARK, "FK_SteelGirder"), pole(4, 4, 1.6, 6, .6, STEEL), Box(3, 3, 4.4, 5, 5, 6, (78, 94, 92), "FK_MicrowaveDish", rot=r),
                 Ball((4, 7.6, 7), 5.0, mesh((146, 160, 148), (58, 74, 76)), "FK_MicrowaveDish", ax=(0, -1, -.06), deg=52, rot=r),
                 Wire((4, 4, 5.6), (4, 7.4, 7), (120, 134, 126), rot=r), Box(3.6, 6.9, 6.7, 4.4, 7.7, 7.4, (190, 160, 100), "FK_MicrowaveDish", rot=r)]))
        P.append(Prop("bar scanner" + w, [Box(1.6, 1.6, 0, 6.4, 6.4, 1.6, grille(MID, z0=.4, z1=1.3, step=.5), "FK_SteelGirder"), Cyl(2, (4, 4), (1.4, .8), 1.6, 4, STEEL, "FK_Pole"),
                 Box(.1, 3.3, 4, 7.9, 4.7, 5.5, lambda p, n: (180, 128, 72) if abs(p[0] - 4) > 3.5 else ((40, 52, 56) if p[1] > 4.5 and 4.3 < p[2] < 5.2 and p[0] % .8 > .2 else (142, 154, 142)), "FK_MicrowaveDish", rot=r)]))
    rib = lambda p, n: (86, 100, 98) if min(abs((math.atan2(p[1] - 8, p[0] - 8) * 8 / math.pi) % 1), 1) < .08 else (138, 150, 138)
    ax = (.25, .75, .85)
    P.append(Prop("cradle dish", [Box(2.4, 3, 0, 13.6, 13, .8, DARK, "FK_Concrete"), [Wire((x, y, .8), (x2, 7, 7), (96, 114, 108), "FK_SteelGirder", wide=2) for x, y, x2 in ((3, 12, 5), (3, 4, 5), (13, 12, 11), (13, 4, 11))],
             Wire((3, 12, .8), (13, 12, .8), STEEL, "FK_SteelGirder", wide=2), Box(6, 5.2, .8, 10, 8, 5.4, panels((74, 90, 88)), "FK_SteelGirder"),
             Ball((8 + 9 * .21, 6.8 + 9 * .64, 8 + 9 * .74), 9.2, rib, "FK_MicrowaveDish", ax=tuple(-v for v in ax), deg=44),
             [Wire(a, (8 + 1.4, 6.8 + 4.2, 8 + 4.9), (112, 128, 120)) for a in ((3.4, 8.4, 10), (13, 6.6, 10), (9, 11.6, 4.8))], Ball((9.4, 11, 12.9), .8, (190, 160, 100), "FK_MicrowaveDish")], 2, 2, 1))
    P.append(Prop("radar dome", [Cyl(2, (8, 8), 4.8, 0, 3, panels(MID, 3), "FK_Concrete"), Cyl(2, (8, 8), 5.3, 3, 3.6, DARK, "FK_SteelGirder"),
             Ball((8, 8, 8), 5.6, lambda p, n: (108, 122, 116) if (math.atan2(p[1] - 8, p[0] - 8) * 10 / (2 * math.pi) + (int(p[2] / 2.2) % 2) * .5) % 1 < .07 or p[2] / 2.2 % 1 < .1 else (152, 162, 150), "FK_MicrowaveDish", ax=(0, 0, 1), deg=142)], 2, 2, 1))
    P.append(Prop("whip aerials", [Box(1.4, 1.4, 0, 6.6, 6.6, 1, DARK, "FK_Concrete"), Box(2.4, 2.4, 1, 5.6, 5.6, 3, panels(STEEL, 3), "FK_JunctionBox"),
             [Wire((x, y, 1), (x, y, h), c, "FK_Aerial") for x, y, h, c in ((2, 2, 15, (120, 136, 128)), (6, 2, 11, (120, 136, 128)), (2, 6, 13, (150, 162, 150)), (6, 6, 18, (150, 162, 150)), (4, 4, 20, (134, 148, 138)))],
             [Box(x - .4, y - .4, 1, x + .4, y + .4, 2.4, (180, 132, 76), "FK_Insulator") for x, y in ((2, 2), (6, 2), (2, 6), (6, 6))]], sides=1))
    P.append(Prop("comb aerial", [Box(2.4, 2.4, 0, 5.6, 5.6, .8, DARK, "FK_Concrete"), pole(4, 4, .8, 15, .3, STEEL), yagi(4, 4, 14, 7.4, 8, 2.6), yagi(4, 4, 10, 6, 6, 1.8, rot=90),
             [Wire((4, 4, 9), p, (58, 74, 76), thin=True) for p in ((.4, .4, 0), (7.6, .4, 0), (.4, 7.6, 0), (7.6, 7.6, 0))], Box(3.4, 4, 3, 4.6, 5, 5, (112, 126, 118), "FK_JunctionBox")], sides=2))
    P.append(Prop("lattice mast", [lattice(4, 4, 1.9, 1.9, 0, 21, 3)], sides=1))
    P.append(Prop("mast top", [lattice(4, 4, 1.9, 1.0, 0, 12, 3), pole(4, 4, 12, 17, .25, STEEL), lamp(4, 4, 17.4, .75), Box(2.6, 2.6, 5.6, 5.4, 5.4, 6, DARK, "FK_CatwalkGrating"),
             Cyl(1, (3.2, 8.4), 1.5, 5, 6.6, lambda p, n: (150, 160, 148) if n[1] > .5 else MID, "FK_MicrowaveDish"), Cyl(0, (3.4, 3.4), 1.2, 5, 6.4, lambda p, n: (150, 160, 148) if n[0] > .5 else MID, "FK_MicrowaveDish"),
             lamp(5.6, 5.6, 1, .5), [Wire((4, 4, 14), (4, 4 + 2.4 * s, 15 + abs(s)), (120, 136, 128), "FK_Aerial", thin=True) for s in (-1, 1)]]))
    drum = lambda p, n: (156, 164, 150) if max(n[0], n[1]) > .8 else ((56, 72, 74) if (p[2] * 1.2) % 1 < .2 else (92, 108, 104))
    P.append(Prop("drum relay", [Box(2, 2, 0, 6, 6, .8, DARK, "FK_Concrete"), pole(4, 4, .8, 15, .5, STEEL), Cyl(1, (4, 9.5), 2.3, 4.6, 7.4, drum, "FK_MicrowaveDish"), Cyl(0, (3.4, 5), 1.9, 4.8, 7.4, drum, "FK_MicrowaveDish"),
             Cyl(1, (3, 13.4), 1.3, 4.4, 6.4, drum, "FK_MicrowaveDish"), Box(3.2, 4.4, 2, 5, 5.6, 4, PALE, "FK_JunctionBox"), lamp(4, 4, 15.5, .5)]))
    P.append(Prop("dipole ring", [Cyl(2, (4, 4), 1.8, 0, 1, DARK, "FK_Concrete"), pole(4, 4, 1, 12, .4, STEEL), ring((4, 4, 9), 3.6, (120, 134, 126), "FK_Aerial"),
             [Wire((4 + 3.6 * math.cos(i * math.pi / 4), 4 + 3.6 * math.sin(i * math.pi / 4), 7.2), (4 + 3.6 * math.cos(i * math.pi / 4), 4 + 3.6 * math.sin(i * math.pi / 4), 11), (152, 164, 152), "FK_Aerial") for i in range(8)],
             [Wire((4, 4, 9), (4 + 3.6 * math.cos(i * math.pi / 4), 4 + 3.6 * math.sin(i * math.pi / 4), 9), (74, 92, 92), thin=True) for i in range(8)]], sides=1))
    P.append(Prop("home aerials", [Box(2.6, 1.6, 0, 5.6, 4.6, 1.2, (80, 76, 66), "FK_CinderBlock"), Wire((4, 3, 1), (4.6, 3.4, 13), (104, 100, 88), "FK_Pole", wide=2), Wire((6.4, 6, 0), (6, 6, 9), (104, 100, 88), "FK_Pole"),
             yagi(4.5, 3.4, 11.6, 6, 6, 2, rot=20), yagi(4.3, 3.3, 8.4, 5, 5, 1.5, (150, 130, 92), rot=70), yagi(6, 6, 8.4, 3.6, 4, 1.4, rot=-35),
             Ball((4.8, 8.6, 6), 3.4, (150, 152, 134), "FK_MicrowaveDish", ax=(-.3, -1, -.3), deg=34), Wire((4.6, 3.4, 12), (6, 6, 9), BLACK, thin=True), Wire((4.4, 3.3, 7), (7.8, 7.6, .2), BLACK, thin=True), Wire((4.2, 3.2, 4), (.6, 6.8, .2), BLACK, thin=True)]))

    def hut(p, n):
        if n[1] > .5:
            if 2 < p[0] < 5.4 and p[2] < 8: return (40, 52, 56) if 2.3 < p[0] < 5.1 and p[2] < 7.7 else (100, 116, 110)
        return panels((82, 96, 92), 4)(p, n)
    P.append(Prop("roof hut", [Box(.4, .4, 0, 7.6, 7, 10, hut, "FK_Concrete"), Box(0, 0, 10, 8, 7.4, 10.7, (58, 72, 74), "FK_CorrugatedSteel"), Box(2.6, 7, 8.5, 4.8, 7.5, 9.1, (250, 214, 140), "FK_FluorescentTube", keep=True), pole(6.6, 1.4, 10.7, 14, .25, STEEL)]))
    P.append(Prop("roof pipes", [[Cyl(0, (y, 1.5), .75, 0, 8, lambda p, n, c=c: mul(c, .6) if p[0] % 4 < .4 else c, "FK_CoolingPipe") for y, c in ((2.2, (104, 122, 116)), (4.4, COPPER))], [Box(x, 1, 0, x + .6, 5.6, .8, DARK, "FK_SteelGirder") for x in (1.6, 5.6)]], sides=2))
    P.append(Prop("roof duct", [Box(0, 1.6, 1, 8, 6.4, 5, lambda p, n: (62, 78, 80) if p[0] % 4 < .35 else (104, 118, 112), "FK_VentGrille"), [Box(x, 2, 0, x + .8, 6, 1, DARK, "FK_SteelGirder") for x in (1.4, 5.8)]], sides=2))
    P.append(Prop("roof cooler row", [Box(.6, .8, 0, 7.4, 7.2, .8, DARK, "FK_SteelGirder"), [Box(x, 1.2, .8, x + 2.9, 6.8, 6, lambda p, n, x=x: ((26, 34, 38) if math.hypot(p[0] - x - 1.45, p[2] - 3.8) < 1.15 and math.hypot(p[0] - x - 1.45, p[2] - 3.8) % .5 < .3 else (122, 136, 126)) if n[1] > .5 else (108, 122, 114), "FK_MachineRoomAirConditioner") for x in (.9, 4.2)]]))
    return P


if __name__ == "__main__":
    from png import writea
    P = roofs() if len(sys.argv) < 3 else __import__(sys.argv[2]).all_props()
    only = sys.argv[3:]
    X, Y, H, tiles = 0, 0, 0, []
    for p in P:
        if only and p.name not in only: continue
        for t in (0, 3) if p.sides > 1 else (0,):
            v = view(p, t)
            x0, x1 = min(a for a, b in v), max(a for a, b in v) + 1; y0, y1 = min(b for a, b in v), max(b for a, b in v) + 1
            if X + x1 - x0 > 740: X, Y, H = 0, Y + H + 6, 0
            tiles.append((X, Y, x0, y0, v)); X += x1 - x0 + 8; H = max(H, y1 - y0)
    o = [[(58, 70, 74, 255)] * 750 for _ in range(Y + H + 4)]
    for X, Y, x0, y0, v in tiles:
        for (a, b), q in v.items(): o[Y + b - y0][X + a - x0] = q[0] + (255,)
    writea(sys.argv[1], [[q for q in r for _ in (0, 1)] for r in o for _ in (0, 1)])
