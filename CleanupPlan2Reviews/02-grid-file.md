# Part 02: the city's cells, grid, ground and file

Files read whole, headers first: FineKind, FinePattern, CityGrid, CityFile, CityFileChecker, CityFileSections,
CityFileWriter, CityFormat, CityReport, CityView, CliffPatterns, GroundMaker, GroundSlabs, CityMaker, CityRecords,
CityPeopleRecords, CityPeopleFormat.h, CityParts.h (8,777 lines). Nothing was built or run. Line numbers are of the
files as they stood on 2026-12-31.

Two things about the brief first.

- **The script.** The task says CityFormat.h states that part of it is written by a script. I found no such
  statement: `command grep -a -i` for "script", "written by", "generated" and ".py" over all 18 names finds nothing
  but line 384's "read or written by itself". I reviewed CityFormat.h as hand-written. If a script does write some of
  it, tell me which part and the findings on that part (2.5, 3.4, 4.7) go to the script.
- **Who reads the file.** Nothing in the library or the viewer reads a city's file. `CCityFile` and
  `CCityFileChecker` are used only by the tests (TestCityFile, TestCityPeopleFile, TestCityHurt), and `WriteCity` only
  by MakeCity and the tests. There is no loader that makes a `CCityGrid` or a `CCityBehaviour` from a file. So the
  file's side (CityFile, CityFileChecker, CityFileSections, CityFileWriter, CityPeopleRecords, about 2,300 lines, and
  the class blocks for the W65C816) is write-only today. Several findings below are lighter or heavier depending on
  whether that stays so; I say where.

## 1. Real problems

I found no read of freed memory, no pointer kept across an Add, no Init/Kill imbalance and no race in this part. What
follows is latent, unchecked or silent, most important first.

1. **The grid rounds a city's size up to whole regions; the records round it down.**
   `CityGrid.cpp:43` `msRegions.Init((iWidth + REGION_SIZE - 1) >> REGION_SHIFT, ...)`;
   `CityRecords.cpp:105-106` `miRegionsAcross = pcLayout->GetWidth() >> REGION_SHIFT;`
   `msLayerSize.Init(pcLayout->GetWidth() >> LAYER_SHIFT, ...)`; `CityRecords.cpp:258-260` steps
   `iX < pcLayout->GetWidth(); iX += REGION_SIZE` (rounds up again). `CCityLayout::Init` (CityLayout.cpp:200) keeps
   the size as given. For a width that isn't a multiple of 16, `FindLot` would index the wrong region's list, the
   layers' last columns would land in the next row, and the header (the grid's size) would disagree with the lots.
   Every literal size in the tests and MakeCity is a multiple of 16 (96, 128, 160, 192, 256, 384, 576); I didn't open
   the named ones (`SWAYS_CITY`, `AIR_TOWN` and so on). Do instead: `CCityMaker::Make` rounds the size up once (or
   refuses), and the records take the region counts from the grid. Sure of the mismatch; it doesn't happen with
   today's callers. Keeps.

2. **Lots, stations and the header's numbers are narrowed without a check.**
   `CityRecords.cpp:215-216` `psDest->uiWidth = (uint8)psLot->cRect.GetWidth();` (and 181-182 for stations);
   `CityFileWriter.cpp:440-444` `(uint16)pcMaker->mcGrid.GetWidth()`, `(uint8)iLevels`. The writer has `Narrow16`
   (59-63) for exactly this and uses it only for the region entries. A line's lot (canal water, a slip road:
   LinePlanner.cpp:342-365, 432-437) is as long as its block along the line; if one is over 255 game cells its
   record's width wraps, `FindCityLot` misses its cells, and the checker passes it (291 only asks that it's inside the
   city). Do instead: narrow through one checked function in `CCityRecords::MakeLot`, and fail the write. Unsure that
   a lot over 255 can be planned (I didn't follow the planner's block sizes). Keeps.

3. **Pattern and class block numbers are cut to 16 bits where they're made.**
   `FinePattern.cpp:352` `sTurned.uiPattern = (uint16)masPatterns.NumElements();` (and 386);
   `CityFileWriter.cpp:187` `*puiBlock = (uint16)pasBlocks->NumElements();` whose 0xffff is `CITY_CLASS_BLOCK_NONE`.
   The writer's one guard, `CityFileWriter.cpp:259` `if (psPattern == NULL)` with "a pattern can't be added", can't
   catch either: the number was cut long before, in `CPatternTable::Add`, and the grid's runs already hold it. Do
   instead: `CPatternTable::Add` refuses (or logs) at 65,535, and the writer drops the lone NULL check. Unsure it can
   be reached: I didn't count a city's patterns. Keeps.

