# The ground's slabs and the walls of cliffs and the canal, painted again over what they are now.
# features.py guides <strip.png> : "painted/feature <name> guide.png", each on a page of 256 by 256 to paint under a strip of the look.
# features.py finish             : Pictures/Grounds and Pictures/Facades, from "painted/feature <name> painted.png" (or "painted 2")
#                                  and the guides.  Which take, and how much of it shows, is in painted/features.json; 0 leaves it.
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path.insert(0, HERE)
from png import reada, writea
PIC = HERE + "../../Pictures/"
W = HERE + "painted/"
SW, SH = 240, 120           #A slab: three game cells either way.
SX, SY = 8, 92              #Where the one that's used is on its page, the others being what's round it.
CL, CT, CW = 8, 64, 40      #Where a sheet of walls starts, and how wide a piece is.
SLABS = ["stained yard", "rubble ground", "waste ground", "mended asphalt", "wet asphalt", "puddled asphalt", "crazed asphalt", "worn asphalt", "wet cobble",
         "patched roofing felt", "walked roof gravel", "steel roof", "shell roof", "oily water", "neon water", "grass", "patchy grass", "dry grass"]
CLIFFS = ["retaining walls", "rock faces", "canal walls"]


def inside(x, y):
    """How far inside the slab's diamond a pixel is, in fine cells, or less than 0 if it's outside."""
    dx, dy = (x + .5 - SW / 2) / 5, (y + .5) / 2.5
    u, v = (dy + dx) / 2, (dy - dx) / 2
    return min(u, v, 24 - u, 24 - v)


def home(x, y):
    """The pixel of the slab that shows at a place, as it's laid over and over."""
    for a in range(-3, 4):
        for b in range(-3, 4):
            p, q = x + (a - b) * SW // 2, y + (a + b) * SH // 2
            if 0 <= p < SW and 0 <= q < SH and inside(p, q) >= 0: return p, q
    return x % SW, y % SH


def page(strip):
    st = reada(strip)
    return [[tuple(st[y][x % len(st[0])][:3]) + (255,) if y < 28 else (24, 30, 34, 255) for x in range(256)] for y in range(256)]


def guides(strip):
    for n in SLABS:
        g = page(strip); s = reada(PIC + "Grounds/" + n + " slab.png")
        for y in range(34, 256):
            for x in range(256):
                p, q = home(x - SX, y - SY); g[y][x] = tuple(s[q][p][:3]) + (255,)
        writea(W + "feature %s guide.png" % n, g)
    for n in CLIFFS:
        g = reada(PIC + "Facades/" + n + ".png"); st = page(strip)
        for y in range(28): g[y] = st[y]
        writea(W + "feature %s guide.png" % n, g)
    print(len(SLABS) + len(CLIFFS), "guides")


def mixed(a, b, t): return tuple(int(i * t + j * (1 - t) + .5) for i, j in zip(a[:3], b[:3])) + (255,)


def finish():
    f = W + "features.json"
    C = json.load(open(f)) if os.path.exists(f) else {}
    for n in SLABS + CLIFFS:
        take, much = C.get(n, [1, .6])
        g = reada(W + "feature %s guide.png" % n)
        if take: r = reada(W + "feature %s painted%s.png" % (n, "" if take == 1 else " %d" % take))
        else: r = g
        if n in SLABS:
            #As it was at the edges, so that one meets the next.
            o = [[None] * SW for _ in range(SH)]
            old = reada(PIC + "Grounds/" + n + " slab.png")
            for y in range(SH):
                for x in range(SW):
                    p, q = home(x, y)
                    if inside(x, y) < 0 and n.split()[-1] in ("water", "grass"): o[y][x] = old[y][x]; continue      #Next to other slabs.
                    o[y][x] = mixed(r[SY + q][SX + p], g[SY + q][SX + p], much * max(0, min(1, inside(p, q) / 1.6)))
            writea(PIC + "Grounds/" + n + " slab.png", o)
        else:
            o = [row[:] for row in g]
            old = reada(PIC + "Facades/" + n + ".png")
            for y in range(CT): o[y] = old[y]
            for y in range(CT, 256):
                for x in range(CL, CL + 6 * CW):
                    u = (x - CL) % CW
                    if g[y][x][:3] != (0, 0, 0): o[y][x] = mixed(r[y][x], g[y][x], much * min(1, min(u, CW - 1 - u) / 4))
            writea(PIC + "Facades/" + n + ".png", o)
    print("done")


if __name__ == "__main__": finish() if sys.argv[1] == "finish" else guides(sys.argv[2])
