# Part 10: the core of the simulation

Files read top to bottom: CitySimulation, CityThreads, CityBehaviour, CityFounding, CityHomes, PeoplePlan, PeopleShown, CityTally,
HomeTables, ShopTables, WorkTables, ServiceHours (.h and .cpp of each).  For the question about CCityBehaviour I also counted, with
`command grep -a` and two scratch scripts, which of the other 55 CCityBehaviour files name each member and which call each other's methods.
Nothing was built, run or changed.

The answer to the main question, first:

- CCityBehaviour's data is already split by topic.  Of its 64 members, 38 are named by one or two topic files only (beside the lists in
  CityBehaviour.cpp's Init, Kill, Class, Save and Load).  What holds the class together is not shared data: it is four things, the
  walkers (`mcWalkers`, 27 files), the vehicles and drives (`mcVehicles`, `mcDrives`, 14 files), the hub's chains (`FindWant`, `FindAt`,
  `NextMinute`, `Tick`) and about 20 general helpers that live in topic files.
- The ruling that the street parts "share nearly all that they know of a person" is true of what they read and false of what they own.
  Each part's own record of a person (`SPersonNow`'s seven structs) is touched almost only by its own file.  They would split into classes.
- About fifteen parts split cleanly.  Vehicles, crimes and the want finders don't.  Details and the order to do it in are under heading 2.


## 1. Real problems

**1.1  Two random draws in one call's arguments.**  `PeoplePlan.cpp:109`

    AddPerson(&sHousehold, (uint8)(IsLikely(VISITORS_OLD) ? CAG_Old : CAG_Grown), IsLikely(50));

Which `IsLikely` runs first isn't settled by the language, so GCC and MSVC may found different visitors from one seed.  The same file
knows this: `PeoplePlan.cpp:178` says "One at a time, as which of a line's calls is made first isn't settled".  Draw both into locals
first.  Sure of the code; that the two compilers do differ here is likely, not checked.  Keeps what the city does on a compiler whose
order matches the order chosen; changes it on the other.

**1.2  `Class()` leaves out eight members.**  `CityBehaviour.cpp:196`.  The header has 64 members; `Class()` names 56.  Missing:
`mcDrives`, `mcCrews`, `mcStaff`, `mcVisitors`, `mcRegulars`, `mcBuskers`, `masFamilies`, `masProtected`.  (Found by comparing the
header's member names with the names in each function's body.)  All eight are plain `U_Unknown` kinds elsewhere in the list, so the
likely effect is only that the class's declared fields don't cover the object.  Add the eight lines.  Sure they are missing; unsure
whether anything reads the declared fields in a way that matters.  Keeps.

**1.3  `InitUnsaved`'s comment is wrong, and Load is not even about what it Inits first.**  `CityBehaviour.cpp:117`

    // What isn't saved, but for mcLayers, that saves itself.

It Inits 17 members that Save writes (`masFoodOrders`, `masBroken`, `masAirErrands`, `masStolenCars`, `masFamilies`, `masProtected`,
`masShotMarks`, `mcWindows`, `mcFans`, `mcAir`, `mcVehicles`, `mcCrews`, `mcVisitors`, `mcRegulars`, `mcCodes`, `mcOwners`, `mcMoney`),
which Load then reads over.  Seven other saved arrays (`masLooks`, `mauiNamed`, `mauiGiven`, `mauiBeds`, `masHolders`, `mauiPostSpots`,
`mauiLonger`) are read in Load with no Init before.  One of the two ways is right for a `CArrayTemplate`'s Read; the other either leaks
the Init's allocation or reads into an array that was never set up.  The test TestCityPeopleFile.cpp passes, so neither crashes today.
Pick one way, and split the function into "what's saved" and "what isn't" so the comment can be true.  Sure of the mismatch; unsure which
side is the wrong one.  Keeps.

**1.4  A continued city would run on a clock that begins again.**  `muiTicks` and `muiMinuteAt` are not saved (`CityBehaviour.cpp:332`
Save; compare the member list), yet saved state is stamped with ticks: the windows and fans take `GetTicks()` when opened or switched
(`mcWindows`, `mcFans` are saved), and `SCityMood::uiFearUntil` and others compare with `muiTicks`.  `CCitySimulation::Save` and `Load`
both `return false` (`CitySimulation.cpp:136`, `:147`), and `GoOn` is called only from TestCityPeopleFile.cpp:363, so nothing continues a
city today.  When it does, save `muiTicks`, or the stamps are in the future for as long as the first run lasted.  Sure of the code; it
changes nothing until a city is continued.

**1.5  `FindUnarmed` can leave `psDest` unset and `GetShown` then uses it.**  `PeopleShown.cpp:1167`, `:1338`

    if (mpcPeople->IsGone(uiWho) || mpcPeople->IsCovered(uiWho) || IsInTank(uiWho, &psSpot))
    ...
    return ShowAboard(uiWho, psDest) || ShowInLift(uiWho, psDest);

