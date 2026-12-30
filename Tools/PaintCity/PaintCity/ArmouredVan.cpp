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
#include "BaseLib/ArrayTemplate.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/VehiclePictures.h"
#include "PythonMath.h"
#include "Sheet.h"
#include "ArmouredVan.h"


//The enforcers' van is a model of flat faces.  PixelLab painted over a guide of it from the four ways along the roads, and what it painted is
//laid on the model's faces for the ways between, so that all twelve have the same plates and bolts.
#define VAN_PAINTED			PAINTED_FOLDER "armoured van painted.png"
#define VAN_GUIDE_BOX		128			//Of each road way on the guide, two in a row,
#define VAN_GUIDE_X			64			//and where the van's middle on the road is in it.
#define VAN_GUIDE_Y			94
#define VAN_GUIDE_ACROSS	2
#define VAN_ROADS			4
#define VAN_WAYS_A_ROAD		(VEHICLE_HEADINGS / VAN_ROADS)

#define VAN_POINTS			20			//Of a face at most.
#define VAN_ROUND			20			//Corners of a wheel.
#define VAN_DARK			.54			//Of how light it was painted.
#define VAN_STAYS_LIT		170			//What has no colour darker than this is a headlight.
#define VAN_CREASE			.6			//How light an edge between two of its faces is in the guide.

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

//The star of law enforcement, on each of its sides.
#define STAR_ALONG			-1.12
#define STAR_HIGH			3.3
#define STAR_POINTS			8
#define STAR_OUT			1.95		//To its points,
#define STAR_IN				1.0			//and to the notches between them.
#define STAR_RING			.72
#define STAR_MIDDLE			.4
#define STAR_TALLER			1.08		//It's drawn wider than it's high, and would look squat.
#define STAR_FINE			8			//Each pixel is looked at in so many places, each way.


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


struct SVanFace
{
	SPaint			sPaint;
	EVanSurface		eSurface;
	float64			fNearer;		//Something on another face is put before it.
	bool			bSeam;			//Where two plates of one surface meet.
	SFloat64Vec3	asPoints[VAN_POINTS];
	int32			iPoints;
};


//What's seen of it at a pixel.
struct SVanSeen
{
	const SVanFace*	psFace;			//NULL for nothing.
	SFloat64Vec3	sPlace;
	float64			fNear;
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
static const SPaint	gsVanEdge = {8, 8, 12, false};
static const SPaint	gsVanLine = {15, 16, 20, false};		//Between two plates, from a way that isn't painted: a line that's laid on is broken.

//As CarInsides.cpp cuts it: the glass, and the light on it that stays.
static const SPaint	gsVanGlass = {20, 28, 36, false};
static const SPaint	gsVanGlint = {66, 82, 94, false};

static const SPaint	gsStarEdge = {30, 26, 24, false};
static const SPaint	gsStarGold = {206, 172, 88, false};
static const SPaint	gsStarLit = {238, 212, 136, false};
static const SPaint	gsStarRing = {120, 92, 44, false};


//The van's faces, and what's seen of them from one way.
class CArmouredVan
{
protected:
	CArrayTemplate<SVanFace>	masFaces;
	CSheet						mcPainted;

public:
	void	Init(void);
	void	Kill(void);

	bool	Load(void);
	void	DrawGuide(CSheet* pcSheet);
	void	Draw(CSheet* pcSheet, uint8 uiHeading);

protected:
	SVanFace*	Add(const SPaint& sPaint, EVanSurface eSurface, float64 fNearer);
	void	AddFace(const SPaint& sPaint, EVanSurface eSurface, float64 fNearer, SFloat64Vec3 s1, SFloat64Vec3 s2, SFloat64Vec3 s3, SFloat64Vec3 s4);
	void	AddSeam(EVanSurface eSurface, SFloat64Vec3 s1, SFloat64Vec3 s2, SFloat64Vec3 s3, SFloat64Vec3 s4);
	void	AddRound(const SPaint& sPaint, EVanSurface eSurface, float64 fNearer, float64 fAlong, float64 fAcross, float64 fHigh, float64 fRadius);
	void	AddSide(float64 fSide);
	void	AddBack(void);
	void	AddFront(void);
	void	AddRam(void);
	void	AddLamps(void);

