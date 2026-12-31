# 09 Traffic and transport

Read top to bottom: CityTraffic, TrafficSpeeds, TrafficTrips, TrafficUrgent, TrafficWeaving, DriveWays, DriveFeet, RoadGraph, BusCrews,
BusLines, BusRounds, BusShifts, Carriers, CityRides, CityRailway, CityDrives, CityCars, CityPoliceCars, OwnedVehicles, VehicleDoors,
CityFares, StationStaff, StationBuskers, CityRoadside (headers and .cpp). Nothing was built, run or changed. Line numbers are of the
files as they stood on 2026-12-31.

Short answer: I found no certain crash. There is one likely small bug (a hold on pavement cells released twice), a few hazards that
need a second look, and a clear structural picture: the vehicle number has no owner, `SCityVehicle` is five records in one,
`CCityTraffic`, `CCityRides`, `CCityDrives` and `CDriveWays` each do several jobs with a clean split along their members, and the road
graph's small helpers are written twice.

One correction to the brief: **CityRoadside.cpp holds methods of `CCityWalkers`, not of `CCityBehaviour`** (every function in it is
`CCityWalkers::`). See heading 5.

Each finding ends with: how sure (sure / likely / unsure), and whether mending it keeps or changes the city and the simulation.

---

## 1. Real problems

