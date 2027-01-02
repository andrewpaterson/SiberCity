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
| `props finish [names...]` | The finished sheets, with as much of a painting over the model as looks right: every prop's, in about 4 seconds, or only those named. A bank's grass goes in a sheet of its own in `Pictures/Blades` |
| `props takes <out.png> <names or sheets...>` | A page of what was painted again, each one's guide and then its takes, with which is used and how much of the thing each take has lost: one that has moved or been changed has lost some. `"radio:2"` is one turn, and `"again backs"` every sheet that starts so |
| `props choose <name> <take>...` | Which take is used, written in `painted/better.json`: `"radio" 2 "mattress:1" 0` |
| `props backs <out.png> [names...]` | A page of the props whose backs are still plain, or were never painted and look unlike their fronts, the plainest first, or of those named, in all four turns. It says how much of each is flat, how unlike its front it is in colour and in grain, and how big. Some it finds are as they should be: trees, slopes and neon have no back to paint |
| `props turning` | What moves, `Pictures/Turning`: dishes and scanners on roofs twelve ways round, the brass rings 24 ways for each turn, and the seat of a playground's swings at 13 places for each turn |
| `props moves <out.png>` | The brass rings going round and the living moss creeping, each frame as the city draws it |
| `props look <out.png> [names...]` | A page of models to look at: those whose names start so |
| `props plain look <out.png>`, `guides <tag> <strip.png> <names...>` or `finish` | The first street light, swivel chair, mainframe, tape drive and billboard, whose cells are in `Props.cpp`: a model of each to paint over, and their finished sheets |
| `props save <file> [names...]` | Their cells and pixels as text, to compare with another's |
| `grounds grass`, `grounds water` | The slabs of grass and of the canal's water. A slab of grass is its ground alone, and its blades are in a sheet beside it, for the game to lean in the wind |
| `grounds bed` | The slabs of the canal's bed and the foot of its walls, with silt, rust and what's been thrown in, drawn |
| `grounds tin` | The slabs of the slum's tin roofs, drawn |
| `grounds gutters` | The tiles of a road's gutter, pale, of its iron drains, and of an alley's gutter, dark, drawn |
| `grounds guides <strip.png>`, `grounds finish` | Slabs of ground, cliffs and the canal's walls painted over again. A guide is of one as it is now, so making it again after `finish` paints it twice over |
| `insides guide <1 to 3> <strip.png>`, `insides finish` | The walls, doors and floors of rooms: the sheets that are painted, and the pictures cut out of them |
| `insides fittings guides`, `insides fittings finish` | The cars of an ordinary lift and a goods lift, and the inside of a fan in a wall with its blades apart from its frame: `scripts/plainblocks/painted/<name> guide.png`, and then `Pictures/Insides/<name>.png` from `<name> painted.png` |
| `vehicles doors` | The doors of what parks, `Pictures/Vehicles/<name> doors.png`, half open and open. `vehicles look <out.png> [colour]` shows them on the vehicles |
| `vehicles carriers` | What people are seen riding in, all twelve ways round: its inside, `Pictures/Vehicles/<name> inside.png`, from a model, how near each pixel of that is, `<name> inside near.png`, and its outside, `<name>.png`, which is `painted/<name>.png` with its windows cut out, and again with its doors open, `<name> doors.png`. Of cars, vans, trucks and the like, only what's seen through their glass, `<name> inside.png`, and its `<name> inside near.png` |
| `vehicles van [guide.png]` | The enforcers' van, all twelve ways round, `Pictures/Vehicles/armoured van.png`: a model of flat faces with `painted/armoured van painted.png` laid on it, which has the four ways along the roads, and then made darker. Its star and its lamps are drawn. With a file's name, only the guide that was painted over. Run `vehicles doors` and `vehicles carriers` after it |
| `vehicles bakkie [guide.png]` | The bakkie, all twelve ways round, `Pictures/Vehicles/bakkie.png`: a model of flat faces, as the enforcers' van, with `painted/bakkie painted.png` laid on it and then made darker. With a file's name, only the guide that was painted over. Run `vehicles doors` and `vehicles carriers` after it |
| `vehicles police` | The police car, all twelve ways round, `Pictures/Vehicles/police car.png`: `painted/police car.png` with the law's star on each front door. Run `vehicles doors` after it |
| `train [folder]` | The railway's trains, all twelve ways round, before their windows are cut out: `painted/train ....png`. Run `vehicles carriers` after it |

