# Painted people

People whom PixelLab painted, pose by pose, cut into a head, a top with its arms, legs with what's on the feet, and a
pack, so that any of them goes with any other of the same build. `Tools/PaintCity` does it, from the pictures here. It's run
from the repository's own folder, and only its x64 build for Windows is used, as others differ by a few pixels.

`PaintCity people everyone` makes everything again from what was painted: the sheets in `Pictures/People/Painted`, and
`PaintingTables.h` and `.cpp`. It takes a quarter of a minute, and only writes what's changed.

| Folder | What's in it |
|---|---|
| `painted` | What PixelLab painted: each person standing, their poses six to a sheet, and lying. A letter is another take |
| `guides` | What the poses and arms were painted over, which the best takes are chosen by, and the runs from behind of whoever's in a towel or in nothing; and where every pose is on its sheet (`places.txt`, `arms.txt`, `lies.txt`, `runs.txt` and the walks') |
| `walks` | The first frame of each walk and run, and the eight frames PixelLab made of it. The run from behind is in `painted` instead |
| `made` | Pictures to look at, which aren't kept |

## Commands

Each starts with `PaintCity people`.

| Command | What it does |
|---|---|
| `everyone` | Everybody, from what was painted to the game's sheets and tables |
| `guide <kind> [people...]` | What PixelLab's given to paint over: see "Somebody new" for the kinds. Everybody's, if nobody's named |
| `scores [people...]` | How well each take kept to its guide; the best is used, figure by figure |
| `faults [people...]` | Looks for what's wrong with everybody's walks, runs and other poses, and lists it worst first in `made/faults`, with pictures of what's suspected. About a third to a half of it is false alarms, so look before mending |
| `faults known` | Whether it still finds what's been found by eye |
| `look [people...]` | Every pose, walk and run, two people to a picture: `made/look` |
| `close <scale> <across> <person:pose:step:side...>` | Single pictures, enlarged, with a ruler every 5 pixels from the feet: `made/close.png`. `worker:Walking:3:b` is the worker's third step from behind, and `worker:Walking:3:b*` the figure they were painted over |
| `work <people...>` | Them at everything that's done with the hands at work (`WorkMovements.h`), as the game draws it, a picture for every two ticks, from in front and behind: `made/work <movement>.png` |
| `holding <people...>` | Each two of them holding each other, from a fine cell apart to a little over two: `made/holding.png` |
| `turning <people...>` | Each of them sitting all twelve ways that a vehicle points, as a passenger and as a driver, as the game draws them: `made/turning.png`. Then all of them in a bus and in a car, with its top off and on, the first of them driving: `made/turning in <vehicle>.png` |
| `falling <people...>` | Each of them going down when they're hit, a row to each: standing, the four pictures of the fall and lying on their back, each of the four ways: `made/falling.png` |
| `firing <people...>` | Each of them with each gun that flashes, all twelve ways, before it does and as it does, with the flash worked out from the gun: `made/firing 0.png` and `1` |
| `changed <folder>` | What isn't as it is on the sheets in a folder, before and after, in `made/changed`. Copy `Pictures/People/Painted` there before changing anything. All of the enforcer's and the guards' are listed whatever's done, as their lights are red here and blue there |
| `cutouts [people...]` | How they were cut out of what was painted, before they're cut into parts: `made/cutouts` |
| `pale [people...]` | Them in another skin and hair, where cloth that's taken for skin shows: `made/pale.png` |
| `skins` | Everybody in several skins, and lying, and how far the game's parts are from what was cut out |
| `bare` | Who has more skin showing than their figure has |
| `crowd` | People put together from each other: pictures, and `made/crowd.html`, where they walk |
| `packs` | The packs that nobody was painted with, on somebody: `made/packs look.png` |
| `things` | What's carried and what lies about, as it was painted: `Pictures/People/Things.png` |

`PaintCity zoom <to> <scale> <file[,x,y,wide,high]...>` puts any pictures side by side and enlarges them.