`FindUnarmed` returns false at its first test, before it sets `psDest->psWear`, the carried thing and the steps walked.  `GetShown` then
tries `ShowAboard` and `ShowInLift` on the same `psDest`, and those read and add to fields the first never set.  AreaMovers.cpp:768 calls
`GetShown` for everybody listed as carried in a vehicle.  Whether somebody gone or covered can still be listed aboard I could not settle
by reading.  Set the fields before the first return, or have `GetShown` return false for those three cases.  Unsure.  Keeps.

**1.6  Two rules for the longest ride to work.**  `CityBehaviour.cpp:1019`, `:1022` against `:1038`

    miRideMost = Greater(GetPost(GetPerson(uiWho)->uiPost)->sHours.uiFrom - SERVICE_FROM, 0);     // MeasureWay, twice
    miRideMost = GetRideMost(&GetPost(uiPost)->sHours);                                           // GetWayToWork

`GetRideMost` (ServiceHours.cpp) is the first rule and also the way home before midnight ("They've to get home from it too").
`MeasureWay` writes only the first half by hand, so somebody on a late shift is measured with a ride that `GetWayToWork` wouldn't allow,
and `mauiLonger` is set from it.  Use `GetRideMost` in both.  Likely an oversight; changes the measured way of those who work late.

**1.7  `pcRoutes` isn't checked in the tally.**  `CityTally.cpp:136`, `:175`

    pcRides = pcPeople->GetParts()->pcRoutes->GetRides();

Everywhere else the code allows for no routes (`(msParts.pcRoutes != NULL) ? ...`), and the same function checks `pcTraffic` and then
`pcRides` for NULL.  Through CCitySimulation it's never NULL; a test that builds people without routes and tallies would fault.  Add the
check.  Sure it's uneven; keeps.

**1.8  `FindAt` uses a home number that may be none.**  `CityBehaviour.cpp:2144`-`2147`, `:2242`

    if (masHolders.Get(uiHome)->uiLarder != ITEM_NONE)

`UseSpot` guards `uiHome == BEHAVIOUR_NONE`; these two cases (`PAT_Larder`/`PAT_Bin`, `PAT_Washer`) don't.  A visitor has no home area.
Whether a visitor can be given a step at a larder, bin or washer I didn't establish.  Unsure.  Keeps.

**1.9  Two clocks kept in step by nothing.**  CCitySimulation has `miDay` (from 1), `miMinute`, `miTick`, `miTicks`
(`CitySimulation.cpp:48`-`51`); CCityBehaviour has `muiTicks`, `muiMinuteAt` and its base's `muiDay` (from 7), `muiMinute`, `muiNow`; the
stepper has `muiTick`.  The behaviour's minute turns on the stepper's tick 0, the simulation's at its tick 29.  They agree only because
both start together and count alike; traffic, railway and rides are each told the minute separately.  One clock (a small struct the
simulation owns and the rest point at) would remove a class of fault.  Sure of the code; no fault found today.  Keeps.

**1.10  Order dependence in CCityHomes::Make.**  `CityHomes.cpp:907` `FindToilet` does `GetLot(masAreas.Get(ui)->uiLot)` for every area
and is right only because the outdoors area (its lot is `CITY_NONE`) is added after; `FindShops` leans on the same order.  Say so in a
comment at the call, or test `uiLot != CITY_NONE`.  Sure of the code; no fault today.  Keeps.

**1.11  A double measure.**  `CityHomes.cpp:825` `mpcPaths->Measure(&asPosts, uiPost)` and then `FindToilet` at `:917`
`mpcPaths->Measure(sCell)` for the same cell: the first result is thrown away by the second.  Likely waste at founding only.  Keeps.

**1.12  `FindBusDriver` takes the first change without asking whether there is one.**  `CityFounding.cpp:1554`
`pcShifts->SetChange(uiShift, asChanges.Get(0));`.  It holds as long as every line has more than four calls each way
(`CBusShifts::FindChanges` skips `LINE_ENDS` at each end).  Unsure whether a short line can be made.  Keeps.

Analyser notes on real faults:

- CityThreads.h:55 LockConsistency (`mfShare` read without the lock, `CityThreads.cpp:121`): true to the letter, harmless.  The read is
  reached only on thread 0, and only thread 0 writes `mfShare`.  The pool is sound as long as one thread drives it; that rule deserves a
  line in the header.
- CityFounding.cpp:349 SwappedArguments: false.  It is the tie the other way round, on purpose.
- CityBehaviour.h:690, 691, 850 (`NumStolenCars`, `GetStolenCar`, `GetAirErrand` unused): true.  Nothing in SiberCity calls them, tests
  included.


