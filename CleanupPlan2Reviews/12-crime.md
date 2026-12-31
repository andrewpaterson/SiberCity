# Part 12: crime, fights, gangs and the law

Read whole: CityBankJobs, CityBreaking, CityBurglaries, CityCarThefts, CityCrimes, CityFeuds, CityFights (.h/.cpp),
CityGangs (.h/.cpp), CityHurt, CityLaw, CityPrison, CityProtection, CityShopThefts, CityTrouble, CityTroubles
(.h/.cpp), CityWeapons, CityWindowThefts, and CityBehaviour.h. Opened to check: PersonWorld.h, PersonCrime.cpp,
PersonJobs.cpp, PersonFeuds.cpp, PersonGangs.cpp, CityLayers, CityJobs.cpp (FindCrew), CityDrives.cpp, FootPaths.cpp,
CityBehaviour.cpp (Init, Class, Free, Save, Load, Tick), BaseLib's ArrayTemplate.h.

Nothing was built or run. Paths are relative to `SiberCity/Libraries/SiberCityLib`.

Two things about the part itself:

- `CityGangs.h` is not a class. It holds three structs (`SGangName`, `SFamily`, `SProtected`) and a table. All the
  gang code is methods of `CCityBehaviour` and of `CCityFounding`.
- `CityBreaking.cpp` and `CityHurt.cpp` are not crime. The first is televisions and machines that break and are
  mended; the second is people badly hurt, ambulances and falls.

What I checked and found clean: every collection of the part (`masStolenCars`, `masFamilies`, `masProtected`,
`masShotMarks`, `masShotsFired`, `masFalls`, `masBroken`, `mcFights`, `mcTroubles`) has its Init in
`CCityBehaviour::Init` and its Kill in `Free` (CityBehaviour.cpp:125-159, 283-319). No pointer into one of them is
kept across an Add of the same array. Every `%` and `/` by a count is guarded. `SCityFight`, `SLift` (FetchHurt),
`SStolenCar`, `SShotMark`, `SShotFired`, `SFall` and `SBrokenThing` have every field set where they're made.
`CFootPaths::MarkTrouble` counts, so two troubles on one cell unmark rightly.

---

## 1. Real problems

**1.1 Several people can be run over in the one minute that's meant for one.** CityCarThefts.cpp:535-547

```
if ((uiTraffic == CITY_NONE) || !IsDrivingAway(psCar->uiBy) || (HashMix32((uint32)psCar->uiVehicle * 0x10000 + GetMinuteOfAll()) % RUN_OVER_ONE_IN != 0))
...
for (uiWalking = 0; ...; uiWalking++) { ... && CanGoDown(uiWho) && GoDown(uiWho, HB_Vehicle)) { break; }
```

`PassGetaways` runs every tick (CityBehaviour.cpp:937). The chance is drawn from the minute, so in a chosen minute
it's true on every tick of it, and each tick puts down one more walker within `RUN_OVER_NEAR`. `RUN_OVER_ONE_IN`'s
comment says "Minutes of a chase in which somebody is". Do it only on the minute's first tick
(`GetTicksInMinute() == 0`), or remember in the `SStolenCar` that somebody was. Likely. Changes the simulation
(fewer run over in a chase through a busy street).

**1.2 A bank job's car with nowhere to wait is taken as "no place known" and goes to the family's workshop.**
CityBankJobs.cpp:223, CityCarThefts.cpp:238-242

```
if (StartCarTo(&sCrime, mcVehicles.FindPlaceFor(psJob->uiCar, ..., BANK_CAR_WAITS, false)) == WI_None)
...
if (uiTo == BEHAVIOUR_NONE)
{
	uiTo = FindWorkshopPlace(psCrime->uiWho, psCrime->uiWhat);
	sCar.uiGang = (uiTo != BEHAVIOUR_NONE) ? GetGangOf(psCrime->uiWho) : (uint16)GANG_NONE;
}
```

`FindPlaceFor` gives `BEHAVIOUR_NONE` when the parking by the bank has filled since `FindJobCar` looked.
`StartCarTo` reads that value as "to a workshop, or anywhere". The driver then drives off to the workshop or on a
joy ride, the car is marked as the gang's (and later sold by `SellPainted`), and the crew's getaway place
(`FindForGetaway`, `psCar->uiTo`) is there. `StartJobCar` should test the place itself and set
`psJob->uiCar = BEHAVIOUR_NONE` when there's none, which is what it already does when the car won't start. Likely.
Changes (rare case only).

**1.3 `GetCarTakenBy` can name a car that has no stolen record, and two callers follow the record without a test.**
CityCarThefts.cpp:90-91, CityTrouble.cpp:299, CityDrives.cpp:476-478

