# G: people and how they behave

Read in full: `CityBehaviour.h/.cpp`, `CityHomes.h/.cpp`, `CityLiving`, `CityInvites`, `CityMeals`, `CityMeetings`,
`CityOnlookers`, `CityOutdoors`, `CityRoadside`, `CitySchools`, `CityShopping`, `CityTalk`, `CityTogether`,
`CityTrouble`, `CityTroubles.h/.cpp`, `CityWaiting`, `CitySights.h/.cpp`, `PeoplePlan.h/.cpp`, `PeopleTables.h/.cpp`,
`PeopleNames.h/.cpp`, `HomeTables.h/.cpp`, `ShopTables.h/.cpp`, `WorkTables.h/.cpp`, `CitySimulation.h/.cpp`.
Nothing was edited, built or run in the repository. One 20-line scratch program was compiled outside it
(`review/G-order/order.cpp`) to see which order this machine's g++ 13.3 makes two calls in one expression (finding 1).

The files changed under me while I read (somebody is applying the analyser's simpler findings): `IsTaskIdle` /
`IsTaskAtRest` now replace the hand-written task lists in `CityBehaviour.cpp`, `CityInvites.cpp`, `CityMeetings.cpp`,
`CityOutdoors.cpp`, `CityTalk.cpp`, and `WorkTables.h` lost its three unneeded `#include`s. Line numbers below are as
of the end of my read and are a line or two off the analyser's; the quotes are what to search for.

Clean, nothing to report: `PeopleTables.h/.cpp` (written by a script), `PeopleNames`, `HomeTables`, `ShopTables`,
`WorkTables` (but see 20), `CityTroubles` (but see 4), `CityRoadside.cpp` (but see 33).

What I checked and found right, since the task named it: the `AddTie` call the analyser calls swapped is the tie
back from the other person (finding table); `Load` does not leave `mbFromHome` / `mbRunningUp` unset (they are
`U_Bool`, read by `CBaseObject::LoadPrimitives` before `Load` runs); `LookAtRoad` and `WouldStepOff` use `mpcTraffic`
without a NULL test but their only caller tests it (`CityWalkers.cpp`, `for (ui = 0; (mpcTraffic != NULL) && ...`);
`Lesser(Random(...), ...)` draws once (`Lesser` is a function, `CityLayout.h`); `NumCases()` is `uint8` and at most 32,
so the `uint8` loops over cases are right.

---

## Problems

### 1. Two random draws in one expression: which is made first isn't settled
`CityMeetings.cpp:323` `MeetBlocked`; `CityOutdoors.cpp:170` `FindStroll`, `:210` `FindYard`, `:267` `FindOutdoorPlace`.
Problem (same seed, different simulation on another compiler). **Certain** that the language leaves the order open;
whether MSVC and GCC differ today I could not run. Fix **keeps behaviour** on GCC if written as below.

```cpp
i = (GetMood(uiWho)->uiAnger + Random(0, 60) < GetMood(uiOther)->uiAnger + Random(0, 60)) ? 0 : 1;
sCell.Init(sHome.x + Random(-STROLL_FAR, STROLL_FAR), sHome.y + Random(-STROLL_FAR, STROLL_FAR));
sCell.Init(sBy.x + Random(-iFar, iFar), sBy.y + Random(-iFar, iFar));
sPlace = MakeCityPlace(SInt32Vec2(sCell.x * PATTERN_SIZE + Random(0, PATTERN_SIZE - 1), sCell.y * PATTERN_SIZE + Random(0, PATTERN_SIZE - 1)), 0);
```

`PeoplePlan.cpp:152` already knows this (`bWomanToo = IsLikely(50);	//One at a time, as which of a line's calls is made
first isn't settled.`) and `FindBeat` (`CityBehaviour.cpp`) draws `sCell.x` and `sCell.y` in two statements. These
four lines were missed. On this machine's g++ the arguments of a call are made **right to left** (y's draw first,
then x's) and the two sides of `<` left to right. So, to keep today's Linux numbers: in the three `CityOutdoors`
lines draw y into a local first, then x; in `MeetBlocked` draw `uiWho`'s first. Then run the suite on MSVC too.

### 2. The youngest of a household is taken to be its last member, which a teenager can be
`CityBehaviour.cpp:770` `AddPosts`. Problem (wrong logic). **Likely**. Fix **changes behaviour** (who has work).

```cpp
uiAge = GetCreature((uint16)(psHousehold->uiFirst + psHousehold->uiPeople - 1))->uiAge;
bYoung = uiAge <= CAG_Child;
...
if (bYoung && (uiMember == 1) && (Random(0, 99) < 55))
{
	continue;	//They look after whoever's small.
```

`CPeoplePlan::AddFamily` adds the children in the order they come (`IsLikely(62) ? CAG_Child : CAG_Teen`) and a baby
last. A family of two grown, a child of five and then a teenager, with no baby, has `bYoung` false: nobody stays at
home for the child. The same family with the two children the other way round has it true. `bYoung` should be
"any member is `CAG_Child` or younger" (a loop over the household, before the member loop).

### 3. `GetAreaAt` says "no area" for a room of pods or bunks, whose spots are in the lot's shared area
`CityHomes.cpp:1112` `GetAreaAt`, with `:317` `AddArea` and `:567` `MakeShared`. Problem. **Likely** (read, not run).
Fix **changes behaviour**, a little.

```cpp
return (psRoom->uiHome != CITY_NONE) ? *mauiHomeAreas.Get(psRoom->uiHome) : *mauiSharedAreas.Get(psRoom->uiLot);
```

`AddArea` never sets `mauiHomeAreas` for a sleepers' home (`if ((uiHome != CITY_NONE) && !IsSleepersKind(...))`), and
`MakeShared` puts what stands in those rooms into the lot's shared area. So for anybody standing in a pod room or a
dormitory `GetAreaAt` returns `BEHAVIOUR_NONE`, against its own comment ("what's shared if the room's nobody's") and
against `IsHome`, which does treat such a room as the building's. Who it bites: a visitor there finds no seat by
their friend (`FindSeatByThem`: `uiArea = GetAreaAt(sTheirs)`), sees no toilet (`LookAroundTown`), and `GetSeatSide`
takes two people who are both "nowhere" (two pod rooms, or the street) to be in the same place. Return the shared
area when `IsSleepersKind` of the room's home.

### 4. A trouble's mark on the paths is never taken off when the troubles are killed or made again
`CityTroubles.cpp:45` `Kill`, `:53` `Make`. Problem (a count that leaks). **Likely**, only where the paths outlive
the behaviour. Fix **keeps behaviour** in every run there is today.

```cpp
void CCityTroubles::Kill(void) { masTroubles.Kill(); }
...
mpcWays = pcWays;
mpcPaths = pcPaths;
masTroubles.ReInit();
```

`Tell` calls `mpcPaths->MarkTrouble(sMarked, true)`, which adds one to a count in `CFootPaths::mauiMarked`; only
`DropOld` takes it off. A behaviour freed (or `SetParts` called again) while a fight is marked leaves those cells
shunned for good by whoever walks the same `CFootPaths` afterwards: `TestCityPeopleFile.cpp` does exactly that
(frees the people, loads them, `GoOn(psParts)` with the same paths). `Kill` and `Make` should unmark what is marked
first (the three lines of `DropOld`'s body, in a function both call).

### 5. The fallback of `GetHomeCell` is a room's number used as a cell
`CityBehaviour.cpp:734` `GetHomeCell`. Problem. **Likely wrong, and likely never reached** (a home is only made when
`IsReached`, which lets a room without a door through only if it is `RK_Core`). **Keeps behaviour** unless reached.

```cpp
return (uiDoor != CITY_NONE) ? msParts.pcWays->GetDoor(uiDoor)->sOutside : SInt32Vec2(psHome->uiFirstRoom, 0);
```

`(room number, 0)` is no place: everything measured from it (`Measure`, `GetFarFromHome`, `FindBench`) would be
nonsense. `GetDwellingCell` (`CityLiving.cpp:46`) has what was surely meant: `SInt32Vec2(psRoom->uiX, psRoom->uiY)`.

### 6. Everybody in a city has a household; six places test for one who hasn't, the rest would run off the array
`CityLiving.cpp:224` `GetDaysWell`, `:294` `PutPeopleInRecords`; `CityInvites.cpp:88` `AskAlong`, `:351` `FindFamily`;
`CityTogether.cpp:117` `FindCompany`; `CitySchools.cpp:244` `FitNursery`; and `CityBehaviour.cpp:332` `GetHomeArea`.
Problem (dead tests, wrong comment). **Certain**. **Keeps behaviour**.

```cpp
// Those who aren't in a home.
SHomeArea* CCityBehaviour::GetHomeArea(uint16 uiWho)
{
	return msParts.pcHomes->GetArea(GetCreature(uiWho)->uiHome);
```

`AddPeople` gives every person a household and a home, and nothing in SiberCity takes one away. If someone could be
without, `GetHomeArea` (called at the top of `FindAt`, in `IsHome`, `LookAround`, `GetHomeCell` ...) and
`GetHouseholdOf` (in `IsHeld`, `IsSeenTo`) would index with `0xffff`. So the six tests can go, and the comment over
`GetHomeArea` says nothing true: it should say "The area of someone's home".

### 7. A pair's chance to talk is hashed from the product of their numbers
`CityTalk.cpp:152` `MeetInStreet`, `:275` `TalkBeside`. Problem (small). **Certain**. Fix **changes behaviour**.

```cpp
uiPair = HashMix32(muiSeed * 91 + (uint32)uiWho * uiOther + muiNow / 60 * 7919u);
```

The product is there so that both of them get the same answer, but it is 0 for person 0 with everybody (one roll an
hour decides all of person 0's meetings together), and the same for 2 with 6 as for 3 with 4. A key that is one
pair's alone: `((uint32)Lesser(uiWho, uiOther) << 16) | Greater(uiWho, uiOther)`.

### 8. 16-bit indices: none overflows at the sizes there are, and none is guarded
`CityHomes.cpp:335` `AddSpot`, `:140`/`:737` `Make`/`AddOutdoors`; `PeoplePlan.cpp:59`/`:143` `Make`/`AddHousehold`;
`CityBehaviour.cpp:75` `Init`. Problem (latent). **A guess** that it could ever happen. A guard **keeps behaviour**.

What I checked: spots are counted in 32 bits throughout (`uiFirstSpot`, `HOME_SPOTS_NONE`), offers and items too.
In 16 bits are people, areas, posts, rooms, and the spots of one area. Seed 1 has 13,000 rooms, 4,500 homes and
about 15,000 people (`IndoorsPeopleAndBehaviourPlan.txt:869`), so areas (at most one a bed, plus lots, firms and
shops) and posts have room to spare by three or four times. The three places with nothing between them and a
silent wrap:

- `masAreas.Tail()->uiSpots++;` with `uint16 uiSpots`: `HA_Outdoors` is one area holding every bench place and
  vending machine of the whole city, the only count here that grows with the city and not with a building.
- `muiOutdoors = (uint16)masAreas.NumElements();` and the casts like it (`:140`, `:319`, `:563`, `:622`, `:837`,
  `:865`, `:1065`): 65,535 areas would also collide with `BEHAVIOUR_NONE`.
- `CPeoplePlan::Make(..., size uiMost)`: `sHousehold.uiFirst = (uint16)masPeople.NumElements();`. `uiMost` is
  `SIMULATION_PEOPLE_MOST` (20,000) by default but is any `size` a caller passes.

Clamp `uiMost` to `BEHAVIOUR_NONE - 1` in `CPeoplePlan::Make`, and fail loudly (the logger) at the end of
`CCityHomes::Make` if `NumAreas() >= BEHAVIOUR_NONE` or any area's spots came to `0xffff`.

### 9. Things nobody uses
**Certain**. Removing each **keeps behaviour**.

- `CityBehaviour.cpp:438` `AddBelongings(CPeoplePlan* pcPlan)`: the analyser is right, `pcPlan` is never read.
- `PeoplePlan.h:41` `SPlannedHousehold::uiGrown` ("Not counting anyone old."): written in `AddPerson` and
  `AddHousehold`, read nowhere in SiberCity.
- `FindTroubleSide` (`CityOnlookers.cpp`) and `WaitForCompany` (`CityTogether.cpp`) return `bool`; their callers
  (`CityWaiting.cpp:342`, `:392`; `CityTogether.cpp:232`) all drop it. Make them `void`.
- `FindSeat` (`CityBehaviour.cpp`) returns `true` on every path. Make it `void` as `FindRound`, `FindBeat` and
  `FindSeatByThem` beside it are, and `return true` in `FindAt`.
- `CityWaiting.cpp:89`, `:108`: `IsAtPost(uiWho) && (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)`: `IsAtPost`
  already begins with that test (`PersonWork.cpp`).
- `CityBehaviour.cpp:1662` `GetFarByAny` tests `msParts.pcRoutes == NULL`; `SCityParts` says only `pcTraffic` may be
  NULL, and `PutTrafficInRecords` / `PutWaitingInRecords` use `pcRoutes` untested.

### 10. Comments that are no longer so
**Certain**. **Keeps behaviour**.

- `CityTrouble.cpp:23`: "The rest of CCityBehaviour is in CityBehaviour.cpp, CitySchools.cpp and CityShopping.cpp."
  `CitySchools.cpp:23` and `CityShopping.cpp:24` say much the same. The class is in thirteen files now, and the nine
  newer ones (`CityLiving`, `CityInvites`, `CityMeals`, `CityMeetings`, `CityOnlookers`, `CityOutdoors`, `CityTalk`,
  `CityTogether`, `CityWaiting`) have no line saying what part they hold. Give each file its one line and drop "the
  rest is in".
- `CityShopping.cpp` ("What people do in the shops of a city") holds `NextMinute`, the minute of the whole class.
  `CityTrouble.cpp` ("Who's near enough to be robbed or to see it") holds `IsWithin`, `FindBesideThem` and
  `FaceThem`, which `CityTalk`, `CityWaiting`, `CityOnlookers` and `FindAt` use; `GetFeet` is in `CityOnlookers.cpp`
  and `FaceSide` in `CityTalk.cpp`, each used by the other. Move `NextMinute` to `CityBehaviour.cpp` and the five
  nearness helpers into one file.

---

## Duplication

### 11. "Each spot of an area that's for a task" is written out nine times; `FindTaskSpot` can't go on from one
`CityInvites.cpp:403` `FindPlay`; `CityMeals.cpp:107` `FindStreetMachine`, `:158` `HasFoodAtHome`;
`CityOutdoors.cpp:119` `FindBench`; `CityShopping.cpp:285` `LookAtTask`; `CityBehaviour.cpp:502`, `:515`, `:538`
`ShareBeds`, `:877` `FindWorkplaces`; and nine more inside `CityHomes.cpp` itself. **Keeps behaviour**.

```cpp
for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
{
	psSpot = msParts.pcHomes->GetSpot(uiSpot);
	if ((psSpot->uiTask == PTA_PlayOnFloor) && mpOffers->CanTake(psSpot->uiOffer, uiWho, muiNow) && ...
```

`FindSpot(uiArea, uiAt, uiAfter)` already goes on from a spot, and `FindSeatIn`, `FindRound`, `FindFreeSpot`,
`FindCell`, `AddCots`, `FindSeatByThem` and `PickSpot` loop with it. `FindTaskSpot` has no `uiAfter`, so the five
behaviour functions that want "the spots of a task" reach into the area's layout by hand. Give it the same
parameter: `uint32 FindTaskSpot(uint16 uiArea, uint16 uiTask, uint32 uiAfter = HOME_SPOTS_NONE);` and the first five
become `for (uiSpot = FindTaskSpot(a, t); uiSpot != HOME_SPOTS_NONE; uiSpot = FindTaskSpot(a, t, uiSpot))`. Then
nothing outside `CCityHomes` needs `uiFirstSpot` but `ShareBeds`, `FindWorkplaces` and `FindOfferIn`.

### 12. `FindStreetMachine` and `FindBench` are one search
`CityMeals.cpp:91`, `CityOutdoors.cpp:99` (the analyser: 71% the same). **Keeps behaviour** but for the note below.

Both: over the outdoors area, the spot of one task nearest a game cell by `abs(dx) + abs(dy)`, nearer than a limit,
that `mpOffers->CanTake`. One function:
`uint32 FindOutdoorSpot(uint16 uiWho, uint16 uiTask, SInt32Vec2 sFrom, int32 iPast, int32 iMost);` (the nearest
further than `iPast` and no further than `iMost`, `HOME_SPOTS_NONE` if none). `FindBench` keeps its three tries and
`IsWithin`; `FindStreetMachine` keeps its door and `IsWithin`. The one real difference is that only `FindBench` also
asks `MayTake` inside the search: either that goes in for both (it would then skip a machine past a jam they turned
back from: a small change of behaviour, arguably the right one) or it is a parameter.

Both also walk every outdoor spot of the city for each person who thinks of a bench or a machine (`FindBench` three
times over). If that shows in a profile, the cure is a list of the nearest by lot, as shops have in `mauiNear`.

### 13. "Someone they like, who likes them back" is walked four times
`CityInvites.cpp:107` `AskAlong`, `CityTalk.cpp:145` `MeetInStreet`, `:269` `TalkBeside`, `CityTogether.cpp:127`
`FindCompany`. **Keeps behaviour**.

```cpp
psTie = mpTies->Get(uiWho, ui);
if ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->iFeeling >= TIE_LIKED) && (mpTies->GetFeeling(psTie->uiWho, uiWho) >= TIE_LIKED) && ...
```

Only what is asked of the feeling back differs (`TIE_LIKED` in the first two, 0 in the last two). One function:
`uint16 GetLiked(uint16 uiWho, uint8 uiTie, int8 iBackLeast);` (whom that tie is to, if they like them and are
liked back at least so much; `BEHAVIOUR_NONE` if not). This is the "who is near whom" that Talk, Together and
Invites share. The other half, the nearness itself, is five different tests on purpose (`IsWithin` by game cells
and door, `IsBesideToTalk` by `GetPassFar`, room and door, `ConsiderCompany` by the greater of dx and dy,
`MeetInStreet`, `IsHandHeld`) and I would leave those apart. Onlookers and Meetings do not search by ties at all:
they scan the walkers (`IsLastInLine`, `IsInTheWay`, `HasChildAlong`, `PassJam`).

### 14. The nearest open shops of a lot: the same three lines four times
`CityMeals.cpp:57` `LookForMeal`; `CityShopping.cpp:260` `LookInShops`, `:369` `FindOffer`, `:415` `FindShopFor`.
**Keeps behaviour**.

```cpp
uiShop = msParts.pcHomes->GetNearShop(uiLot, uiService, i);
if ((uiShop == BEHAVIOUR_NONE) || !IsOpen(uiShop, uiService))
{
	continue;
```

`uint16 GetOpenShop(uint16 uiLot, uint8 uiService, int32 iWhich);` (`BEHAVIOUR_NONE` if there is none or it is
shut). Beside it, "the shop someone is in" is asked four times as
`uiArea = GetAreaAt(GetPlace(uiWho))` then `(uiArea != BEHAVIOUR_NONE) && (GetArea(uiArea)->uiArea == HA_Shop)`:
`CityBehaviour.cpp:2010` `FindSeat`, `:2330` `FindSpotOf`, `CityShopping.cpp:403` `FindShopFor`, `:512`
`GetWashPrice`. `uint16 GetShopAt(SPlace sPlace);`.

### 15. Helpers that exist and are written out beside them
`CityBehaviour.cpp:578` `Settle`, `:2223`, `:2227` `FindBedToRest`, `:2573` `FindShown` (`GetBed`); `:1084`
`GetLotOfPost`, `:1102` `GetWorkOf` (twice in one line), `:2321`, `:2323` `FindSpotOf`, `CitySchools.cpp:213` `FindCot`
(`GetPostSpot`); `CityBehaviour.cpp:1227` `PickUpWalk` (`GetMinutesAt`); `CityHomes.cpp:1112` `GetAreaAt`
(`GetAreaOf`). The analyser's `HelperBypassed` notes, all true. **Keeps behaviour**.

```cpp
uiKind = (*mauiPostSpots.Get(uiPost) != HOME_SPOTS_NONE) ? msParts.pcHomes->GetWorkKindOf(*mauiPostSpots.Get(uiPost)) : (uint8)WORK_KIND_NONE;
mcWalkers.Advance(uiWho, (uint16)(muiNow - mpSteps->Get(uiWho)->uiBegan) * TICKS_IN_MINUTE);
```

`GetBed` has one caller outside the class and four hand copies inside it.

### 16. "The street by a place's door, or the place's own cell"
`CityBehaviour.cpp:1356` `GivePost`, `:1710` and `:1717` `GetDistance`, `CityMeals.cpp:126` `FindStreetMachine`
(and `CitySchools.cpp:218` `FindCot` with another fallback). **Keeps behaviour**.

```cpp
uiDoor = msParts.pcWays->GetDoorOf(GetPost(uiPost)->sPlace);
sWork = (uiDoor != CITY_NONE) ? msParts.pcWays->GetDoor(uiDoor)->sOutside : GetPlaceCell(GetPost(uiPost)->sPlace);
```

`SInt32Vec2 CIndoorWays::GetStreetCell(SPlace sPlace);`. Its cousin, "the door of a home's first room"
(`GetRoomWay(psHome->uiFirstRoom)->uiDoor`), is at `CityBehaviour.cpp:733`, `CityHomes.cpp:659`, `:699`, `:1050`.

### 17. Three conversions between the units of a place, written by hand
**Keeps behaviour**. Counts are for my files (and for all of `SiberCityLib`).

- A place in `WALK_UNITS` to its game cell, `SInt32Vec2(s.x / TRAFFIC_CELL, s.y / TRAFFIC_CELL)`: 8 (27).
  `CityLiving.cpp:112`, `:120`, `:202`, `:350`; `CityRoadside.cpp:66`, `:116`, `:172`, `:519` (the last two call
  `GetLine(psWalker)` twice for it).
- A game cell to the place at its middle,
  `MakeCityPlace(SInt32Vec2(c.x * PATTERN_SIZE + PATTERN_SIZE / 2, c.y * PATTERN_SIZE + PATTERN_SIZE / 2), 0)`: 3 (10).
  `CityBehaviour.cpp:1782` `GetOutside`, `:1948` `FindBeat`, `CityHomes.cpp:706` `AddCorner`.
- A fine cell to the middle of it in `WALK_UNITS`, `f.x * WALK_UNITS + WALK_UNITS / 2`: 5 (17).
  `CityBehaviour.cpp:2251` `IsShutIn`, `:2601` `FindShown`, `CityOnlookers.cpp:178` `GetFeet`, `CityHomes.cpp:708`.

Three functions in `CityPlaces.h`, beside `GetPlaceCell` and `GetPlaceFine`: `SInt32Vec2 GetWalkCell(SInt32Vec3)`,
`SPlace MakeCellPlace(SInt32Vec2 sCell)`, `SInt32Vec3 GetFineMiddle(SInt32Vec2 sFine, int32 iHigh)`. And
`abs(a.x - b.x) + abs(a.y - b.y)` between two cells is written nine times here (`CityMeals.cpp:115`,
`CityOutdoors.cpp:123`, `:171`, `:244`, `CityBehaviour.cpp:1360`, `:1662`, `:1731`, `CityTogether.cpp:55`,
`CityHomes.cpp:911`): `int32 GetCellsApart(SInt32Vec2, SInt32Vec2)`.

### 18. `FaceThem` ends with `FaceSide`, and `FindBesideThem` has `GetSideStep` as a table
`CityTrouble.cpp:221` `FaceThem` against `CityTalk.cpp:500` `FaceSide`; `CityTrouble.cpp:161` `aaiBeside` against
`GetSideStep` (`CityLayout.cpp`). **Keeps behaviour** (I checked the equal-distance and same-cell cases of the two
by hand: they agree).

```cpp
if (abs(sTheirs.x - sFine.x) > abs(sTheirs.y - sFine.y))
{
	*puiFacing = (uint8)((sTheirs.x > sFine.x) ? CS_East : CS_West);
...
static const int8	aaiBeside[CS_Max][2] = { {0, -1}, {1, 0}, {0, 1}, {-1, 0} };
```

`FaceThem`'s last eight lines are `FaceSide(SInt32Vec3(sFine.x, sFine.y, 0), SInt32Vec3(sTheirs.x, sTheirs.y, 0),
puiFacing);`. `aaiBeside[(uiWho + i) & 3]` is `GetSideStep((ECitySide)((uiWho + i) & (CS_Max - 1)))`.

### 19. `Init` and `Load` begin with the same sixteen lines, and `SetParts` sizes five arrays of one length three ways
`CityBehaviour.cpp:83` `Init`, `:218` `Load` (the analyser's two warnings, true); `:271` `SetParts`.
**Keeps behaviour**.

```cpp
masOnlookers.ReInit();
masOnlookers.AddNum(NumWhos());
...
masMoods.ReInit();
masMoods.GrowToAtLeastNumElements(NumWhos());
for (uiWho = 0; uiWho < NumWhos(); uiWho++)
{
	GetMood(uiWho)->Init();
	masCompany.Add(&sCompany);
```

A `void InitUnsaved(void)` for what is not saved, called by both. In `SetParts`, `masOnlookers` / `masTalks` /
`masInvites` grow by `AddNum`, `masMoods` by `GrowToAtLeastNumElements`, `masCompany` by `Add` in the loop, and
`SCompany` alone has no `Init()` (its four fields are set in `SetParts`). See 23 for the one array they could be.

### 20. The places of each kind of work are counted kind by kind, each time looking every spot's kind up again
`CityBehaviour.cpp:871` `FindWorkplaces`; `CityHomes.cpp:778` `KeepMost` counts the same thing its own way.
Duplication and waste. **Keeps behaviour** (the same entries in the same order).

```cpp
for (uiKind = 0; uiKind < NumWorkKinds(); uiKind++)
{
	...
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		sWork.uiPlaces = (uint16)(sWork.uiPlaces + ((msParts.pcHomes->GetWorkKindOf(uiSpot) == uiKind) ? NumWorkShifts(...) : 0));
```

For every area that is 79 kinds times its spots, and `GetWorkKindOf` is itself a walk down the 79 rows of
`gasWorkKinds` for each post. One pass over the spots adding into a count by kind, then one over the kinds, does
it. Better: `CCityHomes` already keeps `mauiServices` by spot ("once they're made, the service that its task is
of"); a `mauiWorkKinds` beside it, filled once in `Make`, makes `GetWorkKindOf` a read, and `FindWorkplaces`,
`AddPostIn`'s `while (GetWorkKindOf(psWork->uiSpot) != psWork->uiKind)` and `FindOpen` (every shop post, every
minute, through `GetWorkOf`) all get it for nothing.

### 21. Smaller pairs
All **keep behaviour**.

- "In or about their hours": `IsDue(uiWho, 0) || IsDue(uiWho, EARLY_MOST)` at `CityBehaviour.cpp:1154`
  `PutWhereTheyAre` and `:1877` `GetWorkArea`. "Due somewhere soon": `IsDue(x, OUTING_MINUTES) || IsDue(x,
  OUTING_MINUTES / 2)` at `CityInvites.cpp:140` `Ask` and `CityShopping.cpp:322` `LookAroundTown`. A named function
  each.
- What they work as while they're at it:
  `psKind = (IsAtPost(uiWho) && ...) ? GetWorkOf(GetPerson(uiWho)->uiPost) : NULL;` at `CityWaiting.cpp:89`
  `IsWithoutCustomers` and `:108` `IsOnGuard`.
- A home's listed rent, `psTerms->uiRent * (psTerms->bEachBed ? psArea->uiBeds : 1)`: `CityLiving.cpp:66` `SetRents`
  and `PeoplePlan.cpp:141` `AddHousehold`. A function in `HomeTables`.
- `IsWith(uiWho, uiOther) || IsWith(uiOther, uiWho)`: `CityTalk.cpp:231`, `:416`.
- `((uiSide == CS_East) || (uiSide == CS_South)) ? 0 : 1`: `CityLiving.cpp:353`, `:383`.
- `" (on the way there)"` with its condition: `CityBehaviour.cpp:2768` `Describe`, `CityMeetings.cpp:719` `AppendMood`.
- `memset(auiUrgencies, 0, ...); auiUrgencies[n] = u; ChooseAround(uiWho, auiUrgencies, &sWant)`:
  `CityInvites.cpp:301` `FindInvited`, `CityMeals.cpp:184` `FindSupper`.
- `bAtHome = (uiTask == PTA_EatAtHome) || (uiTask == PTA_Television);` is worked out in `AskAlong`
  (`CityInvites.cpp:93`) and again in `Ask` (`:128`), which it calls.

---

## Smells and elegance

### 22. `CCityBehaviour` (243 functions in 13 files): the parts it already falls into
`CityBehaviour.h:217`. Smell (a class of many jobs). Each step below is a move, and **keeps behaviour**.

The files are nearly the parts already. What makes them separable is which state each owns, and whether it changes
anything. In the order I would take them out, cheapest and safest first:

| Part | Members | State of its own | Changes the world? |
|---|---|---|---|
| The city's records | `PutInRecords`, `PutPeopleInRecords`, `PutTrafficInRecords`, `CountOnLine`, `PutWaitingInRecords` | none | not the people: it reads them through public getters and writes the city's records. `CCityPeopleRecords` "has the rest" already: they belong there. |
| What's said of someone | `AppendName`, `Describe`, `AppendWhatFor`, `AppendMood`, `AppendOnlook`, `AppendRoadside`, `AppendWaiting` | none | no |
| How someone's drawn | `FindShown`, `GetShown`, `ShowTalk`, `ShowSmoke`, `ShowHabit`, `ShowStopped`, `ShowStanding`, `GetArguingPose`, `IsIdle`, `IsLeaner`, `IsSmokingNow`, `IsHandHeld`, `FaceSide`, `FaceThem`, `FindTroubleSide`, `FindLying`, `GetPoseOf`, `GetThingOf` | `mcSeatSteps`, `masLying` | only those two |
| Founding (runs once, in `Init`) | `AddDwellings`, `AddPeople`, `AddTie`, `AddTies`, `AddTiesToBabies`, `GetNearInNumber`, `AddPosts`, `IsGoneInto`, `FindWorkplaces`, `AddWork`, `AddPostIn`, `AddPostAt`, `AddVacancies`, `FindSchools`, `AddSchool`, `AddCots`, `FillShops`, `FillShop`, `IsPoliceWork`, `IsShortOfStaff`, `AddBelongings`, `Begin`, `PutWhereTheyAre`, `PassTime`, with `SCityWork`, `SCitySchool` and a dozen `#define`s | none that lasts | yes, but only before the first tick |
| In each other's way | `PassMoods` ... `IsPutOff` (`CityMeetings.cpp`) | `masMoods`, `masQuarrels`, `masPushed` | yes |
| Onlookers | `CityOnlookers.cpp` | `masOnlookers`, `mcTroubles` | yes |
| Talk | `CityTalk.cpp` | `masTalks` | yes |
| Company | `CityTogether.cpp` | `masCompany` | yes |
| Invites and family | `CityInvites.cpp` | `masInvites` | yes |
| Where a step is done | `FindAt` and its seventeen finders | none | no (they take standing places) |
| Shops | `FindOpen`, `IsOpen`, `FindOfferIn`, `LookInShops` ... | `mauiOpen`, `mauiCustomers` | no |

I checked who calls what. The records (5) and what's said (7) are called by nothing else in the class. Founding
(24 with `AddPostAt` and `IsGoneInto`, which only it uses) is called by `Init` alone; `SetRents`, `Settle`,
`ShareBeds`, `FitNursery`, `FindCot` and `GetHoursAlone` look like it but run later too, and stay. Drawing (18) is
called from four places in the rest: `FindStanders` and `IsShutIn` call `FindShown`, `FindStanding` calls `IsLeaner`,
`PassSmokes` calls `IsSmokingNow`, and `Tick` / `SetShown` call `FindLying`. So those 54 can each become a class
that holds a `CCityBehaviour*` (records, describing, drawing) or one that `Init` makes and drops (founding), with no
change to what happens. The five street parts call across each other (`IsTalking`, `IsHurried`, `HasTimeToStand`,
`IsInTheWay`, `IsClearToStand`), so those are a second, harder step, and worth it only after 23.

### 23. What is known of each person is in eight arrays "by who they are"
`CityBehaviour.h:226`-`244`: `masCompany`, `masOnlookers`, `masTalks`, `masInvites`, `masMoods` (not saved),
`masLooks`, `mauiBeds`, `mauiLonger` (saved). Smell (parallel tables kept in step by hand; see 19).
**Keeps behaviour**.

The five that are not saved could be one `struct SCityPerson { SCityMood sMood; SOnlooker sLook; STalk sTalk;
SInvite sInvite; SCompany sCompany; void Init(void); };` in one array, sized once. If the street parts of 22 are
taken out, each takes its own array with it and this goes away by itself: do one or the other.

`SCityMood` is two things: a mood (`uiMood`, `uiAnger`, `uiAbout`, `uiUntil`, `uiFearUntil`, `uiWaited`) and a jam
they turned back from (`bOnStair`, `sTurned`, `sJam`, `sGoal`, `uiJamUntil`, `bJam`). `GiveUpWaiting` saves and
restores the whole struct (`sBefore = *psMood; ... *psMood = sBefore;`) to undo only the second. An `SCityJam`
inside it says so.

### 24. The long chains: four accessors and one "task of" would shorten some 150 places
All of `CityBehaviour*.cpp` and its twelve fellows. Elegance. **Keeps behaviour**.

Counts in the thirteen files: `msParts.pcHomes->GetSpot(` 43, `msParts.pcHomes->GetArea(` 32,
`msParts.pcWays->GetRoomAt(` 20, `msParts.pcCity->mcRecords.GetLot(` 10 (the analyser's `RepeatedExpression` at
`AddWork`), `mpSteps->Get(x)->sWant.uiTask` 26. Often twice in one condition:

```cpp
if ((uiSpot != HOME_SPOTS_NONE) && mpOffers->IsOn(msParts.pcHomes->GetSpot(uiSpot)->uiOffer, &mpItems) && mpOffers->CanTake(msParts.pcHomes->GetSpot(uiSpot)->uiOffer, uiWho, muiNow))
while ((uiWardrobe != HOME_SPOTS_NONE) && (uiBed != HOME_SPOTS_NONE) && (msParts.pcHomes->GetSpot(uiWardrobe)->uiRoom != msParts.pcHomes->GetSpot(uiBed)->uiRoom))
psSpot = msParts.pcHomes->GetSpot(msParts.pcHomes->GetSpotOfOffer(mpSteps->Get(uiWho)->sWant.uiOffer));
```

(`CityMeals.cpp:148` and `:160`, `CityBehaviour.cpp:589`, `:2604`; also `:381`-`383`, `:1915`, `CityShopping.cpp:286`.)
Protected one-liners on the class: `SRoomSpot* GetSpot(uint32)`, `SHomeArea* GetArea(uint16)`, `SCityLot*
GetLot(uint16)`, `uint16 GetRoomAt(SPlace)`; and a `psSpot` local where a spot is read twice, as the neighbouring
functions already have.

`uint16 GetTaskOf(uint16 uiWho)` (`BEHAVIOUR_NONE` for one who's free). `CStepQueue::IsFree` is
`sWant.uiTask == BEHAVIOUR_NONE`, so where `!mpSteps->IsFree(x) &&` stands before the task compared with a value
(`IsInviteOver`, `FindInvited`, `FindStroll`, `IsWith`, `TalkBeside`) the pair becomes `GetTaskOf(x) == T`. Not in
`StayFor`, where the free are meant to pass. `IsKeptOffRoad`'s
`uiTask = mpSteps->IsFree(uiWho) ? (uint16)BEHAVIOUR_NONE : mpSteps->Get(uiWho)->sWant.uiTask;` is that function.
Likewise `GetScaleSide(GetCreature(x)->uiScales, ...)` is written twelve times, often twice for the same scale in
one function (`ChooseOnlook`, `FindShuns`, `GetPatience`): a local, as `FindAnger` has.

### 25. `mbFromHome` is an argument kept in a member
`CityBehaviour.h:245`; set and cleared at `CityBehaviour.cpp:911`/`:940` `AddWork` and `:1375`/`:1377` `FindPost`,
read in `GetDistance` (`:1724`). Smell. A fix **keeps behaviour**.

While it is true, `GetDistance(uiWho, sFrom, sTo)` ignores where `sFrom` is in the streets and reads what
`CFootPaths` last measured, which has to have been from that person's home. It is there because the base class's
`FindPost` calls the virtual `GetDistance`. It works; but nothing ties the flag to the measuring (one `Measure` from
anywhere else in between and the answers are silently wrong), and it and `mbRunningUp` are declared `U_Bool`, so
both are written to the file, where they are always false. At least put the three lines (`Measure`, set, clear)
in one place both callers use, and say in the header that neither flag is ever true when saved.

### 26. The time is counted twice, with two sets of the same numbers
`CitySimulation.h:35`-`37`, `:59`-`62`; `CitySimulation.cpp:181` `Tick`. Smell (state in two places).
Sharing the numbers **keeps behaviour**; sharing the clock would move the moment the minute changes by one tick.

`CCitySimulation` counts `miDay` (from 1), `miMinute`, `miTick` itself; `CBehaviourWorld` counts `muiDay` (from
`FIRST_DAY`, 7), `muiMinute`, and `CBehaviourStepper` the tick. They agree only because
`SIMULATION_TICKS_IN_MINUTE` (20) equals `TICKS_IN_MINUTE` (20, `BehaviourStepper.h`) and
`SIMULATION_MINUTES_IN_DAY` equals `MINUTES_IN_DAY`, each written out twice. Define the two `SIMULATION_` ones as
the others. The other things kept twice that I found are deliberate and small: the larder and bin of a home
(`masHolders` by dwelling, copied into `SHousehold` by `Settle`; `FindAt` reads the first, `AddBelongings` the
second), whose bed is whose (`mauiBeds` and the bed offer's `uiRole`, both set in `ShareBeds`), and
`mauiServices` / `mauiTasks`, which are caches.

### 27. `#define WAY_LONGER 5 / 4`
`CityBehaviour.cpp:40`, `:41`, `:44` (`WAY_LONGER`, `WAY_LONGER_INDOORS`, `WAY_WAITING 9 / 8`). Smell. A fix
**keeps behaviour**.

They only mean five quarters written last in a product (`... * PATTERN_SIZE * WAY_LONGER`). `WAY_LONGER * x` is
`x`, and `x / WAY_LONGER` is `x / 5 / 4`. Either `#define WAY_LONGER(x) ((x) * 5 / 4)` or a pair of names
(`WAY_LONGER_BY 5`, `WAY_LONGER_OF 4`).

### 28. `FindShown` is 130 lines and three jobs
`CityBehaviour.cpp:2490`. Smell. **Keeps behaviour**.

It (a) sets what is the same for everybody (wear, what's carried), (b) shows a walker (`if (mcWalkers.IsSeen(uiWho))`
to its `return true`, with the held hand), (c) shows somebody on a seat or bed (`if (bOn)`), and (d) shows somebody
on the floor. Cut at those three `if`s into `ShowWalking`, `ShowOnSpot`, `ShowOnFloor`: the file already has
`ShowStopped` and `ShowStanding` in that shape. Inside (b), the divisor is worked out twice in one line:

```cpp
sApart.Init(psDest->sHeldFrom.x * HELD_APART / Greater(abs(psDest->sHeldFrom.x) + abs(psDest->sHeldFrom.y), 1), psDest->sHeldFrom.y * HELD_APART / Greater(abs(psDest->sHeldFrom.x) + abs(psDest->sHeldFrom.y), 1));
```

In `ShowHabit` (`CityWaiting.cpp:297`-`305`) the `SH_Step` and `default` cases end with the same line but for the
pace: set `iPace` and `iMost` in the switch and work `iFar` out once after it.

### 29. `CCityHomes::MakeLot` stores one number in `uiShared` and `Make` turns it into another
`CityHomes.cpp:288` `MakeLot`, `:140` `Make`. Smell (a field that means two things). **Keeps behaviour**.

```cpp
masAreas.Get(ui)->uiShared = (uint16)pauiShared->NumElements();
...
psArea->uiShared = (psArea->uiShared != BEHAVIOUR_NONE) ? (uint16)(psArea->uiShared + muiDwellings) : psArea->uiShared;
```

Until `Make` adds `muiDwellings`, a dwelling's `uiShared` is an index into a local list of lots, right only because
the shared areas are then made in that order with nothing between. `MakeShared` already records each lot's shared
area in `mauiSharedAreas`; after the `MakeShared` loop, `psArea->uiShared = *mauiSharedAreas.Get(psArea->uiLot);`
for each dwelling says it plainly, and `MakeLot` need only add the lot to the list.

Also there: `masFound.Kill(); masFound.Init();` and the same for `mauiFound`, where `ReInit()` is meant (and in
`CCitySights::Forget`); and in `CPeoplePlan::Make`, `Init()` makes `mcRandom` with seed 0 only for the next line but
one to kill it and make it again.

### 30. Two loops that do one thing on their last turn, or two things by turns
`CityMeals.cpp:53` `LookForMeal`; `CityShopping.cpp:543` `FillShops`. Elegance. **Keeps behaviour**.

```cpp
for (i = 0; i <= SHOPS_NEAR; i++)
{
	if (i < SHOPS_NEAR) { ... shop ... } else { uiOffer = FindStreetMachine(uiWho); }
...
for (ui = 0; ui < pasWork->NumElements() * 2; ui++)
{
	psWork = pasWork->Get(ui % pasWork->NumElements());
	if ((ui < pasWork->NumElements()) == IsPoliceWork(psWork))
```

The first is a loop over the shops and then one more offer: put the loop's tail (the distance, `LookAt`, the
nearest) in a small function called from the loop and once after it. The second is "the police, then the rest":
two plain loops, or an outer `for (bPolice ...)`, read as what the comment says. `FillShops` also keeps the free
people and their home cells in two arrays (`auiFree`, `asCells`) that `FillShop` must `RemoveAt` together: one array
of a two-field struct.

### 31. Small simplifications
All **keep behaviour**.

- `CityMeetings.cpp:306` `MeetBlocked`: `(i == 0) ? uiOther : uiWho` and its mirror, four times in two lines. Name
  the two (`uiRunner`, `uiGives`) once.
- `CityBehaviour.cpp:360` `AddDwellings`: `if (task == PTA_GoToBed) { uiRole = HOME_NOBODYS; } else if (task ==
  PTA_PlayOnFloor) { uiRole = HOME_NOBODYS; }`: one condition (and `ShareBeds` does the same again per home, `:505`).
- `CityBehaviour.cpp:510` `ShareBeds`: `mpTies->Find(a, b) != NULL) && (mpTies->Find(a, b)->uiKind == CTI_Partner)`
  looks the tie up twice. In its last block the two tests of the person's age are inside the loop over spots, which
  they don't depend on.
- `CityBehaviour.cpp:588` `Settle`: `uiSpot`, which was where they stand, is reused two lines later as "the first
  wardrobe". A second local.
- `CityBehaviour.cpp:1483`, `:1487` `Follow`: `IsQueuing(uiWho)` twice; and `FindRoadFrom` and `FindCutsFrom`
  (`:1525`) each begin with `IsKeptOffRoad`, which scans every walker (`HasChildAlong`): work it out once.
- `CityShopping.cpp:454`, `:457` `FindInShop`: `(uiAt == PAT_Shop) ? PAT_Till : uiAt` and
  `(uiAt == PAT_Goods) ? PAT_Goods : PAT_Till` are the same value where the second is used.
- `CityShopping.cpp:78`-`85` `FindOpen`: a loop of `Add` and a loop of `= 0`, each minute, where `SetParts` could
  size `mauiOpen` beside `mauiUp` and this be `mauiOpen.Zero()`.
- `CityLiving.cpp:300`, `:302` `PutPeopleInRecords`: `GetLotOfPost(uiPost)` twice, and for a post not gone into it
  walks every lot (`FindLotInside`).
- `CitySchools.cpp:97` `AddSchool`: the distance is worked out before the test that needs none of it
  (`(psSchool->uiArea == BEHAVIOUR_NONE) || (psSchool->uiDesk != HOME_SPOTS_NONE)`), for every school whose desks
  are gone.
- `CityTogether.cpp:191` `PassTogether` copies the list of walkers into a fresh array eight times a second and
  doesn't say why (`WalkBeside` / `LeaveSide` reorder it, I take it). A line of comment, and a member to reuse as
  `mauiArrived` is.

### 32. `CitySights`: three things in step by hand, and `IsAboard` where `IsAtPlatform` is meant
`CitySights.h:32` `ECitySight`, `CitySights.cpp:43` `gasSightKinds[SG_Max]`, `:83` `GetSightOf`; `:229`.
Smell. **Keeps behaviour** (but for someone walking beside another on a platform).

A new sight needs a line in the enum, a row in the right place of the table (a missing one is a NULL name, with no
complaint from the compiler, as the table is sized `SG_Max`), and a `case`. Put the task in the row
(`{PTA_Dance, "dancing", ...}`) and `GetSightOf` is a search, as `ShopTables.cpp`'s `FindServiceTask` is; the two
that have no task (`SG_BusQueue`, `SG_Platform`) keep `BEHAVIOUR_NONE`.

```cpp
eKind = (pcWalkers->Get(uiWho)->uiLeg != WK_AtStop) ? SG_Max : (pcWalkers->IsAboard(uiWho) ? SG_Platform : SG_BusQueue);
```

Somebody at a stop is "aboard" only because `IsAboard` counts a platform. `CityWaiting.cpp:420` asks the same thing
as `mcWalkers.IsAtPlatform(uiWho)`.

### 33. `CityRoadside.cpp`: a question asked for what it does
`CityRoadside.cpp:254` `LookAtRoad`, `:137` `IsRoadAhead`. Smell (small). **Keeps behaviour**.

```cpp
IsRoadAhead(psWalker, 0);		//So that it's known where something's parked.
```

`IsRoadAhead` both answers and fills in `psRoom->iRoad` for twenty rooms ahead (through `FindRoad`); here only the
second is wanted. A `void LearnRoadAhead(SCityWalker*)` that `IsRoadAhead` calls first. In `IsRoadAhead`, `iFirst`
holds the one before, not the first. The rest of the file reads well.

---

## The analyser's findings in these files

| Finding | Verdict |
|---|---|
| `CityBehaviour.cpp:82`, `:217` DuplicatedCode, `Init` / `Load` (warning) | **Worth doing** (19). |
| `CityInvites.cpp:351`, `CityOutdoors.cpp:65` RepeatedValueSet `{CTA_Linger, PTA_RestInBed, PTA_SitAbout}` (warning) | **Done** in the working tree while I read (`IsTaskAtRest`, `IsTaskIdle`). `IsFreeToAsk`'s `switch` is a different, longer set and stays. |
| `CityBehaviour.cpp:437` UnusedParameter `AddBelongings(pcPlan)` | **Worth doing**: true (9). |
| `CityBehaviour.cpp:577`, `:2222`, `:2226`, `:2574` HelperBypassed `GetBed` | **Worth doing** (15). |
| `CityBehaviour.cpp:1083`, `:1101` (twice), `:2322`, `:2324`, `CitySchools.cpp:213` HelperBypassed `GetPostSpot` | **Worth doing** (15). |
| `CityBehaviour.cpp:1226` HelperBypassed `GetMinutesAt` | **Worth doing** (15). |
| `CityHomes.cpp:1112` HelperBypassed `GetAreaOf` | **Worth doing**, with the fix of 3 on the same line. |
| `CityBehaviour.cpp:708` SwappedArguments `AddTie(uiOther, uiWho, PTI_Friend, 15, 65, ...)` | **False**. It is the friend's tie back, the line after `AddTie(uiWho, uiOther, PTI_Friend, 25, 65, ...)`, as the neighbours' and workmates' pairs are (`:696`, `:697`; `:949`, `:950`). The lower least (15 for 25) reads as meant: "Neither need feel what the other does." |
| `CityInvites.cpp:129`, `CityTalk.cpp:147`, `:271` SwappedArguments `GetFeeling(uiOther, uiWho)` | **False**: what the other feels for them is what is asked. |
| `CityMeetings.cpp:371` SwappedArguments `StartFight(sQuarrel.uiOther, sQuarrel.uiWho)` | **False**: `bFight` is "the other goes for them". |
| `CityMeetings.cpp:397` SwappedArguments `Resent(sShove.uiOther, sShove.uiWho, ...)` | **False**: whoever was pushed resents whoever pushed. |
| `CityTalk.cpp:231`, `:253`, `:416` SwappedArguments `IsWith(uiOther, uiWho)` | **False**: asked both ways on purpose (21 names the pair). |
| `CityBehaviour.cpp:920` RepeatedExpression, `psLot = msParts.pcCity->mcRecords.GetLot(psWork->uiLot);` in 4 places | **Worth doing** as the `GetLot` accessor of 24 (10 places). |
| `CityBehaviour.cpp:1836` RepeatedExpression, `psAt->sPlace = msParts.pcHomes->GetSpot(uiSpot)->sPlace;` in 3 places | **Not worth doing** by itself: three "if one was found, it's there" on a local. Shorter with 24's `GetSpot`. |
| `CityBehaviour.cpp:2491` RepeatedPattern, `FindShown` "calls Init, Greater, abs and abs" as `CCityWalkers::IsOnLine` does | **False**: the two share four calls and no meaning (a hand held at arm's length; a point on a line). The line itself repeats its divisor (28). |
| `CityBehaviour.h:217` LargeClass | **Worth doing**, in the order of 22. |
| `CityBehaviour.h:273` VirtualNearMiss `GetTalk` / `GetTask` | **False**: two things, both rightly named. |
| `CityBehaviour.h:422` UnusedResult `FindTroubleSide`, `:484` `WaitForCompany` | **Worth doing**: both `void` (9). |
| `CityMeals.cpp:91`, `CityOutdoors.cpp:99` NearDuplicate `FindStreetMachine` / `FindBench` | **Worth doing** (12). |
| `CityMeals.cpp:115` RepeatedExpression, the cells between two places, 4 places | **Worth doing** (17; I count nine). |
| `CityMeetings.cpp:490`, `:512` NearDuplicate `IsLastInLine` / `IsInTheWay` | **Not worth doing**: the same loop over the walkers, but one asks `IsHeldUp(uiOther)` (six conditions) and the other `uiHeld >= IN_THE_WAY`; one function would need a flag to pick between them. |
| `CityRoadside.cpp:116` RepeatedExpression, the game cell of a place in walk units | **Worth doing** (17). |
| `CityRoadside.cpp:404` RepeatedExpression, `sNext = *psWalker->asWay.Get(psWalker->uiStep + 1);` | **Not worth doing**: a one-line read. |
| `CityShopping.cpp:259` RepeatedExpression, `GetNearShop` | **Worth doing** (14). |
| `CitySimulation.h:78` UnusedLibraryFunction `GetRoutes` | **Not worth doing**: one of eight getters of the simulation's parts, and the only way to its routes. |
| `PeopleTables.h:40`, `:93` EnumFactScatter `EPersonSlot`, `EPersonTop` | **Not judged here**: the functions named are in `PersonClothes.cpp` / `PersonPaintings.cpp` (another area), and `PeopleTables.h` is written by `scripts/peoplemodels/people.py`. |
| `WorkTables.h:24`-`26` IncludeHygiene | **Done** in the working tree while I read. |
