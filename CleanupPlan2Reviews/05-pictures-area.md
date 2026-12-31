# Part 05: pictures, the picture store, and how an area is drawn

Files read whole: ChangingPictures, ColourPicture, Facades, Guide, PictureList, PictureReader, PictureScreen,
PictureStore, PixelPicture.h, RunPicture, CityArea, AreaChanges, AreaDepths, AreaDrawer, AreaEnlarger, AreaGlow,
AreaSteps, AreaMarks, ViewFit, LevelGauge (.h and .cpp). Line numbers are the files' own. Nothing was built or run.

Short answer: I found no data race and no read of freed memory in this part. What I found is that both are
prevented by call order and by "each thread gets a different picture" lists, and neither rule is held by a type or
a check. The biggest wins are in ownership: three per-picture caches sit inside per-area classes, one index type
(`size uiPicture`) stands for six different things, and the order in which an area's helpers must be called is
written out in two programs.

---

## 0. What the drawing threads share (asked for specially)

Three places hand work to `ShareAmong`: `CAreaDrawer::MakeWanted` (AreaDrawer.cpp:230), `CAreaDrawer::Draw`
(:423) and `CChangingPictures::Make` (ChangingPictures.cpp:183). `CAreaEnlarger::Draw` (AreaEnlarger.cpp:68) is a
fourth and shares nothing but its own members, which it only reads.

| Shared thing | Who writes on a thread | Why it holds today |
|---|---|---|
| `CPictureStore::masPictures[i].cColours` (lazy, `GetColours`, PictureStore.cpp:375) | stage 1 of `MakeWanted`, and `CChangingPictures::Get` | `mauiColours.MakeUnique()` (AreaDrawer.cpp:194): one thread per picture. Only an `RP_Front` part reads another picture, and `GetSource` (PictureStore.cpp:417) puts that one in stage 1. No thread calls `FindMade`, so the array doesn't grow. |
| `CAreaDepths::macPictures[i]` (lazy, `MakePicture`, AreaDepths.cpp:94) | stage 1 | `mauiDepths.MakeUnique()`, and `Reach(NumPictures())` before the threads start (AreaDrawer.cpp:196). Stage 2 only reads. |
| `CPropPictures::masSplits[i].cPieces` (lazy, `GetPieces`, PropPictures.cpp:553) | stage 2 | a split is in `mauiWantedSplits` once. |
| `CRunPicture`s in `mapcPictures` / `mapcPieces` | stage 2 | a picture is in `mauiWanted` once. |
| `CChangingPictures::masPictures[i]` | `MakeChanging` | `auiPictures.MakeUnique()` (AreaDrawer.cpp:368) and `Reach` first (ChangingPictures.cpp:187). `Get` returns early for a part, so it never draws a picture another thread owns. |
| image, `maiDepths`, `maiOthers`, `mauiLight` | `DrawBand` | each band owns rows `iTop..iEnd`; `Shed` and `IsSeen` read only the pixel being lit. |
| `masItems`, `masLooks`, `masReaches`, `masLights`, `CHeadlights`, `CFacades`, the `CAreaOver` chain | nobody | read only while bands draw. |
| `GetSightLines`' static table (Guide.cpp:784) | first caller per slope | spin lock and atomics, double-checked. Correct. |

So: correct, by four separate "check for empty, then make" caches with no lock, each kept safe by a uniqueness
list built by a different function. See 2.4 for the mend.

---

## 1. Real problems

**1.1 `Facades.cpp:1013` — a pointer into `masPlains` is turned into an index of `masFacades`.**
```
uiFacade = (size)(psFacade - masFacades.GetData());
```
`GetPaintedColour` (Guide.cpp:644) takes `psFacade` from `FindPlain`, which returns an element of `masPlains`, and
passes it to `GetWallColour` -> `GetPixel`. The subtraction is between two different arrays. The result is only
used when `psLook->iFanTurn != 0` (frames 1.. of `DrawTurnedGuides`), to compare with the fans' facade indexes, so
the worst case is one wrong pixel on an inner wall of a pattern that has a fan; no out-of-range read follows.
Do instead: `GetPixel` asks `IsFan(psFacade)` first (it compares pointers properly), or `SFacade` carries its own
index. Sure it is wrong; effect unlikely to be seen. Keeps.