4. **`WriteCity` fails without saying why, and a programming error looks like a city that's too big.**
   `CityFileWriter.cpp:127` `psParts->bFits = psParts->bFits && (GetSectionItemBytes(uiSection) == sizeof(M));` and
   `61` `psParts->bFits = psParts->bFits && (uiNumber <= UINT16_MAX);` feed one flag; `490` returns false with no log
   (only 261 logs). A wrong struct for a section is a mistake in the code, known at compile time. Do instead: carry
   the item's size as a template argument or a `static_assert` beside each `AddSection`, and log which number didn't
   fit. Also the comment at 450-452 says "False, with no file": true only if there was none before; an older file of
   that name stays. Sure. Keeps.

5. **A person's record isn't cleared before it's filled; the others are.**
   `CityPeopleRecords.cpp:212-217` `psPerson = masPeople.Add(); psPerson->sPerson = ...` with no `memset`, where
   `182`, `222` and `245` clear theirs first (and `158` sets its pad by hand). If `SCityPerson` (64 bytes) or any
   struct in it has padding, the file gets whatever the heap held and two writes of the same city differ byte for
   byte. Do instead: `memset` as the other three do. Unsure: I didn't add up `SPerson`, `SCreature` and `SPersonWear`
   (`SItem` at 389-405 has no padding: 1+1+4+2). Keeps what a city is; may change the file's bytes.

6. **`MakeKinds` holds 16 kinds and says nothing of a 17th.**
   `CityMaker.cpp:162` `for (iKind = BK_Any + 1; iKind <= KINDS_ACROSS * KINDS_DOWN; iKind++)`. `EBuildingKind` has
   exactly 16 kinds after `BK_Any` today (CityLayout.h:118-136), so `(iKind < BK_Max)` at 165 and 175-177 is always
   true and "Those left over at the end are parks" never happens; a new kind would be left out of the sheet silently.
   Do instead: `static_assert(BK_Max - BK_Any - 1 <= KINDS_ACROSS * KINDS_DOWN, ...)`. Sure. Keeps.

7. **`cBuildings` points at `cOpen` after `cOpen` is killed, and is used after.**
   `CityMaker.cpp:228` `cBuildings.SetOpenGround(&cOpen);`, `282` `cOpen.Kill();`, `287`
   `mcRecords.Make(&mcLayout, &cBuildings, &cGround, &mcRoads);`, `289` `cBuildings.Kill();`. I followed
   `CCityRecords::Make`: it calls only `GetFloors` (BuildingBuilder.cpp:290, the cells) and `GetRooms()`, neither of
   which touches the open ground, so nothing dead is read today. Do instead: kill `cOpen` (and `cLayers`) after
   `cBuildings`, the reverse of how they were made. Sure of the order; no fault today. Keeps.

8. **The checker doesn't look at every number that points somewhere.** The class says "nothing in it points outside
   the file, or at what isn't there" (CityFileChecker.h:26). Not looked at: where anybody or any holder is
   (`SCityPerson::sPlace`, `SPost::sPlace`, `sHome`: an `SPlace` is a game cell and a storey), an item that lies
   somewhere (803 checks only held and carried), `SParkingPlace::uiLevel` and `uiKeptFor` (635), `SCityPattern::uiLean`
   (102), a prop kind's `uiHeight`, `auiHomes` and `auiSizes` (221-230), `SCityRoom::uiStorey` (434), `SCityLot::uiDistrict`
   and `uiAlong` (291), and that bus lines come in pairs (386). Likely, and it matters only once something loads a
   file and trusts it. Keeps.

9. **`CCityRecords::Make` adds to what's there.** `CityRecords.cpp:97-101` `masLots.Add(); MakeLot(ui, ...)` writes
   row `ui`, not the row just added, and 108 adds the layers again. A second `Make` on the same object would refill
   the old rows and leave the new ones unset. `CCityMaker::Build` always runs `InitParts` first (CityMaker.cpp:210),
   so it doesn't happen. Do instead: `Make` starts with `ReInit` of its six arrays, as `CCityPeopleRecords::Make`
   does (102-103). Sure; latent. Keeps. The same shape, smaller: `CGroundMaker::Plan` (GroundMaker.cpp:238, 249)
   resets the corners and the lots but not `mauiCells`; `Plan` is called once.

