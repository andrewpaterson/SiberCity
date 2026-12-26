# What people are put together from: a head, a top, a middle, lower legs and a pack, each a model over a figure's joints.
# A maker returns (Solid, marks).  marks(tag, bone, t, n, p) may give a point another tag: n is its normal and p where it is.
import math
from figure import Solid, add, dot, mix, mul, sub

NATURAL = {"skin": (222, 164, 128), "hair": (74, 48, 34), "cloth": (84, 96, 104), "trim": (190, 170, 120), "dark": (46, 46, 52), "metal": (146, 148, 152),
           "light": (110, 240, 240), "shin": (72, 80, 92), "under": (120, 116, 108)}


def limb(s, a, b, ra, rb, tag, bone, ends=(0., 1.)): return s.limb(a, b, ra, rb, tag, bone, ends)


# Heads.  h is the middle of the skull, facing x; r is the skull's radius.

def skull(s, r, jaw=.80):
    s.limb((-.02, 0, -r * 1.5), (0, 0, -.2), r * .50, r * .48, "skin", "neck")
    s.ball((0, 0, 0), r * .94, "skin", 0, "head"); s.ball((.09, 0, -r * .42), r * .74 * jaw / .8, "skin", 0, "jaw")
    s.ball((r * .93, 0, -r * .22), .10, "skin", 0, "nose")


def face(tag, bone, n, p, r):
    """Eyes, and the mouth's shadow."""
    if bone in ("head", "jaw") and n[0] > .3:
        if -.20 < p[2] / r < .06 and .22 < abs(p[1]) / r < .58: return "dark"
    return None


def cap_of_hair(s, r, down=-.10, back=.0, thick=.10):
    s.ball((-.07, 0, .10), r + thick, "hair", 0, "hair")
    s.ball((-.20, 0, -.12), r * .93, "hair", 0, "hair")


def open_face(r, brow=.36):
    """A mark that takes hair and hoods off the face."""
    def m(tag, bone, t, n, p):
        if bone in ("hair", "hood", "hat") and p[0] > .06 * r and p[2] < brow * r and abs(p[1]) < .92 * r: return "gone"
    return m