## 2. Classes, data structures and ownership

### 2.1  CCityBehaviour: what its members are for, and who touches them

The class tower is CBehaviourWorld, CCreatureWorld, CPersonWorld (ProceduralLib, about 300 virtuals), CCityBehaviour: about 854 methods,
146 of them overrides, in 56 files.  Counts below are uses of the member's name outside CityBehaviour.cpp's Init, Kill, Class, Save, Load.

| Group | Members | Files that touch them |
|---|---|---|
| Room air | `mcWindows`, `mcFans`, `mcAir`, `mcHeats`, `masAirErrands` | CityRoomAir, CityAiring; CityWindowThefts opens a window; CityLiving reads the air once |
| Rooms now | `mauiUp`, `mauiPrivate`, `mauiWorking`, `masBlinds`, `mauiRoomOf` | CityLiving; CityRoomAir and CityAiring read; CityDoors once |
| Broken things | `masBroken`, `mcThings` | CityBreaking (27); CityBelongings, CityGrief, CityProtection use `mcThings` |
| Food orders | `masFoodOrders` | CityFoodOrders only |
| Deliveries | `mauiBrought`, `mauiEmptied` | CityDeliveries only |
| Stolen cars | `masStolenCars` | CityCarThefts only |
| Shots and falls | `masShotMarks`, `masShotsFired`, `masFalls` | CityWeapons only; CityHurt only |
| Lifts (stretchers) | `masLifts` | CityLifts (19), CityHurt (2) |
| Families | `masFamilies`, `masProtected` | CityFamilies (18), CityProtection (7+2), CityFeuds 1, CityJobs 2 |
| Businesses | `masBoards`, `mcOwners`, `mcMoney` | CityFailing, CityPaying, CityOwning; `mcMoney` lightly in 9 more |
| Shops now | `mauiOpen`, `mauiOpenStill`, `mauiShelves`, `mauiLostProperty` | CityShopping, CityBelongings, CityLosing; single reads in 6 |
| Door codes | `mcCodes` | CityDoors (14), CityBurglaries (9), 2 single uses |
| Gangs' streets | `mcLayers` | CityFeuds, CityGangs, CityLiving; 3 single reads |
| Street: talk | `SPersonNow::sTalk`, `mauiMay` (shared with company) | CityTalk (`GetTalk` 10 times, nowhere else; `IsTalking` read by 3) |
| Street: company | `SPersonNow::sCompany`, `mauiMay` | CityTogether (`GetCompany` 11 times, nowhere else) |
| Street: onlookers | `SPersonNow::sOnlooker`, `mcTroubles`, `mcFights` | CityOnlookers (7); CityTrouble uses `mcFights`; CityTalk 1 |
| Street: moods | `SPersonNow::sMood`, `sJam`, `masQuarrels`, `masPushed` | CityMeetings; CityOnlookers 2 (one write), CityWaiting 1, CityLiving 1, CityDoors 1 |
| Street: waiting | `mauiCustomers` | CityWaiting only |
| Invites, appointments | `SPersonNow::sInvite`, `sAppointment` | CityInvites (9), CityAppointments (14); CityLeaving and 6 single reads |
| Who a person is | `masLooks`, `mauiNamed`, `mauiGiven`, `mauiBeds`, `mauiLonger` | CityBehaviour.cpp, CityLeaving (HasCome, HasGone), CCityFounding |
| Homes' holders, posts | `masHolders`, `mauiPostSpots` | CityBehaviour.cpp, CityHiring, CCityFounding |
| Ways | `mbFromHome`, `miRideMost` (arguments kept in members) | CityBehaviour.cpp, CityHiring:294, CCityFounding |
| Vehicles | `mcVehicles`, `mcDrives`, `mcCrews` | 14 files each: Cars, CarThefts, Deliveries, Leaving, Orders, PoliceCars, Lifts, BankJobs, Children ... |
| People who aren't residents | `mcVisitors`, `mcRegulars`, `mcBuskers`, `mcStaff`, `mcOutsiders` | already classes of their own |
| Shared by all | `msParts`, `mcWalkers`, `mcStanding`, `mcShown`, `muiTicks`, `muiMinuteAt`, `mpStepper`, `mbRunningUp`, `mauiArrived` | nearly every file |

### 2.2  The street ruling, tested

CleanupPlan.txt left the street parts (talk, trouble, onlookers, company, waiting) as files "because they share nearly all that they know
of a person".  Against the code now:

- What each part *keeps* of a person is its own.  `GetCompany` is called 11 times, all in CityTogether.cpp.  `GetTalk` 10 times, all in
  CityTalk.cpp.  `GetOnlooker` 7 times in CityOnlookers.cpp and once in CityTalk.cpp.  `GetMood` 8 times in CityMeetings.cpp, and four
  times elsewhere, of which one writes (`CityOnlookers.cpp:228` `GetMood(uiWho)->uiFearUntil = muiTicks + FRIGHT_LASTS;`).
  `mauiCustomers` is CityWaiting.cpp's alone; `mcTroubles` CityOnlookers.cpp's alone; `masPushed` CityMeetings.cpp's alone.
