# Models of the props

The machines, tanks, dishes and aerials on the roofs, and what stands about in the streets, alleys, yards and rooms, are
small solid models in C++, in `Tools/PaintCity`. From a model come both the prop's fine cells, which are `PropBoxes.cpp`, and
its picture in each of its turns, in `Pictures/Props`. `painted`, here, has what PixelLab made of the guides, and where each
thing is on them.

PaintCity is run from the repository's own folder: `Tools\PaintCity\x64\Release\PaintCity.exe`. By itself it says what it can
do, and so does each of its first words.

| Command | What it does |
|---|---|
| `props boxes` | Writes `PropBoxes.cpp` and the props' numbers in `Props.h` |
| `props guides <tag> <strip.png> <names...>` | Guides to paint, `painted/<tag> a guide.png` and on, with several props on each. A name may end in its turns, as `"roof hut:03"` does |
| `props finish [names...]` | The finished sheets, with as much of a painting over the model as looks right: every prop's, in about 4 seconds, or only those named |
| `props takes <out.png> <names or sheets...>` | A page of what was painted again, each one's guide and then its takes, with which is used and how much of the thing each take has lost: one that has moved or been changed has lost some. `"radio:2"` is one turn, and `"again backs"` every sheet that starts so |
| `props choose <name> <take>...` | Which take is used, written in `painted/better.json`: `"radio" 2 "mattress:1" 0` |
| `props backs <out.png> [names...]` | A page of the props whose backs are still plain, or were never painted and look unlike their fronts, the plainest first, or of those named, in all four turns. It says how much of each is flat, how unlike its front it is in colour and in grain, and how big. Some it finds are as they should be: trees, slopes and neon have no back to paint |
| `props turning` | What turns, `Pictures/Turning`: dishes and scanners on roofs twelve ways round, and the brass rings 24 ways for each turn |
| `props moves <out.png>` | The brass rings going round and the living moss creeping, each frame as the city draws it |
| `props look <out.png> [names...]` | A page of models to look at: those whose names start so |
| `props plain look <out.png>`, `guides <strip.png>` or `finish` | The swivel chair, mainframe, tape drive and billboard, whose cells are in `Props.cpp`: a model of each to paint over, and their finished sheets |
| `props save <file> [names...]` | Their cells and pixels as text, to compare with another's |
| `grounds grass`, `grounds water` | The slabs of grass and of the canal's water |
| `grounds tin` | The slabs of the slum's tin roofs, drawn |
| `grounds guides <strip.png>`, `grounds finish` | Slabs of ground, cliffs and the canal's walls painted over again. A guide is of one as it is now, so making it again after `finish` paints it twice over |
| `insides guide <1 to 3> <strip.png>`, `insides finish` | The walls, doors and floors of rooms: the sheets that are painted, and the pictures cut out of them |
| `vehicles doors` | The doors of what parks, `Pictures/Vehicles/<name> doors.png`, half open and open. `vehicles look <out.png> [colour]` shows them on the vehicles |
| `vehicles carriers` | What people are seen riding in, all twelve ways round: its inside, `Pictures/Vehicles/<name> inside.png`, from a model, how near each pixel of that is, `<name> inside near.png`, and its outside, `<name>.png`, which is `painted/<name>.png` with its windows cut out, and again with its doors open, `<name> doors.png`. Of cars, vans, trucks and the like, only what's seen through their glass, `<name> inside.png`, and its `<name> inside near.png` |
| `train [folder]` | The railway's trains, all twelve ways round, before their windows are cut out: `painted/train ....png`. Run `vehicles carriers` after it |

A picture that hasn't changed isn't written again.