	void	Look(CArrayTemplate<SVanSeen>* pasSeen, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading);
	void	LookAtFace(CArrayTemplate<SVanSeen>* pasSeen, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading, const SVanFace* psFace);
	SPaint	GetPainted(CArrayTemplate<SVanSeen>* apasRoads, const SVanSeen* psSeen, uint8 uiHeading);
	bool	FindPainted(CArrayTemplate<SVanSeen>* pasRoad, const SVanSeen* psSeen, uint8 uiRoad, SPaint* psPaint);
	void	DrawStar(CSheet* pcSheet, int32 iLeft, int32 iTop, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading, float64 fSide);
};


//////////////////////////////////////////////////////////////////////////
//
// Where something is from the van's middle on the road, in pixels, and how near it is.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 Project(const SFloat64Vec3& sPlace, uint8 uiHeading)
{
	SFloat64Vec3	sSeen;
	float64			fForwardX;
	float64			fForwardY;
	float64			fEast;
	float64			fSouth;

	fForwardX = sin(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fForwardY = -cos(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fEast = sPlace.x * fForwardX - sPlace.y * fForwardY;
	fSouth = sPlace.x * fForwardY + sPlace.y * fForwardX;
	sSeen.Init((fEast - fSouth) * 5, (fEast + fSouth) * 2.5 - sPlace.z * FINE_HEIGHT, (fEast + fSouth) * 1.2 + sPlace.z);
	return sSeen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::Init(void)
{
	masFaces.Init();
	mcPainted.Init();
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
void CArmouredVan::Kill(void)
{
	mcPainted.Kill();
	masFaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArmouredVan::Load(void) { return mcPainted.LoadWhole(VAN_PAINTED); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SVanFace* CArmouredVan::Add(const SPaint& sPaint, EVanSurface eSurface, float64 fNearer)
{
	SVanFace*	psFace;

	psFace = masFaces.Add();
	psFace->sPaint = sPaint;
	psFace->eSurface = eSurface;
	psFace->fNearer = fNearer;
	psFace->bSeam = false;
	psFace->iPoints = 0;
	return psFace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::AddFace(const SPaint& sPaint, EVanSurface eSurface, float64 fNearer, SFloat64Vec3 s1, SFloat64Vec3 s2, SFloat64Vec3 s3, SFloat64Vec3 s4)
{
	SVanFace*	psFace;

	psFace = Add(sPaint, eSurface, fNearer);
	psFace->asPoints[0] = s1;
	psFace->asPoints[1] = s2;
	psFace->asPoints[2] = s3;
	psFace->asPoints[3] = s4;
	psFace->iPoints = 4;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::AddSeam(EVanSurface eSurface, SFloat64Vec3 s1, SFloat64Vec3 s2, SFloat64Vec3 s3, SFloat64Vec3 s4)
{
	AddFace(gsVanSeam, eSurface, .1, s1, s2, s3, s4);
	masFaces.Get(masFaces.NumElements() - 1)->bSeam = true;
}


//////////////////////////////////////////////////////////////////////////
//
// On one of its sides.
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::AddRound(const SPaint& sPaint, EVanSurface eSurface, float64 fNearer, float64 fAlong, float64 fAcross, float64 fHigh, float64 fRadius)
{
	SVanFace*	psFace;
	int32		i;

	psFace = Add(sPaint, eSurface, fNearer);
	for (i = 0; i < VAN_ROUND; i++)
	{
		psFace->asPoints[i].Init(fAlong + fRadius * sin(PyRadians(i * 360.0 / VAN_ROUND)), fAcross, fHigh + fRadius * cos(PyRadians(i * 360.0 / VAN_ROUND)));
	}
	psFace->iPoints = VAN_ROUND;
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
	SVanFace*				psFace;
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
		AddSeam(eLow, SFloat64Vec3(afSeams[ui], fWide, VAN_LOW), SFloat64Vec3(afSeams[ui] + .18, fWide, VAN_LOW), SFloat64Vec3(afSeams[ui] + .18, fWide, VAN_WAIST), SFloat64Vec3(afSeams[ui], fWide, VAN_WAIST));
		AddSeam(eHigh, SFloat64Vec3(afSeams[ui], fWide, VAN_WAIST), SFloat64Vec3(afSeams[ui] + .18, fWide, VAN_WAIST), SFloat64Vec3(afSeams[ui] + .18, fRoof, VAN_HIGH), SFloat64Vec3(afSeams[ui], fRoof, VAN_HIGH));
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
	AddSeam(VS_Back, SFloat64Vec3(VAN_BACK, -.09, 1.8), SFloat64Vec3(VAN_BACK, .09, 1.8), SFloat64Vec3(VAN_BACK, .09, VAN_WAIST), SFloat64Vec3(VAN_BACK, -.09, VAN_WAIST));
	AddSeam(VS_BackHigh, SFloat64Vec3(VAN_BACK, -.09, VAN_WAIST), SFloat64Vec3(VAN_BACK, .09, VAN_WAIST), SFloat64Vec3(VAN_BACK + .3, .09, 7.5), SFloat64Vec3(VAN_BACK + .3, -.09, 7.5));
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
void CArmouredVan::Look(CArrayTemplate<SVanSeen>* pasSeen, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading)
{
	size	ui;

	pasSeen->Init();
	pasSeen->Resize(iBox * iBox);
	for (ui = 0; ui < pasSeen->NumElements(); ui++)
	{
		pasSeen->Get(ui)->psFace = NULL;
	}
	for (ui = 0; ui < masFaces.NumElements(); ui++)
	{
		LookAtFace(pasSeen, iBox, iMiddleX, iMiddleY, uiHeading, masFaces.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsInFace(const SFloat64Vec3* asSeen, int32 iPoints, float64 x, float64 y)
{
	const SFloat64Vec3*	psA;
	const SFloat64Vec3*	psB;
	int32				i;
	bool				bIn;

	bIn = false;
	for (i = 0; i < iPoints; i++)
	{
		psA = &asSeen[i];
		psB = &asSeen[(i + 1) % iPoints];
		if (((psA->y > y) != (psB->y > y)) && (x < (psB->x - psA->x) * (y - psA->y) / (psB->y - psA->y) + psA->x))
		{
			bIn = !bIn;
		}
	}
	return bIn;
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel whose middle's in it, if nothing nearer is.  Where that is on it goes by three of its corners, the widest apart.
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::LookAtFace(CArrayTemplate<SVanSeen>* pasSeen, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading, const SVanFace* psFace)
{
	SFloat64Vec3	asSeen[VAN_POINTS];
	SVanSeen*		psSeen;
	float64			fArea;
	float64			fWidest;
	float64			f1;
	float64			f2;
	float64			fNear;
	int32			iSecond;
	int32			iThird;
	int32			i;
	int32			j;
	int32			x;
	int32			y;

	for (i = 0; i < psFace->iPoints; i++)
	{
		asSeen[i] = Project(psFace->asPoints[i], uiHeading);
		asSeen[i].x += iMiddleX;
		asSeen[i].y += iMiddleY;
	}
	fWidest = 0;
	iSecond = 1;
	iThird = 2;
	for (i = 1; i < psFace->iPoints - 1; i++)
	{
		for (j = i + 1; j < psFace->iPoints; j++)
		{
			fArea = (asSeen[i].x - asSeen[0].x) * (asSeen[j].y - asSeen[0].y) - (asSeen[j].x - asSeen[0].x) * (asSeen[i].y - asSeen[0].y);
			if (fabs(fArea) > fabs(fWidest))
			{
				fWidest = fArea;
				iSecond = i;
				iThird = j;
			}
		}
	}
	if (fabs(fWidest) < 1)
	{
		return;
	}
	for (y = 0; y < iBox; y++)
	{
		for (x = 0; x < iBox; x++)
		{
			if (!IsInFace(asSeen, psFace->iPoints, x + .5, y + .5))
			{
				continue;
			}
			f1 = ((x + .5 - asSeen[0].x) * (asSeen[iThird].y - asSeen[0].y) - (asSeen[iThird].x - asSeen[0].x) * (y + .5 - asSeen[0].y)) / fWidest;
			f2 = ((asSeen[iSecond].x - asSeen[0].x) * (y + .5 - asSeen[0].y) - (x + .5 - asSeen[0].x) * (asSeen[iSecond].y - asSeen[0].y)) / fWidest;
			fNear = asSeen[0].z + f1 * (asSeen[iSecond].z - asSeen[0].z) + f2 * (asSeen[iThird].z - asSeen[0].z) + psFace->fNearer * .3;
			psSeen = pasSeen->Get(y * iBox + x);
			if ((psSeen->psFace == NULL) || (fNear > psSeen->fNear))
			{
				psSeen->psFace = psFace;
				psSeen->fNear = fNear;
				psSeen->sPlace.Init(psFace->asPoints[0].x + f1 * (psFace->asPoints[iSecond].x - psFace->asPoints[0].x) + f2 * (psFace->asPoints[iThird].x - psFace->asPoints[0].x),
									psFace->asPoints[0].y + f1 * (psFace->asPoints[iSecond].y - psFace->asPoints[0].y) + f2 * (psFace->asPoints[iThird].y - psFace->asPoints[0].y),
									psFace->asPoints[0].z + f1 * (psFace->asPoints[iSecond].z - psFace->asPoints[0].z) + f2 * (psFace->asPoints[iThird].z - psFace->asPoints[0].z));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Black, for something that's seen beside nothing.
//
//////////////////////////////////////////////////////////////////////////
static void DrawEdge(CSheet* pcSheet, CArrayTemplate<SVanSeen>* pasSeen, int32 iLeft, int32 iTop, int32 iBox)
{
	int32	x;
	int32	y;

	for (y = 1; y < iBox - 1; y++)
	{
		for (x = 1; x < iBox - 1; x++)
		{
			if ((pasSeen->Get(y * iBox + x)->psFace == NULL) && ((pasSeen->Get(y * iBox + x - 1)->psFace != NULL) || (pasSeen->Get(y * iBox + x + 1)->psFace != NULL) || (pasSeen->Get((y - 1) * iBox + x)->psFace != NULL) || (pasSeen->Get((y + 1) * iBox + x)->psFace != NULL)))
			{
				pcSheet->SetPaint(iLeft + x, iTop + y, gsVanEdge);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're on two of its plates, which there's an edge between.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCrease(const SVanFace* psFace, const SVanFace* psBeside)
{
	return (psFace != NULL) && (psBeside != NULL) && (psFace->eSurface <= VS_LastPlate) && (psBeside->eSurface <= VS_LastPlate) && (psFace->eSurface != psBeside->eSurface);
}


//////////////////////////////////////////////////////////////////////////
//
// Along every edge between two plates, and every seam.
//
//////////////////////////////////////////////////////////////////////////
static void DrawLines(CSheet* pcSheet, CArrayTemplate<SVanSeen>* pasSeen, int32 iLeft, int32 iTop, int32 iBox)
{
	const SVanFace*	psFace;
	int32			x;
	int32			y;

	for (y = 0; y < iBox - 1; y++)
	{
		for (x = 0; x < iBox - 1; x++)
		{
			psFace = pasSeen->Get(y * iBox + x)->psFace;
			if (IsCrease(psFace, pasSeen->Get(y * iBox + x + 1)->psFace) || IsCrease(psFace, pasSeen->Get((y + 1) * iBox + x)->psFace) || ((psFace != NULL) && psFace->bSeam))
			{
				pcSheet->SetPaint(iLeft + x, iTop + y, gsVanLine);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its four ways along the roads for PixelLab to paint over, two in a row.
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::DrawGuide(CSheet* pcSheet)
{
	CArrayTemplate<SVanSeen>	asSeen;
	const SVanFace*				psFace;
	SPaint						sPaint;
	int32						iRoad;
	int32						iLeft;
	int32						iTop;
	int32						x;
	int32						y;

	for (iRoad = 0; iRoad < VAN_ROADS; iRoad++)
	{
		iLeft = iRoad % VAN_GUIDE_ACROSS * VAN_GUIDE_BOX;
		iTop = iRoad / VAN_GUIDE_ACROSS * VAN_GUIDE_BOX;
		Look(&asSeen, VAN_GUIDE_BOX, VAN_GUIDE_X, VAN_GUIDE_Y, (uint8)(iRoad * VAN_WAYS_A_ROAD));
		for (y = 0; y < VAN_GUIDE_BOX - 1; y++)
		{
			for (x = 0; x < VAN_GUIDE_BOX - 1; x++)
			{
				psFace = asSeen.Get(y * VAN_GUIDE_BOX + x)->psFace;
				if (psFace == NULL)
				{
					continue;
				}
				sPaint = psFace->sPaint;
				if (IsCrease(psFace, asSeen.Get(y * VAN_GUIDE_BOX + x + 1)->psFace) || IsCrease(psFace, asSeen.Get((y + 1) * VAN_GUIDE_BOX + x)->psFace))
				{
					sPaint = Times(sPaint, VAN_CREASE);
				}
				pcSheet->SetPaint(iLeft + x, iTop + y, sPaint);
			}
		}
		DrawEdge(pcSheet, &asSeen, iLeft, iTop, VAN_GUIDE_BOX);
		asSeen.Kill();
		DrawStar(pcSheet, iLeft, iTop, VAN_GUIDE_BOX, VAN_GUIDE_X, VAN_GUIDE_Y, (uint8)(iRoad * VAN_WAYS_A_ROAD), 1);
		DrawStar(pcSheet, iLeft, iTop, VAN_GUIDE_BOX, VAN_GUIDE_X, VAN_GUIDE_Y, (uint8)(iRoad * VAN_WAYS_A_ROAD), -1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As it's painted there, or beside there if the same surface is, as an edge isn't quite where it is from another way.
//
//////////////////////////////////////////////////////////////////////////
bool CArmouredVan::FindPainted(CArrayTemplate<SVanSeen>* pasRoad, const SVanSeen* psSeen, uint8 uiRoad, SPaint* psPaint)
{
	static const int32	aaiBeside[][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}, {1, -1}, {-1, 1}, {2, 0}, {-2, 0}, {0, 2}, {0, -2}};
	const SVanSeen*		psRoad;
	SFloat64Vec3		sSeen;
	int32				x;
	int32				y;
	size				ui;

	sSeen = Project(psSeen->sPlace, (uint8)(uiRoad * VAN_WAYS_A_ROAD));
	for (ui = 0; ui < NUM_ROWS(aaiBeside); ui++)
	{
		x = (int32)floor(sSeen.x + VAN_GUIDE_X) + aaiBeside[ui][0];
		y = (int32)floor(sSeen.y + VAN_GUIDE_Y) + aaiBeside[ui][1];
		if ((x < 0) || (y < 0) || (x >= VAN_GUIDE_BOX) || (y >= VAN_GUIDE_BOX))
		{
			continue;
		}
		psRoad = pasRoad->Get(y * VAN_GUIDE_BOX + x);
		x += uiRoad % VAN_GUIDE_ACROSS * VAN_GUIDE_BOX;
		y += uiRoad / VAN_GUIDE_ACROSS * VAN_GUIDE_BOX;
		if ((psRoad->psFace != NULL) && (psRoad->psFace->eSurface == psSeen->psFace->eSurface) && !mcPainted.IsClear(x, y))
		{
			*psPaint = mcPainted.GetPaint(x, y);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// From the way along a road that's nearest to this one, of those that it's seen from.
//
//////////////////////////////////////////////////////////////////////////
SPaint CArmouredVan::GetPainted(CArrayTemplate<SVanSeen>* apasRoads, const SVanSeen* psSeen, uint8 uiHeading)
{
	SPaint	sPaint;
	int32	iAway;
	int32	iTurn;
	int32	iRoad;

	for (iAway = 0; iAway <= VEHICLE_HEADINGS / 2; iAway++)
	{
		for (iTurn = -iAway; iTurn <= iAway; iTurn += Greater(2 * iAway, 1))
		{
			iRoad = (uiHeading + iTurn + VEHICLE_HEADINGS) % VEHICLE_HEADINGS;
			if ((iRoad % VAN_WAYS_A_ROAD == 0) && FindPainted(&apasRoads[iRoad / VAN_WAYS_A_ROAD], psSeen, (uint8)(iRoad / VAN_WAYS_A_ROAD), &sPaint))
			{
				return sPaint;
			}
		}
	}
	return psSeen->psFace->sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::Draw(CSheet* pcSheet, uint8 uiHeading)
{
	CArrayTemplate<SVanSeen>	aasRoads[VAN_ROADS];
	CArrayTemplate<SVanSeen>	asSeen;
	const SVanSeen*				psSeen;
	SPaint						sPaint;
	int32						iLeft;
	int32						iTop;
	int32						i;
	int32						x;
	int32						y;

	iLeft = uiHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX;
	iTop = uiHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX;
	for (i = 0; i < VAN_ROADS; i++)
	{
		Look(&aasRoads[i], VAN_GUIDE_BOX, VAN_GUIDE_X, VAN_GUIDE_Y, (uint8)(i * VAN_WAYS_A_ROAD));
	}
	Look(&asSeen, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y, uiHeading);
	for (y = 0; y < VEHICLE_WHOLE_BOX; y++)
	{
		for (x = 0; x < VEHICLE_WHOLE_BOX; x++)
		{
			psSeen = asSeen.Get(y * VEHICLE_WHOLE_BOX + x);
			if (psSeen->psFace == NULL)
			{
				continue;
			}
			sPaint = psSeen->psFace->sPaint;
			if (psSeen->psFace->eSurface != VS_Lamps)
			{
				sPaint = GetPainted(aasRoads, psSeen, uiHeading);
				if (psSeen->psFace->eSurface == VS_Glass)
				{
					sPaint = (GetLuminance(sPaint) > 60) ? gsVanGlint : gsVanGlass;
				}
				else if (PyLesser(PyLesser(sPaint.r, sPaint.g), sPaint.b) <= VAN_STAYS_LIT)
				{
					sPaint = Times(sPaint, VAN_DARK);
				}
			}
			pcSheet->SetPaint(iLeft + x, iTop + y, sPaint);
		}
	}
	if (uiHeading % VAN_WAYS_A_ROAD != 0)
	{
		DrawLines(pcSheet, &asSeen, iLeft, iTop, VEHICLE_WHOLE_BOX);
	}
	DrawEdge(pcSheet, &asSeen, iLeft, iTop, VEHICLE_WHOLE_BOX);
	DrawStar(pcSheet, iLeft, iTop, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y, uiHeading, 1);
	DrawStar(pcSheet, iLeft, iTop, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX_X, VEHICLE_WHOLE_BOX_Y, uiHeading, -1);
	asSeen.Kill();
	for (i = 0; i < VAN_ROADS; i++)
	{
		aasRoads[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By how far along the side and up it something is from its middle.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInStar(float64 fAlong, float64 fHigh)
{
	const float64	fHalf = PyRadians(180.0 / STAR_POINTS);
	float64			fTurned;
	float64			fFar;
	float64			fEdgeX;
	float64			fEdgeY;

	//As far round as it is from the nearest point, and which side of the edge from there to the next notch.
	fTurned = PyMod(atan2(fAlong, fHigh), 2 * fHalf);
	fTurned = PyLesser(fTurned, 2 * fHalf - fTurned);
	fFar = hypot(fAlong, fHigh);
	fEdgeX = STAR_IN * sin(fHalf);
	fEdgeY = STAR_IN * cos(fHalf) - STAR_OUT;
	return fEdgeX * (fFar * cos(fTurned) - STAR_OUT) - fEdgeY * fFar * sin(fTurned) <= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Gold, with a dark edge and a dark ring in its middle.  Nothing, if the side faces away.
//
//////////////////////////////////////////////////////////////////////////
void CArmouredVan::DrawStar(CSheet* pcSheet, int32 iLeft, int32 iTop, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading, float64 fSide)
{
	CArrayTemplate<uint8>	auiStar;		//0 for none, and then its gold, its ring and its middle.
	SFloat64Vec3			sMiddle;
	SFloat64Vec3			sAlong;
	SPaint					sPaint;
	float64					fAlong;
	float64					fHigh;
	float64					fFar;
	int32					iIn;
	int32					iRing;
	int32					iCentre;
	int32					i;
	int32					x;
	int32					y;
	bool					bLit;

	sMiddle = Project(SFloat64Vec3(STAR_ALONG, VAN_WIDE * fSide, STAR_HIGH), uiHeading);
	sAlong = Project(SFloat64Vec3(STAR_ALONG + 1, VAN_WIDE * fSide, STAR_HIGH), uiHeading);
	sAlong.x -= sMiddle.x;
	sAlong.y -= sMiddle.y;
	if (sAlong.x * fSide <= 0)
	{
		return;
	}
	auiStar.Init();
	auiStar.Resize(iBox * iBox);
	for (y = 0; y < iBox; y++)
	{
		for (x = 0; x < iBox; x++)
		{
			iIn = 0;
			iRing = 0;
			iCentre = 0;
			for (i = 0; i < STAR_FINE * STAR_FINE; i++)
			{
				fAlong = (x + (i % STAR_FINE + .5) / STAR_FINE - iMiddleX - sMiddle.x) / sAlong.x;
				fHigh = (sMiddle.y + fAlong * sAlong.y - (y + (i / STAR_FINE + .5) / STAR_FINE - iMiddleY)) / FINE_HEIGHT * STAR_TALLER;
				fFar = hypot(fAlong, fHigh);
				iIn += ((fFar <= STAR_OUT) && IsInStar(fAlong, fHigh)) ? 1 : 0;
				iRing += (fFar < STAR_RING) ? 1 : 0;
				iCentre += (fFar < STAR_MIDDLE) ? 1 : 0;
			}
			i = STAR_FINE * STAR_FINE / 2;
			*auiStar.Get(y * iBox + x) = (uint8)((iIn < i) ? 0 : ((iCentre >= i) ? 3 : ((iRing >= i) ? 2 : 1)));
		}
	}
	for (y = 1; y < iBox - 1; y++)
	{
		for (x = 1; x < iBox - 1; x++)
		{
			i = *auiStar.Get(y * iBox + x);
			if (i == 0)
			{
				if ((*auiStar.Get(y * iBox + x - 1) | *auiStar.Get(y * iBox + x + 1) | *auiStar.Get((y - 1) * iBox + x) | *auiStar.Get((y + 1) * iBox + x)) != 0)
				{
					pcSheet->SetPaint(iLeft + x, iTop + y, gsStarEdge);
				}
				continue;
			}
			bLit = (i == 3) || (*auiStar.Get((y - 1) * iBox + x) == 0) || (*auiStar.Get(y * iBox + x - 1) == 0);
			sPaint = (i == 2) ? gsStarRing : (bLit ? gsStarLit : gsStarGold);
			pcSheet->SetPaint(iLeft + x, iTop + y, sPaint);
		}
	}
	auiStar.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawArmouredVan(int iArguments, char** aszArguments)
{
	CArmouredVan	cVan;
	CSheet			cSheet;
	CChars			szFileName;
	uint8			uiHeading;
	bool			bResult;

	cVan.Init();
	if (iArguments > 0)
	{
		cSheet.Init(VAN_GUIDE_ACROSS * VAN_GUIDE_BOX, VAN_ROADS / VAN_GUIDE_ACROSS * VAN_GUIDE_BOX);
		cVan.DrawGuide(&cSheet);
		bResult = cSheet.SaveChanged(aszArguments[0]);
		cSheet.Kill();
		cVan.Kill();
		return bResult;
	}
	if (!cVan.Load())
	{
		cVan.Kill();
		return false;
	}
	cSheet.Init(VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		cVan.Draw(&cSheet, uiHeading);
	}
	szFileName.Init(PICTURES_FOLDER "Vehicles/");
	szFileName.Append(gasVehicleKinds[VK_ArmouredVan].szName);
	szFileName.Append(".png");
	bResult = cSheet.SaveChanged(szFileName.Text());
	szFileName.Kill();
	cSheet.Kill();
	cVan.Kill();
	return bResult;
}

