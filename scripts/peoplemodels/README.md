# Models of the people

A person is a jointed figure of balls strung along bones, in plain Python, seen from the city's side. Each thing that can
be worn is a part of that figure, and is drawn for each build (a man, a woman, a child), each frame of each pose, and from
in front and behind. It needs nothing but Python 3.

| File | What it does |
|---|---|
| `figure.py` | Balls and bones, how they look, and the set colours that say what a pixel is of |
| `poses.py` | The three builds, and where the legs and the arms are in every frame |
| `wardrobe.py` | What can be worn: heads, tops, middles, lower legs, packs, and long and whole bodies |
| `outfits.py` | People standing in whole outfits, on sheets for PixelLab to paint |
| `paint.py` | Carries the light and folds that were painted to every other pose |
| `people.py` | Makes every part's sheet in `Pictures/People`, and `PeopleTables.h` and `.cpp` |
| `things.py` | Babies and what's carried or lies about, as `Pictures/People/Things.png` |
| `painted` | What PixelLab made of the outfits |

To change something or add a style, change it in `wardrobe.py`, run `py -3 people.py` from this folder, which takes about
a minute, and build. A new style has its number in `PeopleTables.h` by itself, and nobody wears it until it's in
`gasOutfits` in `PersonWear.cpp`. `people.py` says if anything goes past the edge of its frame.

A new style has the figure's own light until it's painted: put it in an outfit in `outfits.py`, make the guides, and have
PixelLab's edit paint one for 1 generation, saved in `painted`. A sheet of 14 figures is painted more truly than one of
28. Paint is only used where its colour agrees with the figure's, so a jacket that comes back as a coat does no harm.