## Somebody new

1. Say who they are in `gasPaintedPeople`, in `PaintedPeople.cpp`, with a number of their own in `PaintedPeople.h`. Somebody
   can have another's head; a head painted for them, as the gangs have, comes out better. Whoever's clothes are close is
   `PG_Matched`. Give them `PG_LongHair` as well if fair hair hangs down past their shoulders, or it's cut off at the neck from behind.
2. `guide pairs <name>`, then PixelLab's `edit` through `../pixellab.lua`, 1 generation: `painted/pair <name> x.png`.
   For whoever is to have a painted head on from the start it's `guide heads` before, what's painted is saved as
   `painted/raw <name> x.png`, and `guide paste` after makes the pair of it.
3. `guide poses <name>`, `guide arms <name>`, and an `edit` of each of the sheets in `guides`. `guide lying <name>` and one more.
4. `guide starts <name>`, then `animate` with 8 frames for each in `walks` but `Running back`.
   `guide runs <name>`, and an `edit` of both sheets: `painted/<name> run back 0 x.png` and `1`.
   Look at the arms and the heads in every picture as well as the feet, and that a walk steps off each foot in turn: `cutouts`
   shows them, and with nobody named lists the steps that look odd. Rows are taken out of the thighs, or added,
   to put each head as high as the figure's, as the animations stretch whoever's on one foot and the head bobs.
5. `guide turned <name>`, and two or three `edit`s: `painted/<name> turned x.png`. See "Sitting, all twelve ways".
   Whoever's only a head needs this too, as nobody's drawn turned unless their head, top and legs all are.
6. Say what they can be worn as in `PaintingTableText.cpp`, and `everyone`.

It's 17 or 18 generations for a whole person. `bare`, and look at `pale <name>`, before they're used: cloth that's
near the colour of somebody's skin is easily taken for it. Skin that's missed stays pale on everybody. `PG_Leather`, in
`PaintedPeople.h`, is for whoever wears something too like their skin.
Yellow cloth's best painted on pale skin, for the same reason. A badge or a number on somebody's back comes and goes as
they run, so clothes are plain; and long boots hide what a trouser leg does at the shin.

Only the guides that `everyone` reads are kept: `<name> front` and `back`, `0` and `1`; `front 2`, the arms, of whoever has had
them painted; and the four bathers' `run back`. Every other is only for PixelLab, so take it out of `guides` once it's been
painted, but keep its lines in the `.txt` files, which say where everything is in what was painted.

When a figure changes, make its `poses` and `arms` again, and see with `changed` that everybody's sheets are as they were.
A new guide may choose another take, and if it has moved anything in `places.txt` or `arms.txt` the old painting doesn't fit it.
`guide arms` is only for whoever has a `front 2`, and the first frames in `walks` are kept as they were painted from.

Nobody was painted at work. Every pose with both hands or one held out or up (`IsAtWork`) is somebody's painted standing or
sitting one with the figure's arms in place of theirs, in the colours that theirs were painted, so what doesn't move is the
same from one picture to the next. PixelLab asked for them changed the legs and the face a little each time, which flickers.
Those after `PN_Whole` are only a head, for the game to put on other people: the three young women's, with tied hair, a bob
and short hair.  They need no poses, only `pair <name>` and `lie <name>`, which were painted in one picture so that the face
is the same, from the street medic's `lie`, with only her hair changed.  The standing half of a `lie` is higher than a `pair`
is: 4 up in front, and 3 up and 1 right behind.

Two are old women's, with a bob, from the grandmother's `lie`, and with long hair, from the medic's.  Their `pair` is the top
half of their `lie`, as it is.  Those and the grandmother's go only on whoever's grey (`gaeGrey`).  `CHeadMender::MendOnlyHeads`
tidies all five: their neck's whole, nothing's loose beside it or their face, their hair's seen on both sides of their face,
and none of the collar that they were painted in is left.

