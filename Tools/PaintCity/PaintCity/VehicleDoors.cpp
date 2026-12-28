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
#include <stdlib.h>
#include "SiberCityLib/PropPictures.h"
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/VehicleColours.h"
#include "SiberCityLib/VehiclePictures.h"
#include "Commands.h"
#include "Sheet.h"
#include "VehicleDoors.h"


//A vehicle that's parked is seen from behind or from in front, and one of its sides with it.  A door is only given for the two of the
//four ways that go to the right, as the others are the same seen in a mirror.
#define DOOR_VIEWS			2
#define DOOR_POINTS			8
#define DOOR_NO_POINT		{0, 0}
#define DOOR_STAGES			2		//Half open, and open.

#define DOOR_ALONG			5.0		//Pixels across that a fine cell is, along the vehicle or across it.
#define DOOR_DOWN			2.5		//Pixels down, for the same.
#define DOOR_HIGH			6.0		//And up.
#define DOOR_DEEPER			(5.0 / 6.0)	//Fine cells lower that a line of sight is for each one it goes in.
#define DOOR_DEEPEST		9.0
#define DOOR_STEP			0.05

#define DOOR_WHEELS			2
#define DOOR_WHEEL_WIDE		6.6		//From its middle.
#define DOOR_WHEEL_HIGH		8.2

//A wing is bent where its window ends: out and down from the roof to there, and then straight down.  In fine cells.
#define WING_WINDOW_OUT		0.8
#define WING_WINDOW_DOWN	1.1
#define WING_DOOR_DOWN		2.2
#define WING_LIGHT			1.45	//How much lighter its outside is once it faces the sky, as the roof does.
#define WING_WINDOW			0.38		//How much of a wing its window is.

#define WING_OUTSIDE		2			//More than how far down its lining anything is.
#define WING_RIM			2			//Pixels round its lining that are painted.
#define WING_GLASS			22			//Darker than this is glass.
#define WING_REST			0.35		//How far down its lining the armrest is,
#define WING_REST_TO		0.52

#define DOOR_RIB			0.8		//From one rib of the floor to the next, in fine cells.

#define DOOR_OUT_X			2.0		//How far out a door comes before it slides.
#define DOOR_OUT_Y			1.0


enum EDoorWay
{
	DW_Slide,		//Back along the side.
	DW_Wing,		//Up and out, on a hinge along the edge of the roof.
	DW_Part,		//A pair at the back, that go into the sides.
};


struct SDoorPoint
{
	float64		x;
	float64		y;
};


//Something inside, in fine cells: along from the back of the way in, deep from the side, and high from its sill.
struct SInside
{
	float64		fAlong;
	float64		fAlongTo;
	float64		fDeep;
	float64		fDeepTo;
	float64		fHigh;
	float64		fHighTo;
	SPaint		sColour;
	bool		bLit;
};


#define DOOR_INSIDES	10


struct SVehicleDoor
{
	uint8		uiKind;
	EDoorWay	eWay;
	SDoorPoint	aasEdges[DOOR_VIEWS][DOOR_POINTS];		//Of what opens, in a box of VEHICLE_BOX_WIDTH by VEHICLE_BOX_HEIGHT, from behind and from in front.
	SDoorPoint	asSills[DOOR_VIEWS];					//The lowest of the way in, at the end that's nearer the vehicle's back, or at the left of a pair.
	SDoorPoint	asHinges[DOOR_VIEWS];					//Where a wing's is, at the end that's nearer the vehicle's back, or the middle of a pair.
	float64		afMoved[DOOR_STAGES];					//Fine cells it's slid, or how far round it's turned.
	SDoorPoint	aasWheels[DOOR_VIEWS][DOOR_WHEELS];		//What it slides behind.
	SInside		asInsides[DOOR_INSIDES];
};


#define LOOK_STAGES			(DOOR_STAGES + 1)	//Shut too.
#define LOOK_ACROSS			6


//The vehicles as the game has them.
class CParkedPictures
{
protected:
	CPropTable			mcProps;
	CPropPictures		mcPictures;
	CVehiclePictures	mcVehicles;

public:
	void	Init(void);
	void	Kill(void);

	void	Draw(CSheet* pcDest, int32 x, int32 y, uint8 uiKind, uint8 uiColour, int32 iSide);
};


static const SPaint	gsDoorEdge = {9, 12, 14};
static const SPaint	gsWingLining = {108, 94, 72};		//The inside of a wing, that's seen when it's up,
static const SPaint	gsWingRest = {62, 55, 46};			//its armrest,
static const SPaint	gsWingGlass = {38, 52, 60};		//and its window, with the sky behind it.
static const SPaint	gsDoorDark = {13, 16, 19};


