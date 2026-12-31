# Stairs indoors

`guide.png` is what was painted, and `painted/materials.png` is what PixelLab made of it: `edit`, 240 across, 1 generation. Its columns
are concrete, steel and wood, with what's trodden on over what's at the side. No stair is of wood any more, so the third isn't used.

`PaintCity grounds stairs` tones them down to go with the city and saves them: two treads in `Grounds`, and in `Facades`
their edges, with a step to every six rows, and the sides of the two flights.

The banisters aren't painted. They're drawn as a rail that slopes with the flight (`GetBanisterPixel` in `Guide.cpp`).
