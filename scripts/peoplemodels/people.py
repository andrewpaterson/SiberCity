# Every part of a person in every pose: Pictures/People/<slot>/<style>.png, and where they join, PeopleTables.h and .cpp.
# people.py              : makes them all, in about a minute.
# people.py "suit jacket": only that style's sheet.
#
# A sheet's columns are a slot's frames.  Its rows are, for each build, seen from the front and from behind.  Its left half is the parts in set
# colours (figure.py), and its right half how near each pixel is: 128, and 8 for each fine cell further south and east than the joint it hangs from.
import math, os, sys, time
from multiprocessing import Pool
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path[:0] = [HERE, HERE + "../propmodels"]
import paint, poses, wardrobe as W
from figure import SET, draw, seen, shaded
from png import writea

LIB = HERE + "../../Libraries/SiberCityLib/"
PICTURES = HERE + "../../Pictures/People/"
BUILDS = (("Man", poses.MAN), ("Woman", poses.WOMAN), ("Child", poses.CHILD))
LEG_FRAMES = [(k, f) for k, n in poses.LEGS.items() for f in range(n)]
#(what it's called, arms, frame, lean, the head's frame, the pack's)
ARM_FRAMES = [("Down", "down", 0, 0, 0, 0)] + [("Swinging", "swinging", f, 3, 0, 0) for f in range(8)] + [("Pumping", "pumping", f, 13, 0, 1) for f in range(8)] + [
    ("Forward", "forward", 0, 0, 0, 0), ("ToHead", "to head", 0, 0, 0, 0), ("Reaching", "reaching", 0, 0, 0, 0), ("InPockets", "in pockets", 0, 0, 0, 0),
    ("RunForward", "forward", 0, 13, 0, 1), ("CrouchForward", "forward", 0, 24, 0, 2), ("CrouchReaching", "reaching", 0, 24, 0, 2), ("Lying", "down", 0, -90, 1, 3)]
PACK_LEANS = (0, 13, 24, -90)
#The pairs that mean something: (name, legs, arms)
POSES = [("Standing", "standing", "Down"), ("StandingForward", "standing", "Forward"), ("StandingToHead", "standing", "ToHead"), ("StandingReaching", "standing", "Reaching"), ("StandingInPockets", "standing", "InPockets"),
         ("Leaning", "leaning", "Down"), ("LeaningToHead", "leaning", "ToHead"), ("LeaningInPockets", "leaning", "InPockets"),
         ("Walking", "walking", "Swinging"), ("WalkingForward", "walking", "Forward"), ("WalkingToHead", "walking", "ToHead"), ("WalkingInPockets", "walking", "InPockets"),
         ("Dawdling", "dawdling", "Down"), ("DawdlingToHead", "dawdling", "ToHead"), ("DawdlingInPockets", "dawdling", "InPockets"),
         ("Running", "running", "Pumping"), ("RunningForward", "running", "RunForward"),
         ("Sitting", "sitting", "Down"), ("SittingForward", "sitting", "Forward"), ("SittingToHead", "sitting", "ToHead"), ("SittingReaching", "sitting", "Reaching"),
         ("CrouchingForward", "crouching", "CrouchForward"), ("CrouchingReaching", "crouching", "CrouchReaching"), ("Lying", "lying", "Lying")]
SLOTS = {"Legs": W.LEGS_WORN, "Middle": W.MIDDLES + W.LONGS + W.WHOLES, "Top": W.TOPS + W.LONGS + W.WHOLES, "Pack": W.PACKS, "Head": W.HEADS}
FRAMES = {"Legs": len(LEG_FRAMES), "Middle": len(LEG_FRAMES), "Top": len(ARM_FRAMES), "Pack": len(PACK_LEANS), "Head": 2}
#How far a slot's pictures reach from its joint, which is the feet's place, the hips or the middle of the skull: left, up, right and down.
REACH = {"Legs": (24, 30, 30, 14), "Middle": (22, 36, 28, 8), "Top": (26, 26, 28, 16), "Pack": (26, 26, 26, 20), "Head": (12, 14, 12, 14)}
NEAR = 8
LEVELS = 95     #A set colour's 1, at full brightness.


