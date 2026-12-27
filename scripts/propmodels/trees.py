# The city's trees, each grown from a seed: a trunk that forks into branches, with leaves in clumps at their ends.  A tree's
# stages are the same one losing its leaves, so that a dying oak is still an oak.
import random
from iso import *

STAGES = ("lush", "well", "thin", "dying", "dead")
#For each kind: how high its trunk is before it forks and how thick, how many forks and how far they lean, how long a branch
#is and how much of that the next has, how big a clump is and how flat, its bark, its leaves, and those when it's dying.
KINDS = {
    "plane":  dict(bole=6.4, thick=.85, forks=4, lean=.62, long=4.6, less=.66, deep=3, clump=2.5, flat=.8, bark=(86, 88, 80), leaf=(62, 104, 74), sick=(132, 104, 58), high=20.5, wide=7.4),
    "poplar": dict(bole=3.0, thick=.6, forks=3, lean=.16, long=6.6, less=.76, deep=3, clump=1.7, flat=1.3, bark=(92, 98, 92), leaf=(66, 112, 86), sick=(140, 122, 62), high=21.5, wide=3.4),
    "willow": dict(bole=5.6, thick=.95, forks=5, lean=.8, long=4.4, less=.6, deep=2, clump=2.1, flat=.8, bark=(72, 70, 60), leaf=(88, 122, 78), sick=(136, 118, 66), high=17.5, wide=7.4),
    "pine":   dict(bole=20.0, thick=.6, forks=0, lean=0, long=0, less=0, deep=0, clump=0, flat=0, bark=(80, 62, 52), leaf=(40, 84, 74), sick=(122, 78, 52), high=21.8, wide=5.4),
    "birch":  dict(bole=6.8, thick=.5, forks=4, lean=.45, long=4.6, less=.7, deep=3, clump=1.7, flat=1, bark=(170, 178, 170), leaf=(104, 138, 82), sick=(158, 132, 62), high=20.5, wide=5.4),
    "oak":    dict(bole=4.0, thick=1.3, forks=5, lean=.95, long=4.6, less=.7, deep=3, clump=2.5, flat=.72, bark=(64, 60, 54), leaf=(54, 88, 62), sick=(120, 84, 50), high=17.0, wide=7.6),
    "ginkgo": dict(bole=6.0, thick=.6, forks=4, lean=.45, long=4.2, less=.7, deep=3, clump=1.9, flat=.95, bark=(88, 86, 78), leaf=(206, 166, 66), sick=(142, 108, 52), high=20.0, wide=5.4),
    "cherry": dict(bole=4.4, thick=.7, forks=5, lean=.78, long=4.2, less=.68, deep=3, clump=2.0, flat=.75, bark=(66, 52, 54), leaf=(212, 126, 160), sick=(134, 92, 84), high=15.5, wide=7.2),
}


def dice(*a):
    """The same number from 0 to 1 for the same place."""
    n = 0
    for q in a: n = (n * 73856093 ^ (int(math.floor(q)) * 19349663 + 83492791)) & 0xffffffff
    n = (n ^ n >> 13) * 1274126177 & 0xffffffff
    return ((n ^ n >> 16) & 0xffff) / 65536


def blend(a, b, k): return tuple(int(p + (q - p) * k) for p, q in zip(a, b))


SEEN = (.56, .56, .61)      #The way to the viewer.


