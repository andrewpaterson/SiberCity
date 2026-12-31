# Part 07: air, wind, smoke, fire, fans, windows, and how people look

Read whole: AirSheet, CityAir, CityAiring, CityFans, CityFires, CityRoomAir, CitySmoke, CityWind, CityWindows, RoomAir,
RoomHeats, RoomSmoke, StreetAir, WindArrows, WindowsNow, CityLayers, PersonClothes, PersonPaintings, PersonParts,
PersonThings, PersonWear, PeopleNames (.h and .cpp where there are both), PeopleTables.h, PaintingTables.h. Nothing was
built or run: every finding is from reading. Paths are in `SiberCity/Libraries/SiberCityLib` unless they say otherwise.

Not raised again, by the clean-up's rulings: the analyser's data clumps, changes to the script-written tables (where a
finding touches them it says "in the script"), one table of every prop's traits, and making `CCityBehaviour`'s street
parts classes.

## 1. Real problems

**1.1 The wind arrows' "calm" air runs behind the real air, so untouched air shows as stirred.**
`WindArrows.cpp:57` `mcCalm.Init(pcGrid);` and `WindArrows.cpp:128-130`
```
sAir = mpcAir->GetAir(sFine, iMilliseconds);
sCalm = mcCalm.GetAir(sFine, iMilliseconds);
AimArrow(psArrow, pcArea, sAir, hypotf(sAir.x - sCalm.x, sAir.y - sCalm.y));
```
`mcCalm` is a second whole `CCityAir` with a `CCityWind` of its own. The window makes the arrows the first time the wind
is shown (`SiberCity/SiberCity/CityWindow.cpp:739`), at some time T. Its wind is then at step 1, and
`CCityWind::GetDue` (`CityWind.cpp:374-379`) does no more than `WIND_MOST_AT_ONCE` steps and puts the rest in
`miLate`. So the calm wind is about T minus 2 seconds behind for good, and `GetStreetWind` and `GetOpenWind` are asked
for `iMilliseconds - miLate`: another moment of the gusts than the real air's. The difference is taken for what the
traffic stirred (`ARROW_STIRRED` 0.8 m/s; gusts are 1.8 and 1.2 m/s). Do instead: no second wind. Let `CCityAir` step a
second `CStreetAir` without pushers in the same `DoSteps`, off the one `CCityWind` (see 2.2). Likely (not run).
Changes the arrows only; keeps the city and the simulation.

