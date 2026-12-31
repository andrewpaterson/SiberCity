"""The city's trees in layers: TreeBuilder's drawings of a trunk and its groups of branches, in the game's size and colours.

    python3 trees.py <TreeBuilder> <work folder> all|<tree>...

For each tree and stage it writes plants/layers/<tree> <stage>.png (birch lush 2.png), with each turn's layers packed in a square of its own that PixelLab can take whole,
and for each tree plants/layers/<tree>.txt, which says where each layer is on that and where it goes.  The trees put together are in <work
folder>/whole.  TreeBuilder's own drawings are kept in
the work folder and used again: delete a tree's to have it drawn anew.  README.md, next to this, has the rest.
"""
import os
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor

from PIL import Image

LAYERS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "plants", "layers")
STAGES = ("lush", "well", "thin", "dying", "dead")
SCALE = 4                       # TreeBuilder's pixels to one of the game's
RAYS = 10
TURN = (188, 224)               # a turn of TreeBuilder's at scale 1,
FOOT = (94, 180)                # and where its trunk stands in it
LARGE = (128, 144, 140, 13)     # wide, high, the row the trunk stands on, layers
STREET = (60, 88, 82, 7)
SHRUB = (60, 60, 54, 4)
SHEET = 256                     # each turn's, both ways: the most that PixelLab takes
GAP = 2                         # between the layers on it
INK = (12, 16, 16)
LOOSE = 6                       # pixels: a group this small that touches nothing is left out
STEM = 5                        # how much of a large bush's stem shows below its leaves


def ramp(colours):
    return [tuple(int(colour[i:i + 2], 16) for i in (0, 2, 4)) for colour in colours.split()]


SAGE = ramp("2a3322 424e2e 5e6a3c 7c8650 a0a36c")
STRAW = ramp("3a2c20 5a4630 7a6040 987c54 b4986c")
RUST = ramp("321a14 4e2a1c 6e4028 8c5a38 a87a50")
BROWN = ramp("1c1416 33262a 4c3a38 69524a 8a6f60 a68c78")
GREY = ramp("241c1c 3c3230 574a46 746660 92847c aea298")
DEAD = ramp("111012 1e1c1f 2f2c2f 423e40 58524f 706862")


class Tree:
    """How a tree's drawn, and its colours.  high is its height in pixels where it isn't TreeBuilder's own.  A bush has leaves to the ground, and a pale
    tree has light bark even in its own shade.  loose is LOOSE, or more where whole sprays hang by stalks too thin to show.  stem is how much of a bush's
    shows below its leaves, and one with none has a thin one behind them.  twigs is how much of a pixel has to be wood for it to show.  is_flower and
    is_leaf say which a pixel of the drawing is, where a tree's aren't told as the others' are."""

    def __init__(self, options, leaves, wood, flowers=None, size=LARGE, high=None, bush=False, pale=False, dead=None, loose=LOOSE, stem=STEM, twigs=.30, is_flower=None,
                 is_leaf=None, stages=STAGES):
        self.options = options
        self.leaves = dict(zip(STAGES, leaves))
        self.flowers = dict(zip(STAGES, flowers or ()))
        self.wood = wood
        self.size = size
        self.high = high
        self.bush = bush
        self.pale = pale
        self.dead = dead or DEAD
        self.loose = loose
        self.stem = stem
        self.twigs = twigs
        self.is_flower = is_flower
        self.is_leaf = is_leaf
        self.stages = stages


