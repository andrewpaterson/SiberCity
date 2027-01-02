/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __MODEL_PARTS_H__
#define __MODEL_PARTS_H__
#include "ModelPaints.h"


class CModels;


//What's on a shelf from x0 to x1 and y0 to y1 at z, and no higher than h; and on the i'th of a rack's.
typedef void (*LoadShelf)(CSolids* pcParts, float64 x0, float64 x1, float64 y0, float64 y1, float64 z, int32 iSeed, float64 h);
typedef void (*LoadRack)(CSolids* pcParts, int32 i, float64 z);


//More of the colours and parts that several kinds of prop are made with.
const SPaint	gsBag = {30, 36, 40, false};
const SPaint	gsHomesWood = {86, 96, 91, false};
const SPaint	gsWalnut = {69, 75, 79, false};
const SPaint	gsRustCloth = {138, 80, 58, false};
const SPaint	gsHomesEnamel = {166, 172, 160, false};
const SPaint	gsCream = {160, 152, 124, false};
const SPaint	gsScreen = {118, 214, 206, false};
const SPaint	gsGreenglow = {112, 214, 132, false};
const SPaint	gsHomesPaper = {164, 158, 134, false};
const SPaint	gsShopsGun = {62, 74, 82, false};
const SPaint	gsSlate = {44, 54, 62, false};
const SPaint	gsShopsChrome = {164, 176, 176, false};
const SPaint	gsBrushed = {118, 130, 130, false};
const SPaint	gsWorksHazard = {206, 160, 58, false};
const SPaint	gsRig = {58, 92, 98, false};
const SPaint	gsVinyl = {122, 40, 52, false};
const SPaint	gsIce = {150, 230, 236, false};
const SPaint	gsLamp = {252, 214, 138, false};
const SPaint	gsIndoorsGun = {70, 84, 88, false};
const SPaint	gsBone = {170, 168, 148, false};
const SPaint	gsInk = {30, 38, 44, false};
const SPaint	gsRed2 = {178, 62, 54, false};
const SPaint	gsLime = {150, 214, 92, false};
const SPaint	gsGlowpink = {255, 96, 180, false};
const SPaint	gsGlowcyan = {96, 232, 246, false};
const SPaint	gsGlowamber = {255, 188, 92, false};


//In people's homes.
CPaint DoorsPaint(const SPaint& sColour, const SNumbers& sAt, float64 fDark = .55, const SPaint& sKnob = Rgb(176, 166, 130), float64 z0 = .4);
CPaint GrainPaint(const SPaint& sColour);
void AddBasin(CSolids* pcParts, float64 x, float64 y, float64 z, float64 w = 1.9, float64 d = 1.5);
//A bed goes from the one to the other of its two game cells, that it's made the depth of.  A wall may be in the first fine cell.
#define BED_BACK	1
#define BED_END		11


void AddBed(CSolids* pcParts, float64 x1, const SPaint& sColour, const SPaint& sFrame, float64 h = 1.5, int32 iPillows = 1, const SPaint& sStripe = Open());
void AddBooks(CSolids* pcParts, float64 x0, float64 x1, float64 y0, float64 y1, float64 z, int32 iSeed, float64 h = 1.5);
void AddBottles(CSolids* pcParts, float64 x0, float64 x1, float64 y, float64 z, int32 iSeed, float64 h = 1.1);
void AddChair(CSolids* pcParts, int32 x, int32 y, const SPaint& sColour, int32 iSeat = 2, float64 fBack = 4.4, int32 w = 2);
void AddDesk(CSolids* pcParts, float64 x1, float64 d, const SPaint& sColour, float64 h = 3.5);
void AddHomesCrate(CSolids* pcParts, float64 x, float64 y, float64 z, float64 w, float64 d, float64 h, const SPaint& sColour = gsHomesWood);
void AddLegs(CSolids* pcParts, float64 x0, float64 y0, float64 x1, float64 y1, float64 h, const SPaint& sColour = gsDark, uint16 uiKind = FK_Desk, float64 w = .5);
void AddShelves(CSolids* pcParts, int32 x1, float64 d, float64 h, int32 iNum, const SPaint& sColour, int32 iSeed = 1, LoadShelf Load = AddBooks);
void AddSofa(CSolids* pcParts, float64 x1, float64 d, const SPaint& sColour, int32 iSeats, float64 h = 4, float64 fArm = .9);
void AddTap(CSolids* pcParts, float64 x, float64 y, float64 z);
void AddTerminal(CSolids* pcParts, float64 x, float64 y, float64 z, const SPaint& sGlow = gsGreenglow);
void AddTv(CSolids* pcParts, float64 x0, float64 y0, float64 z, float64 w, float64 h, float64 d, const SPaint& sCase = gsWalnut, const SPaint& sGlow = gsScreen);

//In the streets and yards.
void AddBag(CSolids* pcParts, float64 x, float64 y, float64 r, const SPaint& sColour = gsBag);
void AddCloth(CSolids* pcParts, float64 x, float64 w, int32 y, float64 z, float64 h, const SPaint& sColour);

//In offices.
CPaint DrawersPaint(const SPaint& sColour, int32 iNum, float64 w = 0, const SPaint& sLab = Rgb(204, 198, 172), float64 fTop = 8);
CPaint LampsPaint(const SPaint& sColour, float64 x0, float64 z0, float64 dx = .6, float64 dz = .5, float64 fOn = .45, int32 iSeed = 1, const SPaints& sColours = SPaints(gsAmber, gsRed, gsGreen, gsCyan));
void AddPapers(CSolids* pcParts, float64 x, float64 y, float64 z, int32 iSeed = 1, int32 iNum = 3);

//In shops, bars and launderettes.
CPaint ShopsRibbedPaint(const SPaint& sColour, float64 fEvery = 1.2);
void AddShopsCounter(CSolids* pcParts, int32 x1, float64 y0, float64 y1, float64 h, const SPaint& sColour, const SPaint& sGlow, const SPaint& sTop = gsShopsChrome);
void AddPacks(CSolids* pcParts, float64 x0, float64 y0, float64 z, float64 x1, float64 y1, int32 iSeed, const SNumbers& sH = SNumbers(.8, 1.5), float64 w = .8);
void AddTill(CSolids* pcParts, float64 x, float64 y, float64 z, const SPaint& sGlow = gsGreenglow);

//In factories and workshops.
CPaint StripedPaint(const SPaint& sA = gsWorksHazard, const SPaint& sB = gsDark, float64 fEvery = 1.6);
void AddStampingPress(CSolids* pcParts, float64 zRam);			//With its ram that high.

//Bins, as they are when they're empty.
void MakeBin2(CModels* pcModels, const char* szName);
void MakeRubbishBin(CModels* pcModels, const char* szName);
void MakeBin3(CModels* pcModels, const char* szName);
void MakeParkBin(CModels* pcModels, const char* szName);
void MakeStreetBins(CModels* pcModels, const char* szName);

//What's in any building.
void AddCastors(CSolids* pcParts, float64 x0, float64 y0, float64 x1, float64 y1);		//One under each corner.
void AddKnobs(CSolids* pcParts, float64 x0, float64 x1, float64 z, float64 y, int32 iNum, const SPaint& sColour = Rgb(196, 190, 160));


#endif // __MODEL_PARTS_H__

