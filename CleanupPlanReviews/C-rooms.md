# Review C: rooms and the ways indoors

All 24 files read from top to bottom. Nothing was edited, built or run: every finding is from reading, and the callers
named were read too. Line numbers are as the files stood when read; the quotes are what to search for.

33 findings: 9 problems, 11 duplications, 13 smells and simplifications. Then the analyser's table.

Clean, nothing to report: `SeatSteps.cpp/.h`, `StandingHabits.cpp` (but for one dead `#define`, finding 9),
`RoomParts.cpp/.h` (one small simplification, finding 33), `CityRooms.cpp` (two small things, findings 20 and 31).

---

## Problems

### 1. `RoomFurnisher.cpp:1459` `CRoomFurnisher::FurnishAll`: rooms that lie inside a home's range but aren't the home's are furnished twice
Problem. Certain from reading (not run). **Changes behaviour** (fewer things in those rooms; the tests' counts move).

```cpp
for (uiRoom = psHome->uiFirstRoom; uiRoom < (size)psHome->uiFirstRoom + psHome->uiRooms; uiRoom++)
...
		Furnish(uiRoom, iBeds, &iPut);
...
if (mpcRooms->GetRoom(uiRoom)->uiHome == CITY_NONE)
{
	Furnish(uiRoom, 0, &iPut);
```

A home's range is first room to last (`RoomPlanner.cpp:1941`, `psHome->uiRooms = (uint8)(uiRoom - psHome->uiFirstRoom + 1)`),
and everybody's rooms may lie inside it: `CityFormat.h:506` says so, `CityFile.cpp:1308` allows it, `CityHomes.cpp:668`
filters with `GetRoom(ui)->uiHome == (uint16)uiFirm`. `FurnishAll` doesn't filter, so such a room is furnished in the home's
pass and again in the `CITY_NONE` pass. Which rooms:

- the upper corridor of every two-storey home over a shop (rooms are written Corridor, Core, bedrooms, Corridor, Core,
  bedrooms: the second Corridor is between the home's first and last room);
- the toilets and the canteen of every police station, hospital, school, factory, workshop, warehouse, depot and station:
  `gasOfficeRooms` cuts a firm's room before them (`{SP_PoliceGround, RK_ChargeRoom, 5, 100, true}` then
  `{SP_PoliceGround, RK_Toilets, 2, 100, false}`; the same shape for `SP_Police`, `SP_Hospital`, `SP_Wards`,
  `SP_SchoolGround`, `SP_Factory`, `SP_Assembly`, `SP_Workshop`, `SP_Warehouse`, `SP_Depot`, `SP_Power`, `SP_Pumps`).

The second `Furnish` seeds the same random, loads the floor with the first pass's things on it (`CRoomFloor::LoadCell`
reads the city's props) and puts the list again wherever there's room left. `masThings` is empty by then, so
`IsAllReached` no longer protects what the first pass put: a second row of basins can shut off the first row of toilets.

Fix: in the home loop, `if (mpcRooms->GetRoom(uiRoom)->uiHome != uiHome) { continue; }` before anything is counted.
That also covers another home's room in the range (a roof shack that `MakeShacks` cuts on a house's upper storey comes
before `CutHouse`'s bedrooms: the house would be given the shack's beds, and `CityFile.cpp:1308` refuses such a file).
Whether a house's storey ever has such a shack is a guess.

### 2. `RoomPlanner.cpp:1279` `CRoomPlanner::CutFlats`: the bins, the boiler and the caretaker can be made more than once on a ground storey
Problem. Likely (the logic is certain; how often a lot meets it is not measured). **Changes behaviour.**

```cpp
if ((miStorey == 0) && (masRooms.IsEmpty() || (masRooms.Get(0)->uiKind != RK_Bins)) && (psStrip->iLength >= 10))
```

"They've been made" is asked as "room 0 is the bins". It isn't room 0 when `MakeShacks` made a store first (it runs
before any strip is cut), or when the first strip cut was shorter than 10 (`FindStrip` returns the strip with the most
cells, not the longest). Then every later strip of 10 or more adds bins, a boiler and a caretaker's flat again. The
stores loop in `PlanStorey` (`RoomPlanner.cpp:424`, `eStore = ((miStorey == 0) && (iStores == 0)) ? RK_Bins : ...`)
names leftovers bins and boiler without asking either.
Fix: `bool CRoomPlanner::HasRoom(ERoomKind eKind)` over `masRooms` (the scan `CutBeds` writes out at 1413-1417 for the
washroom and the common room), asked in all three places.

### 3. `RoomFurnisher.cpp:128-157` `gasFurnishings`: the open-plan room of a home over a shop gets nothing but its bed
Problem. Likely (a gap in the table, not a decision: every other room of that home has rows). **Changes behaviour.**

```cpp
{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_KitchenSink,	FU_Wall,	100,	0,	1,	0},
```

`NameHouseRooms` (`RoomPlanner.cpp:1661`) makes the largest room `RK_OpenPlan` one time in four for any house, and a
house over a shop is `HK_OverShop` (`RoomPlanner.cpp:371`). No `RK_OpenPlan` row has `HOME(HK_OverShop)`; the
`RK_Studio` rows do (`(HOME(HK_Studio) | HOME(HK_OverShop))`), and so do the bedroom and bathroom rows. And an open-plan
house names no kitchen (only `RK_Living` is followed by `RK_Kitchen`), so that home has no sink, cooker or fridge at
all. Fix: add `HOME(HK_OverShop)` to the first `RK_OpenPlan` group's mask (finding 24 makes that one edit).

