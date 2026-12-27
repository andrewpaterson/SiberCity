# Area I (tests), share D: pictures, areas, map and the city file

Files read in full: TestPictures.cpp, TestFacades.cpp, TestPeoplePictures.cpp, TestPropPictures.cpp,
TestPictureScreen.cpp, TestGroundSlabs.cpp, TestCityArea.cpp, TestAreaChanges.cpp, TestShownPicture.cpp,
TestLevelGauge.cpp, TestVehicleColours.cpp, TestCityMap.cpp, TestCityFile.cpp (all in
`/home/andrew/Codaphela/SiberCity/Tests/TestSiberCityLib/TestSiberCityLib`).

**The working tree changed while I read.** Somebody is applying the analyser's mechanical fixes: TestPictures.cpp lost
its `GetGuideColour` (14 lines), TestGroundSlabs.cpp lost an `#include` (1 line), TestPeoplePictures.cpp gained one
(1 line). Line numbers below are the files' as they stood at the end of my read; the quoted code is what to search
for.

No leaks found in these thirteen files: every `Init` has its `Kill`, and no test returns early. No test here reads a
file that another *suite* left in Output: each suite named alone on the command line still passes its own set-up. What
there is of that kind is between the tests of one suite (findings 1 and 2).

"Keeps behaviour" below means the generated city and every asserted number stay as they are.

## Problems

### 1. TestCityFile.cpp:217 `TestCityFileProps` reads the file `TestCityFileReadBack` wrote
Kind: test depends on an earlier test. Certain. Keeps behaviour.

```
void TestCityFileProps(CCityMaker* pcMaker, CPictureStore* pcStore)
	...
	cFile.Init();
	AssertTrue(cFile.Load(TEST_CITY_FILE));
```
`TEST_CITY_FILE` exists only because `TestCityFileReadBack` (line 91) called `WriteCity(pcMaker, pcStore, NULL,
TEST_CITY_FILE)` just before. Take that test out, or swap the two calls in `TestCityFile()`, and this one fails on the
load. The same test also repeats what the suite function made (`AssertInt(3, ...uiSeed)`, `256`, `192` at lines 95-97
against `cMaker.Make(3, 256, 192)` at line 416). Write and load the file once in `TestCityFile()` and hand both tests
the `CCityFile*`; or let each write its own.

### 2. Three suites' tests rely on a folder, or on files, an earlier test of the suite left
Kind: test depends on an earlier test. Certain for the two folders; likely for TestFacades. Keeps behaviour (TestFacades:
expected to, run it to confirm).

- TestCityMap.cpp:255 `TestCityMapSheet` saves `Output/CityMap/Sheet.png` and `Sheet.txt`; the folder is emptied and
  made at lines 48-49, inside `TestCityMapPictures`.
- TestPropPictures.cpp:289 `TestPropsDrawn` saves `TEST_PROP_PICTURES _FS_ "All.png"`; the folder is made at lines
  135-136, inside `TestPropSheets`.
- TestFacades.cpp: every test saves its sheets into `TEST_FACADE_PICTURES` and then `cFacades.Init(TEST_FACADE_PICTURES)`
  loads all that the tests before it left as well. `AssertSize(1, cFacades.NumGrounds())` (line 323) and
  `AssertSize(1, cFacades.NumInsides())` (line 381) hold only because no earlier test saved a ground or an inside;
  `TestPaintedFans` (line 661) is the one test that empties the folder first, half way down the suite.

TestPictures.cpp:654-655 and TestCityFile.cpp:412-413 show the form to copy: `RemoveDir` and `TouchDir` in the suite's
own function. For TestFacades, empty the folder at the start of each test (one line each, or inside a
`MakeFacades(CFacades*)` helper that every test already needs).

### 3. TestFacades.cpp:100 `TestFacadeWalls` saves a sheet of the wrong size and never looks at what became of it
Kind: test sets something up and asserts nothing about it. Likely (the assert proposed should pass; not run). Adds an
assert, changes nothing else.