A bowed head is the upright one with two rows under the eyes taken out (`BowHead` in `PaintingSheets.cpp`).
What's in their hands is in `Things.png`, and `gaaasPersonHands` is where that goes in every pose. A welder's mask is there
too, but goes on their head, and a torch's arc is a picture of its own, as it has no line round it.
Whoever bends over something keeps their hands low: held out in front, the far one comes out beside their head from behind.

PixelLab's animation turns whoever runs away from us to the side, so the run from behind is painted over the figure picture by
picture, which keeps their backs to us and their feet on the way they go. `guide walks-behind` and `guide walks-in-front` do
the same for the walks of whoever's animation came back square on to us, or stepping off the same foot twice.
`guide runs <name> 2,1,3,5` makes sheet 2 with only steps 1, 3 and 5 on it, for those to be painted again.

`guide packs [packs...]` and `guide things` are what the packs and what's carried are painted over.

## Sitting, all twelve ways

A vehicle points twelve ways, so whoever's in it is painted sitting six ways, and the other six are those in a mirror. All six
are on one page, `painted/<name> turned x.png`, with their hands in their lap: from behind, an arm that hung down hid their
legs. Two of the six are how they sit in the city as well, on every chair and bench, and from behind every other sitting
pose is that with the figure's arms. A driver's is too, all twelve ways.

The other four are cut as any pose is, by the figure turned as far (`CPartCutter::CutTurned`), and their head is whatever was
painted where the figure's is. `<name> turned.png` has them for the game, laid out as `PersonPaintings.h` says.

PixelLab keeps to the guide in most of the six and turns somebody round in one or two, most often seen from behind and in a
coat. Another seed turns somebody else, so each page here is put together from the best of each of the six in two or three
takes. Say in the prompt which way each of the six faces.

When one of the six is wrong in all of them, paint it from the page as it's been put together, with the guide only in that one's
place, and say what it should be before anything else. That mended all twelve who needed it, in three takes each. It's 5 or 6
generations for a whole person.

## On their feet, all twelve ways

Whoever has `walks/<name> StandingForward turned <way> x.png` is drawn standing, walking, running and carrying something from pictures
that PixelLab painted from skeletons, in all twelve ways. A way is `front` or `back`, which are the
two that everybody's painted, or 0 to 3 for the four between, and the other six are those in a mirror.

PixelLab only knows eight compass directions, and none of the twelve is one of those: they're 15, 45, 75, 105, 135 and 165 degrees
from facing us. Told in words, or over a figure, it paints the nearest of the eight. It keeps to a skeleton, though.
`people sticks <pose> <people...>` draws them as stick figures at the true angles, and writes where each of their joints is.
`skeleton` in `pixellab.lua` takes one finished picture with its joints, and a skeleton for each picture that's wanted. A run's 3
generations, and it's 48 for one person:

1. Standing and carrying: from heading 3, which is the front that's painted already, round all twelve, and the same from heading 9, the back.
   Take the ways that face us from the first and the others from the second: started from the front, what's on their back loses its
   lights. Each way's there twice, once in a mirror, so take the better.
2. The skeletons of `people sticks StandingForward` go in the same two runs, after those that stand.
3. Walking and running, one run each for each of the six ways: from the one standing that way, and the eight steps of
   `people sticks Walking` or `Running`.
   Put steps 7 and 8 before the eight as well, and leave out the first two pictures that come back. The second picture of a run is
   often the first one over again, whatever its skeleton: her knee stood still for a step and then jumped.

4. Holding a rail and with their hands in their pockets, as they stand in a bus or a train: the skeletons of
   `people sticks StandingReaching` and `StandingInPockets`, both in one run from the front and one from the back.

They're kept as `walks/<name> <pose> turned <way> x.png`, and `<pose> turned <way> frame<step> x.png` for a step, 1 to 8. They're
used where they are in their picture, as the skeletons are the figure's own.

