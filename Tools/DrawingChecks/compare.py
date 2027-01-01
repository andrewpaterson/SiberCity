#!/usr/bin/env python3
"""Draws the same places with two MakeCity programs, and says how many pixels differ.

  compare.py OLD NEW [VIEW...] [--frames N] [--minute M] [--seed S] [--to FOLDER]

OLD and NEW are two builds of MakeCity.  Both read this repository's Pictures.  A VIEW is X,Y,WIDTH,HEIGHT,LEVELS: a game cell, how many
pixels round it and how many levels of the buildings are shown.  Each is drawn N times, a tenth of a second apart.  With --to the
pictures are kept in FOLDER, which has to be new or empty.  It ends with 1 if anything differs, and 2 if something couldn't be drawn.
"""

import argparse
import concurrent.futures
import glob
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageChops

PICTURES = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Pictures"))
VIEWS = ["263,38,500,360,1", "326,311,856,480,1", "290,288,856,480,5", "300,300,856,480,99"]
AT_ONCE = 4


def read_view(text):
    numbers = text.split(",")
    if len(numbers) != 5 or not all(number.isdigit() for number in numbers):
        raise argparse.ArgumentTypeError(f"{text} isn't X,Y,WIDTH,HEIGHT,LEVELS")
    return ",".join(numbers[:4]), numbers[4]


def draw(program, view, folder, options):
    os.makedirs(folder)
    place, levels = view
    return subprocess.run([program, "--seed", str(options.seed), "--pictures", PICTURES, "--view", place, "--levels", levels, "--minute", str(options.minute),
                           "--frames", str(options.frames), "--to", os.path.join(folder, "frame")],
                          stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode


def difference(old, new):
    """How many pixels differ, by how much at most, and the box that they're all in."""
    with Image.open(old) as first, Image.open(new) as second:
        if first.size != second.size:
            return first.width * first.height, 255, None
        bands = ImageChops.difference(first.convert("RGB"), second.convert("RGB")).split()
    most = ImageChops.lighter(ImageChops.lighter(bands[0], bands[1]), bands[2])
    counts = most.histogram()
    return sum(counts[1:]), max((level for level in range(256) if counts[level]), default=0), most.getbbox()


def compare(views, folder, options):
    """0 if they're all the same, 1 if any differ and 2 if any weren't drawn."""
    names = [os.path.join(folder, f"{number + 1}-{which}") for number in range(len(views)) for which in ("old", "new")]
    with concurrent.futures.ThreadPoolExecutor(AT_ONCE) as pool:
        codes = list(pool.map(lambda job: draw(job[0], job[1], job[2], options),
                              [(program, views[i // 2], names[i]) for i, program in enumerate([options.old, options.new] * len(views))]))
    result = 0
    for number, view in enumerate(views):
        place = f"{view[0]} to level {view[1]}"
        frames = [sorted(glob.glob(os.path.join(names[number * 2 + side], "*.png"))) for side in (0, 1)]
        if codes[number * 2] or codes[number * 2 + 1] or len(frames[0]) != options.frames or len(frames[1]) != options.frames:
            print(f"{place}: NOT DRAWN, MakeCity ended with {codes[number * 2]} and {codes[number * 2 + 1]}")
            result = 2
            continue
        found = [difference(old, new) for old, new in zip(*frames)]
        worst = max(range(len(found)), key=lambda frame: found[frame][0])
        pixels = sum(count for count, _, _ in found)
        if pixels == 0:
            print(f"{place}: the same in all {len(found)} frames")
            continue
        print(f"{place}: {pixels} pixels differ in {sum(1 for count, _, _ in found if count)} of {len(found)} frames; "
              f"the most in {os.path.basename(frames[0][worst])}, {found[worst][0]} by up to {found[worst][1]}, within {found[worst][2]}")
        result = max(result, 1)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("old")
    parser.add_argument("new")
    parser.add_argument("views", nargs="*", type=read_view, metavar="view")
    parser.add_argument("--frames", type=int, default=10)
    parser.add_argument("--minute", type=int, default=840)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--to")
    options = parser.parse_args()
    if options.frames < 1:
        parser.error("--frames has to be 1 or more")
    for program in (options.old, options.new):
        if not os.access(program, os.X_OK) or os.path.isdir(program):
            parser.error(f"{program} isn't a program")
    options.old, options.new = os.path.abspath(options.old), os.path.abspath(options.new)
    views = options.views or [read_view(view) for view in VIEWS]
    if options.to is None:
        with tempfile.TemporaryDirectory() as folder:
            return compare(views, folder, options)
    if os.path.isdir(options.to) and os.listdir(options.to):
        parser.error(f"{options.to} has something in it already")
    return compare(views, os.path.abspath(options.to), options)


if __name__ == "__main__":
    sys.exit(main())