10. **Two kinds whose flags look like slips.** `FineKind.cpp:193` `{FK_NeonTube, ..., FC_Display, KIND_LIT, 0}` isn't
    solid where `194` `FK_BlueNeonTube` is `KIND_SOLID | KIND_LIT`; `313` `FK_LitFloor` isn't `KIND_LIT`. `305`
    `FK_InsideDoor` not being solid reads as meant (people walk through). Unsure: ask before changing. Changes (what
    stops a walker or a shot, and what glows) if they are slips.

Looked at and found sound, so nobody need look again: `GetProps`' pointer against `AddProp` (three candidates,
BuildingBuilder.cpp:745-749, CityArea.cpp:519-544, RoomFloor.cpp:417-422: none uses the pointer after); no caller
keeps `CPatternTable::Get`'s pointer across an `Add`; the furnisher's threads only read the grid and
`PutInCity` runs after them (RoomFurnisher.cpp:354-358); `CCityGrid::SetFoundation`'s `uiBase - iLevels * PATTERN_SIZE`
(CityGrid.cpp:398) can't go under 0 while the lowest ground is 16 and the canal's water 0 (worked through for the quay
and the bridge); `IsCashGood`'s walk along `uiNext` (CityFileChecker.cpp:765) ends because `AreHouseholdsGood` has
walked the same chain; `RemoveRange` and `InsertBlockAt` are called with the right meanings (CityGrid.cpp:180, 184);
the kinds' table is in the enum's order (262 rows, compared by script); every kind's slab weights add up to 100; the
writer writes each of the 40 sections of `gaauiSections` once.

## 2. Classes, data structures and ownership

1. **`CCityMaker` is two things: what makes a city, and the city.** `CityMaker.h:39-57`: ten members and eight
   numbers, all public. It's kept for the city's whole life as `SCityParts::pcCity` (CityParts.h:37), and other code
   reaches its members directly: 337 lines in 49 files of the library match `(pcCity|pcMaker|mpcCity|...)->mc...`.
   Its `Build` (190-295) has 17 more objects that live only while it runs. Split along the members: a `CCity` that
   owns `mcLayout`, `mcPatterns`, `mcGrid`, `mcPictures`, `mcRoads`, `mcBuses`, `mcRooms`, `mcWindows`, `mcFans`,
   `mcRecords`, the seed and the relief, with getters; one struct for what the making counted (`muiDoorsCutOff`,
   `muiFurnishings`, `muiCrossingsBlocked`, `mbRoadsGood`, `muiServiceVehicles`, `muiRoomsCutOff`); and a maker with
   `Make`, `MakeKinds` and `Build` that fills a `CCity`. Then "the simulation outlives nothing, the city outlives the
   simulation" is said by the types. Sure. Keeps. It's the largest change in this part (49 files), mechanical.

2. **The grid owns the table that's the same for every city and only points at the one that's this city's.**
   `CityGrid.h:60-62` `CPatternTable* mpcPatterns; CPropTable mcProps; CPropOrder mcOrder;`. `CPropTable::Init`
   (Props.cpp:973-982) builds every prop's shape from `PR_Max` alone: no seed, no city. Each grid builds its own, and
   `CCityMaker` builds it twice for one city: `Init` -> `InitParts` (CityMaker.cpp:54, for a grid of 0 by 0), then
   `Make` -> `Kill` (116) and `Build` -> `InitParts` (210). The pattern table is the city's own, owned by
   `CCityMaker` and killed after the grid (98-99), which is right but written nowhere. Do instead: one prop table
   made once (file scope, or owned by whoever owns the cities) and passed to the grid as the patterns are; say in
   CityGrid.h that the pattern table must outlive the grid. Sure. Keeps.

3. **The parking places and the vehicles are in the grid, and aren't the grid's.** `CityGrid.h:63`
   `CArrayTemplate<SParkingPlace> masParking;` with `GetParking()` (107) handing the whole array out. The grid never
   reads it: `FindParkingPlaces` fills it (CityMaker.cpp:292) and FootPaths, DriveFeet, DriveWays, OwnedVehicles,
   TrafficTrips and the writer read it. `PutVehicle`, `KeepVehicle` and `LinkProp` (CityGrid.cpp:461-509) know that a
   vehicle is two props in two cells and what `PROP_KEPT` is for. Do instead: the places are a member of the city
   (finding 1) or a small class of their own beside ParkingPlaces.cpp; the three vehicle functions go to that class or
   to the placer, on top of `PutProp`. Likely. Keeps.

