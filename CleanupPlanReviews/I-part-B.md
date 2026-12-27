# Area I (tests), share B: walkers, traffic, routes, rooms

Files read in full: TestCitySimulation.cpp, TestCityTraffic.cpp, TestCityPassing.cpp, TestCityRoadside.cpp,
TestCityRides.cpp, TestCityRoutes.cpp, TestCityLayers.cpp, TestCityLines.cpp, TestServiceParking.cpp,
TestIndoorWays.cpp, TestCityRooms.cpp (all in `SiberCity/Tests/TestSiberCityLib/TestSiberCityLib`).

No leak and no cleanup skipped on an early return was found in these eleven files: every `Init` has its `Kill`, and no
test function returns early. (`Ptr<>` has a destructor, so the two places in TestCityLayers.cpp that leave out the
`pSimulation = NULL;` every other test writes, `TestLivedIn` and `CountLitRooms`, are only inconsistent.)

"Keeps numbers" below means the test's asserted numbers stay as they are; "may change the result" means a new or
stronger assert that could fail.

## Problems

### 1. TestCityPassing.cpp:285, `TestPassingInStreet`: the squeeze count is only the last street's
Kind: assert checks less than it says. Sure: certain. May change the result (a stronger assert).

```
	AssertTrue(iStreets > 3);
	AssertInt(0, (int32)psCity->cWalkers.GetPassing()->NumSqueezes());
```
`RunPassing` calls `pcWalkers->Make(...)` each time, and `CCityWalkers::Make` (CityWalkers.cpp:163) does `Kill(); Init();`,
which runs `CCityPassing::Init` and sets `muiSqueezes = 0` (CityPassing.cpp:179). So after the loop the count is that
of the last `RunPassing(psCity, asFrom, asTo, 2, &sBoth)` only: one street of up to twelve. Add `int32 iSqueezes` to
`SPassingRun`, fill it at the end of `RunPassing`, and assert `AssertInt(0, sBoth.iSqueezes)` inside the loop beside
`AssertInt(0, sBoth.iHeadOn)`.

### 2. TestCityPassing.cpp:446 and 483, `TestCityMeetings`: `iFedUp` is the guard that was never asserted (analyser: UnusedLocal)
Kind: assert that may be vacuous. Sure: likely. May change the result.

```
			iFedUp += psMood->bJam ? 1 : 0;
			iBack += (psMood->bJam && pcWalkers->IsWalking(uiWho) && pcWalkers->Get(uiWho)->sGoal.Is(psMood->sGoal) && ...) ? 1 : 0;
	...
	AssertInt(0, iBack);
```
`iBack` can only count people whose `bJam` is set, so "nobody who has given up on a way goes back to it" is true for
nothing if nobody ever gives up. `iFedUp` counts exactly that and is never read. Do not delete it as the analyser
says: add `AssertTrue(iFedUp > 0);` before `AssertInt(0, iBack);`. (The test also logs nothing, where its neighbours
log their counts; a `gcLogger.Info2` of iBlocked, iTold, iLongest and iFedUp would show how near the limits it runs.)

### 3. TestServiceParking.cpp:49 and 78, `TestServiceVehicles`: `iStreet` counted and dropped; the street branch checks almost nothing (analyser: UnusedLocal)
Kind: comment says more than is checked; unread local. Sure: certain. May change the result.

```
			if (uiLot == CITY_NONE)
			{
				iStreet++;
				iWrong += (uiKind != VK_RubbishTruck) ? 0 : 1;
				continue;
			}
```
The header says "The police's cars are at police stations and nowhere else". Police cars and ambulances are also
parked at the kerb (`CStreetBuilder::GetParkedKind`, StreetBuilder.cpp:326, outside the lot that keeps them), and for
those the test only checks that they are not rubbish trucks: not that the lot beside them is the right one, and not
that there are any. Either assert `AssertTrue(iStreet > 0);` and check the lot behind the pavement
(`GetServiceVehicle(lot's eUse) == uiKind`, the same search GetParkedKind does), or remove `iStreet` and reword the
comment to "in a lot only where it's the right one's".

### 4. TestIndoorWays.cpp:74-80, `TestIndoorWaysHomes`: the comment claims a check that isn't made
Kind: comment and name say one thing, the test another. Sure: certain. Keeps numbers (comment only), or a new check.