| File in PaintCity's `Props` | Its models |
|---|---|
| `RoofModels`, `YardModels`, `CanalModels` | Roofs, then streets, alleys and yards, and what's pasted on walls, then what's by the canal, the railway and the motorway |
| `HomeModels`, `OfficeModels`, `ShopModels`, `WorksModels` | What stands in the rooms people live in, in offices and machine rooms, in shops, bars and the like, and in works, police stations, hospitals, schools and the city's stations |
| `TreeModels`, `ParkModels`, `BankModels`, `GroundModels` | Trees and shrubs from dead to lush, what's in parks and squares, banks, fences and walls, and what lies on the ground |
| `NeonModels`, `WallModels` | Neon in six colours, and signs that are out; buttresses, ledges, pipes and the like on outside walls |
| `IndoorModels`, `OutdoorModels` | More for rooms, and more for streets, parks, yards, roofs, the canal and the lines, with other designs of lamps, bins and benches |
| `TreasureModels` | The ornaments of the rich |
| `MoneyModels` | What's in banks |
| `DealerModels` | A car dealer's. The plinth is half of one: two make a whole, the second turned round. Its neon cars are in `NeonModels` |
| `SlumModels` | The slum's: balconies, awnings, signs and a ladder on its walls, walkways and washing over its alleys, a shared tap and toilet, and what's on its roofs |
| `PrisonModels` | The prison's: its wall, towers, gate and sign, and the bunks, canteen tables and visiting booths inside |
| `AmbulanceModels` | The ambulance's stretcher, somebody under a sheet, and patches of blood on the ground |
| `HealingModels`, `FarewellModels` | Healing tanks, a street medic's bag and sealing foam; the wall of lights at the shrine, and flowers and candles that are left on the ground |
| `BrokenModels` | Televisions and works machines once they break. Each takes the cells of the working one, to stand in its place |
| `PlainModels` | The four whose cells are in `Props.cpp` |
| `BackModels` | The backs of what has a front: a table says which props have one, and whether it's a cabinet's, a machine's, a television's, a padded one or a board |

A model is in fine cells, 8 to a game cell: x east, y south, z up, with its front to the south. A part that `Keep` is called on
is lit and is never painted over.

Turns with the same fine cells share one picture, and a picture goes no further than the cells do. So something that looks
different turned round needs a cell that says so (`Room`), and so does a wire that sticks out.

To add a prop or change one:

1. Change its model, build `Tools/PaintCity`, and see it with `props look <out.png> "its name"`.
2. `props boxes`, and build `Tools/MakeCity`.
3. Take a changed prop's old sheets out of `Pictures/Props`, as its hash is another now, and run MakeCity with `--paint 1`
   (`Pictures/README.md`), which makes the guides that give the sheets their names. `--make kinds` has every kind of
   building, so it needs nearly every prop.
4. `props guides <tag> <strip.png> "its name"` for a guide, 1 generation each. The prop looks plain but right if this is
   left out.
5. `props finish "its name"`.

A thing is painted twice over by calling its sheets `again <something>`: PixelLab's two takes are `... painted.png` and
`... painted 2.png`. See them with `props takes`, and choose with `props choose`: `painted/better.json` says which one is used
for each thing that isn't in its first. 0 is neither, but what was there before that. A key that ends in a turn, as `"radio:2"`
does, is for that turn only.

What grows isn't painted over its model: over leaves PixelLab only tints them. It's painted from words instead (`pixen`, from
"low top-down", with no ground), then sickened (`edit`) and turned (`rotate`), and `plants/<prop>.png` has its four turns side by
side. `props finish` lays that in place of the model's own picture (`PlantPictures`), with its foot where the model's is. It can
only be drawn where the model has cells, so a model must be as wide and as high as its picture: `props finish` says how many pixels
there was no room for. `plants/turf ....png` are sheets of grass, dry grass, earth and leaves. Only their light and dark is taken
(`TurfPaints`), for the slabs of grass, the banks and the hedges, whose colours are their own. "Isometric" gives a small plant a
tile of earth to stand on, and roots appear when they're spoken of.

Turns 1 and 2 of a prop are its backs, and they're painted as well: ask for their guides with `"its name:12"`. PixelLab paints a
front on a plain back, as soon as it's told or can see what the thing is, so what's on a back is in its model (`BackModels`) and
PixelLab only finishes it. Look at a painted back for screens, doors and lamps before it's used, and for whether it's still in
the guide's place, as one that has moved gets ragged edges. `again backs`, `again rears`, `again behind`, `again far` and `again farther` are the sheets of them.

What has a front has a picture for each of its four turns, even where its fine cells are the same in two. `props boxes` finds which
those are from how the models look, before they're painted, and says so in PropBoxes.cpp: run it when a front has been put on a
model or taken off one, and then `props finish`, or the city won't take the sheet as it's not the size it should be.

How much of a painting shows is in `PropPainter.cpp`: `gasFirstWeights` and `gasAgainWeights`, for those that aren't like the
rest, and `gasUnpainted`, whose first paintings aren't used in some turns. The things in its `gaszCut` have the outline they
were painted with: what PixelLab left clear round them, inside their model's outline, isn't in their pictures. What's lit and
wires always stay.

A new prop is only seen once it's in a table: `gasRoofGroups` or `gasGroundGroups` in `PropGroups.cpp`, or
`gasPavementFittings` or `gasAlleyFittings` in `StreetFittings.cpp`. What hangs on a wall is put there by
`BuildingFittings.cpp`. What hangs has two turns and comes before `PR_PlaneLush`, and its name goes in `gaszHung` in
`PropSheets.cpp`, as only two of its turns are seen.