4. **A lot's facts are kept twice for as long as the city lives, and a third time to write it.** `SLayoutLot` in
   `CCityLayout` (its rectangle, use, storeys, front, district) and `SCityLot` in `CCityRecords::masLots`
   (CityRecords.cpp:213-221 copies them), then `CCityPeopleRecords::masLots` (CityPeopleRecords.cpp:106-109) copies
   those. The same for the lines and stations (153-186), which AreaSteps.cpp:157-188 and CityTally then read from the
   records, not from the layout. Nothing changes a lot's rectangle after it's made, so they can't drift today. Do
   instead, one of: the records keep only what the layout hasn't (homes, jobs, door, edge, the simulation's counts)
   and the file's rows are put together when written, as the people's are; or say in both headers which is read
   after the city's made. (That `TallyCity` writes into the records is a ruling and stays.) Sure of the copies.
   Keeps.

5. **CityFormat.h is four things, and its packed fields are unpacked by hand all over.** In it: the city's words
   (`ECityGround`, `ECitySide`, `ECityDistrict`, `ELotUse`, `ELineKind`, `ERoomKind`, `EHomeKind`, 49-269), how the
   grid is stored (runs, columns, props, slopes, 272-376), the file's container (header and sections, 379-498), and
   the simulation's records (lots to bus lines and layers, 501-670). Every file that wants `CS_North` compiles the
   file's header. The packed fields have no functions: `PROP_TURN_SHIFT` is written out 21 times in 15 files
   (`psProp->uiPlace >> PROP_TURN_SHIFT`, as CityGrid.cpp:586, 628), a prop's corner at CityGrid.cpp:434 and 581 and
   CityFileWriter.cpp:227, a run's turn and look at CityGrid.cpp:161, 239-240 and CityFileChecker.cpp:191.
   `SCityColumn::uiSlope` is two things (the slope's four bits and how many levels are under the ground), and the
   `LEAN_` flags share the slope's numbers. Do instead: split the header (5 below), and add inline `GetPropTurn`,
   `GetPropCorner`, `GetPropHeight`, `GetRunTurn`, `GetRunLook`, `MakeRunTurn` beside the structs. Sure. Keeps.

6. **`STurnedPattern` is a pattern in a turn, and also a building's look.** `FinePattern.h:42-47`: `uiLook` is "Of
   the building it's of (BuildingLooks.h), or 0". The pattern table's `Find`, `Add` and `AddLeaning` always set it to
   0 (FinePattern.cpp:331, 354, 376): it isn't theirs. It's what a level of a column holds. Do instead: the table
   returns the pattern and the turn; a `SGridLevel` (pattern, turn, look) is what `SetColumn`, `SetPattern` and
   `GetPattern` take and give. Likely. Keeps.

7. **`CPatternTable` keeps every pattern twice, and its leans beside them.** `FinePattern.h:72-74`
   `masPatterns`, `mauiLeans`, and `CHashMapTemplate<SFinePattern, uint16> mcIndices` whose keys are the 1,024-byte
   patterns again. `mauiLeans` is a parallel array by pattern. Do instead: one array of `{SFinePattern, uint8 lean}`,
   and the map from the pattern's 64-bit hash (there is one already: `GetPictureHash`'s FNV at 264-278) to its
   number, compared against the array on a hit. Likely worth it only if the memory matters. Keeps.

8. **`CCityPeopleRecords` is a struct with a function, written as a class.** `CityPeopleRecords.h:33-57`: 21 public
   arrays; `mpcPeople` and `msRegions` are `Make`'s arguments kept as members so the nine `Make...` functions needn't
   be passed them. It gathers in two ways: it pulls most out of the simulation's parts itself
   (`mpcPeople->GetParts()->pcHomes->GetArea(ui)` at 153 and 273, `GetHouseholds()`, `GetItems()`, `GetCodes()`), but
   owners and money push theirs in (`GetOwners()->AddAll(&masOwners)` 312, `GetMoney()->AddAll(...)` 317). Do
   instead: pick the second way for all (each part has an `AddAll` and knows its own insides), which leaves this
   class the lots, homes and items. Likely. Keeps.

