# Review B: buildings

Files read in full: `BuildingBuilder.h/.cpp`, `BuildingPlanner.h/.cpp`, `BuildingPatterns.h/.cpp`,
`BuildingFittings.h/.cpp`, `BuildingCrossings.h/.cpp`, `BuildingLooks.h/.cpp`, `Facades.h/.cpp`, `DoorTurns.h/.cpp`
(all under `/home/andrew/Codaphela/SiberCity/Libraries/SiberCityLib`). Nothing was edited, built or run.

Line numbers are as read on 2026-12-27; `Facades.cpp` changed while I was reading (its `strcmp` became
`StringCompare`), so its numbers are one higher than the analyser's.

Clean, nothing to report beyond a line each in the lists below: `DoorTurns.cpp`, `BuildingLooks.cpp`, and
`BuildingCrossings.cpp` apart from its share of the duplicated idioms. I found no leak (every `Init` has its `Kill` on
every path), no pointer kept across an `Add` on its own array, no wrong "none" value and no narrow type that
overflows at real sizes (`uiStoreys` and the 255 levels of a column hold 40 storeys with room to spare).

Counts: 7 problems, 11 duplications, 10 smells and elegance.

---

## Problems

### P1. Half a screen can be left hanging — `BuildingFittings.cpp:1002`, `CBuildingFittings::HangScreen`
Problem. Likely. Fix changes behaviour (only where it is wrong today).

```cpp
if (Hang(x, y, eSide, iStorey, 6, (uint16)(uiProp + ((eSide == CS_South) ? 0 : 1))) && Hang(sNext.x, sNext.y, eSide, iStorey, 6, (uint16)(uiProp + ((eSide == CS_South) ? 1 : 0))))
{
	return;
}
```
`Hang` puts the prop when it succeeds. If the first half goes up and the second is refused (the cell beside the
second is another lot's ground that isn't a yard, park or car park; a walkway's door is in that wall; a prop is already
there), the first half stays and the loop goes on to hang a whole screen somewhere else. `CBuildingFittings::CrossAt`
and `CPropPlacer::PutThing` both do it properly ("All of it is tried before any is put"). Split `Hang` into
`bool CanHang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)` (every test, with
`mcPlacer.CanPut`) and the put; `HangScreen` asks `CanHang` of both halves first.

### P2. The shop recess asks about the wrong cell — `BuildingFittings.cpp:738`, `CBuildingFittings::FitShopFront`
Problem. Likely. Fix changes behaviour.

```cpp
if ((GetLotChance(296 + iUnit) < 22) && !mpcBuildings->IsBeforeDoor(x, y))
```
`IsBeforeDoor` is "whether another lot's back door opens on to it" and every other caller (`StandAgainst:414` and
`WetUnder:537` here, `GetSharedYardFeatures`, and all of those in `OpenGround.cpp`, `GroundFittings.cpp` and
`ServiceParking.cpp`) passes an open cell outside a wall. Here `(x, y)` is the shop's own built cell, so the test
compares this cell's x or y with its own building's back door place: true or false for no reason to do with the recess.
The recess stands in the cell beside, so it should be `GetBeside(x, y, eSide)` that is asked about.

### P3. "From the ground to the top of the wall, or not at all" isn't kept — `BuildingFittings.cpp:426`, `StandAgainst`; `:920`, `HangFireEscape`; `:1045`, `PutWorks`
Problem. Likely. Fix changes behaviour (only where a piece is missing today).

```cpp
if (!Hang(x, y, eSide, 0, PROP_FOOT, uiFoot))
{
	return false;
}
for (iStorey = 1; iStorey < mpcBuildings->GetStoreys(x, y); iStorey++)
{
	Hang(x, y, eSide, iStorey, 0, uiMore);
}
```
Only the foot's result is read. `ShapeWall`'s comment says buttresses and pipes "go up it before anything else is hung
there", but `HangAll` hangs the screen, the tall sign, the fire escapes, the cradle and the galleries first ("The
largest things first"), so an upper piece can be refused and the buttress is left with a gap, or as a foot alone. The
fire escape's storeys (`Hang(x, y, eSide, iStorey, 0, PR_FireEscape)` in a loop) and the chimney's upper half are the
same. With P1's `CanHang`, ask every storey before hanging any; and correct the comment or the order.

