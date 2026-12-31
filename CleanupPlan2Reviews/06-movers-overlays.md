# Part 06: what moves or changes over a drawn area

Read whole: AreaMovers, AreaDoors, AreaFans, AreaPanes, AreaSways, AdvertPainter, BlindPainter, PanePainter, PanePictures,
SashDrawer, FanDrawer, HangingThings, Headlights, LiftPictures, MoverOrder, MoverPlaces, NeonDesigns, PeoplePictures,
TurningPictures, VehicleColours, VehiclePictures, WorkPictures, SwayLayers, SwayPicture, SwaySprings, WindowClimbs,
WindowGlass, WindowOpening, WeldSparks, CandleFlames, LiveFlames, FlameField, PersonPreview (.h and .cpp of each).
Nothing was changed, built or run. Line numbers are of the files as they were on 2026-12-31.

One real fault was found (1.1). The rest of the code is careful: indices and pointer lifetimes that looked doubtful held
when followed. The larger matter is structure: two families of "things over the area" with no common shape, one very
large class (CAreaMovers) and one very large struct (SAreaMover), and the same small picture struct and picture pool
written several times.

## 1 Real problems

1.1 **AreaMovers.cpp:1845-1853, CAreaMovers::DrawPreview: a person who is not shown is drawn from an unset struct.**
```
bShown = ...GetShown(uiWho, &sPerson);
if (!bShown) { sPerson.sPlace.Init(0, 0, 0); sPerson.uiFacing = CS_East; sPerson.uiOn = PR_Max; sPerson.ePose = IsWeapon(sPerson.eCarried) ? ... }
... DrawPerson(&sPerson, ...)
```
CPeopleShown::FindUnarmed (PeopleShown.cpp:1167-1170) returns false for someone gone, covered or in a tank *before it
sets any field*. So `eCarried` (read on the next line), `psWear` (a pointer that mcPeople.Draw follows), `bBaby`,
`uiWalked`, `iTwist`, `uiSmoke`, `bHeld` and `bInside` are whatever was on the stack. The viewer calls it each tick with
the chosen person (CityWindow.cpp:675, `ShowPicture(&mcMovers, ..., muiChosen)`) and does not check that they are still
shown. To do: have GetShown fill the struct with a standing default before its early returns (best: every caller gains),
or have DrawPreview draw nobody when `!bShown`. Sure of the code; likely reachable (the chosen person dies or goes into a
tank). Changes behaviour only in that case, which is undefined today.

1.2 **LiveFlames.cpp:425/441, DrawUnderWok: an index can be -1.**
`iField = GetFoot() + floorf(fAside / WOK_WIDER)` then `maafHeat[y][iField]`. With the field's foot at its windward limit
the sum can be one below the row's first. It reads a neighbouring float inside the object, so it is a wrong pixel, not a
crash. Only if a wok fire gets wind; I did not confirm that woks can be outdoors. To do: clamp iField. Unsure. Keeps.

1.3 **SAreaMover::Init (AreaMovers.cpp:55 and 91) does not set sBox; SAreaDoor::Init (AreaDoors.cpp:31) leaves fourteen
fields unset** (uiX, uiY, iStorey, uiSide, bBack, bDouble, bRises, uiFirst, uiLast, sCorner, sSize, iLeft, iRight,
iTall). Every path that exists sets them before they are read (MakePerson, MakeVehicle, AddProp, AddOnProp, MakeLiftPart,
MakeCradlePart, FindFilled; AddDoor then MakeLeaf/MeasureLeaf). It is correct now and breaks with the next new path. To
do: set them in Init. Sure. Keeps.

1.4 **NeonDesigns.cpp:57-74, STubes::AddPoint/EndLine write fixed arrays with no check.** `afX[iPoints] = x; iPoints++`
against TUBE_POINTS 64 and TUBE_LINES 24. The largest design today uses 40 points and 15 lines (MakeBladeLong), so
nothing overruns. A longer sign would write past the struct on the stack without a word. To do: an assert in both. Sure.
Keeps.

1.5 **AreaSways Kill: a kind left at SKM_Read would leak cPlaces and cSheet.** Find always reads and then makes, so it
does not happen. Note only. Sure. Keeps.

