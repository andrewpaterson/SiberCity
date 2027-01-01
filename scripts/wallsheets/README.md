# The sheets of outside walls

`Pictures/Facades` has three sheets of each style of building, and three more of most with what's less often in a wall: a
building has one of them, so two of a style beside each other differ. PixelLab painted them, and `Tools/PaintCity` cuts what it
painted into sheets that go together. It's run from the repository's own folder.

| File | What it is |
|---|---|
| `before` | The walls as they were before |
| `guides` | MakeCity's `FacadeGuides`, plain blocks of colour |
| `in` | What was painted: the ones that end in `full`, with the wall over the whole sheet |
| `painted` | What PixelLab made of each, three takes: 256 by 256, `edit`, 1 generation each |

| Command | What it does |
|---|---|
| `PaintCity walls slum` | Draws the slum's walls into `before`, as they were never in the city |
| `PaintCity walls guides` | Makes `in` from `before` and `guides` |
| `PaintCity walls doors <styles...>` | Makes `in/<style> doors 1.png` to `3`, doors to paint on a style's finished walls: only for doors that are to be painted again |
| `PaintCity walls finish [styles...]` | Cuts `painted` into `Pictures/Facades`, every style's or only those |
| `PaintCity walls marks` | Cuts what shots leave out of `painted/shot marks 1.png` and `2.png` into `Pictures/Facades/shot marks.png`, and a shop's smashed window out of `painted/smashed window.png` into `Pictures/Facades/smashed window.png` |
| `PaintCity walls show <out.png> <sheets...>` | Sheets side by side, twice the size |

`walls finish` (`WallComposer.cpp`) finds a style's plain wall among its cells, evens out its light, makes rust into steel, and
puts each piece on it, so that a sheet has one wall all over and a storey goes on into the next.

`concrete slab`, `glazed tile` and `ribbed concrete` have windows in a band, whose frame was painted black. It's drawn instead
(`WallBands.cpp`), out of what the wall is made of and from its colour: jointed slabs, a row of tiles or smooth concrete. The pairs of
windows on their sheets of more have the same. A game cell has the frame on the right of its glass only; the game makes the left end
of a band from that (`CFacades::AddBandEnd`).

## Doors

A building's doors slide, so none has hinges or a handle, and there's nothing across where two leaves meet. Three more sheets of
each style, `<style> doors.png`, have its double doors, one of steel and one of glass, and a single one of glass, which is the single one
in its first sheets with a leaf of the glass double one in it.

| File | What it is |
|---|---|
| `in/<style> doors <1 to 3>.png` | What was painted: doors modelled on that one of the style's finished sheets |
| `painted/<style> doors <1 or 2>.png` | What PixelLab made of the first two: 256 by 256, `edit`, seeds 11 and 42, 1 generation each |

`walls finish` (`WallDoors.cpp`) fits them where the game's openings are: a single leaf is x 138 to 157 and a double door's two
are x 53 to 82 and x 173 to 202, all of them y 190 to 243. What's painted is never quite where its guide had it, so a table there
says where each painting's doors are, and has to be measured again for a new one.

## The slum's

`container wall`, `welded plate` and `old capsule` are the slum's, and a building of its may have another on each storey. What
they're painted over is drawn by `walls slum` (`SlumWalls.cpp`): a wall that repeats every game cell, with the windows, shutters
and doors of `patched sheet` on it. Their rust and paint are left as they were painted (`bWorn`), and a piece is cut out without any
of the wall round it. The container's three sheets are one paint in three colours, teal, blue and dull green (`gasContainerTints`).
Their doors are other styles', without a painting of their own (`gasSalvagedDoors` in `WallDoors.cpp`), and the bundle of cables is
always the first take's, that has it straight.

Brown ribbed steel looks like wooden planks, so no container is brown.

## What shots leave

`Pictures/Facades/shot marks.png` has four holes for walls of concrete and brick, four for steel and four for tiles and blocks, each
9 by 9, and under them a cracked window, 35 by 27. The game (`AreaMarks.cpp`) puts a hole flat on the wall that was hit, and a crack only on the pane of
glass that was. They're cut from two paintings of walls that have been shot (256 by 256, `edit`, seeds 31 and 32), by a table in
`ShotMarks.cpp` of where each hole is.