### 4. `RoomFurnisher.cpp:1220`, `:1307`, `RoomSpots.cpp:38`: three hand-kept lists about the same props disagree
Problem. Certain that they disagree; whether each case is meant is a guess. **Changes behaviour** if reconciled.

`IsUsed` lists "those that nobody goes up to", so the furnisher needn't keep a way to them; `gasSpotKinds` gives eleven
of them a `PAT_Round` spot that someone works at: `PR_AirCompressor`, `PR_ControlDesk`, `PR_DripStand`,
`PR_MicroficheReader`, `PR_PatientMonitor`, `PR_PlayBlocks`, `PR_RadioConsole`, `PR_SettlingTank`, `PR_TestDesk`,
`PR_Transformer`, `PR_WrappedPallet`. `IsCounter` ("has to be got behind as well") names eleven props; `gasSpotKinds`
has an `SU_Behind` row for six more: `PR_BarberChair`, `PR_SurgicalChair`, `PR_HallStall`, `PR_FishStall`,
`PR_HallPartsStall`, `PR_MarketElectronics`. Where the furnisher didn't keep the way, `CRoomSpots::AddKind` drops the
spot without a word (`bWork && (iFar > WORK_REACH)`), so a stall has no keeper.
Also `IsUsed`'s range `(uiProp >= PR_RugStripes) && (uiProp <= PR_CellLampGreen)` takes in the design variants that sit
in the middle of it (`PR_Sofa2`, `PR_SingleBed2` ...): right only while every caller passes a plain prop.
Fix: one source. `IsCounter(p)` is `IsWorkedFromBehind(p)` (it exists, `RoomSpots.cpp:221`), and "used" is "has a row in
`gasSpotKinds`, or is a television or a terminal", with the few meant exceptions listed by name.

### 5. `RoomSpots.cpp:420-428` `CRoomSpots::AddKind`: one place that can't be used drops the places after it, but not those before
Problem. A guess that it's unmeant. **Changes behaviour.**

```cpp
if (((sSpot.uiUse == SU_Sit) && (psKind->uiOut != 0) && (sSpot.uiAt == PAT_Seat) && (iFar > SEAT_LEG_ROOM)) || (bWork && (iFar > WORK_REACH)))
{
	return;
}
```

This is inside `for (i = 0; i < iPlaces; i++)`. A sofa whose first place has a table too close gives no spot at all;
one whose second place has gives one. `COutdoorSpots::AddThing` (`OutdoorSpots.cpp:132`) skips the one place and goes on
("One whose way's blocked is left out"). `continue` here would match it; `uiPlace` is stored in each spot, so a gap in
the places is already allowed for.

### 6. `RoomFurnisher.cpp:1523` `CRoomFurnisher::Furnish`: what a seat is drawn up to is carried over from the room before
Problem (latent). Certain; no row of the table meets it today (checked: no kind of room and home has a seat row first).
**Keeps behaviour** today.

```cpp
bLast = true;
```

