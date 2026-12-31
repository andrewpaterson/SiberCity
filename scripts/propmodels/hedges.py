"""The city's hedges: a piece one game cell long, cut out of a long row that TreeBuilder draws, so that pieces next to each other are one hedge.

    python3 hedges.py <TreeBuilder> <work folder> all|<hedge>...

For each hedge and stage it writes plants/<hedge> hedge <stage>.png, with its four turns side by side.  TreeBuilder's own drawings are kept in the work folder
and used again: delete a hedge's to have it drawn anew.  README.md, next to this, has the rest.

All hedges go to the right and down in the picture here.  Those that go to the left are turned over first, and back at the end.
"""
import math
import os
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor

from PIL import Image

import trees
from trees import BROWN, FLOWER, INK, LEAF, SCALE, STAGES, WOOD, Tree

PLANTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "plants")
TURNS = 4
RAYS = 8
ROW, SHORT = 9, 5               # how many plants there are in the row, and in a short one that's only measured
CELLS = 8                       # fine cells to a game cell
ACROSS, DOWN, UP = 5, 2.5, 6    # pixels to a fine cell
STEP = (40, 20)                 # from one piece to the next
WIDE, HIGH, MIDDLE = 88, 120, 80        # a turn's size in plants, and the row of it that its cell's middle is on, as HEDGE_MIDDLE in PlantPictures.cpp
EDGE = .4                       # fine cells between a hedge and the edge that it's along
BAND = 6                        # how far from straight the cut goes, in pixels
JUMP = 40                       # what it costs a cut to go a pixel aside from one row to the next, as where a hedge stops would be ragged
LIP = 2                         # how many rows further out than its cell a row's end is, to go as far as the cut does
UNDER_WIDE, UNDER_HIGH = 18, 9  # how far apart the dark lines under clumps are, at the least, in pixels
UNDER_LONG = 5                  # how far one goes to each side of its middle, at the most
UNDER_LEAST = .55               # how much of the hedge's most a clump stands out from what's under it, to have one
UNDER_ENDS = .4                 # where a line stops, of how much its clump stands out in the middle
UNDER_CLEAR = 3                 # leaves there have to be over and under a line, in pixels
UNDER_SHADE = (.25, -.45, -.25) # how much lighter the leaves over a line are, and those under it in the first row and the next, of all there is from dark to light
CLEAR = 700                     # how unlike what's painted something clear is, where the most that two colours can be is 765


class Hedge:
    """apart is between its plants, as TreeBuilder has it, and plants how many of them there are to a game cell."""

    def __init__(self, options, apart, plants, tree):
        self.options = f"{options} --row-apart {apart}"
        self.plants = plants
        self.tree = tree


def look(leaves, flowers=None, is_flower=None, is_leaf=None):
    return Tree("", leaves, BROWN, flowers, bush=True, dead=BROWN, is_flower=is_flower, is_leaf=is_leaf)


# The first three are clipped, round on top, and the others grow as they like.
HEDGES = {
    "box": Hedge("--kind box --seed 3 --clip-height 7 --clip-width 5 --clip-round 1 --age 7 --leaves 5 --leaf-years 4 --leaf-size 1.8", 6, 2, look(trees.BOX)),
    "barberry": Hedge("--kind barberry --seed 8 --clip-height 6 --clip-width 4.2 --clip-round 1 --age 5 --buds 4 --leaves 5 --leaf-years 2 --leaf-size 2", 6, 2, look(trees.BARBERRY, is_leaf=trees.is_crimson)),
    "privet": Hedge("--kind privet --clip-height 8 --clip-width 5.2 --clip-round 1 --age 9 --buds 4 --blossom 0 --leaf-size 1.3 --leaf-width 0.7", 5, 2, look(trees.PRIVET)),
    "plumbago": Hedge("--kind plumbago --seed 5 --age 5 --leaf-size 2 --flower-size 1.2", 9, 2, look(trees.PLUMBAGO, trees.PLUMBAGO_FLOWERS, trees.is_blue)),
    "num num": Hedge("--kind num-num --seed 8 --age 5 --leaves 4 --leaf-years 3 --leaf-size 2.2 --flower-size 1.8", 7, 2, look(trees.NUM_NUM, trees.NUM_NUM_FLOWERS, trees.is_white)),
    "hibiscus": Hedge("--kind hibiscus --seed 1 --age 5 --leaf-size 1.7 --flower-size 0.9", 7, 2, look(trees.HIBISCUS, trees.HIBISCUS_FLOWERS, trees.is_red)),
}


def draw(builder, work, name, stage, plants, scale, rays):
    """A row of plants, in its four turns.  It's drawn to another name first, so that one that was stopped isn't taken for whole."""
    path = os.path.join(work, f"{name} hedge {stage} {plants}.png")
    if not os.path.exists(path):
        part = os.path.join(work, f"part {name} {stage} {plants}.png")
        subprocess.run([builder, *HEDGES[name].options.split(), "--stage", stage, "--trees", str(plants), "--turn", "all", "--scale", str(scale), "--rays", str(rays),
                        "--to", part], check=True, stdout=subprocess.DEVNULL)
        os.replace(part, path)
    return Image.open(path).convert("RGBA")


