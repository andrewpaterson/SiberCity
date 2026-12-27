# Area A: the city's layout, lines, streets and ground

All 42 files read top to bottom (`/home/andrew/Codaphela/SiberCity/Libraries/SiberCityLib/`). Line numbers are as the
files stood when I finished; `LineBuilder.*`, `LineFittings.cpp` and `StreetFittings.cpp` changed under me (the include
of `LinePlanner.h` moved, and `PickStreetFitting` now calls the new `PickWeighted`), so the quotes are what to search for.

34 findings: 10 problems, 12 duplications, 12 smells. Nothing here is a crash in a city made today; the area's real
weight is duplication: about 160 `bAlongX ? a : b` pairs, and the same few cell lookups written out in every file.

Clean, nothing to report: `LevelGauge.*`, `CliffPatterns.*` (but `gaszCliffNames` is `const char*` where its
neighbours are `const char* const`), `RoadGraph.*` and `ServiceParking.*` (they only take part in D6 and D11).

---

## Problems

### P1. `CityPlanner.cpp:673` `CCityPlanner::FindSplit` — places from the first pass are counted twice
Wrong logic · certain · fixing it **changes behaviour**

```cpp
for (iShort = 0; (iShort <= PLANNER_SHORT_CELLS) && (iMost < iRoad); iShort += PLANNER_SHORT_CELLS)
...
	if (iClear == iMost)
	{
		aiClearest.Add(&iPlace);
```
The second pass (blocks 6 cells shorter) walks a superset of the first pass's places: `CanCut(x, 6)` is true wherever
`CanCut(x, 0)` is, and `CanEnd` and `GetClearance` don't change. `aiClearest` isn't emptied between passes, so every
first-pass place that still ties at `iMost` is added a second time, and `mcRandom.Next` then picks an in-limits place
twice as often as a short one. If that bias is wanted, say so in the comment; if not, skip in the second pass what the
first accepted (`iShort > 0` and both sides pass `CanCut(…, 0)`). Either way the seed's cities change.

### P2. `CityMaker.cpp:129` `CCityMaker::MakeKinds` — the block says district 0 and there are no districts
Index out of range, not reached today · certain of the state · fix **keeps behaviour**

```cpp
memset(&sBlock, 0, sizeof(SLayoutBlock));
...
sBlock.eDistrict = CD_DenseCommerce;
mcLayout.GetBlocks()->Add(&sBlock);
```
`uiDistrict` is left 0, not `CITY_NONE`, and nothing is added to `GetDistricts()`. `CCityLayout::AddLot` copies it to
every lot, so `CityMap.cpp:272` `FindMapColour` (`psLot->uiDistrict != CITY_NONE` … `GetDistricts()->Get(psLot->uiDistrict)->eKind`)
reads element 0 of an empty array for a district map of a kinds city. MakeCity only draws `CMC_Use`, so nothing
trips yet. Add the one district (`eKind = CD_DenseCommerce`) the block claims; `CityRecords.cpp:205` then still writes 0.

### P3. `StreetFittings.cpp:321`, `:565`; `LineFittings.cpp:32`; `StreetBuilder.cpp:43` — chance numbers that aren't one another's
Wrong value compared · certain · fixing it **changes behaviour** (slightly)

```cpp
sShelter.uiProp = GetPropDesign(PR_BusShelter, GetChance(mpcLayout->GetCell(sCell.x, sCell.y)->uiRoad, 0, STREET_CHANCES + 50));
bFar = GetChance((int32)uiRoad, 0, STREET_CHANCES + 50) < 75;          //StringWires
```
The same call with the same arguments: a street's bus shelter design and the side its wires go are one number.
And three files chose 1100 as their base, each saying "so that no answer is the same as another's":
`LINE_CHANCES`, `PARKING_CHANCES` and `GROUND_CHANCES` (PropGroups.cpp:29). One pair really meets:
`CLineFittings::ParkUnder` asks `GetChance(left, top, LINE_CHANCES + 10)` of an undercroft lot's corner, and
`CPropGroups::FitGrounds` asks `GetChance(x, y, GROUND_CHANCES + 10 + i)` of the same cell. The visible link is small
(one is a threshold, the other a remainder), but the rule is broken. `STREET_CHANCES + 2 + i` and `+ 10 + i` also
only stay apart while `STREET_TRIES` is 8. See S4 for one place to keep the bases.

### P4. `BusLines.h:40`, `BusLines.cpp:250`, `:318` — 16-bit indices with nothing that checks them
Narrow type · a guess that it can overflow · **keeps behaviour**

```cpp
uiNext = (uint16)(GetOther(uiEdge, uiNode) * CS_Max + iSide);           //FindFrom
psWay->uiFirst = (uint16)uiFirst;                                       //AddPossible: an index into mauiNodes
```
A search state is node × 4 + side in a `uint16` with `CITY_NONE` as "none": right only below 16,383 nodes, where
`CRoadGraph::Make` allows 65,534. `SBusWay::uiFirst` indexes the nodes of every possible way together: at 576 × 576 I
estimate 10,000 to 25,000 entries (a few hundred pairs of ways out, 30 to 60 nodes each), not measured. Neither struct
is in the file, so `size uiFirst` and a `uint32` state cost nothing; or have `Plan` refuse a graph over 16,383 nodes.

