# train.py: the railway's train, as the sheets in Pictures/Vehicles.  py -3 train.py [out folder]
#
# A car is 64 fine cells long and the city draws it in four lengths of 16, each a sheet of its own, so one near a wall or a
# platform is hidden as far as it should be.  Lengths are cut from the whole car's view by where on it each pixel is.
import multiprocessing, os, sys
from iso import *
HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/") + "/"
sys.path.insert(0, HERE)
from png import writea

LONG, WIDE = 64, 12
SIDE = (WIDE + 4) // 2 - WIDE // 2          #Of a car's side, in a strip 16 wide.
BODY, SHADE, SKIRT, ROOF = (112, 124, 124), (88, 100, 102), (42, 50, 54), (76, 88, 90)
STRIPE, GLASS, LIT, DOOR = (196, 82, 56), (18, 26, 32), (238, 158, 82), (96, 108, 110)
HEAD, TAIL, BLACK = (246, 226, 160), (214, 62, 50), (14, 18, 22)
BOX, MIDDLE = 176, (88, 112)
#Along the car from its back to its front, which is at x = 64: each length has a door and two windows, but the cab's.  The
#middle two are the same picture.
DOORS = [(a + 1.6, a + 6.6) for a in (0, 16, 32, 48)]
WINDOWS = [(a + b, a + b + 3.2) for a in (0, 16, 32, 48) for b in (8, 12.2)]
PEOPLE = [9.4, 13.2, 25.8, 28.8, 30.6, 41.8, 44.8, 46.6, 57.4, 60.4, 62.4]


def sat(x, z):
    """Whether a passenger is there, against the light behind."""
    return any((x - p) ** 2 + (z - 8.3) ** 2 < .62 or abs(x - p) < 1.05 and z < 7.5 for p in PEOPLE)


def side(cab):
    def col(p, n):
        x, z = p[0], p[2]
        if abs(n[1]) < .5: return SHADE if not cab or n[0] < 0 else BODY
        for a, b in DOORS:
            if a <= x <= b:
                if x - a < .25 or b - x < .25 or abs(x - (a + b) / 2) < .16: return BLACK
                m = min(abs(x - a - 1.35), abs(b - x - 1.35))
                if m < .75 and 6.2 < z < 9.8: return (226, 146, 76)
                return DOOR
        if cab and x > 55.5:
            if 59 < x < 62 and 6.2 < z < 9.8: return GLASS
        elif 6.2 < z < 9.8:
            for a, b in WINDOWS:
                if a <= x <= b: return BLACK if sat(x, z) else LIT
        if 4.6 < z < 5.5: return STRIPE
        if z < 4.4: return SHADE if (z * 2.4) % 1 < .42 else BODY
        return BODY
    return col


def face(front):
    """What's across an end, y from the middle."""
    def col(p, n):
        if abs(n[0]) < .5: return SKIRT
        y, z = p[1] - 8, p[2]
        if front == "car":
            return (226, 146, 76) if abs(y) < 1.2 and 6 < z < 9.6 else ((28, 34, 38) if abs(y) < 1.9 and z < 10.4 else SHADE)
        if 6.1 < z < 10 and abs(y) < 4.9 and abs(abs(y) - 1.7) > .2: return GLASS if (y * 1.3 + z) % 7 > .9 else (52, 74, 84)
        if 10.4 < z < 11.3 and abs(y) < 3.2: return (236, 150, 70) if front == "cab" else (120, 60, 48)
        if 3.1 < z < 4.3 and 3.4 < abs(y) < 5: return HEAD if front == "cab" else TAIL
        if 4.6 < z < 5.5: return STRIPE
        return BODY
    return col


