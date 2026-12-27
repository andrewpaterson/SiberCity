# I (tests), part C: building and generation suites

Files read in full: TestBuildingBuilder.cpp, TestRoomFurnisher.cpp, TestRoomParts.cpp, TestCityLayout.cpp,
TestCityPlanner.cpp, TestStreetBuilder.cpp, TestStreetFittings.cpp, TestGroundMaker.cpp, TestOutdoors.cpp,
TestCityGrid.cpp, TestFinePattern.cpp, TestProps.cpp, TestPropGroups.cpp (all in
`/home/andrew/Codaphela/SiberCity/Tests/TestSiberCityLib/TestSiberCityLib`).

Line numbers: while I read, another session added one `#include` line near the top of TestOutdoors.cpp,
TestStreetFittings.cpp and TestPropGroups.cpp (uncommitted, 07:48). The numbers below for those three files are the
new ones (one more than `before.txt` has); search for the quote.

No leaks found in these 13 files: every `Init` has its `Kill`, in mirrored order, and no test returns early. No test
depends on another having run or on files an earlier suite left in Output (TestStreetSizes and TestTurningPictures
each remove and remake their own folder). There is no shared test helper file: no `.h` exists in the test project,
and helpers are shared by defining them non-static in one `.cpp` and writing the prototype by hand in the others.

## Problems

### 1. Banner comments that promise a check the test does not make
Kind: comment says one thing, the test checks another. Keeps behaviour (reword), or adds asserts.

- `TestStreetFittings.cpp:70` TestStreetsFitted — certain. `// barrier at each end of the hole.` Nothing looks at
  the ends: the only asserts on the works are `AssertTrue(aiProps[PR_RoadBarrier] > 0)` and two like it. It is not
  what the library does either: four of the six rows of `aauiWorks` in `CStreetFittings::DigAt`
  (StreetFittings.cpp, `{PR_RoadBarrier, PR_LadderHole, PR_TrestleLamp, PR_Cones}`) end in cones. Say "a barrier or
  cones", or check that each run of `IsRoadWork` props is `DIG_LENGTH` long with one of the two at each end.
- `TestCityPlanner.cpp:280` TestCityPlannerDistricts — certain. `// There are one to three areas of industry and
  nothing dense is often beside them`. The count is asserted; nothing compares a block of industry with its
  neighbours. Drop the clause or count dense blocks that touch an industrial one.
- `TestOutdoors.cpp:142` TestOutdoorThings — certain. `//A street has one kind of lamp, and the city all of them.`
  Only the second half is asserted (`aiProps[PR_LampPost] > 100` and the two designs). Nothing goes along a road
  comparing its lamps.
- `TestBuildingBuilder.cpp:1032` TestCellsHaveBars — likely. `// Every cell of a police station has bars on a side,
  with its door in them, and they're seen through.` The test counts `FK_CellBars` fine cells at one height
  (`iBarred += (iBars >= PATTERN_SIZE / 2) ? 1 : 0;`); no door and no class of the bars is looked at.
- `TestBuildingBuilder.cpp:618` TestBuildingSteps — a guess. `// never next to another building`: the asserts are
  on the tier's own edge (`x < pcTier->GetLeft() + 2 ...`), the storeys, the fence and the stair; no neighbour lot
  is read.

### 2. TestOutdoors.cpp:39 TestPlantHealth — a `COpenGround` that is never Init'd
Kind: problem (works by accident). Certain. Keeps behaviour.
```
	COpenGround	cOpen;
	...
		aiHealths[cOpen.GetHealthIn(iAir)]++;
```
`cOpen` has no `Init` and no `Kill`; every member is garbage. It only works because `COpenGround::GetHealthIn`
(OpenGround.cpp:210) reads nothing but the file's `gaiHealths` table. Make `GetHealthIn` `static` in OpenGround.h
(line 126; it needs no object) and call `COpenGround::GetHealthIn(iAir)`, so the test cannot break when the
function starts to use a member.