All four of those standing poses fit in one run from the front and one from the back, 12 pictures each, so it's 42 for one person with
the walking and running. The gangs' two men were painted that way on 2027-01-02, 167 generations for both with the retakes:

- The start was the pair itself, each half in its 64 by 64 picture, where the figure's pair guide has it. `people starts` puts the head on
  that they have in the game, which was still their old one.
- Say what their arms do in each pose in turn. "One hand raised" lifted an arm in the poses after it as well.
- Look at the one standing from behind before the walks are started from it. It came back turned right to the side, and was put right by
  another seed.
- The pictures that come back are in `takes[1].results`, after as many empty frames as there are skeletons. Bits of hands float beside some:
  keep the biggest piece of each.
- A script's own file that reads a picture makes Aseprite ask whether it may, and the run waits for that without saying so. Read and save
  them in functions written in the `run_lua` call.

Lay the skeleton over the start picture first: they have to line up. Clean the start too: a smudge between its boots came back as a
shadow in every step, whatever was said.

The front and the back are painted this way as well, and not left as they were, or their boots and jacket change as they turn. They
go in after everything else is mended, as they don't need it. From in front and behind they keep the head that they had, and the
ways between have the one that they were painted standing with. Whoever carries something as they go has the top that they stand and
hold it with. `going <people...>` draws all of it as the game does.

Everybody's painted this way but the two in nothing, who only have the front and the back. Whoever's drawn turned needs the page of
them sitting as well, for their head: the two in towels have theirs from how they stand. The towel woman's hair was
taken out of her steps from in front, as it lay on her shoulder whoever's head she had.

`PaintedEveryone.cpp` mends what's left over after they're cut up: a hand that hung over their thighs, or an arm beside them, when they
walk holding something; hair that swung out behind; and what was filled in behind a head and shows past a smaller one.

The game turns people twelve ways as they walk (`uiHeading` of an `SCityWalker`) and as they ride in a vehicle. Whoever fights, talks or
pushes a stretcher, or has stood still for a while, faces the nearest of four sides (`uiFacing` is an `ECitySide`). Nobody's painted turned with
their hands in their pockets, or with their arms as still as they are when they dawdle, so between the four sides they have the arms of
whoever stands with them down.

## The gangs' colours

There are four jackets, two for men and two for women, and sixteen gangs. They were painted black, and one of the women's brown, with pink and green
marks, and the game gives them the colour of whoever's gang wears one (`gasGangNames` in `CityGangs.cpp`). `GetGangPercent` in `PaintingSheets.cpp`
says of each pixel of the top whether it's leather or a mark, by how bright and how strong its colour is, and how bright it is of the gang's colour.
Seams, studs and what's under the jacket stay as they were painted. A gang has the same jacket for all its men, and the same for all its women.

## Going down

Whoever's hit goes down in four pictures: hit, on their knees, on their hands, and on their front (`FP_FallingHit` to `FP_Fallen`).
`guide falls <name>` draws the figure at all four, one sheet from in front and one from behind, and each is an `edit`, 1 generation:
`painted/fall <name> front a x.png`, then `b` and on for more takes. The best of the takes is used, picture by picture. About half
were worth another take.

Their head's cut out where it was painted, and that's seldom quite where the figure's is. `GetHeadOff` in `GameParts.cpp` looks for it
by its colours, and by its shape where their clothes are of the same colours. `gasFallenHeads` says where it is for whoever that doesn't
do for: look at everybody from behind with `falling` whenever any of it's changed, as what puts one right moves another.

That's only to take the painted head off and carry their clothes on under it. They were painted with it hanging in front of their chest,
and a standing head put there looks as if it's come off their neck. So the game's goes on the end of their neck, `sOverNeck` in
`FigurePoses.h`, and lower where their shoulders were painted lower (`GetHeadDrop`). It has no neck, from in front or behind, as a head that
hangs hides it: that's the fourth head on each sheet, `HangHead` in `PaintingSheets.cpp`. What went with the painted head is put right by
`JoinArms` and `RemoveWisps`, and `PartJacket` keeps a gang's colour on its jacket and off its trousers.

