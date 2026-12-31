# Part 11: people's daily life in the simulation

Files: CityAppointments CityCalls CityChildren CityCouples CityDeliveries CityFamilies CityFoodOrders CityHiring CityInvites
CityJobs CityLeaving CityLiving CityMeals CityMeetings CityMovingToWork CityOrders CityOutdoors CityPosts CityRegulars
CityRunning CitySchools CityShopping CitySights CityTalk CityTogether CityVisitors CityWaiting CityOnlookers OutsiderWork
CityGrief CityFailing CityLosing, with CityBehaviour.h. All under /home/r2d2/Codaphela/SiberCity/Libraries/SiberCityLib.

How it was read: CityBehaviour.h whole, then the files in three groups, each read whole from top to bottom: A (meeting and
the street: appointments, invites, blocked ways, talk, company, waiting, onlookers, calls, couples, regulars), B (home and
the day: children, families, schools, living, meals, food orders, orders, shopping, outdoors, running, sights) and C (work,
trade, coming and going: deliveries, hiring, jobs, leaving, moving to work, posts, visitors, outsiders' work, grief, failing,
losing). Groups A and B were read by two helpers and C by me; a finding's letter says its group. Nothing was built or run.
Each finding was checked against its callers; "unsure" says where that wasn't possible.

Not raised, as the cleanup plan ruled: the street parts (talk, trouble, onlookers, company, waiting) staying files and not
classes; the scripts' tables; the analyser's false findings.

## The most important, across the three groups

Real problems
1. A-P1: `CityRunning.cpp:188` compares an appointment's minute of all with the minute of the day. After day 0 nobody is ever
   late for a friend. Sure. Changes.
2. C-P1: `CityFailing.cpp:395` reckons a shop's loan on whole hundreds, so many are owed back at less than was lent. Sure. Changes.
3. A-P3: `CityAppointments.cpp:351` drops shops that tie on distance when looking for somewhere to meet. Sure. Changes.
4. A-P2: `CCityRegulars` is never told that a number has changed hands; a newcomer takes on the last one's rides. Sure. Changes slightly.
5. B-P4: `CityOrders.cpp:189` a family pays for an ornament without the money. Likely.
6. C-P2: a visitor who's been housed is still counted by `NumHere`. Likely. Keeps.
7. B-P3, B-P2, B-P5, C-P3, C-P4, A-P4, A-P5, B-P6: smaller or unsure.

Classes, data and ownership
1. B-O1: the rooms as they are now (`mauiUp`, `mauiPrivate`, `mauiWorking`, `masBlinds`, `mauiRoomOf`) are one class, `CRoomsNow`.
2. A-O1: an appointment is two copies, one in each person's `SPersonNow`, kept in step by hand: one record of a pair, in a class.
3. B-O2: `masFoodOrders` with its finders is a class `CFoodOrders` that needs no pointer.
4. B-O3, B-O5, B-O6: `masFamilies` is filled by `CCityFounding` through friendship; `SGang::uiFrom` is two things: `CCityFamilies`.
5. C-O1: `mauiPostSpots` is kept in step with the base class's posts by hand in two places.
6. C-O2: corporations are parallel arrays in `CCityOwners` and `CCityMoney`.
7. A-O6, C-O10: minutes of the day and of all, and six kinds of number (person, post, household, area, home, lot), all `uint16`.
   A-P1 is what that costs.
8. C-O7, C-O8, B-O8: three more small owners: `CRoundStops` (`mauiBrought`, `mauiEmptied`), `CCityBoards` (`masBoards`),
   `COpenShops` (`mauiOpen`, `mauiOpenStill`).
9. A-O2, A-O3, A-O4, C-O6, B-O12: structs and arrays that are two or three things.
10. C-O3: `CCityVisitors` reaches through its friendship into the people.

Which files could be classes that own their data: Living's rooms, FoodOrders, Families with Orders, Appointments, the
boards of Failing, the rounds' two arrays of Deliveries, the open shops of Shopping; Hiring with MovingToWork as a class
that lives for one pass. Visitors, Regulars, Sights and OutsiderWork are classes already. The rest (Calls, Children,
Couples, Invites, Jobs, Leaving, Meals, Meetings, Outdoors, Running, Schools, Talk, Together, Waiting, Onlookers, Grief,
Losing) own nothing and are files of rules over the whole person; the tables below say what each reads and writes.

Duplication: the post of a person (27 times), where a vehicle stands (8), a place of one's own near somewhere (18 in 12
files), the nearest open shops (4), the rider of a firm's vehicle by shift (4), `FindCallBox`/`FindBoothBy`, taking on at
a new post (founding and hiring), `EatFirst`/`FindToiletFirst`, chance by hash with bare salts, task sets as chains of `==`.

Files: CityJobs, CityOrders and CityFamilies are crime, not daily life (and the first two names mislead); CityPosts is all
`CCityFounding`; CityMeetings is quarrels and waiting, not meetings; CityFailing, CityLiving, CityInvites and CityLosing
each hold two topics.


---

# 1. Real problems


## Group A

A-P1. CityRunning.cpp:188 (the fact is CityAppointments' `SAppointment::uiAt`; the line is in another reviewer's file).
`bLate = (psAppointment->uiWith != BEHAVIOUR_NONE) && !psAppointment->bMet && (muiMinute + uiLeft > psAppointment->uiAt);`
`uiAt` is a minute of all (CityAppointments.cpp:385 `psDest->uiAt = (uint16)(muiNow + uiMinute - muiMinute);`, and
`muiNow = uiDay * MINUTES_IN_DAY + uiMinute`, BehaviourWorld.cpp:149). Here it is compared with `muiMinute`, the minute of the day.
On day 0 the two are equal. From day 1 on `uiAt` is at least 2160 and `muiMinute + uiLeft` is not, so nobody is ever late for an
appointment and nobody hurries to one. When `muiNow` wraps (day 45) the test is true for everybody for a day.
Every other user of `uiAt` uses `muiNow` (GetMinutesToSetOut :495, PassAppointment :651).
Do: `(int16)(psAppointment->uiAt - muiNow) < (int16)uiLeft`, best as a function of CityAppointments (`IsLateToMeet(uiWho, uiLeft)`)
so that the field's unit stays in one file. Sure. Changes (people run when late for a friend, after the first day).

A-P2. CityRegulars.cpp:84-113 with CityLeaving.cpp:245 (`HasGone`) and PersonHurt.cpp:38 (`GONE_LEAST 2`).
`SRodeTogether` names two people by number. A number is given to a newcomer 2 to 6 days after its owner has gone
(PersonHurt.cpp:775-782, PersonNewcomers.cpp:163-167). A pair is forgotten only after more than `REGULARS_FORGET` (4) days without a
ride (:123). Nothing tells `mcRegulars` that somebody has gone, so a newcomer who rides within those days carries on the gone
person's count of days with the other rider (`WouldTakeTo` is by number too, so it passes). `mcCodes.Forget(uiWho)` (CityLeaving.cpp:66)
is the model. Do: `CCityRegulars::Forget(uint16 uiWho)`, called from `HasGone`. Sure it can happen; the effect is small (a newcomer
gets to know a regular a day or two sooner). Changes, slightly.

A-P3. CityAppointments.cpp:351 `if ((iFar > *piLast) && (iFar < iBest))`.
`FindNextShopBetween` walks the shops in order of distance by asking for "the nearest that is further than the last". Two shops at
the same `iFar` (distance plus a hash of 0..7) are one step: the second is never returned. So of the `MEET_SHOPS` (8) looked at, any
that tie with an earlier one are skipped for good. Do: order by (iFar, uiShop) and keep the last shop as well as the last distance,
or collect the eight nearest once into a small array and walk that (also saves seven of the eight passes over all areas).
Sure. Changes (a few more shops are candidates).

A-P4 (unsure). CityOnlookers.cpp:378 `psTrouble->uiWatching++;` and :370 `(psTrouble->uiWatching >= WATCH_PEOPLE)`.
The count goes up when somebody stops and never comes down when they go on (`EndOnlook` :460 doesn't touch it; the only other write is
`= 0` at CityTroubles.cpp:88). The field's comment says "How many have stopped for it", so it may be meant as "ever". If
"at most 12 for one trouble" (:33) means at a time, a long trouble ends with nobody able to stop. Unsure which is meant.
Don't know.

A-P5 (unsure, robustness). CityCalls.cpp:97-100: `FindCallBox` passes `GetOutdoors()` straight to `FindSpot`, which indexes
`masAreas` with it (CityHomes.cpp:1439). Its twin `CCityFounding::FindBoothBy` (CityFounding.cpp:1493-1497) first returns when
`uiOutdoors == BEHAVIOUR_NONE`. `muiOutdoors` starts as BEHAVIOUR_NONE (CityHomes.cpp:69) and is set in `AddOutdoors` (:776). I
didn't confirm that every city that can have a `FindPhone` has had `AddOutdoors`. Either the guard in FindBoothBy is dead or this
one is missing; D1 removes the question. Keeps.

Looked at and found sound: `PassQuarrels`/`PassPushes` remove while walking backwards with unordered `RemoveAt`; `MeetBlocked` and
`PassPushes` copy `SBlocked` before calling into the walkers; no pointer into `masNow`, `masQuarrels` or `masPushed` is kept across
an Add; `masNow` is sized with the people and re-made in `InitUnsaved`; the two threaded passes (`ShareMayTalk` CityTalk.cpp:112,
`ShareMayJoin` CityTogether.cpp:209) only read, call no `Random`, and each writes its own byte of `mauiMay`; a talk with somebody who
is hurt ends through `IsAtEase` before `HasGone` wipes their `SPersonNow`.


## Group B

B-P1 is A-P1 (`CityRunning.cpp:188`), found by both; see there.

B-P2. `CityFoodOrders.cpp:361, 369, 409`, sure, keeps.
```
masFoodOrders.RemoveAt((size)(psOrder - masFoodOrders.Get(0)));
```
Not wrong today, but an index made by pointer arithmetic three times, and `psOrder` is a pointer into the array used right up
to the removal. `CArrayTemplate` has `GetIndex(M*)` (`BaseLib/ArrayTemplate.h:56`). Write one `EndFoodOrder(SFoodOrder*)`
that calls `masFoodOrders.RemoveAt(masFoodOrders.GetIndex(psOrder))`. (This is the analyser's RepeatedExpression note for
`BringFood`: true.)

B-P3. `CityFamilies.cpp:296-319`, `FindNextBoss`, sure, keeps (if the call is kept where it is).
```
if (GetGangOf(uiWho) == psFamily->uiGang)
{
	LeaveGang(uiWho);
}
uiNext = GetGang(psFamily->uiGang)->uiLeader;
```
A `Find...` that takes somebody out of their gang, so that the gang's next leader can be read. Its one caller is
`CityLeaving.cpp:134`. Name it for what it does (`PassOnFamily`), or have the caller leave the gang and this only look.

B-P4. `CityOrders.cpp:189-191`, likely, don't know.
```
uiPaid = (uint16)(GetWorth(uiItem) / BROUGHT_PART);
EarnCash(uiBy, uiPaid, MW_Person);
GetGang(psFamily->uiGang)->iMoney -= uiPaid;
```
The family pays for an ornament whether or not it has the money; `PayHelper` (`CityFamilies.cpp:232`) checks
`psGang->iMoney >= RETAINER` first. The gang's money can go below zero until `FundGang` tops it up from the front the next
day. Either check as `PayHelper` does or say in the comment that the front makes it good.

