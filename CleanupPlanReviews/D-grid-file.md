# Review D: the game grid, the city's file and records, and the two programs

Read in full: the 27 library files of `D-grid-file.files`, every `.cpp`/`.h` of `SiberCity/SiberCity/SiberCity` and
`Tools/MakeCity/MakeCity/MakeCity.cpp`. Nothing was edited, built or run.

The working tree already has some of the analyser's mechanical fixes in it, uncommitted (`git diff`): `strcmp` is
`StringCompare` in `CityWindow.cpp` and `MakeCity.cpp`, and the four unused `#include`s are gone (`CityLayers.h`,
`CityPeopleFormat.h`, `FinePattern.h`, `AreaCanvasDraw.cpp`). Line numbers below are of the tree as it is now.

Clean, nothing to report: `ReportLink.h/.cpp`, `CityPlaces.h/.cpp`, `FineKind.h/.cpp` (its table's order and classes are
pinned by `TestFineKindTable`), `CityFormat.cpp`'s functions (16-bit safe as written), `CityWindowTick`, `MapCanvasDraw`,
`MapKeyPane`, `LevelsCanvasDraw`. No pointer into a `CArrayTemplate` is kept across an `Add` on the same array anywhere
in the area, and I found no leak and no uninitialised member.

Counts: 7 problems, 12 duplications, 11 smells / simpler forms.

---

## Problems

### P1. `CityFile.cpp:1021` `CCityFile::AreRegionsGood` reads past the region before it refuses it
Problem. Certain. Keeps behaviour (good files are read as before).

```cpp
for (uiItem = 0; uiItem < REGION_COLUMNS; uiItem++)
{
	if ((pasColumns[uiItem].uiFirstRun > pasColumns[uiItem + 1].uiFirstRun) || (GetGroundLevel(&pasColumns[uiItem]) > GetColumnLevels(pasColumns, pasRuns, (uint16)uiItem)))
```

Only column 0 and column 256 have been checked against `uiRuns` when `GetColumnLevels` walks `uiFirstRun` to the next
column's. A damaged region with `asColumns[1].uiFirstRun = 65535` (and `uiRuns = 10`) passes the first clause for
column 0, and `GetColumnLevels` then reads 65,535 runs, 256 KB from the region's start, before column 1 is refused. If
the region is within 256 KB of the end of the file that is a read off the end of `mauiBytes`. This is the one place the
checker itself breaks the promise in `Load`'s comment ("nothing in one that's loaded is outside its file"). Add the
missing clause: `|| (pasColumns[uiItem + 1].uiFirstRun > psEntry[ui].uiRuns)` before the levels are counted.

### P2. `CityFile.cpp` `IsGood` and its parts: numbers that are let through unchecked
Problem. Certain that they are unchecked; whether each matters depends on who reads the file (today only the tests and
`CCityFile` itself). Keeps behaviour.

Every other number of something is checked, so these read as left out, not chosen:

- `SCityPerson::sCreature.uiHome` (the dwelling a person lives in) in `ArePeopleGood` (`:1403`), where `uiHousehold`,
  `uiPost`, `uiWardrobe` and `uiWorn` beside it are all checked.
- A lot's dwellings: `AreHouseholdsGood` (`:1349`) checks only that `uiFirstDwelling + uiDwellings` is in range, not
  that those dwellings are that lot's (`psHome[psDwelling[d].uiHome].uiLot == lot`). `CCityPeopleRecords::MakeDwellings`
  relies on a lot's dwellings being together ("They're made a lot at a time") and nothing checks it on either side.
- A column's levels against the header's `uiLevels` ("The highest column's"): `GetColumnLevels` sums into a `uint8`, so
  a damaged column of more than 255 levels wraps and passes.
- `SCityNode::uiX/uiY`, `SCityLot::uiDoorX/uiDoorY` (`GetInsideOf` multiplies them into a place) and `uiAlong`:
  `AreRecordsGood`'s own comment says only "the lots, lines and stations are inside the city".
- `SPost::uiWorkplace`, `SItemHolder` (nothing of it), `SCityPropKind::uiHeight/auiHomes/auiSizes`.
- A section's `uiOffset` being a multiple of four (or of a sector for the sector sections), which the format promises
  and which the casts to structs depend on. `AreSectionsGood` (`:888`) checks only that it's inside the file.

### P3. `CityFile.cpp` `WriteCity` narrows without looking, and writes a file `Load` would refuse
Problem. Certain that nothing guards them; a guess that real sizes ever reach them. Changes behaviour only where it now
writes a bad file (it would return false instead).