class Clump(Ball):
    """Leaves, open here and there and most of all at the edge.  They're lit as the whole crown is, more than as they are themselves, or
    they'd look like grapes."""
    def __init__(s, c, r, col, hole, seed, crown):
        super().__init__(c, r, None, "FK_Leaves"); s.leaf, s.hole, s.seed, s.crown = col, hole, seed, crown; s.col = s.colour

    def hits(s, o, d):
        out = []
        for t, n in super().hits(o, d):
            p = [o[i] + t * d[i] for i in range(3)]; w = [(p[i] - s.crown[i]) * (1, 1, 1.4)[i] for i in range(3)]; l = math.sqrt(sum(v * v for v in w)) or 1
            m = [.4 * n[i] + .6 * w[i] / l for i in range(3)]; l = math.sqrt(sum(v * v for v in m)) or 1
            out.append((t, tuple(v / l for v in m)))
        return out

    def colour(s, p, n):
        edge = sum((p[i] - s.c[i]) / s.r * SEEN[i] for i in range(3))
        if dice(p[0] * 2.7, p[1] * 2.7, p[2] * 3, s.seed) < s.hole + max(0, .5 - edge) * .95: return None
        b = dice(p[0] * 2.7 + 40, p[1] * 2.7, p[2] * 3, s.seed)
        k = (.6, .78, .95, 1.1, 1.38)[int(b * 5)] * (.86 + .26 * max(-.8, n[2]))
        return mul(blend(s.leaf, (212, 220, 150), .16) if b > .9 else s.leaf, k)


def barked(col, seed):
    def f(p, n):
        k = dice(p[0] * 2.2 + p[1] * 2.2, p[2] * 1.1, seed)
        return mul(col, .66 if k < .28 else 1.24 if k > .86 else 1)
    return f


def birched(col, seed): return lambda p, n: (40, 42, 42) if dice((p[0] - p[1]) * 1.6, p[2] * 2.4, seed) < .2 else col


def limb(a, b, r0, r1, col, seen=True):
    """A branch, or a length of trunk: round and solid if it's thick enough to be."""
    if max(r0, r1) < .3: return [Wire(a, b, mul(col((0, 0, 0), (1, 0, 0)) if callable(col) else col, .95), "FK_TreeTrunk", wide=2 if r0 > .17 else 1)]
    l = math.dist(a, b); n = max(2, int(l / (max(r1, .28) * .55)))
    if a[2] < .1: return [Cyl(2, (a[0], a[1]), (r0 * 1.35, r0), 0, .9, col, "FK_TreeTrunk"), limb((a[0], a[1], .7), b, r0, r1, col)]
    return [Ball(tuple(p + (q - p) * i / n for p, q in zip(a, b)), r0 + (r1 - r0) * i / n, col, "FK_TreeTrunk") for i in range(n + 1)]


def grow(kind, seed):
    """Its limbs, [from, to, thick at each, how deep], and where its leaves are, [middle, size]."""
    k = KINDS[kind]; r = random.Random(kind + str(seed)); L, C = [], []
    m = 8.0
    if kind == "pine":
        L.append(((m, m, 0), (m + r.uniform(-.4, .4), m + r.uniform(-.4, .4), k["high"] - .6), k["thick"], .12, 0))
        return L, C
    x, y, z = m + r.uniform(-.5, .5), m + r.uniform(-.5, .5), 0
    n = 3; q = (x, y, z)
    for i in range(n):
        b = (q[0] + r.uniform(-.5, .5) * k["lean"], q[1] + r.uniform(-.5, .5) * k["lean"], k["bole"] * (i + 1) / n)
        L.append((q, b, k["thick"] * (1.25 - .16 * i), k["thick"] * (1.25 - .16 * (i + 1)), 0)); q = b

    def fork(at, way, long, thick, deep):
        forks = k["forks"] if deep == 1 else r.choice((2, 2, 3))
        turn = r.uniform(0, 6.28)
        for i in range(forks):
            a = turn + 6.28 * i / forks + r.uniform(-.35, .35); s = k["lean"] * r.uniform(.7, 1.25)
            d = [way[0] + math.cos(a) * s, way[1] + math.sin(a) * s, way[2] * (1 if deep == 1 else .8) + .1]
            l = math.sqrt(sum(v * v for v in d)); d = [v / l for v in d]; w = long * r.uniform(.75, 1.15)
            b = [at[j] + d[j] * w for j in range(3)]
            b[2] = min(b[2], k["high"] - k["clump"] * .7)
            h = math.hypot(b[0] - m, b[1] - m); most = k["wide"] - k["clump"] * .55
            if h > most: b[0], b[1] = m + (b[0] - m) * most / h, m + (b[1] - m) * most / h
            b = tuple(b); L.append((at, b, thick, thick * .6, deep))
            if deep < k["deep"]: fork(b, d, long * k["less"], thick * .62, deep + 1)
            if deep >= k["deep"] - 1: C.append((b, k["clump"] * r.uniform(.75, 1.15)))
    fork(q, (0, 0, 1), k["long"], k["thick"] * .62, 1)
    if kind != "poplar": C.append(((m, m, min(k["high"] - k["clump"] * 1.4, max(c[0][2] for c in C))), k["clump"] * 1.15))
    return L, C