### P4. The same chance is asked for two different things — `BuildingFittings.cpp:396/453`, `:457`, `:657/679`
Problem (small). Certain that the numbers collide; the fix changes behaviour.

`ECitySide` is North 0, East 1, South 2, so `n + eSide` takes `n + 1` and `n + 2`:
- `GetLotChance(290) < 65` picks the wide pipe's kind in `ShapeWall` and `GetLotChance(290) < 46` picks the cornice in
  `EdgeWall`: a building with a cornice always has the plain pipe, never the warm one, at the first place along.
- `(GetLotChance(291 + eSide) < 50) && (iStorey == 1 + GetLotChance(293) % 2)` in `EdgeWall`: on a south wall both are
  chance 293.
- `GetLotChance(174 + eSide) < 60` in `HangWallLamp` is chance 176 on a south wall, and `HangCradle` asks
  `GetLotChance(176) >= 40`: a building with a cradle always has lamps along its south wall.

The cause is S2 below (bare numbers). If the cities may not change, leave the three and only name them.

### P5. Features are read after `GetFeatures` said there were none — `BuildingBuilder.cpp:818-822`, `CBuildingBuilder::BuildColumn`; six places in `BuildingFittings.cpp`
Problem (latent). Certain that it is fragile; nothing goes wrong today. Fix keeps behaviour.

```cpp
if (GetFeatures(x, y, iLevel, &sFeatures) && GetBuildingProp(&sFeatures, &uiProp, &uiTurn) && !IsMotorwayPier(mpcLayout, x, y))
...
else if ((sFeatures.uiPart == BP_Storey) && (sFeatures.uiUpper == 0) && (sFeatures.uiWalls == 0) && (sFeatures.uiThing == IT_None) && ...
```
`GetFeatures` zeroes the features and `BP_Storey` is 0, so "no features" reads as an empty storey with no walls: a
loose chair's cell. It is only right because the one way `GetFeatures` returns false inside a lot sets
`uiPart = BP_Post` first. `FitWorkWall:587`, `IsDark:637`, `FitShopFront:718`, `PasteWall:782`, `FitPipes:816` and
`StandAgainst:413` ignore the result too. Either put a `BP_None` first in `EBuildingPart` (a part's number isn't
written to the city; look for a test that zeroes a features and means a storey) or test the result.

### P6. `GetOutside` never returns for a cell with no lot — `BuildingBuilder.cpp:426`, `CBuildingBuilder::GetOutside`
Problem (latent). Certain; not reached today. Fix keeps behaviour.

```cpp
psLot = GetLot(x, y);
while (GetLot(sOutside.x, sOutside.y) == psLot)
```
`GetLot` is NULL for a road cell and NULL outside the city, so for a cell that isn't a lot's the walk goes on past the
city's edge for ever. Every caller today (`GetDrop` from `PlaceDoors`, `GetStoreyFeatures`, `GetBackOpening`,
`PutSteps`; `GetDoorCost`) has a lot's cell, but `GetDrop` and `GetDoorCost` don't say so. Stop at
`!mpcLayout->IsInside(...)`. `IsAtFront:671` dereferences the same NULL.

### P7. Comments that say something else
Problem (comments). Certain. Keeps behaviour.

- `BuildingPlanner.cpp:290`, `IsLookNear`: "a lot that's no further than a street's width away", but it uses
  `LOOK_NEAR`, "Game cells, an alley's width" (3). `HasNeighbourLike:243` says an alley's width and writes the 3 out
  four times in place of `LOOK_NEAR`.
- `BuildingBuilder.cpp:35-37`: `PITCHED_STOREYS` was put between the two halves of one sentence, so `DOOR_HIGHEST`'s
  comment "and above it with them" now follows "The most a building with a roof that isn't flat has."
- `BuildingPlanner.cpp:47`: the column heading of `gasBuildingKinds` names 17 uses; `LU_Max` is 19 (under the
  motorway and slip road are missing).