```
// Every room of every home can be walked to from the street and back again, in lines
// that go through nothing.
```
Nothing looks at what a line goes through: `iWrong` counts a storey changed by more than one without a lift, and a
way that doesn't end at the room. And it is every room with a door (`GetRoomWay(uiRoom)->uiDoor != CITY_NONE`), not
every room of every home. Either walk each step's line over the fine grid (as `TestPassingWayRound`,
TestCityPassing.cpp:413-420, walks its lines in 32 parts) or cut the comment to what is checked.

### 5. TestServiceParking.cpp:148, `TestServiceProps`: reads a folder in Output that it never empties
Kind: depends on files left by an earlier run. Sure: likely (nothing else writes there today). Keeps numbers.

```
	cFileUtil.TouchDir("Output" _FS_ "Parked" _FS_ "Vehicles");
	...
	AssertFalse(cPictures.Get(cPictures.Find(PR_PoliceCarNose, CS_East))->bFinished);
```
The last assert holds only while no `police car.png` lies in `Output/Parked/Vehicles`. `TestVehicleTurns`
(TestCityTraffic.cpp:389) does `cFileUtil.RemoveDir(TEST_TRAFFIC_PICTURES);` first; do the same here, and name the
folder once (`#define TEST_PARKED_PICTURES "Output" _FS_ "Parked"`): the literal is written three times (148, 159, 161).

### 6. Two asserts that pass on nothing
Kind: weak assert. Sure: certain that they can pass vacuously; a guess that it matters. May change the result.

- TestCityRides.cpp:513-517, `TestOnFoot`: `for (ui = 0; ui < asRoute.NumElements(); ui++) { AssertInt(RL_Street, asRoute.Get(ui)->uiKind); }`
  asserts nothing if `Plan` returns no legs. Add `AssertTrue(asRoute.NumElements() > 0);`.
- TestCityRoadside.cpp:408, `TestCuttingAcross`: `AssertTrue(sRun.iThere >= sKept.iThere);` with one walker is
  true whenever the one who keeps to the crossing never arrives. If both are meant to arrive, `AssertInt(1, ...)` each.

## Duplication

### 7. The city's parts are built up by hand in four fixtures here (and five more files elsewhere)
Kind: duplication, with one difference that looks like an oversight. Sure: certain. Keeps numbers if each keeps its own extras.

| Where | Holds | Built | Differs |
|---|---|---|---|
| TestCityPassing.cpp:45 `STestPassing`, 508-517 / 526-531 | maker, paths, ways, routes, walkers | `new`, Make(4, 128, 96) | walkers only Init'ed; `Make` per run |
| TestCityRoadside.cpp:50 `STestRoadside`, 511-522 / 530-536 | the same + traffic | `new`, Make(2, 384, 384) | `cTraffic.Make(..., ROADSIDE_VEHICLES)` |
| TestCityRoutes.cpp:31 `STestRoutes`, 341-349 / 356-359 | maker, paths, ways, routes | on the stack, Make(4, 256, 256) | `cPaths.DropCutOff()` before the ways |
| TestCityRides.cpp:40 `STestRides`, 534-547 / 556-562 | maker, paths, ways, traffic, railway, rides, routes | on the stack, Make(4, 320, 320) | routes are made last, with `&cRides` |
| TestIndoorWays.cpp:101-107 / 152-155; TestServiceParking.cpp:53-56; TestCitySimulation.cpp:113-116, 184-187, 604-608 | plain locals | | maker + paths (+ ways) |

The first three share "maker, paths, ways, routes" line for line; other shares have it again (TestCityTrouble.cpp:363-369,
TestCityPeopleFile.cpp:393-401, and maker + paths + ways in TestCityHomes, TestCityShops, TestCityWork). There is no
shared test header. One would do, say `TestCity.h` / `TestCity.cpp`:

```
struct STestCity { CCityMaker cMaker; CFootPaths cPaths; CIndoorWays cWays; CCityRoutes cRoutes; };
void InitTestCity(STestCity* psCity, uint32 uiSeed, int32 iWidth, int32 iDepth);	//Maker, paths, ways, routes.
void KillTestCity(STestCity* psCity);
```
with Passing and Roadside keeping their walkers and traffic beside it. `STestRides` is not a copy of these: its routes
need the rides, which need traffic and railway first; it is the same build as `CCitySimulation::Init`
(CitySimulation.cpp:36-54) without homes and people, and is best left alone or noted as such.

