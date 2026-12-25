# What stands by the canal, under the motorway and on the railway's platforms.
import random
from iso import *
from roofs import *
HULL, HULL_LOW, DECK, TARP, RUST = (58, 72, 78), (104, 56, 46), (92, 98, 92), (66, 84, 86), (122, 82, 60)


class Prism(Solid):
    """A convex outline, clockwise as seen from above with y down, from z0 up to z1."""
    def __init__(s, points, z0, z1, col, fk=None, **k):
        super().__init__(col, fk, **k); s.p, s.z0, s.z1 = points, z0, z1
        s.e = []
        for (ax, ay), (bx, by) in zip(points, points[1:] + points[:1]):
            nx, ny = by - ay, ax - bx; l = math.hypot(nx, ny)
            s.e.append((nx / l, ny / l, (nx * ax + ny * ay) / l))

    def hits(s, o, d):
        lo, hi, ln, hn = -1e9, 1e9, None, None
        for n, c in [((a, b, 0), c) for a, b, c in s.e] + [((0, 0, 1), s.z1), ((0, 0, -1), -s.z0)]:
            k = sum(n[i] * d[i] for i in range(3)); q = c - sum(n[i] * o[i] for i in range(3))
            if abs(k) < 1e-9:
                if q < 0: return []
            elif k > 0:
                if q / k < hi: hi, hn = q / k, n
            elif q / k > lo: lo, ln = q / k, n
        return [(hi, hn), (lo, ln)] if lo <= hi else []

    def inside(s, p): return s.z0 <= p[2] <= s.z1 and all(a * p[0] + b * p[1] <= c for a, b, c in s.e)


def hull(p, n):
    if n[2] > .5: return DECK if (p[0] + p[1] * .1) % 2.6 > .2 else mul(DECK, .8)
    if p[2] < 1.1: return HULL_LOW
    return (150, 144, 116) if 3 < p[2] < 3.5 else (mul(HULL, .82) if p[0] % 4 < .25 else HULL)


def tyre(x): return Cyl(1, (x, 2.2), 1.25, 15.2, 15.9, lambda p, n, m=x: (20, 26, 30) if math.hypot(p[0] - m, p[2] - 2.2) > .55 else (44, 54, 58), None)


def ribbed(col, w=1.1, edge=None):
    """A freight container's side."""
    def f(p, n):
        q = p[0] if abs(n[1]) > .5 else p[1]
        if abs(n[2]) < .5 and (p[2] % 8 < .5 or p[2] % 8 > 7.4): return mul(col, .7)
        return mul(col, .8) if abs(n[2]) < .5 and q % w < w * .4 else (mul(col, .9) if n[2] > .5 and p[0] % 2.2 < .5 else col)
    return f


def freight(name, col, mark, kind):
    def side(p, n):
        if n[1] > .5 and 4 < p[0] < 9 and 4.8 < p[2] < 6.2: return mark if (p[0] * 1.6) % 1 < .62 else mul(col, .9)
        if n[0] > .5: return (60, 70, 72) if abs(p[1] - 4) < .2 or abs(abs(p[1] - 4) - 1.6) < .14 else mul(col, .95)
        return ribbed(col)(p, n)
    return Prop(name, [Box(.6, .6, 0, 23.4, 7.4, 8, side, kind)], 3, 1)


