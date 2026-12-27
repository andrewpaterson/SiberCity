# Review E: pictures and what is drawn

Every file of the list was read from top to bottom, with one exception: `PaintingTables.cpp` and `.h` are written by
`scripts/peoplepainted/gamesheets.py` (the script holds the header's text and builds every table), so I read their
structure and the first 130 lines and sampled the rest. They are not hand-kept: nothing in them is a finding, and any
change belongs in the script.

The working tree was being edited while I read (Guide.cpp/h, PersonThings, TurningPictures.h, AreaGlow.h changed between
07:45 and 07:48). Line numbers are as I read them; the quotes are what to search for.

Clean, nothing to report: `ShownPicture`, `PixelPicture.h` (but see 11), `PlumePictures`, `AreaDepths` (one analyser
note), `PersonThings` (but see 12), `PaintingTables` (generated).

Counts: 10 problems, 14 duplications, 11 smells and elegance.

---

## Problems

### 1. `AreaChanges.cpp:124`, `CAreaChanges::Find` — a pointer into a `CArrayTemplate` kept across its `Add`
Problem. Certain that it can dangle; whether it shows depends on the allocator. The fix keeps behaviour.

```cpp
psPicture = mcPictures.Get(psShown->uiPicture);
...
sChange.psPicture = psPicture;        // kept in masChanges until the next Find
```
`CChangingPictures::Get` calls `Reach`, which does `masPictures.Add()` until the index is there
(`ChangingPictures.cpp:127`), and `CArrayBlockBase::SetArraySize` grows with `Realloc`. The pictures of an area come in
drawing order, not index order (tiles low, props higher, made pictures highest), so within one `Find` a later `Get`
grows the array and every `psPicture` already put into `masChanges` points at freed memory. `GetFrame` and `Draw` then
read `psChange->psPicture->eChange`, `->asPixels`, `->asColours` through it. It works today only because the freed block
usually still holds the old bytes. Fix: keep `size uiPicture` in `SAreaChange` and ask `mcPictures` for it where it is
used; or reach `mpcStore->NumPictures()` once at the top of `Find`, before the loop (nothing in the loop adds to the
store).

### 2. `PictureStore.cpp:61`, `CPictureStore::Init` — `masMade` is read before it is initialised
Problem. Certain. Keeps behaviour.

```cpp
psStored->bFinished = bAny && LoadFinished(ui);     // line 61
...
LookAtList();                                       // line 74: masMade.Init() is in here (line 98)
```
`LoadFinished` calls `GetColours` (line 738), which calls `IsPart` and `StartMade`, and both call `GetFirstMade()`:
`masPictures.NumElements() - masMade.NumElements()`. `masMade`, `mcMadeIndices`, `mcSlabs` and the three `maui...`
arrays are not initialised until `LookAtList`. In `CityWindow` the store is a member of a zeroed object, so it reads 0;
in every test the store is on the stack (`CPictureStore cStore;`, 19 places), so with a `Finished` folder that has a
matching file it reads whatever the stack held, and a small non-zero value makes `IsPart` index `masMade` through a wild
pointer. Fix: move the six `Init()` calls from the top of `LookAtList` to `Init`, before the loop.

### 3. `PersonWear.cpp:191`, `MakePersonWear` — `WH_ShortHair` is in the men's set twice
Problem. Certain that the second one does nothing; what was meant is a guess. Changes behaviour (which hair some men
have; `PickWear` still draws one number, so nothing else moves).

```cpp
... : (WEAR_BIT(WH_ShortHair) | WEAR_BIT(WH_ShortHair) | WEAR_BIT(WH_Shaved) | WEAR_BIT(WH_LongHair)), &uiState);
```
Women pick from four hairs, men from three. Either a fourth was meant (`WH_TiedHair`?), or short hair was meant to
count twice, which a set of bits can't say. Decide which, and write it.

### 4. `PersonClothes.cpp:250-278`, `DressFromWardrobe` — the cloth rules are `DressPerson`'s written again, and one clause is missing
Problem and duplication. Likely. Changes behaviour (looks only: a helmet's colour).

`DressPerson` (`PersonWear.cpp:267-275`) ends with three rules: a one-piece top gives its cloth to the middle, a hood,
school cap **or armour** gives the top's cloth to the head, and the legs have the middle's. `DressFromWardrobe` has all
three again by hand, without armour:
```cpp
if ((psWear->auiStyles[PS_Head] == WH_Hood) || (psWear->auiStyles[PS_Head] == WH_SchoolCap))            // PersonClothes.cpp:276
if ((psWear->auiStyles[PS_Head] == WH_Hood) || (psWear->auiStyles[PS_Head] == WH_SchoolCap) || (psPicked->uiTop == WT_Armour))   // PersonWear.cpp:271
```
So an officer who owns a work shirt's helmet (any cloth) can put it on with the uniform in that cloth, where
`DressPerson` would have made it the uniform's. Fix, in `PersonWear.h`: `bool IsOneCloth(uint8 uiTop);` (the analyser's
`{WT_GangJacket, WT_SuitJacket, WT_TightSuit}` warning, with `>= WT_Coat`) and `void MatchCloths(SPersonWear* psWear);`
doing the three rules, called at the end of both. `CPersonPaintings::Find` (`PersonPaintings.cpp:335-336`) tests two
more subsets of the same tops by hand.

### 5. `AreaMovers.cpp:440`, `CAreaMovers::GetDepthAt` — the wrong constants, a comment that is no longer true, and a unit that is assumed
Problem (latent). Certain. Keeps behaviour.

```cpp
return psMover->iDepth + ((psMover->pcDepths != NULL) ? psMover->pcDepths->Get(x, y) - VEHICLE_DEPTH_MIDDLE + VEHICLE_DEPTH : PERSON_DEPTH);
CDepthPicture*	pcDepths;	//A vehicle's, or NULL: anything else is all as near as what it stands on.     (AreaMovers.h:34)
```
`AddPerson` sets `pcDepths = &psPicture->cDepths` (line 233), so people take the vehicle branch: their depths, which are
from `PERSON_DEPTH_MIDDLE`, have `VEHICLE_DEPTH_MIDDLE` taken off, right only because both are `0x4000`; `VEHICLE_DEPTH`
is what applies to people and `PERSON_DEPTH` now only to plumes and dishes. Make it one `MOVER_DEPTH_MIDDLE` (in
`Guide.h`, beside `CDepthPicture`), rename the two margins for what they are used for, and mend the comment. Also
`sMover.iDepth = sPlace.x + sPlace.y` (lines 235, 307, 341) adds walk units to an area depth in `DEPTH_UNITS`: right
only because `WALK_UNITS` (FootPaths.h) and `DEPTH_UNITS` (Guide.h) are both 64 and nothing says they must be. Write
`* DEPTH_UNITS / WALK_UNITS`, or an `#if`/`#error`.

### 6. `ChangingPictures.cpp:198, 329`, `LookAt` / `LookAtProp` — a stack array and two `uint8`s that nothing checks
Problem (latent). Certain it is unchecked; no input breaks it today. Keeps behaviour.

```cpp
CColourPicture	acFrames[CHANGING_FRAMES_MOST];      // 20
```
It is indexed up to `FAN_TURNS` (16, Facades.h), `SCREEN_SHOWS + 1` (Props.h), `1 + NEON_LETTERS`, `1 + SCREEN_FRAMES`
and `1 + TL_Red + 1` (CityTraffic.h): five numbers in four headers, none compared with 20. And `SChangingPixel` is
`uint8 uiX, uiY` with `sPixel.uiX = (uint8)x` (line 406): a prop of `PROP_LEVELS` 3 is at most about 194 pixels high now, but
a fourth level would wrap. A compile-time check of each beside the define, and `iFrames = TL_Max + 1` in place of
`1 + TL_Red + 1` if there is a `TL_Max`.

### 7. `PropPictures.cpp:496`, `CPropPictures::PlanSheet` — divides by zero for a thing wider than the sheet; and `CutOut` needs an even number of passes
Problem (latent). A guess: no prop is that big today. Keeps behaviour.

```cpp
iAcross = Lesser(psDest->iTurns, PROP_SHEET_MOST / sRoom.x);
... (i % iAcross) * sRoom.x ...
```
`sRoom.x > 256` gives `iAcross` 0 and `i % 0`. `Greater(1, ...)`. The comment's "no more than PixelLab's, each way" is
only kept across: nothing limits the rows. In `CutOut` (line 684) the grown owners end in `acOwners[0]` only because
`PROP_PICTURE_SIDE + PROP_PICTURE_TOP` (12) is even; the last loop reads `acOwners[0]` whatever it is. Read
`acOwners[iPasses & 1]`.

### 8. Comments that say something else
Problem (comments). Certain. Keeps behaviour.

- `ChangingPictures.h:56`: "The first frame is always the picture itself." Not for a shop painted dark: `MakeWindow`
  makes frame 0 the lit one (`pcLit = psPicture->bDark ? &cSwitched : pcColours`) and `CAreaChanges::Find` knows it
  (`sChange.iFrame = ((eChange == PC_Shop) && bDark) ? SHOP_FRAMES - 1 : 0`).
- `ChangingPictures.h:31-32`: `//What a picture has in it that changes.` sits over `#define SHOP_FRAMES 4`; it is the
  enum's comment, and the define belongs with the three above it.
- `PersonPaintings.cpp:158` and `PersonParts.cpp:214`: "can't be read" is also what a sheet that isn't there gets
  (`bRight = cFileUtil.Exists(...) && pcSheet->Load(...)`).
- `AreaMovers.h:34` and the two margins' comments in `AreaMovers.cpp:30-31`: see 5.

### 9. `BoardWeaver.cpp:42`, `GetLight` — floating point under "in whole numbers so that a picture comes out the same on any machine"
Problem. A guess that it ever differs. The fix keeps behaviour on this machine.

```cpp
fLevel = (iLevel <= 10) ? fLevel / 12.92 : pow((fLevel + 0.055) / 1.055, 2.4);
return (int64)(fLevel * LIGHT_ONE + 0.5);
```
Everything after this is integer, as `BoardWeaver.h:45` promises, but the 256 values come from `pow`, whose last bit is
the C library's. A value that lands within an ulp of a half rounds differently on another one, and the weave of a
colour with it. A `static const uint16 gauiLight[256]` (written once from this function) makes the promise true and
takes `pow` out of `Find` and `Init`.

### 10. `PersonClothes.cpp:248-261`, `DressFromWardrobe` — a top is put on and then not worn
Problem. A guess that it isn't meant. Changes behaviour (which items come back dirty).

```cpp
PutOn(pcItems, uiItem, uiWorn, psWear);                 // the top goes into uiWorn
...
else
{
	DressPerson(psWear, uiPerson, eAge, (EPersonDress)uiDress);     // no middle: wear what anyone would
	return;
}
```
With a top but no middle to go with it, the look is `DressPerson`'s again, yet the owned top stays in `uiWorn` and goes
back to the wardrobe marked `CLOTHES_DIRTY` next time. Pick the middle before putting the top on, or put the top back.

---

## Duplication

### 11. A picture is copied in four ways, in nine places
Duplication. Certain. Keeps behaviour.

`Init(w, h)` then `Draw(pcSource, 0, 0)`: `PictureStore.cpp:70-71`, `:269-271`, `PictureScreen.cpp:280-282`,
`ChangingPictures.cpp:243-244`, `:295-301`, `:359-360`. `memcpy` over `GetRow(0)`: `VehiclePictures.cpp:300-302`
(`CopyColours`). A `Get`/`Set` loop: `VehiclePictures.cpp:320-327` (`CopyDepths`, which also `Init`s without `Kill`
where `DrawDepths` beside it kills first), `PropPictures.cpp:291-297` (`ColourProp`). One member in `PixelPicture.h`:
```cpp
void CPixelPicture<M, CLEAR>::Copy(CPixelPicture<M, CLEAR>* pcSource);   // Kill, Init to its size, memcpy
```

### 12. A sheet is found, loaded and measured in eight places, and its file name built in four ways
Duplication. Certain. Keeps behaviour, but for the words of a problem line unless they are passed in.

`cFileUtil.Exists(name) && cSheet.Load(name) && (width == ...) && (height == ...)`: `TurningPictures.cpp:61`,
`VehiclePictures.cpp:154`, `:199`, `PropPictures.cpp:593` (the same test of the same file as `:199`). The same with
"can't be read" / "isn't the size" lines: `PersonPaintings.cpp:146-167` and `PersonParts.cpp:204-223` (the analyser's
83%), `PersonThings.cpp:45-56`, `PropPictures.cpp:546-561`. One function:
```cpp
bool CColourPicture::LoadSized(const char* szFileName, int32 iWidth, int32 iHeight, CChars* pszProblems = NULL);
```
The name: `GetPaintedFileName(dest, dir, folder, name)` (Facades.cpp:128) is used by two of them; the rest write it out:
`Append(_FS_ "Vehicles" _FS_)` (`PropPictures.cpp:591`), `Append(_FS_ "People" _FS_ "Painted" _FS_)`
(`PersonPaintings.cpp:32`), `PersonParts.cpp:69`, `cFileUtil.AppendToPath` twice (`PersonThings.cpp:43-44`),
`PictureStore.cpp:674-677`, `PropPictures.cpp:414-417`.

### 13. `PersonPaintings.cpp:203` and `PersonParts.cpp:231`, the two `AddPart`s — and the box of what's drawn, found five times
Duplication (the analyser's warning, 13 statements). Certain. Keeps behaviour.

Both find the box of a cell's pixels that aren't clear, fill an `SPersonPart` from it, and add each pixel; they differ
in the cell's numbers and the pixel's type (`pcSheet->GetWidth() / 2` and `uiFrames * uiWidth` are the same place). The
same box is found again in `CVehiclePictures::CutTurn` (`VehiclePictures.cpp:344-356`), and of chosen pixels in
`MakeNeon` (`ChangingPictures.cpp:456-472`) and `CAreaGlow::LookAt` (`AreaGlow.cpp:193-196`). In `PixelPicture.h`:
```cpp
bool CPixelPicture<M, CLEAR>::FindDrawn(CInt32Rect* pcDest, int32 iLeft, int32 iTop, int32 iWidth, int32 iHeight);
```
(`CInt32Rect::GrowToContain(x, y)` is there already) and, in `PersonParts`, one
`SInt32Vec2 StartPersonPart(SPersonPart* psPart, CColourPicture* pcSheet, CInt32Rect* pcCell, int32 iJointLeft, int32 iJointUp, size uiFirst)`
that both call before their own pixel loop.

### 14. The vehicles' names are in three tables
Duplication. Certain. Keeps behaviour.

```cpp
static const char*	gaszVehicleKinds[VK_Max] = {"car", "wedge saloon", "van", ...};                    // VehiclePictures.cpp:34
static const char*	aszVehicles[] = {"car", "wedge saloon", "van", "truck", "police car", ...};	//By EVehicleKind.   PropPictures.cpp:151
```
`gasVehicleKinds[uiKind].szName` (`CityTraffic.cpp:85`) is the same thirteen strings. Both tables name the same files in
`Vehicles`, so one that drifts stops a sheet loading without a word. Delete both.

### 15. Colour sums: each written per file
Duplication. Certain. Keeps behaviour (every percent passed today is 100 or less, so clamping changes nothing).

- A channel: `sColour & 0xff`, `(sColour >> 8) & 0xff`, `(sColour >> 16) & 0xff` by hand in `BoardPicture.cpp:44`,
  `BoardPalette.cpp:115-117`, `BoardWeaver.cpp:96, 159-161`, `Guide.cpp:345`, `AreaChanges.cpp:279-281`,
  `AreaGlow.cpp:179`, `PersonParts.cpp:99`, and as statics `GetRed/GetGreen/GetBlue` in `ChangingPictures.cpp:40-42`.
  SupportLib's `Get8BitRedColour` and its fellows are what `ColourPicture.cpp:140` and `PersonPaintings.cpp:66` use.
- Opaque from three numbers: `Set32BitColour((uint32)r, (uint32)g, (uint32)b, (uint32)255)` over twenty times, and
  `MakeColour` (`ChangingPictures.cpp:45`) wrapping it. `Set32BitColour(uint32, uint32, uint32)` already is that.
- Brighter or darker: `ShadeColour` (`ColourPicture.cpp:173`, from `0xRRGGBB`), `DimColour`
  (`ChangingPictures.cpp:52`), the last line of `GetShadedColour` (`Guide.cpp:345`), `GetGuideColour`
  (`Guide.cpp:222`), and `ScaleMapColour` (`CityMap.cpp:149`, another area). One
  `ARGB32 ScaleColour(ARGB32 sColour, int32 iBrightness, int32 iOf)` in `ColourPicture.h`.
- One over another by its top byte: `PeoplePictures.cpp:451-455` (`PutOver`), `AreaMovers.cpp:649-653` (`Draw`),
  `:583-587` (`DrawPreview`, over black). One `ARGB32 MixColour(ARGB32 sOver, ARGB32 sUnder)`.
- A colour is written three ways: `0xRRGGBB` (`gauiCloths`, `ShadeColour(0x5c6f74, ...)`), raw `0xffBBGGRR` with a
  comment each time that red is lowest (`SMOKE_PAPER`, `MARKED_COLOUR`, `PERSON_OUTLINE_COLOUR`), and three numbers.
  `PeoplePictures.cpp:525` turns one into the other by hand:
  `sColour = 0xff000000 | ((uiSkin & 0xff) << 16) | (uiSkin & 0xff00) | ((uiSkin >> 16) & 0xff);`
  One `ARGB32 GetColour(uint32 uiRGB)` and the raw ones can go. `| COLOUR_BLACK` (`PictureScreen.cpp:292`) and
  `0xff000000` (`PeoplePictures.cpp:451`) both mean "opaque".

### 16. `PeoplePictures.cpp:251, 313, 350` — the same pixel is put three times, behind checks that do nothing
Duplication (the analyser's 73% and its 16-token statement). Certain. Keeps behaviour.

`DrawPaintedPart`, `DrawThingAt` and `DrawPart` each mirror x (`bMirror ? 2 * PERSON_FEET_X - 1 - iX : iX`), work out
`PERSON_DEPTH_MIDDLE + (uiNear - PERSON_NEAR_MIDDLE + sJoint.iNear) * DEPTH_UNITS / PERSON_NEAR_UNITS`, test
`(iX >= 0) && (iX < PERSON_PICTURE_WIDTH) && (iY >= 0) && (iY < PERSON_PICTURE_HEIGHT) && (iDepth >= psDest->cDepths.Get(iX, iY))`
and set colour and depth. `CPixelPicture::Get` gives clear (0) outside and `Set` does nothing there, so the four range
tests are dead in all three, and in `PutOver` (line 445). One
`void PutNearer(SPersonPicture* psDest, int32 x, int32 y, bool bMirror, int32 iNear, ARGB32 sColour);`.
Beside it: `sFeet.iX = 0; sFeet.iY = 0; sFeet.iNear = 0;` three times (lines 184, 222, 299), and the face and mirror
of a facing worked out three times (`:154-155`, `:302`, `:480-490`):
`((uiFacing == CS_East) || (uiFacing == CS_South)) ? 0 : 1` and `(uiFacing == CS_South) || (uiFacing == CS_North)`.

### 17. The colour accessor of an image is made in six places, and an RGBA image in four
Duplication (the analyser's 92 tokens; `MakePreviewImage` 77%). Certain. Keeps behaviour.

```cpp
pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
```
`AreaChanges.cpp:261`, `AreaGlow.cpp:439`, `AreaMovers.cpp:141, 576, 624`, `ColourPicture.cpp:74`, and three tests.
`OLMalloc<CImage>(eLifetime, w, h, PT_uint8, IMAGE_DIFFUSE_RED, ..., IMAGE_OPACITY, CHANNEL_STOP)`:
`ColourPicture.cpp:39`, `BoardPicture.cpp:138`, `AreaMovers.cpp:529`, `CityMap.cpp:447`. In `ColourPicture.h`:
```cpp
CImageAccessor*	CreateColourAccessor(Ptr<CImage> pImage);
Ptr<CImage>		MakeColourImage(ELifetime eLifetime, int32 iWidth, int32 iHeight);
```
`MakePreviewImage` is then `MakeColourImage` and a fill (`OTMalloc` is `OLMalloc(LT_Transient, ...)`).

### 18. A store picture's prop is looked up by hand in five places
Duplication. Certain. Keeps behaviour.

```cpp
psProp = mpcProps->Get(psShown->uiPicture - mpcStore->NumPatternPictures());     // after if (!mpcStore->IsProp(...)) continue;
```
`ChangingPictures.cpp:178-180`, `AreaGlow.cpp:124, 158`, `AreaMovers.cpp:371-375`, `:413-417`, and
`PictureStore.cpp:1088-1090`. One `SPropPicture* CPictureStore::GetProp(size uiPicture);`, NULL for what isn't a prop.
`CAreaMovers` then needs neither `mpcProps` nor `mpcShapes`. The middle of a prop's top on its picture is also worked
out twice, the same three lines: `ChangingPictures.cpp:666-669` (`TurnTopFan`) and `AreaMovers.cpp:382-385`
(`FindPlumes`).

### 19. `AreaMovers.cpp:301-308` and `:336-342` — a vehicle and a train's part are added by the same five lines; the area's size is asked eleven times through its depths
Duplication (two analyser notes). Certain. Keeps behaviour.

```cpp
sMover.pcPicture = &psPicture->cColours;
sMover.pcDepths = &psPicture->cDepths;
sMover.sCorner.Init(sMiddle.x + psPicture->sCorner.x, sMiddle.y + psPicture->sCorner.y);
sMover.iDepth = sPlace.x + sPlace.y;
AddMover(pArea, &sMover);
```
`void AddVehicle(Ptr<CCityArea> pArea, SVehiclePicture* psPicture, SInt32Vec3 sPlace);`, as `AddPerson` is.
`pArea->GetDepths()->GetWidth()` / `GetHeight()` are at lines 164, 179-180, 210-211, 256, 456 and 637: `CCityArea`
wants `GetWidth`/`GetHeight`. `GetWidth() / CELL_HALF_WIDTH + GetHeight() / CELL_HALF_HEIGHT` is in both `IsNear` (164)
and `FindPeople` (256): one `GetReach`.

### 20. `PictureStore.cpp` — the same few lines several times in one file
Duplication. Certain. Keeps behaviour.

- `DrawProps` (866, 890) and `DrawCell` (916, 933) are each written for `CBoardPicture` and for `CColourPicture`,
  differing in `Get(uiPicture)` / `GetColours(uiPicture)`. One private template each, or the two `Get`s overloaded on
  the destination.
- `TurnPattern(&sTurned, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn)`: lines 106, 261, 985
  (the analyser's 23 tokens). `void GetTurned(SFinePattern* psDest, size uiPicture);`.
- `DrawGuide(..., mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, ...)`:
  lines 970, 1095, 1260. `DrawGuideOf` can take the seen kinds and the depths as two more parameters.
- `uint16 auiEast[PATTERN_SIZE * PATTERN_SIZE]; uint16 auiSouth[...];` and the two sides fetched: `HasLitWall` (126),
  `HasWall` (998), `HasFan` (1013), `GetWindowLight` (1043).
- The 27 cells round a place: `x = sPlace.x + (i / 3) % 3 - 1; y = sPlace.y + i / 9 - 1; iLevel = sPlace.z + i % 3 - 1;`
  in `DrawSheet` (1128-1132) and `DrawMask` (1177-1181), whose `14` is "after the middle" of the other's order; and in
  another order in `PictureList.cpp:212-216`. `27` and `14` have no names.
- Where a tile sits on its sheet, `SHEET_CORNER_X - CELL_HALF_WIDTH, SHEET_CORNER_Y + 2 * CELL_HALF_HEIGHT - height`:
  lines 750-751 and 1171. `GetScreenPlace(x, y, mpcGrid->GetBase(x, y) + z * PATTERN_SIZE)`: lines 799, 1125, 1176.
- `mszDirectory.Empty() ? NULL : mszDirectory.Text()` (97, 428) undoes line 47's
  `(szDirectory != NULL) ? szDirectory : ""`; `CPropPictures::Init` does the same. Keep the pointer, or one getter.
- "Draw a guide as a made picture is": `DrawGuideOf(pcDest, StartMade(uiPicture)); StopMade();` at 571-572, 1028-1032
  and 1064-1067, each with the facades switched a different way round it.

### 21. A box of a sheet is worked out the same way in three functions; "3 headings a side" has no name
Duplication (the analyser's `LoadTurns`/`LoadWhole` 77%). Certain. Keeps behaviour.

`cBox.Init(i % VEHICLE_SHEET_ACROSS * W, i / VEHICLE_SHEET_ACROSS * H, (i % VEHICLE_SHEET_ACROSS + 1) * W, (i / VEHICLE_SHEET_ACROSS + 1) * H)`
in `LoadTurns` (`VehiclePictures.cpp:159`) and `LoadWhole` (206), and unpacked in `CPropPictures::LoadDriven`
(`PropPictures.cpp:611`). `LoadTurns` and `LoadWhole` are one loop over a table of headings with a box size and a
middle; each also cuts the same box out of the sheet once per colour (four scans for its edges) where once and a copy
would do. The number of headings between two sides is a bare `3` in `Get` (`(uiHeading + 1) / 3 * 3`, line 129),
`JoinHalves` (`eSide * 3`, 394) and `LoadDriven` (`uiTurn * 3`, twice): name `VEHICLE_HEADINGS / CS_Max`. `sinf(heading * 6.2831853f / VEHICLE_HEADINGS)` / `-cosf(...)` is at 278-279 and 443-444;
the second is inside `FindNearest`, so it is worked out again for every pixel of every vehicle's picture at start-up:
pass the forward vector in. `6.2831853f` is also in `ChangingPictures.cpp:672`, `PlumePictures.cpp:145` and
`Facades.cpp:873`.

### 22. `PersonWear.cpp` — who an outfit is for is tested twice, and a slot is turned into its bits by two switches
Duplication. Certain. Keeps behaviour.

```cpp
((psOutfit->uiDresses & WEAR_BIT(eDress)) != 0) && ((psOutfit->uiAges & WEAR_BIT(eAge)) != 0) && ((psOutfit->uiBuilds & WEAR_BIT(psWear->uiBuild)) != 0)
```
in `DressPerson` (244) and, negated, in `IsWornFor` (293): `static bool IsOutfitFor(const SOutfit*, EPersonDress, EPersonAge, uint8 uiBuild)`.
`switch (eSlot) { case PS_Legs: uiStyles = ...->uiLegs; ...` is in `IsWornFor` (297-304) and in `IsPaintedAs`
(`PersonPaintings.cpp:258-265`); a `uint32 auiStyles[PS_Max]` in `SOutfit` would take the first away (the second's
struct is the script's).

### 23. `PictureList.cpp:107-132, 180-229`, `Gather` and `PickPlaces` — the grid is walked twice for what one walk has
Duplication, and the analyser's unused result. Certain. Keeps behaviour (same order, same indices).

`AddUse` returns the picture's index and nobody reads it; `PickPlaces` then walks every cell again and looks the same
index up: `sKey.uiPicture = *mcFromPattern.Get(&uiKey);`. Count the surroundings in `Gather`'s own loop with what
`AddUse` returns, and leave `PickPlaces` only its last loop. `AddUse`'s `pcGrid` is only for `GetPatterns()`.

### 24. What "lit" means, and which props are screens and neon, are each tested in two files by enum ranges
Duplication and smell. Certain. Keeps behaviour.

- A glowing pixel: `IsGlowing` (`ChangingPictures.cpp:63`, most `>= 145`, spread `>= 60`) and `CAreaGlow::LookAt`
  (`AreaGlow.cpp:181-183`, `130` and `50`), with `GLOW_LEAST`/`GLOW_BRIGHT` in one file and `SIGN_BRIGHT`/
  `SIGN_COLOURED`, `GLOW_MOST`... in the other. If the two thresholds are meant to differ, one
  `bool IsLitColour(ARGB32 sColour, int32 iBright, int32 iColoured)` still says it once.
- A big screen: `(uiProp >= PR_BigScreen) && (uiProp < PR_Walkway)` in `ChangingPictures.cpp:339` and
  `AreaGlow.cpp:211`. `IsNeon` (`AreaGlow.cpp:49`) is seven such ranges and is in the glow's file though
  `ChangingPictures.cpp` includes `AreaGlow.h` only for it; `AreaGlow.cpp:207` has two more for tubes;
  `PropPictures.cpp:176, 185` two more for vehicles. A prop added in the middle of `EProp` changes what glows without
  a word. They belong in `Props.h` beside `IsVehicle` and `IsHung`, better as a flag in the prop table.

---

## Smells and elegance

### 25. `Guide.cpp` — a face is 0, 1 or 2; eight numbers travel together; fifteen helpers aren't `static`
Smell. Certain. Keeps behaviour.

`iFace` is the top, the side to the lower right, the side to the lower left, and is always a bare number:
`(iFace != 1)`, `(iFace != 2)` in `IsInJoint`, `GetBrightness(uiKind, 2)`, `apsFacades[1]`, `(eSide == CS_East) ? 1 : 2`,
`((iFace == 1) ? x : y)`. An `enum EGuideFace { GF_Top, GF_East, GF_South, GF_Max }` (`GUIDE_FACES` is its max).
`GetPaintedColour` takes 12 parameters and `GetInsideColour` 10; `uiKind, iFace, iX, iY, iHigh, x, y, z` are one thing,
where a line of sight stops: a `struct SGuideHit` filled in `DrawGuide`'s loop and handed to `GetFencePixel`,
`IsInJoint`, `GetPaintedColour`, `GetInsideColour`. How far along a face,
`((iFace == 1) ? PATTERN_SIZE * GUIDE_ACROSS - 1 - iY : iX)`, is at 284 and 424; `(psWalls != NULL) ? psWalls : &sTurned`
at 528 and 596. `GetFinerRise`, `AddSeen`, `GetStepsInCell`, `GoesPastJoint`, `IsInJoint`, `GetBrightness`, `IsFence`,
`GetFencePixel`, `FindGuideWalls`, `GetShadedColour`, `GetLiningKind`, `GetInsideColour`, `GetPaintedColour`,
`GetLevelsUsed`, `DescribePlace` are in no header and not `static` (as `ComparePictureUses` in `PictureList.cpp` and
`GetLight` in `BoardWeaver.cpp`), while `ChangingPictures.cpp`, `PropPictures.cpp` and `PersonClothes.cpp` mark theirs.
Names as plain as `GetBrightness` and `IsFence` will meet another one day at the linker.

### 26. `Guide.cpp:566-568`, `DrawGuide`, and `:632-747` — numbers without names, and a sort written out
Smell and elegance. Certain. Keeps behaviour.

```cpp
iHigh = iHigh * 20 - GetFinerRise(uiSlope, iX, iY, PATTERN_SIZE * GUIDE_ACROSS) * 3;
z = (iHigh >= 0) ? iHigh / (40 * GUIDE_HEIGHT_STEPS) : -1;
iHigh = iHigh / 20;
```
20 is a scale, 3 is what a rise of one fine cell across the tile comes to in it, 40 is twice 20: none is said.
`DescribePlace`'s `6`, `2`, `-2`, `5` are "most of the tile's 8" and "off the middle". `DescribeSeen` (727-746) picks
the next-most-seen kind by scanning the whole list each time with `uiLess`/`uiLast` as a cursor:
`pasSeen->QuickSort(CompareSeen)` (most pixels first, then kind), as `PictureList.cpp` sorts, and one loop.
`DrawGuide` itself (120 lines) is three jobs: follow a line of sight to what it hits (lines 548-589 and 616-619), colour
that (590-604), and note it (605-613). The first two are functions of the `SGuideHit` of 25.

### 27. `PictureStore.cpp:65-73`, `CPictureStore::Init` — every prop's picture is copied
Elegance. Likely worth it. Keeps behaviour.

```cpp
psStored->cColours.Init(pcProp->GetWidth(), pcProp->GetHeight());
psStored->cColours.Draw(pcProp, 0, 0);
```
`mcProps` holds each prop's picture and the store a second copy of all of them (some thousands of pictures, tens of
megabytes, copied at every start), kept alike only because neither is written again. `ChangingPictures` and `AreaGlow`
read `mcProps`' copy, `CityArea` the store's. Have `GetColours` return `&mcProps.Get(...)->cColours` for a prop and
leave the stored one empty; `IsFinished` can ask `mcProps` too.

### 28. `PictureStore.cpp:1224`, `WriteForPainting` — five jobs in 85 lines
Smell. Certain. Keeps behaviour.

It makes four folders, writes a line a picture, deletes a finished picture's three files, saves a guide, a sheet and a
mask, then the props and the palette. Cut at `MakeFolders()`, `DeletePainting(ui)` and
`bool SavePicture(const char* szFolder, size uiPicture, CColourPicture* pcPicture)` (the three
`GetFileName; Save; Kill` blocks at 1282-1294, and `SaveFinished`). `aszFolders[4]` is indexed by a bare `4` twice and
`for (i = 1; i < 4; i++)` means "all but Finished". Line 1261 writes `szList.AppendHexLower(psPicture->uiHash, 16)`
where `AppendName(&szList, ui)` is that. `bResult = cGuide.Save(...)` (1283) drops the `&& bResult` its two neighbours
have; harmless inside the loop's guard, but it reads as a slip.

### 29. `AreaGlow.cpp:275-368`, `CAreaGlow::Shed`, and `:417`, `Light` — "eighths" is a bare 8 fourteen times; an expression that does nothing
Smell. Certain. Keeps behaviour.

`Shed` is 95 lines with 25 locals and works "in eighths of a fine cell": `* 8`, `/ 8`, `DEPTH_UNITS / 8`, `* 8 / 5`,
`* 5 / 2`, `* 5 / 4`, `* 4 / 5`, `< 12`, `+ 12`, `+ 3`, `+ 5`, `+ 8`. Name `GLOW_PARTS 8`, the screen's 5 pixels a fine
cell across and 2.5 down from `CELL_HALF_WIDTH`/`CELL_HALF_HEIGHT`/`PATTERN_SIZE`, and cut the pixel's own sum
(338-356) out as `int32 GetLightAt(...)`. In `Light`:
```cpp
puiColour[i] = (uint8)Lesser(255, puiColour[i] + ((puiLight[i] * (puiColour[i] * GLOW_OWN / 256 + GLOW_OVER * 256 / 256)) >> 8));
```
`GLOW_OVER * 256 / 256` is `GLOW_OVER`. In `LookAt` (183) `(x >= cDepths.GetWidth()) || (y >= cDepths.GetHeight())` is
dead before `cDepths.Get(x, y) == 0`.

### 30. `AreaChanges.cpp:161-238`, `CAreaChanges::GetFrame` — which signs do what is in bare numbers
Smell. Certain. Keeps behaviour.

`iSort = uiOwn % 12` and then `iSort < 5`, `iSort == 0`, `iSort < 9`, `iSort < 8`, `(2 + iSort) / 10`, `- 32`,
`(iAt / 8) & 1`, `uiOwn >> 4`, `>> 5`, `>> 8`: the shares of windows, shops, fans and signs that flicker, by a number
each. Name the sorts (`SORTS 12`, `NEON_FLICKERING 5`, `NEON_LETTERED 8`, `FANS_TURNING 9` ...) and give each case of
the switch its own small function, as `MakeNeon`, `MakeScreen` are in `ChangingPictures`.

### 31. `AreaMovers.cpp:602`, `CAreaMovers::Draw`, and `:378`, `FindPlumes`
Smell and elegance. Certain. Keeps behaviour.

`Draw` finds everything that moves and then draws it; the drawing (627-662) tests every pixel of every picture against
the area's edges, where `CPixelPicture::Draw` and `CAreaDepths::Add` clip the two loops once. Cut it as
`DrawMover(pcColour, pArea, psMover)`. In `FindPlumes`:
```cpp
if ((psProp->uiProp != PR_SteamVent) && ((psProp->uiProp != PR_RoofVent) || (uiOwn % 3 != 0)) && (!bFlame || (uiOwn % 3 != 0)))
```
is "not (a steam vent, or one in three of the roof vents and oil drums)":
`bPlume = (uiProp == PR_SteamVent) || (((uiProp == PR_RoofVent) || bFlame) && (uiOwn % 3 == 0));`.
`FindPlumes` and `FindTurning` open with the same five lines over `pArea->GetShown` (see 18).

### 32. `ChangingPictures.cpp:196-266`, `LookAt`, and `:327-376`, `LookAtProp`
Smell and elegance. Certain. Keeps behaviour.

`LookAt` counts the orange and cyan pixels of the whole picture (213-220) and only then asks
`mpcStore->GetWindowLight(uiPicture)`, which, when it answers, returns through `MakeWindow` without the counts: ask
first. The shop's dimming is written in both, numbers and all:
```cpp
acFrames[i].Set(x, y, DimColour(sColour, (i == 1) ? 82 : 45));      // lines 256 and 309
```
`static void DimShop(CColourPicture* pcFrame, CColourPicture* pcLit, int32 iPercent)` and two named percents.
`LookAtProp` switches on the prop to choose `eChange` and `iFrames`, then on `eChange` to choose the maker, whose
`default:` is the beacon; `AddFrames` then sets `iFrames` again. One table row a kind
(`{eChange, iFrames, maker}`) says it once. Three loops kill the frames; `acFrames` wants an `InitFrames`/`KillFrames`
pair.

### 33. `PersonClothes.cpp:33-41`, `gauiSlotFirst`, and `:150`, `PickClothes`
Smell. Certain. Keeps behaviour.

```cpp
static const uint8	gauiSlotFirst[PS_Max + 1] = { 0, WL_Max, WL_Max + WM_Max, WL_Max + WM_Max + WT_Max, ...
```
is `EPersonSlot`'s order and each slot's count again, by hand; `gasPersonSlots[i].uiStyles` (PeopleTables, the
script's) has the counts. Sum them once, or check them against it. Nothing checks that
`PIT_Own + gauiSlotFirst[PS_Max]` still fits the `uint8` that `MakeClothesKind` returns. `PickClothes` takes nine
parameters, the first five the same at all five calls in `DressFromWardrobe` (itself eight): a small
`struct SDressing { CItemStore* pcItems; uint32 uiWardrobe; uint32 uiWorn; SPersonWear* psWear; EPersonAge eAge; uint8 uiDress; }`.
The chance is cut up by `>> 3`, `>> 5`, `>> 7`, `>> 9`, `>> 11`, `>> 13` with no word on why those.

### 34. Functions in the wrong file
Smell. Certain. Keeps behaviour.

- `GetFineScreenPlace` is in `PropPictures.cpp/h`; `GetScreenPlace`, its fellow, and all the numbers both use are in
  `Guide`. `VehiclePictures`, `ChangingPictures`, `AreaMovers` use it for things that aren't props. A third,
  `GetMoverPlace` (`AreaMovers.cpp:103`), is the same sum in walk units, and `PeoplePictures.cpp:554-555`
  (`DrawTouches`) and `VehiclePictures.cpp:281-282`, `VehicleColours.cpp:235-236` write it out again in floats.
- `WriteBoardPalette` is in `BoardPicture.cpp` and is about `BoardPalette`'s colours.
- `IsNeon` is in `AreaGlow.cpp` (see 24).
- `PersonClothes` (items and wardrobes, the simulation's) is the one file here that draws nothing.

### 35. Small things
Elegance. Certain. Keeps behaviour.

- `cPicture.Init(w, h); cPicture.Fill(COLOUR_CLEAR);` (`VehiclePictures.cpp:247-248`, `PropPictures.cpp:597-598`):
  `Init(w, h)` fills with clear already. `PutDriven` (`PropPictures.cpp:134`) tests the edges that `Set` tests, and is
  the one function here with no banner.
- `CTurningPictures::Init` makes all 24 frames 96 by 96 (880 KB) whether or not a sheet was loaded;
  `ETurningThing` exists only to size the table.
- `CPaletteChooser::Choose` (`BoardPalette.cpp:167`) works out `GetCubeRoot(psWanted->iPixels)` for every colour on each
  of the 256 rounds; it never changes: keep it in `SPaletteWanted`. `CBoardWeaver::Init` (`BoardWeaver.cpp:159-162`)
  finds each colour's three lights and then `GetEyeColour(sColour, ...)` finds them again; call the `int64` one.
- `GetPartPixel` (`PersonParts.cpp:102-109`) works out a colour's three "halves" again for each of the nine tags.
  `CPersonParts::LoadSheet` is given `psSlot` and turns it back into `(EPersonSlot)(psSlot - gasPersonSlots)`.
- `CPixelPicture::Recolour` and `NumDrawn` go through `maPixels.Get(ui)` a pixel at a time where `Fill`, beside them,
  uses `GetData()`.
- `PERSON_FRAMES` (`PeoplePictures.h:32`) is used by nothing but a test.
- `CPropPictures::WriteForPainting` (`PropPictures.cpp:746-748`) calls the index into a region's props `uiProp` and
  then reads `->uiProp` from it.

---

## The analyser's findings in these files

| Finding | Verdict |
|---|---|
| `Guide.cpp:216` warning, `GetBrightColour` same as the test's `GetGuideColour` | **Done already** in the working tree (renamed, declared in `Guide.h`, the test's copy gone). |
| `PersonClothes.cpp:250` / `PersonWear.cpp:267` warning, `{WT_GangJacket, WT_SuitJacket, WT_TightSuit}` | **Worth doing**, and more: finding 4 (`IsOneCloth` and `MatchCloths`; the copy has lost a clause). |
| `PersonPaintings.cpp:212` / `PersonParts.cpp:248` warning, 13 statements of the two `AddPart`s (and the 86% notes) | **Worth doing**: finding 13. |
| `PersonPaintings.cpp:146` / `PersonParts.cpp:204`, `LoadSheet` 83%, and the 16-token statement | **Worth doing**: finding 12. |
| `AreaChanges.cpp:261`, the 92-token statement in 6 places | **Worth doing**: finding 17. |
| `AreaMovers.cpp:523` / `BoardPicture.cpp:131`, `MakePreviewImage` 77% | **Worth doing**, as `MakeColourImage`: finding 17. The two bodies differ in what fills the image, so share the making, not the loop. |
| `AreaMovers.cpp:158`, `GetDepths, GetWidth, GetDepths, GetHeight` in 5 functions | **Worth doing**: finding 19. |
| `AreaMovers.cpp:232`, two statements in 3 places | **Worth doing**: finding 19 (`AddVehicle`). |
| `AreaDepths.cpp:97`, `GetRow` bypassed | **Worth doing**: one line, `piDest = GetRow(iTop + y);`. |
| `AreaDepths.h:47`, data clump `iLeft, iTop, x, y` | **Not worth doing**: the three functions use them differently (a corner and a pixel; a corner and a cell). |
| `ChangingPictures.cpp:45`, `MakeColour`'s statement in 3 places | **Worth doing**: finding 15 (`Set32BitColour(r, g, b)` is it already). |
| `Guide.cpp:183`, data clump; `:377`, `:407` long parameter lists | **Worth doing**: finding 25 (`SGuideHit`). |
| `Guide.h:64`, `DrawGuide` takes 8 | **Not worth doing** by itself: four are optional outputs with defaults. It shortens if `DrawGuide` is cut as in 26. |
| `Guide.cpp:462`, `GetLevelsUsed` 75% like `IsOpen` | **False**: both walk a pattern, for different answers. |
| `PeoplePictures.cpp:251` / `:350`, 73%, and `:280`, 16 tokens in 3 places | **Worth doing**: finding 16. |
| `PeoplePictures.h:85`, `:86`, 8 parameters | **Not worth doing** alone; `DrawPaintedPart` loses two if finding 16's `PutNearer` takes the pixel. |
| `PersonClothes.cpp:150`, clump and 9 parameters; `PersonClothes.h:39`, 8 | **Worth doing**: finding 33. |
| `PictureList.h:58`, `AddUse`'s result unused | **Worth doing** by using it: finding 23. |
| `PictureStore.cpp:36`, `msPalette` not set in `Init` | **False**: it is read only once `mbPalette` is true, and `ChoosePalette` sets it first. The members that *are* read too soon are in finding 2. |
| `PictureStore.cpp:106`, 23 tokens in 3 places | **Worth doing**: finding 20. |
| `VehiclePictures.cpp:140` / `:182`, `LoadTurns` / `LoadWhole` 77% | **Worth doing**: finding 21. |
| `VehiclePictures.cpp:280`, integer division cast to float | **False**: `(float)(PATTERN_SIZE / 2 - TAXI_SIGN_PLACE)` is 8 / 2 - 2, exact. |
| `TurningPictures.h:37`, `TT_BarScanner` never used | **Not worth doing** as said: deleting it takes the bar scanner's row out. The enum only sizes the table (finding 35). |
| `AreaGlow.h:25`, `PersonThings.h:25`, `TurningPictures.h:24`, includes | **Done already** in the working tree. |
