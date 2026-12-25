# water.py : the canal's water, Pictures/Grounds/"<name> slab.png", 3 by 3 game cells each.  Ripples are short level strokes
#            that never cross a slab's edge, so any slab can be laid beside any other, mirrored or not.
import os, random, sys
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path.insert(0, HERE)
from png import writea
W, H = 240, 120
DEEP, DARK, RIPPLE, CREST = (11, 21, 28), (8, 15, 21), (18, 35, 42), (32, 56, 62)
ORANGE, CYAN = ((58, 42, 32), (122, 82, 48), (196, 132, 72)), ((20, 52, 58), (38, 92, 98), (86, 164, 166))
SLABS = {"water": (4, 170, ()), "lit water": (9, 150, ((84, 52, ORANGE),)), "lamplit water": (15, 160, ((146, 72, ORANGE),)), "neon water": (23, 150, ((118, 62, CYAN),)), "oily water": (31, 120, ())}


def inside(x, y): return abs(x + .5 - W / 2) / 2 + abs(y + .5 - H / 2) < H / 2 - 1


def slab(seed, strokes, lights):
    r = random.Random(seed); a = [[DEEP] * W for _ in range(H)]

    def stroke(x, y, n, c):
        if inside(x, y) and inside(x + n - 1, y):
            for i in range(n): a[y][x + i] = c
    #Broad darker swells first, then the ripples on them.
    for _ in range(26):
        x, y, n = r.randrange(W), r.randrange(H), r.randrange(14, 34)
        for j in range(3): stroke(x + (2, 0, 3)[j], y + j, n - (5, 0, 7)[j], DARK)
    for _ in range(strokes):
        x, y, n = r.randrange(W), r.randrange(H), r.randrange(3, 13)
        stroke(x, y, n, RIPPLE)
        if r.random() < .3: stroke(x + n // 3, y - 1, max(2, n // 3), CREST)
    #A light's reflection, broken up and longest down the picture.
    for cx, cy, tones in lights:
        for y in range(cy - 24, cy + 24):
            if r.random() < .55:
                far = abs(y - cy) / 24; n = int((1 - far * .7) * r.randrange(4, 13)); x = cx - n // 2 + r.randrange(-3, 4)
                stroke(x, y, n, tones[0])
                if far < .75: stroke(x + n // 4, y, max(1, n // 2), tones[1])
                if far < .4 and r.random() < .5: stroke(x + n // 3, y, max(1, n // 4), tones[2])
    return a


if __name__ == "__main__":
    for name, (seed, strokes, lights) in SLABS.items():
        a = slab(seed, strokes, lights)
        if name == "oily water":
            r = random.Random(7)
            for k, c in enumerate(((30, 34, 50), (44, 38, 56), (28, 54, 56))):
                for y in range(38 + k * 5, 84 - k * 5):
                    half = int((1 - ((y - 61) / (24 - k * 5)) ** 2) ** .5 * (52 - k * 14)) if abs(y - 61) < 24 - k * 5 else 0
                    for x in range(120 - half, 120 + half):
                        if (x // 5 + y * 3 + r.randrange(2)) % 4 < 2: a[y][x] = c
        writea(HERE + "../../Pictures/Grounds/%s slab.png" % name, [[c + (255,) for c in row] for row in a])
