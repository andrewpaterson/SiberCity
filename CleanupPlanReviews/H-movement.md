# H: how people and vehicles move

Read top to bottom: `CityWalkers.h/.cpp`, `CityPassing.h/.cpp`, `CityRoutes.h/.cpp`, `CityRides.h/.cpp`,
`CityTraffic.h/.cpp`, `FootPaths.h/.cpp`. Read in part, to check claims: `CityRoadside.cpp` (the rest of
`CCityWalkers`, not in my list), `RoomFloor.cpp`, `IndoorWays.cpp`, `BusRounds.cpp`, `CityRailway.cpp`,
`CityBehaviour.cpp`, `CityWaiting.cpp`, `CitySimulation.cpp`, BaseLib's `IntegerHelper` and `ArrayTemplate`.
Nothing was edited, built or run, so every "likely" below is from reading only.

What is clean (looked for, not found):

- **Pointers kept across an `Add`.** None in these files. `SCityWalker*`/`GetWho` rely on `masWalkers` never growing
  after `Make`, which holds; `SPassed*` is never held across `CCityPassing::Add` (`CanStepOut` adds in mid tick, but
  everything that outlives the call is an index); `SplitLanes`/`AddSlip`/`AddVehicles` fetch again after each `Add`.
- **16-bit tick counters.** `uiStood` is capped (`STOOD_MOST`), `uiWaited` stops at `PLACE_WAIT_TICKS`,
  `sPassing.uiHeld` is zeroed by a squeeze at 300 at the latest, `uiLeft` only counts down, `SRideWay::uiTicks` is
  capped at `RIDE_FAR_NONE - 1`, `mauiAboard` (uint8) at 40 / 200.
- **The "none" values.** `CITY_NONE`, `PASS_NONE`, `RIDE_FAR_NONE`, `FOOT_FAR_NONE` are all 16 bits here and are
  compared with fields of 16 bits.
- **The stepping.** `Step`/`IsOnLine` is written once and every leg (indoors, street, walkway, up to a platform,
  getting on, down again) calls it.
- `CityRoutes.cpp` is the tidiest file of the six: only small repeats (D10).

---

## Problems

### P1. Someone who walks beside another counts as standing still
`CityWalkers.cpp:1409-1434` `CCityWalkers::Tick`, with `KeepBeside` (1637) and `IsStood` (1709). Problem. **Likely**
(the counting is certain; what it does to the picture is from reading `CCityBehaviour::FindShown`).
**Changes behaviour.**

```cpp
uiWalked = Get(uiWho)->uiWalked;
bThere = (Get(uiWho)->uiLeg != WK_Waiting) && Advance(uiWho, 1);
Get(uiWho)->uiStood = (uint16)((Get(uiWho)->uiWalked != uiWalked) ? 0 : Lesser(Get(uiWho)->uiStood + 1, STOOD_MOST));
```

`Advance` returns at once for `WK_Beside`; they are moved, and `uiWalked` added to, by `KeepBeside` in the *second*
loop, after `uiStood` was worked out. So for as long as they are at somebody's side `uiStood` goes up every tick, and
`IsStood` (`uiStood >= STOOD_TICKS`) is true after two ticks. `FindShown` (`CityBehaviour.cpp:2550`) then gives
them a standing pose while they move; `ShowStopped` already has an `|| mcWalkers.IsBeside(uiWho)` to keep the habits
off them, and `IsStood`'s last clause already has `!IsBeside(uiWho) &&`, so half of this was noticed. `LeaveSide` →
`Start` then carries the count on (`bGoingOn ? uiStood : 0`). Fix: in `KeepBeside`, where it moves them,
`psWalker->uiStood = (Lesser(iFar, iPace) > 0) ? 0 : psWalker->uiStood;` (or work `uiStood` out after the second loop).

### P2. A bus that is out of the city "stands", and a rider can be put on one that is about to leave their stop
`CityRides.cpp:788` `IsStanding`, `836` `IsBetween`, `856` `GetLastStop`; `CityWalkers.cpp:1294` `SkipRide`.
Problem. The slip in `IsStanding` is **certain**; reaching it is **rare**. **Changes behaviour** (only in that case).

```cpp
return (uiVehicle < mpcTraffic->NumVehicles()) ? (mpcTraffic->GetVehicle(uiVehicle)->iStands > 0) : ...
return (psVehicle->uiLine == uiLine) && (psVehicle->uiLane != CITY_NONE) && (psVehicle->uiCall > uiCall) && (psVehicle->uiCall <= uiCallTo);
```

1. `SCityVehicle::iStands` is two things ("Ticks until it goes on from the stop, or comes back into the city"), and
   `IsStanding` reads only one: a bus with `uiLane == CITY_NONE` and `iStands = BUS_AWAY` is "standing at a stop with
   its doors open". Fix: `(psVehicle->uiLane != CITY_NONE) && (psVehicle->iStands > 0)`.
