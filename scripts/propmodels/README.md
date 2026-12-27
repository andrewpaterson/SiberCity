# Models of the props

The machines, tanks, dishes and aerials on the roofs, and what stands about in the streets, alleys and yards, are small
solid models in Python. From a model come both the prop's fine cells, which are `PropBoxes.cpp`, and its picture in each
of its turns, in `Pictures/Props`. It needs nothing but Python 3.

| File | What it does |
|---|---|
| `iso.py` | The solids, what cells they fill, and how they look from the city's side |
| `roofs.py`, `yards.py`, `lines.py` | The models: roofs, then streets, alleys and yards, and what's pasted on walls, then what's by the canal, the railway and the motorway |
| `homes.py`, `offices.py`, `shops.py`, `works.py` | The models of what stands in the rooms people live in, in offices and machine rooms, in shops, bars and the like, and in works, police stations, hospitals, schools and the city's stations |
| `trees.py`, `parks.py`, `ground.py`, `grass.py` | Trees and shrubs from dead to lush, what's in parks and squares, banks, fences, walls and what lies on the ground, and the slabs of grass |
| `neon.py`, `walls.py` | Neon in six colours, and signs that are out; buttresses, ledges, pipes and the like on outside walls |
| `indoors.py`, `outdoors.py` | More for rooms, and more for streets, parks, yards, roofs, the canal and the lines, with other designs of lamps, bins and benches |
| `features.py` | Slabs of ground, cliffs and the canal's walls painted over again |
| `look.py` | A page of models to look at: `python look.py <out.png> <module> <function> ["its name" ...]` |
| `treasures.py` | The ornaments of the rich |
| `insides.py` | The walls, doors and floors of rooms: the sheets that are painted, and the pictures cut out of it |
| `models.py` | Makes every model, and writes `PropBoxes.cpp` and the props' numbers in `Props.h` |
| `pictures.py` | Guides to paint, and the finished sheets, with as much of a painting over the model as looks right |
| `plain.py` | The swivel chair, mainframe, tape drive and billboard, whose cells are in `Props.cpp`: a model of each to paint over, and their finished sheets |
| `train.py` | The railway's trains, all twelve ways round: `Pictures/Vehicles/train ....png` |
| `water.py` | The canal's water: `Pictures/Grounds/... water slab.png` |
| `painted` | What PixelLab made of the guides, and where each thing is on them |

A model is in fine cells, 8 to a game cell: x east, y south, z up, with its front to the south. A part marked `keep` is
lit and is never painted over.

Turns with the same fine cells share one picture, and a picture goes no further than the cells do. So something that
looks different turned round needs a cell that says so (`room` in `yards.py`), and so does a wire that sticks out.

To add a prop or change one, from this folder:

1. Change its model, then `py -3 models.py work "its name"`. The first time makes them all, in about a minute.
2. `py -3 models.py boxes`, and build `Tools/MakeCity`.
3. Take a changed prop's old sheets out of `Pictures/Props`, as its hash is another now, and run MakeCity with `--paint 1`
   (`Pictures/README.md`), which makes the guides that give the sheets their names. `--make kinds` has every kind of
   building, so it needs nearly every prop.
4. `py -3 pictures.py sheets <tag> <strip.png> "its name"` for a guide, 1 generation each. The prop looks plain but right
   if this is left out.
5. `py -3 pictures.py finish`.

A thing is painted twice over by calling its sheets `again <something>`: PixelLab's two takes are `... painted.png` and
`... painted 2.png`, and `painted/better.json` says which one is used for each thing that isn't in its first. 0 is neither, but
what was there before that. Trees aren't painted: PixelLab puts outlines round their leaves.

The things in `CUT` in `pictures.py` have the outline they were painted with: what PixelLab left clear round them, inside
their model's outline, isn't in their pictures. What's lit and wires always stay.

A new prop is only seen once it's in a table: `gasRoofGroups` or `gasGroundGroups` in `PropGroups.cpp`, or
`gasPavementFittings` or `gasAlleyFittings` in `StreetFittings.cpp`. What hangs on a wall is put there by
`BuildingFittings.cpp`. What hangs has two turns and comes before `PR_PlaneLush`, and its name goes in `HUNG` in `pictures.py`, as only two of its turns are seen.