def head_maker(name):
    def make(r):
        s = Solid(); skull(s, r); gone = open_face(r); extra = []
        if name in ("short hair", "goggles", "headset", "visor", "tied hair", "grey hair", "school cap"):
            cap_of_hair(s, r)
            if name == "tied hair": s.ball((-.72, 0, .20), .27, "hair", 0, "knot")
        elif name == "long hair":
            cap_of_hair(s, r, thick=.13); s.slabs([((-.30, 0, -1.02), .52, .22), ((-.24, 0, -.5), .64, .30), ((-.14, 0, .05), .66, .40)], "hair", "locks")
        elif name == "bob":
            cap_of_hair(s, r, thick=.15); s.slabs([((-.12, 0, -.50), .72, .28), ((-.10, 0, .0), .74, .40)], "hair", "locks")
        elif name == "shaved": extra.append(lambda tag, bone, t, n, p: "under" if bone == "head" and p[2] > .30 * r and n[0] < .6 and False else None)
        elif name == "mohawk":
            for i in range(9):
                a = math.radians(-25 + i * 20); s.ball((math.cos(a) * r * 1.12, 0, math.sin(a) * r * 1.18 + .10), .20, "hair", i / 8, "crest"); s.ball((math.cos(a) * r * .9, 0, math.sin(a) * r * .95 + .08), .18, "hair", i / 8, "crest")
        elif name == "hood":
            s.ball((-.06, 0, .06), r + .20, "cloth", 0, "hood"); s.ball((-.24, 0, -.24), r + .02, "cloth", 0, "hood"); s.slabs([((-.08, 0, -1.05), .74, .34), ((-.06, 0, -.66), .60, .36)], "cloth", "cape")
        elif name in ("cap", "beanie"):
            cap_of_hair(s, r, thick=.05); s.ball((-.03, 0, .17), r + .10, "cloth", 0, "crown")
            if name == "cap": s.slabs([((r + .12, 0, .16), .40, .10), ((r + .34, 0, .10), .34, .08)], "trim", "peak")
        elif name in ("helmet", "lamp helmet"):
            cap_of_hair(s, r, thick=.02); s.ball((-.02, 0, .16), r + .18, "cloth", 0, "crown")
            for i in range(24): a = i * math.pi / 12; s.ball((math.cos(a) * (r + .20), math.sin(a) * (r + .20), .12), .10, "cloth", 0, "brim")
            if name == "lamp helmet": s.ball((r + .16, .06, .40), .20, "light", 0, "lamp")
            else: s.limb((.5, 0, .72), (-.6, 0, .72), .12, .12, "trim", "ridge")
        elif name == "gas mask":
            cap_of_hair(s, r); s.ball((.14, 0, -.20), r * .86, "dark", 0, "mask"); s.limb((r * .9, 0, -.34), (r + .22, .10, -.46), .22, .20, "metal", "canister")
            for y in (-.24, .24): s.ball((r * .80, y, .04), .17, "light", 0, "lens")
        elif name == "wrap":
            s.ball((-.04, 0, .10), r + .14, "cloth", 0, "wrap"); s.ball((.02, 0, -.40), r * .92, "cloth", 0, "scarf"); s.slabs([((-.05, 0, -.92), .66, .32), ((-.02, 0, -.62), .56, .36)], "cloth", "scarf")
        if name == "visor":
            for i in range(13): a = math.radians(-66 + i * 11); s.ball((math.cos(a) * r * .98, math.sin(a) * r * .98, .02), .13, "light", 0, "visor")
        if name in ("goggles", "hood goggles"):
            for y in (-.25, .25): s.ball((r * .82, y, .40), .19, "light", 0, "lens")
            for i in range(24): a = i * math.pi / 12; s.ball((math.cos(a) * (r + .06), math.sin(a) * (r + .06), .32), .08, "dark", 0, "strap")
        if name == "headset":
            for y in (-1, 1): s.ball((-.02, y * (r + .06), -.04), .22, "metal" if y < 0 else "metal", 0, "cup")
            for i in range(13): a = math.radians(i * 15); s.ball((0, math.cos(a) * (r + .14), math.sin(a) * (r + .14)), .08, "dark", 0, "band")
            s.limb((.05, r + .02, -.20), (r * .95, r * .42, -.42), .06, .07, "dark", "mic")
        if name == "school cap": s.ball((-.03, 0, .20), r + .06, "cloth", 0, "crown"); s.slabs([((r + .10, 0, .20), .30, .08), ((r + .24, 0, .16), .26, .07)], "cloth", "peak")

        def marks(tag, bone, t, n, p):
            for e in extra:
                g = e(tag, bone, t, n, p)
                if g: return g
            if name not in ("gas mask", "visor") and bone in ("head", "jaw"): return face(tag, bone, n, p, r)
            if name in ("helmet", "lamp helmet") and bone == "crown" and abs(p[1]) < .10 and n[2] > .1: return "trim" if name == "lamp helmet" else None
            if name in ("cap", "beanie") and bone == "crown" and p[2] < .16: return "trim" if name == "beanie" else None
            if name == "wrap" and bone == "wrap" and abs((p[2] * 3 + p[1]) % .9) < .16: return "trim"

        def keep(bone, p):
            """Whether a ball's surface is there: hair and hoods are open over the face."""
            if bone in ("hair", "hood"): return not (p[0] > (-.10 if bone == "hair" else .12) * r and p[2] < (.38 if bone == "hair" else .55) * r + (.25 * r if p[0] > .5 * r else 0) and abs(p[1]) < (1.02 if bone == "hair" else .84) * r)
            if bone in ("crown",): return p[2] > .10 * r
            if bone == "wrap": return not (p[0] > .1 * r and p[2] < .34 * r and p[2] > -.30 * r)
            return True
        return s, marks, keep
    return make


def laid(s):
    """A head as it is on someone lying on their back."""
    o = Solid(); o.balls = [((-p[2], p[1], p[0]), r, tag, t, bone) for p, r, tag, t, bone in s.balls]; return o


def stood(f):
    """Marks and keep of an upright head, for one that's laid."""
    if f is None: return None
    up = lambda v: (v[2], v[1], -v[0])
    return lambda *a: f(*a[:-2], up(a[-2]), up(a[-1])) if len(a) > 2 else f(a[0], up(a[1]))


HEADS = ("short hair", "long hair", "bob", "tied hair", "shaved", "mohawk", "hood", "cap", "beanie", "visor", "goggles", "headset", "gas mask", "helmet", "lamp helmet", "wrap", "school cap")