### P5. `CityMaker.cpp:220` `CCityMaker::Build` — the road graph's result is dropped
Result nobody uses · certain · **keeps behaviour**

```cpp
mcRoads.Make(&mcLayout);
mcBuses.Plan(&mcLayout, &mcRoads);
```
`CRoadGraph::Make` returns false when two roads leave a node by one side or there are too many nodes; only
`TestCityRecords.cpp:52` looks. The buses, the traffic and the records are then built on a graph known to be bad.
Keep the answer in a member (`mbRoadsGood`) that the tests and MakeCity's report read, as `muiDoorsCutOff` is.

### P6. `CityMaker.cpp:193` `CCityMaker::Build`, `GroundMaker.cpp:226` `CGroundMaker::Plan` — `bGround` is never false
Dead code · likely (reasoned, not run) · **keeps behaviour**

```cpp
if (miRelief == 0)
{
	return false;
}
```
At relief 0 there is one height, every hill is 0 and every fixed edge is `GROUND_LOWEST`, so `PlanRoad` can't fail
and the loop always ends in `break` first. So `bGround ? &cGround : NULL` (twice) and `if (bGround)` in `Build` are
dead, and with a false it would go on to `cLineFittings.FitAll()` on lines that were never built. Make `Plan` void
(or keep the bool and stop in `Build` on false) and drop the flag.

### P7. `GroundMaker.cpp:645` `CGroundMaker::LevelYard` — looks inside the lot, and at the four cells that only touch its corners
Wrong logic · certain of the code, a guess that a city shows it · ring only **keeps**, no corners **changes behaviour**

```cpp
for (y = psLot->cRect.GetTop() - 1; y <= psLot->cRect.GetBottom(); y++)
{
	for (x = psLot->cRect.GetLeft() - 1; x <= psLot->cRect.GetRight(); x++)
```
The comment says the yard takes the height "of the one it's reached from". The loops cover the whole rectangle (its
own cells can never match) and start at the north-west diagonal cell, which is beside nothing; a yard there wins over
one that shares a side. Walk the four sides only.

### P8. `GroundSlabs.h:38`, `GroundSlabs.cpp:207` `CGroundSlabs::Find` — the weights must add up to exactly 100
Comment says one thing, code another · certain · **keeps behaviour**

```cpp
int32			iWeight;	//Of the sum of its kind's.
...
iChance = GetChance(x / SLAB_CELLS, y / SLAB_CELLS, SLAB_CHANCE);      //0 to 99, no modulo
```
Every kind's weights do sum to 100 today. A kind that summed to 90 would show its plain tile on a tenth of its cells
and nothing would say why. Say "of 100" in the struct and check it once in `Init`, or take `iChance` modulo the sum.

### P9. `StreetFittings.cpp:399`, `:539` `FitPavement`, `FitAlley` — a NULL the function promises is dereferenced
Unchecked result · certain of the code, can't happen with today's tables · **keeps behaviour**

```cpp
sFitting = *PickStreetFitting(gasPavementFittings, ...);
...
if ((psFitting->eBack != FB_Either) || IsFaceSeen(eWall))
```
`PickStreetFitting` returns NULL when a district's weights are all 0 ("NULL if there's nothing for there"). No column
is all zeros now; one more district kind and it's a crash. Return early on NULL in both.

### P10. Things nobody reads, and two nobody sets
Dead code / uninitialised members · certain · **keeps behaviour**

- `LineBuilder.cpp:348` `BuildRailway(int32 iAcross, int32 iAlong, …)`: `iAlong` unused. `:476` `BuildPier(int32 iAcross, …)`: `iAcross` unused.
- `LineFittings.cpp:228` `PutLockGate` and `StreetFittings.cpp:604` `StringAt` return a bool no caller reads.
- `BlockDivider.h:47` `SBlockStrip::iFrom`, `iTo`: written in `DivideStrip`, read nowhere (`AddGap` and `AddPiece` are passed their own).
- `CityMaker.h:50` `muiBanks`, and so `CGroundFittings::muiBanks`, `NumBanks` and `PutBank`'s result: nothing reads the count. Print it in MakeCity's report or remove the chain.
- `CityMaker.cpp:47` `Init` sets neither `muiCrossingsBlocked` nor `muiBanks`.
- `GroundMaker.h:64` `miHillSize` is always 144: a `#define`.
- `LineBuilder.cpp:122` `IsCanalWater` leaves `*pbDocks` unset on its first `return false`; callers are careful today.

---

## Duplication

### D1. Along and across: the same six sums in 13 files
Duplication · certain · **keeps behaviour**

Every planner, builder and fitter works "along a strip and across it" and turns the answer to x and y by hand, about
160 times. Six free functions beside `GetSideStep` in `CityLayout.h` replace them:

