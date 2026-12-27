# models.py work [names] : every model's cells and its four views, kept in props.pickle; only the new ones and those named
#                          if there's one already.
# models.py boxes        : the tables in PropBoxes.cpp and the props' numbers in Props.h, from props.pickle.
import sys, os, re, pickle, multiprocessing
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path.insert(0, HERE)
from iso import *
import roofs, yards, indoors, outdoors, treasures
LIBRARY = HERE + "../../Libraries/SiberCityLib/"
PICKLE = HERE + "props.pickle"


def everything():
    return roofs.roofs() + yards.all_props() + outdoors.all_outdoors() + treasures.treasures()


def work(a):
    """A model's cells, or what's seen of it in one of its turns."""
    n, t = a
    p = everything()[n]
    if t == 4: return n, t, p.cells()
    q = view(p, t)
    W, D = 8 * p.w, 8 * p.d
    o = {}
    for k, (col, pt, nr, s) in q.items():
        x = min(W - .01, max(0, pt[0] - nr[0] * .04)); y = min(D - .01, max(0, pt[1] - nr[1] * .04))
        o[k] = (col, int(y // 8) * p.w + int(x // 8), s.keep, pt, nr, isinstance(s, Wire), bool(s.rot))
    return n, t, o


def boxes(c):
    """Few boxes that make the cells: each as long, then as deep, then as high as it can be."""
    left = dict(c); o = []
    while left:
        k = min(left, key=lambda q: (q[2], q[1], q[0])); f = left[k]
        x0, y0, z0 = k; x1, y1, z1 = x0 + 1, y0 + 1, z0 + 1
        while left.get((x1, y0, z0)) == f: x1 += 1
        while all(left.get((x, y1, z0)) == f for x in range(x0, x1)): y1 += 1
        while all(left.get((x, y, z1)) == f for x in range(x0, x1) for y in range(y0, y1)): z1 += 1
        for x in range(x0, x1):
            for y in range(y0, y1):
                for z in range(z0, z1): del left[x, y, z]
        o.append((x0, y0, z0, x1, y1, z1, f))
    return o


def cname(n): return "PR_" + "".join(w.capitalize() for w in n.split())


def between(s, a, b, new):
    """s with what's between a and b replaced."""
    assert s.count(a) == 1, a
    i = s.index(a) + len(a)
    return s[:i] + new + s[s.index(b, i):]


def rewrite(name, change):
    old = open(LIBRARY + name, encoding="utf-8", newline="").read(); new = change(old)
    if new != old: open(LIBRARY + name, "w", encoding="utf-8", newline="").write(new)
    print(name, "changed" if new != old else "is the same")


HIGHEST = 22  #PROP_LEVELS * PATTERN_SIZE - PROP_FOOT in Props.h: a prop has no cells from there up.


def write_boxes():
    P = pickle.load(open(PICKLE, "rb"))
    kinds = set(re.findall(r"\bFK_\w+", open(LIBRARY + "FineKind.h", encoding="utf-8").read()))
    rows, things, enum, after = [], [], [], None
    for p in P:
        e = cname(p["name"]); n = p["w"] * p["d"]
        #SPropShape's szName holds 23 letters, and GetBoxedName has " one" to " six" for the props of a thing.
        assert n <= 6 and len(p["name"]) + (6 if n > 1 else 0) <= 23, p["name"]
        enum.append("	%s%s," % (e, " = %s" % (after or "PR_Boxed")) if after is None or " + " in after else "	%s," % e)
        after = "%s + %d" % (e, n) if n > 1 else e
        things.append('	{%s,	%d,	%d,	"%s"},' % (e, p["w"], p["d"], p["name"]))
        for i in range(n):
            X, Y = i % p["w"] * 8, i // p["w"] * 8
            c = {(x - X, y - Y, z): f for (x, y, z), f in p["cells"].items() if X <= x < X + 8 and Y <= y < Y + 8 and z < HIGHEST}
            assert c, (p["name"], i)
            for b in boxes(c):
                assert b[6] in kinds, b[6]
                rows.append("	{%s%s,	{%d, %d, %d},	{%d, %d, %d},	%s}," % ((e, " + %d" % i if i else "") + b))
    first = "	PR_Boxed,			//The first that's made of the boxes in PropBoxes.cpp, some on more than one game cell.\n"
    end = " = " + after if " + " in after else ""
    rewrite("Props.h", lambda s: between(between(s, first, "\n	PR_OtherColours", "\n".join(enum) + "\n"), "\n	PR_OtherColours", ",", end))
    rewrite("PropBoxes.cpp", lambda s: between(between(s, "gasThings[] =\n{\n", "\n};", "\n".join(things)), "gasBoxes[] =\n{\n", "\n};", "\n".join(rows)))
    print(len(P), "things", len(rows), "boxes")


if __name__ == "__main__":
    if sys.argv[1] == "work":
        P = everything()
        names = [p.name for p in P]
        assert len(set(names)) == len(names), [n for n in names if names.count(n) > 1]
        old = {p["name"]: p for p in pickle.load(open(PICKLE, "rb"))} if os.path.exists(PICKLE) else {}
        todo = [i for i, n in enumerate(names) if n not in old or n in sys.argv[2:]]
        with multiprocessing.Pool(max(1, multiprocessing.cpu_count() // 2)) as pool:
            got = {(n, t): o for n, t, o in pool.imap_unordered(work, sorted(((i, t) for i in todo for t in range(5)), key=lambda a: -P[a[0]].w * P[a[0]].d), 1)}
        for i in todo:
            #Another design of something that's in rooms takes up what the first does, whatever it looks like.
            first = re.fullmatch(r"(.+) \d", names[i])
            if first and first[1] in names and (names[i] in [p.name for p in indoors.designs()] or first[1] in ("vending machine", "bag pile")):
                got[i, 4] = got[names.index(first[1]), 4] if (names.index(first[1]), 4) in got else old[first[1]]["cells"]
            old[names[i]] = dict(name=names[i], w=P[i].w, d=P[i].d, parts=P[i].parts(), cells=got[i, 4], views=[got[i, t] for t in range(4)])
        pickle.dump([old[n] for n in names], open(PICKLE, "wb"))
        print(len(names), "things,", len(todo), "made again")
    else: write_boxes()