# Tops.  j has the trunk, the shoulders, the elbows and the hands.

def body(s, b, j, wide=0., deep=0., waist=1., tag="cloth", low=-.10, high=.98, collar=None):
    T = j["trunk"]; w = b.shoulders; h = b.hips + .20; bust = .07 if b.woman else 0.
    s.slabs([(T(low), h + wide, .44 + deep), (T(.22), (h - .04) * waist + wide, .40 * waist + .02 + deep), (T(.56), w * .80 + wide, .46 + deep + bust), (T(.70), w * .84 + wide, .47 + deep + bust), (T(.86), w * .90 + wide, .45 + deep), (T(high), w * .62 + wide * .5, .36 + deep * .5)], tag, "trunk")
    if collar:
        for i in range(20): a = i * math.pi / 10; s.ball(add(T(1.02), (math.cos(a) * .40 - .04, math.sin(a) * .46, .06 * math.cos(a) * -1)), collar, tag, 0, "collar")


def sleeves(s, b, j, r1, r2, r3, tag="cloth", to=1., low=None, hand="skin", glove=.24):
    """to is how far down the forearm the sleeve goes, or as far short of the elbow as it's below 0."""
    for q in "rl":
        S, E, H = j[q + " shoulder"], j[q + " elbow"], j[q + " hand"]
        if to < 0:
            s.limb(S, E, .27, .24, low or "skin", q + " upper"); s.limb(S, mix(S, E, 1 + to), r1, r1 * .94, tag, q + " sleeve"); s.limb(E, H, .24, .19, low or "skin", q + " fore")
        else:
            s.limb(S, E, r1, r2, tag, q + " upper"); s.limb(E, H, .25, .19, low or "skin", q + " fore")
            if to > 0: s.limb(E, mix(E, H, to * .96), r2, r3, tag, q + " fore")
        s.ball(add(H, mul(sub(H, E), .10)), glove, hand, 0, q + " hand")


def front(n, p, j, half):
    """Down the middle of the front, half as wide as that."""
    return n[0] > .25 and abs(p[1]) < half


def meshed(p):
    """Mesh, with skin seen between."""
    return "skin" if (math.floor(p[2] * 6) + math.floor((p[0] - p[1]) * 6)) % 2 else "dark"