2. `FindBetween`'s comment says "hasn't come to the second", but `uiCall <= uiCallTo` also takes a bus that *stands*
   at `uiCallTo`. `SkipRide` puts the rider aboard; they get off only on the tick where
   `(miTick + who) % RIDE_OFF_TICKS == 0`, and riders don't hold the bus. If it has fewer than 8 ticks left to stand
   they miss the stop and ride to the end of the line.
3. Then the bus leaves the city with `uiCall == NumCalls`. `IsAboard` is false (1.), so `TakeTurn` asks `GetPlace` →
   `GetLastStop`, where `iCall -= IsStanding(uiVehicle) ? 0 : 1` leaves `iCall == NumCalls` and
   `FindStop(uiLine, NumCalls)` → `CBusRounds::GetCall` reads the first call of the next line, or past the end of
   `masCalls` for the last line.

Fix 2 by having `SkipRide` treat a vehicle that stands at `uiCallTo` as the ride done (`StartLeg` the next), and clamp
the call in `GetLastStop` to `NumCalls(uiLine) - 1`.

### P3. `GetPlace` says someone who has got there is where they set out from
`CityWalkers.cpp:1486` `CCityWalkers::GetPlace`. Problem. **Likely**, rare. **Changes behaviour.**

```cpp
if ((psWalker->uiLeg == WK_Waiting) || (psWalker->uiRoute == 0) || IsThere(psWalker))
{
	return psWalker->sFrom;
```