```cpp
int32		GetLength(const CInt32Rect* pcRect, bool bAlongX);                     //Along it.
int32		GetBreadth(const CInt32Rect* pcRect, bool bAlongX);                    //Across it.
int32		GetAlong(const CInt32Rect* pcRect, bool bAlongX, int32 x, int32 y);    //From its start.
int32		GetAcross(const CInt32Rect* pcRect, bool bAlongX, int32 x, int32 y);
SInt32Vec2	GetCellAlong(const CInt32Rect* pcRect, bool bAlongX, int32 iAlong, int32 iAcross);
void		InitAlong(CInt32Rect* pcDest, bool bAlongX, int32 iFrom, int32 iAcross1, int32 iTo, int32 iAcross2);
```
- Length and breadth (`bAlongX ? GetWidth() : GetHeight()`): LineFittings.cpp:134-136, 236-238, 268-270, 421-422, 463, 523, 559, 616; LinePlanner.cpp:305, 353-354; LineBuilder.cpp:85; CityRailway.cpp:99; BlockDivider.cpp:90-91; StreetFittings.cpp:566, 698; StreetBuilder.cpp:514; CityLayout.cpp:297; CityPlanner.cpp:672; GroundFittings.cpp:605.
- A cell from along and across (`left + (bAlongX ? iAlong : iAcross)`, `top + …`): LineBuilder.cpp:271 (`GetCell`); LineFittings.cpp:143-144, 245-246, 275-276, 430-431, 497-498, 621-622; StreetFittings.cpp:571, 580, 740; LinePlanner.cpp:259-260; GroundMaker.cpp:282, 405.
- Along and across from a cell (`bAlongX ? (y - top) : (x - left)`): CityLayout.cpp:302; LineBuilder.cpp:164-165, 188-189, 528; CityMap.cpp:187; StreetBuilder.cpp:455, 499-500; GroundFittings.cpp:604.
- A rectangle: `CBlockDivider::Turn`, `CLinePlanner::Turn` (D2); LinePlanner.cpp:241/245, 328/332; CityPlanner.cpp:442, 444 (`CutAcross`, eight ternaries in two lines) and 627-638 (`SplitSuperblock`'s if/else of three `Init`s each). `SplitAtCorner` in the same file already works one way round and calls `TurnRect`.

### D2. `BlockDivider.cpp:358-404`, `LinePlanner.cpp:539-580` — two classes with the same five members and three functions
Duplication (the analyser's warning, and more) · certain · **keeps behaviour**

```cpp
Turn(&cRect, iFrom, iTo, iAcross1, iAcross2);
uiRoad = mpcLayout->AddRoad(CG_Alley, bAlong == mbAlongX, &cRect);
mpcLayout->GetRoads()->Get(uiRoad)->bArcade = bArcade;                  //bPaved in the other
```
`AddAlley`/`AddLane` are the same; so are both `AddLot`s but for the result, both `Turn`s but that the block's sorts
its two edges (the line's are always passed in order), and the members `mpcLayout`, `mpcRandom`, `muiBlock`,
`mcBlock`/`mcPiece`, `mbAlongX`. One base for both:

```cpp
class CLayoutDivider
{
protected:
	CCityLayout* mpcLayout;  CRandom* mpcRandom;  uint16 muiBlock;  CInt32Rect mcPiece;  bool mbAlongX;

	void	Turn(CInt32Rect* pcDest, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2);
	uint16	AddAlley(bool bAlong, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, bool bPaved);
	uint16	AddLot(int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, ELotUse eUse);
};
```
A third way to make a block is `CLinePlanner::AddLineBlocks` (LinePlanner.cpp:237-252, `memset` then six fields)
beside `CCityPlanner::AddBlock` (CityPlanner.cpp:766): one `AddBlock(pcRect, eLine, uiLine)` on the layout.

### D3. "What's at this cell" is asked longhand everywhere
Duplication · certain · **keeps behaviour**

```cpp
psCell = pcLayout->GetCell(x, y);
if ((psCell == NULL) || (psCell->uiLot == CITY_NONE)) { return false; }
psLot = pcLayout->GetLots()->Get(psCell->uiLot);
```
Four members of `CCityLayout` would say it once:
- `SLayoutLot* GetLotAt(int32 x, int32 y)` (NULL outside or on a road): LineBuilder.cpp `IsCanalWater`, `IsMotorwayPier`, `BuildMotorway` :425, `IsSlipTop`; CityMap.cpp:179, 271, 309; CityLayout.cpp:595, 623; GroundMaker.cpp:650-654, 706, 804, 823; GroundFittings.cpp:287-288, 625; OpenGround.cpp:154-155, 173-174, 197-201, 317. GroundMaker.cpp:804 and OpenGround.cpp:174 are `IsCanalWater` written out.
- `ECityGround GetRoadKindAt(int32 x, int32 y)` (`CG_Max` for none): CityLayout.cpp:502; CityPlanner.cpp:734-740, 801; LinePlanner.cpp:464, 467.
- `ECityDistrict GetDistrictKindAt(int32 x, int32 y, ECityDistrict eNone)`: StreetBuilder.cpp:634-639 and StreetFittings.cpp:350-355 are the same six lines.
- `ECityDistrict GetDistrictOf(SLayoutLot* psLot)` (its block's): CityPlanner.cpp:1198, 1257, 1298; GroundFittings.cpp:311, 589, 648; BlockDivider.cpp:194, 247, 281 (by `muiBlock`).

### D4. A line's deck and its height are worked out afresh in five files
Duplication, and a fact kept in step by hand · certain · **keeps behaviour**

```cpp
iWidth = gasLineKinds[LK_Motorway].iWidth - 2 * (LINE_LANE_WIDTH + SLIP_WIDTH);
iSide = LINE_LANE_WIDTH + ((psLine->eKind == LK_Motorway) ? SLIP_WIDTH : 0);
... GROUND_LOWEST + gasLineKinds[psLine->eKind].iHeight ...
```
What's at a line's sides (2 for the railway, 4 for the motorway, 3 quay for the canal) belongs in `SLineKind` as
`iMargin`, with `int32 GetDeckWidth(ELineKind)` and `int32 GetLineTop(ELineKind)`. Margin and deck:
LineBuilder.cpp:93, 97, 164, 166, 355, 404, 442; LineFittings.cpp:496, 524, 560, 584, 617-618; CityMap.cpp:188-189.
Height: LineBuilder.cpp:283, 500; LineFittings.cpp:464, 499, 627; CityRailway.cpp:310; GroundMaker.cpp:613, 809
(and CityRecords.cpp:163, 175, CityRides.cpp:278, CityTraffic.cpp:2239 outside my area).

### D5. `CRectangle` already has these
Hand-written copies of CommonLibraries helpers · certain · **keeps behaviour**

- Point in a half-open rectangle is `ContainsPoint(x, y)`: CityMap.cpp:232 (`IsInStation`), :183 (`GetMapLine`, negated); LinePlanner.cpp:180 (`IsTaken`).
- Overlap is `Intersect(pcOther)`: LinePlanner.cpp:150-151 (`FindLine`).
- A copy is `=`: `cRect.Init(pcRect->GetLeft(), pcRect->GetTop(), pcRect->GetRight(), pcRect->GetBottom())` at CityLayout.cpp:272, 334, 478 and CityPlanner.cpp:771, where CityPlanner.cpp:266 and BlockDivider.cpp:88 just assign. CityPlanner.cpp:426-427 initialises `sEnds` and `sPiece` with the same long expression: `sPiece = sEnds`.

### D6. Side arithmetic: `(e + 1) & 3`, `(e + 2) & 3`, `(e + 3) & 3`, "north or south"
Helpers bypassed and scattered · certain · **keeps behaviour**

`GetSideStep` is in CityLayout.h, `GetOppositeSide` in BuildingBuilder.h, `IsAlongX(uint8)` in CityTraffic.cpp with no
declaration, and `GetSideTo` is a protected member of `CBusLines`. Put `GetOppositeSide`, `GetSideAfter`,
`GetSideBefore`, `IsAlongX(ECitySide)` and `ECitySide GetSideTo(SCityNode*, SCityNode*)` beside `GetSideStep` and use them:
- StreetBuilder.cpp:194, 383, 570, 588, 590 (590 calls `GetSideStep((ECitySide)((iSide + 3) & 3))` twice in one condition); StreetFittings.cpp:242, 276, 322; BusLines.cpp:242, 638; RoadGraph.cpp:210, 211; GroundFittings.cpp:219, 221, 239; LineFittings.cpp:184, 373.
- "Which way a kerb runs": StreetBuilder.cpp:655; StreetFittings.cpp:384, 611, 646; LineFittings.cpp:182, 313, 363; LineBuilder.cpp:522.
- BusRounds.cpp:141 is `CBusLines::GetSideTo` (BusLines.cpp:144) in one line, and :112 is `psLane->uiSide == GetSideTo(…)` spelt with a file-local `GetSign` that then has no other use.

### D7. `StreetFittings.cpp:279` `CanStopAt`, `BusLines.cpp:641` `IsAtStop` — a bus stop's footprint, twice
Parallel numbers kept in step by hand · certain · **keeps behaviour**

```cpp
for (i = -1; i <= STOP_BUS_LONG; i++)                                                           //STOP_BUS_LONG is 3
if (((iOut == 0) && (iBack >= -1) && (iBack <= 0)) || ((iOut == 1) && (iBack >= -1) && (iBack <= 3)))
```
The first tests that the cells are free, the second keeps them free afterwards; they're the same cells, one with a
name and one with bare numbers. Move `STOP_BUS_LONG` (and a name for the 1 before) to BusLines.h and use it in both.

### D8. `BusLines.cpp:467-488` `AddRuns`, `:598-613` `Finish` — the same walk along a line's nodes
Duplication · certain · **keeps behaviour**

```cpp
if (!IsMeeting(uiNode) && (i < psLine->uiNodes - 1))
{
	continue;
}
```
Both step from meeting to meeting and ask `GetSideTo(uiStart, uiNode)` and `FindRun`. Have `AddRuns` keep each
line's run indices (a `uint16` array beside `mauiWays`); `Finish` then reads them and doesn't work the runs out again.
`PickLines` (:423) gets an index back from a pointer, `(size)(psBest - masPossible.Get(0))`: keep `uiBest`.

### D9. From the kerb across the pavement to what's behind it: four copies
Duplication · certain · **keeps behaviour**

```cpp
for (i = 1; mpcLayout->GetGround(x - i * sStep.x, y - i * sStep.y) == CG_Pavement; i++);                     //StreetBuilder.cpp:615, 633
for (iInland = 0; mpcLayout->GetGround(x + (iInland + 1) * sStep.x, …) == CG_Pavement; iInland++);            //StreetFittings.cpp:325, 391
```
`int32 CStreetBuilder::GetPavementDepth(int32 x, int32 y, ECitySide eKerb)` (public), used by `IsAlleyBehind`,
`GetDistrictBehind`, `PutShelter` and `FitPavement`. With D3's `GetDistrictKindAt`, `CStreetFittings::GetDistrict` goes.

### D10. `LineBuilder.cpp:144` `IsMotorwayPier` and `:425` `BuildMotorway`; `:176` `IsStationStairs` and `:570` `BuildStation` — a rule and its builder
Parallel logic kept in step by hand · certain · **keeps behaviour**

```cpp
return (iAlong % PIER_EVERY == PIER_EVERY / 2) && ((iAcross == 1) || (iAcross == iWidth - 2));
if ((iAlong % PIER_EVERY == PIER_EVERY / 2) && (psCell->uiLot != CITY_NONE) && (… ->eUse == LU_Undercroft))   … if (iFold == 1)
```
Where a pier stands is said once for others to keep clear and again to build it. In `BuildMotorway`, replace
`if (iFold == 1)` with `if (IsMotorwayPier(mpcLayout, sCell.x, sCell.y))`. The stairs' rule is the same pair; there
the builder's loop is a flattened double loop (`i < 2 * STATION_STAIRS`, `i % STATION_STAIRS`): two nested loops read better.

### D11. `StreetBuilder.cpp:360-402` `Park`, `LineFittings.cpp:404-435` `ParkUnder` — two tables of what's parked, one of them in bare numbers
Duplication, numbers without names · certain · **keeps behaviour**

```cpp
static const uint8	auiKinds[] = {0, 0, 0, 1, 1, 1, 2, 2, 3};                                                //StreetBuilder
static const uint8	auiKinds[] = {VK_Car, VK_Car, VK_Saloon, VK_Saloon, VK_Van, VK_Van, VK_Van, VK_Truck};   //LineFittings
mpcGrid->PutVehicle(x, y, mpcGrid->GetGroundLevel(x, y), uiKind, PickVehicleColour(uiKind, GetChance(x, y, … + 3) * 9 / 10), eSide);
```
Name the first table's kinds. The last line is in both: `void PutParked(CCityGrid*, int32 x, int32 y, uint8 uiKind,
int32 iColourChance, ECitySide eSide)` in VehicleColours. "Same height and same level as the next cell"
(StreetBuilder.cpp:398, ServiceParking.cpp:176) is a third shared line.

### D12. Smaller copies
Duplication · certain · **keeps behaviour**

- CityPlanner.cpp:196 (`CutAxis`) and :589 (`CanCut`): the same `while (iPieces * max + (iPieces - 1) * iRoad < iLength)`. One `int32 GetFewestPieces(int32 iLength, int32 iMost, int32 iGap)`.
- CityPlanner.cpp:926-929 and 1207-1211: the pick loop that `PickWeighted` (BuildingBuilder.cpp:95) now is; `PickWeighted(aiWeights, sizeof(int32), n, iPicked)` fits both with the same call to the generator. Not :1053 (`int64`), nor `GroundSlabs::Find` and `PutLyingThing` (no modulo).
- GroundMaker.cpp:87-91 and 209-213 kill the road profiles: `KillRoads()`. `x.Kill(); x.Init();` at GroundMaker.cpp:235, 247, GroundSlabs.cpp:98 is `ReInit()`, as BusLines.cpp uses.
- OpenGround.cpp:228 and :662: `GetHealthIn(GetAir(x, y) + GetChance(…) * AIR_LUCK / 100 - AIR_LUCK / 2)`. One `GetHealthWith(x, y, iChance)`.
- StreetFittings.cpp `IsEmpty` (:465) and `HasWire` (:668) walk a cell's props with opposite tests. A dummy `SCityProp* psProp` is declared only to ask `GetProps(x, y, &psProp) == 0` eight times (LineFittings 3, GroundFittings 3, ServiceParking 2): `bool CCityGrid::HasProps(x, y)`.
- LinePlanner.cpp:308 `iAway = (iAway < 0) ? -iAway : iAway;` is `Absolute`; BusLines.cpp:306, 483 use `abs`.

---

## Smells and elegance

### S1. `GroundMaker.cpp:300-441` `CGroundMaker::PlanRoad` — the land is asked for 65 times an edge, and the function does three jobs
Efficiency, long function · certain · **keeps behaviour**

```cpp
for (iHeight = 0; iHeight < iHeights; iHeight++)
{
	...
	iAway = GetLand(psRoad->bAlongX ? iFrom + i : iMiddle, psRoad->bAlongX ? iMiddle : iFrom + i) - iHeight * LAND_PARTS;
```
`GetLand` doesn't depend on `iHeight` and loops over every lowest rectangle: take `iLand` once per `i`, outside. Then
cut at the blank lines: `GetRoadLimits(psRoad, uiRoad, &auiPlain, &auiFixed)` (:340-377), the costs (:379-414),
`FollowBack` (:416-434). 22 locals become about 8 each.

### S2. `StreetFittings.cpp:416` `CStreetFittings::PutOnPavement` — takes a whole fitting and reads one field
Parameter wider than its use · certain · **keeps behaviour**

```cpp
SStreetFitting	sShelter = {PR_BusShelter, FB_Either, {1, 1, 1, 1, 1, 1}};                //PutShelter, only to carry uiProp
```
Only `psFitting->uiProp` is read. Pass `uint16 uiProp`: `PutShelter` loses its dummy struct and `FitPavement` its copy
of the row (it can keep the `const SStreetFitting*`). Inside, `x + i % sSize.x` and `y + i / sSize.x` are written six
times each (:431-440): two locals. `StringAt` has `x + i * sStep.x, y + i * sStep.y` seven times (:615-624).

### S3. Tables by the same enum in different files, none sized
Parallel tables kept in step by hand · certain · **keeps behaviour**

By `ELotUse`: `gaszLotUseNames` (CityLayout.cpp:57), `gasLotUseKinds` (CityPlanner.cpp:56), `gasUseColours`
(CityMap.cpp:121). By `ECityDistrict`: `gaszDistrictNames`, `gasDistrictKinds`, `gasBlockKinds`, `gasDistrictColours`.
By `ELineKind`: `gasLineKinds`, `gasLineColours`. By `ECityGround`: `gasRoadKinds`, `gasGroundColours`, and the names
three times (`gasRoadKinds[].szName`, `aszGround` at CityLayout.cpp:642, `gaszGroundNames` at CityMap.cpp:43). A new
use needs a row in each and the compiler says nothing. Declare each `[LU_Max]` (as `gaszMapColourNames[CMC_Max]`
is) with a `static_assert` on the count, and fold the names into the kinds' structs.

### S4. General helpers live in `BuildingBuilder.h`
A file with two jobs · certain · **keeps behaviour**

`GetChance`, `PickWeighted` and `GetOppositeSide` are declared in BuildingBuilder.h:153-155. `GroundSlabs.cpp:22` and
`LineFittings.cpp:22` include the building builder only for them. Give them a small header of their own
(`CityChance.h`), and put every `…_CHANCES` base in it as one enum, so that P3 can't happen again unseen: today they
are `#define`s in eight files (900, 1000, 1100 three times, 1190, 1200, 1700, 1800).

### S5. A test that doesn't change, in the loop's condition
Elegance · certain · **keeps behaviour**

```cpp
for (iSide = 0; (iSide < CS_Max) && (mpcLayout->GetGround(x, y) == CG_Alley); iSide++)        //LineFittings.cpp:310, 360
for (y = 0; (mpcGround != NULL) && (y < mpcLayout->GetDepth()); y++)                          //OpenGround.cpp:109
```
Also GroundFittings.cpp:418, BusLines.cpp:399, CityMaker.cpp:138, GroundSlabs.cpp:94, 170. An `if` before the loop
says it and tests it once. The other way round, a loop whose work is all in its condition: LineFittings.cpp:155
(`MoorAll`: a nested ternary and a cast inside the `for`'s test, with an empty body), CityRailway.cpp:108, 181. For
`MoorAll`: set `uiHold` first, then `while ((iHolds > 0) && !Moor(sCell, eBow, iHolds, uiHold)) { iHolds--; }`.

### S6. One name, two meanings
Naming · certain · **keeps behaviour**

- GroundFittings.cpp:579 `PutLine` lays dead rails or a ditch; `IsByLine` (:271) in the same class means the canal, railway or motorway, as "line" does everywhere else. `PutTrack`.
- GroundFittings.cpp:188 `PutBank`: `iHigh` counts the higher sides, then is set to 1 or 2 to mean "put it" (`iHigh = (iRise >= 2) ? 1 : 2;`); `iCorner` loops over sides. A `bool bBank`, and `iSide`.
- LinePlanner.cpp:496 `DivideMotorway`: `iWidth` is the motorway's, then `iWidth = LINE_LANE_WIDTH + ((i == 1) ? 0 : SLIP_WIDTH);` and the next line needs `gasLineKinds[LK_Motorway].iWidth` again.
- GroundFittings.cpp:443 `PutFootBridges`: `bPut` starts true for a lot that isn't a pond park.

### S7. `BlockDivider.cpp:164-177` `CBlockDivider::DivideByAlley` — eight calls that differ in one number
Elegance · certain · **keeps behaviour** (same calls in the same order)

```cpp
iLow = (iFirst < iSecond) ? iBend + iWidth : iBend;			//Where the strips on each side change depth.
iHigh = (iFirst < iSecond) ? iBend : iBend + iWidth;
DivideStrip(0, iLow, 0, iFirst, bLowRoad, true);
DivideStrip(iLow, iLength, 0, iSecond, bLowRoad, true);
DivideStrip(0, iHigh, iDepth, iFirst + iWidth, bHighRoad, true);
DivideStrip(iHigh, iLength, iDepth, iSecond + iWidth, bHighRoad, true);
```

### S8. `OpenGround.cpp:633` `COpenGround::PlanGarden` — a call with an effect, hidden in a condition
Elegance · certain · **keeps behaviour**

```cpp
if (((iChance >= iTrees) || !PutTwoByTwo(x, y, OT_Tree)) && (iChance >= 100 - iShrubs) && IsFree(x, y))
```
`iTrees` is at most 22 and `100 - iShrubs` at least 86, so when the tree is tried the rest is always false. It is:
`if (iChance < iTrees) { PutTwoByTwo(x, y, OT_Tree); } else if ((iChance >= 100 - iShrubs) && IsFree(x, y)) { … }`.

### S9. `LineFittings.cpp:78-111` `CLineFittings::FitAll` — every fitter is called for every line and sends most away
Elegance · certain · **keeps behaviour**

```cpp
FitRailway(mpcLayout->GetLines()->Get(ui));
FitMotorway(mpcLayout->GetLines()->Get(ui));
LightCrossings(mpcLayout->GetLines()->Get(ui));
```
Each starts `if (psLine->eKind != LK_…) return;`. A `switch (psLine->eKind)` in `FitAll` says which is whose.
`ParkUnder` gets the lot's index back with `mpcLayout->GetCell(left, top)->uiLot` (:416) when `FitAll` has `ui`.
`PutCranes` and `PutQuayThings` each walk all 331,776 cells, four sides each, for the quays' few hundred.

### S10. `CityMap.cpp:247-320` `FindMapColour`, `GetCityMapColour` — the same ladder climbed twice, once a pixel
Elegance, efficiency · certain · **keeps behaviour**

Both go station, line, not a lot, no lot, lot: one for the colour, one for how bright. One function returning both
(`const SMapColour* FindMapColour(…, int32* piPercent)`) leaves `GetCityMapColour` three lines. `DrawCityMap` (:453)
works a cell's colour out `iScale * iScale` times: once a cell, then fill its square. `eColours >= CMC_Traffic` is
"it's a layer" four times (:361, 402, 413, 453): `IsLayerMap(eColours)`.

### S11. Numbers without names
Smell · certain · **keeps behaviour**

- StreetBuilder.cpp:55-164: `8` for `PATTERN_SIZE` in every `FillPattern` and `FillSide` (about 20), where LineBuilder.cpp says `PATTERN_SIZE`.
- LinePlanner.cpp:126, 128, 236: the canal's legs are lines 0 and 1 (`GetLines()->Get(0)`, `uiLine == 0`). Two names beside `AddLines`, which is what fixes the order.
- OpenGround.cpp:528, 529, 537, 543: `+ 60` keeps a remainder from going negative (right while a park is under 120 cells). :266: `3` cells of level ground past a bank.
- CityRailway.cpp:202: `iRoom = 0x100000;` for "no limit".
- StreetBuilder.cpp:660-683 `PutOnPavement`: six `else if`s on remainders 0, 5, 19, 36, 8, 3. A table of `{thing, every, at, when}` rows in that order is the same and can be read.

### S12. Facts that hold only because of something somewhere else
Smell · likely · **keeps behaviour**

- CityPlanner.cpp:560 `SplitAtCorner`: `GetBlocks()->Get(NumElements() - 1)->bDocks = true;` marks "the last block added", right only because `CanTurn` keeps `acBlocks[3]` to one block. Have `SplitSuperblock` take the flag for the blocks it adds.
- OpenGround.cpp:392 `GetParkPlan` isn't kept: it's worked out again by `CGroundFittings::PutFootBridges`, through `GetAir` and `HasWaterNear`, which by then sees ponds that weren't there when `PlanPark` asked. Today only `!= PP_Pond` is asked the second time, which air doesn't touch. Keep the plan in an array by lot.
- CityRailway.h:56-57: `mauiStations[2]` and `maiStops[2]` are filled by the same two `InsertAt`s: one array of `{uiStation, iStop}`.
- BusRounds.cpp:200 `NumCalls`: `SBusRound` keeps `uiLanes` but not its calls, so the count is taken from the next round's start in one 190-character line. Keep `uiCalls`.
- CityMaker.cpp:32-40: five `#define`s (:32-36) between two groups of `#include`s (:21-29, :37-40). StreetBuilder.cpp:326 `GetParkedKind` has no banner, and its ternary's condition isn't in its own brackets (:344).

---

## The analyser's findings in these files

| Finding | Verdict |
|---|---|
| BlockDivider.cpp:380 / LinePlanner.cpp:556 **warning** DuplicatedCode `AddAlley` = `AddLane` | **Worth doing**, with `Turn`, `AddLot` and the members: D2 |
| StreetFittings.cpp:161 **warning** DuplicatedCode, :156 NearDuplicate `PickStreetFitting` / `PickGroup` | **Worth doing**; already done (`PickWeighted`). What's left: P9, D12 |
| CityLayout.cpp:302 RepeatedExpression (`iAcross = bAlongX ? …`) | **Worth doing**: D1 |
| LineFittings.cpp:134 RepeatedExpression (length and width of a lot) | **Worth doing**: D1 |
| LineBuilder.cpp:165 RepeatedExpression (the motorway's deck width) | **Worth doing**: D4 |
| CityMap.cpp:271 RepeatedExpression (`psLot = …Get(psCell->uiLot)`) | **Worth doing**: D3 `GetLotAt` |
| GroundFittings.cpp:311 RepeatedExpression (a lot's block's district) | **Worth doing**: D3 `GetDistrictOf` |
| CityPlanner.cpp:1198 RepeatedExpression (`psBlock = …Get(psLot->uiBlock)`) | Not worth doing alone; goes with D3 where only the district is wanted |
| LineBuilder.cpp:423 RepeatedExpression (`psCell = GetCell(sCell.x, sCell.y)`) | Not worth doing alone; D3 removes two of the three |
| StreetBuilder.cpp:383 RepeatedExpression (`(iKerb + 1) & 3`) | **Worth doing**: D6 |
| GroundFittings.cpp:239 RepeatedExpression (`(iCorner + 3) & 3`) | **Worth doing**: D6 |
| LineBuilder.cpp:521, LineFittings.cpp:181 HelperBypassed `IsAlongX` | **Worth doing**, once `IsAlongX` is declared in a header: D6 |
| GroundMaker.cpp:657 HelperBypassed `GetLotHeight` | **Worth doing** (one line) |
| StreetBuilder.cpp:344 HelperBypassed `HasBeacons` | **Not worth doing**: "police or ambulance" here is who parks at the kerb, not who has a beacon; they'd part the day a fire engine comes |
| StreetFittings.cpp:750 HelperBypassed `IsFaceSeen` | **False**: the same expression, but it picks the road's near kerb, not a face that's seen |
| CityMap.cpp:224 / GroundMaker.cpp:124 NearDuplicate `IsInStation` / `IsLowest` | **False** as a pair (one is a cell in a rectangle, the other corners touching it); `IsInStation` is `ContainsPoint`: D5 |
| GroundFittings.cpp:147 NearDuplicate `PutBanks` / `CBuildingBuilder::Build` | **Not worth doing**: both are "for every cell", nothing more |
| CityMap.cpp:436 NearDuplicate `DrawCityMap` / `CBoardPicture::MakeImage` | **Not worth doing** as a merge; see S10 for what to change in it |
| BlockDivider.h:47, :48 UnusedField `iFrom`, `iTo` | **Worth doing**: P10 |
| CityMaker.h:50 UnusedField `muiBanks` | **Worth doing**: P10 |
| CityMaker.cpp:47 MemberNotInitialised | **Worth doing**: P10 |
| GroundMaker.h:64 FieldNeverWrittenAfterInit `miHillSize` | **Worth doing**: P10 |
| LineBuilder.cpp:347, :475 UnusedParameter | **Worth doing**: P10 |
| LineFittings.h:48, StreetFittings.h:74 UnusedResult | **Worth doing**: P10 |
| LineBuilder.h:25 IncludeHygiene | **Worth doing**; already done |
| BlockDivider.h:90 DataClump (`iFrom, iTo, iAcross1, iAcross2`) | **Not worth doing**: after D2 it's three functions, and a struct would only be built at every call |
| LineBuilder.h:69 LongParameterList `Mirror` | **Not worth doing**: it's `FillPattern`'s box and kind, in `FillPattern`'s order |
| CityMap.cpp:169, :247 DataClump (`pcLayout, x, y`, `eColours`) | **Not worth doing**: that is "this cell of this layout"; the functions are file-local |
| StreetBuilder.h:100 DataClump (`eKerb, x, y`) | **Not worth doing**, same reason |
| GroundFittings.cpp:589 RepeatedExpression (as :311) | **Worth doing**: D3 |
| CityLayout.h:122 EnumFactScatter `EBuildingKind` | Not looked at: all seven functions are outside this area |