9. **`CCityView` reaches the grid through four objects.** `CityView.cpp:201` and `262`
   `pcSimulation->GetBehaviour()->GetParts()->pcCity->mcGrid.GetGroundHeight(...)`. It's already given the grid in
   `SetDrawn(CCityGrid*)` (65). Do instead: `Init` takes the grid (it must outlive the view), or the simulation
   answers `GetGrid()`. It holds no pointers today and needs no Kill. Sure. Keeps.

10. **`CGroundMaker`'s road heights are an array of arrays.** `GroundMaker.h:36-43`: `SRoadProfile` has a
    `CArrayTemplate<uint8>` inside a `CArrayTemplate<SRoadProfile>`, hence `KillRoads` (GroundMaker.cpp:102-111) and
    the re-`Init` in `Plan` (220-221). One array of heights and each road's first index would do, with no Kill of its
    own. The maker's corners, lots and cells are the plan; `Make` copies them into the grid's columns, and
    `cBuildings`, `cOpen` and the records read the plan until it's killed (CityMaker.cpp:288). Likely. Keeps.

11. **CityPeopleFormat.h says it's the file's, and half of it isn't.** `SShotFired` (173) and `SFall` (183) say "It
    isn't saved". `SStolenCar` (145) and `SShotMark` (159) are `DATA_OF_FIXED_WIDTH` but have no section
    (CityFileSections.cpp:30-72 has none for them), so a written city has no stolen cars and no shot marks: say
    whether that's meant. `EOwner`, `EMoneyPool`, `EStolenCar` and the `HOLDER_` kinds are the simulation's words. Do
    instead: the file's structs stay; the rest goes to the headers of what uses it (CityWeapons, CityCarThefts,
    CityOwners, CityMoney). Sure. Keeps.

12. **`CCityFile` hands out its bytes to be changed after they're checked.** `CityFile.h:41`
    `CArrayTemplate<uint8>* GetBytes(void);`. Every pointer it gives (`GetHeader`, `GetItems`, `GetRegion...`) is
    into `mauiBytes` and is good until the next `Load` or `Kill`; before a good `Load`, `GetHeader` is NULL and
    `GetItems` (CityFile.cpp:136) follows a NULL section. The header should say both. The tests are the only users.
    Sure. Keeps.

13. **A column's number is 8 bits in some places and 16 in others.** `GetRegionAndColumn` returns `uint16`
    (CityGrid.cpp:112); `AddProp` and `GetProps` cut it to `uint8` (432, 534) for `SCityProp::uiColumn` and
    `FindColumnProp(…, uint8)`; `FindCityRun` takes `uint16`. All right while `REGION_COLUMNS` is 256, and nothing
    says so. A `static_assert(REGION_COLUMNS <= 256)` beside `SCityProp` would. Sure. Keeps.

## 3. Duplication

1. **Two names for the most the ground may rise.** `GroundMaker.h:31` `#define CITY_RELIEF 64 //... 14 m.` and
   `CityGrid.h:32` `#define CITY_HEIGHTS_MOST 64 //... 14 m.`; `GroundMaker.cpp:48`
   `miRelief = Lesser(iRelief, CITY_HEIGHTS_MOST);`. One is the default and one the limit, and they're the same
   number by hand. Define one from the other. Sure. Keeps.

2. **The report works out the file's sizes again, and gets one of them differently.** `CityReport.cpp:40-52` makes
   the patterns' class blocks into a set; `CityFileWriter.cpp:241-287` does the same into a map and then adds the
   props' blocks to it (199-233), which the report leaves out, so "class blocks: N bytes" isn't what the file has.
   The largest region and the most props are also found in both (`CityReport.cpp:74-76`, `CityFileWriter.cpp:306`,
   `157`). Do instead: one function that fills `SCitySizes`, called by the report and by the writer for its header.
   Sure. Keeps (the report's number would change to the true one).

3. **The roofs' kinds are listed twice.** `GroundSlabs.cpp:62-75` (the table's rows under "//Roofs'.") and
   `190-194` `IsRoof` (`uiKind == FK_RoofingFelt || ...`, eight kinds, the same eight). `IsRoof` uses no member of
   `CGroundSlabs`. Do instead: a `bRoof` column in `SGroundSlab`, or better a flag of the kind (4.1). Sure. Keeps.

