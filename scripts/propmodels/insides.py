# What the walls and the floors of rooms are painted with.
# insides.py sheet <n> <strip.png> : "painted/insides <n> guide.png", the pieces of sheet n to paint under a strip of the look.
# insides.py finish                : Pictures/Insides/<kind>.png, a game cell of wall a storey high, 40 by 96, and
#                                Pictures/Grounds/<kind>.png, a game cell of floor, 80 by 40, from "painted/insides <n> painted.png" and the
#                                pieces as they were drawn.
import os, random, sys
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path.insert(0, HERE)
from png import reada, writea
PIC = HERE + "../../Pictures/"
W, H, FW, FH = 40, 96, 80, 40
FLOOR = 84                  #Where a wall meets the floor's top: what's under it is never seen.
BACK = (24, 30, 34)


def mul(c, k): return tuple(max(0, min(255, int(v * k + .5))) for v in c)


def noise(seed, k): r = random.Random(seed); return lambda c: mul(c, 1 + r.uniform(-k, k))


def plaster(x, y):
    if y >= 79: return (42, 46, 46) if y > 79 else (74, 78, 72)
    if y == 52: return (150, 122, 74)
    return (106, 110, 96) if y < 52 else ((68, 86, 80) if y > 53 else (52, 66, 62))


def panel(x, y):
    """Sheets of enamelled steel, with a strip over their joints."""
    if y >= 78: return (38, 46, 48)
    if y in (18, 50): return (112, 122, 114)
    if y in (19, 51): return (44, 54, 56)
    g = x % 20
    return (46, 56, 58) if g == 0 else ((110, 120, 112) if g == 1 else ((84, 96, 92) if (x // 20) % 2 else (78, 90, 88)))


def tiles(x, y):
    if y < 30: return (88, 104, 100)
    if y in (30, 31): return (190, 146, 84)
    if x % 8 == 0 or (y - 32) % 8 == 0: return (72, 92, 90)
    return (134, 156, 146) if (x // 8 * 7 + (y - 32) // 8 * 5) % 11 else (112, 138, 134)


def concrete(x, y):
    if 58 <= y < 62: return (150, 122, 62) if (x + y) % 10 < 5 else (40, 44, 46)
    if y % 24 == 0: return (56, 64, 66)
    if 6 <= x < 9: return ((104, 112, 106), (84, 94, 92), (52, 60, 62))[x - 6]
    if (x, y % 24) in ((20, 4), (32, 4), (20, 20), (32, 20)): return (50, 58, 60)
    return (74, 84, 86)


def sheet(x, y):
    if y % 32 in (0, 1): return (46, 56, 62)
    if y % 32 == 4 and x % 10 == 5: return (128, 136, 130)
    return ((62, 78, 84), (78, 94, 98), (88, 104, 106), (78, 94, 98), (56, 70, 76))[x % 5]


def glazed(x, y):
    if y >= 78: return (40, 48, 50)
    if x in (0, 39) or y in (0, 1, 47, 48): return (128, 138, 130) if y != 48 and x != 39 else (64, 74, 74)
    if y > 48: return (74, 88, 92) if x % 13 else (46, 56, 60)
    if y < 15: return (46, 54, 54) if y % 3 == 2 else (142, 140, 120)
    if x in (19, 20): return (118, 128, 120)
    return (78, 110, 112) if (x + y) % 34 in (3, 4, 5, 9) else (40, 62, 68)


def neon(x, y):
    """Dark steel in tall panels, with a lit tube and its glow."""
    if y >= 78: return (26, 32, 38)
    if y in (20, 21): return (250, 110, 168) if y == 20 else (196, 70, 128)
    if 16 <= y < 26: return (92, 50, 84) if abs(y - 20.5) < 3 else (66, 50, 74)
    if y in (56, 57): return (118, 132, 136) if y == 56 else (28, 34, 40)
    if x % 20 == 0: return (24, 30, 36)
    if x % 20 == 1: return (82, 96, 104)
    if y % 28 == 4 and x % 20 in (4, 16): return (108, 122, 126)
    return (50, 60, 70) if y < 56 else (40, 50, 58)


def door(x, y):
    """From the head down; the middle 20 columns are the door: steel, with a wired window and a lamp over it."""
    u = x - 10
    if not 0 <= u < 20: return (70, 78, 78)
    if u in (0, 19): return (34, 42, 46)
    if y in (33, 34) and 6 <= u < 14: return (126, 214, 204) if y == 33 else (74, 128, 126)
    if 40 <= y < 52 and 6 <= u < 14: return (38, 46, 50) if y in (40, 51) or u in (6, 13) else ((86, 128, 128) if (u + y) % 4 else (58, 88, 90))
    if 58 <= y < 76 and 3 <= u < 17: return (54, 64, 68) if y in (58, 75) or u in (3, 16) else (88, 102, 104)
    if y in (55, 56) and u in (15, 16, 17): return (190, 172, 118)
    if y >= 76 and y < 79: return (150, 122, 62) if (u + y) % 6 < 3 else (40, 44, 46)
    return (78, 92, 96) if y < 79 else (66, 74, 72)


def floors():
    """{kind: f(u, v)}, u and v in fine cells east and south."""
    r = random.Random(8); planks = [r.uniform(.86, 1.12) for _ in range(64)]

    def wood(u, v):
        i = int(v); at = (u + i * 3) % 8
        return (44, 34, 30) if v % 1 < .14 or at < .12 else mul((94, 68, 50), planks[i * 2 % 16 + int((u + i * 3) // 8) % 3])
    return {
        "carpet": lambda u, v: (62, 76, 92) if (int(u * 2) + int(v * 2)) % 2 else (54, 66, 82),
        "patterned carpet": lambda u, v: (146, 98, 62) if min(abs(u % 4 - 2), abs(v % 4 - 2)) < .3 else ((112, 66, 50) if (int(u) // 2 + int(v) // 2) % 2 else (102, 58, 46)),
        "wooden floor": wood,
        "floor tile": lambda u, v: (58, 70, 70) if u % 2 < .14 or v % 2 < .14 else ((112, 126, 118) if (int(u) // 2 + int(v) // 2) % 2 else (92, 108, 104)),
        "kitchen lino": lambda u, v: (98, 106, 94) if (int(u) + int(v)) % 2 else (64, 74, 72),
        "bare floor": lambda u, v: (58, 66, 66) if u % 8 < .16 or v % 8 < .16 else (82, 92, 90),
        "tread plate": lambda u, v: (34, 42, 48) if u % 8 < .14 or v % 8 < .14 else ((116, 130, 134) if ((u + v) % 1.6 < .34 and (u - v) % 1.6 < .9) and (int((u - v) / 1.6) + int((u + v) / 1.6)) % 2 else (72, 86, 92)),
        "lit floor": lambda u, v: (22, 26, 34) if u % 4 < .3 or v % 4 < .3 or u % 4 > 3.75 or v % 4 > 3.75 else mul(((196, 62, 124), (44, 134, 150), (60, 58, 104), (168, 110, 52))[(int(u) // 4 + int(v) // 4 * 2) % 4], .92 - .1 * max(abs(u % 4 - 2), abs(v % 4 - 2))),
        "raised floor tile": lambda u, v: (54, 64, 66) if u % 4 < .16 or v % 4 < .16 else ((66, 78, 80) if int(u) % 4 == 2 and int(v) % 4 == 1 and (u * 4) % 2 < 1 else (128, 140, 134))}


WALLS = {"painted plaster": plaster, "wall panelling": panel, "wall tiles": tiles, "bare concrete wall": concrete, "steel partition": sheet, "inside door": door, "glazed partition": glazed, "neon wall": neon}

#What's on each sheet: at most six walls, then at most six floors.
SHEETS = [(("painted plaster", "wall panelling", "wall tiles", "bare concrete wall", "steel partition", "inside door"), ("carpet", "patterned carpet", "wooden floor", "floor tile", "kitchen lino", "bare floor")),
          (("glazed partition",), ("raised floor tile",)), (("neon wall",), ("tread plate", "lit floor"))]


def where(i): return (4 + i * 42, 32) if i < 6 else (4 + (i - 6) % 3 * 84, 136 + (i - 6) // 3 * 48)


def fine(x, y):
    """The fine cell under a pixel of a floor: u east, v south, or None outside the game cell."""
    dx, dy = (x + .5 - FW / 2) / 5, (y + .5) / 2.5
    u, v = (dy + dx) / 2, (dy - dx) / 2
    return (u, v) if 0 <= u < 8 and 0 <= v < 8 else None


def pieces(n):
    """[(name, whether it's a wall, where on its sheet, {(x, y): colour})]"""
    o = []; f = floors()
    for i, k in enumerate(SHEETS[n - 1][0]):
        g = noise(k, .05); o.append((k, True, where(i), {(x, y): g(WALLS[k](x, y)) for y in range(FLOOR) for x in range(W)}))
    for i, k in enumerate(SHEETS[n - 1][1]):
        g = noise(k, .05); o.append((k, False, where(6 + i), {(x, y): g(f[k](*fine(x, y))) for y in range(FH) for x in range(FW) if fine(x, y)}))
    return o


def sheet_of(n, strip):
    st = reada(strip); page = [[BACK + (255,)] * 256 for _ in range(256)]
    for y in range(28):
        for x in range(256): page[y][x] = tuple(st[y][x % len(st[0])][:3]) + (255,)
    for _, _, (X, Y), p in pieces(n):
        for (x, y), c in p.items(): page[Y + y][X + x] = c + (255,)
    writea(HERE + "painted/insides %d guide.png" % n, page)


#How much of a painting shows, if not .65, and the rows of a wall that are as they were drawn.
WEIGHT = {"lit floor": .2, "tread plate": .4}
ASDRAWN = {"neon wall": range(12, 30)}

#What's been painted again: which take, "painted/insides <n> again <take>.png", and how much of it shows.
AGAIN = {"painted plaster": (2, .28), "wall panelling": (2, .3), "wall tiles": (1, .35), "bare concrete wall": (2, .4), "steel partition": (2, .65), "inside door": (2, .8),
         "floor tile": (1, .5), "kitchen lino": (1, .5), "glazed partition": (1, .65)}


def steel(c):
    """Rust as steel that's as light; paint that's meant to be bright is left."""
    if c[0] - c[2] <= 16 or c[0] <= c[1] or max(c) > 150: return c
    l = c[0] * .3 + c[1] * .59 + c[2] * .11
    return tuple(int(l * k) for k in (.92, 1.02, 1.03))


def unlit(c):
    """Orange paint made yellow enough not to be a lit window's light (IsWindowLight), or it goes dark when the lights do."""
    if c[0] < 118 or c[0] - c[2] < 62 or c[0] - c[1] < 23: return tuple(c[:3])
    return (c[0], c[0] - 21, c[2])


def finish(n):
    f = HERE + "painted/insides %d painted.png" % n
    r = reada(f) if os.path.exists(f) else None
    os.makedirs(PIC + "Insides", exist_ok=True)
    for k, wall, (X, Y), p in pieces(n):
        w, h = (W, H) if wall else (FW, FH)
        q = reada(HERE + "painted/insides %d again %d.png" % (n, AGAIN[k][0])) if k in AGAIN else r
        much = AGAIN[k][1] if k in AGAIN else WEIGHT.get(k, .65)

        def at(x, y):
            c = p[x, y]
            if not q: return c
            #The edges are as they were drawn, so that one game cell's meet the next's.
            if wall: e = min(x, W - 1 - x) / 4
            else: u, v = fine(x, y); e = min(u, v, 8 - u, 8 - v) / .8
            if k == "inside door": e = min(x - 9, 30 - x)      #Only the door itself.
            t = much * max(0, min(1, e)) * (y not in ASDRAWN.get(k, ()))
            return tuple(int(a * t + b * (1 - t)) for a, b in zip(steel(q[Y + y][X + x][:3]) if k in AGAIN else q[Y + y][X + x][:3], c))
        o = [[(0, 0, 0, 255)] * w for _ in range(h)]
        for y in range(h):
            for x in range(w):
                u = (x, min(y, FLOOR - 1)) if wall else ((x, y) if (x, y) in p else ((x + FW // 2) % FW, (y + FH // 2) % FH))
                o[y][x] = (tuple(at(*u)[:3]) if k in ASDRAWN else unlit(at(*u))) + (255,)
        writea(PIC + ("Insides/" if wall else "Grounds/") + k + ".png", o)


if __name__ == "__main__":
    if sys.argv[1] == "finish":
        for n in range(1, len(SHEETS) + 1): finish(n)
        print("done")
    else: sheet_of(int(sys.argv[2]), sys.argv[3])
