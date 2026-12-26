# What people carry, and what lies about: Pictures/People/Things.png.  Run it after changing any, and build.
#
# There's a column for each of THINGS, in the order of EPersonThing in PersonThings.h, seen from in front and under that from behind.  The sheet's left
# half is their colours, and its right half how near each pixel is, as a part of a person's is (people.py).  What's carried hangs from
# where the hands are, and what lies about from the ground it's on.
import math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)) + "/"
sys.path[:0] = [HERE, HERE + "../propmodels"]
from figure import Solid, draw, shaded
from png import writea

LEFT, UP, WIDE, HIGH = 14, 18, 28, 28
NEAR = 8
SKIN, CREAM, TEAL, ORANGE, TAN, BLACK, RED, GREY, GREEN = (206, 152, 118), (196, 188, 160), (82, 128, 132), (214, 118, 52), (150, 118, 78), (34, 38, 42), (150, 62, 52), (112, 122, 124), (92, 124, 82)


def bundle(head, body):
    s = Solid(); s.limb(body[0], body[1], .40, .34, "cloth"); s.ball(head, .38, "skin"); s.ball((head[0] - .10, head[1] * 1.10, head[2] + .10), .36, "hair")
    return s


def disc(s, z, r, tag, ball=.09):
    for i in range(-6, 7):
        for j in range(-6, 7):
            x, y = i * r / 6, j * r / 6
            if x * x + y * y <= r * r: s.ball((x, y, z), ball, tag)
    return s


def meal(): s = disc(Solid(), .10, .52, "light"); s.ball((.05, .12, .22), .24, "trim"); s.ball((-.10, -.18, .20), .22, "metal"); return s
def food(): return Solid().slabs([((0, -.22, .12), .22, .20), ((0, -.22, .62), .22, .20)], "trim").limb((.05, .34, .14), (.05, .34, .46), .19, .19, "metal").ball((.05, .34, .60), .12, "light")
def bag(): return Solid().slabs([((0, 0, .10), .46, .26), ((0, 0, .85), .50, .28)], "cloth").ball((.05, -.22, 1.10), .20, "metal").ball((.02, .18, 1.08), .18, "trim").limb((0, -.38, 1.0), (0, .38, 1.0), .05, .05, "dark")
def rubbish(): return Solid().ball((.1, .30, .16), .20, "light").ball((-.25, -.15, .14), .18, "trim").ball((.30, -.28, .10), .13, "metal").limb((-.35, .25, .08), (-.05, .55, .08), .09, .09, "dark")
def sack(): return Solid().slabs([((0, 0, .34), .62, .42), ((0, 0, .85), .46, .36)], "dark").ball((0, 0, 1.28), .15, "dark").ball((.05, .10, 1.42), .10, "dark")
def washing(): return Solid().ball((0, -.30, .28), .34, "cloth").ball((.1, .28, .26), .33, "trim").ball((-.12, .05, .50), .30, "light").ball((.32, .02, .22), .24, "metal")

def drink(): return Solid().limb((.10, .10, .06), (.10, .10, .46), .20, .22, "light").limb((.10, .10, .62), (.10, .10, .66), .23, .23, "metal").limb((.10, .10, -.06), (.10, .10, -.02), .22, .22, "dark")


#(name, model, the colour of each tag)
THINGS = [
    ("baby held", lambda: bundle((.05, -.72, .30), ((.05, -.30, .12), (.05, .62, .06))), {"skin": SKIN, "hair": (74, 52, 40), "cloth": CREAM}),
    ("baby lying", lambda: bundle((-.78, 0, .40), ((-.25, 0, .34), (.75, 0, .30))), {"skin": SKIN, "hair": (74, 52, 40), "cloth": TEAL}),
    ("food", food, {"trim": ORANGE, "metal": GREY, "light": CREAM}),
    ("meal", meal, {"light": (188, 190, 178), "trim": ORANGE, "metal": GREEN}),
    ("bag", bag, {"cloth": TAN, "metal": GREEN, "trim": RED, "dark": BLACK}),
    ("rubbish", rubbish, {"light": CREAM, "trim": RED, "metal": GREY, "dark": TAN}),
    ("sack", sack, {"dark": (46, 52, 56)}),
    ("washing", washing, {"cloth": TEAL, "trim": RED, "light": CREAM, "metal": GREY}),
    ("drink", drink, {"light": (222, 104, 150), "metal": GREY, "dark": BLACK}),
]


def main():
    n = len(THINGS); page = [[(0, 0, 0, 0)] * (WIDE * n * 2) for _ in range(HIGH * 2)]
    for i, (name, model, colours) in enumerate(THINGS):
        for back in (0, 1):
            px = draw(model(), back, WIDE, HIGH, (LEFT, UP)); lit = shaded(px)
            for (x, y), (tag, v) in lit.items():
                if x in (0, WIDE - 1) or y in (0, HIGH - 1): print("%s goes to the edge" % name)
                b = px[x, y][1]; v = min(1.2, .45 + b * .8) if tag == "light" else v
                near = (px[x, y][2] + .08333 * (y + .5 - UP)) / .82073; g = max(1, min(255, int(128 + near * NEAR + .5)))
                page[back * HIGH + y][i * WIDE + x] = tuple(min(255, int(c * v)) for c in colours[tag]) + (255,)
                page[back * HIGH + y][(n + i) * WIDE + x] = (g, g, g, 255)
    writea(HERE + "../../Pictures/People/Things.png", page)


if __name__ == "__main__": main()
