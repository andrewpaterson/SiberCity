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
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/PropPictures.h"
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/VehiclePictures.h"
#include "CarrierSheets.h"
#include "Model.h"
#include "PythonMath.h"
#include "Sheet.h"
#include "CarInsides.h"


#define PANE_CORNERS	4
#define GLASS_COLOURS	5
#define GLASS_NEAR		8		//How far each of a pixel's colours may be from one of the glass's, on a pane,
#define GLASS_ROUND		3		//and round its edge, as the panes aren't exactly as they're painted.
#define PANE_ROUND		2.0		//How many pixels round that is.
#define SEAT_WIDE		1.1		//Half of it.
#define SEAT_THICK		.45
#define CAR_FLOOR		.6
#define INSIDE_LIGHT	.8		//Nothing's lit in one but its dials.


enum ECarPane
{
	CP_Front,
	CP_Back,
	CP_Side,		//The same on the other side.
};


//A pane of a painted vehicle, in fine cells from its middle on the road.  Each pair is of its bottom or its top: how far along it's from, or
//how far from the middle and how high.
struct SCarPane
{
	ECarPane	ePane;
	float64		afLowAlong[2];		//The same twice for one at the front or the back.
	float64		afHighAlong[2];
	float64		afWide[2];			//At its bottom, and at its top.
	float64		afHigh[2];
};


//Something that people drive but don't walk about in.
struct SCarInside
{
	uint8			uiKind;
	const SCarPane*	asPanes;
	int32			iPanes;
	SPaint			asGlass[GLASS_COLOURS];		//As it's painted.  All 0 once there are no more.
	SPaint			sSeat;						//As it's seen through its open door (VehicleDoors.cpp).
	float64			fBack;						//Of the room that's seen.
	float64			fFront;
	float64			fHalfWide;
	float64			fSill;						//Under its side windows.
};


//Where a corner of a pane is in a sheet's box.
struct SPanePoint
{
	float64	x;
	float64	y;
};


static const SPaint	gsNoPaint = {0, 0, 0, false};
static const SPaint	gsDials = {104, 206, 200, false};
static const SPaint	gsDashboard = {58, 60, 62, false};
static const SPaint	gsLining = {52, 54, 58, false};
static const SPaint	gsCarFloor = {40, 40, 42, false};


//Fitted to where the painted glass is, in all twelve ways that each points.
static const SCarPane	gasCarPanes[] =
{
	{CP_Front,	{3.74,	3.74},	{2.92,	2.92},	{3.17,	2.62},	{3.55,	5.5}},
	{CP_Back,	{-5.88,	-5.88},	{-4.79,	-4.79},	{2.45,	2.88},	{3.42,	5.02}},
	{CP_Side,	{-.18,	3.04},	{-.26,	2.47},	{3.61,	3.09},	{3.95,	5.38}},
	{CP_Side,	{-4.19,	-1.01},	{-3.92,	-.76},	{3.57,	3.24},	{3.86,	5.38}},
};


static const SCarPane	gasSaloonPanes[] =
{
	{CP_Front,	{2.41,	2.41},	{1,	1},	{3.56,	1.68},	{2.59,	5.43}},
	{CP_Side,	{-1.45,	2.94},	{-1.45,	.45},	{3.6,	2.71},	{2.85,	4.5}},
	{CP_Side,	{-5.75,	-1.7},	{-4.4,	-1.7},	{3.6,	2.71},	{2.85,	4.5}},		//Its back edge leans forward with the pillar behind it, whose slats are as dark as the glass.
};


static const SCarPane	gasVanPanes[] =
{
	{CP_Front,	{7.85,	7.85},	{5.24,	5.24},	{3.34,	2.88},	{3.08,	6.6}},
	{CP_Side,	{2.46,	7.47},	{2.33,	5.51},	{3.82,	3.53},	{2.98,	5.97}},
};


static const SCarPane	gasTruckPanes[] =
{
	{CP_Front,	{7.87,	7.87},	{7.54,	7.54},	{3.5,	3.32},	{4.31,	6.73}},
	{CP_Side,	{4.41,	7.5},	{4.31,	7.26},	{3.85,	3.88},	{4.2,	6.64}},
};