def car(first, last):
    """Its front's at x = 64.  The first has a cab there, and the last one at its back."""
    y0, y1 = SIDE, SIDE + WIDE
    f, b = 63.6, .4
    S = [Box(b, y0, 1.6, f, y1, 11.6, side(first)), Box(1.5, y0 + 1, .4, 62.5, y1 - 1, 1.8, SKIRT)]
    S += [Box(b, y0 + 1.6, 11.6, f, y1 - 1.6, 13, ROOF)]
    for y, i in ((y0, 1.6), (y1, -1.6)):
        S.append(Quad((b, y, 11.6), (f, y, 11.6), (b, y + i, 13), lambda u, v: SHADE if u % 4 < .3 else ROOF))
    for x, i in ((b, 0), (f, 0)):
        S.append(Box(x - .02, y0, 11.4, x + .02, y1, 11.6, SHADE))
    S.append(Box(f - .1, y0 + .1, 1.6, f + .1, y1 - .1, 11.6, face("cab" if first else "car"), keep=False))
    S.append(Box(b - .1, y0 + .1, 1.6, b + .1, y1 - .1, 11.6, face("tail" if last else "car"), keep=False))
    #On the roof: a unit on each length with its fans, ribs between, and a conduit along one side.
    for x in (8, 24, 40, 53 if first else 56):
        S += [Box(x - 5, 5, 13, x + 5, 11, 14.2, lambda p, n: (66, 78, 80) if abs(n[2]) < .5 and p[2] % .5 < .2 else (92, 104, 104))]
        S += [Cyl(2, (x + d, 8), 1.7, 14.2, 14.35, lambda p, n, m=x + d: (24, 30, 34) if math.hypot(p[0] - m, p[1] - 8) > .5 else (70, 82, 84)) for d in (-2.4, 2.4)]
    S += [Box(x, 4.4, 13, x + .7, 11.6, 13.25, SHADE) for x in (.8, 15.6, 31.6, 47.4, 61.6)]
    S += [Box(2, 11, 13, 62, 11.5, 13.45, (54, 62, 64))]
    for x in (7, 12, 52, 57): S += [Box(x - 1.6, y1 - 1.6, 0, x + 1.6, y1 - .6, 1.7, BLACK), Box(x - 1.6, y0 + .6, 0, x + 1.6, y0 + 1.6, 1.7, BLACK)]
    if not first: S += [Box(f, 5, 2.4, 64, 11, 11, (26, 32, 36))]
    if not last: S += [Box(0, 5, 2.4, b, 11, 11, (26, 32, 36))]
    return Prop("car", S, LONG // 8, 2)


#Each sheet: which car, and where along it the length is.
SHEETS = {"train front": ("first", 48), "train middle": ("middle", 16), "train end": ("middle", 0), "train start": ("middle", 48), "train back": ("last", 0)}


def outline(o):
    """Darker where the train ends, and not where a length does."""
    r = {}
    for k, (c, p) in o.items():
        r[k] = tuple(int(v * .4 + 4) for v in c) if any((k[0] + a, k[1] + b) not in o for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))) else c
    return r


CARS = {"first": (True, False), "middle": (False, False), "last": (False, True)}


def turn(job):
    """{(px, py): (colour, x along the car)} of a car turned t quarters to the right of east, which is how it's modelled."""
    which, t = job
    v = {k: (tuple(min(255, int(a * 1.06)) for a in q[0]), q[1]) for k, q in view(car(*CARS[which]), t).items()}
    dark = outline(v)
    return {k: (dark[k], q[1][0]) for k, q in v.items()}


def main(out):
    jobs = [(which, t) for which in CARS for t in range(4)]
    with multiprocessing.Pool(6) as pool: seen = dict(zip(jobs, pool.map(turn, jobs)))
    cars = {which: {(3 + 3 * t) % 12: seen[which, t] for t in range(4)} for which in CARS}
    for name, (which, at) in SHEETS.items():
        r = [[(0, 0, 0, 0)] * (4 * BOX) for _ in range(3 * BOX)]
        for h, v in cars[which].items():
            #The length's middle on the rails, in the turned car's cells, and from there on the picture.
            x, y, z = turned((h // 3 - 1) % 4, (at + 8, 8, 0), LONG, 16)
            X, Y = int(round((x - y) * 5)), int(round((x + y) * 2.5))
            for (a, b), (c, along) in v.items():
                if not (at <= along < at + 16 or (at == 48 and along >= 64) or (at == 0 and along < 0)): continue
                i, j = a - X + MIDDLE[0], b - Y + MIDDLE[1]
                assert 0 <= i < BOX and 0 <= j < BOX, (name, h, i, j)
                r[h // 4 * BOX + j][h % 4 * BOX + i] = tuple(c) + (255,)
        writea(out + "/" + name + ".png", r)


if __name__ == "__main__": main(sys.argv[1] if len(sys.argv) > 1 else HERE + "../../Pictures/Vehicles")