```cpp
psEntry->uiSector = (uint16)(auiItems.NumElements() >> CITY_SECTOR_SHIFT);
psEntry->uiRuns = (uint16)uiItems;
...
memcpy(&auiFirst[sizeof(SCityHeader)], sParts.asSections.GetData(), sParts.asSections.NumElements() * sizeof(SCitySection));
```

`AddRegions`, `AddProps` and `AddItems` (`:402`, `:441`, `:524`) cast a region's count and its sector number to
`uint16`; `PackPicture` casts `uiBytes`; `AddPropKinds` (`:270`) casts a prop picture's width and height to `uint8`;
`CCityRecords::MakeLot` (`CityRecords.cpp:199`) casts a lot's width and depth to `uint8`. A region with 65,536 items,
more than 32 MB of items, or a canal lot longer than 255 cells comes out wrong and `WriteCity` says it worked. The
`memcpy` into the 512-byte `auiFirst` (`:608`) has no check against `CITY_SECTIONS_MOST`: there are 33 sections today
and the eighth one added after this overruns the stack. Give `SCityFileParts` a `bool bFits`, set it false in one
narrowing helper, check the section count, and have `WriteCity` return it.

### P4. Three files disagree on whether a household can be without a dwelling
Problem. Certain that they disagree; unreachable today (only `CHouseholds::Add` and `Move` set `uiDwelling`, never to
none). Keeps behaviour.

`PersonReport.cpp:104` and `:240` handle it (`"has no home"`, `uiDwelling != BEHAVIOUR_NONE`).
`CCityPeopleRecords::MakeHouseholds` (`CityPeopleRecords.cpp:163`) does not:

```cpp
psHome = masHomes.Get(masDwellings.Get(psHousehold->sHousehold.uiDwelling)->uiHome);
psHome->uiPeople = (uint16)(psHome->uiPeople + psHousehold->sHousehold.uiPeople);
```

and `CCityFile::AreHouseholdsGood` (`CityFile.cpp:1368`) refuses such a file. So either the report's two branches are
dead code, or the first eviction that leaves someone homeless writes through a wild pointer when the city is saved.
Decide which is true and make the three agree. (The same for `uiHousehold != BEHAVIOUR_NONE` in
`CCityBehaviour::PutPeopleInRecords`, against `ArePeopleGood`, which wants every person in a household.)

### P5. The two programs read their arguments differently, and neither checks what it reads
Problem. Certain. Changes what the programs do with a bad command line only; no city changes.

- `CCityWindow::ReadArguments` (`CityWindow.cpp:119`) ignores an option it doesn't know (`--sead 7` shows seed 1's city
  and says nothing) and doesn't step over a value it has used, so the value is then looked at as an option.
  `MakeCity`'s `ReadOptions` steps by two and returns false, which prints the usage. The viewer should do the same.
- `MakeCity.cpp:209`: `psOptions->iMinute = (int32)strtoul(argv[i + 1], NULL, 10);` is not kept inside the day, where
  the viewer's `ReadTime` is. `--minute -5` reaches `CCitySimulation::Init`'s `iMinute % SIMULATION_MINUTES_IN_DAY` as
  -5. `--relief`, `--frames` and `--levels` are unchecked too, and three options use `atoi` where five use `strtoul`.
- `CCityWindow::Snapshot` (`:1404`) drops `SavePNG`'s result, so `--snapshot f --exit` ends with 0 when nothing was
  saved.

### P6. `CityGrid.cpp:199` `CCityGrid::SetPattern` indexes a stack array by a level nobody bounds
Problem. Certain as written; a guess that it can't be reached (one caller outside the grid, and buildings stop at about
45 levels). Keeps behaviour.

```cpp
STurnedPattern	asLevels[CITY_LEVELS_MAX];
iLevels = Greater(GetLevels(x, y), iLevel + 1);
...
asLevels[iLevel] = sPattern;
```

`iLevel` of 255 or more, or below 0, writes outside `asLevels` before `SetColumn` clamps `iLevels`. `GetPattern` has the
guard (`(iLevel >= 0) && (iLevel < CITY_LEVELS_MAX)`); `SetPattern` should return on the same test.

### P7. Comments that say something the code doesn't
Problem. Certain. Keeps behaviour.

- `CityFormat.h:343`: "In a city that nobody lives in yet these have nothing in them." `CITY_SECTION_LOT_HOMES` and
  `CITY_SECTION_ITEM_INDEX` always have an entry for every lot and region (`CityPeopleRecords.cpp:96-99`), and
  `AreHouseholdsGood` refuses a file where lot homes and lots differ in number.
