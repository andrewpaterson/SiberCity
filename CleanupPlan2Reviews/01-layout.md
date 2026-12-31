# Part 01: the city's layout planning

Files read whole (headers first): BlockDivider, CityChance, CityLayout, CityMap, CityPlanner, CitySides, DealerPlaces,
LayoutDivider, LineBuilder, LineFittings, LinePlanner, ParkingPlaces, PrisonFittings, PrisonPlanner, ServiceParking,
SlumDivider, SlumPlanner, TableRows. Also opened to check a call: CityMaker.cpp (the order of making), CityFormat.h
(`SParkingPlace`), PropPlacer.h, CityGrid.cpp (`GetProps`, `HasProps`), WindowGlass.cpp (`IsFarSide`), StreetFittings.cpp
(the pavement's tries), GroundMaker.cpp:62-77, BaseLib's IntegerHelper.h and StdRandom.h, and the earlier review of this
area (`SiberCity/CleanupPlanReviews/A-layout.md`), so as not to raise what it raised.

Nothing was built or run. Line numbers are of the files as they were on 2026-12-31.

In short: I found no read of freed memory, no pointer kept across an `Add` of its own array, and no Init/Kill fault
in this part. The code that plans is careful (it copies `SLayoutLine` before adding blocks, takes `psRest` again after
`AddBlock`). What is worth doing is under headings 2 and 3: one class that is two, one flag with two meanings, the
district kept in four places, and a dozen small copies.

---

## 1. Real problems

### 1.1 `CityChance.h:91-95`, `StreetFittings.cpp:525-527`: two chance numbers that take an offset have exactly enough room, and nothing checks it
```cpp
CH_PavementPick     = 1202,	//And the try, as the next.
CH_PavementPickLow  = 1210,
CH_PavementDesign   = 1220,
for (i = 0; i < STREET_TRIES; i++)   // STREET_TRIES is 8
	... GetChance(x, y, CH_PavementPick + i) * 100 + GetChance(x, y, CH_PavementPickLow + i)
```
With 8 tries the last numbers are 1209 and 1217: one short of `CH_PavementPickLow` and three short of
`CH_PavementDesign`. A ninth try would make the high half of try 8 the low half of try 0, which is the fault the earlier
review's P3 mended elsewhere. The second half of `EChance` (from `CH_Door` on) is chained with `CHANCE_SIDES`,
`CHANCE_STOREYS` and so on; the first half is numbered by hand with gaps judged by eye (`CH_Desk = 600` and
`CH_LooseChair = 650` both take a level; `CH_OfficeRoom = 940` takes a room).
Do: a `CHANCE_TRIES` in CityChance.h that `STREET_TRIES` is, and `static_assert`s on the gaps of the hand-numbered ones
that take an offset. Renumbering them into the chain would be cleaner but changes every chance.
Sure. The asserts keep the city; renumbering changes it.

### 1.2 `CityPlanner.cpp:1455-1479` `AddMissingUses`: "the city has this many, whatever chance gives" isn't so in a city without the use's district
```cpp
iDistrict = (gasLotUseKinds[iUse].aiWeight[i] > gasLotUseKinds[iUse].aiWeight[iDistrict]) ? i : iDistrict;
...
if ((mpcLayout->GetDistrictOf(psLot) == iDistrict) && (gasLotUseKinds[psLot->eUse].iAtLeast == 0) && (psLot->eUse < LU_Yard))
```
Only lots of the one district where the use is commonest can be changed. The power station's is `CD_Industry`, and
`PlanDistricts` (:1199) gives a city of seven blocks or fewer no industry at all, so such a city has no power station
and nothing says so. The same holds for any use whose one district chance left out. `SLotUseKind::iAtLeast`'s comment
(CityPlanner.h:61) promises more than the code does.
Do: fall back to the next commonest district (sort the districts by weight and go down them), or say in the comment
that it's "if the city has that district".
Sure of the path; I don't know whether anything needs a power station to exist. Mending it changes small cities only.

### 1.3 `ServiceParking.cpp:246` `IsWayOut`: a lot on an arterial never has a "way out"
```cpp
return mpcLayout->IsInside(sCell.x, sCell.y) && (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Street) && !mpcGrid->HasProps(...
```
The walk goes over the pavement and then wants `CG_Street` exactly. `MoveToStreets` (CityPlanner.cpp:1347) is content
with `eFrontRoad <= CG_Street`, which lets a police station or a clinic front an arterial. For those the first pass
of `ParkIn` parks nothing, and every vehicle is parked by the second pass, which only asks `IsPavementClear` and never
looks at what's in the road.
Do: if it's meant, say so in the comment; if not, `<= CG_Street`.
Unsure which was meant. Changing it changes where the city's own vehicles stand.

### 1.4 `CityLayout.cpp:356`, `:686`: indices cut to 16 bits with no check
```cpp
uiRoad = (uint16)masRoads.NumElements();
uiLot = (uint16)masLots.NumElements();
```
`CITY_NONE` is 0xffff and `SLayoutCell::uiLot`, `uiRoad` and `uiDistrict` are `uint16`. Nothing stops a 65,535th lot;
it would be stored as `CITY_NONE` and the next as 0. A city of a square kilometre has a few thousand lots, so this needs
a city many times larger than any made today. The earlier review's P4 was the same for bus lines.
Do: one check where the planner starts (or in `AddLot`/`AddRoad`) that logs and stops.
Sure there's no check; it doesn't happen at today's sizes. Keeps.

### 1.5 Comments that state an order `CCityMaker::Build` doesn't keep
- `PrisonFittings.h:30`: "It's put there before anything else is, so that the rest keeps out of its way."
- `LineFittings.cpp:52`: "Everything's been built, and no other props are there."
- `ServiceParking.h:29`: "before anything else is put there".

`CityMaker.cpp:242-262` puts the bus stops, the parked vehicles, the service vehicles, then the lines' fittings, then
the hung signs, and only then the prison's. Each class copes (they ask `CanPut`/`HasProps`), so nothing breaks; the
comments mislead whoever moves a step.
Sure. Keeps.

---

## 2. Classes, data structures and ownership

### 2.1 `LinePlanner.h:52-70`: `CLinePlanner` is two classes, and only one of them is a divider
```cpp
class CLinePlanner : public CLayoutDivider
	void AddLines(...);  bool FindCorner(...);  SLayoutLine* FindLine(...);  void AddBlocks(void);  void AddStations(void);
	void Divide(uint16 uiBlock);  ... DivideCanal, DivideRailway, DivideMotorway, OpenSlip
```
`AddLine`, `AddLines`, `FindCorner`, `FindLine`, `IsTaken`, `AddBlocks`, `AddLineBlocks` and `AddStations` use
`mpcLayout` and nothing else: not `mpcRandom`, `muiBlock`, `mcBlock` or `mbAlongX`. `Divide`, `DivideCanal`,
`DivideRailway`, `DivideMotorway` and `OpenSlip` use all of the divider and none of the first group. So `CCityPlanner`
holds it as a member for its whole life (`mcLines`, CityPlanner.h:93), while the other two dividers are locals of
`PlanBlocks` (CityPlanner.cpp:928-929).
Do: `CLinePlanner` (not a divider: a layout pointer, places the lines, their blocks and stations) and
`CLineDivider : public CLayoutDivider`, made in `PlanBlocks` beside `CBlockDivider` and `CSlumDivider`. Then all three
dividers have one shape: `Init(layout, random)`, `Divide(block)`.
Sure. Keeps (the random numbers are drawn in the same order).

### 2.2 `CityLayout.h:109` `SLayoutBlock::bDocks` means two things
```cpp
bool bDocks;		//It's on the canal's basin.
psBlock->bDocks = bDocks;                                              // CityPlanner.cpp:888: the land block beside the basin
mpcLayout->AddBlock(&cRect, sLine.eKind, uiLine)->bDocks = iDeeper > 0;   // LinePlanner.cpp:210: the canal's block that IS the basin
```
`PlanDistricts` (:1196, :1213) wants either. `IsDockWater` (LineBuilder.cpp:143), `DivideCanal` (:337) and `MoorAll`
want the water. `PlanPrison` and `FindSlumPlace` want the land. `GroundMaker.cpp:72` has to add
`eLine != LK_None &&` to tell them apart.
Do: `bBasin` on the canal's block and `bDocks` on the land's, or one small enum.
Sure. Keeps.

### 2.3 A block's district is kept in four places
- `SLayoutBlock::eDistrict` (the kind) and `SLayoutBlock::uiDistrict` (which district, whose `eKind` is the same kind).
- `SLayoutLot::uiDistrict`, copied from the block when the lot is added (`CityLayout.cpp:690`).
- `SLayoutCell::uiDistrict`, stamped by `SetDistricts` (:744).

There are two ways from a lot to its kind, and both are used: `GetDistrictOf(psLot)` (block's `eDistrict`, 20 callers
with `GetDistrictAt`) and `GetDistricts()->Get(psLot->uiDistrict)->eKind` (CityMap.cpp:320). The lot's copy is right
only if the block was labelled before the lot was added; `PlanDistricts` runs before `PlanBlocks`, so the planner is
fine, but whoever builds a layout by hand (the earlier review's P2, `MakeKinds`) has to know.
Do: the lot keeps `uiBlock` only, and `CCityLayout` gives `GetDistrictOf` and `GetDistrictIndexOf`; the cell's copy is a
fair cache and can stay. `eDistrict` on the block is needed while districts are picked, before there are any
`SLayoutDistrict`s; say so in its comment.
Likely. Keeps (CityRecords.cpp:221 copies the lot's index to the file and would ask the layout instead).

### 2.4 `CityLayout.h:102-112`: `SLayoutBlock` carries the planner's working notes
`bArterial` is set at CityPlanner.cpp:887 and read once, at :1147 (`PickDistrict`). Nothing else in the library reads
it. `CutBlock` (CityLayout.cpp:618) copies it to the cut block although by then nobody will ask, and it may not be true
of the cut. `eLine` repeats `GetLines()->Get(uiLine)->eKind`.
Do: `bArterial` becomes an array in `CCityPlanner` beside the blocks while districts are picked, or stays with a
comment that it's the planner's. Low value.
Sure of the uses. Keeps.

### 2.5 `CityPlanner.h:91-92`, `CityPlanner.cpp:223-539`: a start and an end kept as the x and y of a point
```cpp
CArrayTemplate<SInt32Vec2>	masAcross;			//Where the superblocks start and end, by x and by y.
cRect.Init(0, masDown.Get(ui - 1)->y, mpcLayout->GetWidth(), masDown.Get(ui)->x);    // :262
if (sPiece.y - sPiece.x <= msLimits.iBlockMax)                                         // :471
for (i = psPiece->x + iLeast; i <= psPiece->y - iWidth - Greater(iLeast, iLeastAfter); i++)   // :399
```
In `CutAxis`, `PlanArterials`, `PickLines`, `PickPlace`, `CanTurn`, `CutAcross` and `SplitByLines`, `.x` is "from" and
`.y` is "to" along one axis, next to rectangles whose x and y are real.
Do: `struct SSpan { int32 iFrom; int32 iTo; }` with `GetLength()`, in CitySides.h, which is where along and across live.
Sure. Keeps.

### 2.6 `CityPlanner.h:87-88`: the corner's streets are a count that's 0 or 2, and are worked out twice
```cpp
CInt32Rect	macCornerStreets[2];
int32		miCornerStreets;
GetCornerStreets(macSuperblocks.Get(ui), &cFirst, &cSecond, macCornerStreets);   // :558, FindCornerStreets
bTurned = TurnCorner(&cRect, &cFirst, &cSecond);                                 // :632, SplitAtCorner
GetCornerStreets(pcRect, pcFirst, pcSecond, acStreets);                          // :635, turns the same three again
```
`SplitAtCorner` doesn't use the member; it calls `GetCornerStreets` again into a local, and that calls `TurnCorner` a
second time on copies.
Do: `mbCornerStreets`, and `SplitAtCorner` lays `macCornerStreets`. `GetCornerStreets` then has one caller and no
`pacStreets` parameter.
Sure. Keeps.

### 2.7 `LineBuilder.h:44-46`: `mbTurned` is a copy of the line's way in two functions and something else in a third; `mpsLine` is left stale
```cpp
mbTurned = mpsLine->bAlongX;                 // Build :90, BuildStation :814
mbTurned = IsAlongX(psLot->eFront);          // BuildSlip :694, with mpsLine still the last line of Build's loop
sCell.Init(mpsLine->cRect.GetLeft() + (mbTurned ? iAlong : iAcross), mpsLine->cRect.GetTop() + (mbTurned ? iAcross : iAlong));   // GetCell :341
```
`GetCell` is `GetCellAlong(&mpsLine->cRect, mpsLine->bAlongX, iAlong, iAcross)` (CitySides.h:59), and
`iLength = mbTurned ? GetWidth() : GetHeight()` (:91) is `GetLength`. In `BuildSlip` a call of `GetCell` would quietly
use the wrong line; today none is made.
Do: `GetCell` calls `GetCellAlong`; `BuildSlip` sets `mpsLine = NULL`; the comment on `mbTurned` says "whether the
pattern being made is turned", which is what `Fill` uses it for.
Sure. Keeps.

### 2.8 `PrisonFittings.cpp:79`, `:105`: a member used as a loop variable so that helpers see it
```cpp
miWallIn = PickWallIn(psLot);                                               // FitAll
for (miWallIn = WALL_IN_LEAST; miWallIn <= WALL_IN_MOST; miWallIn++)        // PickWallIn: GetRimCell reads the member
```
`PickWallIn` changes the member to try each distance through `GetRimCell`, returns the best, and the caller assigns the
member again.
Do: `GetWallRect(psLot, iWallIn)` and `GetRimCell(&cWall, eSide, iAlong)`; `FitAll` works the wall's rectangle out
once a prison and passes it to `FitTowers`, `FitWall` and `FindGate`. `GetRimCell`'s switch is then
`GetCellInFrom(&cWall, eSide, iAlong, 0)` (CitySides.h:61).
Sure. Keeps.

### 2.9 The layout's cells and records are written from outside it
```cpp
psCell->uiMarks |= (psCell->uiRoad != CITY_NONE) ? LAYOUT_LINE : 0;                 // LinePlanner.cpp:219-220
psCell->uiMarks |= LAYOUT_WATER | LAYOUT_LINE;                                      // LinePlanner.cpp:361
psCell->uiGround = CG_Arterial;  psCell->uiMarks = (uint8)(LAYOUT_LINE | LAYOUT_CROSSING | ...);   // LinePlanner.cpp:482-483
mpcLayout->GetRoads()->Get(uiRoad)->bArcade = bArcade;                              // LayoutDivider.cpp:112
mpcLayout->GetLots()->Get(uiLot)->eUse = eUse;                                      // LayoutDivider.cpp:128, CityPlanner.cpp:951
```
`CCityLayout` stamps roads and lots itself (`StampPavement`, `StampCarriageway`, `AddLot`) but hands out
`SLayoutCell*` for the rest. `OpenSlip` turns pavement into carriageway cell by cell, a rule about ground that the
layout doesn't know it has.
Do: `CCityLayout::MarkCells(const CInt32Rect*, uint8 uiMarks)`, `OpenCarriageway(rect, bAlongX, marks)`,
`AddRoad(eKind, bAlongX, rect, bArcade = false)` and `AddLot(rect, uiBlock, eUse = LU_Vacant)`. `GetCell` can then be
const for everybody but the layout.
Likely. Keeps.

### 2.10 What's known of a line at a cell is spread over three files, and callers include a planner or a builder to ask
- LineBuilder.h:78-82: `IsCanalWater`, `IsDockWater`, `IsMotorwayPier`, `IsMotorwayOpen`, `IsStationStairs`. They take
  a `CCityLayout*` only, and are called from BuildingBuilder, GroundMaker, StreetBuilder, StreetFittings and
  LineFittings.
- LinePlanner.h:73-78: `GetSlipClimb`, `GetSlipRise`, `IsSlipTop`, `GetMergeWidth`, `GetMergePast`, with `SLIP_*`,
  `PLATFORM_LENGTH`, `STATION_STAIRS`. Called from CityTraffic and LineBuilder; none is planning.
- CityMap.cpp:203 `GetMapLine` (which line's deck is over a cell), and CityLayout.h:250-253 `IsLineUse`,
  `GetDeckWidth`, `GetLineHeight`, `gasLineKinds`.

Do: one `CityLines.h/.cpp` ("a line's shape": the kinds' table, the slip road's and station's measures, and every
query that takes a layout and a cell). `PIER_EVERY` moves there with `IsMotorwayPier`. CityTraffic then doesn't include
the planner, nor StreetBuilder the builder.
Sure. Keeps.

### 2.11 `CityMap.cpp:203`, `CityPlanner.cpp:107`, `:980`: three free functions that are neither static nor declared
`GetMapLine`, `BlockCostLess` and `GetDepthWeight` are in no header and no other file names them (searched all of
SiberCity). They have external linkage with plain names.
Do: `static`, or `GetMapLine` goes to 2.10's file and is declared.
Sure. Keeps.

### 2.12 `CityFormat.h:357` `SParkingPlace::uiKeptFor` is a vehicle kind or a code, and "for scooters" is three values
```cpp
bool IsForScooters(uint8 uiKeptFor) { return (uiKeptFor == VK_Scooter) || (uiKeptFor == PARKING_FOR_SCOOTERS) || (uiKeptFor == PARKING_FOR_CALLS); }   // ParkingPlaces.cpp:108
```
One byte holds an `EVehicleKind` (the city's own, and scooters), or one of seven `PARKING_*` codes counted down from
0xff. "What may stand here" and "why it's kept" share it. It's in the file's format, so it stays as it is unless the
format is changed; the two helpers in ParkingPlaces.cpp are the right place for the knowledge, and a third
(`GetKeptVehicle(uiKeptFor)`, the kind or `VK_Max`) would finish it.
Sure of what it is; no change proposed to the field. Keeps.

### 2.13 Smaller
- `CityMap.h:57`: `DrawCityMap(..., CCityLayers* pcLayers = NULL)` dereferences `pcLayers` for five of the seven
  colourings (`GetLayerColour`, :466-469). The one caller with a layer map passes it (CityWindow.cpp:942). No default,
  or an early return. Sure; keeps.
- `LayoutDivider.h:46-47`, `BlockDivider.h:67-68`, `SlumDivider.h:38`: `HasLowRoad()`, `HasHighRoad()`, the block's
  length and its depth are worked out by the caller and passed down as parameters (`DivideByAlley(iLength, iDepth,
  HasLowRoad(), HasHighRoad())`). They're facts of the block `Start` was given: `miLength`, `miDepth`, `mbLowRoad`,
  `mbHighRoad` set in `Start`. This is the analyser's note at BlockDivider.cpp:62, and it's true. Sure; keeps.
- `SLayoutStation` has no `bAlongX`; five places fetch `GetLines()->Get(psStation->uiLine)->bAlongX` first
  (LineBuilder.cpp:231, :814, LineFittings.cpp:466, CityRides.cpp:272 by the analyser). A
  `CCityLayout::IsStationAlongX(psStation)`. Sure; keeps.

---

## 3. Duplication

### 3.1 `PrisonPlanner.cpp:64-97`, `SlumPlanner.cpp:124-185`: the same job twice, with the same numbers under two names
```cpp
#define PRISON_REST_LEAST 28      #define SLUM_REST_LEAST 28
#define PRISON_CUT        2       #define SLUM_CUT        2
iWorth = GetPrisonWorth(psBlock) * pcRandom->Next(85, 115);        sPlace.iWorth = GetWorth(pcLayout, &sPlace) * pcRandom->Next(85, 115);
iLength = Greater(PRISON_GROUND / Lesser(w, h), PRISON_SHORTEST);  sPlace.iLength = Greater(iCells / Lesser(w, h), SLUM_SHORTEST);
```
Both go through the blocks, leave out lines and docks, score by district, take the best with 15% of luck, work a
length out from an area and the block's short side, and call `CutBlock` with a two-cell alley, leaving 28.
`Lesser(GetWidth(), GetHeight())` and `Greater(...)` of a block are written nine times between the two.
Do: one file ("what's cut off a block"), with `BLOCK_CUT_ALLEY`, `BLOCK_REST_LEAST`, `GetCutLength(psBlock, iCells,
iShortest)` and a shared loop that takes the worth as a function. The random numbers must be drawn in today's order.
Likely. Keeps if the order is kept.

### 3.2 The nearest lot that passes a test, four times, and the distance between two lots
```cpp
iFar = abs(psOther->cRect.GetLeft() - psLot->cRect.GetLeft()) + abs(psOther->cRect.GetTop() - psLot->cRect.GetTop());   // CityPlanner.cpp:1356, :1409
bFits = Absolute(psTall->cRect.GetLeft() - psLot->cRect.GetLeft()) + Absolute(psTall->cRect.GetTop() - ...) >= PLANNER_TALL_APART;   // :1558
... (abs(psOther->cRect.GetLeft() - psLot->cRect.GetLeft()) + abs(psOther->cRect.GetTop() - psLot->cRect.GetTop()) < DEALERS_APART)    // DealerPlaces.cpp:110
```
`MoveToStreets` (:1332-1373) and `ShowStations` (:1383-1423) are the same two loops with a different test and the same
swap of uses at the end.
Do: `int32 GetLotsApart(const SLayoutLot*, const SLayoutLot*)` in CityLayout, and in the planner
`SLayoutLot* FindNearestLot(SLayoutLot* psFrom, bool (CCityPlanner::*IsFit)(SLayoutLot*))` used by both.
Sure. Keeps.

### 3.3 "Which way is it longer", then its length and breadth
```cpp
bAlongX = psLot->cRect.GetWidth() >= psLot->cRect.GetHeight();
iLength = GetLength(&psLot->cRect, bAlongX);
iWidth = GetBreadth(&psLot->cRect, bAlongX);
```
LineFittings.cpp:144-146, :244-246, :274-276 (the analyser's note at :145: true); the first line also at
SlumPlanner.cpp:93, CityLayout.cpp:602, LayoutDivider.cpp:71, GroundFittings.cpp:783 and CityGangs.cpp:476. The pair
`Lesser(w, h)` / `Greater(w, h)` for the same two numbers: PrisonPlanner.cpp:43, :83, :94, :95, SlumPlanner.cpp:140,
:142, DealerPlaces.cpp:52, CityPlanner.cpp:1553.
Do: in CitySides.h, `bool IsLongAlongX(const CInt32Rect*)`, `int32 GetLongSide(const CInt32Rect*)`,
`int32 GetShortSide(const CInt32Rect*)`.
Sure. Keeps.

### 3.4 `WindowGlass.cpp:57` `IsFarSide` is `!IsSeenSide`, and lives in the windows' file
```cpp
bool IsFarSide(ECitySide eSide) { return (eSide == CS_North) || (eSide == CS_West); }        // WindowGlass.cpp
inline bool IsSeenSide(int32 iSide) { return ((1 << iSide) & SEEN_SIDES) != 0; }               // CitySides.h:39, east and south
return ((eSide == CS_North) || (eSide == CS_West)) ? iAcross : ...                             // CitySides.cpp:154, :162
```
Two helpers for one fact, with ten callers of the one in WindowGlass across AreaMarks, AreaPanes, Guide, PictureStore
and BuildingFittingsGlass, and CitySides.cpp writes the test out because it can't include the windows.
Do: `IsFarSide` moves to CitySides.h as `!IsSeenSide(iSide)`, and CitySides.cpp :154 and :162 call it. The analyser's
two notes there are true. Its note at PrisonFittings.cpp:187 is the same expression choosing a corner of a rectangle,
and is better left.
Sure. Keeps.

### 3.5 `BlockDivider.cpp:45`: the slum's row of `gasBlockKinds` is never read, and says what SlumDivider.cpp says again
```cpp
{{5,	7},		30,	0},		//The slum, which is CSlumDivider's.
#define SLUM_LOT_LEAST 5   #define SLUM_LOT_MOST 7   #define SLUM_GAPS 30     // SlumDivider.cpp:30-33
```
`gasBlockKinds` is read at BlockDivider.cpp:158, :209 and :243 only, all in `CBlockDivider`, which `PlanBlocks` never
calls for a slum (CityPlanner.cpp:944). Change one and the other still says the old number.
Do: `CSlumDivider` reads `gasBlockKinds[CD_Slum]`, or the row is zeros with the comment.
Sure. Keeps.

### 3.6 "So many times in a hundred" is written 13 times and named twice
```cpp
bool CBlockDivider::IsLikely(int32 iPercent) { return mpcRandom->Next(0, 99) < iPercent; }    // BlockDivider.cpp:308
bool CPeoplePlan::IsLikely(int32 iPercent) { return mcRandom.Next(0, 99) < iPercent; }        // PeoplePlan.cpp:124
if (... && (mpcRandom->Next(0, 99) < SLUM_GAPS))                                               // SlumDivider.cpp:230
```
Nine more in BuildingPlanner, RoomFurnisher, RoomPlanner and RoomPlannerShops.
Do: at the least `IsLikely` moves up to `CLayoutDivider`. Better a free `bool IsLikely(CRandom*, int32 iPercent)` in
CityChance.h for all of them (BaseLib's `CRandom` has only `Next`).
Sure. Keeps.

### 3.7 "Standing on the ground there" is worked out by every caller of the placer
```cpp
mcPlacer.PutThing(sCell.x, sCell.y, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT, PR_LockGate, ...);   // LineFittings.cpp:254
return mcPlacer.PutThing(sCell.x, sCell.y, mpcGrid->GetGroundHeight(sCell.x, sCell.y) + PROP_FOOT + iUp, uiProp, uiTurn);   // PrisonFittings.cpp:168
```
26 times in 9 files: LineFittings 6, StreetFittings 7, ServiceParking 5, PrisonFittings 2, BuildingFittings 2 and four
more. `CPrisonFittings::Put` is the wrapper the others lack.
Do: `CPropPlacer::PutOnGround(SInt32Vec2 sCell, uint16 uiProp, uint8 uiTurn, int32 iUp = 0)` and
`CanPutOnGround`; `CPrisonFittings::Put` goes.
Sure. Keeps.

### 3.8 `DealerPlaces.cpp`: a showroom is made twice and scored twice
```cpp
psBest->eUse = LU_Shops;  psBest->eKind = BK_Showroom;  psBest->iStoreys = 2;  psBest->eDealer = eDealer;      // :163-166 and :287-290
iWorth += (psLot->eUse == LU_Shops) ? 80 : ((psLot->eUse == LU_Vacant) ? 40 : 0);
iWorth += IsSeenSide(psLot->eFront) ? 80 : 0;                                                                   // :89-90 and :246-247
(eDistrict == CD_DenseCommerce) || (eDistrict == CD_LightCommerce)                                              // :92, :248, StreetBuilder.cpp:919
```
Also `psPark->cRect.GetWidth() * psPark->cRect.GetHeight()` (:88, :141) where CityLayout.cpp:756 uses `GetArea()`.
Do: `static void MakeShowroom(SLayoutLot*, EDealer)`, `static int32 GetShopWorth(const SLayoutLot*)`, and
`IsCommerce(ECityDistrict)` with the districts (see 4.4).
Sure. Keeps.

### 3.9 Along-and-across helpers that exist and aren't called
- CityPlanner.cpp:714-725 `SplitSuperblock` builds the two halves and the street for each way by hand, six `Init`s;
  `CutBlock` (CityLayout.cpp:613-620) does the same cut with three `InitAlong`s.
- LinePlanner.cpp:283-290 `AddStations`: an `if (bAlongX)` with two `Init`s that are one `InitAlong`.
- LineFittings.cpp:478-479 `FitStation`: two nested ternaries that are
  `GetCellAlong(&psStation->cRect, bAlongX, iAlong + iTry, (i == 0) ? 0 : GetBreadth(...) - 1)`.
- LineBuilder.cpp:341 `GetCell` is `GetCellAlong` (2.7).
- LinePlanner.cpp:575 is `GetSideOn(bAlongX, iWay == 0)`, and LineBuilder.cpp:749 is `GetSideOver(mbTurned, bMirror)`:
  both analyser notes are true.
- LineFittings.cpp:287, :612, :615: `+ 2` on a side is `GetOppositeSide`.

Sure. Keeps.

### 3.10 `DealerPlaces.cpp:61` `AreLotsBeside`, `CityPlanner.cpp:1056` `AreNeighbours`: two rectangles' gap on each axis, twice
```cpp
iAcross = Lesser(pcRect->GetRight(), pcOther->GetRight()) - Greater(pcRect->GetLeft(), pcOther->GetLeft());     // overlap; 0 is touching
iGapX = Greater(pcFirst->GetLeft(), pcSecond->GetLeft()) - Lesser(pcFirst->GetRight(), pcSecond->GetRight());   // the same, negated
```
Do: `SInt32Vec2 GetGapBetween(const CInt32Rect*, const CInt32Rect*)` in CitySides (or on `CInt32Rect`); "beside" is a
gap of 0 one way and less than 0 the other, "neighbours" a gap up to an arterial's width.
Likely. Keeps.

### 3.11 Smaller copies
- `CLineFittings::IsClear` (LineFittings.cpp:399) and `CServiceParking::IsClear` (ServiceParking.cpp:341) start with
  the same three tests (inside, the cell's lot is this lot, no props).
- A game cell's middle fine cell, `x * PATTERN_SIZE + PATTERN_SIZE / 2`: 17 times in 12 files, three of them in
  ServiceParking.cpp (:238-239, :265) and one in LineFittings.cpp:400. `GetFineMiddle(int32 iCell)` in FinePattern.h.
- PrisonFittings.cpp:235 and :257 both say `(eFront == CS_North) || (eFront == CS_East)` for "the gate's second cell
  is the next one along": `FindGate` could return both cells.
- `mpcLayout->GetBlocks()->Get(psLot->uiBlock)` (CityPlanner.cpp:1315, :1508, LineFittings.cpp:89 and others):
  `CCityLayout::GetBlockOf(psLot)`, beside `GetDistrictOf`.

Sure. Keeps.

---

## 4. Reuse and elegance

### 4.1 `CityLayout.h:247-248` `Lesser`, `Greater`: the library's min and max are declared in the layout's header
731 calls in 153 files. BaseLib's IntegerHelper.h has `Min` and `Max` for `size` only. Many files include
CityLayout.h for nothing else.
Do: `int32` overloads beside `Min`/`Max` in BaseLib (the names can stay as wrappers), or a small header of their own in
SiberCityLib. A `Clamp(i, iLeast, iMost)` would replace the many `Lesser(Greater(i, a), b)` (BlockDivider.cpp:122,
:162, SlumDivider.cpp:59, :104, LinePlanner.cpp:507).
Sure. Keeps.

### 4.2 Cutting a length into pieces within limits is in three places
`GetRandomCut` (CityLayout.cpp:170, a free function of the layout's file that takes no layout), `GetFewestPieces`
(CityPlanner.cpp:204, static), `CanCut` and `CanEnd` (CityPlanner.cpp:661-681, members that use two limits).
`CBlockDivider::DivideStrip` (:211-213) works its fewest and most pieces out again by hand.
Do: one small file ("cuts of a length") with a `struct SCutLimits { int32 iMin; int32 iMax; int32 iGap; }` and
`GetFewestPieces`, `GetMostPieces`, `CanCut`, `GetRandomCut` on it. `SLotLengths` (BlockDivider.h:27) is that struct
without the gap.
Likely. Keeps.

### 4.3 `CityPlanner.cpp` is 1,575 lines and three stages that share almost nothing
- Streets, :204-917: `CutAxis` to `RoadRunsBeside`. Members: `macSuperblocks`, `masAcross`, `masDown`,
  `macCornerStreets`, `mcLines`, the block limits.
- Districts, :969-1271: `GetDepthPercent` to `LabelDistricts`. Members: none but the layout, the random numbers and the
  two industry limits (and `muiPrison`, which it only hands on).
- Uses, :1278-1574: `PlanUses` to `RaiseTall`. Members: none but the layout, the random numbers and the three storey
  limits.

Do: at the least three files (`CityPlannerStreets.cpp`, `CityPlannerDistricts.cpp`, `CityPlannerUses.cpp`), as the
earlier clean-up did for `CCityBehaviour`. They'd also split into three classes with no shared state but the random
number generator; `GetDepthPercent` is the one function two of them call.
Likely. Keeps.

### 4.4 What each district and each use is like is asked by chains of `==` in seven places
```cpp
case CD_LightHousing: return 90; case CD_DenseHousing: return 70; case CD_LightIndustry: return 120; case CD_Industry: return 110;   // SlumPlanner.cpp:50
case CD_Industry: iWorth = 200; case CD_LightIndustry: iWorth = 160; case CD_LightHousing: iWorth = 90;                              // PrisonPlanner.cpp:48
bLight = (eDistrict == CD_LightCommerce) || (eDistrict == CD_LightHousing) || (eDistrict == CD_LightIndustry);                        // CityPlanner.cpp:1513
return (eUse == LU_School) || (eUse == LU_Clinic) || (eUse == LU_Police) || (eUse == LU_PowerStation) || (eUse == LU_Prison);         // CityMap.cpp:246
case LU_Police: return VK_Police; case LU_Clinic: return VK_Ambulance; case LU_Warehouse: return VK_RubbishTruck;                     // ServiceParking.cpp:37
```
and `IsLotForDealer` (DealerPlaces.cpp:47), the commerce test (3.8). The analyser's EnumFactScatter note for
`ECityDistrict` is true. `gasDistrictKinds` and `gasLotUseKinds` are already tables by those enums, with a
`static_assert` each.
Do: columns: `iSlumWorth`, `iPrisonWorth`, `bLight`, `bCommerce` in `SDistrictKind`; `bLandmark`, `uiServiceVehicle`,
`bForDealer` in `SLotUseKind`. The tables then move out of CityPlanner.cpp to where `ECityDistrict` and `ELotUse` are
described (CityLayout or a `CityKinds.cpp`), with the names and the map's colours as two more columns (the earlier
review's S3 asked for the names).
Likely. Keeps.

### 4.5 `ServiceParking.cpp:294-302`: two passes written as one loop with a remainder
```cpp
for (i = 0; i < 2 * (GetLotDepth(psLot) - 1); i++)
{
	iBack = i % (GetLotDepth(psLot) - 1);
	... ((i != iBack) ? IsPavementClear(sNose, psLot->eFront) : IsWayOut(sNose, psLot->eFront))
```
`i != iBack` means "this is the second pass". (A lot one cell deep makes no pass, so the remainder never divides by 0.)
Do: `for (iPass = 0; iPass < 2; iPass++) for (iBack = 0; iBack < iDepth - 1; iBack++)`, and
`bool bStraightOut = iPass == 0`.
Sure. Keeps.

### 4.6 From the earlier review, still as they were
One line each, as they were raised then and step "A D2-D12" is marked built:
- LinePlanner.cpp:265 `iAway = (iAway < 0) ? -iAway : iAway;` is `Absolute` (its D12).
- LinePlanner.cpp:413, :451 `DivideMotorway`: `iWidth` is the motorway's and then a margin, and :455 needs
  `gasLineKinds[LK_Motorway].iWidth` again (its S6).
- LineFittings.cpp:303, :354 `PutQuayThings`, `PutCranes`: each walks every cell and four sides for a few hundred quay
  cells (its S9). One walk, or over the canal's lots' rims.
- LineBuilder.cpp:234 `IsStationStairs` and :825-831 `BuildStation` each say where the stairs are (its D10).

---

## 5. Where files belong

| File | Topic | Notes |
|---|---|---|
| CityLayout.h/.cpp | Layout: the plan's data (cells, roads, blocks, lots, districts, lines, stations) | Holds three more things that should leave: `Lesser`/`Greater` (4.1), `GetRandomCut` (4.2), and the lines' `gasLineKinds`, `GetDeckWidth`, `GetLineHeight`, `IsLineUse`, `LINE_LANE_WIDTH`, `SLIP_WIDTH`, `QUAY_WIDTH` (2.10). |
| CitySides.h/.cpp | Layout: sides, along and across | Gains `IsFarSide`, `IsLongAlongX`, `SSpan`, the gap between rectangles. Could be "Geometry" if the filters have one. |
| CityChance.h/.cpp | General: chance by place, picking by weight | Used by every part; not layout. Gains `IsLikely`. |
| TableRows.h | General: one macro | With CityChance, or in BaseLib. |
| CityPlanner.h/.cpp | Planning: the stages | Three files or classes (4.3); its two tables go with the kinds (4.4). |
| LayoutDivider, BlockDivider, SlumDivider | Planning: dividing blocks into lots | One topic; a `CLineDivider` joins them (2.1). |
| SlumPlanner, PrisonPlanner | Planning: what's cut off a block | Really one file (3.1). |
| LinePlanner.h/.cpp | Planning: lines | Two topics: placing and dividing the lines (planning), and the slip road's and merge lane's shape (2.10), which is the lines' own and used by traffic. Split. |
| DealerPlaces.h/.cpp | Planning: lots' uses | `PlaceCarDealers` is the last step of `PlanUses`; `PlaceScooterShops` runs later because it needs the kerbs, but is the same topic. |
| CityMap.h/.cpp | Map: drawing the layout for the viewer | Not planning. Belongs with what the viewer draws, or alone under the layout. |
| LineBuilder.h/.cpp | Building: lines (fine cells) | With the builders (streets, ground, buildings). Its five queries go to the lines' file (2.10). |
| LineFittings.h/.cpp | Fittings: lines (props) | With StreetFittings, GroundFittings, BuildingFittings. |
| PrisonFittings.h/.cpp | Fittings: prison (props) | With the other fittings, not with PrisonPlanner. |
| ServiceParking.h/.cpp | Parking: the city's own vehicles (props while made) | With ParkingPlaces. |
| ParkingPlaces.h/.cpp | Parking: the places kept for traffic | Traffic's, with OwnedVehicles; nothing in it plans. |

Two files that are really one: SlumPlanner and PrisonPlanner. One file that is two: LinePlanner (and `CLinePlanner`
itself). One header that is three: CityLayout.h.

---

## The analyser's notes for these files

| Note | Verdict |
|---|---|
| BlockDivider.cpp:62 RepeatedExpression (length and depth of the block, 3 places) | True: 2.13. |
| CityChance.h:60 UnusedEnumerator (7 of `EChance`) | No file names any of the seven (searched). Step 13 of the plan kept "the yard's car enumerators" on purpose as numbers reached by an offset. Not raised. |
| CityLayout.cpp:776 SwallowedError (`IsSeen` returns true outside) | False: past the city's edge nothing hides the ground. |
| CityLayout.cpp:836 RepeatedExpression (two `memset`s) | True and not worth doing. |
| CityLayout.h:116 EnumFactScatter `EBuildingKind` | Not looked at: all nine functions are outside this part. |
| CityFormat.h:73 EnumFactScatter `ECityDistrict` | True: 4.4. |
| CityLayout.h:239, :245, CityMap.cpp:203, :277, CityPlanner.cpp:570, CitySides.h:62, LineBuilder.h:71, SlumDivider (BuildingPatterns.cpp:571, RoomPlanner.h:264) DataClump | Ruled "not to do". |
| LineBuilder.h:72, :73 LongParameterList | Ruled not worth doing by the earlier review (`FillPattern`'s box in `FillPattern`'s order). |
| CityPlanner.cpp:1315 RepeatedExpression (`GetBlocks()->Get(psLot->uiBlock)`) | True, small: 3.11. |
| CitySides.cpp:154, :162 HelperBypassed `IsFarSide` | True, and the helper is in the wrong file: 3.4. |
| PrisonFittings.cpp:187 HelperBypassed `IsFarSide` | The same expression, another meaning (a corner). Leave. |
| LineBuilder.cpp:269 RepeatedExpression, :498, :750, LineFittings.cpp:501, LinePlanner.cpp:533, LineFittings.cpp:469 | True and trivial (one fetch each). Not worth doing. |
| LineFittings.cpp:466 RepeatedExpression (a station's line's way) | True: 2.13. |
| LineBuilder.cpp:710 NearDuplicate `GetSlopeFrom` / `GetFromSide` | False: two switches on a side that return different things. |
| LineBuilder.cpp:749 HelperBypassed `GetSideOver` | True: 3.9. |
| LineBuilder.cpp:934 UnusedParameter `iAcross` of `BuildStairs` | True. Remove it. |
| LineFittings.cpp:145 RepeatedExpression (longer way, length, breadth) | True: 3.3. |
| LinePlanner.cpp:575 HelperBypassed `GetSideOn` | True: 3.9. |
| ParkingPlaces.cpp:78 NearDuplicate `IsOnPlinth` / `HasOnlyRailings` | False: both walk a cell's props, with unrelated tests. |

---

## Ownership, one line a class

| Class or struct | Owns (by value) | Points at (doesn't own) | Who outlives whom |
|---|---|---|---|
| `CCityLayout` | Seven arrays: cells, roads, blocks, lots, districts, lines, stations; its size | Nothing | Owned by `CCityMaker` (`mcLayout`). Outlives every planner, builder and fitter below. Its records point at each other by index (`uiLot`, `uiRoad`, `uiBlock`, `uiDistrict`, `uiLine`), never by pointer. |
| `SLayoutCell`, `SLayoutRoad`, `SLayoutLine`, `SLayoutStation`, `SLayoutBlock`, `SLayoutLot`, `SLayoutDistrict` | Plain data, a `CInt32Rect` by value in five | Nothing | Elements of the layout's arrays. A pointer to one is good until the next `Add` to that array; no code in this part keeps one across an `Add`. |
| `CCityPlanner` | `msLimits`, `mcRandom`, `mcSlumRandom`, `macCornerStreets[2]`, three arrays (superblocks, spans across and down), `mcLines` | `mpcLayout` | A local of `CCityMaker::Make`; the layout outlives it. `mcLines` is given `&mcRandom`, a pointer into its own owner, which is safe as they die together. |
| `CLayoutDivider` | `mcBlock` (a copy of the block's rectangle), `muiBlock`, `mbAlongX` | `mpcLayout`, `mpcRandom` | The layout and the planner's random generator outlive it. |
| `CBlockDivider`, `CSlumDivider` | Nothing more | Nothing more | Locals of `CCityPlanner::PlanBlocks`. |
| `CLinePlanner` | Nothing more | Nothing more | A member of `CCityPlanner` (see 2.1). |
| `SBlockStrip`, `SSlumPlace`, `SBlockCost`, `SCityLimits`, `SDistrictKind`, `SLotUseKind`, `SBlockKind`, `SLotLengths`, `SRoadKind`, `SLineKind` | Plain data | `SLineKind::szName` points at a literal | Locals, or rows of constant tables. |
| `CLineBuilder` | `msPattern` (the pattern being made), `mbTurned` | `mpcLayout`, `mpcGrid`, `mpsLine` (into the layout's lines; nothing adds a line while it builds) | A local of `CCityMaker::Build`; the layout and the grid outlive it. |
| `CLineFittings` | `mcPlacer` | `mpcLayout`, `mpcGrid` | The same. |
| `CPrisonFittings` | `mcPlacer`, `miWallIn` | `mpcLayout`, `mpcBuildings`, `mpcGrid` | The same; `CBuildingBuilder` is also a local of `Build` and is killed after it. |
| `CServiceParking` | `mcPlacer` | `mpcLayout`, `mpcBuildings`, `mpcGrid`, `mpcRooms` | The same. |
| `CPropPlacer` (not this part's) | Nothing | `mpcGrid` | Owned by value by each fitter. |
| `SCityMapKey`, `SMapColour` | Plain data | `szName` points at a literal or a table's name | `GetCityMapKey` fills the caller's array; the names outlive it. |
| DealerPlaces, ParkingPlaces, SlumPlanner, PrisonPlanner, CityMap, CitySides, CityChance | Free functions; no state | What they're passed | `FindParkingPlaces` writes into the grid's own array (`pcGrid->GetParking()`), which the grid owns. |

Every pointer in this part has a clear owner: all of them are borrowed from `CCityMaker` or from the function that made
the object, and every `Kill` sets them to NULL. The unclear ownership is of facts, not of memory: 2.2, 2.3 and 2.4.