Looked at and found right: masPictures of CPeoplePictures is allocated whole (2048), so SAreaMover's pointers into it stay
good; masParts pointers are not kept across an Add; AddCarrier's `sPart.pcWithin->GetHeight()` is only reached with
pcWithin set; FlameField's `pfHere[x - 1]` is in range (pfHere is row + 1); MoveFoot's memmoves; CSwaySprings' weights;
Headlights' ray index; CandleFlames' flood fill (Get returns clear outside); CAreaPanes::DrawPixels' buffers (DrawPane
keeps each group within GLOW_PIXELS columns); DrawSash's clipping; CAdvertPainter's `% (Lesser(iWide, iHigh) / 4)` (the
smallest film gives 3).

## 2 Classes, data structures and ownership

2.1 **Two families do the same kind of job and only one has a base.**
- *Drawn over the area* (CAreaOver, AreaDrawer.h:55): CAreaMovers, CAreaPanes, CAreaMarks, CCitySmoke, CWindArrows.
- *Swap a picture's look* (no base): CAreaDoors, CAreaFans, CAreaSways, and CAreaChanges. Each writes
  `SAreaLook::pcInstead / sInstead / iInstead / bNearer` of the area's drawer.

Both families have Init, Kill, Find(area) "when the area's pictures are chosen" and Choose(...) "each frame", but no two
signatures agree: `Find(Ptr<CCityArea>)`, `Find(pArea, CCityFans*)`, `Find(pArea, threads)`, `Find(&mpArea, air, ms,
under, flames)`; some take `Ptr<CCityArea>`, some `CCityArea*` (AreaSways AddShown/Place, AreaFans GetRuns via `&pArea`).
To do: give the second family a small base too (say CAreaLooks: `Find(area)`, `Choose(area, tick)`), take the area the
same way everywhere, and pass the rest at Init. Then CityWindow.cpp:886-890 and 727-735 become two loops. Likely. Keeps.

2.2 **The CAreaOver chain is five private pointers with two names.** CAreaDrawer::mpcOver and CAreaMarks::mpcOver (drawn
*after* me); CAreaPanes::mpcUnder, CCitySmoke::mpcUnder, CWindArrows::mpcUnder (drawn *before* me). Each DrawRows repeats
`if (mpcUnder != NULL) mpcUnder->DrawRows(psRows, pcGlow);`. The chain is rebuilt every frame through unrelated calls
(CityWindow.cpp:733-744): `mcMarks.Find(mpArea, &mpSimulation, &mcMovers)`, `mcPanes.Choose(..., &mcMarks, &mcMarks)`,
`mcSmoke.Find(..., &mcPanes, ...)`, `mcArrows.Find(..., &mcSmoke)`. The order (marks, movers, panes, smoke, arrows) is
written nowhere in one place, and marks run forwards while the others run backwards. To do: the drawer takes an ordered
list (`CArrayTemplatePtr<CAreaOver>` or `Draw(CAreaOver** ppcOvers, size uiOvers)`) and calls each in turn; the five
members and the five null checks go. CAreaMovers::DrawRows' `psRows->Settle()` (AreaMovers.cpp:1985) stays where the
movers end. Sure of the code; likely worth it. Keeps.

2.3 **`mcPanes.Choose(..., &mcMarks, &mcMarks)`: one object passed twice in two roles** (AreaPanes.h:101, `CAreaOver*
pcUnder, CAreaMarks* pcMarks = NULL`). CAreaPanes uses CAreaMarks as what is drawn before it and as where cracks and the
smashed shop front come from. With 2.2 the first role goes; the second is better given once at Init. Sure. Keeps.

2.4 **SAreaLook::pcInstead has three writers and no owner.** AreaDoors.cpp:892 (`pcInstead = bRuns ? &psPicture->cRuns :
NULL`), AreaFans.cpp:254-264 (a wall fan stands back if `pcInstead != NULL && != psFan->pcLast`; a prop fan overwrites
whatever is there), AreaSways.cpp:642-648 (`&mcNothing` or `&psSway->cRuns`). Who wins is the order of the calls in
CityWindow.cpp:727-731 plus that one test in the fans. The pointers go to an element of
`CArrayTemplate<SDoorPicture>`, a heap SFanPictures and a heap SAreaSway; each is freed by its class's next Find or Kill.
It is safe only because every Find follows the area choosing its pictures afresh, which no code states. To do: one setter
on the drawer, `SetInstead(uiShown, pcRuns, ...)`, with a rule for who may replace whom, and a line in each header saying
the class must outlive the area's next choosing. Sure of the code; no fault found. Keeps.