- `CityPeopleRecords.cpp:75`: "Without any people there are the city's lots and homes, and nothing else." The same two.
- `CityRecords.h:29`: "How many of the game cells of its floors a use has for each person who lives there, and who works
  there." `SLotPeople` has only `iCellsEachJob`; who lives there is the rooms' (`CityRecords.cpp:26` says so).
- `CityFile.cpp` `IsNumberOrNone` compares `CITY_NONE` ("No road, lot, block, district, node or edge") for fields whose
  none is `BEHAVIOUR_NONE` (`sDwelling.uiHousehold`, `sPerson.uiPost`, `asTies[].uiWho`, `sPost.uiWho`). Both are
  0xffff, so it works; name the one that's meant, or say once that they're the same.

---

## Duplication

### D1. `CityFile.cpp:384`, `:425`, `:506` `AddRegions`, `AddProps`, `AddItems`: one function three times
Duplication. Certain. Keeps behaviour (same bytes).

Each makes an entry of (sector, count), adds the region's bytes, pads to a sector with

```cpp
while (auiProps.NumElements() % CITY_SECTOR_BYTES != 0)
{
	auiProps.Add(&uiZero);
}
```

and ends with the same two `AddSection` calls. `PadItems` (`:55`) is a fourth copy of the padding loop, tied to
`psParts->auiItems`. Replace with

```cpp
void PadBytes(CArrayTemplate<uint8>* pauiBytes, size uiMultiple);
struct SRegionBlocks { CArrayTemplate<SCityRegionEntry> asEntries; CArrayTemplate<uint8> auiBytes; };
void StartRegionBlock(SRegionBlocks* psBlocks, size uiCount);   //The entry.
void EndRegionBlock(SRegionBlocks* psBlocks);                   //Pads to a sector.
void AddRegionSections(SCityFileParts* psParts, SRegionBlocks* psBlocks, uint16 uiIndexSection, uint16 uiBlocksSection);
```

The three "most in a region" lines (`:405`, `:443`, `:526`: `x = (a > x) ? (uint16)a : x`) are `Greater`, which
`MakeHeader` already uses.

### D2. `CityFile.cpp`: an item's size is stated apart from the array it's the size of, on the way out and on the way in
Duplication. Certain. Keeps behaviour.

```cpp
AddSection(psParts, CITY_SECTION_BUS_STOPS, pcMaker->mcBuses.GetStops()->GetData(), sizeof(SCityBusStop), pcMaker->mcBuses.NumStops(), CITY_SECTOR_BYTES);
```

All 33 `AddSection` calls are of this shape, and `aauiNeeded` in `AreSectionsGood` (`:874`) says the 33 sizes again. One overload takes the
size from the type, so a section can't be written with another struct's size:

```cpp
template<class M>
void AddSection(SCityFileParts* psParts, uint16 uiSection, CArrayTemplate<M>* pasItems, size uiMultiple);
```

(`(NumNodes() > 0) ? GetNode(0) : NULL` at `:470`, `:471`, `:475` goes too if the roads and rooms give their arrays as
the buses do.) On the way in, `(const T*)GetItems(S)` is written 37 times and `FindSection(S)->uiItems` 40, eleven of
them in a loop's condition, each a search of the section table for every item:

```cpp
template<class M>
const M* GetItems(uint16 uiSection, uint32* puiItems);
```

### D3. A region's bytes and a region's block are worked out in several places
Duplication. Certain. Keeps behaviour.

`sizeof(SCityRegionColumns) + uiRuns * sizeof(SCityRun)` is at `CityFile.cpp:404`, `:1011`, `CityReport.cpp:75` (and
`TestCityFile.cpp:107`): `size GetRegionBytes(size uiRuns)` beside the structs in `CityFormat.h`.
`CCityFile::GetRegionColumns`, `GetRegionProps` and `GetRegionItems` (`:738-784`) are the same three lines with two
section numbers changed, and `AreRegionsGood` `:1011`, `ArePropsGood` `:1099`, `AreItemsGood` `:1461` are the same
"is the block inside its section" test:

```cpp
const void* GetRegionBlock(uint16 uiIndexSection, uint16 uiBlocksSection, size uiRegion, uint16* puiCount);
bool        AreRegionBlocksGood(uint16 uiIndexSection, uint16 uiBlocksSection, size uiItemBytes, size uiFixedBytes, uint16 uiMost);
```

### D4. Where a layer's byte is, and adding to one without going over
Duplication. Certain. Keeps behaviour.

`CityRecords.cpp` works a layer's bytes out three times (`:99`, `:286`, `:356`, the last from `msLayerSize` shifted back
up), and `MakePeopleLayers` then indexes by hand what `FindLayerByte` is for:

```cpp
*mauiLayers.Get(CITY_LAYER_JOBS * uiLayerBytes + iY * msLayerSize.x + iX) = (uint8)Lesser(iJobs >> 8, 255);
```

Keep `muiLayerBytes` as a member, and have `MakePeopleLayers` call `SetLayer`. "Add and stop at the top" is written
eight times: `CityLayers.cpp:279`, `:283`, `:377`, `:394`, `:396`, `CityRecords.cpp:314`, and `CityLiving.cpp:297`,
`:304` as `SetLayer(..., Lesser(GetLayer(...) + 1, 255))`. One `void CCityRecords::AddToLayer(uint8 uiLayer, int32 x,
int32 y, int32 iBy)` and one file-static `AddUpTo(M* pui, int32 iBy, int32 iMost)` in `CityLayers.cpp` cover them.

### D5. `CityGrid.cpp:432` `PutVehicle`: the opposite side by hand, three times
Duplication. Certain. Keeps behaviour.

```cpp
sBehind = GetSideStep((ECitySide)((eSide + 2) & 3));
```

`GetOppositeSide(ECitySide)` exists (`BuildingBuilder.cpp:91`) but lives above the grid, so the grid can't call it, and
about twenty more lines across the library write `(x + 2) & 3` too. Move it beside `GetSideStep` in `CityLayout.h` and
call it.

### D6. Rounding the ground's rise to a fine cell, five times
Duplication. Certain. Keeps behaviour.

```cpp
sPlace.z += (GetGroundRise(uiSlope, (uint8)(iX * 2 + sSize.x), (uint8)(iY * 2 + sSize.y)) + 8) >> 4;
```

`CityGrid.cpp:510` and `:591`, `PropPlacer.cpp:120`, `BuildingBuilder.cpp:996`, `FootPaths.cpp:679-680`. The 16 and the
8 are `GetGroundRise`'s sixteenths and nothing names them. Beside it in `CityFormat.cpp`:
`uint8 GetGroundRiseInFine(uint8 uiSlope, uint8 uiHalfX, uint8 uiHalfY)`, and `#define GROUND_RISE_PARTS 16`.

