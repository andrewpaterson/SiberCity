# SavedCityDay

Checks that a full-size city that's been saved and loaded goes the same way, tick for tick, as if it had never been.  Run it after any large change
to what people or vehicles do, and after one to what's saved.  TestSavedCity does the same for a few hours of a small city, and misses what only
happens in a full one: a parking place that's kept for somebody on their way, and trouble in the street that others keep off, were both forgotten by
a load while every test passed.

It's for Linux.  The program, `goeson`, uses the test project's helpers, so it has no solution of its own: `build.sh` compiles it with the options,
and links the libraries, of any 64-bit build folder of TestSiberCityLib's.

From the folder the SiberCity repository and CommonLibraries are in:

    cmake -S SiberCity/Tests/TestSiberCityLib -B build/TestSiberCityLib64Release -DCMAKE_BUILD_TYPE=Release -DBASELIB_64=ON
    cmake --build build/TestSiberCityLib64Release -j
    SiberCity/Tools/SavedCityDay/build.sh build/TestSiberCityLib64Release
    SiberCity/Tools/SavedCityDay/compare.py build/TestSiberCityLib64Release

`the same` is what's wanted of every city, and then it ends with 0.  What's run is in the build folder's `SavedCityDay`; the game's own saved city isn't
touched.

## What it runs

Two processes a city: one saves it and goes on, and the other loads what was saved and goes on from there.  Each hashes every part of its city at each
tick of the first minute, and then once a minute, and they're compared as they go.  The one that saves has 1 thread and the one that loads has 6, as
neither may matter (`--threads`).

If no city is named there are three, side by side: seeds 2 and 3 for a whole day each, and seed 1 for an hour with all of it watched, as those who are
seen walk otherwise than those who aren't.  That takes about eight minutes and five processors, and it says each minute how far they are.  An hour of one
city takes well under a minute if it isn't watched, and much longer if it is.

Others are given as `SEED,HOUR:MINUTE,TICKS,HOURS`, with `,watched` after that if all of it's watched.  The people begin at `HOUR:MINUTE`, and it's
saved `TICKS` ticks later, of which there are 30 in a minute:

    SiberCity/Tools/SavedCityDay/compare.py build/TestSiberCityLib64Release 5,8:00,100,3

## When a city differs

It stops there, and says when that was and which parts differ.  Those in small letters are TestSavedCity's, and those with a capital are what
`WriteNow` writes, by the names of their classes in CCityBehaviour and CCitySimulation.  After the first minute it's only known to a minute, so it's
run again with `--look` and the tick that it gave:

    SiberCity/Tools/SavedCityDay/compare.py build/TestSiberCityLib64Release 2,17:00,607,24 --look 690

That says the first tick that differs, and the byte that each part differs from.  The bytes of every tick of that minute are in the city's folder, in
`saved` and `loaded`, as `TICK.PART`.

What differs first is what's been decided otherwise, and not often what wasn't saved: look for what the decision asks.  If it says that its parts
aren't what `WriteNow` writes, something new is saved there, and has to be added to `ENowPart` in `goeson.cpp`.