```
return ((psCrime != NULL) && (psCrime->uiKind == CRM_CarTheft) && (psCrime->uiState == CRS_At)) ? psCrime->uiWhat : (uint16)BEHAVIOUR_NONE;
...
psAt->sPlace = GetStreetPlace(mcDrives.GetWays()->GetFoot(FindStolenCar(GetCarTakenBy(uiThem))->uiTo)->sCell);
```

The record is made in `StartCar` just before the crime becomes `CRS_At`, so it's normally there. But
`PassStolenCars` removes records on its own terms (the owner's gone, line 287; sold, 308; towed, 323) and doesn't
look at the crime. The job branch is safe: `GetJobCarOf` tests `FindStolenCar(...) == NULL`. `FindStolenAt`
(line 483) also tests. Make `GetCarTakenBy` return `BEHAVIOUR_NONE` when there's no record, so the rule is in one
place. Unsure that it happens (I didn't find how long `CRS_At` lasts against the record's states). Keeps.

**1.4 A watched fight takes the second fighter's place as the place of both.** CityTrouble.cpp:160-180

```
for (i = 0; i < 2; i++)
{
	sPlace = mcWalkers.IsWalking(auiWhos[i]) ? mcWalkers.GetPlace(auiWhos[i]) : GetPlace(auiWhos[i]);
	...
}
...
mcFights.Add(psFight->uiWho, psFight->uiOther, psFight->uiBegan, sPlace, sFeet, sOther);
```

`sPlace` is what the loop left: the other's. `IsWithin` tests the same storey and the same street door, not the
same room. `CCityFights::CanBeAt` lets them stand only in the room of `sPlace`, and `CanGetTo` lets the first walk
"once they're out of anything that they're up against now", so from the next room that's through the wall. If it's
meant, name the variable `sTheirs` and say so; otherwise require the same room in `WatchFight`. Unsure (it needs a
fight between two in adjoining rooms). Don't know whether it changes anything seen.

**1.5 A thief who's left the city stays in `SStolenCar::uiBy`.** CityCarThefts.cpp:286, 535

`masStolenCars` is touched nowhere outside CityCarThefts.cpp and CityBankJobs.cpp, so nothing clears `uiBy` when
that person dies or leaves and the number is given to a newcomer. `FindCaseOf(psCar->uiBy, CS_Caught)` and
`IsDrivingAway(psCar->uiBy)` then ask about somebody else. Clear it in `HasGone` (set `uiBy` to `BEHAVIOUR_NONE`
and test for that). Unsure that it matters: the record must outlive the thief by days. Keeps, nearly always.

**1.6 Comments that say a minute where the code keeps a second.** CityBehaviour.h:444, CityWeapons.cpp:464, 473

`masShotsFired` is "of the last minute" and `FindShotBy` says "in this last minute". `PassShotsFired` drops a shot
after `SIMULATION_TICKS_IN_SECOND` ticks, every tick. Mend the comments. Sure. Keeps.

**1.7 `SCityFight::sPlace` is said to move and doesn't.** CityFights.h:70

"The last that they were at which isn't in the road." It's set once in `Add` and never again (`PassFightsSeen`
moves the two people's places, not this). Either the comment's wrong or the update's missing; as `CanBeAt` uses it
only for the room, the comment is what to change: "Where it began". Sure. Keeps.

---

## 2. Classes, data structures and ownership

**2.1 A gang's "colour" is three things, and `CCityLayers` calls it a gang.** CityLayers.h:79-81, PersonWorld.h:788

```
uint8		GetGang(SInt32Vec2 sCell);
void		SetGang(SInt32Vec2 sCell, uint8 uiGang);
void		FindSquaresOf(uint8 uiGang, CArrayTemplate<SInt32Vec2>* pasDest);
```

`SGang::uiColour` is the index into `gasGangNames` (name and colour) and also the value that's stored in the
street layer. Every caller passes `GetGang(uiGang)->uiColour` to parameters named `uiGang`, both `uint8`, and
`CCityBehaviour::GetGangAt` exists to turn the layer's value back into a gang (CityGangs.cpp:214). Passing a gang's
number by mistake compiles. Rename the layer's three functions and their parameter (`GetStreetsOf`, `uiColour`), or
give the layer value a small type (`struct SGangColour { uint8 ui; }`). Sure. Keeps.

**2.2 A family's gang has no colour, and the street functions don't all know it.** CityFamilies.cpp:427,
CityFeuds.cpp:116-117

```
sFamily.uiGang = mpcPeople->AddGang(GK_Family, GANG_NONE, FAMILY_PEOPLE, ...);
...
mcLayers.FindSquaresOf(GetGang(uiGang)->uiColour, &asMine);
```

`FindSquaresOf(GANG_NONE)` returns every square that's nobody's. `GetStreetsApart`, `GangWon`, `DriveOut` and
`PassFate` would all go wrong for a family's gang. They're safe today only because `CPersonWorld::IsRivals` is
false for `GK_Family` and every path in goes through it or through heat that only rivals have. `GetFarFromGang`,
`FindCorner`, `AppendGangName` and `IsOutWithGang` each test `GK_Family` first by hand. Put the rule in one place:
`FindSquaresOf` returns none for `GANG_NONE` (a separate function for "nobody's squares" if one's wanted). Sure
that it's fragile; no fault today. Keeps.

**2.3 `SGang::uiFrom` is a slum's block for a free gang and a family's index for the others.** PersonWorld.h:786;
CityFeuds.cpp:425, 449, 504; CityGangs.cpp:124, 156, 202, 354, 358

```
psGang->uiPays = (uint8)(GetGang(uiWorst)->uiFrom + 1);        //a family
... (GetSlumOf(uiWho) != psGang->uiFrom) ...                   //a block
CountGangsOf(GK_Free, ui) ... CountGangsOf(GK_Owned, GetGang(uiWorst)->uiFrom)
```

The comment says only "The town's number for where it's from". The field is ProceduralLib's, so the least change
is two accessors in `CCityBehaviour` (`GetSlumOfGang`, `GetFamilyOfGang`; `FindFamilyOfGang` is the second
already) and no direct reads elsewhere. Sure. Keeps.

**2.4 The gangs' streets are worked out in three classes from one array.** CityFeuds.cpp:105-196, 368-383;
CityGangs.cpp:144-167, 413-581

What the code does with `CCityLayers::mauiGangs`: count a gang's squares (`PassFate` 380-383 and `GangWon` 159-161
fill an array only to take its size); the nearest two squares of two gangs (`GetStreetsApart`); the free square
beside a gang's that's nearest to a point (`GangWon` 172-194 and `CCityFounding::AddStreetsAround` 556-578, the
same loop twice, one with `+ LAYER_CELLS / 2` and one without); the nearest of a gang's squares to a home
(`GetFarFromGang`). None of it needs a person. It belongs in `CCityLayers` (or a small `CGangStreets` that
`CCityLayers` owns): `CountSquaresOf`, `GetSquaresApart`, `FindFreeBeside`, `GetFarFrom`. `CCityBehaviour` and
`CCityFounding` then say which gang, and the layer says where. Sure. Keeps (take care that the half-square offset
of the two copies gives the same squares).

**2.5 What would be a class of its own, by the data that only one file writes.** (The question asked.)

| Collection | Written only in | Would become | Needs from outside |
|---|---|---|---|
| `masShotMarks`, `masShotsFired` | CityWeapons.cpp:358-497 | `CCityShots` | the grid (`HasSolid`, `GetPatternKind`), the day and tick |
| `masFalls` | CityHurt.cpp:112-170 | part of `CPeopleShown` (it's only for drawing) | the hurt list, `mcShown` |
| `masProtected` | CityProtection.cpp | `CShopProtection` (or in a `CCityGangs` with 2.4 and `masFamilies`) | owners, money, `mcThings` counters, families |
| `masBroken` | CityBreaking.cpp | `CBrokenThings` | `mcThings`, items, households, money |
| `masStolenCars` | CityCarThefts.cpp, CityBankJobs.cpp:358 | `CStolenCars` | vehicles, drives, traffic, cases, crimes |

`CCityShots` is the cleanest: `GetChest`, `FollowShot`, `IsShotClear`, `LeaveMarks`, `AddShotMark`,
`PassShotMarks`, `Fired`, `PassShotsFired`, `FindShotBy` and the four Num/Get use nothing of a person but a place.
`CBrokenThings` and `CStolenCars` would each need `CCityBehaviour*` (as `CCityDrives` and `CBusCrews` have), since
half their methods ask about people. `masFalls` is read only by the drawing: it would sit better in
`CPeopleShown`, which already has `FindLying`.

The files with no data of their own (CityCrimes, CityShopThefts, CityBurglaries, CityWindowThefts, CityLaw,
CityPrison, CityTrouble) only read `CCityBehaviour` and write through others' methods: they stay files.

**2.6 Should the fight and trouble methods of `CCityBehaviour` move into `CCityFights` and `CCityTroubles`? No.**

- `CCityFights` is the two figures' steps and nothing else: it knows ways, paths, traffic and standing, and no
  person. `MayFight`, `WatchFight` and `PassFightsSeen` (CityTrouble.cpp:124-230) are the join to the people: they
  need the walkers, the steps, `SetPlace` and `CPersonWorld`'s fights. Moving them in would give `CCityFights` a
  `CCityBehaviour*` and lose what's good about it. What should move in: the last loop of `PassFightsSeen`
  (215-229) asks each fighter whether they're in the road and where their place is; a
  `CCityFights::GetPlaceOf(SCityFighter*, SPlace*)` that returns false in the road would keep `WALK_UNITS` and the
  storey inside the class. `CCityBehaviour::GetFeet` (CityOnlookers.cpp:185-189) reaches in the same way.
- `CCityTroubles`' `CCityBehaviour` side is in CityOnlookers.cpp, and CleanupPlan.txt rules that trouble and
  onlookers stay files. Not raised.
- There's no `CCityGangs` to move into. 2.4 and 2.5 say what one would hold.

**2.7 `SBrokenThing` is two things told apart by a sentinel.** CityBehaviour.h:329-337

A home's item (`uiItem`, `uiHousehold`) or a works' machine (`uiMachine`); `uiItem == ITEM_NONE` is tested in
eleven functions of CityBreaking.cpp (151, 188, 268, 281, 298, 316, 356, 386, 516, 561, 595). Give the struct
`bool IsMachine(void) const`, at least. Two arrays would be cleaner but `PassBreaking` treats them alike. Sure.
Keeps.

**2.8 `SCityFight::iWaited` counts two things.** CityFights.h:75, CityFights.cpp:390-394, 561

"Ticks that they've been at the kerb", and before that the ticks that one's been running up to the other
(`ComeTogether`, against `FIGHT_COMES_MOST`). It's set back to 0 between the two, so it works. Say both in the
comment, or use `iTicks` counting up from a negative number for the first. Sure. Keeps.

**2.9 `FindKeeper` takes a whole `SCrime` to read one field, so callers make false crimes.**
CityShopThefts.cpp:109-111, 174-186; CityProtection.cpp:189-190

```
sShop.Init(CRM_ShopTheft);
sShop.uiWhat = uiShop;
if ((uiBy != BEHAVIOUR_NONE) && (FindKeeper(&sShop, &bGuard) != BEHAVIOUR_NONE))
```

`FindProtection` does the same with `psDest`, and also parks the best shop in `psDest->uiAgainst` until the end
(195, 204-205). The virtual's signature is ProceduralLib's; add `FindKeeperOf(uint16 uiShop, bool* pbGuard)` that
the virtual calls, and a local `uiBestShop` in `FindProtection`. Sure. Keeps.

**2.10 Indexes worked out from pointers.** CityHurt.cpp:199, CityCarThefts.cpp:466, CityBreaking.cpp:415 (and
CityLifts.cpp:652)

```
masLifts.RemoveAt((size)(psLift - masLifts.Get(0)));
EndBroken((size)(psBroken - masBroken.GetData()));
```

`CArrayTemplate` has `GetIndex(M*)` (BaseLib/ArrayTemplate.h:56). Call it. Sure. Keeps.

**2.11 `SStolenCar::uiGang` is a `uint16` that holds a `uint8` gang or `GANG_NONE` (0xff).**
CityPeopleFormat.h:152, CityCarThefts.cpp:237, 241

Every other `uint16` "none" in the struct is `BEHAVIOUR_NONE` (0xffff). It's right as written, and in the file
format, so only a comment: "A gang's number in the low byte". Sure. Keeps.

**2.12 Methods of `CCityFounding` in `CCityBehaviour`'s files.** CityGangs.cpp:332-581 (seven), CityFeuds.cpp:643

Half of CityGangs.cpp is founding. See 5.

---

## 3. Duplication

**3.1 "The best of some people who can get to a place" is written five times.** CityFeuds.cpp:235-260
(`FindAvenger`), CityProtection.cpp:135-158 (`FindFromGang`), CityShopThefts.cpp:143-166 (`FindShopThief`),
CityCrimes.cpp:158-195 (`FindMugger`), CityJobs.cpp:59-100 (`FindCrew`)

Each: for every candidate, cells from `GetWhereabouts` to the place, a most that they come from, a score of
weapon or proneness less the distance, and `GetDistance(...) <=` minutes walked as the last, dear test. The
filter line is the same to the letter in two:

```
if ((GetGangOf(uiWho) != uiGang) || (uiWho == uiNot) || !IsFreeForCrime(uiWho) || IsOutOfReach(uiWho) || IsShutIn(uiWho))
```

One function with a small struct of terms (`iComesMost`, `iWalksMost`, what the score's made of, the gang or the
list of the prone) and the five become calls. The analyser's NearDuplicate note (CityProtection.cpp:135 against
CityShopThefts.cpp:143) is true and is part of this. Sure. Keeps if the tie-breaks are kept (`>` against `<`).

**3.2 `GetWhereabouts` exists and three places write it out.** CityCrimes.cpp:181, CityProtection.cpp:150,
CityShopThefts.cpp:157

```
mcWalkers.IsWalking(uiBy) ? GetWalkCell(mcWalkers.Get(uiBy)->sPlace) : GetPlaceCell(GetPlace(uiBy))
```

The analyser's three HelperBypassed notes are true. `GetWhereabouts` itself is defined in CityFeuds.cpp:70, which
is the wrong file for a helper that crimes, jobs and protection all use: move it beside `GetFeet`. Sure. Keeps.

**3.3 "May they stop where they are" twice, one the other's negation.** CityTrouble.cpp:133, CityWeapons.cpp:536

```
if (mcWalkers.IsWalking(uiWho) && (((psWalker->uiLeg != WK_Hidden) && !mcWalkers.IsOnFoot(psWalker)) || (psWalker->uiLeg == WK_Over) || mcWalkers.IsCrossing(uiWho) || mcWalkers.IsInRoad(uiWho) || mcWalkers.IsOnStair(uiWho)))
return !mcWalkers.IsWalking(uiWho) || (((psWalker->uiLeg == WK_Hidden) || mcWalkers.IsOnFoot(psWalker)) && (psWalker->uiLeg != WK_Over) && !mcWalkers.IsCrossing(uiWho) && !mcWalkers.IsInRoad(uiWho) && !mcWalkers.IsOnStair(uiWho));
```

A `CCityWalkers::CanStopHere(uiWho)`. The analyser pairs `MayFight` with `FindWhereAbout` (CityLosing.cpp:34),
which I didn't read; the pair above is exact. Sure. Keeps.

**3.4 "Is there a crime of this kind at this thing already" four times.** CityCarThefts.cpp:111-117,
CityBurglaries.cpp:215-221, CityShopThefts.cpp:70-76, CityProtection.cpp:238-241

A `FindCrimeAt(uiKind, uiWhat)` beside `FindCrimeBy`. (The burglary one is "any kind but car theft"; the
protection one is by gang.) Sure. Keeps.

**3.5 "Held in a cell by a caught case" twice.** CityTrouble.cpp:262-265, CityPrison.cpp:82-88

```
bTaken = bTaken || ((GetCase(uiCase)->uiState == CS_Caught) && GetCase(uiCase)->sPlace.Is(sPlace));
```

`FindCell` should call a helper that `IsBunkTaken` also calls. Sure. Keeps.

**3.6 The dress of work that needs no weapon, three times, one different.** CityWeapons.cpp:129, 175;
PersonGangs.cpp:108-111; CityPaying.cpp:187

```
IsDressOfLaw(uiDress) || (uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic) || (uiDress == PDR_Warder)
```

`IsNeededWork` in PersonGangs.cpp is this exactly, but `static`. `CCityBehaviour::IsPostUnarmed` is the same
without the warder. The analyser's two RepeatedValueSet warnings (CityWeapons.cpp:128, 174) are true. Make
`IsNeededWork` public beside the dress enum and call it twice in CityWeapons.cpp; ask whether `IsPostUnarmed`
leaves the warder out on purpose. Sure. Keeps.

**3.7 The states of somebody who's down.** CityHurt.cpp:145, PeopleShown.cpp:293, 921

`HS_Down`, `HS_Kept`, `HS_Dead`. The analyser's warning is true. A function beside `EHurtState`.
`IsAnyHurtWaiting` (CityHurt.cpp:326) says nearly the same with `uiState <= HS_Kept`, by the enum's order. Sure.
Keeps.

**3.8 The four finders of a crime share a frame.** CityCrimes.cpp:96-130, CityShopThefts.cpp:87-121,
CityBurglaries.cpp:59-101, CityCarThefts.cpp:128-174

Init and fill `auiProne`; for each candidate a score of chance less how safe it is; skip if not better; find who
does it; keep; Kill. The analyser's RepeatedExpression note (CityBurglaries.cpp:74) is the first two lines of it.
Worth one helper only with 3.1 done: then each finder is a loop of a dozen lines. Likely. Keeps.

**3.9 Smaller.**

- CityFights.cpp:216-257 and 265-308: `FindMeeting` and `FindWayRound` walk the same grid about the half-way
  point. The analyser's NearDuplicate is true but the bodies differ in what they test; I'd leave it.
- CityFights.cpp:695: `(uiFacing == CS_East) || (uiFacing == CS_West)` is `IsAlongX` (CitySides.h:34). True.
- CityFeuds.cpp:178-179 and CityGangs.cpp:562-563: the four neighbours written with `iSide == 0 ? ... `, where
  `GetSideStep` gives them. Goes with 2.4.
- CityBurglaries.cpp:146-169: `HasOwnDoor`'s loop down and loop up are the same body.
- CityBurglaries.cpp:140, 153, 165, 238: `msParts.pcWays->GetRoomWay(GetHome(uiUnit)->uiFirstRoom)->uiDoor`, the
  street door of a unit, four times. A `GetDoorOfUnit`.
- CityBurglaries.cpp:412, 420: the same return twice in `HasBrokenIn`.
- CityWindowThefts.cpp:58-70 and 168-176: "every window of a unit" walked two ways (by room; by one range over
  all its rooms).
- CityShopThefts.cpp:54, 58 and CityWeapons.cpp:229: `*mauiShelves.Get(uiShop)` for `GetShelf(uiShop)`. True,
  trifling.
- CityFights.cpp:117 against PersonFights.cpp:59 (`FindOf` / `FindFightOf`): false. Two structs in two libraries.
- CityCarThefts.cpp:386 against CityLifts.cpp:206 (`IsCrewOut` / `IsTaxiInUse`): true in shape ("for each shift's
  post, who has it, and a test of them"). A `COwnedVehicles` helper that gives the crew of a vehicle would serve
  both and CityFoodOrders.cpp:224.

---

## 4. Reuse and elegance

**4.1 `FindBurglary` reckons every home's worth before the cheap tests.** CityBurglaries.cpp:78-79

```
iScore = GetWorthBurgling(uiArea) + (int32)(HashMix32(...) % BURGLE_LUCK);
if ((iScore <= iBest) || !(bShops ? IsShopToBurgle(uiArea) : IsHomeToBurgle(uiArea)))
```

`GetWorthBurgling` calls `HasOwnDoor` (a walk over the lot's units) and `FindWindowInto` (for each open window, a
`FindWindowClimb`), for every dwelling in the city. `IsHomeToBurgle` throws most out (somebody's in). Test that
first. Neither has side effects, so the result's the same. Likely worth it. Keeps.

**4.2 `StartCarTo`'s `uiTo == BEHAVIOUR_NONE` means "choose for me".** CityCarThefts.cpp:227-243

The cause of 1.2. Two functions: `StartCar` chooses the place and calls `StartCarTo`, which only takes a real one.
Sure. Keeps (with 1.2 mended).

**4.3 `PassStolenCars` is four states in one chain of `else if`, with two unrelated jobs at its head.**
CityCarThefts.cpp:264-326

`BringOrnaments()` (at 04:00) and `ClearRoads()` (hourly) are called from it and have nothing to do with stolen
cars. Call them from where the minute's other passes are (CityBehaviour.cpp:869). A `PassStolenCar(size ui)` per
record with a `switch` on `uiState` would read as the comment above it does. Sure. Keeps.

**4.4 `CCityFights::GetApart` is a table of sixteen directions.** CityFights.cpp:716-725

Used by this class only. If another part wants directions finer than the four sides (shots, onlookers), it's the
one to share. Nothing to do now.

**4.5 `MakeWindowsSafe` finds the open window again after each one it shuts.** CityWindowThefts.cpp:146-149

```
for (; uiWindow != CITY_WINDOW_NONE; uiWindow = FindWindowInto(uiUnit, NULL))
```

Each call is a walk of the rooms and a climb search. With bars just put on, `FindWindowInto` passes over the
barred ones, so those stay open: only the first is shut. If that's meant ("they shut it") say so; if all are to be
shut, walk the unit's windows once. Unsure which is meant. Don't know.

**4.6 `GangWon`'s loop header tests what doesn't change.** CityFeuds.cpp:174

```
for (ui = 0; (ui < asSquares.NumElements()) && (asSquares.NumElements() < STREETS_FULL); ui++)
```

The second test is a guard for the whole loop. An `if` before it. Sure. Keeps.

**4.7 `RaiseGang` walks a block by its own corner, not by the layer's squares.** CityFeuds.cpp:555-557

`sCell` goes from the rectangle's left and top in steps of `LAYER_CELLS`, so it isn't on the layer's grid and can
name the same square twice or miss the last column. It still takes twelve squares. With 2.4 it would ask the layer
for the squares in a rectangle. Likely. Changes which squares a new gang gets, slightly.

**4.8 Analyser's include notes.** CityBurglaries.cpp:29 (`ShopTables.h`): true, no `SV_` or shop table is named.
CityPrison.cpp:28 (`CityMaker.h`): true, only `msParts.pcHomes` is used. CityLaw.cpp:30 (`CityRooms.h`): likely
true. CityGangs.cpp:27, 31 (`IntegerHelper.h`, `TableRows.h`): `Greater` and `Lesser` are used; I can't say from
reading where they come from, so unsure; `TableRows.h` is likely true (no `NUM_ROWS`).

---

## 5. Where files belong

All of the part is in the one filter `Source\Simulation` today.

| File | Topic | Filter I'd give it |
|---|---|---|
| CityCrimes.cpp | which crime, who's robbed in the street, who'd do it | Crime |
| CityShopThefts.cpp | shop theft, the keeper, the fence | Crime |
| CityBurglaries.cpp | burglary by the door; making safe after | Crime |
| CityWindowThefts.cpp | burglary by a window; bars | Crime |
| CityCarThefts.cpp | stolen cars and what becomes of them | Crime |
| CityBankJobs.cpp | a gang's bank robbery | Crime (with CityJobs.cpp) |
| CityGangs.h | `SFamily`, `SProtected`, gang names | Gangs |
| CityGangs.cpp | who may join, where a gang stands; **and** founding | Gangs |
| CityFeuds.cpp | streets won, revenge, the free gangs' fates | Gangs |
| CityProtection.cpp | protection money | Gangs |
| CityLaw.cpp | detectives, where the law's kept, bought officers | Law |
| CityPrison.cpp | the prison's bunks, yard and booths | Law |
| CityFights.h/.cpp | `CCityFights`: the two figures of a watched fight | Fights and trouble |
| CityTroubles.h/.cpp | `CCityTroubles`: what's going on and who sees it | Fights and trouble (with CityOnlookers.cpp) |
| CityTrouble.cpp | five topics, see below | split |
| CityWeapons.cpp | two topics, see below | split |
| CityHurt.cpp | the badly hurt, ambulances, falls | Health (with CityLifts.cpp and the medics), not crime |
| CityBreaking.cpp | things that break and are mended | Homes and things (with HomeThings, CityBelongings), not crime |

Files that hold more than one topic:

- **CityTrouble.cpp** (its name differs from CityTroubles.cpp by one letter, and it isn't about `CCityTroubles`):
  `IsWithin` (a general test of nearness); `FindVictim`, `FindWitness` (crime: to CityCrimes.cpp); `MayFight`,
  `WatchFight`, `PassFightsSeen` (the people's side of `CCityFights`: a new CityFightsSeen.cpp, or the end of
  CityFights.cpp); `FindCell` (the police's cells: to CityLaw.cpp or CityPrison.cpp, see 3.5); `FindBesideThem`,
  `FindNextTo` (standing by somebody: with `FindBeside` of CityHurt.cpp:484 and `GetBesideFar`, in one file about
  standing). Nothing would be left.
- **CityWeapons.cpp**: who has a weapon, who'd buy one, what shops stock (lines 51-273: stays CityWeapons.cpp);
  shots, their marks and who's fired (281-511: CityShots.cpp, and `CCityShots` by 2.5); `MayTakeFright`,
  `IsWithChild`, `GetBackFrom` (519-568: fright goes with the fights file, `GetBackFrom` with the law).
- **CityGangs.cpp**: lines 332-581 are `CCityFounding`'s (`AddGangs`, `AddGang`, `FillGangs`, `AddStreets`,
  `AddSlumStreets`, `FindShopStreets`, `AddStreetsAround`), and CityFeuds.cpp:643 is `CCityFounding::AddGrudges`.
  Together they're a CityFoundingGangs.cpp, in whatever filter `CCityFounding` has.
- **CityHurt.cpp**: `IsOutOfReach` (88) is used by every crime file and isn't about being hurt: beside
  `GetWhereabouts`. `IsNightMedics` and `IsMedicsPost` (248-266) are about posts.
- **CityFeuds.cpp**: `GetWhereabouts` (70), see 3.2. `FindFamilyOfGang` (449) goes with CityFamilies.cpp.
- **CityProtection.cpp**: `SProtected::Init` is the only method of a struct from CityGangs.h that's defined here;
  fine if `SProtected` moves to a header of protection's own.

Two files that are really one: none. CityBurglaries.cpp and CityWindowThefts.cpp are close, and are better apart.

---

## Analyser notes looked at

| Note | Verdict |
|---|---|
| CityHurt.cpp:145 RepeatedValueSet | true (3.7) |
| CityWeapons.cpp:128, 174 RepeatedValueSet | true (3.6) |
| CityCrimes.cpp:181, CityProtection.cpp:150, CityShopThefts.cpp:157 HelperBypassed (`GetWhereabouts`) | true (3.2) |
| CityShopThefts.cpp:54 (twice), CityWeapons.cpp:229 HelperBypassed (`GetShelf`) | true, trifling |
| CityFights.cpp:695 HelperBypassed (`IsAlongX`) | true |
| CityProtection.cpp:135 / CityShopThefts.cpp:143 NearDuplicate | true (3.1) |
| CityFights.cpp:216 / 265 NearDuplicate | true in shape; leave |
| CityFights.cpp:117 NearDuplicate with PersonFights.cpp:59 | false |
| CityCarThefts.cpp:386 NearDuplicate, 394 RepeatedExpression | true in shape (3.9) |
| CityTrouble.cpp:124 NearDuplicate with CityLosing.cpp:34 | not checked there; the exact pair is 3.3 |
| CityBurglaries.cpp:74 RepeatedExpression | true (3.8) |
| CityFeuds.cpp:116 RepeatedExpression (`FindSquaresOf`) | true (2.4) |
| CityFights.cpp:172, 178, 232, 239; CityWeapons.cpp:317; CityTrouble.cpp:226, 327 RepeatedExpression | true as text (a difference of two vectors, a dot product, WALK_UNITS to fine cells); they want `SInt32Vec2` operators more than a helper each |
| CityGangs.cpp:105 EnumFactScatter (`EHomeKind`) | true: which kinds of home a family's or an owned gang's people live in is written out at 119 and 124 |
| IncludeHygiene: CityBurglaries.cpp:29, CityPrison.cpp:28 | true |
| IncludeHygiene: CityLaw.cpp:30, CityGangs.cpp:31 | likely true |
| IncludeHygiene: CityGangs.cpp:27 | unsure |

---

## Ownership, one line a class

| Class or struct | Owns | Only points at | Who must outlive whom |
|---|---|---|---|
| `CCityFights` | `masFights` (not saved), `muiNumber` | `CIndoorWays`, `CFootPaths`, `CCityTraffic` (may be NULL), `CStandingPlaces` | The four outlive it. `mcStanding` is its sibling in `CCityBehaviour`; the rest are `SCityParts`'. `Make` must be called before `Add` or `Tick`. |
| `SCityFight` / `SCityFighter` | themselves | people by number (`uiWho`), `CPersonWorld`'s fight by `uiBegan` and the two numbers | `PassFightsSeen` drops one whose `SFight` is gone, each tick. |
| `CCityTroubles` | `masTroubles` (not saved), `muiNumber` | `CIndoorWays`, `CFootPaths` (writes its trouble marks) | Both outlive it. Onlookers keep a trouble's `uiNumber`, never a pointer. |
| `SFamily` (in `masFamilies`) | nothing | areas (`uiFront`, `uiWorkshop`), people (`uiDoctor`, `auiOfficers`, `uiNamed`), a gang (`uiGang`) | Saved. Never removed; `SGang::uiFrom` and `uiPays` hold its index. |
| `SProtected` (in `masProtected`) | nothing | a shop's area | Saved. Never removed; belongs to no gang. |
| `SStolenCar` (in `masStolenCars`) | nothing | a vehicle, a parking place (`uiTo`), the thief (`uiBy`, see 1.5), a gang | Saved. Removed by `PassStolenCars` and `TakeCarBack`. |
| `SShotMark`, `SShotFired`, `SFall` | nothing | fine cells; people by number | Marks saved, five days or 400. Shots fired a second. Falls until they're up or taken away. |
| `SBrokenThing` (in `masBroken`) | nothing | an item and a household, or a machine of `CHomeThings` (2.7); the mender | Removed when mended, thrown out, or the item's gone. |
| `CCityBehaviour` | all of the above by value | `SCityParts`' city, homes, ways, paths, traffic | The parts outlive it. |

## What each file reads and writes of `CCityBehaviour`

| File | Writes | Reads |
|---|---|---|
| CityBankJobs | `masStolenCars` (through `StartCarTo`; `uiTo` at 358), `mcMoney`, the job's hands | `mcVehicles`, `mcDrives`, `mcStanding`, `mcWalkers`, rooms, gangs, steps |
| CityBreaking | `masBroken`, `mcThings` (machines shown broken), `mcMoney`, `mcStanding`, items, households' money | homes, posts, `mauiPostSpots` |
| CityBurglaries | `mcCodes` (new code, stronger door), households' money | `mcWindows`, `mauiShelves`, ways, rooms, crimes, jobs |
| CityCarThefts | `masStolenCars`, `mcVehicles` (towed), traffic (`TakeAway`), who's robbed, who goes down | `mcDrives`, `mcWalkers`, `mcLayers` (safety), crimes, cases |
| CityCrimes | nothing | `mcWalkers`, `mcLayers`, steps, ties |
| CityFeuds | `mcLayers` (gang squares), gangs and feuds (`CPersonWorld`'s), moods in `masNow` | `masFamilies`, `mcWalkers`, the layout's blocks |
| CityGangs | at founding: gangs, `mcLayers` | `mcLayers`, `mcOwners`, `masFamilies`, `mcStanding`, paths, the layout |
| CityHurt | `masFalls`, `masLifts`, `mcWalkers` (stop), `mcStanding`, offers, steps, talks in `masNow` | `mcShown`, `mcDrives`, `mcVehicles`, hurts, homes |
| CityLaw | cases (`AddTold`) | posts, `masFamilies`, the layout |
| CityPrison | `mcStanding` | homes' spots, prisoners, cases |
| CityProtection | `masProtected`, `mcMoney`, a gang's money, `mcThings` (counters), crimes, cases | `masFamilies`, `mauiOpen`, `mcLayers`, `mcStanding`, owners |
| CityShopThefts | nothing | `mauiShelves`, `mauiOpen`, `mcWalkers`, owners, posts, crimes |
| CityTrouble | `mcFights`, `mcWalkers` (stop, in the road), `mcStanding`, steps (seen), people's places | `mcDrives`, `masStolenCars`, cases, ways, paths |
| CityWeapons | `masShotMarks`, `masShotsFired`, items (a shop's shelf) | `mauiShelves`, the grid, `mcWalkers`, gangs, posts, households |
| CityWindowThefts | `mcWindows` (barred, shut), `mcAir` (through `OpenWindow`), households' money | rooms, ways, paths, crimes |
