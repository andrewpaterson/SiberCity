# Part 04: rooms, their furnishing, and props

Read whole: CityRooms, RoomFloor, RoomFurnisher, RoomFurnishings (the table's shape, its start and end, and its functions),
RoomPlanner, RoomPlannerShops, RoomPlannerWorks, RoomParts, PropGroups, PropPlacer, PropOrder, Props, PropPictures (.h and
.cpp), PropBoxes.h, and of PropBoxes.cpp its two tables' shape and the functions at its end. Nothing was built or run.

"Keeps / changes" says whether mending it would change what the city or the simulation does.

## 1. Real problems

**1.1 An arcade loses its toilets and bins when a store was cut first.** `RoomPlannerShops.cpp:358`

    if ((masRooms.NumElements() < 2) && (sStrip.iLength - iFrom >= 2 + SHOP_NARROWEST) && !sStrip.bCore)
    ...
        AddRoom(masRooms.IsEmpty() ? RK_Toilets : ((miStorey == 0) ? RK_Bins : RK_Store), CITY_NONE)

"The storey has no rooms yet" stands for "it has no toilets yet". `PlanStorey` calls `MakeShacks` before `CutShops`
(`RoomPlanner.cpp:489-501`), and that adds an `RK_Store` for every part no way gets to. With one such store the arcade gets
bins and no toilets; with two it gets neither. Ask `HasRoom(RK_Toilets)` and `HasRoom(RK_Bins)` / `HasRoom(RK_Store)`
(`RoomPlanner.cpp:1531` exists for this). Sure of the code; how often a storey has a shut-off part I don't know. Changes.

**1.2 `GetPlainProp` doesn't know the second game cell of a two-cell design.** `Props.cpp:837-838, 874`

    {PR_BusShelter,		PR_BusShelter2,		1},
    {PR_FoodStall,		PR_FoodStall2,		1},
    ...
    if ((uiProp >= gasDesigns[ui].uiFirst) && (uiProp < gasDesigns[ui].uiFirst + gasDesigns[ui].iMore))

`iMore` counts designs, but the bus shelter and the food stall are two props each (`PropBoxes.cpp:809-810`, 2 by 1). So
`GetPlainProp(PR_FoodStall2 + 1)` returns itself, not `PR_FoodStall + 1`. `PropGroups.cpp:791` puts `PR_FoodStall2` through
`GetPropDesign` and `PutThing`, so the city has them. What follows: `CityOwning.cpp:242-255` (`IsStall(GetPlainProp(...))`)
doesn't see the second half of that stall as a stall; `PropGroups.cpp:694-695` (`IsUsedFrom`) doesn't keep the ground before
it clear; `PersonPreview.cpp:171-172` compares it with `uiOn + 1` and misses. Give `SPropDesigns` the cells of one design
(or take them from `GetThingSize`), and map `uiFirst + n` to `uiProp + n % cells`. Sure of the function; likely for the three
callers (I read them, not everything behind them). Changes (a little).

**1.3 More than 65,535 rooms: the count is logged and then wraps.** `CityRooms.cpp:295-301`

    if (masRooms.NumElements() == CITY_NONE)
    {
        gcLogger.Error("CCityRooms: there are more rooms than their numbers hold");
    }
    masRooms.Add(psRoom);
    ...
    return (uint16)(masRooms.NumElements() - 1);

The room after the error gets number 0xffff, which is `CITY_NONE` ("no room") everywhere, and the next ones' numbers start
again from 0 in `SRoomCell::uiRoom`. `AddHome` (`CityRooms.cpp:258`) and `SLotRooms::uiFirstRoom / uiFirstHome / uiFirstCore`
(uint16) have no check at all. The clean-up plan says a square kilometre has about 20,000 rooms, so a city over about three
is past it. Either stop dividing lots once the numbers are full (return a "not added" and let the planner leave the storey
open), or widen the numbers with the file's next version. Sure of the code; whether any city made today is that big I don't
know. Keeps for cities under the limit.

**1.4 The slum's "two homes round the stair" can make a home with no rooms.** `RoomPlanner.cpp:596-614`

    iHalves = (iCells >= STACK_TWO_LEAST) ? 2 : 1;
    for (iHalf = 0; (iHalf < iHalves) && (iCells >= STACK_HOME_LEAST); iHalf++)
    {
        uiRoom = AddRoom(RK_Shack, AddHome(HK_Shack, 0));
        ...
                bSecond = (iHalves == 2) && ((bAlongX ? iX - sStair.x : iY - sStair.y) > 0);

Both homes are added before it's known that either side of the stair has any of the part's cells. If all 13 or more are on
one side, the other home keeps `uiFirstRoom == CITY_NONE`, `uiRooms == 0` and `uiBeds == 1` until the furnisher sets its beds
to 0. Only a house without rooms is dropped (`DropBareHouse`, `RoomPlanner.cpp:466`). The home stays in the list, is counted
in `Report`, and anything that reads `GetRoom(psHome->uiFirstRoom)` for it reads off the array. Count the cells of each half
first, or drop any home that ends a storey with no rooms. Likely (the geometry allows it; I didn't find a city that has
one). Changes (a home fewer where it happens).

**1.5 A straightened way isn't checked along its own line when it goes north or west.** `RoomFloor.cpp:1093`

    sPlace.Init(sFrom.x + ((sTo.x - sFrom.x) * i * 2 + iSteps) / (iSteps * 2), sFrom.y + ((sTo.y - sFrom.y) * i * 2 + iSteps) / (iSteps * 2));

The `+ iSteps` rounds to the nearest only for a positive difference; C division truncates towards 0. For dx = -3 over 3 steps
the places checked are 0 and -1, not -1 and -2. So the last fine cell before the end of a leg that goes north or west is never
checked, and the first is checked twice. A leg can be called straight across a place where nobody can stand. The analyser
(note 272) says the same statement is in four places (`CCityBehaviour::FollowShot`, `CityWeapons.cpp:317`, and two more): one
"places along a line" function with the rounding right would mend all. Sure of the arithmetic. Changes (a few ways).

**1.6 `PutSeats` reads `masAt[0]` when nothing is kept there.** `RoomFurnisher.cpp:1089`, `RoomFurnisher.h:78`

    if (!IsTable(masAt[0].uiProp))

`Init` doesn't set `masAt`, and `Furnish` only sets `miAt = 0`. Pods (`PutPod` -> `TryPlace`) and plinths (`AddParts`) add to
`masThings` without `KeepLast`, so `bLast` (`RoomFurnisher.cpp:599`) can be true with `miAt == 0`; a `FU_Seat` row next would
test an unset prop (first room) or the last room's thing, and for `PR_BarStool` try to seat at it. Today's table starts pods
with `FU_ByDoor` and showrooms with `FU_Manned`, so it doesn't happen. Return from `PutSeats` when `miAt == 0`, and say in
`Furnish` that what the next goes with is `miAt > 0`, not "something was put". Sure of the code; never happens with today's
table. Keeps.

**1.7 `NameHouseRooms` guards the wrong count.** `RoomPlanner.cpp:1928-1930`

    for (ui = 0; (ui < masRooms.NumElements()) && (uiRooms < PLAN_SIDE); ui++)
    {
        aiCells[ui] = CountCells((uint16)(PC_Room + ui));

`aiCells[PLAN_SIDE]` is indexed by `ui`, the guard is on `uiRooms`. A house storey with more than 64 planned rooms writes
past it. Sure; no house has that many. Keeps.

**1.8 The planner trusts that no lot is longer than 64, unchecked.** `RoomPlanner.h:29, 202`, `RoomPlanner.cpp:683`

    #define PLAN_SIDE		64		//Game cells: more than any building is long.
    void CRoomPlanner::Set(int32 x, int32 y, uint16 uiCell) { mauiCells[y * PLAN_SIDE + x] = uiCell; }

`Set`, `Flood`'s and `Connect`'s queues, `SPlanStrip::aiDepths`, `GiveLeftOver`'s `auiGiven` and `SCityRoom::uiWidth` all rest
on it, and nothing else in the library names `PLAN_SIDE`. One test in `Plan` (`RoomPlanner.cpp:251`: the lot's width and
height, log and return) makes it a rule. Unsure that it can be broken. Keeps.

**1.9 Three truncations to a byte with no check** (unsure that any is reached; keeps):
- `RoomPlanner.cpp:2257` `psHome->uiRooms = (uint8)(uiRoom - psHome->uiFirstRoom + 1)`: a prison storey is one home whose
  rooms are two-cell cells along every corridor; over 255 rooms and the rest aren't the home's for the furnisher
  (`RoomFurnisher.cpp:532`).
- `RoomFurnisher.cpp:554` `psHome->uiBeds = (uint8)iAll` and `RoomPlanner.cpp:2258` (`CountBeds`: a room of pods is
  `uiCells` beds).
- `Props.h` `char szName[24]`: the longest name today is 23 characters ("broken television crate", "street hook thorn
  dying"), so the next longer one is cut without a word, and `CPropTable::Find` and the pictures' file names go by it. A
  check in `CPropTable::Add` (the name fits) costs a line.

**1.10 Unsure, worth a look by whoever knows the buildings:**
- `RoomPlannerWorks.cpp:127` `miStations += (iStorey == 0) ? 1 : 0;` is in `PickPlan`, which runs for each unit. A power
  station lot of two units is two kinds of station (power and pumps) in one building, and the "turn" is taken twice.
- `RoomPlannerShops.cpp:251` `if (Get(sDoor.x, sDoor.y) == PLAN_ONE)`: if the front door's cell is already a way (a stair
  right at the front), the shop's front room gets no cells and every part behind becomes a back room: a shop whose first room
  is its galley.
- `PropPlacer.cpp:143-151` adds `iShift` to the corner with no test that it stays in 0..7; `CCityGrid::AddProp` packs it in
  three bits (`uiPlace`).
- `RoomFloor.cpp:782` `(bOthers || CanGoOn(sPlace, sNext))`: `Reach(.., bOthers = false)` on a loaded room (not a storey)
  reads the empty `mauiUnits`. Today only `CLotWays` passes false, on storeys.
- `RoomFloor.cpp:905` `PutBackReached` copies `mauiReached.NumElements()` bytes out of `mauiKept`, which `Load` doesn't
  reset: right only if `KeepReached` was called since the last `Load`.

## 2. Classes, data structures and ownership

**2.1 `CRoomFurnisher` is two things: the one that shares the work out, and a thread's worker.**
`RoomFurnisher.cpp:329-367`, `RoomFurnisher.h:73-86`

    struct SFurnishShare { CRoomFurnisher acFurnishers[CITY_THREADS_MOST]; CArrayTemplate<SFurnishedPart> asParts; };

`CityMaker`'s instance only runs `FurnishAll`, `PutUnderStairs` and counts `muiThings`; its `mcFloor`, `mcRandom`,
`masThings`, `masPlaces`, `masAt` and `masProps` are made and never used. The eight in `SFurnishShare` use those and never
`muiThings`. `ShareRooms` reaches into a worker's `masProps` to note where a part's props start. Split along the members:
`CRoomFurnisher` (grid, rooms, `muiThings`, `FurnishAll`, `PutInCity`, under the stairs) holding
`CRoomFurnishWorker acWorkers[]` (floor, random, things, places, line, props; `FurnishPart` returns the range of props it
added). Then within the worker, the special rooms are separable by the functions they use alone: pods (`PutPods`,
`PutPodRows`, `PutPod`, `IsPodPlace`), plinths (`PutPlinths`, `GetPlinthWorth`, `PutPlinth`, `AddShownCar`), rows (`PutRows`,
`PutRowCell`, `GetRowCorner`, `IsStretchFree`, `GetRowTurn`): files, as they share the floor and the things. Sure. Keeps.

**2.2 `CRoomFloor` is three jobs on one grid, and one array means two things.** `RoomFloor.h:63-84`
- What's free: `mauiFilled`, `masDoors`, `Load`, `LoadStorey`, `Put`, `CanPut`, `CanLay`, `IsFree`, `CanStand`, `FindStand`.
- What's reached: `mauiReached`, `mauiKept`, `masQueue`, `Reach`, `ReachPast`, `IsJoinedRound`, `KeepReached`.
- A way: `amauiFound`, `msAvoided`, `miAvoided`, `mauiUnits`, `muiFromUnit`, `muiToUnit`, `mbOthers`, `FindWay`,
  `SearchWay`, `IsStraight`.

`mauiReached` is "reached" for the second and "1 + the side it was come to from" for the third (the header says so), so
`IsReached` / `IsRoomReached` after a `FindWay` answer about the search, and `masQueue` is shared the same way. The
furnisher and `CRoomSpots` use the first two jobs; `CIndoorWays` the first and third; `CLotWays` all. Keep `CRoomFloor` as
what's free, and make the flood and the way finder small classes that point at it, each with its own marks. Sure. Keeps.

**2.3 `CFloorPatterns`: "its own for when none was given" hides who owns the cache.** `RoomFloor.h:70-71`,
`RoomFloor.cpp:129-130`

    CFloorPatterns	mcOwnPatterns;	//For when none were given to it.
    CFloorPatterns*	mpcPatterns;

Every `CRoomFloor` builds an own cache even when it was handed one. The furnisher's eight workers, `CLotWays`' and
`CRoomSpots`' floors each find out again what's in the way in every pattern, because the lazy cache can't be shared between
threads (`GetFilled` adds to two arrays, `RoomFloor.cpp:80-84`; nothing says so). What's filled is a fact of the pattern
table: fill it once, eagerly, beside `CPatternTable` in `CCityGrid`, and every floor points at that one, on any thread.
`mauiFilled` and `mauiKnown` are also two parallel arrays for one record. Sure. Keeps.

**2.4 `CPropPlacer` has no state and there are nine of it.** `PropPlacer.h:30`

Its only member is `CCityGrid* mpcGrid`. `CBuildingFittings`, `CGroundFittings`, `CLineFittings`, `CPrisonFittings`,
`CServiceParking`, `CStreetFittings` and `CPropGroups` each hold one, and `BuildingBuilder.cpp:719` and `BuildingDoors.cpp:306`
make one on the stack. It's the grid's "put a prop where there's room": make it `CCityGrid`'s (one `mcPlacer` and
`GetPlacer()`, or the four functions on the grid beside `AddProp`). Sure. Keeps.

**2.5 The plan's grid of cells is a class waiting inside `CRoomPlanner` (95 member functions).** `RoomPlanner.h:202`

    uint16	mauiCells[PLAN_SIDE * PLAN_SIDE];	//EPlanCell, x + y * PLAN_SIDE from the lot's north west.

A cell's `uint16` is three things: an `EPlanCell` (0..3), a room (`PC_Room + its index in masRooms`), or a mark
(`PLAN_SEEN`, `PLAN_ONE`, `PLAN_ROOF`, 0xfffc up), and `... - PC_Room` is written out 8 times, with the range test `(ui < PC_Room) || (ui >= PC_Room + masRooms.NumElements())` three more. The functions that know
only the grid and the lot's size are `Get`, `Set`, `Flood`, `CountCells`, `ChangeAll`, `Connect`, `RunWay`, `IsNearWay`,
`CountNear`, `AddWay`, `FindStrip`, `FillRoom`, `GetDepth`, `FitWidth`, `KeepTogether`, `GiveLeftOver`, `FindSide`: a
`CStoreyPlan` (cells, width, height, `masRooms`, with `IsRoomCell` / `GetRoomOf`). The 15 or so
`for y < GetHeight / for x < GetWidth` loops go with it. The rest then splits by job, as files (Shops and Works are
already): ways (`MakeWays` to `AddWay`), homes (`CutHomes`, `CutFlats`, `CutFlat`, `CutBeds`, `CutHouse`, `CutStack`,
`PickFlat`, `NameHouseRooms`, `MendHomes`), offices (`CutOffices`, `CutOffice`, `CutBesideBig`, `FillRest`, the two tables),
and writing (`WriteRooms`, `WriteWalls`, `PutDoors`, the `Reach...` and roof-door functions). `ChangeAll` is in
RoomPlannerShops.cpp and `CountStorey` in RoomPlannerWorks.cpp though all of the planner calls them. Sure. Keeps.

**2.6 The planner's per-city, per-lot, per-unit and per-storey state is one flat list of members.**
`RoomPlanner.h:181-205`

`maiShops`, `miStations`, `miStackShops` and `muiCutOff` last the city; `muiLot`, `mpsLot`, `mpsBuilding`, `meDistrict`,
`mcRandom` a lot; `mpsUnit`, `miUnit`, `muiHouse`, `miHouseStorey`, `miHouseStoreys`, `mbHouseBath` a unit; `miStorey`,
`mePlan`, `muiFirm`, the cells, `masRooms`, `miWashrooms`, `miCommons` a storey. Three small structs (the house being made is
one by itself: four members that mean nothing unless `mePlan == SP_House`) would say what's reset when. `PlanUnit` resets
three of the house's four by hand (`RoomPlanner.cpp:410-412`). Sure. Keeps.

**2.7 "What goes with the last thing" is said by the order of 1,245 table rows.** `RoomFurnishings.cpp:43`,
`RoomFurnisher.cpp:599-610`

`FU_Seat`, `FU_Across`, `FU_Before`, `FU_Beside` and `FU_Opposite` mean "to the row before me". `Furnish` keeps `bLast` for
the first three only; `FU_Beside` and `FU_Opposite` go by `masThings.Tail()`, which is whatever was put last, a chair or a
rug included, when their own row's thing lost its chance (a studio's armchair goes opposite the fridge's neighbour when
there's no television). `FU_Before` also reads `Tail()` (`RoomFurnisher.cpp:1344`), which after seats is a seat. A row that
names what it goes with (a column, or the follower rows nested under their thing) would make that a rule. Likely by design
for most rows; the `Tail()` after seats looks unmeant. Changes if mended.

**2.8 Two caches of the same guide, and one is searched in a line.** `PropOrder.cpp:112-134`, `PropPictures.cpp:397-412`,
`528-546`

`CPropOrder::masDepths` (the grid's) keeps a depth picture for each prop and turn, found by walking the array, on every
`AddProp` that has two overlapping boxes. `CPropPictures` (the picture store's) has `maauiPictures[PR_Max][PATTERN_TURNS]` to
find the same pair at once, and draws the same guide's depths again in `DrawDepths` and `DrawPieces`. They're apart on
purpose (a city is the same with or without painted pictures), but the order's cache wants the same index table, and both
draw a colour guide only to throw it away: `DrawPropGuide` could take `pcDest == NULL`. `masSplits` is also searched in a
line. Sure. Keeps.

**2.9 Pointers whose owner isn't said.**
- `PropPictures.h:62` `SPropThing::szName` points into `CPropTable::masShapes` (`PropPictures.cpp:187`) or at
  `gasVehicleKinds`. Right while the prop table never grows after `Init`; say it at the field.
- `PropPictures.cpp:553` `GetPieces` returns a pointer into `masSplits`, which `FindSplit` grows. `CAreaDrawer::MakePicture`
  calls it on threads; that's safe only because each thread has its own split and no `FindSplit` runs meanwhile. Say it.
- `RoomFloor.h:65` `SCityRoom* mpsRoom` points into `CCityRooms::masRooms`; right because rooms are all added before any
  floor is loaded. `RoomFloor.cpp:385` compares that pointer with `GetRoom(psCell->uiRoom)` where the room's number would do.
- `RoomPlanner.h:188-193` `mpsLot`, `mpsBuilding`, `mpsUnit` point into the layout's and the builder's arrays for the length
  of a `Plan`; `RoomPlanner.cpp:422` then reads `mpcLayout->GetLots()->Get(muiLot)->eUse` for `mpsLot->eUse`.

**2.10 Free functions and tables in the wrong home.**
- `PropOrder.h:63-64` `GetPropFine`, `GetPropTurn` read an `SCityProp`: they belong with it (CityFormat.h / CityGrid). See
  3.3.
- `CityRooms.cpp:27-175`: `gasRoomKinds`, `gaszHomeNames`, `IsHomeKind`, `IsFirmKind`, `IsOpenKind`, `GetLivingIn` are facts
  of `ERoomKind` / `EHomeKind`, which are in CityFormat.h. A file of their own (RoomKinds) beside the enums; `CCityRooms` is
  then only the store.
- `Props.h` `FillLevels`, `GetLevelsKind`: about a stack of `SFinePattern`, used by PropBoxes too; they go with FinePattern.
- `PropGroups.h:112` `GetTurnTurned`, `GetItemPlace`, `PickGroup`, `GetRoofGroups`, `GetGroundGroups` are public for the
  tests; `GetItemPlace` and `GetGroupSize` take the group first and are its functions in all but name.
- `PropGroups.cpp:607, 638, 652`: `FitGrounds` has the lot's number, passes `SLayoutLot*`, and `PutOnSquare` gets the number
  back through the lot's north west cell.

**2.11 `SPropGroup::aiWeights[LU_Max]` is by `ELotUse` on a roof and by `EGroundPlace` on the ground.**
`PropGroups.h:64, 70`

One array, two meanings, held together by a `static_assert` that the smaller enum fits. Two types (`SRoofGroup`,
`SGroundGroup`) sharing the items, or the weights outside the group in the table that uses them. Sure. Keeps.

## 3. Duplication

**3.1 `PutOnRoof` and `PutOnGround` are one loop written twice.** `PropGroups.cpp:498-514` and `780-797`

Each item's place, what it stands on (`aiTops`, `uiOn`), `PutThing` with its design, `GROUP_NOT_PUT`, "false if the first
doesn't go". They differ in the test of a cell (`IsOpenRoof` / `IsOpenGround`, rooted on hard ground, same height) and the
foot's height. One `PutGroup` with the cell test passed in. Both also take the height of what's stood on from
`Get(psItem->uiProp)->iHeight`: the plain prop's first cell, though a design was put (`:509`, `:792`). Sure. Keeps.

**3.2 The front door's cell is worked out twice, by two rules.** `RoomPlanner.cpp:933-945`, `BuildingDoors.cpp:138`
(analyser note 391, true)

`CRoomPlanner::GetFrontDoor` steps back from the lot's front while `IsOpenGround` (no storeys, or raised);
`CBuildingBuilder::GetWallPlace` while "of the lot and not built at the ground". The planner has to arrive at the cell the
builder put the door in. Ask the builder (or keep the cell in `SBuildingUnit`). Likely. Keeps, unless they differ somewhere
today.

**3.3 `psProp->uiPlace >> PROP_TURN_SHIFT` is written 20 times in 15 files; `GetPropTurn` is called in two.**
In this part: `RoomFloor.cpp:422`, `PropPlacer.cpp:186`, `PropGroups.cpp:695`. `GetPropFine` is likewise beside
`CCityGrid::GetPropPlace`. Move both to where `SCityProp` is and call them. Sure. Keeps.

**3.4 "Each game cell of a room" is a loop written ten times in seven files.**
`RoomFloor.cpp:204, 924`, `RoomFurnisher.cpp:924, 1350`, and `BuildingFittingsGlass.cpp`, `CityFans.cpp`, `HomeThings.cpp`,
`RoomAir.cpp`, `RoomSpots.cpp` (analyser notes 83 / 384). All walk the room's rectangle and test that the cell is the room's.
One iterator, or `CCityRooms::IsInRoom(uiRoom, x, y)` at least: three ways of asking are in use (`CRoomFloor::IsInRoom`,
`psCell->uiRoom == uiRoom`, comparing `SCityRoom` pointers). Sure. Keeps.

**3.5 `PutUnderStair` is a second `CPropPlacer::HasRoom`.** `RoomFurnisher.cpp:413-443`, `PropPlacer.cpp:168-209`

It tests the prop's cells against the pattern's by hand and calls `AddProp` itself; unlike the placer it doesn't look at
props already in the cell. A placer `Put` that takes a shift both ways would do it. Likely. Keeps unless something is under a
stair already.

**3.6 Line spacing is ruled twice.** `RoomFurnisher.cpp:213-216` (`GetLineStep`: a bed has a whole game cell) and `:1404`
(`iStep = (iWidth > PATTERN_SIZE / 2) ? PATTERN_SIZE : PATTERN_SIZE / 2`, no word of beds). `FindWallPlaces` should call
`GetLineStep`. Likely. Changes (where a narrow bed is in a line).

**3.7 "One flat thing to a game cell" is tested in two places.** `RoomFloor.cpp:670-677` (what the city has) and
`RoomFurnisher.cpp:1857-1864` (what the room's about to have). `CRoomFloor::Put` skips flat things, so the floor can't
answer for what was tried on it; if it kept a bit for each game cell the furnisher's copy goes. `CanLay` also only works for
a thing inside one game cell (`iAt` runs past 64 bits otherwise, `RoomFloor.cpp:682`); `CanFit` sees to that today. Sure.
Keeps.

**3.8 Smaller ones.**
- `GetBrokenProp` (`Props.cpp:892-894`) lists the television's three designs by hand beside `gasDesigns` (`:832-833`), whose
  comment says they're kept in step.
- `RoomFurnisher.cpp:396, 398` `sizeof(auiThings) / sizeof(uint16)` where the file includes TableRows.h for `NUM_ROWS`.
- `RoomPlanner.cpp:671, 696`: the "inside the lot" test of `Get` and `GetBuilt`.
- `gaszPropNames` (Props.cpp) and `gasThings[].szName` (PropBoxes.cpp) are two ways a prop gets its name, as hand-written
  `Make...Prop` switches (103 props) and box tables (the rest) are two ways it gets its shape. The old ones could be boxes
  too, written by the script.

## 4. Reuse and elegance

**4.1 Flood fill and nearest-first search over a grid are written five times in this part:** `CRoomPlanner::Flood` and
`Connect`, `CRoomFloor::Reach`, `IsJoinedRound` and `SearchWay`; `CFootPaths` has its own. A "grid of bytes with a queue"
in one place (with 1.5's line walk) would serve them. Likely. Keeps.

**4.2 Tables that would replace rules by range or switch.**
- `GetFirmStorey` (`RoomPlanner.cpp:1795-1805`) searches a table that the `static_assert` at `:178` says is in the enum's
  order, with a `while` that has no end: `gasFirmStoreys[mePlan - SP_OfficeGround]`. `IsOffices` (`>= SP_OfficeGround`),
  `IsWideOpen` (`>= SP_OpenOffice`), `GetReach` and `GetWayKind` are facts of a plan that one `SStoreyPlanKind` row for each
  `EStoreyPlan` would hold (the homes' plans too).
- `GetFrontHome` (`RoomPlannerShops.cpp:181`) is a column of `SShopKind`.
- `PickPlan`'s shops branch (`RoomPlanner.cpp:275-298`) is six ifs on building kind and storey.
- `Furnish` walks all 1,245 rows for each room (`RoomFurnisher.cpp:600`); the first row of each room kind, found once,
  makes it a short walk.

**4.3 Long functions that are steps in a row:** `CRoomPlanner::MakeWays` (round the stair; the front door; along the
building; the glass lift; back doors; crossings; more ways), `PlanShop` (measure; pick; front; back rooms; toilets),
`FindStrip`, `CRoomFurnisher::FindWallPlaces`, `CPropPictures::DrawPieces` (levels; what's painted outside; clear). Each
splits at its blank lines.

**4.4 The planner draws its chances two ways:** `GetChance(place, what)` (any order) and `mcRandom` seeded by the lot (order
matters: `PickFlat`, `CutFlat`, `PickShop`, `NameHouseRooms`). So adding one `mcRandom.Next` anywhere moves every later flat
of the lot. `PickShop` draws 15 for each shop. Not wrong; worth knowing before any change that's meant to keep cities byte
for byte.

**4.5 `PutThing` finds every part's place twice** (`PropPlacer.cpp:85-97`: `CanPut` for all, then `Put`, each through
`FindPlace` and `HasRoom`). Keep the places from the first pass.

## 5. The analyser's notes for these files

| Note | Verdict |
|---|---|
| CityRooms.cpp:502 HelperBypassed `GetRect` | True, trivial. |
| PropGroups.h:36 `SGroupItem::uiTurn` always 0 | False: the tables set `CS_West`, `CS_East`. |
| PropGroups.h:66 `SPropGroup::bWhole` only false | False: `gsAlleyWater`, `gsAlleyToilets`, `gasSlumStalls` set true. |
| PropGroups.h:103 `PutOnSquare` result unused | True; make it void. |
| PropOrder.cpp:78, 83 SwappedArguments | False: asking the other way round is the point. |
| PropPictures.cpp:923 RepeatedExpression | True, trivial (two `Kill`s). |
| RoomFloor.cpp:635, 679 RepeatedExpression | True; `asSizes[uiTurn]` of a prop wants a `GetPropSize`. Small. |
| RoomFloor.cpp:855 / 872 RepeatedExpression | True, small: the step to a side. |
| RoomFloor.cpp:914 NearDuplicate `HasFanIn` | True in kind: see 3.4. |
| RoomFloor.cpp:1090 RepeatedExpression | True, and it's wrong: see 1.5. |
| RoomFurnisher.cpp:1029 HelperBypassed `GetSideOn` | True: `GetSideOn(bAlongX, i == 1)`. |
| RoomFurnisher.cpp:1088 RepeatedExpression | Trivial. |
| RoomFurnisher.cpp:1255 NearDuplicate `HasWallOver` | False: alike in shape only. |
| RoomParts.cpp:36 NearDuplicate `MakeBars` | False. |
| RoomParts.cpp:49 RepeatedExpression | Trivial. |
| RoomPlanner.cpp:189 `miWashrooms`, `miCommons` not set | True, harmless: `PlanStorey` sets both before any use. Set them in `Init`. |
| RoomPlanner.cpp:443 HelperBypassed `IsHouse` | True, trivial. |
| RoomPlanner.cpp:933 NearDuplicate `GetWallPlace` | True: see 3.2. |
| RoomPlanner.cpp:1065 NearDuplicate `IsByLine` | False. |
| RoomPlanner.cpp:2008, RoomPlannerShops.cpp:158, RoomPlannerWorks.cpp:73 | True in kind: three walks of the lot's cells; see 2.5. |
| RoomPlanner.cpp:2386 `eSide` may be unset | False: `FindDoor` is only asked for a better room, so the last found is `uiBest`'s. |
| RoomPlanner.h:173 LargeClass | True: see 2.5, 2.6. |
| Data clumps, long parameter lists, EProp's facts in 36 functions, unused enumerators | Ruled out by the plan; not raised. |

## Ownership, a line for each class

| Class | Owns | Only points at | Who outlives whom |
|---|---|---|---|
| `CCityRooms` | lots' room records, cells, rooms, homes, cores, crossings | `CCityLayout` | Layout outlives it. Lots are added in order; a lot's rooms, homes and cores are those added before the next. |
| `CFloorPatterns` | what's filled in each pattern, found when asked | `CPatternTable` | Table outlives it. Not for two threads. |
| `CRoomFloor` | filled, reached, kept, doors, queue, search buckets, units; a `CFloorPatterns` of its own | `CCityGrid`, `CCityRooms`, the loaded `SCityRoom`, maybe another's `CFloorPatterns` | All outlive it; no room may be added while one is loaded. |
| `CRoomFurnisher` | a `CRoomFloor`, `CRandom`, the room's things, places, the props for the city | `CCityGrid`, `CCityRooms` | Both outlive it. Workers only read the grid; the one that shares the work out writes it afterwards. Writes `SCityHome::uiBeds`. |
| `SFurnishShare` (local) | eight furnishers and the parts' ranges | | Lives for `FurnishAll`. |
| `CRoomPlanner` | `CRandom`, the storey's cells, `masRooms`, counts of shops and stations | `CCityLayout`, the builder's `SBuiltCell` array, `CCityRooms`, `CBuildingCrossings` (may be NULL), the lot, building and unit of the moment | All outlive it. It's the only writer of `CCityRooms` while it runs. |
| `CPropTable` | every prop's shape | | Held by `CCityGrid`; never grows after `Init` (others keep pointers into it). |
| `CPropOrder` | depth pictures of the props asked about | `CPropTable` | Held by `CCityGrid`; table outlives it. Lazy: not for two threads. |
| `CPropPlacer` | nothing | `CCityGrid` | Grid outlives it. Nine instances; see 2.4. |
| `CPropGroups` | a `CPropPlacer` | `CCityLayout`, `CBuildingBuilder`, `CCityGrid` | All outlive it; lives for two calls in `CityMaker`. |
| `CPropPictures` | pictures, the prop-and-turn index, things, splits, directory, problems | `CPropTable`; things' names point into it | Held by `CPictureStore`; table outlives it. Splits are lazy. |
| `SPropPicture`, `SPropSplit`, `SPropDepths` | a picture each, killed by their holder's `Kill` | | |

Tables with no owner: `gasRoomKinds`, `gaszHomeNames`, `gasFurnishings`, `gasOfficeRooms`, `gasFirmStoreys`, `gasShopKinds`,
`gasStackShops`, `gasRoofGroups`, `gasGroundGroups`, `gasDesigns`, `gasOwnVehicles`, `gasThings`, `gasBoxes`: constants.

## Where the files belong

| File | Topic |
|---|---|
| CityRooms | The city's data: the store of rooms, homes, cores and crossings. With CityFormat and CityGrid. Its kind tables (2.10) want a file, RoomKinds. |
| RoomPlanner, RoomPlannerShops, RoomPlannerWorks | Building the city: dividing storeys into rooms. Two more files wanted (homes; walls and doors), and the cells' grid as a class (2.5). `ChangeAll` and `CountStorey` go to the main file. |
| RoomFurnishings | Building the city: the table of what each room has. With RoomFurnisher. |
| RoomFurnisher | Building the city: furnishing rooms. Two classes (2.1). |
| RoomFloor | Shared: where somebody can stand and walk indoors. Used by building (furnisher, `CRoomSpots`, `CLotWays`) and by the simulation (`CIndoorWays`), so not under "rooms' planning". Three jobs (2.2). |
| RoomParts | Drawing: cut-away views of a room's pattern. Nothing to do with planning; with the pattern pictures (BuildingPatterns / PictureStore). |
| Props | The city's data: what props there are, their shapes and traits. Holds two topics: the enum, table and traits, and the hand-made shapes (`Make...Prop`), which go with PropBoxes as "prop shapes". |
| PropBoxes | The city's data: props' shapes and names, written by the script. |
| PropPlacer | Building the city: putting a prop where there's room. Belongs to the grid (2.4). |
| PropGroups | Building the city: fittings of roofs and yards. With GroundFittings and BuildingFittings, not with Props. |
| PropOrder | The city's data: drawing order of a cell's props, part of `CCityGrid::AddProp`. Its two accessors go to `SCityProp`. |
| PropPictures | Drawing: the props' pictures, guides and painted sheets. With PictureStore and VehiclePictures. Two topics that would split: the pictures as used (find, depths, splits), and the painting workflow (sheets, file names, `WriteForPainting`, `CutFinished`, `CutDriven`). |
