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
| `PaintCity walls guides` | Makes `in` from `before` and `guides` |
| `PaintCity walls finish [styles...]` | Cuts `painted` into `Pictures/Facades`, every style's or only those |
| `PaintCity walls show <out.png> <sheets...>` | Sheets side by side, twice the size |

`walls finish` (`WallComposer.cpp`) finds a style's plain wall among its cells, evens out its light, makes rust into steel, and puts each piece
on it, so that a sheet has one wall all over and a storey goes on into the next.
