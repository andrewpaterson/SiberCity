# Part 08: getting about on foot

Read only; nothing was changed, built or run. All 27 files were read top to bottom. Paths are under
`/home/r2d2/Codaphela/SiberCity/Libraries/SiberCityLib` unless a folder is given.

Each finding ends with: how sure (sure / likely / unsure), and whether mending it changes what the city does
(keeps / changes / don't know).

The short of it: no crash or corruption was found in this part. The real problems are one cache that does nothing
on 32 bit builds, one stale field in lift riding, and one pointer held across calls that is safe only by what its
callees happen not to do. The larger matter is shape: `SCityWalker` is reset by hand in three places, `CIndoorWays`
is three things, "lift" names two unlike things, and `CityLifts.cpp` and `CityDoors.cpp` are not about walking.

---

## 1. Real problems

**1.1 The "is within" cache never hits on a 32 bit build.** `FootPaths.cpp:1128-1133`

```
puiWithin = (lsize*)mauiWithin.Get(HashMix32((uint32)uiAsked + HashMix32((uint32)(uiAsked >> 32))) % FOOT_WITHINS);
uiWithin = AtomicLoadSize(puiWithin);
if ((uiWithin >> 1) != uiAsked)
...
    AtomicStoreSize(puiWithin, (lsize)uiWithin);	//Whole, as another thread may be reading it.
```

The entry is a 64 bit key and a bit. `lsize` is `uint32` on a 32 bit build (`BaseLib/PrimitiveTypes.h:145`), so only
the low half is stored and loaded. `(uiWithin >> 1) != uiAsked` is then true for nearly every key, and
`SearchWithin` runs every time. A wrong hit is possible only for a key whose top half is zero. The 64 bit build is
right. Do instead: a `static_assert(sizeof(lsize) == 8)` beside it with a plain search otherwise, or store two
32 bit words (key half, answer) and compare both. Sure of the mechanism; not run. Keeps (answers the same, slower on 32 bit).

**1.2 Those beside a lift's caller keep an old car and place.** `WalkerLifts.cpp:399-409`, `:326-335`, `:485`

```
if (IsBeside(*mauiAtSides.Get(ui)) && (psWith->uiBeside == uiWho))
{
    psWith->sLift.uiCar = psWalker->sLift.uiCar;
    psWith->sLift.uiPlace = mcLifts.TakePlace(psWalker->sLift.uiCar, psLift->iStorey);
```

A follower has no lift state of their own: they are known to ride by `psWith->sLift.uiCar == psWalker->sLift.uiCar
&& uiPlace != LIFT_PLACE_NONE` (`HoldPlaces` 331, `ShowInCar` 485). `StartLeg` clears only `sLift.uiState` and
`uiTicks` (`CityWalkers.cpp:552-553`); nothing clears `uiCar` and `uiPlace`. Somebody who rode car N before, and who
comes beside a leader after that leader called car N, passes the test with the old place: the place is held for
them though `TakePlace` never gave it, and two can be drawn at one place in the car. Do instead: clear `uiCar` and
`uiPlace` wherever `uiState` is cleared (one `SLiftRide::Init`, see 2.1), and in `WalkBeside`. Likely (the logic is
confirmed; how often it happens isn't known). Changes, rarely, and only who stands where in a car.

**1.3 `PassLifts` holds an `SLift*` while its callees may edit `masLifts`.** `CityLifts.cpp:831-841`, `:758`

`PassLift(SLift* psLift)` goes on to `Begin`, `BreakIn`, `LayDown` and `TurnHome` with the pointer in hand.
`masLifts` is removed from by pointer difference at `CityHurt.cpp:199` and added to at `CityHurt.cpp:404`. As far as
was followed, neither is reached from `PassLift` (the remove is called only from ProceduralLib's `PersonHurt.cpp`
`DropAll`/`TakeAway`), so it works today. `PutDownFare` (`:641`) shows the safe form: it copies the record before
`RemoveAt`. Do instead: walk by index and fetch again after any call that can end a task, or let `PassLift` take the
index. Unsure that it can go wrong; sure that it is fragile. Keeps.

**1.4 `AdvanceBy` can end a ride leg early for whoever isn't a passenger.** `CityWalkers.cpp:1195-1197`

```
if (IsOnRide(psWalker) && (iTicks > 1))
{
    iTicks -= SkipRide(psWalker, iTicks);
```

For a walker on duty, driving or leaving, `uiCall == uiCallTo`, so `SkipRide` sees a short ride and goes to
`NextLeg`. Only two callers pass more than one tick: `CityBehaviour.cpp:815` (`PickUpWalk`) and `FindHidden`. Whether
either can hold such a walker wasn't settled. Unsure. Don't know.

**1.5 `CIndoorWays::Make` calls `mcPatterns.Init` twice without a `Kill`.** `IndoorWays.cpp:104-109`

```
Kill();
Init();
...
mcPatterns.Init(pcGrid->GetPatterns());
```

`Init()` has already done `mcPatterns.Init(NULL)`. Harmless today, as that `Init` allocates nothing, but it breaks
the Init/Kill pairing the house style asks for. Do instead: `Init()` leaves `mcPatterns` alone and `Make` is the one
place that inits it, or give `CFloorPatterns` a `Set`. Sure. Keeps.

**1.6 `mauiOnStairs` and `mauiAtLifts` are cleared only while something is shown.** `WalkerMeetings.cpp:88`

`ClearStairs` is called from `LookAhead` only when `miShownFar >= 0`. With nothing watched the counts are stale
when watching begins again, for one tick. Do instead: clear at the top of the tick whatever is shown. Sure of the
code; the effect is a tick of wrong "busy" at most. Changes, negligibly.

**1.7 `mauiWaiting` keeps entries of those who stopped waiting.** `CityWalkers.cpp` `Tick`, `Stop`, `Start`

`Tick` skips any entry whose walker isn't `WK_Waiting`, and nothing removes one on `Stop`. A walker who waits again
is then in the list twice, and the older entry puts them ahead of those who came between. Do instead: remove on
leaving `WK_Waiting`, in the one place the kind is set. Likely. Changes, slightly (the order in a queue).

**1.8 `MeasureTogether` makes no jobs if the thread count is 0.** `FootPaths.cpp:998`

```
uiJobs = (size)Lesser(Lesser(NumHardwareThreads(), MEASURE_THREADS), (int32)papsMeasures->NumElements());
```

If `NumHardwareThreads()` returned 0, nothing would be measured. It also makes its own pool of jobs on each call
where `CCityThreads` exists (see 4.2). Do instead: `Greater(.., 1)`, or share through `CCityThreads`. Unsure that 0
can come back. Keeps.

Checked and found right, so not raised: the bounds in `FindSteps`, `FindCorners`, `Reach` and `FillMeasure`;
`MarkTrouble`'s pairs; the divisions by `iFar` and `iPace` in `WalkAmong`, `Glide`, `GoBack`, `KeepBeside` and
`ShowInCar`; `WalkBeside` can't make a ring; `KeepBeside` to `LeaveSide` to `Start` inside `Tick`'s second loop;
`SPassed*` isn't held across an `Add`; `masWalkers` never grows, so `SPassing*` stays good; the 32 storey bit limit
in `CLiftCars` is kept by `IsLiftWatched`; `IsNearSubway`'s test without `GetPlainProp` (`Props.cpp:766` tests the entrance the same way).

---

## 2. Classes, data structures and ownership

**2.1 `SCityWalker` is reset by hand in three places, each a different subset.**
`CityWalkers.cpp:369` (`Start`), `WalkerRides.cpp:284` (`StartAtPlatform`), `WalkerRides.cpp:524` (`TakeWheel`)

`Start` sets the lot. `StartAtPlatform` and `TakeWheel` leave `bVia`, `bClimbs`, `uiKnocks`, `bStranger`, `sPassing`,
`uiStood`, `uiWaited` and `uiKerb` as they were, and `TakeWheel` also leaves `iStorey` and `uiStep`. Whether each
omission is meant can't be told from the code. Do instead: one `SCityWalker::SetOff()` that clears what belongs to
a journey, called by all three, with the few fields each then sets. The same goes for `sLift`: its reset is written
at `CityWalkers.cpp:552`, in `CallLift` (378) and in `TakeRound`; make it `SLiftRide::Init()` (this also mends 1.2).
Sure it is duplicated; unsure which omissions are faults. Keeps if the two short forms are checked field by field;
otherwise changes.

**2.2 `CIndoorWays` is three things with three lifetimes.** `IndoorWays.h`

- What the buildings are, made once: `masDoors`, `masRooms`, `mauiCoreDoors`, `mauiGroundDoors`, `mauiYardDoors`.
- A cache and scratch: `mcPatterns`, `masFloors` (256 rows of 4), `muiUses`, `masLine`.
- What happens this tick: `mauiOnStairs`, `mauiAtLifts`.

The third is the walkers' state, written by `CCityWalkers` each tick through `ClearStairs` and the mark calls, kept
in a class that is otherwise the city's fixed ways. Do instead: move the two busy counts to `CCityWalkers` (or a
small `CStairUse` it owns), and put the floor cache in its own class that `CIndoorWays` owns. Also
`mauiCoreDoors`, `mauiOnStairs` and `mauiAtLifts` are three parallel arrays by core: after the move the last two are
one array of a struct. Sure. Keeps.

**2.3 `CLotWays` writes into `CIndoorWays`' arrays through raw pointers.** `LotWays.h` (`mpasRooms`,
`mpauiCoreDoors`, `mpauiGroundDoors`)