def tree(kind, stage, seed=1):
    k = KINDS[kind]; s = STAGES.index(stage); L, C = grow(kind, seed); r = random.Random(kind + stage + str(seed)); o = []
    bark = (birched if kind == "birch" else barked)(blend(k["bark"], (70, 66, 60), (0, 0, .15, .4, .65)[s]), seed)
    leaf = blend(k["leaf"], k["sick"], (0, .1, .42, .95, 1)[s]); keep = (1, .92, .58, .24, 0)[s]; hole = (.03, .07, .17, .3, 1)[s]; size = (1.06, .96, .82, .72, 0)[s]
    crown = (8, 8, sum(c[0][2] for c in C) / len(C) - 1.5) if C else (8, 8, 8)
    if kind == "pine":
        top = k["high"]
        (a, b, r0, r1, d), = L
        if s == 4: b = tuple(p + (q - p) * .62 for p, q in zip(a, b)); r1 = .34
        o += limb(a, b, r0, r1, bark)
        z = 4.2 + r.random()
        while z < (b[2] - .4):
            out = k["wide"] * (1 - (z - 3) / (top - 2.4)) ** .85; n = max(4, int(out * 2.1))
            for i in range(n):
                t = i / n * 6.283 + z * 1.7; q = out * r.uniform(.78, 1.05); x, y = 8 + math.cos(t) * q, 8 + math.sin(t) * q
                if s == 4 or r.random() > keep + .12:
                    if s > 1 and r.random() < .7: o.append(Wire((8, 8, z + .5), (8 + (x - 8) * .8, 8 + (y - 8) * .8, z - .3), mul(k["bark"], .8), "FK_TreeTrunk"))
                    continue
                for j in range(1, 4):
                    f = j / 3.2; o.append(Clump((8 + (x - 8) * f, 8 + (y - 8) * f, z + .5 - f * 1.5), (1.15 - .2 * j) * size + .15, mul(leaf, .84 + .12 * j), hole + .06, seed + int(z), (8, 8, z - 2)))
            z += 1.75
        if s < 3: o.append(Clump((8, 8, top - .9), .6, mul(leaf, 1.2), hole, seed, (8, 8, top - 2)))
        return o
    broken = r.uniform(.35, .7)
    for a, b, r0, r1, d in L:
        if s == 4 and d >= 2 and r.random() < .55: continue
        if s == 4 and d == 1 and r.random() < .4: b = tuple(p + (q - p) * broken for p, q in zip(a, b)); r1 = r0 * .85
        if s == 3 and d == k["deep"] and r.random() < .25: continue
        o += limb(a, b, r0, r1, bark)
        if s >= 3 and d >= k["deep"] - 1:      #Twigs that leaves would hide.
            for i in range(2 if s == 3 else 1):
                e = tuple(q + r.uniform(-1.3, 1.3) for q in b); e = (min(15.4, max(.6, e[0])), min(15.4, max(.6, e[1])), min(21.5, b[2] + r.uniform(.1, 1.6)))
                o.append(Wire(b, e, mul(k["bark"], .8), "FK_TreeTrunk"))
    for i, (c, w) in enumerate(C):
        if r.random() > keep: continue
        w *= size
        for j in range(6):      #Several together aren't as round as one, and the lowest are the darkest.
            t, u = r.uniform(0, 6.283), r.uniform(.25, .85) * w; up = r.uniform(-.55, .6)
            q = (min(15.2, max(.8, c[0] + math.cos(t) * u)), min(15.2, max(.8, c[1] + math.sin(t) * u)), c[2] + up * w * k["flat"])
            o.append(Clump(q, w * r.uniform(.36, .6), mul(leaf, .94 + up * .3), hole, seed + i * 7 + j, crown))
        if kind == "willow":    #Leaves that hang.
            for j in range(9):
                t = r.uniform(0, 6.283); x, y = c[0] + math.cos(t) * w * .85, c[1] + math.sin(t) * w * .85
                if not (.5 < x < 15.5 and .5 < y < 15.5): continue
                z = c[2] + r.uniform(-.6, .3); low = max(1.8, z - r.uniform(3.5, 8) * (1 if s < 2 else .7))
                while z > low:
                    o.append(Wire((x, y, z), (x + r.uniform(-.2, .2), y + r.uniform(-.2, .2), z - .8), mul(leaf, r.choice((.7, .9, 1.1, 1.3))), "FK_Leaves", wide=r.choice((1, 2)))); z -= .8
    if s == 0 and kind in ("cherry", "ginkgo"):       #What's fallen.
        for i in range(26):
            t, q = r.uniform(0, 6.283), r.uniform(1.5, 7.3); o.append(Wire((8 + math.cos(t) * q, 8 + math.sin(t) * q, .1), (8.2 + math.cos(t) * q, 8 + math.sin(t) * q, .1), mul(leaf, r.uniform(.6, .95)), None, thin=True))
    if s >= 3: o += [Cyl(2, (8 + r.uniform(-2, 2), 8 + r.uniform(-2, 2)), .22, 0, .3, mul(leaf, .8), None) for i in range(6)]
    return o