- `BuildingFittings.h:64-66`: the class comment was re-wrapped badly and lists pipes twice ("ledges, buttresses, pipes
  as thick as a person,\n//signs, screens and pipes, and cables over alleys").
- `BuildingBuilder.cpp:1495`, `GetPitchedRoof`: "never where people go or by the railway" is nowhere in the code but
  as zeroes in an unlabelled table (S1).

---

## Duplication

### D1. A lot's front coordinates are worked out in five places — `BuildingPlanner.cpp:368`; `BuildingBuilder.cpp:136`, `:155`, `:312`, `:350`, `:1745`
Certain. Keeps behaviour.

`CBuildingPlanner::GetPlace` (along, back → cell), `GetPlaceInLot` (its inverse), `GetWallPlace`'s first two lines
(which are `GetPlace(iAlong, 0)` written with nested conditions on `sStep`), `FindBackDoor`'s copy of those two lines
for another side, `GetFrontLength`, and the length and depth again in `Plan:121-123` and `GetCarParkFeatures:1745`.
`(eSide == CS_North) || (eSide == CS_South)` is written out in seven of them. Put beside `SLayoutLot`:
```cpp
bool       IsSideAlongX(ECitySide eSide);
int32      GetLotLength(const SLayoutLot* psLot);
int32      GetLotDepth(const SLayoutLot* psLot);
SInt32Vec2 GetLotEdge(const SLayoutLot* psLot, ECitySide eSide, int32 iAlong, int32 iBack);   //GetPlace is this with eFront.
void       GetPlaceInLot(const SLayoutLot* psLot, int32 x, int32 y, int32* piAlong, int32* piBack);
```

### D2. "The built cell at x, y", "the building at x, y", "the unit at x, y"
Certain. Keeps behaviour.

- `mpasCells->Get((size)y * mpcLayout->GetWidth() + x)` seven times in `BuildingPlanner.cpp` (247, 416, 440, 541,
  839, 850, 864) and at `BuildingCrossings.cpp:171`; `CBuildingBuilder::GetCell` is the same. Give the planner and the
  crossings a `GetCell(x, y)`, or pass all three one small `CBuiltCells` (the array and the width).
- `masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot)` nine times in `BuildingBuilder.cpp` (twice on lines 1093-1094):
  `SLotBuilding* GetBuildingAt(int32 x, int32 y)`.
- `GetUnit(x, y)` is called three times in one condition at `:1594` and three times at `:1509`; hold it in a local.

### D3. The cell beside — `x + sStep.x, y + sStep.y` 16 times in `BuildingBuilder.cpp`; `CBuildingFittings::GetBeside`; `HangSigns:988-989`
Certain. Keeps behaviour.

`GetBackOpening` writes it four times in one loop body, `GetRoofFeatures:1547` three times in one condition.
`CBuildingFittings::GetBeside` is the function, but private to the fittings. Make it free, beside `GetSideStep`:
`SInt32Vec2 GetBeside(int32 x, int32 y, ECitySide eSide);`. `HangSigns` reuses `sStep` to hold that cell, which reads
wrongly for the rest of the function.

### D4. The two sides that are seen
Certain. Keeps behaviour.

`(1 << CS_East) | (1 << CS_South)` at `BuildingBuilder.cpp:774, 1213, 1373, 1580`, as two tests at `:1801`, as
`mbStreetBehind` at `BuildingPlanner.cpp:124` and as `CStreetFittings::IsFaceSeen`; `HangAll` and `HangGalleries` name
the two sides by hand; `(eSide == CS_South) ? CS_East : CS_South` ("the next cell along a seen wall") at
`BuildingFittings.cpp:749, 958, 997`; `(eSide == CS_South) ? x - mpsLot->cRect.GetLeft() : y - mpsLot->cRect.GetTop()`
at `:343, 383`. One `#define SEEN_SIDES`, `bool IsSeenSide(ECitySide)`, `ECitySide GetAlongSide(ECitySide)`.

### D5. A wall cell's facts are worked out again by every function that fits it — `BuildingFittings.cpp`, `FitWall` and the eleven it calls
Certain. Keeps behaviour (`GetFeatures` changes nothing).

This is the (x, y, side, storey) clump. `GetFeatures` is called in ten places and `GetBeside` in thirteen; for one
ground-storey wall cell `FitWall` leads to up to six calls of `GetFeatures` for the same level (`FitShopFront`, `PasteWall`,
`HangWallLamp` through `IsDark`, `LightWall`, `FitPipes`, `EdgeWall`) and `LightWall` asks
`mpcLayout->GetGround(sBeside.x, sBeside.y) != CG_Lot` four times. Fill one struct in `FitWall` and pass it:
```cpp
struct SWallCell
{
	int32				x;
	int32				y;
	ECitySide			eSide;
	int32				iStorey;
	int32				iAlong;		//Along the wall from the lot's corner.
	SInt32Vec2			sBeside;
	ECityGround			eBeside;
	SBuildingFeatures	sFeatures;	//Of the storey's lower level.
};
```
`FitHomeWall`, `FitWorkWall`, `EdgeWall`, `LightWall`, `WetUnder`, `PasteWall`, `FitPipes`, `FitShopFront`,
`HangWallLamp` then take `const SWallCell*`, and `Hang` takes it with `iUp` and the prop. `IsDark(x, y, 1)` is called
by `FitWorkWall` for every storey and walks every storey each time; its answer for a column can be found once.

### D6. The pipe up a wall is decided twice, and a storey's front three times — `BuildingBuilder.cpp:1217`, `:1284`; `:1113-1125`
Certain. Keeps behaviour.

`GetChance(x, y, 90) < 9` → `WF_Pipe` is in both `GetRoomFront` and `GetWallFront` and must stay the same for a pipe
to go "up the whole of a wall": `bool HasWallPipe(int32 x, int32 y)`. In `GetStoreyFeatures` `uiFront` is set by
`GetWallFront`, thrown away and set again by `GetRoomFront` if the storey is divided, then replaced by `GetLaidFront`.
Ask `GetRoomFeatures` first and call only the one that's wanted. `GetWallFront`'s `bool bShop` picks between two
unrelated rules; a shop's is one line and can be written where it's called.

### D7. The planner's kinds share their opening lines, not their shapes — `BuildingPlanner.cpp`, `PlanCourt` to `PlanGrown`
Certain. Keeps behaviour if each helper is given the random number as an argument, as now.

The analyser's 72-82% for `PlanTerraces`, `PlanStilts` and `PlanMarketHall` is three statements they share with six
others; merging the three would hide that they are different buildings. Take out what is repeated instead:
- `Lesser(Greater(mpsLot->iStoreys, n) + more, most)` nine times (736, 766, 792, 889, 912, 933, 958, 979, 1008):
  `int32 LimitStoreys(int32 iLeast, int32 iMore, int32 iMost)`.
- `AddUnit(miLength / 2)` twelve times: `AddWholeUnit()`.
- `Set(miLength / 2 - 2, miDepth / 2 - 2, UNIT_CORE, UNIT_CORE, 0, iStoreys, style)` at 810 and 893:
  `SetCoreBox(int32 iStoreys, uint8 uiStyle)`, the 2 being `UNIT_CORE / 2`.
- `iYard = (miDepth >= BUILDING_NARROWEST * 2 + 1) ? 3 : 1;` at 932 and 957.
- `iUnits = Lesser(Greater(miLength / SHOP_WIDTH, 2), BUILDING_UNITS)` and the `iWide`/`iAlong` stepping at 634-654
  and 675-686 (`PlanShopRow`, `PlanHouseRow`).
- The "no further than 3 cells from this lot" test at 243-244 and 306-307:
  `bool IsLotNear(const SLayoutLot* psOther, int32 iCells)`.
- The two loops `for (iSide ...) MoveSideIn(&cRect, (ECitySide)iSide, n)` in `PlanBlock` (584, 594).

### D8. `Facades.cpp`: four pairs
Certain. Keeps behaviour.

- `AddGrounds:489` and `AddInsides:525` differ in the folder, the size, a flag and the array. One
  `static bool LoadPainted(const char* szDirectory, const char* szFolder, uint16 uiKind, int32 iWidth, int32 iHeight, ARGB32* pasDest)`
  leaves each a five-line loop.
- `AddWarmShop:758` is `AddWindow(uiLit, SIZE_MAX, <the dark shop's facade>, true)` followed by
  `psWindow->uiDark = SIZE_MAX`; have `AddWindow` return the window.
- `AddSheets:428-431/443-446` and `454-457/462-465`: load `LOOK_SHEETS` pictures, use them, kill them, twice.
- `WriteFacadeSheets:330-348` runs one loop over three ranges and decodes the index three times
  (`ui < NumBuildingStyles() + CK_Max`, `ui >= NumBuildingStyles() && ...`, `ui - NumBuildingStyles() - CK_Max`).
  Three short loops calling one `WriteSheet(pcSheet, pcStrip, szPictures, szName)` say it plainly.

### D9. `HangSigns` works out by hand what `CPropPlacer` does — `BuildingBuilder.cpp:996`, `CBuildingBuilder::HangSigns`
Likely worth it. Keeps behaviour only if the sign stays in the ground's level as now.

```cpp
iRise = (GetGroundRise(mpcGrid->GetSlope(sStep.x, sStep.y), (uint8)(sPlace.x * 2 + psShape->asSizes[uiTurn].x), (uint8)(sPlace.y * 2 + psShape->asSizes[uiTurn].y)) + 8) >> 4;
```
is `CPropPlacer::FindPlace`'s expression (`PropPlacer.cpp:119`), and then `CanPut` is asked as well. Give the placer
`int32 GetRise(int32 x, int32 y, uint16 uiProp, uint8 uiTurn)` and use it in both. `HangSigns` and `PutSteps` are also
the only hanging the builder does itself; `CBuildingFittings` is where the rest is.

### D10. "Is it wall all the way up" — `BuildingFittings.cpp:419-425`, `StandAgainst`; `:907-913`, `HangFireEscape`
Certain. Keeps behaviour.

One loops and returns false, the other is an empty-bodied `for` whose counter is tested afterwards. One
`bool IsWallAbove(int32 x, int32 y, ECitySide eSide)` (every storey from 1 to the top) serves both.

### D11. By-district and by-look knowledge kept by hand
Certain. Keeps behaviour.

- `mpcLayout->GetBlocks()->Get(psLot->uiBlock)->eDistrict` at `BuildingFittings.cpp:185, 211, 792`,
  `BuildingBuilder.cpp:1700`, `BuildingPlanner.cpp:217`; and three tables by district in the fittings (`aiParts`,
  `aiDead`, `aiChances`) that are one table of three columns.
- `PickLooks:277` and `IsLookNear:311` do a look's arithmetic themselves (`1 + ... % (BUILDING_LOOKS - 1)`,
  `(uiLook - 1) % iAlike`) where `BuildingLooks.h` has `MakeLook` and `GetLookTint`; `MakeLook` is called only by a
  test. `IsLookNear`'s `iAlike` is a modulus standing for "the tint" or "all of it".
