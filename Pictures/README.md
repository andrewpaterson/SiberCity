# The city's pictures

`Finished` holds the pictures that have been painted, each named by the hash of what it is a picture of. A city uses
them where it has them and its guides, plain blocks of colour, for the rest.

`Concept` holds the art that shows how the city is to look: a street seen from the side, in four layers from the sky to
the near shops, that share 43 colours. The city doesn't read it.

To make more, build `Tools/MakeCity/MakeCity.sln` and, from the repository's folder, run

    Tools\MakeCity\x64\Release\MakeCity.exe --pictures Pictures --paint 20

which writes for the 20 most used pictures not yet made:

- `Sheets`: the picture's guide among its neighbours, with the finished ones in place of theirs (240 by 256, which
  PixelLab takes). Ground is shown as the city shows it, the ground in front over its sides and nothing standing on it.
- `Masks`: white where the sheet of the same name is to be painted and black where it is to be left.
- `Guides`: the picture's guide alone (80 by 88, 6 taller on a slope).
- `Pictures.txt`: every picture the city needs, the most used first, with how often it is used and the words to give
  PixelLab.
- `Palette.gpl`: the 256 colours of the boards, for Aseprite's Load Palette. Pictures are not painted in it.

Guides and sheets are in each thing's true colours, with the joints between slabs and along kerbs already drawn.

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

A finished picture is kept in full colour and turned into the boards' colours as it's read. A colour the boards nearly
have is solid; any other is woven of two of theirs in a fixed pattern of 2 by 2 pixels, which runs on from one picture to
the next. A thin line or a speck is always solid. How near is near enough is one number, `WEAVE_BAND` in
`BoardWeaver.cpp`: wider, more is solid and the colours are further off. So the way they are turned can change with
nothing painted again.

Run MakeCity again and the next sheets have it among their neighbours. It says of a finished picture if it's of the
wrong size or can't be read, and goes on with the guide. A picture whose pattern has changed since
has another name, so it's listed as to make again; its old file is never deleted.