**1.2 `CityArea.cpp:318-332`, `CCityArea::FindShown` — "not found" and "the first" are the same answer, index 0 is never looked at, and an empty list underflows.**
```
for (ui = masShown.NumElements() - 1; ui > 0; ui--)
...
return 0;
```
With `masShown` empty, `ui` starts at `SIZE_MAX` and `Get` runs off the array. I followed the one caller
(`AddProp`, :717): the prop's own level always adds its shown entry first, so today it is always found. It is
latent: a caller that misses gets the looks of shown 0 with no sign of it. Do instead: `for (ui = n; ui > 0; ui--)`
on `ui - 1`, and return `SIZE_MAX` (or assert). Sure, latent. Keeps.

**1.3 `CityArea.cpp:72-76`, `CCityArea::Class` — `U_Data` for members that hold pointers.**
```
U_Data(CAreaDepths, mcDepths);
U_Data(CAreaGlow, mcGlow);
U_Data(CAreaSteps, mcSteps);
U_Unknown(CAreaDrawer, mcDrawer);
U_Data(CArrayTemplate<SAreaPicture>, masShown);
```
The house rule: a non-`CObject` field holding pointers is `U_Unknown`; `U_Data` is for pointer-free data. All four
`U_Data` members hold pointers (`mpcStore`, `mpcProps`, `mpcGrid`, array storage). The area is transient and
`Save` returns false, so nothing is written wrongly today. Make all four `U_Unknown`. Sure against the rule. Keeps.

**1.4 `ChangingPictures.cpp:58-60` — the compile-time checks of the frame array and of `SChangingPixel` miss three things.**
- `acFrames[CHANGING_FRAMES_MOST]` (:314, :374): the assert lists eight frame counts but not `EMBER_OUT + 1`
  (:404) nor `WA_Max` (:383). Both fit today (9 and 3 of 20).
- `SChangingPixel::uiX` is `uint8` (`sPixel.uiX = (uint8)x`, :465). Only the height is asserted (:60). A changing
  prop wider than 255 pixels would wrap silently. I did not find the widest changing prop: unsure whether one is.
- `SChangingPicture::bTube` is not set by `Reach` (:117-131); it is only read for `PC_Neon`, which sets it (:410).
Add the two counts to the assert, assert the width in `AddFrames`, set `bTube = false` in `Reach`. Sure (latent). Keeps.

**1.5 `PictureReader.cpp:103-113`, `CPictureReader::Get` — never returns for an index past the end, and gives a killed picture for one already dropped.**
```
while (uiPicture >= muiEnd)
{
	ReadMore();
}
```
When `uiPicture >= masPictures.NumElements()`, `muiEnd` stops at the count and the loop never ends. For
`uiPicture < muiFirst`, `bRead` is still true and `&cPicture` is returned after `Drop` killed it (width 0). The
header says "got in the order that they were added in", so both are misuse; neither is checked. Return NULL for
both. Sure, latent. Keeps.

**1.6 `AreaDrawer.cpp:125-127, 151-153` with `:277, :285` and `RunPicture.cpp:83-89` — every `CRunPicture` is `Init`ed twice with no `Kill` between.**
`WantPicture` calls `Init()`, then `MakePicture` calls `Init(pcColours, ...)`, whose first line is `Init()`
again. Empty arrays hold no memory, so nothing leaks. It breaks the Init/Kill pairing, and it would leak the day
`Init()` allocates. Do instead: rename the second to `Make(...)` without the inner `Init()`, as `Remake` already
is. Sure. Keeps.

**1.7 `AreaGlow.cpp:608-624` and `:764` — `SGlowReach` keeps raw pointers into two arrays that later calls can grow.**
`psReach->psSign` points into `masSigns` or `masFrames`, `psLight` into `masLights`. `GetSign` (:127) grows
`masSigns`, `LookAtFrames` (:221) grows `masFrames`. `LightPixels` is public and is called outside `Draw`
(PersonPreview.cpp:391), reading the reaches of the last `Draw`. I traced the viewer's order (CityWindow.cpp
:879-890, :727-748): every growth happens after `CCityArea::Choose` cleared the reaches and before the next
`FindReaches`, so no stale pointer is read today. Nothing but that order protects it. Do instead: the reach keeps
`uiLight` and a sign index plus a flag for which array. Unsure that any sequence breaks it; sure it is unguarded.
Keeps.

