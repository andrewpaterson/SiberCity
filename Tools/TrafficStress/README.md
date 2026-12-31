# TrafficStress

Checks that nothing in the city's traffic touches anything else, and measures how it gets on.  Run it after any change to how vehicles move,
make way or weave: a full road has only a few units to spare.

There are three small programs.  They use the test project's helpers, so they've no solution of their own: `build.sh` compiles them with the
options, and links the libraries, of any 64-bit build folder of TestSiberCityLib's on Linux.

From the folder the SiberCity repository and CommonLibraries are in:

    cmake -S SiberCity/Tests/TestSiberCityLib -B build/TestSiberCityLib64Release -DCMAKE_BUILD_TYPE=Release -DBASELIB_64=ON
    cmake --build build/TestSiberCityLib64Release -j
    SiberCity/Tools/TrafficStress/build.sh build/TestSiberCityLib64Release
    SiberCity/Tools/TrafficStress/both.sh build/TestSiberCityLib64Release

What's built and what each run wrote goes in the build folder's `TrafficStress`.

| Script | Does |
|---|---|
| `build.sh BUILD [PROGRAMS...]` | builds `stress`, `day` and `film`, or those that are named |
| `both.sh BUILD...` | runs `stress` in 24 cities with 20 and 120 scooters, with and without ambulances: 96 runs for each build, about a minute.  Give it two builds to compare them |
| `step.sh BUILD` | builds SiberCityLib and `stress` again, and then does what `both.sh` does |
| `sums.sh BUILD SCOOTERS AMBULANCES SEEDS...` | the averages of runs that `both.sh` made |

`touch 0` is what's wanted in every line.  `JOBS` is how many runs `both.sh` has at once, 18 if it isn't given.

| Program | Does |
|---|---|
| `stress SEED TICKS SCOOTERS AMBULANCES [SIZE]` | trips between random places on full streets, with every vehicle held against every other at every tick |
| `day SEED FROM_HOUR HOURS` | the real game with its people: speeds, how long vehicles stand and whether any touch |
| `film SEED MINUTE TICKS WHAT OUT` | finds the best place in so many ticks and saves pictures of it, OUT-0000.png and on.  WHAT is `past`, `meet`, `urgent`, `bus` or `overtake`.  Run it from the folder that SiberCity is in, as it reads the pictures |

To look into something, `stress` prints more with these set: `STUCK` for what's stood long at the end (`both.sh` sets it), `LONGEST` for whatever
stands very long, `WHO=a,b,from,to` for two vehicles between two ticks, and `JUNC=junction,from,every` for a junction.