`masAt` and `miAt` are set only by `KeepLast`, never in `Init` (the analyser's MemberNotInitialised) and never reset in
`Furnish`. `bLast` starts true, so a table whose first row for a room is `FU_Seat`, `FU_Across` or `FU_Before` would
put the seat against the last thing of the *previous* room (`PutSeats` reads `masAt[0]`), and `FU_Before` would call
`masThings.Tail()` on an empty array. Fix: `miAt = 0` in `Init` and at the top of `Furnish`, and
`bLast = masThings.NumElements() > 0` (true only if a bed was put).

### 7. `RoomPlanner.cpp:2111` `CRoomPlanner::FindDoor`: the comment promises a test the code doesn't make
Problem (comment). Certain. Keeps behaviour.

```cpp
// A place where two rooms, or a room and the way, are side by side: one of
// them by chance, that has a wall going on to one side of it at least.
```

The body keeps the place with the highest `GetChance` and looks at nothing else. Either drop the second clause or make
the test; as it stands the next reader looks for code that isn't there.

### 8. `RoomPlanner.cpp:1289-1301` `CRoomPlanner::CutFlats`: the "too narrow" branch can't be reached
Problem (dead code). Certain. Keeps behaviour.

```cpp
if (iLeft < FLAT_NARROWEST)
{
	//Too narrow for one: it goes to those beside it, or it's a store.
```

`CutFlats` is only given strips from `FindStrip(.., STRIP_LEAST, ..)`, whose `iNarrowest` is then `FLAT_NARROWEST`, so
`iLength >= 3` (and `>= 10` before 7 is taken off). Each turn ends with
`iWide = (iLeft - iWide < FLAT_NARROWEST) ? iLeft : iWide`, so what's left is 0 or at least 3. Delete the thirteen
lines. (The like test in `CutOffices` and `CutShops`, `iLeft < 2`, is live: their strips may be one cell long.)

### 9. Small dead things and slips
Problem (minor). Certain. Keeps behaviour unless noted.

- `StandingHabits.h:28` `#define HABIT_TURN_APART 160`: used nowhere in SiberCity.
- `RoomFurnisher.cpp:381` `{RK_Corridor, 0, PR_Letterboxes, FU_Wall, 0, 0, 1, 0}`: chance 0, never put. It still draws a
  random number in `PutKind`, so deleting it **changes** every corridor; if it stays for that, say so beside it.
- `StandingPlaces.h:54` `mcFronts`: the `uint32` kept for each place is never read (only `HasKey`); and `mpcHomes` is
  written and never read (analyser).
- `RoomFurnisher.h:115` `PutSeats` returns a count that none of its three callers reads (analyser).
- `RoomPlanner.h:278` `GetFrontHome`: declared for everyone, defined in `RoomPlannerWorks.cpp`, called once, in
  `RoomPlannerShops.cpp:179`. Make it `static` beside its caller.
- `IndoorWays.cpp:54` `mbNoStair = false;` is inside the loop over the floors, with the loop's `}` at column 0.
- `RoomFurnisher.cpp:1497`, `:1617` `uint8 uiHome` holds a home's *kind* (`GetHomeKind`), where `uiHome` everywhere
  else is a home's number: `uiHomeKind`.
- `RoomPlanner.cpp:1643` `NameHouseRooms`: `(uiRooms < PLAN_SIDE)` guards `auiOrder`, but `aiCells[ui]` is indexed by
  `ui`; the guard that covers both is `ui < PLAN_SIDE`. (No storey has 64 rooms.)
- `CityRooms.cpp:240`, `:253` `AddHome`/`AddRoom` and `RoomPlanner.cpp:1892` narrow the count to `uint16` with no check:
  room 65,535 would be `CITY_NONE`. Seed 1 had 13,000 rooms; one `if` in `CCityRooms::AddRoom` would make it loud.
  Likewise nothing checks that a lot is no wider than `PLAN_SIDE` before `Set` writes `mauiCells`.

---

## Duplication

### 10. `RoomPlannerShops.cpp:32-33` and `RoomPlanner.cpp:45-46`: two names for each mark, which have to be equal
Duplication with a trap. Certain. Keeps behaviour.

```cpp
#define SHOP_FREE			0xfffd	//A mark while a front's found.
#define SHOP_SEEN			0xfffe
```
```cpp
#define PLAN_SEEN			0xfffe	//Marks while the storey is searched.
#define PLAN_ONE			0xfffd
```

`CutShops` leaves a strip's narrow end as `SHOP_SEEN` (`RoomPlannerShops.cpp:302`) and `PlanShop` leaves small back
parts so (`:202`); both rely on `GiveLeftOver`'s `Get(x, y) == PLAN_SEEN` to hand them out. Change one number and shops
lose cells. Move `PLAN_SEEN` and `PLAN_ONE` to `RoomPlanner.h` and delete the `SHOP_` pair. `PLAN_SEEN` also means two
things (seen by a search; left over to be given away): a second name, `PLAN_LEFT_OVER`, for the second.

### 11. `RoomPlanner.cpp:418`, `:1567`, `RoomPlannerShops.cpp:295`; `RoomPlanner.cpp:1303`, `:1421`, `:1588`, `RoomPlannerShops.cpp:312`: the walk along a strip, written for each kind of storey
Duplication. Certain. Keeps behaviour.

```cpp
while (FindStrip(&sStrip, HOUSE_STRIP_LEAST, GetReach(), false) || FindStrip(&sStrip, HOUSE_STRIP_LEAST, GetReach(), true))
```
```cpp
iWide = ((iLeft - iWide < SHOP_NARROWEST) || sStrip.bCore) ? iLeft : iWide;
```

Three copies of "the next strip, beside the way first and then beside the stair" and four of "take the rest if what's
left would be too narrow, or it's the stair's" (`CutFlats`, `CutBeds`, `CutOffices`, `CutShops`), plus two of "one cell
left over is marked for its neighbours" (`RoomPlanner.cpp:1577`, `RoomPlannerShops.cpp:300`). Replace with

```cpp
bool	FindNextStrip(SPlanStrip* psDest, int32 iLeast);	//FindStrip(.., GetReach(), false) || FindStrip(.., GetReach(), true)
int32	FitWidth(const SPlanStrip* psStrip, int32 iFrom, int32 iWide, int32 iNarrowest);
```

`FitWidth` returns `iLeft` when `(iLeft - iWide < iNarrowest) || psStrip->bCore`, else `iWide`; the `Lesser(iWide, iLeft)`
before it in `CutFlats` and `CutBeds` is then implied. `FindStrip`'s `bool bCore` stops being a caller's concern.

### 12. `RoomPlanner.cpp:2116` `FindDoor` and `:2159` `FindRoofDoor`, and `ReachRooms` asking twice
Duplication. Certain (the analyser has the first half). Keeps behaviour.

The two are one scan ("every side of every cell of this room; keep the one with the highest chance") with a different
test of the neighbour and a different salt. One `FindSide(uiCell, uiTo, bRoof, psPlace, peSide)` or a shared loop with
the test passed in. And `ReachRooms` finds the best room by calling `FindDoor`, throws the place away, then calls it
again for the winner, in both of its loops (`RoomPlanner.cpp:2048`,
`FindDoor(PC_Way, (uint16)(PC_Room + uiBest), &sPlace, &eSide);`, and `:2091`): keep `sBestPlace` and `eBestSide` when
the best is found.

### 13. `RoomFurnisher.cpp:2395` `FindStart`, `RoomSpots.cpp:267` `ReachRoom`; the room's middle at `RoomFurnisher.cpp:2405`, `RoomSpots.cpp:281`, `:492`
Duplication. Certain. Keeps behaviour if the one difference is kept.

```cpp
psFrom->Init(psRoom->uiX * PATTERN_SIZE + psRoom->uiWidth * PATTERN_SIZE / 2, psRoom->uiY * PATTERN_SIZE + psRoom->uiDepth * PATTERN_SIZE / 2);
```

Both answer "where is this room walked from: a door, or else the nearest standing place to its middle". They differ in
one thing: the furnisher takes door 0 as it is, the spots take the first door that can still be stood at. Give
`CRoomFloor` `SInt32Vec2 GetMiddle(void)` and `bool FindStart(SInt32Vec2* psDest, bool bFirstDoorOnly)`; both callers
shrink to a line or two and the difference is in one place, named.

### 14. `RoomFloor.cpp:332-334` `AddDoor` and `RoomFurnisher.cpp:2527-2529` `IsStripFilled`: the kind in the middle of a cell's side; and the list of door kinds three times
Duplication. Certain (the analyser has the `GetSidePlace` line). Keeps behaviour.

```cpp
sPattern = mpcGrid->GetPattern(x, y, mpcGrid->GetGroundLevel(x, y) + miStorey * LEVELS_IN_STOREY);
GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &iX, &iY);
uiKind = GetTurnedKind(mpcGrid->GetPatterns()->Get(sPattern.uiPattern), sPattern.uiTurn, iX, iY, BODY_TOP - 2);
```

The furnisher's copy differs only in spelling (`PATTERN_SIZE - 2` for `BODY_TOP - 2`). One
`uint16 CRoomFloor::GetSideKind(int32 x, int32 y, ECitySide eSide)`, which the furnisher calls on `mcFloor`. The kinds
that are doors are then listed at `RoomFloor.cpp:297`, `:335` and `RoomFurnisher.cpp:2530`
(`(uiKind != FK_InsideDoor) && (uiKind != FK_Door) && (uiKind != FK_SteelDoor) && (uiKind != FK_RevolvingDoor)`):
`bool IsDoorKind(uint16 uiKind)` and `bool IsStreetDoorKind(uint16 uiKind)` in `FineKind`, beside `IsFineKindSolid`.

### 15. The level of a storey, six times; and "this prop is on this storey", three ways
Duplication. Certain (analyser has the first). Keeps behaviour.

```cpp
iLevel = mpcGrid->GetGroundLevel(x, y) + miStorey * LEVELS_IN_STOREY;
```

`RoomFloor.cpp:210`, `:235`, `:332`, `:502`, `RoomFurnisher.cpp:2358`, `:2527`; as a height at `RoomSpots.cpp:328` and
`IndoorWays.cpp:458` (and `PropGroups.cpp:400`). One `int32 CCityGrid::GetStoreyLevel(int32 x, int32 y, int32 iStorey)`.
Then "the props of this cell that stand on this storey" is asked as `psProp->uiLevel == iLevel` (`RoomFloor.cpp:249`,
`:505`), as `(sCorner.z >= iFloor) && (sCorner.z < iFloor + PATTERN_SIZE)` (`RoomSpots.cpp:332`) and with a prop's
place unpicked by hand (`RoomFloor.cpp:251-252`) where `CCityGrid::GetPropPlace` does it. One
`bool CCityGrid::IsPropOnStorey(int32 x, int32 y, const SCityProp* psProp, int32 iStorey)` serves all three.

### 16. `RoomSpots.cpp:385` `AddKind`, `:475` `AddFloor`, `OutdoorSpots.cpp:103` `AddThing`: a spot is filled in by hand three times
Duplication. Certain. Keeps behaviour.

```cpp
sSpot.sBody.Init(sStand.x * WALK_UNITS + WALK_UNITS / 2, sStand.y * WALK_UNITS + WALK_UNITS / 2, mpcWays->GetFloorHeight(sStand, psRoom->uiStorey));
```

Nine or ten fields of `SRoomSpot` are set one by one in each of the three (and again at `CityHomes.cpp:708`); "the
middle of a fine cell in WALK_UNITS" is written five times; the six lines that end each of `AddFloor`'s two loops
(`RoomSpots.cpp:497-502` and `:517-522`) are the same but for `uiPlace`. `SOutdoorKind` is `SSpotKind` again ("These are
as SSpotKind has them") with `uiUse` a `uint8` where the other is `eUse`. Replace with
`void InitSpot(SRoomSpot* psSpot, uint16 uiRoom, const SSpotKind* psKind)`,
`SInt32Vec3 GetStandBody(SInt32Vec2 sStand, int32 iHeight)`, an `AddFloorSpot` for the six lines, and `SOutdoorKind` as
`{SSpotKind sKind; bool bFacesTurn;}`.

### 17. Which way a wall runs, spelled five ways in fourteen places
Duplication. Certain (the analyser found one, as IsAlongX). Keeps behaviour.

```cpp
bUpright = (eSide == CS_East) || (eSide == CS_West);        //RoomFurnisher.cpp:2006
bUpright = (uiTurn & 1) != 0;                               //RoomFurnisher.cpp:2165
sPlace.sCorner.x + (((sAt.uiTurn & 1) == 0) ? aiAlong[i] : 0)   //RoomFurnisher.cpp:1758, and :2491
bAcross = (uiTurn == CS_North) || (uiTurn == CS_South);     //RoomSpots.cpp:357, :401, OutdoorSpots.cpp:116
sAlong.Init(((iSide == CS_North) || (iSide == CS_South)) ? 1 : 0, ...   //IndoorWays.cpp:323; RoomPlanner.cpp:1062
```

`SInt32Vec2 GetSideAlong(ECitySide eSide)` beside `GetSideStep` in `CityLayout.h` ((1, 0) for north and south, (0, 1)
for east and west) replaces them all: `sCorner + GetSideAlong(turn) * iAlong`. With it, "is there something at each end
of where this would stand" stops being written twice (`RoomFurnisher.cpp:2124-2127` in `GetWorth`, `:2167-2170` in
`GetLineWorth`), and "the place in front of a side, slid along it" twice (`:1757-1758` in `PutSeat`, `:2490-2491` in
`IsSideReached`). `GetWorth` also uses `bNear` for two things (a near side; something at one end): two names.

### 18. `RoomPlanner.cpp:698` `GetFrontDoor` is `CBuildingBuilder::GetWallPlace` (`BuildingBuilder.cpp:306`) again
Duplication (across areas). Certain. Keeps behaviour.

```cpp
while ((GetBuilt(sPlace.x, sPlace.y) != NULL) && ((GetBuilt(sPlace.x, sPlace.y)->uiStoreys == 0) || (GetBuilt(sPlace.x, sPlace.y)->uiLow > 0)))
```

The same walk in from the lot's front, in the lot's cells here and the city's there. The planner could ask the builder
(which made the door there), or both a free function over the cells. Inside the planner the test in the `while` is
`IsRoof`'s ground-storey half (`RoomPlanner.cpp:545`): name it `IsOpenGround(x, y)` and both use it. Likewise
`CountStorey` (`RoomPlannerWorks.cpp:85`) repeats `LoadStorey`'s test (`RoomPlanner.cpp:566`,
`(psCell->uiUnit == miUnit) && (miStorey >= psCell->uiLow) && (miStorey < psCell->uiStoreys)`):
`bool IsBuilt(int32 x, int32 y, int32 iStorey)`.