static const SVehicleDoor	gasDoors[] =
{
	{VK_Car, DW_Slide,
		{{{82, 71}, {99, 61.5}, {101.5, 71}, {104.5, 76}, {104.5, 87}, {85, 97}, {85, 84}, {82, 82}}, {{49, 65.5}, {65, 74}, {68, 84}, {68, 103.5}, {47, 93}, {47, 80}, {49, 79}, DOOR_NO_POINT}},
		{{85, 96}, {47, 92}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.7, 3.5}, {{{67, 105.5}, DOOR_NO_POINT}, {{31, 86}, DOOR_NO_POINT}},
		{
			{-1, 6, 0, 9, -3, 0, {40, 38, 40}},
			{-.6, .5, .5, 3.1, 0, 3.9, {112, 56, 48}}, {-.6, 2.5, .5, 3.1, 0, 1.5, {112, 56, 48}},
			{-.6, .5, 3.7, 6.3, 0, 3.9, {92, 46, 40}}, {-.6, 2.5, 3.7, 6.3, 0, 1.5, {92, 46, 40}},
			{3.3, 3.5, .8, 1.6, 1.9, 2.3, {104, 206, 200}, true}, {3.4, 5, .2, 6.5, 1.2, 2.7, {48, 50, 52}},
			{-1, 6, 6.8, 9, 0, 9, {30, 38, 40}},
		}},
	{VK_Saloon, DW_Wing,
		{{{75.5, 75.5}, {82, 71.5}, {89, 71.5}, {99, 77}, {99, 86}, {80, 95.5}, {79.5, 86}, DOOR_NO_POINT}, {{46, 69}, {56, 70.5}, {64, 89.5}, {61, 91}, {61, 98.5}, {42, 89}, {42, 81}, DOOR_NO_POINT}},
		{{80, 95.5}, {42, 89}}, {{76, 75}, {47, 68}},
		{52, 84}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-1, 6, 0, 9, -3, 0, {34, 36, 40}},
			{-.8, .3, .5, 3, 0, 3.2, {126, 110, 84}}, {-.8, 2.6, .5, 3, 0, 1, {126, 110, 84}},
			{-.8, .3, 3.6, 6, 0, 3.2, {104, 91, 70}}, {-.8, 2.6, 3.6, 6, 0, 1, {104, 91, 70}},
			{3.1, 3.3, .8, 1.8, 1.3, 1.7, {240, 160, 80}, true}, {3.2, 5, .2, 6, .6, 2, {44, 46, 50}},
			{-1, 6, 6.4, 9, 0, 9, {26, 30, 34}},
		}},
	{VK_Van, DW_Slide,
		{{{75, 68.5}, {95.5, 58}, {97, 60}, {97, 91.5}, {79, 100.5}, {78.5, 94}, {75, 90}, DOOR_NO_POINT}, {{39.5, 58}, {59.5, 69}, {59, 101}, {41, 92}, {40, 88}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{76, 101.5}, {40, 91.5}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.9, 3.9}, {{{59, 108}, {72.5, 101.5}}, {{21.8, 81}, {34.5, 88}}},
		{
			{-3, 9, 0, 9, -3, 0, {54, 62, 68}},
			{-.6, 1.2, 1.6, 3.6, 0, 2.2, {66, 88, 92}}, {2, 3.8, 2.6, 4.6, 0, 1.5, {96, 62, 56}}, {4.4, 6.4, 1.1, 3.4, 0, 1.9, {66, 88, 92}},
			{-3, 9, 5.9, 6.1, 3.6, 3.9, {122, 200, 196}, true}, {-3, 9, 6, 9, 0, 9, {50, 58, 64}},
		}},
	{VK_Van, DW_Part,
		{{{16.5, 67.5}, {42, 79.5}, {42, 108.5}, {16.5, 96.5}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{16.5, 96.5}}, {{28.8, 0}},
		{1.1, 2.3}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{0, 6, 0, 9, -3, 0, {54, 62, 68}},
			{.2, 1.9, 1.2, 3.4, 0, 2.4, {66, 88, 92}}, {.2, 1.5, 3.6, 5.6, 0, 1.5, {96, 62, 56}}, {3.4, 4.8, 2, 4.4, 0, 1.9, {74, 82, 86}},
			{4.95, 5.2, 0, 9, 3.6, 3.9, {122, 200, 196}, true},
			{5.1, 7, 0, 9, 0, 9, {50, 58, 64}}, {-2, 0, 0, 9, 0, 9, {42, 50, 56}},
		}},
	{VK_Truck, DW_Slide,
		{{{104, 53}, {123.5, 43}, {124.5, 66}, {104, 76}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}, {{68, 68.5}, {87, 78}, {87.5, 99.5}, {68, 90}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{104, 76}, {68, 90}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.7, 3.6}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-3, 9, 0, 9, -3, 0, {44, 46, 50}},
			{-0.4, 0.8, 0.5, 2.6, 0, 3.6, {116, 58, 48}}, {-0.4, 2.4, 0.5, 2.6, 0, 1.4, {116, 58, 48}},
			{-0.4, 0.8, 3.6, 5.8, 0, 3.6, {95, 47, 39}}, {-0.4, 2.4, 3.6, 5.8, 0, 1.4, {95, 47, 39}},
			{2.9, 3.1, 0.8, 1.8, 1.5, 1.9, {236, 164, 88}, true}, {3, 6, 0.2, 6, 0.7, 2.2, {50, 54, 58}},
			{-3, 9, 6.2, 9, 0, 9, {34, 40, 44}}, {-3, -0.5, 0, 9, 0, 9, {38, 42, 46}},
		}},
	{VK_Truck, DW_Part,
		{{{12, 53}, {45, 69}, {45, 104.5}, {12, 90}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{12, 90}, DOOR_NO_POINT}, {{29.7, 0}, DOOR_NO_POINT},
		{1.5, 3}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{0, 6.6, 0, 9, -3, 0, {58, 64, 68}},
			{0.3, 2.6, 1, 3.4, 0, 2.6, {108, 66, 54}}, {0.4, 2.2, 3.6, 5.6, 0, 3.4, {64, 90, 96}}, {3.8, 6, 1.8, 4.4, 0, 2.2, {70, 86, 90}},
			{2.8, 3.6, 2, 3, 0, 1, {124, 104, 74}}, {6.5, 9, 0, 9, 0, 9, {56, 62, 64}}, {-2, 0, 0, 9, 0, 9, {46, 52, 54}},
		}},
	{VK_Police, DW_Slide,
		{{{79, 69.5}, {88, 64.5}, {93, 64.5}, {97, 70}, {104, 74}, {104.5, 87}, {81, 98.5}, {81, 84}}, {{46.5, 64}, {60, 69}, {62, 81}, {66.5, 87}, {66, 103}, {43.5, 91.5}, {43.5, 80}, {46, 79}}},
		{{81, 98.5}, {43.5, 91.5}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{2, 4.1}, {{{72.5, 102.5}, {59, 108.5}}, {{34, 87.5}, {21.5, 81.5}}},
		{
			{-3, 9, 0, 9, -3, 0, {40, 42, 48}},
			{-0.4, 0.7, 0.5, 2.9, 0, 3.2, {66, 74, 92}}, {-0.4, 2.7, 0.5, 2.9, 0, 1.2, {66, 74, 92}},
			{-0.4, 0.7, 3.5, 5.9, 0, 3.2, {54, 61, 76}}, {-0.4, 2.7, 3.5, 5.9, 0, 1.2, {54, 61, 76}},
			{3.6, 3.8, 0.8, 1.6, 1.3, 1.7, {104, 206, 200}, true}, {3.7, 3.9, 2.4, 2.8, 1.4, 1.8, {236, 120, 70}, true}, {3.7, 6, 0.2, 6.2, 0.6, 2, {48, 52, 56}},
			{-3, 9, 6.4, 9, 0, 9, {30, 34, 42}},
		}},
	{VK_Ambulance, DW_Slide,
		{{{103, 48}, {109, 46.5}, {119, 59}, {119, 70}, {103, 78}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}, {{65, 66}, {73, 69}, {83, 92}, {83, 99}, {65, 90}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{103, 78}, {65, 90}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.5, 3.1}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-3, 9, 0, 9, -3, 0, {44, 46, 50}},
			{-0.4, 0.8, 0.5, 2.6, 0, 3.6, {62, 104, 108}}, {-0.4, 2.4, 0.5, 2.6, 0, 1.4, {62, 104, 108}},
			{-0.4, 0.8, 3.6, 5.8, 0, 3.6, {50, 85, 88}}, {-0.4, 2.4, 3.6, 5.8, 0, 1.4, {50, 85, 88}},
			{2.9, 3.1, 0.8, 1.8, 1.5, 1.9, {236, 164, 88}, true}, {3, 6, 0.2, 6, 0.7, 2.2, {50, 54, 58}},
			{-3, 9, 6.2, 9, 0, 9, {34, 40, 44}}, {-3, -0.5, 0, 9, 0, 9, {38, 42, 46}},
		}},
	{VK_Ambulance, DW_Part,
		{{{14.5, 54}, {41, 66.5}, {41, 108}, {14.5, 95}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{14.5, 95}, DOOR_NO_POINT}, {{28.5, 0}, DOOR_NO_POINT},
		{1.2, 2.4}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{0, 5.3, 0, 9, -3, 0, {112, 120, 120}},
			{1.4, 3.6, 0.6, 7, 1.6, 2.2, {196, 204, 200}}, {1.4, 3.6, 2.4, 7, 2.2, 2.5, {168, 58, 52}}, {1.6, 3.4, 0.8, 7, 1.2, 1.6, {70, 78, 82}},
			{0, 1, 2, 9, 0, 2.6, {120, 150, 152}}, {4.4, 5.3, 1.4, 9, 0, 3, {120, 150, 152}},
			{0, 5.3, 3.2, 3.8, 5.2, 5.5, {232, 244, 236}, true}, {5.3, 9, 0, 9, 0, 9, {150, 158, 154}}, {-2, 0, 0, 9, 0, 9, {120, 128, 126}},
		}},
	{VK_RubbishTruck, DW_Slide,
		{{{105, 50}, {123.5, 41}, {124, 65}, {105, 74.5}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}, {{67.5, 66}, {87, 76}, {87, 98.5}, {67.5, 89}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{105, 74.5}, {67.5, 89}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.7, 3.5}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-3, 9, 0, 9, -3, 0, {44, 46, 50}},
			{-0.4, 0.8, 0.5, 2.6, 0, 3.6, {96, 82, 60}}, {-0.4, 2.4, 0.5, 2.6, 0, 1.4, {96, 82, 60}},
			{-0.4, 0.8, 3.6, 5.8, 0, 3.6, {78, 67, 49}}, {-0.4, 2.4, 3.6, 5.8, 0, 1.4, {78, 67, 49}},
			{2.9, 3.1, 0.8, 1.8, 1.5, 1.9, {236, 164, 88}, true}, {3, 6, 0.2, 6, 0.7, 2.2, {50, 54, 58}},
			{-3, 9, 6.2, 9, 0, 9, {34, 40, 44}}, {-3, -0.5, 0, 9, 0, 9, {38, 42, 46}},
		}},
};