def cname(n): return "".join(w[0].upper() + w[1:].lower() for w in n.replace("'", "").replace("-", " ").split())


def joints(b, slot, i):
    """What a slot's maker takes, for a frame."""
    if slot in ("Legs", "Middle"): return poses.legs(b, *LEG_FRAMES[i])
    if slot == "Top": _, k, f, lean, _, _ = ARM_FRAMES[i]; return poses.arms(b, k, f, lean)
    return poses.arms(b, "down", 0, PACK_LEANS[i])


def render(a):
    """A style's picture for a build and a frame: {(x, y): (tag, brightness, how near)}, from its joint."""
    slot, style, build, frame, back = a; b = BUILDS[build][1]; l, u, r, d = REACH[slot]
    if slot == "Head": s, m, k = W.head_maker(style)(b.head); s = s if frame == 0 else W.laid(s)
    else: s, m, k = {"Legs": W.legs_maker, "Middle": W.middle_maker, "Top": W.top_maker, "Pack": W.pack_maker}[slot](style)(b, joints(b, slot, frame))
    if slot == "Head" and frame == 1: m, k = W.stood(m), W.stood(k)
    px = draw(s, back, l + r, u + d, (l, u), marks=m, keep=k); drawn = shaded(px, levels=paint.LEVELS)
    spots = paint.BEST.get((slot.lower(), style, int(back)), (0, []))[1]; carried = paint.carry(spots, px); out = {}
    for (x, y), (tag, v) in drawn.items():
        r_ = carried.get((x, y))
        if r_ is not None and tag != "light": v = v * .3 + min(1.5, r_) * .7 * (1 if v > .45 else .7)
        #As much further south and east as that's seen to be: n is how near it is, and y where it's seen.
        n = px[x, y][2]; s_ = (n + .08333 * (y + .5 - u)) / .82073
        out[x, y] = (tag, min(1.32, max(.15, v)), s_)
    return out


def start(): paint.BEST = paint.load()


def sheet(slot, style, pics):
    l, u, r, d = REACH[slot]; w, h, n = l + r, u + d, FRAMES[slot]
    page = [[(0, 0, 0, 0)] * (w * n * 2) for _ in range(h * len(BUILDS) * 2)]
    for (build, frame, back), px in pics.items():
        X, Y = frame * w, (build * 2 + back) * h
        for (x, y), (tag, v, s) in px.items():
            page[Y + y][X + x] = tuple(int(c * v * LEVELS + .5) for c in SET[tag]) + (255,); g = max(1, min(255, int(128 + s * NEAR + .5))); page[Y + y][X + w * n + x] = (g, g, g, 255)
    os.makedirs(PICTURES + slot, exist_ok=True); writea(PICTURES + slot + "/" + style + ".png", page)


def place(p, back):
    """A joint's place from another's, on the screen, and how much further south and east."""
    x, y, _ = seen(p, back); return round(x), round(y), round((-1 if back else 1) * (p[0] + p[1]) * NEAR)