`IsThere` with `uiLeg != WK_None` happens between `Advance` finishing the last leg outside `Tick`
(`CCityBehaviour::PickUpWalk` throws away `Advance`'s "they're there") and the next `Tick`. If the last leg was
unseen (`uiLeg` is still `WK_Hidden`), none of the earlier returns applies and they are reported at `sFrom`;
`GetPlaceOnWay` then `Stop`s them there. Fix: `if (IsThere(psWalker)) return psWalker->sGoal;` first.

### P4. `WouldHit` reckons a vehicle slower than `Drive` lets it go
`CityTraffic.cpp:1148` `CCityTraffic::WouldHit` against `2107` `Drive`. Problem. **Certain** that the two differ;
the effect is small. **Changes behaviour.**

```cpp
iTop = GetLaneSpeed(masLanes.Get(psVehicle->uiLane)) * gasVehicleKinds[psVehicle->uiKind].iPace / 100;   // WouldHit
iMost = GetLaneSpeed(psLane) * psVehicle->iPace / 100;                                                    // Drive
```

A vehicle's own `iPace` is its kind's times 92 to 108 in 100, so `WouldHit` clamps one that is already going 8%
faster *down* to the kind's pace, and it never looks at the next lane's speed (a street's 112 onto an arterial's 160)
though it follows the vehicle across the junction. The comment promises "however fast or slowly it goes on". Use
`psVehicle->iPace`, and the greater of the two lanes' speeds once `iWay > 0`.

### P5. A cell that is shunned costs nothing if it is stepped into sideways or away
`FootPaths.cpp:382-385` `CFootPaths::FindWay`. Problem. **Certain** by reading; low. **Changes behaviour.**

```cpp
aauiFound[(bTowards && !bShunned) ? iNow : 1 - iNow].Push(&uiFound);
```

With two lists there is only "as far" and "two more". A step towards the start onto a shunned cell rightly costs two
more; a step that is not towards the start already costs two more, and being shunned adds nothing. So a way round
trouble that happens to enter it side-on is as good as one that keeps off. `SetTrouble`'s comment ("two steps longer
for each that it keeps off") needs a third list: `aauiFound[3]` and `(iNow + iCost) % 3`, as
`CRoomFloor::SearchWay` does with `SQUEEZE_COST + 1` lists.

### P6. `CFootPaths::Make` can't be called twice, and `DropCutOff` leaves `Measure`'s memory
`FootPaths.cpp:89` `Make`, `179` `DropCutOff`, `544` `Measure`. Problem, latent. **Certain.** **Keeps behaviour**
(no caller does either today: `CitySimulation.cpp:37,48-49`).

`CCityTraffic`, `CCityRides`, `CCityRoutes`, `CCityWalkers` and `CCityPassing` all begin `Make` with `Kill(); Init();`.
`CFootPaths::Make` does not: a second `Make` appends (`AddNum`, `maiHigh.Add`), so the first half of `maiHigh` keeps
the old city's surfaces, and `msMeasured` still names the old city's cell, so `Measure` returns without measuring.
`DropCutOff` changes what is walkable and also keeps `msMeasured`. Add `Kill(); Init();` to `Make` and
`msMeasured.Init(-1, -1);` to `DropCutOff`.

### Not settled (guesses, one line each)
- `CityTraffic.cpp:2166-2210` `MoveOn`: a vehicle that is let into the next junction before its back is out of the
  last (`iAlong >= iLength` before `iAlong >= length / 2`: a lane shorter than half a vehicle, 1.5 game cells for a
  bus) has `uiLeaving` overwritten at 2180 and is never taken out of the first junction's `auiVehicles`; eight of
  those and nothing is let in there again. `SplitLanes` (626-628) does not check that either half is long enough. I
  could not tell whether the layout can make such a lane.
- `CityTraffic.cpp:136` `GetSquareRoot` stops at 32767 (`iBit` starts at `1 << 14`), so it is wrong for squares of
  2^30 and more. Every caller here stays below that (`Lesser(iRoom, 0x100000)`); see D8.

---

## Duplication

### D1. The same four small sums on a place, written out some sixty times
`CityWalkers.cpp`, `CityRoadside.cpp`, `CityPassing.cpp`. **Certain.** **Keeps behaviour.**

- "The longer of the two ways", `Greater(abs(a.x - b.x), abs(a.y - b.y))`: on 15 lines of `CityWalkers.cpp` (803,
  806, 987, 1011, 1012, 1031, 1077, 1553, 1663, 1877, 1958, 2388, 2415, 2805, 2923), and of a difference already
  taken at 1076, 1099, 1112; also `CityPassing.cpp:309`, `CityTraffic.cpp:1156`, `FootPaths.cpp:459, 837`.
  → `int32 GetWalkFar(SInt32Vec3 sOne, SInt32Vec3 sOther)` beside `GetPassFar` in `CityPassing.h`.
- A place's game cell, `SInt32Vec2(s.x / TRAFFIC_CELL, s.y / TRAFFIC_CELL)`: 16 lines of `CityWalkers.cpp`, 4 of
  `CityRoadside.cpp`. Four of them are the whole question
  `mpcPaths->IsRoad(GetLine(psWalker).x / TRAFFIC_CELL, GetLine(psWalker).y / TRAFFIC_CELL)` (332, 670, 677, 1460).
  → `SInt32Vec2 GetCellOf(SInt32Vec3 sPlace)` and `bool IsLineInRoad(SCityWalker* psWalker)`.
- The middle of a fine cell. The file has `GetFinePlace` (98) and does not use it at 522, 606, 870, 1854.
- `MakeCityPlace(SInt32Vec2(sLine.x / WALK_UNITS, sLine.y / WALK_UNITS), psWalker->iStorey)` at 1453, 1472, 1699
  → `SPlace GetLinePlace(SCityWalker* psWalker)`.
- "Is this game cell watched" at 261 (`IsShown`) and 1988 (`IsWatched`) → `bool IsCellShown(SInt32Vec2 sCell)`.

### D2. What step `ui` of a leg is, and how many there are, per kind of leg in four functions
`CityWalkers.cpp:886-920` `TakeStep`, `865` `TakeIndoorStep`, `620` `TakeStepOver`, `1816-1861` `FindRoom`, `787-797`
`IsWayNear`. **Certain.** **Keeps behaviour.**

```cpp
case WK_Indoors:	uiSteps = psWalker->asIndoors.NumElements();   ...
case WK_Over:		uiSteps = (size)GetCrossingWidth(...) - 1;      ...
default:			uiSteps = psWalker->asWay.NumElements();        ...
```

The spot of an indoor step (870, 1854), of a walkway's cell (627, 1843) and of a street's (912, 1832) are each
written twice, and the count three times. → `size NumSteps(SCityWalker* psWalker)` and
`SInt32Vec3 GetStepSpot(SCityWalker* psWalker, size uiStep)`. `FindRoom`'s three loops become one, with the room
that is known (`LANE_ON_WALKWAY`, `LANE_ON_STAIR`, 0 for a lift, -1) from a third small function.

### D3. "To the left of a line, 256 long", and a place so far to the left
`CityWalkers.cpp:1878-1879` `AddRoom`, `1976-1977` `GetLeftAt`, `CityPassing.cpp:312-313` `FindAhead`. **Certain.**
**Keeps behaviour.**

```cpp
sLeft.Init((sTo.y - sFrom.y) * 256 / iLong, (sFrom.x - sTo.x) * 256 / iLong);
```

→ `SInt32Vec2 GetPassLeft(SInt32Vec3 sFrom, SInt32Vec3 sTo)` in `CityPassing.cpp` (it owns `GetLong`). The use of it,
`s.x + sLeft.x * iLane / 256, s.y + sLeft.y * iLane / 256`, is at `CityWalkers.cpp` 1622, 1626, 2300, 2601, 2626,
2988 and `CityRoadside.cpp:204`; and the fine cell `iFar` to one side,
`(sPlace.x + sLeft.x * iFar * iSide / 256) / WALK_UNITS`, is the same line in `GetRoomBeside` (1910) and
`GetRoadBeside` (`CityRoadside.cpp:84`). → `SInt32Vec2 GetPassOffset(SInt32Vec2 sLeft, int32 iLane)` for the offset
(`GetPassAside` is taken).

### D4. `FindRefuge` looks at both sides of a place twice
`CityWalkers.cpp:2598-2609` and `2623-2634` `CCityWalkers::FindRefuge`. **Certain.** **Keeps behaviour.**

```cpp
for (iSide = 1; iSide >= -1; iSide -= 2)
{
	iLane = (iSide > 0) ? psRoom->iLeft : -psRoom->iRight;
	if (IsRefuge(SInt32Vec3(... + sLeft.x * iLane / 256, ... + sLeft.y * iLane / 256, ...), psOther))
```

Once for where they are, once for each place back; only `bHere` and `iFar` differ. →
`bool FindRefugeBeside(SInt32Vec3 sAt, SInt32Vec2 sLeft, SWayRoom* psRoom, SCityWalker* psOther, int16* piLane)`.

### D5. Smaller repeats in `CityWalkers.cpp`
**Certain.** **Keeps behaviour.**

- `StartLeg(psWalker, (uint16)(psWalker->uiRoute + 1));` at 529, 900, 1250, 1277, 1305, 1358 → `void NextLeg(SCityWalker*)`.
- "The meeting's over": `uiState = PS_None; uiHeld = 0;` (and mostly `uiHeldBy = PASS_NONE`) at 2362-2364, 2557-2558,
  2561-2562, 2826-2828, 3016-3018 → `void SPassing::EndMeeting(void)`.
- A step made of a place by hand at 514-517 and 2812-2815 (`sStep.bLift = false; sStep.uiCore = CITY_NONE;`).
- An array copied one element at a time at 751-755 (`TakeWay`) and 2816-2821 (`GoRound`): `CArrayTemplate` has
  `InsertArrayAfterEnd`.
- The next turn at a stop, `sNext = pcRides->GetTurn(pcRides->FindStop(...), sFoot, uiStep, GetWho(psWalker), sKeep); Face(psWalker);`
  at 1138-1143, 1227-1228, 1283-1284, with the call and the foot of the leg's near or far end.
- `psWalker->bRunning || psWalker->sPassing.bRoadRuns` at 358, 364, 1005: `IsRunning(uint16)` (`CityRoadside.cpp:55`)
  says it, but takes a number; give it a `SCityWalker*` form.

### D6. `GetTicks` and `FindStops` are one loop
`CityRides.cpp:610-638` and `646-678`. **Certain.** **Keeps behaviour.**

`FindStops` first calls `GetTicks` (to learn that there is a way and that the cells are inside), then runs the same
double loop over the nearest stops of both ends to find the same least sum again. Move the bounds check into
`FindStops` and make `GetTicks` `{ uint16 uiFrom; uint16 uiTo; return FindStops(sFrom, sTo, &uiFrom, &uiTo); }`.

### D7. Bus or train, asked by hand in ten places
`CityRides.cpp`. **Certain.** **Keeps behaviour.**

`uiVehicle < mpcTraffic->NumVehicles()` (790, 801, 873), `uiVehicle - mpcTraffic->NumVehicles()` (790, 843, 860),
`mpcTraffic->NumVehicles() + uiTrain` (779), and how many it holds twice with two different tests
(822 `IsTrain(uiLine) ? RIDE_TRAIN_HOLDS : RIDE_BUS_HOLDS`, 873 by the vehicle). →
`bool IsTrainVehicle(uint16 uiVehicle)`, `size GetTrainOf(uint16 uiVehicle)`, `int32 GetHolds(uint16 uiVehicle)`.
`FindStop` (761) also works out where `AddPlatforms` put the platforms
(`masStops.NumElements() - (NumStations - station) * 2 + iWay`): keep `muiFirstPlatform`.

### D8. `CityTraffic.cpp`: the lane and the junction made three and two times, and sums of braking nine times
**Certain.** **Keeps behaviour.**

- A lane: `memset`, then `uiJoins`/`uiFirst`/`uiLast = CITY_NONE` at 410-421 (`AddLanes`), 460-473 (`AddMotorway`),
  506-515 (`AddSlip`) → `STrafficLane* AddLane(uint16 uiFrom, uint16 uiTo, ECitySide eSide, uint8 uiKind, uint8 uiLane, ETrafficRoad eRoad)`.
  A junction: `memset` and the double loop that fills `aauiIn`/`aauiOut` with `CITY_NONE` at 317-332 and 567-584 →
  `STrafficJunction* AddJunction(SInt32Vec2 sMiddle, SInt32Vec2 sHalf)`.
- How far it takes to stop, `iSpeed * iSpeed / (2 * TRAFFIC_BRAKE)`: 860, 1177, 1341, 1964, 2112 →
  `int32 GetBrakingFar(int32 iSpeed)`. How fast it may go to be down to a speed in so far,
  `GetSquareRoot(iSlow * iSlow + 2 * TRAFFIC_BRAKE * iFar)`: 1121, 2136, 2141, 2146 → `int32 GetSpeedFor(int32 iSlow, int32 iFar)`;
  2140-2141 *is* `GetTurningSpeed`, written out again, and 1154 is the `iToTurn` of 2140.
- The gap to another, `... - iHalf - gasVehicleKinds[psOther->uiKind].iLength / 2 - TRAFFIC_GAP`: 1896, 1912, 1933,
  1941, and by the sum of both lengths at 928 and 1338.
- `GetSquareRoot` (136) is BaseLib's `SquareRoot(int32)` (`IntegerHelper.h:107`): the same answer from 0 up to 2^30,
  0 against -1 below 0. BaseLib's divides in its loop, so it may be slower in `GetWayLength`; if it is kept, say why
  in its comment, and `CityRailway.cpp:245` uses it too.

### D9. The other side, and the two crossings a vehicle goes over
`CityTraffic.cpp`. **Certain.** **Keeps behaviour.**

`(uiSide + 2) & 3` at 428, 530, 629, 635, 837, 1771, 1838, 2125: `GetOppositeSide` (`BuildingBuilder.h:154`) is
that. And "the side it comes in at, and the side it goes out at",
`(psLane->uiSide + 2) & 3` with `masLanes.Get(psVehicle->uiNext)->uiSide`, is worked out in `CanCross` (837),
`AskToCross` (1771), `LetIn` (1838-1839) and `Drive` (2125-2128, with the same capped `+ 1` on two lines) →
`ECitySide GetSideIn(SCityVehicle*)`, `ECitySide GetSideOut(SCityVehicle*)`.

### D10. The lights' round is taken apart in three functions
`CityTraffic.cpp:696-702` `GetLight`, `845-846` `CanCross`, `2289-2296` `LetBusesBy`. **Certain.** **Keeps behaviour.**

```cpp
iTick = (miTick + psJunction->iLightsAt) % LIGHTS_ROUND;
```

Each then knows for itself where in the round the larger road's green, the clear, the other's green and the walk
are. → one `ELightPhase GetPhase(STrafficJunction* psJunction, int32* piLeft)` (main green, other green, clear,
walk, walk clear; ticks left of it), which the three read.

### D11. `FootPaths.cpp`: the bounds, the index, and the neighbours of a cell
**Certain.** **Keeps behaviour.**

- `(x >= 0) && (y >= 0) && (x < msSize.x) && (y < msSize.y)` at 241, 254, 281, 444, 522, 642 (and twice at
  `CityRides.cpp:619`): `CCityLayout::IsInside` is that (`CityTraffic.cpp:758` uses it). `(size)y * msSize.x + x`
  some eighteen times → `size GetIndex(int32 x, int32 y) const`.
- `Reach` (502) asks `IsWalkable(...) && CanStep(...)` of each neighbour, which is the very bit that `FindSteps`
  keeps in `mauiSteps` "so that Measure needn't work it out"; `FindWay` (377) and `Measure` (573) use the bit.
- `DropCutOff` (181-219) keeps `auiPart`, a copy of what `mauiSearch` already holds (each `Reach` has its own
  `muiSearch`), and counts a part by scanning every cell from `uiFrom` to the end after each `Reach`. Have `Reach`
  return how many it marked, remember `muiSearch` before the loop, and `auiPart`, its fill and the inner scan go:
  "already in a part" is `*mauiSearch.Get(uiFrom) > uiFirst`, "dropped" is `*mauiSearch.Get(ui) != uiBest`.

### D12. `CityRoutes.cpp` and `CityPassing.cpp`: small ones
**Certain.** **Keeps behaviour.**

- `MakeCityPlace(mpcWays->GetDoor(uiDoor)->sInside, 0)` at `CityRoutes.cpp` 264, 279, 411, 417 →
  `SPlace GetInside(uint16 uiDoor)`. "Indoors to the crossing, then over it" (`AddLeg` + `AddOver`, then
  `pasDest->Tail()->sTo`) at 371-372, 405-407, 420-422 → `SPlace AddWayOver(pasDest, SPlace sAt, uint16 uiCrossing, bool bBack)`.
- `psMe->psPassing->IsClose() || ((psOther->psPassing != NULL) && psOther->psPassing->IsClose())` at
  `CityPassing.cpp` 596 and 730; "do they go the same way" (`sLeft.x * sTheirs.x + sLeft.y * sTheirs.y`) at 400 and
  625; `Push` (871) is `Squeeze` (851) without the count, so `Squeeze` can call it.

### Seen, and not worth merging
`CCityWalkers::Straighten` (1773) and the end of `CRoomFloor::FindWay` are the same "as far as it's straight" pass;
`CFootPaths::FindWay` and `CRoomFloor::SearchWay` are the same search by lists of cost; `IsInSight`,
`CFootPaths::IsStraight`, `CRoomFloor::IsStraight` and `IsWayNear` all walk a line. They are over different grids,
with different costs and rounding, and one shared form would need a callback or a template for some thirty lines
saved. `RoadGraph.cpp` holds no search, and `IndoorWays.cpp` leaves its own to `CRoomFloor`.

---

## Smells and elegance

### S1. `CCityWalkers` is six jobs in one class of 149 functions
`CityWalkers.h:113`, `CityWalkers.cpp` (3,021 lines) and `CityRoadside.cpp`. Smell. **Keeps behaviour.**

The jobs, and where the file can be cut as `CityRoadside.cpp` already was: the trip (`Start` to `TakeStep`, 323-920);
kerbs and dashing (`MustWait` to `IsNearKerb`, 928-1032); rides (`StartRide` to `SkipRide`, 1125-1314); at
somebody's side (`WaitForOther` to `LeaveSide`, 1543-1700); the room along a way (`Straighten` to `GetLeftAt`,
1773-1978); lifts and doors (`TellDoors` to `CanStepOut`, 1997-2200); getting by others (`Glide` to `EndAside`,
2262-3020). Files first; of the classes, "the room along a way" is the one that needs nothing but a `SCityWalker`,
the paths and the ways, and would come out whole.

