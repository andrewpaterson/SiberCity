# Area I: the tests (TestSiberCityLib, 57 files)

Every `.cpp` in `/home/andrew/Codaphela/SiberCity/Tests/TestSiberCityLib/TestSiberCityLib` was read from top to
bottom: the 17 behaviour suites and the runner by me, the other 39 by three forks of this review, a share each. Their
fuller notes (every helper of every file with a line on what it does, and the lesser items left out here) are beside
this file: `I-part-B.md` (walkers, traffic, routes, rooms), `I-part-C.md` (builders), `I-part-D.md` (pictures, file).
The claims that head this report were checked again against the library before they were written down.

**Line numbers.** Another session was applying the analyser's mechanical fixes while we read (uncommitted: an
`#include` added to TestOutdoors.cpp, TestStreetFittings.cpp, TestPropGroups.cpp, TestPeoplePictures.cpp and
TestSiberCityLib.cpp; one removed from TestCityPeopleFile.cpp and TestGroundSlabs.cpp; `GetGuideColour`, 14 lines,
removed from TestPictures.cpp). Numbers for TestCityPeopleFile.cpp and TestSiberCityLib.cpp below are from before
that (one off now). The quoted code is what to search for.

**In general.** No leak was found in any of the 57 files: every `Init` has its `Kill`, in mirrored order, and no test
function returns early. No suite needs another suite to have run: each passes when named alone, but for one folder
that is never emptied (finding 7). There is **no shared test helper file**: no `.h` exists in the test project, and
that is behind much of the duplication. "Keeps behaviour" for a test means the city, the simulation and every
asserted number stay as they are; "may change the result" means a new or stronger assert that could fail.

Counts: 10 problems, 14 duplications, 7 smells and elegance; then what is mirrored on purpose, untested library
behaviour, and the analyser table.

---

## Problems

### 1. TestCityPassing.cpp:285 `TestPassingInStreet`: the squeeze count asserted is only the last street's
Kind: an assert that checks less than it says. Certain. May change the result (a stronger assert).

```
	AssertTrue(iStreets > 3);
	AssertInt(0, (int32)psCity->cWalkers.GetPassing()->NumSqueezes());
```
`RunPassing` (line 92) calls `pcWalkers->Make(...)` on every run, and `CCityWalkers::Make` (CityWalkers.cpp:169-170)
is `Kill(); Init();`, which runs `CCityPassing::Init` and sets `muiSqueezes = 0` (CityPassing.cpp:179). So after the
loop the count is that of the last `RunPassing(psCity, asFrom, asTo, 2, &sBoth)` alone: one street of up to twelve.
Add `int32 iSqueezes` to `SPassingRun`, fill it at the end of `RunPassing`, and assert it inside the loop beside
`AssertInt(0, sBoth.iHeadOn)`.

### 2. TestSiberCityLib.cpp:172-183 `main`: a suite name that matches nothing runs nothing and passes
Kind: problem in the runner. Certain. Changes the runner's result for a wrong name only.

```
		bRun = argc == 1;
		for (i = 1; i < argc; i++)
		{
			bRun = bRun || (strcmp(argv[i], gasSuites[ui].szName) == 0);
		}
```
`TestSiberCityLib TestCityLayuot` runs no suite, and `TestTotalStatistics()` (TestLib/AssertStatistics.cpp:302)
returns the failures counted, which is 0. A misspelt name, or a suite that was renamed in the table, reads as a pass
to a person and to a script. Go over the arguments first: for each that names no suite, log it and return non-zero.

### 3. TestCityPassing.cpp:446, 483, 491 `TestCityMeetings`: `iFedUp` is the guard that was never asserted (analyser: UnusedLocal)
Kind: an assert that can pass on nothing. Likely. May change the result.

```
			iFedUp += psMood->bJam ? 1 : 0;
			iBack += (psMood->bJam && pcWalkers->IsWalking(uiWho) && pcWalkers->Get(uiWho)->sGoal.Is(psMood->sGoal) && ...) ? 1 : 0;
	...
	AssertInt(0, iBack);
```
`iBack` only counts people whose `bJam` is set, so "nobody who has given up on a way goes back to it" holds for
nobody if nobody ever gives up. `iFedUp` counts exactly that and is never read. **Do not remove it as the analyser
says**: add `AssertTrue(iFedUp > 0);` before `AssertInt(0, iBack);`.

### 4. TestServiceParking.cpp:49, 78 `TestServiceVehicles`: `iStreet` counted and dropped; the kerb branch checks almost nothing (analyser: UnusedLocal)
Kind: the comment says more than is checked. Certain. May change the result.

```
			if (uiLot == CITY_NONE)
			{
				iStreet++;
				iWrong += (uiKind != VK_RubbishTruck) ? 0 : 1;
				continue;
			}
```
The banner says "The police's cars are at police stations and nowhere else". Police cars and ambulances are also
parked at the kerb (`CStreetBuilder::GetParkedKind`, StreetBuilder.cpp:326), and for those the test checks only that
they are not rubbish trucks: not that the lot beside them is the right one, nor that there are any. Either
`AssertTrue(iStreet > 0)` and check the lot behind the pavement, or remove `iStreet` and say "in a lot only where
it's the right one's".

### 5. Eight banner comments that promise a check the test does not make
Kind: comment says one thing, the test checks another. Keeps behaviour (reword) or adds asserts.

- TestCityHomes.cpp:493 `TestCityBehaviourAtHome` (certain): `// People made in a city, and saved and read back, who
  then go on as those who weren't.` Nothing is saved or read here; that is `TestPeopleSaved` in TestCityPeopleFile.cpp
  now. The test is "those at home are seen there, each has something said of them, and at night ...".
- TestStreetFittings.cpp:70 `TestStreetsFitted` (certain): `// barrier at each end of the hole.` Nothing looks at
  the ends, and it is not what the library does: four of the six rows of `aauiWorks` in `CStreetFittings::DigAt`
  end in cones. Say "a barrier or cones", or check each run of `IsRoadWork` props.
- TestIndoorWays.cpp:74 `TestIndoorWaysHomes` (certain): `// ... in lines that go through nothing.` Nothing looks at
  what a line goes through, and it is every room with a door, not every room.
- TestCityPlanner.cpp:280 `TestCityPlannerDistricts` (certain): `// ... nothing dense is often beside them`: only
  the count of industrial areas is asserted.
- TestOutdoors.cpp:142 `TestOutdoorThings` (certain): `//A street has one kind of lamp, and the city all of them.`
  Only the second half is asserted.
- TestFacades.cpp:546 `TestPaletteChosen` (certain): "all chosen are used, no two are the same, and none is far from
  one": red and green are checked to be one of the sixteen steps, blue is not, and no distance is measured.