4. **What a section is, is said in three places.** `CityFormat.h:387-431` (the number, and the struct in a
   comment), `CityFileSections.cpp:30-72` (the number and the item's bytes, as `uint16[][2]`), and the writer's calls
   (`CityFileWriter.cpp:348-388`), which alone know each section's alignment (4 or a sector) and its struct. Do
   instead: the table's row is a struct `{section, item bytes, aligned to}`; the writer asks it for the alignment.
   Sure. Keeps.

5. **`FillPattern` is `FillSide` from the north.** `FinePattern.cpp:56-72` and `101-120`: with `CS_North`,
   `GetSidePlace` gives `x = iAlong, y = iIn`, so `FillPattern(p, l, t, b, r, f, h, k)` is
   `FillSide(p, CS_North, l, r, t, f, b, h, k)`. The analyser's notes 285-287 are true for this pair; `TurnPattern`
   (128) only shares the loop's shape and I'd leave it. Sure. Keeps.

6. **The same small expressions.** `GetRiseUnder(…, SInt32Vec2(iFineX & iMask, iFineY & iMask), SInt32Vec2(1, 1))`
   three times in `GetPatternKind` (CityGrid.cpp:696, 710, 723); the corner's index
   `(size)y * (mpcLayout->GetWidth() + 1) + x` at GroundMaker.cpp:580 and 622, and the loop over a road's corners at
   576-582 and 604-610; a rectangle copied into `uiX, uiY, uiWidth, uiDepth` at CityRecords.cpp:166-169, 179-182 and
   213-216 (the analyser's note 210: true, small). Sure. Keeps.

7. **A helper of mine that others don't call.** `CCityGrid::GetStoreyLevel` and `GetStoreyHeight`
   (CityGrid.cpp:350-351). The analyser's notes are true: RoomSmoke.cpp:190 is `GetStoreyLevel`, and
   BuildingFittingsGlass.cpp:372, RoomSmoke.cpp:373 and 553 write out
   `GetBase(x, y) + (GetGroundLevel(x, y) + iStorey * LEVELS_IN_STOREY) * PATTERN_SIZE`, which is `GetStoreyHeight`.
   Those files are other parts'. Sure. Keeps.

The analyser's other notes on these files:

| Note | True? |
|---|---|
| CityFile.cpp:53, `Load` 81% the same as `CDockManager::LoadLayout` | Open, size, read, close: any whole-file read looks so. `CFileUtil::ReadAll` (BaseLib/FileUtil.h:63) reads by name, but `Load` takes a `CFileBasic` for the tests' memory files. I'd leave it. Unsure. |
| CityFile.h:46, `GetItems(uiSection, puiItems)` should call `GetItems<M>(uiSection)` | True, one line. |
| CityFormat.h:548, 580, 611, 639, unused `uiState` / `uiCondition` | True; "the file format's spare fields" are left on purpose. |
| CityFormat.h:49-235, CityPeopleFormat.h:202, FineKind.h:63, facts of an enum's values scattered | True in kind (I checked `CGroundSlabs::IsRoof` and CityRecords.cpp's `gaiCellsEachJob`). See 4.1 for the kinds. The enumerators under step 13 are a ruling. |
| CityRecords.cpp:166 | True (6 above). |
| FinePattern.cpp:56, 101, 128 | True for 56 and 101 (5 above). |
| FinePattern.cpp:183, `GetSidePlace(iSide, PATTERN_SIZE / 2, 0, …)` in 6 places | Not followed into Guide.cpp. |
| FinePattern.cpp:379, should call `GetLean` | True, trivial. |
| GroundMaker.cpp:688, should call `GetLotHeight` | True; the line also finds the lot's number a second time through `GetCell` after `GetLotAt`. |
| CityMaker.h included for nothing by CityCars, CityFamilies, CityOrders, CityPrison; CityFormat.h by CityDrives.h, RoomAir.h | Not checked: their files. |
| Every data clump and long parameter list | "Not to do". |

## 4. Reuse and elegance

1. **What a kind is, is asked by chains of `==` and by the enum's order, beside a table with a flags column.**
   `FineKind.cpp:366-369` (`IsStreetDoorKind`, `IsDoorKind`, `IsSlidingDoorKind`, `IsRisingDoorKind`), `378`
   `IsBanister`, GroundSlabs.cpp:190 `IsRoof`, and the analyser's eleven functions elsewhere. `377`
   `IsIndoorTread(uiKind) { return (uiKind >= FK_ConcreteTread) && (uiKind <= FK_WoodenTread); }` and `379`
   `IsIndoorStair` go by where the kinds stand in the enum, which FineKind.h:61 says only grows at its end: the next
   stair kind can't be put in the range. `SFineKind::uiFlags` has six of its eight bits used. Do instead: make it 16
   bits and add `KIND_STREET_DOOR`, `KIND_DOOR`, `KIND_RISES`, `KIND_ROOF`, `KIND_TREAD`, `KIND_INDOOR_STAIR`,
   `KIND_BANISTER`; the predicates become one test each. Also: `SFineKind::eKind` repeats the row's index and only
   the count is asserted (336); and `gaszFineClassNames` (25-43) has no `static_assert` against `FC_Max`. Sure.
   Keeps, if the flags are set as the chains have them.

2. **Rectangles tested by hand where `CRectangle` has the test.** `GroundMaker.cpp:143` (`IsLowest`: do two
   rectangles overlap), `CityRecords.cpp:267` (does a lot overlap a region), and "is it inside the city" five times
   in the checker (291, 343, 351, 435, and 378 for a point). SupportLib/Rectangle.h has `Intersect`, `Inside`, `IsIn`
   and `ContainsPoint` (62-68); mind that `IsLowest` counts touching edges. `GetApart` (GroundMaker.cpp:119-127, how
   far a point is from a rectangle) is general and file-static. Likely. Keeps.

3. **The checker is the same loop some thirty times.** "This 16-bit field of that section is a number of this other
   section, or none": `IsNumberOrNone` 10 times and `IsNumberOf` nearly 30 times in CityFileChecker.cpp, each in its
   own loop with its own locals. A table of `{section, field's offset, 2 or 4 bytes, the section it's a number of,
   whether none will do}` and one loop would take most of `ArePeopleGood`, `AreVehiclesGood`, `AreCodesGood`,
   `AreOwnersGood` and half of `AreHomesGood`, leaving the functions to what's truly odd (the households' chains, the
   cash). It also makes finding 1.8's gaps a row each. Each `IsNumberOf` looks the section up again
   (CityFile.cpp:113-127, up to 40 compares), about ten times a person. Likely; worth it only if the file gets a
   reader. Keeps.