### S2. `iHidden` is three things, and "unseen" is kept in two fields
`CityWalkers.h:56`, `CityWalkers.cpp:1347-1359`, `1652`, `873`. Smell. **Keeps behaviour.**

`iHidden` is the ticks left of a leg that nobody sees (`uiLeg == WK_Hidden`), the ticks left in a lift
(`uiLeg == WK_Indoors`), and a 0-or-1 flag for `WK_Beside` (`psWalker->iHidden = IsSeen(psWalker->uiBeside) ? 0 : 1`).
`WK_Hidden` must always have `iHidden > 0` (every setter adds 1 or takes `Greater(.., 1)` to keep it so), or
`Advance` walks them nowhere for ever. `uiLeg` also repeats `GetLeg()->uiKind` for the three legs on foot
(`FindHidden` tests both, 561). At the least: `bool bUnseen` for the side, and one `SetHidden(psWalker, iTicks)`
that asserts `iTicks > 0`.

### S3. `mbTicking` is a parameter of `Advance` kept in a member
`CityWalkers.cpp:1352`, `1363`, `1408-1427`. Smell. **Keeps behaviour.**

`Advance` is both "they've been on their way so long already" (public, `PickUpWalk`, `FindHidden`) and a tick's
walking; `Tick` sets `mbTicking` round its loop to say which. Make the loop's body a private
`AdvanceBy(SCityWalker* psWalker, int32 iTicks, bool bAmongOthers)` that both call, and the member goes.

