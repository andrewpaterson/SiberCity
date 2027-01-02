# The city's pictures

`Finished` holds the pictures that have been painted, each named by the hash of what it is a picture of. A city uses
them where it has them and its guides, plain blocks of colour, for the rest.

`Facades` holds the outside walls, three sheets for each style of building (`concrete slab`, `concrete slab 2` and
`concrete slab 3`) and three more for most with what's less often in a wall (`concrete slab more`), and two of what's seen
where the ground drops, `retaining walls` and `rock faces`, and the canal's sides, `canal walls`. `Grounds` holds the ground, a tile for each kind of
it. The guides have them, so most of the city is painted by these few.

`Props` holds what stands about on the map, from lamps and cars to desks and shops' signs, a sheet for each. A prop isn't
part of a pattern's picture: it's drawn over the level it stands on.

`Layers` holds the trees again, each cut into its trunk and groups of its branches, for the wind to move. `<tree>.txt` says where each goes and how near
it is (`SwayLayers.h`). `PaintCity props finish` writes both with the tree's sheet in `Props`.

`Blades` has the grass on the banks, for the wind to lean, on a sheet of the same name as the bank's in `Props`, whose own picture is
the ground without it. `Blades.h` says what's on one. `PaintCity props finish` writes both.

`People` holds the parts people are put together from, 48 pixels high in all: `Legs` (below the knees), `Middle`, `Top`
(with the arms), `Pack` and `Head`, a sheet for each style. `PaintCity people finish` makes them, with `PeopleTables.h`, which
says how big a frame is and where its joint is. A column is a frame. The rows are a man, a woman and a child, each from
the front walking to the lower right and then from behind walking to the upper left; the other two ways are these
mirrored. The left half is in set colours that say what a pixel is of, as skin, hair or cloth, and the right half is how
near each is. So they aren't for painting on by hand: change the model, or the painted outfits it's coloured from.