- `TintWall` (`BuildingLooks.cpp:87-89`) unpacks red, green and blue with shifts where SupportLib has
  `Get32BitColour`.

---

## Smells and elegance

### S1. What a use is like is in four places, one of them unreadable — `BuildingBuilder.cpp:42-64`, `:1501`, `:1335`; `BuildingFittings.cpp:170-171`
Smell (parallel tables). Certain. Keeps behaviour.

```cpp
static const int32	aaiChances[LU_Max][2] = {{0, 0}, {0, 0}, {0, 0}, {10, 80}, {0, 0}, {0, 0}, {34, 45}, {24, 15}, ...
```
is two more columns of `gasLotPlans` (`iPitched`, `iPitchedGlass`); `IsHome`, `IsIndustry` and `GetWallLayout`'s
`(eUse == LU_Apartments) || (eUse == LU_Hotel)` are two more. `gasLotPlans[]` has no size, so a new use compiles
without a row: declare it `[LU_Max]`. Its styles are bare numbers (`{2, 10, 6, 11}`) where `EBuildingStyle` has names;
that is why the analyser thinks `BS_GlassTower` is unused.

### S2. Chances are told apart by bare numbers — everywhere `GetChance` and `GetLotChance` are called
Smell. Certain. Naming them keeps behaviour; renumbering changes it.

