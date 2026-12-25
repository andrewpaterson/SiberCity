# A jointed figure, made of balls strung along its bones, and how it looks from the city's side.
# Lengths are in fine cells: someone is 8 high.  x is the way they face, y is to their right, and z is up from their feet.
import math

SCALE = math.sqrt(50)           #Pixels to a fine cell: a ball is a circle this much bigger than it is.
FINER = 3                       #Points looked at across each pixel, and down it.
VIEW = (.6124, .6124, .5)       #To whoever is looking.
LIGHT = (.26, .52, .81)        #To the light: over their right shoulder, on the left of the screen.

#What a pixel is of.  The first of a colour are the greens and so on that a sheet is saved in, exactly.
TAGS = ("none", "skin", "hair", "cloth", "trim", "dark", "metal", "light", "shin", "under")
SET = {"skin": (2, 1, 0), "hair": (2, 0, 0), "cloth": (0, 2, 0), "trim": (0, 2, 2), "dark": (2, 2, 2), "metal": (0, 0, 2), "light": (2, 0, 2),
       "shin": (0, 1, 2), "under": (2, 2, 0)}


def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def mul(a, k): return (a[0] * k, a[1] * k, a[2] * k)
def mix(a, b, t): return tuple(p + (q - p) * t for p, q in zip(a, b))
def size(a): return math.sqrt(dot(a, a))


def swing(length, forward, out=0.):
    """A bone hanging from its joint, swung that many degrees forward and out to y."""
    f, o = math.radians(forward), math.radians(out)
    return (length * math.sin(f) * math.cos(o), length * math.sin(o), -length * math.cos(f) * math.cos(o))


def bend(a, b, l1, l2, way):
    """The joint between two bones that go from a to b, bent towards way."""
    d = sub(b, a); n = min(size(d), l1 + l2 - .001); d = mul(d, 1 / size(d))
    along = (l1 * l1 - l2 * l2 + n * n) / (2 * n); off = math.sqrt(max(0, l1 * l1 - along * along))
    w = sub(way, mul(d, dot(way, d))); w = mul(w, 1 / max(size(w), .001))
    return add(add(a, mul(d, along)), mul(w, off))


class Solid:
    """Balls, each (middle, radius, tag, t, bone): t is how far along its bone it is."""
    def __init__(self): self.balls = []

    def ball(self, at, r, tag, t=0., bone=""): self.balls.append((at, r, tag, t, bone)); return self

    def limb(self, a, b, ra, rb, tag, bone="", ends=(0., 1.)):
        n = max(2, int(size(sub(b, a)) / .11) + 1)
        for i in range(n):
            t = i / (n - 1); self.ball(mix(a, b, t), ra + (rb - ra) * t, tag, ends[0] + (ends[1] - ends[0]) * t, bone)
        return self

    def slabs(self, levels, tag, bone="", turn=None):
        """A trunk: [(middle, half its width, radius)] from the bottom up, joined."""
        for (a, wa, ra), (b, wb, rb) in zip(levels, levels[1:]):
            n = max(2, int(size(sub(b, a)) / .16) + 1)
            for i in range(n + 1):
                t = i / n; m, w, r = mix(a, b, t), wa + (wb - wa) * t, ra + (rb - ra) * t; k = max(1, int(max(0, w - r) * 2 / .16) + 1)
                for j in range(k + 1):
                    y = (w - r) * (2 * j / k - 1) if w > r else 0.
                    self.ball(add(m, turn(y) if turn else (0., y, 0.)), r, tag, m[2], bone)
        return self

    def join(self, other): self.balls += other.balls; return self


def seen(at, back):
    """Where a point is on the screen, from the feet's, and how near it is."""
    x, y, z = at
    if back: x, y = -x, -y
    return 5 * (x - y), 2.5 * (x + y) - 6 * z, dot((x, y, z), VIEW)


def draw(solid, back, wide=64, high=64, feet=(32, 57), marks=None, keep=None, at=(0, 0, 0)):
    """{(x, y): (tag, brightness, nearness, (bone, t, normal))}.  marks(tag, bone, t, normal, place) may give a point another tag, and a point isn't there if not
    keep(bone, place).  The solid is moved by at, and its places are as they were before."""
    near, W, H = {}, wide * FINER, high * FINER
    k = -1 if back else 1

    for spot, r, tag, t, bone in solid.balls:
        sx, sy, sn = seen(add(spot, at), back)
        cx, cy, rr = (sx + feet[0]) * FINER, (sy + feet[1]) * FINER, r * SCALE * FINER
        for py in range(max(0, int(cy - rr)), min(H, int(cy + rr) + 2)):
            dy = (py + .5 - cy) / rr
            if dy * dy >= 1: continue
            reach = math.sqrt(1 - dy * dy) * rr
            for px in range(max(0, int(cx - reach + .5)), min(W, int(cx + reach + .5))):
                dx = (px + .5 - cx) / rr; d = 1 - dx * dx - dy * dy
                if d <= 0: continue
                dz = math.sqrt(d); n = sn + dz * r; i = py * W + px; o = near.get(i)
                if o is None or n > o[0]:
                    #The normal, from the screen's right, down and out to the figure's own.
                    m = (k * (dx * .7071 + dy * .3536 + dz * VIEW[0]), k * (-dx * .7071 + dy * .3536 + dz * VIEW[1]), -dy * .866 + dz * VIEW[2])
                    p = (spot[0] + m[0] * r, spot[1] + m[1] * r, spot[2] + m[2] * r)
                    if keep is None or keep(bone, p): near[i] = (n, tag, t, bone, m, p)
    out = {}
    for y in range(high):
        for x in range(wide):
            got, light, far, count, spot = {}, 0., 0., 0, None
            for j in range(FINER):
                for i in range(FINER):
                    o = near.get((y * FINER + j) * W + x * FINER + i)
                    if o is None: continue
                    n, tag, t, bone, m, p = o
                    if marks: tag = marks(tag, bone, t, m, p) or tag
                    b = max(0., k * m[0] * LIGHT[0] + k * m[1] * LIGHT[1] + m[2] * LIGHT[2])
                    if spot is None or (i == 1 and j == 1): spot = (bone, t, m)
                    got[tag] = got.get(tag, 0) + 1; light += b; far += n; count += 1
            if count * 2 > FINER * FINER:
                #What's small and bright isn't lost among what it's on.
                tag = max(got, key=lambda a: got[a] * (1.6 if a in ("light", "metal", "trim") else 1))
                out[x, y] = (tag, light / count, far / count, spot)
    return out


def shaded(pixels, levels=(.34, .52, .74, .98, 1.22)):
    """{(x, y): (tag, percent)} in a few steps, with the edges darkened."""
    out = {}
    for (x, y), (tag, b, n, _) in pixels.items():
        i = min(4, int(b * 4.9 + .15)); v = levels[i]
        edge = [(p, q) not in pixels for p, q in ((x - 1, y), (x + 1, y), (x, y + 1), (x, y - 1))]
        deep = any((p, q) in pixels and pixels[p, q][2] > n + .42 for p, q in ((x - 1, y), (x + 1, y), (x, y + 1), (x, y - 1)))
        if tag == "light": v = 1.
        elif deep: v = min(v, .42)
        elif edge[1] or edge[2]: v *= .62
        elif edge[0]: v *= .78
        out[x, y] = (tag, v)
    return out