2.5 **SAreaMover is five things in about 200 bytes**, copied masFound to masMoved to masSeen on every Blend:
picture and placing (pcPicture, pcDepths, sCorner, iDepth, sBox, bLong); who it is (uiWho, uiVehicle, uiDriver, uiDriven,
uiAtWheel, uiGlassLift); what it is seen within (pcWithin, sWithin, pcSeats, iSeats, bAround, pcGlass, iGlass, bHangs,
bMark, iRows); blending (uiMover, sPlace, sBack); parts (uiParts, uiFirst). Most movers use one or two of the groups. To
do: `SMoverPicture` (see 2.7), `SMoverWithin` (pointed to, only riders and those behind glass have one), and the ids as
one tagged id. Likely. Keeps.

2.6 **CAreaMovers does six jobs** in about 2,000 lines: finding (FindPeople, FindVehicles, FindParked, FindOpenDoors,
FindTrains, FindGlassLifts, FindOutsiders, FindFlames, FindTurning, FindFilled), ordering (IsBehind, PutInOrder,
NumWrong), blending (Blend, Shift, GetBlended, mcPlaces), drawing (DrawRows, DrawMover, DrawPixels), picking (FindWhoAt,
FindDriverAt, FindVehicleAt, IsCovered), and the preview, marks and headlight feed (masLamps, LightRoads). It splits on
its own seams: finders that only append to a list (people; vehicles and what rides them; props that burn, turn or fill),
a `CMoverList` that orders and blends, and the drawing and picking that read the list. MoverOrder and MoverPlaces were
already taken out this way. masRiders is a member used only inside Find. Likely. Keeps.

2.7 **The same struct six times: "colours, depths, maybe a corner".** SVehiclePicture (cColours, cDepths, cSeats,
sCorner), SLiftPicture, SWorkPicture, SFlashPicture, SCandlePicture, SPersonPicture (and SPropPicture in the store).
Each has its own Init and Kill of the same two pictures. To do: one `SMoverPicture { CColourPicture cColours;
CDepthPicture cDepths; SInt32Vec2 sCorner; Init; Kill; }`, the others hold or derive from it, and SAreaMover takes one
with a single call instead of three assignments at each maker. Sure. Keeps.

2.8 **Three pools of "pictures that live until Restart".** CPeoplePictures masPictures + muiPictures (2048, fixed),
masFlashes[16] + muiFlashes, and CCandleFlames mapsPictures + muiDrawn. The third is borrowed by something else:
AreaMovers.cpp:1259 takes a candle picture to draw weld sparks into. To do: one small class (`CPicturePool`: Init(most),
Restart, Get) owned by CAreaMovers and handed to the makers. Sure. Keeps.

2.9 **CLiveFlames is two things.** A cache of simulated fires (mapsFlames[32], each with a CFlameField and its picture),
and masSeen, the list of where flames are on this area, which CAreaMovers::AddFlame writes and CCitySmoke reads. The
second is the area's, not the cache's. To do: masSeen moves to CAreaMovers (which already has GetFlames). Likely. Keeps.

2.10 **SFanPictures is two structs told apart by `uiPicture == SIZE_MAX`**: a prop's fan (uiProp, uiTurn, sDisc, cDepths)
and a wall fan seen from its room (uiPicture, eSide, bUpper, fMiddle), with acRuns[144] and abMade[144] side by side. To
do: two structs over a shared "runs by turn" part, or at least an `IsProp()`; one array of `{bMade, cRuns}`. Likely.
Keeps.

2.11 **SAreaDoor mixes what a door is with what was last drawn of it; CAreaDoors does three jobs.** State (where, iOpen,
iWanted) and drawing cache (uiFirst, uiLast, sCorner, sSize, iLeft, iRight, iTall, asLeaf, bOld, iMade) in one struct.
The class finds doors, decides who wants them open (LookAhead, LookAtLift, LookAtCars, LookAtLoading, Want, WantAlong,
WantShutter, MoveDoors: it reads walkers, lifts and vehicles) and paints them (IsLeaf, OpenWide, MakeLeaf, MeasureLeaf,
GetSlid, OpenSide, MakePicture). Fans have FanDrawer, panes have PanePainter, SashDrawer and BlindPainter; doors have
nothing taken out. To do: `DoorDrawer` (the painting, free functions over a leaf) and `DoorWants` (who opens what), with
CAreaDoors left as the list. Likely. Keeps.