### S4. Three questions that change what they ask about
`CityWalkers.cpp:2071` `IsHeldAtPlace` (`psWalker->uiWaited++`), `2170` `CanStepOut` (counts `uiHeld`, zeroes
`uiStood`, adds them to `mcPassing`), `2105` `FindRoomOut` (moves them). Smell. **Keeps behaviour.**

`IsHeldAtPlace` is the third of an `||` at 2399, so whether the wait is counted depends on the two before it.
Name them for what they do (`WaitAtPlace`, `StepOut`, `TakeRoomOut`), or count in the caller.

### S5. `GetCost` has seven parameters, and its last result is thrown away
`CityPassing.cpp:578` `GetCost`, `688` `LookFrom`. Smell. **Keeps behaviour.**

```cpp
iCost += (iCost < iBest) ? GetCost(psMe, iLane, aiEases[ui], apsNear, aasNear, uiNear, &uiWorst) : 0;
```

`uiWorst` is never read (only the first call's `uiInWay` is). `apsNear`, `aasNear` and `uiNear` travel together
from `FindNear` and `FindPlaces` → `struct SPassNear { SPassed* apsNear[PASS_NEAR]; SInt32Vec3 aasPlaces[PASS_NEAR][PASS_SAMPLES + 1]; size uiNear; }`,
and let `puiWorst` be NULL. In the same loop `iEase` holds a cost, not an ease (`iEaseCost`).

### S6. `#define RIDE_TRAIN_CELL_TICKS 5 / 2`
`CityRides.cpp:34`, used at 743. Smell. **Certain.** **Keeps behaviour.**

It works only because it has no brackets and stands after a `*`: `(...) * 5 / 2`. In brackets it is 2; after a `+`
it is something else. `#define RIDE_TRAIN_CELLS 2` with `RIDE_TRAIN_CELLS_TICKS 5` ("5 ticks for every 2 cells"),
and write `* RIDE_TRAIN_CELLS_TICKS / RIDE_TRAIN_CELLS`.

### S7. The way across a junction is measured again on every tick, three times
`CityTraffic.cpp:1614` `GetWayLength`; callers 1087, 1275, 1924, 2175, 2229; `1684` `IsInTheWay`. Smell.
**Keeps behaviour.**

A length is nine `GetWayPlace`s in 64 bits and eight roots, and a crossing vehicle asks for it in `GetRoom`, `MoveOn`
and `SetPlace` each tick; `GetWayPlace` takes `iLength` as a parameter only because of that. It depends on the two
lanes alone, which are fixed from `LetIn`: keep `int32 iWay` in `SCityVehicle`, set there. `IsInTheWay` works out the
other way's nine places inside the loop over this way's (90 curves a question, up to eight questions in
`IsTurnOfAnother`): fill `SInt32Vec2 asOther[WAY_PLACES + 1]` first.

### S8. Three picks by weight, three ways, and numbers with no names
`CityTraffic.cpp:1459-1490` `ComeIn`, `1554-1580` `PickNext`, `892-896` `AddVehicles`. Smell. **Keeps behaviour**
(the same calls of `mcRandom`).

`ComeIn` is one loop run twice with `iPass` choosing between adding up and picking; two loops over a
`GetComeInWeight(STrafficLane*)` say it plainly. Its weights (20, 8, 1) and `PickNext`'s (12, 10, 2, 5, doubled
straight on) have no names. Others in this file: `2 * TRAFFIC_CELL` for a lane's width (408, 459, 1403),
`0x100000` (2136, 2141, 2146), `0x7fffffff` where the rest say `INT32_MAX` (1902, 1926, 1963; `FootPaths.cpp:768`),
`3 * TRAFFIC_CELL` (1105), `psVehicle->uiLine ^= 1` for "the same line the other way" (2199), `& 3` for
`CS_Max - 1` (`CityRides.cpp:135`), and `psVehicle->uiLine != CITY_NONE` for "it's a bus" (1541, 1816, 2197, 2342).

