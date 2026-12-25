# What PixelLab painted on people who were standing, carried to every other pose.
# A painted pixel is kept by where it is on the body: its part, its bone, how far along that, and which way it faces.  What was painted another
# colour than its model is of something else, as clothes get made up, and isn't used.
import glob, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path[:0] = [HERE, HERE + "../propmodels"]
import outfits as O, wardrobe as W
from figure import shaded
from png import reada


LEVELS = (.34, .52, .74, .98, 1.22)
BEST = {}
MISREAD = {("head", "long hair", 1)}        #Something else was painted there, in the same colours.


def lum(c): return c[0] * .3 + c[1] * .59 + c[2] * .11


def unlike(a, b):
    """How different two colours are but for how bright, 0 to about 1."""
    la, lb = max(6., lum(a)), max(6., lum(b)); return sum(abs(p / la - q / lb) for p, q in zip(a, b)) / 3


def load():
    """{(slot, name, back): [(bone, t, normal, tag, ratio)]}, from whichever sheet a part was kept best in."""
    best = {}
    for g, group in enumerate(O.OUTFITS):
        for f in sorted(glob.glob(HERE + "painted/outfits %d painted*.png" % (g + 1))):
            sheet = reada(f)
            for i, o in enumerate(group):
                for back in (0, 1):
                    ps = O.parts(o, back=bool(back)); all_ = O.together(ps); drawn = shaded({q: v[:4] for q, v in all_.items()}); shin = W.middle_maker(o[3]).shin
                    X, Y = O.where(i, back); got = {}
                    for (x, y), (tag, v) in drawn.items():
                        a = all_[x, y]; slot, name, _ = ps[a[4]]
                        if not (0 <= X + x < 256 and 0 <= Y + y < 256): continue
                        c = sheet[Y + y][X + x]; m = O.colour(o, i + g * 14, slot, tag, shin); e = got.setdefault((slot, name, back), [0, 0, []]); e[0] += 1
                        edge = any((x + p, y + q) not in all_ for p, q in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                        if len(c) > 3 and c[3] < 128 or unlike(c, m) > .24: continue
                        e[1] += 1
                        if not edge and tag != "light": e[2].append((a[3][0], a[3][1], a[3][2], tag, lum(c) / max(8., lum(m))))
                    for k, (n, ok, spots) in got.items():
                        s = ok / n
                        if k not in MISREAD and s > best.get(k, (0,))[0]: best[k] = (s, spots)
    return best


def carry(spots, pixels, weight=.75, far=.16):
    """{(x, y): brightness} of a part's pixels that something painted is near enough to."""
    by = {}
    for bone, t, m, tag, v in spots: by.setdefault((bone, tag), []).append((t, m, v))
    out = {}
    for q, (tag, b, n, (bone, t, m)) in pixels.items():
        near = None
        for pt, pm, v in by.get((bone, tag), ()):
            d = (t - pt) ** 2 * 2.2 + sum((a - c) ** 2 for a, c in zip(m, pm)) * .5
            if near is None or d < near[0]: near = (d, v)
        if near and near[0] < far: out[q] = near[1]
    return out


if __name__ == "__main__":
    for k, (s, spots) in sorted(load().items()): print("%-8s %-16s %s %3d%% %d" % (k[0], k[1], "back " if k[2] else "front", s * 100, len(spots)))