A picture that hasn't changed isn't written again.

| File in PaintCity's `Props` | Its models |
|---|---|
| `RoofModels`, `YardModels`, `CanalModels` | Roofs, then streets, alleys and yards, and what's pasted on walls, then what's by the canal, the railway and the motorway |
| `HomeModels`, `OfficeModels`, `ShopModels`, `WorksModels` | What stands in the rooms people live in, in offices and machine rooms, in shops, bars and the like, and in works, police stations, hospitals, schools and the city's stations |
| `TreeModels`, `ParkModels`, `BankModels`, `GroundModels` | Trees and shrubs from dead to lush, what's in parks and squares, banks, fences and walls, and what lies on the ground |
| `NeonModels`, `WallModels` | Neon in six colours, signs that are out, and the law's star that's over a police station's door; buttresses, ledges, pipes and the like on outside walls |
| `IndoorModels`, `OutdoorModels` | More for rooms, and more for streets, parks, yards, roofs, the canal and the lines, with other designs of lamps, bins and benches |
| `CarWrecks` | The car on blocks and the burnt car: the ordinary car's own pictures without its wheels, rusted or burnt, laid over what there is of their models. Run `props finish "car on blocks" "burnt car"` after the car's painted anew |
| `TreasureModels` | The ornaments of the rich |
| `MoneyModels` | What's in banks |
| `DealerModels` | A car dealer's. The plinth is half of one: two make a whole, the second turned round. Its neon cars are in `NeonModels` |
| `SlumModels` | The slum's: balconies, awnings, signs and a ladder on its walls, walkways and washing over its alleys, a shared tap and toilet, and what's on its roofs |
| `PrisonModels` | The prison's: its wall, towers, gate and sign, and the bunks, canteen tables and visiting booths inside |
| `AmbulanceModels` | The ambulance's stretcher, somebody under a sheet, and patches of blood on the ground |
| `HealingModels`, `FarewellModels` | Healing tanks, a street medic's bag and sealing foam; the wall of lights at the shrine, and flowers and candles that are left on the ground |
| `BrokenModels` | Televisions and works machines once they break, and a shop's counter that a gang has smashed. Each takes the cells of the working one, to stand in its place |
| `PlainModels` | The five whose cells are in `Props.cpp` |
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

What's on top of a thing and comes off it has a painting of its own, as the cloth over a market's table and the heap in a full bin do: `"its name top"` in
`where.json`. The thing under it is painted without it, and a full bin is painted as the empty one is.

What grows isn't painted over its model: over leaves PixelLab only tints them. It's painted from words instead (`pixen`, from
"low top-down", with no ground), then sickened (`edit`) and turned (`rotate`), and `plants/<prop>.png` has its four turns side by
side. `props finish` lays that in place of the model's own picture (`PlantPictures`), with its foot where the model's is. It can
only be drawn where the model has cells, so a model must be as wide and as high as its picture: `props finish` says how many pixels
there was no room for. `plants/turf ....png` are sheets of grass, dry grass and earth. Only their light and dark is taken
(`TurfPaints`), for the slabs of grass and the banks, whose colours are their own. "Isometric" gives a small plant a
tile of earth to stand on, and roots appear when they're spoken of.