Checked and not problems: `psSign->iBright` as a divisor (AreaGlow.cpp:212) is never 0 for a light that was added
(`bLit` needs 12 lit pixels of brightness 130 or more); every frame number `GetFrame` returns is below its kind's
`iFrames`; `SIGHT_SLOPES` 64 covers slope 0x0f with both lean bits; `GetFanPixel`'s source pixel stays in the two
levels for every row of `gasFanPlaces`; `CPictureStore::Init` now inits `masMade` before `LoadFinished`.

---

## 2. Classes, data structures and ownership

**2.1 `size uiPicture` means six things, and callers do the store's arithmetic for it.** (most wanted)
A `size` is, by turns: a store picture (list's, prop's or made); a list index (`GetListed`); a prop-picture index
(`uiPicture - NumPatternPictures()`); a split (`FindSplit`); a "shown" index (`SAreaPicture`); a look. The store's
layout (list, then props, then made) leaks: `uiPicture - mpcStore->NumPatternPictures()` or the reverse is written
at CityArea.cpp:691, :714, AreaDrawer.cpp:192, :281, AreaGlow.cpp:144. `SAreaChange::uiShown` is documented as
"which of what's shown ... or of its lights" (AreaChanges.h:33): one field, two index spaces. `HasWall`, `HasFan`,
`IsGround`, `HasYellowLine`, `HasDoubleDoor`, `AppendName` and `SaveFinished` index the list with whatever they
are given: a prop's number runs off `mpcList` (PictureStore.cpp:704, :719, :781, :1047, :506); `HasGlass`,
`GetDoorSides` and others guard with `IsProp` first, these don't.
Do instead: the store gives `GetPropIndex(uiPicture)` and `FromProp(uiProp)` and `FindSplit` takes a store picture;
the list-only functions take a named `uiListed`. Small wrapper types (`SStorePicture`, `SShownIndex`) would let the
compiler tell them apart. Sure. Keeps.

**2.2 Three caches "by the store's pictures" live in per-area objects.**
- `CAreaGlow::masSigns`, `masFrames`: what a sign's picture gives off. Depends on the store only.
- `CAreaChanges::mcPictures` (`CChangingPictures`): what changes in a picture. Store only.
- `CAreaDepths::macPictures`: a picture's depths. Store only.
Each is rebuilt for every `CCityArea` or `CAreaChanges` (the viewer has one, MakeCity makes its own, tests make
many), and each dies with the area. `CAreaGlow` then does two jobs that split cleanly: members `masSigns`,
`masFrames`, `GetSign`, `LookAt`, `LookAtScreen`, `SumColour`, `TurnRound`, `LookAtFrames` are "sign lights by
picture"; `masLights`, `masReaches`, `mauiLight`, `mcHeadlights`, `Shed`, `Light*` are the area's light map.
`CAreaDepths` is likewise "depth pictures by picture" plus "the area's two depth planes". Do instead: one
`CPictureFacts` (or three small classes) owned beside the store, holding depths, changes and sign lights; the area
classes point at it. Sure they are store-level; the move keeps what is drawn.

**2.3 The order an area's helpers must be called in is written in two programs, and differs.**
CityWindow.cpp:879-890 and :727-748, and MakeCity.cpp:410-427, both write: `area.Choose`, then `changes.Find`,
`doors.Find`, (`fans.Find`), `sways.Find`, `panes.Find`; and per frame `changes.Choose`, `doors.Choose`,
(`fans.Choose`), `sways.Choose`, `movers.Find`, `marks.Find`, `panes.Choose`, `smoke.Find`, `area.Draw(chain)`.
MakeCity has no fans step. Each helper keeps indexes into `masShown`, `masLooks` and the glow's lights that die at
the area's next `Choose`; nothing checks that `Find` was called again. Do instead: one library class (say `CAreaScene`) owns the area and the helpers and has `Choose` and `Draw`.
Sure the sequence is duplicated. Whether MakeCity's missing fans is meant: don't know.