## Somebody on a horse

`people riders` draws the elf lord and lady, 1.3 times as tall as other people, and their horse as stick figures all twelve ways:
`lord`, `lady`, `both` on one horse, `horse`, `lord-on-foot` and `lady-on-foot`. `made/riders <rider>.png` is to look at, with the ways
that face us (2 to 7) in its first row and 8 to 1 in its second. `made/riders <rider>.txt` is the same as a rig, which `rig` in
`pixellab.lua` gives to PixelLab as a custom skeleton, as its own 18 joints are only a person's.

It works as `skeleton` does, from one finished picture that lines up with its heading's joints. A rig has one side nearest for a whole
run, so headings 11 to 4 go in one run and 5 to 10 in another. Mounted pictures are 160 by 160 with their feet at 80, 124, and those
on foot are 96 by 96 with them at 48, 82. Nothing's been painted from one yet. What they look like is in `riders`, all at heading 3, and
what's to be painted is in `PixelLabList.txt`, "The elf lord and lady".

```lua
local file = io.open("<made>/riders lord.txt")
local rig = PL.rig(file:read("a"))
file:close()
PL.run{ tool = "rig", takes = { { prompt = "...", action = "stand", rig = rig,
  poses = { "3 0", "11 0", "0 0", "1 0", "2 0", "3 0", "4 0" } } } }
```

A pose is a heading and a step, which is 0 but for those who are mounting or stooping. `lord-mounting` and `lady-mounting` are ten steps, 0 to 9, in the four ways
that the city's sides are: 3, 6, 9 and 0, from the top of the picture. They get on from the side that's nearest us, so that the horse
never hides them, and 6 and 0 are 3 and 9 in a mirror but for their hands. Step 9 is them riding, as `lord` and `lady` have them, so a
run starts from that picture when it's painted, and goes back to 0. Getting off is the same pictures, the last first.

A doorway is 9 fine cells high and they're taller, so they stoop to go through one. `lord-stooping` and `lady-stooping` are the eight
steps of a walk, 0 to 7, in the same four ways. Step 0 is the walk's own first and the walk's first comes after step 7, so they take
the place of one round of it, and the middle of them is in the doorway at step 6. The frame's on the sheet to look at but not in the
rig. The command says how much room there is over their head, and fails if it's too little.

`lord-mounted-walk`, `lord-mounted-gallop` and `lord-walk`, and the lady's, are eight steps, 0 to 7, all twelve ways, the sheet's first
row being heading 2. Each comes round to its first again. The horse's hooves stay where they are while they're on the ground, which
the command checks: in a step of the walk it goes 1.0 fine cells forward, in one of the gallop 2.5, and somebody on foot 1.1.

Step 8 in all of these and in the stooping ones is them standing, as `lord` or `lord-on-foot` has them. It isn't on the sheets. A run
starts from that picture: `poses = { "3 8", "3 0", "3 1", ... "3 7" }`.

`horse-still`, `lord-mounted-still`, `lady-mounted-still`, `lord-still` and `lady-still` are what they do standing still, headings 3, 6,
9 and 0. Step 0 is them standing, the first thing they do is steps 10 and on, the second 20 and on, up to 120: the command says what each
is. The sheets have a row to each, heading 3 on the left and 9 on the right. They look and turn towards us first, and the horse uses the
legs that are nearest. Cloaks, ears and breath have no joints, so the prompt has to say what those do.

Their right hand is for what they carry, so it's never the left one in a mirror. On a horse it's on their thigh, with the reins in the
other, and it stays where it is in all that they do standing still, but for hands behind his back and smoothing her glove.

On the sheets blue is their own right and red their left.

## Holding a weapon