**1.2 The room air's part counter and the behaviour's are two clocks, and only one is saved.**
`CityRoomAir.cpp:126-129`
```
iPart = (int32)(muiTicks % AIR_PARTS);
HeatRooms(iPart);
SwitchFans(iPart);
mcAir.Tick();
```
and `RoomAir.cpp:517-523` works by its own `miPart`, which `Make` sets to 0 (`RoomAir.cpp:127`). After a load at a tick
that isn't a whole minute, the heat sources' parts and the cells' parts are out of step from then on; `mafHeats`,
`mafSmokes` and what's done of `masNext` for the minute are lost too. A loaded city's rooms then differ from the same
city run straight on. Do instead: `CRoomAir::Tick(int32 iPart)` takes the part from its caller and has no `miPart`;
either save the three arrays or say that a save is only whole at the minute. Sure of the two clocks; likely that it
shows (I didn't find where saves are allowed). Changes what happens after a load only.

**1.3 "Never switched" is tick 0, and a load makes every fan and window "just switched".**
`CityRoomAir.cpp:317`
```
if (((psFan->uiSwitch == FS_Hot) || (psFan->uiSwitch == FS_InUse)) && (muiTicks - mcFans.GetMoved(uiFan) < RUNS_LEAST * TICKS_IN_MINUTE) && (mcFans.GetMoved(uiFan) != 0))
```
`CFansNow::Make` sets `uiMoved = uiTick` (`CityFans.cpp:512`) and `CWindowsNow::Make` `uiTick - WINDOW_OPEN`
(`WindowsNow.cpp:80`); neither `uiMoved` is saved. In a new city the tick is 0, so the test lets fans switch at once.
After a load it's the tick of the load: coolers and chillers hold for 15 minutes, and `FindToAir`'s
`muiTicks - GetMoved(...) >= uiLeast` (`CityAiring.cpp:158`, `170`) keeps everybody from windows and fans for 30. Do
instead: save `uiMoved` with the rest (or a "never" flag in `SFanNow`), and don't use 0 as a sentinel. Sure of the
code; changes what happens after a load.

**1.4 The room air's openings are a running float sum that anybody can put out of step.**
`RoomAir.cpp:388` `masNow.Get(uiCell)->fOpen = fmaxf(0.0f, masNow.Get(uiCell)->fOpen + fMore);`, fed by
`CCityBehaviour::AddWindowAir` and `AddFanAir` (`CityRoomAir.cpp:213`, `237`). The sum is right only if every
`CWindowsNow::Open` and `CFansNow::Switch` goes through `OpenWindow` / `SwitchFan`. `GetWindows()` and `GetFans()`
hand out the classes themselves, and two tests already open windows past it
(`Tests/.../TestWindowClimbs.cpp:139`, `TestCityPeopleFile.cpp:338`); the `fmaxf(0, ...)` then hides the shut that
follows. Adding and taking away 0.6, 1.7 and 1.5 also leaves float crumbs that a loaded city (summed afresh in
`MakeAir`) doesn't have. Do instead: one owner (2.1) that counts open windows and running fans per air cell as
integers and works `fOpen`, `fBlown` and the cooling out from the counts. Sure of the code; likely harmless today;
keeps (to float crumbs).

**1.5 `CCitySmoke::GetPuff` reads before a plume's puffs if the plume hasn't been moved.**
`CitySmoke.cpp:923` `&psPlume->asPuffs[(psPlume->iNewest - iOlder) % SMOKE_PUFFS]`: `iNewest` is -1 from `WantPlume`
until `MovePlume`, and a negative `%` gives a negative index. The same in `MovePlume` (`CitySmoke.cpp:394`,
`i % SMOKE_PUFFS`) for a clock under -60 seconds. Inside `Find` every plume is moved first, so only an outside caller
of the public `GetPlume`/`GetPuff` could meet it. Also nothing checks that a kind's `iLife / iEvery` is at most
`SMOKE_PUFFS` (the table's largest is 96 of 100): add a check where the table is. Sure; keeps.

**1.6 Unset members.** `PersonPaintings.h:69` `mauiTurned[]` is only set for paintings that have a turned sheet
(`PersonPaintings.cpp:283`); `GetTurned` is public and indexes with it. `RoomAir.cpp:123` `masNext.AddNum(...)` is
never zeroed and its `fOpen`/`fBlown` are never set (see 2.5). `RoomAir.cpp:180` leaves `mauiFirst[0]` unset in a city
with no rooms. None is read today. Sure; keeps.

**1.7 Results of `CRoomAir::Find` go unchecked into `Get`.** `CityRoomAir.cpp:71`, `220`, `256`; `RoomSmoke.cpp:404`:
`AIR_NONE` (UINT32_MAX) would index `masNow`. It holds as long as a window's, a fan's and a door's game cell is a cell
of its room; nothing says so. Unsure that it can happen; an assertion in one place (2.1) would say it. Keeps.

Looked at and found sound: the thread in `CCityAir` (the worker reads only what the main thread leaves alone until
`Wait`; `Keep` is the main thread's); `CCitySmoke::DrawRows` from several threads (each band adds up and clears its
own rows); `CCityFans::Find`'s binary search (`RemoveAt` keeps the order); `DressPerson`'s recursion (the street's
first outfit fits anyone); the gang cloths over 31 (they never become items, but nothing asserts
`PERSON_CLOTHS <= CLOTHES_CLOTH_MASK + 1` nor that the mask is under `CLOTHES_DIRTY`: add both to
`PersonClothes.cpp`).

## 2. Classes, data structures and ownership

**2.1 Rooms' climate is four classes held together by `CCityBehaviour`, and `CCitySmoke` reaches through it.**
`CityBehaviour.h:414-417` `CWindowsNow mcWindows; CFansNow mcFans; CRoomAir mcAir; CRoomHeats mcHeats;`.
`AddWindowAir`, `OpenWindow`, `AddFanAir`, `SwitchFan` and most of `MakeAir` (`CityRoomAir.cpp`) use only these four
and the city's rooms; they keep the invariant of 1.4. `CCitySmoke` wants the same four and gets them as
`mpcPeople->GetWindows()->GetWindows()->Get(ui)`, `mpcPeople->GetFans()->GetFans()`, `mpcPeople->GetAir()`,
`mpcPeople->GetHeats()` and `mpcPeople->GetParts()->pcCity->mcRooms` (`RoomSmoke.cpp:106-125`, `391-404`, `454-479`,
`551`). Do instead: a class, say `CRoomClimate`, that owns the four, points at `CCityRooms`, `CCityFans` and
`CCityWindows`, and has `OpenWindow`, `SwitchFan`, `Tick(iPart)`, `Write`/`Read`. `CCityBehaviour` keeps what needs
people: `HeatRooms`' "is somebody at it", `WouldRun`, `IsCoolerWanted`, `SettleAir`. `CCitySmoke::AddRooms` takes the
climate, not the behaviour. Does CityRoomAir.cpp belong to `CCityBehaviour`? Half: lines 213-288 and the body of
`MakeAir` don't. Sure; keeps.

**2.2 `CWindArrows` owns a second `CCityAir`** (`WindArrows.h:52` `CCityAir mcCalm;`): a second thread, a second
`CCityWind` with 50 kept steps of the whole city, and 100 steps blown at `Init`, all to have a street sheet with no
traffic. Two copies of the same facts, and they differ (1.1). `CStreetAir` already takes its wind by pointer; what's
missing is one place that steps two sheets off one wind. Sure; keeps the city.

**2.3 `CCitySmoke` is three things.** (a) The city's sources: `masSources`, `mauiFirst`, `muiStreet`, `mbBlack`, made
once from the grid and the rooms (`FindSources`, `FindKind`, `AddRooms` to `AddInBlock`). (b) One view's plumes:
`masPlumes`, `miShown`, and the puffs' way (`MovePlume` to `AskRoom`, `FindExit`, `GetCeiling`, `IsInBuilding`).
(c) A painter: `masDiscs`, `masFlames`, `maiThick`, `maiTone`, `mauiColours`, `mpcUnder` (`AddDiscs` to `MixRow`).
A second view builds all of the city's sources again, one for each window that opens. `SSmokeSource` mixes what never
changes (place, kind, own number, sizes) with what a view sets (`fNow`, `iOff`, `iOn`). It splits along those members:
`CSmokeSources` (the city's, shared), the plumes, and the painter as the `CAreaOver`. Sure; keeps.

**2.4 A window or a fan as "which, and an index" three times.** `SAirErrand` `bFan` + `uiWhich`
(`CityBehaviour.h:316-325`), `SSmokeSource` `uiExit` + `uiWhich` (`CitySmoke.h:105-106`, where `uiWhich` is also "of
its room's heats"), and `AddRoomExit`'s nine parameters (`CitySmoke.h:214`), which are a window's or a fan's fields
spelt out. `GetAirCell` / `GetAirSide` (`CityAiring.cpp:369-396`) and `GetWindowPlace` / `GetFanPlace`
(`RoomSmoke.cpp:317-352`) each switch on it. Do instead: a small `SRoomOpening {ERoomExit eKind; uint32 uiWhich;}`
with cell, storey, side and room got in one place (the climate class). Sure; keeps.

**2.5 `SAirNow` is two things.** `RoomAir.h:57-63`: `fHot`, `fSmoke` are worked out and kept twice (`masNow`,
`masNext`); `fOpen`, `fBlown` are inputs like `mafCools` and live only in `masNow`. So `Tick` copies field by field
(`RoomAir.cpp:524-528`) where it could swap, and `masNext` carries two floats a cell that are never used. Put
`fOpen`, `fBlown` and the cooling in one per-cell struct of inputs. Sure; keeps.

**2.6 `uiLevel` means three things.** `SCityProp::uiLevel` and `SSmokeSource::uiLevel` are the column's level;
`SCityFan::uiLevel` and `SHeatSource::uiLevel` are over the ground; `SCityWindow` has `uiStorey`. The change is written
out each time: `CityFans.cpp:211`, `286`, `326`; `RoomHeats.cpp:115`; `CityFires.cpp:56`; `RoomSmoke.cpp:156` (back
again), `190`, `373`, `553`. `CCityGrid::GetStoreyLevel` exists and isn't called (analyser, true). Name the over-ground
ones `uiLevelOver` (or keep storeys), and give `CCityGrid` `GetLevelOver(x, y, psProp)`. Sure; keeps.

**2.7 What's the city's and what's the simulation's isn't drawn the same way twice.** Fans and windows are split
(`CCityFans`/`CFansNow`, `CCityWindows`/`CWindowsNow`; the maker owns the first of each). `CRoomHeats` holds the city's
sources and the simulation's `bOn` in one struct (`RoomHeats.h:50`), and `psKind` beside `uiProp`, which is
`psKind->uiProp`. `CRoomAir` holds the cells and ways (the city's) and the heat (the simulation's). Both are made by
the behaviour, not the maker. It works; say which it is in each header, or split `bOn` out as the others are. Sure;
keeps.

**2.8 Four parallel arrays by painting.** `PersonPaintings.h:66-70`: `mauiFirst`, `mabRead`, `mauiTurned`,
`mauiTurnedJoints`, all `[PERSON_PAINTINGS]`. One array of `{uiFirst, bRead, uiTurnedFirst, uiTurnedJoints}`, set whole
in `Init`, also mends 1.6. `CPersonThings` likewise has three sheet-and-flag pairs (`PersonThings.h:107-112`); see
3.3. `CCityLayers`' eleven arrays are rightly apart: they're saved, zeroed and spread one by one. Sure; keeps.

**2.9 Pointers whose life isn't said.** `SSmokeFlame::psSeen` (`CitySmoke.h:151`, "Not held") points into
`CLiveFlames`' array from `Find` until `DrawRows`; it holds because the window finds the movers first
(`CityWindow.cpp:731-735`). Say in `Find`'s comment that the flames mustn't be found again before the draw. `mpcUnder`
in `CCitySmoke` and `CWindArrows` is set by `Find` and used by `DrawRows`: the same pair of lines in both; a
`CAreaOver` with `SetUnder` and `DrawUnder` would hold it once. Sure; keeps.

**2.10 Free functions and members in the wrong place.** `CCityBehaviour::GetTask` sits in CityAiring.cpp
(`CityAiring.cpp:53`): it's the class's table of its own tasks. `MixNumber` and `GetOwnNumber` are declared in
AreaChanges.h, a drawing class's header, and CityFires, CitySmoke and RoomSmoke include it for them alone.
`ONCE_ROUND` is in ColourPicture.h, which CityWind.cpp and CityAir.cpp include for it alone. `EPersonSmoke` (a
cigarette) is in PersonThings.h. `mauiGangs` and `muiGangChanges` in `CCityLayers` are the gangs' turf, not a layer
worked out from traffic. `CLOTH_POLICE` and `CLOTH_BLAZER` are in PersonWear.cpp while the other named cloths are in
the header. Sure; keeps.

**2.11 CityAiring.cpp belongs to `CCityBehaviour`.** It's an errand: tasks, wants, who's free, households, standing
places. `masAirErrands` with `FindAirErrand`, `FindAirErrandIn` and the removal by pointer (`CityAiring.cpp:450`) could
be a small collection class, no more. `GetAirNeed`'s `uiKind <= FN_Standing` (`CityAiring.cpp:115`) leans on the
enum's order: write the two kinds, or a function beside `EFanKind`. Sure; keeps.

## 3. Duplication

**3.1 "Those of each room, first by room and one more" is written three times.** `CCityWindows::Finish`
(`CityWindows.cpp:61-89`), `CCityFans::Finish` (`CityFans.cpp:377-412`), `CRoomAir::MakeCells`' `mauiFirst`, each with
its own `NumIn` / `GetFirst` (analyser: true). One small class (count, add up, place; `GetFirst`, `NumIn`) serves the
three, and `CWindowsNow::mauiOpenIn`. Sure; keeps.

**3.2 The search by game cell is the same 35 lines twice.** `CCityFans::Find` (`CityFans.cpp:420-455`) and
`CRoomHeats::Find` (`RoomHeats.cpp:191-226`): a binary search to the first of a cell in an array kept row by row. A
template over the struct (it needs `uiX`, `uiY`) returning the first index. Sure; keeps.

**3.3 People's parts off a sheet, twice.** `CPersonPaintings::AddPart` and `CPersonParts::AddPart` (analyser: 82%,
true); both classes also have `masParts`, `masPixels`, `mszProblems`, `GetPixels`, `GetProblems`. `SPersonSlot`'s
`uiLeft, uiUp, uiWidth, uiHeight, uiFrames` are `SPaintingCell` (in the script: let the slot hold a cell). Then one
function reads a cell with the pixel maker passed in. `CPersonThings::GetWeapon` and `GetFlash`
(`PersonThings.cpp:93-131`) are one function over a sheet, its cell size and its blue mark. Sure; keeps.

**3.4 "A top from `WT_Coat` on is one piece with its own middle" is known in three places**, by the order of two
script-written enums: `PersonWear.cpp:264` (`IsOneCloth`), `PersonWear.cpp:399-400` (`IsWearRight`:
`auiStyles[PS_Middle] - WM_Coat == auiStyles[PS_Top] - WT_Coat`), `PersonPaintings.cpp:463`
(`auiStyles[PS_Top] < WT_Coat`). One function, with a `static_assert` on the two enums' order beside it, as
`PersonClothes.cpp:42` has for the slots. The same for `GetAgeOfWear` (`PersonClothes.cpp:95`, `CAG_` against `AG_`)
and `uiDress > PDR_Home` (`PersonClothes.cpp:256`, `123`). Sure; keeps.

**3.5 The set colours' table is in the library and in the tool.** `PersonParts.cpp:25-37` `gaauiTagColours`, "the same
as gasSetColours in PaintCity's PeopleSheets.cpp" (`Tools/PaintCity/PaintCity/PeopleSheets.cpp:186`). Let the script
that writes PeopleTables write it, or the tool use the library's. Sure; keeps.

**3.6 Smaller repeats, all true.** A room cell's room or `CITY_NONE` (`CityFans.cpp:181`, `219`, `226`, `232`, `244`;
`CityRoomAir.cpp:192`; analyser): `CCityRooms::GetRoomAt(x, y, iStorey)`. "Each game cell of a room"
(`RoomAir.cpp:187-195`, `335-343`; `CityFans.cpp:275-283`). The rooms under a cooler (`CityRoomAir.cpp:267-273`,
`357-360`). `GetRoomDegrees` / `GetRoomSmoke` (`RoomAir.cpp:420-449`). The two halves of `FindExit`
(`RoomSmoke.cpp:455-492`). A puff's fine cell and "street air if lately, else the wind" (`CitySmoke.cpp:481-482`,
`518-519`). `Keep` in `CCityWind` and `CStreetAir` (two `memcpy`s of a sheet's sides: `CAirSheet::CopySides`).
`MixWinds` (`CityWind.cpp:67`) written out at `CityAir.cpp:296`. The block's width
`(mpcGrid->GetWidth() + ROOM_BLOCK - 1) / ROOM_BLOCK` at `RoomSmoke.cpp:101`, `266`, `289`. An area's reach in game
cells at `WindArrows.cpp:97` and `CitySmoke.cpp:293`: `CCityArea::GetReach()`. `IsAlongX` not called at
`RoomSmoke.cpp:324`, `346`; `IsDressOfLaw` at `PersonWear.cpp:223`. `2.0f * 3.14159f` at `CitySmoke.cpp:428`, `522`,
`523`, `RoomSmoke.cpp:77`, `524` and `6.2831853f` at `CityFans.cpp:620`, for `ONCE_ROUND`.
`sizeof(gauiTrouserCloths)` at `PersonWear.cpp:330` for `NUM_ROWS`. Sure; keeps (the pi ones to the last bit of a
float).

## 4. Reuse and elegance

**4.1 A number of its own for a thing, five ways.** `MixNumber` / `GetOwnNumber` (AreaChanges), BaseLib's
`HashMix32` (`CityRoomAir.cpp:334`, `CityAiring.cpp:302`), `NextWear`'s own generator (`PersonWear.cpp:141`),
`(uiFan * 37) % FAN_FASTEST_MORE` (`CityFans.cpp:490`), `ui * 99991` (`CityFans.cpp:514`), `GetSmokePart`
(`CitySmoke.cpp:88`). One header of "own numbers" (mix, a part from 0 to 1, a sequence from a seed) would name them.
Changing which is used changes the city, so move and name only. Sure; keeps if only moved.

**4.2 Picking by weight and picking among equals.** `DressPerson` (`PersonWear.cpp:307-316`) and `PickClothes`
(`PersonClothes.cpp:192-203`) each write a one-pass pick; `PickWear` (`PersonWear.cpp:153-177`) picks the n-th set
bit. Other parts will have their own: one helper for each. Likely; keeps if the draws stay in the same order.

**4.3 Squares over the city.** `CCityLayers` (8 game cells), `CCityWind` (4), `CRoomAir` (4), the smoke's blocks (16)
each work out their size, index and clamp by hand (`CityLayers.cpp:234-242`, `CityWind.cpp:125`,
`RoomSmoke.cpp:101`). A small `SCellSquares {iCells; sSize; GetIndex(sCell); IsIn}` would say it once. Likely; keeps.

**4.4 Metres to the area's pixels.** `CitySmoke.cpp:684-688` writes the area's projection in floats;
`GetMoverPlace` (AreaMovers) is the same in whole units and is what `WindArrows.cpp:202` uses. One float form beside
it. `IsInTheWay`'s floor (`StreetAir.cpp:215`), `floorf(x / CELL_METRES)` (`CitySmoke.cpp:582`) and
`sFine.x >> PATTERN_SHIFT` (`CitySmoke.cpp:528`) are three ways from a place to its game cell. Sure; keeps.

**4.5 Long functions and switches.** `CCityFans::AddProps` (`CityFans.cpp:196-257`) is "which room" five ways and
then one `Add`: a function per kind returning the room. `GetFanSwitch` (`CityFans.cpp:92-131`) is a table by room
kind. `DressFromWardrobe` takes eight parameters and builds an `SDressing` from six of them
(`PersonClothes.cpp:235`, `263-268`): take the struct. `CCityLayers` has `Save`/`Load` where the rest have
`Write`/`Read`. `NumDiscs` and `GetDisc` (`CitySmoke.h:204-205`) have no caller in SiberCity. Sure; keeps.

## The analyser's notes for these files

True: the room cell's room (AreaChanges.cpp:188, CityFans.cpp:181); `NumIn` three times (CityFans.cpp:60); the
`uiX`/`uiY` pair (CityFans.cpp:142, trivial); GetSmokeKind bypassed (CitySmoke.cpp, seven places, harmless inside the
file); CitySmoke.cpp:757 and :812 (small); `NumDiscs`/`GetDisc` unused; the three long parameter lists in CitySmoke.h
and `DressFromWardrobe`; CityWindows.cpp:100 and RoomAir.cpp:380, :403 (`GetFirst`, trivial); RoomAir.cpp:191;
RoomAir.h:25 (likely); RoomSmoke.cpp `GetStoreyLevel` three times and `IsAlongX` twice; WindowsNow.h:25 (the .cpp
needs `WindowOpening.h`, the header doesn't); both `AddPart`s; `EPersonThing`'s facts scattered; PersonWear.cpp:223;
WindArrows.cpp:286 (one line). False: CityRoomAir.cpp:334 (`GetOutsider` has another seed); CityWindows.cpp:76 (it's
the table being made); CitySmoke.cpp:145's co-change (they share only the kinds' table).

## Ownership, a line a class

| Class | Owns | Points at | Who outlives whom |
|---|---|---|---|
| `CAirSheet` | ten arrays of its sides and squares | nothing | free-standing |
| `CCityWind` | a sheet, the streets, 50 kept steps, the gusts | `CCityGrid` | grid outlives it |
| `CStreetAir` | a sheet, one kept step | `CCityGrid`, `CCityWind` | both outlive it; the wind is its `CCityAir`'s |
| `CCityAir` | `CCityWind`, `CStreetAir`, the pushers, a thread, mutex and condition | `CCityGrid` | grid outlives it; traffic only during `MoveTo` |
| `CWindArrows` | a second `CCityAir`, a random, the arrows | grid, the real `CCityAir`, the `CAreaOver` under it | all three outlive it; the under one from `Find` to the draw |
| `CCitySmoke` | sources, blocks, plumes, discs, flames, two pixel arrays | grid, `CCityBehaviour`, the under one, `SFlameSeen`s of `CLiveFlames` | grid and behaviour outlive it; flames from `Find` to the draw |
| `CCityFans` | the fans, by-room index | nothing (grid, rooms, builder only in `Make`) | owned by `CCityMaker` |
| `CFansNow` | each fan's state, a scratch array for the file | `CCityFans` | the maker's fans outlive it; owned by `CCityBehaviour` |
| `CCityWindows` | the windows, first by room | nothing | owned by `CCityMaker` |
| `CWindowsNow` | each window's state, open count by room, scratch | `CCityWindows` | as `CFansNow` |
| `CRoomAir` | cells, ways, first by room, now, next, heats, smokes, cools, scratch | `CCityRooms` | rooms outlive it; owned by `CCityBehaviour` |
| `CRoomHeats` | the sources (with `bOn`) | each source's `SHeatKind` in a constant table; air cells and home spots by index | `CRoomAir` and `CCityHomes` must be the ones it was made with |
| `CCityLayers` | thirteen arrays by square, three counters | nothing (`CCityMaker` only in `Make`) | owned by `CCityBehaviour`; saves itself |
| `CPersonParts` | parts, pixels, problems text | constant tables | owned by the people's pictures |
| `CPersonPaintings` | parts, pixels, turned joints, four arrays by painting, problems text | constant tables | the same |
| `CPersonThings` | three sheets and their flags | nothing | the same |
| `SPersonWear`, `SPaintedWear` | plain values | indexes into the tables | no pointers |
| `SSmokeSource` / `SSmokePlume` | plain values | the source by index; room, window, fan, heat by index | the indexes are good while the city isn't made again |
| `SAirErrand` | plain values | who, room, window or fan by index | removed when the person's task ends |

## Files and their topics

| File | Topic | Filter now | Belongs |
|---|---|---|---|
| AirSheet | air as a fluid in squares (general) | Area | Air |
| CityWind | the city's wind | Area | Air |
| StreetAir | the street's fine air round the view | Area | Air |
| CityAir | wind and street air, and their thread | Area | Air |
| WindArrows | drawing the air as arrows | Area | Area, with what's drawn over it |
| CitySmoke | sources, puffs and drawing of smoke: three topics (2.3) | Area | Area; the sources to Air if split out |
| RoomSmoke | `CCitySmoke`'s rooms: sources, exits, puffs indoors; also `SSmokeSpread` | Area | with CitySmoke; one file per topic once split |
| CityFires | which props burn and where their flames are | Area | Fittings of the city (with fans, windows) |
| CityFans | the city's fans (`CCityFans`) and their state (`CFansNow`): two classes, two files | Area | CityFans to the city's fittings; FansNow to Simulation, rooms' climate |
| CityWindows | the city's windows | Area | the city's fittings |
| WindowsNow | windows' state | Area | Simulation, rooms' climate |
| RoomAir | heat and smoke of rooms | Area | Simulation, rooms' climate |
| RoomHeats | what heats rooms | Area | Simulation, rooms' climate |
| CityRoomAir.cpp | `CCityBehaviour`: making and passing the climate, switching fans | Area | Simulation, rooms' climate (half of it into the climate class) |
| CityAiring.cpp | `CCityBehaviour`: the errand to a window or a fan | Area | Simulation, beside the behaviour's other errands |
| CityLayers | traffic, crime, pollution, land value, turf by square | Simulation | Simulation |
| PersonWear | what somebody has on and its colours; outfits | People | People, look |
| PersonClothes | clothes as items, wardrobes, dressing | People | People, look (nearer the simulation: it needs `CItemStore`) |
| PersonParts | modelled parts off sheets | People | People, pictures |
| PersonPaintings | painted parts off sheets, picking a painting | People | People, pictures |
| PersonThings | carried things, weapons, flashes; `EPersonSmoke` doesn't belong | People | People, pictures |
| PeopleTables.h, PaintingTables.h | script-written layouts | People | People, tables written by scripts |
| PeopleNames | names by number | People | People, who they are (not look) |
