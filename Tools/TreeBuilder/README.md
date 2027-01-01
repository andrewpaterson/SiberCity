# TreeBuilder

Draws the city's trees, and other trees, bushes and grasses, as references to paint and model them from.  Each is made with every leaf
(ProceduralLib's `CMeshTree` and `CMeshPlant`), and drawn with a path tracer from the game's own view and in its light, so a reference lies over
a sprite of the same tree.

It runs in two ways.  With no options it opens a window to play with a tree in.  With any, it draws PNGs on a clear ground and opens nothing.

## Window

    TreeBuilder

Choose a species, a stage, a turn (or all four side by side), and change any of the tree's settings: age, seed, branch angle, leaves, blossom
and so on, with the rest of them under Advanced.  A rough tree with bigger and fewer leaves is drawn while a setting is dragged.  Then the whole
tree takes its place, and gets smoother until it has all its rays.  Under the settings are the species' Latin name, where it comes from, and the
climate and the ground it grows in.

| Button | Does |
|---|---|
| Reset | gives the species its own settings back |
| Copy command | copies the command that draws the same picture |
| Save picture... | saves the picture on a clear ground, once it has all its rays |

## Command Line

Run it from the repository's folder, or say where the picture goes:

    TreeBuilder --kind plane
    TreeBuilder --kind oak --stage dying --turn all --to "Oaks"
    TreeBuilder --kind cherry --age 12 --branch-angle 70 --seed 8 --to cherry.png
    TreeBuilder --kind sequoia --to-scale 30
    TreeBuilder --kind birch --layers 13 --turn all
    TreeBuilder --kind barberry --trees 5 --row-apart 7 --turn all

| Option | Is | Without it |
|---|---|---|
| `--kind` | one of the [kinds](#kinds), or `all` for the city's seventeen | it must be there |
| `--stage` | lush, well, thin, dying or dead, or `all` | lush |
| `--turn` | 1 to 4, or `all` for the four side by side | 1 |
| `--scale` | pixels to one of the game's, each way, 1 to 16 | 4 |
| `--rays` | rays to a pixel, 1 to 4096: more is smoother and slower | 48 |
| `--to-scale` | how much of the real difference in height between the kinds shows, 0 to 100 percent: see [below](#stages-and-size) | 0 |
| `--layers` | how many [layers](#layers) to draw it in as well as whole, 2 to 24, the trunk being one | only whole |
| `--to` | the folder the pictures go in, or a file ending in `.png` for a single picture | `Pictures/Trees`, which git ignores |

Every setting in the window is an option too, by its name: "Branch angle" is `--branch-angle`.  A tree's and a plant's aren't all the same, and
`TreeBuilder --help` lists both with their ranges.
An option that won't do draws nothing, says which it is, and returns 1.

A picture is `<kind> <stage> <turn>.png`, or `<kind> <stage>.png` with all four turns.  A turn is 188 by 224 of the game's pixels, as PaintCity
draws a prop of 2 by 2 game cells.  The light stays where it is as the tree turns.  The same options draw the same picture each time, and the window
saves exactly what its command draws.  A Windows build's can differ from a Linux one's in a pixel or so.

## Rows

`--row-apart` plants the `--trees` in a row and not scattered, as a hedge is, that many lengths of stem apart.  They grow together, so they fill the
gaps between them and each has the light the others leave.  Bushes 6 to 10 apart grow into one, and from about 14 they stand by themselves.  With a
large `--trees` it's a long hedge, up to 20 plants.

Each plant of a row is as big as one by itself would be, and the picture is as much larger as the row needs.  `--turn` 1 and 3 are along the game's x and
2 and 4 along its y.  A row can have every stage, and layers.  It has the plants' own round outline, unless it's clipped.

## Clipping

`--clip-height` has the plants clipped each year as they grow, to a block that high, and `--clip-width` wide, in lengths of stem:

    TreeBuilder --kind box --trees 5 --row-apart 8 --clip-height 14 --clip-width 12 --age 16

`--clip-taper` 0.4 has two fifths of the width gone at the top, and `--clip-round` goes from 0, with sharp edges, to 1, as round as there's room for.  A
single plant is clipped to a block by itself.

The plants have to be old enough to reach the shape: 12 to 16 years for a bush and a shape 14 high.  A larger shape has smaller leaves for its size.  Kinds with
one bud at a joint don't fill one: the beech and the privet need `--buds 3`.

All the leaves of a picture together have at most a million triangles.  A row that would have more has fewer leaves, and larger ones, up to a limit, so
it's still as full.  Three barberries are already past it.

## Layers

`--layers` draws a tree in parts, for the wind to move each by itself.  One is the trunk.  Each of the others is a few branches that are near each
other, with everything that grows on them.  Every part is drawn whole, with the light and the shadows it has in the tree, so when one moves aside
what was behind it is there.

A bough with more than two layers' share of the leaves counts as trunk, and its own branches are shared out.  A branch is in the same layer in
every turn and stage.  A tree with few branches has fewer layers than were asked for.  A palm, a grass or another plant that's made and not grown
has none.

The parts are `<picture> layer <number>.png`, as large as the whole tree's picture, and layer 0 is the trunk.  `<picture> layers.txt` has a line for
each layer in each turn, in the order they're drawn in, the farthest first:

| Column | Is |
|---|---|
| `turn` | 1 to 4 |
| `layer` | its number |
| `depth` | how much nearer than the trunk it is, along x + y, in the game's `DEPTH_UNITS` |
| `joint-x`, `joint-y` | where it leaves the trunk, in the game's pixels from the turn's left and top |
| `joint-near` | how much nearer than the trunk's foot that is, along x + y, in fine cells |
| `middle-x`, `middle-y`, `middle-near` | the middle of its leaves, the same way |
| `weight` | its share of the tree's leaves, in thousandths |

They're the grown tree's, so they're the same for a dead one.

## References for Painting

`scripts/propmodels/README.md`, "References from TreeBuilder", says how to paint a tree from one of these drawings with Aseprite and PixelLab: which
options to draw it with, where it goes on a prop's sheet, and the scripts that bring it in.

## Kinds

The first seventeen are the city's.  A tree is grown and has an age.  A plant is made and has none.

| Kind | Species | Made as |
|---|---|---|
| `plane` | Plane, *Platanus × hispanica* | a tree |
| `poplar` | Poplar, *Populus nigra* | a tree |
| `willow` | Willow, *Salix babylonica* | a tree |
| `pine` | Pine, *Pinus sylvestris* | a tree |
| `birch` | Birch, *Betula pendula* | a tree |
| `oak` | Oak, *Quercus robur* | a tree |
| `ginkgo` | Ginkgo, *Ginkgo biloba* | a tree |
| `cherry` | Cherry, *Prunus serrulata* | a tree |
| `jacaranda` | Jacaranda, *Jacaranda mimosifolia* | a tree |
| `white-stinkwood` | White stinkwood, *Celtis africana* | a tree |
| `hook-thorn` | Common hook-thorn, *Senegalia caffra* | a tree |
| `canary-pine` | Canary Island pine, *Pinus canariensis* | a tree |
| `sweet-viburnum` | Sweet viburnum, *Viburnum odoratissimum* | a tree |
| `lilly-pilly` | Magenta lilly pilly, *Syzygium paniculatum* | a tree |
| `bay` | Bay laurel, *Laurus nobilis* | a tree |
| `chinese-hackberry` | Chinese hackberry, *Celtis sinensis* | a tree |
| `karee` | Karee, *Searsia lancea* | a tree |
| `fir` | Fir, *Abies alba* | a tree |
| `box` | Box, *Buxus sempervirens* | a tree |
| `baobab` | Baobab, *Adansonia digitata* | a tree |
| `sequoia` | Giant sequoia, *Sequoiadendron giganteum* | a tree |
| `japanese-maple` | Japanese maple, *Acer palmatum* | a tree |
| `sugar-maple` | Sugar maple, *Acer saccharum* | a tree |
| `umbrella-thorn` | Umbrella thorn, *Vachellia tortilis* | a tree |
| `dragon-tree` | Dragon's blood tree, *Dracaena cinnabari* | a tree |
| `cypress` | Italian cypress, *Cupressus sempervirens* | a tree |
| `stone-pine` | Stone pine, *Pinus pinea* | a tree |
| `spruce` | Norway spruce, *Picea abies* | a tree |
| `beech` | European beech, *Fagus sylvatica* | a tree |
| `horse-chestnut` | Horse chestnut, *Aesculus hippocastanum* | a tree |
| `olive` | Olive, *Olea europaea* | a tree |
| `flame-tree` | Flame tree, *Delonix regia* | a tree |
| `monkey-puzzle` | Monkey puzzle, *Araucaria araucana* | a tree |
| `red-gum` | River red gum, *Eucalyptus camaldulensis* | a tree |
| `magnolia` | Saucer magnolia, *Magnolia × soulangeana* | a tree |
| `cedar` | Cedar of Lebanon, *Cedrus libani* | a tree |
| `aspen` | Quaking aspen, *Populus tremuloides* | a tree |
| `joshua-tree` | Joshua tree, *Yucca brevifolia* | a tree |
| `quiver-tree` | Quiver tree, *Aloidendron dichotomum* | a tree |
| `coconut-palm` | Coconut palm, *Cocos nucifera* | a plant |
| `date-palm` | Date palm, *Phoenix dactylifera* | a plant |
| `rhododendron` | Rhododendron, *Rhododendron ponticum* | a tree |
| `bougainvillea` | Bougainvillea, *Bougainvillea glabra* | a tree |
| `lilac` | Lilac, *Syringa vulgaris* | a tree |
| `gorse` | Gorse, *Ulex europaeus* | a tree |
| `hibiscus` | Hibiscus, *Hibiscus rosa-sinensis* | a tree |
| `wild-olive` | Wild olive, *Olea europaea subsp. cuspidata* | a tree |
| `ankle-thorn` | Ankle thorn, *Vachellia robusta* | a tree |
| `red-ironbark` | Red ironbark, *Eucalyptus sideroxylon* | a tree |
| `pink-flame-tree` | Pink flame tree, *Brachychiton discolor* | a tree |
| `river-bushwillow` | River bushwillow, *Combretum erythrophyllum* | a tree |
| `river-oak` | River oak, *Casuarina cunninghamiana* | a tree |
| `sweet-thorn` | Sweet thorn, *Vachellia karroo* | a tree |
| `pin-oak` | Pin oak, *Quercus palustris* | a tree |
| `fever-tree` | Fever tree, *Vachellia xanthophloea* | a tree |
| `privet` | Glossy privet, *Ligustrum lucidum* | a tree |
| `barberry` | Japanese barberry, *Berberis thunbergii* f. *atropurpurea* | a tree |
| `num-num` | Num-num, *Carissa macrocarpa* | a tree |
| `plumbago` | Cape plumbago, *Plumbago auriculata* | a tree |
| `lavender` | Lavender, *Lavandula angustifolia* | a plant |
| `hydrangea` | Hydrangea, *Hydrangea macrophylla* | a plant |
| `rose` | Rose, *Rosa chinensis* | a plant |
| `protea` | King protea, *Protea cynaroides* | a plant |
| `pampas-grass` | Pampas grass, *Cortaderia selloana* | a plant |
| `bamboo` | Moso bamboo, *Phyllostachys edulis* | a plant |
| `wheat` | Wheat, *Triticum aestivum* | a plant |
| `fountain-grass` | Fountain grass, *Cenchrus setaceus* | a plant |
| `papyrus` | Papyrus, *Cyperus papyrus* | a plant |
| `reed` | Common reed, *Phragmites australis* | a plant |
| `blue-fescue` | Blue fescue, *Festuca glauca* | a plant |
| `maize` | Maize, *Zea mays* | a plant |
| `red-grass` | Red grass, *Themeda triandra* | a plant |
| `spinifex` | Spinifex, *Triodia scariosa* | a plant |
| `feather-grass` | Feather grass, *Stipa pennata* | a plant |
| `bluegrass` | Kentucky bluegrass, *Poa pratensis* | a plant |
| `bermuda-grass` | Bermuda grass, *Cynodon dactylon* | a plant |
| `st-augustine` | St Augustine grass, *Stenotaphrum secundatum* | a plant |
| `rubber-plant` | Rubber plant, *Ficus elastica* | a plant |
| `boston-fern` | Boston fern, *Nephrolepis exaltata* | a plant |

Each fills its own room in the picture, so they aren't drawn to one scale unless [`--to-scale`](#stages-and-size) says so.

## Stages and Size

A tree's stages are all the same tree.  It's grown once, and then loses leaves a clump at a time, and when it's dead some of its branches.  A clump
is about as large as a shrub, so the barberry, the privet and the hibiscus have a smaller one of their own in `TreeKinds.cpp`.  A plant
loses its leaves one at a time, and keeps its stems.  The city's seventeen have PaintCity's colours for a dying tree.  The others' leaves and flowers turn to
straw.

A tree is made to fit its kind's room, so a younger one isn't drawn smaller, and a daisy's as large as an oak.

`--to-scale`, "To scale, %" in the window, draws them by how high they really grow, which ProceduralLib has for each species.  The plane stays the
size it is in the city, and the others are to scale with it.  At 100 that's a true scale: a giant sequoia is more than twice as high as a plane, and
most flowers and grasses are only a few pixels.  Under 100 the differences are smaller by the same rule for all of them, so whichever is higher really
is still drawn higher.  The city's own trees are near what 30 gives.  Heights in fine cells, 1 metre of the plane's being 0.68 of one:

| Kind | Really, metres | At 30 | At 100 |
|---|---|---|---|
| Giant sequoia | 67 | 26.2 | 45.9 |
| Fir | 45 | 23.4 | 31.1 |
| Plane | 30 | 20.5 | 20.5 |
| Ginkgo | 27 | 19.8 | 18.4 |
| Jacaranda | 15 | 16.6 | 10.2 |
| Cherry | 10 | 14.7 | 6.8 |
| Box | 5 | 12.0 | 3.4 |
| Maize | 2.6 | 9.8 | 1.8 |
| King protea | 1 | 7.4 | 0.7 |

A younger tree is then as much smaller than a grown one as it really is.  A tree that's bigger than the usual picture gets a bigger picture.  The game
has room for a prop 22 fine cells high, and 7.6 out from its middle.  The line TreeBuilder writes for each picture, and the window's bottom one, say
how big the tree is beside its kind's room, so they show which ones would have to be made smaller for the game.

## Changing the trees

A tree's shape and bark, and its habitat, are those of its species in ProceduralLib (`TreeSpecies.cpp`, and `PlantKinds.cpp` for the plants), as
Sculpt's are.

`TreeKinds.cpp` has a row for each kind, its species, age, seed and room, and one for each stage.  The city's trees' leaves' colours, and how high and
wide they may be, are PaintCity's (`gasTreeKinds` in `TreeModels.cpp`): change them together.  A tree is made as big as fits both, so one that's too
wide for its height comes out low.

Look at several seeds and ages after changing one.  The window is the quickest way.

| Files | Are |
|---|---|
| `TreeKinds` | the kinds and the stages |
| `TreeBarks` | a species's bark as it greys |
| `GrownTree` | a tree with everything on it, and which twig or leaf each face is part of |
| `StagedTree` | it with what a stage takes away, and its colours |
| `TreeLayers` | the trunk and the groups of branches it's drawn in |
| `TreeTracer` | the view, the light and the path tracer |
| `TreeSettings` | a tree's settings, and their options |
| `TreePicture` | everything that says what a picture is of, and its command |
| `TreeDrawer` | the thread that draws for the window |
| `TreePanel` | the window's settings |
| `TreeWindow`, `TreeWindowTick` | the window |
| `TreeBuilder_Linux`, `TreeBuilder_Windows` | what opens it on each |
| `TreeBuilder` | the program, and the command line |