def get_turn(picture, turn):
    wide = picture.width // TURNS
    return picture.crop((turn * wide, 0, (turn + 1) * wide, picture.height))


def get_factor(builder, work, name):
    """How much smaller the row is to be, for its plants to be a whole number to a game cell.  They're as far apart in a row of any length."""
    wide = []
    for plants, scale, rays in ((ROW, SCALE, RAYS), (SHORT, 1, 2)):
        box = get_turn(draw(builder, work, name, "lush", plants, scale, rays), 0).getchannel("A").point(lambda value: 255 if value > 90 else 0).getbbox()
        wide.append((box[2] - box[0]) / scale)
    return CELLS / HEDGES[name].plants / ((wide[0] - wide[1]) / (ROW - SHORT) / ACROSS)


def shrink(tree, stage, picture, factor):
    """A turn in the game's pixels, from the ground at its middle: {place: (light, kind)}."""
    wide, high = picture.width // SCALE, picture.height // SCALE
    foot = high - max(math.ceil((wide / 2 - 2) / 2) + 2, 46)       # CTreeTracer::FitView
    trees.TURN, trees.FOOT = (wide, high), (wide / 2, foot)
    middle, up = int(wide * factor / 2) + 4, int(foot * factor) + 4
    tree.size = (middle * 2, up + int((high - foot) * factor) + 4, up, 1)
    return {(x - middle, y - up): value for (x, y), value in trees.shrink(tree, stage, picture, 0, factor, 0).items()}


def turn_over(places):
    return {(-1 - x, y): value for (x, y), value in places.items()}