### S9. Along x or along y, by a ternary each time
`CityTraffic.cpp:386-418` `AddLanes`, `453-470` `AddMotorway`, `503-523` `AddSlip`, `553-575` `AddSlipJunction`,
`616-622` `SplitLanes`. Smell. **Keeps behaviour.**

Sixteen lines with `bAlongX ? .. : ..` and six with `IsAlongX((uint8)eSide) ? .. : ..`. Where a side's step is at hand the ternary
is not needed: `IsAlongX(eSide) ? sStep.x * sHalf.x : sStep.y * sHalf.y` (390, 398) is `sStep.x * sHalf.x + sStep.y * sHalf.y`,
as `SplitLanes` (615) and `GetFarAhead` (1236-1237) already write "along" and "aside" of a lane; elsewhere
`int32 GetAlong(SInt32Vec2 s, bool bAlongX)` and `GetAcross`. `IsAlongX` itself (157) is neither `static` nor in a
header, and the library tests `CS_East || CS_West` by hand in some twenty places (`CityWalkers.cpp:848` is one):
put it beside `GetSideStep` in `CityLayout.h`.

### S10. Smaller things, each a line
All **keep behaviour**.

- `CityWalkers.cpp:2111-2113` `FindRoomOut`: `((i == 1) ? LIFT_BESIDE : 0) - ((i == 2) ? LIFT_BESIDE : 0), ...` for
  `i < 5` is the table `{{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}}` that `FootPaths.cpp:693` has, times `LIFT_BESIDE`.