BIRCH = [ramp("0b2a12 15431a 26631d 47861f 78ab35 a9cc4e d8e87a"), ramp("16301a 284a20 446726 66852f 90a644 b9c45f dcdc88"), SAGE, STRAW]
OAK = [ramp("08190e 0f2a16 183f1d 285825 41712f 638a40"), ramp("121f12 203318 344620 4d5c29 6b7338 8a8b4e"), SAGE, RUST]
OAK_2 = [ramp("081a18 0f2b26 183e34 285444 416e58 668a70"), ramp("111f1b 1d332b 2f4638 465a47 627158 828a6c"), SAGE, RUST]
PLANE = [ramp("102a12 1b451b 2c6224 467f32 6c9c46 9aba64"), ramp("1c2e18 304a22 4a642e 687e3c 8c9a50 b0b46e"), SAGE, RUST]
CHERRY = [ramp("18301a 28491f 40662b 608338 86a04c"), ramp("20301c 354a26 506434 707e44 949a5a"), SAGE, STRAW]
CHERRY_FLOWERS = [ramp("5a1c3c 8c305c b84a7c d86c9a ec96b8 f8c2d4"), ramp("552440 80385e a8547c c8769a dc9cb6 ecc4d0"), ramp("443244 645066 86708a a690a8 c4b0c2"), STRAW]
WILLOW = [ramp("26300e 3e4c14 5c6c1e 7e8c2c a4ae46 c8cc70"), ramp("2c300f 484a18 666624 868432 a8a24c c6be72"), SAGE, STRAW]
GINKGO = [ramp("6a300a 9c4c0c c87010 e8981a f8bc34 fcdc70"), ramp("66300f 925014 ba7020 d89234 e8b050 f0cc80"), ramp("4c3420 6e4e2c 926c3c b48c52 ccac74"), RUST]
POPLAR = [ramp("0a2420 10392a 1c5430 327234 5c943c 94bc50"), ramp("142822 224030 385a36 56743e 7c904a a4ae62"), SAGE, STRAW]
PINE = [ramp("0c2024 143236 20484a 34625e 527e74 7c9e8e"), ramp("162624 263a36 3c524a 586c5c 7a8870 9ea488"), SAGE, RUST]
JACARANDA = [ramp("16281c 21402a 2f5a34 447640 5f9450 86b06c"), ramp("16281c 21402a 2f5a34 447640 5f9450 86b06c"), ramp("26301f 3c4a2e 566342 727c56 90966e"), STRAW]
JACARANDA_FLOWERS = [ramp("2e2350 45347a 5d489c 7760b8 9079cc ab98de c9bcf0")] * 2 + [ramp("30284a 4c406a 685a86 8476a0 9e92b6 b8aecb"), STRAW]
STINKWOOD = [ramp("12301f 1c4527 2c6033 437c3e 65994b 94bb68"), ramp("1a3020 294629 405f33 5b7a40 7d9750 a5b56f"), SAGE, STRAW]
HOOK_THORN = [ramp("20301a 34481f 4e652b 6c8439 8ea34c b6c26c"), ramp("283020 414a26 5d6631 7a8440 9b9f55 bbb775"), ramp("303020 4c4a2c 6a663a 88824c a8a068"), STRAW]
CANARY = [ramp("0f2628 183a35 245244 376b50 55875c 7ea672"), ramp("1a2c28 29443a 3d5b45 577450 78905f 9ba878"), ramp("2a3328 434e34 5f6a42 7e8653 a0a26c"),
          ramp("3a2820 5c4230 7e5c3c 9c7a4e b49a68")]
VIBURNUM = [ramp("0e2a1a 173f22 23582a 357434 54933f 86b659"), ramp("1a2e1c 294526 3e5f30 597a3c 7a964c a2b46a"), SAGE, STRAW]
LILLY_PILLY = [ramp("171f1a 26331f 3a4b28 546733 748543 9da65c"), ramp("222820 373e26 50582f 6c723b 8c8f4d b0ac68"), HOOK_THORN[2], STRAW]
LAUREL = [ramp("16271f 243c2b 385539 536f49 76905e a2b47e"), ramp("202c22 34432f 4b5a3c 67744c 879060 abaf80"), ramp("2c3226 474c34 646843 838556 a5a271"), STRAW]
SILVER = ramp("23262e 4a4e58 7f8590 b3b8c2 dde0e8 f8f9fc")
BOX = [ramp("0a2012 12301a 1e4a24 306a30 4a8a3c 78ac54"), ramp("182a1a 283f24 3f5a2c 5d7838 7d9648 a2b064"), SAGE, STRAW]
PRIVET = [ramp("0c241c 143828 205638 34764a 549660 84b880"), ramp("1a2c24 2a4234 415e42 5f7c50 809860 a4b278"), SAGE, STRAW]
PLUMBAGO = [ramp("16301c 244a28 386a34 548a42 78a856 a4c674"), ramp("203420 34502e 4e6e3a 6c8a48 8fa65c b0bc78"), SAGE, STRAW]
PLUMBAGO_FLOWERS = [ramp("3a4a7c 5468a0 7890c4 9cb4dc bcd0ee dce8f8")] * 3
NUM_NUM = [ramp("0a2418 103820 1a5229 2a6e34 459040 74b25a"), ramp("182c1c 263f26 3a5a30 547640 74924e 9caa66"), SAGE, STRAW]
NUM_NUM_FLOWERS = [ramp("7c8878 a4ac9c c4cabc dce0d4 eef0e8 fafaf6")] * 3
BARBERRY = [ramp("260a16 40101f 5e1a2c 80283a a43e4c c4646a"), ramp("2c121a 481e26 643034 824644 a0625a bc8478"), ramp("30201e 4c3430 685044 846c58 a28a70"), STRAW]
HIBISCUS = [ramp("0e2a16 174220 25602c 3a8038 5a9e48 8abe60"), ramp("1c301c 2c4826 446434 60803e 809a4e a4b266"), SAGE, STRAW]
HIBISCUS_FLOWERS = [ramp("5c0c14 8c1420 b8202c dc3a3c f0665c f8a08c")] * 3
OAK_WOOD = ramp("160c09 2a1710 412718 5a3924 755036 946e50")
PLANE_WOOD = ramp("2c2c30 4c4c50 72727a 9a9a9e bebeba dedccc")
CHERRY_WOOD = ramp("1c1014 34202a 4e343a 6a4a4c 866662 a2847c")
WILLOW_WOOD = ramp("16161e 2a2a34 42404a 5c5860 7a7478 98928e")
PINE_WOOD = ramp("24120c 44241a 673a28 8a5438 ac7450 c8966e")
STINK_WOOD = ramp("2b2627 494142 6d6462 948a82 b9ae9f d8cfbd")
CANARY_WOOD = ramp("26140f 45241a 6a3a28 8f5438 b0744e cc966c")
JACARANDA_WOOD = ramp("1e1614 362822 503c30 6c5442 8a6e56 a68a70")



