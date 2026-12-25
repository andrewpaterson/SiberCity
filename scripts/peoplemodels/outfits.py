# What's painted: people standing, from the front and from behind, who between them wear one of everything there is.
# outfits.py guide : "painted/outfits <n> guide.png", to paint under a strip of the people there were first.
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path[:0] = [HERE, HERE + "../propmodels"]
import poses, wardrobe as W
from figure import draw, shaded
from png import reada, writea

M, F = poses.MAN, poses.WOMAN
ACROSS, LEFT, TOP, WIDE, HIGH = 7, 2, 54, 36, 50
SLOTS = ("legs", "middle", "top", "pack", "head")

#(build, head, top, middle, legs, pack, the colours of the top, the middle, the head and the pack)
OUTFITS = [
    [(M, "lamp helmet", "boiler suit", "boiler suit", "heavy boots", "radio pack", (170, 82, 40), 0, (214, 150, 40), 0),
     (M, "goggles", "coat", "coat", "heavy boots", None, (47, 104, 104), 0, 0, 0),
     (F, "bob", "cropped jacket", "slim trousers", "strapped boots", None, (190, 134, 56), (58, 58, 64), 0, 0),
     (M, "short hair", "suit jacket", "suit trousers", "shoes", None, (76, 86, 104), (70, 80, 98), 0, 0),
     (F, "long hair", "dress", "dress", "shoes", None, (124, 62, 84), 0, 0, 0),
     (M, "mohawk", "cyber arm", "cargo trousers", "strapped boots", None, (66, 66, 74), (88, 84, 64), 0, 0),
     (M, "hood", "hooded top", "work trousers", "trainers", "courier's box", (92, 100, 84), (70, 76, 92), (92, 100, 84), (150, 70, 50)),
     (F, "headset", "blouse", "skirt", "shoes", None, (150, 150, 146), (70, 60, 84), 0, 0),
     (M, "gas mask", "padded jacket", "cargo trousers", "heavy boots", "rucksack", (104, 48, 76), (58, 58, 64), 0, (96, 100, 84)),
     (M, "cap", "work shirt", "work trousers", "heavy boots", "tool roll", (140, 120, 88), (62, 74, 96), (120, 60, 50), (110, 80, 54)),
     (F, "wrap", "robe", "robe", "sandals", None, (130, 124, 106), 0, (150, 100, 60), 0),
     (M, "shaved", "t-shirt", "shorts", "sandals", None, (150, 150, 136), (86, 78, 60), 0, 0),
     (M, "helmet", "armour", "armour", "armour", None, (74, 88, 120), 0, (74, 88, 120), 0),
     (F, "visor", "vest", "cargo trousers", "heavy boots", None, (110, 96, 70), (64, 70, 62), 0, 0)],
    [(F, "tied hair", "cardigan", "skirt", "shoes", None, (140, 92, 74), (62, 70, 84), 0, 0),
     (M, "beanie", "school blazer", "suit trousers", "trainers", None, (52, 62, 92), (84, 84, 90), (110, 70, 60), 0),
     (F, "school cap", "school blazer", "skirt", "shoes", "rucksack", (52, 62, 92), (84, 84, 90), (52, 62, 92), (90, 60, 50)),
     (F, "short hair", "work shirt", "towel", "bare", "baby sling", (110, 120, 104), (170, 176, 172), 0, (150, 120, 80)),
     (M, "wrap", "vest", "shorts", "trainers", "rucksack", (96, 110, 120), (110, 92, 66), (90, 104, 96), (60, 80, 84)),
     (F, "hood", "padded jacket", "slim trousers", "heavy boots", None, (66, 96, 104), (70, 62, 72), (66, 96, 104), 0),
     (M, "cap", "t-shirt", "work trousers", "strapped boots", "tool roll", (124, 66, 50), (74, 78, 74), (62, 74, 96), (70, 74, 70))]]
FACES = {"skin": [(222, 164, 128), (176, 116, 84), (232, 182, 148), (134, 86, 62)], "hair": [(74, 48, 34), (44, 38, 42), (128, 84, 44), (110, 40, 36), (120, 116, 112)]}


def parts(outfit, lk="standing", lf=0, ak="down", af=0, back=False):
    """[(slot, name, pixels)] of someone in a pose."""
    b, head, top, mid, leg, pack = outfit[:6]
    L = poses.legs(b, lk, lf); A = poses.arms(b, ak, af, L["lean"], L["hips"]); out = []
    for slot, name, maker, j in (("legs", leg, W.legs_maker, L), ("middle", mid, W.middle_maker, L), ("top", top, W.top_maker, A), ("pack", pack, W.pack_maker, A)):
        if name: s, m, k = maker(name)(b, j); out.append((slot, name, draw(s, back, marks=m, keep=k)))
    s, m, k = W.head_maker(head)(b.head)
    return out + [("head", head, draw(s, back, marks=m, keep=k, at=A["head"]))]


def together(ps):
    """{(x, y): (tag, brightness, nearness, spot, which part)}"""
    out = {}
    for i, (slot, name, px) in enumerate(ps):
        for q, v in px.items():
            if q not in out or v[2] > out[q][2]: out[q] = v + (i,)
    return out


def colour(outfit, n, slot, tag, shin):
    """What someone's tag is on a part."""
    cloth = {"top": outfit[6], "middle": outfit[7] or outfit[6], "head": outfit[8], "pack": outfit[9]}
    if tag == "shin": tag, slot = shin, "middle"
    if tag == "cloth" and slot == "legs": slot = "middle"
    if tag in ("skin", "hair"): return FACES[tag][n % len(FACES[tag])]
    return cloth.get(slot) or W.NATURAL["cloth"] if tag == "cloth" else W.NATURAL[tag]


def person(outfit, n, *pose):
    """{(x, y): colour}"""
    ps = parts(outfit, *pose); all_ = together(ps); shin = W.middle_maker(outfit[3]).shin
    return {q: tuple(min(255, int(a * v)) for a in colour(outfit, n, ps[all_[q][4]][0], tag, shin)) for q, (tag, v) in shaded({q: v[:4] for q, v in all_.items()}).items()}


def where(i, back): k = i * 2 + back; return k % ACROSS * WIDE + LEFT - 14, TOP + k // ACROSS * HIGH - 9


def guide():
    for g, outfits in enumerate(OUTFITS):
        page = [[(24, 30, 34, 255)] * 256 for _ in range(256)]
        for i, n in enumerate(("worker", "armoured coat", "cropped jacket", "bomber jacket")):
            a = reada(HERE + "../../Pictures/People/" + n + ".png"); half = len(a[0]) // 2
            for v in range(2):
                for y in range(min(52, len(a) - 6)):
                    for x in range(32):
                        c = a[y + 6][v * half + (half - 32) // 2 + x]
                        if c[3] > 128: page[y][i * 64 + v * 32 + x] = tuple(c[:3]) + (255,)
        for i, o in enumerate(outfits):
            for back in (0, 1):
                X, Y = where(i, back)
                for (x, y), c in person(o, i + g * 14, "standing", 0, "down", 0, bool(back)).items():
                    if 0 <= x - 14 < WIDE and 0 <= y - 9 < HIGH: page[Y + y][X + x] = c + (255,)
        writea(HERE + "painted/outfits %d guide.png" % (g + 1), page)


if __name__ == "__main__": guide()