For a tree, a bush or a grass, look at a drawing from TreeBuilder first: see [below](#references-from-treebuilder).

Turns 1 and 2 of a prop are its backs, and they're painted as well: ask for their guides with `"its name:12"`. PixelLab paints a
front on a plain back, as soon as it's told or can see what the thing is, so what's on a back is in its model (`BackModels`) and
PixelLab only finishes it. Look at a painted back for screens, doors and lamps before it's used, and for whether it's still in
the guide's place, as one that has moved gets ragged edges. `again backs`, `again rears`, `again behind`, `again far` and `again farther` are the sheets of them.

What has a front has a picture for each of its four turns, even where its fine cells are the same in two. `props boxes` finds which
those are from how the models look, before they're painted, and says so in PropBoxes.cpp: run it when a front has been put on a
model or taken off one, and then `props finish`, or the city won't take the sheet as it's not the size it should be.

How much of a painting shows is in `PropPainter.cpp`: `gasFirstWeights` and `gasAgainWeights`, for those that aren't like the
rest, and `gasUnpainted`, whose first paintings aren't used in some turns. A bank has no outline (`LeaveEdge`), as the next
piece of it goes on from there. The things in its `gaszCut` have the outline they
were painted with: what PixelLab left clear round them, inside their model's outline, isn't in their pictures. What's lit and
wires always stay.

A new prop is only seen once it's in a table: `gasRoofGroups` or `gasGroundGroups` in `PropGroups.cpp`, or
`gasPavementFittings` or `gasAlleyFittings` in `StreetFittings.cpp`. What hangs on a wall is put there by
`BuildingFittings.cpp`. What hangs has two turns and comes before `PR_PlaneLush`, and its name goes in `gaszHung` in
`PropSheets.cpp`, as only two of its turns are seen.

### What to say to PixelLab

For a sheet of props, `edit` with the guide as its start and `no_background = false`. These words kept everything in its place (2027-01-02):

> isometric pixel art sheet of beds, on a dark plain background, in the style of the strip of night city at the top. Keep every object exactly
> where it is, with its outline, parts, size, direction and colours. Do not add, move, turn or overlap anything. Crisp dark edges, few clean
> details, large plain areas, muted colours, no shadows on the ground, no text.

- Say what the things are in a word or two, `beds` or `metal balconies`. What's described is painted again as it's described: a narrow bunk got rails, and
  oars that were named were drawn twice.
- Don't speak of what isn't wanted: `no orange outlines` gave everything one, and `wear` gave rust.
- Goods that are named are put in what's empty: `trolleys of goods` filled the empty ones. Say `a row of wire trolleys`.
- Cloth comes back flat unless its seams and folds are asked for, and `streaks` gives rust as `wear` does.
- Two takes with different seeds are usually enough. A sheet can be put together from both, as everything is in the same place on each.
- Things that it adds where the sheet's empty don't matter, as only what's in `where.json` is read.

## Trees in Layers

The city's trees and shrubs are drawn by `Tools/TreeBuilder` and not painted. Each is a trunk and up to 12 groups of branches, every one of them whole, so that
the wind can move each by itself. PaintCity has TreeBuilder draw them, gives them the game's size and colours, and packs them:

```
PaintCity plants trees <TreeBuilder> <work folder> all
```

It's run from the repository's folder, as all of PaintCity is, and takes the trees' names instead of `all`. `gasGrownTrees`, in `GrownPlants.cpp`, has each tree's seed, settings, ages, height and colours. TreeBuilder's own drawings
stay in the work folder, which can be anywhere outside the repository. Delete a tree's, or only its `.drawn` files, to have it drawn again after its settings are changed.
Colours are changed without that.

Every large tree comes in three sizes, 1, 1.3 and 1.6 times as high. They're the same tree, from the same seed, but a larger one is older, so that its leaves are as large on the screen as the
smallest one's and there are more of them. All are young, with leaves three or four times as long as real ones, as smaller ones can't be seen. A tree there's one of has the names `ginkgo`,
`ginkgo 2` and `ginkgo 3`. The birch, the oak and the plane have two trees, so `birch` and `birch 2` are the smallest, `birch 3` and `birch 4` the next, and `birch 5` and `birch 6` the largest.
All of a tree's sizes stand on the same 2 by 2 game cells and have the same shape in `PropBoxes.cpp`, and a larger one's crown goes over what's round it. `Pictures/Props` has only as much of
a larger tree as that shape has room for, and `props finish` says how many pixels it left out. That's no matter, as the game draws a tree from its layers. The trees on pavements have one size.

- `plants/layers/<tree> <stage>.png`, or `birch lush 2.png` for a second one, has the four turns next to each other, each a square of 256 by 256 with its layers on it, or two or three times as wide if they don't fit on that. PixelLab can take a
  square whole. A layer must stay where it is on the sheet, inside its box. It has no dark edge, as the game adds that.
- `plants/layers/<tree>.txt` has a line for each layer of a turn, in the order they're drawn in, the farthest first. A layer is in the same place on
  the sheet in all five stages.
- `<work folder>/whole/<tree> <stage>.png` is the tree put together, with its four turns side by side. Copy it to `plants`, and run `props finish`
  with its name: `Pictures/Props` gets the tree standing still, and `Pictures/Layers` its layers as the game has them, dimmed, with the ground
  or the grass at its foot, if it has any, as layer 24.

| Column | Is |
|---|---|
| `turn`, `layer` | which turn, 1 to 4, and which layer. 0 is the trunk |
| `depth` | how much nearer than the trunk it is, along x + y, in the game's `DEPTH_UNITS` |
| `joint-x`, `joint-y` | where it leaves the trunk, in pixels of the turn |
| `joint-near` | how much nearer than the trunk's foot that is, along x + y, in fine cells |
| `middle-x`, `middle-y`, `middle-near` | the middle of its leaves, the same way |
| `weight` | its share of the tree's leaves, in thousandths |
| `sheet-x`, `sheet-y`, `wide`, `high` | its box in the turn's square |
| `left`, `top` | where that box goes in the turn |
| `corner-x`, `corner-y` | where the turn goes from the prop's corner. `PaintCity props finish` fills it in |

Branches grow through each other, so a layer that's in front can have its dark inside over the lit leaves of one behind it. `LayerSheets.cpp` gives such a
place the whole tree's colour, on the layer that's in front, and says for each tree how far the layers together are from TreeBuilder's drawing. It leaves out any few pixels that touch nothing, as they'd hang in the air.
The willow's sprays hang by stalks too thin to show, so more of what's loose is left out there (`iLoose` in `gasGrownTrees`), and the yellow leaves of its thin stage are told from bark as a dying tree's are.

`props finish` gives the trees the look of the rest of the city before it writes them, and leaves the drawings in `plants` as they are, so it can be
run again at any time. `TreePainter.cpp` in PaintCity does it: leaves in four flat tones, light above and dark below, with small ones a little lighter
or darker on them, twigs where it's shaded, and bark in bars, furrows or flakes. `TreeShaper.cpp` then gathers the leaves, as each side of the tree is seen, into round clumps
that are light above and dark below, with a black line where a dark one hangs over a light one, and one round the thicker branches among the leaves.
The cherries have a line under every clump (`bEveryLine`), and `fClump` is how far across a clump is. Inside a clump, TreeBuilder's own leaves show by as much as `fDrawnLeaves` says: 0 is none of them. The shaper fills the holes between leaves that are a pixel wide. What's wood in a
drawing where the dead tree has none is taken for a leaf. `gasTreePaints` in `TreePaints.cpp` has each tree's colours, bark and leaves. If the
colours of a tree in `GrownPlants.cpp` are changed, `auiDrawn` there has to be too, as that's how wood and flowers are told from leaves. A tree that's not in the
table stays as TreeBuilder drew it, as the shrubs do, and so does every dead one.

PixelLab isn't needed for that. To have it paint a tree all the same, take the tree out of `gasTreePaints`, take a turn's square out and put the painted one back:

```
PaintCity plants out "birch lush" 1 birch.png
PaintCity plants in "birch lush" 1 painted.png
```

`in` takes only the colours. Each layer keeps its shape, so that it still fits the others. It puts the tree together again in `plants` too, so that only
`props finish` is left. `plants trees` would write over what's painted, so don't run it for that tree again.

A turn is 128 by 144 with the trunk on row 140 for the smallest size, 166 by 187 with it on row 182 for the next and 204 by 230 with it on row 224 for the largest, or 60 by 88 with it on row 82 for a pavement's tree, or 60 by 60 with it on row 54 for a shrub.

The shrubs are the plumbago, the num-num, the barberry, the hibiscus and a box clipped round, which stands in the planters on pavements. The planter is a
prop of its own. A shrub has a trunk and 3 groups of branches, and leaves down to the ground. One that comes out as a plain blob needs a younger plant
with fewer and larger leaves: the barberry is 3 years old, where at 8 its leaves were too small to be seen. For the same
reason the other shrubs and the large bushes are 4 to 6 years old, and the hedges' plants 5 to 9. A plant whose branches all start in the middle of a ball hardly moves in the wind,
and TestSwaySprings fails for one that a storm moves by less than 2 pixels. The street ginkgo and cherry are for planters too, so they're drawn without any ground.
The other pavement trees' roots would break a planter, so they stand in a square of earth, `tree pit`, which is a prop of its own too. It has no fine
cells in its middle, where a trunk goes, and `GetPlantHolder` says which plant is for which.
A `flower bed` is only its kerb and its earth, and `bed flowers pink` and the like are put on it in the same way.

## Hedges

A hedge is a row of props a game cell long. `HedgePieces.cpp` cuts one out of the middle of a row of nine plants that TreeBuilder draws:

```
PaintCity plants hedges <TreeBuilder> <work folder> all
```

It takes the hedges' names instead of `all`. `gasGrownHedges`, in `GrownPlants.cpp`, has the options of each: the box, the barberry and the privet are clipped, round on top,
and the plumbago, the num-num and the hibiscus grow as they like. Their colours are in the same file.

- The row is made as large as it has to be for its plants to be a whole number to a game cell.
- The cut goes up the hedge's side and back over its top, wherever the leaves there are most like those a cell further on. Both ends of a piece are the same
  cut, so any number of them go together without a seam or a hole.
- A few of its clumps of leaves have a dark line under them, as a tree's have, with the leaves over it lighter and those under it in shadow. `FindUndersides`, in `LeafShadows.cpp`, puts
  one wherever light leaves hang over dark ones the most, and `UNDER_WIDE` and `UNDER_HIGH` say how far apart they are.
- The row's own end is behind that, for where the hedge stops. Otherwise the next piece hides it.
- The leaves are lighter at the top by the ground beside them, and not by their row in the picture, as the row goes down across it.

`plants/<hedge> hedge <stage>.png` has the four turns, each 88 by 120 with the middle of the hedge's game cell on row 80. PaintCity puts it there
(`HEDGE_MIDDLE`), as a hedge has no foot. Its model (`gasHedges` in `GroundModels.cpp`) is only a block, as wide and as high as the picture needs.
Copy nothing: run `props finish` with its name. `HedgePieces.cpp` moves it in the wind.

## Potted plants and saplings

The small plants in pots, on balconies and in cases, and the sapling, are TreeBuilder's too:

```
PaintCity plants pots <TreeBuilder> <work folder> all
```

It takes their names instead of `all`, and puts each in `plants/pots/<name>.png`, four turns side by side. `gasGrownPots`, in `GrownPlants.cpp`, has the options, the height in
pixels and the colours of each: the rubber plant, the fern, the bonsai, two clipped boxes and the sapling in its stages. A model stands one on its pot with `AddStandingPlant`, in
`StandingPlant.cpp`, which is a flat picture that faces the viewer. It has no fine cells, so a model has `Room` for it as well. Give it enough, as `props finish` says how many
pixels are outside a prop's picture. Nothing that was painted before is laid over one.

`balcony plants` has no model. Its picture is the plain balcony's with two boxes drawn in it, and `plants pots` makes that as well.

A sapling's stake is blue, with more blue than green, as the game finds it by that (`CPlantCutter::FindStake`) and keeps it still.

## References from TreeBuilder

`Tools/TreeBuilder` draws 79 real kinds of tree, bush and grass from the game's own view and in its light, on a clear ground.
Its drawings show how a kind branches, how thick its crown is, and where leaves show between flowers, which words don't tell
PixelLab. It uses no generations. [Its own page](../../Tools/TreeBuilder/README.md) has every kind and option.

### Drawing one

Build it with `cmake -S SiberCity/Tools/TreeBuilder -B build/TreeBuilder -DCMAKE_BUILD_TYPE=Release` and `cmake --build
build/TreeBuilder`, from the folder SiberCity is in, or build `Tools/TreeBuilder/TreeBuilder.sln` on Windows. Then:

1. Run it with no options for its window. Choose the kind, and try seeds, ages and the other settings until the shape is right.
2. `Copy command` gives the command that draws it. Keep that with the painting, as it draws the same tree again.
3. Draw two sizes of each stage, all four turns side by side:

   ```
   TreeBuilder --kind cherry --thickness 1.8 --flower-size 1.1 --leaf-size 1.3 --turn all --scale 4 --stage lush --to look.png
   TreeBuilder --kind cherry --thickness 1.8 --flower-size 1.1 --leaf-size 1.3 --turn all --scale 1 --rays 256 --stage lush --to start.png
   ```

   The first is for looking at. The second is in the game's own pixels, to start a painting from.

- The five stages, `lush`, `well`, `thin`, `dying` and `dead`, are the same tree with the same seed. So take each stage and each
  turn from its own drawing, and there's nothing to sicken or `rotate`.
- Small leaves and thin trunks turn to specks at the game's size. Make them larger than life: `--leaf-size` and `--flower-size`
  about twice the kind's own, and `--thickness` about 1.8. A pavement's tree is half the size, so it needs about three times:
  the cherry's has `--thickness 2.4 --flower-size 1.7 --leaf-size 2`.
- A flowering tree always has leaves showing between its flowers.
- Each kind fills its own picture. `--to-scale 30` draws them as large beside each other as the city's trees are.

### Where it goes on a sheet

A turn is 188 by 224 at `--scale 1`, and its trunk stands at (94, 180). A large tree's sheet, `plants/<prop>.png`, has four
turns of 128 by 144, so take 128 by 144 from (30, 40) of each: the foot is then on row 140, as the painted trees' are. A
pavement's tree has four of 60 by 88. Make the same piece 72 by 81 and take the middle 60 of it, up 4 rows. Both sizes will do
for PixelLab, which wants 32 to 256 each way and a multiple of 4.

### In Aseprite

Through the bridge's `run_lua` (`scripts/README.md`). This cuts the turns and matches them to the painted trees' colours:

```lua
local ROOT = os.getenv("HOME") .. "/Codaphela/SiberCity/scripts/"
local PL = dofile(ROOT .. "pixellab.lua")
local drawn = Image{ fromFile = os.getenv("HOME") .. "/tmp/start.png" }
local palette = PL.palette(Image{ fromFile = ROOT .. "propmodels/plants/cherry lush.png" },
                           Image{ fromFile = ROOT .. "propmodels/plants/oak lush.png" })
local turns = {}
for i = 0, 3 do
  local turn = Image(128, 144, ColorMode.RGB)
  turn:drawImage(drawn, Point(-30 - 188 * i, -40))
  turns[i + 1] = PL.snap(turn, palette)
end
_PL.tree = turns           -- kept for the next call
return PL.compare(turns, os.getenv("HOME") .. "/tmp/turns.png")
```

Two painted trees' colours are used, one for the flowers and one for the leaves, both of the same stage. Use the same two for
the large and the small tree. Put a dark edge round it, outside, with Edit > FX > Outline.

That may be good enough as it is: the jacaranda in the game was made in much the same way, and it uses no generations. If it
needs a painter's hand, start `edit` from it, 1 generation for each turn. That hadn't been tried with PixelLab when this was
written (2026-12-29), so try one turn first, and put here what worked:

```lua
local PL = dofile(os.getenv("HOME") .. "/Codaphela/SiberCity/scripts/pixellab.lua")
local s, takes = Sprite(128, 144, ColorMode.RGB), {}
s:newCel(s.layers[1], 1, _PL.tree[1], Point(0, 0))
for i, turn in ipairs(_PL.tree) do
  takes[i] = { start = turn, prompt = "pixel art cherry tree in blossom, clusters of pink flowers with green leaves showing between them, "
    .. "dark outline, keep the same shape, branches and trunk, no ground" }
end
return PL.run{ tool = "edit", source = s, takes = takes }.marker
```

- Look at the four turns beside each other. They have to be the same tree, so if one has changed shape, do that one again.
- `edit` can do no more than tint a picture of leaves, as it does over a model. If so, use `pixen`. It takes only words, so say
  what's seen in `look.png`: the crown's shape, how the trunk forks, how much of the crown is flower, leaf and gap.
- `PL.snap` what comes back to the same palette, and look at it with `PL.check`. Then save the four turns side by side as
  `plants/<prop>.png`, and run `props finish "<prop>"`.

A drawing is only a reference: don't put `look.png` in the repository. Photographs of a kind settle anything a drawing leaves in
doubt.