def is_blue(red, green, blue):
    return blue > green * 1.02 and blue > red * 1.05


def is_white(red, green, blue):
    return min(red, green, blue) > 120 and max(red, green, blue) < min(red, green, blue) * 1.35


def is_red(red, green, blue):
    return red > green * 1.6 and red > 90


def is_crimson(red, green, blue):
    return red > green * 1.5


# They're young trees, to one scale with the city's people, who are 46 pixels high and 1.75 metres: 26 pixels to a metre.  A grown plane would be 790.
# The larger kinds have been made a little larger and the smaller ones a little smaller, each by a random amount.  Leaves are up to about twice as
# long as real ones, so that they show, and a tree's as old as it has to be for them to fill its crown.
TREES = {
    "birch": Tree("--kind birch --seed 2 --age 12 --thickness 2.3 --leaf-size 0.98", BIRCH, SILVER, high=124, pale=True),
    "birch 2": Tree("--kind birch --seed 5 --age 12 --thickness 2.3 --leaf-size 1.17", BIRCH, SILVER, high=108, pale=True),
    "jacaranda": Tree("--kind jacaranda --seed 2 --age 10 --branch-angle 40 --thickness 1.9 --leaf-size 1.40", JACARANDA, JACARANDA_WOOD, JACARANDA_FLOWERS, high=104, dead=JACARANDA_WOOD),
    "stinkwood": Tree("--kind white-stinkwood --seed 1 --age 11 --thickness 1.7 --leaf-size 1.11", STINKWOOD, STINK_WOOD, high=101, dead=STINK_WOOD),
    "hook thorn": Tree("--kind hook-thorn --seed 2 --age 11 --thickness 1.6 --leaf-size 1.42", HOOK_THORN, BROWN, high=73, dead=BROWN),
    "canary pine": Tree("--kind canary-pine --seed 2 --age 12 --thickness 1.6 --leaf-size 3.03", CANARY, CANARY_WOOD, high=140, dead=ramp("241813 3e2a22 5e4336 7d5e4b 9c7c64 b89c82")),
    "viburnum": Tree("--kind sweet-viburnum --seed 2 --age 6 --thickness 1.5 --leaf-size 0.81", VIBURNUM, BROWN, high=49, bush=True, dead=BROWN),
    "lilly pilly": Tree("--kind lilly-pilly --seed 2 --age 7 --thickness 1.5 --leaf-size 0.80", LILLY_PILLY, BROWN, high=78, bush=True, dead=BROWN),
    "laurel": Tree("--kind bay --seed 2 --age 7 --thickness 1.5 --leaf-size 0.87", LAUREL, BROWN, high=72, bush=True, dead=BROWN),
    "oak": Tree("--kind oak --seed 7 --age 14 --thickness 1.6 --leaf-size 1.40", OAK, OAK_WOOD, high=126),
    "oak 2": Tree("--kind oak --seed 21 --age 12 --thickness 1.6 --leaf-size 1.33", OAK_2, OAK_WOOD, high=111),
    "plane": Tree("--kind plane --seed 1 --age 12 --thickness 1.6 --leaf-size 1.92", PLANE, PLANE_WOOD, high=131),
    "plane 2": Tree("--kind plane --seed 22 --age 14 --thickness 1.6 --leaf-size 2.29", PLANE, PLANE_WOOD, high=131),
    "cherry": Tree("--kind cherry --seed 5 --age 10 --thickness 1.8 --leaf-size 0.98 --flower-size .75", CHERRY, CHERRY_WOOD, CHERRY_FLOWERS, high=81),
    "willow": Tree("--kind willow --seed 18 --age 5 --branch-angle 60 --rise 0 --growth 1.8 --shedding 0.3 --thickness 3 --leaves 8 --leaf-years 1 --leaf-size 4 --leaf-angle 85 --leaf-droop 2.4 "
                   "--leaf-width 0.32 --leaflets 20", WILLOW, WILLOW_WOOD, high=109, loose=60),
    "ginkgo": Tree("--kind ginkgo --seed 2 --age 10 --thickness 1.8 --leaf-size 1.04", GINKGO, GREY, high=128),
    "poplar": Tree("--kind poplar --seed 3 --age 9 --thickness 1.8 --leaf-size 1.25", POPLAR, GREY, high=140),
    "pine": Tree("--kind pine --seed 21 --age 12 --thickness 1.3 --leaf-size 1.18", PINE, PINE_WOOD, high=128),
    "street cherry": Tree("--kind cherry --seed 4 --age 8 --branch-angle 40 --thickness 2.2 --leaf-size 0.93 --flower-size .8", CHERRY, CHERRY_WOOD, CHERRY_FLOWERS, STREET, 59),
    "street ginkgo": Tree("--kind ginkgo --seed 7 --age 9 --thickness 2.2 --leaf-size 1.37", GINKGO, GREY, None, STREET, 80),
    "street hook thorn": Tree("--kind hook-thorn --seed 12 --age 9 --thickness 2 --leaf-size 1.75", HOOK_THORN, BROWN, None, STREET, 47, dead=BROWN),
    "street jacaranda": Tree("--kind jacaranda --seed 11 --age 8 --branch-angle 35 --thickness 2.2 --leaf-size 1.58", JACARANDA, JACARANDA_WOOD, JACARANDA_FLOWERS, STREET, 69, dead=JACARANDA_WOOD),
    "street plane": Tree("--kind plane --seed 7 --age 9 --branch-angle 30 --thickness 1.9 --leaf-size 1.94", PLANE, PLANE_WOOD, None, STREET, 78),
    "street stinkwood": Tree("--kind white-stinkwood --seed 11 --age 8 --thickness 2.2 --leaf-size 1.38", STINKWOOD, STINK_WOOD, None, STREET, 60, dead=STINK_WOOD),
    "plumbago shrub": Tree("--kind plumbago --seed 5 --age 7 --thickness 1 --leaf-size 1.2 --flower-size 0.6", PLUMBAGO, BROWN, PLUMBAGO_FLOWERS, SHRUB, 36, bush=True, dead=BROWN,
                           stem=0, twigs=.12, is_flower=is_blue),
    "num num shrub": Tree("--kind num-num --seed 2 --age 8 --thickness 1 --leaf-size 1.2 --flower-size 0.9", NUM_NUM, BROWN, NUM_NUM_FLOWERS, SHRUB, 32, bush=True, dead=BROWN,
                          stem=0, twigs=.12, is_flower=is_white),
    "barberry shrub": Tree("--kind barberry --seed 2 --age 8 --thickness 1 --leaf-size 1.5", BARBERRY, BROWN, None, SHRUB, 28, bush=True, dead=BROWN, stem=0, twigs=.12, is_leaf=is_crimson),
    "hibiscus shrub": Tree("--kind hibiscus --seed 1 --age 7 --thickness 1 --leaf-size 0.8 --flower-size 0.4", HIBISCUS, BROWN, HIBISCUS_FLOWERS, SHRUB, 40, bush=True, dead=BROWN,
                           stem=0, twigs=.12, is_flower=is_red),
    "planter shrub": Tree("--kind box --seed 2 --age 14 --thickness 1 --clip-height 14 --clip-width 16 --clip-round 1", BOX, BROWN, None, SHRUB, 30, bush=True, dead=BROWN, stem=0, twigs=.12,
                          stages=("lush",)),
}