B-P5. `CityShopping.cpp:193`, `FindLotNear`, likely, keeps.
```
	return 0;
```
When no lot is found the answer is lot 0, a real lot, not `CITY_NONE`. It can only happen in a city with no lots, so it never
shows, but `GetKnownLot` would then look for shops near lot 0. Return `CITY_NONE` and let `GetNearShop` callers take it, or
say why 0.

B-P6. `CityChildren.cpp:413`, unsure, changes.
```
IsDue(uiWho, OUTING_FREE) || IsDue(uiWho, OUTING_FREE / 2)
```
`CPersonWorld::IsDue` (`PersonWork.cpp:233`) asks whether their hours hold at one instant, now + n minutes, not at any time
up to it. Here two instants stand in for "due within three hours". `FindOutdoors` (`CityOutdoors.cpp:92, 101`),
`FindFarFriend` (`CityChildren.cpp:493`) and `IsMindedToJog` (`CityRunning.cpp:110`) ask with one instant, which is right
only while every shift is longer than the time asked about. An `IsDueWithin(uiWho, uiMinutes)` in ProceduralLib would say
what all of them mean; whether any shift is short enough to slip through was not checked.

Looked at and found sound: `HealGang`'s unguarded `masFamilies.Get(GetGang(uiGang)->uiFrom)` (its one caller, `FundGang`,
has checked the index); `AddFamilies` keeping no pointer over `masFamilies.Add` or `AddGang`; `CountInRooms`'
`mcAir.AddHeat(mcAir.Find(...))` without a test for `AIR_NONE` (`CRoomAir::MakeCells` makes a square for every cell of a
room); `FindFarMeal` with no shops (`Greater(uiShops, 1)` and a loop that does not run); `FindStroll`'s `sBest` (read only
once `bFound`); `GetAnyNear` out of the city (`IsYard` and `IsWalkable` test `IsInside`); `GetBreathMost` in a `uint16`
(3,750 at most); a food order whose person has gone (`PassFoodOrders` drops it in the same minute, as `CLF_Gone` is not
`CLF_Well`); `Random` from the wants' threads (`CBehaviourWorld::Random` goes by `GetDecider`).


## Group C

C-P1. `CityFailing.cpp:395` (TakeOver)
```
MoveLoan(uiBank, iPaid - iPrice);
psBook->iLoan = (iPrice - iPaid) / 100 * (100 + HOME_INTEREST);
```
The division comes first, so what is owed is reckoned on whole hundreds only. Lent 150, owed 115; lent 99, owed 0 (and `uiLoanWeek` 1). The bank gets back less than it lent whenever the odd part is more than the interest on the rest (every loan under 100, most under 700). `PersonHomes.cpp:75` (ProceduralLib) does it rightly: `iLent + iLent / 100 * HOME_INTEREST`. `CityFounding.cpp:495` has a third form (`iPrice / 100 * (100 - HOME_DEPOSIT) / 100 * (100 + HOME_INTEREST)`), which loses less as prices of homes are large. Do: one function beside `HOME_INTEREST` (`GetOwedFor(iLent)`), called in all three. Sure. Changes (a few shops owe a little more).

