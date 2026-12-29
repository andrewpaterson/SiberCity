"""A tree's layers for PixelLab to paint, and back again.

    python3 treesheets.py out <tree and stage> <turn> <picture.png>
    python3 treesheets.py in <tree and stage> <turn> <painted.png>

"birch lush 2" is a tree and stage, and a turn's 1 to 4.  "out" writes the turn's layers, 256 by 256, as they lie on plants/layers/<tree and stage>.png.  "in" puts
them back, painted, and then the tree itself in plants/ from all its layers.  Only the colours are taken: each layer keeps its shape, so that it still fits the
others and moves as it did.  Then "PaintCity props finish <tree and stage>" gives it to the city.
"""
import os
import sys

from PIL import Image

from trees import LAYERS, SHEET, STAGES, TREES, together

PLANTS = os.path.dirname(LAYERS)
SOLID = 128                     # of 255: what's clearer than that hasn't been painted


def tree_of(name):
    """The tree of a tree and stage, as TREES has it: birch 2 for birch lush 2."""
    words = [word for word in name.split() if word not in STAGES]
    if len(words) != len(name.split()) - 1 or " ".join(words) not in TREES:
        sys.exit(f"{name} isn't a tree and its stage, as birch lush 2")
    return " ".join(words)


def read_places(tree):
    """[turn][layer] is where a layer is on the sheet, how large it is and where it goes, from the back to the front."""
    turns = [{} for _ in range(4)]
    with open(os.path.join(LAYERS, f"{tree}.txt"), encoding="ascii") as lines:
        names = next(lines).split()
        for line in lines:
            said = dict(zip(names, line.split()))
            turns[int(said["turn"]) - 1][int(said["layer"])] = [int(said[name]) for name in ("sheet-x", "sheet-y", "wide", "high", "left", "top")]
    return turns


def put_in(sheet, painted, turn):
    """Gives a turn's layers their painted colours.  How many of their pixels weren't painted, and so stay as they were."""
    if painted.size != (SHEET, SHEET):
        sys.exit(f"the painted picture is {painted.width} by {painted.height}, and not {SHEET} by {SHEET}")
    left = turn * SHEET
    missed = 0
    for y in range(SHEET):
        for x in range(SHEET):
            if sheet.getpixel((left + x, y))[3]:
                *colour, there = painted.getpixel((x, y))
                if there >= SOLID:
                    sheet.putpixel((left + x, y), (*colour, 255))
                else:
                    missed += 1
    return missed


def build(tree, sheet):
    """The tree in its four turns, put together from its sheet."""
    wide, high = TREES[tree].size[:2]
    whole = Image.new("RGBA", (wide * 4, high))
    for turn, places in enumerate(read_places(tree)):
        layers = [{} for _ in range(max(places) + 1)]
        for layer, (across, down, width, height, left, top) in places.items():
            its = ((x, y, sheet.getpixel((turn * SHEET + across + x, down + y))) for x in range(width) for y in range(height))
            layers[layer] = {(left + x, top + y): colour[:3] for x, y, colour in its if colour[3]}
        whole.paste(together(TREES[tree], layers, list(places)), (turn * wide, 0))
    return whole


def main():
    if len(sys.argv) != 5 or sys.argv[1] not in ("out", "in") or sys.argv[3] not in ("1", "2", "3", "4"):
        sys.exit(__doc__)
    way, name, turn, picture = sys.argv[1], sys.argv[2], int(sys.argv[3]) - 1, sys.argv[4]
    tree = tree_of(name)
    path = os.path.join(LAYERS, f"{name}.png")
    sheet = Image.open(path).convert("RGBA")
    if way == "out":
        sheet.crop((turn * SHEET, 0, (turn + 1) * SHEET, SHEET)).save(picture)
        return
    missed = put_in(sheet, Image.open(picture).convert("RGBA"), turn)
    sheet.save(path, optimize=True)
    build(tree, sheet).save(os.path.join(PLANTS, f"{name}.png"))
    print(f"{name}: turn {turn + 1} is in, with {missed} pixels that weren't painted")


if __name__ == "__main__":
    main()
