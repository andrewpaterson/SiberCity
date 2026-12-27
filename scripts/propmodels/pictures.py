# The new props' finished sheets, from the models' views and whatever of them has been painted.
# pictures.py sheets <tag> <strip.png> <names...> : guides to paint, "painted/<tag> <a, b...> guide.png", several things on each
#                                    under a strip of the look, and where each is.  Save what PixelLab makes of one beside
#                                    it as "<tag> <a> painted.png".  A name may end in the turns to paint, such as "roof hut:03".
# pictures.py finish [names...]    : Pictures/Props/<name> <hash>.png, painted where there's a painting.  MakeCity --paint makes
#                                    the guides those names come from.
# pictures.py turning              : Pictures/Turning, what turns twelve ways round.
import sys, os, re, glob, pickle, math, json
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path.insert(0, HERE)
from png import reada, writea
PIC = HERE + "../../Pictures/"
W = HERE + "painted/"
HUNG = ("posters", "posters torn", "graffiti one", "graffiti two", "awning round", "awning lit", "awning slats", "wall riser", "wall louvres", "wall machine", "wall lamp", "wall cradle",
        "wall ledge", "wall cornice", "wall buttress", "buttress foot", "wide pipe", "wide pipe foot", "warm pipe", "pipe run", "shop recess", "dead bowl", "dead words", "dead arrow", "dead blade words", "dead blade bars")
BACK = (24, 30, 34)
LETTERS = [a + b for a in ("", "a", "b", "c") for b in "abcdefghijklmnopqrstuvwxyz"]      #No capitals: Windows would take them for the small ones.


def is_hung(name): return name in HUNG or name.startswith("neon ") and name != "neon sculpture"


def kind_turned(c, t):
    """Cells of one game cell, turned."""
    return {((x, y), (7 - y, x), (7 - x, 7 - y), (y, 7 - x))[t] + (z,): f for (x, y, z), f in c.items()}


def places(p, t):
    """{part: its game cell in the turned thing}"""
    w, d = p["w"], p["d"]
    return {j * w + i: ((i, j), (d - 1 - j, i), (w - 1 - i, d - 1 - j), (j, w - 1 - i))[t] for j in range(d) for i in range(w)}