About 60 literals in this area (1-5, 90, `100 + iStorey`, 120, `200 + iStorey`, 300, 310-313, 400, 410-412, 500, 501,
`500 + eSide`, `600 + iLevel`, `700 + iStorey`, 800, 850, 940, 1300+, 1400-1408, `1500 + iStorey`, and the fittings'
1-296 over `LOT_FITTINGS`). Ranges run into each other (`100 + iStorey` reaches 120 at the twentieth storey;
`LOT_FITTINGS + 80 + eSide + iStorey * 4` in `FitPipes` crosses every lot chance from 90 up), and P4's three
collisions came from this. One `enum EChance` with a name each, and bases far enough apart for what's added.

### S3. Tables that follow an enum with nothing to hold them to it — `BuildingPatterns.cpp:577, 651-653`; `Facades.cpp:108, 609`
Smell. Certain. Keeps behaviour.

`auiIndoors`, `auiRoofs`, `auiYards` and `auiGrounds` are indexed by `EIndoorThing`, `ERoofThing`, `EYardThing` and
`EYardKind`, none of which has a `_Max` to size them by. Order is relied on silently in
`psFeatures->uiThing >= RT_Sheet` (`BuildingPatterns.cpp:461`, and `< RT_Sheet` at `BuildingFittings.cpp:1043`) and
`(eFront >= WF_Panel) && (eFront < WF_Garage)` (`:151`): name them `IsPitchedRoof`, `IsWallPiece`. `gasFanPlaces` finds
its style by comparing names (`"concrete slab"`), so renaming a style loses its fan without a word: index it by
`EBuildingStyle`. `&gasFacadeStoreys[FACADE_SHEET_ACROSS + 2]` is "the dark shop" by its place in the table.

