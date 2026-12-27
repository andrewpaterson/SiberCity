# grass.py : Pictures/Grounds/"<name> slab.png", 3 by 3 game cells of grass each: lush, patchy where the air's poor, and dry.  What's
#            different from place to place fades out towards a slab's edges and no tuft crosses one, so any can be laid beside any other,
#            mirrored or not.
import os, sys, math, random
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path.insert(0, HERE)
from png import writea
W, H = 240, 120
EARTH = (52, 48, 42)


def field(seed, size):
    """Smooth noise over the slab, 0 to 1, from places size apart."""
    r = random.Random(seed); n = int(3 / size) + 3; g = [[r.random() for _ in range(n)] for _ in range(n)]
    def f(x, y):
        a, b = x / size, y / size; i, j = int(a), int(b); u, v = a - i, b - j; u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
        return (g[j][i] * (1 - u) + g[j][i + 1] * u) * (1 - v) + (g[j + 1][i] * (1 - u) + g[j + 1][i + 1] * u) * v
    return f


def slab(seed, col, bare, tufts, flowers=()):
    """bare: how much of it is earth."""
    r = random.Random(seed); big, small, fine = field(seed, .9), field(seed + 1, .3), field(seed + 2, .1)
    o = [[(0, 0, 0, 0)] * W for _ in range(H)]; at = {}
    for y in range(H):
        for x in range(W):
            a, b = (x + .5 - W / 2) / 40, (y + .5) / 20; u, v = (a + b) / 2, (b - a) / 2
            #The corners have what's laid next to it: the same as its own nearest.
            u, v = min(2.999, max(0, u)), min(2.999, max(0, v)); edge = min(1, min(u, v, 3 - u, 3 - v) / .45)
            k = .9 + (.24 * (small(u, v) - .5) + .3 * (big(u, v) - .5)) * edge + .16 * (r.random() - .5)
            c = col; e = big(v, u) * .7 + small(v, u) * .3 + .12 * (fine(u, v) - .5)
            if edge > .25 and e < bare * edge: c = EARTH if e < bare * edge - .05 else tuple((p + q) // 2 for p, q in zip(col, EARTH))
            o[y][x] = tuple(max(0, min(255, int(p * k))) for p in c) + (255,); at[x, y] = (u, v, edge, c is col)
    for _ in range(tufts):
        x, y = r.randrange(4, W - 4), r.randrange(6, H - 3); u, v, edge, green = at[x, y]
        if abs(x + .5 - W / 2) / 40 + abs(y - H / 2) / 20 > 2.8 or (not green and r.random() < .7): continue
        k = r.choice((1.25, 1.4, 1.6, .62, .7)); t = tuple(min(255, int(p * k)) for p in col) + (255,)
        for d in range(r.choice((2, 3, 3, 4))): o[y - d][x + (1 if d > 2 else 0)] = t
        if r.random() < .5: o[y][x + 1] = o[y - 1][x + 1] = t
    for c in flowers:
        for _ in range(16):
            x, y = r.randrange(20, W - 20), r.randrange(12, H - 12)
            if abs(x - W / 2) / 40 + abs(y - H / 2) / 20 < 2.6: o[y][x] = c + (255,)
    return o


if __name__ == "__main__":
    for name, a in {"grass": (1, (36, 66, 50), .0, 620), "flowered grass": (2, (37, 68, 50), .0, 620, ((150, 150, 120), (170, 130, 70))), "patchy grass": (3, (46, 64, 46), .42, 520),
                    "worn patchy grass": (4, (48, 62, 45), .52, 460), "dry grass": (5, (68, 66, 44), .36, 520), "worn dry grass": (6, (66, 62, 44), .5, 420)}.items():
        writea(HERE + "../../Pictures/Grounds/%s slab.png" % name, slab(*a))