**2.4 Four lazy caches, each "if empty then make", none locked (see section 0).**
`CPictureStore::GetColours`, `CAreaDepths::MakePicture`, `CPropPictures::GetPieces`, `CChangingPictures::Get`.
Safe only because `FindSources` and `MakeFrames` hand each thread different pictures. Do instead: split each into
`Make(i)` (may run on a thread, asserts it is empty) and `Get(i)` (const, asserts it is made), so a second maker
or an early reader fails loudly instead of racing. Sure. Keeps.

**2.5 Pointers into growing arrays are returned with no word on how long they last.**
- `CPictureStore::GetColours` returns `&masPictures.Get(i)->cColours`; `FindMade` (PictureStore.cpp:161) grows
  `masPictures`, and `FindShownCell` and `FindPart` call it. Every holder I opened (ChangingPictures.cpp:322,
  PictureScreen.cpp:120, :181, :279, PictureStore.cpp:225) makes no such call while holding it. The header doesn't
  say the rule.
- `CAreaDepths::GetPicture` / `MakePicture` return into `macPictures`, which `Reach` grows.
- `CChangingPictures::Get` says it at AreaChanges.cpp:129 ("only until the next is asked for").
- `CPictureStore::GetMade`, `CAreaGlow::GetSign`, `GetLight`.
Do instead: `CArrayTemplatePtr` of heap objects for the picture arrays (as `CAreaDrawer::mapcPictures` already
is), so a picture never moves; then 1.7 and this go away together. Sure. Keeps.

