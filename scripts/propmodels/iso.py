# iso.py: small solid models of props, in fine cells, seen as the city shows them.  x east, y south, z up; a prop's front is
# to its south.  A model is a list of solids; from it come the prop's fine cells and its picture in each of its turns.
import math, sys
LINE = (9, 12, 15)


def mul(c, k): return tuple(max(0, min(255, int(v * k + .5))) for v in c[:3])


class Solid:
    """col is a colour or f(point, normal) giving one, or None where it's open.  keep: lit, and never painted over."""
    def __init__(s, col, fk=None, keep=False, rot=None):
        s.col, s.fk, s.keep, s.rot = col, fk, keep, rot

    def turn(s, p, back=False, vector=False):
        if not s.rot: return p
        a, cx, cy = s.rot
        a = math.radians(-a if not back else a)
        x, y = (p[0], p[1]) if vector else (p[0] - cx, p[1] - cy)
        q = (x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a), p[2])
        return q if vector else (q[0] + cx, q[1] + cy, q[2])

    def cast(s, o, d):
        """The highest t where o + t d meets it: t, point, normal, colour."""
        best = None
        O, D = s.turn(o), s.turn(d, vector=True)
        for t, n in s.hits(O, D):
            if t is None or (best and t <= best[0]): continue
            p = tuple(O[i] + t * D[i] for i in range(3))
            c = s.col(p, n) if callable(s.col) else s.col
            if c is None: continue
            best = (t, s.turn(p, True), s.turn(n, True, True), c)
        return best

    def has(s, p): return s.inside(s.turn(p))


class Box(Solid):
    def __init__(s, x0, y0, z0, x1, y1, z1, col, fk=None, **k):
        super().__init__(col, fk, **k); s.b = ((x0, x1), (y0, y1), (z0, z1))

    def hits(s, o, d):
        lo, hi, ln, hn = -1e9, 1e9, None, None
        for i in range(3):
            a, b = s.b[i]
            if abs(d[i]) < 1e-9:
                if not a <= o[i] <= b: return []
                continue
            t0, t1 = (a - o[i]) / d[i], (b - o[i]) / d[i]
            n0, n1 = [0, 0, 0], [0, 0, 0]
            n0[i], n1[i] = -1, 1
            if t0 > t1: t0, t1, n0, n1 = t1, t0, n1, n0
            if t0 > lo: lo, ln = t0, n0
            if t1 < hi: hi, hn = t1, n1
        return [(hi, tuple(hn)), (lo, tuple(ln))] if lo <= hi else []

    def inside(s, p): return all(a <= p[i] <= b for i, (a, b) in enumerate(s.b))


class Cyl(Solid):
    """Along axis 0, 1 or 2 from a to b; c the middle in the other two; r may be (r at a, r at b)."""
    def __init__(s, axis, c, r, a, b, col, fk=None, **k):
        super().__init__(col, fk, **k)
        s.x, s.c, s.a, s.b = axis, c, a, b
        s.r = r if isinstance(r, tuple) else (r, r)
        s.o = [i for i in range(3) if i != axis]

    def hits(s, o, d):
        i, j, k = s.o[0], s.o[1], s.x
        m = (s.r[1] - s.r[0]) / (s.b - s.a)
        q = s.r[0] + m * (o[k] - s.a)
        A = d[i] ** 2 + d[j] ** 2 - (m * d[k]) ** 2
        ox, oy = o[i] - s.c[0], o[j] - s.c[1]
        B = 2 * (ox * d[i] + oy * d[j] - q * m * d[k]); C = ox * ox + oy * oy - q * q
        out = []
        e = B * B - 4 * A * C
        if e >= 0 and abs(A) > 1e-9:
            for g in (1, -1):
                t = (-B + g * math.sqrt(e)) / (2 * A)
                if s.a <= o[k] + t * d[k] <= s.b:
                    r = s.r[0] + m * (o[k] + t * d[k] - s.a)
                    if r > 0:
                        n = [0, 0, 0]; n[i] = (ox + t * d[i]) / r; n[j] = (oy + t * d[j]) / r; n[k] = -m
                        out.append((t, tuple(n)))
        for z, r, g in ((s.b, s.r[1], 1), (s.a, s.r[0], -1)):
            if abs(d[k]) > 1e-9:
                t = (z - o[k]) / d[k]
                if (ox + t * d[i]) ** 2 + (oy + t * d[j]) ** 2 <= r * r:
                    n = [0, 0, 0]; n[k] = g; out.append((t, tuple(n)))
        return out

    def inside(s, p):
        if not s.a <= p[s.x] <= s.b: return False
        r = s.r[0] + (s.r[1] - s.r[0]) * (p[s.x] - s.a) / (s.b - s.a)
        return math.hypot(p[s.o[0]] - s.c[0], p[s.o[1]] - s.c[1]) <= r