2.12 **SAreaPane has the same split, and four parallel arrays by side.** `apasPictures[CS_Max]`, `apasBlinds`,
`auiBlinds`, `auiWindows`, `asOpenings`, `auiOpen`, `asHoles`, `abBarred`: eight arrays indexed alike. To do: `SPaneSide`
with those eight members and `asSides[CS_Max]`; ChoosePicture, FindWindows and ChooseOpen then each take one side. Sure.
Keeps.

2.13 **Two box structs of one shape.** SGlassBox (uint8: uiLeft, uiTop, uiRight, uiEnd; WindowGlass.h:49) and SPaneBox
(int32: iLeft, iTop, iRight, iEnd; PanePainter.h:34). The conversion is written out field by field three times
(WindowOpening.cpp:47-50 and 91-94, AreaPanes.cpp:403-406), and SPaneBox, defined by the painter, is used by
WindowOpening, SashDrawer, AreaPanes and AdvertPainter. To do: keep SGlassBox for the stored tables, give SPaneBox
`Init(const SGlassBox*)`, `Has(x, y)` and put it in WindowGlass.h. The "is it inside" test is written five times
(WindowGlass.cpp:103, PanePainter.cpp:144, SashDrawer.cpp:282, AreaPanes.cpp:573, and GetOutside at AreaPanes.cpp:372).
Sure. Keeps.

2.14 **Members that only carry arguments.** CAreaSways mpcAir, miMilliseconds, mbBlueFirst exist to reach the thread
function; SSwayKind keeps loader state (cPlaces, cSheet) "only while SKM_Read"; CAdvertPainter and CPanePainter are
classes made on the stack for one call (PanePictures.cpp:116-120) whose members are that call's locals. The painters are
fine as they are small; the sway ones are better as a struct handed to ShareAmong, as AreaPanes does with SGlassLooking
(AreaPanes.cpp:148). Likely. Keeps.

2.15 **House style of owned heap things differs between neighbours.** CCandleFlames: `CArrayTemplate<SCandleProp*>`,
`CArrayTemplate<SCandlePicture*>` and plain `free()`. AreaFans and AreaSways: CArrayTemplatePtr and SafeFree/SafeKill.
CLiveFlames: a fixed array of pointers. CPanePictures: plain `malloc` (PanePictures.cpp:139, 166) with SafeFree. To do:
CArrayTemplatePtr and NewMalloc/SafeKill throughout. Sure. Keeps.

2.16 **Two uint8 parameters in opposite orders.** `AddVehicle/MakeVehicle(..., uint8 uiKind, uint8 uiHeading, ...)`
against `AddLamps(..., uint8 uiHeading, uint8 uiKind, ...)` and `CHeadlights::Add(place, uiHeading, uiKind)`. The calls
that exist are right. To do: one order. Sure. Keeps.

2.17 **Ids are bare integers with meaning in their values.** uiWho, uiVehicle, uiDriver, uiDriven, uiAtWheel (uint16 with
BEHAVIOUR_NONE, and OUTSIDER_WORK_FIRST added for outsiders) and uiMover (`EMoverSort << 24 | number`). To do: a small
`SMoverId { EMoverSort eSort; uint32 uiNumber; }` with Make and equality; it would replace the shifts in MoverPlaces too.
Likely. Keeps.

2.18 **CHeadlights is owned by CAreaGlow but filled by CAreaMovers.** Its vehicle list is rebuilt from
CAreaMovers::masLamps on every Blend. That is a fair split (glow owns light), but masLamps is then a second copy of the
same list. To do: CAreaMovers adds straight to the glow's headlights during Blend. Unsure it is worth it. Keeps.

2.19 **CPanePictures can hold up to 2 x 8 x 5 x 64 pictures of 15 KB and never lets one go.** In practice far fewer are
made (four big kinds of glazing, a few lights). Note only; say the bound in the header. Sure. Keeps.

## 3 Duplication

3.1 **Heading to a forward vector, three ways.** MoverOrder.cpp:31 (gasForward, a table of ints times 256),
VehiclePictures.cpp:67 (GetForward: sinf, cosf of ONCE_ROUND), Headlights.cpp:96 (`2.0f * 3.14159265f /
VEHICLE_HEADINGS`). To do: one `GetHeadingForward(uiHeading)` beside VEHICLE_HEADINGS. Sure. Keeps (the table and the
sines agree to the table's precision; check MoverOrder's rounding if it is replaced).