def crane():
    P = [Box(1, 2, 0, 11, 14, 1.2, lambda p, n: (190, 146, 70) if abs(n[2]) < .5 and (p[0] + p[1]) % 2 < 1 else (70, 78, 78), "FK_Concrete"),
         Cyl(2, (6, 8), (2.8, 2.2), 1.2, 7, (84, 98, 98), "FK_SteelGirder"), Cyl(2, (6, 8), 3.4, 7, 7.8, DARK, "FK_SteelGirder")]
    def cab(p, n):
        if n[1] > .5 and 5.6 < p[0] < 9.4 and 9.4 < p[2] < 12.4: return (244, 176, 96)
        if n[0] > .5 and 6 < p[1] < 11 and 9.4 < p[2] < 12.4: return (28, 38, 44)
        return (178, 128, 58) if p[2] > 8.4 else (120, 88, 48)
    P += [Box(1.4, 5, 7.8, 10, 11.4, 13, cab, "FK_RivetedPlate"), Box(.6, 5.6, 7.8, 1.6, 10.8, 11.6, (62, 72, 74), "FK_Concrete"), Box(1.2, 4.8, 13, 10.2, 11.6, 13.5, (74, 84, 82), "FK_RivetedPlate")]
    #The jib, up and out over the water, and its hook.
    a, b, col = (8, 13), (23.4, 21.4), (178, 128, 58)
    P += [Quad((a[0], y, a[1]), (b[0], y, b[1]), (a[0], y, a[1] + .8), col, "FK_SteelGirder") for y in (7, 9.4)]
    P += [Quad((a[0], y, a[1] - 2), (b[0], y, b[1] - .6), (a[0], y, a[1] - 1.4), mul(col, .8), "FK_SteelGirder") for y in (7, 9.4)]
    n = 9
    for y in (7.1, 9.5):
        for i in range(n):
            p, q = [(a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n) for k in (i, i + 1)]
            P.append(Wire((p[0], y, p[1] + .2), (q[0], y, q[1] - 1.3 + i * .1), mul(col, .9), thin=True))
    P += [Wire((a[0], y, a[1] + .4), (b[0], y, b[1] + .4), col, "FK_SteelGirder") for y in (7.1, 9.5)]
    P += [Wire((3, 8.2, 13.5), (4, 8.2, 20), STEEL, wide=2, fk="FK_SteelGirder"), Wire((4, 8.2, 20), (23, 8.2, 21.6), BLACK, thin=True), Wire((4, 8.2, 20), (1.4, 8.2, 13.2), BLACK, thin=True)]
    P += [Wire((23, 8.2, 21), (23, 8.2, 9.4), BLACK, thin=True), Box(22.4, 7.6, 8, 23.6, 8.8, 9.6, (190, 146, 70), "FK_SteelGirder"), Ball((23.2, 8.2, 21.8), .5, RED, None, keep=True)]
    return Prop("dock crane", P, 3, 2)


def shack(p, n):
    if n[1] > .5:
        if 2.6 < p[0] < 5.8 and p[2] < 7.4: return (242, 166, 86) if (p[0] < 3.6 and p[2] > 1) else (124, 78, 54)
        if 9 < p[0] < 13 and 3.6 < p[2] < 6.8: return (30, 38, 42) if abs(p[0] - 11) < .2 or abs(p[2] - 5.2) < .16 else (238, 156, 82)
    q = p[0] if abs(n[1]) > .5 else p[1]
    c = RUST if q % 7 < 3.2 else ((82, 98, 96) if q % 7 < 5.4 else (110, 104, 84))
    return mul(c, .8) if q % .9 < .36 else c