- What they *share* is read: the walker's record through `mcWalkers`, the base's person and steps (`mpSteps`, which has a public
  `GetSteps()`), `muiTicks`, and seven helpers (`IsHurried`, `IsInTheWay`, `IsPastJam`, `GetFeet`, `IsWithin`, `HasChildAlong`,
  `GetLiked`).  Even the walker calls differ by part: company uses `WalkBeside`, `LeaveSide`, `WaitForOther`; meetings `Confront`,
  `GiveWay`, `GetBlocked`; onlookers `FaceWhat`, `GoRound`, `SetStill`.
- None of CityTogether, CityWaiting, CityOnlookers overrides a CPersonWorld virtual.  CityTalk has 2, CityTrouble 4, CityMeetings 3.
- `SPersonNow` exists only to carry seven unrelated structs in one array; `masNow` is named in three places outside its accessors
  (`CityLeaving.cpp:251` resets all seven at once).

So the claim doesn't hold as a reason.  The parts share a reader's view of a person, which a pointer gives them; they don't share state.
Sure.

### 2.3  The proposed split

Each new class: `Init(CCityBehaviour*)` and `Kill`, owns its arrays, saves and loads itself, has its own `NextMinute`/`Tick` where the
hub calls `Pass...` today, and holds only a pointer to the behaviour (for the person, the place, the task, the clock) and through it to
the walkers.  The behaviour outlives all of them, as it does its `mcVisitors` and `mcCrews` now.  CPersonWorld's overrides stay on
CCityBehaviour as one-line forwarders, because ProceduralLib calls them.

Clean (few methods touch both sides; most have no overrides):

1. **CCityRoomAir**: `mcWindows`, `mcFans`, `mcAir`, `mcHeats`, `masAirErrands`; CityRoomAir.cpp and CityAiring.cpp (29 methods, no
   overrides in RoomAir).  Needs from others: `IsPrivate` and the rooms' counts, the hub's place helpers.  Others need: `OpenWindow`
   (CityWindowThefts), `SeeToAir` (CityShopping), four finders the hub calls.
2. **CCityRoomsNow**: `mauiUp`, `mauiPrivate`, `mauiWorking`, `masBlinds`, `mauiRoomOf`; most of CityLiving.cpp.  Read by 15 files, but
   through 10 methods that only read.  Could be part of 1 if one class per room-sized array is too fine.
3. **CBrokenThings**: `masBroken` (and `mcThings` stays where it is, pointed at); CityBreaking.cpp, 33 methods, called from 4 files.
4. **CFoodOrders**: `masFoodOrders`, `mauiBrought`, `mauiEmptied`; CityFoodOrders.cpp with the food half of CityDeliveries.cpp.  The two
   files call each other both ways (six methods one way, five the other), so they go together or not at all.
5. **CStolenCars**: `masStolenCars`; the record half of CityCarThefts.cpp.  The thefts themselves use vehicles and drives heavily: the
   record splits cleanly, the crime doesn't.
6. **CShotMarks**: `masShotMarks`, `masShotsFired`, `masFalls`: three small arrays of marks that only CPeopleShown reads.
7. **CCityLifts**: `masLifts`; CityLifts.cpp, 32 methods.  Two-way with CityHurt (`PickUpHurt`, `PutDownHurt` one way, `FindLiftBy`,
   `HasStretcher` the other): clean in data, moderately tied in calls.
8. **CCityFamilies**: `masFamilies`, `masProtected`; CityFamilies.cpp and CityProtection.cpp.  Used by 6 files through 7 methods.
9. **CCityBusinesses**: `masBoards`, `mcOwners`, `mcMoney`; CityFailing, CityOwning, CityPaying.  `GetOwnerOfArea` is read by 9 files and
   stays a forwarder.
10. **Street parts, five classes**: CStreetTalk (`sTalk`), CStreetCompany (`sCompany`), CStreetOnlookers (`sOnlooker`, `mcTroubles`,
    `mcFights`, with CityTrouble.cpp), CStreetMoods (`sMood`, `sJam`, `masQuarrels`, `masPushed`), CStreetWaiting (`mauiCustomers`).
    Each owns one array by person.  `mauiMay` becomes a scratch array of whichever is being shared among threads.  One thing to settle:
    `PassMoods` (CityMeetings) calls `PassOnlookers`, `PassTalks`, `PassTogether`, `PassCustomers`, `PassSmokes`, `PassDoors`.  That chain
    belongs in the hub's `Tick`, not in one of the parts.
