# TreeBuilder

Draws the city's trees as references to paint and model them from.  Each tree is grown (ProceduralLib's `CMeshTree`), with every leaf, and
drawn with a path tracer from the game's own view and in its light, so a reference lies over a sprite of the same tree.

It runs in two ways.  With no options it opens a window to play with a tree in.  With any, it draws PNGs on a clear ground and opens nothing.

## Window

    TreeBuilder

Choose a species, a stage, a turn (or all four side by side), and change any of the tree's settings: age, seed, branch angle, leaves, blossom
and so on, with the rest of them under Advanced.  A rough tree with bigger and fewer leaves is drawn while a setting is dragged.  Then the whole
tree takes its place, and gets smoother until it has all its rays.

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

| Option | Is | Without it |
|---|---|---|
| `--kind` | plane, poplar, willow, pine, birch, oak, ginkgo, cherry, fir or bush, or `all` for the city's eight (not fir and bush) | it must be there |
| `--stage` | lush, well, thin, dying or dead, or `all` | lush |
| `--turn` | 1 to 4, or `all` for the four side by side | 1 |
| `--scale` | pixels to one of the game's, each way, 1 to 16 | 4 |
| `--rays` | rays to a pixel, 1 to 4096: more is smoother and slower | 48 |
| `--to` | the folder the pictures go in, or a file ending in `.png` for a single picture | `Pictures/Trees`, which git ignores |

Every setting in the window is an option too, by its name: "Branch angle" is `--branch-angle`.  `TreeBuilder --help` lists them with their ranges.
An option that won't do draws nothing, says which it is, and returns 1.

A picture is `<kind> <stage> <turn>.png`, or `<kind> <stage>.png` with all four turns.  A turn is 188 by 224 of the game's pixels, as PaintCity
draws a prop of 2 by 2 game cells.  The light stays where it is as the tree turns.  The same options draw the same picture each time, and the window
saves exactly what its command draws.  A Windows build's can differ from a Linux one's in a pixel or so.

## Stages and Size

A tree's stages are all the same tree.  It's grown once, and then loses leaves a clump at a time, and when it's dead some of its branches.

A tree is always made to fit its kind's room, so a younger one isn't drawn smaller.

## Changing the trees

A tree's shape and bark are those of its species in ProceduralLib (`TreeSpecies.cpp`), as Sculpt's are.

`TreeKinds.cpp` has a row for each kind, its species, age, seed and colours, and one for each stage.  The leaves' colours, and how high and wide
a tree may be, are PaintCity's (`gasTreeKinds` in `TreeModels.cpp`): change them together.  A tree is made as big as fits both, so one that's too
wide for its height comes out low.

Look at several seeds and ages after changing one.  The window is the quickest way.

| Files | Are |
|---|---|
| `TreeKinds` | the kinds and the stages |
| `TreeBarks` | a species's bark as it greys |
| `GrownTree` | a tree with everything on it, and which twig or leaf each face is part of |
| `StagedTree` | it with what a stage takes away, and its colours |
| `TreeTracer` | the view, the light and the path tracer |
| `TreeSettings` | a tree's settings, and their options |
| `TreePicture` | everything that says what a picture is of, and its command |
| `TreeDrawer` | the thread that draws for the window |
| `TreePanel` | the window's settings |
| `TreeWindow`, `TreeWindowTick` | the window |
| `TreeBuilder_Linux`, `TreeBuilder_Windows` | what opens it on each |
| `TreeBuilder` | the program, and the command line |
