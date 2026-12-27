# Painted people

People whom PixelLab painted, pose by pose, cut into a head, a top with its arms, legs with what's on the feet, and a
pack, so that any of them goes with any other of the same build. It needs nothing but Python 3 and the figure in
`../peoplemodels`.

`python make.py` makes everything again from what was painted, and writes the sheets in `Pictures/People/Painted` and
`PaintingTables.h` and `.cpp`. `python make.py worker singer` makes only theirs again, and the tables. What's made on the
way is in `made`, which isn't kept.

| Folder | What's in it |
|---|---|
| `painted` | What PixelLab painted: each person standing, their poses six to a sheet, and lying. A letter is another take |
| `guides` | What each was painted from, with where every pose is on its sheet (`places.txt`, `arms.txt`, `lies.txt`) |
| `walks` | The first frame of each walk and run, and the eight frames PixelLab made of it. The run from behind is in `painted` and `guides` instead |

| File | What it does |
|---|---|
| `crowd.py` | Who there are: the model of each, what they wear and their colours |
| `cyber.py` | The poses' figures, and the steel, straps and lights that go on them |
| `pair.py`, `borrowhead.py`, `posesheet.py`, `armsheet.py`, `lying.py`, `anim.py` | The guides, in the order they're wanted |
| `score.py` | How well each take kept to its guide; the best is used, figure by figure |
| `cutout.py`, `mend.py`, `newface.py` | Each pose cut out, with its colours brought together, and put right where it went wrong |
| `walks.py` | The same for the walks, and the run from in front |
| `runs.py` | The run from behind: its guides (`runs.py guide <name>`), and the same for what's painted over them. PixelLab's animation turns whoever runs away from us to the side, so theirs is painted over the figure picture by picture, which keeps their backs to us and their feet on the way they go. Each picture's top and legs are the ones that keep closest to the figure, from any of the sheets, and the arms swing back the way they came: 2 and 8 can have the same top, and 3 and 7, and 4 and 6. `SPOILT` and `LAME` are the ones it mustn't use. `runs.py walk`, and `runs.py walk front`, do the same for the walks of whoever's animation came back square on to us, or stepping off the same foot twice |
| `trousers.py`, `seam.py` | Five people put right from behind. Only straight after the two above, as `make.py` does |
| `cutparts.py`, `mixwalk.py`, `allparts.py` | Each picture cut into parts, with what was hidden of each filled in |
| `gameparts.py`, `gamesheets.py` | The parts as the game has them, and its sheets and tables. `LENT` in the first is whose top or legs in one pose are used in another, where that came out wrong |
| `mendparts.py` | What goes wrong between one step and the next, put right in the parts before the sheets are written: hair, collars, skirts, hands, bare arms, and whoever's walk from behind is made whole (`WHOLE`). `gameparts.py` runs it |
| `mendposes.py` | What was painted wrong in one pose or a few, found by looking at everybody in all of them, put right after `mendparts.py`. `gameparts.py` runs it |
| `limbs.py` | A limb taken out of the picture it was painted best in and put in every step, by where the figure's is. What it works out of the figures is kept in `made/limbs`: delete that when somebody's build, clothes or poses change in `crowd.py` |
| `faces.py` | Everybody's face from in front: scraps taken off, two pixels between a grown person's eyes, and the heads that were painted again |
| `packs.py` | The packs that nobody painted has on, one sheet to a build: the guides, and what `gamesheets.py` cuts out of them |
| `things.py` | What's carried and what lies about, painted over the shapes in `../peoplemodels/things.py`. Run `things.py cut` after that one |
| `skincheck.py` | Whether anyone has more skin showing than their model has |
| `faults.py` | Looks for what's wrong with everybody's walks, runs and other poses, and lists it worst first in `made/faults`, with pictures of what's suspected. About a third to a half of it is false alarms, so look before mending. `faults.py known` checks it still finds what's been found by eye |
| `gamecheck.py`, `pale.py`, `crowdmix.py`, `zoom.py` | Pictures to look at: the game's people beside these, in other skins, and a mixed crowd |

## Somebody new

1. Say who they are in `crowd.py`. Somebody who has another's head goes in `HEADOF`; a head painted for
   them, as the gangs have, comes out better. Whoever's clothes are close goes in `cutout.py`'s `CLOSE`.
2. `pair.py`, then PixelLab's `edit` through `../pixellab.lua`, 1 generation: `painted/pair <name> x.png`.
   `borrowhead.py` instead, before and after, for whoever is to have a painted head on from the start.
3. `posesheet.py <name>`, and an `edit` of each of the sheets in `guides`. `lying.py <name>` and one more.
4. `cutout.py <name>`, `anim.py <name>`, then `animate` with 8 frames for each in `walks` but `Running back`.
   `runs.py guide <name>`, and an `edit` of both sheets: `painted/<name> run back 0 x.png` and `1`.
   Look at the arms and the heads in every picture as well as the feet, and that a walk steps off each foot in turn. `walks.py` takes rows out of the thighs, or adds them,
   to put each head as high as the figure's, as the animations stretch whoever's on one foot and the head bobs.
5. Say what they can be worn as in `gamesheets.py`, and `make.py <name>`.

It's 14 or 15 generations for a whole person. `skincheck.py`, and look at `pale.py <name>`, before they're used: cloth that's
near the colour of somebody's skin is easily taken for it. Skin that's missed stays pale on everybody. `LEATHER` in
`gameparts.py` is for whoever wears something too like their skin.