### D7. `CityGrid.cpp:179` and `:385`: "add at the end, or else insert" where insert does both
Duplication of a BaseLib helper. Certain (`ArrayBlock.cpp:449`: "The new element will be at iIndex, at most just after
the last"; `InsertNumAt` takes `iIndex == miUsedElements` too). Keeps behaviour.

```cpp
if (uiAt == psRegion->asProps.NumElements())
{
	psRegion->asProps.Add(&sProp);
}
else
{
	psRegion->asProps.InsertBlockAt(&sProp, 1, uiAt);
}
```

is `psRegion->asProps.InsertAt(&sProp, uiAt);`, and `SetColumn`'s `InsertBlockAfterEnd` / `InsertBlockAt` pair is
`InsertBlockAt(asRuns, iRuns, pasColumns[uiColumn].uiFirstRun)`.

### D8. `CityWindow.cpp:1282` `Key` and `:1356` `TimeKey`: WindowLib's own dispatch by key name, written again
Duplication of a CommonLibraries helper. Certain. Keeps behaviour, but for the M key (below).

`AddComponents` asks for every key (`AddInputAction(IAF_AnyKeyDown, NULL, this, &CCityWindow::KeyDown)`) and `Key` then
finds which by seventeen `StringCompare`s and one `strncmp(szName, "Cursor", 6)`. WindowLib takes the name itself
(`InputAction.h:34` "IAF_KeyDown, //The key or button named", used so in `IntoOblivionApp.cpp:154`). A table of
`{const char* szName; void (CCityWindow::*fKey)(SComponentInputEvent*);}` added in a loop replaces `KeyDown`, `Key` and
`TimeKey`, and the three `return true`s that exist only to skip the `ShowArea()` at the chain's end. M falls through to
that `ShowArea()` and so draws the whole area again to redraw the map: `ShowMapColours(); ShowMap();` is all it needs.

### D9. Where the area is drawn in its canvas is worked out in three places, one of them in the window
Duplication. Certain. Keeps behaviour.

`(sSpace.x - sSize.x) / 2, (sSpace.y - sSize.y) / 2` with `GetDrawnSize` is in `CAreaCanvasDraw::Draw`
(`AreaCanvasDraw.cpp:77`), `InvalidatePart` (`:107`) and `CCityWindow::GetAreaPoint` (`CityWindow.cpp:933-948`), which is
`InvalidatePart`'s sum turned round and belongs with it: `bool CAreaCanvasDraw::GetAreaPoint(Ptr<CCanvas> pCanvas,
int32 x, int32 y, SInt32Vec2* psPoint)`, with one protected `GetDrawnRect(Ptr<CCanvas>, CInt32Rect*)` under all three.

### D10. An hour and minute as "08:30", twice
Duplication. Certain. Keeps behaviour.

`PersonReport.cpp:158` `AppendMinute` and `CitySimulation.cpp:163-166` (`CCitySimulation::AppendTime`) both pad the
hour and the minute by hand. Make `AppendMinute` public (`AppendMinuteOfDay(CChars* pszDest, int32 iMinute)`) and have
`AppendTime` call it after "day n, ".

### D11. `PersonReport.h:33-35`: `psParts` is always `pcPeople->GetParts()`
Duplication (a parameter that repeats another). Certain: all five callers pass exactly that (`CityWindow.cpp:1170`,
`TestCityWork.cpp:355`, `TestCityHomes.cpp:342`, `:347`, `:538`). Keeps behaviour.

```cpp
AppendPersonReport(&szPerson, pcPeople, pcPeople->GetParts(), muiChosen, &asLinks);
```

Drop the parameter from `AppendPersonHome`, `AppendPersonPost` and `AppendPersonReport`; each asks `pcPeople` for it.

### D12. Start-up and shut-down: the same as three sibling apps, and CommonLibraries has no function for it
Duplication. Certain. Keeps behaviour.

`InitCityWindowGlobals`, `KillCityWindowGlobals`, `RunCityWindow` (`CityWindow.cpp:1415-1466`) and the three mains
(`SiberCity_Linux.cpp`, `SiberCity_Windows.cpp`, `SiberCityRef.cpp`) are line for line `MeleeApp.cpp:457-512` and
`Melee_Linux.cpp`, `IntoOblivionApp.cpp:461-...` and `SculptApp.cpp`. CommonLibraries has nothing shared: only the
separate `TypesInit`, `MemoryInit`, `ObjectsInit` and so on. The siblings carry
`//noinspection DuplicatedCode: each program ends what it started, the other way round.` and
`//noinspection DuplicatedCode: SiberCity's window's: each app is rooted while it runs, and they share no base.`, so
it has been looked at and left; SiberCity's copies have no such note, which is why the analyser reports them here.
Inside SiberCity the sequence is written again in `MakeCity.cpp:535` (with `ImageChannelDescriptorInit` and without
`ObjectsFlush`) and, shorter, in `TestSiberCityLib.cpp`'s `main`. Recommendation: nothing to do in
this repository beyond the same note; if it's ever mended it's two functions in CommonLibraries
(`void WindowAppGlobalsInit(void)` / `Kill`, and a `template<class APP> bool RunRootedApp(...)`) for all four apps at
once.

---

## Smells and simpler forms

### S1. `CityFile.cpp` and `CityFile.h` are two things: what writes a city and what reads one
Smell. Certain. Keeps behaviour.

Lines 27-621 are the writer (`SCityFileParts`, `Add...`, `WriteCity`): generator side, needing the maker, the picture
store and behaviour. Lines 624-1479 are `CCityFile`, which needs `CityFormat.h`, `CityPeopleFormat.h` and a
`CBoardPicture`. Because they share a header, anything that only reads a city includes `CityMaker.h`,
`CityPeopleRecords.h` and `PictureStore.h`. Cut at line 622: `CityFileWriter.h/.cpp` (`WriteCity`) and `CityFile.h/.cpp`
(`CCityFile`). `CCityFile` itself is 180 lines of reading and 630 of checking; the ten `Are...Good` could be a
`CCityFileChecker` over a `CCityFile`, which would also let a board's reader leave them out.

### S2. `CityFormat.h`: the contract's sizes are checked by a PC test and not by the compiler
Smell. Certain. Keeps behaviour.

`CityPeopleFormat.h` ends every struct with `DATA_OF_FIXED_WIDTH(SCityTime, 4);` (`BaseLib/DataOnDisk.h`, which needs
only `PrimitiveTypes.h`: "A build where it's another size doesn't compile"). `CityFormat.h`, the header the 16-bit side
compiles, has none: its sizes are in `TestCityFormatSizes` (`TestCityFile.cpp:42`), which runs on the PC only and leaves
out `SCityRun`, `SCityColumn`, `SCityRegionColumns`, `SClassBlock`, `SCityBusStop` and `SCityBusLine`. Put
`DATA_OF_FIXED_WIDTH` after each of the 21 structs. I found no field whose width or packing would differ between
compilers: every field is a `uint8`/`uint16`/`uint32`/`int16`, no enum or bit-field is a field, and every struct is
padded by hand to its largest member.