### 3. TestBuildingBuilder.cpp:940 TestBuildingLooks — builds a whole city's streets and buildings that it never reads
Kind: problem (wasted set-up that reads as if it mattered). Likely. Keeps the asserted numbers.
```
	cStreets.Init(&cLayout, &cGrid);
	cStreets.Build();
	cBuilder.Init(&cLayout, &cGrid);
	cBuilder.Build();
```
Every value the test reads (`IsBuilt`, `GetUnit(...)->uiLook`, `GetStoreys`, `GetFeatures`) is the plan made by
`CBuildingBuilder::Init`: a unit's look is set in BuildingPlanner.cpp (`mpsBuilding->asUnits[iUnit].uiLook =
uiLook;`), and `Init` never reads the grid. `cGrid` is not read once after the build. `cStreets` and
`cBuilder.Build()` (576 by 576 game cells) can go, as TestBuildingSteps already does without them. The same holds
for `TestBuildingKinds` (`:544`): `cMaker.MakeKinds(1)` builds everything, then a second `cBuilder.Init(&cMaker.mcLayout,
&cMaker.mcGrid)` plans the buildings again and only that plan and the layout are read.

### 4. TestBuildingBuilder.cpp:630 TestBuildingSteps — `psLot` assigned and never read (the analyser's UnusedLocal)
Kind: dead code. Certain. Keeps behaviour.
```
	SLayoutLot*			psLot;
	...
		psLot = cLayout.GetLots()->Get(uiLot);
		psBuilding = cBuilder.GetBuilding(uiLot);