```
	SavePlacesPicture(FACADE_SHEET_SIZE, FACADE_SHEET_SIZE, "Facades", gasBuildingStyles[0].szName);
	SavePlacesPicture(FACADE_SHEET_SIZE - 1, FACADE_SHEET_SIZE, "Facades", gasBuildingStyles[1].szName);
	cFacades.Init(TEST_FACADE_PICTURES);
```
The second sheet is one pixel narrow so that `LoadSheet` (Facades.cpp) drops it, but only style 0 is asked about
afterwards. `TestPaintedInsides` does it properly (`AssertSize(1, cFacades.NumInsides())`, then `AssertFalse` for the
narrow one). Add `AssertNull((void*)cFacades.FindWall(gasBuildingStyles[1].uiWall));` (`FK_MirroredGlass`).

### 4. Three places run code and assert nothing, or less than their comment says
Kind: assertion-free test code. Certain. Adds asserts only.

- TestVehicleColours.cpp:180 `TestVehicleColoursSign`:
  ```
  	//At a picture's edge there's only some of it.
  	sFoot.Init(0, 0);
  	DrawTaxiSign(&cAlongX, sFoot, 1.0f, 0.0f);
  	cAlongY.Kill();
  ```
  Nothing follows the draw. Keep `NumDrawn()` from before it and assert that it grew, by less than a whole sign.