The difference worth a decision: the simulation always calls `mcPaths.DropCutOff()` (CitySimulation.cpp:48); of the
hand-built fixtures only TestCityRoutes does. Passing, Roadside, Rides, IndoorWays and TestFootPathsWays run on
paths the simulation never has (shut-in yards still walkable). If the shared Init dropped them the asserted counts
would probably move, so that is a change of behaviour to try on its own.

### 8. "Is a vehicle on this place" and "do any two vehicles touch" are written three and two times; the helpers travel by forward declaration
Kind: duplication; a parameter nobody varies; analyser RedundantDeclaration. Sure: certain. Keeps numbers.

- `IsUnderAny(CCityTraffic*, SInt32Vec3)` (TestCityRoadside.cpp:78) is the loop written inline at
  TestCityTraffic.cpp:292-296 and TestCityDashing.cpp:110-115
  (`iOnPeople += ((psOther->uiLane != CITY_NONE) && (Absolute(psOther->sPlace.z - psWalker->sPlace.z) < TEST_ANOTHER_ROAD) && IsUnderVehicle(...)) ? 1 : 0;`).
  Both sums are asserted to be 0, so `iOnPeople += IsUnderAny(pcTraffic, psWalker->sPlace) ? 1 : 0;` serves.
- The pair loop "near each other, on one level, and `DoVehiclesTouch` either way" is TestCityTraffic.cpp:273-280 and
  TestCityDashing.cpp:130-140: one `int32 CountTouching(CCityTraffic* pcTraffic)`.
- "As far over a road is another, on a bridge" has three spellings: `TEST_ANOTHER_ROAD` (TestCityTraffic.cpp:37),
  `DASHING_ANOTHER_ROAD` (TestCityDashing.cpp:34) and a bare `12 * WALK_UNITS` (TestCityRoadside.cpp:86).
- `IsUnderVehicle(psVehicle, x, y, iWider)`: all five callers pass `0` for `iWider`. Drop the parameter.
- The heading's angle, `(float)uiHeading * 6.2831853f / (float)VEHICLE_HEADINGS`, is at TestCityTraffic.cpp:59 and 82.
- `IsUnderVehicle` is declared again in TestCityRoadside.cpp:47 and TestCityDashing.cpp:37, `DoVehiclesTouch` in
  TestCityDashing.cpp:38, `KeepColours` / `CountChangedColours` in TestCityTraffic.cpp:41-42 and TestAreaChanges.cpp:30-31
  (defined TestCitySimulation.cpp:396, 422), `MakeTestCity` in TestCityLines.cpp:37, TestCityRooms.cpp:27 and five
  more. All of these belong in the one test header of finding 7 (`IsUnderAny`, `CountTouching`, `IsUnderVehicle`,
  `TEST_ANOTHER_ROAD`, `KeepColours`, `CountChangedColours`, `MakeTestCity`).

### 9. TestCitySimulation.cpp: the same city is made five times, and its paths three times
Kind: duplication (and time). Sure: certain that they are the same; likely that sharing is safe. Keeps numbers.

`cMaker.Init(); cMaker.Make(4, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);` opens `TestFootPathsWays` (113),
`TestFootPathsSpots` (184), `TestSimulationDay` (254), `TestSimulationSame` (354) and `TestAreaMovers` (604); the
first, second and fifth also make `cPaths`. None of them changes the maker (no `PutInRecords`), and TestCityTraffic,
TestCityLines and TestCityLayers already make one city in the suite function and pass `CCityMaker*` to each test.
Do the same: make the city and paths once in `TestCitySimulation()` and give the five `(CCityMaker* pcMaker, CFootPaths* pcPaths)`.
`CountStepsFrom` (46) would then take its size from the paths or layout in place of `TEST_CITY_WIDTH` / `TEST_CITY_DEPTH`.

### 10. Drawing the movers once and taking them away again: three copies, and a scratch array passed as a parameter
Kind: duplication; a parameter that is a local. Sure: certain. Keeps numbers.