C-P2. `CityVisitors.cpp:118-128` (Find) with `CityVisitors.cpp:150-161` (NumHere)
```
return ((ui < masVisitors.NumElements()) && !mpcPeople->HasHome(uiWho)) ? masVisitors.Get(ui) : NULL;
...
uiNum += ((masVisitors.Get(ui)->uiVisit == VS_Here) || (masVisitors.Get(ui)->uiVisit == VS_Leaving)) ? 1 : 0;
```
"Whoever's given a home here is a visitor no longer", but the record stays with the state it had. `Tick` passes such records over (it asks `Find`); `NumHere` doesn't, so it goes on counting whoever was here when they were housed. Only the tests call `NumHere` (TestCityVisitors.cpp:94, 229, 263). And as `Find` asks `HasHome` each time, somebody housed whose household later has no dwelling is a visitor again, in the old state. Do: one `IsVisitor(psVisitor)` that `NumHere`, `Tick` and `Find` share; or set `uiVisit` to a new `VS_Settled` when they're housed. Likely for the count; unsure whether a household that was housed can be without a dwelling again. Keeps (the count is the tests' only).

C-P3. `CityDeliveries.cpp:659` (FindFarBeat)
```
psFoot = mcDrives.GetWays()->GetFoot(Random(0, (int32)mcVehicles.NumOffRoads() - 1));
```
`Random` takes `int16` (BehaviourWorld.h:95) and `GetFoot` a `uint16`: the `int32` is narrowed without a word. With more than 32,767 places off the road the upper bound is negative. No city is that big today. Do: bound it (`Lesser(..., INT16_MAX)`), or pick by `HashMix32 % NumOffRoads()` as the rest of the file does. Sure it narrows, unsure it can ever matter. Keeps.

C-P4. `CityDeliveries.cpp:346` (IsAwayFromPost) and `:392` (FindInArea), `:478` (FindStop), `:560` (Collect)
```
bool CCityBehaviour::IsAwayFromPost(uint16 uiWho) { return GetCellsApart(..., GetPlaceCell(GetPost(GetPerson(uiWho)->uiPost)->sPlace)) > STOP_NEAR / 2; }
```
All four read the post of somebody who may have lost it on the round (that's what `HasLostRound`, one line above, is for). I followed every caller: each is behind `HasLostRound` (`FindAt` CityBehaviour.cpp:2126, `DoAct` CityShopping.cpp:147), `IsDue` (false without a post) or `IsCourier`. So nothing reads post 65535 today, but nothing in these functions says that they need it. Do: `IsAwayFromPost` returns false without a post; the others say it in their comments. Sure that it holds today. Keeps.

Looked at and found right: `HasLeft`'s loop over `FindCorporationOf` (CityLeaving.cpp:82) ends, as `HandOver` sets `uiFailed` and `FindCorporationOf` passes failed ones over; `TakeTrain`'s `IsOver(uiLine, uiCall, uiCall)` with the same call twice is the wait for the next train; `GetFirstTrainLine() + 1` is the second of the railway's two lines (`NumLines`); `PassBusinesses` reads `mcMoney.GetPlace(ui)` without the NULL check that others make, but only from the first area that isn't a dwelling, which always has a book; `PassMovingToWork` with no corporations reckoned never reaches `IsOpeningFor`; `AddWorkmates` with an empty post is stopped in `AddTie`; `GetRideMost` is never negative; `MoveLoan` takes no bank.


---

# 2. Classes, data structures and ownership


## Group A

A-O1. One appointment, two copies. CityBehaviour.h `SAppointment` ("each of the two has the other's"), CityAppointments.cpp:231-234
```
sAppointment.uiWith = uiOther;  *GetAppointment(uiWho) = sAppointment;
sAppointment.uiWith = uiWho;    *GetAppointment(uiOther) = sAppointment;
```
`uiTask`, `uiShop`, `sCell`, `uiAt`, `uiMet`, `bMet`, `bCounted` are facts of the pair; only `uiWith` and `bIn` are a person's. The
code has to keep the copies in step by hand: :562-565 (task dropped for both), :655-658 (`bMet`, `uiMet` for both), :665-666
(`bCounted` for both), and tests "does the other still have me" (:651 `psOther->uiWith != uiWho`), and `ForgetPlans`
(CityLeaving.cpp:35-51) walks everybody to find the other copy. Do: an array of meetings `{uiWho, uiOther, task, shop, cell, at,
met, abIn[2], ...}` and per person an index (or BEHAVIOUR_NONE). This is the one part of group A that would make a clean class
(see the table below). Sure. Keeps, if `PassAppointment` still runs per person in the same order.

A-O2. `SCityMood` is three things. CityBehaviour.h: `uiMood`/`uiAbout`/`uiUntil`/`uiAnger` (what they made of whoever was in the
way, CityMeetings), `uiFearUntil` (fright; written by CityMeetings.cpp:361 and CityOnlookers.cpp:228, read by CityLiving.cpp:275),
`uiWaited` (seconds behind others; CityMeetings PassWaiting :453-463, GiveUpWaiting :559, CityWaiting.cpp:126). Do: `uiWaited` into
`SCityJam` (it is the jam's lead-up and CityMeetings' waiting code owns both), `uiFearUntil` a field of `SPersonNow` with a
`Frighten(uiWho, uiTicks)` setter. Sure. Keeps.

A-O3. `mauiMay` is one scratch array with three meanings. CityBehaviour.h ("whether there may be something for them"), written by
`ShareMayTalk` (CityTalk.cpp:112), `ShareMayJoin` (CityTogether.cpp:209, only the walkers' entries) and `ShareWants`. Each reader
reads straight after its own fill, so it works, but nothing says so and a fourth user or a reordering breaks it without a sign. Do:
either a local `CArrayTemplate<uint8>` handed through the share struct (PassTogether already builds `SShareWalking`), or a comment at
the member naming the three passes and the rule. Sure. Keeps.

A-O4. `SCityQuarrel` used for two lists with two meanings. `masQuarrels`: `uiWho` gives way, `uiTicks` until they do, `bFight`.
`masPushed` (CityMeetings.cpp:419-423): `uiWho` is the one pushed who will confront, `uiTicks` is a deadline, `bFight` is set false
and never read. Do: `SPushed { uiWho, uiBy, uiTicks }`. Sure. Keeps.

A-O5. Behaviour writes a trouble's inside. CityOnlookers.cpp:378 `psTrouble->uiWatching++;` on a `SCityTrouble*` owned by
`CCityTroubles`. Do: `CCityTroubles::AddWatcher(psTrouble)` (and `RemoveWatcher` if A-P4 is a fault). Sure. Keeps.

A-O6. Two clocks in one type. `uint16` holds minutes of the day (`muiMinute`, `IsFreeToMeet`'s `uiMinute`, `IsToBeOpen`), minutes of
all (`muiNow`, `SAppointment::uiAt`/`uiMet`, `SInvite::uiUntil`, `SCityJam::uiUntil`), and plain lengths. A-P1 is the mix-up. Ticks
are `uint32` and haven't the problem. Do: `typedef`s at least (`TMinuteOfAll`, `TMinuteOfDay`), or name the fields by unit
(`uiAtOfAll`). Likely worth it. Keeps.

A-O7. Who clears what when somebody leaves. `ForgetPlans` (CityLeaving.cpp:35) clears appointment and invite, both ways. `HasGone`
(:251) wipes the whole `SPersonNow`. `masQuarrels`, `masPushed` (seconds long, harmless), `mcRegulars` (A-P2) and other people's
`STalk::uiWith`/`SInvite::uiBy` pointing at the gone are not told. It holds today only because each of those ends by itself first.
Do: one `ForgetPerson(uiWho)` that every by-person store of the city is called from, so a new store can't be left out. Likely. Keeps.

A-O8. `SOnlooker::sGoal`, `SCompany::sGoal` and `SCityJam::sGoal` each keep a copy of the walker's goal "as it was then" to notice
a new trip (CityOnlookers.cpp:219/320, CityTogether.cpp:240-244, CityMeetings.cpp:568). A trip counter in `SCityWalker`, bumped
where `sGoal` is set, would say it in two bytes and without comparing places. Likely. Keeps.

A-O9. `CCityRegulars` is a clean small class (owns `masPairs`, points at nothing), but the pair is ordered by hand in three places:
CityRegulars.cpp:95-96, `WouldTakeTo` :203, `GetPairHash` CityTalk.cpp:192. See D5.


## Group B

B-O1. Rooms as they are now: five arrays and half a file that are one class. `CityLiving.cpp:152-262`, sure, keeps.
`mauiUp`, `mauiPrivate`, `mauiWorking` (three arrays by room, filled together in `CountInRooms`), `masBlinds` (by room) and
`mauiRoomOf` (by person) are written only in CityLiving.cpp and read by `GetBlinds`, `IsRoomLit`, CityAiring.cpp,
CityDoors.cpp and CityRoomAir.cpp. The three counts are parallel arrays that should be one array of a struct
(`SRoomNow { uint8 uiUp; uint8 uiPrivate; uint8 uiWorking; SRoomBlinds sBlinds; }`), and with `mauiRoomOf` they make a class
(`CRoomsNow`: `Count(...)`, `MoveBlinds`, `GetBlinds`, `IsLit`, `NumUp(room)`, `GetRoomOf(who)`). It would own those arrays
and point at `CCityRooms`; `CCityBehaviour` feeds it each person's place, sleep, dress and work. `mauiCustomers` (by room,
CityWaiting.cpp) belongs in the same struct. `CountInRooms` also heats the air (`mcAir.AddHeat`, line 184), a second job in
a count: the class would hand the count to `mcAir`.

B-O2. Food orders: a collection with its finders, mixed with the rules. `CityFoodOrders.cpp`, sure, keeps.
`masFoodOrders` is touched only in this file (and Init/Kill/Save/Load in CityBehaviour.cpp). `NumFoodOrders`,
`GetFoodOrder`, `FindFoodOrder`, `FindFoodWith`, `CountWaitingFor`, `AddFoodOrder`, the removal (B-P2) and Write/Read are a
`CFoodOrders` that owns the array and needs nothing else. What stays in `CCityBehaviour` is who may send for food, who
brings it and who pays (`MayOrder`, `SendForFood`, `FindFoodShop`, `TakeFoodOrder`, `BringFood`, `PassFoodOrders`). The
order's three states are two bools and a sentinel (`uiCourier == BEHAVIOUR_NONE`, `bBrought`), tested in six places in
different combinations (lines 86, 105, 250, 291, 329, 430-437): an `EFoodOrderState { Waiting, OnItsWay, Brought }` or three
small `Is...` functions on `SFoodOrder` would say it once. `uiSince` is two things: the minute it was sent for, then the
minute it came (line 373).

B-O3. Families: `masFamilies` is owned by `CCityBehaviour`, filled by `CCityFounding` through friendship.
`CityFamilies.cpp:402-553`, sure, keeps.
```
mpcPeople->masFamilies.Add(&sFamily);
...
mpcPeople->mcOwners.SetOfArea(psFamily->uiFront, ...);
```
`CCityFounding::AddFamilies`, `FindFront`, `IsFront` and `FindWorkshop` reach into `masFamilies` and `mcOwners` directly.
A `CCityFamilies` class (owns `masFamilies`; `Add`, `Get`, `Num`, `FindOf`, `IsFront`, `IsWorkshopOf`; pointer to the
people for gangs) would give founding a public way in, and would take `FindFamilyOf`, `IsBoughtOfficer`, `GetBookkeeper`,
`PayHelpers`, `FundGang`, `FindAtFront` and CityOrders.cpp's four functions with it. Families are not among the parts that
CleanupPlan left as files on purpose (those are the street parts).

B-O4. `SFamily` has no `Init`. `CityFamilies.cpp:420`, sure, keeps.
```
memset(&sFamily, 0xff, sizeof(SFamily));
```
Every `uint16` becomes `BEHAVIOUR_NONE` by accident of 0xff, and `uiGang` and `uiPad` 255, which is saved. House style is an
`Init` that names each field's none (`uiDoctor`, `auiOfficers`, `uiWorkshop`), as the structs in CityBehaviour.h have.

B-O5. `SGang::uiFrom` is two things, and a family is numbered two ways. `CityFamilies.cpp:71, 150, 187, 427`, sure, keeps.
```
return ((psGang->uiKind != GK_Free) && (psGang->uiFrom < masFamilies.NumElements())) ? masFamilies.Get(psGang->uiFrom) : NULL;
```
`uiFrom` is "the town's number for where it's from" (PersonWorld.h:786): a slum for a free gang, an index into `masFamilies`
for an owned one or a family's own. The test "not free, and in range" is written in `FindFamilyOf` and again in `FundGang`,
and left out in `HealGang`. `SGang::uiPays` numbers the same families from 1. `FindFamilyOfGang(uiGang)` (`CityFeuds.cpp:449`) is exactly this test and none of the three calls it: a helper that
exists and is not used. Call it, and say both meanings in the comment at `uiFrom`.

B-O6. `FindFamilyOf` answers two questions, and four of its callers undo that. `CityFamilies.cpp:61, 101`,
`CityOrders.cpp:52, 180`, `PersonCard.cpp:678`, sure, keeps.
```
psFamily = (GetGangOf(uiWho) != GANG_NONE) ? FindFamilyOf(uiWho) : NULL;     // CityOrders, twice
psFamily = (GetGangOf(uiWho) == GANG_NONE) ? FindFamilyOf(uiWho) : NULL;     // IsBoughtOfficer, PersonCard
```
It finds the family whose gang somebody is in, or the family that pays them as a doctor or an officer. Split it:
`FindFamilyIn(uiWho)` (member) and `FindFamilyPaying(uiWho)` (helper); `FindFamilyOf` is either.

B-O7. `CCityBehaviour::BringOrnaments` removes from the base class's array. `CityOrders.cpp:188`, sure, keeps.
```
masStolen.RemoveAt(ui - 1);
```
`masStolen` is `CPersonWorld`'s; it is read through `NumStolen()` and `GetStolen()` three lines up and then written
directly. `CPersonWorld` has no remover: PersonStealing.cpp removes directly three times (lines 122, 140, 358). Give it a
`RemoveStolen(size)` and call it from all four.

B-O8. Shop opening: two arrays by area that are one. `CityShopping.cpp:44-73, 96-99, 130`, likely, keeps.
`mauiOpen` and `mauiOpenStill` are sized together (CityBehaviour.cpp:459-464), zeroed together and filled in one loop. One
array of `SShopOpen { uint32 uiNow; uint32 uiStill; }`, or a `COpenShops` with `Find(posts)`, `IsOpen`, `IsOpenStill`,
`IsAnyOpen`. Five files read `*mauiOpen.Get(uiArea) != 0` directly for "somebody's serving" (CityDeliveries.cpp:208,
CityFamilies.cpp:380, CityProtection.cpp:110, CityRoomAir.cpp:338): an `IsStaffed(uiShop)` would say it. `IsOpen` guards
the index and `MayTake` line 130 does not; the arrays are `NumAreas()` long, so the guard is not needed.

B-O9. Which service needs "still open" is known in two places. `CityShopping.cpp:64, 130`, likely, keeps.
```
if (IsDue(psPost->uiWho, (uint16)((psKind->uiOpens == SV_Cars) ? OPEN_STILL_CARS : OPEN_STILL)))
...
if (((uiService == SV_Bank) || (uiService == SV_Cars)) && ... ((*mauiOpenStill.Get(...) & ...) == 0))
```
`FindOpen` works `uiOpenStill` out for every service; `MayTake` uses it for two. The minutes a service must stay open for
(0 for most, 150 for a bank, 330 for cars) is a column of ShopTables' service table, beside `IsUnattended`. This is the
analyser's EShopService EnumFactScatter note for `MayTake`: true. Line 134's "eating and stalls may be used by those at
work" is another such fact.

B-O10. The general overrides `MayTake` and `DoAct` live in the shopping file. `CityShopping.cpp:107-164`, sure, keeps.
`MayTake` also asks about jams, appointments and fun; `DoAct` about lost rounds, visitors' presents and airing
(`CAC_Air`). They are the behaviour's switchboard and belong in CityBehaviour.cpp (or a file of the overrides); only the
"is the shop open" part is shopping.

B-O11. Area numbers are ranges that each caller works out. `CityChildren.cpp:458-464`, `CityMeals.cpp:129`, sure, keeps.
```
uiShops = (uint16)(msParts.pcHomes->NumAreas() - msParts.pcHomes->NumDwellings());
bStall = (uiArea >= msParts.pcHomes->GetFirstStall()) && (uiArea < msParts.pcHomes->GetOutdoors());
```
Dwellings first, then shops and firms, then stalls, then outdoors: known here, in CityDeliveries.cpp:247, 292, 393, CityOwning.cpp:216
and BelongingsCard.cpp:387. `CCityHomes::IsStall` exists (by `HA_Shop` and no home) and `FindFarMeal` does not call it.
`CCityHomes` should give the ranges (`GetFirstShop`, `IsStall`, `IsDwelling`) and callers use them.

B-O12. `SCitySight::uiWhere` is three things. `CitySights.h:64`, sure, keeps.
"Who it's about, or for a gathering its room, or past those the block of the streets it's in." `IsSeen` is right only
because `uiKind` tells trouble from gatherings and blocks are offset by the number of rooms. A small
`SSightKey { uint8 uiKind; uint32 uiWhere; }` shared by `SCitySight` and `SSightSeen`, with the three makers beside it,
would say so. The count table in `FindCitySights` (line 211: (rooms + blocks) * 16 entries of 12 bytes, some megabytes,
zeroed on every `Next`) is a dense table for a sparse thing; it is only run on a key press, so leave it.

B-O13. `CitySights.h` includes all of CityBehaviour.h for a pointer. `CitySights.h:24`, sure, keeps.
A forward declaration of `CCityBehaviour` and `SPlace`'s header are enough in the header. `CCitySights` and
`FindCitySights` only read the people through public functions: they are a viewer's helper and not part of the behaviour.

B-O14. Arrays by person. `CityLiving.cpp:165-168`, sure, keeps.
```
if (mauiRoomOf.NumElements() != NumWhos())
{
	mauiRoomOf.Resize(NumWhos());
}
```
`mauiRoomOf` is brought to size lazily here; the others by person (`masLooks`, `mauiNamed`, `mauiGiven`, `mauiBeds`,
`mauiLonger`, `mauiArrived`, `mauiMay`) are sized elsewhere. CleanupPlan step 34 named the "eight arrays by person"; the
unsaved ones went into `SPersonNow`, and `mauiRoomOf` (unsaved) could join it, which removes this resize.

B-O15. `CitySchools.cpp:95`, `FindCot` measures paths as a side effect, likely, keeps.
```
msParts.pcPaths->Measure(GetHomeCell(uiBaby));
... GetFarFromHome(uiBaby, ...)
```
`GetFarFromHome` reads whatever `CFootPaths::Measure` last measured: the paths object holds the caller's state. `FindCot`
does not go through `SetFromHome`/`EndFromHome` as the others do (CleanupPlan step 34 names `mbFromHome`). A small
`CMeasuredFrom` value returned by `Measure` and passed to `GetFarFromHome` would make the pairing visible.


## Group C

C-O1. `mauiPostSpots` (CityBehaviour.h) is by post, and the posts are `CPersonWorld`'s. Two places keep them in step by hand: `CityFounding.cpp:698-705` (`AddPostAt`: `AddPost` then `mpcPeople->mauiPostSpots.Add(&uiSpot)`) and `CityHiring.cpp:387-390` (`TakeOnAt`: `AddPost`, `mauiPostSpots.Add`, `uiWorkplace`, `uiTask`). A third `AddPost` without the `Add` puts every later post's spot one out, and nothing would say so. Do: `CCityBehaviour::AddPostAt(sPlace, psHours, uiWage, psKind, uiSpot, uiArea)` owns the pair (and sets workplace and task); `CCityFounding` and `TakeOnAt` call it; `AddPost` alone isn't called from the city's code. Sure. Keeps.

C-O2. Corporations are two arrays in two classes: `CCityOwners::masCorporations` (owner, failed) and `CCityMoney::masCorporations` (money, short). My files walk one and index the other: `CityFailing.cpp:183-190` (`ui < mcMoney.NumCorporations()` ... `mcOwners.GetCorporation(ui)->uiFailed`), `:418-420`, `CityHiring.cpp:66-70`, and `CityFailing.cpp:104-110` guards for the two being of different lengths (`mcOwners.NumCorporations() == 0` then `mcMoney.NumCorporations() == 0`). "Failed" and "short" are one fact told twice (`uiShort >= WEEKS_SHORT_MOST` then `SellCorporation` sets `uiFailed`). Do: one record of a corporation, in one class, or `CCityMoney` asks `CCityOwners` for the count. Sure of the parallel arrays; which class should have them is the reviewer of CityOwners/CityMoney's to say. Keeps.

C-O3. `CCityVisitors` is a friend of `CCityBehaviour` and reaches through it: `mpcPeople->muiMinute` (CityVisitors.cpp:176, 268, 287, 305, 472) beside `mpcPeople->GetDay()`; creatures' levels written one by one (`:258-264`); a household's money and "at home" written directly (`SetMoney` `:238-242`); `GetSteps()->Get(uiWho)->Init()` (`:556`). Its own data is only `masVisitors`. Do: `CCityBehaviour` gets `GetMinute()` (if `CBehaviourWorld` has none), `Refresh(uiWho)` for the levels and `SetMoneyFromOutside(uiWho, iMoney)`; then the friendship isn't needed. `FindVisitorWant` and `BuyPresent` (`:570-611`) are `CCityBehaviour`'s and sit in the same file: they could stay, as the visitors' side of wants, but say so in the file's heading. Sure. Keeps.

C-O4. `SCityVisitor` has no field for the platform, and `FindPlatform` (CityVisitors.cpp:189-215) counts and walks every stop each time: for every visitor who's away on every tick that a train comes in (`ComeIn` `:496`), in `Begin` and in `Add`. Its comment says "which is always the same". The creature's `sHome` is already made from it (`:107`). Do: keep it in the record (`uiPad` and one more byte are free, or find it once in `Make`/`GoOn` into an array that isn't saved). Sure. Keeps.

C-O5. `SWorkWays` (CityFounding.h, methods in `CityPosts.cpp:203-259`) is three arrays by person (`auiHome`, `auiWork`, `auiMost`) and two by pair (`auiFar`, `auiRide`). `ShareOutWork` swaps `auiWork` and `auiMost` by hand after a swap of posts (`CityPosts.cpp:78-83`) while `auiHome` stays: so a person's entry is really (home column) and (work column, ride most), which is the post's. Do: `SWorkWays::Swap(uiWho, uiOther)`, and the pairs' two arrays as one array of `{uiFar, uiRide}`. Sure. Keeps.

C-O6. `SPlaceToWork` (CityBehaviour.h): `sOpening` or `uiPost`, never both ("BEHAVIOUR_NONE for an opening"), and `MoveToWork` (CityMovingToWork.cpp:150-152, 159, 179-186) asks `bPost` four times. `FillFromAfar` has to `memset` the half it doesn't use (`:67`). It's two things in one struct. Do: `MoveToWork` takes what it really needs (the place, the week's wages, a test "may they work there") and gives back who moved; the two callers then give the post or take on. Likely. Keeps.

C-O7. `mauiBrought` and `mauiEmptied` are two arrays by area that only `CityDeliveries.cpp` reads and writes (`ForgetBrought`, `FindStopFor`, `FindBinsNear`); `FindStopFor` picks one by the post's task (`:241`). Do: `CArrayTemplate<SAreaRounds>` with `{uiBrought, uiEmptied}`, or better a small class `CRoundStops` that owns them with `Forget`, `GetAge(uiArea, bBins)`, `Sent(uiArea, bBins)`. It needs the homes for the count and the minute of all. Sure. Keeps.

C-O8. `masBoards` is read and written only by the first hundred lines of `CityFailing.cpp` (`FindBoards`, `GetBoardPrice`, `GetAdvertiser`, `NumBoards`, `PassAdvertising`). Do: a class `CCityBoards` owning it (needs the grid, `CCityOwners`, `CCityMoney`), in a file of its own (see files). Sure. Keeps.

C-O9. `mauiLostProperty` is filled in `CityBelongings.cpp:193-211` (`FindShelves`, with the shelves) from holders that `CityLosing.cpp:100-121` (`AddLostProperty`) makes; `CityLosing.cpp:129` reads it. The maker and the finder are in different files and the list is found again by kind (`HOLDER_LOST`). Do: `AddLostProperty` and the filling loop side by side in CityLosing, the list filled by one `FindLostProperties`. Likely. Keeps.

C-O10. Names for one id: `GetUnitAt` gives a "unit", which `CityGrief.cpp:40` then gives to `mcRooms.GetHome(uiUnit)`; `CityLeaving.cpp:364-365` calls the same number `uiHome` (`GetArea(uiDwelling)->uiHome`); `mcCodes.Change(psArea->uiHome)` (CityLosing.cpp:203) takes it as the door codes' unit. Unit and home are one number with two names, beside dwelling, area, lot and household, all `uint16`. Do: one word (the rooms' "home" is the older), and typedefs or small types for the six kinds of `uint16` (person, post, household, dwelling/area, home, lot): `GetArea(uiDwelling)` only works because dwellings are the first areas. Sure of the two names. Keeps.

C-O11. The header's comments on members have drifted: `mauiShelves` "The same, the holder of what it sells" follows `masFoodOrders` (it means by area, as `mauiOpen` two lines up); `mauiBrought` "The same: the minute..." follows `masFalls` ("The same, of whoever's down") but is by area. Do: say "By area" on each. Sure. Keeps.

C-O12. `COutsiderWork`: `gasHours` is indexed by kind in `IsAtWork` and `GetOutsiderWorkName` (OutsiderWork.cpp:69, 173) but searched by prop and read for `uiKind` in `Make` (`:107-111`); only the count is asserted (`:61`). A row out of order would give the wrong hours. Do: drop `uiKind` from the row and use the row's number, or assert `gasHours[i].uiKind == i`. Sure. Keeps.


---

# 3. Duplication


## Group A

A-D1. CityCalls.cpp:89-110 `FindCallBox` and CityFounding.cpp:1483-1507 `FindBoothBy`: the same loop (nearest outdoor spot of one
kind within N cells), differing in the kind, the limit and the guard (A-P5). The analyser's NearDuplicate note is true. Do:
`uint32 CCityHomes::FindNearestSpot(uint16 uiArea, uint8 uiAt, SInt32Vec2 sFrom, int32 iMost)`; both call it. Sure. Keeps.

A-D2. "An offer of that task in that shop that they may take and can pay for": CityAppointments.cpp:533-534 and
CityInvites.cpp:368-372.
`uiOffer = FindOfferIn(uiWho, uiShop, GetServiceOf(uiTask), uiTask); ... MayTake(uiWho, uiOffer) && (GetHouseholdOf(uiWho)->iMoney >= (int32)GetPrice(uiOffer))`
Do: `FindOfferToJoin(uiWho, uiShop, uiTask)` beside `FindOfferIn` in CityShopping. Sure. Keeps.

A-D3. CityMeetings.cpp:508-522 `IsLastInLine` and :530-545 `IsInTheWay`: both walk every walker for `sPassing.uiHeldBy == uiWho`
with a different second test. The analyser's NearDuplicate is true in shape. They are also the dear part: `IsClearToStand`
(CityOnlookers.cpp:451) calls `IsLastInLine` for every liked pair in `MayMeet` each two ticks, `PassTalk` calls `IsInTheWay` twice
a talk, `PassWaiting` once a second for each who waits. Do: the walkers keep, per walker, how many are held by them and the
longest `uiHeld` (filled once where `uiHeldBy` is set each tick); both questions become a read. Likely. Keeps.

A-D4. Years of age from days: `uiBorn < N * 365` at CityInvites.cpp:177 (`ALONG_AGE`), :447 (`BED_YOUNGER`),
CityOnlookers.cpp:276 (`ALONE_YOUNGER`), CityOutdoors.cpp:79 (`PLAY_AGE`), PeopleShown.cpp:513. Do: `IsYoungerThan(uiWho, iYears)`
in the creature world (or here). Sure. Keeps.

A-D5. A value that is the same for a pair whoever asks: CityTalk.cpp:192 `GetPairHash` (Lesser << 16 + Greater, by the hour),
CityRegulars.cpp:203 `WouldTakeTo` (its own mix, for ever), CityRegulars.cpp:95-96 (orders the pair to store it). Do: `WouldTakeTo`
calls a `GetPairHash` without the hour; one `OrderPair(&uiWho, &uiOther)`. Sure. Changes which pairs take to each other if the mix
changes; keeps if only the ordering is shared.

A-D6. Fright set in two places with two names for one length: CityMeetings.cpp:56 `FEAR_LASTS 600`, :361; CityOnlookers.cpp:44
`FRIGHT_LASTS 600`, :228. Do: one constant and the setter of A-O2. Sure. Keeps.

A-D7. Chance by hash, written out each time with a bare salt: CityAppointments.cpp:127 (131), CityInvites.cpp:179 (95),
CityOnlookers.cpp:262 (77), CityTalk.cpp:209/231 (91), :387 (93), CityMeetings.cpp:119 (151), CityCouples.cpp:46 (149),
CityRegulars.cpp:203 (367). Do: `uint32 GetOwnHash(uint16 uiWho, ECitySalt eSalt)` and, for those that change by the hour or day, a
second argument; the salts in one enum so two uses can't take the same one unseen. Likely. Keeps if the arithmetic is kept as it is.

A-D8. Small ones the analyser named, all true: the middle of two cells, CityAppointments.cpp:266 and CityFights.cpp:232 (also
CityOnlookers.cpp:169 in three dimensions); `KeepStronger(psWant, &sWant); DressFirst(uiWho, psWant);` at CityAppointments.cpp:604,
CityInvites.cpp:264-265, CityGangs.cpp:273-274 (a `KeepStrongerDressed`); fine cell from walk units, CityOnlookers.cpp:188.
Keeps.

A-D9. Task sets as chains of `==`, several overlapping: `IsDoneAtHome` CityInvites.cpp:95, the idle list in `IsFreeToAsk` :228-243,
the at-ease list in `IsAtEase` CityTalk.cpp:273-300, `IsVisitTask` CityTalk.cpp:576, `bWaits` CityMeetings.cpp:732, `gauiMeetFor`
CityAppointments.cpp:59, and the `uiNeed` choice at CityInvites.cpp:364. See A-R1.

### Analyser notes for these files

- SwappedArguments, all false (each is meant, the relation is asked the other way round or both ways): CityAppointments.cpp:669
  `HasMet(uiOther, uiWho)`; CityInvites.cpp:166 `GetFeeling(uiOther, uiWho)`; CityMeetings.cpp:389 `StartFight(sQuarrel.uiOther,
  sQuarrel.uiWho)` and :415 `Resent(sShove.uiOther, sShove.uiWho, ...)`; CityRegulars.cpp:216 `GetFeeling(uiOther, uiWho)`;
  CityTalk.cpp:309 and :342 `IsWith(uiOther, uiWho)`.
- NearDuplicate CityMeetings.cpp:508/530: true in shape (A-D3). NearDuplicate CityCalls.cpp:89 with CityFounding.cpp:1483: true (A-D1).
- RepeatedExpression CityAppointments.cpp:266 and :604, CityOnlookers.cpp:188: true, small (A-D8).
- IncludeHygiene (CityAppointments.cpp:27 and CityRegulars.cpp:24 IntegerHelper.h; CityTalk.cpp:30 StandingHabits.h;
  CityRegulars.h:24 Define.h): nothing I read in those files contradicts them; not checked by compiling. `Lesser`/`Greater` are used
  in CityAppointments, CityTalk and CityRegulars, so removing IntegerHelper.h is right only if they come from another header, as
  the analyser says.
- LargeClass at CityVisitors.h:27: true, and ruled on already.


## Group B

B-D1. `CityMeals.cpp:354-369` and `377-396`, `EatFirst` and `FindToiletFirst`, sure, keeps. Nine lines the same but for
`CN_Hunger` and `CN_Toilet`:
```
memset(auiUrgencies, 0, sizeof(auiUrgencies));
auiUrgencies[CN_Toilet] = SUPPER_URGENCY;
if (!ChooseAround(uiWho, auiUrgencies, &sWant) || (sWant.uiOffer == ITEM_NONE) || (GetDistance(...) > SUPPER_FAR))
```
One `SeeToFirst(uiWho, uiNeed, psWant)`.

B-D2. Who rides a firm's vehicle, by shift. `CityFoodOrders.cpp:222-226`, `CityOrders.cpp:79-82`, `CityLifts.cpp:212-216`,
`CityCarThefts.cpp:394`, sure, keeps.
```
uiPost = mcVehicles.Get(uiVehicle)->auiPosts[iShift];
uiCourier = (uiPost != BEHAVIOUR_NONE) ? GetPost(uiPost)->uiWho : (uint16)BEHAVIOUR_NONE;
```
A `GetRiderOfShift(uiVehicle, iShift)` on `CCityBehaviour`. (The analyser's NearDuplicate note for `IsCourierIn`: true.)

B-D3. Where a vehicle stands. `CityChildren.cpp:153` and six more (CityDeliveries.cpp:132, 609; CityLifts.cpp:281;
CityPoliceCars.cpp:83, 120, 202; CityDrives.cpp:340), sure, keeps.
```
psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace);
... SInt32Vec2(psPlace->uiX, psPlace->uiY)
```
`COwnedVehicles::GetCellOf(uiVehicle)`. (The analyser's RepeatedExpression note for `MayBring`: true.)

B-D4. How far two people are apart. `CityChildren.cpp:305`, `CityFoodOrders.cpp:431`, `CityDeliveries.cpp:346`,
`CityLifts.cpp:557`, `CityWeapons.cpp:289, 519`, sure, keeps.
```
GetCellsApart(GetPlaceCell(GetPlace(uiChild)), GetPlaceCell(GetPlace(uiWho)))
```
`GetCellsBetween(uiWho, uiOther)` and `GetCellsFrom(uiWho, SPlace)`. (The analyser's RepeatedPattern note for
`HasChildToBring`: true.)

B-D5. The nearest shops of a lot, tried in turn. `CityMeals.cpp:66-73`, `CityShopping.cpp:326-338, 459-477, 500-507`, sure,
keeps.
```
for (i = 0; i < SHOPS_NEAR; i++)
{
	uiShop = GetOpenShop(uiLot, uiService, i);
	if (uiShop == BEHAVIOUR_NONE) continue;
```
Four loops. `LookForMeal`'s is `LookInShops` with a different thing done to the offer; a small
`FindOpenShops(uiLot, uiService, auiDest)` that fills up to `SHOPS_NEAR` would leave each a plain loop.

B-D6. "A random cell near, tried n times". `CityChildren.cpp:515-522`, `CityOutdoors.cpp:233-241, 278-285`,
`CityRunning.cpp:128-136`, sure, keeps. Each calls `GetAnyNear` in a loop and tests walkable or yard, how far, and
`IsWithin`. See B-R1.

B-D7. "The nearest as the crow flies, then ask the paths". `CityMeals.cpp:144-148, 223-227`, `CityOutdoors.cpp:146`, likely,
keeps.
```
if ((uiNearest == ITEM_NONE) || (uiNearest == mpSteps->Get(uiWho)->sWant.uiOffer)) return uiNearest;
return msParts.pcPaths->IsWithin(sFrom, GetPlaceCell(mpOffers->Get(uiNearest)->sPlace), iFarMost) ? uiNearest : ITEM_NONE;
```
`FindStall` and `FindStreetMachine` end the same way ("what they're at already is kept; anything else must be within reach
on foot"). One `IsReachableOffer(uiWho, sFrom, uiOffer, iFar)`. `FindStall` line 136 also writes the cells apart by hand
(`abs(...) + abs(...)`) where the file's neighbours call `GetCellsApart`; check that they are the same measure before
swapping (unsure).

B-D8. `CityFamilies.cpp:249`, sure, keeps.
```
(GetCreature(uiWho)->uiLife == CLF_Dead)
```
`CPersonWorld::IsDead(uiWho)` is this, and six other places in the library call it. (The analyser's HelperBypassed note:
true.)

B-D9. `CitySights.cpp:141`, sure, keeps (nearly).
```
return (psWalker->uiLeg == WK_AtStop) ? MakeCityPlace(GetWalkFine(psWalker->sPlace), 0) : pcPeople->GetPlace(uiWho);
```
`CCityWalkers::IsAtStop` exists and line 224 calls it. It also asks `IsWalking` and `!bOnDuty`, so swapping moves a
driver on duty at a stop from the stop to their own place: likely what is meant, but it changes that case.

B-D10. Times of day. `CityLiving.cpp:34-35` (`DARK_FROM` 19:00, `DARK_UNTIL` 6:00), `CityOutdoors.cpp:31-32, 48-49`,
`CityChildren.cpp:36-37`, `CityRunning.cpp:34-37`, `CityFamilies.cpp:41-42`, likely, keeps. Each file has its own
from/until pair and its own `(muiMinute >= FROM) || (muiMinute < UNTIL)` or `&&` test. A `IsMinuteBetween(uiMinute, uiFrom,
uiUntil)` that takes care of midnight (ProceduralLib has `IsMinutePast`) would replace five hand-written tests; the pairs
themselves are different rules and stay.

### The analyser's notes for these files

| Note | Verdict |
|---|---|
| CityLiving.cpp:173 RepeatedValueSet {WK_Indoors, WK_None, WK_Waiting}, also in the test's `HasPrivate` | True: the test copies the rule. A `IsLegIndoors(uiLeg)` beside `EWalkLeg`. |
| WayRooms.h EWalkLeg EnumFactScatter (`IsInStreet` CityLiving.cpp:84, `CountInRooms` :152) | True for both; also CitySights.cpp:141, CityTally.cpp:179, PeopleShown.cpp:1215. |
| CityChildren.cpp:242, 266 NearDuplicate `IsChildComing` / `IsWithChild` / `IsHeld` | False: the same loop over a household's members with a different test in each; `IsWithChild` already calls `IsChildComing`. |
| CityChildren.cpp:153 RepeatedExpression `MayBring` | True (B-D3). |
| CityChildren.cpp:290 RepeatedPattern `HasChildToBring` | True (B-D4). |
| CityFamilies.cpp:249 HelperBypassed `IsDead` | True (B-D8). |
| CityFamilies.cpp:30 IncludeHygiene CityMaker.h | True: the file never names `pcCity` or anything of `CCityMaker`. |
| CityFoodOrders.cpp:216 NearDuplicate `IsCourierIn` / `IsTaxiInUse` | True for the two lines that find the rider (B-D2); the tests differ. |
| CityFoodOrders.cpp:361 RepeatedExpression `BringFood` | True (B-P2). |
| CityOrders.cpp:28 IncludeHygiene CityMaker.h | True, as for CityFamilies. |
| CityShopping.cpp:575 SwappedArguments `HasMet` | False: `HasMet(uiWho, uiOther) && HasMet(uiOther, uiWho)` asks both ways on purpose. |
| ShopTables.h EShopService EnumFactScatter (`MayTake` CityShopping.cpp:107) | True (B-O9). |
| CityHomes.h EHomeArea scatter, WayRooms.h | Not of these files beyond the above. |


## Group C

C-D1. Taking on at a new post is written in `CCityFounding::AddPostIn`/`AddPostAt` (CityFounding.cpp:698-760) and again in `CCityBehaviour::TakeOnAt` (CityHiring.cpp:373-392): hours from the kind and shift, `AddPost`, the spot, workplace, task, `GivePost`. `Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost)` is written six times (CityHiring.cpp:387, CityPosts.cpp:359, CityFounding.cpp:1048, 1179, 1375, 1466): `PickWage(psKind)`. See C-O1. Sure. Keeps.

C-D2. `FillPlace` (CityPosts.cpp:345) and `FillShop` (CityFounding.cpp:1035), `FindNearestSeeker` (CityPosts.cpp:369) and `FindNearestFree` (CityFounding.cpp:996): the analyser's notes are true. The two finders differ only in how far is reckoned (measured paths against cells apart with `GetFarOrRide`), and the fillers in one being a loop. Do: one `FindNearest(pasFree, sDoor, iRideMost, bMeasured)`, and `FillShop` a loop over `FillPlace`. Likely (the two reckon in different units, so check the limit). Keeps if done with care.

C-D3. The post of a person, `GetPost(GetPerson(uiWho)->uiPost)`, 27 times in the library (CityDeliveries.cpp:346, 392, 453, 478, 560, 652; CityPosts.cpp:115, 116, 174, 186, 461; more). No `GetPostOf` exists. Where a vehicle stands, `psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace); SInt32Vec2(psPlace->uiX, psPlace->uiY)`, three times in CityDeliveries (132, 339, 609) and, by the analyser, seven in all. Do: `CPersonWorld::GetPostOf(uiWho)` (NULL without) and `COwnedVehicles::GetCell(uiVehicle)`. Sure. Keeps.

C-D4. "A place of their own near there": `if (mcStanding.FindFree(uiWho, sPlace, &sFree[, n]) && mcStanding.Take(uiWho, sFree)) sPlace = sFree;` is in 12 files (CityDeliveries.cpp:492, CityGrief.cpp:120, CityJobs.cpp:284, CityLosing.cpp:169, CityAppointments, CityCalls, CityLifts three times, CityBehaviour five). Do: `SPlace CStandingPlaces::TakeNear(uiWho, sPlace, iBeside)`. Sure. Keeps.

C-D5. Walking every prop of the grid, `for y, for x, for (uiProps = GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)`: `CityFailing.cpp:59-75` and `OutsiderWork.cpp:99-120` in my part, about 30 in 20 files in all. Do: a `CCityGrid` iterator or `ForEachProp(callback)`; or at least one that walks props of given kinds. Sure of the count; whether a callback suits the house style is the grid's reviewer's. Keeps.

C-D6. The weekend: `iDay % DAYS_IN_WEEK < 5` (OutsiderWork.cpp:174), `muiDay % DAYS_IN_WEEK >= 5` (CityBehaviour.cpp:2027), `uiDay % DAYS_IN_WEEK >= WORK_DAYS` (CityVisitors.cpp:177). Do: `IsWeekend(day)` beside `WORK_DAYS`. Sure. Keeps.

C-D7. "Nearest of a list" loops with `iBest`/`uiBest` are written out each time: CityDeliveries.cpp:245-261, 290-301, 580-588; CityGrief.cpp:75-86; CityLeaving.cpp:221-236; CityLosing.cpp:76-90, 137-148; CityHiring.cpp:341-351; CityFailing.cpp:281-297, 325-351. They differ in the score, so a template isn't a clear gain; a two-line `SBest` (`Consider(ui, iScore)`) would shorten each by five lines. Unsure it's worth it. Keeps.

C-D8. Analyser: `CityVisitors.cpp:534` and `BusCrews.cpp:525` (`psStep = GetSteps()->GetStep(...); (psStep == NULL) || (psStep->uiAct != TA_Do)`): true, four places: `IsAtDoStep(uiWho)`. `CityLosing.cpp:34` `FindWhereAbout` against `MayFight` (CityTrouble.cpp:124): true in part: both ask "walking and (not on foot, or over, crossing, in the road, on a stair)". Do: `CCityWalkers::IsOnOpenGround(uiWho)`. `CityLeaving.cpp:308-309` HelperBypassed (`GetGiven`, `GetOutsider`): false, it's `*mauiGiven.Get(uiWho) +=`, a write. IncludeHygiene for CityHiring (`HomeTables.h`), CityVisitors.cpp, OutsiderWork.cpp (`IntegerHelper.h`: `Lesser` and `Greater` aren't declared there), CityVisitors.h (`Define.h`): true as far as I could see. `CityPosts.cpp:297` SwappedArguments (`AddTie` both ways): false. `CityPosts.cpp:174` RepeatedExpression: true, C-D3. EOwner's facts in `GetToHireWith` (CityHiring.cpp:160-171): true but small.


---

# 4. Reuse and elegance


## Group A

A-R1. A table of task traits. The sets of A-D9 are facts of the tasks: done at home, a visit, idle enough to be asked, at ease
enough to talk, waits for a jam to clear, what need it meets when asked along. Do: one `static const` table by task with bit flags
(or flags in the city's own `STaskKind` rows), and `HasTaskTrait(uiTask, TT_AtEase)`. Likely. Keeps.

A-R2. CityInvites.cpp:166-183 `Ask`: one `if` of four lines and one of three hold the whole rule for home and for out. Do:
`WouldJoinAtHome(uiWho, uiOther, uiTask)` and `WouldComeOut(uiWho, uiOther, uiTask)`, each a list of early returns with a comment a
line. The same for `IsFreeToAsk` :220 (ten terms) and `CanStopToTalk` CityTalk.cpp:180-181 (fourteen). Sure. Keeps.

A-R3. CityTogether.cpp:229-234 and :281: `PassTogether` makes, fills and kills a copy of the walking list every eight ticks. Do: a
member scratch array that is `ReInit`ed, or `CCityWalkers::CopyWalking(&auiDest)`. Sure. Keeps.

A-R4. CityRegulars.cpp:98: `Meet` looks through every pair for each pair of riders who look round. With many riders this is
riders² × pairs a minute. Do: keep `masPairs` sorted by (uiWho, uiOther) and search by halves (BaseLib's sorted array), or a map.
Unsure that it shows in a profile. Keeps.

A-R5. CityAppointments.cpp:467 `IsToBeOpen` walks all posts for each hour tried (up to nine) and each pair settling. A list of
posts by workplace would serve this and the other "who keeps this shop" loops. Unsure of the gain. Keeps.

A-R6. CityMeetings.cpp:286-363 `MeetBlocked` is four steps (a runner is let by; each one's anger; who gives way; record and mood).
Splitting the "who gives way" part into `ChooseGiver(auiWhos, abAngry, &sQuarrel)` leaves each readable. Sure. Keeps, if the
`Random` calls stay in order.

A-R7. Two for both: `for (i = 0; i < 2; i++) { ... (i == 0) ? uiWho : uiOther ... }` in CityTalk.cpp:413-420 and :552-561, and
`auiWhos[2]` in CityMeetings. With A-O1's shape (a record for the pair) the talk could be one record too, and `PassTalk`'s
"the other sees to it" (:508-511) goes away. Likely. Keeps.


## Group B

B-R1. Picking a place near somewhere. `CityOutdoors.cpp:194-201` (`GetAnyNear`), `330-348` (`FindOutdoorPlace`), and the
four loops of B-D6, likely, keeps if the order of `Random` calls is kept. A `FindCellNear(sFrom, iFar, iTries, test)` is
what the four want; without function pointers in the house style, a small struct of what is asked (`bYard`, `iNearLeast`,
`sWithinOf`, `iWay`) does it. Each `Random` call must stay in the same order (lines 198 and 338 say why), so the helper has
to draw y before x as now.

B-R2. `CityShopping.cpp:172-194`, `FindLotNear`, likely, keeps. Walking the rings of squares around a cell
(`x += (abs(y) == iFar) ? 1 : 2 * iFar`) is general geometry and the only such loop in the library by that form; other
parts search outwards with their own loops. If the other reviewers report ring searches, it belongs with the grid helpers
(CityPlaces.h) as a ring iterator.

B-R3. `CityShopping.cpp:391-432`, `LookAroundTown`, likely, keeps. Need to service is a chain of ifs:
company → `SV_Street` or `SV_Bar`, fun → `SV_Games`, `SV_Club`, `SV_Karaoke`, dirt → `SV_Baths`. A table of
{need, service, youngest age} read in a loop; the toilet and meal parts stay as they are.

B-R4. `CityLiving.cpp:243-262`, `IsRoomLit`, likely, keeps. The switch on seven room kinds is a fact of the kinds
("always lit"); it belongs as a column or function beside `ERoomKind`, as `IsUnattended` is beside the services.

B-R5. `CityChildren.cpp:163-166, 394-397`, sure, keeps. `IsTaskWithChild`, `IsTaskOut`, `IsMealOut`, `IsAlongTask`,
`IsPastime` are facts about tasks, static members of `CCityBehaviour` declared public. They read better beside the other
task predicates (`IsTaskAtRest`, `IsWorkTask`, `IsFareTask` in ProceduralLib/PersonTasks.h), or as a column of the task
table.

B-R6. `CityChildren.cpp:91-125`, `PassChildOf`, likely, keeps. `IsBroughtBy(uiDriver, uiChild)` is asked four times,
`IsSameWay(uiChild, uiDriver)` three, `IsDoneOut(uiDriver)` twice, in conditions of five and six terms. Take them once into
locals and the four cases (it has driven off; ask the child along; the child turns back; the child comes to the vehicle)
can be read.

B-R7. `CitySchools.cpp:122-151`, `FitNursery`, sure, keeps. `GetHoursAlone(uiHousehold, &sHours)` is the same for every
baby of the household and is worked out inside the loop, with a way to work measured for each grown member each time. Hoist
it above the loop.

B-R8. `CitySights.cpp:91-101`, `GetSightOf`, likely, keeps. A linear search of the 21 rows for every person on every call.
It is only on a key press; if it is ever used each tick, a table by task filled once.


## Group C

C-E1. Hidden arguments. `GetWayToOpening` (CityHiring.cpp:294-296) sets `miRideMost`, calls `GetDistance`, and puts it back by `mbFromHome`; `FindHomeBy` (CityMovingToWork.cpp:240) needs "where the paths were last measured from", which `MoveToWork` did forty lines up (`:153`); `FindNearestSeeker` and `FindDayWorkers` (CityPosts.cpp:366, 438) the same. The cleanup plan's step 34 named `mbFromHome`; it and `miRideMost` are still members. Do: a small `SWayTerms {bMeasured, iRideMost}` passed down, or a guard object made by `Measure` that the finders take. Likely. Keeps.

C-E2. `SellCarLeft` (CityLeaving.cpp:185): `!mcVehicles.IsTaxi(psVehicle) && (mcDrives.GetState(uiVehicle) == DR_None)` is in the loop's condition and doesn't change in it. Do: an `if` before. `FindCrew` (CityJobs.cpp:83-87) looks for a number in an array by hand. Sure. Keeps.

C-E3. `FindDayWorkers` (CityPosts.cpp:468-480) keeps the nearest twenty in two parallel arrays by insertion; `FindCrew` picks the best `iMost` times over everybody. Do: one "best N by score" helper (`CTopN<uint16>`), which `FindCrew`, `FindDayWorkers` and the constables' `FAR_BEAT_FOUND` could share. Likely. Keeps.

C-E4. `FindStop` (CityDeliveries.cpp:468-511) is three rounds in one function (courier, bins, deliveries) told apart by `IsCourier`, `psPost->uiTask` and `uiHome`; `STOP_AGE`/`BINS_AGE`, `STOP_WALK`/`BINS_WALK`, `PAT_Goods`/`PAT_Bins` are picked by `(psPost->uiTask == PTA_Collect) ?` five times (`:241, 254, 267, 495, 506`). Do: a table row for each kind of round (`{age, walk, spot kind, minutes}`), and `FindStop` as three short functions. Likely. Keeps.

C-E5. `PassHiring` (CityHiring.cpp:91) calls `PassMovingToWork` when nobody more may be hired, which still finds every home to let before its loop does nothing. Do: `if (iMost > uiHired)`. Sure. Keeps.

C-E6. `GetBoardPrice` (CityFailing.cpp:84-91): three props' prices in a chain; a three-row table would hold the defines too. Small. Sure. Keeps.


---

# 5. Where files belong


## Group A

- CityAppointments.cpp: friends' appointments for the day. Holds one stranger: `IsEnough` (:688-718), the override for every task
  (bed, ambulance, fares, coming along, couriers, meeting). It belongs with the other task overrides (CityBehaviour.cpp, or a file
  of "task rules").
- CityInvites.cpp: three topics. (a) asking along and being asked: `GetLiked`, `AskAlong`, `Ask`, `Invite`, `IsFreeToAsk`,
  `IsInviteOver`, `FindInvited`, `GetSeatSide`, `FindVisit`. (b) the want dispatcher: `FindWant` (:252) and `SettleBefore` (:291),
  which call fourteen other files; they belong where `StartTurn`/`EndTurn` are. (c) family at home: `FindFamily`, `FindPlay`,
  `IsSeenTo` (:417-510), which belong with CityFamilies or CityChildren.
- CityMeetings.cpp: misnamed and two topics. "Meet" elsewhere means friends (`MayMeet`, `FindMeeting`, `MeetInStreet`); this file is
  people in each other's way. (a) quarrels over a blocked way: moods, `FindAnger`, `MeetBlocked`, `PassQuarrels`, `PassPushes`, and
  the walking habits `FindKeep`, `FindRoadFrom`, `FindCutsFrom`, `IsKeptOffRoad`: call it CityQuarrels (or CityBlockedWays).
  (b) waiting behind others and jams: `PassWaiting`, `GetPatience`, `IsLastInLine`, `IsInTheWay`, `GiveUpWaiting`, `PassJam`,
  `IsPastJam`, `IsPutOff`, `GetTaskPlace`, `PutOff` (:437-737): this is what CityWaiting's name promises. `PassMoods` (:191) is the
  street tick's dispatcher and `PassHeld` (:234) is an officer walking beside a prisoner (company, or the police's file).
- CityWaiting.cpp: standing at work: counters with or without customers, on guard, a smoke at a stop, nearly fed up. Either take
  (b) above in and move `PassCustomers`/`IsWithoutCustomers`/`GetWorkAtHand`/`IsOnGuard` to a "standing at work" file, or rename
  this one so. As it is, "waiting" is split over two files and neither name says which half.
- CityTalk.cpp: who talks to whom. `FindSeatByThem` (:449) is seat finding and sits better with `GetSeatSide`/`FindSeat`.
  `CanSeekOut`, `StayFor`, `IsWith`, `IsVisitTask` are "being with somebody": fine here.
- CityTogether.cpp: walking side by side. One topic.
- CityOnlookers.cpp: trouble and who watches or keeps off. Strangers: `GetFeet` (:180), a general "where somebody is" used by talk,
  shots and the shown people: with the walkers' accessors. `FindShuns` and `TellPaths` (:472-507) are streets' ill fame: with the
  layers.
- CityCalls.cpp: finding a telephone or an officer when help is needed. One topic; belongs with the trouble/help files.
- CityCouples.cpp: two topics in 104 lines. Couples: `MayPair`, `LikesOwnSex`, `HasPartnerHere`. Homes and moving: `IsLetByBed`,
  `FindDwellingPlace`, `LearnWays`: with CityLiving/CityFamilies or the moving files.
- CityRegulars.h/.cpp: `CCityRegulars` (the store of pairs) plus CCityBehaviour's minute on a ride (`PassRide` with dozing,
  `IsRidingWith`, `WouldTakeTo`, `RideTogether`). Split: the class alone in CityRegulars.cpp (then it needn't include
  CityBehaviour.h), the ride minute in a behaviour file with the other riding code.
- Two unrelated functions share a name: `MayMeet(uiWho)` (CityAppointments.cpp:140, may make an appointment) and
  `MayMeet(uiWho, uiOther)` (CityTalk.cpp:201, would stop for each other in the street). Rename to `MaySettleToMeet` and
  `WouldStopFor`.

## Topics, one line a file

- CityAppointments.cpp: friends' appointments (plus the stray `IsEnough`).
- CityInvites.cpp: asking along; the want dispatcher; family play at home.
- CityMeetings.cpp: quarrels over a blocked way; waiting and jams; the street tick.
- CityWaiting.cpp: standing at work, customers, a smoke, nearly fed up.
- CityTalk.cpp: talk in the street and beside each other; being with somebody.
- CityTogether.cpp: walking together.
- CityOnlookers.cpp: trouble seen, watched or kept off; streets' ill fame.
- CityCalls.cpp: telephones and officers for help.
- CityCouples.cpp: who may pair; a home's place and ways after moving.
- CityRegulars.h/.cpp: regular riders who get to know each other; a minute on a ride.


## Group B

| File | Topic | Note |
|---|---|---|
| CityChildren.cpp | People / family life: small children taken along, outings by car or scooter | One topic. `FindFarPark` is called from CityOutdoors' `FindStroll`; fine. |
| CitySchools.cpp | People / family life: nursery cots and their hours | The name promises schools; it holds only the nursery (150 lines). Either `CityNursery.cpp`, or fold into CityChildren.cpp. |
| CityFamilies.cpp | Crime / organised crime: families, their helpers and money | Not daily life: goes with CityGangs, CityProtection. Holds two classes' functions: lines 402-553 are `CCityFounding`'s and belong in a founding file (`CityFoundingFamilies.cpp`) or in the proposed class. |
| CityOrders.cpp | Crime / organised crime: what a family has stolen for it | The name reads as "food orders"; it is the family's stolen cars, vans and ornaments. Rename (`CityFamilyThefts.cpp`) or merge into CityFamilies.cpp; it sits with CityCarThefts. |
| CityLiving.cpp | Two topics | (a) City / streets: rents, safety, darkness, health, crime layers, who is passing (lines 47-130, 270-327); (b) Rooms now: counts, blinds, lights (lines 138-262), which goes with CityRoomAir.cpp, CityAiring.cpp and the windows. Split in two. |
| CityMeals.cpp | People / needs: where to eat, supper, breakfast, toilet before work | `IsAtStall` and `IsHoldingOn` (lines 404-418) are about work, not meals: they go with the work files. |
| CityFoodOrders.cpp | People / needs: food sent for, and the couriers' orders | One topic; pairs with CityDeliveries.cpp (the courier's side). |
| CityShopping.cpp | Shops: which are open, choosing one, where things are done in it | The `MayTake` and `DoAct` overrides belong in CityBehaviour.cpp (B-O10); `FindCompanion` goes with the meeting files; `FindLotNear` with places. |
| CityOutdoors.cpp | People / leisure: benches, strolls, play outside, outdoor spots | One topic. `FindOutdoorSpot` and `GetAnyNear` are helpers that Meals, Shopping, Children and Running use: a candidate for a places file. |
| CityRunning.cpp | People / movement: breath, jogging, haste | One topic; sits with the walkers' side (CityTogether, CityWaiting) more than with daily life. |
| CitySights.h/.cpp | Viewer / what to watch: sights and going round them | Not behaviour: with CityTally, PeopleShown, PersonCard (what is shown of the people). |


## Group C

| File | Topic | Note |
|---|---|---|
| CityDeliveries.cpp | Work rounds by vehicle: deliveries, bins, couriers' stops, constables' far beats | The far beat (`GetFarFromPolice`, `FindLeftVehicle`, `FindFarBeat`, 110 lines) is police work: with the beats. `GetMinuteOfAll` (12 files) and `GetAreaCell` (7 files) are general: to CityBehaviour.cpp or a time/places file. |
| CityHiring.cpp | Economy: new posts for the jobless | With CityMovingToWork: one topic, "Hiring". |
| CityMovingToWork.cpp | Economy: moving home for work | See above. |
| CityJobs.cpp | Crime: gangs' home robberies | The name says work. Rename `CityHomeRobberies.cpp` or `CityCrewJobs.cpp`; filter Crime/Gangs. |
| CityLeaving.cpp | People leaving and coming: what's handed on, names and looks for newcomers | `FindStation` and `FindOutside` are places, not leaving; `HasCome`/`NameDead`/`GetGiven` are names and looks (with PersonDescription). |
| CityPosts.cpp | Founding: sharing out work, night work | All `CCityFounding` and `SWorkWays`, none of `CCityBehaviour`: belongs under Founding, as `CityFoundingWork.cpp`. |
| CityVisitors.h/.cpp | Visitors by train (class) | Fine; two `CCityBehaviour` methods at the end. |
| OutsiderWork.h/.cpp | Outsiders' work: cradles, cranes, barges (class) | Not daily life: with what's shown/animated, or "Work". |
| CityGrief.cpp | Death: flowers, the wall of lights, mourners' places | With CityHurt and the dead. |
| CityFailing.cpp | Two topics: billboards and advertising (lines 44-146); businesses failing and taken over (148-433) | Split: `CityAdvertising.cpp` (or class `CCityBoards`) and `CityFailing.cpp`. Both filter Economy. |
| CityLosing.cpp | Lost things and lost property; `ShutOut` (door codes after parting, 177-207) | `ShutOut` to CityDoors.cpp. `FindWhereAbout` is general (whereabouts), used by others. |


---

# Members of CCityBehaviour read and written, by file


## Group A

"Base" is CPersonWorld's data through its accessors. Everything reads `muiTicks`/`muiNow`/`muiMinute`/`muiDay`/`muiSeed`.

- CityAppointments: writes `masNow[].sAppointment`, `mcStanding` (FindFree/Take), base ties and needs (SpendTime), base random.
  Reads base steps (`mpSteps`), posts and timetables (`IsDueAt`, `GetPost`), `mpOffers`, household money, `msParts.pcHomes`/`pcPaths`,
  shop offers (`FindOfferIn`, `MayTake`, `GetPrice`), ways (`GetDistance`), `masLifts` and `masFoodOrders` (only through `IsEnough`,
  which doesn't belong here).
  Own class: yes, the best candidate. `CCityAppointments` would own the meetings (A-O1) and its tuning; it needs a pointer to
  CCityBehaviour for about a dozen questions (home cell, distance, due at, liked, offer in shop, standing place, task of).
- CityInvites: writes `masNow[].sInvite`, base steps (through `Decide`, `Follow`), so also `mcWalkers`. Reads `mpTies`,
  `mpHouseholds`, `mcWalkers` (bJogs, IsAboard, IsWalking), `mcVisitors`, `sAppointment` (GetSeatSide), `sJam` (IsPastJam),
  `sTalk`, `mpOffers`, `msParts.pcHomes`.
  Own class: the invite array could move (small: five functions use it, plus CityChildren.cpp:97/221 and CityOutdoors.cpp:220), but
  half the file is the want dispatcher and family play, which aren't invites. Gain is small.
- CityMeetings: writes `masNow[].sMood`, `masNow[].sJam`, `masQuarrels`, `masPushed`, `mcWalkers` (GiveWay, SetBlockedFor,
  WalkBeside, WaitForOther, GoRound, Confront), `mcStanding` (Leave), base places (`SetPlace`), ties (`Resent`), fights
  (`StartFight`), steps (`Reconsider`, `Follow`). Reads the walkers' blocked and shove lists, base cases, `mpOffers`, `mpItems`,
  `msParts.pcWays`. Ruled a file, not a class (CleanupPlan, "Left on purpose").
- CityTalk: writes `masNow[].sTalk`, `mauiMay`, `mcWalkers` (SetStill, FaceWhat), base steps (`BreakIn`/`Begin` in StayFor), ties
  (SpendTime). Reads `sAppointment`, `sOnlooker`, `sJam`, `mcWalkers`, `mcVisitors`, `mcFights` (GetFeet), `mcStanding`, `mpTies`,
  `mpOffers`, `msParts.pcWays`/`pcHomes`/`pcThreads`. Ruled a file.
- CityTogether: writes `masNow[].sCompany`, `mauiMay`, `mcWalkers` (WalkBeside, LeaveSide, WaitForOther, SetPaceMost). Reads
  `mcWalkers`, `mpHouseholds`, `mpTies`, `msParts.pcWays`/`pcThreads`. Ruled a file.
- CityWaiting: writes `mauiCustomers`, base person (`uiSmoked`) and needs (`Meet`). Reads `mpSteps`, `mpOffers`, `mcWalkers`,
  `mcShown` (IsSmokingNow), `sMood.uiWaited`, `masBroken` (IsWorkBroken), posts. Ruled a file. `mauiCustomers` has exactly two
  users, both here (:59 and :85): it could be a ten-line `CCounterCustomers` by room, but that is all it would be.
- CityOnlookers: writes `masNow[].sOnlooker`, `sMood.uiFearUntil`, `mcTroubles` (Tell, DropOld, `uiWatching`), `mcWalkers`
  (SetStill, FaceWhat, GoAnotherWay, GoRound), `msParts.pcPaths` (SetTrouble: the paths are the simulation's, not the behaviour's).
  Reads `masQuarrels`, `sMood`, `mcFights`, `mcLayers`, `mcStanding`, `mpSteps`. Ruled a file.
- CityCalls: writes `mcStanding` (Take). Reads `msParts.pcHomes`/`pcWays`, posts, households. No data of its own: `FindCallBox`
  belongs to `CCityHomes` (D1); the rest is three small questions.
- CityCouples: writes posts (`GivePost`), ways learnt (`MeasureWay`, `FitNursery`). Reads `masLooks`, `muiSeed`,
  `msParts.pcHomes`, `mpHouseholds`. No data of its own.
- CityRegulars.cpp: `CCityRegulars` owns `masPairs`, `muiTidied`. The CCityBehaviour methods in the file write `mcRegulars`,
  `mcWalkers` (Doze, Wake), `mpTies`; read `mcWalkers`, `msParts.pcRoutes`.


## Group B

| File | Reads | Writes | A class of its own? |
|---|---|---|---|
| CityChildren.cpp | `mcDrives`, `mcVehicles`, `mcWalkers`, `masNow[].sInvite`, `masStolenCars` (FindStolenCar), `mauiOpen` (IsOpen), `msParts.pcHomes/pcWays/pcPaths`; base: households, creatures, `mpSteps`, `mpOffers` | `masNow[].sInvite`, `mcWalkers` (Stop), places (`SetPlace`, `mpSteps->sPlace` line 118), creature levels, household money | No: it has no data; it is rules over invites and drives. |
| CitySchools.cpp | `mauiPostSpots`, `msParts.pcWays`, `msParts.pcPaths` (and its measured state), posts, households | posts (`GivePost`, `sHours`) | No. |
| CityFamilies.cpp | `masFamilies`, `mcOwners`, `mauiOpen`, `mcStanding`, `mauiNamed` (GetNamed); base: gangs, posts, creatures | `masFamilies`, gangs' money and members, `mcMoney`, `mcOwners` (founding), households' things | Yes, with CityOrders.cpp: `CCityFamilies` owns `masFamilies`; points at the people. |
| CityOrders.cpp | `masFamilies`, `mcVehicles`, `mcDrives`, `masStolenCars` (by argument); base: `masStolen`, `mpItems`, households | `mcVehicles` (colour, owner, place by `Tow`), gangs' money, `mcMoney`, base `masStolen`, `mpItems` | Part of the families class. |
| CityLiving.cpp | `msParts.pcCity->mcRooms`, `pcHomes`, `pcTraffic`, `mcWalkers`, `masNow[].sMood`, `mcLayers`, `muiTicks` | `mauiUp`, `mauiPrivate`, `mauiWorking`, `masBlinds`, `mauiRoomOf`, `mcLayers`, `mcAir` (heat), dwellings' rent and price | Half of it: `CRoomsNow` (B-O1). The street half is calls on `mcLayers`. |
| CityMeals.cpp | `msParts.pcHomes/pcWays/pcPaths`, `mauiOpen` (IsOpen), `masFoodOrders` (IsWaitingIn); base: `mpOffers`, `mpItems`, `mpSteps` | nothing of the class (wants and the chooser only) | No. |
| CityFoodOrders.cpp | `masFoodOrders`, `mcVehicles`, `mcDrives`, `mcVisitors`, `msParts.pcHomes/pcWays`; base: posts, households | `masFoodOrders`, `mcMoney`, household money, creature levels | Yes: `CFoodOrders` owns `masFoodOrders` and needs no pointer (B-O2). |
| CityShopping.cpp | `mauiOpen`, `mauiOpenStill`, `msParts.pcHomes`, `pcCity->mcLayout/mcRooms`, `mcVisitors`, `masNow[].sAppointment`, `masNow[].sJam` (IsPastJam); base: `mpOffers`, `mpSteps`, posts | `mauiOpen`, `mauiOpenStill` (in `FindOpen` only) | A small one: `COpenShops` (B-O8); the rest is rules. |
| CityOutdoors.cpp | `msParts.pcHomes/pcPaths`, `mcStanding`, `mcWalkers`, `masNow[].sInvite`, `masNow[].sJam`; base: `mpOffers`, `mpSteps` | `mcWalkers` (SetJogs) | No. |
| CityRunning.cpp | `mcWalkers`, `masNow[].sAppointment`, `msParts.pcPaths`; base: posts, creatures | `mcWalkers` (SetHaste) | No. |
| CitySights.cpp | through public functions only: `GetWalkers`, `GetParts`, `GetSteps`, `GetPlace`, `GetNow` | nothing | Already apart from it. |


## Group C

| File | Reads | Writes | A class of its own? |
|---|---|---|---|
| CityDeliveries | `msParts` (homes, ways, paths, layout), `mcVehicles`, `mcDrives`, `mcWalkers`, `mauiOpen`, `mauiShelves`, `masFoodOrders`, `masStolenCars`; base: posts, persons, `mpSteps`, `mpHouseholds`, `mpItems` | `mauiBrought`, `mauiEmptied` (it alone), `mcStanding`, `masFoodOrders` (through `AddFoodOrder`, `TakeFoodOrder`), person's `uiAtPost` | Partly: `CRoundStops` owning `mauiBrought`/`mauiEmptied` (C-O7). The rest is "what somebody does", which needs the whole person. |
| CityHiring | `mcMoney` (books), `mcOwners`, `msParts.pcHomes`, `mauiPostSpots`, `mbFromHome`; base: posts, creatures | `mauiPostSpots`, `miRideMost`; base: posts (`AddPost`, `GivePost`) | Yes, with CityMovingToWork: `CCityHiring` owns nothing lasting (its four arrays live for one call) and needs `CCityBehaviour*`. A class would hold `auiJobless`, `asOpenings`, `aiCorporations`, `auiHomes` as members, in place of four arguments to seven functions. |
| CityMovingToWork | base: households, dwellings, posts, `mpSteps`, `mpOffers`; `msParts.pcPaths` | base: moves (`AddMove`, `MoveTo`), posts; the paths' measure | See CityHiring. |
| CityJobs | `masProtected`, `masFamilies`, `msParts`; base: gangs, crew jobs, households, items | `mcStanding`; base: reports | No: it's the city's half of the base class's jobs. With the gangs' files. |
| CityLeaving | `mcMoney`, `mcDrives`, `msParts` | `masNow` (appointment, invite, all), `mcCodes`, `mcOwners`, `mcVehicles`, `mauiBeds`, `mauiGiven`, `mauiNamed`, `masLooks`; base: items, person, place | No: it clears a person out of every part. If parts become classes each wants `Forget(uiWho)`, and `HasLeft` calls them one by one. |
| CityPosts | none of `CCityBehaviour`'s own but `mauiPostSpots` (through `AddPostIn`) | base: posts, ties | It's `CCityFounding` already. |
| CityVisitors | `CCityVisitors`: `masVisitors` (own); of the people: `muiMinute`, day, seed, walkers, standing, steps, items | of the people: creatures' levels and home, household's money, items, place, steps | It is one. See C-O3. |
| OutsiderWork | own `masWork` | own | It is one; owns all it has. |
| CityGrief | `mcThings` (walls), `mcCodes`, `msParts`, `muiDay` | `mcStanding` | No: five small answers to the base class. |
| CityFailing | `masBoards`, `mcOwners`, `mcMoney`, grid; base: posts, households | `masBoards` (it alone), `mcMoney`'s books, `mcOwners`; base: posts, household money | Boards: yes (C-O8). Failing: it's `CCityMoney`'s and `CCityOwners`' business done from outside; could be methods of a merged owner/books class (C-O2). |
| CityLosing | `mcWalkers`, `mauiLostProperty`, `msParts`; base: items, ties | `mcStanding`, `mcCodes`; base: items (holders) | No. |


---

# Ownership, one line a class


## Group A

- CCityRegulars: owns `masPairs` (pairs of people's numbers with days) and `muiTidied`; points at nothing; saved with the people;
  must be told when a number changes hands (it isn't: A-P2).
- SPersonNow (struct, one a person in `CCityBehaviour::masNow`): owns mood, jam, company, onlooker, talk, invite, appointment by
  value; names other people and troubles by number only; never saved; wiped in `InitUnsaved` and `HasGone`.
- SAppointment: a copy per person of a pair's facts (A-O1). SCityQuarrel: by value in `masQuarrels` and, with another meaning,
  `masPushed` (A-O4).


## Group B

- `CCitySights`: owns `masSeen` (what was shown in the last hour); is handed the people on each `Next`; owned by the
  viewer's `CCityWindow` (`mcSights`) and by a test; nothing must outlive it.
- `SCitySight`: a value, copied out; `uiWho` and `uiWhere` are numbers good only until people or rooms change.
- `SSightSeen`: a value in `masSeen`.
- `SSightKind`, `SSightCount` (CitySights.cpp): a constant table's row; a scratch count that lives for one call.
- `SFoodOrder` (CityBehaviour.h): a value in `masFoodOrders`; names a person, a shop and a courier by number; dropped within
  a minute of any of them going.
- `SFamily` (CityGangs.h): a value in `masFamilies`, never removed; names areas, people and a gang by number; `uiDoctor` and
  `auiOfficers` are mended each day by `PayHelpers` when whoever they name has gone.
- `SRoomBlinds`: a value in `masBlinds`, by room.


## Group C

- `CCityVisitors`: owns `masVisitors`; points at `CCityBehaviour` (which holds it by value, so outlives it) and `CCityRides` (may be NULL; the simulation's, must outlive the people). Set by `Make`, not `Init`.
- `SCityVisitor`: plain record, saved as it is in memory; `uiWho` is its key, and its place in the array is `uiWho` less the first's.
- `COutsiderWork`: owns `masWork`; keeps no pointer (the grid is only `Make`'s argument).
- `SOutsiderWork`, `SOutsiderHours`: plain; `gasHours` is the file's table.
- `SWorkWays` (CityFounding.h; methods in CityPosts.cpp): owns five arrays; lives for one `ShareOutWork`.
- `SOpening`, `SPlaceToWork`, `SBoard`: plain records; `SOpening`s live in `PassHiring`'s local array for one call, `SBoard`s in `masBoards`.