def top_maker(name):
    def make(b, j):
        s = Solid(); T = j["trunk"]; marks = None
        up = lambda p: (p[2] - T(0)[2]) / max(.2, T(1)[2] - T(0)[2]) if abs(T(1)[2] - T(0)[2]) > .5 else .5
        if name == "padded jacket":
            body(s, b, j, .10, .12, 1.05, collar=.20); sleeves(s, b, j, .43, .40, .34)
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and front(n, p, j, .16): return "light" if abs(p[1]) > .09 else "under"
                if bone == "collar" and n[2] > .55: return "light"
                if bone.endswith("fore") and t > .84 and tag == "cloth": return "dark"
                if bone.endswith("upper") and .50 < t < .64 and tag == "cloth": return "trim"
        elif name == "cropped jacket":
            body(s, b, j, 0, 0, .96, tag="under"); body(s, b, j, .10, .10, 1.04, low=.24, collar=.22); sleeves(s, b, j, .42, .38, .30)
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and tag == "cloth" and front(n, p, j, .34): return "light" if abs(p[1]) > .22 else "under"
                if bone == "collar" and n[2] > .4: return "light"
                if bone == "l upper" and .5 < t < .8 and tag == "cloth": return "dark"
        elif name == "vest":
            body(s, b, j, 0, 0, tag="under"); body(s, b, j, .08, .10, 1.06, low=.02, high=.90); sleeves(s, b, j, .31, .28, .24, "under", hand="skin")
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and tag == "cloth":
                    if front(n, p, j, .07): return "metal"
                    if n[0] > .2 and .30 < abs(p[1]) < .74 and .22 < up(p) < .44: return "dark"
                    if .50 < up(p) < .58: return "trim"
        elif name == "hooded top":
            body(s, b, j, .06, .06, 1.08); sleeves(s, b, j, .38, .35, .28)
            for i in range(14): a = math.radians(70 + i * 17); s.ball(add(T(1.0), (math.cos(a) * .46 - .10, math.sin(a) * .50, .02)), .26, "cloth", 0, "collar")
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and n[0] > .5 and .12 < abs(p[1]) < .20 and up(p) > .70: return "trim"
                if bone == "trunk" and n[0] > .3 and abs(p[1]) < .52 and .16 < up(p) < .20: return "dark"
        elif name == "work shirt":
            body(s, b, j, .02, .02, 1.02, collar=.13); sleeves(s, b, j, .35, .33, .30, to=.0)
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and front(n, p, j, .06): return "dark"
                if bone == "trunk" and n[0] > .4 and .28 < abs(p[1]) < .62 and .62 < up(p) < .74: return "trim"
                if bone.endswith("upper") and t > .88: return "trim"
        elif name == "suit jacket":
            body(s, b, j, .06, .05, 1.0, low=-.22, collar=.12); sleeves(s, b, j, .35, .32, .28)
            def marks(tag, bone, t, n, p):
                if bone in ("trunk", "collar") and n[0] > .2 and up(p) > .48 and abs(p[1]) < (up(p) - .48) * .62: return "trim" if abs(p[1]) < .07 else "under"
                if bone.endswith("fore") and t > .90 and tag == "cloth": return "under"
        elif name == "cyber arm":       #Nobody wears one, but one of the painted outfits has it.
            body(s, b, j, .0, .0, 1.0, high=.94); sleeves(s, b, j, .30, .2, .2, to=-.80, low=None)
            S, E, H = j["r shoulder"], j["r elbow"], j["r hand"]
            s.ball(S, .42, "metal", 0, "arm joint"); s.limb(S, E, .32, .29, "metal", "arm"); s.ball(E, .34, "dark", 0, "arm elbow"); s.limb(E, H, .32, .24, "metal", "arm fore"); s.ball(add(H, mul(sub(H, E), .10)), .27, "dark", 0, "arm hand")
            def marks(tag, bone, t, n, p):
                if bone == "arm fore" and .30 < t < .52: return "light"
                if bone == "arm" and .45 < t < .60: return "dark"
        elif name == "blouse":
            body(s, b, j, .02, .03, .94, collar=.12); sleeves(s, b, j, .35, .34, .24)
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and front(n, p, j, .06): return "trim"
                if bone == "trunk" and up(p) < .12: return "dark"
        elif name == "t-shirt":
            body(s, b, j, .03, .03, 1.04, high=.95); sleeves(s, b, j, .36, .2, .2, to=-.45)
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and n[0] > .45 and abs(p[1]) < .42 and .60 < up(p) < .70: return "trim"
        elif name == "school blazer":
            body(s, b, j, .10, .08, 1.12, low=-.18, collar=.13); sleeves(s, b, j, .39, .36, .33)
            def marks(tag, bone, t, n, p):
                if bone in ("trunk", "collar") and n[0] > .2 and up(p) > .50 and abs(p[1]) < (up(p) - .50) * .7: return "light" if abs(p[1]) < .07 else "under"
                if bone == "trunk" and n[0] > .5 and .26 < p[1] < .48 and .62 < up(p) < .74: return "trim"
        elif name == "cardigan":
            body(s, b, j, .06, .10, 1.12, low=-.16); sleeves(s, b, j, .36, .35, .31)
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and front(n, p, j, .20): return "under" if abs(p[1]) < .13 else "trim"
        elif name == "tight suit":
            body(s, b, j, -.03, -.03, .94, collar=.12); sleeves(s, b, j, .31, .28, .23, hand="dark")
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and n[0] > .5 and .20 < abs(p[1]) < .30: return "light"
                if bone == "trunk" and abs(n[1]) > .78: return "dark"
                if bone == "collar" and t > .7: return "light"
        elif name == "gang jacket":
            body(s, b, j, 0, 0, .98, "dark"); body(s, b, j, .11, .11, 1.06, low=.10, collar=.24); sleeves(s, b, j, .41, .37, .31, to=.92)
            for q, y in (("r", 1), ("l", -1)):
                for i in range(3): p = add(j[q + " shoulder"], (.26 - i * .22, y * .14, .34)); s.limb(p, add(p, (0, y * .08, .24)), .11, .05, "metal", "spike")
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and tag == "cloth" and front(n, p, j, .38): return "metal" if abs(p[1]) > .31 else "dark"
                if bone == "trunk" and tag == "cloth" and n[0] < -.5 and .42 < up(p) < .78 and abs(p[1]) < .42 and .06 < (p[1] * 2.1 + up(p) * 2) % .5 < .30: return "light"
                if bone.endswith("upper") and tag == "cloth" and .40 < t < .58: return "light"
                if bone.endswith("fore") and tag == "cloth" and t > .86: return "metal"
        elif name == "mesh top":
            body(s, b, j, 0, 0, .98, high=.92); sleeves(s, b, j, .29, .26, .21)
            def marks(tag, bone, t, n, p):
                if tag == "cloth" and (bone.endswith("upper") or bone.endswith("fore")): return meshed(p)
                if bone == "trunk" and front(n, p, j, .05): return "metal"
        elif name == "bare":
            body(s, b, j, 0, 0, 1.0, "skin", high=.94); sleeves(s, b, j, .28, .25, .20, "skin")
        elif name in ("coat", "robe", "dress"):
            wide, deep, waist = {"coat": (.09, .10, 1.06), "robe": (.05, .06, 1.02), "dress": (.0, .02, .92)}[name]
            body(s, b, j, wide, deep, waist, collar={"coat": .24, "robe": .13}.get(name))
            if name == "dress": sleeves(s, b, j, .32, .2, .2, to=-.50)
            else: sleeves(s, b, j, .42 if name == "coat" else .37, .38 if name == "coat" else .36, .33, hand="dark" if name == "coat" else "skin")
            def marks(tag, bone, t, n, p):
                if name == "coat":
                    if bone == "trunk" and n[0] > .2 and abs(p[1]) < .30: return "light" if p[1] < -.18 else "under"
                    if bone == "trunk" and .10 < up(p) < .17: return "dark"
                    if bone == "r fore" and t > .3 and n[1] > .8: return "light"
                elif name == "robe":
                    if bone in ("trunk", "collar") and front(n, p, j, .18): return "under" if up(p) > .25 else "cloth"
                    if bone == "trunk" and n[0] > .5 and .30 < p[1] < .54 and .58 < up(p) < .70: return "trim"
                else:
                    if bone == "trunk" and .16 < up(p) < .24: return "dark"
        elif name == "boiler suit":
            body(s, b, j, .06, .06, 1.10, collar=.18); sleeves(s, b, j, .39, .36, .30, hand="dark", glove=.29)
            def marks(tag, bone, t, n, p):
                if bone.endswith("upper") and .60 < t < .84: return "light"
                if bone == "trunk" and front(n, p, j, .05): return "dark"
                if bone == "trunk" and n[0] > .4 and .22 < abs(p[1]) < .56 and .58 < up(p) < .70: return "dark"
                if bone == "trunk" and .02 < up(p) < .09: return "metal" if front(n, p, j, .12) else "dark"
        elif name == "armour":
            body(s, b, j, .02, .02, 1.0, "dark"); body(s, b, j, .12, .12, 1.0, low=.30, high=.92, collar=.18); sleeves(s, b, j, .34, .34, .31, hand="dark", glove=.28)
            for q in "rl": s.ball(add(j[q + " shoulder"], (0, 0, .08)), .50, "cloth", 0, "pad")
            def marks(tag, bone, t, n, p):
                if bone == "trunk" and tag == "cloth" and n[0] > .3 and abs(p[1]) < .30 and .58 < up(p) < .66: return "light"
                if bone.endswith("upper") and t > .70: return "dark"
                if bone.endswith("fore") and .44 < t < .56: return "light"
        return s, marks, None
    return make