3.2 **Two pi, four ways.** ONCE_ROUND (ColourPicture.h:35), FAN_ROUND_ONCE 6.2831853f (FanDrawer.cpp:38), a literal at
CityFans.cpp:620, Headlights.cpp:96; and DEGREES_IN with forty digits at NeonDesigns.cpp:27. Sure. Keeps.

3.3 **One constant defined twice.** SWAY_LEAST_REACH 1.7f in SwayLayers.cpp:31 and SwaySprings.cpp:28; FLAME_FOOT_HALF
7.6f (LiveFlames.cpp:30) is BURNING_HALF 7.6f (FlameField.cpp:30). To do: one each, in the shared header. Sure. Keeps.

3.4 **The iso projection is written out about eight times.** GetWalkScreenPlace (PersonPreview.cpp:80),
WorkPictures.cpp:218 (GetScreenOf), AreaMovers (GetWindAt, AddFlame, GetPlaceAt), PeoplePictures.cpp:794 (DrawTouches),
SwayPicture.cpp:152 (MoveCorners), HangingThings (GetOnPicture), SashDrawer.cpp:52 (gasAlong, gasOut: the same steps as
tables). To do: one helper in Guide, in walk units and in fine cells. GetWalkScreenPlace is declared in PersonPreview.h
yet used by AreaMovers and Headlights: it is the natural start. Sure. Keeps.

3.5 **VehiclePictures: "name + suffix, GetPaintedFileName, LoadSized" five times** (LoadDoors 302, LoadInside 391 and
398, LoadNear 442, LoadOpen 575). LoadDoors also calls DrawDepths once per colour (four times) for the same shapes, where
Init copies colour 0's depths. To do: `LoadPart(szSuffix, ...)`; draw depths once. Sure. Keeps.

3.6 **Three switches on EFlameKind** (GetFlameSize, GetFlameFoot, GetFlameNearer; LiveFlames.cpp:243, 258, 274). One
table row per kind. Sure. Keeps.

3.7 **The pane of a layout is worked out twice.** PanePainter.cpp:83 (static GetPane) and AreaPanes.cpp:394-400 inside
FindPane, the same four lines. To do: make GetPane public and call it. Sure. Keeps.

3.8 **`&masGlass.Get(psPane->uiPicture)->sGlass.asGlazing[iSide]` six times** (AreaPanes.cpp:293, 327, 355, 435, 545,
628). To do: `GetGlazing(psPane, iSide)`. Sure. Keeps.

3.9 **"Mix a see-through colour over the area's pixel" four times.** `psRows->puiColours[uiAt] =
MixColour(GetOrderedColour(sColour, psRows->bBlueFirst), psRows->puiColours[uiAt])`: AreaPanes.cpp:638 and 641,
SashDrawer.cpp:230, AreaMovers DrawPixels. And "light a strip and write it": PutSolid (SashDrawer.cpp:94) against
AreaMovers.cpp:1960, AreaMarks.cpp:341, PersonPreview.cpp:391. To do: `SAreaRows::MixOver(uiAt, sColour)`, and PutSolid
moves beside SAreaRows for all four to use. Sure. Keeps.

3.10 **CPanePictures::Get and GetBlind share "make it if it is not there"** (PanePictures.cpp:129 and 155). A small
`Make(ARGB32** ppasPicture)` that allocates; the two painters differ. Sure. Keeps.

3.11 **One pass over the area's shown pictures, three times.** FindFlames, FindTurning and FindFilled each loop
`pArea->NumShown()` with `psProp = mpcStore->GetProp(...); if (psProp == NULL) continue;`. One loop that asks each. Sure.
Keeps.

