# Part 13: money, owning and belongings, and the cards and reports

Files read top to bottom: CityMoney, CityOwners, CityOwning, CityPaying, CityBelongings, DoorCodes, HomeThings, Valuables,
BelongingsCard, CardText, DeathsCard, PersonCard, PersonDescription, PersonReport, ReportLink, ThingCard, VehicleCard,
ProgramOptions (.h and .cpp where both exist), and the member block of CityBehaviour.h. Callers were opened in CityLeaving,
CityFailing, CityOnlookers, CityBreaking, OwnedVehicles, the viewer's CityWindow and PersonPane, ProceduralLib and BaseLib's
CChars. Nothing was built or run.

"Keeps / changes" says whether mending it would change what the city or the simulation does.

---

## 1. Real problems

**1.1 A table one row short: an onlooker at a robbery has nothing said of what they watch.** Sure. Keeps (text only).
`PersonDescription.cpp:205`
```
static const char*	aszTroubles[CTR_Num] = { "an argument", "a chase", "an arrest", "a fight" };
...
pszDest->Append(aszTroubles[psLook->uiKind]);          // :214
```
`ECityTrouble` (CityTroubles.h:33) has five values: `CTR_Argument, CTR_Chase, CTR_Arrest, CTR_Brawl, CTR_Robbery`. The
fifth row is NULL. `CityOnlookers.cpp:132` tells of a `CTR_Robbery` and `:221` copies the kind to the onlooker, so it
happens. `CChars::Append(NULL)` appends nothing (Chars.cpp:700), so there's no crash: the card's reason reads
", stopped to watch " or ", keeping away from " with nothing after it (through `AppendMeanwhile`, which `CPersonCard`
calls). Add "a robbery", make the table file scope, and add a `static_assert(NUM_ROWS(...) == CTR_Num)` as Valuables.cpp:86
has. The same guard is missing on `aszNeeds[CN_Num]` (PersonCard.cpp:465, PersonDescription.cpp:331), `aszCrimes[CK_Num]`
(PersonCard.cpp:517), `aszFor[CK_Num]` (PersonDescription.cpp:77), `aaszCreature[CSC_Num]`, `aaszPerson[PSC_Num]`
(PersonCard.cpp:642): those are full today (I counted), but a new enumerator gives a NULL row with no warning.

**1.2 The card says "to the cells" for somebody who's bound for prison.** Sure that the two differ; likely that the card is
the one that's wrong. Keeps.
`PersonCard.cpp:408`
```
if (IsArrestTask(psWant->uiTask) && (psDoing->uiStep > 0) && (psWant->sReason.uiWho != BEHAVIOUR_NONE))
{
	szPhrase = "Taking ~ to the cells";
```
`PersonDescription.cpp:352` says `IsBoundForPrison(...) ? " to prison" : " to the cells"` for the same case.
`IsBoundForPrison` is static in PersonDescription.cpp, so the card couldn't call it. See 3.1: this is what two copies of
one rule do.

**1.3 The report shows a present that its owner "doesn't know of yet"; the card hides it.** Sure that they differ. Keeps.
`BelongingsCard.cpp:501` `AddThings(&auiOwn, pcPeople->GetThingsOf(uiHousehold, uiWho) & ~GetPresentsFor(pcPeople, uiWho));`
`PersonReport.cpp:364` `uiThings = pcPeople->GetThingsOf(pcPeople->GetPerson(uiWho)->uiHousehold, uiWho);` with no mask.
Only tests read the report now (3.1), so nobody sees it, but a test could assert on the wrong list.