def stump(seed=1):
    r = random.Random(seed)
    top = lambda p, n: (118, 104, 82) if n[2] > .5 and int(math.hypot(p[0] - 4, p[1] - 4) * 3) % 2 else (92, 80, 64) if n[2] > .5 else barked((66, 62, 56), 3)(p, n)
    return [Cyl(2, (4, 4), (1.7, 1.25), 0, 1.9, top, "FK_TreeTrunk"), [limb((4, 4, .5), (4 + math.cos(a) * 2.8, 4 + math.sin(a) * 2.8, .1), .55, .3, barked((60, 58, 52), 4)) for a in (.4, 1.9, 3.3, 4.9)],
            Quad((4.2, 3.4, 1.9), (5.2, 3.9, 1.9), (4.3, 3.3, 3.2), (104, 92, 72)), [Ball((5.2 + i * .5, 5.4, .5 + i * .4), .4, (128, 104, 74)) for i in range(2)]]


def sapling(stage):
    r = random.Random(5); s = STAGES.index(stage); o = limb((4, 4, 0), (4.2, 3.9, 6.6), .24, .16, (92, 88, 78)); leaf = blend((74, 122, 84), (136, 106, 60), (0, 0, .4, 1, 1)[s])
    o += [Wire((2.6, 4, 0), (2.6, 4, 5), (92, 110, 106), "FK_Pole", wide=2), Wire((2.6, 4, 4.4), (4.1, 4, 4.4), (40, 46, 48), thin=True)]
    for i in range((0, 11, 8, 4, 0)[s]):
        q = (4 + r.uniform(-1.5, 1.5), 4 + r.uniform(-1.5, 1.5), 5.6 + r.uniform(0, 3.6))
        o += [Wire((4.1, 4, 5 + i * .15), q, (84, 78, 68), thin=True), Clump(q, r.uniform(.7, 1.05), leaf, .1, i, (4, 4, 6))]
    if s == 4: o += [Wire((4.1, 4, 5 + i * .5), (4 + r.uniform(-1.6, 1.6), 4 + r.uniform(-1.6, 1.6), 6.4 + i * .5), (78, 72, 64), thin=True) for i in range(5)]
    return o


