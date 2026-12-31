# 03: buildings and streets as they're built into the grid

Read from top to bottom: BuildingBuilder, BuildingCrossings, BuildingDoors, BuildingFeatures, BuildingFittings,
BuildingFittingsGlass, BuildingFittingsSlum, BuildingLooks, BuildingPatterns, BuildingPlanner, StreetBuilder,
StreetFittings, GroundFittings, OpenGround, LotPlans, CityTrees, ScooterBays (.h and .cpp, 13,320 lines). Opened
to check: CityMaker.cpp (the order things are made and killed), CitySides, CityLayout, CityGrid, CityRooms.h,
PropPlacer.h, ParkingPlaces.cpp, CityRecords.cpp, CityFans.cpp, WindowGlass, ProceduralLib/PlantPlaces.cpp.

Nothing was built or run. "Keeps / changes" says whether a mend would change the city that's made.

No crash or wrong result was found that happens today. The real problems are latent ones (1.1, 1.2, 1.4) and one
that can give two near buildings the same look (1.3). The larger part of the report is heading 2.

Not raised, as the clean-up's rulings cover them: the data clumps (x, y, side, storey), merging `PlanTerraces` /
`PlanStilts` / `PlanMarketHall`, one table of every prop's traits (the prop ranges in `IsAtFoot`, `GetOverGlass`,
`HasRoom`), `GetWallLayout`, the loop headers of `Cross` and `PickOver`, and `EYardThing`'s unused enumerators.

---------------------------------------------------------------------------------------------------------------

## 1. Real problems

### 1.1 The open ground is killed before the builder that points at it (latent)
`BuildingBuilder.cpp:422-425`
```
// Before Build.  It outlives it.
void CBuildingBuilder::SetOpenGround(COpenGround* pcOpen) { mcFeatures.SetOpenGround(pcOpen); }
```
`CityMaker.cpp:282-289`: `cOpen.Kill();` ... `mcRecords.Make(&mcLayout, &cBuildings, ...);` ... `cBuildings.Kill();`

`CBuildingFeatures::mpcOpen` points at a killed `COpenGround` from line 282 to line 289. `GetYard` and
`HasOpenThing` read `mpcOpen->GetCell(x, y)` (BuildingFeatures.cpp:816, 836), which is then a freed array.
Today `CCityRecords::Make` only calls `GetFloors` and `GetRooms`, so nothing reads it. The first `GetFeatures` of
an unbuilt cell added to the records would. The comment's contract ("it outlives it") isn't kept by the caller.
Do: kill `cOpen` after `cBuildings`, or `cBuildings.SetOpenGround(NULL)` before `cOpen.Kill()`. Sure. Keeps.

### 1.2 `FindBackDoor` hands `GetCore` a struct that nothing set
`BuildingDoors.cpp:161, 181`
```
SBuildingFeatures	sFeatures;
...
if (!IsBuilt(sPlace.x, sPlace.y, 0) || mcFeatures.GetCore(sPlace.x, sPlace.y, 0, &sFeatures))
```
`GetCore` reads its destination before it writes it: `uiStyle = psDest->uiStyle;` (BuildingFeatures.cpp:601) and
`if ((iStorey == 0) && (psDest->uiUpper == 0))` (:629). `Get` clears the struct first; `FindBackDoor` doesn't.
The result (true or false) doesn't depend on what was read, so the doors are right, but it's a branch on unset
memory (MSan and Valgrind report it). Do: a `CBuildingFeatures::IsCore(x, y)` that asks only whether the cell is
the unit's stair or lift, used by `FindBackDoor`, and by `GetCore` itself; or clear `sFeatures` first. Sure. Keeps.

### 1.3 A lot planned again looks only at the lots before it
`BuildingPlanner.cpp:541` `for (ui = 0; ui < uiLot; ui++)` (`HasNeighbourLike`) and `:615`
`for (ui = 0; ui <= uiLot; ui++)` (`IsLookNear`).