Told in words to hold a gun, PixelLab draws every one flat across them. So people are painted with empty fists, from a skeleton
whose hands are where that weapon's are, and the weapon's drawn by itself and laid in them. `PeopleGuns.cpp` has both: how far along,
across and up each hand is, where it points, and the weapon as a model, so that they're at the same angle whichever way they face.

`people sticks <weapon> <people...>` writes the skeletons, for Pistol, Shotgun, Automatic, AutomaticLow and Knife. Three of them go in
one run from the front and one from the back, 6 generations a person, as `walks/<name> StandingAiming`, `StandingAimingLong` and
`StandingRaising turned <way> x.png`, and the enforcer's `StandingGunLow`. Whoever has none of those has the figure's arms, in the colours
of theirs. `people weapons` draws `Pictures/People/Weapons.png`: each weapon from the six ways, and beside it how near it is,
and `Flashes.png`: what's seen at its muzzle as it's fired.
`people armed <people...>` draws them with every weapon as the game does.

The enforcer has no face to be seen and is one painting, whoever's inside. Their lights are red here, as the guards'
are, and the police's blue in the game: `PaintingSheets.cpp` turns them as it writes the sheets. PixelLab gave them another helmet in every picture, so
their own was put back on from the guide.

## Where it's done

The files are in `Tools/PaintCity/PaintCity`, in the order that `CPaintedEveryone` in `PaintedEveryone.cpp` uses them.

| File | What it does |
|---|---|
| `PaintedPeople.cpp`, `PaintedGarments.cpp`, `PaintedWorn.cpp`, `PaintedFigure.cpp` | Who there are, what they wear and their colours; the figures they're painted over, and the steel, straps and lights on them |
| `PaintingFiles.cpp`, `PersonGuides.cpp`, `PeopleGuides.cpp` | What was painted, and the best of each; the guides |
| `PersonCutout.cpp`, `PersonMend.cpp`, `PersonFace.cpp` | Each pose cut out, with its colours brought together, and put right where it went wrong |
| `PersonSteps.cpp` | The same for the walks, and the run from in front |
| `PersonRuns.cpp` | The run from behind, and the walks that were painted picture by picture. Each picture's top and legs are the ones that keep closest to the figure, from any of the sheets, and the arms swing back the way they came: 2 and 8 can have the same top, and 3 and 7, and 4 and 6. `gasSpoilt` and `gasLame` are the ones it mustn't use |
| `TurnedCutout.cpp` | Them sitting, standing, walking and running the ways between |
| `PersonLegs.cpp` | Five people put right from behind |
| `PersonModel.cpp`, `PartCutter.cpp` | Each picture cut into parts, with what was hidden of each filled in |
| `GameParts.cpp` | The parts as the game has them. `gasLentPoses` is whose top or legs in one pose are used in another, where that came out wrong |
| `PaintedPacks.cpp` | The packs that nobody painted has on |
| `PartMender.cpp`, `PartMenderTops.cpp`, `PartMenderLoose.cpp` | What goes wrong between one step and the next, put right in the parts: hair, collars, skirts, hands, bare arms, and whoever's walk from behind is made whole |
| `LimbFigure.cpp`, `LimbPaints.cpp` | A limb taken out of the picture it was painted best in and put in every step, by where the figure's is |
| `HeadMender.cpp`, `HeadMenderHats.cpp` | Everybody's face from in front: scraps taken off, two pixels between a grown person's eyes, and the heads that were painted again |
| `PoseMender.cpp` | What was painted wrong in one pose or a few, found by looking at everybody in all of them |
| `PaintingSheets.cpp`, `PaintingTableText.cpp` | The sheets and the tables |
| `FaultFinder.cpp` and the other `Fault` files | What's wrong with them |
| `PersonView.cpp`, `PeopleLooks.cpp`, `PeopleCrowd.cpp` | Them as the game draws them, and pictures to look at |
| `PeopleWork.cpp`, `PeopleTurning.cpp` | People at work, and in what they ride in, by the game's own drawing |
