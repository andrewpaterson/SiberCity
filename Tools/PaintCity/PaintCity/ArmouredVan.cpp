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
#include <math.h>
#include "SiberCityLib/VehicleKinds.h"
#include "SiberCityLib/TableRows.h"
#include "PythonMath.h"
#include "FacedVehicle.h"
#include "Sheet.h"
#include "ArmouredVan.h"
#include "LawStar.h"


//The enforcers' van.
#define VAN_PAINTED			PAINTED_FOLDER "armoured van painted.png"

#define VAN_DARK			.54			//Of how light it was painted.
#define VAN_STAYS_LIT		170			//What has no colour darker than this is a headlight.

//In fine cells: along it from its middle to its front, across it from its middle to its right, and up from the road.
#define VAN_BACK			-7.7
#define VAN_FRONT			7.6
#define VAN_NOSE			7.4			//Where the bonnet ends,
#define VAN_BONNET			5.5			//where it starts, under the windscreen,
#define VAN_ROOF_END		3.6			//and where that starts.
#define VAN_WIDE			4.0
#define VAN_ROOF_WIDE		2.95
#define VAN_LOW				1.5
#define VAN_WAIST			4.9
#define VAN_NOSE_HIGH		3.9
#define VAN_HIGH			7.7
#define VAN_WHEEL_HIGH		1.4

#define VAN_STAR_ALONG		-1.12		//The middle of the star on each of its sides.
#define VAN_STAR_HIGH		3.3
#define VAN_STAR_SIZE		1.95		//From there to its points.


//Which of its flat surfaces a face is on.  What's painted on one is only laid on the same one.
enum EVanSurface
{
	VS_LowRight,
	VS_LowLeft,
	VS_HighRight,
	VS_HighLeft,
	VS_Back,
	VS_BackHigh,
	VS_Roof,
	VS_Windscreen,
	VS_Bonnet,
	VS_Nose,
	VS_LastPlate = VS_Nose,		//There's an edge between any two up to here.
	VS_Step,
	VS_Ram,
	VS_RamTop,
	VS_RamRight,
	VS_RamLeft,
	VS_Glass,					//What the driver's seen through,
	VS_Lamps,					//and the two blue lamps: neither is as it's painted.
	VS_Max,
};


static const SPaint	gsVanPlate = {92, 98, 108, false};
static const SPaint	gsVanShade = {70, 75, 84, false};
static const SPaint	gsVanLight = {112, 119, 130, false};
static const SPaint	gsVanSlit = {24, 27, 33, false};
static const SPaint	gsVanSeam = {48, 52, 60, false};
static const SPaint	gsVanTyre = {22, 22, 26, false};
static const SPaint	gsVanHub = {84, 88, 96, false};
static const SPaint	gsVanRam = {58, 62, 70, false};
static const SPaint	gsVanRamTop = {104, 110, 120, false};
static const SPaint	gsVanHeadlight = {196, 206, 214, false};
static const SPaint	gsVanPane = {34, 46, 58, false};

//As CarInsides.cpp cuts it: the glass, and the light on it that stays.
static const SPaint	gsVanGlass = {20, 28, 36, false};
static const SPaint	gsVanGlint = {66, 82, 94, false};


class CArmouredVan : public CFacedVehicle
{
public:
	void	Init(void);

protected:
	void	AddSide(float64 fSide);
	void	AddBack(void);
	void	AddFront(void);
	void	AddRam(void);
	void	AddLamps(void);

	void	DrawOver(CSheet* pcSheet, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading) override;
	SPaint	Finish(const SPaint& sPaint, int32 iSurface) override;
};