def layout(p, i):
    """The part's sheet as CPropPictures::PlanSheet has it: size, [(turn, x, y on the sheet, w, h, corner from the thing's own)]"""
    X, Y = i % p["w"] * 8, i // p["w"] * 8
    c = {(x - X, y - Y, z): f for (x, y, z), f in p["cells"].items() if X <= x < X + 8 and Y <= y < Y + 8}
    z0 = min(k[2] for k in c); h = max(k[2] for k in c) + 1 - z0
    x0, x1 = min(k[0] for k in c), max(k[0] for k in c) + 1; y0, y1 = min(k[1] for k in c), max(k[1] for k in c) + 1
    homes = ((x0, y0), (8 - y1, x0), (8 - x1, 8 - y1), (y0, 8 - x1))
    sizes = [(x1 - x0, y1 - y0), (y1 - y0, x1 - x0)] * 2
    seen, T = [], []
    for t in range(4):
        if is_hung(p["name"]) and t in (1, 2): continue
        if p["name"].startswith("neon upright ") and t != 0: continue      #Only up the corner that's seen.
        k = kind_turned(c, t); hx, hy = homes[t]
        k = {(x - hx, y - hy, z): f for (x, y, z), f in k.items()}
        if k in seen and not is_hung(p["name"]): continue
        seen.append(k)
        sx, sy = sizes[t]
        w, hh = (sx + sy) * 5 + 8, h * 6 + ((sx + sy) * 20 + 7) // 8 + 8 + 2
        gx, gy = places(p, t)[i]
        fx, fy = gx * 8 + hx, gy * 8 + hy
        T.append((t, w, hh, (fx - fy) * 5 - sy * 5 - 4, ((fx + fy) * 20 >> 3) - z0 * 6 - h * 6 - 8))
    rx, ry = max(a[1] for a in T), max(a[2] for a in T)
    n = min(len(T), 256 // rx)
    size = ((n * rx + 3) & ~3, ((len(T) + n - 1) // n * ry + 3) & ~3)
    return size, [(t, k % n * rx, k // n * ry, w, h, cx, cy) for k, (t, w, h, cx, cy) in enumerate(T)]


def outlined(v):
    """A view's colours with a dark edge."""
    o = {}
    for (x, y), q in v.items():
        c, part, keep, wire = q[0], q[1], q[2], q[5]
        if not keep and not wire and any((x + a, y + b) not in v for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))): c = tuple(int(k * .45 + 4) for k in c)
        o[x, y] = c
    return o


def bounds(v): return min(a for a, b in v), min(b for a, b in v), max(a for a, b in v) + 1, max(b for a, b in v) + 1


def load(): return {p["name"]: p for p in pickle.load(open(HERE + "props.pickle", "rb"))}


def paints(tag=""):
    """{(name, turn): {(x, y): colour}} of what's been painted.  What's been repainted is in REPAINTED too, and is the take better.json says, or none if that's 0."""
    o = {}
    better = json.load(open(W + "better.json")) if os.path.exists(W + "better.json") else {}
    for f in sorted(glob.glob(W + tag + "* where.json")):
        new = os.path.basename(f).startswith("again ")
        for take in (1, 2, 3):
            g = f.replace(" where.json", " painted.png" if take == 1 else " painted %d.png" % take)
            if not os.path.exists(g): continue
            r = None
            for name, t, X, Y, x0, y0, x1, y1 in json.load(open(f)):
                if new and better.get(name, 1) != take: continue
                if not new and (take > 1 or (name, t) in REPAINTED): continue
                r = r or reada(g)
                if new: REPAINTED.add((name, t))
                o[name, t] = {(x, y): r[Y + y - y0][X + x - x0][:3] for y in range(y0, y1) for x in range(x0, x1)}
                if name in CUT: CLEAR[name, t] = {(x, y) for y in range(y0, y1) for x in range(x0, x1) if r[Y + y - y0][X + x - x0][3] < 128}
    return o


REPAINTED = set()
#Those that have the outline they were painted with, and what was left clear round them.
CUT = {"glowing bonsai", "jellyfish column", "orchid case", "moss picture", "chrome figure", "neon sculpture", "brass rings", "big painting", "stone head", "samurai armour", "old swords", "grand piano", "crystal chandelier",
       "brass planetarium", "jewelled egg", "gold clock", "jade dragon", "porcelain vase", "silver tea set", "meteorite case"}
CLEAR = {}


def lum(c): return c[0] * .3 + c[1] * .59 + c[2] * .11


#How much of a painting shows over its model, if not .62, and what's left as it was modelled.
WEIGHT = {"big billboard": 1, "fish stall": .35, "dumpling bar": .45, "wall riser": .4, "food stall": .7, "noodle bar": .7, "newsstand": .7, "posters": .8, "radar dome": .4,
          "fridge": .3, "kitchen counter": .3, "kitchen sink": .3, "shower": .3, "lockers": .4, "bath": .3, "toilet": .3, "washing machine": .3, "cooker": .4, "long table": .3, "generator": .3, "television": .45, "television crate": .4, "home terminal": .5, "sleeping pods": .25, "boiler": .25,
          "safe": .15, "water cooler": .2, "rolling shelves": .4, "chiller": .4, "switch rack": .4, "cable frame": .35, "tube station": .4, "left desk": .3, "lifted floor": .35, "time clock": .3, "tapped cables": .3, "board table": .3, "pool terminal": .4,
          "treatment couch": .35, "song table": .25, "booth table": .25, "repair bench": .4, "table game": .4, "bath pool": .45, "stock pots": .4, "bar counter": .45, "stacked sets": .5}
AGAIN = {"hot plate": .3, "toilet": .3, "drinks cabinet": .3, "disk drives": .6, "billboard": .4}      #The same of what's repainted, if not .92.
ALIKE = {"wire pole first": "wire pole", "wire pole last": "wire pole"}      #What's painted as another is.
PLAIN = {("roof hut", 0), ("roof hut", 3), ("whip aerials", 0), ("dipole ring", 0), ("home aerials", 0), ("home aerials", 3), ("comb aerial", 0), ("comb aerial", 3), ("mesh dish", 0), ("bar scanner", 0)} | {(n, t) for n in ("kitchen island", "small fridge", "cupboard", "street bins") for t in (0, 3)}


def cut(v, clear):
    """A view without what was left clear in its painting, from the outside in.  What's lit and wires always stay."""
    out = lambda k: k in v and k in clear and not v[k][2] and not v[k][5]
    around = ((1, 0), (-1, 0), (0, 1), (0, -1))
    todo = [k for k in v if out(k) and any((k[0] + a, k[1] + b) not in v for a, b in around)]; gone = set(todo)
    while todo:
        x, y = todo.pop()
        for a, b in around:
            k = (x + a, y + b)
            if k not in gone and out(k): gone.add(k); todo.append(k)
    return {k: s for k, s in v.items() if k not in gone}


def colours(p, t, paint):
    """What each pixel of the view is in the end, but for what's cut off it."""
    v = p["views"][t]
    if (p["name"], t) in CLEAR: v = cut(v, CLEAR[p["name"], t])
    o = outlined(v)
    q = paint.get((ALIKE.get(p["name"], p["name"]), t))
    if q and (ALIKE.get(p["name"], p["name"]), t) in REPAINTED:
        w = AGAIN.get(p["name"], .92)
        for k, n in cleaned(v, q, o).items(): o[k] = tuple(int(a * w + e * (1 - w)) for a, e in zip(n, o[k]))
    elif q and (p["name"], t) not in PLAIN:
        w = WEIGHT.get(p["name"], .62)
        for k, s in v.items():
            c, keep, wire = s[0], s[2], s[5]
            if keep or wire or k not in q: continue
            n = q[k]; d = lum(n) - lum(c); most = 42 if w < 1 else 999
            if abs(d) > most: n = tuple(max(0, min(255, int(a - d + (most if d > 0 else -most)))) for a in n)
            n = tuple(int(a * w + e * (1 - w)) for a, e in zip(n, c))
            edge = any((k[0] + a, k[1] + b) not in v for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            o[k] = tuple(min(a, int(e * .5 + 5)) for a, e in zip(n, c)) if edge else n
    return o


def finish(names):
    P, paint = load(), paints()
    from collections import Counter
    n = Counter()
    G = {os.path.basename(f)[:-13]: os.path.basename(f) for d in ("Props", "PropGuides") for f in glob.glob(PIC + d + "/*.png")}
    for name, p in P.items():
        if names and name not in names: continue
        whole = [colours(p, t, paint) for t in range(4)]
        for i, part in enumerate(p["parts"]):
            if part not in G: print("no guide of", part); continue
            size, T = layout(p, i)
            r = [[(0, 0, 0, 0)] * size[0] for _ in range(size[1])]
            for t, X, Y, w, h, cx, cy in T:
                for k, q in p["views"][t].items():
                    if q[1] != i or (len(q) > 6 and q[6]) or k not in whole[t]: continue
                    x, y = k[0] - cx, k[1] - cy
                    if 0 <= x < w and 0 <= y < h: r[Y + y][X + x] = tuple(whole[t][k]) + (255,)
                    else: n[part] += 1
            g = PIC + "PropGuides/" + G[part]
            if os.path.exists(g):
                a = reada(g); a = (len(a[0]), len(a))
                assert a == size, (part, a, size)
            writea(PIC + "Props/" + G[part], r)
    print("done", "outside their pictures:", dict(n))


def cleaned(v, q, o):
    """A repainted view over its model's.  Rust that isn't the model's goes back to its colour, as light as what's round it was made."""
    r = {}
    for k, s in v.items():
        c, keep, wire = s[0], s[2], s[5]
        if keep or wire or k not in q: continue
        n = q[k]
        if (n[0] - n[2]) - (c[0] - c[2]) > 26 and n[0] > n[1]:
            a = []
            for y in range(-3, 4):
                for x in range(-3, 4):
                    b = (k[0] + x, k[1] + y)
                    if b in v and b in q:
                        m, e = q[b], v[b][0]
                        if not ((m[0] - m[2]) - (e[0] - e[2]) > 26 and m[0] > m[1]): a.append(lum(m) / max(8, lum(e)))
            a.sort(); f = max(.6, min(1.3, a[len(a) // 2])) if a else 1
            n = tuple(max(0, min(255, int(e * f))) for e in c)
        if any((k[0] + a, k[1] + b) not in v for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))): n = tuple(min(a, e + 8) for a, e in zip(n, o[k]))
        r[k] = tuple(int(a) for a in n)
    return r


def sheets(names, tag, strip):
    """Every turn that's painted, two for each thing (or as many as it has that differ), packed on 256 by 256."""
    P = load(); st = reada(strip)
    tiles = []
    for name in names:
        name, _, ts = name.partition(":")
        for t in ([int(c) for c in ts] if ts else [0, 3]):
            tiles.append((name, t) + bounds(P[name]["views"][t]))
    tiles.sort(key=lambda a: a[3] - a[5])
    out = []        #Each a page, its record and its shelves: [top, height, where the next goes].
    for a in tiles:
        w, h = a[4] - a[2], a[5] - a[3]
        at = None
        for q in out:
            for s in q[2]:
                if h <= s[1] and s[2] + w + 2 <= 256: at = (q, s); break
            if at: break
            top = q[2][-1][0] + q[2][-1][1] + 6
            if top + h + 2 <= 256: q[2].append([top, h, 4]); at = (q, q[2][-1]); break
        if not at:
            page = [[BACK + (255,)] * 256 for _ in range(256)]
            for y in range(28):
                for x in range(256): page[y][x] = st[y][x % len(st[0])][:3] + (255,)
            out.append((page, [], [[33, h, 4]])); at = (out[-1], out[-1][2][0])
        (page, rec, _), s = at
        X, Y = s[2], s[0] + s[1] - h
        for k, c in outlined(P[a[0]]["views"][a[1]]).items(): page[Y + k[1] - a[3]][X + k[0] - a[2]] = tuple(c) + (255,)
        rec.append([a[0], a[1], X, Y] + list(a[2:])); s[2] += w + 7
    out = [(p, r) for p, r, _ in out]
    for i, (_, r) in enumerate(out): print(LETTERS[i], ", ".join(sorted({q[0] for q in r})))
    for i, (page, rec) in enumerate(out):
        writea(W + "%s %s guide.png" % (tag, LETTERS[i]), page); json.dump(rec, open(W + "%s %s where.json" % (tag, LETTERS[i]), "w"))
    print(len(out), "sheets", [len(r) for _, r in out])


def turning():
    """What turns, twelve ways round, only that part of it."""
    import iso, roofs
    roofs.TURNS = 12
    os.makedirs(PIC + "Turning", exist_ok=True)
    for name in ("mesh dish", "bar scanner"):
        r = [[(0, 0, 0, 0)] * 384 for _ in range(288)]
        for p in roofs.roofs():
            m = re.fullmatch(name + r" (\d+)", p.name)
            if not m: continue
            f = int(m.group(1)); v = iso.view(p, 0)
            v = {k: (q[0], 0, q[3].keep, 0, 0, isinstance(q[3], iso.Wire)) for k, q in v.items() if q[3].rot}
            for (x, y), c in outlined(v).items():
                X, Y = x + 48, y - 20 + 88
                assert 0 <= X < 96 and 0 <= Y < 96, (name, f, x, y)
                r[f // 4 * 96 + Y][f % 4 * 96 + X] = tuple(c) + (255,)
        writea(PIC + "Turning/" + name + ".png", r)


if __name__ == "__main__":
    if sys.argv[1] == "finish": finish(sys.argv[2:])
    elif sys.argv[1] == "turning": turning()
    else: sheets(sys.argv[4:], sys.argv[2], sys.argv[3])