### S4. `BuildingBuilder.h` is where everybody's helpers live — `BuildingBuilder.h:153-158`
Smell. Certain. Keeps behaviour.

`GetChance`, `GetOppositeSide`, `MoveSideIn` and `gasLotPlans` are declared there, so `BuildingPlanner.cpp` includes
the builder that includes the planner, and `Facades.cpp` includes it for one hash. `GetOppositeSide` belongs with
`GetSideStep`; `GetChance` in a header of its own with S2's enum; `SLotPlan` in its own. Fourteen functions used only
in their own file aren't `static` and aren't in a header (`IsInRect`, `GetPlaceInLot`, `GetFrontLength`; `MakeWindow`,
`MakeOpening`, `MakeStorey`, `MakeInsideWalls`, `MakeSawTooth`, `GetFromSide`, `MakePitchedRoof`, `MakeRoof`,
`MakeStair`, `MakeLift`, `MakeYard`), while `MakeWallPiece` and `MakeBars` beside them are. `DoorTurns.cpp` includes
`CityLayout.h` only for `Greater`.

### S5. `CBuildingBuilder` has three jobs and `BuildingBuilder.cpp` 1,867 lines
Smell. Certain. Keeps behaviour.

(a) Doors: `PlaceDoors`, `FindUnitDoor`, `GetWallPlace`, `FindBackDoor`, `GetDoorCost`, `GetDrop`, `GetOutside`,
`IsBeforeDoor`, `PutSteps`. (b) What a cell is, with nothing changed: `GetFeatures` and the twenty it calls.
(c) Making it: `BuildColumn`, `PutThing`, `PutDesk`, `PutLooseChair`, `HangSigns`. A file each is the cheap cut
(`BuildingDoors.cpp`, `BuildingFeatures.cpp`); (b) as a class of its own is the better one, since the fittings, the
open ground and the rooms only ever ask (b). `Init` runs the whole plan (planner, steps, doors, crossings, rooms).
Within (b), `GetStoreyFeatures` does six things (walls, front opening, back opening, front, room, indoor thing) and
`GetRoofFeatures` five (terrace, parapets, saw tooth, pitched corners, what stands on it).

### S6. `SBuildingFeatures` fields mean different things by part — `BuildingPatterns.h:225-243`
Smell. Certain. Keeps behaviour.

`uiFront` is an `EWallFront`, or 1 for a roof that's a terrace (`BuildingBuilder.cpp:1543` writes `? 1 : 0`,
`MakeRoof` tests `!= 0`); `uiInside` is a roof's corners or a storey's inside walls with ways shifted up four (`0x0f`
at `:1147`); `uiWalls` is walls, parapets or fences. It has to stay 16 bytes as a key, but a `#define ROOF_TERRACE 1`
and a name for the mask would let the code say which it means.

### S7. Numbers with no name
Smell. Certain. Keeps behaviour.

- `BuildingBuilder.cpp:719`, `IsPost`: `((iEdges & 5) != 0 && (iEdges & 10) != 0)` is "north or south, and east or
  west" (and isn't parenthesised as the rest is).
- `:1825`, `IsNearCore`: `sStair.x - 1 ... sStair.x + 3` is the planner's `UNIT_CORE` box found again from
  `PlaceCore`'s `sBest.x + 1`; keep the box's corner in `SBuildingUnit`.
