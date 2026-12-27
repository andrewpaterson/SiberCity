# F: props — review

Files: `Props.h`, `Props.cpp`, `PropBoxes.h`, `PropBoxes.cpp`, `PropGroups.h`, `PropGroups.cpp`, `PropPlacer.h`,
`PropPlacer.cpp` (all in `Libraries/SiberCityLib`). All read from top to bottom, but for `PropBoxes.cpp`: lines 1-1039
and 12077-12477 read, four samples between, and every one of its lines matched against the table rows' form by a
script (below).

**The files changed while I read.** Somebody is applying the analyser's fixes in the working tree (uncommitted):
`Props.cpp` now calls `StringCompare`, and `PropBoxes.h` has gone from `PropPlacer.h` into `PropPlacer.cpp`,
`PropGroups.cpp` and `StreetFittings.cpp`. Line numbers below are the working tree's as I finished (`Props.cpp`,
`PropGroups.cpp` and `PropPlacer.cpp` one line later than at HEAD, `PropPlacer.h` one earlier). Search for the quote.

Nothing was built or run. What I checked by script, reading only: the enum's numbers against `gasThings` (in step,
788 things, 1,064 props, ends exactly at `PR_OtherColours`); `gasBoxes` (11,532 rows, sorted by prop, every prop's rows
together, every boxed prop has some, highest z 22); `gaszPropNames` (75 names, `PR_Boxed` is 75); the longest name.

Counts: 6 problems, 8 duplications, 10 smells and elegance, and the analyser's 9.

---

## Problems

