/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/VehicleKinds.h"
#include "FacedVehicle.h"
#include "Sheet.h"
#include "Bakkie.h"


#define BAKKIE_PAINTED		PAINTED_FOLDER "bakkie painted.png"

#define BAKKIE_DARK			.74			//Of how light it was painted, which makes its body the sand that it's modelled in.

//A wedge with a cab for two, and an open bed behind it between two sails that come down from the roof.
//In fine cells: along it from its middle to its front, across it from its middle to its right, and up from the road.
#define BAKKIE_BACK			-7.7
#define BAKKIE_FRONT		7.7
#define BAKKIE_NOSE			7.5			//Where the bonnet ends,
#define BAKKIE_BONNET		4.5			//where it starts, under the windscreen,
#define BAKKIE_ROOF_END		1.9			//where the roof does,
#define BAKKIE_CAB_BACK		-.5			//where that ends,
#define BAKKIE_SAIL_END		-3.9		//and where the sails come down to the bed's sides.
#define BAKKIE_WIDE			4.0
#define BAKKIE_ROOF_WIDE	3.0
#define BAKKIE_LOW			1.8
#define BAKKIE_WAIST		4.6
#define BAKKIE_NOSE_HIGH	3.7
#define BAKKIE_HIGH			7.5
#define BAKKIE_BED_LOW		2.9
#define BAKKIE_BED_WIDE		3.45		//Inside.
#define BAKKIE_BED_BACK		-7.25
#define BAKKIE_BED_FRONT	-1.0		//Under the cab's back window.
#define BAKKIE_SAIL_THICK	.3
#define BAKKIE_WHEEL		1.65		//From its middle to its rim.


//Which of its flat surfaces a face is on.  What's painted on one is only laid on the same one.
enum EBakkieSurface
{
	BS_LowRight,
	BS_LowLeft,
	BS_HighRight,
	BS_HighLeft,
	BS_Back,
	BS_Roof,
	BS_Windscreen,
	BS_Bonnet,
	BS_Nose,
	BS_BedFloor,
	BS_BedRight,
	BS_BedLeft,
	BS_BedFront,
	BS_BedBack,
	BS_LastPlate = BS_BedBack,	//There's an edge between any two up to here.
	BS_Rails,
	BS_InnerRight,
	BS_InnerLeft,
	BS_Glass,					//As it's modelled, as are
	BS_Lights,					//its lights.
	BS_Max,
};


//Its body is in a sand that VehicleColours.cpp makes others of.
static const SPaint	gsBakkieBody = {78, 68, 50, false};
static const SPaint	gsBakkieShade = {58, 51, 38, false};
static const SPaint	gsBakkieLight = {94, 82, 61, false};
static const SPaint	gsBakkieInner = {48, 42, 32, false};
static const SPaint	gsBakkieSeam = {33, 29, 22, false};
static const SPaint	gsBakkieTrim = {26, 27, 31, false};			//Its bumpers and the arches round its wheels.
static const SPaint	gsBakkieBed = {36, 38, 42, false};
static const SPaint	gsBakkieRib = {24, 25, 29, false};
static const SPaint	gsBakkieTyre = {16, 16, 19, false};
static const SPaint	gsBakkieHub = {70, 74, 80, false};
static const SPaint	gsBakkieHubMiddle = {34, 36, 42, false};
static const SPaint	gsBakkieGlass = {20, 28, 36, false};		//As CarInsides.cpp cuts it,
static const SPaint	gsBakkieGlint = {52, 68, 78, false};		//and the light on it that stays.
static const SPaint	gsBakkieHeadlight = {226, 218, 178, false};
static const SPaint	gsBakkieTail = {176, 46, 38, false};
static const SPaint	gsBakkieStrip = {84, 188, 190, false};


class CBakkie : public CFacedVehicle
{
public:
	void	Init(void);

protected:
	void	AddSide(float64 fSide);
	void	AddWheel(float64 fSide, float64 fAlong);
	void	AddBed(void);
	void	AddFront(void);
	void	AddBack(void);
	void	AddPane(const SPaint& sPaint, float64 fNearer, float64 fLow, float64 fHigh, float64 fFrom, float64 fTo);