LEAF, FLOWER, WOOD = range(3)


def drawing(work, name, stage, layer=None):
    return os.path.join(work, f"{name} {stage}{'' if layer is None else f' layer {layer}'}.png")


def prop(name, stage):
    """What the city calls a tree in a stage: birch lush 2."""
    if len(TREES[name].stages) == 1:
        return name
    kind, second, _ = name.partition(" 2")
    return f"{kind} {stage}{second}"


def draw(builder, work, name, stage):
    tree = TREES[name]
    if not os.path.exists(os.path.join(work, f"{name} {stage} layers.done")):
        subprocess.run([builder, *tree.options.split(), "--stage", stage, "--turn", "all", "--scale", str(SCALE), "--rays", str(RAYS),
                        "--layers", str(tree.size[3]), "--to", drawing(work, name, stage)], check=True, stdout=subprocess.DEVNULL)
        open(os.path.join(work, f"{name} {stage} layers.done"), "w").close()


def light(red, green, blue):
    return .3 * red + .55 * green + .15 * blue


def kind_of(tree, stage, red, green, blue):
    """Which of a tree's colours a pixel of a drawing is one of."""
    if stage == "dead":
        return WOOD
    if tree.is_flower and stage != "dying" and tree.is_flower(red, green, blue):
        return FLOWER
    if tree.is_leaf and stage != "dying":
        return LEAF if tree.is_leaf(red, green, blue) else WOOD
    if tree.flowers and not tree.is_flower:
        if (blue > green * 1.02 and red > green * 1.05) if "cherry" in tree.options else (blue > red * 1.02 and blue > green):
            return FLOWER
    if "ginkgo" in tree.options or stage == "dying" or stage == "thin" and "willow" in tree.options:
        return LEAF if red > blue * 1.55 or green > red * 1.02 and green > blue * 1.15 else WOOD
    return LEAF if green > blue * 1.12 and green > red * 1.02 else WOOD


