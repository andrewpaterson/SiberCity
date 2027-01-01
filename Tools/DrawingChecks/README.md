# DrawingChecks

Whether a change draws the city differently, and how long drawing takes.  Both are for Linux.

## Is it drawn the same?

`compare.py OLD NEW` draws the same places with two builds of MakeCity and says how many pixels differ, by how much and where.  Keep a copy of
MakeCity from before the change to hold the new one against: a change that's only for speed should have `the same` in every line.  It needs
Python's Pillow, and takes about a minute.

    SiberCity/Tools/DrawingChecks/compare.py before/MakeCity build/MakeCity64Release/MakeCity

It has four places of its own.  Others are given as `X,Y,WIDTH,HEIGHT,LEVELS`: a game cell, how many pixels round it and how many levels of the
buildings are shown.  `--frames`, `--minute` and `--seed` are how often each is drawn, when and in which city, and `--to FOLDER` keeps the pictures.
Both programs read this repository's `Pictures`, so a change to those isn't seen.

## How long does it take?

`drawtime` times a 2560x1440 window full of the city, drawn as the game does it (CAreaScene): a tick of the city, finding what moves, and drawing.

    cmake -S SiberCity/Tools/MakeCity -B build/MakeCity64Release -DCMAKE_BUILD_TYPE=Release -DBASELIB_64=ON
    cmake --build build/MakeCity64Release -j
    SiberCity/Tools/DrawingChecks/build.sh build/MakeCity64Release
    build/MakeCity64Release/DrawingChecks/drawtime SiberCity/Pictures 1130 320,320 120,400

1130 is the minute of the day, and then come the game cells to look at.  Whatever else the computer's doing makes the times longer: run the old
and the new by turns, a few times each, and hold the shortest against each other.