It is documented, and each thread writes its own lots only. But the builder knows the insides of what it builds for.
Do instead: `CLotWays` fills arrays of its own and `CIndoorWays` takes them in `AddTo`, or `CIndoorWays` hands it one
`SLotWaysDest`. One thing to check with it: `CLotWays::AddTo` renumbers every ground door in the lot's rectangle
without the `GetLotAt == uiLot` test that `FindGroundLeft` has; if two lots' rectangles can overlap it renumbers a
neighbour's door. Sure of the shape; unsure of the overlap. Keeps.

**2.4 The walker's record and its enums are declared in `WayRooms.h`.** `WayRooms.h:33` and on

`SCityWalker`, `EWalkLeg`, `EWayKerb`, `EWalkHaste`, `SRideTaken` and `ERideTicket` sit there because `CWayRooms`
needs them, though they are `CCityWalkers`' data and fourteen functions elsewhere read them. Do instead: a
`CityWalker.h` for the record and its enums; `WayRooms.h` and `CityWalkers.h` include it. Sure. Keeps.

**2.5 `CWayRooms` owns nothing and holds the same four pointers as its owner.** `WayRooms.h`

`mpcPaths`, `mpcWays`, `mpcRoutes` and `mpcTraffic` are `CCityWalkers`' four, copied. It has no `Kill`. It is a bag
of functions over `SCityWalker`. Do instead: either make them methods of `SCityWalker` that take what they need, or
keep the class and give it a `Kill` that nulls its pointers, for the pair's sake. This is not a call to split
`CCityWalkers` (ruled). Sure. Keeps.