4. **`CCityMaker::Build` is 105 lines, some 70 calls, whose order is the design.** `CityMaker.cpp:190-295`. One line of
   comment says two of the order's reasons. It splits where the objects' lives end: the ground and the streets
   (213-221), the buildings and their rooms (222-235), the ground made and the lines (236-244), roads and buses and
   parking (246-255), the fittings (256-281), the records and pictures (287-294). Functions of those names, with the
   17 objects in a struct they share, would let each say what must be there before it. Likely. Keeps.

5. **`GetCityHills` does three jobs and builds the foot paths again.** `CityReport.cpp:109-207`: the walls' count
   (128-150), the steps' count (152-162) and what can be walked to (164-206), for which it makes its own `CFootPaths`
   (164-165). Three functions; the third could take the paths from whoever has them. Its comment (104-106) speaks of
   the sides' corners, and the code (137) takes the two cells' ground heights less one. Likely. Keeps.

6. **Two meanings of 16 in one sum.** `CityFormat.cpp:158-166`: `iNorthWest * 16` is `GROUND_RISE_PARTS`, and
   `16 - iX` and `iX + iY <= 16` are the half fine cells across a game cell (`PATTERN_SIZE * 2`). The sum is right
   only because both are 16; name them and `static_assert` that they're equal. `CityGrid.cpp:309`'s `+ 2` and `+ 5`
   ("clear of the lines and kerbs") want names too. Sure. Keeps.

7. **The cliffs' letters are a `switch`.** `CliffPatterns.cpp:78-96`: a table of `{letter, kind}` beside the rows it
   reads; any other letter is silently `FK_RetainingWall` (94), so a mistyped row paints wall. I didn't look for
   other letter-to-kind maps in the library. Sure of the default. Keeps.

8. **A comment over the wrong function.** `FineKind.cpp:372-376` "Ground that's been laid..." heads `IsIndoorTread`,
   `IsBanister` and `IsIndoorStair`; it's `IsHardGround`'s (380).

## 5. Where the files belong

