# The city's pictures

`Finished` holds the pictures that have been painted, each named by the hash of what it is a picture of. A city uses
them where it has them and its guides, plain blocks of colour, for the rest.

To make more, build `Tools/MakeCity/MakeCity.sln` and, from the repository's folder, run

    Tools\MakeCity\x64\Release\MakeCity.exe --pictures Pictures --paint 20

which writes for the 20 most used pictures not yet made:

- `Sheets`: the picture's guide among its neighbours, with the finished ones in place of theirs (240 by 256, which PixelLab
  takes). Ground is shown as the city shows it, the ground in front over its sides and nothing standing on it.
- `Masks`: white where the sheet of the same name is to be painted and black where it is to be left.
- `Guides`: the picture's guide alone (80 by 88, 6 taller on a slope).
- `Pictures.txt`: every picture the city needs, the most used first, with how often it is used and the words to give
  PixelLab.
- `Palette.gpl`: the 256 colours of the boards, for Aseprite's Load Palette.

In Aseprite, with the PixelLab plugin:

1. Open the sheet, load the palette, and select what the mask shows white.
2. Inpaint the selection with the picture's words from `Pictures.txt`.
3. Turn the sheet to the palette (Sprite, Color Mode, Indexed), so no other colour is left.
4. Save it as a PNG of the same name in `Finished`, whole, or only the tile cut to the guide's size.

Run MakeCity again and the next sheets have it among their neighbours. It says of a finished picture if it's of the
wrong size or has a colour that isn't the board's, and goes on with the guide. A picture whose pattern has changed since
has another name, so it's listed as to make again; its old file is never deleted.