11. **CInvites, CAppointments**: `sInvite`, `sAppointment`.  The data is clean.  The methods are want finders that call into 14 and 8
    other files, so these two are clean in data and not in calls; do them last or leave them.
12. **SPersonRecord**: `masLooks`, `mauiNamed`, `mauiGiven`, `mauiBeds`, `mauiLonger` are five arrays by person, filled together in
    `CCityFounding::AddPeople`, reset together in `HasCome`/`HasGone`.  One array of one struct.  It changes the saved file's layout.
13. **Ways**: `GetDistance`, `GetMeasuredWay`, `MeasureWay`, `GetWayToWork`, `SetFromHome`/`EndFromHome` with `mbFromHome`, `miRideMost`.
    The two members are arguments passed through a virtual call that has no room for them.  A small `SWayFrom { bool bFromHome; int32
    iRideMost; }` set and cleared by one guard would at least make the pairing explicit.  They are written on the main thread only
    (checked: CityBehaviour.cpp, CityHiring.cpp:294, CityFounding.cpp), so no race today, but `FindWant` runs on the pool's threads and
    nothing stops a later want finder from calling `GetWayToWork`.

Not clean:

- **Vehicles**: `mcVehicles` and `mcDrives` are used by 14 files each, by crime, delivery, children, police, lifts and leaving alike.
  They are already classes; what's left on CCityBehaviour is the glue, and it is glue between everything.
- **Crimes and jobs** (BankJobs, Burglaries, CarThefts, ShopThefts, WindowThefts, Crimes, Jobs, Orders, Gangs, Feuds, Weapons, Hurt):
  the most overrides (Weapons 10, Hurt 9, BankJobs 8) and the most calls across (Jobs calls into 10 files, BankJobs 9, CarThefts 9).
- **Shopping, Children, Meals, Leaving**: want finders and step enders that reach 13, 8, 5 and 7 other files.
- **The hub** (CityBehaviour.cpp, 109 methods, calls into 45 files and is called from 50): `FindWant`, `FindAt`, `NextMinute`, `Tick`,
  `Follow`, `FindStanding`.  This stays, and is what CCityBehaviour is once the rest is out.

A fair order: 12 (a struct, no class), then 6, 3, 1, 5 (leaf data), then 10 (the street), then 8, 9, 7, 4.  Each keeps what the city
does, provided the save order is kept or the file's version is raised; the whole class has no continued cities to break (finding 1.4).

### 2.4  Other ownership findings

**2.4.1  CCityFounding is a friend that reaches into 25 of CCityBehaviour's members.**  `CityBehaviour.h:377`.  By count in
CityFounding.cpp: `mcVehicles` 18, `muiSeed` 12, `mpHouseholds` 8, `mpItems` 7, and one or two each of 21 more.  For most there is a
public getter already (`GetItems()`, `GetHouseholds()`, `GetTies()`, `GetVehicles()`).  The other four friends need one member each:
CBusCrews `mcWalkers`, CCityVisitors `muiMinute`, CStationBuskers `mcStanding`, and CCityDrives none at all that I could find by name
(likely it calls protected methods; unsure).  Use the getters and drop the friendships where one getter does it.  Sure.  Keeps.

**2.4.2  CCityFounding keeps scratch in members and has no Init or Kill.**  `CityFounding.h:91`-`92` `msRidesFrom`, `maiRides` are
initialised at `CityFounding.cpp:2040` and killed at `:2113`, inside `AddPosts`, and used only by `FindRides` and `AddWork`.  Pass them, or
give the class the Init/Kill pair the house style asks for.  Sure.  Keeps.

**2.4.3  `mauiArrived` is a local kept as a member.**  `CityBehaviour.cpp:936` `mcWalkers.Tick(&mauiArrived);` and the loop that
follows are its only use.  It saves an allocation each tick, which is a fair reason; then say so beside the member, and take it out of
`Class()`'s concerns.  Sure.  Keeps.

**2.4.4  `GoOn` and `Init` each make a COfferTable only to be told its numbers.**  `CityBehaviour.cpp:74`, `:410`.  The homes learn the
offers' numbers from a table that `GoOn` then drops.  The numbers are constants of the table's layout; a static function that names them
would do without the allocation.  Likely.  Keeps.

**2.4.5  `GetHomeArea` hands out a mutable static.**  `CityBehaviour.cpp:542`

    static SHomeArea	sNowhere = { HOME_SPOTS_NONE, 0, CITY_NONE, CITY_NONE, BEHAVIOUR_NONE, BEHAVIOUR_NONE, BEHAVIOUR_NONE, 0, HA_Dwelling, HK_None, 0, 0, false };

Thirteen values by position, right for the struct today and silently wrong when a field is added; and the function returns a non-const
pointer to it, so one caller's write would be every visitor's home.  Return `const SHomeArea*`, and fill it by an `Init` of SHomeArea.
Sure.  Keeps.