- `:1865`, `IsWay`: `(iFromDoor > 1) && ((iAlong % 5) > 1)` is where the shutters are.
- `:1746-1747`, `GetCarParkFeatures`: 6, 2, 4, 8 are a lane of two and two rows of bays of two.
- `:1339-1342`, `GetWallLayout`: 84/14 and 90/15 are six entries of each table.
- `:943`, `PutSteps`: `auiSteps[iDrop / 2 - 1]` is right only while `DOOR_STEP_HEIGHT` is 2 and `DOOR_HIGHEST` 9.
- `BuildingFittings.cpp`: `Hang(..., 1, 4, ...)` (960), `6` (1002), `mpsLot->iStoreys < 6` (984), `i < 8` and
  `% 8` (235, 266), `(int32)sizeof(auiAwnings) / (int32)sizeof(uint16) * 7` (743).
- `BuildingPlanner.cpp:1035-1067`, `PlanSmall`: four buildings told apart by 0 to 3, each all literals.

### S8. A parameter that picks the behaviour
Smell. Certain. Keeps behaviour.

`IsDark(x, y, iStorey)` (`BuildingFittings.cpp:629`) means "this storey" for 0 and "from here to the top" for anything
else; `StandAgainst` has to call it twice to mean "all of it". Make it `IsDarkAt(storey)` and `IsDarkAbove()`. Also
`GetWallFront(..., bool bShop)` (D6), `IsRoadBeside(bool bFar)`, `IsLookNear(..., iAlike)` (D11),
`DrawFacadeSheet(..., bool bMore)`.

### S9. Work done twice
Elegance. Certain. Keeps behaviour.

- `BuildColumn:800-826` calls `GetFeatures` for every level twice, once for the pattern and once for the prop; keep
  the first loop's answers.
- `GetLaidFront:1378` calls `GetWallLayout` (nine hashes) for every seen wall cell of every level, and it depends only
  on the lot and the unit: work it out once a unit.
- `GetLaidFront:1404-1406` asks `GetChance(x, y, 1500 + iStorey)` twice in three lines.
- `GetYardFeatures:1666-1678` reaches `IsWay` up to four times for a cell (once inside `IsPost`, twice on line 1675).
- `PickKind:173, 182` asks `CanBe` of every kind for the sum and again on every try: fill `aiWeights[BK_Max]` once.
- `PlaceCore:483, 498` asks `IsCoreClear` of every place twice, the second time before the cheap `iFar < iBest`.
- `HangFireEscape:918` works out `iPlaces * (30 + GetLotChance(95) % 40) / 100` for every cell of the second pass.
- `CutLoose:836/858` inits and kills its array once a storey.
- Loop headers carrying a condition that doesn't change: `Cross:1072` (`psRoad->eKind == CG_Alley`),
  `PickOver:119` (`iChance < ...`), `TurnFans:882` (`iTurn != 0`). An `if` round the loop reads better.
- `GetFeatures:1044-1051` is `if (!core) storey else room`; and `GetRoofFeatures:1547` tests the lot and then
  `IsSameUnit`, which tests the lot.

### S10. Nobody uses it
Smell. Certain. Keeps behaviour.

- `StandAgainst` and `CrossAt` return a bool no caller reads (but see P3: `StandAgainst`'s ought to be what its upper
  pieces decide).
- `YT_Tree` and `IL_Wood` are never set; `YT_Tree`'s row in `auiYards` is `PR_Max`.
- `GetNeon:233`: `sPlace.Init(x, y);` is overwritten before it's read.
- `FindBackDoor:352` fills a whole `SBuildingFeatures` by `GetCoreFeatures` only to ask "is this the stair or the
  lift": `bool IsCore(int32 x, int32 y)`.
- `FitShopFront:737` finds a unit's number by pointer arithmetic
  (`mpcBuildings->GetUnit(x, y) - mpsBuilding->asUnits`) because the builder doesn't give it.
- `NumBuildingStyles()` is a function that returns `BS_Max`.
- `BuildingCrossings.cpp:145` uses `abs` and `<stdlib.h>` where every other file here uses `Absolute`.

---

## The analyser's findings in these files