static const SCarPane	gasPolicePanes[] =
{
	{CP_Front,	{3.43,	3.43},	{1.42,	1.42},	{3.38,	2.93},	{3.66,	5.76}},
	{CP_Back,	{-5.31,	-5.31},	{-3.65,	-3.65},	{3.36,	2.95},	{3.83,	5.72}},
	{CP_Side,	{-.69,	2.32},	{-1.02,	2.01},	{3.79,	3.09},	{3.62,	5.7}},
	{CP_Side,	{-4.74,	-1.35},	{-3.77,	-1.13},	{3.8,	3.16},	{3.81,	5.79}},
};


static const SCarPane	gasAmbulancePanes[] =
{
	{CP_Front,	{6.96,	6.96},	{5.22,	5.22},	{2.92,	2.73},	{4.27,	7.22}},
	{CP_Side,	{3.64,	6.13},	{3.67,	4.16},	{3.8,	3.48},	{4.66,	7}},
};


//As ArmouredVan.cpp has them.
static const SCarPane	gasArmouredPanes[] =
{
	{CP_Front,	{4.94,	4.94},	{4.19,	4.19},	{2.97,	2.75},	{5.8,	6.9}},
	{CP_Side,	{2,	4.4},	{2,	3.75},	{3.74,	3.29},	{5.6,	6.8}},
};


//As Bakkie.cpp has them.
static const SCarPane	gasBakkiePanes[] =
{
	{CP_Front,	{4.23,	4.23},	{2.17,	2.17},	{3.5,	2.77},	{4.9,	7.2}},
	{CP_Back,	{-.8,	-.8},	{-.57,	-.57},	{2.6,	2.3},	{5.1,	6.9}},
	{CP_Side,	{-.1,	3.8},	{-.1,	1.9},	{3.88,	3.16},	{4.95,	7.05}},
};


static const SCarPane	gasRubbishPanes[] =
{
	{CP_Front,	{8,	8},	{7.37,	7.37},	{3.27,	3.37},	{4.6,	7.23}},
	{CP_Side,	{4.15,	7.45},	{4.08,	6.89},	{3.85,	3.98},	{4.4,	7.25}},
};


//The dark glass, and not the streaks of light on it: those stay.
static const SCarInside	gasInsides[] =
{
	{VK_Car,			gasCarPanes,		NUM_ROWS(gasCarPanes),			{{42, 45, 53, false}, {46, 50, 57, false}, {29, 28, 35, false}, {59, 65, 66, false}},		{112, 56, 48, false},	-5.4,	3.6,	3.4,	3.8},
	{VK_Saloon,			gasSaloonPanes,		NUM_ROWS(gasSaloonPanes),		{{41, 48, 55, false}, {14, 18, 25, false}, {13, 18, 23, false}, {36, 44, 48, false}},		{126, 110, 84, false},	-5.8,	2.4,	3.4,	2.8},
	{VK_Van,			gasVanPanes,		NUM_ROWS(gasVanPanes),			{{20, 25, 30, false}, {17, 22, 26, false}, {22, 29, 33, false}, {13, 17, 22, false}},		{66, 88, 92, false},	2.2,	7.6,	3.6,	3},
	{VK_Truck,			gasTruckPanes,		NUM_ROWS(gasTruckPanes),		{{13, 14, 20, false}, {16, 21, 26, false}, {21, 24, 30, false}},						{116, 58, 48, false},	3.6,	7.8,	3.7,	4.2},
	{VK_Police,			gasPolicePanes,		NUM_ROWS(gasPolicePanes),		{{16, 22, 26, false}, {16, 20, 23, false}, {14, 18, 20, false}, {22, 29, 33, false}},		{66, 74, 92, false},	-5,		3.2,	3.5,	3.7},
	{VK_Ambulance,		gasAmbulancePanes,	NUM_ROWS(gasAmbulancePanes),	{{33, 47, 57, false}, {28, 41, 51, false}, {22, 35, 42, false}, {97, 119, 131, false}, {70, 92, 103, false}},	{62, 104, 108, false},	2.6,	6.8,	3.6,	4.6},
	{VK_RubbishTruck,	gasRubbishPanes,	NUM_ROWS(gasRubbishPanes),		{{19, 26, 30, false}, {25, 33, 36, false}, {21, 29, 32, false}, {13, 18, 22, false}},		{96, 82, 60, false},	3.6,	7.8,	3.7,	4.4},
	{VK_ArmouredVan,	gasArmouredPanes,	NUM_ROWS(gasArmouredPanes),		{{20, 28, 36, false}},		{72, 78, 92, false},	1.4,	5,		3.4,	5.5},
	{VK_Bakkie,			gasBakkiePanes,		NUM_ROWS(gasBakkiePanes),		{{20, 28, 36, false}},		{104, 74, 48, false},	-.4,	4.2,	3.4,	4.8},
};