3.12 **Smaller ones.** The sorted insert `for (uiPlace = N; uiPlace > first && Get(uiPlace - 1)->iDepth > d; uiPlace--)`
at AreaMovers.cpp:323, 641, 978. `(uint8)(GetFacing(psVehicle) * VEHICLE_HEADINGS_A_SIDE)` at 836 and 865. `sShift =
GetScreenShift(...) + msMoved` in Blend and PutInOrder. `sizeof(a) / sizeof(a[0])` where NUM_ROWS exists
(SwayLayers.cpp:502, SwaySprings.cpp:224, HangingThings.cpp:100, PanePainter.cpp:285 and 310, AdvertPainter.cpp:77-79).
FanDrawer.cpp:145 GetAt and CSwayPicture::Get repeat the bounds check that CPixelPicture::Get makes. The layer pixel
index `(size)y * psLayer->sSize.x + x` four times in CloseBall (HangingThings.cpp:644-651). Line stepping in
PanePainter.cpp:238 and WindArrows.cpp:286. Sure. Keeps.

3.13 **"<kind> doors.png" names two different sheets**: LoadDoors' overlay for cars and LoadOpen's whole vehicle for the
kinds that are walked into. Not a fault; a different suffix for one would stop the next reader. Sure. Keeps (a file
rename).

## 4 Reuse and elegance

4.1 **A sliding door is repainted every tick it moves.** AreaDoors FindOld marks a door old whenever `iOpen != iMade`, and
MakeOld then runs MakeLeaf, which fetches the colours of every one of its pictures. The leaf depends on the pictures'
looks, not on how far it is open; only GetSlid does. To do: make the leaf when the looks change, slide it each tick.
Likely. Keeps.

4.2 **FindDoor and FindShutter are linear over all doors, and Want calls them about ten times per walker per tick.** Fine
for the doors an area has now; an index by cell would make it flat. Likely. Keeps.

4.3 **ChooseCracks is panes times cracks every frame** (AreaPanes.cpp:432), and masCracks is rebuilt each frame though
cracks change rarely. To do: rebuild when CAreaMarks says its cracks changed. Likely. Keeps.

4.4 **PutInOrder is recursive and quadratic, every Blend.** Fine at today's counts. Note only.

4.5 **EGlazing's facts are in five places**: GetPlaces (AdvertPainter.cpp:87), GetPaneLayout (PanePainter.cpp:66),
GetTiltingPane (PanePainter.cpp:102), FindOpening (WindowOpening.cpp:68), GetPaneTint (PanePictures.cpp:82). To do: one
`SGlazingKind` row per EGlazing in WindowGlass.cpp (layout or NULL, adverts or NULL, how it opens, which panes tilt), the
five functions read it. Likely. Keeps.

4.6 **House style.** PeoplePictures.cpp:713: tables static inside DrawSmoke (file scope, g prefix). AreaSways.cpp:144:
strcmp, not StringCompare. PanePictures.cpp:139/166: malloc, not NewMalloc. SashDrawer.cpp:246: GetSlidAt's iDown is
never used. AreaMovers.cpp:1209: AddCandles' psProp is never used. CSwayView::SetDepth and CHangingCutter::AddStill/
AddPart grow maiDepths one Add at a time where the size is known. Sure. Keeps.

4.7 **CAreaFans::Find calls FindInside, which makes a cache entry, even when the fan is CITY_FAN_NONE.** Likely. Keeps.

4.8 **FanDrawer.cpp:131: the middles of particular paintings' discs are written in the code.** They belong with the
paintings' other measures. Likely. Keeps.

4.9 **WindowClimbs.cpp:177: the last test could be the first.** FindWindowClimb fills the whole line and then returns
whether the room is a home. Testing that with the other early tests saves the work for every other window. Line 90-92:
the search square is clamped at 0 but not at the city's far edge; it relies on GetRoomAt refusing places outside. Unsure
whether that is promised. Keeps.

4.10 **TurningPictures: for things with more than one turn (brass rings) the phase from uiTurn is still added**, though
the comment says it is for those with one. Harmless. Unsure.

## 5 Where files belong

5.1 **WindowClimbs is not drawing.** It works out a burglar's way in at a window for CCityBehaviour, CityWindowThefts and
WalkerClimbs. It belongs with the simulation's windows (CityWindows, WindowsNow, WalkerClimbs), not with panes.

5.2 **IsFarSide (WindowGlass.h:97) is a fact about city sides, not glass.** Guide.cpp, AreaMarks, PictureStore and
BuildingFittingsGlass include WindowGlass.h for it. It belongs in CitySides.h.

5.3 **WindowGlass and WindowOpening are about buildings; the rest of the pane files are about drawing.** FindGlazing and
FindRoofGlazing are called when pictures are made, FindOpening by the city's windows. A filter "Windows (what they are)":
WindowGlass, WindowOpening. A filter "Panes (how they look)": AreaPanes, PanePictures, PanePainter, BlindPainter,
AdvertPainter, SashDrawer.