**2.6 The same facts of one shown thing are kept in four structs.**
`SAreaPicture` {uiPicture, uiWhole, sPlace, iDepth, uiX, uiY, uiLevel}; `SAreaItem` {pcPicture, sPlace, iDepth,
uiWhole, uiShown}; `SAreaLight` {uiPicture, sPlace, iDepth, ..., uiX, uiY, uiLevel}; `SAreaChange` {uiPicture,
uiShown, uiX, uiY, uiLevel, ...}. `CCityArea::AddPicture` (CityArea.cpp:243-244) passes the same five values to
`mcDrawer.Add` and to `AddShown`. Do instead: a small `SAreaCell` {uiX, uiY, uiLevel} used by all three (it also
answers the analyser's notes at AreaChanges.cpp:157, :163, AreaGlow.cpp:436 and AreaChanges.h:76); `SAreaItem`
keeps only `pcPicture` and `uiShown` plus the place where a piece differs. Sure. Keeps.

**2.7 `SSignLight` is two structs.**
`bLooked`, `uiFront`, `iFrames`, `uiFrames` are facts of a picture, found once. `bLit`, `iBright`, `iLit`,
`sMiddle`, `sHalf`, `iDepth`, `iReach`, `iBehind`, `iMost`, `aiColour`, `uiTurn`, `bScreen` are the light in one
frame. `masFrames` stores the whole struct per frame with the first group unused (AreaGlow.cpp:207 zeroes it).
Split into `SSignPicture` and `SSignLight`. Sure. Keeps.

**2.8 `SAreaStep` is three structs told apart by index range.**
A lot uses `iNear`, `iNearest`; a line uses `iFrom`, `iTo`, `iHeight`, `iGround`, `bAlongX`; a crossing and the
"over" use `auiOf`. Which one an entry is, is `ui < muiLots`, `< muiLots + muiLines`, `== muiOver`, else
(AreaSteps.cpp:301, :314, :359). `iSteps` is the only per-view field; the rest never changes after `Make`. Do
instead: three arrays (or a kind field), and the per-view `iSteps` in its own array, so `Make`'s part can be
shared and const. Sure. Keeps.

**2.9 `CPictureStore`: parallel arrays, and facts worked out again on every question.**
`mauiParts[i]`, `mauiSlabKinds[i]`, `masPictures[i]` and the list's `SCityPicture[i]` are four arrays by one
index. `HasWall`, `HasFan`, `HasGlass`, `HasFarGlass`, `GetDoorSides`, `GetShutterSides`, `HasDoubleDoor`,
`HasYellowLine`, `IsGround` each turn the pattern and search the facades again (PictureStore.cpp:700-1064); they
never change for a listed picture. For props, `SStoredPicture` is an empty place-holder whose `bFinished` copies
`mcProps.Get(ui)->bFinished` (:73). Do instead: one `SListedPicture` {uiParts, uiSlabKind, flags, door sides,
shutter sides} filled in `LookAtList`. Sure. Keeps.

**2.10 `CFacades` holds four unrelated painted things, and finds each by a linear search.**
Walls with fans and shutters (`masFacades`, `masFans`, `masShutters`, by style), and grounds, insides and plains
(by fine kind). `GetGround` (Facades.cpp:1143) scans `masGrounds` for every top pixel of every guide; each element
is 12.8 KB, so the scan touches a new page per step. `Find` (:1059) compares 128 bytes per facade, twice over, with
each `SFacade` about 23 KB apart; `FindGuideWalls` calls it six times per guide. Do instead: an index by kind
(`FK_Max` entries) for grounds, insides and plains; keep `auiKinds` apart from the pixels and hash it. Split the
by-kind three into their own class. Sure. Keeps.

**2.11 Things that belong in another class.**
- `CAreaMarks::masSmashed` and `MakeSmashed` (AreaMarks.cpp:66): a shop's smashed window, loaded here, used only by
  `CAreaPanes` ("as CPanePictures has them", AreaMarks.h:86). Belongs with the panes' pictures. Likely.
- `CAreaChanges::FindRoom` (AreaChanges.cpp:176) writes `SAreaLight::uiCells`, `uiSouth`, `uiEast` straight into
  the glow's array. The room mask is a question for `CCityRooms`; the glow should take it through a setter. Sure.
- `GetMoverPlace` (AreaMovers.cpp:191) is `pArea->GetPlace(0, 0, 0)` plus a walk place; `AreaMarks` includes
  `AreaMovers.h` only for it. It is a `CCityArea` method. `GetPlace(0, 0, 0)` is asked 9 times in 4 files; the
  area could keep it from `Choose`. Sure.
- `CPictureStore::GetIndex` (PictureStore.cpp:366) subtracts `mpcList->Get(0)`: the list should give the index.
- `CCityArea::Move` (CityArea.cpp:901) reads no member but `mpcGrid`; with `GetMiddleShown` it inverts
  `GetScreenPlace` by hand (:794, :918). Both belong beside `GetScreenPlace` as `GetCellAtScreen`.

**2.12 The view is four numbers passed together, kept in two classes.**
`sMiddle, iLevels, sOffset, iGround` go to `Show`, `Choose`, `CAreaSteps::Find`, `FindLines`; `CCityArea` keeps
`msMiddle, msOffset, miLevels, miGround` and `CCityView` keeps the same four (CityView.h). One is "wanted", the
other "drawn", which is fair; a `SAreaView` struct would say so and make `view != drawn` one comparison. Sure.

**2.13 The area's size is kept four times.** `CAreaDepths::miWidth/miHeight`, `CAreaGlow::miWidth/miHeight`,
`CHeadlights`, and the image; `CCityArea::GetWidth` asks the depths, `GetMiddleShown` asks the image (:793). Minor.

**2.14 `GetSightLines`' table (Guide.cpp:786) is a process-wide cache with no owner and no `Kill`.** By design
("kept until the program ends"); it is the one allocation in this part that no Init/Kill pair covers, and a leak
checker will list 64 slopes' worth. A `KillSightLines()` for the programs' exits would close it. Sure. Keeps.

**2.15 `CPictureReader` switches a global (`ObjectsLocking`) on and off (PictureReader.cpp:148, :72).** A second
reader made while the first is alive sees locking on and leaves `mbLocking` false; if the first is killed first,
locking goes off under the second's threads. Unsure that two ever overlap.

---

## 3. Duplication

**3.1 Look 0 and frame 0 are the same pixels.** `SChangingPicture`'s "first frame is the picture itself"
(ChangingPictures.h:68; `WA_Lit`, window, neon, screen frame 0 are all untouched copies). `CRunPicture::AddFrames`
(RunPicture.cpp:260) stores `iFrames + 1` looks, and `CAreaChanges::Choose` sets `uiLook = iFrame + 1`
(AreaChanges.cpp:516). So every changing picture keeps one whole extra copy of its pixels, and look 0 is used only
before the first `Choose`. Store frames 1.. and use `uiLook = iFrame`. Likely (I checked each `Make...`; the
building fans' frame 0 is redrawn with turn 0, which should equal the picture). Keeps.

**3.2 "Which columns can be on a screen" is written twice.** CityArea.cpp:873-887 and PictureScreen.cpp:49-63:
the same `iAcross`, `iUp`, `iDown` sums and the same two loops, and the same corner sum as `CCityArea::GetPlace`
(:220-229). Three walkers of one column's levels and props follow: `CCityArea::AddColumn`,
`CPictureScreen::AddColumn`, `CPictureStore::DrawCell`/`DrawProps`. One helper giving the rows' x ranges. Sure. Keeps.

**3.3 `Kill(); Init(w, h);` on a picture: about 16 places.** Facades.cpp:265, :307; Guide.cpp:1205, :1209, :1268;
PictureStore.cpp:1241, :1282; and PropPictures, LiftPictures, VehiclePictures, TurningPictures.
`CPixelPicture` needs `ReInit(iWidth, iHeight)`. (`ChangingPictures::LookAt` :327-328 also copies the picture into
16 frames that `DrawTurnedGuides` at once kills and redraws.) Sure. Keeps.

**3.4 Two pi, six ways.** `ONCE_ROUND` lives in ColourPicture.h:35 and is used in 6 files; `2.0f * N_PI`
(AreaChanges.cpp:392), `6.2831853f` (CityFans.cpp:620), `FAN_ROUND_ONCE` (FanDrawer.cpp:38), `2.0f * 3.14159f`
(CitySmoke.cpp:522), `2.0f * 3.14159265f` (Headlights.cpp:96). One name, in a maths header. The values differ in
the last digits, so floats may move by a bit: don't know.

**3.5 `MixNumber` (AreaChanges.cpp:75) is the library's general hash, declared in AreaChanges.h, used by 14
files.** Beside it, bare `* 2654435761u >> n` at AreaGlow.cpp:709 and ChangingPictures.cpp:703. Move it to a
general header (with `GetOwnNumber`). BaseLib's `HashMix32` is a different function: swapping would change what
flickers when. Moving keeps.

**3.6 `CRunPicture::DrawRows` and `DrawNearer`** (RunPicture.cpp:306, :357) share the row clip, the run walk and
the left/right clip (the analyser's 76 %). One inline "for each run in the band" with the per-run body differing.
`uiRuns = NumElements(); mauiRows.Add(&uiRuns);` is written four times (:92, :96, :143, :169). Sure. Keeps.

**3.7 `LookAt` and `LookAtScreen`** (AreaGlow.cpp:307, :352) both draw the picture's depths and build an "on"
mask, and `LookAtFrames` calls one of them per frame (:210, :218): up to 9 ray-cast depth pictures and masks for
one sign, all equal. Draw depths and mask once and pass them. Sure. Keeps.

**3.8 `GetDoorSides` / `GetShutterSides`** (PictureStore.cpp:970, :1005) are one function with a different place
along the side and a different test. `psPicture = mpcList->Get(GetListed(...)); psPattern = ...` opens five
functions. `SaveFinished` is `SavePainting` after an exists check; "Finished", "Guides", "Sheets", "Masks" are in
`gaszPaintingFolders` and again as literals (:58, :522, :559, :1445-1447). Sure. Keeps.

**3.9 Helpers that exist and aren't called.** `IsAlongX` (CitySides.h:34): Guide.cpp:846, :847, :861, :922,
AreaMarks.cpp:234. `IsSeenSide`: AreaGlow.cpp:142 `(uiTurn == CS_East) || (uiTurn == CS_South)`. Sure for
`IsAlongX`; likely for `IsSeenSide` (same value; check the meaning reads right).

**3.10 "Lit" thresholds under three names.** `SIGN_BRIGHT 130 / SIGN_COLOURED 50` (AreaGlow.cpp:27-28) and
`SCREEN_BRIGHT 130 / SCREEN_COLOURED 50` (ChangingPictures.cpp:36-37) are the same numbers for the same test
(`IsLitColour`); `GLOW_BRIGHT 145 / GLOW_LEAST 60` is a third. Unsure that the first two are meant to be one rule.

**3.11 `(psCell != NULL) ? psCell->uiRoom : CITY_NONE`**: AreaChanges.cpp:162, :188, :198 and CityFans.cpp:244.
`CCityRooms` has no "room at a cell" function; add it. Sure. Keeps.

---

## 4. Reuse and elegance

**4.1 One table by `EPictureChange` replaces two switches and a list.** `LookAtProp` (ChangingPictures.cpp
:376-417 and :420-432) picks the kind and frame count, then switches again for the maker; `CAreaChanges::Find`
(AreaChanges.cpp:161) lists the kinds that go by a room's light, and `GetFrame`'s cases use it. A row per kind:
frames, "goes by its room", maker. That is what the analyser's CoChange note at AreaChanges.cpp:424 sees. Sure. Keeps.

**4.2 `GetMarkedWall` (AreaMarks.cpp:131) is a 26-case switch on fine kinds.** It is a column of the kinds' table.
Same for `IsRailing` and `IsFence` (Guide.cpp:333-337): a `KIND_` flag. Sure. Keeps.

**4.3 `gasFanPlaces` (Facades.cpp:151) is keyed by building style,** as `gasBuildingStyles` is: three more
columns there, and `AddFan`'s search goes. Sure. Keeps.

**4.4 `DrawGuide` takes 11 parameters, `IsHitInCell` 9, `FindGuideHit` 8.** `psPattern, psWalls, ePart, uiSlope,
psGlass` travel together down the whole ray-caster: one `SGuideSight` struct. Sure. Keeps.

**4.5 AreaChanges.cpp holds two topics.** Lines 28-66 and 243-415: when a thing flickers (pure functions of own
number and tick, three of them exported). Lines 101-238 and 420-545: the area's list of changes. The first is
reusable (`CAreaPanes` already calls `GetWindowFrame` and `GetShopFrame`) and should be its own file.

**4.6 Colour arithmetic** (`GetColourHue`, `GetBrightest`, `GetSpread`, `IsLitColour`, `SetAlpha`, `ScaleColour`,
`MixColour`, `GetColour`, ColourPicture.cpp:230-353) is general and sits with a picture class; SupportLib's
`ColourARGB32` is its home, or a `Colours.h` here.

**4.7 Small.** `CAreaEnlarger::Draw` works out `iFirst` and then shares rows from 0 (AreaEnlarger.cpp:83-85);
`GetGaugeLevelsAt` loops where a division would do; `CCityArea::AddColumn` asks `IsCut` twice and `GetLevelsAt`
several times per level (CityArea.cpp:534-536).

---

## The analyser's notes for these files

True and worth doing: AreaChanges.cpp:157, :163, :188, :424; AreaChanges.h:76; AreaDrawer.h:90; AreaGlow.cpp:436;
AreaMarks.cpp:234; AreaSteps.h:70; CityArea.cpp:531 (the corner added to a place, four times); FineKind.h:63;
Facades.cpp:266; Guide.cpp:846, :847, :861, :922 (all four HelperBypassed are true); Guide.cpp:982, :1035;
Guide.h:71; PictureList.h:58 (pattern, turn and slope are one key: `GetPictureKey` already packs it);
PictureStore.cpp:516, :983, :1384; RunPicture.cpp:92, :306, :357; CityFormat.h:62.
True, small: PictureStore.cpp:281 and FinePattern.cpp:183 ("the kind at a place on a side"); AreaGlow.cpp:250;
ColourPicture.cpp:76 (the other copy is the PaintCity tool's, which keeps opacity).
False: Guide.cpp:1286 (`sColour` is set on the first turn of the loop, `i == 0`); AreaDrawer.cpp:59 (a kill-all
loop like any other); PixelPicture.h:165, :248 (two four-line loops).
Not worth acting on: the DataClumps at AreaDepths.h:56, AreaGlow.h:124, :125, CityArea.h:108, ColourPicture.h:46,
Facades.h:158, RunPicture.h:69, AreaChanges.h:60.

---

## Ownership, one line per class

| Class | Owns | Only points at | Must outlive it |
|---|---|---|---|
| `CPixelPicture<M,CLEAR>` | its pixels | - | - |
| `CColourPicture`, `CDepthPicture` | as above | - | - |
| `CRunPicture` | runs, row starts, colours of every look, depths | - (copies from the pictures it is made from) | - |
| `SAreaRows` | nothing | the image's, depths' and moved-depths' rows | the area, for one band |
| `CPictureList` | the list and its two maps | - | the grid during `Gather` only; must not be gathered again while a store lives |
| `CPictureStore` | `mcProps`, `mcFacades`, `mcSlabs`, list/prop/made colours, made table, parts and slab kinds, problems text | `mpcGrid`, `mpcList` | grid, list |
| `CFacades` | every painted wall, ground, inside, plain, fan, shutter | - | - |
| `SFacadeLook` | nothing | `pasLaid` (a slab's pixels in `CGroundSlabs`) | the store, for one draw |
| `CChangingPictures` | per store picture: changing pixels and their colours | `mpcStore`, `mpcProps` | store, prop table |
| `CPictureReader` | file names, up to 8 read pictures, its worker threads; a global lock switch | - | - |
| `CPictureScreen` | its picture, cells, owner map | `mpcGrid`, `mpcStore` | grid, store |
| `CCityArea` (a `CObject`) | `mcDepths`, `mcGlow`, `mcDrawer`, `mcSteps`, `masShown`; holds `mpImage` | `mpcGrid`, `mpcStore` | grid, store, the threads |
| `CAreaDepths` | depth picture per store picture; two depth planes | `mpcStore` | store |
| `CAreaGlow` | sign light per picture and per frame; lights; reaches; light map; `mcHeadlights` | `mpcStore`, `mpcProps`; reaches point into its own arrays | store, prop table |
| `CAreaDrawer` | every `CRunPicture` (heap, `SafeKill`ed); items; looks; wanted lists | `mpcStore`, `mpcDepths`, `mpcGlow`, `mpcThreads`; `mpuiColours` and `mpcOver` for one `Draw`; `SAreaLook::pcInstead` (owned by whoever set it) | store, depths, glow, threads; whoever set `pcInstead`, until the next `Clear` |
| `CAreaOver` | - (interface) | - | - |
| `CAreaSteps` | steps, the cells' map | `mpcGrid` (set by `Make`, not `Init`) | grid |
| `CAreaChanges` | `mcPictures`; its two change lists (indexes into the area) | `mpcRooms`, `mpcStore` | rooms, store; valid until the area's next `Choose` |
| `CAreaMarks` | sheet, smashed-window pixels, marks, cracks | `mpcGrid`; `mpcOver` (next in the chain, set by `Find`) | grid; the next drawer until the next `Find` |
| `CAreaEnlarger` | nothing | source and destination pixels | both images |
| Guide.cpp's sight lines | a static table, never freed | - | - |

## Where each file belongs

| File | Topic |
|---|---|
| PixelPicture.h | pictures: the pixel grid template |
| ColourPicture | pictures: colour picture and PNG. Three topics: the class; colour arithmetic; file names and sheet boxes (and `ONCE_ROUND`, which belongs in none) |
| RunPicture | area drawing: a picture as runs, and a band of rows |
| Guide | two topics, should be two files: screen places and sizes (`CELL_HALF_WIDTH`..., `GetScreenPlace`, `CDepthPicture`), included by 17 files; and the guide ray-caster. `DescribeSeen` (words for the painter) goes with the store's `WriteForPainting` |
| Facades | two topics: the sheets written for painting (lines 31-394); `CFacades`, the painted surfaces read back |
| PictureList | picture store: which pictures a city needs |
| PictureStore | picture store. `WriteForPainting`, `DrawSheet`, `DrawMask`, the folders (lines 1224-1457) are the painting workflow and would sit with PictureScreen |
| PictureReader | pictures: reading PNGs on threads |
| PictureScreen | painting workflow (cutting tiles from a painted screen) |
| ChangingPictures | picture store: what changes in a picture (per store picture; see 2.2) |
| CityArea | area drawing: what is on an area |
| AreaDrawer, AreaDepths, AreaGlow | area drawing |
| AreaSteps | area drawing: how many levels are shown where |
| AreaChanges | two topics: flicker timing; the area's changes (4.5) |
| AreaMarks | area drawing: shot marks (and the smashed window, which is the panes') |
| AreaEnlarger | viewer: scaling an area onto a window |
| ViewFit, LevelGauge | viewer layout arithmetic; two tiny files that are one topic, with CityView |