**2.6 `SPassing` is four records in one.** `CityPassing.h`

Lane and ease (the passing itself); the meeting (`uiState`, `uiLeft`, `uiFor`, `uiBackTo`); the roadside
(`uiRoadside`, `uiRoadFor`, `uiRoadBy`, `bRoadRuns`, `iDown`); the shove (`uiShoved`, `sShove`); and a cache of who
is near (`uiNear`, `auiNear`). `CCityPassing` uses only the first and the cache; the rest is used by
`WalkerMeetings.cpp` and `CityRoadside.cpp`. Do instead: `SPassing` keeps lane, ease and the cache; `SMeeting`,
`SRoadside` and `SShove` become members of `SCityWalker` beside it. Sure. Keeps.

**2.7 "Who is beside me" is kept one way round and found by scanning.**
`WalkerRides.cpp:52` (`CountParty`), `:75` (`AddTaken`), `WalkerLifts.cpp:331` (`HoldPlaces`), `:404` (`CallLift`)

```
if (IsBeside(*mauiAtSides.Get(ui)) && (psWith->uiBeside == uiWho))
```

The same test is written four times, each over the whole of `mauiAtSides`, and `CountParty` is called up to three
times in one `WaitForRide`. Do instead: one `FindParty(uiWho, pauiDest)` (or a "for each beside" helper) that all
four use. Sure. Keeps.

**2.8 `SRouteLeg`'s `uiLine`, `uiCall` and `uiCallTo` mean different things for a ride and a drive.** `CityRoutes.h`

The reader must know the leg's kind to know what the fields are; `SkipRide` relies on `uiCall == uiCallTo` to tell
(see 1.4). Do instead: a union with named members for each kind, or names that say both. Sure. Keeps.

**2.9 `CCityRoutes` keeps a copy of the rooms' crossings.** `CityRoutes.h` (`SRouteCrossing`), from
`CCityRooms`' `SRoomCrossing`

