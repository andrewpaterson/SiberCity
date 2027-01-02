# Saved city

SiberCity keeps one city from one run to the next.  It goes on tick for tick as if it had never been saved, whenever in
a minute it was saved and however many threads it then has.

## What a player meets

- Started plainly, the game goes on with the saved city, as it was being looked at: place, levels, who was followed,
  speed and map colours.  `--place`, `--map` and `--who` come before what was saved.
- There's nothing to press.  It's saved as the window closes, and every 5 minutes that it's open unless its time has been
  stopped since.  A city isn't saved while its first day goes by.
- As it closes, the window says so over a bar that goes from side to side until the city's on the disk.  Closing it again
  takes the window away at once, and the city's saved after that.
- N and `--seed` make another city.  The one that was saved is there until the other is first saved.
- A snapshot neither loads nor saves.  `--time` and `--pass` are only for a new city.
- A saved city that's damaged, or that another version of the game saved, is put aside and there's a new one.  The
  window says so.  Only the last one put aside is kept.
- A second copy of the game runs, but doesn't save, and says so.

It's in `Cities/Saves/City` of the repository, which git ignores, and one that's put aside is `City refused` beside it.
The game finds it as it does its pictures, from the folder that it runs in, so a packed game has it in its own
`SiberCity/Cities/Saves`.  A game that's run to try something would save over it: give that one a folder of its own, with
links to `Pictures`, `Resources` and CommonLibraries where they'd be.

## How it's kept

The folder is a [Codabase](../libraries/baselib/codabase.md), which every object of the program is made in
(`CSavedCity::Open` is in place of `ObjectsInit`).  The root holds a `CSavedCityRecord`, which has the simulation, the
view, and a sum of each of the simulation's objects as it was written.  Everything of the window is transient, so none
of it is in the database.

| Object | What it has |
| --- | --- |
| `CSavedCityRecord` | The view (`SSavedView`), the objects' sums, and a hash of those two. |
| `CCitySimulation` | The city's recipe and hash, and the now block: everyone and everything that's on its way. |
| `CCityBehaviour` and its parts | People, homes, things, offers, ties and the stepper. |

**The city isn't saved.**  It's made again from its recipe (seed, size, relief), and its hash is compared with the one
that was saved.  A game that makes the city otherwise can't go on with it.

**The now block** is the bytes of whatever refers to the city's paths, ways and lanes: walkers, vehicles, lights, trains
and lifts (`CCitySimulation::WriteNow`).  It's kept as it is when it's loaded, and read by `GoOn` once the city has been
made and what it refers to is there.

**Each chance has its generator's state saved**, and not a new seed, so that saving doesn't change the city that goes on.

## A save

1. Every object of the simulation is marked changed, as they don't say so themselves.
2. They're flushed to the database's session, and summed from what it then has.
3. Objects of the city that was saved before, if it was another, are removed.
4. All of it is one commit, made on the Codabase's own thread: the city goes on meanwhile, or the closing window's bar
   (`CCityWindow::GoOnClosing`).  It's only waited for if the window has gone.

A crash in the middle of one leaves the city as it was saved before (TestSavedCitySafe stops a commit at every step).

## A load

The sums are compared before any object is read, so the objects' own `Load` needn't expect numbers that make no sense.  A
Codabase has no sum of its records itself.  Each `Load` still refuses more of anything than there can be.

Opening says which it is (`ESavedOpen`): opened, in use by another program, or refused.  A refused folder is renamed
before there are any objects.  A city whose hash differs is only found once it's made, when the window is already in the
database; then the folder is copied (`CopyAside`), and the new city's first save replaces the old.

A database that's saved on Linux opens on Windows with everything as it was.  From then on the air in the rooms isn't the
same to the last digit, as it's worked out in `float32` and the two compilers round otherwise.  Everything else was the
same 3 hours on, until somebody does something because of the air.

## When something's added to the simulation

- A struct that's saved as it is has to be declared `DATA_OF_FIXED_WIDTH`, with every gap a named member that's set: the
  bytes of two runs are compared.
- What `WriteNow` writes, `ReadNow` reads in the same order.
- `SetParts` starts everything afresh, and so has to run before what it would undo is read: the paths, which the people
  unmark when they're given them, are the last of the now block.
- What's kept for quickness, and could be found again, may only be left out if finding it gives the same: a parking
  place that's kept for a car on its way isn't where any car is yet.
- `CITY_SAVED_VERSION` is one more whenever what's written changes.  Older saved cities are then put aside: nothing is
  written to read them.
- TestSavedCity compares each part of a city that was saved with one that never was, hours later, and names the first
  that differs.
- `Tools/SavedCityDay` does that for whole days of full-size cities, and finds what a small one doesn't have: run it
  after a large change to the people or the traffic.

## Figures

A full city of 15,219 people, a Release build on Linux, 1 January 2027:

| What | Takes |
| --- | --- |
| A save every 5 minutes: the city stands still | 43 to 55 ms |
| A save on closing, until it's on the disk | 143 ms |
| Opening the database | 41 ms |
| Making the city again | 2.9 s |
| Going on from the now block | 2.7 s |
| From starting the game until the city's seen | about 15 s |
| The database, with its second copy | 45 to 47 MB |