### S3. `CityFormat.h` uses numbers and an enum it doesn't have
Smell. Certain. Keeps behaviour.

- `PATTERN_SHIFT`/`PATTERN_SIZE` are in `FinePattern.h` (generator side), so `CityFormat.cpp` writes them as digits:
  `GetGroundLevel(psColumn) * 8` (`:118`, where `CCityGrid::GetGroundHeight` writes `* PATTERN_SIZE`), and
  `((uint16)z << 5) | (y << 2) | (x >> 1)` (`:171`). Move the three defines into `CityFormat.h`, which `FinePattern.h`
  includes.
- `SCityLine::uiKind` is "//ELineKind", which is in `CityLayout.h`; a board that includes `CityFormat.h` can't name
  it, and `CCityFile` reaches for `LK_Max` through the maker's headers. Move `ELineKind` beside `ELotUse`.
- `PROP_CLASS_BLOCKS` (`CityFormat.h:417`) and `PROP_LEVELS` (`Props.h:28`) are the same 3, equal only because
  `TestCityFormatSizes` says so: `#define PROP_LEVELS PROP_CLASS_BLOCKS`.
- `SCityPropKind::auiSizes` is packed with a bare `<< 4` (`CityFile.cpp:258`) one line under `auiHomes`' named
  `PROP_PLACE_Y_SHIFT`.