```
Remove the declaration and the assignment; `Get` has no side effect.

### 5. Sizes written twice and kept in step by hand
Kind: smell that becomes a wrong test when one side changes. Certain. Keeps behaviour.
- `TestStreetFittings.cpp:96` `cMaker.Make(3, 256, 192);` then `:106` `for (y = 0; y < 192; y++)` / `:108`
  `for (x = 0; x < 256; x++)`.
- `TestGroundMaker.cpp:210` `cMaker.Make(5, 192, 192, 0);` then `:212` / `:214` `< 192`. A smaller city would
  read outside it; a bigger one would be half checked with the test still green.
- `TestBuildingBuilder.cpp:87` and `:218` `cGrid.Init(48, 32, &cTable);` against `pcLayout->Init(48, 32);` in
  MakeTestLots (`:49`); `TestStreetBuilder.cpp:70` and `:151` `cGrid.Init(64, 64, &cTable);` against
  `pcLayout->Init(64, 64);` in MakeTestJunction (`:43`).
Use `cMaker.mcLayout.GetDepth()` / `GetWidth()` and `cLayout.GetWidth(), cLayout.GetDepth()`, as the city-sized
tests of the same files already do (`cGrid.Init(cLayout.GetWidth(), cLayout.GetDepth(), &cTable);`).

## Duplication

### 6. The layout / table / grid / streets / ground / buildings build-up, written by hand nine times
Kind: duplication. Certain. Keeps the asserted numbers (see what differs).

| Where (build-up; Kills) | Layout | Steps |
|---|---|---|
| TestBuildingBuilder.cpp:85-88; 138-141 TestBuildingTiers | MakeTestLots | table, grid, builder Init |
| TestBuildingBuilder.cpp:216-220; 227-230 TestBuildingStair | MakeTestLots | the same + `Build` |
| TestBuildingBuilder.cpp:645-648; 702-705 TestBuildingSteps | MakeTestCity(3) | table, grid, builder Init |
| TestBuildingBuilder.cpp:298-304; 392-396 TestBuildingsOfCity | MakeTestCity(3) | table, grid, streets Init+Build, builder Init+Build |
| TestBuildingBuilder.cpp:962-968; 1022-1026 TestBuildingLooks | MakeTestCity(3) | the same seven statements |
| TestBuildingBuilder.cpp:479-489; 529-534 TestDoorsOnHills | MakeTestCity(seed) | + ground Init, Plan, builder with ground, Build, ground Make, PutSteps |
| TestGroundMaker.cpp:112-117; 190-194 TestGroundOfCity | MakeTestCity(seed) | table, grid, streets Init+Build, ground Init (the first five steps of TestDoorsOnHills) |
| TestStreetBuilder.cpp:68-71; 126-129 TestStreetFeatures | MakeTestJunction | table, grid, street builder Init |
| TestStreetBuilder.cpp:149-153; 182-185 TestStreetCells | MakeTestJunction | the same + `Build` |

(Other shares have more: TestCityRooms.cpp:241, TestCityLines.cpp:64, TestCityMap.cpp:51/109/192/277,
TestPictures.cpp:500.) `TestStreetBuilder.cpp:239-271` TestStreetSizes is **not** a copy: one table is kept across
three seeds on purpose (`uiPatterns <= uiFirst + 8`).

None of these can simply become `CCityMaker::Make`, and the difference matters: `CCityMaker::Build` (CityMaker.cpp:163)
kills its street builder, ground maker and building builder before it returns, and these tests read exactly those
(`cBuilder.GetFeatures / GetStoreys / IsBuilt / GetUnit`, `cStreets.GetFeatures`, `cGround.NumMismatches /
GetLotHeight`). TestBuildingsOfCity also needs flat ground and no rooms or fittings (`z < (iStorey + 1) * 16`,
`GetLevels(x, y) == GetStoreys(x, y) * LEVELS_IN_STOREY + 1`), and TestGroundOfCity wants ground with no buildings.

What one helper replaces: a fixture in a new shared test file (finding 8), mirrored Kills in one place:
```
struct STestBuilt
{
	CCityLayout			cLayout;
	CPatternTable		cTable;
	CCityGrid			cGrid;
	CStreetBuilder		cStreets;
	CBuildingBuilder	cBuilder;
};
void InitTestBuilt(STestBuilt* psBuilt);	//After cLayout is made: the table, a grid of the layout's size, and both builders Init'd (planned, nothing built).
void KillTestBuilt(STestBuilt* psBuilt);
```
Callers then say only what differs (`cStreets.Build()`, `cBuilder.Build()`, the ground). The three seed-3 tests
(Steps, BuildingsOfCity, Looks) plan the same 576 by 576 city three times and build it twice; with the fixture made
once in `TestBuildingBuilder()` and passed to them (Steps and Looks before `Build`, BuildingsOfCity after) it is
planned once and built once. Numbers stay the same because `CBuildingBuilder::Init` reads only the layout (and the
ground, NULL here).

### 7. The same city made again and again inside one suite
Kind: duplication (and run time). Certain. Keeps the asserted numbers: the tests only read the city.
- `TestRoomFurnisher.cpp:306` TestRoomFloorPut, `:429` TestRoomFloorReach, `:525` TestRoomFloorEverywhere, `:632`
  TestRoomFloorReachPast: each is `cMaker.Init(); cMaker.Make(2, 128, 96); cFloor.Init(&cMaker.mcGrid,
  &cMaker.mcRooms); ... cFloor.Kill(); cMaker.Kill();`. `CRoomFloor::Put` writes only the floor's own arrays, never
  the grid, so nothing one test does is seen by the next. Make the city once in `TestRoomFurnisher()` and pass
  `CCityMaker* pcMaker`, the way the behaviour suites do (`TestPodsInTheEvening(&cMaker)` in TestCityPods.cpp).
  (`:197` Make(3, 192, 160) and `:235` Make(2, 192, 160) are other cities: leave them.)
- `TestBuildingBuilder.cpp:862` `cMaker.Make(1);` in TestPropsOfCity and `:1048` `cMaker.Make(1, 576, 576);` in
  TestCellsHaveBars are one city: the second spells out Make's defaults (`CITY_CELLS_IN_KILOMETRE` is 576,
  CityMaker.h:58). A whole kilometre city is the dearest fixture there is; make it once in `TestBuildingBuilder()`
  for `CheckCityProps` and `TestCellsHaveBars`.
- Across suites the same cities recur (`Make(3, 256, 192)` at TestBuildingBuilder.cpp:857 with i = 3,
  TestStreetBuilder.cpp:303 and TestStreetFittings.cpp:96; `Make(1)` at TestOutdoors.cpp:300). Not worth sharing:
  a suite can be run alone by name, so each must make its own.

### 8. Shared helpers declared by hand in each file that uses them; no test header
Kind: duplication (the analyser's RedundantDeclaration). Certain. Keeps behaviour.
- `void MakeTestCity(CCityLayout* pcLayout, uint32 uiSeed);` defined at TestCityPlanner.cpp:33, prototype retyped
  at TestBuildingBuilder.cpp:34, TestGroundMaker.cpp:29, TestStreetBuilder.cpp:31 (and TestCityMap.cpp:31,
  TestCityRooms.cpp:27, TestPictures.cpp:31, TestCityLines.cpp:37 in other shares).
- `void FillTestGround(CCityGrid* pcGrid, CPatternTable* pcPatterns);` defined at TestProps.cpp:87, retyped at
  TestPropGroups.cpp:34 (and TestPropPictures.cpp:33).
Put them in one new pair, say `TestCityHelpers.h` / `.cpp` in the test project (with the fixture of finding 6 and
the other shares' KeepColours, CountChangedColours, IsUnderVehicle, DrawExpectedArea, CountDifferentPixels). While
there:
- `MakeTestCity` is the first four statements of `CCityMaker::Make` at a fixed size. Give it the size
  (`int32 iWidth = CITY_CELLS_IN_KILOMETRE, int32 iDepth = CITY_CELLS_IN_KILOMETRE`) and
  `TestCityPlanner.cpp:368-371` TestCityPlannerSmall (`cLayout.Init(144, 100); cPlanner.Init(&cLayout, 1);
  cPlanner.Plan(); cPlanner.Kill();`) becomes `MakeTestCity(&cLayout, 1, 144, 100);`.
- `FillTestGround`'s second parameter is always the table the grid was Init'd with: use `pcGrid->GetPatterns()`
  (CityGrid.h:67) and drop it. It is also always preceded by the same two lines (`cPatterns.Init(); cGrid.Init(w,
  d, &cPatterns);` at TestProps.cpp:124-126 and 186-188, TestPropGroups.cpp:99-101 and 136/141-142,
  TestPropPictures.cpp:270); `TestPropGroups.cpp:99-103` and `:141-144` (TestPutThing, CheckGroupsFit) repeat the placer and `iHeight` lines too.

### 9. TestBuildingBuilder.cpp:407 CanWalkIn — its headroom loop is CanStand, and 8 and 16 are the library's names
Kind: duplication in one file; numbers with no name. Certain. Keeps behaviour.
```
		for (z = 0; z < 8; z++)
		{
			if (IsFineKindSolid(pcGrid->GetKind(x, y, iFeet + z)))
			{
				return false;
```
After the two `while` loops and `iFeet += iUp` the cell under the feet is solid, so these seven lines are
`if (!CanStand(pcGrid, x, y, iFeet - 1)) { return false; }` (CanStand, `:151`, is "solid, and nothing for 8 above").
The 8 in both (`for (i = 1; i <= 8; i++)`) is `PERSON_HEIGHT` (FootPaths.h:29). The 16 in `iStorey * 16 +
FLOOR_SURFACE_Z` (`:195`), `z < (iStorey + 1) * 16` (`:339`) and `GetStoreys(x, y) * 16` (`:345`) is
`LEVELS_IN_STOREY * PATTERN_SIZE`, which `:1060` in the same file writes out.

### 10. TestRoomFurnisher.cpp:408 TestRoomFloorReach and :498 TestRoomFloorEverywhere — two tests of nearly the same thing
Kind: duplication. Certain for the copied check; likely for the merge. Keeps behaviour.
The "all nine places free is CanStand" check is written twice:
```
					for (i = 0; i < 9; i++)
					{
						sPlace.Init(sCorner.x + x + i % 3 - 1, sCorner.y + y + i / 3 - 1);
						iFree += cFloor.IsFree(sPlace) ? 1 : 0;
```
(`:449-455`) and `bAll = bAll && cFloor.IsFree(sNext);` (`:565-570`), and the two banners say the same sentence in
other words ("Someone can stand where all nine places they take up are free ..."). One
`static bool AreNineFree(CRoomFloor* pcFloor, int32 x, int32 y)` serves both; better, keep the flood-fill oracle
(`CountWronglyReached`) in Reach, and the nearest and the neighbour checks in Everywhere, and check the nine in one
of them only. `CountWronglyReached` (`:348`) and `CountJoinedRoad` (TestCityPlanner.cpp:50) are both flood fills
with a seen array, but each is the independent answer its test compares the library with, over different cells:
mirrored, not worth merging.

### 11. The walk over every prop of a city, and two expressions in it, in several files
Kind: duplication. Certain. Keeps behaviour.
- "How many of each prop" (`int32 aiProps[PR_Max]`, memset, `aiProps[psProp->uiProp]++` inside a walk of all game
  cells) is built three times: TestBuildingBuilder.cpp:755-765 (CheckCityProps), TestStreetFittings.cpp:106-129,
  TestOutdoors.cpp:116-123. `void CountProps(CCityGrid* pcGrid, int32* paiProps)` in the helper file would replace
  the count in the last two outright (their other per-prop work stays in their own loop).
- In TestStreetFittings.cpp the count is in both arms: `aiProps[psProp->uiProp]++; continue;` at `:125` and
  `aiProps[psProp->uiProp]++;` again at `:129`. Hoist it above the `if`.
- "Not on a bridge over it" is the same expression at TestStreetFittings.cpp:139 and TestOutdoors.cpp:128:
  `GetPropPlace(x, y, psProp).z < ...GetGroundHeight(x, y) + 2 * PATTERN_SIZE`.
- `#define VEHICLE_TOP 14` (TestOutdoors.cpp:31) and `#define TEST_CLEARANCE 14` (TestCityLines.cpp:34, other
  share) are one fact ("the highest vehicle is 12") named twice.

## Smells and elegance

### 12. TestPropGroups.cpp:232 TestTurningPictures — a pictures test living in the prop groups suite
Kind: a file with two jobs. Likely. Keeps behaviour.
`TEST_TURNING_PICTURES`, `Facades.h`, `TurningPictures.h`, `FileUtil.h`, `ImageChannel.h`, and the suite's
`ObjectsInit(); ImageChannelDescriptorInit();` are there only for this one test; ThingParts, PutThing and Groups
need none of them. It belongs with TestPropPictures. In it, `cFileUtil.RemoveDir(...)` and `TouchDir(...)` (`:245`)
are not asserted, where TestStreetSizes (TestStreetBuilder.cpp:236) asserts both. Likewise `TestOutdoors.cpp:295`
`ObjectsInit();` / `:307` `ObjectsKill();`: nothing in that suite uses an object (TestStreetBuilder and
TestBuildingBuilder make cities without it) — a guess that it is left over; and `TestOutdoors.cpp:65`
TestPropDesigns is about every prop, not the outdoors, and repeats for all props what
`TestRoomFurnisher.cpp:155-161` asserts for nine.

### 13. Small things that say it more simply
Kind: elegance. Certain. Keeps behaviour.
- `TestCityPlanner.cpp:260` and `:263`: `iWithout += (psLot->eFrontRoad == CG_Max) ? 1 : 0;` and three lines later
  `iWithout -= ((psLot->eUse == LU_Yard) && (psLot->eFrontRoad == CG_Max)) ? 1 : 0;`. One line:
  `iWithout += ((psLot->eUse != LU_Yard) && (psLot->eFrontRoad == CG_Max)) ? 1 : 0;`.
- `TestGroundMaker.cpp:169` and `:172`: `(i == 3) || (i == 6) || (i == 12) || (i == 9)` and `aiSlopes[3] ...` are
  `SLOPE_NORTH_WEST | SLOPE_NORTH_EAST` and its three turns (CityFormat.h:244); a four-entry
  `static const uint8 auiSides[]` names them once. `:177-178` `SLayoutLot* psLot = ...; SInt32Vec2 sStep = ...;`
  are the only locals in these files declared inside a loop. `iHoles` is asserted, then reused at `:185` for
  "the door is more than a step from the pavement", which is not a hole.
- `AssertBool(true, x)` where every other test writes `AssertTrue(x)`: TestGroundMaker.cpp:119, 158, 159, 163,
  172; TestBuildingBuilder.cpp:99, 103, 386; TestRoomParts.cpp:80, 81, 125, 127.
- `TestCityGrid.cpp:134-137`: the loop `aiExpected[i / 96][(i / 6) % 16][i % 6] = 0;` is
  `memset(aiExpected, 0, sizeof(aiExpected));`.
- `TestBuildingBuilder.cpp:57-68` MakeTestLots: `pcLayout->GetLots()->Get(uiLot)->` eight times; take
  `psLot = pcLayout->GetLots()->Get(pcLayout->AddLot(&cRect, 0));` as `CCityMaker::MakeKinds` does.
- `TestStreetBuilder.cpp:221` `char szDirectory[] = "Output" _FS_ "Streets";` and `:274`
  `"Output" _FS_ "Streets" _FS_ "Sizes.txt"`: the folder twice; the other suites use one `#define TEST_..._PICTURES`.

## Library behaviour no test in these files (or any, by grep) touches
- `CCityMaker::muiDoorsCutOff`, `muiRoomsCutOff`, `muiBanks`: no test names them. TestDoorsOnHills asserts
  `PutSteps() == 0` on a hand-built city with no rooms, open ground or banks; nothing asserts that the city
  `CCityMaker::Build` really makes (with `cOpen`, `PutBanks`, `PutCrossings`) leaves no door cut off.
- `CGroundFittings` (PutBanks, PutThings, PutEdges, PutLying) and `CLineFittings::FitAll`: no test names either
  class; they are only covered where a whole-city walk happens to pass over their props.
- `CStreetFittings::DigAt`'s works (four cells long, level, on parking, a barrier or cones at each end): only "some
  trench, barrier and ladder hole exist" is asserted.

## The analyser's findings in these files

| Finding | Verdict |
|---|---|
| TestBuildingBuilder.cpp:630 UnusedLocal `psLot` in TestBuildingSteps | Worth doing (finding 4). |
| TestBuildingBuilder.cpp:34 RedundantDeclaration MakeTestCity in 7 files | Worth doing: one test header (finding 8). |
| TestPropGroups.cpp:33 RedundantDeclaration FillTestGround in 2 files | Worth doing, same header (finding 8). |
| TestBuildingBuilder.cpp:151 DataClump `pcGrid, x, y` (CanStand, IsHeldUp, IsInLine) | Not worth doing: a cell and the grid it is in; the library passes `x, y` this way everywhere, and a struct for three test helpers would only add noise. |
| TestStreetFittings.cpp:133 HelperBypassed, "this is what CStreetFittings::IsFaceSeen returns" | Not worth doing, close to false: `IsFaceSeen` is a protected member (StreetFittings.h:82), so the test cannot call it, and a test that asked the library which sides are seen would be checking the library against itself. |

## Helpers in these files

- TestBuildingBuilder.cpp:43 `MakeTestLots(CCityLayout*)` — Inits a 48 by 32 layout: one street, one block, a 20 storey office lot and a 2 storey shop lot. Used twice, this file only.
- TestBuildingBuilder.cpp:151 `CanStand(CCityGrid*, x, y, z)` — fine cell solid and 8 clear above it.
- TestBuildingBuilder.cpp:176 `CountStairFaults(CCityGrid*, SBuildingUnit*)` — places up a unit's flights where CanStand fails.
- TestBuildingBuilder.cpp:240 `IsHeldUp(CCityGrid*, CBuildingBuilder*, CInt32Rect* pcLot, x, y)` — a built cell or a concrete column within 3 game cells, inside the lot.
- TestBuildingBuilder.cpp:407 `CanWalkIn(CCityGrid*, SInt32Vec2 sOutside, ECitySide, int32 iFloor)` — walks 8 fine cells in from a game cell's middle to a door, steps of at most 2, headroom 8.
- TestBuildingBuilder.cpp:458 `TestDoorsOnHills(uint32 uiSeed)` — a test taking a seed (run for 1, 2, 3).
- TestBuildingBuilder.cpp:717 `CheckCityProps(CCityMaker*, int32* aiProps)` — walks every prop of a made city, adds to a count by prop, asserts none is inside ground/wall/another, car halves linked, hung things backed.
- TestRoomFurnisher.cpp:32 `CountBeds(CCityMaker*, SCityHome*)` — bed places among the props in a home's rooms.
- TestRoomFurnisher.cpp:71 `IsInLine(CCityGrid*, x, y, SCityProp*)` — another like prop within a game cell along its line.
- TestRoomFurnisher.cpp:105 `AssertInLines(CCityMaker*, uint16 uiProp, int32 iPercent)` — walks every prop of the city; asserts at least 8 and that percent in line.
- TestRoomFurnisher.cpp:270 `CountDifferent(CRoomFloor*, CRoomFloor*, SCityRoom*)` — places of a room reached on one floor and not the other.
- TestRoomFurnisher.cpp:348 `CountWronglyReached(CRoomFloor*, sCorner, sSize, sFrom, bool bSqueeze)` — own flood fill over IsFree/CanStand compared with the floor's Reach.
- TestRoomParts.cpp:34 `MakeTestRoom(SFinePattern*, uint8 uiWalls, uint8 uiInside)` — a storey pattern from features; :53 `GetTop(SFinePattern*, x, y)` — highest non-air fine cell.
- TestCityPlanner.cpp:33 `MakeTestCity(CCityLayout*, uint32 uiSeed)` — Inits a 576 by 576 layout and plans it (declared by hand in 7 other files).
- TestCityPlanner.cpp:50 `CountJoinedRoad(CCityLayout*)` — flood fill over non-lot ground from the first road cell.
- TestStreetBuilder.cpp:39 `MakeTestJunction(CCityLayout*)` — Inits a 64 by 64 layout: arterial, a street and an alley from the south, crossings marked. Used twice, this file only.
- TestStreetFittings.cpp:59 `IsRoadWork(uint16 uiProp)` — hand list of the nine props in the library's `aauiWorks` rows.
- TestGroundMaker.cpp:89 `TestGroundOfCity(uint32 uiSeed)` — a test taking a seed (1, 2, 3).
- TestCityGrid.cpp:31 `MakeTestPatterns(CPatternTable*, STurnedPattern* psFloor, psWall, psBlock)` — Inits the table and adds a floor, a north wall and a brick block. This file only.
- TestProps.cpp:87 `FillTestGround(CCityGrid*, CPatternTable*)` — every column one concrete level, ground height 10, flat (declared by hand in TestPropGroups.cpp and TestPropPictures.cpp).
- TestPropGroups.cpp:125 `CheckGroupsFit(const SPropGroup*, size)`; :171 `CheckGroupsPicked(const SPropGroup*, size, int32 iWhere)` — run for the roof groups and the ground groups.
- TestOutdoors.cpp:98, 154, 206, 251 — tests that take a made `CCityMaker*` (the Make(1) city).
- No fixture struct in any of these 13 files.

## Clean

- TestCityLayout.cpp — nothing to report.
- TestFinePattern.cpp — nothing to report.
- TestRoomParts.cpp — only the `AssertBool(true, ...)` spelling (finding 13).
- TestCityGrid.cpp — only the memset (finding 13); MakeTestPatterns is used four times and only there.
- TestProps.cpp — only FillTestGround's home and its spare parameter (finding 8).