| Finding | Verdict |
|---|---|
| `Facades.cpp:687` warning HouseCalls, `strcmp` in `AddFan` | Already done: the file has `StringCompare` now (it changed after the analyser ran). S3 would remove the comparison. |
| `BuildingPlanner.cpp:72` MemberNotInitialised (`miLength`, `miDepth`, `miStoreysMost`, `mbStreetBehind`, `muiStyle`) | True, harmless: `Plan` sets all five before anything reads them, and returns before that only for a lot it doesn't plan. Worth five lines in `Init`. |
| `BuildingPlanner.cpp:758, 882, 972` NearDuplicate (`PlanTerraces`, `PlanStilts`, `PlanMarketHall`) | Not worth doing as it says (merge them). Worth doing as D7. |
| `BuildingPlanner.cpp:124` HelperBypassed (`CStreetFittings::IsFaceSeen`) | Half right: the planner can't call a member of the street fittings. Worth a free `IsSeenSide` (D4). |
| `BuildingPlanner.cpp:416` RepeatedExpression (cell index) | Worth doing (D2). |
| `BuildingPlanner.cpp:465, 485` RepeatedPattern / RepeatedExpression (`Lesser`, `Greater`, `Init` in `PlaceCore`) | Not worth doing: a bounding box grown in two lines. |
| `BuildingBuilder.cpp:136` DataClump (`psLot`, x, y; 4 functions) | Not worth doing: four unrelated functions in three classes. |
| `BuildingBuilder.cpp:749` NearDuplicate (`Build` and `CGroundFittings::PutBanks`) | Not worth doing: both are "for every cell, call one function". |
| `BuildingBuilder.cpp:989, 1249` RepeatedExpression (the cell beside) | Worth doing (D3). |
| `BuildingBuilder.h:103, 108, 112` DataClump (storey or level or side, with x and y; 25, 16 and 34 functions) | In the builder not worth doing: they are questions about a cell, and a struct would only move three names. In the fittings worth doing (D5). |
| `BuildingBuilder.h:122` DataClump, twice (x, y, prop, turn) | Not worth doing: it is `CCityGrid::PutProp`'s own signature. |
| `BuildingFittings.h:91, 105` DataClump (x, y, side, storey, along) | Worth doing (D5). |
| `BuildingFittings.cpp:587` RepeatedExpression (`GetFeatures` four times) | Worth doing (D5). |
| `BuildingFittings.cpp:749` RepeatedExpression (the next cell along) | Worth doing (D4). |
| `BuildingFittings.cpp:568` RepeatedExpression (the cooler's `Hang`) | Not worth doing: one call. |
| `BuildingFittings.h:102, 121` UnusedResult (`StandAgainst`, `CrossAt`) | Worth doing: `void` for `CrossAt`; `StandAgainst` with P3. |
| `BuildingCrossings.cpp:113, 138` RepeatedExpression (a road's length and width; 7 and 3 places) | Worth doing, in the layout: `GetRoadLength`, `GetRoadWidth` beside `SLayoutRoad`. Two of each are here (`PickOver`, `PickAt`, `Cross`, `CrossAt`). |
| `BuildingPatterns.cpp:246` RepeatedExpression (the floor slab, 4 places) | Worth doing: `MakeStorey` and `MakeStair` write `FLOOR_SURFACE_Z`, `MakeRoof:455` and `MakeLift:557` write 1 for the same thing. One `FillSlab(psPattern)`. |
| `BuildingPatterns.h:24` IncludeHygiene (`CityLayout.h`) | Worth doing; `BuildingPlanner.h` then includes it itself. |
| `BuildingPatterns.h:44` UnusedEnumerator `BS_GlassTower` | False: offices use it as the number 1 in `gasLotPlans` (S1). |
| `BuildingPatterns.h:93` UnusedEnumerator `IL_Wood` | True. Delete it with its row, unless a room is meant to get a wooden floor. |
| `BuildingPatterns.h:205` UnusedEnumerator, seven of `EYardThing` | False for six (reached by `YT_CarNose + iKind * 2`, `BuildingBuilder.cpp:1762`); true for `YT_Tree`. |
| `Facades.cpp:488, 524` NearDuplicate (`AddGrounds`, `AddInsides`) | Worth doing (D8). |
| `Facades.cpp:733, 757` NearDuplicate (`AddWindow`, `AddWarmShop`) | Worth doing (D8). |
| `Facades.cpp:391` RepeatedPattern (`LoadSheet`: `Exists`, `Load`) | Worth doing only as part of D8's `LoadPainted`. |
| `Facades.cpp:350` RepeatedExpression (`GetPaintedFileName`) | Not worth doing: a call with different arguments. |
| `Facades.h:148` DataClump (kind, x, y) | Not worth doing. |