TOPS = ("padded jacket", "cropped jacket", "vest", "hooded top", "work shirt", "suit jacket", "blouse", "t-shirt", "school blazer", "cardigan", "tight suit", "mesh top", "gang jacket", "bare")


# Middles, from the waist to the knees.

def seat(s, b, L, tag, wide=0., deep=0., high=.34):
    a = math.radians(L["lean"]); up = (math.sin(a), 0, math.cos(a)); h = L["hips"]
    s.slabs([(add(h, mul(up, -.14)), b.hips + .30 + wide, .46 + deep), (add(h, mul(up, high)), b.hips + .20 + wide, .42 + deep)], tag, "seat")


def thighs(s, L, r1, r2, tag="cloth", to=1.05, bare="skin"):
    for q in "rl":
        H, K = L[q + " hip"], L[q + " knee"]
        if to < 1: s.limb(H, K, .36, .29, bare, q + " thigh")
        s.limb(H, mix(H, K, to), r1, r2, tag, q + " leg")
        if to > 1: s.limb(K, mix(K, L[q + " ankle"], .16), r2, r2 * .97, tag, q + " knee")


def skirt(s, b, L, r, low, tag="cloth", flare=.22, waist=0.):
    """Hangs from the hips over both legs, down to low of the way to the knees and beyond."""
    n = 11; a = math.radians(L["lean"]); h = L["hips"]
    def at(q, t):
        H, K, A = L[q + " hip"], L[q + " knee"], L[q + " ankle"]
        return mix(H, K, t) if t <= 1 else mix(K, A, t - 1)
    for i in range(n * 2 + 1):
        t = low * i / (n * 2); l, m = at("l", t), at("r", t); w = r + flare * t * .4
        #Cloth is as long wherever it is, so what's between the legs isn't as far forward as they are.
        for k in range(9):
            u = k / 8; s.ball(add(mix(l, m, .06 + u * .88), (0, (u - .5) * flare * t, 0)), w * .86, tag, t / low, "skirt")
    seat(s, b, L, tag, waist, waist * .5)