**2.4.6  CCityHomes hands out mutable pointers to its areas and spots**, and TallyCity and the behaviour write through them (the tally's
writing is ruled left on purpose; I don't raise it).  `SHomeArea` mixes what's true of a dwelling (`uiBeds`, `uiCots`), of a shop
(`uiServices`, `uiToilet`, `bLate`) and of a workplace (`uiStaff`).  Three parallel caches by spot, `mauiNextAlike`, `mauiServices`,
`mauiWorkKinds` (`CityHomes.cpp:57`-`61`, filled together at `:173`-`178`), would be one array of one struct, or fields of the spot.
Likely worth doing; keeps.

**2.4.7  `CFootPaths` has a hidden "what was measured last".**  `Measure(from)` then `GetMeasured(to)` is used by the behaviour
(`SetFromHome`), the founding (`FindNearestSeeker`, CityPosts.cpp:369, whose comment says "which has been measured from sWork") and the
homes (finding 1.11).  Three owners share one unnamed state.  Outside my part; noted because finding 1.11 is that fault in small.

**2.4.8  CPeoplePlan::Make re-seeds what it has just initialised.**  `PeoplePlan.cpp:73`-`74` `mcRandom.Kill(); mcRandom.Init(uiSeed +
77);` straight after `Kill(); Init();`.  Give `Init` the seed.  Sure.  Keeps.

**2.4.9  Two ways to share work among threads.**  CCityThreads (the simulation's) and CFootPaths' own CWorkerThreadJobs.  Unsure whether
they can run at once; if so the machine has more busy threads than cores.  Outside my part beyond this line.


## 3. Duplication

**3.1  The post of a kind, six times.**  `CityFounding.cpp:761`, `:1181`, and in `AddMedicsAt` (`:1702`), `AddNightMedics` (`:1827`)
and two more: `AddPostAt(..., Random(psKind->uiWageLeast, psKind->uiWageMost), psKind->uiDress, psKind->uiRank, ...)`, then set
`uiWorkplace`, then `uiTask`.  `FillPlace` (CityPosts.cpp:345) repeats the wage draw.  One `AddPostOfKind(psKind, sPlace, uiWorkplace)`.
Analyser RepeatedExpression 761/1181 and NearDuplicate 1702/1827: both true.  Sure.  Keeps, if the draws stay in order.

**3.2  The nearest of a list.**  `CityFounding.cpp:996` `FindNearestFree` and CityPosts.cpp:369 `FindNearestSeeker` (its comment: "The
same as FindNearestFree by the way that they'd really go"); `FillShop` (`:1035`) and `FillPlace` (CityPosts.cpp:345); `FindBoothBy`
(`:1483`) and `FindCallBox` (CityCalls.cpp:89).  The first pair differ only in how far is measured: one function with the measure as an
argument.  Analyser notes true.  Likely.  Keeps.

**3.3  "Down, kept or dead", three times.**  `PeopleShown.cpp:293`, `:921`, CityHurt.cpp:145

    (psHurt->uiState != HS_Down) && (psHurt->uiState != HS_Kept) && (psHurt->uiState != HS_Dead)

One `IsLaidOut(uint8 uiState)` beside EHurtState.  Analyser RepeatedValueSet: true.  Sure.  Keeps.

**3.4  The pick of one in those seen.**  `CityBehaviour.cpp:1933`, `:1979`, `CityHomes.cpp:1373`

    uiFound = (HashMix32(uiChance + uiSpot) % uiSeen == 0) ? uiSpot : uiFound;

A three-line helper, `IsPicked(uiChance, uiSpot, uiSeen)`.  Sure.  Keeps.

**3.5  The tail of a distance.**  `CityBehaviour.cpp:1634` `GetDistance` and `:1695` `GetMeasuredWay` end with the same "cells to
minutes at their pace, then between 1 and FAR_MOST".  One `GetMinutesToWalk(uiWho, iFar)`.  And `:37`-`38`: `WAY_ROUND` and
`WAY_ROUND_INDOORS` are the same macro, `((FAR) * 5 / 4)`, with two comments.  Sure.  Keeps.

**3.6  The stop somebody waits at.**  `CityTally.cpp:183` reads the walker's route leg and asks the rides for the stop; CityFares.cpp:147
does the same.  One CCityWalkers method.  Likely (the second not read in full).  Keeps.

**3.7  The seed of a person's look.**  `CityFounding.cpp:171` `HashMix32(mpcPeople->muiSeed * 7919 + uiWho)` and `CityLeaving.cpp:309`
`HashMix32(muiSeed * 7919 + GetGiven(uiWho))`; Carriers.cpp:701 has the same with `OUTSIDER_SEED` 7919 and a comment that it is so that
an outsider "isn't somebody who lives there" (it is the same multiplier, so that comment is doubtful).  The analyser's note at
CityFounding.cpp:171 against `GetOutsider`: true in form.  One named function for "a person's seed".  Likely.  Keeps.

**3.8  The linear look-up in ShopTables, three times.**  Each of the three getters walks `gasServiceTasks` through `FindServiceTask`.
Minor; the table is short.

**3.9  `FaceThem` in PeopleShown.cpp** sets the fine cell, theirs and the side three times over.  Minor.

Analyser notes: PeopleShown.cpp:877 HelperBypassed (`IsTalking`): true, minor.  CityBehaviour.cpp:592 (`GetBed`), :1368
(`FindInQueue`/`FindStanding`), :2539 (`IsHeld`/`IsChildComing`): not judged.  DataClumps: ruled not to do.


## 4. Reuse and elegance

**4.1  General helpers live in topic files.**  `GetMinuteOfAll` is in CityDeliveries.cpp and called from 11 files; `GetAreaCell` there
too (6 files); `GetDwellingCell`, `IsDark`, `IsInStreet` in CityLiving.cpp; `IsWithin` in CityTrouble.cpp; `GetFeet`, `HasChildAlong` in
CityOnlookers.cpp; `GetOwnerOfArea` in CityOwning.cpp (9 files); `IsOutOfReach` in CityHurt.cpp (5); `GetLiked` in CityInvites.cpp;
`IsOpen`, `MayTake`, `FindOfferIn` in CityShopping.cpp; `GetUnitAt` in CityDoors.cpp.  Move them to one file (CityPlaces.cpp, say) of
CCityBehaviour.  This is the first step of any split: it is what makes the topic files look more tied than they are.  Sure.  Keeps.

**4.2  `Lesser` and `Greater` are declared in CityLayout.h:247.**  Every file that wants a minimum includes the city's layout.
ServiceHours.cpp includes CityLayout.h for nothing else.  They belong in BaseLib or a small header of their own.  Sure.  Keeps.

**4.3  WorkTables: the drivers are found by position and by accident of the table.**  `FindDriverKind` (WorkTables.cpp) finds a bus
driver by task, an enforcer by dress, a taxi driver by `(RK_None, HK_None, PR_Max)`, which also matches the ticket seller and the platform
attendant further down and is right only because the taxi driver's row comes first; a comment on the enforcer's row says "After the
constable, who's found first".  An enum of the special rows, or a column that names the vehicle, would end the dependence on row order.
Also `FindWorkKindOf` and `FindWorkKindIn` return `NumWorkKinds()` when nothing is found, where `FindWorkKind` returns
`WORK_KIND_NONE`: two "none"s from one file.  Sure.  Keeps.

**4.4  `gasHomeTerms[HK_Max]` is indexed by EHomeKind with nothing to check the rows.**  HomeTables.cpp:26.  The rows are labelled by
comment.  A `static_assert` on the row count where the compiler allows, or the row's kind as its first column checked in a test.
Sure.  Keeps.

**4.5  `SetForRoom` in CityHomes.cpp is a chain of ifs by room kind**; it reads as a table.  `IsSleepersKind` (a free function) and
`IsStaffRoom` (WorkTables) are facts about EHomeKind and ERoomKind that sit far from the enums.  Minor.

**4.6  `GetNearShop` doesn't check its lot or which.**  CityHomes.cpp.  It indexes `mauiNear` by lot × service × nearest with no bound.
Callers pass good values today.  Minor.

**4.7  `AddMainFloor` uses `masSpots.Tail()`**, which is the last spot added by anybody, not surely this room's.  Unsure.

**4.8  Unused results.**  PeopleShown.h:143 `ShowWork`'s result is unused: true.  CityBehaviour.h:1146, 1155, 1306 (`BringChild`,
`TurnTo`, `FindNextTo`): not checked.

**4.9  CCityFounding's size** (analyser LargeClass, 87 functions): true, and by design.  It is in six files already (see heading 5).


## 5. Where files belong

Topic of each of my files:

| File | Topic | Filter |
|---|---|---|
| CitySimulation | The simulation: owns the parts, the clock | Simulation |
| CityThreads | The pool that shares work among threads | Simulation |
| ServiceHours | When buses and trains run | Transport (beside CityRides) |
| CityBehaviour | The hub of the people's behaviour | People / Core |
| CityFounding | How people, belongings and posts are founded | Founding |
| PeoplePlan | Who lives where, before anybody exists | Founding |
| CityHomes | Areas and spots of every building | Homes |
| HomeTables | Rents, wages and schools by kind of home; and prices | Homes / Tables |
| ShopTables | What a shop offers | Homes / Tables (or Shops) |
| WorkTables | Kinds of work and their hours | Work / Tables |
| PeopleShown | What's drawn of each person | Shown |
| CityTally | Counts for the city's records | Simulation |

Files that hold two topics:

1. **HomeTables.h** holds the homes' terms and, from line 50, the prices of meals (`PRICE_OF_MACHINE` ...), `COURIER_FEE`, `WORK_NEARER`
   and `WAY_TO_POST_MOST`.  The prices belong with meals and food orders; the ways with work.
2. **CityFounding.cpp** (2236 lines) holds three: people and their ties and belongings (`AddPeople`, to about line 990), posts
   (`AddPosts`, workplaces, shops, vacancies), and services (drivers, bus drivers, station staff, medics, clinics, taxis, booths).
   CityPosts.cpp is already all CCityFounding (12 methods, none of the behaviour's) and its name doesn't say so: FoundingPeople,
   FoundingPosts (with CityPosts.cpp), FoundingServices.
3. **CityFamilies.cpp, CityGangs.cpp, CityFeuds.cpp** each hold CCityFounding methods beside the behaviour's (4, 7 and 1): the founding
   of families, gangs and grudges.  Either they move to a FoundingGangs.cpp or the filter should say that these three belong to both.
4. **CityVisitors.cpp, CityRegulars.cpp, StationBuskers.cpp** each hold their own class and 2 to 4 CCityBehaviour methods.  Fine as glue;
   the filter is the class's.
5. **CityDeliveries.cpp** holds deliveries and two clock and place helpers the whole class uses (4.1).  **CityLiving.cpp** holds the
   rooms' counts and three place helpers.

Files that are really one: CityRoomAir.cpp and CityAiring.cpp (one owner of the air, finding 2.3.1); CityFoodOrders.cpp and the food half
of CityDeliveries.cpp; CityFamilies.cpp and CityProtection.cpp.

Analyser notes on includes: CityBurglaries.cpp:29 `ShopTables.h` and CityHiring.cpp:24 `HomeTables.h` needless: not verified.

For the filters of CCityBehaviour's 56 files, the groups of table 2.1 are the filters: Core (CityBehaviour, the helpers of 4.1), Street
(Talk, Together, Onlookers, Trouble, Meetings, Waiting, Doors), Rooms (Living, RoomAir, Airing, Breaking, Belongings), Food (Meals,
FoodOrders, Deliveries, Shopping), Work (Hiring, MovingToWork, Paying, Failing, Owning, Schools), Vehicles (Cars, PoliceCars, Lifts,
Fares), Crime (Crimes, Jobs, BankJobs, Burglaries, CarThefts, ShopThefts, WindowThefts, Weapons, Law, Prison, Orders), Gangs (Gangs,
Families, Feuds, Protection), Life (Couples, Children, Invites, Appointments, Outdoors, Running, Leaving, Losing, Grief, Hurt, Calls),
Others (Visitors, Regulars, StationBuskers).


## Ownership, one line a class

| Class | Owns | Only points at | Must outlive it |
|---|---|---|---|
| CCitySimulation | `mcThreads`, `mcPaths`, `mcWays`, `mcRoutes`, `mcRides`, `mcHomes`, `mcTraffic`, `mcRailway` by value; `mpBehaviour` (Ptr) | the city (CCityMaker) | the city |
| CCityThreads | mutex, two conditions, `masThreads` (sized once; threads hold pointers into it) | `mfShare`, `mpvData` for one Share | the caller's data, for the length of Share |
| CCityBehaviour | all 64 members: walkers, standing, vehicles, drives, crews, visitors, regulars, buskers, staff, shown, and 35 collections | `msParts` (a copy of seven pointers), `mpStepper` | every part in SCityParts, so CCitySimulation's members; it must be freed before them |
| CCityFounding | scratch only (`maiRides`, `msRidesFrom`) | `mpcPeople`; a copy of `msParts` | the behaviour, for the founding only |
| CPeoplePlan | `masPeople`, `masHouseholds`, `mcRandom` | `mpcHomes` | the homes; it is made and killed inside CCitySimulation::Init |
| CCityHomes | `masAreas`, `masSpots`, eight caches (`mauiNextAlike`, `mauiServices`, `mauiWorkKinds`, `mauiTasks`, `mauiOfferSpots`, `mauiOffices`, `mauiHomeAreas`, `mauiSharedAreas`, `mauiNear`) | `mpcCity`, `mpcWays`, `mpcPaths` | the city, ways and paths |
| CPeopleShown | `mcSeatSteps`, `mcCarried`, `masLying`, `masFallen` | `mpcPeople`, `mpcWalkers` (which is inside the people) | the behaviour that holds it: it is a member, so it does |
| TallyCity | nothing | the behaviour, the city (writes its records, by ruling) | both |
| HomeTables, ShopTables, WorkTables, ServiceHours | constant tables | nothing | - |