- TestBuildingBuilder.cpp:1032 `TestCellsHaveBars` (likely): "with its door in them, and they're seen through":
  the test counts `FK_CellBars` fine cells at one height; no door and no class of the bars is looked at.
- TestCityPeopleFile.cpp:284 `TestPeopleSaved` (likely): "they get where they're going ... nothing of theirs is
  lost": after the read-back only the minute of the day and the number who are hungry are asserted.

### 6. Code that is set up and never asserted
Kind: assertion-free test code. Certain that nothing is asserted; the asserts proposed were not run.

- TestFacades.cpp:100 `TestFacadeWalls`: `SavePlacesPicture(FACADE_SHEET_SIZE - 1, FACADE_SHEET_SIZE, "Facades",
  gasBuildingStyles[1].szName);` saves a sheet one pixel narrow so that it is refused, and then only style 0 is
  asked about. `TestPaintedInsides` shows the form: assert that style 1's wall is not found.
- TestVehicleColours.cpp:180 `TestVehicleColoursSign`: `//At a picture's edge there's only some of it.` then
  `DrawTaxiSign(&cAlongX, sFoot, 1.0f, 0.0f);` and the Kills. Keep `NumDrawn()` from before and assert that it grew
  by less than a whole sign.
- TestCityFile.cpp:368-381 `TestCityFileBroken`, the second loop (400 random bytes in the props' tables): unlike the
  first (`AssertTrue(uiRefused > 150)`) it counts and asserts nothing; it can fail only by crashing.
- TestCityRides.cpp:513-517 `TestOnFoot`: `for (ui = 0; ui < asRoute.NumElements(); ui++) { AssertInt(RL_Street,
  asRoute.Get(ui)->uiKind); }` passes on a route of no legs: add `AssertTrue(asRoute.NumElements() > 0)`.
  TestCityRoadside.cpp:408 `TestCuttingAcross`: `AssertTrue(sRun.iThere >= sKept.iThere);` with one walker is true
  whenever the one who keeps to the crossing never arrives: `AssertInt(1, ...)` each, if both are meant to.

### 7. Tests that need an earlier test of their suite, or what an earlier run left in Output
Kind: order dependence. Certain but for the last. Keeps behaviour.

- TestCityFile.cpp:217 `TestCityFileProps` does `AssertTrue(cFile.Load(TEST_CITY_FILE));` on the file that
  `TestCityFileReadBack` (line 91) wrote. Swap the two calls and it fails. Write and load once in `TestCityFile()`
  and hand both the `CCityFile*`.
- TestCityMap.cpp:255 `TestCityMapSheet` and TestPropPictures.cpp:289 `TestPropsDrawn` save into a folder that an
  earlier test of the suite emptied and made (TestCityMap.cpp:48-49 inside `TestCityMapPictures`;
  TestPropPictures.cpp:135-136 inside `TestPropSheets`). `RemoveDir` / `TouchDir` belong in the suite function, as
  TestPictures.cpp and TestCityFile.cpp have them.
- TestFacades.cpp: every test saves sheets into `TEST_FACADE_PICTURES` and `cFacades.Init(TEST_FACADE_PICTURES)`
  then loads all that the tests before it left too. `AssertSize(1, cFacades.NumGrounds())` (line 323) and
  `AssertSize(1, cFacades.NumInsides())` (381) hold only because no earlier test saved a ground or an inside; only
  `TestPaintedFans` (661) empties the folder, half way down. Empty it at the start of each test.
- TestServiceParking.cpp:148 `TestServiceProps` (likely): `cFileUtil.TouchDir("Output" _FS_ "Parked" _FS_
  "Vehicles");` with no `RemoveDir`, and its last assert, `AssertFalse(cPictures.Get(cPictures.Find(PR_PoliceCarNose,
  CS_East))->bFinished);`, holds only while no `police car.png` lies there from an earlier run. `TestVehicleTurns`
  (TestCityTraffic.cpp:389) removes its folder first. The literal is written three times (148, 159, 161): one
  `#define TEST_PARKED_PICTURES`.
- TestCityRoadside.cpp: its four tests all tick the one `psCity->cTraffic`, so each one's counts depend on those
  before it. Fine as one suite; say so in a line in `TestCityRoadside()`.

### 8. TestCityTrouble.cpp:106, 131 `CheckEscorts`, `CheckChases`: what's kept of a case is kept by its place in an array that the library shifts
Kind: wrong bookkeeping in a test. Certain of the mechanism, likely that it has no effect on today's numbers. May
change the result.

```
		psCase = pcPeople->GetCase(ui);
		...
		pabThere[ui] = pabThere[ui] || bNear;
		...
		pauiLate[ui] = (IsArrestTask(psDoing->sWant.uiTask) || bBusy) ? (uint16)0 : (uint16)(pauiLate[ui] + 1);
```
`abThere[CASES_MOST]` and `auiLate[CASES_MOST]` (TestCityThefts, lines 182-184) are indexed by the case's number
in `masCases`, but a case that is over is taken out with `masCases.RemoveAt(ui)` (ProceduralLib/PersonTrouble.cpp:580,
606), which moves every later case down one. A case then takes over its neighbour's "has been there" flag and "late"
count; and `CheckChases` never clears a slot whose case is not `CS_Sent`. The asserts are thresholds
(`iNear >= iBeside * 95 / 100`, `uiLatest <= CHASE_LATEST`), so this shows as a rare false failure or a few ticks
miscounted, not a false pass. Key both by the person (`psCase->uiWho`), which doesn't move.

### 9. TestOutdoors.cpp:39 `TestPlantHealth`: a `COpenGround` that is never Init'd
Kind: works by accident. Certain. Keeps behaviour.

```
	COpenGround	cOpen;
	...
		aiHealths[cOpen.GetHealthIn(iAir)]++;
```
`cOpen` has no `Init` and no `Kill`. It works because `COpenGround::GetHealthIn` (OpenGround.cpp:210) reads only the
file's `gaiHealths` table. Make `GetHealthIn` `static` in OpenGround.h and call `COpenGround::GetHealthIn(iAir)`.

### 10. TestPeoplePictures.cpp:483, 607-636 `FindPaintingNamed`, `TestPersonPaintings`: a painting that isn't found indexes off the end of the table
Kind: unchecked index (and a block written ten times). Certain. Keeps behaviour.

```
	GetPaintingFileName(&szFileName, TEST_PEOPLE_PICTURES, uiPunk);
	AssertTrue(cSheet.Save(szFileName.Text()));
	szFileName.Kill();
```
repeated for `uiGuard`, `uiMedic`, `uiHead`, `uiIndoors`, `uiOutdoors`, `uiSuit`, `uiMesh`, `uiTowel`, `uiBare`.
`FindPaintingNamed` returns `PAINTING_NONE` (0xff) for a name that isn't there, and `GetPaintingFileName` indexes
`gasPersonPaintings[uiPainting]` (61 entries) with it. A renamed painting is a read off the end, not a failed test.
`static uint8 SavePaintingNamed(CColourPicture* pcSheet, const char* szName)` (find, assert found, save, return the
index) makes each one line and closes the hole.

---

## Duplication

### 11. No shared test header: eight helpers travel by hand-written prototype
Kind: duplication (the analyser's seven RedundantDeclaration notes, and one it missed). Certain. Keeps behaviour.

| Helper | Defined | Prototype written again in |
|---|---|---|
| `MakeTestCity(CCityLayout*, uint32)` | TestCityPlanner.cpp:33 | TestBuildingBuilder.cpp:34, TestCityLines.cpp:37, TestCityMap.cpp:31, TestCityRooms.cpp:27, TestGroundMaker.cpp:29, TestPictures.cpp:31, TestStreetBuilder.cpp:31 |
| `FillTestGround(CCityGrid*, CPatternTable*)` | TestProps.cpp:87 | TestPropGroups.cpp:33, TestPropPictures.cpp:33 |
| `DrawExpectedArea(...)`, `CountDifferentPixels(Ptr<CImage>, CBoardPicture*)` | TestCityArea.cpp:38, 101 | TestGroundSlabs.cpp:35-36, TestPropPictures.cpp:34-35 |
| `KeepColours(...)`, `CountChangedColours(...)` | TestCitySimulation.cpp:396, 422 | TestAreaChanges.cpp:30-31, TestCityTraffic.cpp:41-42 |
| `IsUnderVehicle(...)`, `DoVehiclesTouch(...)` | TestCityTraffic.cpp:51, 74 | TestCityRoadside.cpp:47, TestCityDashing.cpp:37-38 |

A changed signature compiles in the user and fails only at the link. Make one pair, `TestCityHelpers.h` /
`TestCityHelpers.cpp`, in the test project (added to TestSiberCityLib.vcxproj, which the CMake build reads); move
these eight there and include it. It is also the home of the helpers proposed in findings 12, 13, 15 to 20. With it
the older files' helpers and sub-tests can be `static` like the newer files' (TestCitySimulation.cpp,
TestCityTraffic.cpp, TestCityLines.cpp, TestCityHomes.cpp:579-710, TestCityRecords.cpp are not). While there:
`FillTestGround`'s second parameter is always the table the grid was Init'd with: use `pcGrid->GetPatterns()`
(CityGrid.h:67) and drop it; give `MakeTestCity` the size (`int32 iWidth = CITY_CELLS_IN_KILOMETRE, int32 iDepth =
CITY_CELLS_IN_KILOMETRE`) and TestCityPlanner.cpp:368-371 becomes one call.

### 12. The made city's parts (maker, paths, ways, routes, homes) are built up by hand in eleven places
Kind: duplication, with one difference that is a decision. Certain. Keeps behaviour if each keeps its extras.

| Where (build-up / Kills) | Holds | Differs |
|---|---|---|
| TestCityPassing.cpp:45 `STestPassing`, 508-517 / 526-531 | maker, paths, ways, routes, walkers | `Make(4, 128, 96)`; walkers made per run |
| TestCityRoadside.cpp:50 `STestRoadside`, 511-522 / 530-536 | the same + traffic | `Make(2, 384, 384)` |
| TestCityRoutes.cpp:31 `STestRoutes`, 341-349 / 356-359 | maker, paths, ways, routes | `cPaths.DropCutOff()` before the ways |
| TestCityTrouble.cpp:362-369 / 399-402 `TestCityRunning` | paths, ways, routes, walkers on a given maker | |
| TestCityPeopleFile.cpp:392-401 / 434-438 | maker, paths, ways, routes, homes | fills an `SCityParts` |
| TestCityHomes.cpp:763-770 / 782-785, TestCityShops.cpp:316-323 / 329-332, TestCityWork.cpp:391-398 / 404-407 | maker, paths, ways, homes | the same eight lines three times, all `Make(2, 192, 160)` |
| TestIndoorWays.cpp:101-107 / 152-155; TestServiceParking.cpp:53-56; TestStreetFittings.cpp:95-97; TestCitySimulation.cpp:113-116, 184-187, 604-608 | maker + paths (+ ways) | |

One fixture in the shared file replaces the build-up and the mirrored Kills of all of them:
```
struct STestCity { CCityMaker cMaker; CFootPaths cPaths; CIndoorWays cWays; CCityRoutes cRoutes; CCityHomes cHomes; };
void InitTestCity(STestCity* psCity, uint32 uiSeed, int32 iWidth, int32 iDepth, bool bHomes = false);
void KillTestCity(STestCity* psCity);
```
Passing and Roadside keep their walkers and traffic beside it. There is a second style of the same fixture: a
simulation of a few people made only to borrow its parts (`OPMalloc<CCitySimulation>(pcMaker, 12 * 60, 10)` at
TestCityOutdoors.cpp:67, `..., 200)` at TestCityOnlookers.cpp:68, `..., 100)` at TestCityStanding.cpp:57).
`CCitySimulation::Init` (CitySimulation.cpp:48-51) makes paths, ways and homes with the very calls the hand-built
copies use, so TestCityWork, TestCityShops and TestCityHomes, which make a simulation anyway, build these twice.

**The difference worth a decision** (likely; changes behaviour): the simulation always calls `mcPaths.DropCutOff()`
(CitySimulation.cpp:48); of the hand-built fixtures only TestCityRoutes does. Passing, Roadside, Rides, IndoorWays,
Homes, Shops, Work, PeopleFile and `TestFootPathsWays` run on paths the program never has (shut-in yards still
walkable). A shared Init that dropped them would probably move asserted counts: try it as a change of its own.

### 13. The layout / table / grid / streets / ground / buildings build-up, by hand nine times in the builder suites
Kind: duplication. Certain. Keeps behaviour.

TestBuildingBuilder.cpp:85-88 / 138-141 (TestBuildingTiers), 216-220 / 227-230 (TestBuildingStair), 645-648 /
702-705 (TestBuildingSteps), 298-304 / 392-396 (TestBuildingsOfCity), 962-968 / 1022-1026 (TestBuildingLooks),
479-489 / 529-534 (TestDoorsOnHills); TestGroundMaker.cpp:112-117 / 190-194; TestStreetBuilder.cpp:68-71 / 126-129,
149-153 / 182-185; and again at TestCityRooms.cpp:241-247 / 329-334. **None can become `CCityMaker::Make`**:
`CCityMaker::Build` (CityMaker.cpp:163) kills its street builder, ground maker and building builder before it
returns, and these tests read exactly those. A fixture in the shared file:
```
struct STestBuilt { CCityLayout cLayout; CPatternTable cTable; CCityGrid cGrid; CStreetBuilder cStreets; CBuildingBuilder cBuilder; };
void InitTestBuilt(STestBuilt* psBuilt);	//After cLayout is made: the table, a grid of the layout's size, both builders Init'd (planned, nothing built).
void KillTestBuilt(STestBuilt* psBuilt);
```
Callers then say only what differs (`cStreets.Build()`, `cBuilder.Build()`, the ground).

### 14. The same city made again and again inside one suite, and some of it never read
Kind: duplication and run time. Certain that the cities are the same; likely that sharing is safe (the tests only
read them). Keeps behaviour.

- TestCitySimulation.cpp:113, 184, 254, 354, 604: `cMaker.Make(4, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40)` five times,
  the paths three. Make both once in `TestCitySimulation()` and pass them, as TestCityTraffic and TestCityLayers do.
- TestRoomFurnisher.cpp:306, 429, 525, 632: `cMaker.Make(2, 128, 96); cFloor.Init(...)` four times.
  `CRoomFloor::Put` writes only the floor's own arrays.
- TestBuildingBuilder.cpp:862 `cMaker.Make(1)` and :1048 `cMaker.Make(1, 576, 576)` are one city (the second spells
  out the defaults): the dearest fixture there is, made twice. The three seed-3 tests (Steps, BuildingsOfCity,
  Looks) plan the same 576 by 576 city three times and build it twice.
- TestBuildingBuilder.cpp:940 `TestBuildingLooks` builds the whole city's streets and buildings
  (`cStreets.Build(); ... cBuilder.Build();`) and then reads only what `CBuildingBuilder::Init` planned (`IsBuilt`,
  `GetUnit(...)->uiLook`, `GetStoreys`, `GetFeatures`); `cGrid` is not read after. Both `Build` calls can go, as
  TestBuildingSteps does without them. The same in `TestBuildingKinds` (:544): `MakeKinds(1)` builds everything,
  then a second `cBuilder.Init` plans it again and only that is read.
- TestPictureScreen.cpp:51, 119 (`Make(4, 96, 96, 40)` twice); TestAreaChanges.cpp:93, 137, 265 (three picture
  stores of the one `Make(1)` city, each drawing every picture); TestCityMap.cpp:51, 109, 192 (`MakeTestCity(&cLayout,
  1)` three times).

Across suites `Make(2, 192, 160)` is made thirteen times (Habits, Homes, Invites, Onlookers, Outdoors, PeopleFile,
Shops, Talk, Together, Trouble, Work, IndoorWays, RoomFurnisher:235). That is not worth sharing: a suite can be run
alone by name, so each makes its own.

### 15. "An array with an entry for each person, all set to a start value" is a loop in fifteen places; nine newer ones say it in two lines
Kind: duplication; a BaseLib call passed by (this covers the analyser's CheckPosts / CheckYoung). Certain. Keeps
behaviour.

```
	auiShifts.Init();
	uiNone = 0;
	for (uiSpot = 0; uiSpot < pcHomes->NumSpots(); uiSpot++)
	{
		auiShifts.Add(&uiNone);
	}
```
TestCityWork.cpp:188-193 (CheckPosts) and 246-251 (CheckYoung), TestCityShops.cpp:175-180, TestCityRecords.cpp:112-115,
TestCityTraffic.cpp:234-236, TestCityDashing.cpp:76-80, TestCityMeals.cpp:108-113, TestCityPods.cpp:69-74,
TestCityTalk.cpp:75-80, TestCityInvites.cpp:77-85, TestCityOutdoors.cpp:150-155, TestCityOnlookers.cpp:171-182,
TestCityStanding.cpp:176-185, TestCityTogether.cpp:74-87, TestCityLettingOut.cpp:118-126, TestCityHabits.cpp:200-207:
about 25 arrays, each with a spare local that exists only to be pointed at (`uiNo`, `uiNone`, `bNo`, `iNone`,
`sNone`, and in TestCityStanding.cpp:180 `uiNow`, which is then the loop's working variable). Where the value is
nought (all but five) it is what TestCityHomes.cpp:234-236 already writes:
```
	auiTaken.Init();
	auiTaken.AddNum(pcHomes->NumSpots());
	auiTaken.Zero();
```
For the five that start as something else (`BEHAVIOUR_NONE` in Invites, Outdoors, Together; a struct in Habits and
LettingOut) one template in the shared header: `template<class M> void InitFilled(CArrayTemplate<M>* pa, size uiNum,
M tValue)`. The spare locals go.

### 16. Minutes and ticks: two constants and a bare 20 for one number, and the minute loop written out
Kind: two names for one number; duplication. Certain. Keeps behaviour.

`TICKS_IN_MINUTE` (ProceduralLib/BehaviourStepper.h:27) and `SIMULATION_TICKS_IN_MINUTE` (CitySimulation.h:36) are
both 20, nothing ties them, and the library itself uses both (CityBehaviour.cpp:1226, CitySimulation.cpp:183). The
tests use whichever: the second in twelve files, the first in TestCityShops.cpp:253, TestCityWork.cpp:367,
TestCityPassing.cpp:464, **both in TestCityTrouble.cpp** (32, 207 and 282), and neither in TestCityPeopleFile.cpp:301,
350 (`for (i = 0; i < 20 * 30 + 7; i++)`, `i < 20 * 60 * 10`) and TestCityLayers.cpp:329 (`i < 20 * 40`). Define one
from the other in the library and use one name in the tests.
```
		for (iTick = 0; iTick < SIMULATION_TICKS_IN_MINUTE; iTick++)
		{
			pSimulation->Tick();
		}
```
is at TestCityPods.cpp:83, TestCityMeals.cpp:118, TestCityOutdoors.cpp:167, TestCityInvites.cpp:100,
TestCityShops.cpp:253, TestCityTrouble.cpp:282, TestCityWork.cpp:367, TestCityLayers.cpp:329,
TestCityRoadside.cpp:450: `void TickMinutes(CCitySimulation* pcSimulation, int32 iMinutes)` in the shared file.

### 17. "Watch the whole city" is spelt five ways
Kind: duplication; one of them a likely slip. Certain. Keeps behaviour for the seven that are the same line.

```
	pcPeople->SetShown(SInt32Vec2(pcMaker->mcLayout.GetWidth() / 2, pcMaker->mcLayout.GetDepth() / 2), pcMaker->mcLayout.GetWidth());
```
TestCityPods.cpp:66, TestCityTalk.cpp:74, TestCityHabits.cpp:199, TestCityOnlookers.cpp:170, TestCityStanding.cpp:175,
TestCityTogether.cpp:73, TestCityLettingOut.cpp:117. Elsewhere: `SetShown(sMiddle, 10000)` from (0, 0)
(TestCityHomes.cpp:465), `SetShown(SInt32Vec2(64, 48), 100)` (TestCityPassing.cpp:454: half of `TEST_WIDTH` and
`TEST_DEPTH`, as numbers), `SetShown(SInt32Vec2(ROADSIDE_SIZE / 2, ROADSIDE_SIZE / 2), 2 * ROADSIDE_SIZE)`
(TestCityRoadside.cpp:452, 457). One `void ShowWholeCity(CCityBehaviour* pcPeople, CCityMaker* pcMaker)`.
Two things in it:
- TestCityLettingOut.cpp:117 calls `pcWalkers->SetShown(...)`, the walkers' own, where the other six call the
  behaviour's, which also runs `FindLying(); FindGoing();` (CityBehaviour.cpp:1256). A guess that it is a slip; the
  test only reads walkers, and its asserts are thresholds (`iIntoLift > 300`), so mending it may move the counts.
- `WatchRoads` (TestCityRoadside.cpp:452, 457) calls it on every tick of both loops. `CCityWalkers::SetShown`
  (CityWalkers.cpp:236) does nothing when the place is the same: once before the loops is the same run.

### 18. Vehicles: "is one on this place" three times, "do any two touch" twice, one distance under three names
Kind: duplication; a parameter nobody varies. Certain. Keeps behaviour.

- `IsUnderAny(CCityTraffic*, SInt32Vec3)` (TestCityRoadside.cpp:78) is the loop written inline at
  TestCityTraffic.cpp:292-296 and TestCityDashing.cpp:110-115. Both sums are asserted to be 0, so
  `iOnPeople += IsUnderAny(pcTraffic, psWalker->sPlace) ? 1 : 0;` serves.
- The pair loop "near each other, on one level, and `DoVehiclesTouch` either way" is TestCityTraffic.cpp:273-280 and
  TestCityDashing.cpp:130-140: one `int32 CountTouching(CCityTraffic* pcTraffic)`.
- "As far over a road is another, on a bridge": `TEST_ANOTHER_ROAD` (TestCityTraffic.cpp:37), `DASHING_ANOTHER_ROAD`
  (TestCityDashing.cpp:34) and a bare `12 * WALK_UNITS` (TestCityRoadside.cpp:86). Likewise `VEHICLE_TOP 14`
  (TestOutdoors.cpp) and `TEST_CLEARANCE 14` (TestCityLines.cpp:34) are one fact ("the highest vehicle is 12").
- `IsUnderVehicle(psVehicle, x, y, iWider)`: all five callers pass 0 for `iWider`. Drop it.
- TestCityRoadside.cpp:244-257 and 294-307 (`TestTicksUntilBy`, `TestStopsForPeople`) pick their vehicle with the
  same seven lines; fold them into `HasLaneAhead` as `static bool FindPlaceAhead(CCityTraffic*, SCityVehicle*,
  SInt32Vec2* psAhead, SInt32Vec2* psStep)`, and name its `10 * TRAFFIC_CELL` and `14 * TRAFFIC_CELL`.

### 19. "The bigger of how far apart two are, each way" sixteen times, six of them one check: nobody jumps
Kind: duplication. Certain. Keeps behaviour.

```
				iJumps += (Greater(abs(psWalker->sPlace.x - asWas.Get(uiWho)->x), abs(psWalker->sPlace.y - asWas.Get(uiWho)->y)) > TOGETHER_JUMP) ? 1 : 0;
```
"They never jump" is at TestCityPassing.cpp:132-133, TestCityRides.cpp:258 and 470, TestCityRoutes.cpp:166,
TestCityRoadside.cpp:153, TestCityTogether.cpp:126, TestCityStanding.cpp:200 and, per axis, TestCitySimulation.cpp:292;
the same measure for other ends at TestCityPassing.cpp:82-83, 237-238, 406, 417, TestCityTogether.cpp:122,
TestCityStanding.cpp:85, TestCityLettingOut.cpp:146 (there with `Absolute`, elsewhere `abs`). The library has no such
function to call (`GetPassFar` in CityPassing.cpp is another measure, eight-sided), so one in the shared file:
`int32 GetFarEachWay(SInt32Vec3 sOne, SInt32Vec3 sOther)`.

### 20. Pictures: the plain compare six times, channels unpacked by hand about 25 times, a library call written out
Kind: duplication; library helpers passed by. Certain. Keeps behaviour.

- Two pictures of one class compared pixel by pixel, a loop each time: TestPictures.cpp:119-122, 154-157;
  TestPictureScreen.cpp:74-81; TestPropPictures.cpp:219-225; and by `memcmp` over `GetRow(0)` at TestCityFile.cpp:179,
  265. `CPixelPicture` has no compare: `template<class M, uint32 CLEAR> int32 CountDifferentPixels(CPixelPicture<M,
  CLEAR>* pcFirst, CPixelPicture<M, CLEAR>* pcSecond)` in the shared header. Counting the pixels of one value is
  written three times more (TestCityArea.cpp:271-278, TestPeoplePictures.cpp:378-385, `CountPreview` in
  TestCitySimulation.cpp:510).
- `((sColour >> 16) & 0xff) == TEST_FACADE_BLUE`, `(int32)(sColour & 0xff)`, `(sColour >> 8) & 0xff` at
  TestFacades.cpp:134-148, 167-169, 286-291, 341-344, 410-413, 559, 689-690, 729; TestCityArea.cpp:118, 356, 360;
  TestPropPictures.cpp:200; TestPictureScreen.cpp:152. SupportLib has `Get8BitRedColour`, `Get8BitGreenColour`,
  `Get8BitBlueColour` (ColourARGB32.h:40-42), and TestVehicleColours.cpp:142-143 uses them. The marker blue is a bare
  `77` in TestPropPictures.cpp and `201` in TestPictureScreen.cpp.
- TestPictures.cpp:573-594, 628-630 `TestPictureStore` builds a finished picture's file name by hand three times
  (`szName.Append(_FS_ "Finished" _FS_)->AppendHexLower(cList.Get(3)->uiHash, 16); szName.Append(".png");`):
  `CPictureStore::SaveFinished(size uiPicture, CColourPicture* pcColours)` (PictureStore.h:129) is that.
  `SavePlacesPicture` (TestFacades.cpp:43) builds its name by hand where `GetPaintedFileName` (Facades.h:171) exists.
- Drawing the movers once and taking them away again (`KeepColours ... cMovers.Draw ... CountChangedColours ...
  cMovers.Erase ... AssertInt(0, CountChangedColours(...))`) is at TestCitySimulation.cpp:661-674, 691-696 and
  TestCityTraffic.cpp:544-553: `int32 CountDrawnMovers(CAreaMovers*, Ptr<CCityArea>, CCitySimulation*)`.
  `TestAreaWho`'s last parameter (TestCitySimulation.cpp:445) is the caller's already-killed array, Init'd and
  Killed inside: it is a local.

### 21. The city file: `LoadBytes` is `LoadPeopleBytes`, and `AssertSection` is written out eight times, four without the count
Kind: duplication, and a weaker copy. Certain. Keeps behaviour (adds four count asserts).

`bool LoadBytes(CCityFile*, uint8*, size)` (TestCityFile.cpp:279) and `static bool LoadPeopleBytes(CCityFile*,
CArrayTemplate<uint8>*)` (TestCityPeopleFile.cpp:200) are the same four statements. `AssertSection<M>`
(TestCityPeopleFile.cpp:48) asserts a section's item count, sector alignment and bytes; `TestCityFileReadBack`
(TestCityFile.cpp:144-155) does it by hand,
```
	AssertTrue(memcmp(pcMaker->mcRecords.GetLot(0), cFile.GetItems(CITY_SECTION_LOTS), pcMaker->mcRecords.NumLots() * sizeof(SCityLot)) == 0);
```
eight times, and for lots, nodes, edges and layers the file's `uiItems` is never compared with what was made. Move
both helpers to the shared file, with a pointer-and-count form of `AssertSection`.

### 22. "Can somebody stand here" and "how many of each prop" are each worked out several ways
Kind: duplication. Certain. Keeps behaviour only where the same rule is kept.

- Standing room, as the tests' own oracle: `CanStand` (TestBuildingBuilder.cpp:151: solid, and nothing for 8 above),
  the headroom loop inside `CanWalkIn` (:407, which after its two `while` loops is `!CanStand(pcGrid, x, y, iFeet -
  1)`), `IsStoodOn` (TestCityRides.cpp:384: something within -3..+1 and nothing from 3 up to `PERSON_HEIGHT`), and
  inline at TestCitySimulation.cpp:206-211. The 8 is `PERSON_HEIGHT` (FootPaths.h:29); the 16 in `iStorey * 16 +
  FLOOR_SURFACE_Z` (:195), `(iStorey + 1) * 16` (:339) and `GetStoreys(x, y) * 16` (:345) is `LEVELS_IN_STOREY *
  PATTERN_SIZE`, which :1060 of the same file writes out.
- "How many of each prop" (`int32 aiProps[PR_Max]`, memset, a walk of all game cells) is built at
  TestBuildingBuilder.cpp:755-765, TestStreetFittings.cpp:106-129 (the count in both arms of an `if`, 125 and 129)
  and TestOutdoors.cpp:116-123: `void CountProps(CCityGrid* pcGrid, int32* paiProps)`. "Not on a bridge over it"
  (`GetPropPlace(x, y, psProp).z < ...GetGroundHeight(x, y) + 2 * PATTERN_SIZE`) is at TestStreetFittings.cpp:139
  and TestOutdoors.cpp:128.
- A room's middle (`uiX * PATTERN_SIZE + uiWidth * PATTERN_SIZE / 2`) and somewhere to stand by it:
  `FindInRoom` (TestIndoorWays.cpp:53), TestCityRoutes.cpp:293-296 twice, TestCityPassing.cpp:347-353.
  The middle of a game cell, `x * PATTERN_SIZE + 4`, is written at TestBuildingBuilder.cpp:249, 365,
  TestCityLines.cpp:151, 158, TestCitySimulation.cpp:692, TestCityTrouble.cpp:377-378 (twice in two lines).

### 23. TestRoomFurnisher.cpp:408 `TestRoomFloorReach` and :498 `TestRoomFloorEverywhere` test nearly the same thing
Kind: duplication in one file. Certain for the copied check, likely for the merge. Keeps behaviour.

"All nine places free is CanStand" is at 449-455 (`iFree += cFloor.IsFree(sPlace) ? 1 : 0;` over `i < 9`) and
565-570 (`bAll = bAll && cFloor.IsFree(sNext);`), under two banners that say one sentence in other words. One
`static bool AreNineFree(CRoomFloor*, int32 x, int32 y)`, checked in one of the two.

### 24. TestCityLettingOut.cpp:137 and 156: the step a walker is at indoors, worked out twice in two loops
Kind: duplication in one function. Certain. Keeps behaviour.

```
			psStep = ((psWalker->uiLeg == WK_Indoors) && (psWalker->uiStep < psWalker->asIndoors.NumElements())) ? psWalker->asIndoors.Get(psWalker->uiStep) : NULL;
```
with `uiWho = pcWalkers->GetWalking(ui); psWalker = ...; psBefore = ...;` above it both times. A
`static SIndoorStep* GetIndoorStep(SCityWalker* psWalker)`.

---

## Smells and elegance

### 25. TestSiberCityLib.cpp:29-148: every suite is named three times
Kind: parallel lists kept in step by hand. Certain. Keeps behaviour.

A prototype (`void TestCityLayout(void);`) and a row (`{"TestCityLayout",	TestCityLayout},`) each, 54 of each.
A suite left out of the table compiles, links and never runs. One list says it once:
```
#define TEST_SUITES(SUITE) \
	SUITE(TestCityLayout) \
	SUITE(TestCityPlanner) \
	...
#define DECLARE_SUITE(Name)	void Name(void);
#define SUITE_ROW(Name)		{#Name, Name},
TEST_SUITES(DECLARE_SUITE)
static const STestSuite gasSuites[] = { TEST_SUITES(SUITE_ROW) };
```
(At the least `#define SUITE(Name) {#Name, Name}` takes the third naming away.) Finding 2 belongs with it.

### 26. `IsFree(uiWho) ? BEHAVIOUR_NONE : sWant.uiTask` says the same thing twice
Kind: elegance. Certain. Keeps behaviour.

```
			uiTask = pcSteps->IsFree(uiWho) ? (uint16)BEHAVIOUR_NONE : psDoing->sWant.uiTask;
```
TestCityOutdoors.cpp:175, TestCityInvites.cpp:107. `CStepQueue::IsFree` is `Get(uiWho)->sWant.uiTask ==
BEHAVIOUR_NONE` (ProceduralLib/BehaviourSteps.cpp:116), so this is `uiTask = psDoing->sWant.uiTask;`. The same in
TestCityInvites.cpp:137, `!pcSteps->IsFree(uiThem) && (pcSteps->Get(uiThem)->sWant.uiTask == PTA_KeepCompany)`: the
first half follows from the second. Also `pcSteps->GetStep(&*pcPeople, uiWho)` (TestCityMeals.cpp:127,
TestCityOutdoors.cpp:186) where `pcPeople` is already the pointer.

### 27. Sizes the test already has, written again as numbers
Kind: numbers kept in step by hand. Certain. Keeps behaviour.

- TestStreetFittings.cpp:96 `cMaker.Make(3, 256, 192);` then `for (y = 0; y < 192; y++)` / `x < 256`;
  TestGroundMaker.cpp:210 `Make(5, 192, 192, 0)` then `< 192`; TestPictureScreen.cpp:63-65 and
  TestGroundSlabs.cpp:195-197 (`y < 96`); TestServiceParking.cpp:61-63 (`256`); TestCityFile.cpp:115-116, 164-165
  (`(i * 37) % 256`, `(i * 53) % 192`); TestCityHomes.cpp:772 `TestMeasured(&cPaths, &cWays, 192, 160);` eight lines
  under `cMaker.Make(2, 192, 160);`. A smaller city would be read outside; a bigger one half checked and still green.
- `cGrid.Init(48, 32, &cTable)` (TestBuildingBuilder.cpp:87, 218) against `pcLayout->Init(48, 32)` in MakeTestLots;
  `cGrid.Init(64, 64, &cTable)` (TestStreetBuilder.cpp:70, 151) against MakeTestJunction.
- TestPictures.cpp:531 `abs(x - 288) + abs(y - 288)` (half of `CITY_CELLS_IN_KILOMETRE`); TestCitySimulation.cpp:461,
  463, 664 (`160`, `80`: the area's size); TestCityHomes.cpp:725 `for (uiTask = 0; uiTask < 256; uiTask++)`;
  TestCityPeopleFile.cpp:358 `< 30` (TestCityMeals.cpp's `MEALS_HUNGRY`).

Use `GetWidth()` / `GetDepth()` of the layout or grid, as the city-sized tests of the same files do.

### 28. Set-up in the wrong place, and tests in the wrong suite
Kind: smell. Certain for TestCityMap; likely for the rest. Keeps behaviour.

- TestCityMap.cpp:52-86, 267-294: `ObjectsInit()` and `ImageChannelDescriptorInit()` inside two tests, in brace
  blocks that exist only so the `Ptr`s die before `ObjectsKill`, with locals declared half way down. Every other
  picture suite does both once in its suite function.
- TestPropGroups.cpp:232 `TestTurningPictures` is a pictures test: the suite's `ObjectsInit();
  ImageChannelDescriptorInit();`, four includes and `TEST_TURNING_PICTURES` are there for it alone. It belongs with
  TestPropPictures. TestOutdoors.cpp:65 `TestPropDesigns` is about every prop, not the outdoors.
- TestOutdoors.cpp:295, 307 `ObjectsInit();` / `ObjectsKill();`: nothing in that suite uses an object (a guess that
  it is left over), and with TestCityPeopleFile it is one of two suites that validate on kill where the other 35
  that use objects pass `false`.

### 29. Variables and names doing a second job
Kind: smell. Certain. Keeps behaviour.

- TestCityLayers.cpp:206 `TestCrime`: `AssertTrue(GetCityMapChanges(CMC_LandValue, &cLayers) != uiTraffic);`
  compares the land value's count with the traffic's earlier one. It works because every layer but crime returns
  the same `muiHours` (CityLayers.cpp:565). Keep a `uiLandValue` and compare like with like.
- TestCityLayers.cpp:268-281 `TestSafety`: `iUnlit` (the least safety found) becomes a loop counter, `i` a safety
  level. :361-374 `TestLivedIn`: `uiPeople` is the population, then those waiting at stops.
- TestGroundMaker.cpp:185: `iHoles`, asserted, is reused for "the door is more than a step from the pavement".
  TestCityRecords.cpp:219: `uiWrong += pcMaker->mcRecords.GetLayer(CITY_LAYER_CRIME, x, y);` is "no crime yet", a
  third check with no comment, in the count of wrong lots.
- TestCityTraffic.cpp:177-184: `x` counts a junction's ways. TestCitySimulation.cpp:274: `asBefore.Get(uiWho)->z`
  holds 0, 1 or 2 for "not in the street, walking, running".
- TestCityHabits.cpp:283-294: the loop counter after the loop is the divisor and the scale of five asserts
  (`AssertTrue(iIdle > 2 * iTick);`). Name it (`iTicks = HABITS_MINUTES * SIMULATION_TICKS_IN_MINUTE`).
- Two functions named `TestTrains`: TestCityLines.cpp:261 `(CCityMaker*)` and TestCityRides.cpp:413
  `static (STestRides*)`. They link, as overloads. `TestRailwayTrains` / `TestTrainRides`.

### 30. TestCityFile.cpp:59 `AssertInt(PROP_LEVELS, PROP_CLASS_BLOCKS);` belongs in the library as a `static_assert`
Kind: elegance (the analyser's TautologicalAssert, which is false as worded). Certain. Keeps behaviour.

The two are separate constants (Props.h:28 and CityFormat.h:417) and this line is all that keeps them in step, at
test time. `static_assert(PROP_LEVELS == PROP_CLASS_BLOCKS, ...)` in CityFile.cpp, where both are seen and the code
relies on it, fails the build instead. BaseLib uses `static_assert` already.

### 31. Small things that say it more simply
Kind: elegance. Certain. Keeps behaviour.

- TestCityPlanner.cpp:260, 263: `iWithout += (eFrontRoad == CG_Max) ? 1 : 0;` then three lines on `iWithout -=
  ((eUse == LU_Yard) && (eFrontRoad == CG_Max)) ? 1 : 0;`: one line, `iWithout += ((psLot->eUse != LU_Yard) &&
  (psLot->eFrontRoad == CG_Max)) ? 1 : 0;`.
- `AssertBool(true, x)` for `AssertTrue(x)`: TestGroundMaker.cpp:119, 158, 159, 163, 172; TestBuildingBuilder.cpp:99,
  103, 386; TestRoomParts.cpp:80, 81, 125, 127.
- TestCityGrid.cpp:134-137: the loop `aiExpected[i / 96][(i / 6) % 16][i % 6] = 0;` is `memset(aiExpected, 0,
  sizeof(aiExpected));`. TestCityShops.cpp:43-46 and 242-245 likewise.
- TestGroundMaker.cpp:169, 172: `(i == 3) || (i == 6) || (i == 12) || (i == 9)` are `SLOPE_NORTH_WEST |
  SLOPE_NORTH_EAST` and its three turns (CityFormat.h:244). TestCityRecords.cpp:131 `(iSide + 2) & 3` is
  `GetOppositeSide` (BuildingBuilder.h:154); :205 and TestCityTrouble.cpp:214, 217 write `abs` and `Greater` out.
- TestBuildingBuilder.cpp:57-68 MakeTestLots: `pcLayout->GetLots()->Get(uiLot)->` eight times; take `psLot` once.
- TestStreetBuilder.cpp:221, 274: the folder `"Output" _FS_ "Streets"` twice; the other suites have one `#define`.
- TestCityPeopleFile.cpp:64 `TestPeopleReadBack(CCityMaker* pcMaker, ...)`: `pcMaker` is never used (analyser).
- TestCityShops.cpp:164 `CArrayTemplate<uint8> abKept`: a `uint8` array with a bool's prefix.

---

## Mirrored on purpose: not duplication

- `RunPassing` (TestCityPassing.cpp:92) and `RunRoadside` (TestCityRoadside.cpp:112): what they measure differs,
  and Roadside ticks traffic. Only their opening dozen lines are the same.
- `FindStreet` (TestCityPassing.cpp:157) and `FindRoadside` (TestCityRoadside.cpp:165): one wants a pavement two
  wide, the other a road right beside it and no crossing.
- `STestRides` (TestCityRides.cpp:40): its routes need the rides, which need traffic and railway first. It is
  `CCitySimulation::Init`'s build without homes and people.
- TestCityArea.cpp's four cities (143, 187, 249, 324) differ on purpose (relief, size, flat for the neon).
  TestStreetBuilder.cpp:239-271 `TestStreetSizes` keeps one table across three seeds on purpose.
- `CountWronglyReached` (TestRoomFurnisher.cpp:348) and `CountJoinedRoad` (TestCityPlanner.cpp:50): both flood
  fills, each the independent answer its test compares the library with.
- `CountDifferentPixels(Ptr<CImage>, CBoardPicture*)`, `KeepColours` / `CountChangedColours`, `GetBoardError`,
  `GetColourDistance`, `CheckSheet`: each compares something different.
- `IsRoadWork` (TestStreetFittings.cpp:59) and the test's own "is this face seen" (:133, the analyser's
  HelperBypassed): the test's own statement of what the library should do.

## Library behaviour that looks important and no test touches

- `CFootPaths::DropCutOff` (FootPaths.cpp:179): what it drops and the count it returns are asserted nowhere, and
  only TestCityRoutes even calls it, though every simulation runs on its result (finding 12).
- `CCityMaker::muiDoorsCutOff`, `muiRoomsCutOff`, `muiBanks`: no test names them. `TestDoorsOnHills` asserts
  `PutSteps() == 0` on a hand-built city with no rooms, open ground or banks; nothing asserts that the city
  `CCityMaker::Build` really makes leaves no door cut off.
- `CGroundFittings` (PutBanks, PutThings, PutEdges, PutLying) and `CLineFittings::FitAll`: no test names either.
- `CStreetFittings::DigAt`'s works: only "some trench, barrier and ladder hole exist" is asserted (finding 5).
- A second painted sheet of a style (`LoadSheet` with `iSheet > 0`), `DrawCliffSheet`, `GetWindowsAt` (Facades.h).
- `CCityRailway::GetWay`, `GetStation`, `FindStopped`, `GetRoom`, `Run`: only through the rides. `TestRiding` and
  `TestLettingOff` tick the traffic and not the railway (TestCityRides.cpp:242, 336), and tick traffic before the
  walkers where `CCitySimulation::Tick` ticks the walkers first: a question, not a finding.
- The other way round: `WriteNamedObjectFile` / `ReadNamedObjectFile` of a `CCityBehaviour` and the seven
  `gcObjects.AddConstructor<...>()` it needs (TestCityPeopleFile.cpp:325-331) are called by the test alone; neither
  the app nor MakeCity saves people that way, so the list of constructors lives only in a test.

## The analyser's findings in the test files

| Finding | Verdict |
|---|---|
| TestBuildingBuilder.cpp:630 UnusedLocal `psLot` (TestBuildingSteps) | **Worth doing**: remove the declaration and `psLot = cLayout.GetLots()->Get(uiLot);`; `Get` has no side effect. |
| TestServiceParking.cpp:49 UnusedLocal `iStreet` (TestServiceVehicles) | **Worth doing, but not as it says**: it marks a check that was never finished (finding 4). |
| TestCityPassing.cpp:446 UnusedLocal `iFedUp` (TestCityMeetings) | **Worth doing, by asserting it**, not by removing it (finding 3). |
| TestCityWork.cpp:189 / 247 DuplicatedCode, CheckPosts and CheckYoung share six statements | **Worth doing**, more simply than Extract Method: the six statements are `Init(); AddNum(n); Zero();`, as TestCityHomes.cpp:234 writes, and there are thirteen more like them (finding 15). |
| TestPictures.cpp:39 DuplicatedCode `GetGuideColour` = `GetBrightColour` (Guide.cpp:216) | **Worth doing, and done** in the working tree while we read: the test's copy is gone and the library's is declared in Guide.h. The copy was no independent oracle (the same formula word for word); the tests' oracle is the percentages they pass. |
| RedundantDeclaration ×7: `MakeTestCity` (7 files), `FillTestGround`, `DrawExpectedArea`, `CountDifferentPixels`, `KeepColours`, `CountChangedColours`, `IsUnderVehicle` | **Worth doing**: one test header (finding 11). It missed `DoVehiclesTouch` (TestCityDashing.cpp:38). |
| TestCityFile.cpp:59 TautologicalAssert `AssertInt(PROP_LEVELS, PROP_CLASS_BLOCKS)` | **False** as worded (two separate constants); better as a `static_assert` in the library (finding 30). |
| TestCityPeopleFile.cpp:64 UnusedParameter `pcMaker` (TestPeopleReadBack) | **Worth doing** (finding 31). |
| TestCityPeopleFile.cpp:24, TestGroundSlabs.cpp:22 IncludeHygiene | **Worth doing**; both already removed in the working tree. |
| TestBuildingBuilder.cpp:151 DataClump `pcGrid, x, y` (CanStand, IsHeldUp, IsInLine) | **Not worth doing**: a cell and the grid it is in; the library passes `x, y` this way everywhere. |
| TestStreetFittings.cpp:133 HelperBypassed, "this is what CStreetFittings::IsFaceSeen returns" | **Not worth doing**, close to false: `IsFaceSeen` is protected, and a test that asked the library which sides are seen would check the library against itself. |

## Clean

TestCityLayout.cpp, TestFinePattern.cpp, TestLevelGauge.cpp, TestShownPicture.cpp: nothing to report.
TestCityPods.cpp, TestCityTalk.cpp, TestCityMeals.cpp, TestCityTogether.cpp, TestCityDashing.cpp, TestRoomParts.cpp,
TestCityGrid.cpp, TestProps.cpp, TestCityLines.cpp, TestCityRooms.cpp, TestCityRoutes.cpp: sound tests whose asserts
say what their comments say; only their share of the duplication above.