`People/Painted` holds people whom PixelLab painted, each cut into a head, a top with its arms, legs with what's on the
feet, and a pack. The game puts whoever has on only what's been painted together from these, mixing one's head with
another's top and another's legs, and anyone else from the sheets above. A sheet's rows are the legs, the top, the pack
and the head, each from the front and then from behind. Its left half is as it was painted. In its right half red is how
near each pixel is, green is whose colour it has (0 its own, 128 the person's skin, 255 their hair) and blue is how bright
that is, in hundredths. `PaintCity people everyone` makes them from what's in
`scripts/peoplepainted`, with `PaintingTables.h`, which says what each can be worn as.

`People/Things.png` is a baby held and lying, food, a meal, a shopping bag, rubbish, a sack and washing, from the front
and under that from behind, with how near they are in its right half. `PaintCity people things` makes it.

To see somebody close up at whatever people do, on a floor of lines that shows whether their feet stay where they're put,
build and run `Tools/WatchPeople/WatchPeople.sln`. What they do is chosen from its list, and its window says the keys.

The sheets in `People` itself are five people painted before that, standing and walking, whom the outfits were modelled
on. The city doesn't read them.

What hangs on a wall has only two turns on its sheet, for walls that face south and east, as no others are seen. A big
screen is two props, its left half and its right, and each of its pictures is the next one's next.

`Vehicles` holds each vehicle as it goes round a corner, the eight ways between the four its props are painted in, 30
degrees apart: 544 by 272, 4 boxes by 2 of 136 by 136, with the middle of the vehicle on the road at (68, 92) of each.
They're the props' own pictures laid on a smooth model of the vehicle and seen again from there, so when a vehicle's prop
is painted again these are to be made again.

`Vehicles/<name> doors.png` holds the doors of those that park, open: 544 across, 4 boxes of 136 by 136 for the ways it
parks, north, east, south and west, with the vehicle's middle at (68, 92) of each. Its rows are the side's door half open
and open, and then the back's pair, for a van, a truck and an ambulance. Only what the door changes is there, to be drawn
over the vehicle, and it's coloured as the vehicle is. The side is the one that's seen, and the back's rows are empty where
it's seen from in front. They're made by PaintCity's `vehicles doors` out of the vehicle's own pictures.

A vehicle is painted in one colour and shown in four, by `gasVehicleColours` in `VehicleColours.cpp`;
`gasVehicleBodies` there says which of a picture's hues are its body. A taxi is a car in ochre, with a sign on its roof
that isn't painted either.

The bus never parks. The police car, the ambulance and the rubbish truck only park where the city keeps them, by a station, a
clinic or a warehouse, and those are taken from the same sheets. All twelve of their ways are on them, 30 degrees apart from
north: 704 by 528, 4 boxes by 3 of 176 by 176, with the middle of the vehicle at (88, 112) of each. The two lamps on a roof are
exactly (224, 74, 60) and (90, 176, 232), which are the only pixels that flash. A police car's are both blue, and its first
is (90, 176, 231).

People are seen riding in the bus. `bus inside.png`, laid out as `bus.png` is, is its floor, seats and far walls, and `bus.png`
is its outside with holes for windows, drawn over whoever's in it. PaintCity's `vehicles carriers` makes both: the inside from
a model with a seat for each place in `Carriers.cpp`, and the outside out of the painted bus,
`scripts/propmodels/painted/bus.png`. So paint that one again, not these, and then run it.

It makes `bus doors.png` too: all of the outside with its doors half open, and under that wide open, 704 by 352, 4 boxes by 2
of 176 by 176 for north, east, south and west. The first two of each row are empty, as the doors aren't seen from there.

A train is five more such sheets, each a length of a car: its front, its middle, a car's end and the next one's start,
and its back. `PaintCity train` makes them from a model, into `scripts/propmodels/painted`, and `vehicles carriers` then makes
each one's inside, outside and doors as it does the bus's. Run both, in that order, after changing the model.

Cars, vans, trucks, police cars, ambulances and rubbish trucks are seen into as well. `<name> inside.png`, laid out as `bus.png`
is, has only what's behind their glass. The game cuts the windows out of the painted pictures just where it has something, in every
colour, so they're painted with their glass. After painting one anew, look at its panes in PaintCity's `CarInsides.cpp`.

`Turning` holds what turns on a roof, twelve ways round, 30 degrees apart: 384 by 288, 4 boxes by 3 of 96 by 96, with the
middle of the game cell it stands on at (48, 88) of each. It's shown over the prop of that name, whose own picture has only
what the part stands on. The brass rings of the rich are there too, 24 ways round for each of the four turns, one turn after
another: 1152 by 768. The picture of living moss has no such sheet: the game makes its frames from its own picture. `PaintCity
props moves <out.png>` shows every frame of both.

`Concept` holds the art that shows how the city is to look: a street seen from the side, in four layers from the sky to
the near shops, that share 43 colours. The city doesn't read it. `Strip.png` is a piece of it that's put on each sheet
of walls to be painted, for PixelLab to match. The sheets there are now were matched to a strip of another picture, a
darker city at night, which isn't kept here. `Now and younger, to scale.png` has the
city's 24 trees of 29 December 2026 as high as they'd really be at their age, each with a younger one next to it and
somebody 1.75 metres tall. TreeBuilder drew them. `birch.png` is the lush birch's first turn in its layers, for the first try at having
PixelLab paint a tree's parts, which isn't done any more (`TreeLayersPlan.txt`, step 10).

`Concept/Plane trees` has the planes PixelLab painted on 28 December 2026, when the city's were too even: F, G and H, and
four more after each of them. The trees are TreeBuilder's instead since the day after (`TreeLayersPlan.txt`), so these only
show how uneven a real crown is. `Concept/Slum` is the look that was chosen for the slum the same day, steel plates,
containers and old space age capsules in one stack, by day, at night and in the dark.

To make more, build `Tools/MakeCity/MakeCity.sln` and, from the repository's folder, run

    Tools\MakeCity\x64\Release\MakeCity.exe --pictures Pictures --paint 20

which writes for the 20 most used pictures not yet made:

- `Sheets`: the picture's guide among its neighbours, with the finished ones in place of theirs (240 by 256, which
  PixelLab takes). Ground is shown as the city shows it, the ground in front over its sides and nothing standing on it.
- `Masks`: white where the sheet of the same name is to be painted and black where it is to be left.
- `Guides`: the picture's guide alone (80 by 88, 6 taller on a slope).
- `Pictures.txt`: every picture the city needs, the most used first, with how often it is used and the words to give
  PixelLab.
- `FacadeGuides`: every style's sheets of walls, 256 by 256: its own, ` more` and ` doors`, which has the double doors and a single one of glass.
- `PropGuides`: every prop's sheet, on a clear background: one picture for each way it's turned that looks different, side
  by side. Two that its fine cells are the same in are one picture, but not of what's `true` in PropBoxes.cpp's `gasThings`: that has a
  front, which its cells don't tell. A vehicle is on one sheet, its two halves together, and is cut in two as it's read.

Guides and sheets are in each thing's true colours, with the joints between slabs and along kerbs already drawn, and
with the walls and the ground that are painted.

A picture in `Facades` with only a kind's name, such as `concrete column`, 40 by 48, is for that kind wherever it is and
not only at a game cell's edge: the motorway's barriers, beams and piers, and posts.

