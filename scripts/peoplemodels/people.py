# Which frames people's parts are drawn in, and where their joints are, for the scripts in ../peoplepainted.
# Tools/PaintCity makes the parts themselves, and has the same tables: PeopleSheets.cpp and PeopleTableText.cpp.
import os
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
from figure import seen

LIB = HERE + "../../Libraries/SiberCityLib/"
PICTURES = HERE + "../../Pictures/People/"
#(what it's called, arms, frame, lean, the head's frame, the pack's)
ARM_FRAMES = [("Down", "down", 0, 0, 0, 0)] + [("Swinging", "swinging", f, 3, 0, 0) for f in range(8)] + [("Pumping", "pumping", f, 13, 0, 1) for f in range(8)] + [
    ("Forward", "forward", 0, 0, 0, 0), ("ToHead", "to head", 0, 0, 0, 0), ("Reaching", "reaching", 0, 0, 0, 0), ("InPockets", "in pockets", 0, 0, 0, 0),
    ("RunForward", "forward", 0, 13, 0, 1), ("CrouchForward", "forward", 0, 24, 0, 2), ("CrouchReaching", "reaching", 0, 24, 0, 2), ("Lying", "down", 0, -90, 1, 3)]
#The pairs that mean something: (name, legs, arms)
POSES = [("Standing", "standing", "Down"), ("StandingForward", "standing", "Forward"), ("StandingToHead", "standing", "ToHead"), ("StandingReaching", "standing", "Reaching"), ("StandingInPockets", "standing", "InPockets"),
         ("Leaning", "leaning", "Down"), ("LeaningToHead", "leaning", "ToHead"), ("LeaningInPockets", "leaning", "InPockets"),
         ("Walking", "walking", "Swinging"), ("WalkingForward", "walking", "Forward"), ("WalkingToHead", "walking", "ToHead"), ("WalkingInPockets", "walking", "InPockets"),
         ("Dawdling", "dawdling", "Down"), ("DawdlingToHead", "dawdling", "ToHead"), ("DawdlingInPockets", "dawdling", "InPockets"),
         ("Running", "running", "Pumping"), ("RunningForward", "running", "RunForward"),
         ("Sitting", "sitting", "Down"), ("SittingForward", "sitting", "Forward"), ("SittingToHead", "sitting", "ToHead"), ("SittingReaching", "sitting", "Reaching"),
         ("CrouchingForward", "crouching", "CrouchForward"), ("CrouchingReaching", "crouching", "CrouchReaching"), ("Lying", "lying", "Lying")]
NEAR = 8


def cname(n): return "".join(w[0].upper() + w[1:].lower() for w in n.replace("'", "").replace("-", " ").split())


def place(p, back):
    """A joint's place from another's, on the screen, and how much further south and east."""
    x, y, _ = seen(p, back); return round(x), round(y), round((-1 if back else 1) * (p[0] + p[1]) * NEAR)