| File | Topic | Now | Note |
|---|---|---|---|
| FineKind | Cells: what a fine cell is | Cells | Right. |
| FinePattern | Cells: a game cell's fine cells, and the table of them | Cells | Two topics in one file: the pattern's functions (34-278) and `CPatternTable` (286-399). Could be FinePattern and PatternTable. |
| CliffPatterns | Cells: patterns of a foundation (cliff, bridge) | Ground | It makes patterns and knows nothing of the ground maker; goes with the other makers of patterns. Its name leaves out the bridge. |
| CityFormat | Four topics (2.5) | Grid | Split: CityKinds.h (the enums, with CitySides.h), GridFormat (runs, columns, props, slopes and their functions), CityFileFormat.h (header, sections), CityRecordFormat.h (lots to layers). The first to Layout or a top "City" filter, the second to Grid, the last two to File. |
| CityGrid | Grid | Grid | Right; the parking and the vehicles leave it (2.3). |
| CityFile, CityFileChecker, CityFileSections, CityFileWriter | File | Grid | A filter of their own, "File". |
| CityPeopleRecords, CityPeopleFormat.h | File: the people's rows | Simulation | To "File", once CityPeopleFormat.h has lost what isn't saved (2.11). |
| CityRecords | File and simulation: the lots' records, the layers | Simulation | Stays while the simulation reads it; to "File" if 2.4's first way is taken. |
| CityReport | Tools: sizes and hills for MakeCity | Grid | Not the grid's: it uses the maker, the pictures and the foot paths. To a "Report" or "Making" filter. Two topics (sizes; hills), one file is fine. |
| CityView | Area: which part is looked at | Grid | To "Area": it includes CityArea.h and CitySimulation.h and was cut out of the window. |
| GroundMaker | Ground | Ground | Right. |
| GroundSlabs | Pictures: how ground is painted | Pictures | Right. |
| CityMaker | Making the city (and, today, the city) | Building | Not a building's file. A top "City" filter with CityParts.h, and with the `CCity` of 2.1. |
| CityParts.h | Simulation: what the people live among | Simulation | Right, or "City" with CityMaker. |

## Ownership, a line a class

| Class or struct | Owns | Only points at | Who outlives whom |
|---|---|---|---|
| `SFineKind`, `gasFineKinds` | A constant table by `EFineKind` | String literals | The program's. |
| `SFinePattern` | 512 kinds by value | Nothing | Plain data. |
| `CPatternTable` | Every pattern (twice: array and map keys), their leans | Nothing | Owned by `CCityMaker`; must outlive the grid, the picture list and anyone holding a `Get` pointer, which dies at the next `Add`. |
| `SCityRegion` | Its columns by value, its runs and props (arrays) | Nothing | Killed by `CCityGrid::Kill`. |
| `CCityGrid` | The regions, the prop table, the prop order, the parking places | `mpcPatterns` | `GetColumn`'s pointer lives as long as the grid; `GetProps`' until the next `AddProp` in that region. |
| `CCityFile` | The file's bytes | Nothing | All it returns points into the bytes, until `Load` or `Kill`. |
| `CCityFileChecker` | Nothing | `mpcFile` | Lives inside `CCityFile::Load`. No Kill, needs none. |
| `SCityFileParts`, `SRegionBlocks` (writer) | Arrays while `WriteCity` runs | Nothing | Locals. |
| `CCityView` | Seven numbers and a flag | Nothing (takes the grid, area and simulation by argument) | No Kill, needs none. |
| `CGroundMaker` | Hills, road profiles (array of arrays), corners, lots' and cells' heights, the lowest rectangles (copies) | `mpcLayout`, `mpcStreets`, `mpcGrid` | A local of `Build`; all three outlive it; the buildings, the open ground and the records read it until it's killed. |
| `CGroundSlabs` | The slabs' pixels | `gasGroundSlabs`' names | Whoever draws (Facades) owns it. |
| `CCityMaker` | Layout, patterns, grid, pictures, roads, buses, rooms, windows, fans, records, and the counts | Nothing | Outlives the simulation and all of `SCityParts`. Kill order: records ... grid, patterns, layout. |
| `CCityRecords` | Lots, region lots, lot numbers, layers, lines, stations (copies of the layout's) | Nothing (the layout, buildings, ground and roads only inside `Make`) | A member of `CCityMaker`. |
| `CCityPeopleRecords` | 21 arrays, copies of the simulation's state | `mpcPeople` (used only inside `Make`) | A local of `WriteCity`. |
| `SCityParts` | Nothing | Seven parts, two of which may be NULL | "All of it outlives them" (the people). |