Two copies of one fact; the copy is made in `Make` and never refreshed. Right while crossings don't change after
`Make`. Do instead: point at `CCityRooms`' own, or say in the header that it is a copy and why. Likely (the two
structs weren't compared field by field). Keeps.

**2.10 Scratch arrays kept as members.** `CCityRoutes::masWay`, `CCityWalkers::masRound` and `masOther`,
`CIndoorWays::masLine`

Each is one call's working space kept between calls to save allocations, which makes the method not safe to call
from two threads. `GetCityThread()` already gives a scratch for each thread, and `CFootPaths` uses it. Do instead:
move them there, or mark each "scratch, main thread only" in the header. Sure. Keeps.

**2.11 `mcFronts` stores a value nobody reads.** `StandingPlaces.h:66`, `StandingPlaces.cpp:88`, `:202`

```
mcFronts.Put(&pcHomes->GetSpot(uiSpot)->sPlace, &uiSpot);
...
bool CStandingPlaces::IsFront(SPlace sPlace) { return mcFronts.HasKey(&sPlace); }
```

The spot's index is put and never got; it is a set. Do instead: a set of `SPlace`, or keep the map and offer
`GetFrontSpot`. Sure. Keeps.

**2.12 `SStandingPlace` holds two unrelated facts by person.** `StandingPlaces.h`

The place they have taken (`sPlace`, `bMine`, `uiSettled`, `uiSince`), and a cache of the walls about the last
place asked of (`sBy`, with its own `sPlace` and `bKnown`). They are filled, read and made stale separately. Fine
as one array by person, but say so: name the second `sWallsSeen`. Sure. Keeps.

**2.13 Ids are plain `uint16` throughout.** e.g. `CStandingPlaces::Take(uint16 uiWho, SPlace)`,
`GetWho` returning `uint16`

Person, room, unit, door, car, vehicle and core are all `uint16`, with `CITY_NONE` and `STANDING_NOBODY` as two
spellings of "none". `SPlace` shows the gain of a small type here. A `SWho`/`SRoomId` would have caught nothing in
this part, so this is a note, not a fault. Sure. Keeps.