**1.4 A corporation can be left with no owner, and two places then read person 0xffff.** Unsure that it can happen in a
city of any size; sure of the code path. Keeps.
`CityLeaving.cpp:145` (not my file, but it sets what my files read)
```
mcOwners.GetCorporation(uiCorporation)->uiOwner = uiHeir;
return uiHeir != BEHAVIOUR_NONE;
```
The function plainly allows `uiOwner = BEHAVIOUR_NONE` on a corporation that hasn't failed. Then
`CityMoney.cpp:782` `pcPeople->GetPerson(pcPeople->GetOwners()->GetCorporation(ui)->uiOwner)->uiHousehold` and
`CityOwners.cpp:383` `pcPeople->GetPerson(masCorporations.Get(ui)->uiOwner)->uiHousehold` index `masPeople` with 0xffff
(`CArrayTemplate::Get` isn't checked). It needs `FindRichest` to find nobody at all, so in practice never.
`CCardText::AddOwner` (CardText.cpp:141) is safe: it says "someone". Either guard the two reads with
`uiOwner != BEHAVIOUR_NONE`, or have `LeaveCorporation` mark the corporation failed when nobody's left.

**1.5 `IsThingFor` and `IsLikedBy` trust the thing's number where `GetThingTerms` doesn't.** Likely harmless; sure of
the code. Keeps.
`CityBelongings.cpp:69` `psValuable = GetValuable(uiThing); if (psValuable->uiWeapon != WE_None)` with no NULL test, six
lines under `GetThingTerms` which tests it. `Valuables.cpp:130` `gasValuables[uiThing].uiLiked` unchecked. The cards do the
same with an item's state: `BelongingsCard.cpp:544, 554, 563, 572, 586` `GetValuable(pcItems->GetState(uiItem))->szName`.
An item's state only passes `VA_Num` if a file is bad. One rule would do: `GetValuable` never returns NULL for a state
that the item store accepted, and the reader checks states once.

**1.6 Somebody with no household is "at home" with everybody else who has none.** Likely. Keeps.
`BelongingsCard.cpp:163`
```
if (pcPeople->GetPerson(psTie->uiWho)->uiHousehold == pcPeople->GetPerson(uiWho)->uiHousehold)
{
	sKnown.iDays = CARD_AT_HOME;
```
`Make` calls `FindPeople` before its `HasHome` test (`:78`), so for a visitor or somebody who's leaving both sides can be
`BEHAVIOUR_NONE`, which compares equal. Add `!= BEHAVIOUR_NONE`.

**1.7 `FindOwnerOfStall` reads a stall's first spot before it asks whether it has any.** Unsure that a stall area with no
spots exists. Keeps.
`CityOwning.cpp:218`
```
iFar = GetCellsApart(sCell, GetPlaceCell(GetSpot(GetArea(ui)->uiFirstSpot)->sPlace));
if ((iFar < iNearest) && (GetArea(ui)->uiSpots > 0) && ...
```
An area with no spots has `uiFirstSpot == masSpots.NumElements()` when it's the last made (CityHomes.cpp:317), which is
one past the end. Test `uiSpots > 0` first.

**1.8 `CBelongingsCard::FindPlaces` and `CVehicleCard::Make` leave out guards that the simulation's own code has.**
Unsure that either can be reached. Keeps.
- `BelongingsCard.cpp:413` `pcPeople->GetMoney()->GetPlace(uiPlace)->iLast`: `GetPlace` gives NULL for a dwelling's area.
  `CCityBehaviour::KeepsPost` (CityPaying.cpp:200) tests `mcMoney.GetPlace(uiArea) != NULL` for the very same condition
  (works there and owns it).
- `VehicleCard.cpp:96` and `PersonReport.cpp:436` `pcHomes->GetArea(psVehicle->uiOwner)->uiKind` for `VO_Work`:
  `GetOwnerOfVehicle` (CityOwning.cpp:143) tests `psVehicle->uiOwner != BEHAVIOUR_NONE` first.

**1.9 Three ways of taking so many in a hundred, two of which lose the odd Rands.** Sure. Changes (a few Rands a place a
week).
`CityMoney.cpp:430` `iMoney = iOf / 100 * iPart + iOf % 100 * iPart / 100;` (right)
`CityMoney.cpp:456` `iTax = iTakings / 100 * msCity.uiTax;` (drops up to 99 of the takings)
`CityMoney.cpp:575` `iPart = psBook->iRents / 100;` and `:597` `iPart = msCity.iCosts / 100;` (the same)
`CityMoney.cpp:756` `(int64)... * msCity.uiTax / 100` (right, a fourth way)
One `static int32 PartOf(int32 iOf, int32 iHundredths)` in CityMoney.cpp, used by all five. Not a fault that anybody
would see; it's here because the tax a shop pays and the tax its owner pays are worked out differently for no reason.

**1.10 `SCityPurse::iFromAway` and `iToAway` are "ever" and 32 bits.** Unsure (it depends on how long a city's run).
Keeps. CityPeopleFormat.h:295. Every works' and office's sales to outside go through `PayAway` each week
(CityMoney.cpp:670, 678). At some millions a week they pass 2^31 after a few hundred weeks. Nothing reads them but tests
(TestCityHelpers, TestStationStaff); either make them int64 at the next change of the file format or say in the comment that
they wrap.

**Looked at and found sound**: `CDoorCodes::Change` never gives the same code (the hash is taken modulo 9998 and the
sum modulo 9999, so the step is never 0); `CCityMoney::FindKind`'s `GetPlace(uiArea)->uiShut` (only called for areas
from `muiFirst`, and short-circuits for a dwelling); `GetShort`'s divisor (at least 49 with the tax at its most);
`CHomeThings`' `1 << uiThing` (`VA_Num` is 52, and asserted under `VALUABLES_MOST`); `PickCorporation`'s modulo (every
caller tests `NumCorporations() == 0` first: CityOwners.cpp:446, 506, CityOwning.cpp:71, CityFailing.cpp:104);
`SHomeThing::psProp` (see 2.3: props are only added while the city's built); `ShareOut`'s odd sort (it's a selection
sort that stops after the first N, on purpose); `CCardText::EndSentence`'s link shift.

---

## 2. Classes, data structures and ownership

### What each CCityBehaviour file reads and writes

| File | Reads | Writes |
|---|---|---|
| CityOwning.cpp | `mcOwners`, `mcVehicles`, `msParts` (`pcCity->mcRooms`, `mcRecords`, `mcGrid`; `pcHomes`), the base's `mpHouseholds`, `muiSeed`, areas and spots | nothing |
| CityPaying.cpp | `mcMoney`, `mcOwners`, `msParts.pcHomes`, the base's `mpHouseholds`, `mpSteps`, `mpOffers`, posts, people | `mcMoney` (every book), `mcOwners` (`TakeOverStall`), and households' money through `CCityMoney::MoveToOwner` |
| CityBelongings.cpp | `mauiShelves`, `masBroken`, `mcThings`, `mcVehicles`, `mcDrives`, `msParts`, `mpHouseholds`, `mpItems`, `muiDay`, `muiMinute` | `mauiShelves`, `mauiLostProperty` (`FindShelves`), `mcThings` and through it **the city's props' `uiState`** (`ShowThings`, `ThingsChanged`), `mpItems` (`AddHolder`, `AddHeld`) |

CityBelongings.cpp also holds seven getters that have nothing to do with belongings (`:142`-`:148`: `GetVehicles`,
`GetDrives`, `GetCrews`, `GetStaff`, `GetVisitors`, `GetRegulars`, `GetBuskers`).

### Findings

**2.1 The report functions are a second, test-only copy of the cards.** Sure. Keeps.
Nothing outside the tests calls `DescribePerson`, `AppendPersonReport`, `AppendPersonMarks`, `AppendPersonHome`,
`AppendPersonThings`, `AppendPersonPost` or `AppendVehicleReport` (grep over SiberCity without `/Tests/` finds only their
own files). The viewer makes cards (`CityWindow.cpp:1448`). What the viewer still takes from those two files is
`AppendPersonName`, `AppendDeadName`, `GetPersonFamily`, `AppendMeanwhile`, `AppendWhatFor` (PersonDescription) and
`AppendMinuteOfDay`, `GetReportLinkPlace` (PersonReport). `PersonCard.h:65` says it itself: "DescribePerson and
AppendPersonReport say much the same in lines of text". So about 600 lines are kept alive for tests, and they've begun
to drift (1.2, 1.3, 3.1). Two ways out, the user's choice:
 - a card can write itself as lines (`CPersonCard::AppendText(CChars*)`), the tests read that, and the report functions
   go; or
 - keep the reports but make them write from a card, so there's one place that reads the city.
Either way the tests then test what the viewer shows.

**2.2 The cards: one family in fact, no shared base, and they shouldn't have one.** Sure of the facts; the advice is a
judgement.
`CPersonCard`, `CBelongingsCard`, `CThingCard`, `CVehicleCard`, `COutsiderCard`, `CDeathsCard` share a shape and nothing
else: public fields, `Init`, `Kill`, and `Make(pcPeople, which)` that begins `Kill(); Init();`. None is used through
another's type: each pane takes its own (`PersonPane.h:90`-`:93`, `DeathsPane.h:38`, `BelongingsPane.h:44`) and
`CCityWindow::ShowPerson` makes each on the stack by name. A base class would hold no field and no virtual that's called,
so it would only be there to look tidy. What would pay:
 - `CThingCard`, `CVehicleCard` and `COutsiderCard` are the same card: a name and two `CCardText`s. The pane shows all
   three in the same part with three copies of one function (`PersonPane.cpp:366`, `:383`, `:400`), and `ShowThing` even
   writes into the card it's given (`pcCard->cOwner.Add(pcCard->szUse)`) to make the thing fit. One
   `CSubjectCard { CChars szName; CCardText cDoing; CCardText cOwner; }` with its makers (`MakeVehicle`,
   `MakeOutsider`, `MakeThing`, `MakeRoom`) and one `Show` would be less code in both projects. `szUse` becomes a line
   of `cOwner`, added in the maker.
 - `CPersonCard` has no name: the window makes the title itself with `AppendPersonName` (`CityWindow.cpp:1460`) where
   the other three hand over `szName`. Give it one.
 - The three declarations whose parameter differs from the definition (analyser, below) are all the same thing: the
   card has a public field `uiWho`/`uiVehicle`, so the definition's parameter was renamed out of its way.
 - They belong in one filter with `CCardText` and `SReportLink`.

**2.3 `CHomeThings` keeps pointers into the city's props and writes the simulation's state there.** Sure. Keeps.
`HomeThings.h:35` `SCityProp* psProp;` points into `CCityGrid`'s props (`HomeThings.cpp:174`-`:176`), and
`SetState` (`:233`) and `Kill` (`:58`-`:66`) write `PROP_GONE` and `PROP_BROKEN` into them. So:
 - the city's grid must outlive the behaviour and nothing may add a prop while a behaviour's open. Both hold today:
   `AddProp` is only called by the builders (CityGrid.cpp:415, PropPlacer.cpp:64). The header says neither; `SCityParts`
   says "All of it outlives them" and that's all. Say it at `SHomeThing::psProp`.
 - `Kill` is the only thing that puts the city back as it was made. A behaviour that's dropped without `Kill` leaves the
   city changed, and two behaviours over one city (a test does this easily) fight over the same bits.
 - what's at home and what's broken is then in three places: the items (`GetThings`, `GetBrokenIn`), `mauiHas` /
   `mauiBroken`, and the props' bits. `HasForFun` (CityBelongings.cpp:337) reads the middle one, which is only as fresh
   as the last `ThingsChanged` or 04:00 (`SHOWN_MINUTE`). That's said to be meant for somebody who's moved out; it isn't
   said for anything else.
 The clean form: `CHomeThings` owns a `uint8` of state for each of its things and the drawing asks it. That's a bigger
 change than this review should push; at the least write the three rules above in the header.

**2.4 `CHomeThings` is four lists with one struct that fits only the first.** Sure. Keeps.
`masThings`, `masMachines`, `masCounters`, `masWalls` are all `SHomeThing`, whose `uiThing` (an `EValuable`) means
something only in the first. `masCounters` has its area in a parallel array `mauiCounterAreas` (`HomeThings.h:66`,
filled by a catch-up loop at `HomeThings.cpp:120`), while a machine's area isn't kept at all and is found again from its
cell every time: `CityBreaking.cpp:259` `msParts.pcHomes->GetAreaAt(GetPlaceOfProp(psThing->sCell, psThing->psProp))`.
`AddHome` knows the area for all four. Make it `struct SPlacedThing { SCityProp* psProp; SInt32Vec2 sCell; uint16 uiArea; }`
for machines, counters and walls, and `SHomeThing` (with `uiThing`) for what's kept: `mauiCounterAreas`,
`GetCounterArea` and `GetWorkOfMachine`'s lookup go. The six accessor triples (`NumX`, `GetX`, `ShowX`) then differ only
in the list.

**2.5 A corporation is two parallel arrays in two classes, kept in step by hand.** Sure. Keeps.
`CCityOwners::masCorporations` (`SCorporation`: owner, name, failed) and `CCityMoney::masCorporations`
(`SCorporationBook`) are indexed alike. `CCityMoney::Make` sizes its own from the other's count (CityMoney.cpp:130);
`Read` doesn't check that they agree; `SellCorporation` (CityFailing.cpp:429-432) has to touch both, `HandOver` in one
and the money by hand in the other; `ShareCorporations` reaches back for the owner
(`pcPeople->GetOwners()->GetCorporation(ui)->uiOwner`, CityMoney.cpp:782); `GetAdvertiser` asks
`mcMoney.NumCorporations() == 0` after `mcOwners.NumCorporations() == 0` because they may differ (CityFailing.cpp:104,
110). The file format has them apart, so they may stay two arrays, but one class should hold both (the owners, since a
corporation is an owner) or `CCityMoney` should be given the count and checked on read.

**2.6 `CCityMoney` and `CCityOwners` disagree on how they know their city, and both reach back into the behaviour that
owns them.** Sure. Keeps.
`CCityOwners` keeps `mpcCity` and `mpcHomes` (set by `SetCity`, CityBehaviour.cpp:473) and is still passed `pcPeople`
in `Make`, `FindNextOwner`, `AppendName`. `CCityMoney` keeps nothing and takes `CCityBehaviour* pcPeople` in 20 of its
methods, to ask it for `GetOwnerOfArea`, `GetParts()->pcHomes`, `GetHouseholds()`, `GetPost`, `GetPlenty`, `Random`,
`GetOwners()`. So a member of `CCityBehaviour` calls its owner's public getters to reach its sibling `mcOwners`. Pick
one: each keeps a `CCityBehaviour*` set once (as `CCityFounding`, `CCityDrives` and the others do with `mpcPeople`), and
`CCityOwners` drops `mpcCity`/`mpcHomes`, which `pcPeople->GetParts()` has.

**2.7 Who owns a place is settled in two layers, and the lower one hands out answers that only the upper can finish.**
Sure. Keeps.
`CCityOwners::GetOfArea` "Never OW_Lot" but may return `OW_Resident` or `OW_Home`, "whom only the behaviour knows"
(CityOwners.cpp:602); `CCityBehaviour::GetOwnerOfArea` / `FindResident` (CityOwning.cpp:44, 80) finish it. So `EOwner`
is two enums in one: what's stored (`OW_Lot`, `OW_Resident`, `OW_Home`, plus the real ones) and what's answered
(`OW_City`, `OW_Person`, `OW_Household`, `OW_Corporation`, `OW_Nobody`). Callers that go to `mcOwners` straight get the
stored kind: `CityLeaving.cpp:70` and `CityOwning.cpp:219` compare `mcOwners.GetOfArea(ui)` with `OW_Person`, which is
right only because a person is never behind a resident. With 2.6 mended (`CCityOwners` knows the behaviour) the whole
of CityOwning.cpp's first half moves into `CCityOwners` and there's one `GetOfArea` that's always finished;
`GetStoredOfArea` stays private. Also `GetOwnerOfArea`'s own shortcut (`:85`-`:88`) repeats what `FindResident` does two
lines on.

**2.8 `ThingCard.h` holds the picker as well as the card.** Sure. Keeps.
`SChosenThing` and `FindThingAt(CCityArea*, ...)` (ThingCard.cpp:274) are how a pixel becomes a thing: they need
`CityArea.h` (`FindShownAt`, `FindPropOf`), which is why a card about the city includes the drawing. They belong with
the area's or the view's picking. `FindThingAt`'s storey-from-level loop (`:298`-`:302`) is `GetPlaceOfProp`'s
(CityOwning.cpp:295-299) without the lot's bound: one `CCityGrid::GetStoreyOfLevel(x, y, iLevel)` would serve both.

**2.9 `GetReportLinkPlace` is in the wrong file, and `ReportLink.cpp` is one function.** Sure. Keeps.
`ReportLink.cpp` is 42 lines: `AddReportLink`. What a link leads to (`GetReportLinkPlace`, PersonReport.cpp:479) is in
the report's file though the viewer needs it for the cards' links (CityWindow.cpp:1199). `CityBehaviour.h:50` includes
`ReportLink.h` and uses nothing from it. Put `SReportLink`, `AddReportLink` and `GetReportLinkPlace` in CardText (a
`CCardText` is the only thing that owns links), and drop the include.

**2.10 `CCardText` and "a `CChars*` with an optional `CArrayTemplate<SReportLink>*`" are the same thing twice.** Sure.
Keeps. `CCardText` is a text and its links; `AppendPersonName`, `AppendMeanwhile`, `AppendWhatFor` and all of
PersonReport take the two apart, so the card has to open itself up to call them:
`AppendMeanwhile(&cReason.szText, pcPeople, uiWho, &cReason.asLinks)` (PersonCard.cpp:421, 504). (The analyser's data
clump at PersonDescription.cpp:99 is this; the clean-up plan rules data clumps out, so this is only raised as far as:
the functions that the cards call could take a `CCardText*`.)

**2.11 One number means three kinds of thing in `COutsiderCard::Make`.** Sure. Keeps.
`VehicleCard.cpp:159` `Make(CCityBehaviour* pcPeople, uint16 uiVehicle)`: under `pcTraffic->NumVehicles()` it's a
traffic vehicle, above that a train, and from `OUTSIDER_WORK_FIRST` (0xe000) somebody at an outsider's work who has no
vehicle at all. `CVehicleCard::Make` takes a `uint16 uiVehicle` too, which is a `COwnedVehicles` index: a fourth
numbering. A small `struct SOutsider { uint16 uiNumber; ... IsAtWork(), IsTrain() }` beside `OUTSIDER_WORK_FIRST` would
keep the three tests in one place.

**2.12 Indexes that are told apart only by their names.** Sure. Keeps.
All `uint16`: an area, a dwelling (an area under `NumDwellings`), a home (`SCityHome`, called a "unit" in DoorCodes and
`uiUnit`/`uiHome` elsewhere), a lot, a room, a household, a person, a post, a corporation, a vehicle. Passing one for
another compiles: `mcThings.GetWorking(psOffer->uiArea)` (CityBelongings.cpp:337) is right only because a dwelling's
area is its dwelling number; `mcCodes.Change(GetArea(...)->uiHome)` turns an area into a unit by hand at each call
(CityBehaviour.cpp:661, CityLosing.cpp:203). There are five spellings of "none" for them: `BEHAVIOUR_NONE`,
`CITY_NONE`, `CORPORATION_NONE`, `POST_NO_WORKPLACE` (CityPaying.cpp:166 uses it where `:199` uses `BEHAVIOUR_NONE` for
the same field) and `MONEY_NO_PLACE` (CityMoney.h:32), which nothing uses: delete that one. I don't propose wrapper
types across 177,000 lines; `typedef uint16 TArea, THome, TLot, ...` in CityFormat.h would at least let the headers say
which is meant, and `CDoorCodes` should say "home" where it says "unit", or the other way round, everywhere.

**2.13 `SOwnedVehicle*` turned back into its number by subtraction.** Sure. Keeps.
`CityOwning.cpp:252` `GetOwnerOfVehicle((uint16)(psVehicle - mcVehicles.Get(0)))` and `PersonReport.cpp:413`
`uiVehicle = (uint16)(psVehicle - pcPeople->GetVehicles()->Get(0));`. `COwnedVehicles::FindAt` should give the number
(the pointer's one `Get` away), and `AppendVehicleReport` should take it as `CVehicleCard::Make` does.

**2.14 What a shop sells that people keep is spread over the behaviour.** Sure. Keeps.
`mauiShelves` (by area), `mauiLostProperty`, `GetShelf`, `FindShelf`, `FindShelfOf`, `GetSoldAt`, `FindShelves`,
`AddShelves`, `FillShelves`, `FillShelf` are one small class (`CCityShelves`: which holder is each shop's shelf, and
filling it) that would come out of `CCityBehaviour` cleanly: it needs the homes, the items and a random number. The
comments on those members in CityBehaviour.h have also come loose from what they follow: `mauiShelves` (`:434`) says
"The same" but now stands under `masFoodOrders`, not under the two arrays by area; `mauiBrought` (`:446`) says "The
same" under `masFalls`.

**2.15 The week's books are the same three fields three times.** Sure. Keeps.
`SPlaceBook`, `SCorporationBook` and `SCityPurse` each have `iTakings`, `iCosts` and a "last", and
```
x.iTakings += (iMoney > 0) ? iMoney : 0;
x.iCosts -= (iMoney < 0) ? iMoney : 0;
```
is written at CityMoney.cpp:176, 207, 272 (and the same shape for `iToAway`/`iFromAway` at `:300`). The structs are the
file's format, so they stay; a `static void CountInWeek(int32* piTakings, int32* piCosts, int32 iMoney)` removes the
copies.

---

## 3. Duplication

**3.1 The card and the report, rule by rule.** Sure. Keeps (see 2.1 for what to do).

| Rule | Card | Report |
|---|---|---|
| Traits and habits | `CPersonCard::FindTraits` PersonCard.cpp:640, own tables `aaszCreature`, `aaszPerson`, `aszHabits`, `CARD_HABITS` | `AppendPersonMarks` PersonReport.cpp:48, ProceduralLib's `gaaszCreatureScales`, `gaaszPersonScales`, own `aszHabits`, `REPORT_HABITS` |
| Night owl test | PersonCard.cpp:655 | PersonReport.cpp:73, the same expression |
| Partner and move | `FindPartner` PersonCard.cpp:781 | `AppendCouple` PersonReport.cpp:96 |
| Mood | `FindMood` PersonCard.cpp:591 | `AppendMood` PersonDescription.cpp:99, the same four sentences in lower case |
| Need behind a task | `aszNeeds` PersonCard.cpp:465 | `aszNeeds` PersonDescription.cpp:331, lower case |
| "With" or "for" somebody | PersonCard.cpp:483 | PersonDescription.cpp:382, which also knows `PTA_PlayWith`, `PTA_SeeToBed` and visits |
| Free, baby asleep or awake | PersonCard.cpp:402 | PersonDescription.cpp:343 |
| Taking somebody in | PersonCard.cpp:408 | PersonDescription.cpp:348 (and prison: 1.2) |
| Job | `FindJob` PersonCard.cpp:692, table `gaszWorkplaces` | `AppendPersonPost` PersonReport.cpp:263, table `gaszLotUseNames` |
| Home and who's there | `FindHome`, `AddSharedWith` PersonCard.cpp:749, 277 | `AppendPersonHome` PersonReport.cpp:186 |
| Door code and who's told | `FindTold` BelongingsCard.cpp:305, `AppendCode` `:600` | `AppendDoorCode` PersonReport.cpp:133, with its own four-digit loop |
| Things, dearest first | `AddThings` BelongingsCard.cpp:349 | `AppendThings` PersonReport.cpp:310 |
| Pledged things, vehicles | BelongingsCard.cpp:503-516 | PersonReport.cpp:379-398 |
| A vehicle | `CVehicleCard::Make` VehicleCard.cpp:58 | `AppendVehicleReport` PersonReport.cpp:407, line for line |
| Age | PersonCard.cpp:365 `uiBorn / 365` | PersonDescription.cpp:336 `uiBorn / 365` |

**3.2 Five tables name a kind of home or of lot.** Sure. Keeps.
`gaszHomeNames[HK_Max]` (CityRooms.cpp:126; used by VehicleCard.cpp:98, PersonReport.cpp:204, 437),
`gaszHomePhrases` (PersonCard.cpp:209, homes only, capitals), `GetUnitPhrase`'s switch (BelongingsCard.cpp:237, the
rest of `EHomeKind`, capitals), `gaszLotUseNames` (CityLayout.cpp:73; DeathsCard.cpp:125, PersonReport.cpp:291) and
`gaszWorkplaces[LU_Max]` (PersonCard.cpp:216, the same list reworded: "empty lot" for "vacant", "police station" for
"police", "slum" for "stack"). `GetUnitPhrase` is in BelongingsCard and DeathsCard includes `BelongingsCard.h` only to
get it. One row for each `EHomeKind` (`szName`, `szPhrase`) beside the enum, and the same for `ELotUse`, as the
analyser's EnumFactScatter note for `EHomeKind` asks; the cards' files then have no table of the city's kinds.
`GetTiePhrase` (PersonCard.cpp:253) is the same against ProceduralLib's `gaszPersonTies`.

**3.3 "today / yesterday / N days ago" twice.** Sure. Keeps.
`AppendDaysAgo` BelongingsCard.cpp:616 and by hand in `CThingCard::AddBroken` ThingCard.cpp:191-198. Call it. (And
"today / tomorrow / in N days" at PersonCard.cpp:530 is its mirror.)

**3.4 A code's four figures twice.** Sure. Keeps. `AppendCode` BelongingsCard.cpp:600 and PersonReport.cpp:150-157.

**3.5 The nearest of some areas to a cell, three times in two files.** Sure. Keeps.
`FindOwnerOfSign` CityOwning.cpp:182-197, `FindOwnerOfStall` `:214-224`, `FindShopNear` CityPaying.cpp:135-149: the
same loop (`iNearest = INT32_MAX; ... GetCellsApart ... if (iFar < iNearest)`) over a range of areas with a different
test. `CCityHomes` has others of the kind (CityHomes.cpp:925). One
`FindNearestArea(sCell, uiFrom, uiTo, bool (*Fits)(...))`, or a small struct that keeps the nearest so far
(`SNearest { uint16 uiWhich; int32 iFar; void Try(uint16, int32); }`), which the whole library could use.

**3.6 `CDoorCodes::Change` and `Forget` are the same backwards loop.** Sure. Keeps. DoorCodes.cpp:173-179 and
`:224-230`: remove every `SToldCode` that matches a unit, or a person. Trivial, but with `IsTold` (a walk of the whole
list at every door somebody tries, CityDoors.cpp:169) it says that `masTold` wants to be kept by unit or by person.

**3.7 `GetOwnerOfArea` repeats `FindResident`.** In 2.7.

**3.8 `cDoing.Kill(); cDoing.Init();`** PersonCard.cpp:444: `CCardText::Set("")` is there for this.

---

## 4. Reuse and elegance

**4.1 `AppendPropName` knows the trees by name.** Likely to go stale. Keeps.
ThingCard.cpp:339 `aszTrees[] = {"plane", "poplar", ..., "jacaranda", "stinkwood", "hook thorn", "lilly pilly", "laurel"}`
matched against the end of a prop's name to add " tree". ProceduralLib has the species; a kind added there is a bare
name on the card, without " tree", until somebody remembers this table. The caller has the prop's number (`MakeProp`,
ThingCard.cpp:236): ask the prop table whether it's a tree. The same function's `aszLeftOut` has " one" to " six" and
" eight" but no " seven" (and " 2" to " 8"): unsure whether a prop is named so; if the props' script wrote a display
name as a column neither list would be needed (the clean-up plan leaves the script's tables to the script).

**4.2 `FindValuableOf` walks the whole table for every prop of every room.** Sure. Keeps.
Valuables.cpp:106: 52 rows by 2, with `uiProp != 0` tested inside the inner loop. `CHomeThings::AddRoom` calls it for
each prop when a city's opened (HomeThings.cpp:178), `GetOwnerOfProp` and `HasForFun` while it runs. A table by prop
made once, or at least the `uiProp == 0` test before the loops.

**4.3 `CHomeThings::AddRoom` chooses its list by a switch on `eWhich` inside the innermost loop.** Sure. Keeps.
HomeThings.cpp:179-194. With 2.4 it's one walk over a room's props and a small predicate for each list.

**4.4 `CCityMoney::PassWeek`'s settling walks every place seven times and asks `FindKind` each time.** Sure. Keeps.
`SettleShops` alone is four passes (`GetShort`, share, costs, share, pay) and `ShareAmongShops` calls `GetShort` again
for each shop. Once a week, so it costs nothing; it's here because a `CArrayTemplate<uint8>` of kinds made at the top
of `PassWeek` would make each pass read as what it is.

**4.5 `GetTaskPhrase` is a search through about 160 rows by task number.** Sure. Keeps. PersonCard.cpp:228. Fine for a card;
but the phrases are facts of tasks, and ProceduralLib's task table already has `szName` for each
(`pcPeople->GetTask(uiTask)->szName`, which the card falls back to at `:418`). Two more columns there, or a table here
indexed by task with a `static_assert`, would say at compile time which tasks have no phrase.

**4.6 `ProgramOptions` isn't the city's.** Sure. Keeps. It reads a command line with `printf`, `strtoll` and
`StringCompare` and knows nothing of SiberCity; MakeCity, TreeBuilder and the viewer use it. It's sound. It would sit
as well in BaseLib; if it stays, it wants a filter of its own (5).

**4.7 `VO_Dealer`'s price is the only money on a card without its R.** Sure. Keeps (text).
VehicleCard.cpp:103 `cOwner.Add(IntToString((int32)...GetAsked(...)))` where every other amount goes through
`AppendRands`.

---

## The analyser's notes for these files

| Note | True? |
|---|---|
| BelongingsCard.h:77, PersonCard.h:92 `Make` declared with `uiWho`, defined with `uiWhose` | True. The definition dodges the public field `uiWho`. Rename the declaration. |
| VehicleCard.h:39 `uiVehicle` / `uiWhich` | True, the same cause. |
| CityBelongings.cpp:88, 251, 253 HelperBypassed `GetShelf` | True to the letter, and not worth doing: it's the class reading its own member through a one-line getter. 2.14 is the real answer. |
| CityOwning.cpp:124 RepeatedExpression `mcRooms.GetLotAt(sCell.x, sCell.y)` three times | True (`:124`, `:158`, `:293`; ThingCard.cpp:248 is a fourth). A `GetLotAt(SInt32Vec2)` overload. |
| EnumFactScatter `EHomeKind`: `GetUnitPhrase` | True: 3.2. |
| EnumFactScatter `EHomeArea`: `CCityMoney::FindKind` | Half true. `FindKind` is a rule of money (which pool), not a fact of the enum. The `>= HA_Firm` tests at BelongingsCard.cpp:389 and ThingCard.cpp:149 are facts and want an `IsWorkplaceArea`. |
| EnumFactScatter `EOwner`: `PayPlace`, `PayRent` | False as a fault: they're the switch that the enum is for. 2.7 is what's wrong with `EOwner`. |
| EnumFactScatter `EVehicleKind`: `AppendVehicleReport` | True: "the police / a hospital / the city" by kind is at PersonReport.cpp:443 and VehicleCard.cpp:107. Goes with 3.1. |
| PersonDescription.cpp:99 DataClump | True, and ruled out by the clean-up plan. See 2.10. |
| PersonReport.cpp:310 `AppendThings`' `iMost` is always 7 | True (three calls, all `REPORT_THINGS`). Moot if 2.1 is done. |
| Valuables.h:30 37 enumerators never used | False as a fault: each names a row of `gasValuables` (asserted at Valuables.cpp:86), and `FillShelf` and `IsLikedBy` reach the rows by number. Don't delete. |

---

## Ownership, a line for each class

| Class | Owns | Only points at | Who must outlive whom |
|---|---|---|---|
| `CCityMoney` | `masPlaces` (by area from `muiFirst`), `masCorporations`, `msCity` | nothing kept; takes `CCityBehaviour*` in each call | A member of `CCityBehaviour`. Its corporations must be as many as `CCityOwners`' (not checked). |
| `CCityOwners` | `masHomes`, `masLots`, `masStalls` (`SOwner`), `masCorporations` | `mpcCity`, `mpcHomes` (set by `SetCity` when a city's opened, NULL until then) | The city and its homes outlive it. `Make` and every getter need `SetCity` first. |
| `CDoorCodes` | `mauiCodes`, `masTold`, `mauiOuter` (not saved; `FindOuter` after each read) | nothing | Stands alone. |
| `CHomeThings` | the four lists of `SHomeThing`, `mauiFirst`, `mauiHas`, `mauiBroken`, `mauiCounterAreas`, `masChanged` | `SHomeThing::psProp` into `CCityGrid`'s props, **and writes their `uiState`** | The city's grid outlives it; no prop is added while it lives; `Kill` must run before the city's used by anything else. |
| `SValuable` table | file scope, constant | | |
| `CCardText` | `szText`, `asLinks` | nothing | A link's `uiWho` is good only until that person's number is given to another. |
| `CPersonCard`, `CBelongingsCard`, `CVehicleCard`, `COutsiderCard`, `CThingCard`, `CDeathsCard` | their `CCardText`s, `CChars` and arrays | `const char*` into constant tables only (`szTie`, `szBy`, `szPlace`, `szUse`, `apszTraits`); the behaviour only during `Make` | A snapshot. Made, shown and killed in one call of `CCityWindow::ShowPerson`; nothing of the city is held after `Make`. |
| `SChosenThing` | a copy of the prop as it was (`sProp`), its cell, the place | nothing | Kept by the window between frames; safe because it's a copy. |
| `SReportLink` | plain data | | Owned by a `CCardText` or by a caller's array. |
| `SProgramOption` | | `const char*` into the caller's table | |

`CCityBehaviour` owns `mcMoney`, `mcOwners`, `mcCodes`, `mcThings` by value; inits them at CityBehaviour.cpp:162-173,
kills them at `:266-277`, saves the first three (`:343-345`) and makes `mcThings` again on opening (`:471`).

---

## Where the files belong

| File | Topic | Note |
|---|---|---|
| CityMoney.h/.cpp | Economy: the books of places, corporations and the city, and the weekly settling | |
| CityPaying.cpp | Economy: the other side of what a person pays (`MoneyMoved`), loans | Also holds `MayTakePost`, `IsPostUnarmed`, `KeepsPost`, `TakeOverStall`: hiring rules that happen to ask about money. They'd read better in CityHiring. |
| CityOwners.h/.cpp | Ownership: who has each home, lot, stall; corporations | `IsCitysUse`, `IsCitysWork`, `IsOwnedHome` are facts of `ELotUse` and `EHomeKind`. |
| CityOwning.cpp | Ownership: the behaviour's side (whose a room, a prop, a vehicle is) | The first half merges into CityOwners with 2.7. `GetWhoMayUse` and `GetPlaceOfProp` are not about owning: the one is a fact of `EHomeArea`, the other geometry of the grid. |
| DoorCodes.h/.cpp | Homes and doors: codes and who's been told | Goes with CityDoors, not with money. |
| HomeThings.h/.cpp | Belongings: which props are there and which are broken | |
| Valuables.h/.cpp | Belongings: the table of things | |
| CityBelongings.cpp | Belongings: the behaviour's side; shop shelves | Two topics. Shelves (`FindShelf` to `FillShelf`, `:83`, `:149`-`:283`) are a file or a class of their own (2.14). The seven getters at `:142`-`:148` go to CityBehaviour.cpp. |
| CardText.h/.cpp | Cards: text with links, and small text helpers | Take in ReportLink (2.9). |
| ReportLink.h/.cpp | Cards | Too small to be a file: fold into CardText. |
| PersonCard.h/.cpp | Cards | Holds `GetTaskPhrase`, `GetHomePhrase`, `GetTiePhrase` and their tables: names of the city's kinds, which belong beside the kinds (3.2). |
| BelongingsCard.h/.cpp | Cards | `GetUnitPhrase` as above; `AppendCode`, `AppendDaysAgo` are text helpers that belong in CardText. |
| ThingCard.h/.cpp | Cards | Two topics: the card, and picking (`SChosenThing`, `FindThingAt`), which belongs with the area or the view (2.8). |
| VehicleCard.h/.cpp | Cards | Two classes; with 2.2 it and ThingCard become one. |
| DeathsCard.h/.cpp | Cards | |
| PersonDescription.h/.cpp | Cards: names, and what somebody's doing meanwhile | Two topics. Names (`GetPersonFamily`, `AppendPersonName`, `AppendDeadName`) are used all over (CityOwners calls one) and would go with PeopleNames. `DescribePerson` is test-only (2.1). |
| PersonReport.h/.cpp | Cards, or the tests | Test-only but for `AppendMinuteOfDay` (a time of day as text: CitySimulation and the pane use it; it belongs with the city's clock) and `GetReportLinkPlace` (to CardText). |
| ProgramOptions.h/.cpp | Tools: the command line | Nothing to do with the rest of this part; a "Program" filter with whatever else the tools share, or BaseLib. |

Suggested filters for this part: **Economy** (CityMoney, CityPaying), **Ownership** (CityOwners, CityOwning),
**Belongings** (Valuables, HomeThings, CityBelongings, and the shelves once split), **Homes and doors** (DoorCodes, with
CityDoors), **Cards** (CardText with ReportLink, PersonCard, BelongingsCard, DeathsCard, ThingCard, VehicleCard,
PersonDescription, PersonReport), **Program** (ProgramOptions).