def middle_maker(name):
    def make(b, L):
        s = Solid(); marks = None; shin = "shin"
        belt = lambda p: p[2] > L["hips"][2] + .16 and abs(L["lean"]) < 40
        if name == "cargo trousers":
            seat(s, b, L, "cloth", .04, .02); thighs(s, L, .46, .40)
            for q, y in (("r", 1), ("l", -1)): s.ball(add(mix(L[q + " hip"], L[q + " knee"], .62), (0, y * .26, 0)), .30, "cloth", 0, "pocket")
            def marks(tag, bone, t, n, p): return "dark" if bone == "seat" and belt(p) else ("trim" if bone == "pocket" and n[2] > .35 else None)
        elif name == "slim trousers":
            seat(s, b, L, "cloth"); thighs(s, L, .40, .32)
            def marks(tag, bone, t, n, p): return "dark" if bone == "seat" and belt(p) else None
        elif name == "suit trousers":
            seat(s, b, L, "cloth", .02); thighs(s, L, .43, .37)
            def marks(tag, bone, t, n, p): return "dark" if bone == "seat" and belt(p) else None
        elif name == "shorts":
            seat(s, b, L, "cloth", .05, .03); thighs(s, L, .46, .47, to=.66); shin = "skin"
            def marks(tag, bone, t, n, p): return "trim" if bone.endswith("leg") and t > .90 else None
        elif name == "skirt":
            for q in "rl": s.limb(L[q + " hip"], L[q + " knee"], .34, .29, "skin", q + " thigh")
            skirt(s, b, L, .44, .78, flare=.16); shin = "skin"
            def marks(tag, bone, t, n, p): return "dark" if bone == "seat" and belt(p) else ("trim" if bone == "skirt" and t > .92 else None)
        elif name == "work trousers":
            seat(s, b, L, "cloth", .05, .04); thighs(s, L, .47, .41)
            for q in "rl": s.ball(add(L[q + " knee"], (.10, 0, .02)), .36, "dark", 0, "pad")
            def marks(tag, bone, t, n, p): return "dark" if bone == "seat" and belt(p) else ("trim" if bone == "l leg" and .38 < t < .58 and n[0] > .1 else None)
        elif name == "towel":
            for q in "rl": s.limb(L[q + " hip"], L[q + " knee"], .34, .29, "skin", q + " thigh")
            skirt(s, b, L, .45, .90, flare=.06); shin = "skin"
            def marks(tag, bone, t, n, p): return "trim" if bone == "skirt" and .80 < t < .90 else None
        elif name == "tight trousers":
            seat(s, b, L, "cloth", -.02, -.02); thighs(s, L, .35, .29)
            def marks(tag, bone, t, n, p):
                if bone == "seat" and belt(p): return "dark"
                if bone.endswith("leg") and abs(n[1]) > .86: return "light"
        elif name == "strapped trousers":
            seat(s, b, L, "cloth"); thighs(s, L, .38, .32)
            for q in "rl":
                H, N = L[q + " hip"], L[q + " knee"]
                for t in (.40, .62, .84): s.limb(mix(H, N, t), mix(H, N, t + .07), .43, .42, "metal", q + " strap")
            def marks(tag, bone, t, n, p):
                if bone == "seat" and belt(p): return "metal" if math.floor(p[1] * 6) % 2 else "dark"
                if bone.endswith("strap") and math.floor(p[1] * 7 + p[0] * 7) % 2: return "dark"
        elif name == "mesh leggings":
            seat(s, b, L, "cloth", .05, .04); thighs(s, L, .40, .38, to=.42)
            def marks(tag, bone, t, n, p):
                if bone == "seat" and belt(p): return "dark"
                if bone.endswith("thigh"): return meshed(p)
        elif name == "bare":
            seat(s, b, L, "skin", -.02, -.02, .30); thighs(s, L, .36, .29, "skin"); shin = "skin"
        elif name == "coat":
            seat(s, b, L, "under", .02); thighs(s, L, .40, .36, "under"); skirt(s, b, L, .50, 1.18, flare=.18, waist=.09); shin = "under"
            def marks(tag, bone, t, n, p):
                if bone in ("skirt", "seat") and tag == "cloth" and n[0] > .1 and abs(p[1]) < .26: return "light" if p[1] < -.15 else "under"
        elif name == "robe":
            seat(s, b, L, "under"); thighs(s, L, .38, .34, "under"); skirt(s, b, L, .47, 1.10, flare=.12, waist=.05); shin = "under"
            def marks(tag, bone, t, n, p):
                if bone == "skirt" and n[0] > .3 and abs(p[1]) < .05: return "dark"
        elif name == "dress":
            for q in "rl": s.limb(L[q + " hip"], L[q + " knee"], .34, .29, "skin", q + " thigh")
            skirt(s, b, L, .42, 1.02, flare=.30); shin = "skin"
            def marks(tag, bone, t, n, p): return "trim" if bone == "skirt" and t > .90 else None
        elif name == "boiler suit":
            seat(s, b, L, "cloth", .06, .05, .44); thighs(s, L, .47, .42)
            def marks(tag, bone, t, n, p): return "light" if bone.endswith("knee") and t > .35 else None
        elif name == "armour":
            seat(s, b, L, "dark", .05, .03); thighs(s, L, .40, .36, "dark")
            for q in "rl": s.limb(mix(L[q + " hip"], L[q + " knee"], .30), mix(L[q + " hip"], L[q + " knee"], .78), .46, .42, "cloth", "plate"); s.ball(add(L[q + " knee"], (.08, 0, 0)), .38, "cloth", 0, "cap")
            def marks(tag, bone, t, n, p): return "metal" if bone == "seat" and belt(p) else None
        return s, marks, None
    make.shin = {"shorts": "skin", "skirt": "skin", "mesh leggings": "skin", "towel": "skin", "bare": "skin", "dress": "skin", "coat": "under", "robe": "under"}.get(name, "cloth")
    return make