### 19. `RoomFurnisher.cpp:1847` `IsStretchFree` asks about a place that `PutRowCell` (`:1873`) may not use
Duplication, with a small fault. A guess that it matters. **Changes behaviour** if made to agree.

```cpp
sCorner.Init(sCell.x * PATTERN_SIZE + (PATTERN_SIZE - sSize.x) / 2, sCell.y * PATTERN_SIZE + (PATTERN_SIZE - sSize.y) / 2);
```

The stretch is tested with the thing in the middle of the game cell. `PutRowCell` puts a desk one fine cell from the
cell's edge (`bDesks ? 1 : ...`) and a `PR_GameCabinet` or `PR_SchoolDesk` in each half. So `iOwed` is counted from a
place nothing will stand at. One `SInt32Vec2 GetRowCorner(uint16 uiProp, SInt32Vec2 sCell, uint8 uiTurn, bool bDesks, int32 iAlong)`
used by both.

### 20. The wall that belongs to the next cell, and the far side, each written by hand
Duplication. Certain. Keeps behaviour.

```cpp
if ((eSide == CS_South) || (eSide == CS_East))
```

`CCityRooms::GetWall` (`CityRooms.cpp:351-358`) and `CRoomPlanner::PutDoor` (`RoomPlanner.cpp:2200-2205`) both move a
south or east side to the next cell's north or west. The rule is `CCityRooms`' own (its header states it), so the
writer belongs there too: `void CCityRooms::PutDoor(int32 x, int32 y, int32 iStorey, ECitySide eSide, bool bDoor)`, both
over one private `SRoomCell* GetWallCell(int32 x, int32 y, int32 iStorey, ECitySide* peSide)`. And `(side + 2) & 3` is
written out at `CityRooms.cpp:357`, `RoomFloor.cpp:885`, `RoomFurnisher.cpp:1751`, `:2138` where `GetOppositeSide`
exists (see finding 27 for why it isn't to hand).

---

## Smells and simpler forms

### 21. `RoomFurnisher.cpp:1721-1727` `CRoomFurnisher::PutSeats`: the sides a seat goes on are worked out by arithmetic nobody can read
Elegance. Certain. Keeps behaviour.

```cpp
for (iSide = bAcross ? 1 : (bDesk ? 2 : 0); iSide < (bAcross ? 6 : (bDesk ? 3 : 8)); iSide += bAcross ? 4 : 1)
...
	iPut += PutSeat(uiProp, &masAt[i], iSide * 2 + ((((iSide & 2) != 0) && !bDesk) ? 1 : 0)) ? 1 : 0;
```

Worked through, the quarter turns that reach `PutSeat` are: across a desk 2, 2; at a desk 0; at a table
0, 2, 1, 3, 0, 2, 1, 3. Say that:

```cpp
static const uint8	auiTable[] = {0, 2, 1, 3, 0, 2, 1, 3};	//Front, back and each side, twice round.
static const uint8	auiDesk[] = {0};
static const uint8	auiAcross[] = {2, 2};
```

and loop over the one chosen. In `PutSeat`, `for (i = iAlong; i < 5; i++)` is the length of `aiAlong`.

### 22. `RoomFurnisher.cpp:1457-1474` `CRoomFurnisher::FurnishAll`: counting and furnishing share one loop body
Smell. Certain. Keeps behaviour.

```cpp
iRooms += (iPass == 0) ? 1 : -1;
iBeds = Greater((psHome->uiBeds - iAll + iRooms) / (iRooms + 1), 1);
```

Pass 0 only counts the rooms that are slept in, but walks the whole body, works out an `iBeds` it throws away and is
kept from furnishing by `if (iPass == 1)`. Two loops read straight: `iRooms = CountSleptIn(psHome);` then the
furnishing loop, with the seven-kind test (`RK_Bedroom` ... `RK_Squat`) as `static bool IsSleptIn(uint8 uiKind)`.

### 23. The furnisher knows props by name in its general code
Smell (tables should drive this). Certain. Keeps behaviour.

```cpp
if ((psKind->uiProp == PR_GuardDesk) || (psKind->uiProp == PR_EmploymentCounter))
{
	PutSeats(PR_SwivelChair, 1, true);
```

Seven predicates (`IsUsed`, `IsCounter`, `IsUsedInFront`, `IsSpreadOut`, `IsDesk`, `IsTable`, `GetLineStep`'s beds), and
props named in the middle of `PutKind` (`PR_Shower`, the two above), `PutSeats` (`PR_BarStool`), `PutRowCell`
(`PR_GameCabinet`, `PR_SchoolDesk` and whose chair), `FindPlaces` (`PR_BoothBench`), `GetBedsideWorth`
(`PR_HospitalBed`). One table of a prop's furnishing traits (flags: not used, front only, spread out, desk, table,
two to a cell; and its seat) puts each fact once, and with finding 4 leaves `IsUsed` and `IsCounter` derived.

### 24. `RoomFurnisher.cpp:43-1172` `gasFurnishings`: masks spelled out on every row; a file with two jobs
Smell. Certain. Keeps behaviour.

```cpp
{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_Wardrobe,	FU_Corner,	90,	0,	1,	0},
```

That mask is on 19 rows, `(HOME(HK_Studio) | HOME(HK_OverShop))` on 34, `(HOME(HK_OpenPlan) | HOME(HK_House))` on 30:
14 masks in all, spelled out on 191 rows, where a gap like finding 3 hides easily. Name each once (`#define HOMES_PLAIN_BEDROOM (...)`) and the rows fit a screen. `uiHomes` is 32
bits for 28 kinds with nothing to stop a 33rd (`static_assert(HK_Max <= 32, ...)`). `uiMost` is a count for most rows and
"of 100 of the places" for `FU_Rows`: a comment on the field, or a second name. And the table is 1,130 of the file's
2,532 lines: `RoomFurnishings.cpp` for it, as `RoomPlannerShops.cpp` was split from the planner.

### 25. `RoomPlanner.cpp:946` `CRoomPlanner::Flood`: a count and a flag packed into one `int32`
Smell. Certain. Keeps behaviour.

```cpp
return iLast - (bWay ? 0x10000 : 0);
```

Callers unpick it three ways: `if (iCells > 0)` (`:1002`, meaning "none of it is beside a way"), `& 0xffff` (`:1540`,
`:1765`, `RoomPlannerShops.cpp:202`). `int32 Flood(int32 x, int32 y, uint16 uiFrom, uint16 uiTo, bool* pbBesideWay = NULL)`
says it. `KeepTogether` (`:1767`) goes further and stores each piece's size *as the cell's value*
(`(uint16)(PLAN_ONE - 1 - iCells)`); it works, but a small array of the pieces' first cells and sizes would need no
comment.

### 26. `RoomPlanner.cpp:1515` `GetFirmStorey` and the plans' order: three things kept in step by hand
Smell. Certain. Keeps behaviour.

```cpp
const SFirmStorey* CRoomPlanner::GetFirmStorey(void) { return &gasFirmStoreys[mePlan - SP_OfficeGround]; }
```

The row is found by offset, so the table must follow `EStoreyPlan` exactly; `IsOffices` (`>= SP_OfficeGround`) and
`IsWideOpen` (`>= SP_OpenOffice`) depend on the enum's order too; `GetReach` is a chain of ifs over the same facts; and
`SFirmStorey::uiPlan` is never read (analyser). One table by `EStoreyPlan` for every plan, with its reach, whether it's
wide open, its home, its room and its widths, replaces all four; at the least
`static_assert(sizeof(gasFirmStoreys) / sizeof(SFirmStorey) == SP_Max - SP_OfficeGround, ...)` and a check of `uiPlan`.

### 27. `GetOppositeSide` lives in `BuildingBuilder.h`, so the simulation's files include the building builder
Smell (layering). Certain. Keeps behaviour.

```cpp
#include "BuildingBuilder.h"
```

`RoomSpots.cpp:24`, `OutdoorSpots.cpp:23` and `IndoorWays.cpp:22` include it for that one-line function and nothing
else (it brings `BuildingPlanner.h`, `GroundMaker.h` and `RoomPlanner.h`). Move `GetOppositeSide` to `CityLayout.h`
beside `GetSideStep`, with `GetSideAlong` of finding 17; the three includes go, and `CityRooms.cpp`, `RoomFloor.cpp`
and `RoomFurnisher.cpp` can call it (finding 20). `GetChance` is the same case for the planner.

### 28. `IndoorWays.cpp:626` `CIndoorWays::FindWayRound`: two arguments reach `FindWay` through members
Smell. Certain; the eviction is a guess. Keeps behaviour.

```cpp
mbNoStair = bStair;
...
pcFloor->SetAvoided(sBy, bStair ? 0 : iFar);
bFound = FindWay(pasDest, sFrom, sTo);
pcFloor->SetAvoided(sBy, 0);
mbNoStair = false;
```

Set, call, set back: `FindWay` behaves differently by what was left in `mbNoStair` and in one cached floor. `pcFloor`
is a slot of a 12-floor cache that `FindWay` itself reloads from; a walk over twelve storeys by stair would load another
storey into that slot with `miAvoided` still set (`LoadStorey` doesn't clear it). Make the private worker take them:
`bool FindWayBy(pasDest, sFrom, sTo, bool bNoStair, const SInt32Vec2* psAvoided, int32 iAvoided)`, passed down to
`AddLine`, which sets and clears the avoided place round its own `FindWay` on the floor it has just fetched.

### 29. Long functions with a clear place to cut
Smell. Certain. Keeps behaviour.

- `RoomPlanner.cpp:2018` `ReachRooms` (88 lines) does three jobs and a check: doors from the way, a door from the roof,
  doors from room to room, then "is any left". `ReachFromWay`, `ReachFromRoof`, `ReachFromRooms`. `uiBest` doubles as
  the roof loop's "found" flag (`(ui < uiEnd) && (uiBest == SIZE_MAX)`).
- `RoomPlanner.cpp:1869` `WriteRooms` (77 lines): cut out `ERoomKind GetWayKind(bool bOwn)` (the three-deep ternary
  at `:1922-1923`) and `void CountBeds(SCityHome* psHome, const SCityRoom* psRoom)` (the two assignments to `uiBeds`
  at `:1942-1943`, which are a `switch` on the room's kind).
- `IndoorWays.cpp:537` `FindWay` (80 lines, 16 locals): `AddLiftWay` and `AddStairWay` after the core is chosen.
  `GetBesideWall(psCore->sStair, psCore->eStairSide, 2)` is written at `:254`, `:385` and `:602`: `GetStairFoot(psCore)`.
- `RoomFurnisher.cpp:2291` `TryPlace` (71 lines): make the parts and see they fit; mark them and see all's reached (or
  undo); add them to the city. Three functions.
- `RoomPlanner.cpp:418-426` `PlanStorey`: `!IsOffices() && !IsShops()` is carried in a `while`'s condition and a
  `for`'s; `if (!IsOffices() && !IsShops()) { CutHomes(iReach); }` with both loops inside reads as what it is.

### 30. `StandingPlaces.h:55-59`: four arrays by person that are one
Smell. Certain. Keeps behaviour.

```cpp
CArrayTemplate<SPlace>				masMine;		//By person,
CArrayTemplate<bool>				mabMine;		//and whether they've one.
CArrayTemplate<uint32>				mauiSince;		//The same: the tick that they took it.
...
CArrayTemplate<SStandingBy>			masBy;			//The same: it isn't worked out again until they stand elsewhere.
```

`Make` adds to all four in step and every function reads two or three of them for the same `uiWho`. One
`CArrayTemplate<SStander>` (`{SPlace sPlace; uint32 uiSince; bool bMine; SStandingBy sBy;}`). In the same file two
guards that don't change sit inside loops over the sides: `StandingPlaces.cpp:286`
(`(sFine.x < STAND_FROM_ROOM) || (sFine.y < STAND_FROM_ROOM)`) and `:316` (`(sFine.x > 0) && (sFine.y > 0)`); and
`Take` (`:135`) fetches a pointer only to test it for NULL (`mcWhos.HasKey(&sPlace)`).

### 31. `CityRooms.cpp:179` `CCityRooms::Init`: a lot that isn't divided has 65,535 rooms, and each caller must know
Smell. Certain. Keeps behaviour.

```cpp
memset(masLots.GetData(), 0xff, masLots.NumElements() * sizeof(SLotRooms));
```

That makes `uiFirstCell` `UINT32_MAX`, which is meant, and `uiRooms`, `uiHomes` and `uiCores` `0xffff`, which isn't. So
`CountPeople`, `IndoorWays.cpp:111`, `CityHomes.cpp:248` and `:588` each test `uiFirstCell != UINT32_MAX` before a loop
that would otherwise run 65,535 times. Zero the counts in `Init`, and give the test a name:
`bool CCityRooms::IsDivided(size uiLot)`. (`CountPeople` and `Report` also both write
`IsHomeKind(kind) ? uiBeds : 0`.)

### 32. `RoomPlanner.cpp` and `RoomPlannerWorks.cpp`: the salts of `GetChance` are bare numbers that run into each other
Smell. Certain. Naming them keeps behaviour; untangling them **changes** it.

```cpp
uiHash = (uint32)GetChance(x + mpsLot->cRect.GetLeft(), y + mpsLot->cRect.GetTop(), 910 + iSide + miStorey * 4);
```

900, 901, 902, 903, 905 (twice, `:246` and `:256`), `910 + iSide + miStorey * 4`, `930 + iSide + miStorey * 4`, 930
and 931 again in `RoomPlannerWorks.cpp:116` and `:150`, `940 + psRoom->uiRoom`. From storey 5 the door salts are the
roof-door salts, and a little higher both run into the office-room salts. Nothing breaks (two choices share a dice throw), but an enum
of salts (`RC_Dormitory = 900, ...`) with the storey added to `x` in place of the salt would make each throw its own.

### 33. Smaller simplifications
Elegance. Certain. Keeps behaviour.

- `RoomSpots.cpp:385` `AddKind` takes `psKind == NULL` for "only looked at" and answers it with six
  `(psKind != NULL) ? ... : ...`; three more uses rest on `uiUse` having been set from it. A
  `static const SSpotKind gsLookedAt = {0, SU_Stand, BEHAVIOUR_NONE, 0, 0, AT_Here, 1, 0, 0, 0, 0};` passed by
  `AddThing` removes them all.
- `RoomSpots.cpp:38-191` `gasSpotKinds`: "no need" is `0` (which is `CN_Hunger`) on the rows without a task and
  `NEED_NONE` on those with one. Harmless (`CityHomes.cpp:1159` skips `BEHAVIOUR_NONE`), but write `NEED_NONE`. Rows
  from 99 on have lost the columns' alignment.
- `RoomSpots.cpp:323-324` asks `(psCell == NULL) || (psCell->uiRoom != uiRoom)` of a floor it has just loaded with that
  room: `!mcFloor.IsInRoom(x, y)`.
- `RoomParts.cpp:46-52` `HasOutsideWall`: the `switch` that picks the edge cell is `GetSidePlace(eSide, i, 0, &x, &y)`
  (`FinePattern.cpp:81`), the same cells in another order.
- `RoomFloor.cpp:552` `Put` writes `bThere ? 1 : 0` and `:242` `(uint8)(uiFilled & 1)` for `FLOOR_FILLED` and
  `FLOOR_FREE`.
- `RoomPlannerShops.cpp:252` `PutToilets` calls `GetFrontDoor()` (a walk over the lot) for every cell of the room, twice;
  `PlanShop` has `sDoor` and can pass it. `OutdoorSpots.cpp:85` works out `GetPropPlace` and `GetPlainProp` inside the
  loop over kinds, for every prop of the city three times: hoist both.
- `RoomFurnisher.cpp:1515`, `:1943`: `Kill(); Init();` on `masThings` and `masPlaces` where `ReInit()` is used
  everywhere else.
- `RoomPlanner.cpp:609` and `:734`: `if (Get(x, y) == PC_Free) { Set(x, y, PC_Way); }`, and in other shapes at `:623`
  and `:741`: `MakeWay(x, y)`. `RoomPlannerShops.cpp:170-172` calls `Get(x, y)` three times and `GetFromFront` up to
  three for one cell.

---

## The analyser's findings in these files

All are notes; there's no `warning:` line in this area.

| Finding | Verdict |
|---|---|
| `CityRooms.cpp:417` HelperBypassed: `DrawPlan` writes out what `GetRect` returns | Worth doing (one line). |
| `IndoorWays.cpp:410` RepeatedExpression: `GetSidePlace(eSide, PATTERN_SIZE / 2, 0, ..)` in 3 places | Worth doing: finding 14. |
| `OutdoorSpots.cpp:114`, `RoomFloor.cpp:512` RepeatedExpression: `GetPropTable()->Get(p)->asSizes[turn]` (20 times in this area) | Worth doing: `SInt32Vec2 CCityGrid::GetPropSize(uint16 uiProp, uint8 uiTurn)`. |
| `RoomFloor.cpp:210` RepeatedExpression: ground level plus storey | Worth doing: finding 15. |
| `RoomFloor.cpp:451`/`:530` NearDuplicate: `CanPut` and `Put` | Worth doing, small: both ask "has the prop anything in this column"; one `bool HasColumn(const SPropShape*, uint16 uiProp, uint8 uiTurn, int32 x, int32 y)` and the two loops stay. |
| `RoomFloor.cpp:899` / `FootPaths.cpp:453` NearDuplicate: `IsStraight` and `IsInSight` | False: one rounds, the other truncates, and they test different things of different cells. |
| `RoomFloor.h:83` DataClump: `uiProp`, `uiTurn`, `sCorner` to 6 functions | Not worth doing alone: the furnisher's `SFurnished` already holds them; if anything, `CRoomFloor` takes that. |
| `RoomFurnisher.cpp:1398` MemberNotInitialised: `miAt` | Worth doing: finding 6 (`masAt` too). |
| `RoomFurnisher.cpp:2006` HelperBypassed: `IsAlongX` (`CityTraffic.cpp:157`) | Worth doing, but not by calling that one (it's in no header): finding 17. |
| `RoomFurnisher.h:115` UnusedResult: `PutSeats` | Worth doing: finding 9. |
| `RoomParts.cpp:68` / `Guide.cpp:462` NearDuplicate: `IsOpen` and `GetLevelsUsed` | False: two loops over a pattern that count different things. |
| `RoomPlanner.cpp:167` MemberNotInitialised: 13 members | Not worth doing: all are set by `Plan`, `PlanUnit` or `PlanStorey` before any read. (Cheap if wanted.) |
| `RoomPlanner.cpp:363` HelperBypassed: `mePlan == SP_House` for `IsHouse()` | Worth doing (one line). |
| `RoomPlanner.cpp:1723` / `RoomPlannerShops.cpp:121` NearDuplicate: `CountCells` and `ChangeAll` | Not worth doing: all they share is the loop over the lot, which is written 21 times in the planner. |
| `RoomPlanner.cpp:2116`/`:2159` NearDuplicate: `FindDoor` and `FindRoofDoor` | Worth doing: finding 12. |
| `RoomPlanner.h:111` UnusedField: `SFirmStorey::uiPlan` | Don't delete: check it (finding 26). |
| `SeatSteps.h:59` LongParameterList: `Move` takes 8 | Not worth doing: one caller, and three of them are what it changes. |
| `StandingPlaces.h:49` UnusedField: `mpcHomes` | Worth doing: finding 9. |
| `CityFormat.h:207` EnumFactScatter: `IsOpenKind` (`CityRooms.cpp:159`) | Not worth doing here: the three kind tests already sit together beside the names table. |
| `FineKind.h:63` EnumFactScatter: `CRoomFloor::GetFilledIn` | Worth doing: finding 14 (`IsDoorKind`). |