def shrub(stage, seed=1, bloom=None):
    r = random.Random(seed); s = STAGES.index(stage); leaf = blend((60, 104, 74), (124, 96, 58), (0, 0, .35, .9, 1)[s]); o = []
    for i in range((12, 11, 8, 5, 0)[s]):
        a, q = r.uniform(0, 6.283), r.uniform(.2, 2.3); w = r.uniform(.9, 1.5); c = (4 + math.cos(a) * q, 4 + math.sin(a) * q, w * .8 + r.uniform(0, 1.8))
        o.append(Clump(c, w, mul(leaf, r.uniform(.8, 1.2)), .04 + .06 * s, seed + i, (4, 4, .5)))
        if bloom and s < 2: o += [Ball((c[0] + r.uniform(-.8, .8), c[1] + r.uniform(-.5, 1), c[2] + w * .8), .24, bloom) for _ in range(3)]
    o += [Wire((4, 4, 0), (4 + r.uniform(-2.4, 2.4), 4 + r.uniform(-2.4, 2.4), r.uniform(2, 4)), (74, 68, 60), thin=True) for i in range(4 + 3 * s)]
    if s >= 3: o.append(Cyl(2, (4, 4), .5, 0, .6, (74, 68, 60), "FK_TreeTrunk"))
    return o


def rough(kind, stage):
    """What grows round the foot of it, in each of its four game cells: there's nothing of a prop in one with no fine cells."""
    s = STAGES.index(stage); c = ((62, 98, 70), (62, 96, 68), (92, 96, 62), (104, 90, 60), (84, 78, 64))[s]; r = random.Random(kind + stage)
    return [[Wire((x, y, 0), (x + r.uniform(-.5, .5), y + r.uniform(-.5, .5), r.uniform(.7, 1.5)), mul(c, r.uniform(.7, 1.2)), "FK_Weed") for x, y in ((q + r.uniform(-1, 1), w + r.uniform(-1, 1)) for _ in range(4))] for q in (4, 12) for w in (4, 12)]


def all_trees():
    P = [Prop("%s %s%s" % (k, s, "" if n == 1 else " %d" % n), [tree(k, s, n), rough(k, s)], 2, 2) for k in KINDS for n in ((1, 2) if k in ("plane", "oak", "birch") else (1,)) for s in STAGES]
    P += [Prop("tree stump", stump())] + [Prop("sapling " + s, sapling(s)) for s in ("well", "thin", "dead")]
    P += [Prop("shrub " + s, shrub(s)) for s in ("well", "thin", "dying")] + [Prop("shrub flowers", shrub("well", 3, (214, 150, 184)))]
    return P


def seen(name): return {k: q[0] for k, q in view({p.name: p for p in all_trees()}[name], 0).items()}


if __name__ == "__main__":      # trees.py out.png name... : how they look, side by side
    import sys, multiprocessing
    from png import writea
    names = sys.argv[2:]; P = {p.name: p for p in all_trees()}; S = [n for n in P if not names or any(n.startswith(q) for q in names)]
    page = [[(26, 34, 38, 255)] * (170 * min(5, len(S))) for _ in range(210 * ((len(S) + 4) // 5))]
    with multiprocessing.Pool(6) as pool: V = pool.map(seen, S, 1)
    for i, v in enumerate(V):
        x0 = min(a for a, b in v); y1 = max(b for a, b in v); w = max(a for a, b in v) - x0
        for (x, y), q in v.items():
            X, Y = i % 5 * 170 + 85 - w // 2 + x - x0, i // 5 * 210 + 200 + y - y1
            if 0 <= X < len(page[0]) and 0 <= Y < len(page): page[Y][X] = tuple(q) + (255,)
    writea(sys.argv[1], page)