class Ball(Solid):
    """A sphere, or the cap of it that's within deg of the way ax: a dome or a dish."""
    def __init__(s, c, r, col, fk=None, ax=None, deg=180, **k):
        super().__init__(col, fk, **k); s.c, s.r, s.deg = c, r, deg
        n = math.sqrt(sum(v * v for v in ax)) if ax else 1
        s.ax = tuple(v / n for v in ax) if ax else None
        s.cos = math.cos(math.radians(deg))

    def cap(s, p): return s.ax is None or sum((p[i] - s.c[i]) * s.ax[i] for i in range(3)) >= s.cos * s.r - 1e-6

    def hits(s, o, d):
        q = [o[i] - s.c[i] for i in range(3)]
        A = sum(v * v for v in d); B = 2 * sum(q[i] * d[i] for i in range(3)); C = sum(v * v for v in q) - s.r ** 2
        e = B * B - 4 * A * C
        out = []
        if e >= 0:
            for g in (1, -1):
                t = (-B + g * math.sqrt(e)) / (2 * A)
                p = [o[i] + t * d[i] for i in range(3)]
                if s.cap(p):
                    n = [(p[i] - s.c[i]) / s.r for i in range(3)]
                    if sum(n[i] * d[i] for i in range(3)) < 0: n = [-v for v in n]
                    out.append((t, tuple(n)))
        return out

    def inside(s, p):
        r = math.dist(p, s.c)
        if s.ax is None: return r <= s.r
        return abs(r - s.r) < .45 and s.cap(p)


class Quad(Solid):
    """The parallelogram from a with edges to b and c.  col may be f(u, v), in fine cells along each edge."""
    def __init__(s, a, b, c, col, fk=None, **k):
        super().__init__(col, fk, **k)
        s.a = a; s.u = [b[i] - a[i] for i in range(3)]; s.v = [c[i] - a[i] for i in range(3)]
        u, v = s.u, s.v
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        l = math.sqrt(sum(q * q for q in n)); s.n = tuple(q / l for q in n)
        s.uu, s.vv, s.uv = (sum(p * q for p, q in zip(i, j)) for i, j in ((u, u), (v, v), (u, v)))
        s.tex = col if callable(col) else None
        if s.tex: s.col = lambda p, n: s.tex(*[q * math.sqrt(l) for q, l in zip(s.where(p), (s.uu, s.vv))])

    def where(s, p):
        q = [p[i] - s.a[i] for i in range(3)]
        x, y = sum(i * j for i, j in zip(q, s.u)), sum(i * j for i, j in zip(q, s.v))
        k = s.uu * s.vv - s.uv ** 2
        return (x * s.vv - y * s.uv) / k, (y * s.uu - x * s.uv) / k

    def hits(s, o, d):
        k = sum(s.n[i] * d[i] for i in range(3))
        if abs(k) < 1e-9: return []
        t = sum(s.n[i] * (s.a[i] - o[i]) for i in range(3)) / k
        a, b = s.where([o[i] + t * d[i] for i in range(3)])
        return [(t, s.n if k > 0 else tuple(-v for v in s.n))] if 0 <= a <= 1 and 0 <= b <= 1 else []

    def inside(s, p):
        if abs(sum(s.n[i] * (p[i] - s.a[i]) for i in range(3))) > .4: return False
        a, b = s.where(p)
        return 0 <= a <= 1 and 0 <= b <= 1


class Wire(Solid):
    """A line a pixel or two thick, drawn on the picture; col is lit the same everywhere.  thin: it makes no fine cells."""
    def __init__(s, a, b, col, fk=None, wide=1, thin=False, **k):
        super().__init__(col, fk, **k); s.p, s.q, s.wide, s.thin = a, b, wide, thin

    def hits(s, o, d): return []

    def ends(s): return s.turn(s.p, True), s.turn(s.q, True)

    def inside(s, p): return False


def ring(c, r, col, fk=None, n=16, **k):
    """A circle of wires, level."""
    P = [(c[0] + r * math.cos(i * 2 * math.pi / n), c[1] + r * math.sin(i * 2 * math.pi / n), c[2]) for i in range(n + 1)]
    return [Wire(a, b, col, fk, **k) for a, b in zip(P, P[1:])]