Ruled, so not raised: `CCityWalkers` as one class in many files (the analyser's LargeClass on `CityWalkers.h:96`);
the one table of every prop's traits.

---

## 3. Duplication

**3.1 Three searches with one skeleton.** `FootPaths.cpp:577`, `:609`, `:619` (`SearchWay`, `SearchWithin`, `Reach`)
The bucketed search is written three times with a different test at the end. Do instead: one search that takes
what to do at each cell reached. Sure. Keeps.

**3.2 `PlanRound` and `PlanClimb` are near copies.** `WalkerBreath.cpp` (`PlanRound`), `WalkerClimbs.cpp`
(`PlanClimb`). One function with the leg kind as an argument. Sure. Keeps.

**3.3 A vehicle's shifts, post and holder are looped over four times.** `CityLifts.cpp:206` (`IsTaxiInUse`),
`:291` (`FindLiftBy`), `CityCarThefts.cpp:386` (`IsCrewOut`), `CityFoodOrders.cpp:216` (`IsCourierIn`)
Do instead: one "for each who works this vehicle" helper. Sure for the first; likely for the others (read, not
compared line by line). Keeps.

**3.4 A spot is filled by hand where `InitSpot` exists.** `OutdoorSpots.cpp:263-275`

```
sServes.uiOffer = ITEM_NONE;
sServes.uiRoom = CITY_NONE;
sServes.uiProp = psKind->uiProp;
sServes.uiTask = BEHAVIOUR_NONE;
sServes.uiNeed = NEED_NONE;
```

`AddBooth`, twenty lines above, calls `InitSpot(&sSpot, CITY_NONE, uiProp, SU_In)`. The two disagree: `InitSpot`
leaves `uiNeed` at 0 (the `memset`), `AddStall` sets `NEED_NONE` (0xff). One of them is wrong about what "no need"
is. Do instead: `InitSpot` sets `NEED_NONE` if that is right, and `AddStall` calls it. Sure of the difference;
unsure which is right. Don't know.

**3.5 `SIndoorShun` and `SIndoorStep` are filled by hand several times.** `IndoorWays.cpp`: `FindWay`,
`FindWayRound`, `FindWayByStair` (the shun); `AddStep`, `MakeFootStep` (the step). Give each an `Init`. Sure. Keeps.

**3.6 The same small expressions, respelled.**
- `GetBesideWall(psCore->sLift, psCore->eLiftSide, 2)` three times, `IndoorWays.cpp:589`, `:590`, `:606`;
  `GetStairFoot` exists for the stairs, so add `GetLiftFoot`.
- `abs() + abs()` at `FootPaths.cpp:718` and `IndoorWays.cpp:591` where `GetCellsApart` (`CityPlaces.h`) exists;
  `DriveWays.cpp:740` `GetFar` is the same again.
- `SInt32Vec2(sNear.x / WALK_UNITS, sNear.y / WALK_UNITS)` five times in `OutdoorSpots.cpp` (282, 334, 338, 342)
  where `GetWalkFine(sNear)` is used at 383.
- `(uiTurn + 3) & (CS_Max - 1)` and `(uiTurn + 1) & (CS_Max - 1)` at `OutdoorSpots.cpp:334`, `:338` and
  `StandingHabits.cpp:169`: `GetSideBefore` and `GetSideAfter` (`CitySides.h:29-30`).
- `sizeof(gasStallKinds) / sizeof(SStallKind)` at `OutdoorSpots.cpp:152`, `NUM_ROWS` at 440.
- `GetLeftAt(p, GetNow(p))` with `GetNow` worked out twice, `WalkerCompany.cpp:117-118`, `CityRoadside.cpp:220`.
- `sLine = GetLine(); iFar = GetWalkFar(sNext, sLine)` in several walker files: one `GetFarAlong`.
- "place a step to a side": `MakeCityPlace(SInt32Vec2(sFine.x + sStep.x * n, sFine.y + sStep.y * n), storey)` six
  times in `StandingPlaces.cpp` (298, 328, 423, 431, 487, 528): one `GetPlaceToSide(sPlace, eSide, n)` in
  `CityPlaces.h`.
All sure. All keep.

**3.7 The two halves of `ShowStandingHabit`'s move.** `StandingHabits.cpp:163-172`
`SH_Step` and the default differ in a side, a pace and a limit; the `Lesser(Lesser(..))` line is written twice.
Set three values in the switch and work it out once. Sure. Keeps.

**3.8 `LIFT_BESIDE` is defined twice with two meanings.** `WalkerLifts.cpp:33` (80 walk units, in a lift car) and
`CityLifts.cpp:43` (12 game cells, a driver and a fare). See 5.2. Sure. Keeps.

---

## 4. Reuse and elegance

**4.1 `ShareAmong` isn't used where it fits.** `FootPaths.cpp:186-193`

```
if (pcThreads != NULL)
{
    pcThreads->Share(ShareRoom, this, (size)msSize.y, ROOM_ROWS);
}
else
{
    ShareRoom(this, 0, (size)msSize.y);
}
```

This is what `ShareAmong(pcThreads, ...)` does. Sure. Keeps.

**4.2 `MeasureTogether` builds a pool of worker jobs on every call.** `FootPaths.cpp:996` on. The city has
`CCityThreads`; pass it in as `Make` does. Likely (how often it is called wasn't measured). Keeps.

**4.3 `CCityRoutes::Plan` does work before its early return, and searches up to three times.**
`CityRoutes.cpp:403-405`

```
iOuts = FindEnds(asOut, sFrom);
iIns = FindEnds(asIn, sTo);
if (mpcWays->IsSamePart(sFrom, sTo))
```

Both `FindEnds` are wasted when the two are in the same part. Further on, `GetStreetFar` and then `AddStreet` run
`FindWay` for the same pair again. Do instead: test `IsSamePart` first; keep the way found when measuring and hand
it to `AddStreet`. Sure of the first; likely of the second. Keeps.

**4.4 `WalkAmong` is 152 lines.** `WalkerMeetings.cpp:212`. It reads as four steps: pace and ease, what holds them,
the move, what to do when held. Each is a function. Sure. Keeps.

**4.5 `FindApart` visits a whole square for each ring.** `StandingPlaces.cpp:379-402`

```
if (Greater(abs(x - sFine.x), abs(y - sFine.y)) != iFar)
{
    continue;
}
```

For a ring of radius 28 it walks 3,249 cells to find 224, and `FindFree` may run three such searches. It is called
from about twenty places in behaviour. Do instead: walk the four sides of the ring. Sure of the waste; whether it
shows in a profile isn't known. Keeps, if the order of cells in a ring is kept (ties are broken by a hash, so order
doesn't matter).

**4.6 `FindStalls` works things out before testing for them.** `OutdoorSpots.cpp:152-155`. `GetPropPlace` and
`GetPlainProp` (a scan of the designs table) run once for each of four kinds for every prop in the city. Hoist both
out of the kinds loop, as `Find` does. And `Find` and `FindStalls` are two passes over every prop made minutes apart
(`CityHomes.cpp:780`, `:807`): one pass with two destinations would do. Sure. Keeps.

**4.7 `CSeatSteps::Move` takes eight arguments, two of them bools.** `SeatSteps.h:60`. Three are outputs that are
one thing (place, facing, walked): pass one `SShownStep`. Sure. Keeps.

**4.8 `GetStreetPlace` is `MakeCellPlace` by another name; `TRAFFIC_CELL` is used for a walker's game cell.**
Drop the first; name the second for what it is (`WALK_CELL`) and define it once from `PATTERN_SIZE * WALK_UNITS`.
Sure. Keeps.

**4.9 `ClimbToStop`'s result is ignored by both callers.** Make it `void`, or use it. Sure. Keeps.

**4.10 `gasSpotKinds` is searched from the top three times a prop.** `RoomSpots.cpp`: `IsWorkedFromBehind`,
`IsWorkedAt`, `IsUsed`. About 170 rows; one `FindSpotKind(uiProp)` returning the row serves all three. The table
itself is left alone. Sure. Keeps.

**4.11 `FindCaller` goes through everybody to find a household.** `CityLifts.cpp:437`. If homes keep their people,
ask the home. Unsure (whether such a list exists wasn't checked). Keeps.

---

## 5. Where files belong

**The two asked about.**

- **`CityLifts.cpp` doesn't belong with walking, and its name misleads.** It is `CCityBehaviour`'s taxi and
  ambulance work: a fare called, fetched, carried and put down (`SLift`, `masLifts`, `CallLift`, `TakeFare`,
  `LiftUp`, `LayDown`, `PassStretcher`). "Lift" elsewhere in this part means the lift in a building (`CLiftCars`,
  `SLiftRide`, `WalkerLifts.cpp`, and `CCityWalkers::CallLift`, which has the same name as
  `CCityBehaviour::CallLift`). Do: rename it `CityFares.cpp` (`SFare`, `masFares`, `CallFare`, `FARE_BESIDE`) and
  file it with driven transport, beside taxis and ambulances. It is rightly `CCityBehaviour`'s: it is about tasks,
  not about moving. Sure. Keeps.
- **`CityDoors.cpp` doesn't belong with walking either.** It is `CCityBehaviour`'s knowledge of who may go in
  where: door codes, who knows them, knocking, being let in, telling friends. It belongs with homes and visiting.
  Three functions in it aren't about doors: `TurnHome` (`:477`, also used by `CityLifts.cpp`) belongs with going
  home; `GetOtherOfCouple` (`:209`) with families; `IsLetInAnywhere` (`:227`) with jobs. What walking has of doors
  is `DoorTurns` and `WalkerDoors.cpp`, and those are in the right place. Sure. Keeps.

**The `Walker*.cpp` files (all methods of `CCityWalkers`; the split into files is ruled and right).**

| File | Topic | Belongs? |
|---|---|---|
| `CityWalkers.cpp` | the walkers: set off, stop, tick, advance, legs | yes |
| `WalkerBreath.cpp` | getting out of breath and resting | yes, but `SetVia` and `PlanRound` aren't breath: move to `CityWalkers.cpp` or `WalkerClimbs.cpp` (see 3.2) |
| `WalkerClimbs.cpp` | stairs and climbing over | yes |
| `WalkerCompany.cpp` | walking beside somebody | yes |
| `WalkerDoors.cpp` | going through doors, knocking on the way | yes |
| `WalkerDrives.cpp` | a walk that goes on as a drive | yes |
| `WalkerKerbs.cpp` | kerbs and crossing the road | yes |
| `WalkerLifts.cpp` | riding a building's lift | yes |
| `WalkerMeetings.cpp` | passing and meeting others, `LookAhead`, `WalkAmong` | yes; the name says less than it holds: `WalkerPassing.cpp` fits better |
| `WalkerRides.cpp` | buses and trains: waiting, boarding, party, the wheel | yes; `StartAtPlatform` and `TakeWheel` are "setting off" (see 2.1) |
| `CityRoadside.cpp` (not in this part) | walkers at the roadside | methods of `CCityWalkers`: rename `WalkerRoadside.cpp` so the filter holds them all |

**The rest, a topic each.**

| File | Topic | Note |
|---|---|---|
| `FootPaths` | where feet can go outdoors, and searching it | holds two things: the grid, and two caches (measures, within); fine as one file |
| `IndoorWays` | doors, rooms and ways inside buildings | holds three things, see 2.2 |
| `LotWays` | builds one lot's indoor ways, per thread | goes with `IndoorWays` |
| `CityRoutes` | a journey as legs | yes |
| `WayRooms` | which room a walker is in along the way | also declares the walker record, see 2.4 |
| `CityPassing` | passing each other: lanes and ease | yes |
| `DoorTurns` | whose turn at a door | yes |
| `LiftCars` | the cars of buildings' lifts | yes; `LiftCars.h:24` includes `Int32Vec3.h` it doesn't need |
| `CityLifts` | fares by taxi and ambulance | misnamed, misfiled, see above |
| `CityDoors` | who may go in where | misfiled, see above |
| `SeatSteps` | smoothing how a seated person is drawn | drawing, not walking: file with how people are shown |
| `RoomSpots` | where things in a room are used from | with rooms and furniture; also holds prop predicates (`IsTelevision`, `IsLarder`, `HoldsGoods`) that are props' |
| `OutdoorSpots` | where things in the street are used from | one topic with `RoomSpots` (shares `SRoomSpot`, `InitSpot`, `SetSpotNeed`): one filter, "spots" |
| `StandingHabits` | what somebody does while they stand; also smoking draws and talking arms | drawing people; `IsDrawingOnSmoke` and `GetTalkArms` aren't standing habits: the file is "idle movements" |
| `StandingPlaces` | who stands where, and finding a free place | yes; it is behaviour's (`mcStanding`), not the walkers' |
| `WorkMovements` | the poses of each kind of work, by tick | drawing people; one filter with `StandingHabits` and `SeatSteps` |
| `CityPlaces` | `SPlace` and its sums | `GetCellsApart` is plain geometry and `GetLongerWay` is in `FootPaths`: put both in one place |

**Filters suggested for this part.**
- *On foot*: `FootPaths`, `IndoorWays`, `LotWays`, `CityRoutes`, `CityPlaces`.
- *Walkers*: `CityWalkers`, `Walker*`, `CityRoadside` (renamed), `WayRooms`, `CityPassing`, `DoorTurns`, `LiftCars`.
- *Spots*: `RoomSpots`, `OutdoorSpots`, `StandingPlaces`.
- *How people move when drawn*: `SeatSteps`, `StandingHabits`, `WorkMovements`.
- Out of the part: `CityLifts` to driven transport; `CityDoors` to homes and visiting.

---

## The analyser's notes looked at

| Note | Verdict |
|---|---|
| HelperBypassed `GetWalking`: `CityWalkers.cpp:486`, `667`, `1455`, `1479`; `WalkerMeetings.cpp:95`, `104` | true, trivial |
| HelperBypassed `GetAtSide`: `WalkerLifts.cpp:330`, `331`, `403`, `404`; `WalkerRides.cpp:52`, `74` | true, trivial; 2.7 mends them all |
| HelperBypassed `OutdoorSpots.cpp:334`, `338`; `StandingHabits.cpp:168` (`GetSideBefore`/`GetSideAfter`) | true |
| RepeatedExpression `CityWalkers.cpp:552` (lift reset) | true, see 2.1 |
| RepeatedExpression `CityWalkers.cpp:718`; `WalkerRides.cpp:129` | true, trivial |
| RepeatedExpression `FootPaths.cpp:577`/`609`/`619` | true, see 3.1 |
| RepeatedExpression `IndoorWays.cpp:589`; `WalkerKerbs.cpp:78`; `WalkerCompany.cpp:118`; `CityRoadside.cpp:220` | true |
| NearDuplicate `PlanRound`/`PlanClimb`; `IsTaxiInUse` | true |
| SwappedArguments `WalkerMeetings.cpp:445` `TakeRefuge(psOther, psWalker)` | **false**: the swap is meant |
| UnusedResult `ClimbToStop` | true |
| LongFunction `WalkAmong` | true |
| LargeClass `CCityWalkers` (`CityWalkers.h:96`) | true, ruled left on purpose |
| DataClump `IndoorWays.cpp:143` (`AddCoreWay`/`AddLiftWay`/`AddStairWay`); `CityRoutes.h:94` | true, minor |
| DataClump `LotWays` `ShareLots` | **false**: it is the share callback's fixed shape |
| LongParameterList `SeatSteps.h:60` | true, see 4.7 |
| IncludeHygiene `LiftCars.h:24`; `StandingHabits.cpp:22` (`IntegerHelper.h`) | both likely true: `Lesser` isn't declared in `IntegerHelper.h`, and `PickWeighted` comes from `CityChance.h` |
| IncludeHygiene `CityTalk.cpp:30` (`StandingHabits.h`) | not checked (`CityTalk.cpp` is outside this part) |
| EnumFactScatter `EWalkLeg` (`WayRooms.h:33`) | true: `IsOnFoot`-style questions are asked by value in 14 functions; add them beside the enum (with 2.4) |
| EnumFactScatter `ECityGround` (`FootPaths.cpp:139`, `418`) | true for those two: "is road", "can be walked on" belong beside the enum |
| RepeatedValueSet `TestCityWork.cpp:361` (`IsSittingPose`) | not checked (a test) |

---

## Ownership, a line a class

| Class | Owns | Points at (all must outlive it) | Note |
|---|---|---|---|
| `CFootPaths` | the walkable grid, stand masks, each thread's search space, the measures cache (64), the within cache (8192) | `CCityLayout`, `CCityGrid`; `mpsMeasured` points into its own cache | made once; read by many threads, caches written under their own rules (1.1) |
| `CIndoorWays` | street doors, room ways, door lists by core, ground and yard; `CFloorPatterns`; the floor cache; stair and lift busy counts | `CCityGrid`, `CCityRooms`, `CFootPaths` | three lifetimes in one (2.2) |
| `CLotWays` | a `CRoomFloor` and its working arrays | grid, rooms, paths, and three of `CIndoorWays`' arrays | lives for one `Make`, one a thread; writes into its maker (2.3) |
| `CCityRoutes` | a copy of the crossings; scratch `masWay` | `CCityGrid`, `CFootPaths`, `CIndoorWays`, `CCityRides` | routes are returned into the caller's array; it keeps none |
| `CWayRooms` | nothing | paths, ways, routes, traffic | owned by value by `CCityWalkers`; no `Kill` (2.5) |
| `CCityWalkers` | every `SCityWalker` (each owns its legs and indoor steps); the walking, waiting and at-sides lists; `CWayRooms`, `CCityPassing`, `CDoorTurns`, `CLiftCars` by value | `CFootPaths`, `CIndoorWays`, `CCityRoutes`, `CCityTraffic`, `CCityDrives`, `CCityThreads` | owned by `CCityBehaviour`; `masWalkers` never grows after `Make`, which pointers into it rely on |
| `CCityPassing` | the `SPassed` of this look, and its buckets | nothing kept; each `SPassed` points at a walker's `SPassing` for one look | must not outlast the look |
| `CDoorTurns` | the turn record of each door in use | nothing | ids only |
| `CLiftCars` | the cars and the calls; each car's places, said again each tick | nothing | ids only; at most 32 storeys |
| `CSeatSteps` | one step record a person | nothing | drawing only |
| `CRoomSpots` | a `CRoomFloor` | `CCityGrid`, `CCityRooms`, `CIndoorWays` | lives for one finding; results go to the caller's array |
| `COutdoorSpots` | nothing | `CCityGrid`, `CFootPaths` | lives for one finding (`CityHomes.cpp:773`, `:799`) |
| `CStandingPlaces` | who has which place (map), the fronts (map used as a set), a record a person | `CIndoorWays`, `CFootPaths`, `CCityTraffic` (may be NULL) | owned by `CCityBehaviour` as `mcStanding`; `Kill` leaves the pointers set |
| `StandingHabits`, `WorkMovements`, `CityPlaces` | nothing: free functions and constant tables | | no state, safe from any thread |

`ownership.txt` agrees with this for every class above. It lists `CCityPassing`, `CDoorTurns`, `CLiftCars` and
`CSeatSteps` with no references, which is right: they hold ids, not pointers.