MIDDLES = ("cargo trousers", "slim trousers", "suit trousers", "shorts", "skirt", "work trousers", "tight trousers", "mesh leggings", "strapped trousers", "towel", "bare")


# Lower legs, from the knees down.  The shin is whatever the middle says is on it.

def legs_maker(name):
    def make(b, L):
        s = Solid(); marks = None
        high, r1, r2, sole = {"heavy boots": (.52, .37, .35, .28), "trainers": (.90, .24, .22, .25), "shoes": (.93, .22, .21, .21), "strapped boots": (.12, .37, .33, .27), "sandals": (1.1, 0, 0, .20), "bare": (1.1, 0, 0, .20), "armour": (.06, .40, .37, .29)}[name]
        foot = {"sandals": "skin", "bare": "skin", "trainers": "trim", "armour": "cloth"}.get(name, "dark")
        for q in "rl":
            K, A, T, H = L[q + " knee"], L[q + " ankle"], L[q + " toe"], L[q + " heel"]
            s.limb(K, A, .33 if name not in ("sandals", "bare") else .31, .25 if name not in ("sandals", "bare") else .23, "shin", q + " shin")
            if high < 1: s.limb(mix(K, A, high), A, r1, r2, foot, q + " boot")
            s.limb(H, T, sole + .02, sole - .03, foot, q + " foot")
        def marks(tag, bone, t, n, p):
            if name == "strapped boots" and bone.endswith("boot") and .25 < (t * 2.6) % 1 < .55: return "metal"
            if name == "trainers" and bone.endswith("foot") and n[2] < -.1: return "dark"
            if name == "sandals" and bone.endswith("foot") and (n[2] < .0 or .45 < t < .65): return "dark"
            if name == "armour" and bone.endswith("boot") and .10 < t < .26: return "light"
            if name == "armour" and bone.endswith("foot"): return "dark"
        return s, marks, None
    return make