def all_lines():
    P = []
    r = random.Random(11)
    out = [(0, 1), (5, 1), (10, 2.6), (13.6, 5.2), (15.4, 8), (13.6, 10.8), (10, 13.4), (5, 15), (0, 15)]
    P.append(Prop("barge bow", [Prism(out, 0, 4, hull, "FK_RivetedPlate"), Prism([(x * .92 + 0, 8 + (y - 8) * .93) for x, y in out], 4, 4.5, (108, 116, 108), "FK_RivetedPlate"),
        Box(1, 4.6, 4.5, 6, 11.4, 5.6, lambda p, n: (54, 66, 68) if n[2] < .5 else (80, 94, 94), "FK_RivetedPlate"), Cyl(1, (9, 5.4), .8, 6, 10, (70, 82, 82), "FK_SteelGirder"), Cyl(1, (9, 5.4), 1, 6.6, 9.4, (36, 44, 46), None),
        [Cyl(2, (12, y), .35, 4, 6, DARK, "FK_Bollard") for y in (6.4, 9.6)], tyre(3), Wire((14.8, 8, 4.4), (14.8, 8, 8.6), STEEL, "FK_Pole"), Ball((14.8, 8, 8.9), .5, (250, 226, 150), None, keep=True)], 2, 2))

    cover = lambda u, v: mul(TARP, .74) if u % 3.2 < .35 else TARP
    P.append(Prop("barge hold", [Box(0, 1, 0, 16, 15, 4, hull, "FK_RivetedPlate"), Box(0, 3, 4, 16, 13, 5, (54, 66, 68), "FK_RivetedPlate"), Quad((0, 3, 5), (16, 3, 5), (0, 8, 7.6), cover, "FK_CardboardBox"), Quad((0, 13, 5), (16, 13, 5), (0, 8, 7.6), cover, "FK_CardboardBox"),
        [Wire((x, 13.05, 5.05), (x, 8, 7.7), (150, 128, 86), thin=True) for x in (3.4, 9.8)], tyre(4), tyre(12)], 2, 2))
    scrap = [Box(x, y, 4, x + r.uniform(1.6, 3.6), y + r.uniform(1.4, 3), 4.6 + r.uniform(.6, 2.8), r.choice([RUST, (84, 98, 98), (62, 76, 80), (146, 100, 62), (104, 108, 96)]), "FK_Rubbish") for x in range(1, 14, 2) for y in (4, 6, 8, 10)]
    scrap += [Cyl(0, (y, 6.4), .5, x, x + 5, c, None) for x, y, c in ((2, 6, STEEL), (7, 9, COPPER), (9, 5.4, STEEL))] + [Cyl(2, (7, 7.4), 1.5, 6.2, 7.2, RUBBER, None)]
    P.append(Prop("barge scrap", [Box(0, 1, 0, 16, 15, 4, hull, "FK_RivetedPlate"), Box(0, 2.6, 4, 16, 3.4, 5.4, (54, 66, 68), "FK_RivetedPlate"), Box(0, 12.6, 4, 16, 13.4, 5.4, (70, 82, 82), "FK_RivetedPlate"), scrap, tyre(4), tyre(12)], 2, 2))

    def house(p, n):
        if n[1] > .5 and 7 < p[2] < 9.6 and p[0] % 3 > .4: return (246, 180, 98)
        if n[0] > .5 and 7 < p[2] < 9.6 and p[1] % 3 > .4: return (26, 36, 42)
        if p[2] > 9.9: return (74, 88, 88)
        return (132, 74, 58) if p[2] < 5.6 else (116, 126, 116)
    P.append(Prop("barge stern", [Prism([(3, 1), (16, 1), (16, 15), (3, 15), (1, 12.6), (1, 3.4)], 0, 4, hull, "FK_RivetedPlate"), Box(6.4, 3.6, 4, 14, 12.4, 10.4, house, "FK_RivetedPlate"), Box(5.8, 3, 10.4, 14.6, 13, 11, (74, 88, 88), "FK_RivetedPlate"),
        Cyl(2, (4.4, 6), .8, 4, 11.6, (52, 62, 66), "FK_SteamPipe"), Cyl(2, (4.4, 6), .95, 10.4, 11, (190, 86, 60), None), Wire((9, 8, 11), (9, 8, 16), STEEL, "FK_Pole"), Wire((7.4, 8, 14.6), (10.6, 8, 14.6), STEEL, thin=True), Ball((9, 8, 16.3), .45, RED, None, keep=True),
        Wire((2, 14.2, 4), (2, 14.2, 6.6), STEEL), Wire((2, 14.2, 6.6), (6, 14.4, 6.6), STEEL), Wire((6, 14.4, 6.6), (6, 14.4, 4), STEEL), Ball((12, 13.2, 9), .5, (250, 226, 150), None, keep=True), tyre(6), tyre(13)], 2, 2))
    P.append(crane())
    P.append(freight("rust container", (128, 74, 54), (196, 176, 140), "FK_RustedCorrugatedSteel"))
    P.append(freight("teal container", (56, 92, 94), (190, 196, 176), "FK_CorrugatedSteel"))
    P.append(Prop("shack", [Box(1, 2.6, 0, 15, 12, 8.6, shack, "FK_PatchedSheet"), Quad((.2, 13.4, 8.2), (15.8, 13.4, 8.2), (.2, 1.6, 10.4), lambda u, v: mul(RUST if u % 9 < 4 else (84, 98, 96), .8 if u % .9 < .36 else 1), "FK_PatchedSheet"),
        Cyl(2, (12.6, 5), .5, 8.6, 13.4, (56, 64, 66), "FK_SteamPipe"), Cyl(2, (12.6, 5), .8, 13.4, 13.8, DARK, None), [Box(x, 5, 9.6, x + 1.6, 6.6, 10.6, (60, 70, 72), None) for x in (3, 8)], Box(6.6, 12.2, 0, 8.6, 14, 2.4, (120, 96, 62), "FK_CardboardBox"), Cyl(2, (13.6, 13.4), .9, 0, 2.8, (92, 60, 50), "FK_Rust"),
        Ball((6.4, 12.6, 7.4), .55, (250, 210, 130), None, keep=True)], 2, 2))

    def board(p, n):
        if abs(n[1]) < .5: return DARK
        q = int(p[0] * 2.4), int((p[2] - 7.6) * 2.4)
        return (24, 40, 46) if 1 <= q[1] <= 4 and (q[0] * 7 + q[1] * 3 + q[0] * q[1]) % 5 < 2 else (150, 214, 212)
    P.append(Prop("platform sign", [pole(1.5, 4.5, 0, 10.2, .45, STEEL, "FK_Pole"), pole(6.5, 4.5, 0, 10.2, .45, STEEL, "FK_Pole"), Box(.6, 4.6, 7.4, 7.4, 5, 10.2, board, "FK_BacklitSignBox", keep=True), Box(.5, 4.1, 10.2, 7.5, 5, 10.5, DARK, None)]))
    return P