def tables():
    text = open(LIB + "PropBoxes.cpp", encoding="utf-8").read(); head = text[:text.index("#include")]; bar = "/" * 74 + "\n"
    h = head + "#ifndef __PEOPLE_TABLES_H__\n#define __PEOPLE_TABLES_H__\n#include \"StandardLib/BaseObject.h\"\n\n\n//Written by scripts/peoplemodels/people.py, as the pictures in Pictures/People are.  Change them there.\n\n\n".replace('#include "StandardLib/BaseObject.h"', '#include "BaseLib/PrimitiveTypes.h"')
    def enum(name, prefix, items, last="Max"): return "enum %s\n{\n%s\n\n\t%s_%s,\n};\n\n\n" % (name, "\n".join("\t%s_%s," % (prefix, i) for i in items), prefix, last)
    h += enum("EPersonBuild", "PB", [n for n, _ in BUILDS]) + "//What's put together to make a person.\n" + enum("EPersonSlot", "PS", SLOTS) + "//What a pixel of one is of.  A shin is whatever the middle over it has there.\n" + enum("EPersonTag", "PT", [t.capitalize() for t in list(SET)])
    for slot, prefix in (("Head", "WH"), ("Top", "WT"), ("Middle", "WM"), ("Legs", "WL"), ("Pack", "WP")): h += enum("EPerson" + slot, prefix, [cname(s) for s in SLOTS[slot]])
    h += "//Legs and arms, in the pairs that mean something.\n" + enum("EPersonPose", "PO", [n for n, _, _ in POSES])
    h += "#define PERSON_LEG_FRAMES\t\t%d\n#define PERSON_ARM_FRAMES\t\t%d\n#define PERSON_FACES\t\t\t2\t\t//Seen from the front, and from behind.\n#define PERSON_NEAR_UNITS\t\t%d\t\t//Of a fine cell further south and east.\n#define PERSON_NEAR_MIDDLE\t\t128\n#define PERSON_FULL_COLOUR\t\t%d\t\t//A set colour's brightest part, at 100 percent.\n\n\n" % (len(LEG_FRAMES), len(ARM_FRAMES), NEAR, LEVELS * 2)
    h += "//Which of its slot's frames a pose is, from one and for as many as a walk has.\nstruct SPersonPose\n{\n\tuint8\tuiLegs;\n\tuint8\tuiLegFrames;\n\tuint8\tuiArms;\n\tuint8\tuiArmFrames;\n};\n\n\n"
    h += "//Where a joint is from another, in pixels, and in PERSON_NEAR_UNITS.\nstruct SPersonJoint\n{\n\tint8\tiX;\n\tint8\tiY;\n\tint8\tiNear;\n};\n\n\n"
    h += "//How a slot's sheets are laid out: how many frames, and how far a picture goes from its joint.\nstruct SPersonSlot\n{\n\tconst char*\t\t\tszFolder;\n\tconst char* const*\tpaszStyles;\n\tuint8\t\t\t\tuiStyles;\n\tuint8\t\t\t\tuiFrames;\n\tuint8\t\t\t\tuiLeft;\n\tuint8\t\t\t\tuiUp;\n\tuint8\t\t\t\tuiWidth;\n\tuint8\t\t\t\tuiHeight;\n};\n\n\n"
    h += "extern const SPersonPose\tgasPersonPoses[PO_Max];\nextern const SPersonSlot\tgasPersonSlots[PS_Max];\nextern const SPersonJoint\tgaaasPersonHips[PB_Max][PERSON_FACES][PERSON_LEG_FRAMES];\t\t//From the feet's place.\nextern const SPersonJoint\tgaaasPersonHeads[PB_Max][PERSON_FACES][PERSON_ARM_FRAMES];\t\t//From the hips.\nextern const SPersonJoint\tgaasPersonHands[PB_Max][PERSON_FACES];\t\t//What's carried in front, from the hips.\nextern const uint8\t\t\tgauiPersonHeadFrames[PERSON_ARM_FRAMES];\nextern const uint8\t\t\tgauiPersonPackFrames[PERSON_ARM_FRAMES];\nextern const uint8\t\t\tgauiPersonShins[WM_Max];\t\t//EPersonTag, that a middle has on the shins under it.\n\n\n#endif // __PEOPLE_TABLES_H__\n"
    c = head + "#include \"PeopleTables.h\"\n\n\n//Written by scripts/peoplemodels/people.py, as the pictures in Pictures/People are.  Change them there.\n\n\n"
    first = {k: [f for f, _ in LEG_FRAMES].index(k) for k in poses.LEGS}; names = [a[0] for a in ARM_FRAMES]
    c += "const SPersonPose\tgasPersonPoses[PO_Max] =\n{\n" + "".join("\t{%d, %d, %d, %d},\t//%s\n" % (first[l], poses.LEGS[l], names.index(a), names.count(a), n) for n, l, a in POSES) + "};\n\n\n"
    for slot, styles in SLOTS.items(): c += "static const char* const\tgasz%sStyles[] =\n{\n" % slot + "".join('\t"%s",\n' % s for s in styles) + "};\n\n\n"
    c += "const SPersonSlot\tgasPersonSlots[PS_Max] =\n{\n" + "".join('\t{"%s", gasz%sStyles, %d, %d, %d, %d, %d, %d},\n' % (s, s, len(SLOTS[s]), FRAMES[s], REACH[s][0], REACH[s][1], REACH[s][0] + REACH[s][2], REACH[s][1] + REACH[s][3]) for s in SLOTS) + "};\n\n\n"
    def joint_table(name, size, of):
        o = "const SPersonJoint\t%s[PB_Max][PERSON_FACES][%s] =\n{\n" % (name, size)
        for _, b in BUILDS:
            o += "\t{\n" + "".join("\t\t{%s},\n" % ", ".join("{%d, %d, %d}" % place(p, back) for p in of(b)) for back in (0, 1)) + "\t},\n"
        return o + "};\n\n\n"
    c += joint_table("gaaasPersonHips", "PERSON_LEG_FRAMES", lambda b: [poses.legs(b, *f)["hips"] for f in LEG_FRAMES])
    c += joint_table("gaaasPersonHeads", "PERSON_ARM_FRAMES", lambda b: [poses.arms(b, a[1], a[2], a[3])["head"] for a in ARM_FRAMES])
    hands = lambda b: (lambda a: tuple((p + q) / 2 for p, q in zip(a["l hand"], a["r hand"])))(poses.arms(b, "forward"))
    c += "const SPersonJoint\tgaasPersonHands[PB_Max][PERSON_FACES] =\n{\n" + "".join("\t{%s},\n" % ", ".join("{%d, %d, %d}" % place(hands(b), back) for back in (0, 1)) for _, b in BUILDS) + "};\n\n\n"
    c += "const uint8\tgauiPersonHeadFrames[PERSON_ARM_FRAMES] = {%s};\nconst uint8\tgauiPersonPackFrames[PERSON_ARM_FRAMES] = {%s};\n\n\n" % (", ".join(str(a[4]) for a in ARM_FRAMES), ", ".join(str(a[5]) for a in ARM_FRAMES))
    c += "const uint8\tgauiPersonShins[WM_Max] = {%s};\n" % ", ".join("PT_" + W.middle_maker(s).shin.capitalize() for s in SLOTS["Middle"])
    for f, t in (("PeopleTables.h", h), ("PeopleTables.cpp", c)):
        t = t.replace("PropBoxes", "PeopleTables")
        if not os.path.exists(LIB + f) or open(LIB + f, encoding="utf-8").read() != t: open(LIB + f, "w", encoding="utf-8", newline="\n").write(t)


def main(only):
    t = time.time(); work = [(slot, style, b, f, back) for slot, styles in SLOTS.items() for style in styles if not only or style in only for b in range(len(BUILDS)) for f in range(FRAMES[slot]) for back in (0, 1)]
    with Pool(12, start) as pool: done = pool.map(render, work, 16)
    by = {}
    for (slot, style, b, f, back), px in zip(work, done): by.setdefault((slot, style), {})[b, f, back] = px
    for (slot, style), pics in by.items():
        sheet(slot, style, pics); l, u, r, d = REACH[slot]
        for k, px in pics.items():
            if any(x in (0, l + r - 1) or y in (0, u + d - 1) for x, y in px): print("%s %s: %s goes to the edge" % (slot, style, k))
    if not only: tables()
    print("%d pictures of %d styles, %ds" % (len(work), len(by), time.time() - t))


if __name__ == "__main__": main(sys.argv[1:])