LEGS_WORN = ("heavy boots", "trainers", "shoes", "strapped boots", "sandals", "bare", "armour")


# Packs, on the trunk: behind it, but for a sling.

def pack_maker(name):
    def make(b, j):
        s = Solid(); T = j["trunk"]; marks = None; back = -(.46 + .34)
        def at(t, f, y): return add(T(t, f), (0, y, 0))
        def box(lo, hi, near, far, half, tag, r=.16, bone="pack"):
            for t in [lo + (hi - lo) * i / 14 for i in range(15)]:
                for k in range(11):
                    for f in (near, (near * 2 + far) / 3, (near + far * 2) / 3, far): s.ball(at(t, f, half * (k / 5 - 1)), r, tag, (t - lo) / (hi - lo), bone)
        if name == "rucksack":
            box(.28, .92, back + .18, back - .20, .46, "cloth", .22); box(.32, .50, back - .30, back - .40, .30, "cloth", .16, "pocket"); s.limb(at(.98, back, -.5), at(.98, back, .5), .20, .20, "trim", "roll")
            def marks(tag, bone, t, n, p): return "dark" if bone == "pack" and .62 < t < .72 else None
        elif name == "radio pack":
            box(.34, .94, back + .20, back - .16, .44, "metal", .16); s.limb(at(.9, back, -.42), at(1.62, back - .10, -.46), .06, .045, "dark", "aerial")
            def marks(tag, bone, t, n, p):
                if bone == "pack" and n[0] < -.6 and .60 < t < .84 and abs(p[1]) < .30: return "light" if p[1] > .05 else "dark"
                if bone == "pack" and n[0] < -.5 and .20 < t < .40: return "dark"
        elif name == "courier's box":
            box(.26, 1.06, back + .20, back - .56, .58, "cloth", .14)
            def marks(tag, bone, t, n, p): return "light" if bone == "pack" and .44 < t < .60 else None
        elif name == "tool roll":
            s.limb(at(.18, back + .24, -.72), at(.30, back + .24, .72), .25, .25, "cloth", "roll"); s.limb(at(.2, -.2, -.8), at(.95, .46, .55), .06, .06, "dark", "strap"); s.limb(at(.3, back + .2, .62), at(.62, back + .2, .80), .07, .07, "metal", "spanner")
            def marks(tag, bone, t, n, p): return "dark" if bone == "roll" and (t * 4) % 1 < .22 else None
        elif name == "blanket":
            for i in range(26):
                x = (-.9 + i * .19) * b.hip / 3.84; w = (.82 if i < 12 else .70) * (b.shoulders / 1.12) ** .5
                for k in range(9): s.ball((x, w * (k / 4 - 1), .42), .34 + .12 * (1 - abs(k / 4 - 1)), "cloth", i / 25, "blanket")
            def marks(tag, bone, t, n, p): return "trim" if t < .10 else None
        elif name == "baby sling":
            s.slabs([(T(.30, .62), .34, .30), (T(.62, .66), .30, .28)], "cloth", "sling"); s.ball(add(T(.80, .66), (0, .06, 0)), .27, "skin", 0, "baby")
            for y in (-1, 1): s.limb(at(.5, .5, y * .4), at(.98, .1, y * .62), .09, .09, "cloth", "strap")
            def marks(tag, bone, t, n, p): return "trim" if bone == "baby" and n[2] > .5 else None
        return s, marks, None
    return make


PACKS = ("rucksack", "radio pack", "courier's box", "tool roll", "baby sling", "blanket")
LONGS = ("coat", "dress", "robe")               #A top and a middle that are only ever worn together,
WHOLES = ("boiler suit", "armour")              #and so are these.