- TestCityFile.cpp:368-381 `TestCityFileBroken`, the second loop (400 random bytes in the props' tables): unlike the
  first loop (`AssertTrue(uiRefused > 150)`) it counts nothing and asserts nothing; it can only fail by crashing. Count
  the refusals and the loads and assert at least that both happen.
- TestFacades.cpp:546-562 `TestPaletteChosen`: the comment says "all chosen are used, no two are the same, and none is
  far from one". Only red and green are checked to be one of the sixteen steps
  (`(sPalette.asColours[i] & 0xff) % 17 != 0) || (((sPalette.asColours[i] >> 8) & 0xff) % 17 != 0)`), blue is not, and
  nothing measures how far any of the 4,096 colours is from the nearest chosen.

## Duplication

### 5. No shared test header: seven helpers are declared by hand in the files that borrow them
Kind: duplication (the analyser's RedundantDeclaration notes). Certain. Keeps behaviour.

There is no `.h` in the test project. Each borrowed helper is defined non-static in one suite's file and declared again
at the top of each user:

| Helper | Defined | Declared again |
| --- | --- | --- |
| `MakeTestCity(CCityLayout*, uint32)` | TestCityPlanner.cpp:33 | TestPictures.cpp:31, TestCityMap.cpp:31, and five files of other shares |
| `DrawExpectedArea(...)`, `CountDifferentPixels(Ptr<CImage>, CBoardPicture*)` | TestCityArea.cpp:38, :101 | TestGroundSlabs.cpp:34-35, TestPropPictures.cpp:34-35 |
| `KeepColours(...)`, `CountChangedColours(...)` | TestCitySimulation.cpp:396, :422 | TestAreaChanges.cpp:30-31, TestCityTraffic.cpp:41-42 |
| `FillTestGround(CCityGrid*, CPatternTable*)` | TestProps.cpp:87 | TestPropPictures.cpp:33, TestPropGroups.cpp:33 |

One `TestCityHelpers.h` beside the tests (with a `TestCityHelpers.cpp` for the definitions, added to
TestSiberCityLib.vcxproj, which CMake reads) replaces all of them, and is where findings 6, 8 and 9's helpers go. A
signature changed today compiles in the user and fails at the link, or not at all.

### 6. TestCityFile.cpp:279 `LoadBytes` is TestCityPeopleFile.cpp:200 `LoadPeopleBytes`; lines 144-155 are its `AssertSection` written out eight times, half of them without the count
Kind: duplication, and a weaker copy. Certain. Keeps behaviour (adds four count asserts).

```
bool LoadBytes(CCityFile* pcFile, uint8* puiBytes, size uiBytes)          //TestCityFile.cpp:279
static bool LoadPeopleBytes(CCityFile* pcFile, CArrayTemplate<uint8>* pauiBytes)   //TestCityPeopleFile.cpp:200
```
Same four statements; keep `bool LoadCityBytes(CCityFile* pcFile, uint8* puiBytes, size uiBytes)` in the shared file.
`AssertSection<M>(CCityFile*, uint16 uiSection, CArrayTemplate<M>*)` (TestCityPeopleFile.cpp:48) asserts a section's
item count, its sector alignment and its bytes. `TestCityFileReadBack` does the same by hand:
```
	AssertTrue(memcmp(pcMaker->mcRecords.GetLot(0), cFile.GetItems(CITY_SECTION_LOTS), pcMaker->mcRecords.NumLots() * sizeof(SCityLot)) == 0);
```
eight times, with the item count asserted for lines, stations, rooms and homes only: for lots, nodes, edges and layers
the file's `uiItems` is never compared with what was made. Give the helper a pointer-and-count form,
`AssertSection(CCityFile* pcFile, uint16 uiSection, const void* pvExpected, size uiItems, size uiItemBytes)`, and call
it eight times; the loop at lines 158-161 goes too.

### 7. TestPeoplePictures.cpp:607-636 `TestPersonPaintings`: one three-line block ten times, over ten locals
Kind: duplication. Certain. Keeps behaviour.

```
	GetPaintingFileName(&szFileName, TEST_PEOPLE_PICTURES, uiPunk);
	AssertTrue(cSheet.Save(szFileName.Text()));
	szFileName.Kill();
```
repeated for `uiGuard`, `uiMedic`, `uiHead`, `uiIndoors`, `uiOutdoors`, `uiSuit`, `uiMesh`, `uiTowel`, `uiBare`.
`static uint8 SavePaintingNamed(CColourPicture* pcSheet, const char* szName)` (find, assert found, save, return the
index) makes each a line. The assert matters: `FindPaintingNamed` (line 483) returns `PAINTING_NONE` (0xff) for a name
that isn't there, and `GetPaintingFileName` indexes `gasPersonPaintings[uiPainting]` (61 entries) with it unchecked, so
a renamed painting is a read off the end of the table, not a failed test.

### 8. TestPictures.cpp:573-594 and 628-630 `TestPictureStore` builds a finished picture's file name by hand four times
Kind: a hand-written copy of a library helper. Certain. Keeps behaviour.

```
	szName.Init(szDirectory);
	szName.Append(_FS_ "Finished" _FS_)->AppendHexLower(cList.Get(3)->uiHash, 16);
	szName.Append(".png");
	AssertTrue(cSheet.Save(szName.Text()));
	szName.Kill();
```
three times (pictures 3, 5, 6) and once more for `"Guides"`. `CPictureStore::SaveFinished(size uiPicture,
CColourPicture* pcColours)` (PictureStore.h:129, public, used by `CPictureScreen::CutAll`) is exactly the first form:
`AssertTrue(cStore.SaveFinished(3, &cSheet));`. The `AppendHexLower(..., 16)` is the store's `AppendName`
(PictureStore.h:128), so the Guides name needs only that. If the point is to write as a painter would, without the
store, keep one local `GetStoreFileName(CChars*, const char* szFolder, uint64 uiHash)`.

### 9. Two pictures compared pixel by pixel, written as a loop each time
Kind: duplication; one shared helper. Certain. Keeps behaviour.

The plain form (count the pixels that differ between two pictures of one class and size):

- TestPictures.cpp:119-122 (`iWrong += (cAgain.Get(i % 32, i / 32) != cPicture.Get(i % 32, i / 32)) ? 1 : 0;`), :154-157
- TestPictureScreen.cpp:74-81 (`cExpected` against `cScreen.GetPicture()`)
- TestPropPictures.cpp:219-225 (`cSheet` against `cAgain`)
- TestCityFile.cpp:179 and :265 do the same with a `memcmp` over `GetRow(0)`

`CPixelPicture` has no compare. One template in the shared header,
`template<class M, uint32 CLEAR> int32 CountDifferentPixels(CPixelPicture<M, CLEAR>* pcFirst, CPixelPicture<M, CLEAR>* pcSecond)`
(sizes differing counts as every pixel), replaces all six. Counting the pixels of one value is written twice more
(TestCityArea.cpp:271-278 `== 0x1000`; TestPeoplePictures.cpp:378-385 `== (ARGB32)0xff10e0f0`, a literal written four
times in that test with no name) and is CountPreview's job in TestCitySimulation.cpp:510: a `CountPixels(picture,
value)` beside it.

Not duplicates of it, each differs in what it compares: `CountDifferentPixels(Ptr<CImage>, CBoardPicture*)`
(TestCityArea.cpp:101: an image against board colours through the palette), `KeepColours`/`CountChangedColours` (an
image against an earlier copy of itself), `GetBoardError` (TestFacades.cpp:574: squared distance, by board) and
`GetColourDistance` (TestCityMap.cpp:154: summed distance of two colours), `CheckSheet` (TestPictures.cpp:414: a mask
decides which pixels count). Inside TestCityArea.cpp two smaller things are written twice: the accessor
`CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE,
CHANNEL_STOP)` (lines 111 and 340, and TestCitySimulation.cpp:404) and the three-channel test
`(puiColour[0] != (sColour & 0xff)) || (puiColour[1] != ((sColour >> 8) & 0xff)) || ...` (lines 118 and 360): a
`static bool IsColour(const uint8* puiColour, ARGB32 sColour)`.

### 10. "Each pixel says where it is": four writers, about twenty-five hand-unpacked channels, two unnamed blues
Kind: duplication of an idea, and a library helper passed by. Certain. Keeps behaviour.

A test picture whose red is x, green is y and blue is a marker is made in TestFacades.cpp:43 `SavePlacesPicture`
(blue `TEST_FACADE_BLUE` 77), TestGroundSlabs.cpp:44 `SaveTestSlabs` (blue `TEST_SLAB_BLUE` + slab, in blocks),
TestPropPictures.cpp:158-167 (blue a bare `77`, read back at line 200) and TestPictureScreen.cpp:126-132 (blue a bare
`201`, read back at line 152). The blocks and "only the drawn pixels" are real differences, so the writers stay; what
should be shared is small: `ARGB32 GetPlaceColour(int32 x, int32 y, uint32 uiBlue)` and names for the two bare blues.

Every reader then unpacks by hand: `((sColour >> 16) & 0xff) == TEST_FACADE_BLUE`, `(int32)(sColour & 0xff)`,
`(sColour >> 8) & 0xff` at TestFacades.cpp:134-148, 167-169, 286-291, 341-344, 410-413, 559, 689-690, 729;
TestCityArea.cpp:118, 356, 360; TestPropPictures.cpp:200; TestPictureScreen.cpp:152. SupportLib has
`Get8BitRedColour`, `Get8BitGreenColour`, `Get8BitBlueColour` (ColourARGB32.h:40-42), and TestVehicleColours.cpp:142-143
uses them. `Get8BitBlueColour(sColour) == TEST_FACADE_BLUE` reads as what it means.

`SavePlacesPicture` also builds its file name by hand (`szFileName.Init(TEST_FACADE_PICTURES _FS_); Append(szFolder);
... Append(_FS_)->Append(szName)->Append(".png")`) where `GetPaintedFileName` (Facades.h:171) is that function, as
`SaveTestSlabs` knows.

### 11. The city and its picture store are built again by tests that could share them
Kind: repeated fixture. Certain. Keeps behaviour; saves run time.

- TestAreaChanges.cpp: `cStore.Init(&pcMaker->mcGrid, &pcMaker->mcPictures, NULL)` at lines 93, 137 and 265, three
  stores of the same whole-kilometre city (`Make(1)`), each drawing every picture. Make one in `TestAreaChanges()` and
  pass it, as TestCityFile.cpp:417-420 does.
- TestPictureScreen.cpp:51 and :119: `cMaker.Make(4, 96, 96, 40)` twice in one suite. Make it once in
  `TestPictureScreen()`; the two stores differ (one has a folder) and stay.
- TestCityMap.cpp:51, :109, :192: `MakeTestCity(&cLayout, 1)` three times; plan it once in `TestCityMap()`.

The build-up itself, `cMaker.Init(); cMaker.Make(...); cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);` with
`cStore.Kill(); cMaker.Kill();` at the end, is at TestCityArea.cpp:143, 187, 249, 324; TestGroundSlabs.cpp:184;
TestPictureScreen.cpp:50, 118; TestFacades.cpp:624; TestCityFile.cpp:318, 415. A two-member fixture
(`struct STestPictures { CCityMaker cMaker; CPictureStore cStore; void Init(uint32 uiSeed, int32 iWidth, int32 iDepth,
int32 iRelief, const char* szDirectory); void Kill(void); }`) would take five lines off each; worth it only if the
shared header of finding 5 is made. **Not duplication:** TestCityArea's four cities (4/128x96/relief 40, 6/128x96/60,
6/192x192/60 for the highest drop, 4/128x96/0 flat for the neon) differ on purpose.

## Smells and elegance

### 12. TestCityMap.cpp:52-86 and 267-294: `ObjectsInit` and `ImageChannelDescriptorInit` inside two tests, in brace blocks
Kind: smell (set-up in the wrong place). Certain. Keeps behaviour.

```
	MakeTestCity(&cLayout, 1);
	ObjectsInit();
	{
		Ptr<CImage>		pImage;
		...
		ImageChannelDescriptorInit();
```
Every other picture suite does both once in its suite function, and its tests are plain functions with their locals at
the top. Here the braces exist only so that the `Ptr`s die before `ObjectsKill`, and the locals are declared half way
down, against the house style. Move the two Inits and Kills to `TestCityMap()`; the blocks go.

### 13. Sizes the test already has are written again as numbers
Kind: unnamed numbers that must be kept in step by hand. Certain. Keeps behaviour.

- TestCityFile.cpp:115-116 and 164-165: `x = (i * 37) % 256; y = (i * 53) % 192;`, the city `TestCityFile()` made at
  line 416; and the region index `(size)((y >> REGION_SHIFT) * cFile.GetHeader()->uiRegionsAcross + (x >> REGION_SHIFT))`
  twice (118, 166).
- TestPictureScreen.cpp:63-65 and TestGroundSlabs.cpp:195-197: `for (y = 0; y < 96; y++)` over a city made 96 wide.
- TestPictures.cpp:531: `abs(x - 288) + abs(y - 288)`, half of `CITY_CELLS_IN_KILOMETRE`; lines 544-545 work out
  `480 - GetScreenPlace(sPlace.x, sPlace.y, 0).x` four times a cell.
- TestAreaChanges.cpp:148-150: `for (iY = 100; iY < 500; iY += 90)` over the default city.

`pcMaker->mcGrid.GetWidth()` / `GetDepth()` (or the layout's) say it once.

## Library behaviour that no test here touches (noticed in passing)

- A second painted sheet of a style (`LoadSheet` with `iSheet > 0`, the file "name 2.png"; `LOOK_SHEETS`): the looks'
  numbers are tested in `TestWallTints`, no test loads a second sheet.
- `DrawCliffSheet` and `GetWindowsAt` (Facades.h:175, 170): no test names either; `TestFacadeSheets` checks only that
  the styles' guide files exist.
- `CPlumePictures::GetFlame` going round: `TestPlumePictures` asserts the wrap for steam only
  (`cPlumes.GetSteam(STEAM_FRAMES) == cPlumes.GetSteam(0)`).
- `TestCityMapKeys` checks that every colour on the map is in its key only for `iColours < CMC_Traffic`; the layers'
  colourings (traffic, crime, land value and after) have their keys checked for distinct colours and no more.

## The analyser's findings in these files

| Finding | Verdict |
| --- | --- |
| TestPictures.cpp:39 DuplicatedCode `GetGuideColour` = `GetBrightColour` (Guide.cpp:216) | **Worth doing, and done in the working tree while I read**: the library's is renamed `GetGuideColour` and declared in Guide.h:65, the test's copy is gone. The copy was no independent oracle (the same formula, word for word); the tests' oracle is the percentages they pass (100, 78, 58, 66). |
| TestCityFile.cpp:59 TautologicalAssert `AssertInt(PROP_LEVELS, PROP_CLASS_BLOCKS)` | **False** as worded: the two are separate constants (Props.h:28 and CityFormat.h:417, which can't include each other's side) and this line is what keeps them in step. Better as a `static_assert(PROP_LEVELS == PROP_CLASS_BLOCKS, ...)` in CityFile.cpp, where both are seen and line 246 relies on it; BaseLib uses `static_assert` already. |
| TestAreaChanges.cpp:30, :31 RedundantDeclaration `KeepColours`, `CountChangedColours` | **Worth doing** (finding 5). |
| TestGroundSlabs.cpp:35, :36 RedundantDeclaration `DrawExpectedArea`, `CountDifferentPixels` | **Worth doing** (finding 5). |
| TestPropGroups.cpp:33 RedundantDeclaration `FillTestGround` (also TestPropPictures.cpp:33) | **Worth doing** (finding 5). |
| TestBuildingBuilder.cpp:34 RedundantDeclaration `MakeTestCity` in 7 files (TestPictures.cpp:31, TestCityMap.cpp:31 here) | **Worth doing** (finding 5). |
| TestGroundSlabs.cpp:22 IncludeHygiene `BaseLib/IntegerHelper.h` | **Worth doing**; already removed in the working tree. |

## Helpers in these files

- TestPictures.cpp:414 `CheckSheet(CPictureStore*, CCityGrid*, SCityPicture*, int32* piLevel, int32* piWrong)`: a tile's sheet against its mask and picture.
- TestFacades.cpp:43 `SavePlacesPicture(int32 iWidth, int32 iHeight, const char* szFolder, const char* szName)`: saves a picture whose pixels say where they are, under `TEST_FACADE_PICTURES`.
- TestFacades.cpp:574 `GetBoardError(CPictureStore*, size uiPicture, EBoard)`: summed squared colour error of a picture in a board's palette.
- TestPeoplePictures.cpp:71 `DrawPartSheet(CColourPicture*, EPersonSlot)`: a part sheet with one pixel a frame.
- TestPeoplePictures.cpp:398 `DrawPaintingSheet(CColourPicture*)`: a painting sheet with one pixel a frame at its joint.
- TestPeoplePictures.cpp:483 `FindPaintingNamed(const char*)`: a painting's index by name, `PAINTING_NONE` if none.
- TestPeoplePictures.cpp:502 `IsAnyPaintedAs(const SPersonWear*, EPersonSlot)`: whether any painting has what's worn in a slot.
- TestGroundSlabs.cpp:44 `SaveTestSlabs(size uiMissing, int32 iBlock)`: empties the slab folder and saves the slabs' place pictures.
- TestCityArea.cpp:38 `DrawExpectedArea(CCityGrid*, CPictureStore*, Ptr<CCityArea>, CBoardPicture* pcDest, uint16 uiBehind)`: an area drawn the slow way, cell by cell; used by TestGroundSlabs and TestPropPictures.
- TestCityArea.cpp:101 `CountDifferentPixels(Ptr<CImage>, CBoardPicture*)`: pixels of an image that aren't the board picture's colour; same users.
- TestAreaChanges.cpp:40 `CheckChangingProp(CChangingPictures*, CPictureStore*, uint16 uiProp, EPictureChange, int32 iFrames)`: a changing prop's frames.
- TestShownPicture.cpp:30 `MakeShownTestPicture(int32, int32)`: a black RGBA `CImage`; :44 `IsInParts(CArrayTemplate<CInt32Rect>*, int32 x, int32 y)`.
- TestCityMap.cpp:154 `GetColourDistance(ARGB32, ARGB32)`: summed channel difference.
- TestCityFile.cpp:279 `LoadBytes(CCityFile*, uint8*, size)`: loads a city file from memory (copy: TestCityPeopleFile.cpp:200).
- TestLevelGauge.cpp:34 `TestLevelGaugeRows(int32 iHeight)`: a parameterised test.
- Borrowed from other shares: `MakeTestCity` (TestCityPlanner.cpp:33), `FillTestGround` (TestProps.cpp:87), `KeepColours` / `CountChangedColours` (TestCitySimulation.cpp:396, 422).
- No fixture structs in these files.

## Clean

TestLevelGauge.cpp, TestShownPicture.cpp: nothing to report. TestGroundSlabs.cpp and TestVehicleColours.cpp: nothing
beyond what findings 4, 5, 10 and 13 name. TestAreaChanges.cpp: only findings 5 and 11.