//////////////////////////////////////////////////////////////////////////
//
// Clockwise from its upper left as it's looked at from outside.  iSide is 1 for the right of the vehicle, and -1 for the left.
//
//////////////////////////////////////////////////////////////////////////
static void FindCorners(const SCarPane* psPane, int32 iSide, uint8 uiHeading, SPanePoint* asCorners)
{
	SFloat64Vec3	asPlaces[PANE_CORNERS];		//Along, across and up.
	float64			fForwardX;
	float64			fForwardY;
	float64			fEast;
	float64			fSouth;
	float64			fTurned;
	int32			iFirst;
	int32			i;

	if (psPane->ePane == CP_Side)
	{
		iFirst = (iSide > 0) ? 0 : 1;	//Its back's at the left of one on the right.
		asPlaces[0].Init(psPane->afHighAlong[iFirst], iSide * psPane->afWide[1], psPane->afHigh[1]);
		asPlaces[1].Init(psPane->afHighAlong[1 - iFirst], iSide * psPane->afWide[1], psPane->afHigh[1]);
		asPlaces[2].Init(psPane->afLowAlong[1 - iFirst], iSide * psPane->afWide[0], psPane->afHigh[0]);
		asPlaces[3].Init(psPane->afLowAlong[iFirst], iSide * psPane->afWide[0], psPane->afHigh[0]);
	}
	else
	{
		fTurned = (psPane->ePane == CP_Front) ? 1 : -1;
		asPlaces[0].Init(psPane->afHighAlong[0], fTurned * psPane->afWide[1], psPane->afHigh[1]);
		asPlaces[1].Init(psPane->afHighAlong[0], -fTurned * psPane->afWide[1], psPane->afHigh[1]);
		asPlaces[2].Init(psPane->afLowAlong[0], -fTurned * psPane->afWide[0], psPane->afHigh[0]);
		asPlaces[3].Init(psPane->afLowAlong[0], fTurned * psPane->afWide[0], psPane->afHigh[0]);
	}
	fForwardX = sin(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fForwardY = -cos(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	for (i = 0; i < PANE_CORNERS; i++)
	{
		fEast = asPlaces[i].x * fForwardX - asPlaces[i].y * fForwardY;
		fSouth = asPlaces[i].x * fForwardY + asPlaces[i].y * fForwardX;
		asCorners[i].x = VEHICLE_WHOLE_BOX_X + (fEast - fSouth) * 5;
		asCorners[i].y = VEHICLE_WHOLE_BOX_Y + (fEast + fSouth) * 2.5 - asPlaces[i].z * FINE_HEIGHT;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels in from the pane's nearest edge that is, and less than 0 outside it.  All of it is if it faces away.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetWithin(const SPanePoint* asCorners, int32 x, int32 y)
{
	const SPanePoint*	psFrom;
	const SPanePoint*	psTo;
	float64				fArea;
	float64				fWithin;
	int32				i;

	fArea = 0;
	fWithin = VEHICLE_WHOLE_BOX;
	for (i = 0; i < PANE_CORNERS; i++)
	{
		psFrom = &asCorners[i];
		psTo = &asCorners[(i + 1) % PANE_CORNERS];
		fArea += psFrom->x * psTo->y - psTo->x * psFrom->y;
		fWithin = PyLesser(fWithin, ((psTo->x - psFrom->x) * (y - psFrom->y) - (psTo->y - psFrom->y) * (x - psFrom->x)) / hypot(psTo->x - psFrom->x, psTo->y - psFrom->y));
	}
	return (fArea > 0) ? fWithin : -VEHICLE_WHOLE_BOX;
}


//////////////////////////////////////////////////////////////////////////
//
// The same of whichever of them it's furthest in.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetWithinPanes(const SCarInside* psInside, uint8 uiHeading, int32 x, int32 y)
{
	SPanePoint	asCorners[PANE_CORNERS];
	float64		fWithin;
	int32		iSide;
	int32		i;

	fWithin = -VEHICLE_WHOLE_BOX;
	for (i = 0; i < psInside->iPanes; i++)
	{
		for (iSide = (psInside->asPanes[i].ePane == CP_Side) ? -1 : 1; iSide <= 1; iSide += 2)
		{
			FindCorners(&psInside->asPanes[i], iSide, uiHeading, asCorners);
			fWithin = PyGreater(fWithin, GetWithin(asCorners, x, y));
		}
	}
	return fWithin;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's painted as its glass is, to within iNear of each colour.
//
//////////////////////////////////////////////////////////////////////////
static bool IsGlass(const SCarInside* psInside, const SPaint& sPaint, int32 iNear)
{
	const SPaint*	psGlass;
	int32			i;

	for (i = 0; i < GLASS_COLOURS; i++)
	{
		psGlass = &psInside->asGlass[i];
		if ((psGlass->r + psGlass->g + psGlass->b > 0) && (abs(psGlass->r - sPaint.r) <= iNear) && (abs(psGlass->g - sPaint.g) <= iNear) && (abs(psGlass->b - sPaint.b) <= iNear))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A seat wherever somebody sits, as high as they are (SEATED_HIPS), with a back to it that their head's over, what's in front of whoever drives, and the insides of its doors below the glass.  Through what's over
// those the street's as dark as the glass was painted.
//
//////////////////////////////////////////////////////////////////////////
static void AddCarInside(CSolids* pcInside, const SCarInside* psInside)
{
	const SCarrier*	psCarrier;
	SPaint			sBack;
	float64			fAlong;
	float64			fAcross;
	float64			fHips;
	float64			fShoulders;
	int32			i;

	psCarrier = GetCarrier(psInside->uiKind);
	sBack = Times(psInside->sSeat, .82);
	pcInside->Box(psInside->fBack, -psInside->fHalfWide, CAR_FLOOR - .2, psInside->fFront, psInside->fHalfWide, CAR_FLOOR, gsCarFloor)->Soften();
	pcInside->Box(psInside->fBack, psInside->fHalfWide - .2, CAR_FLOOR, psInside->fFront, psInside->fHalfWide, psInside->fSill, gsLining);
	pcInside->Box(psInside->fBack, -psInside->fHalfWide, CAR_FLOOR, psInside->fFront, .2 - psInside->fHalfWide, psInside->fSill, gsLining);
	pcInside->Box(psInside->fBack - .2, -psInside->fHalfWide, CAR_FLOOR, psInside->fBack, psInside->fHalfWide, psInside->fSill, gsLining);
	pcInside->Box(psInside->fFront - .9, -psInside->fHalfWide, CAR_FLOOR, psInside->fFront, psInside->fHalfWide, psInside->fSill - .1, gsDashboard);
	for (i = 0; i < psCarrier->uiPlaces; i++)
	{
		fAlong = (float64)psCarrier->asPlaces[i].iAlong / WALK_UNITS;
		fAcross = (float64)psCarrier->asPlaces[i].iAcross / WALK_UNITS;
		fHips = (float64)(psCarrier->asPlaces[i].iHigh + SEATED_HIPS) / WALK_UNITS;
		fShoulders = (float64)(psCarrier->asPlaces[i].iHigh + SEATED_SHOULDERS) / WALK_UNITS;
		pcInside->Box(fAlong - SEAT_WIDE, fAcross - SEAT_WIDE, fHips - SEAT_THICK, fAlong + SEAT_WIDE, fAcross + SEAT_WIDE, fHips, psInside->sSeat)->Soften();
		pcInside->Box(fAlong - SEAT_WIDE - SEAT_THICK, fAcross - SEAT_WIDE, fHips - SEAT_THICK, fAlong - SEAT_WIDE, fAcross + SEAT_WIDE, fShoulders, sBack);
		if (psCarrier->asPlaces[i].bDriver)
		{
			pcInside->Box(psInside->fFront - .95, fAcross - .4, psInside->fSill - .6, psInside->fFront - .9, fAcross + .4, psInside->fSill - .3, gsDials)->Keep();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One way that it points.  A pixel that isn't the glass's stays clear, and is seen as it's painted.
//
//////////////////////////////////////////////////////////////////////////
static void DrawCarInside(CSheet* pcSheet, CSheet* pcNear, CVehiclePictures* pcVehicles, const SCarInside* psInside, uint8 uiHeading)
{
	CSolids				cSolids;
	CSheet				cPainted;
	SCarrierLine		sLine;
	SVehiclePicture*	psPicture;
	SPaint				sPaint;
	SPaint				sNear;
	float64				fWithin;
	int32				x;
	int32				y;

	psPicture = pcVehicles->Get(psInside->uiKind, 0, uiHeading);
	cPainted.Init(VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
	cPainted.Draw(&psPicture->cColours, VEHICLE_WHOLE_BOX_X + psPicture->sCorner.x, VEHICLE_WHOLE_BOX_Y + psPicture->sCorner.y);
	cSolids.Init();
	AddCarInside(&cSolids, psInside);
	for (y = 0; y < VEHICLE_WHOLE_BOX; y++)
	{
		for (x = 0; x < VEHICLE_WHOLE_BOX; x++)
		{
			if (cPainted.IsClear(x, y))
			{
				continue;
			}
			fWithin = GetWithinPanes(psInside, uiHeading, x, y);
			sPaint = cPainted.GetPaint(x, y);
			if ((fWithin < -PANE_ROUND) || !IsGlass(psInside, sPaint, (fWithin >= 0) ? GLASS_NEAR : GLASS_ROUND))
			{
				continue;
			}
			FindCarrierLine(x, y, uiHeading, &sLine);
			sPaint = PaintInside(&cSolids, &sLine, uiHeading, gsNoPaint, &sNear);
			sPaint = (sPaint.r + sPaint.g + sPaint.b == 0) ? psInside->asGlass[0] : Times(sPaint, INSIDE_LIGHT);
			pcSheet->SetPaint(uiHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + x, uiHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + y, sPaint);
			pcNear->SetPaint(uiHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + x, uiHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + y, sNear);
		}
	}
	cSolids.Kill();
	cPainted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawCarInsides(void)
{
	CPropTable			cProps;
	CPropPictures		cPictures;
	CVehiclePictures	cVehicles;
	CSheet				cSheet;
	CSheet				cNear;
	uint8				uiHeading;
	bool				bResult;
	size				ui;

	cProps.Init();
	cPictures.Init(&cProps, "Pictures");
	cVehicles.Init(&cProps, &cPictures, "Pictures", false);
	bResult = true;
	for (ui = 0; ui < NUM_ROWS(gasInsides); ui++)
	{
		cSheet.Init(VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
		cNear.Init(VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
		{
			DrawCarInside(&cSheet, &cNear, &cVehicles, &gasInsides[ui], uiHeading);
		}
		bResult = SaveCarrierSheet(&cSheet, gasVehicleKinds[gasInsides[ui].uiKind].szName, " inside") && bResult;
		bResult = SaveCarrierSheet(&cNear, gasVehicleKinds[gasInsides[ui].uiKind].szName, " inside near") && bResult;
		cNear.Kill();
		cSheet.Kill();
	}
	cVehicles.Kill();
	cPictures.Kill();
	cProps.Kill();
	return bResult;
}