def shrink(tree, stage, picture, turn, factor, up):
    """A turn in the game's pixels: {place: (light, kind)}."""
    wide, high, foot = tree.size[:3]
    step = SCALE / factor
    pixels = picture.load()
    places = {}
    for y in range(high):
        rows = range(max(0, round((y - foot + up) * step + FOOT[1] * SCALE)), min(picture.height, round((y - foot + up + 1) * step + FOOT[1] * SCALE)))
        for x in range(wide):
            left = (x - wide // 2) * step + FOOT[0] * SCALE
            found = ([], [], [])
            for column in range(max(0, round(left)), min(TURN[0] * SCALE, round(left + step))):
                for row in rows:
                    red, green, blue, there = pixels[turn * TURN[0] * SCALE + column, row]
                    if there > 90:
                        found[kind_of(tree, stage, red, green, blue)].append(light(red, green, blue))
            most = max(found, key=len)
            kind = found.index(most)
            if sum(map(len, found)) >= step * step * (tree.twigs if kind == WOOD else .30 if stage in ("thin", "dying") else .36) and most:
                places[x, y] = (sum(most) / len(most), kind)
    return places


def shades(whole):
    """From how dark to how light each kind is, in all of a stage's turns, so that no layer or turn is lighter than its neighbours."""
    found = {}
    for kind in (LEAF, FLOWER, WOOD):
        lights = sorted(value for turn in whole for value, its in turn.values() if its == kind)
        if lights:
            found[kind] = (lights[int(len(lights) * .04)], lights[int(len(lights) * .96)] + .001)
    crown = [y for turn in whole for (_, y), (_, kind) in turn.items() if kind != WOOD]
    return found, min(crown, default=0), max(crown, default=0) + 1


def colour(tree, stage, places, shade, rows=None):
    """The places' colours: leaves lighter at the top of the tree and of each spray, and wood by its light alone.  rows says how far down the tree a place is,
    where that's not its own row."""
    found, top, bottom = shade
    ramps = {LEAF: tree.leaves.get(stage), FLOWER: tree.flowers.get(stage), WOOD: tree.dead if stage == "dead" else tree.wood}
    coloured = {}
    for (x, y), (value, kind) in places.items():
        low, high = found.get(kind, (0, 255))
        here = (value - low) / (high - low)
        near = [places[at][0] for at in ((x + i, y + j) for i in range(-2, 3) for j in range(-2, 3)) if at in places and places[at][1] == kind]
        soft = (sum(near) / len(near) - low) / (high - low)
        if kind == WOOD:
            tone = max(0, .7 * here + .3 * soft)
            if tree.pale:
                tone = .22 + .78 * min(1, tone) ** .62
        else:
            under = sum((x, y + j) in places and places[x, y + j][1] != WOOD for j in (1, 2, 3))
            over = sum((x, y - j) in places and places[x, y - j][1] != WOOD for j in (1, 2, 3))
            tone = .40 * here + .27 * soft + .13 * (1 - ((rows[x, y] if rows else y) - top) / (bottom - top)) + .07 * (3 - over) - .05 * (3 - under) + .08
        colours = ramps[kind]
        coloured[x, y] = colours[max(0, min(len(colours) - 1, int(tone * len(colours))))]
    return coloured


def mend(trunk, wood, lowest):
    """Fills what branches left in the trunk where they were taken off it: only where there's wood in the whole tree without its leaves."""
    for _ in range(2):
        more = {}
        for x in range(min(x for x, _ in trunk), max(x for x, _ in trunk)):
            for y in range(min(y for _, y in trunk), lowest):
                if (x, y) in wood and (x, y) not in trunk:
                    left, right, over, below = (next((trunk[x + i * k, y + j * k] for k in (1, 2, 3) if (x + i * k, y + j * k) in trunk), None)
                                                for i, j in ((-1, 0), (1, 0), (0, -1), (0, 1)))
                    if left and right or over and below:
                        more[x, y] = left or over
        trunk.update(more)


def add_stem(tree, trunk, shape, up):
    """A bush's stem, from under its leaves to the ground, as wide as its dead one is at the foot."""
    wide, _, foot, _ = tree.size
    level = foot - up
    across = [x for x, y in shape if y == level - 2 and abs(x - wide // 2) < 9] or [wide // 2 - 1, wide // 2 + 1]
    width = max(3, min(7, max(across) - min(across) + 1)) if tree.stem else 3
    first = wide // 2 - width // 2
    for y in range(level - 6, foot):
        flare = 1 if y >= foot - 2 else 0
        for x in range(first - flare, first + width + flare):
            trunk[x, y] = tree.wood[max(1, min(len(tree.wood) - 1, 1 + (first + width - 1 + flare - x) * 3 // (width + 2 * flare)))]


def edge(places):
    return {at for x, y in places for at in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)) if at not in places}


def together(tree, layers, order):
    """The tree with nothing moved: every layer's dark edge, and then the layers from the back to the front."""
    picture = Image.new("RGBA", tree.size[:2])
    pixels = picture.load()
    trunk = {(x, y) for x, y in edge(layers[0]) if {(x - 1, y), (x + 1, y), (x, y + 1)} & layers[0].keys()}      # it's not lifted off the ground
    for x, y in trunk.union(*map(edge, layers[1:])):
        if 0 <= x < picture.width and 0 <= y < picture.height:
            pixels[x, y] = INK + (255,)
    for layer in order:
        for at, its in layers[layer].items():
            pixels[at] = its + (255,)
    return picture


def read_layers(work, name):
    """[turn][layer] of what TreeBuilder says about the lush tree's layers, in its own pixels."""
    turns = [{} for _ in range(4)]
    with open(os.path.join(work, f"{name} lush layers.txt"), encoding="ascii") as lines:
        next(lines)
        for line in lines:
            turn, layer, *rest = line.split()
            turns[int(turn) - 1][int(layer)] = [float(value) for value in rest]
    return turns


def fit(tree, work, name):
    """How much TreeBuilder's drawings are shrunk by, and how far up a bush goes so that its leaves don't hang below its foot."""
    if tree.high is None:
        return 1, 0
    whole = Image.open(drawing(work, name, "lush")).convert("RGBA").getchannel("A").point(lambda value: 255 if value > 90 else 0)
    boxes = [whole.crop((turn * TURN[0] * SCALE, 0, (turn + 1) * TURN[0] * SCALE, whole.height)).getbbox() for turn in range(4)]
    high = FOOT[1] - min(box[1] for box in boxes) / SCALE
    far = max(max(FOOT[0] - box[0] / SCALE, box[2] / SCALE - FOOT[0]) for box in boxes)
    factor = min(tree.high / high, (tree.size[0] / 2 - 2) / far)
    if not tree.bush:
        return factor, 0
    below = 0
    for turn in range(4):
        part = whole.crop((turn * TURN[0] * SCALE, 0, (turn + 1) * TURN[0] * SCALE, whole.height))
        part = part.resize((round(TURN[0] * factor), round(TURN[1] * factor)), Image.BOX)
        for y in range(round(FOOT[1] * factor), part.height):
            if sum(value >= 100 for value in part.crop((0, y, part.width, y + 1)).getdata()) >= 8:
                below = max(below, y - round(FOOT[1] * factor))
    return min((tree.high - (below + tree.stem) * .6) / high, factor), below + tree.stem


def disagreement(layers, order, whole):
    """How far the layers in an order are from the whole tree's own drawing."""
    seen = {}
    for layer in order:
        seen.update(layers[layer])
    return sum(abs(its[0] - whole[at][0]) + abs(its[1] - whole[at][1]) + abs(its[2] - whole[at][2]) for at, its in seen.items() if at in whole)


def off_colour(layers, order, whole):
    """How far the colours are from the whole tree's, on average for a pixel, of 765."""
    return disagreement(layers, order, whole) / max(1, len(whole))


def match(layers, order, whole):
    """Gives what's in front, with nothing moved, the whole tree's colours.  Branches grow through each other, so the dark inside of a layer in front can
    be over the lit leaves of one behind it.  The trunk keeps its own, as leaves would be left on it when they move, and nothing takes a colour from it."""
    front = {at: layer for layer in order for at in layers[layer]}
    for at, layer in front.items():
        if layer != 0 and at in whole and whole[at] != layers[0].get(at):
            layers[layer][at] = whole[at]


def set_order(layers, near, whole):
    """The layers by how near they are, and then any that the whole tree's own drawing shows to be in the wrong place moved.  Gives their order and
    depths, which go up with it: the ones moved share the depths of those they passed."""
    order = sorted(near, key=near.get)
    least = disagreement(layers, order, whole)
    better = True
    while better:
        better = False
        for layer in list(order):
            for place in range(len(order)):
                tried = [other for other in order if other != layer]
                tried.insert(place, layer)
                wrong = disagreement(layers, tried, whole)
                if wrong < least:
                    least, order, better = wrong, tried, True
    groups = []
    for layer in order:
        groups.append([near[layer], [layer]])
        while len(groups) > 1 and groups[-2][0] >= groups[-1][0]:
            depth, last = groups.pop()
            groups[-1] = [(groups[-1][0] * len(groups[-1][1]) + depth * len(last)) / (len(groups[-1][1]) + len(last)), groups[-1][1] + last]
    depths = {layer: depth for depth, group in groups for layer in group}
    return order, {layer: round(depths[layer] - depths[0]) for layer in order}


def loose(places, most):
    """The places in small groups that touch nothing else: a leaf or two whose twig's too thin to show, which would hang in the air."""
    left, found = set(places), set()
    while left:
        group, edges = set(), [left.pop()]
        while edges:
            x, y = edges.pop()
            group.add((x, y))
            near = {(x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)} & left
            left -= near
            edges.extend(near)
        if len(group) <= most:
            found |= group
    return found


def make_stage(job):
    """One stage's layers in colour, by turn."""
    work, name, stage, factor, up = job
    tree = TREES[name]
    count = len(read_layers(work, name)[0])
    whole = [shrink(tree, stage, Image.open(drawing(work, name, stage)).convert("RGBA"), turn, factor, up) for turn in range(4)]
    shade = shades(whole)
    turns = [[] for _ in range(4)]
    for layer in range(count):
        picture = Image.open(drawing(work, name, stage, layer)).convert("RGBA")
        for turn in range(4):
            turns[turn].append(colour(tree, stage, shrink(tree, stage, picture, turn, factor, up), shade))
    for turn in range(4):
        for at in loose(whole[turn], tree.loose):
            for places in (whole[turn], *turns[turn]):
                places.pop(at, None)
    dead = Image.open(drawing(work, name, "dead")).convert("RGBA")
    for turn in range(4):
        wood = shrink(tree, "dead", dead, turn, factor, up)
        if turns[turn][0]:
            mend(turns[turn][0], wood, tree.size[2] - 10)
        if tree.bush:
            add_stem(tree, turns[turn][0], wood, up)
    return turns, [colour(tree, stage, turn, shade) for turn in whole]


def compare(layers, order, whole):
    """How many of the whole tree's pixels the layers put together leave clear, how many they have that it hasn't, and how many it has."""
    seen = {at for layer in order for at in layers[layer]}
    return len(whole.keys() - seen), len(seen - whole.keys()), len(whole)


def pack(boxes):
    """Where each of some boxes goes in a turn's square, as {layer: (left, top)}: the tallest first, each as high up and then as far left as it fits."""
    placed = {}
    for layer in sorted(boxes, key=lambda layer: (boxes[layer][1] - boxes[layer][3], layer)):
        wide, high = boxes[layer][2] - boxes[layer][0], boxes[layer][3] - boxes[layer][1]
        taken = [(left, top, left + boxes[other][2] - boxes[other][0] + GAP, top + boxes[other][3] - boxes[other][1] + GAP) for other, (left, top) in placed.items()]
        places = [(top, left) for top in {0} | {box[3] for box in taken} for left in {0} | {box[2] for box in taken}
                  if left + wide <= SHEET and top + high <= SHEET
                  and not any(left < box[2] and box[0] < left + wide + GAP and top < box[3] and box[1] < top + high + GAP for box in taken)]
        if not places:
            return None
        top, left = min(places)
        placed[layer] = (left, top)
    return placed


def write(work, name, factor, up, stages):
    """A tree's sheets, its text file, and the trees put together.  A layer has the same box in every stage: what holds it in all of them.

    Gives how far the layers are from the whole tree in the view that's worst, in percent of its pixels: those missing, and those too many; and
    then how far its colours are."""
    tree = TREES[name]
    wide, high, foot, _ = tree.size
    said = read_layers(work, name)
    lush, whole = stages[0]
    orders = [set_order(lush[turn], {layer: values[0] * factor for layer, values in said[turn].items()}, whole[turn]) for turn in range(4)]
    for layers, drawn in stages:
        for turn in range(4):
            match(layers[turn], orders[turn][0], drawn[turn])
    sheets = [Image.new("RGBA", (SHEET * 4, SHEET)) for _ in tree.stages]
    lines = ["turn layer depth joint-x joint-y joint-near middle-x middle-y middle-near weight sheet-x sheet-y wide high left top corner-x corner-y"]
    for turn in range(4):
        boxes = {}
        for layer in said[turn]:
            places = [at for layers, _ in stages for at in layers[turn][layer]]
            if places:
                across, down = zip(*places)
                boxes[layer] = (min(across), min(down), max(across) + 1, max(down) + 1)
        packed = pack(boxes)
        if packed is None:
            sys.exit(f"{name}: turn {turn + 1}'s layers don't fit on {SHEET} by {SHEET}")
        order, depths = orders[turn]
        for layer in (layer for layer in order if layer in boxes):
            left, top, right, bottom = boxes[layer]
            _, *places, weight = said[turn][layer]
            places = [(value - (*FOOT, 0)[i % 3]) * factor + (wide // 2, foot - up, 0)[i % 3] for i, value in enumerate(places)]
            lines.append(" ".join(map(str, (turn + 1, layer, depths[layer], *(f"{value:.1f}" for value in places), round(weight), *packed[layer],
                                            right - left, bottom - top, left, top, 0, 0))))
            for sheet, (layers, _) in zip(sheets, stages):
                for (x, y), its in layers[turn][layer].items():
                    sheet.putpixel((turn * SHEET + packed[layer][0] + x - left, packed[layer][1] + y - top), its + (255,))
    for sheet, stage, (layers, _) in zip(sheets, tree.stages, stages):
        built = Image.new("RGBA", (wide * 4, high))
        for turn in range(4):
            built.paste(together(tree, layers[turn], orders[turn][0]), (turn * wide, 0))
        sheet.save(os.path.join(LAYERS, f"{prop(name, stage)}.png"), optimize=True)
        built.save(os.path.join(work, "whole", f"{prop(name, stage)}.png"))
    with open(os.path.join(LAYERS, f"{name}.txt"), "w", encoding="ascii") as text:
        text.write("\n".join(lines) + "\n")
    found = [compare(layers[turn], orders[turn][0], drawn[turn]) for layers, drawn in stages for turn in range(4)]
    return max(100 * missing / count for missing, _, count in found), max(100 * more / count for _, more, count in found), max(
        off_colour(layers[turn], orders[turn][0], drawn[turn]) for layers, drawn in stages for turn in range(4))


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    builder, work = sys.argv[1:3]
    names = list(TREES) if sys.argv[3] == "all" else sys.argv[3:]
    for name in names:
        if name not in TREES:
            sys.exit(f"{name} isn't one of: {', '.join(TREES)}")
    os.makedirs(os.path.join(work, "whole"), exist_ok=True)
    os.makedirs(LAYERS, exist_ok=True)
    with ThreadPoolExecutor(4) as threads:      # each draws with as many threads as there are processors
        list(threads.map(lambda job: draw(builder, work, *job), [(name, stage) for name in names for stage in dict.fromkeys(TREES[name].stages + ("dead",))]))
    with ProcessPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as processes:
        fits = {name: fit(TREES[name], work, name) for name in names}
        made = processes.map(make_stage, [(work, name, stage, *fits[name]) for name in names for stage in TREES[name].stages])
        for name in names:
            missing, more, colours = write(work, name, *fits[name], [next(made) for _ in TREES[name].stages])
            print(f"{name}: at most {missing:.1f}% of a view missing and {more:.1f}% too many, and colours {colours:.0f} of 765 off", flush=True)


if __name__ == "__main__":
    main()