### P1. `PropGroups.cpp:144` `gasGroundGroups`, "ground mast" — a gap of one fine cell in the mast
Problem (wrong number in a table). Likely. **Changes behaviour** (that group's upper two things go one fine cell lower).

```cpp
{"ground mast", ...
    {{PR_LatticeMast, 0, 0, CS_North, 0}, {PR_LatticeMast, 0, 0, CS_North, 22}, {PR_MastTop, 0, 0, CS_North, 43}, ...
```
The lattice mast is 21 fine cells high: all four of its boxes end at z 21 (`PropBoxes.cpp`, `{PR_LatticeMast, {2, 2, 0}, {3, 3, 21}, ...`),
and its model is `lattice(4, 4, 1.9, 1.9, 0, 21, 3)` (`scripts/propmodels/roofs.py:162`). The roof's group has it right:
`{PR_MastTop, 0, 0, CS_North, 21}` (`PropGroups.cpp:54`). On the ground the second mast starts at 22 and the top at
43 (22 + 21), so there is a cell of air between the first mast and the second. Nothing needs the gap: `HasRoom` only
refuses cells that overlap. Should be 21 and 42. I could not look at a picture to see it; the numbers are certain.
S7 is the cure for the kind of slip: `uiUp` is a hand copy of the height of the thing beneath.

### P2. `PropGroups.cpp:543` and `:569` `CPropGroups::PutOnGround` — two things that are right only for today's tables
Problem (latent). Certain of the code; no input in today's tables goes wrong. Keeps behaviour if mended.

(a) The check that a whole group fits works out an item's cells another way than the loop that puts it:
```cpp
sSize = GetThingSize(psItem->uiProp, CS_North);
...
iX = x + (bTurned ? psItem->uiY + j / sSize.x : psItem->uiX + j % sSize.x);
```
It takes the thing's size turned north whatever `psItem->uiTurn` is, where the second loop asks
`GetThingSize(psItem->uiProp, uiTurn)`. They agree only when the item's turn is north or south, or the thing is square.
An item turned east or west that is, say, 2 by 1 is checked on the wrong cells. The only `bWhole` group ("ground dish")
has 1 by 1 fences and a 2 by 2 dish, so nothing shows. D2's one function for an item's place removes the difference.

(b) `bPut = bPut && ((psItem->uiUp > 0) || IsOpenGround(...)) && (mpcGrid->GetGroundHeight(...) == iHeight);` — an item
that is up on another is put whether or not the one beneath it was, and `GetGroundHeight` is asked of cells nobody
checked are inside the city. Today every such item (`ground mast`, `freight`) is over the group's first item, which is
always there. An item up on the second or later item would hang in the air where that one was left out.

### P3. `Props.cpp:578` `MakeHungProp`, `PR_FireEscape` — arithmetic that does nothing
Problem (dead code). Certain. Keeps behaviour.
```cpp
for (i = 0; i < 7; i++)
{
    FillLevels(pasLevels, i + 1, 1, 1 + i * 2, i + 2 - i / 7, 3, 3 + i * 2, FK_FireEscapeStep);
```
`i` is 0 to 6, so `i / 7` is always 0. The last step's right edge is 8 with or without it, which is the pattern's own
edge. Write `i + 2`.

### P4. `PropGroups.h:41` — `SPropGroup`'s comment has been left above `EGroundPlace`; the class comment is out of date
Problem (comment in the wrong place). Certain. Keeps behaviour.
```cpp
//Things that belong together, the farthest from the viewer first.  The first is always there; any of the others is left out
//where there isn't room.
//The sorts of open ground that have groups.
enum EGroundPlace
```
The first two lines describe `struct SPropGroup`, which is now at line 60 with no comment of its own. Move them back.
And `class CPropGroups` is still "Puts groups of things on a city's roofs" though `FitGrounds` puts them on the ground
too.

### P5. Three limits on the boxed things that nothing checks — `Props.h:916`, `PropBoxes.cpp:12393`, `scripts/propmodels/models.py:74`
Problem (latent). Certain of the limits; none is passed today. Keeps behaviour.
- `char szName[24];` and `snprintf(psShape->szName, sizeof(psShape->szName), ...)` cut a longer name without a word.
  The longest today is exactly 23 (`"neon blade words violet"`). A thing of two parts with a name that long would
  lose " one" and " two" and both parts would have one name, which is also the picture's file's. `TestPropShapes`
  would catch two names the same, but not one name cut short.
- `static const char* aszParts[] = {" one", " two", " three", " four", " five", " six"};` is indexed by
  `uiProp - psThing->uiProp`. The biggest things today have six parts (3 by 2). A 3 by 3 thing reads past it.
- `models.py:74` keeps cells with `z < 22`, which is `PROP_LEVELS * PATTERN_SIZE - PROP_FOOT` written as a number;
  `MakeBoxedProp` trusts it and writes `pasLevels[z >> PATTERN_SHIFT]` with no check.

The place for all three is `write_boxes` in `models.py`: `assert len(name) + (6 if n > 1 else 0) <= 23`, `assert n <= 6`,
and the 22 named. In C++, `CPropTable::Add` could compare `snprintf`'s result with the size.

### P6. `Props.cpp:747` `GetPropDesign` and `:768` `GetPlainProp` — a design is taken to be one prop
Problem (latent). Certain of the code; no input today. Keeps behaviour.
```cpp
return (iPick == 0) ? uiProp : (uint16)(gasDesigns[ui].uiFirst + iPick - 1);
...
if ((uiProp >= gasDesigns[ui].uiFirst) && (uiProp < gasDesigns[ui].uiFirst + gasDesigns[ui].iMore))
```
`iMore` counts designs but is added to a prop number. `PR_BusShelter2` and `PR_FoodStall2` are things of two props;
it works because each has only one more design. A third bus shelter (`iMore` 2) would make `GetPropDesign(PR_BusShelter, 2)`
give `PR_BusShelter2 + 1`, the right half of the second. And `GetPlainProp` of a design's second half gives itself, not
the plain one's second half. Either step by the thing's parts (`GetBoxedThing(uiFirst)->iWide * iDeep`) or say in the
comment over `gasDesigns` that a thing with more than one more design must be one prop.

---

## Duplication

### D1. `PropGroups.cpp:276` `PickGroup` and `StreetFittings.cpp:157` `PickStreetFitting` — one weighted pick
Duplication. Certain. Keeps behaviour (no random numbers: `iChance` comes in).

The two bodies are the same but for the struct and for `while` against `for`. One function beside `GetChance` in
`BuildingBuilder.h` (both headers include it):
```cpp
//Which of uiCount weights iChance falls in, each uiStride bytes after the one before.  iChance may be anything from 0 up.
//uiCount if they're all 0.
size PickWeighted(const int32* piWeight, size uiStride, size uiCount, int32 iChance);
```
and each of the two becomes
```cpp
ui = PickWeighted(&pasGroups->aiWeights[iWhere], sizeof(SPropGroup), uiGroups, iChance);
return (ui < uiGroups) ? &pasGroups[ui] : NULL;
```
Both keep their names and tests (`TestPropGroups.cpp:187`, `TestStreetFittings.cpp:41`). There is no such helper in
BaseLib or ProceduralLib; I looked.

### D2. `PropGroups.cpp:403-408`, `:546-551`, `:560-565` and `TestPropGroups.cpp:148-155` — where an item of a turned group goes
Duplication. Certain. Keeps behaviour (and mends P2a).
```cpp
psItem = &psGroup->asItems[i];
uiTurn = bTurned ? GetTurnTurned(psItem->uiProp, psItem->uiTurn) : psItem->uiTurn;
iX = x + (bTurned ? psItem->uiY : psItem->uiX);
iY = y + (bTurned ? psItem->uiX : psItem->uiY);
sSize = GetThingSize(psItem->uiProp, uiTurn);
```
This is what the analyser found in `PutOnRoof` and `PutOnGround`; the whole-group check and the test each have a third
and fourth writing of it. One function, public beside `GetTurnTurned` so the test can call it:
```cpp
//An item's north west game cell and its turn when its group's corner is at (x, y), and how many game cells it covers.
uint8 GetItemPlace(const SGroupItem* psItem, int32 x, int32 y, bool bTurned, SInt32Vec2* psCell, SInt32Vec2* psSize);
```
I would stop there. Merging `PutOnRoof` and `PutOnGround` whole needs "is this cell open" passed in (a roof at so many
storeys, or ground of a lot at a height), and a bool or a pointer to a member to choose it would be worse than the
twelve lines each keeps.

### D3. `PropBoxes.cpp:12420-12429` `MakeBoxedProp` — its loop is `FillLevels` (`Props.cpp:466`)
Duplication. Certain. Keeps behaviour.
```cpp
for (z = psBox->auiLow[2] + PROP_FOOT; z < psBox->auiHigh[2] + PROP_FOOT; z++)
    ... pasLevels[z >> PATTERN_SHIFT].auiKinds[GetFineIndex(x, y, z & (PATTERN_SIZE - 1))] = psBox->uiKind;
```
`FillLevels` ("FillPattern for what's higher than a level") is `static` in `Props.cpp`. Declare it in `Props.h` and the
three nested loops become
`FillLevels(pasLevels, psBox->auiLow[0], psBox->auiLow[1], psBox->auiLow[2] + PROP_FOOT, psBox->auiHigh[0], psBox->auiHigh[1], psBox->auiHigh[2] + PROP_FOOT, psBox->uiKind);`.
The same index, `asLevels[z >> PATTERN_SHIFT].auiKinds[GetFineIndex(x, y, z & (PATTERN_SIZE - 1))]`, is also written at
`Props.cpp:914`, `:937` and `:938` (`CPropTable::Add`); a `uint16 GetLevelsKind(const SFinePattern* pasLevels, int32 x, int32 y, int32 z)`
beside `FillLevels` says it once.

### D4. "The same half of a vehicle in another colour" — four writings
Duplication. Certain. Keeps behaviour.
```cpp
GetVehicleProp(GetVehicleKind(uiProp), uiColour) + (IsTail(uiProp) ? 1 : 0)
```
at `Props.cpp:890` (colour 0, for the name), `PropPictures.cpp:285` (colour 0), `BuildingBuilder.cpp:855` (a picked
colour), and `Props.cpp:806-807` in two steps. Add to `Props.h`:
```cpp
uint16	GetVehicleInColour(uint16 uiVehicle, uint8 uiColour);	//The same half of the same kind.
```

### D5. Ranges of `EProp` written out in several files where a named question would do
Duplication. Certain. Keeps behaviour. (This is the part of the analyser's `EnumFactScatter` worth doing.)
- A big screen, `(uiProp >= PR_BigScreen) && (uiProp < PR_Walkway)`: `AreaGlow.cpp:211`, `ChangingPictures.cpp:339`, and
  half of it at `Props.cpp:506`.
- One of the city's own vehicles, `(uiProp >= PR_PoliceCarNose) && (uiProp < PR_Sign)`: `Props.cpp:884`, `:682`, `:692`,
  `PropPictures.cpp:176`, `TestPropPictures.cpp:182`, `TestServiceParking.cpp:65`.
- A shop's sign, `uiProp >= PR_Sign`: `Props.cpp:798`, `:896`, `AreaGlow.cpp:51`, `CityArea.cpp:227`.

`Props.h` already has `IsVehicle`, `IsHung`, `IsWire`, `IsFlat` as one-line functions (`Props.cpp:700-703`). Add
`IsBigScreen`, `IsOwnVehicle` and `IsSign` beside them and call them in those places.

### D6. `PropPlacer.cpp:120` `FindPlace` — how far a slope lifts a prop, written three times
Duplication. Certain. Keeps behaviour.
```cpp
(GetGroundRise(mpcGrid->GetSlope(x, y), (uint8)(psShape->asHomes[uiTurn].x * 2 + psShape->asSizes[uiTurn].x), (uint8)(psShape->asHomes[uiTurn].y * 2 + psShape->asSizes[uiTurn].y)) + 8) >> 4
```
The same, with the prop's corner and size, is at `CityGrid.cpp:510` (`GetPropPlace`, which must agree with this one or
a prop is stored at one height and found at another) and `BuildingBuilder.cpp:996`. One function in `CityGrid.h`:
`int32 GetPropRise(uint8 uiSlope, SInt32Vec2 sCorner, SInt32Vec2 sSize);` — it also gives the `+ 8) >> 4` a home.

### D7. `PropGroups.cpp:325` `FitRoof` and `:447` `FitGrounds` — the same tries, shaped two ways
Duplication and smell. Certain. Keeps behaviour.
```cpp
iPick = GetChance(x, y, GROUP_CHANCES + 10 + i) * 100 + GetChance(x, y, GROUP_CHANCES + 20 + i);
psGroup = PickGroup(gasRoofGroups, sizeof(gasRoofGroups) / sizeof(SPropGroup), psLot->eUse, iPick);
if ((psGroup == NULL) || PutOnRoof(psGroup, x + iPick % 2, y + iPick / 2 % 2, GetChance(x, y, GROUP_CHANCES + 30) < 50))
```
and the same three lines with `GROUND_` at `:468-470`. Round them the two differ for no reason: `FitRoof` asks the
place's chance once and `continue`s, `FitGrounds` asks it again in the `for`'s condition on every try
(`(i < GROUND_TRIES) && (GetChance(x, y, GROUND_CHANCES) < gaiGroundChances[ePlace])`), and puts `(ePlace != GP_Max)`
in the y loop's condition where an `if` before the loops is meant. `FitRoof` checks `psGroup == NULL`; `FitGrounds`
does not, and `PutOnGround` reads `psGroup->bWhole` at once (safe only because `TestGroups` asserts every ground place
has a group). And `FitRoofs` has a function for one lot where `FitGrounds` has the lot's loops inside it.
Make `FitGrounds` the shape of `FitRoofs`/`FitRoof` (a `FitGround(SLayoutLot*)`), with the NULL check. The offsets
`+ 10 + i`, `+ 20 + i`, `+ 30`, `+ 40` mean the same in both and in `PutOnRoof`/`PutOnGround` (`:413`, `:571`): name
them once (`GROUP_PICK`, `GROUP_PICK_LOW`, `GROUP_TURNED`, `GROUP_DESIGN`).

### D8. `Props.cpp` — some twenty mirrored pairs of `FillPattern`, thirteen of them the vehicles'
Duplication and elegance. Certain. Keeps behaviour. (My answer to the analyser's `MakeVehicleProp` finding.)
```cpp
FillPattern(psCells, 0, 2, 2, 1, 4, 4, FK_Wheel);
FillPattern(psCells, 7, 2, 2, 8, 4, 4, FK_Wheel);
FillPattern(psCells, 1, 0, 4, 2, 1, 5, FK_Headlight);
FillPattern(psCells, 6, 0, 4, 7, 1, 5, FK_Headlight);
```
Each second line is the first with `iLeft` and `iRight` taken from `PATTERN_SIZE`. Wheels, headlights and tail lights
(`:277-289`, `:297-300`, `:315-318`, `:324-325`, `:337-340`, `:347-348`, and `FillRearWheels` `:254-255`), the benches'
legs (`:184`, `:229`), the billboard's posts (`:389`), the balcony's and fire escape's ends (`:488`, `:580`), the
walkway's (`:625`). One helper,
```cpp
//A box and the same on the other side of the middle.
static void FillBoth(SFinePattern* psPattern, int32 iLeft, int32 iTop, int32 iBottom, int32 iRight, int32 iFar, int32 iHigh, uint16 uiKind);
```
halves those lines and says that the thing is symmetrical. What the analyser asks for (one function for the car's nose
and the saloon's with nine numbers passed) I would not do: nine bare numbers hide what seven lines show.

---

## Smells and elegance

### S1. The city's own vehicles are described in five places kept in step by hand
Smell (parallel tables). Certain. Keeps behaviour.
- the enum: `PR_PoliceCarNose, PR_PoliceCarTail, PR_AmbulanceNose, ...` (`Props.h:898`);
- `GetVehicleProp`'s switch, `case VK_Police: return PR_PoliceCarNose;` (`Props.cpp:669`);
- `GetVehicleKind`'s `static const uint8 auiOwn[] = {VK_Police, VK_Ambulance, VK_RubbishTruck};` (`:680`);
- `MakePropCells`' shape, `(uiProp < PR_AmbulanceNose) ? (uint16)PR_CarNose : (uint16)PR_TruckNose` (`:806`);
- `CPropTable::Add`'s `aszOwn[] = {"police car nose", "police car tail", ...}` (`:872`), and the names again without
  "nose" in `PropPictures.cpp:151`.

One table in `Props.cpp`, in the enum's order, and all four functions read it:
```cpp
struct SOwnVehicle { uint8 uiKind; uint16 uiShape; const char* szName; };
static const SOwnVehicle gasOwnVehicles[] =	//From PR_PoliceCarNose, a nose and a tail each.
{
	{VK_Police,			PR_CarNose,		"police car"},
	{VK_Ambulance,		PR_TruckNose,	"ambulance"},
	{VK_RubbishTruck,	PR_TruckNose,	"rubbish truck"},
};
```
(`" nose"` and `" tail"` added by `Add`.) A fourth kind is then one row and one pair of enumerators.

### S2. What hangs, what lies flat and what is a wire are known by where a model comes in the Python
Smell (parallel tables across two languages). Certain. Keeps behaviour if the flags repeat today's ranges.
```cpp
bool IsHung(uint16 uiProp) { return ((uiProp >= PR_Balcony) && (uiProp < PR_Walkway)) || ((uiProp >= PR_Posters) && (uiProp < PR_PlaneLush)); }
bool IsFlat(uint16 uiProp) { return (uiProp >= PR_RugStripes) && (uiProp <= PR_FoodTray); }
```
The enumerators from `PR_Boxed` to `PR_OtherColours` are written by `models.py` in the order the models are made, so
these ranges are facts about that order. The scripts' README says so as a rule to remember ("What hangs has two turns
and comes before `PR_PlaneLush`, and its name goes in `HUNG` in `pictures.py`"): three copies of one fact.
`gasThings` is the natural home. A column of flags written by `models.py` (`{PR_Posters, 1, 1, "posters", BT_Hung}`),
from the one list in Python, and `IsHung`, `IsFlat`, `IsWire` (and `IsNeon` in `AreaGlow.cpp`, `IsAtFoot` in
`BuildingFittings.cpp`, which are ranges of the same enum) ask the thing. That wants S3's index from prop to thing
first, or each question is a walk of 788 rows. Bigger than the rest here; worth it only if props are still being added.

### S3. `PropBoxes.cpp` — what it is, and what I would change
Smell / elegance. Certain of the facts; the cost is a guess as I ran nothing. Keeps behaviour.

It is data: two tables and 120 lines of code. `gasThings` (788 rows: first prop, wide, deep, name) and `gasBoxes`
(11,532 rows: prop, low corner, high corner, kind) are 12,320 of its 12,477 lines; five small functions follow.
**Both tables are written by `scripts/propmodels/models.py boxes`** (`write_boxes`, line 63), which in the same run
rewrites `EProp` between `PR_Boxed` and `PR_OtherColours` in `Props.h`. So that part of the enum and the tables are in
step by construction, and I confirmed they are. Three things follow:

1. Neither file says so. A reader who mends a row or adds an enumerator by hand loses it at the next run. Put a line
   over each table and over `PR_Boxed`. **Take care:** the script finds its places by exact text — `gasThings[] =\n{\n`,
   `gasBoxes[] =\n{\n`, `\n\tPR_OtherColours`, and the whole of the `PR_Boxed,` line with its comment
   (`models.py:79`) — so the notice must not change those, or `models.py` must change with it. Any change to the rows'
   form (S2's flags, a first-box index) is a change to `models.py:71` and `:78`, not to the `.cpp`. `props.pickle` is
   not on this machine, so `boxes` needs `models.py work` first (about a minute, its README says).
2. `GetBoxedThing` (`:12369`) walks `gasThings` from the top on every call, and `GetThingSize` and `GetThingPart` both
   call it: `PutThing` on a thing of one cell is three walks of up to 788 rows. `MakeBoxedProp` (`:12413`) reads all
   11,532 boxes for each prop, 1,064 times in `CPropTable::Init` (12 million compares), and `CCityGrid::Init` builds a
   table of its own each time (`CityGrid.cpp:41`) — `CheckGroupsFit` in the tests makes 154 grids. Both tables are
   sorted by prop (checked), so a binary search in each is enough; or `models.py` writes each thing's first box
   (`uint16 uiBox`) and a `gauiThingOfProp[]`.
3. The form could be a little smaller but not usefully. 173 props (561 rows, 5%) repeat an earlier prop's boxes
   exactly: 104 are neon in its other colours, the rest other designs that "take up what the first does"
   (`models.py:96`) and banks. A "same boxes as" column would save those rows and cost a rule. Leave it. Repeating the
   prop on each row is what makes the table searchable by name; leave that too.

No helper is repeated inside the file. Outside it: D3 (its fill loop), and `((uiTurn & 1) == 0) ? a : b` for a size
turned, also at `Props.cpp:950`.

The first 75 props (`Props.cpp:142-656`, five `Make...Prop` switches) are the older way to say the same thing in code.
I would not move them into a table: their pictures' sheets are named by a hash of the cells, so every cell would have
to come out the same, and the tree, chimney and tank are rounds, not boxes.

### S4. `gaszPropNames[PR_Boxed]` (`Props.cpp:28`) — 75 names by position, 25 of them counted out by hand
Smell (parallel table). Certain. Keeps behaviour.
```cpp
static const char*	gaszPropNames[PR_Boxed] =
...
	"blade sign one", ... "tall sign three", "screen one left", "screen one right", ... "screen six right",
```
The array is sized by the enum, so one name too few compiles and leaves a `NULL` that `snprintf("%s")` is given
(`:898`). And the blade signs, tall signs and screens are spelled out to match `PROP_BLADE_SIGNS`, `PROP_TALL_SIGNS`
and `SCREEN_SHOWS` in `Props.h`: change `SCREEN_SHOWS` to 7 and every name from "walkway" on is one prop out, silently.
Declare it `[]` with `static_assert(sizeof(gaszPropNames) / sizeof(gaszPropNames[0]) == PR_Boxed, ...)` (BaseLib uses
`static_assert`), and either assert the three counts beside it or make those names the way the shops' signs are made
(`"sign %d"`, `:902`). The second changes the names, and so the pictures' file names: only the first is free.

### S5. `Props.cpp:870` `CPropTable::Add` — two jobs
Smell. Certain. Keeps behaviour.

Lines 884-903 work out the prop's name (five branches); lines 905-951 measure its cells, move them down to their
lowest and work out its corner in each turn. Cut at the blank line: `void GetPropName(char* szDest, size uiSize, uint16 uiProp);`
beside `GetBoxedName`, which it calls. Then `Add` is the shape alone. In it, `for (x = 0; x < PATTERN_TURNS; x++)` uses
`x` for a turn straight after using it for a fine cell: a local `uiTurn` reads better.

### S6. `PropPlacer.cpp:86` `CPropPlacer::PutThing` — two passes folded into one loop
Elegance. Certain. Keeps behaviour.
```cpp
for (i = 0; bPut && (i < 2 * sSize.x * sSize.y); i++)
{
    //All of it is tried before any is put.
    uiPart = GetThingPart(uiProp, uiTurn, i % sSize.x, i / sSize.x % sSize.y);
    ...
    if (i < sSize.x * sSize.y) { bPut = CanPut(x + i % sSize.x, y + i / sSize.x, ...); }
    else { Put(x + i % sSize.x, y + i / sSize.x % sSize.y, ...); }
```
The `% sSize.y` is there only to make the second lap's index come round, and one `y` has it where the other does not.
Two loops of `sSize.x * sSize.y`, the first returning false, say what the comment says. The part and its height
(`iHeight + ...->iHomeHeight - PROP_FOOT`) are the two lines to share between them.

### S7. `PropGroups.h:37` `SGroupItem::uiUp` — the height of the thing beneath, copied by hand
Smell (a number with no name). Certain. Keeps behaviour unless P1 is mended through it.

`21`, `22`, `43`, `8` in the two tables are the lattice mast's and a container's heights in fine cells, which
`CPropTable` knows (`iHeight`). P1 is one of the four copies gone wrong. Saying instead which item it stands on
(`uiOn`, an index into the group's items, with the height looked up when it's put) removes the numbers and P2b with
them: an item is put only if the one it stands on was. If that is more than is wanted, at least give P1's numbers a
comment saying what they are.

### S8. `PropGroups.h:63` `SPropGroup::aiWeights[LU_Max]` — one array, two enums, rows of three lengths
Smell. Certain. Keeps behaviour.
```cpp
int32	aiWeights[LU_Max];	//How often it's picked: on a roof by what the lot is used for, and on the ground by its EGroundPlace.
```
It is sized by `ELotUse` (19) and, for ground groups, indexed by `EGroundPlace` (9), which fits only because 9 is less
than 19; `PickGroup` takes the index as a bare `int32 iWhere`. Roof rows give 15 of the 19 (the four line uses left to
be 0, as `gaiRoofChances[LU_Max]` at `:35` also does). Ground rows give 9, or 8: `"corner"`, `"bank"`, `"playground"`,
`"washing"`, `"bicycles"`, `"guards"` and a dozen more stop before the Undercroft column, while others write its 0
out (`"steam pipes"`, `"gantry crane"`). A reader cannot tell a meant 0 from a column forgotten when Undercroft was
added. Write the ninth number in every ground row, and add `static_assert(GP_Max <= LU_Max, ...)` by the struct.

### S9. `PropPlacer.h:36-38` — `Put` and `PutThing` take the same five things and mean two heights by `iHeight`
Smell (a name that says one thing in two ways). Certain. Keeps behaviour.

For `CanPut` and `Put`, `iHeight` is where the prop's lowest cell goes ("with its lowest at a height of the city's").
For `PutThing` it is the top of what the thing stands on, and each part goes at `iHeight + iHomeHeight - PROP_FOOT`
(`PropPlacer.cpp:90`). So `Put(x, y, h, uiProp, t)` and `PutThing(x, y, h, uiProp, t)` of a one-cell prop put it at
different heights unless its boxes start at its foot. The comments say so; the signatures do not. Call `PutThing`'s
`iStandsOn` (or `iFoot`) in the header and the body.

### S10. Small things, one line each
Smell. Certain. Keep behaviour.
- `Props.cpp:600` and `:645`: `default:` is used for the last named prop ("The dock", "The tank"). A new prop in either
  range becomes a dock or a tank without a word; the other three switches leave it empty, which `TestPropShapes`
  catches. Write `case PR_LoadingDock:` and `case PR_Tank:`.
- `Props.cpp:466` `FillLevels(..., int32 iRight, int32 iLow, int32 iHigh, ...)`: `iLow` is the far edge in y, between
  `iBottom` and `iHigh` which are z. `FillPattern` calls it `iFar`.
- `PropGroups.cpp:21` and `PropPlacer.cpp:21`: `#include "BaseLib/IntegerHelper.h"`, and neither file calls anything of
  it (no `Greater`, `Lesser` or any other of its functions).
- `Props.h:938` `CPropTable::Find` is called only by tests (`TestProps.cpp:52`, `:78`, `TestServiceParking.cpp:140`).
  It earns its place there (it is how names are proved different), but it is not something the city uses.

`PropBoxes.h` and `PropPlacer.h` are clean. `CPropTable::Add`'s turning of a shape's corner (`Props.cpp:944-947`) I
worked through against `GetTurnedKind` and `GetSidePlace`: right in all four turns. `HasRoom` and `FindPlace` agree
with `CCityGrid::GetPropPlace` on a slope. No pointer into an array is kept across an `Add` in these files.

---

## The analyser's findings

| Where | Check | Verdict |
|---|---|---|
| `PropGroups.cpp:280` (warning) and `:275` (note), with `StreetFittings.cpp:161`/`:156` | DuplicatedCode / NearDuplicate: `PickGroup` and `PickStreetFitting` | **Worth doing.** D1, with the signature. |
| `PropGroups.cpp:402` and `:559` (warnings) | DuplicatedCode: six statements of `PutOnRoof` and `PutOnGround` | **Worth doing**, as the item's place (D2), which is also written a third time in the same function and a fourth in the test. Not as one merged function. |
| `Props.cpp:274` and `:294` (warnings) | DuplicatedCode: seven statements of `MakeVehicleProp`, nine literals | **Not worth doing** as said: a function of nine numbers is harder to read than the lines. The real repeat is the mirrored pairs (D8). |
| `Props.cpp:991` (warning) | HouseCalls: `strcmp` for `StringCompare` | **Worth doing**, and already done in the working tree. Only tests call `Find`. |
| `PropPlacer.h:24` (note) | IncludeHygiene: `PropBoxes.h` | **Worth doing**, and already done in the working tree. Two more of the kind in S10. |
| `PropPlacer.h:37` (note) | DataClump: `x, y, iHeight, uiProp, uiTurn` to four functions | **Not worth doing.** They are one call's arguments, never kept; 31 callers in eight files would each have to build a struct. S9 is the real trouble with the five. |
| `Props.cpp:465` (note) | LongParameterList: `FillLevels` takes eight | **Not worth doing.** It is `FillPattern`'s own list, a box and a kind, and is called with literals some twenty times. Rename `iLow` (S10). |
| `Props.h:39` (note) | EnumFactScatter: 18 functions outside know facts of `EProp` | **Worth doing in part.** The three ranges written in more than one file (D5) now; the rest only with S2's flags. |
| `Props.h:899` (note) | UnusedEnumerator: `PR_PoliceCarTail`, `PR_RubbishTruckTail` | **False** in what it advises. They are real props, reached as nose + 1 (`GetOtherHalf`), and they hold the numbers of what follows; the numbers are the city file's. Deleting them renumbers the file. |