**1.1 A hold on the pavement is let go twice.** `TrafficTrips.cpp:939` (GoIn), with the first release at `:930`.
`HoldPeople(&psTrip->sWay, false)` runs when the vehicle is over the pavement (`iOver`), and again at the end of GoIn. `DRIVEN_HELD`
is one bit of a cell's byte in `mauiDriven`, not a count. The second call clears the bit for every pavement cell of the way, also
when another vehicle that uses the same driveway has set it since. People then walk in front of that second vehicle.
Do instead: release once (guard the second with the trip's "over" flag), or count holds as the kept ways are counted.
likely; changes (very little: only when two vehicles share a driveway within a few ticks).

**1.2 The count and the flag share a byte without a guard.** `TrafficTrips.cpp:408-425` (MarkWay):
`*puiDriven = (uint8)(*puiDriven + (bKept ? 1 : -1))`. The low 7 bits count ways kept over a cell, the top bit is `DRIVEN_HELD`.
A 128th mark carries into the flag; an unbalanced unmark at 0 borrows from it. I found no path that unbalances it, and 128 ways over
one cell is far off. Do instead: `struct SDriven { uint8 uiKept; bool bHeld; }`, or two arrays; then 1.1 can count too.
unsure (a hazard, not a seen fault); keeps.

**1.3 A way with too many points writes past its array.** `DriveWays.cpp:703-731` (AddPoint). When `iPoints` passes
`DRIVE_WAY_POINTS` (24) the count still goes up ("One too many is found by whoever asked"), but a later call takes
`psLast = &psWay->asPoints[psWay->iPoints - 1]` and may write `*psLast = sPoint`. Up to about 38 points that lands in `aiRound` of the
same struct; after that, outside it. Do instead: return at once when the way is full and keep a `bTooLong` flag for the caller.
likely as a fault in the code, unsure that any city reaches it; keeps.

**1.4 Routing is not safe to ask from two threads, and nothing says so.** `DriveWays.cpp:1033-1117` (FindRoute) uses the members
`maiTicks`, `mauiBefore`, `masCells` as scratch; `IsRoom`/`IsOpen` fill the caches `mauiFree`/`mauiOpen` on first ask. So `GetTicks`,
`GetTrouble`, and through them `CCityDrives::GetMinutesTo`, `CanBeDrivenTo`, `IsWayThereAndBack`, `FindSoonestPlace`,
`FindPlaceForHurt` and `ReckonCall` are single-thread only. The headers mark `Reckon`, `HasPlaceNear` and `IsWalkShort` as "any thread
may ask"; the others carry no word either way. `CCityBehaviour::FindWants` shares its work among threads (`CityBehaviour.cpp:1184-1190`).
I did not trace whether any of the unsafe ones is reached from inside that shared phase.
Do instead: keep the scratch in a small struct on the caller's stack (or one per thread), fill the caches at Make, and make the
readers `const`. The compiler then holds the rule.
unsure that it happens; keeps.

**1.5 The driver is "the first rider".** `CityDrives.cpp:676-691`. `GetDriver` returns `auiRiders[0]`; `RemoveRider` shifts the
others down. When the driver leaves first, a passenger becomes the driver for `GetBackUse` (the ambulance's patient test), the
"driving away" test in `Tick` (`:867`), `Carriers.cpp:534` and `CityPoliceCars.cpp:147` (`GetDriver(uiVehicle) == psCase->uiOfficer`).
Do instead: a `uiDriver` field in `SCityDrive`. unsure that it shows; don't know.

**1.6 A lent car outlives its lender's household.** `CityCars.cpp:483-484` (PassLentCar):
`mpHouseholds->Get(psVehicle->uiLentTo)->uiFirst`. `COwnedVehicles::Give` (`OwnedVehicles.cpp:1069-1071`) clears `uiLentTo` when the
borrower's household merges, so that side is covered. I did not find what happens to a car lent *to* or *from* a household that
empties without a Give (everybody leaves or dies); `uiFrom`/`uiOwner` are checked against `BEHAVIOUR_NONE`, so it reads safely, but
the car then goes back by the last line, to an owner with nobody in it. Belongs to whoever reviews households. unsure; don't know.

**1.7 `StoreBus` does not ask `CanStoreBus`.** `CityTraffic.cpp:2504, 2601`. `StoreBuses` takes every bus out of its lane; a bus that
is crossing or let in would stay in its junction's `auiVehicles`. Today it is only called from `CBusCrews::Start`
(`BusCrews.cpp:133`), right after the traffic is made, so nothing is in a junction yet. The rule lives in the call order, not in the
code. `TakeOut` (`:2255-2271`) searches `auiVehicles` with no bound (`for (i = 0; psJunction->auiVehicles[i] != uiVehicle; i++)`).
Do instead: assert or skip in `StoreBus`; bound the loop. unsure/low; keeps.

**1.8 `CCityRides` has pointers that are NULL for a city where nothing is ridden.** `CityRides.cpp:529` (`NumLines`) and the
`Find...` calls go through `mpcRailway`/`mpcTraffic`; only `FindStops` guards. No caller of `NumLines` outside the class turned up
in a search, and the walkers guard with `GetRides() != NULL` in places (`CityRoadside.cpp:119`). The contract "ask nothing of an
unmade CCityRides" is unwritten. unsure; keeps.

**1.9 `CBusCrews::Start` sizes its crews once.** `BusCrews.cpp:117-131` adds one crew per traffic vehicle. `CCitySimulation` calls
`mcTraffic.FillStreets` (`CitySimulation.cpp:59`), which adds vehicles. If that can run after `Start`, `masCrews` is too short for the
new numbers. Buses are made first, so a bus's number stays in range; only a lookup for a non-bus would miss. low/unsure; keeps.

**1.10 `MoveTo` without `TakeAway`.** `CityLeaving.cpp:192` moves an owned vehicle to a dealer's place with
`mcVehicles.MoveTo` alone; `CCityBehaviour::Tow` (`CityCarThefts.cpp:410-416`) and `CCityDrives::Skip` (`CityDrives.cpp:778-779`) both
call `CCityTraffic::TakeAway(place)` first, "it isn't there any more, without having been seen to drive off". The leaving code checks
`GetState == DR_None`. If a vehicle can stand in the road (a trip slot, `TS_Standing`) with drive state `DR_None`, the slot is left
behind. Do instead: one `COwnedVehicles`/`CCityDrives` call that does both, so nobody can forget. unsure; keeps.

**1.11 `CBusLines::Finish` adds to `uiStops` without clearing.** `BusLines.cpp:591-625`. Called once (`CityMaker.cpp:250`), so right
today. A second call would double the stops. `GetStopAlong` (`:552`) divides by `2 * NumStopsWanted`, which is 0 for a short run; the
caller's contract, not checked. low; keeps.

Checked and sound (so nobody has to check again): `GetPhase`'s loop ends (the phases sum to `LIGHTS_ROUND`); `PickNext`'s
`auiLanes[uiAt + 1]` stays in range because `FindRoute` rejects `iLanes + 2 > DRIVE_LANES_MOST`; `IsTurnOfAnother`'s `uiNext`;
`SplitLanes` does not use `psLane` after `masLanes.Add`; `AddVehicles`' weights sum to 100; `SetOff`/`AskToGoIn` may ignore
`FindWayOut`/`FindWayIn`'s result because `IsReached` was settled by the same code; `PickSide`'s open loop holds by the BFS;
the railway's exact-equality stop works because speed <= room; `CityFares.cpp:146` `uiWith` is always set
(`WalkerRides.cpp:68-77`).

---

## 2. Classes, data structures and ownership

**2.1 The vehicle number has no owner.** One `uint16` means a traffic vehicle, a trip vehicle, a train or an owned vehicle, by range:
traffic (buses first), then `TRAFFIC_TRIPS_MOST` trip slots from `muiFirstTrip`, then trains, then owned vehicles. The translation is
spread out: `CCityRides::IsTrainVehicle`/`GetTrainOf` (`CityRides.cpp:844-845`, protected), `mpcTraffic->NumVehicles() + ui` at
`CityRides.cpp:699, 864, 903`, and the free functions `GetOwnedNumber`, `GetOwnedOf`, `NumCarrierParts`, `GetCarrierPart`,
`GetVehicleOf` in `Carriers.cpp:240-333, 425`, which reach through `pcPeople->GetParts()->pcTraffic`,
`->pcRoutes->GetRides()->GetRailway()`, `GetVehicles()`, `GetDrives()`. `CityTraffic.cpp:1046` says in a comment that
`NumVehicles()` must not change after `CCityRides::Make`, yet `FillStreets` (`:1050`) adds vehicles later.
Do instead: one small class (say `CCityVehicleNumbers`, made once the traffic is full) with `GetKind(number)`, `ToTrain`, `ToOwned`,
`FromOwned`, `NumAll`; or a tagged id `SVehicleId { uint8 eWhat; uint16 uiIndex; }`. Either removes the temporal rule.
sure; keeps.

**2.2 `SCityVehicle` is five records.** `CityTraffic.h:208-241`: lane and junction state; bus state (`uiLine`, `uiCall`, `iStands`,
`iStood`, `uiService`, `uiCallOnly`); trip (`uiTrip`); weaving (`uiWeaves`, `uiLetBefore`); urgent (`bMakesWay`, `bFlees`).
`iStands` means both "ticks left at a stop" and "ticks until it comes back into the city". About 1,300 vehicles carry the bus fields;
a few dozen are buses. Do instead: `SCityBus` in an array by bus (buses are the first numbers, so the index is the number), owned
by the bus part of the traffic; `SCityVehicle` keeps what every vehicle has. sure; keeps (file format: traffic is not saved as far as
I saw; check before moving fields).

**2.3 Two writers of a bus's state.** `CBusCrews` writes `uiService` and `uiCallOnly` straight into `SCityVehicle`
(`BusCrews.cpp:226, 236, 243, 295, 300, 301, 420`); `CCityTraffic` sets the same in `BringOut`/`BringIn`/`StoreBus`.
`masCrews` is a parallel array over all traffic vehicles though only buses have crews.
Do instead: with 2.2, `CCityTraffic` (or its bus part) gets `SetService(bus, ...)`, `CallOnlyAt(bus, ...)`; `masCrews` is by bus.
sure; keeps.

**2.4 `SBusCall` is two things.** `BusRounds.h:35-42`: fixed geometry (`uiStop`, `uiLane`, `iAlong`) made by `CBusRounds`, and live
state (`uiBus`, `iLeft`) written by `CCityTraffic::ArriveAtStop`/`StandAtStop`. The owner of the live half is another class than the
owner of the array. Do instead: the live half moves to a parallel record owned by the traffic's bus part, or `CBusRounds` gets the
two setters. sure; keeps.

**2.5 `CCityTraffic` is seven jobs** (154 member functions; the analyser's LargeClass note is true). The split follows the members:

| Part | Members | Functions |
|---|---|---|
| Network | `masLanes`, `masJunctions`, `mauiCrossings`, `mauiNodes` | `Add*`, `SplitLanes`, geometry |
| Lights | the junctions' phase fields | `GetPhase`, `GetLight`, `NoticeWhoComes`, `PassWalk` |
| People in the road | `masInRoad`, `aaiPeople` | `CanCross`, `IsClear`, `WouldHit` |
| Buses | `mcRounds`, the bus fields of 2.2 | `ArriveAtStop`, `StandAtStop`, `BringOut/In`, `StoreBus` |
| Trips | `masTrips`, `muiFirstTrip`, `mauiDriven` | TrafficTrips.cpp |
| Weaving | `mauiWeaving` | TrafficWeaving.cpp |
| Urgent | `mbUrgent` | TrafficUrgent.cpp |

The files already follow three of the seven. The network is the natural first class to lift out (`CTrafficNetwork`: lanes,
junctions, crossings, read-only after Make); `CDriveWays`, `CBusRounds`, `CCityRides` and the walkers then point at the network, not
at the whole traffic. `mbUrgent` is also true while anything stands in the road (a `TS_Standing` vehicle has `bMakesWay`), which its
name and comment don't say. sure; keeps.

**2.6 `CDriveWays` mixes results and scratch.** Lasting: `masEnds`, `masFeet`, `mauiToRoad`, caches `mauiFree`/`mauiOpen`.
Build-time scratch: `mauiFar`, `mauiLots`, `masCells`. Route scratch: `maiTicks`, `mauiBefore`, and `masCells` again, with a second
meaning (a "done" flag in `.x`, `DriveWays.cpp:1061-1092`; in `FindFromRoads` it is the BFS queue of kerb cells).
`FindWays` (`:542-550`) pushes an end onto `masEnds` so that `FindWayOut(uiPlace)` can find it, and takes it off after ("It's put
there for them to be found from"): pass the end as a parameter. Do instead: a builder struct local to Make; a route scratch struct
(see 1.4); the routing (`FindRoute`, `TryLane*`, `GetTicks`) is its own class over the network, `CLaneRoutes`.
sure; keeps.

**2.7 `CBusLines` likewise.** "Only while they're planned" members (`masPossible`, `mauiNodes`, `maiCosts`, `mauiBefore`,
`mauiQueue`) sit beside the result (`masStops`, `masLines`, `mauiWays`, `masRuns`, `masLineRuns`). A planner object that lives for
`Plan` and hands over the result. sure; keeps.

**2.8 `CCityRides` is four jobs:** where people stand (`masStops`, `masCells`, `muiFirstPlatform`, platform geometry, `GetTurn`,
`GetDoors`); the route table (`masWays`, `masNear`, `msSize`, `FindWays`, `FindStops`, `GetTicks`); a live face over buses and trains
(`FindStanding`, `FindBetween`, `IsStanding`, `Hold`, `GetCallNow`); and counts aboard (`mauiAboard`, a `uint8` for every traffic
vehicle, which `GetOff` can take below 0). `asFeet[RIDE_FEET]` with `RIDE_FEET` 1 and a `uiFeet` count is an array of one.
Split: `CRideStops` (fixed after Make), `CRideTable` (fixed after Make), and the live face that owns `mauiAboard`. sure; keeps.

**2.9 `CCityDrives` is a state machine and a rule book.** State: `masDrives`, `mauiTaken`, `mcDoors`, with `Take`, `Join`, `Leave`,
`SetOff`, `End`, `Tick`, `Skip`. Rules, with no state of their own: `Reckon`, `ReckonCall`, `Choose`, `GetWorth`, `GetSpare`,
`FindPlaceTo`, `MayDrive`, `IsForWork`, `GetTheirs`. The readers are the thread-safe ones; the mutators are not; one class holds
both. It reaches `mpcPeople->GetParts()->pcPaths->IsWithin(mpcWays->GetFoot(x)->sCell, sTo, iWalk)` three times
(`CityDrives.cpp:520, 625, 641`) though `CDriveWays` holds the paths: add `CDriveWays::IsWalkWithin(place, cell, far)` beside
`IsWalkShort`. sure; keeps.

**2.10 `COwnedVehicles`: one saved array and seven indexes kept by hand.** Only `masVehicles` is saved. `mauiParked`, `mauiOwned`,
`mauiDriven`, `mauiCarOf`, `mauiScooterOf`, `mauiMore`, `mauiOfPosts` and `masSales` are derived, and `Add`, `SetPost`, `MoveTo`,
`Keep`/`Release`, `Give`, `SetOwner`, `Lend` each mend them (the last three by a whole `FindOwners`). That works, and `FindOwners` is
the single rebuild, which is good. Two weak points: `SParkingPlace::uiKeptFor` is either a vehicle kind or a `PARKING_*` code, and
`FindPlace(sNear, iFar, VK_Scooter)` passes a kind as the "kept for" value (`OwnedVehicles.cpp:800, 1046-1047`): a small enum for
"what a place is for" would say it. And `Init` does not set `muiOffRoads` (the analyser's MemberNotInitialised note at
`OwnedVehicles.cpp:115` is true; `SetGrid` sets it). The class also founds the city's vehicles (`MakeHouseholds`, `AddCommuters`,
`AddScooters*`, `AddWork`, `AddCouriers`, `AddForSale`, about 600 lines) and runs the dealers' places (`FindDealers`, `AddStock`,
`FindPlaceToSell`, `GetAsked`): a founder (`COwnedVehicleFounder`, used once) and the store are two classes. sure; keeps.

**2.11 Three copies of the minute.** `CCityTraffic::miMinute`, `CCityRailway::miMinute`, `CCityRides::miMinute`, each set by
`CCitySimulation` (`CitySimulation.cpp:63, 203-205`); `mcRides` is set once more at `:63` than the others. Pass the minute into
`Tick`, or let all three read the simulation's. sure; keeps.

**2.12 Who is in a vehicle is written in four places.** The walker's leg (`uiRide`, the truth), `CCityRides::mauiAboard` (a count),
`CCarried` (the place in the vehicle; drawing only, by its own comment), `SCityDrive::auiRiders`/`abAboard`. Each is right for its
use; none is derived from another, so they can part. At the least `mauiAboard` could be counted from `CCarried`. likely; keeps.

**2.13 Vehicle kinds are spread out.** `EVehicleKind`, `SVehicleKind` and `gasVehicleKinds` live in `CityTraffic.h/.cpp` and serve
trains, carriers, parked vehicles and doors. Facts by kind: `HasBackDoors` (`VehicleDoors.cpp:52`, a chain of compares),
`HasBeacons`, `gasCarriers` (`Carriers.cpp`, found by a linear search), `GetCostOf` (`CityCars.cpp:63`), `GetAsked`
(`OwnedVehicles.cpp:1266`), `aszKinds` (`OwnedVehicles.cpp:1341`, with a `static_assert`, the good pattern). The analyser's
EnumFactScatter note is true. `CityRailway.h` includes `CityTraffic.h` only for `TRAFFIC_CELL`, headings, `GetSquareRoot` and the
kinds. Do instead: `VehicleKinds.h/.cpp` with one table, a column per fact, a `static_assert` on its length. sure; keeps.

**2.14 `GetCarrier` cannot return NULL any more.** Its comment says "NULL for a kind whose windows can't be seen through yet"; every
kind has a row. Some callers still check (`Carriers.cpp:195, 296, 597`), others don't (`CityDrives.cpp:109`, `Carriers.cpp:536`).
Index the table by kind and drop the checks. sure; keeps.

**2.15 `GetCarChance` and `GetScooterChance` are switches over the home kind** (`OwnedVehicles.cpp`, `:743-757`): two more columns
for the home kinds' table (another reviewer's part owns that table). sure; keeps.

**2.16 Init/Kill.** `Kill` of `CBusCrews`, `CStationStaff`, `CStationBuskers`, `CCityDrives`, `CBusShifts` and (partly) `CCityRides`
leave their pointers set. `CRoadGraph::Make`, `CBusLines::Plan` and `CBusRounds::Make` assume a fresh object. Harmless today.
sure; keeps.

---

## 3. Duplication

**3.1 The road graph's helpers are written twice.** `CBusLines::GetDrivable` (`BusLines.cpp:107`) is
`CCityTraffic::GetDrivableEdge` (`CityTraffic.cpp:318`); `CBusLines::GetOther` (`:121`) is the expression at `CityTraffic.cpp:465`;
`CBusLines::IsMeeting` (`:135`) is the junction rule in `CCityTraffic::AddJunctions` (`:333-357`); `CBusLines::GetSideTo(node, node)`
(`:147`) is written out at `BusRounds.cpp:110, 139`. All four belong on `CRoadGraph`. sure; keeps.

**3.2 Four walks along a trip's way.** `TrafficTrips.cpp`: `MarkWay` (`:408`), `IsWayFree` (`:437`), `HoldPeople` (`:465`),
`IsAnybodyOn` (`:494`) each step every `TRIP_MARK_EVERY` through `GetSpot` and visit cells. The analyser's NearDuplicate note
(MarkWay/HoldPeople, 92%) is true. One `ForEachWayCell(way, pavementOnly, visitor)` or a small iterator struct. sure; keeps.

**3.3 The lane's frame.** Along/aside from `psLane->sStart` and `GetSideStep` is written out at `CityTraffic.cpp:697` (SplitLanes),
`:1505-1506` (GetFarAhead), `:3013` (IsStraight), `TrafficWeaving.cpp:119-122`, `DriveWays.cpp:443-445`, `BusRounds.cpp:174-176`;
the other way round (`sStart + sStep * iAlong`) at `DriveWays.cpp:346, 798-799, 835`, though `CCityTraffic::GetLanePlace` exists
(protected). Two methods on `SCityLane`: `GetPlace(iAlong)` and `GetAlong(sPlace, &iAside)`. sure; keeps.

**3.4 "Near its stop on the last lane"** `IsOnLastLane(psVehicle) && GetTripStop(psVehicle, masTrips.Get(psVehicle->uiTrip)) -
psVehicle->iAlong ...` at `CityTraffic.cpp:2812-2813`, `TrafficTrips.cpp:312`, `TrafficUrgent.cpp:65, 90, 105`,
`TrafficWeaving.cpp:255, 311`. One `GetFarToStop(psVehicle)` that returns `INT32_MAX` when not on the last lane. sure; keeps.

**3.5 Lengths and gaps.** `(gasVehicleKinds[a].iLength + gasVehicleKinds[b].iLength) / 2` at `TrafficUrgent.cpp:86, 119, 164` and
inside `GetGap`; `gasVehicleKinds[k].iLength + TRAFFIC_GAP + TRAFFIC_GAP_MORE` at `CityTraffic.cpp:2061, 2065, 2187`.
The braking gap `Greater(v1² - v2², 0) / (2 * TRAFFIC_BRAKE)` at `CityTraffic.cpp:1614` and `TrafficWeaving.cpp:366`.
TrafficSpeeds.h is the place. sure; keeps.

**3.6 The weaving look-round.** `(psOther != psVehicle) && IsAbout(psOther) && Absolute(dx) < WEAVE_LOOK && Absolute(dy) <
WEAVE_LOOK && GetExtent(...)` at `TrafficWeaving.cpp:156, 265, 401` (and `:447, 480` over `mauiWeaving`). One `IsNearTo`. sure; keeps.

**3.7 An officer's car near them.** `CityPoliceCars.cpp`: `GetComing` (`:78-87`), `GetRunThere` (`:117-121`), `CanBringThere`
(`:197-203`) and in part `FindFetcher` each write: car of the post, `GetWays() != NULL`, its place, `GetCellsApart(...) <=
COMES_FROM_CAR`. One `uint16 GetCarNear(uint16 uiOfficer, SInt32Vec2 sFrom)`. The place-to-cell step
`SInt32Vec2(psPlace->uiX, psPlace->uiY)` is written out here three times and at `OwnedVehicles.cpp:1157, 1317`: a
`COwnedVehicles::GetPlaceCell(place)`. sure; keeps.

**3.8 What a kind costs.** `CityCars.cpp:63` (weekly cost) and `OwnedVehicles.cpp:1266` (price) are the same
saloon/scooter/else chain; with 2.13 both are columns. "Half of what's asked" is `>> 1` at `CityCars.cpp:312` and `:416`.
"Can be sold or lent": not a taxi, not lent, not stolen, at `CityCars.cpp:107` and `:357`. sure; keeps.

**3.9 "Has the task, is there, due now, doing it."** `CBusCrews::IsWaiting` (`BusCrews.cpp:517-526`) and `CStationStaff::IsReady`
(`StationStaff.cpp:170-179`); the analyser's note (`BusCrews.cpp:525`) is true and names `CityVisitors::TakeTrain` as a third.
One query on `CCityBehaviour`. sure; keeps.

**3.10 Bus lanes walked twice.** `CCityTraffic::GetFarAlong` (`CityTraffic.cpp:2645`) re-does `CBusRounds::FindLane`;
`CBusCrews::PutAt` (`BusCrews.cpp:441-451`) walks the same lanes. sure; keeps.

**3.11 Small ones.** `DriveWays.cpp:740` `static GetFar` is `GetCellsApart` (`CityPlaces.cpp:93`), word for word: true note.
Side to heading, `uiSide * VEHICLE_HEADINGS_A_SIDE`, at `CityTraffic.cpp:2964, 3014`, `CityRailway.cpp:336`, `Carriers.cpp:294`,
`TrafficWeaving.cpp:123`, with `GetHeadingSide` in Carriers.cpp and `GetNearestHeading` in CityTraffic.cpp.
`CityDrives.cpp:303-304` and `:325` estimate the walk to the vehicle and the sitting down twice; `CDriveWays::GetTrouble`
(`DriveFeet.cpp:202`) is a third estimate. `CityRides.cpp:202, 272` fetch `bAlongX` of a station's line the same way (true note).
`LeaveKerb`/`ComeOut` reset `iLetIn = INT32_MAX; iWaited = 0` (`TrafficTrips.cpp:601, 676-677`, true note). The junction's in-lanes
loop `aauiIn[i / TRAFFIC_LANES][i % TRAFFIC_LANES]` in `IsTurnOfAnother` and `GetRoomKept` (true note). The person's path sampling in
`WouldHit` and `IsStandingBetween` (`CityTraffic.cpp:1402` note: true). sure; keeps.

### The analyser's notes for these files

- LargeClass `CCityTraffic`: true (2.5).
- EnumFactScatter, vehicle kinds: true (2.13).
- MemberNotInitialised `OwnedVehicles.cpp:115` (`muiOffRoads`): true (2.10).
- NearDuplicate MarkWay/HoldPeople; `TrafficTrips.cpp:601`; `CityTraffic.cpp:1402`; `BusCrews.cpp:525`; `CityRides.cpp:202/272`;
  DriveWays `GetFar`: all true (3.2, 3.9, 3.11).
- HelperBypassed `CityTraffic.cpp:934` (`GetCrossing(sFrom) != CITY_NONE` where `IsOnCrossing` exists): true, trivial.
- HelperBypassed `CityDrives.cpp:112, 759`: true, trivial.
- HelperBypassed `CityRides.cpp:907, 965`: true, trivial. `:969` and `:979`: false (one is a write, one is the helper itself).
- HelperBypassed `OwnedVehicles.cpp:439, 542` (`*mauiParked.Get(..)`, `*mauiOwned.Get(..)` inside the class): true, trivial.
- Not judged (no time left for them): the three `GetOutsider` notes (CityFounding.cpp:171, CityLeaving.cpp:309,
  CityRoomAir.cpp:334; they look false, the same constant with another meaning, but I did not open them), the IncludeHygiene
  notes (CityCars.cpp/CityMaker.h, CityDrives.h/CityFormat.h, CityFares.cpp/IntegerHelper.h, StationBuskers.h and
  StationStaff.h/Define.h), `DriveFeet.cpp:74`, `DriveWays.cpp:763`, `BusRounds.cpp:175`, `CityRoadside.cpp:220`,
  `CityTraffic.cpp:2464`.

---

## 4. Reuse and elegance

**4.1 Integer geometry is general.** `GetSquareRoot` and `GetNearestHeading` (`CityTraffic.cpp:146-188`) serve the railway and the
carriers. With the heading helpers of 3.11 they are a `VehicleHeadings.h/.cpp` (or go to the city's geometry file). sure; keeps.

**4.2 `IsInTheWay` works out 18 curves for each pair on every ask** (`CityTraffic.cpp:1997`). Which (in-lane, out-lane) pairs of a
junction cross is fixed once the junction is made: a small table per junction kind, made at Make. Likewise `CDriveWays::FindRoute` is
a Dijkstra that scans all lanes for the least (`O(lanes²)`), `TryLanesBack` scans all lanes, and `PickSlip`, `ComeIn`,
`FindLaneBeside`, `FindLight` scan all lanes or junctions. A lanes-into-junction index (the junctions have it as `aauiIn`) and a heap
would do. likely worth it only if a profile says so; keeps (a table must give the same answers; check with the suites).

**4.3 `Drive()` is a chain** (`CityTraffic.cpp:2749-2843`) of `iRoom = cond ? Lesser(iRoom, ...) : iRoom`. Each step is a rule with
a name (the light, the vehicle ahead, the stop, the junction's room, the urgent one behind). One function per rule returning the room
it allows, and `Drive` takes the least. `GetRoomAhead` and `WouldHit` are long in the same way. sure; keeps.

**4.4 Linear lookups that want an index.** `GetCarrier` (2.14); `COwnedVehicles::GetDealerAt` (`OwnedVehicles.cpp:1182`, called per
person per ask through `IsCarDealtWith` and `SellCar`); `COwnedVehicles::FindAt` (`:1307`, all vehicles; `mauiParked` by place plus
the grid would answer it); `CCityRides::IsByBusStop` (asked by every walker who looks at the road, `CityRoadside.cpp:119`, though the
result is cached per way room); `CBusLines::IsAtStop`; `CBusRounds::FindCallAfter` (`O(calls × lanes)`). `AddStock`
(`OwnedVehicles.cpp:1227-1231`) counts all scooter places each call: a count kept at `SetGrid`. sure; keeps.

**4.5 `AskToGoIn` works `FindWayIn` out again each tick while it waits** (TrafficTrips.cpp). Keep the way in the trip once found.
likely; keeps.

**4.6 The lending and selling rules read as one long condition each** (`CityCars.cpp:178, 357, 449`; `OwnedVehicles.cpp:708, 912`).
House style, I take it; named `bool` locals would help the reader of `LendCars` most. sure; keeps.

---

## 5. Where files belong

### The four files the brief asked about

- **CityCars.cpp (`CCityBehaviour`): belongs.** It is households' money, ties and wants against `mcVehicles` and `mcDrives`: buy, sell,
  lend, stock. Topic: *households' vehicles as property* (filter with household money and shopping, not with traffic). The parts that
  need only `COwnedVehicles` (`GetCostOf`'s table, `FindCarAt`'s search of a dealer's places) could move down into it.
- **CityPoliceCars.cpp (`CCityBehaviour`): belongs, but its name is narrower than its content.** `IsChasing`, `IsSent`, `IsHurryingTo`
  (`:35-60`) are about police tasks, not cars: they belong with the law files (trouble/arrests). The rest (`GetComing`, `GetRunThere`,
  `GetHeldIn`, `SeatHeld`, `CanBringThere`, `FindFetcher`) is the police's use of cars; filter: law and order.
- **CityFares.cpp (`CCityBehaviour`): belongs.** It needs households' money, honesty, the day, the walkers' taken list and the station
  staff, and has no state of its own. Topic: *paying to ride*; filter with rides (transport), since it reads as one with CityRides.
- **CityRoadside.cpp: not `CCityBehaviour` at all.** Every function is `CCityWalkers::` (walking at the road's edge when the pavement
  is full, shoving, cutting across where there is no crossing). It belongs with the Walker*.cpp files and should be named so
  (`WalkerRoadside.cpp`), split in two by topic: roadside walking (`:52-397`) and cuts across the road (`:403-563`). The `City` prefix
  makes it look like a `CCityBehaviour` file, which misled the brief.

### One topic per file, for the filters

| Filter | Files | Note |
|---|---|---|
| Road network (planning) | RoadGraph | Used by the bus planner, the traffic and the records. Gets the helpers of 3.1. |
| Traffic | CityTraffic, TrafficSpeeds.h, TrafficTrips, TrafficUrgent, TrafficWeaving | CityTraffic.cpp holds six topics (kinds table, network, lights, people in the road, buses' stops, driving). Split as the three Traffic*.cpp already are: TrafficNetwork, TrafficLights, TrafficPeople, TrafficBuses; the kinds go to VehicleKinds. |
| Driveways and routes | DriveWays, DriveFeet | DriveWays.cpp is two topics: finding the ways off the road (build) and lane routing (`FindRoute`, `TryLane*`, `GetTicks`). DriveFeet is one. |
| Buses | BusLines, BusRounds, BusShifts, BusCrews | Four layers, rightly four files: plan (layout), lanes and calls (traffic), shifts and depots (founding), who drives (behaviour). BusLines could sit under city planning. |
| Railway | CityRailway | One topic. |
| Rides | CityRides, CityFares, StationStaff | CityRides.cpp is four topics (2.8). |
| Vehicles (shared) | VehicleKinds (new), Carriers, VehicleDoors | Carriers.cpp is four topics: the carrier tables and seat geometry; vehicle numbering (2.1); `CCarried`; the outside drivers' wear and names. Each wants its file. |
| Owned vehicles | OwnedVehicles, CityDrives, CityCars | OwnedVehicles.cpp is three topics: the store and its places; founding who has what; dealers and sales. CityDrives.cpp is two (2.9). |
| Street life | StationBuskers | Not transport. The file also holds `CCityBehaviour::FindBusking`, `CanSing`, `FindPitch`: two classes' methods in one file; move those three to a behaviour file. |
| Law | CityPoliceCars | See above. |
| Walkers | CityRoadside (rename) | See above. |

### Ownership, one line per class

| Class | Owns | Points at (must outlive it) | Owned by |
|---|---|---|---|
| `CRoadGraph` | nodes, edges, first-edge index | `CCityLayout` | `CCityMaker` (`mcRoads`) |
| `CBusLines` | stops, lines, ways, runs; planning scratch | `CCityLayout`, `CRoadGraph` | `CCityMaker` (`mcBuses`) |
| `CCityTraffic` | lanes, junctions, vehicles, trips, crossings and driven maps, its random, `mcRounds`, `mcDriveWays` | `CCityMaker`, `CFootPaths` | `CCitySimulation` |
| `CBusRounds` | rounds, lanes of each round, calls (and their live half, written by the traffic) | `CBusLines` | `CCityTraffic` |
| `CDriveWays` | ends, feet, to-road map, caches, scratch | `CCityMaker`, `CCityTraffic` (its own owner), `CFootPaths` | `CCityTraffic` |
| `CCityRailway` | trains, stops of each way, its random | `CCityMaker`, the railway's `SLayoutLine` | `CCitySimulation` |
| `CCityRides` | stops, waiting cells, ways table, near table, counts aboard | `CCityLayout`, `CFootPaths`, `CCityTraffic`, `CCityRailway` (all NULL if nothing is ridden) | `CCitySimulation` |
| `CBusShifts` | shifts, depots | a copy of `SCityParts` | founding / behaviour |
| `CBusCrews` | duties (saved), crews by traffic vehicle (not saved) | `CCityBehaviour`, a copy of `SCityParts`; writes bus fields inside `CCityTraffic` | `CCityBehaviour` |
| `COwnedVehicles` | the vehicles (saved), seven derived indexes, sale places | `CCityGrid` (has the parking places), `CDriveWays` (may be NULL) | `CCityBehaviour` (`mcVehicles`) |
| `CCityDrives` | a drive per owned vehicle, the taken list, `mcDoors` | `CCityBehaviour`, `COwnedVehicles`, `CCityTraffic` (NULL if nobody drives), `CDriveWays` (inside the traffic) | `CCityBehaviour` (`mcDrives`) |
| `CVehicleDoors` | the list of open doors | nothing | `CCityDrives` |
| `CCarried` | a place in a vehicle per person, the list of who is carried | nothing kept; takes `CCityBehaviour` per call | behaviour (drawing reads it) |
| `CStationStaff` | duties | `CCityBehaviour`, `CCityRides` (may be NULL) | `CCityBehaviour` |
| `CStationBuskers` | pitches | `CCityBehaviour` | `CCityBehaviour` |

Who outlives whom, in one line: the maker (layout, road graph, bus lines) outlives the simulation's traffic, railway and rides, which
outlive the behaviour's vehicles, drives, crews and staff. The one back-pointer against that order is `CBusCrews` writing into
`CCityTraffic`'s vehicles (2.3), and the one unowned fact is the vehicle number (2.1).