### S4. `WriteCity` changes the city it writes
Smell. Certain. Keeps behaviour as it stands (what's written is set, not added to).

`CCityPeopleRecords` copies the lots and homes so the counts of who lives and works there go in the copy ("The lots and
the homes are the city's own, but with how many live and work there"). But `WriteCity` first calls
`pcPeople->PutInRecords()` (`CityFile.cpp:591`), which writes the layers, traffic and waiting into the maker's own
`mcRecords` and `mcRoads`, zeroing the generator's population and jobs layers on the way. One city state is saved two
ways. Either put the layers, edges and stops in `CCityPeopleRecords` too, or drop the copies; and take `pcMaker` as
`const` in the first case.

### S5. `CCityWindow` (49 members, 1,467 lines) has four jobs that come apart cleanly
Smell. Certain. Keeps behaviour.

- **Arguments** (`ReadArguments`, `ReadPlace`, `ReadTime`, `:119-207`, and `muiSeed`, `miStartMinute`, `miPassMinutes`,
  `miStartWho`, `mszSnapshot`, `mbSnapshotExit`, `miSnapshotTicks`): an `SCityWindowOptions` and
  `bool ReadCityWindowOptions(int argc, char* argv[], SCityWindowOptions* psOptions)` in a file of their own, as
  `MakeCity.cpp` has `SMakeCityOptions` and `ReadOptions`. That also mends P5.
- **What's looked at** (`msMiddle`, `msOffset`, `miLevels`, `miStorey`, `miLevelsOutside`, `muiFollowed`, `mszSight`,
  with `MoveTo`, `SetLevels`, `ChooseLevels`, `ShowStorey`, `SetFollowed`, `GoToPerson`, `GoToPlace`, `GoToPoint`,
  `:1080-1263`): a plain `CCityView` in the library. `ShowStorey` and `ChooseLevels` are the subtlest code in the file
  and can't be tested while they're in a window.
- **The process** (`InitCityWindowGlobals`, `KillCityWindowGlobals`, `RunCityWindow`, `:1415-1466`): the app's file, not
  the window's (D12).
- **The window**: what's left.

Two smaller things in it: `if (mbMade) { mcChanges.Kill(); mcMovers.Kill(); mcStore.Kill(); }` is in `Free` (`:412`) and
`MakeCity` (`:587`), one `KillCity()`; and `Class()` (`:340`) lists `mcMovers` and `mcStore` but not `mcChanges`,
`mcSights` or `mcShown` (a guess that it matters: nothing is saved).

### S6. `CityWindow.cpp:706` `ShowStatus` also shows the person, and so the report is made again every minute
Smell. Certain. Keeps behaviour (what's shown is the same).

```cpp
	mpStatus->SetText(szStatus.Text());
	szStatus.Kill();
	ShowPerson();
}
```

`Simulate` calls `ShowStatus` whenever the city's minute has changed (once a second, and at the fastest speed on
every tick of the window, twenty a second), so
`ShowPerson` builds the description, the report and a new `CRichDocument` and hands it to the rich view each time,
even when nobody is chosen and the text is `CITY_WINDOW_NOBODY_TEXT`. Callers that know call both anyway
(`AreaPressed`: `ShowMovers(); ShowPerson();`). Take the call out of `ShowStatus`, call `ShowPerson` where the person
or the minute changes, and have `CPersonPane::ShowReport` return when the text is what it last showed.

### S7. `CityArea.cpp:252` `AddColumn` and `:220` `IsPropCut`
Smell / simpler form. Certain. Keeps behaviour.

- `mpcGrid->GetLevels(x, y)` is asked twice for every level of every column (a region lookup and a sum of runs each
  time), and `GetPlace(0, 0, 0)` once a column though it's the same for the whole `Show`. Take both once.
- `(x + y) * PATTERN_SIZE * DEPTH_UNITS` (`:282`, `:302`), `(sFine.x + sFine.y) * DEPTH_UNITS` (`:291`, `:294`) and
  `sPlace.Init(sCity.x + sPlace.x, sCity.y + sPlace.y)` (`:277`, `:290`) are each written twice: two locals, and
  `AddPicture` can add `sCity` itself.
- `IsPropCut` knows which props are which by their numbers:
  `((psProp->uiProp < PR_Sign) && !IsHung(psProp->uiProp)) || ((psProp->uiProp >= PR_Balcony) && (psProp->uiProp < PR_WallCooler))`.
  That's a fact about props and belongs beside `IsHung` in `Props.cpp` (`bool IsOnWallFace(uint16 uiProp)`), where the
  next prop added will be seen. `CityReport.cpp:158` does the same for steps (`>= PR_StepsTwo`, `<= PR_StepsEight`).
- `(sWall.x < 0) || (sWall.y < 0) || (sWall.x >= mpcGrid->GetWidth()) || (sWall.y >= mpcGrid->GetDepth())` (`:233`) is
  `!mpcGrid->IsInside(sWall.x, sWall.y)`; and `sWall` is a step, then a cell, then somewhere for `FindShownCell` to
  put a place nobody reads.

### S8. `PersonReport.cpp:94` `AppendPersonHome`: one variable for two things
Simpler form. Certain. Keeps behaviour.

```cpp
iOthers = psHousehold->uiPeople - 1;
iNamed = Lesser(iOthers, REPORT_NAMED);
...
for (iOthers = 0; iOthers < iNamed; uiOther++)
```

`iOthers` is how many others there are and then how many have been named, so `psHousehold->uiPeople - 1` has to be
written out three more times below (`:131`, `:140`, `:142`). Keep `iOthers`, count with `i`, and
`(iNamed < iOthers)` is said once as `bMore`.

### S9. `CityRecords.cpp`: small things
Smell. Certain. Keeps behaviour.

- `gasLotPeople` is a table by `ELotUse` of a struct with one `int32`, with nothing that says it has `LU_Max` rows. An
  `int32 gaiCellsEachJob[LU_Max]` says both. `(psPeople->iCellsEachJob > 0) ? ... / psPeople->iCellsEachJob : 0` is at
  `:225` and `:300`.
- `FindLot` (`:342`) gets the regions across as `(msLayerSize.x << LAYER_SHIFT) >> REGION_SHIFT`, the layers' size
  shifted back up, which is right only while the width is a multiple of 16. Keep `msRegions`, as `CCityGrid` and
  `CCityPeopleRecords` do.
- `MakeServices` sets three layers a game cell at a time, 64 times a square.

### S10. `CityLayers.cpp`: names and numbers
Smell. Certain. Keeps behaviour.

- `Spread(int32 iStep, size uiLine, size uiLines, size uiAlong)` (`:467`): `uiLine` is the gap between two lines'
  firsts and `iStep` the gap along one; the two calls (`Spread(1, msSize.x, msSize.y, msSize.x)`,
  `Spread(msSize.x, 1, msSize.x, msSize.y)`) can't be read without the body. `SpreadAlong(size uiLineStep, size
  uiCellStep, ...)`, or a `bool`-free pair `SpreadRows()` / `SpreadColumns()`.
- `SetPollution`: `* 64` at `:507` and `/ 64` at `:516` are one scale with no name, and `for (i = 0; i < 2; i++)` is
  the "twice" of `POLLUTION_REACH`'s comment.
- `AddPerson` (`:397`): `for (iY = -LAYER_CELLS; bPolice && (iY <= LAYER_CELLS); ...)` is an `if (bPolice)` round the
  loops; `GetSquare(sCell)` is taken twice above it.
- `MakeWorks` (`:243`) goes on down `gasLotWorks` after it has found the use.

### S11. `MakeCity.cpp`: the usage is written twice, and the program's defaults again in the viewer
Smell. Certain. Keeps behaviour.

The option list is the comment at `:47-49` and `MAKE_CITY_USAGE` at `:76`, and a third time as the chain in
`ReadOptions`. A table of `{szName, szValueWords}` would print the usage and name the options once. `8 * 60`
(`MakeCity.cpp:130`) and `CITY_WINDOW_START_MINUTE 480` (`CityWindow.h:61`) are the same start of the day:
one define in `CitySimulation.h`. The viewer restates other library numbers too: `CITY_WINDOW_MAP_WIDTH 576` is
`CITY_CELLS_IN_KILOMETRE`, `"   320 by 240"` (`CityWindow.cpp:746`) is `CITY_WINDOW_AREA_WIDTH / 2` by
`CITY_WINDOW_AREA_HEIGHT / 2`, and `LEVELS_IN_FIVE_STOREYS 10` with `iLevel & 1` (`LevelsCanvasDraw.cpp:28`, `:104`)
is `5 * LEVELS_IN_STOREY` and `iLevel % LEVELS_IN_STOREY`.

---

## The analyser's findings in these files (39)

| Finding | Verdict |
| --- | --- |
| `CityWindow.cpp:126` HouseCalls: `strcmp` 11 times (warning) | **Done** in the working tree. The better fix is D8 and S5: most of those compares needn't exist. |
| `MakeCity.cpp:137` HouseCalls: `strcmp` 20 times (warning) | **Done** in the working tree. See S11. |
| `CityArea.cpp:277` RepeatedExpression (`sPlace.Init(sCity.x + ...)`) | **Worth doing**, as S7. |
| `CityArea.h:90` DataClump (`psProp`, `x`, `y`) | **Not worth doing**: a prop and the cell it's in; a struct would be built at every call. |
| `CityFile.cpp:45` StubBody (`GetItemsStart` returns 512) | **False**: it's a name for where the items start, not a placeholder. A `#define` would say it as well. |
| `CityFile.cpp:223` RepeatedPattern (`AddSection`, `GetData`, `NumElements`) | **Worth doing**, as D2. |
| `CityFile.cpp:401` RepeatedExpression; `:425`, `:506` NearDuplicate (`AddProps` / `AddItems`) | **Worth doing**, as D1. |
| `CityFile.cpp:650` NearDuplicate (`Load` and `CDockManager::LoadLayout`) | **Not worth doing**: open, read, close in two libraries that share nothing else. |
| `CityFile.h:54` DataClump (`uiPattern`, `uiSlope`, `uiTurn`) | **Not worth doing** here: it's the pictures' reviewer's to say; in this file it's one call. |
| `CityFormat.h:43`, `:56`, `:67`, `:80`, `:107`, `:207` EnumFactScatter (six enums) | **Not worth doing** in this area: the facts are in other reviewers' files. The two of mine are in S7. `ECitySide`'s 41 are mostly D5's `(x + 2) & 3` and want `GetOppositeSide` moved. |
| `CityFormat.h:498`, `:528`, `:555`, `:556`, `:557`, `:583` UnusedField (six) | **False**: they're the file's fields for the boards' simulation ("The simulation's"), and taking one out changes the file's layout and the 16-byte records. |
| `CityGrid.cpp:432` RepeatedExpression (`(eSide + 2) & 3`) | **Worth doing**, as D5. |
| `CityLayers.cpp:283` RepeatedExpression (add up to 255) | **Worth doing**, as D4. |
| `CityLayers.h:26`, `CityPeopleFormat.h:25`, `FinePattern.h:26`, `AreaCanvasDraw.cpp:22` IncludeHygiene | **Done** in the working tree. |
| `CityRecords.cpp:157` RepeatedExpression (`uiX`, `uiY` from a rect) | **Not worth doing**: two plain assignments to three different structs. |
| `CityRecords.h:53` DataClump (layout, buildings, ground) | **Not worth doing**: they're the maker's parts; `Make` and `MakeLot` could take the `CCityMaker*` if anything. |
| `FineKind.h:63` EnumFactScatter (`EFineKind`) | **Not worth doing** in this area (other reviewers' files). |
| `FinePattern.cpp:55`, `:100`, `:127` NearDuplicate; `:67` RepeatedExpression | **Not worth doing**: three short triple loops over different coordinates. `FillPattern` is `FillSide(..., CS_North, ...)`, but the plain loop is the one the generator runs most. |
| `FinePattern.h:55` DataClump, `:55`, `:56` LongParameterList (8 and 9) | **Not worth doing**: a box is six numbers, and two `SInt32Vec3` would make each of the hundreds of calls longer. |