The block `KeepColours(pArea->GetImage(), &auiBefore); cMovers.Forget(); cMovers.Draw(...); ... CountChangedColours(...);
cMovers.Erase(...); AssertInt(0, CountChangedColours(...)); auiBefore.Kill();` is at TestCitySimulation.cpp:661-674,
691-696 and TestCityTraffic.cpp:544-553, and the three lines round `gcObjects.DisableValidation()` with their two-line
comment at TestCitySimulation.cpp:629-632 and TestCityTraffic.cpp:527-530. One helper:

```
//How many pixels the movers change when they're drawn; they're taken away again, and the area is as it was.
int32 CountDrawnMovers(CAreaMovers* pcMovers, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
```
`TestAreaWho(..., CArrayTemplate<uint32>* pauiBefore)` (TestCitySimulation.cpp:445) is handed the caller's
already-killed `auiBefore`, Inits it through `KeepColours` and Kills it at 501: it is a local of TestAreaWho, not a
parameter. Its `160` (461, 463) and the caller's `80` (664) are the area's size from `OTMalloc<CCityArea>(..., 160, 160, ...)` (632), unnamed.

### 11. The walkers' run loops: one skeleton five times, and the "nobody jumps" check six
Kind: duplication, part of it mirrored on purpose. Sure: certain. Keeps numbers.

- `RunPassing` (TestCityPassing.cpp:92) and `RunRoadside` (TestCityRoadside.cpp:112) are mirrored fixtures and should
  stay two: what they measure differs (facing, head-on, nearest / in the road, ran, under a vehicle), and Roadside
  ticks traffic. What is the same is the opening (memset the run, `Make`, `SetShown(GetPlaceCell(asFrom[0]), 60)`,
  `auiArrived.Init()`, `Start` each) and the "keep sPlace before the tick" loop: about twelve lines, shareable as
  `void StartWalkers(CCityWalkers*, SPlace* asFrom, SPlace* asTo, uint16 uiNum)` if the header of finding 7 exists.