//////////////////////////////////////////////////////////////////////////
//
// The list ends at a point that's nowhere, or when it's full.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInEdges(const SDoorPoint* asEdges, float64 x, float64 y)
{
	const SDoorPoint*	psA;
	const SDoorPoint*	psB;
	int32				iPoints;
	int32				i;
	bool				bIn;

	for (iPoints = 0; (iPoints < DOOR_POINTS) && (asEdges[iPoints].x != 0); iPoints++);
	bIn = false;
	for (i = 0; i < iPoints; i++)
	{
		psA = &asEdges[i];
		psB = &asEdges[(i + 1) % iPoints];
		if (((psA->y > y) != (psB->y > y)) && (x < (psB->x - psA->x) * (y - psA->y) / (psB->y - psA->y) + psA->x))
		{
			bIn = !bIn;
		}
	}
	return bIn;
}


//////////////////////////////////////////////////////////////////////////
//
// What's seen through a door that's open, on the pixel's line of sight.  iView is 0 from behind and 1 from in front.
//
//////////////////////////////////////////////////////////////////////////
static SPaint LookInside(const SVehicleDoor* psDoor, int32 iView, float64 x, float64 y)
{
	const SInside*	psInside;
	float64			fAlong;
	float64			fDeep;
	float64			fHigh;
	float64			fSlope;
	float64			fLight;
	int32			i;

	//From behind, the side goes up to the right, and from in front it goes down.  The back goes down.
	fSlope = ((iView == 1) || (psDoor->eWay == DW_Part)) ? DOOR_DOWN : -DOOR_DOWN;
	fAlong = (x - psDoor->asSills[iView].x) / DOOR_ALONG;
	fHigh = (psDoor->asSills[iView].y + fAlong * fSlope - y) / DOOR_HIGH;
	for (fDeep = 0; fDeep < DOOR_DEEPEST; fDeep += DOOR_STEP)
	{
		for (i = 0; i < DOOR_INSIDES; i++)
		{
			psInside = &psDoor->asInsides[i];
			if ((fAlong >= psInside->fAlong) && (fAlong < psInside->fAlongTo) && (fDeep >= psInside->fDeep) && (fDeep < psInside->fDeepTo) && (fHigh >= psInside->fHigh) && (fHigh < psInside->fHighTo))
			{
				if (psInside->bLit)
				{
					return psInside->sColour;
				}

				//Its top is the lightest, then what faces the way in.
				fLight = (psInside->fHighTo - fHigh < DOOR_STEP * 1.5) ? 1 : ((fDeep - psInside->fDeep < DOOR_STEP * 1.5) ? .72 : .5);
				if ((psInside->fHighTo <= 0) && (fmod(fDeep, DOOR_RIB) < DOOR_RIB / 4))
				{
					fLight = .8;
				}
				fLight *= 1 - fDeep * .075;
				return Truncate(psInside->sColour.r * fLight, psInside->sColour.g * fLight, psInside->sColour.b * fLight);
			}
		}
		fAlong += (fSlope < 0) ? DOOR_STEP : -DOOR_STEP;
		fHigh -= DOOR_STEP * DOOR_DEEPER;
	}
	return gsDoorDark;
}