Walls are painted first. Have PixelLab's edit redraw a sheet from `FacadeGuides`, for 1 generation, and save it under
the same name in `Facades`. `scripts/wallsheets` has what was painted, and `PaintCity walls finish` cuts it up so
that a sheet has one plain wall all over. Say what each block is, ask for the style of the strip at the top, and say there's to
be no rust, wires or stains, or it adds plenty. A pipe has to be the same at the top of its storey as at the bottom, and
PixelLab ends it in a bend, so put that right by hand. Where a storey is on the sheet twice the first is used.
The sheets of cliffs have one three levels high, one two and one a level high, each twice; a higher one has the middle of the
first again. Each has to go on into itself from side to side, as it's repeated along the whole of a cliff. A wall on the screen
is the flat picture with its columns slid up or down, so what's painted is seen pixel for pixel.

A tile of ground is 80 by 40, named by its kind's words, and fills the corners outside the diamond with what the next
tiles have there. It's repeated everywhere, so it must be nearly plain. `gutter`, `drain grate` and `alley gutter` are made by `PaintCity grounds gutters`,
and only the fine cell along each of their sides is seen.

A slab, in `Grounds` too, is 240 by 120: 3 by 3 game cells of asphalt, a yard's concrete, an alley, waste ground or a
roof painted together, with cracks, repairs, grates and puddles. `gasGroundSlabs` in `GroundSlabs.cpp` has their names and how often each is laid. Where a
kind has slabs they're shown in place of its tile. Half are laid mirrored, so there can be no lettering on one.
The glass and old sheet roofs of workshops are slabs too, and `scripts/plainblocks` has how they, the gravel and the motorway were painted.
The canal's water is four such slabs and an oily one, made by `PaintCity grounds water`: no ripple crosses a slab's
edge, so they need no matching. Its bed is six more and `concrete under the water` in `Facades` is the foot of its walls,
made by `PaintCity grounds bed`. They're only seen from under the ground, with the water out.

A prop is painted like a wall: have PixelLab's edit redraw its sheet from `PropGuides`, for 1 generation, and save it at
the same size and under the same name in `Props`, with the background still clear. It may go a few pixels outside its
guide. Several props' guides fit on one sheet of 256 by 256, on a dark plain background, and cost 1 generation together. The name ends in a hash of its fine cells, so a prop whose shape has changed is to paint again.
PixelLab keeps a guide's steps, so what should slope or be round is better painted over a smooth picture of it, drawn
exactly where the guide is.

The things on roofs, streets and yards were made that way, by `Tools/PaintCity` (`scripts/propmodels/README.md` says how). To change one,
change its model there and not its picture here, or the next one made writes over it.

To see some of the city without starting the game, 900 by 700 pixels of it at 21:00 round the game cell 322, 277:

    Tools\MakeCity\x64\Release\MakeCity.exe --pictures Pictures --view 322,277,900,700 --to view --minute 1260

`--levels 2` cuts it off at the ground's storey, so that its rooms are seen, and `--make city --seed 1 --where 114` says where
each of a prop is, by its number in `Props.h`.

In Aseprite, with the PixelLab plugin (`scripts/README.md` says how Claude drives it):

1. Open the sheet and have PixelLab's edit redraw the whole of it, for 1 generation. It keeps the edges and joints and
   adds the texture, so ask only for that, and for something plain where the tile is used very often: a crack or a stain
   shows as a pattern. Inpainting the mask costs 10 to 25 and made up things that aren't there.
2. Save the sheet, whole, as a PNG of the same name in `Finished`, in the colours it came in. The mask says which part of
   it is the picture. A tile alone, of the guide's size, will do as well.

Painting a whole place at once is cheaper, and what is in it matches:

    Tools\MakeCity\x64\Release\MakeCity.exe --pictures Pictures --screen 553,493

writes `Screens/553,493.png`, 256 by 256, the city as it is seen with that game cell in the middle, and says how much of
each picture in it can be cut out. Have PixelLab's edit redraw it, for 1 generation, save what comes back as a PNG, and
add `--cut <the PNG>` to the same command: each picture that isn't finished yet and can be seen whole there is cut out of
it into `Finished`. Finished pictures are never written over. PixelLab may light other windows than the guide does and
tint the concrete, so look at each one before cutting.

Where the lane beside the motorway that a slip road ends in narrows to nothing, its barrier, girder and line go down in
steps of a fine cell. Those patterns are in `Finished` as a slope, drawn by `PaintCity ramps finish`, which works out where
the slope is for itself and has every other colour from the guides, so that they match the motorway's next to them. They're
the same in every city. If how that lane is built changes, delete them and run it again. A finished picture's outline
is its own: nothing is there where it's clear, though its guide has something.

Run MakeCity again and the next sheets have it among their neighbours. It says of a finished picture if it's of the
wrong size or can't be read, and goes on with the guide. A picture whose pattern has changed since
has another name, so it's listed as to make again; its old file is never deleted.