class Prop:
    """w by d game cells, up to 22 fine cells high.  names: of its game cells, row by row from the north west."""
    def __init__(s, name, solids, w=1, d=1, sides=4, lit=False):
        s.name, s.w, s.d, s.sides = name, w, d, sides
        flat = lambda l: [q for i in l for q in (flat(i) if isinstance(i, list) else [i])]
        s.solids = flat(solids)
        s.cast = [q for q in s.solids if not isinstance(q, Wire)]

    def parts(s):
        if s.w * s.d == 1: return [s.name]
        return ["%s %s" % (s.name, n) for n in ("one", "two", "three", "four", "five", "six")[:s.w * s.d]]

    def cells(s):
        """{(x, y, z): kind} of its fine cells."""
        o = {}
        filled = [q for q in s.solids if q.fk and not isinstance(q, Wire)]
        N = (1 / 6, .5, 5 / 6)
        for z in range(0, 22):
            for y in range(8 * s.d):
                for x in range(8 * s.w):
                    n = {}
                    for i in N:
                        for j in N:
                            for k in N:
                                for q in filled:
                                    if q.has((x + i, y + j, z + k)): n[q.fk] = n.get(q.fk, 0) + 1
                    if n and sum(n.values()) >= 9: o[x, y, z] = max(n, key=n.get)
        for q in s.solids:
            if isinstance(q, Wire) and q.fk and not q.thin:
                a, b = q.ends()
                l = max(1, int(math.dist(a, b) * 3))
                for i in range(l):
                    p = tuple(int(math.floor(a[k] + (b[k] - a[k]) * (i + .5) / l)) for k in range(3))
                    if 0 <= p[0] < 8 * s.w and 0 <= p[1] < 8 * s.d and 0 <= p[2] < 22: o.setdefault(p, q.fk)
        return o


def bright(n):
    x, y, z = max(n[0], 0) ** 2, max(n[1], 0) ** 2, max(n[2], 0) ** 2
    k = x + y + z
    return (x * .58 + y * .78 + z) / k if k else .55


def north(t, p, W, D):
    """From the picture's own cells of turn t to the model's, W by D fine cells."""
    x, y, z = p
    return ((x, y, z), (y, D - x, z), (W - x, D - y, z), (W - y, x, z))[t]


def turned(t, p, W, D):
    x, y, z = p
    return ((x, y, z), (D - y, x, z), (W - x, D - y, z), (y, W - x, z))[t]


def tvec(t, n):
    x, y, z = n
    return ((x, y, z), (-y, x, z), (-x, -y, z), (y, -x, z))[t]


def shoot(prop, t, sx, sy):
    """What's at a screen place, from the turned prop's north west corner on the ground: t along the sight, point, normal, colour, solid."""
    W, D = 8 * prop.w, 8 * prop.d
    dd, e = sx / 5, sy / 2.5
    o = north(t, ((e + dd) / 2, (e - dd) / 2, 0), W, D)
    q = north(t, (1.2, 1.2, 1), 0, 0)
    best = None
    for s in prop.cast:
        h = s.cast(o, q)
        if h and (best is None or h[0] > best[0]): best = h + (s,)
    return best


def view(prop, t):
    """{(px, py): (colour, point, normal, solid)}, px and py whole pixels from the turned prop's north west corner on the ground."""
    W, D = 8 * prop.w, 8 * prop.d
    TW, TD = (W, D) if t % 2 == 0 else (D, W)
    o, dep = {}, {}
    for y in range(-22 * 6 - 6, int((TW + TD) * 2.5) + 6):
        for x in range(-TD * 5 - 14, TW * 5 + 14):
            h = shoot(prop, t, x + .5, y + .5)
            if h:
                k = max(.95, bright(tvec(t, h[2]))) if h[4].keep else bright(tvec(t, h[2]))
                o[x, y] = (mul(h[3], k), h[1], h[2], h[4]); dep[x, y] = h[0]
    for s in prop.solids:
        if not isinstance(s, Wire): continue
        a, b = (turned(t, p, W, D) for p in s.ends())
        P, Q = (((p[0] - p[1]) * 5, (p[0] + p[1]) * 2.5 - p[2] * 6) for p in (a, b))
        n = max(1, int(max(abs(Q[0] - P[0]), abs(Q[1] - P[1])) + .5))
        for i in range(n):
            k = (i + .5) / n
            z = a[2] + (b[2] - a[2]) * k
            for w in range(s.wide):
                p = int(math.floor(P[0] + (Q[0] - P[0]) * k)) + w, int(math.floor(P[1] + (Q[1] - P[1]) * k))
                if dep.get(p, -1e9) <= z + .12:
                    m = tuple(s.p[j] + (s.q[j] - s.p[j]) * k for j in range(3))
                    o[p] = (s.col, s.turn(m, True), (0, 0, 1), s); dep[p] = z
    return o