//////////////////////////////////////////////////////////////////////////
//
// Where on a shut wing what's at that pixel was, or nowhere.  Its window and what's below that are each flat, and the nearer is the
// one that's farther out.  Open, they're drawn as one flat panel, or the window's inside would be seen beside the door's outside.
// *pfLining is how far down the inside of the door it is, from below the window at 0 to 1, or less than 0 on the window's inside.
// It's left as it was on the outside.
//
//////////////////////////////////////////////////////////////////////////
static SDoorPoint FindOnWing(const SVehicleDoor* psDoor, int32 iView, int32 iStage, float64 x, float64 y, float64* pfLining)
{
	static const float64	aafParts[2][4] = {{0, 0, WING_WINDOW_OUT, WING_WINDOW_DOWN}, {WING_WINDOW_OUT, WING_WINDOW_DOWN, 0, WING_DOOR_DOWN}};
	static const float64	aafFlat[2][4] = {{0, 0, WING_WINDOW_OUT * WING_WINDOW, (WING_WINDOW_DOWN + WING_DOOR_DOWN) * WING_WINDOW},
											 {WING_WINDOW_OUT * WING_WINDOW, (WING_WINDOW_DOWN + WING_DOOR_DOWN) * WING_WINDOW, WING_WINDOW_OUT * (1 - WING_WINDOW), (WING_WINDOW_DOWN + WING_DOOR_DOWN) * (1 - WING_WINDOW)}};
	const float64*			afPart;
	const float64*			afTurned;
	SDoorPoint				sBest;
	SDoorPoint				sPoint;
	float64					fSlope;
	float64					fOutX;
	float64					fCos;
	float64					fSin;
	float64					fFromX;
	float64					fFromY;
	float64					fToX;
	float64					fToY;
	float64					fPart;
	float64					fAlong;
	float64					fOut;
	float64					fDown;
	float64					fFarthest;
	int32					i;

	fSlope = (iView == 1) ? DOOR_DOWN : -DOOR_DOWN;
	fOutX = (iView == 1) ? -DOOR_ALONG : DOOR_ALONG;
	fCos = cos(psDoor->afMoved[iStage] * ONCE_ROUND / 360);
	fSin = sin(psDoor->afMoved[iStage] * ONCE_ROUND / 360);
	x -= psDoor->asHinges[iView].x;
	y -= psDoor->asHinges[iView].y;
	sBest.x = 0;
	sBest.y = 0;
	fFarthest = -1;
	for (i = 0; i < 2; i++)
	{
		//Where the part starts and how far it goes, on the screen, now that it's turned.
		afPart = aafParts[i];
		afTurned = (iStage == DOOR_STAGES - 1) ? aafFlat[i] : afPart;
		fOut = afTurned[0] * fCos + afTurned[1] * fSin;
		fDown = afTurned[1] * fCos - afTurned[0] * fSin;
		fFromX = fOut * fOutX;
		fFromY = fOut * DOOR_DOWN + fDown * DOOR_HIGH;
		fToX = (afTurned[2] * fCos + afTurned[3] * fSin) * fOutX;
		fToY = (afTurned[2] * fCos + afTurned[3] * fSin) * DOOR_DOWN + (afTurned[3] * fCos - afTurned[2] * fSin) * DOOR_HIGH;
		fPart = ((x - fFromX) * fSlope - (y - fFromY) * DOOR_ALONG) / (fToX * fSlope - fToY * DOOR_ALONG);
		fAlong = (x - fFromX - fPart * fToX) / DOOR_ALONG;
		if ((fPart < 0) || (fPart > 1))
		{
			continue;
		}
		fOut = afPart[0] + fPart * afPart[2];
		fDown = afPart[1] + fPart * afPart[3];
		sPoint.x = psDoor->asHinges[iView].x + fAlong * DOOR_ALONG + fOut * fOutX;
		sPoint.y = psDoor->asHinges[iView].y + fAlong * fSlope + fOut * DOOR_DOWN + fDown * DOOR_HIGH;
		if (IsInEdges(psDoor->aasEdges[iView], floor(sPoint.x + .5), floor(sPoint.y + .5)) && (fOut * fCos + fDown * fSin > fFarthest))
		{
			fFarthest = fOut * fCos + fDown * fSin;
			sBest = sPoint;
			if ((fToX * fSlope - fToY * DOOR_ALONG) * fSlope * fOutX < 0)
			{
				*pfLining = (i == 0) ? -1 : fPart;
			}
		}
	}
	return sBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Where on the shut door what's at that pixel was, or nowhere.
//
//////////////////////////////////////////////////////////////////////////
static SDoorPoint FindShut(const SVehicleDoor* psDoor, int32 iView, int32 iStage, float64 x, float64 y, float64* pfLining)
{
	SDoorPoint	sPoint;
	float64		fMoved;

	if (psDoor->eWay == DW_Wing)
	{
		return FindOnWing(psDoor, iView, iStage, x, y, pfLining);
	}
	fMoved = psDoor->afMoved[iStage];
	if (psDoor->eWay == DW_Part)
	{
		fMoved = (x < psDoor->asHinges[0].x) ? fMoved : -fMoved;
		sPoint.x = x + fMoved * DOOR_ALONG;
		sPoint.y = y + fMoved * DOOR_DOWN;
		if ((x < psDoor->asHinges[0].x) != (sPoint.x < psDoor->asHinges[0].x))
		{
			sPoint.x = 0;
		}
		return sPoint;
	}
	sPoint.x = x - ((iView == 1) ? -DOOR_OUT_X : DOOR_OUT_X) + fMoved * DOOR_ALONG;
	sPoint.y = y - DOOR_OUT_Y + fMoved * ((iView == 1) ? DOOR_DOWN : -DOOR_DOWN);
	return sPoint;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBehindWheel(const SDoorPoint* asWheels, float64 x, float64 y)
{
	float64		fX;
	float64		fY;
	int32		i;

	for (i = 0; (i < DOOR_WHEELS) && (asWheels[i].x != 0); i++)
	{
		fX = (x - asWheels[i].x) / DOOR_WHEEL_WIDE;
		fY = (y - asWheels[i].y) / DOOR_WHEEL_HIGH;
		if (fX * fX + fY * fY < 1)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A wing's pixel as it is from inside, if that's how it's seen.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintWing(const SDoorPoint* asEdges, SDoorPoint sShut, float64 fLining, const SPaint& sOutside)
{
	if (fLining == WING_OUTSIDE)
	{
		return sOutside;
	}
	if (fLining < 0)
	{
		return (GetLuminance(sOutside) < WING_GLASS) ? gsWingGlass : sOutside;
	}
	if (!IsInEdges(asEdges, sShut.x - WING_RIM, sShut.y) || !IsInEdges(asEdges, sShut.x + WING_RIM, sShut.y) || !IsInEdges(asEdges, sShut.x, sShut.y + WING_RIM + 1))
	{
		return sOutside;
	}
	return ((fLining > WING_REST) && (fLining < WING_REST_TO)) ? gsWingRest : gsWingLining;
}


//////////////////////////////////////////////////////////////////////////
//
// The door itself, wherever it's got to.
//
//////////////////////////////////////////////////////////////////////////
static void DrawMovedDoor(CSheet* pcDest, CSheet* pcShut, const SVehicleDoor* psDoor, int32 iView, bool bMirror, int32 iStage)
{
	SDoorPoint	sShut;
	SPaint		sPaint;
	int32		iFrom;
	int32		x;
	int32		y;
	float64		fLining;

	for (y = 0; y < VEHICLE_BOX_HEIGHT; y++)
	{
		for (x = 0; x < VEHICLE_BOX_WIDTH; x++)
		{
			fLining = WING_OUTSIDE;
			sShut = FindShut(psDoor, iView, iStage, x, y, &fLining);
			sShut.x = floor(sShut.x + .5);
			sShut.y = floor(sShut.y + .5);
			if ((sShut.x == 0) || !IsInEdges(psDoor->aasEdges[iView], sShut.x, sShut.y))
			{
				continue;
			}
			iFrom = bMirror ? (VEHICLE_BOX_WIDTH - 1 - (int32)sShut.x) : (int32)sShut.x;
			sPaint = pcShut->IsClear(iFrom, (int32)sShut.y) ? gsDoorEdge : pcShut->GetPaint(iFrom, (int32)sShut.y);
			if ((psDoor->eWay == DW_Wing) && (iStage == DOOR_STAGES - 1) && (GetLuminance(sPaint) >= WING_GLASS))
			{
				sPaint = Truncate(Lesser((int32)(sPaint.r * WING_LIGHT), 255), Lesser((int32)(sPaint.g * WING_LIGHT), 255), Lesser((int32)(sPaint.b * WING_LIGHT), 255));
			}
			pcDest->SetPaint(x, y, PaintWing(psDoor->aasEdges[iView], sShut, fLining, sPaint));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBeside(CSheet* pcSheet, int32 x, int32 y)
{
	return ((x > 0) && !pcSheet->IsClear(x - 1, y)) || ((x < pcSheet->GetWidth() - 1) && !pcSheet->IsClear(x + 1, y)) ||
		((y > 0) && !pcSheet->IsClear(x, y - 1)) || ((y < pcSheet->GetHeight() - 1) && !pcSheet->IsClear(x, y + 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Only what the open door changes, in a box of its own: what's seen inside, and the door over that with a dark line round it.  pcShut
// has the vehicle in the same place.
//
//////////////////////////////////////////////////////////////////////////
static void DrawDoor(CSheet* pcDest, CSheet* pcShut, const SVehicleDoor* psDoor, int32 iView, bool bMirror, int32 iStage)
{
	CSheet	cMoved;
	int32	iTo;
	int32	x;
	int32	y;
	bool	bWayIn;

	cMoved.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
	DrawMovedDoor(&cMoved, pcShut, psDoor, iView, bMirror, iStage);
	for (y = 0; y < VEHICLE_BOX_HEIGHT; y++)
	{
		for (x = 0; x < VEHICLE_BOX_WIDTH; x++)
		{
			iTo = bMirror ? (VEHICLE_BOX_WIDTH - 1 - x) : x;
			bWayIn = IsInEdges(psDoor->aasEdges[iView], x, y);
			if (bWayIn)
			{
				pcDest->SetPaint(iTo, y, LookInside(psDoor, iView, x, y));
			}
			if ((!bWayIn && (psDoor->eWay == DW_Part)) || IsBehindWheel(psDoor->aasWheels[iView], x, y))
			{
				continue;
			}
			if (!cMoved.IsClear(x, y))
			{
				pcDest->SetPaint(iTo, y, cMoved.GetPaint(x, y));
			}
			else if (IsBeside(&cMoved, x, y))
			{
				pcDest->SetPaint(iTo, y, gsDoorEdge);
			}
		}
	}
	cMoved.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One stage of a door that's seen from that side.  Nothing, if it isn't, or if it's shut.
//
//////////////////////////////////////////////////////////////////////////
static void DrawStage(CSheet* pcDest, CSheet* pcShut, const SVehicleDoor* psDoor, int32 iSide, int32 iStage)
{
	int32	iView;

	iView = ((iSide == CS_East) || (iSide == CS_South)) ? 1 : 0;
	if ((iStage >= 0) && (psDoor->aasEdges[iView][0].x != 0))
	{
		DrawDoor(pcDest, pcShut, psDoor, iView, iSide >= CS_South, iStage);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CParkedPictures::Init(void)
{
	mcProps.Init();
	mcPictures.Init(&mcProps, "Pictures");
	mcVehicles.Init(&mcProps, &mcPictures, "Pictures");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CParkedPictures::Kill(void)
{
	mcVehicles.Kill();
	mcPictures.Kill();
	mcProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a box of the sheet, with its middle where it is in all of them.
//
//////////////////////////////////////////////////////////////////////////
void CParkedPictures::Draw(CSheet* pcDest, int32 x, int32 y, uint8 uiKind, uint8 uiColour, int32 iSide)
{
	SVehiclePicture*	psPicture;

	psPicture = mcVehicles.Get(uiKind, uiColour, (uint8)(iSide * VEHICLE_HEADINGS_A_SIDE));
	pcDest->Draw(&psPicture->cColours, x + VEHICLE_BOX_X + psPicture->sCorner.x, y + VEHICLE_BOX_Y + psPicture->sCorner.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Two rows for each door: shut, half open and open, from each of the four sides.  A number after the file's name is which of the
// vehicle's colours they're in.
//
//////////////////////////////////////////////////////////////////////////
static bool LookAtDoors(int iArguments, char** aszArguments)
{
	CParkedPictures		cParked;
	CSheet				cSheet;
	CSheet				cShut;
	CSheet				cDoor;
	const SVehicleDoor*	psDoor;
	uint8				uiColour;
	bool				bResult;
	int32				iDoor;
	int32				i;
	int32				x;
	int32				y;

	uiColour = (iArguments > 1) ? (uint8)(atoi(aszArguments[1]) % VEHICLE_COLOURS) : 0;
	cParked.Init();
	cSheet.Init(LOOK_ACROSS * VEHICLE_BOX_WIDTH, (int32)NUM_ROWS(gasDoors) * CS_Max * LOOK_STAGES / LOOK_ACROSS * VEHICLE_BOX_HEIGHT);
	for (iDoor = 0; iDoor < (int32)NUM_ROWS(gasDoors); iDoor++)
	{
		psDoor = &gasDoors[iDoor];
		for (i = 0; i < CS_Max * LOOK_STAGES; i++)
		{
			x = i % LOOK_ACROSS * VEHICLE_BOX_WIDTH;
			y = (iDoor * CS_Max * LOOK_STAGES + i) / LOOK_ACROSS * VEHICLE_BOX_HEIGHT;
			cShut.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
			cDoor.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
			cParked.Draw(&cShut, 0, 0, psDoor->uiKind, 0, i / LOOK_STAGES);
			DrawStage(&cDoor, &cShut, psDoor, i / LOOK_STAGES, i % LOOK_STAGES - 1);
			ColourVehicle(&cDoor, psDoor->uiKind, uiColour);
			cParked.Draw(&cSheet, x, y, psDoor->uiKind, uiColour, i / LOOK_STAGES);
			cSheet.Draw(&cDoor, x, y);
			cDoor.Kill();
			cShut.Kill();
		}
	}
	bResult = cSheet.SaveChanged(aszArguments[0]);
	cSheet.Kill();
	cParked.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The doors of one vehicle, which are one after another.  The four ways it parks are across, from north, and there's a row for each
// stage of its side's door and then of its back's.  Only what a door changes is on it, to be drawn over the vehicle.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawDoorSheet(CParkedPictures* pcParked, const SVehicleDoor* asDoors, int32 iDoors)
{
	CSheet		cSheet;
	CSheet		cShut;
	CSheet		cDoor;
	CChars		szFileName;
	int32		iRow;
	int32		iSide;
	bool		bResult;

	cSheet.Init(CS_Max * VEHICLE_BOX_WIDTH, iDoors * DOOR_STAGES * VEHICLE_BOX_HEIGHT);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		cShut.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
		pcParked->Draw(&cShut, 0, 0, asDoors[0].uiKind, 0, iSide);
		for (iRow = 0; iRow < iDoors * DOOR_STAGES; iRow++)
		{
			cDoor.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
			DrawStage(&cDoor, &cShut, &asDoors[iRow / DOOR_STAGES], iSide, iRow % DOOR_STAGES);
			cSheet.Draw(&cDoor, iSide * VEHICLE_BOX_WIDTH, iRow * VEHICLE_BOX_HEIGHT);
			cDoor.Kill();
		}
		cShut.Kill();
	}
	szFileName.Init(PICTURES_FOLDER "Vehicles/");
	szFileName.Append(gasVehicleKinds[asDoors[0].uiKind].szName);
	szFileName.Append(" doors.png");
	bResult = cSheet.SaveChanged(szFileName.Text());
	szFileName.Kill();
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawDoorSheets(int iArguments, char** aszArguments)
{
	CParkedPictures		cParked;
	int32				iDoor;
	int32				iDoors;
	bool				bResult;

	bResult = true;
	cParked.Init();
	for (iDoor = 0; bResult && (iDoor < (int32)NUM_ROWS(gasDoors)); iDoor += iDoors)
	{
		iDoors = 1;
		while ((iDoor + iDoors < (int32)NUM_ROWS(gasDoors)) && (gasDoors[iDoor + iDoors].uiKind == gasDoors[iDoor].uiKind))
		{
			iDoors++;
		}
		bResult = DrawDoorSheet(&cParked, &gasDoors[iDoor], iDoors);
	}
	cParked.Kill();
	return bResult;
}


static const SCommand	gasVehicleCommands[] =
{
	{"doors",	0,	DrawDoorSheets,	"",						"the sheets of their doors, half open and open, that are drawn over them"},
	{"look",	1,	LookAtDoors,	"<out.png> [colour]",	"each door shut, half open and open"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunVehicleCommand(int iArguments, char** aszArguments) { return RunCommand(gasVehicleCommands, sizeof(gasVehicleCommands) / sizeof(SCommand), "vehicles ", iArguments, aszArguments); }

