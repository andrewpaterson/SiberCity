# Models of the people

A person is a jointed figure of balls strung along bones, seen from the city's side. Each thing that can be worn is a part of
that figure, and is drawn for each build (a man, a woman, a child), each frame of each pose, and from in front and behind.
`Tools/PaintCity` draws them. It's run from the repository's own folder.

| Command | What it does |
|---|---|
| `PaintCity people finish [styles...]` | Every part's sheet in `Pictures/People`, and `PeopleTables.h` and `.cpp`; or only those styles' sheets. It takes 2 seconds, and says if anything goes past the edge of its frame |
| `PaintCity people guides` | People standing in whole outfits, on sheets for PixelLab to paint: `painted/outfits <n> guide.png` |
| `PaintCity people painted` | How much of each garment was painted the colour it's meant to be |
| `PaintCity people things` | Babies and what's carried or lies about, as `Pictures/People/Things.png`. Run `things.py cut` in `../peoplepainted` after it, which puts what was painted over them |

| File in `Tools/PaintCity/PaintCity` | What's in it |
|---|---|
| `Figure.cpp`, `FigurePicture.cpp` | Balls and bones, and how they look |
| `FigurePoses.cpp` | The three builds, and where the legs and the arms are in every frame |
| `Wardrobe.cpp`, `WardrobeHeads.cpp` and the other `Wardrobe` files | What can be worn: heads, tops, middles, lower legs, packs, and long and whole bodies |
| `PeopleOutfits.cpp` | The whole outfits |
| `PeoplePaint.cpp` | Carries the light and folds that were painted to every other pose |
| `PeopleSheets.cpp`, `PeopleTableText.cpp` | The sheets and the tables, and the set colours that say what a pixel is of |
| `PeopleThings.cpp` | What's carried or lies about |

`painted` here is what PixelLab made of the outfits. The scripts that are left are what `../peoplepainted` uses of the figure:
a change to a build, a pose or a garment has to be made in them too until those are in PaintCity as well.

To change something or add a style, change it in its `Wardrobe` file, build PaintCity, run `PaintCity people finish` and build
the game. A new style has its number in `PeopleTables.h` by itself, and nobody wears it until it's in `gasOutfits` in
`PersonWear.cpp`.

A new style has the figure's own light until it's painted: put it in an outfit in `PeopleOutfits.cpp`, make the guides, and have
PixelLab's edit paint one for 1 generation, saved in `painted`. A sheet of 14 figures is painted more truly than one of
28. Paint is only used where its colour agrees with the figure's, so a jacket that comes back as a coat does no harm.