5.4 **NeonDesigns is the design of signs**, used to make the neon props and by AdvertPainter. It belongs with the props'
painting, not with movers or panes.

5.5 **Headlights belongs with AreaGlow** (its owner). **GetWalkScreenPlace belongs in Guide**, not PersonPreview.
**PutSolid belongs with SAreaRows (RunPicture)**, not SashDrawer. **SWallPlace is fine in SashDrawer.**

5.6 **Suggested filters for this part.**
- Area overlays: AreaDrawer's CAreaOver, AreaMovers, AreaPanes (with AreaMarks, CitySmoke, WindArrows from other parts).
- Area looks: AreaDoors, AreaFans, FanDrawer, AreaSways (with AreaChanges).
- Movers: MoverOrder, MoverPlaces, PeoplePictures, PersonPreview, VehiclePictures, VehicleColours, LiftPictures,
  WorkPictures, TurningPictures.
- Flames: LiveFlames, FlameField, CandleFlames, WeldSparks.
- Sway: SwayLayers, SwayPicture, SwaySprings, HangingThings.
- Panes; Windows; as 5.3.

5.7 **Files that hold two topics.** AreaMovers (finding, ordering and blending, drawing, picking: see 2.6). AreaDoors
(who wants a door open; painting it: see 2.11). LiveFlames (the cache; where flames are seen). PersonPreview (the
preview; the walk projection). WindowGlass (glazing; IsFarSide). SashDrawer (sashes; bars; PutSolid). NeonDesigns (the
ENeon list of props; the tubes; the designs).
**Two files that are one topic.** VehiclePictures + VehicleColours (fine apart, one filter). LiveFlames + FlameField
(fine apart). WindowGlass + WindowOpening could be one file. BlindPainter (77 lines) could live in PanePainter.

## Analyser notes looked at

| Note | Verdict |
|---|---|
| AreaMovers.cpp:55/91 sBox not set | true (1.3) |
| AreaDoors.cpp:23/24 member not initialised (SDoorPicture cRuns) | true, meant: bRuns guards it |
| AreaDoors.cpp:278/284 repeated pattern with CityFights | false: unrelated code |
| AreaMovers.cpp:479, LiftPictures.cpp:51 HelperBypassed IsFarSide | false: a facing and a loop index, not "is the wall's inside seen" |
| CitySides.cpp:154/162, StreetFittings.cpp:898, PrisonFittings.cpp:187, GroundFittings.cpp:337 HelperBypassed IsFarSide | false by meaning (which end is first), same expression; other parts' files |
| AreaMovers.cpp:496/745/1159 repeated expression | true, small (3.11, 3.12) |
| AreaMovers.cpp:1209 unused psProp | true |
| AreaPanes.cpp:293 repeated expression | true (3.8) |
| AreaPanes.cpp:638 repeated expression | true (3.9) |
| AreaSways.cpp:144 strcmp | true |
| BlindPainter.h:24 include of WindowGlass.h | true: only the .cpp needs it |
| PanePictures.h:24 include of ColourPicture.h | true: PanePainter.h brings it |
| MoverOrder.h:24 include of Guide.h | true as far as I can see |
| WindowsNow.h:25 include of WindowOpening.h | not checked (another part) |
| CandleFlames.cpp:286, PeoplePictures.cpp:103/192 repeated expression | true: the picture pools (2.8) |
| FanDrawer.cpp:178 integer division to float | false: FAN_SWINGS / 2 is meant |
| VehiclePictures.cpp:686 integer division to float | false: PATTERN_SIZE / 2 is exact |
| VehiclePictures.cpp:304 repeated expression | true (3.5) |
| FlameField.cpp:421 unbounded index | false: pfHere is the row + 1 |
| FlameField.h:88 fTimes / fTime | true |
| HangingThings.cpp:131 HelperBypassed GetHangingPart | true, trivial |
| HangingThings.cpp:644 repeated expression | true, small (3.12) |
| LiveFlames.cpp:243/258 near duplicate | true (3.6) |
| PanePainter.cpp:238 repeated with WindArrows DrawLine | true, small |
| PanePictures.cpp:129/155 near duplicate | true, small (3.10) |
| SashDrawer.cpp:246 unused iDown | true |
| TurningPictures.h:39 unused enumerators | true, but they name the table's rows |
| WorkPictures.cpp:43 SWorkModel::uiKind unused | true |
| WindowGlass.h:33 EGlazing facts scattered | true (4.5) |
| Data clumps | not raised, as the plan rules |

