# The railway's track

The track is four game cells across, and every game cell along it is the same. So it's four pictures for a railway that goes
north and south, and the same four in a mirror for one that goes east and west. They're in `Pictures/Finished`, and are the same
in every city.

| File | What it is |
|---|---|
| `guide.png` | What was painted: `MakeCity --make city --seed 2 --screen 90,114`, before there was a painting of any |
| `painted/track 1.png`, `track 2.png` | What PixelLab made of it: `edit`, 256 by 256, 1 generation each |
| `track.png` | The four pieces, from west to east, as they are in `Finished` |

| Game cell across, from the line's edge | North and south | East and west |
|---|---|---|
| 2 | `ec4cdb1e703daa3f` | `32d06fb91c47ce9f` |
| 3 | `a8e99bd57597c1df` | `ecfc9043b99a157f` |
| 4 | `b92e64d6923a09df` | `e167879006ad4d7f` |
| 5 | `4e58c4144adc46bf` | `7928b7cfa598b29f` |

The gravel, rails and sleepers are the second painting's, whose gravel is the most even, and the girders along the edges are the
first's. The rust and the tops of the rails were dulled and the sleepers made grey, to go with the city. Then they were cut out with
`--cut`. The mirrored ones have their sides as light as the guides' are on that side.

If `BuildRailway` in `LineBuilder.cpp` changes, their names do too, and they have to be cut out again.