	SPaint	Finish(const SPaint& sPaint, int32 iSurface) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBakkie::Init(void)
{
	CFacedVehicle::Init(BS_LastPlate, BS_Glass);
	AddSide(1);
	AddSide(-1);
	AddBed();
	AddFront();
	AddBack();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CBakkie::Finish(const SPaint& sPaint, int32 iSurface) { return Times(sPaint, BAKKIE_DARK); }


//////////////////////////////////////////////////////////////////////////
//
// How far out its side is at a height above the waist, where it leans in, and how far along its windscreen is there.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetLeaning(float64 fHigh) { return BAKKIE_WIDE + (BAKKIE_ROOF_WIDE - BAKKIE_WIDE) * (fHigh - BAKKIE_WAIST) / (BAKKIE_HIGH - BAKKIE_WAIST); }
static float64 GetWindscreen(float64 fHigh) { return BAKKIE_BONNET + (BAKKIE_ROOF_END - BAKKIE_BONNET) * (fHigh - BAKKIE_WAIST) / (BAKKIE_HIGH - BAKKIE_WAIST); }


//////////////////////////////////////////////////////////////////////////
//
// fSide is 1 for its right, and -1 for its left.
//
//////////////////////////////////////////////////////////////////////////
void CBakkie::AddSide(float64 fSide)
{
	static const float64	afSeams[] = {-.55, 3.25};		//Either side of the door.
	SVehicleFace*			psFace;
	EBakkieSurface			eLow;
	EBakkieSurface			eHigh;
	float64					fWide;
	float64					fRoof;
	float64					fInner;
	size					ui;

	eLow = (fSide > 0) ? BS_LowRight : BS_LowLeft;
	eHigh = (fSide > 0) ? BS_HighRight : BS_HighLeft;
	fWide = BAKKIE_WIDE * fSide;
	fRoof = BAKKIE_ROOF_WIDE * fSide;
	fInner = BAKKIE_SAIL_THICK * fSide;
	psFace = Add((fSide > 0) ? gsBakkieShade : gsBakkieBody, eLow, 0);
	psFace->asPoints[0].Init(BAKKIE_BACK, fWide, BAKKIE_LOW);
	psFace->asPoints[1].Init(BAKKIE_FRONT, fWide, BAKKIE_LOW);
	psFace->asPoints[2].Init(BAKKIE_NOSE, fWide, BAKKIE_NOSE_HIGH);
	psFace->asPoints[3].Init(BAKKIE_BONNET, fWide, BAKKIE_WAIST);
	psFace->asPoints[4].Init(BAKKIE_BACK, fWide, BAKKIE_WAIST);
	psFace->iPoints = 5;
	AddFace((fSide > 0) ? gsBakkieBody : gsBakkieLight, eHigh, 0, SFloat64Vec3(BAKKIE_SAIL_END, fWide, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BONNET, fWide, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_ROOF_END, fRoof, BAKKIE_HIGH), SFloat64Vec3(BAKKIE_CAB_BACK, fRoof, BAKKIE_HIGH));
	AddFace(gsBakkieInner, (fSide > 0) ? BS_InnerRight : BS_InnerLeft, 0, SFloat64Vec3(BAKKIE_SAIL_END, fWide - fInner, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BED_FRONT, fWide - fInner, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_CAB_BACK, fRoof - fInner, BAKKIE_HIGH), SFloat64Vec3(BAKKIE_CAB_BACK, fRoof - fInner, BAKKIE_HIGH));
	AddFace(gsBakkieLight, BS_Rails, .1, SFloat64Vec3(BAKKIE_BACK, fWide, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BED_FRONT, fWide, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BED_FRONT, BAKKIE_BED_WIDE * fSide, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BACK, BAKKIE_BED_WIDE * fSide, BAKKIE_WAIST));
	AddFace(gsBakkieGlass, BS_Glass, .2, SFloat64Vec3(-.1, GetLeaning(4.95) * fSide, 4.95), SFloat64Vec3(3.8, GetLeaning(4.95) * fSide, 4.95), SFloat64Vec3(1.9, GetLeaning(7.05) * fSide, 7.05), SFloat64Vec3(-.1, GetLeaning(7.05) * fSide, 7.05));
	AddFace(gsBakkieGlint, BS_Glass, .25, SFloat64Vec3(1.0, GetLeaning(5.1) * fSide, 5.1), SFloat64Vec3(1.45, GetLeaning(5.1) * fSide, 5.1), SFloat64Vec3(.95, GetLeaning(6.9) * fSide, 6.9), SFloat64Vec3(.5, GetLeaning(6.9) * fSide, 6.9));
	for (ui = 0; ui < NUM_ROWS(afSeams); ui++)
	{
		AddSeam(gsBakkieSeam, eLow, SFloat64Vec3(afSeams[ui], fWide, BAKKIE_LOW), SFloat64Vec3(afSeams[ui] + .18, fWide, BAKKIE_LOW), SFloat64Vec3(afSeams[ui] + .18, fWide, BAKKIE_WAIST), SFloat64Vec3(afSeams[ui], fWide, BAKKIE_WAIST));
	}
	AddFace(gsBakkieTrim, eLow, .2, SFloat64Vec3(.1, fWide, 3.9), SFloat64Vec3(.9, fWide, 3.9), SFloat64Vec3(.9, fWide, 4.15), SFloat64Vec3(.1, fWide, 4.15));
	AddFace(gsBakkieStrip, BS_Lights, .2, SFloat64Vec3(-2.5, fWide, 2.0), SFloat64Vec3(2.9, fWide, 2.0), SFloat64Vec3(2.9, fWide, 2.25), SFloat64Vec3(-2.5, fWide, 2.25));
	AddWheel(fSide, 5.1);
	AddWheel(fSide, -4.8);
}


//////////////////////////////////////////////////////////////////////////
//
// In an arch with flat sides.
//
//////////////////////////////////////////////////////////////////////////
void CBakkie::AddWheel(float64 fSide, float64 fAlong)
{
	static const float64	aafArch[][2] = {{-2.3, BAKKIE_LOW}, {-1.5, 3.75}, {1.5, 3.75}, {2.3, BAKKIE_LOW}};
	SVehicleFace*			psFace;
	EBakkieSurface			eLow;
	float64					fWide;
	int32					i;

	eLow = (fSide > 0) ? BS_LowRight : BS_LowLeft;
	fWide = BAKKIE_WIDE * fSide;
	psFace = Add(gsBakkieTrim, eLow, .4);
	psFace->iPoints = (int32)NUM_ROWS(aafArch);
	for (i = 0; i < psFace->iPoints; i++)
	{
		psFace->asPoints[i].Init(fAlong + aafArch[i][0], fWide, aafArch[i][1]);
	}
	AddRound(gsBakkieTyre, eLow, .6, fAlong, fWide + .1 * fSide, BAKKIE_WHEEL, BAKKIE_WHEEL);
	AddRound(gsBakkieHub, eLow, .7, fAlong, fWide + .12 * fSide, BAKKIE_WHEEL, .9);
	AddRound(gsBakkieHubMiddle, eLow, .8, fAlong, fWide + .14 * fSide, BAKKIE_WHEEL, .4);
}


//////////////////////////////////////////////////////////////////////////
//
// Its floor has ribs along it, and the cab's back a window.
//
//////////////////////////////////////////////////////////////////////////
void CBakkie::AddBed(void)
{
	float64	fAcross;

	AddFace(gsBakkieBed, BS_BedFloor, 0, SFloat64Vec3(BAKKIE_BED_BACK, -BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_FRONT, -BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_FRONT, BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_BACK, BAKKIE_BED_WIDE, BAKKIE_BED_LOW));
	for (fAcross = -2.7; fAcross < 3; fAcross += 1.3)
	{
		AddFace(gsBakkieRib, BS_BedFloor, .1, SFloat64Vec3(BAKKIE_BED_BACK, fAcross, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_FRONT, fAcross, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_FRONT, fAcross + .25, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_BACK, fAcross + .25, BAKKIE_BED_LOW));
	}
	AddFace(gsBakkieInner, BS_BedRight, 0, SFloat64Vec3(BAKKIE_BED_BACK, BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_FRONT, BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_FRONT, BAKKIE_BED_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BED_BACK, BAKKIE_BED_WIDE, BAKKIE_WAIST));
	AddFace(gsBakkieInner, BS_BedLeft, 0, SFloat64Vec3(BAKKIE_BED_BACK, -BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_FRONT, -BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_FRONT, -BAKKIE_BED_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BED_BACK, -BAKKIE_BED_WIDE, BAKKIE_WAIST));
	AddFace(gsBakkieInner, BS_BedBack, 0, SFloat64Vec3(BAKKIE_BED_BACK, -BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_BACK, BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_BACK, BAKKIE_BED_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BED_BACK, -BAKKIE_BED_WIDE, BAKKIE_WAIST));
	AddFace(gsBakkieShade, BS_BedFront, 0, SFloat64Vec3(BAKKIE_BED_FRONT, -BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_BED_FRONT, BAKKIE_BED_WIDE, BAKKIE_BED_LOW), SFloat64Vec3(BAKKIE_CAB_BACK, BAKKIE_ROOF_WIDE, BAKKIE_HIGH), SFloat64Vec3(BAKKIE_CAB_BACK, -BAKKIE_ROOF_WIDE, BAKKIE_HIGH));
	AddFace(gsBakkieGlass, BS_Glass, .2, SFloat64Vec3(-.8, -2.6, 5.1), SFloat64Vec3(-.8, 2.6, 5.1), SFloat64Vec3(-.57, 2.3, 6.9), SFloat64Vec3(-.57, -2.3, 6.9));
	AddFace(gsBakkieLight, BS_Rails, .1, SFloat64Vec3(BAKKIE_BACK, -BAKKIE_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BACK, BAKKIE_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BED_BACK, BAKKIE_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BED_BACK, -BAKKIE_WIDE, BAKKIE_WAIST));
}


//////////////////////////////////////////////////////////////////////////
//
// On the windscreen, between two heights.
//
//////////////////////////////////////////////////////////////////////////
void CBakkie::AddPane(const SPaint& sPaint, float64 fNearer, float64 fLow, float64 fHigh, float64 fFrom, float64 fTo)
{
	const float64	fIn = GetLeaning(fHigh) / GetLeaning(fLow);

	AddFace(sPaint, BS_Glass, fNearer, SFloat64Vec3(GetWindscreen(fLow), fFrom, fLow), SFloat64Vec3(GetWindscreen(fLow), fTo, fLow), SFloat64Vec3(GetWindscreen(fHigh), fTo * fIn, fHigh), SFloat64Vec3(GetWindscreen(fHigh), fFrom * fIn, fHigh));
}


//////////////////////////////////////////////////////////////////////////
//
// The roof, the windscreen, the bonnet, and a nose with one light all the way across it.
//
//////////////////////////////////////////////////////////////////////////
void CBakkie::AddFront(void)
{
	static const float64	afSeams[] = {-2.5, 2.3};
	size					ui;

	AddFace(gsBakkieLight, BS_Roof, 0, SFloat64Vec3(BAKKIE_CAB_BACK, -BAKKIE_ROOF_WIDE, BAKKIE_HIGH), SFloat64Vec3(BAKKIE_ROOF_END, -BAKKIE_ROOF_WIDE, BAKKIE_HIGH), SFloat64Vec3(BAKKIE_ROOF_END, BAKKIE_ROOF_WIDE, BAKKIE_HIGH), SFloat64Vec3(BAKKIE_CAB_BACK, BAKKIE_ROOF_WIDE, BAKKIE_HIGH));
	AddFace(gsBakkieBody, BS_Windscreen, 0, SFloat64Vec3(BAKKIE_ROOF_END, -BAKKIE_ROOF_WIDE, BAKKIE_HIGH), SFloat64Vec3(BAKKIE_ROOF_END, BAKKIE_ROOF_WIDE, BAKKIE_HIGH), SFloat64Vec3(BAKKIE_BONNET, BAKKIE_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BONNET, -BAKKIE_WIDE, BAKKIE_WAIST));
	AddPane(gsBakkieGlass, .2, 4.9, 7.2, -3.5, 3.5);
	AddPane(gsBakkieGlint, .25, 5.1, 7, -2.2, -1.7);
	AddFace(gsBakkieLight, BS_Bonnet, 0, SFloat64Vec3(BAKKIE_BONNET, -BAKKIE_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BONNET, BAKKIE_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_NOSE, BAKKIE_WIDE, BAKKIE_NOSE_HIGH), SFloat64Vec3(BAKKIE_NOSE, -BAKKIE_WIDE, BAKKIE_NOSE_HIGH));
	for (ui = 0; ui < NUM_ROWS(afSeams); ui++)
	{
		AddSeam(gsBakkieSeam, BS_Bonnet, SFloat64Vec3(BAKKIE_BONNET, afSeams[ui], BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BONNET, afSeams[ui] + .2, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_NOSE, afSeams[ui] + .2, BAKKIE_NOSE_HIGH), SFloat64Vec3(BAKKIE_NOSE, afSeams[ui], BAKKIE_NOSE_HIGH));
	}
	AddFace(gsBakkieShade, BS_Nose, 0, SFloat64Vec3(BAKKIE_NOSE, -BAKKIE_WIDE, BAKKIE_NOSE_HIGH), SFloat64Vec3(BAKKIE_NOSE, BAKKIE_WIDE, BAKKIE_NOSE_HIGH), SFloat64Vec3(BAKKIE_FRONT, BAKKIE_WIDE, BAKKIE_LOW), SFloat64Vec3(BAKKIE_FRONT, -BAKKIE_WIDE, BAKKIE_LOW));
	AddFace(gsBakkieHeadlight, BS_Lights, .2, SFloat64Vec3(7.53, -3.8, 3.4), SFloat64Vec3(7.53, 3.8, 3.4), SFloat64Vec3(7.58, 3.8, 3.0), SFloat64Vec3(7.58, -3.8, 3.0));
	AddFace(gsBakkieTrim, BS_Nose, .2, SFloat64Vec3(7.65, -BAKKIE_WIDE, 2.5), SFloat64Vec3(7.65, BAKKIE_WIDE, 2.5), SFloat64Vec3(BAKKIE_FRONT, BAKKIE_WIDE, 1.3), SFloat64Vec3(BAKKIE_FRONT, -BAKKIE_WIDE, 1.3));
}


//////////////////////////////////////////////////////////////////////////
//
// The tailgate, with a light all the way across it too, and a handle.
//
//////////////////////////////////////////////////////////////////////////
void CBakkie::AddBack(void)
{
	AddFace(gsBakkieBody, BS_Back, 0, SFloat64Vec3(BAKKIE_BACK, -BAKKIE_WIDE, BAKKIE_LOW), SFloat64Vec3(BAKKIE_BACK, BAKKIE_WIDE, BAKKIE_LOW), SFloat64Vec3(BAKKIE_BACK, BAKKIE_WIDE, BAKKIE_WAIST), SFloat64Vec3(BAKKIE_BACK, -BAKKIE_WIDE, BAKKIE_WAIST));
	AddFace(gsBakkieTail, BS_Lights, .2, SFloat64Vec3(BAKKIE_BACK, -3.8, 3.95), SFloat64Vec3(BAKKIE_BACK, 3.8, 3.95), SFloat64Vec3(BAKKIE_BACK, 3.8, 4.25), SFloat64Vec3(BAKKIE_BACK, -3.8, 4.25));
	AddFace(gsBakkieTrim, BS_Back, .2, SFloat64Vec3(BAKKIE_BACK, -.9, 3.2), SFloat64Vec3(BAKKIE_BACK, .9, 3.2), SFloat64Vec3(BAKKIE_BACK, .9, 3.55), SFloat64Vec3(BAKKIE_BACK, -.9, 3.55));
	AddFace(gsBakkieTrim, BS_Back, .2, SFloat64Vec3(BAKKIE_BACK, -BAKKIE_WIDE, 1.3), SFloat64Vec3(BAKKIE_BACK, BAKKIE_WIDE, 1.3), SFloat64Vec3(BAKKIE_BACK, BAKKIE_WIDE, 2.45), SFloat64Vec3(BAKKIE_BACK, -BAKKIE_WIDE, 2.45));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawBakkie(int iArguments, char** aszArguments)
{
	CBakkie	cBakkie;
	bool	bResult;

	cBakkie.Init();
	bResult = ((iArguments > 0) || cBakkie.Load(BAKKIE_PAINTED)) && cBakkie.Save(VK_Bakkie, (iArguments > 0) ? aszArguments[0] : NULL);
	cBakkie.Kill();
	return bResult;
}

