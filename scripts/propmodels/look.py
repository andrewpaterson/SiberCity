# look.py out.png module function name... : how some models look, side by side, before they're the city's.
import sys, importlib, multiprocessing
from iso import *
from png import writea


def seen(a):
    m, f, name, t = a; return {k: q[0] for k, q in view({p.name: p for p in getattr(importlib.import_module(m), f)()}[name], t).items()}


if __name__ == "__main__":
    out, m, f = sys.argv[1:4]; P = {p.name: p for p in getattr(importlib.import_module(m), f)()}
    S = [n for n in P if not sys.argv[4:] or any(n.startswith(q) for q in sys.argv[4:])]
    with multiprocessing.Pool(6) as pool: V = pool.map(seen, [(m, f, n, 0) for n in S], 1)
    B = [(min(a for a, b in v), min(b for a, b in v), max(a for a, b in v) + 1, max(b for a, b in v) + 1) for v in V]
    x = y = 6; h = 0; at = []
    for b in B:
        w, g = b[2] - b[0], b[3] - b[1]
        if x + w > 1000: x, y, h = 6, y + h + 8, 0
        at.append((x - b[0], y - b[1])); x += w + 8; h = max(h, g)
    page = [[(38, 48, 52, 255)] * 1010 for _ in range(y + h + 6)]
    for v, (X, Y) in zip(V, at):
        for (a, b), c in v.items(): page[Y + b][X + a] = tuple(c) + (255,)
    writea(out, page); print(len(S), "models")