Right on the first pass, where the lots after `uiLot` aren't planned. `PlanAll` then plans lots again for their
gaps (`PlanHigher` -> `PlanAgain` -> `Plan`, :177, :236-255), when every lot is planned. The lot's first look is
by `mpsLot->cRect`, which is now the rectangle with its gaps taken off (`msLeft`, :419-424, :573), so it gets
another look, and that isn't checked against the neighbours with a higher index, which chose theirs against its
old one. The same holds for its kind, and its units may be more or fewer (`GetRowUnits` is by `miLength`).
So two units near each other can have the same look. Do: on a second planning, look at every other lot.
Likely (the code path is certain; how often it shows wasn't counted). Changes (a few looks and kinds).

### 1.4 `IsWay` reads the building before it knows there's a lot (latent)
`BuildingBuilder.cpp:772-778`
```
psLot = mpcLayout->GetLotAt(x, y);
psBuilding = GetBuildingAt(x, y);
GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
if (!IsAtFront(x, y))
```
`IsAtFront` returns false for a cell with no lot (:330), which says `IsWay` was meant to take any cell. But
`GetBuildingAt` has already done `masBuildings.Get(CITY_NONE)` and `GetPlaceInLot` has read through NULL.
Every caller today checks for a lot first (StreetFittings.cpp:348-354, GroundFittings.cpp:587, OpenGround.cpp:271,
BuildingFittings.cpp:669), so it never happens. Do: test the lot first, as `IsAtFront` does. Sure. Keeps.

### 1.5 Members and locals that nothing sets (harmless)
- `BuildingPlanner.cpp:107` `Init` doesn't set `msLeft` (analyser: true). `Plan` sets it before any use (:419).
- `GroundFittings.cpp:143-154` `sBank` is added to `masBanks` with `uiSide`, `uiShape`, `uiRise` and `bHardTop`
  unset wherever `uiBank` is 0 (`FindBank` isn't called). They're only read where `bBank` is true. Clear it first.
- `StreetBuilder.cpp:774, 787` `i` in `OpenKerb` is counted and never read (analyser warning: true). Remove it.
Sure. Keeps.

### 1.6 A cell has one opening, the rooms may give it two (unsure)
`BuildingFeatures.cpp:268-275`: the loop turns a bit of `uiRoofDoors` into `WO_Door` only while
`uiOpening == WO_Window`, so the second bit of a cell with two (two roof doors, or a roof door and a crossing's
door, `BuildingCrossings.cpp:263-264`) stays a window in the pattern while the rooms say there's a door.
`SBuildingFeatures` has one `uiOpening` and one `uiSide`. I didn't find whether `CRoomPlanner` ever gives a cell
two; if it can, people walk through a window there. Unsure. Changes if it happens.

---------------------------------------------------------------------------------------------------------------

## 2. Classes, data structures and ownership

### 2.1 `CBuildingBuilder` is the plan, the builder and a prop placer in one, and six classes need only the plan
Members by job (BuildingBuilder.h:61-71):
- The plan: `masBuildings`, `masCells`, `muiRoomsCutOff`, and the queries `GetBuilding`, `GetCell`, `GetStoreys`,
  `GetFloors`, `IsBuilt`, `GetUnit`, `GetStyle`, `IsSameUnit`, `IsAtFront`, `IsWay`, `IsPost`, `IsForStar`,
  `GetDrop`, `HasBackDoor`, `IsBeforeDoor`, `GetWallPlace`; `StepBuilding` and all of BuildingDoors.cpp finish it.
- What each cell is made from: `mcFeatures` (`CBuildingFeatures`), with the walls made solid, `masSolid` and
  `mabSolid`.
- Building into the grid: `mpcGrid`, `mcMade`, `Build`, `BuildColumn`, `GetMade`, `GetLook`, `ChangeWall`.
- Props: `PutThing`, `PutDesk`, `PutLooseChair`, `HangSigns`, `PutSteps`.

`CBuildingPlanner`, `CBuildingCrossings` and `CRoomPlanner` each take `&masCells` and `&masBuildings` as two raw
array pointers (BuildingBuilder.cpp:79, 92, 94) and each has its own `GetCell` (BuildingPlanner.cpp:730,
BuildingCrossings.cpp:235). `CBuildingFeatures`, `COpenGround`, `CGroundFittings`, `CStreetFittings`,
`CBuildingFittings`, `CCityRecords`, `CPrisonFittings`, `CPropGroups` and `CServiceParking` take the whole builder
and mostly ask the plan's queries.

Do: a class `CBuildingPlan` that owns `masBuildings` and `masCells` and has the queries (they need only the
layout and the ground). `CBuildingPlanner`, the doors, the stepping, `CBuildingCrossings` and `CRoomPlanner` work
on it; `CBuildingFeatures` reads it; `CBuildingBuilder` keeps the grid, `mcMade` and the solid walls. `Init` then
stops being the place where the whole city's buildings are planned (BuildingBuilder.cpp:49-104 runs the planner,
the steps, the doors, the crossings and the room planner inside `Init`); a `Plan()` says it.
`BuildingPlanner.h`'s `SBuiltCell`, `SBuildingUnit`, `SLotBuilding` move to the plan's header. Sure. Keeps.

### 2.2 `CBuildingBuilder`, `CBuildingFeatures` and `COpenGround` point at each other in a ring
`CBuildingBuilder` owns `CBuildingFeatures`, which points back at the builder for the plan (BuildingFeatures.cpp:50)
and at `COpenGround` (:53, set late by `SetOpenGround`). `COpenGround` points at the builder and asks it for
features while it plans (`CanBank`, OpenGround.cpp:277: `GetFeatures` for the yard's fences), at a time when
`mpcOpen` is still NULL, so it gets the answer "without open ground". That works because `CanBank` reads only
`uiWalls`, which doesn't depend on the open ground. It's the reason for 1.1. With 2.1 the ring goes: the open
ground needs the plan and `GetFences`; the features need the plan and the open ground. Sure. Keeps.

### 2.3 The planner writes its results into the layout's lots, and the kind and the storeys are kept twice
`BuildingPlanner.cpp:410-411` `mpsLot->eKind = BK_Shanty; mpsLot->iStoreys = 1;` (the layout's own lot),
`:296` `psLot->iStoreys = iStoreys;`, `:457-461` `psLot->iStoreys = ...` ("Its storeys become those of what's
built").
- `SLayoutLot::iStoreys` is first what the city planner asked for, then what was built. `PlanAll` has to copy
  the asked-for value aside to plan again (`aiStoreys`, :143, :156).
- The kind is `SLayoutLot::eKind` (asked, `BK_Any` or forced) and `SLotBuilding::eKind` (built). Readers use
  either: `GroundFittings.cpp:445` reads the lot's, `BuildingFittings.cpp:133` the building's.
- The highest storey is also each `SBuildingUnit::iStoreys`.
Do: the layout stays as planned (const to the building planner); `SLotBuilding` gets `iStoreys`; the readers of
`psLot->iStoreys` after building (`HangCradle`, `HangScreen` and others outside my part) read the building.
Sure of the facts. Keeps, if every reader is moved.

### 2.4 `SBuildingFeatures` is five structs in one set of fields
BuildingPatterns.h:257-275. By part: `uiThing` is `ERoofThing`, `EIndoorThing`, `EYardThing` or `EStairKind`;
`uiFront` is `EWallFront`, `ROOF_TERRACE` or `LIFT_GOODS`; `uiBlank` is blank walls, a yard's painted lines or a
saw-toothed roof's ends; `uiInside` is inside walls with ways shifted up, or a pitched roof's corners; `uiWalls`
is walls, parapets, fences or a glass lift's glass sides. `GetCore` also uses `uiStyle` as input and output
(BuildingFeatures.cpp:601-602, 633, 638). It's the key of `mcMade`, so it must stay 16 plain bytes. Do: a union of
one small struct per part (storey, roof, stair, lift, yard) over the same bytes, with `uiPart` first, so each
reader names what it means; the bytes and so the patterns stay the same. Likely worth it. Keeps.

### 2.5 The solid walls: a list searched by hand and a flag array beside it
BuildingBuilder.h:69-70 `masSolid` ("in the order they were made so") and `mabSolid` (a bool for each game
cell), `BuildingBuilder.cpp:464-476`: every `GetFeatures` of a flagged cell walks the whole list. The order
doesn't matter (the sides are or-ed, the fan is set). The index is written twice as
`(size)y * mpcLayout->GetWidth() + x` (:464, :553) where `GetCellIndex` is used elsewhere. Do: one
`CHashMapTemplate` keyed by cell and storey to `{uiSides, bFan}`; both arrays go. Sure. Keeps.

### 2.6 `CBuildingFittings` does three jobs, and its file BuildingFittingsGlass.cpp holds parts of all three
- Hanging things on walls: `HangAll` and all it calls, the slum file, and from the glass file `GetOverGlass`,
  `IsOverGlass`, `CanBuildUp`, `BuildUp`, `FindClearPlace`, `FindPlace`, `CanHang`. Uses `mpsLot`, `mpsBuilding`,
  `msCradle`, `meCradle`, `masCrossed`, `mcPlacer`.
- Fans and vents for rooms: `PutGalleyFans`, `PutWorksFans`, `PutGalleyVents`, `PutFanIn`, `PutFansAlong`,
  `CanPutFan`, `IsFanHidden`, `HasFanIn`, `PutVentFor`, `PutVentAt`, `IsClearRoof`. Uses only `mpcBuildings`,
  `mpcGrid`, `mcPlacer` and the rooms.
- The city's windows: `FindWindows`, `AddWindow`, `IsBarred`, `IsByFireEscape`, `GetGlass`. Uses `mpcLayout`,
  `mpcBuildings`, `mpcGrid`, the rooms, and `mpsLot` only for the district (BuildingFittingsGlass.cpp:349).
The second and third use none of the hanging's state. Do: fans and vents to a class of their own beside
`CCityFans` (which is made from the same three pointers, CityFans.h:94); the windows to a finder beside
`CCityWindows`; `GetGlass` to whichever both can call. Sure. Keeps.

### 2.7 The rooms are passed five times and not kept
BuildingFittings.h:87-93: `Init(..., CCityRooms* pcRooms)`, `PutGalleyFans(pcRooms)`, `PutWorksFans(pcRooms)`,
`PutGalleyVents(pcRooms)`, `FindWindows(pcRooms, ...)`, and then through nine protected functions, while
`HangStackSign` gets them by `mpcBuildings->GetRooms()` (BuildingFittingsSlum.cpp:121). `Init` uses its
`pcRooms` without a NULL test (`FindCrossings`, BuildingFittings.cpp:471) though the builder allows no rooms.
The same shape: `CStreetFittings::FitAll(COpenGround* pcOpen, ...)` passes the open ground down to `FitPavement`
where six other pointers are members, and `pasBays` goes through five functions of ScooterBays.cpp;
`CStreetBuilder::mpcBuses` is set by `Park` and read by `IsParking` (StreetBuilder.cpp:376, 461), so `IsParking`
answers differently before and after `Park`. Do: keep each as a member set in `Init` (or by a named setter, as
`SetOpenGround` is). Sure. Keeps.

### 2.8 "The lot being fitted" is hidden input
`CBuildingFittings::mpsLot`, `mpsBuilding`, `msCradle`, `meCradle` (BuildingFittings.h:74-78) are set by the loops
of `HangAll` and `FindWindows` and read by some forty functions (`GetLotChance`, `IsHome`, `IsIndustry`,
`GetDistrictWalls`, `HasRoom`, `IsUnderCradle`, `IsBarred` ...). `CBuildingPlanner` does the same with `mpsLot`,
`msLeft`, `maiGaps`, `mpsBuilding`, `miLength`, `miDepth`, `miStoreysMost`, `mbStreetBehind`, `muiStyle`, `mcRandom`
(BuildingPlanner.h:109-118), and there `mpsLot` is first the layout's lot and then a copy with a smaller
rectangle (:403, :420), which is why `IsSunk` and `FindGaps` take a lot as a parameter and the plans don't.
Do: a small struct for the lot at hand (`SLotAtHand`: lot, building, cradle; the planner's: the lot left, its
length, depth, most storeys, style), made by the loop and held as one member, so it's plain what is per lot and
what is the fitter's own. Likely worth it in the planner, where the two lots are easy to confuse. Keeps.

### 2.9 `COpenGround` keeps a copy of the ground's height
`OpenGround.cpp:359-360` and `:623-624`: `GetCell(x, y)->uiHeight = (uint8)iHeight;
mpcGround->SetCellHeight(x, y, (uint8)iHeight);`. `SOpenCell::uiHeight` is read as a flag ("isn't its lot's":
`IsFree` :380, `PlanParkCell` :520, BuildingFeatures.cpp:816) and compared with its neighbours' (`SinkPark` :633).
`GROUND_NONE` (0xff) is both "none" and a height that could be stored. Do: a bit `bOwnHeight` in `SOpenCell`,
and the height read from the ground maker. Likely. Keeps.

### 2.10 `OT_TreePart` is a tree's cell and a fountain's
OpenGround.h:49, OpenGround.cpp:407 (`PutTwoByTwo` writes it for both). `PlanRoots` (:739) takes every
`OT_TreePart` for a tree and plants dry grass round a fountain's three other cells where those are earth;
`SinkPark` (:633) takes out only trees that stand on two steps. Do: `OT_FountainPart`, or `OT_Part` with the
owner looked up. Sure of the mix-up; unsure it shows (a fountain stands on paths). Changes little or nothing.

### 2.11 Parallel arrays in `PlanAll`
`BuildingPlanner.cpp:143-145`: `aiStoreys`, `aiFloors`, and `auiGaps` (four to a lot, indexed
`uiLot * CS_Max + iSide`), all by lot. Do: one array of `struct { int32 iStoreys; int32 iFloor; uint8
auiGaps[CS_Max]; }`. With 2.3 `iStoreys` goes. Sure. Keeps.

### 2.12 Where no place is given, the trees are in two classes
CityTrees.h:27 says of `CITY_NO_PLACE`: "every kind of tree there are pictures of is as likely as any other".
`CCityTrees` doesn't do that: `Gather` finds nothing for place -1, `HasPlace` is false, and
`CGroundFittings::GetTree` (GroundFittings.cpp:496) falls back to its own table `gauiTrees` (:39-42), which is
the first eleven props of `gasCityTrees` (CityTrees.cpp:40-57) written out again, so 9 of the 15 kinds, and
`PutOpenThing` (:509) to `auiStreet`, three of the six street trees. Do: `CCityTrees::Pick` and `PickStreet`
answer for no place too, from `gasCityTrees`; `gauiTrees`, `auiStreet`, `TREE_KINDS` and the `HasPlace` test in
`GetTree` go. Also: `maasTrees` holds species numbers and every `Pick` finds the row again by comparing Latin
names (`FindCityTree`, :65-77); hold the row. Sure. Keeps only if the no-place pick is written to give the same
eleven; otherwise changes the trees of cities made without a place.

### 2.13 Small things about who holds what
- `CBuildingFeatures` has `Init` and no `Kill` (BuildingFeatures.h:65); `CBuildingBuilder::Kill` doesn't touch
  it. House style wants the pair.
- `CGroundFittings::masBanks` is only alive inside `PutBanks` (GroundFittings.cpp:147-177): a working array held
  as a member.
- `CPropPlacer` holds only the grid. There are five: members of `CBuildingFittings`, `CStreetFittings`,
  `CGroundFittings`, and locals in `HangSigns` and `PutSteps`. Nothing's wrong; they could be one, or the grid's.
- `SRoomCell::uiRoofDoors` also holds the doors of crossings (BuildingCrossings.cpp:263-264). The name says less
  than the field does.
- `eKerb` means two opposite things: for a cell of the road it's the side its pavement is on
  (`IsParking`, `GetParkedKind`), for a cell of the pavement the side its road is on (`GetPavementDepth`,
  `IsWayInBehind`, `GetDistrictBehind`). `GetLotBehind(x, y, eSide)` takes the way to the lot, so
  `PutOnPavement` calls `GetDistrictBehind(x, y, eKerb)` and `GetLotBehind(x, y, GetOppositeSide(eKerb))` for
  the same lot (StreetBuilder.cpp:918-920). Two names would do (`eToRoad`, `eToLot`).
- `PutBridgeCell` (BuildingCrossings.cpp:455-469) fills an `SBuildingFeatures` by hand and adds the pattern
  itself, past the builder's `GetMade`. With 2.1 the builder could make "a storey like this one's" for it.

---------------------------------------------------------------------------------------------------------------

## 3. Duplication

3.1 **`GetSideAlong` exists and isn't called, five times.** `GetSideStep(!IsAlongX(eKerb) ? CS_East : CS_South)`
at ScooterBays.cpp:224, 247, 304 and StreetFittings.cpp:770, 806 is `GetSideAlong(eKerb)` (CitySides.cpp:77).
Sure. Keeps.

3.2 **`IsFarSide` is `!IsSeenSide`, and is in WindowGlass.** `WindowGlass.cpp:57`
`return (eSide == CS_North) || (eSide == CS_West);` against `CitySides.h:39`. By hand as well at
BuildingFittingsGlass.cpp:625, GroundFittings.cpp:337, StreetFittings.cpp:898 (analyser: true, all three), and the
other way round, `(eKerb == CS_South) || (eKerb == CS_East)`, at ScooterBays.cpp:311 and StreetFittings.cpp:817
(`CS_North`/`CS_East` there is a different pair, leave it). `CStreetFittings::IsFaceSeen` (:650) is a third name
for it. Do: keep `IsSeenSide`, drop `IsFarSide`, or move it to CitySides.h. Sure. Keeps.

3.3 **`GetOnlyKerb` exists and `FitPavement` writes it again.** StreetFittings.cpp:505-511 against
ScooterBays.cpp:100-110. Sure. Keeps.

3.4 **The car park's bays are laid out in three places.** `(iAlong - CAR_PARK_LANE) % PARKING_BAY_CELLS == 1`
at ParkingPlaces.cpp:69 and StreetBuilder.cpp:866, and the same rule as `iAcross == 1` in
`CBuildingFeatures::GetCarPark` (BuildingFeatures.cpp:952-955), whose rows (`CAR_PARK_BAY`, `CAR_PARK_BACKS`,
`CAR_PARK_SECOND`, `CAR_PARK_ROWS`, :36-39) are known nowhere else. Do: the layout as functions beside
`CAR_PARK_LANE` in ParkingPlaces (`GetCarParkBay(psLot, x, y)` giving row, place and half), called by all three.
Sure. Keeps.

3.5 **A cell is a prisoner's: three copies.** `static bool IsCell` (BuildingFeatures.cpp:285) and
`(uiRoomKind == RK_Cell) || (uiRoomKind == RK_PrisonCell)` at BuildingFittingsGlass.cpp:335 and :413 (analyser:
true, and a fourth in the tests). Belongs with `gasRoomKinds`. Sure. Keeps.

3.6 **The rooms where things are made: two copies.** `{RK_FactoryFloor, RK_Assembly, RK_Workshop}` at
BuildingFittingsGlass.cpp:518 and TestRoomAir.cpp:476 (analyser warning: true). A function beside the room
kinds. Sure. Keeps.

3.7 **Facts about a lot's use, said several times.** `IsIndustry` (BuildingFittings.cpp:218:
factory, warehouse, power station, data hall), `GetStairKind`'s steel set (BuildingFeatures.cpp:656-660: the same
and prison), `IsGoodsUse` (CityLayout.cpp:124: factory, warehouse), `HasDoubleDoor`'s set (BuildingFeatures.cpp:
218-224), `GetNeonChance`'s switch (BuildingFittings.cpp:240-250), the double door's steel set (:191). `gasLotPlans`
is the table of a use's facts and has none of these. Do: columns in `SLotPlan` (`bIndustry`, `eStair`,
`bDoubleDoor`, `iNeon`), which also answers the analyser's "ELotUse has facts in 28 functions". Likely. Keeps.