def colour(tree, stage, places, shade):
    """trees.py's colours, but how high up a leaf is goes by the ground beside it, which goes down to the right.  With the dark edge."""
    slope = {(x, y): y - x // 2 for x, y in places}
    crown = sorted(slope[at] for at, (_, kind) in places.items() if kind != WOOD) or [0]
    coloured = trees.colour(tree, stage, places, (shade[0], crown[len(crown) // 50], crown[-1 - len(crown) // 50] + 1), slope)
    coloured.update((at, INK) for at in trees.edge(coloured))
    return coloured


def undersides(places):
    """The dark lines under a few of its clumps of leaves, as trees have: wherever light leaves hang over dark ones the most.  Each goes along the clump's
    lower edge to both sides, for as long as it stands out there, and up at its ends."""
    light = {at: value for at, (value, kind) in places.items() if kind == LEAF}

    def soft(x, y):
        near = [light[at] for at in ((x + i, y + j) for i in range(-2, 3) for j in (-1, 0, 1)) if at in light]
        return sum(near) / len(near) if len(near) > 9 else None

    drop = {}
    for x, y in light:
        if all((x, y + i) in light for i in range(-UNDER_CLEAR, UNDER_CLEAR + 1)):
            over, under = soft(x, y - 2), soft(x, y + 1)
            if over is not None and under is not None:
                drop[x, y] = over - under
    if not drop:
        return set()
    most = sorted(drop.values())[-1 - len(drop) // 200]
    lines, middles = set(), []
    for at in sorted(drop, key=lambda at: (-drop[at], at)):
        if drop[at] < most * UNDER_LEAST:
            break
        if any(abs(at[0] - x) < UNDER_WIDE and abs(at[1] - y) < UNDER_HIGH for x, y in middles):
            continue
        line = {at}
        for way in (-1, 1):
            x, y = at
            for i in range(UNDER_LONG):
                ways = [(drop[x + way, y + j] - j * most * (.15 if i > 1 else 0), y + j) for j in (0, -1, 1) if (x + way, y + j) in drop]
                if not ways or drop[x + way, max(ways)[1]] < drop[at] * UNDER_ENDS:
                    break
                x, y = x + way, max(ways)[1]
                line.add((x, y))
        if len(line) >= 5:
            lines |= line
            middles.append(at)
    return lines


def hang_over(places, lines, shade):
    """What's over a dark line is lighter, and what's under it in shadow."""
    low, high = shade[0].get(LEAF, (0, 0))
    shaded = dict(places)
    for x, y in lines:
        for down, more in zip((-1, 1, 2), UNDER_SHADE):
            if shaded.get((x, y + down), (0, WOOD))[1] == LEAF and (x, y + down) not in lines:
                shaded[x, y + down] = places[x, y + down][0] + (high - low) * more, LEAF
    return shaded


def difference(one, other):
    if one is None or other is None:
        return 0 if one is other else CLEAR
    return sum(abs(a - b) for a, b in zip(one, other))


def find_cut(row, half, high):
    """Where a piece begins in each row of the picture: up the hedge's side and back over its top, wherever the leaves there are most like those a piece further
    on.  half is half of how wide it is and high how high, in fine cells."""
    first, last = min(y for _, y in row) - STEP[1], max(y for _, y in row) + STEP[1]
    costs, steps, before = {}, {}, None
    for y in range(first, last + 1):
        front = round((-CELLS / 2 - half) * ACROSS)
        over = (half - CELLS / 2) * DOWN - y - high * UP * .8
        straight = front + round(min(max(0, over * 2), half * 2 * ACROSS + BAND * 2))
        costs = {}
        for x in range(straight - BAND, straight + BAND + 1):
            cost = 3 * abs(x - straight) + sum(difference(row.get((x + i, y)), row.get((x + i + STEP[0], y + STEP[1]))) for i in (-1, 0))
            if before is not None:
                least, steps[x, y] = min((before[x + i] + JUMP * max(0, abs(i) - 1), x + i) for i in range(-BAND * 2, BAND * 2 + 1) if x + i in before)
                cost += least
            costs[x] = cost
        before = costs
    x, cut = min(before, key=before.get), {}
    for y in range(last, first - 1, -1):
        cut[y] = x
        x = steps.get((x, y), x)
    return lambda y: cut[max(first, min(last, y))]


def cut_piece(row, half, high, end):
    """The middle game cell of a row.  Beyond it is how the row ends, which the next piece hides if there is one.  end is how far the row goes from its middle."""
    begins = find_cut(row, half, high)
    ends = lambda y: begins(y - STEP[1]) + STEP[0]
    along = round((CELLS / 2 - end) * DOWN) + LIP
    piece = {(x + along * 2, y + along): value for (x, y), value in row.items() if x + along * 2 >= ends(y + along)}
    piece.update((at, value) for at, value in row.items() if begins(at[1]) <= at[0] < ends(at[1]))
    # Its end's rounder than what's beside it, so there'd be slits between them.
    for x in {x for x, _ in piece}:
        column = sorted(y for at, y in piece if at == x)
        for over, under in zip(column, column[1:]):
            if x >= ends(under) - 2 and under - over <= BAND:
                piece.update(((x, y), piece[x, under]) for y in range(over + 1, under))
    return piece


def make_stage(job):
    work, name, stage, factor = job
    tree = HEDGES[name].tree
    picture = Image.open(os.path.join(work, f"{name} hedge {stage} {ROW}.png")).convert("RGBA")
    rows = [shrink(tree, stage, get_turn(picture, turn), factor) for turn in range(TURNS)]
    shade = trees.shades(rows)
    sheet = Image.new("RGBA", (WIDE * TURNS, HIGH))
    outside = 0
    for turn, row in enumerate(rows):
        row = turn_over(row) if turn % 2 else row
        dark = undersides(row)
        row = colour(tree, stage, hang_over(row, dark, shade), shade)
        row.update((at, INK) for at in dark)
        lowest, highest = max(y - x / 2 for x, y in row), min(y - x / 2 for x, y in row)
        half = lowest / DOWN / 2
        high = -(highest + half * 2 * DOWN) / UP
        piece = cut_piece(row, half, high, max(x for x, _ in row) / ACROSS - half)
        piece = turn_over(piece) if turn % 2 else piece
        aside = (CELLS / 2 - EDGE - half) * (-1 if turn in (0, 3) else 1)      # which side of the cell it's along, nearer us or farther
        right, down = round(-aside * ACROSS) if turn % 2 == 0 else round(aside * ACROSS), round(aside * DOWN)
        for (x, y), value in piece.items():
            at = (x + right + WIDE // 2, y + down + MIDDLE)
            if 0 <= at[0] < WIDE and 0 <= at[1] < HIGH:
                sheet.putpixel((turn * WIDE + at[0], at[1]), value + (255,))
            else:
                outside += 1
    sheet.save(os.path.join(PLANTS, f"{name} hedge {stage}.png"), optimize=True)
    return f"{name} hedge {stage}: {half * 2:.1f} fine cells wide and {high:.1f} high" + (f", with no room for {outside} pixels" if outside else "")


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    builder, work = sys.argv[1:3]
    names = list(HEDGES) if sys.argv[3] == "all" else sys.argv[3:]
    for name in names:
        if name not in HEDGES:
            sys.exit(f"{name} isn't one of: {', '.join(HEDGES)}")
    os.makedirs(work, exist_ok=True)
    for name in names:          # one at a time, as each is drawn with as many threads as there are processors
        for stage in STAGES:
            draw(builder, work, name, stage, ROW, SCALE, RAYS)
    jobs = [(work, name, stage, factor) for name in names for factor in [get_factor(builder, work, name)] for stage in STAGES]
    with ProcessPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as processes:
        for said in processes.map(make_stage, jobs):
            print(said, flush=True)


if __name__ == "__main__":
    main()