- `CityWalkers.cpp:2529-2537` `Block`: a loop of two with `(i == 0) ? uiWho : uiOther` four times; a
  `SetBlocked(uiWho, uiOther, iTicks)` called twice is shorter, and `SetBlockedFor` (2685) could call it.
- `CityWalkers.cpp:391-424` `Stop` and `1409-1426` `Tick` call `Get(uiWho)` for every field (12 and 10 times); take
  `psWalker` once. `Make` (178-212) sets 30 fields in line: `SCityWalker::Init(CRandom*)`.
- `CityWalkers.cpp:1060` `GetPart` and `436` `GetWho` use no member (`GetPart` could be a `static` function).
- `CityTraffic.cpp:2351-2354` `Tick`: the inner `if (psVehicle->uiLane == CITY_NONE) { continue; }` is what the
  `if (psVehicle->uiLane != CITY_NONE)` at 2361 already does. `1422` `PickSlip`: `uiPicked = CITY_NONE;` before a
  `do` that begins with it. `2234` `SetPlace` fetches `psLane` again.
- `CityTraffic.cpp:548-586` `AddSlipJunction` uses the loop's `ui` after the loop as the new junction's index:
  `(uint16)masJunctions.NumElements()` before the `Add` says it.
- `CityPassing.cpp:815` `IsRoomAt`: `&& (abs(...z - sPlace.z) < PASS_HIGH)` is already in `GetPassFar`.
  `755` `FindBlocker` loops `PASS_NEAR` times for want of a name of its own.