3.8 **Facts about `EWallFront`.** `IsLitFront` (BuildingPatterns.cpp:154), the lit form of each shape
(`GetLaidFront`'s switch, BuildingFeatures.cpp:541-548), `IsWallPiece` (BuildingPatterns.h:174, by range),
`IsDarkAt`'s set (BuildingFittings.cpp:868), `psWall->sFeatures.uiFront >= WF_Panel` (:833). Do: a table
`gasWallFronts[WF_Max]` of `{bLit, uiLit, bPiece, bDark}`. Likely. Keeps.

3.9 **The pattern cache is written twice.** `CBuildingBuilder::GetMade` (BuildingBuilder.cpp:486-502) and
`CStreetBuilder::GetMade` (StreetBuilder.cpp:309-322): `mcMade.FindOrAdd`, make the pattern if added, add it to
the grid's patterns (analyser: true). Do: a small template `CPatternCache<SFeatures>` with the maker passed in.
Sure it's the same; small. Keeps.

3.10 **"Behind the pavement" is worked out three times.** `sStep = GetSideStep(eKerb); i = GetPavementDepth(x,
y, eKerb) + 1;` then the cell `x - i * sStep.x, y - i * sStep.y`, in `IsWayInBehind`, `IsAlleyBehind` and
`GetDistrictBehind` (StreetBuilder.cpp:843-845, 880-882, 897-899; analyser: true), and `GetLotBehind` (:401)
finds nearly the same cell another way (the first lot within `PAVEMENT_MOST`). Do: `GetCellBehind(x, y, eKerb)`,
used by all four. Sure. Keeps for the three; `GetLotBehind` don't know (it also starts from the road).

3.11 **`CanBuildUp` and `BuildUp`** (BuildingFittingsGlass.cpp:204, 226) work out the top storey the same way;
`PutFanIn`'s "has a fan already" (:479) is `HasFanIn` (:667) again, a little differently. Small. Keeps.

3.12 **`IsSameUnit` not called**: `mpcBuildings->GetUnit(sNext.x, sNext.y) != mpcBuildings->GetUnit(psWall->x,
psWall->y)` (BuildingFittings.cpp:1010). Small. Keeps.

### The analyser's notes for these files
- True: StreetBuilder.cpp:774 (unused `i`); BuildingFittingsGlass.cpp:518 (value set), :335 and :413 (`IsCell`),
  :625, GroundFittings.cpp:337, StreetFittings.cpp:898 (`IsFarSide`); BuildingPlanner.cpp:107 (`msLeft`, harmless);
  `GetMade` twice; StreetBuilder.cpp:843 (two statements three times); BuildingFittings.h:91-93 and :167 (results
  nobody reads: `PutGalleyFans`, `PutWorksFans`, `PutGalleyVents`, `HangDealerSign`); BuildingFittingsGlass.cpp:372
  (it is `GetStoreyLevel` times `PATTERN_SIZE` plus the base); BuildingFittings.cpp:924
  (`(eSide == CS_South) ? CS_East : CS_South` is what `GetAlongSeen` returns, though here it means "the other
  side that's seen", so a name of its own would be truer than the call); ScooterBays.cpp:224 (see 3.1);
  the `EnumFactScatter` notes (see 3.7, 3.8).
- Half true: ScooterBays.cpp:118/149 (`PutShopBays` / `PutBaysTo` share only the loop over lots);
  BuildingFittingsGlass.cpp:667 against RoomFloor.cpp:914, and :468 (the shared part is "each cell of a room":
  an iterator of `CCityRooms` would serve `PutFanIn`, `HasFanIn`, `IsRoomReached`); GroundFittings.cpp:603,
  StreetFittings.cpp:828, ParkingPlaces.cpp:78 (the shared part is the walk over a cell's props, written 32 times in 21 files of
  the library (by that loop header); `CCityGrid` could have `HasPropThat(x, y, test)`); BuildingDoors.cpp:138/246.
- False: BuildingPatterns.cpp:356 against RoomParts.cpp:36 (same loop over a side, another job);
  BuildingPatterns.cpp:463 against LineBuilder.cpp:710 (two switches on a side); BuildingBuilder.cpp:356 against
  ScooterBays.cpp:277; BuildingDoors.cpp:113 against RoomFurnisher.cpp:1255; BuildingDoors.cpp:268 against
  StreetFittings.cpp:602; GroundFittings.cpp:354 against RoomPlanner.cpp:1065; CityTrees.cpp:69 (`FindCityTree`
  looks in an array of structs, not of texts); the `RepeatedExpression` notes at BuildingPatterns.cpp:310, :587,
  BuildingFeatures.cpp:995, BuildingFittings.cpp:351, :1433, BuildingDoors.cpp:185.
- Ruled out before: the data clumps, BuildingPatterns.cpp:571 (long parameter list), BuildingPlanner.cpp:1156
  /1280, BuildingPatterns.h:239.

---------------------------------------------------------------------------------------------------------------

## 4. Reuse and elegance

4.1 **`PickStyle(auiStyles, sizeof(auiStyles), ...)`**, sixteen times (BuildingPlanner.cpp:1023 ... 1417). Right
only while a style is a byte. `NUM_ROWS` is used everywhere else. Sure. Keeps.

4.2 **Picking by weight is there (`PickWeighted`, `SumWeights`) and chains of thresholds are written beside it.**
`COpenGround::GetEdge` (OpenGround.cpp:768-780: four chains by use), `GetEdgeProp` (GroundFittings.cpp:735-739),
`GetSharedYard` (BuildingFeatures.cpp:904-917), `FitHomeWall` and `FitWorkWall` (BuildingFittings.cpp:796-805,
842-853), `GetWallLayout`'s windows (BuildingFeatures.cpp:466), and `gasStackFittings`' own loop
(BuildingFittingsSlum.cpp:209-217), `gasLying`'s (GroundFittings.cpp:815-836). Do: tables of `{what, weight}`
and the one picker. In `PutLyingThing` the kind of ground (alley, pavement, yard, waste, works) is worked out
again for every row, with the district; work it out once as an index into `uint8 auiOf[5]`. Likely. Keeps if the
tables hold the same numbers.

4.3 **`GetWallLayout` is by the unit alone and is worked out for every cell and level** (BuildingFeatures.cpp:
431-476, nine chances each time; called from `GetLaidFront` for each `GetFeatures` of a wall that's seen). The
ruling leaves the function as it is; holding its result in `SBuildingUnit`, set once by the planner as `uiLook`
is, doesn't change it. Sure. Keeps.

4.4 **A flood fill is written each time.** `CutLoose` (BuildingPlanner.cpp:1231-1271) with the reached bit kept
in `uiUnit` (`STOREY_REACHED 0x80`, a second meaning for the field while it runs), `PaveBanks`
(GroundFittings.cpp:194-221), and outside my part the rooms'. Do: one helper over game cells that takes "may
it spread to this cell" and returns the cells reached. Likely. Keeps.

4.5 **Functions of StreetBuilder.cpp that aren't static and aren't in the header**: `MakeCarriageway`,
`MakeAlley`, `MakePavement` (:73, :120, :132). BuildingPatterns.cpp's are static. Sure. Keeps.

4.6 **8 and `PATTERN_SIZE`** are mixed all through BuildingPatterns.cpp (`FillPattern(psPattern, 0, 0, 0, 8, 8,
...)` at :310, :532, :690, :732 beside `PATTERN_SIZE` at :646), and the window "a frame, and glass one cell
inside it" is written five times (:113-114, :126-128, :192-193, :196-197: `iBottom + (bUpper ? 0 : 1), iTop -
(bUpper ? 1 : 0)`). A `FillFramed(psPattern, eSide, iFrom, iTo, bUpper, uiFrame, uiGlass)`. Sure. Keeps.

4.7 **Long functions that are steps in a row.** `CBuildingBuilder::Init` (plan, step, doors, crossings, rooms);
`CBuildingFeatures::GetStorey` (walls; the front's opening; the back's; the room; the front; the double door);
`CBuildingFeatures::GetRoof` (parapets; saw teeth; pitched; terrace; things); `CBuildingFittings::HasRoom`
(BuildingFittings.cpp:406-454: where it may be, whose ground, how high, the crossing, the placer);
`CStreetBuilder::Park` (:444-503); `COpenGround::PlanParkCell` (a case per plan, each a function).

4.8 **Looked up again and again.** `IsOnCrossing` walks every crossing's cells for each `HasRoom`
(BuildingFittings.cpp:489-503), which `FindClearPlace` calls up to 4 x 9 x 23 times for one prop; a flag by game
cell, as `mabSolid` is, would end the walk for nearly every cell. `PutBayBefore` (ScooterBays.cpp:188-204) reads
the street's features for up to 2,401 cells for each lot of flats, three kinds of lot, each size of bay.
`PutDropRail` asks `GetLotAt(sNext)` four times (GroundFittings.cpp:581-582); `PutEdges` asks `IsOpen` once for
each side. Only while a city is made; not measured.

4.9 **House style.** `abs` (BuildingFittings.cpp:334, 1267; BuildingFittingsGlass.cpp:375, 710;
StreetBuilder.cpp:860, 866) where the rest uses `Absolute`. `bAlongX = (eSide == CS_North) || (eSide ==
CS_South)` (BuildingFittingsGlass.cpp:553) is `!IsAlongX(eSide)`. `GetDitch` uses `CH_WashingLine`
(GroundFittings.cpp:779) as its chance: the only use of that name, which says something else. `IsStreetTree`
tests `uiProp != PR_Max` inside its loop (CityTrees.cpp:193). `COpenGround::Init` adds its cells one by one
(:70-73) where the others use `AddNum`.

---------------------------------------------------------------------------------------------------------------

## 5. Where files belong

Suggested filters: **Buildings / Plan**, **Buildings / Build**, **Buildings / Fittings**, **Streets**,
**Open ground**.

| File | Topic | Filter |
|---|---|---|
| BuildingPlanner | What's built on each lot: kinds, tiers, units, cores, looks. Its header also holds the plan's structs | Buildings / Plan |
| LotPlans | The table of what a use's lots are like | Buildings / Plan |
| BuildingDoors.cpp | Where doors go, and the steps before them: `CBuildingBuilder`'s, no header | Buildings / Plan (the steps: Fittings) |
| BuildingCrossings | Picking walkways and bridges; putting them in the grid; their geometry | Buildings / Plan and Build |
| BuildingBuilder | The plan's queries; building columns into the grid; solid walls; desks, chairs, signs | Buildings / Build |
| BuildingFeatures | What each cell of a lot is made from | Buildings / Build |
| BuildingPatterns | Features to fine cells and props; the styles' table | Buildings / Build |
| BuildingLooks | A building's sheet and tint as one number; tinting a pixel | Buildings / Build (or with the facades) |
| BuildingFittings | Hanging things on walls | Buildings / Fittings |
| BuildingFittingsSlum.cpp | The same for stacks and slum alleys | Buildings / Fittings |
| BuildingFittingsGlass.cpp | Keeping clear of glass; fans and vents; the city's windows | Buildings / Fittings, then split |
| StreetBuilder | Roads' features, their patterns, and parking at the kerb | Streets |
| StreetFittings | Stops, booths, stalls, wires, road works | Streets |
| ScooterBays.cpp | Scooters' places on pavements: `CStreetFittings`', no header | Streets (or with parking) |
| OpenGround | Planning banks, parks, gardens, grass; plants' health | Open ground |
| GroundFittings | Putting banks, trees, edges and what lies about | Open ground |
| CityTrees | Which trees a place has | Open ground |

Files that hold two topics:
- **BuildingFittingsGlass.cpp**: three (2.6). Split into the glass rules of hanging (stays), `RoomFans` (fans and
  vents) and a window finder.
- **BuildingCrossings**: the picker (`CBuildingCrossings`, planning) and `PutCrossings`, `PutWalkwayCell`,
  `PutBridgeCell` (building). `GetCrossingWidth`, `GetCrossingCell`, `GetCrossingFloor` are about `SRoomCrossing`,
  which `CCityRooms` owns, and are called from four other files: they belong beside it. `IsEverybodys` is a fact
  of a room kind: beside `gasRoomKinds`.
- **StreetBuilder.cpp**: the patterns (`MakeCarriageway` ... `MakeStreetPattern`, `GetStreetProp`, `IsWayIn`) would
  be StreetPatterns.cpp, as the buildings have BuildingPatterns; parking at the kerb (`Park`, `IsParking`,
  `GetParkedKind`, `OpenKerbs`, `OpenKerb`) is a topic with ParkingPlaces and ServiceParking.
- **BuildingBuilder.cpp / .h**: see 2.1. `PutDesk`, `PutLooseChair`, `HangSigns` and `PutSteps` are fittings.
- **BuildingPlanner.h**: the plan's structs (`SBuiltCell`, `SBuildingUnit`, `SLotBuilding`) are included by
  nearly everything through BuildingBuilder.h; they want a header of their own (BuildingPlan.h).
- **OpenGround.h**: `EPlantHealth`, `GetAir`, `GetHealth`, `GetHealthIn` are a topic the street fittings and the
  ground fittings both use; with `GetStreetTree` (GroundFittings.h:99, about a tree's props, called from
  StreetFittings.cpp:533) and `IsStreetTree` they'd sit together in CityTrees or a PlantHealth of their own.
- **BuildingLooks**: making and reading the number is the planner's; `TintWall` and `gasWallTints` are painting.
  Small enough to stay one file.

Files that are one class in several: BuildingBuilder.cpp + BuildingDoors.cpp; BuildingFittings.cpp +
BuildingFittingsGlass.cpp + BuildingFittingsSlum.cpp; StreetFittings.cpp + ScooterBays.cpp. Fine as files; in the
filters each set should sit together.

---------------------------------------------------------------------------------------------------------------

## Ownership, a line a class

| Class or struct | Owns | Only points at | Must outlive it |
|---|---|---|---|
| `CBuildingBuilder` | `masBuildings`, `masCells` (the plan); `mcFeatures`; `mcMade`; `masSolid`, `mabSolid` | layout, grid, ground maker (may be NULL), rooms (may be NULL) | All four. The open ground given by `SetOpenGround` should too and doesn't (1.1) |
| `CBuildingFeatures` | nothing | its builder, layout, rooms, open ground (NULL until set) | All; it's a member of the builder it points at |
| `CBuildingPlanner` | `mcRandom` (inited and killed for each lot), `msLeft` (a copy of the lot at hand) | layout (which it writes: 2.3), the builder's `masCells` and `masBuildings`, the lot and building at hand | The builder's arrays; lives only inside the builder's `Init` |
| `CBuildingCrossings` | `masPicked` | layout, the builder's two arrays, ground maker (may be NULL), grid | The same; lives only inside the builder's `Init`. What it picked is copied into `CCityRooms` |
| `CBuildingFittings` | `mcPlacer`, `masCrossed` | layout, builder, grid; the lot and building at hand; the rooms, passed each time (2.7) | All; made and killed inside `CCityMaker::Build` |
| `CStreetBuilder` | `mcMade` | layout, grid, bus lines (NULL until `Park`) | All |
| `CStreetFittings` | `mcPlacer`, `mauiBays` | layout, street builder, building builder, bus lines, grid, trees; the open ground and the bays' array, passed (2.7) | All |
| `COpenGround` | `masCells`, `mauiPlans` | layout, building builder, ground maker (may be NULL; it writes heights into it), layers | All. The building builder points back at it |
| `CGroundFittings` | `mcPlacer`, `masBanks` (only during `PutBanks`) | layout, building builder, open ground, grid, trees | All |
| `CCityTrees` | `maasTrees`, `maiNumTrees` (plain arrays) | nothing | Nothing |
| `SLotBuilding` | its units and tiers by value | nothing | Lives in the builder's array, which never grows after `Init`, so pointers to it stay good |
| `SBuiltCell`, `SBuildingUnit`, `SBuildingFeatures`, `SStreetFeatures`, `SOpenCell`, `SGroundBank`, `SWallCell`, `SHangPlace`, `SSolidWall`, `SWallLayout`, `SLotPlan`, `SBuildingStyle`, `SBuildingKind`, `SStreetFitting`, `SWallTint` | plain data | nothing (tables point at constant names) | Nothing |

No pointer into a BaseLib array is kept across an `Add` of that array in these files: the builder's two arrays
are sized once (BuildingBuilder.cpp:69, 73), `OpenKerbs` breaks out of its walk over a cell's props before the
pattern under them is changed (StreetBuilder.cpp:752), and `masSolid`, `masCrossed`, `masPicked`, `asNext`,
`asCells` and `asPlaces` are read by index. No threads touch these classes.