## Who owns what

| Class | Owns | Refers to (must outlive it) |
|---|---|---|
| CAreaMovers | mcPeople, mcVehicles, mcFlames, mcCandles, mcTurning, mcPreview, mcLifts, mcWork, mcPlaces; masFound/masMoved/masSeen, masParts, masLamps, masRiders | store, grid; area and simulation only during a call |
| SAreaMover | nothing | pictures in the makers' caches and the store: good until the next Find (people, candles: until Restart; flames: until put out of the cache) |
| CMoverPlaces | two sorted arrays of places | nothing |
| CPeoplePictures | mcParts, mcPaintings, mcThings; masPictures (2048), masFlashes (16) | store |
| CPersonPreview | mcOnDepths | grid, store; mpsPerson (a picture of CPeoplePictures, one Draw long) |
| CVehiclePictures | its SVehiclePicture arrays, in the object | nothing after Init |
| CLiftPictures, CTurningPictures | their pictures, in the object | nothing |
| CWorkPictures | its pictures | mpcProps |
| CLiveFlames | heap SLiveFlame (each a CFlameField and a picture), up to 32; masSeen | nothing |
| CFlameField | its arrays | nothing |
| CCandleFlames | heap props and heap pictures | store |
| CHeadlights (in CAreaGlow) | vehicles, beams | nothing |
| CAreaDoors | masDoors, masPictures (each with runs) | store; the drawer's looks point into masPictures |
| CAreaFans | heap SFanPictures (kept across areas), masFans | store; looks point into the SFanPictures |
| CAreaSways | kinds (each a CSwayView), heap sways (springs, picture, runs), mcNothing | grid, store; air during Choose; looks point into the sways |
| CSwayView | its layers | nothing |
| CSwaySprings | weights, corners | mpcView (the kind's view) |
| CSwayPicture | its buffers | nothing |
| CHangingCutter | maiParts | picture, depths, view during Cut |
| CAreaPanes | mcPictures, masGlass (each a SWallGlass and rows), masPanes, masCracks | store, rooms; mpcUnder and mpcMarks per frame |
| SAreaPane | nothing | pictures of CPanePictures, the store's shutters, CAreaMarks' smashed front |
| CPanePictures | heap pictures, made when asked, kept until Kill | store |
| CPanePainter, CAdvertPainter | nothing (one call long) | the picture being painted |
| SWindowClimb | asLine | nothing |

## What each file is about

- AreaMovers: movers over the area (find, order, blend, draw, pick): several topics.
- MoverOrder: which mover is in front. MoverPlaces: where movers were, for blending.
- PeoplePictures: a person's picture put together. PersonPreview: one person drawn large; also the walk projection.
- VehiclePictures, VehicleColours: vehicles' pictures, doors, insides; recolouring, beacons, taxi sign.
- LiftPictures: glass lift cars. WorkPictures: outsiders' cabs and cradles. TurningPictures: dishes and rings that turn.
- LiveFlames: fires' cache and where they are seen (two topics). FlameField: the fire simulation.
- CandleFlames: candles on props; lends its pictures. WeldSparks: a welder's sparks.
- Headlights: vehicles' beams on the road (belongs with glow).
- AreaDoors: doors: who wants them open, and painting them (two topics).
- AreaFans: fans' list and cache. FanDrawer: a fan's disc painted.
- AreaSways: what sways on the area. SwayLayers: a kind's layers. SwaySprings: its motion. SwayPicture: drawing the
  layers. HangingThings: cutting a prop into what hangs and what is still.
- AreaPanes: windows over the area: glass, blinds, open sashes, bars, cracks.
- PanePictures: the cache of window pictures. PanePainter: bars, wire, cracks, patches. BlindPainter: blinds.
  AdvertPainter: adverts on film. SashDrawer: open sashes, slid glass, burglar bars, PutSolid (three topics).
- WindowGlass: where a wall's glass is; IsFarSide. WindowOpening: how a window opens.
- WindowClimbs: a burglar's way in (simulation, not drawing).
- NeonDesigns: neon signs' tubes and designs (props).