- `CityRides.h:33` `WALK_CELL_TICKS 26` is `TRAFFIC_CELL` over the middle of `PACE_SLOWEST`..`PACE_FASTEST`
  (`CityWalkers.cpp:31-32`), kept in step by hand in another file.
- `FootPaths.cpp:807` `CanStand`: a bit for each fine cell in a `uint64` holds only while `PATTERN_SIZE` is 8;
  nothing says so where it would fail to compile.
- `CityWalkers.h:56, 59`: `iHidden`'s and `uiStep`'s comments leave out the flag for `WK_Beside` and the turn at a
  stop.

---

## The analyser's findings in these files

| Finding | Verdict |
|---|---|
| `CityPassing.cpp:309` RepeatedExpression (the longer of two ways, 7 places) | Worth doing: D1 (it is some twenty places). |
| `CityPassing.h:170-172, 185` UnusedLibraryFunction `IsInCrowd`, `NumPassed`, `GetPassed`, `NumBrushes` | Worth doing. With `NumBrushes` gone `muiBrushes` is only written: keep `Squeeze`'s test, drop the count. |
| `CityRides.cpp:822, 873` HelperBypassed `NumAboard` | Worth doing (two reads). |
| `CityRides.cpp:877, 887` HelperBypassed `NumAboard` | False: these are `++` and `--` on the element, not reads. |
| `CityRoutes.h:81` UnusedField `mpcRooms` | Worth doing: `Make` uses its parameter, nothing reads the member. |
| `CityTraffic.cpp:410` RepeatedExpression (a lane's start) | Worth doing: D8. |
| `CityTraffic.cpp:820` HelperBypassed `IsOnCrossing` | Worth doing: `IsOnCrossing(sFrom)`. |
| `CityTraffic.cpp:1626` RepeatedExpression (`GetWayPlace(.., WAY_PLACES, &sHeading)`) | Worth doing with S7 (the places filled once). |
| `CityTraffic.cpp:2013` RepeatedExpression (`mcRounds.GetCall(psBus->uiLine, psBus->uiCall)`, 3 places) | Worth doing, small: `SBusCall* GetCall(SCityVehicle* psBus)`. |
| `CityTraffic.h:142` UnusedField `bBraking` | Worth doing unless brake lights are meant to be drawn: nothing in the solution reads it. |
| `CityWalkers.cpp:418, 559, 1513, 2222, 2226, 2235, 2250` HelperBypassed `GetWalking` | Worth doing, cosmetic. |
| `CityWalkers.cpp:529` RepeatedExpression (`StartLeg(.., uiRoute + 1)`) | Worth doing: D5. |
| `CityWalkers.cpp:848` HelperBypassed `IsAlongX` | Worth doing once `IsAlongX` is in a header: S9. As it stands it can't be called from there. |
| `CityWalkers.cpp:1076` RepeatedExpression | Worth doing: the same sum as `CityPassing.cpp:309`, D1. |
| `CityWalkers.cpp:1157` RepeatedExpression (`pcRides = ..; psLeg = ..;`) | Not worth doing: two locals set at the top of five functions. |
| `CityWalkers.cpp:2557` RepeatedExpression (`uiState = PS_None; uiHeld = 0;`) | Worth doing: D5. |
| `CityWalkers.cpp:2568` SwappedArguments `TakeRefuge(psOther, psWalker)` | False: it is the other who takes refuge, on purpose. |
| `CityWalkers.h:30` EnumFactScatter `EWalkLeg` | Worth doing in part: `CityTalk.cpp:121`, `CityOnlookers.cpp:192`, `CityLiving.cpp:81, 142, 421`, `CitySights.cpp:147, 229` read `uiLeg` where `IsOnFoot`, `IsAtStop` or one more question of `CCityWalkers` would do. |
| `CityWalkers.h:113` LargeClass | Worth doing: S1, files first. |
| `FootPaths.cpp:342` RepeatedExpression (a cell's index) | Worth doing: D11. |
| `FootPaths.cpp:453` NearDuplicate `IsInSight` / `CRoomFloor::IsStraight` | Not worth doing: different grids, tests and rounding (see "Seen, and not worth merging"). |
| `FootPaths.h:60` UnusedResult `DropCutOff` | Not worth doing: the count costs nothing and is what a test or the report would ask for. |