//////////////////////////////////////////////////////////////////////////
//
// Nothing, if the side faces away.
//
//////////////////////////////////////////////////////////////////////////
static void DrawStar(CSheet* pcSheet, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading, float64 fSide)
{
	SFloat64Vec3	sMiddle;
	SFloat64Vec3	sAlong;

	sMiddle = ProjectOnRoad(SFloat64Vec3(VAN_STAR_ALONG, VAN_WIDE * fSide, VAN_STAR_HIGH), uiHeading);
	sAlong = ProjectOnRoad(SFloat64Vec3(VAN_STAR_ALONG + 1, VAN_WIDE * fSide, VAN_STAR_HIGH), uiHeading);
	if ((sAlong.x - sMiddle.x) * fSide > 0)
	{
		DrawLawStar(pcSheet, iMiddleX + sMiddle.x, iMiddleY + sMiddle.y, sAlong.x - sMiddle.x, sAlong.y - sMiddle.y, VAN_STAR_SIZE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::Init(void)
{
	CFacedVehicle::Init(VS_LastPlate, VS_Lamps);
	AddSide(1);
	AddSide(-1);
	AddBack();
	AddFront();
	AddRam();
	AddLamps();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::DrawOver(CSheet* pcSheet, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading)
{
	DrawStar(pcSheet, iMiddleX, iMiddleY, uiHeading, 1);
	DrawStar(pcSheet, iMiddleX, iMiddleY, uiHeading, -1);
}


//////////////////////////////////////////////////////////////////////////
//
// Darker than it was painted, but for its headlights, and its glass is as it is through the others'.
//
//////////////////////////////////////////////////////////////////////////
SPaint CArmouredVan::Finish(const SPaint& sPaint, int32 iSurface)
{
	if (iSurface == VS_Glass)
	{
		return (GetLuminance(sPaint) > 60) ? gsVanGlint : gsVanGlass;
	}
	return (PyLesser(PyLesser(sPaint.r, sPaint.g), sPaint.b) <= VAN_STAYS_LIT) ? Times(sPaint, VAN_DARK) : sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
// How far out its side is at a height above the waist, where it leans in.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetLeaning(float64 fHigh) { return VAN_WIDE + (VAN_ROOF_WIDE - VAN_WIDE) * (fHigh - VAN_WAIST) / (VAN_HIGH - VAN_WAIST); }


//////////////////////////////////////////////////////////////////////////
//
// fSide is 1 for its right, and -1 for its left.
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::AddSide(float64 fSide)
{
	static const float64	aafSlits[][2] = {{-6.4, -4.2}, {-2.6, -.4}};
	static const float64	afSeams[] = {-3.5, 1.2};
	static const float64	afWheels[] = {5.0, -3.9, -6.0};
	SVehicleFace*				psFace;
	EVanSurface				eLow;
	EVanSurface				eHigh;
	float64					fWide;
	float64					fRoof;
	size					ui;

	eLow = (fSide > 0) ? VS_LowRight : VS_LowLeft;
	eHigh = (fSide > 0) ? VS_HighRight : VS_HighLeft;
	fWide = VAN_WIDE * fSide;
	fRoof = VAN_ROOF_WIDE * fSide;
	psFace = Add((fSide > 0) ? gsVanShade : gsVanPlate, eLow, 0);
	psFace->asPoints[0].Init(VAN_BACK, fWide, VAN_LOW);
	psFace->asPoints[1].Init(VAN_FRONT, fWide, VAN_LOW);
	psFace->asPoints[2].Init(VAN_NOSE, fWide, VAN_NOSE_HIGH);
	psFace->asPoints[3].Init(VAN_BONNET, fWide, VAN_WAIST);
	psFace->asPoints[4].Init(VAN_BACK, fWide, VAN_WAIST);
	psFace->iPoints = 5;
	AddFace((fSide > 0) ? gsVanPlate : gsVanLight, eHigh, 0, SFloat64Vec3(VAN_BACK, fWide, VAN_WAIST), SFloat64Vec3(VAN_BONNET, fWide, VAN_WAIST), SFloat64Vec3(VAN_ROOF_END, fRoof, VAN_HIGH), SFloat64Vec3(VAN_BACK + .3, fRoof, VAN_HIGH));
	for (ui = 0; ui < NUM_ROWS(aafSlits); ui++)
	{
		AddFace(gsVanSlit, eHigh, .2, SFloat64Vec3(aafSlits[ui][0], GetLeaning(5.7) * fSide, 5.7), SFloat64Vec3(aafSlits[ui][1], GetLeaning(5.7) * fSide, 5.7), SFloat64Vec3(aafSlits[ui][1], GetLeaning(6.5) * fSide, 6.5), SFloat64Vec3(aafSlits[ui][0], GetLeaning(6.5) * fSide, 6.5));
	}
	AddFace(gsVanPane, VS_Glass, .2, SFloat64Vec3(2.0, GetLeaning(5.6) * fSide, 5.6), SFloat64Vec3(4.4, GetLeaning(5.6) * fSide, 5.6), SFloat64Vec3(3.75, GetLeaning(6.8) * fSide, 6.8), SFloat64Vec3(2.0, GetLeaning(6.8) * fSide, 6.8));
	for (ui = 0; ui < NUM_ROWS(afSeams); ui++)
	{
		AddSeam(gsVanSeam, eLow, SFloat64Vec3(afSeams[ui], fWide, VAN_LOW), SFloat64Vec3(afSeams[ui] + .18, fWide, VAN_LOW), SFloat64Vec3(afSeams[ui] + .18, fWide, VAN_WAIST), SFloat64Vec3(afSeams[ui], fWide, VAN_WAIST));
		AddSeam(gsVanSeam, eHigh, SFloat64Vec3(afSeams[ui], fWide, VAN_WAIST), SFloat64Vec3(afSeams[ui] + .18, fWide, VAN_WAIST), SFloat64Vec3(afSeams[ui] + .18, fRoof, VAN_HIGH), SFloat64Vec3(afSeams[ui], fRoof, VAN_HIGH));
	}
	for (ui = 0; ui < NUM_ROWS(afWheels); ui++)
	{
		AddRound(gsVanTyre, eLow, .6, afWheels[ui], fWide + .1 * fSide, VAN_WHEEL_HIGH, 1.42);
		AddRound(gsVanHub, eLow, .7, afWheels[ui], fWide + .12 * fSide, VAN_WHEEL_HIGH, .7);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two doors with a slit in each, over a step.
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::AddBack(void)
{
	static const float64	aafSlits[][2] = {{-2.6, -.6}, {.6, 2.6}};
	static const float64	afHandles[] = {-.8, .8};
	size					ui;

	AddFace(gsVanPlate, VS_Back, 0, SFloat64Vec3(VAN_BACK, -VAN_WIDE, VAN_LOW), SFloat64Vec3(VAN_BACK, VAN_WIDE, VAN_LOW), SFloat64Vec3(VAN_BACK, VAN_WIDE, VAN_WAIST), SFloat64Vec3(VAN_BACK, -VAN_WIDE, VAN_WAIST));
	AddFace(gsVanLight, VS_BackHigh, 0, SFloat64Vec3(VAN_BACK, -VAN_WIDE, VAN_WAIST), SFloat64Vec3(VAN_BACK, VAN_WIDE, VAN_WAIST), SFloat64Vec3(VAN_BACK + .3, VAN_ROOF_WIDE, VAN_HIGH), SFloat64Vec3(VAN_BACK + .3, -VAN_ROOF_WIDE, VAN_HIGH));
	AddSeam(gsVanSeam, VS_Back, SFloat64Vec3(VAN_BACK, -.09, 1.8), SFloat64Vec3(VAN_BACK, .09, 1.8), SFloat64Vec3(VAN_BACK, .09, VAN_WAIST), SFloat64Vec3(VAN_BACK, -.09, VAN_WAIST));
	AddSeam(gsVanSeam, VS_BackHigh, SFloat64Vec3(VAN_BACK, -.09, VAN_WAIST), SFloat64Vec3(VAN_BACK, .09, VAN_WAIST), SFloat64Vec3(VAN_BACK + .3, .09, 7.5), SFloat64Vec3(VAN_BACK + .3, -.09, 7.5));
	for (ui = 0; ui < NUM_ROWS(aafSlits); ui++)
	{
		AddFace(gsVanSlit, VS_BackHigh, .2, SFloat64Vec3(VAN_BACK + .06, aafSlits[ui][0], 5.5), SFloat64Vec3(VAN_BACK + .06, aafSlits[ui][1], 5.5), SFloat64Vec3(VAN_BACK + .16, aafSlits[ui][1], 6.4), SFloat64Vec3(VAN_BACK + .16, aafSlits[ui][0], 6.4));
		AddFace(gsVanSlit, VS_Back, .2, SFloat64Vec3(VAN_BACK, afHandles[ui] - .12, 3.3), SFloat64Vec3(VAN_BACK, afHandles[ui] + .12, 3.3), SFloat64Vec3(VAN_BACK, afHandles[ui] + .12, 4.3), SFloat64Vec3(VAN_BACK, afHandles[ui] - .12, 4.3));
	}
	AddFace(gsVanSeam, VS_Step, .3, SFloat64Vec3(VAN_BACK - .39, -VAN_WIDE, 1.2), SFloat64Vec3(VAN_BACK - .39, VAN_WIDE, 1.2), SFloat64Vec3(VAN_BACK - .39, VAN_WIDE, 1.85), SFloat64Vec3(VAN_BACK - .39, -VAN_WIDE, 1.85));
}


//////////////////////////////////////////////////////////////////////////
//
// The roof with its hatch, a windscreen of two narrow panes, the bonnet and the nose.
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::AddFront(void)
{
	static const float64	aafPanes[][2] = {{-2.75, -.25}, {.25, 2.75}};
	static const float64	afGrille[] = {-2.4, -1.2, 0, 1.2, 2.4};
	static const float64	afLights[] = {-3.4, 3.4};
	float64					fLow;
	float64					fHigh;
	size					ui;

	AddFace(gsVanLight, VS_Roof, 0, SFloat64Vec3(VAN_BACK + .3, -VAN_ROOF_WIDE, VAN_HIGH), SFloat64Vec3(VAN_ROOF_END, -VAN_ROOF_WIDE, VAN_HIGH), SFloat64Vec3(VAN_ROOF_END, VAN_ROOF_WIDE, VAN_HIGH), SFloat64Vec3(VAN_BACK + .3, VAN_ROOF_WIDE, VAN_HIGH));
	AddFace(gsVanShade, VS_Roof, .1, SFloat64Vec3(-5.6, -1.1, VAN_HIGH), SFloat64Vec3(-3.4, -1.1, VAN_HIGH), SFloat64Vec3(-3.4, 1.1, VAN_HIGH), SFloat64Vec3(-5.6, 1.1, VAN_HIGH));
	AddFace(gsVanPlate, VS_Windscreen, 0, SFloat64Vec3(VAN_ROOF_END, -VAN_ROOF_WIDE, VAN_HIGH), SFloat64Vec3(VAN_ROOF_END, VAN_ROOF_WIDE, VAN_HIGH), SFloat64Vec3(VAN_BONNET, VAN_WIDE, VAN_WAIST), SFloat64Vec3(VAN_BONNET, -VAN_WIDE, VAN_WAIST));
	fLow = VAN_ROOF_END + (VAN_BONNET - VAN_ROOF_END) * (VAN_HIGH - 5.8) / (VAN_HIGH - VAN_WAIST);
	fHigh = VAN_ROOF_END + (VAN_BONNET - VAN_ROOF_END) * (VAN_HIGH - 6.9) / (VAN_HIGH - VAN_WAIST);
	for (ui = 0; ui < NUM_ROWS(aafPanes); ui++)
	{
		AddFace(gsVanPane, VS_Glass, .2, SFloat64Vec3(fLow, aafPanes[ui][0] * 1.08, 5.8), SFloat64Vec3(fLow, aafPanes[ui][1] * 1.08, 5.8), SFloat64Vec3(fHigh, aafPanes[ui][1], 6.9), SFloat64Vec3(fHigh, aafPanes[ui][0], 6.9));
	}
	AddFace(gsVanLight, VS_Bonnet, 0, SFloat64Vec3(VAN_BONNET, -VAN_WIDE, VAN_WAIST), SFloat64Vec3(VAN_BONNET, VAN_WIDE, VAN_WAIST), SFloat64Vec3(VAN_NOSE, VAN_WIDE, VAN_NOSE_HIGH), SFloat64Vec3(VAN_NOSE, -VAN_WIDE, VAN_NOSE_HIGH));
	AddFace(gsVanShade, VS_Nose, 0, SFloat64Vec3(VAN_NOSE, -VAN_WIDE, VAN_NOSE_HIGH), SFloat64Vec3(VAN_NOSE, VAN_WIDE, VAN_NOSE_HIGH), SFloat64Vec3(VAN_FRONT, VAN_WIDE, VAN_LOW), SFloat64Vec3(VAN_FRONT, -VAN_WIDE, VAN_LOW));
	for (ui = 0; ui < NUM_ROWS(afGrille); ui++)
	{
		AddFace(gsVanSlit, VS_Nose, .2, SFloat64Vec3(VAN_NOSE + .1, afGrille[ui] - .35, 3.4), SFloat64Vec3(VAN_NOSE + .1, afGrille[ui] + .35, 3.4), SFloat64Vec3(VAN_NOSE + .15, afGrille[ui] + .35, 2.8), SFloat64Vec3(VAN_NOSE + .15, afGrille[ui] - .35, 2.8));
	}
	for (ui = 0; ui < NUM_ROWS(afLights); ui++)
	{
		AddFace(gsVanHeadlight, VS_Nose, .25, SFloat64Vec3(VAN_NOSE + .1, afLights[ui] - .4, 3.5), SFloat64Vec3(VAN_NOSE + .1, afLights[ui] + .4, 3.5), SFloat64Vec3(VAN_NOSE + .15, afLights[ui] + .4, 2.7), SFloat64Vec3(VAN_NOSE + .15, afLights[ui] - .4, 2.7));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A thick bar across its nose.
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::AddRam(void)
{
	const float64	fFront = 8.35;
	const float64	fWide = 3.6;
	const float64	fLow = 1.1;
	const float64	fHigh = 2.3;

	AddFace(gsVanRam, VS_Ram, .5, SFloat64Vec3(fFront, -fWide, fLow), SFloat64Vec3(fFront, fWide, fLow), SFloat64Vec3(fFront, fWide, fHigh), SFloat64Vec3(fFront, -fWide, fHigh));
	AddFace(gsVanRamTop, VS_RamTop, .4, SFloat64Vec3(fFront, -fWide, fHigh), SFloat64Vec3(fFront, fWide, fHigh), SFloat64Vec3(7.5, fWide, fHigh), SFloat64Vec3(7.5, -fWide, fHigh));
	AddFace(Times(gsVanRam, .78), VS_RamRight, .3, SFloat64Vec3(fFront, fWide, fLow), SFloat64Vec3(fFront, fWide, fHigh), SFloat64Vec3(7.5, fWide, fHigh), SFloat64Vec3(7.5, fWide, fLow));
	AddFace(Times(gsVanRam, .78), VS_RamLeft, .3, SFloat64Vec3(fFront, -fWide, fLow), SFloat64Vec3(fFront, -fWide, fHigh), SFloat64Vec3(7.5, -fWide, fHigh), SFloat64Vec3(7.5, -fWide, fLow));
}


//////////////////////////////////////////////////////////////////////////
//
// Two across the roof, in the colours that SetBeacons knows.  Each is another by one of blue, as they're lit in turn.
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::AddLamps(void)
{
	static const float64	aafLamps[][2] = {{-2.6, -.3}, {.3, 2.6}};
	const float64			fBack = 2.0;
	const float64			fFront = 3.0;
	const float64			fLow = VAN_HIGH + .05;
	const float64			fHigh = VAN_HIGH + .95;
	SPaint					sTop;
	SPaint					sFront;
	SPaint					sEnd;
	float64					fLeft;
	float64					fRight;
	int32					i;

	for (i = 0; i < (int32)NUM_ROWS(aafLamps); i++)
	{
		fLeft = aafLamps[i][0];
		fRight = aafLamps[i][1];
		sTop = Rgb(120, 196, 250 + i);
		sFront = Rgb(66, 150, 236 + i);
		sEnd = Rgb(40, 104, 190 + i);
		AddFace(sTop, VS_Lamps, .3, SFloat64Vec3(fBack, fLeft, fHigh), SFloat64Vec3(fBack, fRight, fHigh), SFloat64Vec3(fFront, fRight, fHigh), SFloat64Vec3(fFront, fLeft, fHigh));
		AddFace(sFront, VS_Lamps, .3, SFloat64Vec3(fBack, fLeft, fLow), SFloat64Vec3(fBack, fRight, fLow), SFloat64Vec3(fBack, fRight, fHigh), SFloat64Vec3(fBack, fLeft, fHigh));
		AddFace(sFront, VS_Lamps, .3, SFloat64Vec3(fFront, fLeft, fLow), SFloat64Vec3(fFront, fRight, fLow), SFloat64Vec3(fFront, fRight, fHigh), SFloat64Vec3(fFront, fLeft, fHigh));
		AddFace(sEnd, VS_Lamps, .3, SFloat64Vec3(fBack, fLeft, fLow), SFloat64Vec3(fFront, fLeft, fLow), SFloat64Vec3(fFront, fLeft, fHigh), SFloat64Vec3(fBack, fLeft, fHigh));
		AddFace(sEnd, VS_Lamps, .3, SFloat64Vec3(fBack, fRight, fLow), SFloat64Vec3(fFront, fRight, fLow), SFloat64Vec3(fFront, fRight, fHigh), SFloat64Vec3(fBack, fRight, fHigh));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawArmouredVan(int iArguments, char** aszArguments)
{
	CArmouredVan	cVan;
	bool			bResult;

	cVan.Init();
	bResult = ((iArguments > 0) || cVan.Load(VAN_PAINTED)) && cVan.Save(VK_ArmouredVan, (iArguments > 0) ? aszArguments[0] : NULL);
	cVan.Kill();
	return bResult;
}