- `FindStreet` (TestCityPassing.cpp:157) and `FindRoadside` (TestCityRoadside.cpp:165) are not copies: one wants a
  pavement two wide of one ground, the other a road right beside it and no crossing. Only their calling differs for no
  reason (FindStreet's callers step `sCell` on themselves at 281-282 and 314; FindRoadside steps `y` itself).
- "They never jump": `Greater(abs(now.x - before.x), abs(now.y - before.y)) > psWalker->uiPace` is at
  TestCityPassing.cpp:132-133, TestCityRides.cpp:258 and 470, TestCityRoutes.cpp:166, TestCitySimulation.cpp:292
  (per axis), and with `PEAK_LEAPS` at TestCityRoadside.cpp:153. One `int32 GetStepFar(SInt32Vec3 sNow, SInt32Vec3 sBefore)`.
- In TestCityRides.cpp: the start of one rider, `Start(uiWho, GetStreetPlace(cRides.GetStop(a)->asFeet[0]), GetStreetPlace(cRides.GetStop((a + uiStops / 2) % uiStops)->asFeet[0]))`,
  is at 198 and 334; "stop everybody" (`for (uiWho...) { cWalkers.Stop(uiWho); }`) at 274-277, 281-284 and 368-371.
- A question, not a finding (a guess): `TestRiding` and `TestLettingOff` tick `cTraffic` but not `cRailway`
  (TestCityRides.cpp:242, 336), though the rides were made with the railway and `CountAboard` counts trains;
  `TestTrains` ticks both (452-453). And all three tick traffic before the walkers, where `CCitySimulation::Tick`
  (CitySimulation.cpp:175) and `RunRoadside` (138-139) tick the walkers first.

### 12. TestCityRoadside.cpp:244-257 and 294-307: `TestTicksUntilBy` and `TestStopsForPeople` pick their vehicle the same way
Kind: duplication in one file; numbers with no name. Sure: certain. Keeps numbers.

```
		psVehicle = pcTraffic->GetVehicle(ui);
		if (psVehicle->uiLane == CITY_NONE) { continue; }
		psLane = pcTraffic->GetLane(psVehicle->uiLane);
		if (!HasLaneAhead(pcTraffic, psVehicle)) { continue; }
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		sPlace.Init(psVehicle->sPlace.x + sStep.x * 10 * TRAFFIC_CELL ...
```
Fold the lane test and the place into the helper: `static bool FindPlaceAhead(CCityTraffic* pcTraffic, SCityVehicle* psVehicle, SInt32Vec2* psAhead, SInt32Vec2* psStep)`
(false if it's parked or has no clear lane). The place is `10 * TRAFFIC_CELL` ahead and `HasLaneAhead` wants
`14 * TRAFFIC_CELL` clear (208, 216): two bare numbers that must stay in that order; name them
(`ROADSIDE_AHEAD`, `ROADSIDE_CLEAR`). The two tests, `TestFullPavements` and `TestCuttingAcross` also all tick the one
`psCity->cTraffic`, so each one's counts depend on the tests before it having run: fine while they are one suite, but
worth a line in the suite function.

### 13. "Somewhere to stand in a room" three ways
Kind: duplication. Sure: certain. Keeps numbers only if each caller keeps its own search; otherwise the places move.

- TestIndoorWays.cpp:53 `FindInRoom(CCityMaker*, CRoomFloor*, size uiRoom, SPlace* psDest)`: the room's middle, then `CRoomFloor::FindStand`.
- TestCityRoutes.cpp:293-296, twice: the same middle (`uiX * PATTERN_SIZE + uiWidth * PATTERN_SIZE / 2`, the other
  spelling of `(uiX * 2 + uiWidth) * PATTERN_SIZE / 2`) with `cWays.CanStand` as the test and no search.
- TestCityPassing.cpp:347-353: 64 spots two fine cells apart from the room's corner, the first that `GetRoomAt` and `CanStand` accept.

At the least share `SInt32Vec2 GetRoomMiddle(SCityRoom* psRoom)` (three copies of the expression); `FindInRoom` moved to
the shared header would serve the other two, with their counts re-pinned.

## Smells and elegance

### 14. Minutes, ticks and what's watched
Kind: two names for one number; bare numbers; a call repeated every tick. Sure: certain. Keeps numbers.

- `TICKS_IN_MINUTE` (ProceduralLib/BehaviourStepper.h:27) and `SIMULATION_TICKS_IN_MINUTE` (CitySimulation.h:36) are
  both 20 and the tests use either: TestCityPassing.cpp:464 the first, TestCityRoadside.cpp:450, 455 and
  TestCitySimulation.cpp:270, 295 the second, and TestCityLayers.cpp:329 neither (`for (i = 0; i < 20 * 40; i++)`).
  (The library side, one defined from the other, is another reviewer's.)
- A shared `void TickMinutes(CCitySimulation* pcSimulation, int32 iMinutes)` would take TestCityLayers.cpp:329-332,
  TestCityRoadside.cpp:450-454 and the "tick a whole minute" loops of the behaviour suites.
- `WatchRoads` calls `pcPeople->SetShown(SInt32Vec2(ROADSIDE_SIZE / 2, ROADSIDE_SIZE / 2), 2 * ROADSIDE_SIZE);` on
  every tick of both loops (TestCityRoadside.cpp:452, 457). `CCityWalkers::SetShown` (CityWalkers.cpp:236) does
  nothing when the place is the same, so once before the loops is the same run.
- "Watch the whole city" is spelt three ways: the seven-times line of the behaviour suites
  (`SInt32Vec2(GetWidth() / 2, GetDepth() / 2), GetWidth()`), `2 * ROADSIDE_SIZE` here, and bare
  `SetShown(SInt32Vec2(64, 48), 100)` at TestCityPassing.cpp:454 (TEST_WIDTH / 2, TEST_DEPTH / 2). One
  `void ShowWholeCity(CCityBehaviour* pcPeople, CCityMaker* pcMaker)`.

### 15. Variables and names doing a second job
Kind: smell. Sure: certain. Keeps numbers.

- TestCityLayers.cpp:206, `TestCrime`: `AssertTrue(GetCityMapChanges(CMC_LandValue, &cLayers) != uiTraffic);`
  compares the land value's count with the traffic's earlier one. It works because every layer but crime returns the
  same `muiHours` (CityLayers.cpp:565); keep a `uiLandValue` beside `uiCrime` and `uiTraffic` and compare like with like.
- TestCityLayers.cpp:268-281, `TestSafety`: `i` holds a safety level and `iUnlit` (the least safety found, 257-265)
  is then the loop counter of `for (iUnlit = 0; iUnlit < 6; iUnlit++)`. Two more locals (`iSafety`, `iPerson`). The
  function's banner is empty, as are `FindSquare`'s and `IsNearUse`'s; `FindSquare(..., bool bMost)` picks between two
  searches by a bool.
- TestCityTraffic.cpp:177-184, `TestCityTrafficLanes`: `x` counts a junction's ways (`x = 0; ... x += ...; iStuck += (x >= 3) ? 0 : 1;`).
- TestCitySimulation.cpp:274, `TestSimulationDay`: `asBefore.Get(uiWho)->z` holds 0, 1 or 2 for "not in the street,
  walking, running", not a height.
- TestCityLayers.cpp:361-374, `TestLivedIn`: `uiPeople` is the population, then those waiting at stops; and
  `DrawCityMap(..., CMC_Use, ...)` is drawn again on each turn of the loop at 383-387.
- Two functions named `TestTrains`: TestCityLines.cpp:261 `(CCityMaker*)` and TestCityRides.cpp:413 `static (STestRides*)`.
  They link, as overloads, and each reader meets the wrong one first. `TestRailwayTrains` / `TestTrainRides`.
- The older files' helpers and sub-tests are not `static` (all of TestCitySimulation.cpp but `CountPreview` and
  `TestPreview`, TestCityTraffic.cpp, TestCityLines.cpp), which is what lets the forward declarations of finding 8 work;
  the newer files are `static` throughout. With a shared header, the rest can be `static`.
- Small: TestCityRides.cpp:57 `GetWalkCell` is `sPlace / TRAFFIC_CELL` written out at TestCityTraffic.cpp:261, 287, 538
  and as `/ (PATTERN_SIZE * WALK_UNITS)` at TestCitySimulation.cpp:288; TestCityRooms.cpp:60 and 203 write the
  `auiBeen` index twice (one `GetBeen(psWalk, x, y, iStorey)`), and 160 is `auiBeen.Zero()`; TestServiceParking.cpp:61-63
  loops to a bare `256` (the layout's width and depth).

## Library behaviour no test here touches (noticed while reading)

- `CFootPaths::DropCutOff` (FootPaths.cpp:179): what it drops, and its returned count, are asserted nowhere; only
  TestCityRoutes even calls it. A test that every walkable cell reaches every other afterwards (`CountStepsFrom`
  already does the flood) would pin it.
- `CCityRailway::GetWay`, `GetStation`, `FindStopped`, `GetRoom`, `Run` are called by no test directly: only through the rides.
- `CCitySimulation::GetTicks` and a second day's rollover beyond `AssertInt(2, GetDay())` are not looked at.

## Analyser findings in these files

| Finding | Verdict |
|---|---|
| TestCityPassing.cpp:446 UnusedLocal `iFedUp` (TestCityMeetings) | Worth doing, but by asserting it (finding 2), not by removing it. |
| TestServiceParking.cpp:49 UnusedLocal `iStreet` (TestServiceVehicles) | Worth doing: assert it and check the lot, or remove it and fix the comment (finding 3). |
| RedundantDeclaration `KeepColours`, `CountChangedColours` (TestCityTraffic.cpp:41-42, TestAreaChanges.cpp:30-31) | Worth doing: one test header (findings 7, 8). |
| RedundantDeclaration `IsUnderVehicle` (TestCityRoadside.cpp:47, TestCityDashing.cpp:37) | Worth doing, the same header; the analyser missed `DoVehiclesTouch` at TestCityDashing.cpp:38. |
| RedundantDeclaration `MakeTestCity` (TestCityLines.cpp:37, TestCityRooms.cpp:27, five more) | Worth doing, the same header. |
| EnumFactScatter EHomeKind, naming `TestCityRoomsOfCity` (TestCityRooms.cpp:219) | Not worth doing in the test: a test that lists which kinds need a bath is stating the expectation, not scattering a fact. |

## Helpers in these files

- TestCitySimulation.cpp:46 `CountStepsFrom(CFootPaths*, SInt32Vec2, CArrayTemplate<int32>*)`: flood of step counts over every game cell (Inits the array; sized by TEST_CITY_WIDTH / DEPTH). Not static.
- TestCitySimulation.cpp:396 `KeepColours(Ptr<CImage>, CArrayTemplate<uint32>*)`: an image's RGB into an array it Inits. Used from TestCityTraffic and TestAreaChanges.
- TestCitySimulation.cpp:422 `CountChangedColours(Ptr<CImage>, CArrayTemplate<uint32>*)`: pixels that differ from a kept copy.
- TestCitySimulation.cpp:445 `TestAreaWho(...)`: a sub-test of TestAreaMovers. :510 `CountPreview(Ptr<CImage>)`: pixels of a preview that aren't black. :532 `TestPreview`.
- TestCitySimulation.cpp:206-211 (inline): feet on something solid one or two below, nothing solid up to PERSON_HEIGHT.
- TestCityTraffic.cpp:51 `IsUnderVehicle(SCityVehicle*, x, y, iWider)`: a point inside a vehicle's box. Used from TestCityRoadside and TestCityDashing.
- TestCityTraffic.cpp:74 `DoVehiclesTouch(SCityVehicle*, SCityVehicle*)`: nine points of one under the other. Used from TestCityDashing.
- TestCityTraffic.cpp:103 `IsSlipLane(CCityTraffic*, uint16)`.
- TestCityPassing.cpp:45 `STestPassing`, :56 `SPassingRun`, :72 `IsOnTheWay(CCityWalkers*, uint16)`: walking, seen, and away from both ends; :92 `RunPassing`: everybody starts at once, ticked until all are there; :157 `FindStreet`: next straight pavement two wide.
- TestCityRoadside.cpp:50 `STestRoadside`, :61 `SRoadsideRun`, :78 `IsUnderAny(CCityTraffic*, SInt32Vec3)`: any vehicle over a place; :100 `IsWellOut(CFootPaths*, SInt32Vec3)`; :112 `RunRoadside`; :165 `FindRoadside`: next pavement with a road beside it; :199 `HasLaneAhead(CCityTraffic*, SCityVehicle*)`; :429 `WatchRoads(CCityMaker*, int32 iMinute)`: a simulation warmed up and watched for people in the road.
- TestCityRides.cpp:40 `STestRides`, :57 `GetWalkCell(SInt32Vec3)`: WALK_UNITS to game cell; :171 `CountAboard`; :190 `StartRiders`; :384 `IsStoodOn(CCityGrid*, SInt32Vec3)`: feet on something within -3..+1 fine cells and nothing from 3 up to PERSON_HEIGHT (compare TestBuildingBuilder.cpp:151 `CanStand`).
- TestCityRoutes.cpp:31 `STestRoutes`, :46 `CountBreaks(CArrayTemplate<SRouteLeg>*, SPlace, SPlace)`: legs that don't join.
- TestCityLayers.cpp:42 `FindSquare(CCityLayers*, CCityLayout*, uint8 uiLayer, bool bMost)`: the square with most or least of a layer; :73 `IsNearUse(CCityLayout*, SInt32Vec2, ELotUse)`; :396 `CountLitRooms(CCityMaker*, int32 iMinute)`: makes a simulation at a minute and counts lit home rooms.
- TestIndoorWays.cpp:53 `FindInRoom(CCityMaker*, CRoomFloor*, size uiRoom, SPlace*)`: somewhere to stand by a room's middle.
- TestCityRooms.cpp:34 `SRoomWalk`, :51 `WalkTo`, :76 `WalkOn`, :136 `CountUnreached(CCityLayout*, CBuildingBuilder*, CCityRooms*, size uiLot)`: flood through one lot's rooms from its doors.
- TestCityRooms.cpp:241-247 / 329-334 (inline in `TestCityRoomsOfCity`): layout by `MakeTestCity`, pattern table, grid, `CStreetBuilder` Init + Build, rooms, `CBuildingBuilder` Init; killed in reverse. Likely again in TestBuildingBuilder / TestStreetBuilder.
- TestCityLines.cpp, TestServiceParking.cpp: no helpers of their own.

## Clean

- TestCityLines.cpp: nothing but the `MakeTestCity` declaration and the `TestTrains` name (findings 8, 15).
- TestCityRooms.cpp: nothing but the declaration and the small items in finding 15.
- TestCityRoutes.cpp: only its share of findings 7, 11 and 13; its asserts say what its comments say.
- TestCityTraffic.cpp, TestCityLayers.cpp: tests sound; only the duplication and naming above.
