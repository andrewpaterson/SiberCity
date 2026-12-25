# Where the joints are in each pose.  Legs and arms are chosen separately: see Part C of IndoorsPeopleAndBehaviourPlan.txt.
import math
from figure import add, bend, mix, mul, sub, swing

#Frames of each.  A walk's are PERSON_FRAME_UNITS of ground apart, 54 / 64 of a fine cell.
LEGS = {"standing": 1, "leaning": 1, "walking": 8, "dawdling": 8, "running": 8, "sitting": 1, "crouching": 1, "lying": 1}
ARMS = {"down": 1, "swinging": 8, "pumping": 8, "forward": 1, "to head": 1, "reaching": 1, "in pockets": 1}


class Build:
    """How long someone's bones are."""
    def __init__(self, thigh, shin, ankle, hips, shoulders, trunk, neck, upper, fore, head, woman=False):
        self.thigh, self.shin, self.ankle, self.hips, self.shoulders = thigh, shin, ankle, hips, shoulders
        self.trunk, self.neck, self.upper, self.fore, self.head = trunk, neck, upper, fore, head
        self.woman = woman; self.hip = thigh + shin + ankle - .04       #How high the hips are, standing.


MAN = Build(1.80, 1.72, .36, .40, 1.12, 2.24, .30, 1.32, 1.20, .66)
CHILD = Build(1.08, 1.04, .28, .30, .72, 1.44, .20, .86, .78, .56)      #Two thirds as high, and their head isn't.
WOMAN = Build(1.76, 1.68, .34, .42, .94, 2.12, .30, 1.22, 1.10, .64, True)


def legs(build, kind, frame=0):
    """{"hips", "l hip", "l knee", "l ankle", "l toe", ...}: r is the right, at y > 0."""
    j = {}; high = build.hip; at = [0., 0.]; lean = 0.; feet = {}

    def stride(phase, step, lift, run=False):
        """Where a foot is, how high its ankle is and how its toe points: on the ground for the first half."""
        p = phase % 8
        if p < 4: return step * (2 - p), 0., 0.
        t = (p - 4) / 4; return step * (-2 + 4 * (t * t * (3 - 2 * t))), lift * math.sin(math.pi * min(1, t * 1.15)), (-38 if run else -24) * (1 - t) + 16 * t * (1 - t) * 4 * (t > .5)
    if kind in ("walking", "dawdling", "running"):
        short = build.hip / MAN.hip; step, lift, drop, bob = {"walking": (.84, .55, .16, .10), "dawdling": (.52, .30, .07, .05), "running": (1.02, 1.50, .34, .20)}[kind]
        step, lift, drop, bob = step * short, lift * short, drop * short, bob * short
        for s, off in (("r", 0), ("l", 4)):
            x, up, toe = stride(frame + off, step, lift, kind == "running")
            feet[s] = (x, build.ankle + up, toe)
        high -= drop + bob * math.cos(frame * math.pi / 2)
        lean = {"walking": 3, "dawdling": 5, "running": 13}[kind]
        at[0] = -.05
    elif kind == "sitting":
        high = 2.25 if build.hip > 3 else 1.9; feet = {"r": (build.thigh - .08, build.ankle, 0), "l": (build.thigh - .18, build.ankle, 0)}
    elif kind == "crouching":
        high = build.hip * .4; feet = {"r": (.75, build.ankle, 0), "l": (-.55, build.ankle + .35, -45)}; lean = 24
    elif kind == "leaning":
        at[0] = -.35; feet = {"r": (.55, build.ankle, 0), "l": (.05, build.ankle, 0)}; high -= .10; lean = -5
    else:
        feet = {"r": (.10, build.ankle, 0), "l": (-.06, build.ankle, 0)}
    j["hips"] = (at[0], at[1], high); j["lean"] = lean
    for s, y in (("r", 1), ("l", -1)):
        hip = add(j["hips"], (0, y * build.hips, 0)); x, z, toe = feet[s]; wide = .46 if kind in ("standing", "sitting", "leaning") else .34
        ankle = (x, y * wide, z); d = sub(ankle, hip); n = math.sqrt(sum(v * v for v in d)); most = build.thigh + build.shin - .02
        if n > most: ankle = add(hip, mul(d, most / n))
        j[s + " hip"], j[s + " ankle"] = hip, ankle
        j[s + " knee"] = bend(hip, ankle, build.thigh, build.shin, (1, y * .12, 0))
        a = math.radians(toe); j[s + " toe"] = add(ankle, (.62 * math.cos(a), y * .08, .62 * math.sin(a) - build.ankle * .62))
        j[s + " heel"] = add(ankle, (-.12, 0, -build.ankle * .62))
    if kind == "lying":
        #On their back, their head to -x, .
        for s, y in (("r", 1), ("l", -1)):
            j[s + " hip"] = (0, y * build.hips, .45); j[s + " knee"] = (build.thigh, y * .42, .55); j[s + " ankle"] = (build.thigh + build.shin, y * .40, .40)
            j[s + " toe"] = (build.thigh + build.shin + .15, y * .5, 1.0); j[s + " heel"] = (build.thigh + build.shin + .1, y * .4, .25)
        j["hips"] = (0, 0, .45); j["lean"] = -90
    return j


def trunk(build, lean, hips=(0, 0, 0)):
    """The spine's points from the hips up, leant that many degrees forward: a function of how far up, of 1 at the shoulders."""
    a = math.radians(lean); up = (math.sin(a), 0, math.cos(a)); out = (math.cos(a), 0, -math.sin(a))

    def at(t, forward=0.): return add(add(hips, mul(up, build.trunk * t)), mul(out, forward))
    return at


def arms(build, kind, frame=0, lean=0., hips=(0, 0, 0)):
    """The shoulders, elbows and hands, and the trunk they're on."""
    at = trunk(build, lean, hips); j = {"trunk": at, "neck": at(1.0), "head": add(at(1.0 + build.neck / build.trunk), (0, 0, build.head * .82))}
    c = math.cos(frame * math.pi / 4)
    for s, y in (("r", 1), ("l", -1)):
        turn = {"swinging": -y * c * .16, "pumping": -y * c * .26}.get(kind, 0.)        #The shoulders go against the hips.
        shoulder = add(at(.93), (turn, y * (build.shoulders - .16), 0)); out = 9 * y
        if kind == "swinging": u, f = -y * c * 24 + 2, 16 + max(0, -y * c) * 14
        elif kind == "pumping": u, f = -y * c * 46 - 4, 88
        elif kind == "forward": u, f, out = 14, 72, 3 * y
        elif kind == "to head" and y > 0: u, f, out = 38, 122, 10
        elif kind == "reaching" and y > 0: u, f, out = 62, 18, 2
        elif kind == "in pockets": u, f, out = -20, 42, 17 * y
        else: u, f = 2, 12
        if lean == -90: u, f, out = 122, 6, 5 * y       #Beside them, on what they lie on.
        elbow = add(shoulder, swing(build.upper, u + lean * .4, out))
        inward = {"forward": -18, "to head": -26, "in pockets": -30}.get(kind, -5) * y if not (kind == "to head" and y < 0) else -5 * y
        hand = add(elbow, swing(build.fore, u + f + lean * .4, inward))
        j[s + " shoulder"], j[s + " elbow"], j[s + " hand"] = shoulder, elbow, hand
    return j
