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
#include <stdio.h>
#include "BaseLib/IntegerHelper.h"
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/VehiclePictures.h"
#include "CarInsides.h"
#include "Model.h"
#include "PythonMath.h"
#include "Sheet.h"
#include "CarrierSheets.h"


#define VIEW_BACK		1.2			//Fine cells east, and as many south, that the eye's further off for each one it's higher.
#define GLASS_BAND		.45			//Fine cells over and under the windows that the painted ones' light may have got to.
#define STREAK_WIDE		2.0			//A pane that's as wide as this has the street's light on it.
#define RIM_FAR			.4			//The most fine cells along a vehicle that a pixel of a pane's edge is, on a face that's seen from nearly along it.
#define FLOOR_HIGH		.5
#define TRAIN_FLOOR		1.8
#define TRAIN_LENGTH_LONG	16.0
#define PANE_LOW		6.2			//The train's.
#define PANE_HIGH		9.8
#define WALL_THICK		.3
#define SEAT_HALF		1.05		//Half as wide as a seat, and as deep.
#define SEAT_THICK		.5
#define SOFT_FURTHER	2.0			//Fine cells that a cushion or a floor counts as further off than it is, so that nobody sinks into it.
#define WINDOW_LOW		5.0
#define WINDOW_HIGH		8.3


enum EShellFace
{
	SF_Right,
	SF_Left,
	SF_Front,
	SF_Back,
	SF_Roof,
	SF_None,
};


//A pane of a painted vehicle, in fine cells from its middle on the road: along it for its sides, and across it, to its right, for its ends.
struct SShellGlass
{
	EShellFace	eFace;
	float64		fFrom;
	float64		fTo;
	float64		fLow;
	float64		fHigh;
};


//A pair of doors in one of its sides, that part.
struct SShellDoor
{
	EShellFace	eFace;
	float64		fFrom;
	float64		fTo;
	float64		fLow;
	float64		fHigh;
};


//The box that a painted vehicle is as big as.
struct SCarrierShell
{
	uint8				uiKind;
	float64				fBack;		//Less than 0.
	float64				fFront;
	float64				fHalfWide;
	float64				fHigh;
	float64				fFloor;
	float64				fOnBack;	//How much further than that its inside goes on, into what's joined to it,
	float64				fOnFront;	//at either end.
	const SShellGlass*	asGlass;
	int32				iGlass;
	const SShellDoor*	asDoors;
	int32				iDoors;
	void				(*Furnish)(CSolids* pcInside, const SCarrierShell* psShell);	//What's in it beside its seats.
};


//Where on a shell a pixel is.
struct SShellPlace
{
	EShellFace	eFace;
	float64		fAlong;		//As SShellGlass has it.
	float64		z;
};


static const SPaint	gsFrame = {24, 36, 37, false};
static const SPaint	gsRimDark = {15, 24, 26, false};		//The edge of a pane where it faces away from the light,
static const SPaint	gsRimLight = {126, 162, 154, false};	//and where it faces it.
static const SPaint	gsLeaf = {28, 38, 46, false};			//A door that's folded back.
static const SPaint	gsStreak = {122, 150, 150, false};
static const SPaint	gsNight = {30, 40, 50, false};
static const SPaint	gsFloor = {172, 124, 74, false};
static const SPaint	gsFloorLine = {134, 95, 58, false};
static const SPaint	gsPanel = {214, 158, 92, false};
static const SPaint	gsLamp = {250, 206, 130, false};
static const SPaint	gsSeat = {70, 122, 120, false};
static const SPaint	gsSeatEdge = {46, 84, 86, false};
static const SPaint	gsPole = {226, 178, 74, false};
static const SPaint	gsDash = {52, 50, 50, false};


//The bus's, as it's painted.  Each of the two doors has a pane in either leaf.
static const SShellGlass	gasBusGlass[] =
{
	{SF_Right,	-11.5,	-8.75,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Right,	-8.4,	-5.85,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Right,	-5.45,	-2.75,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Right,	-2.35,	.2,		WINDOW_LOW,	WINDOW_HIGH},
	{SF_Right,	.6,		3.2,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Right,	3.6,	6.2,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Right,	6.6,	9.2,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Right,	9.6,	11.2,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Left,	-10.7,	-8.75,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Left,	-8.3,	-5.75,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Left,	-5.35,	-4.35,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Left,	-3.9,	-3.2,	4.3,		8.1},
	{SF_Left,	-2.9,	-2.2,	4.3,		8.1},
	{SF_Left,	-1.8,	.25,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Left,	.7,		3.15,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Left,	3.5,	4.1,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Left,	4.65,	5.35,	4.3,		8.1},
	{SF_Left,	5.65,	6.35,	4.3,		8.1},
	{SF_Left,	6.9,	9.2,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Left,	9.55,	10.7,	WINDOW_LOW,	WINDOW_HIGH},
	{SF_Front,	-3.3,	-.15,	4.3,		8.4},
	{SF_Front,	.15,	3.2,	4.3,		8.4},
	{SF_Back,	-3.5,	3.5,	5.8,		WINDOW_HIGH},
};


static const SShellDoor	gasBusDoors[] =
{
	{SF_Left,	-4.25,	-2,		1.2,	8.4},
	{SF_Left,	4.2,	6.45,	1.2,	8.4},
};


//How much of its half of the way in each leaf still has across it when they're half open, and wide.
static const float64	gafLeafWide[CARRIER_DOOR_STAGES] = {.5, .16};


//////////////////////////////////////////////////////////////////////////
//
// What the driver has round them, poles to hold by the doors and along the aisle, and a step at the back.
//
//////////////////////////////////////////////////////////////////////////
static void FurnishBus(CSolids* pcInside, const SCarrierShell* psShell)
{
	const float64	afPoles[][2] = {{7, -1.2}, {4.2, -1.2}, {-1.8, -1.2}, {-4.4, -1.2}, {1.9, 1.2}, {-7.6, 1.2}};
	size			ui;

	pcInside->Box(10.6, -3.7, FLOOR_HIGH, 11.7, 3.7, 3.6, gsDash);
	pcInside->Box(10.3, 1.3, 3, 10.6, 2.7, 4, gsDash);
	pcInside->Box(10.59, 1.6, 2.8, 10.62, 2.4, 3.2, gsLamp)->Keep();
	pcInside->Box(8, .7, FLOOR_HIGH, 8.15, 3.7, 4.2, gsSeatEdge);
	pcInside->Box(-11.7, -3.7, FLOOR_HIGH, -11, 3.7, 3.6, gsPanel);
	for (ui = 0; ui < NUM_ROWS(afPoles); ui++)
	{
		pcInside->Cylinder(2, afPoles[ui][0], afPoles[ui][1], .13, FLOOR_HIGH, 9, gsPole)->Keep();
	}
}


//As it's modelled (Train.cpp): each length has a door in either side with a pane in both of its leaves, and two windows.
#define TRAIN_SIDE_GLASS(FACE)	\
	{FACE,	-5.8,	-4.3,	PANE_LOW,	PANE_HIGH},	\
	{FACE,	-3.5,	-2,		PANE_LOW,	PANE_HIGH}

#define TRAIN_WINDOWS(FACE)	\
	{FACE,	0,		3.2,	PANE_LOW,	PANE_HIGH},	\
	{FACE,	4.2,	7.4,	PANE_LOW,	PANE_HIGH}

#define TRAIN_END_GLASS(FACE)	\
	{FACE,	-4.9,	-1.9,	6.1,	10},	\
	{FACE,	-1.5,	1.5,	6.1,	10},	\
	{FACE,	1.9,	4.9,	6.1,	10}


static const SShellGlass	gasTrainGlass[] =
{
	TRAIN_SIDE_GLASS(SF_Right),
	TRAIN_WINDOWS(SF_Right),
	TRAIN_SIDE_GLASS(SF_Left),
	TRAIN_WINDOWS(SF_Left),
};


//The cab has a small window of its own.
static const SShellGlass	gasTrainFrontGlass[] =
{
	TRAIN_SIDE_GLASS(SF_Right),
	{SF_Right,	3,	6,	PANE_LOW,	PANE_HIGH},
	TRAIN_SIDE_GLASS(SF_Left),
	{SF_Left,	3,	6,	PANE_LOW,	PANE_HIGH},
	TRAIN_END_GLASS(SF_Front),
};


static const SShellGlass	gasTrainBackGlass[] =
{
	TRAIN_SIDE_GLASS(SF_Right),
	TRAIN_WINDOWS(SF_Right),
	TRAIN_SIDE_GLASS(SF_Left),
	TRAIN_WINDOWS(SF_Left),
	TRAIN_END_GLASS(SF_Back),
};


//Platforms are at its left.
static const SShellDoor	gasTrainDoors[] =
{
	{SF_Left,	-6.4,	-1.4,	1.8,	11.2},
};


//////////////////////////////////////////////////////////////////////////
//
// Poles by each door and between the windows, along all of it, and what the driver has in front of them with a wall behind.
//
//////////////////////////////////////////////////////////////////////////
static void FurnishTrain(CSolids* pcInside, const SCarrierShell* psShell)
{
	const float64	afPoles[][2] = {{-7.2, -2.4}, {-7.2, 2.4}, {-.7, -2.4}, {-.7, 2.4}, {3.7, 0}};
	float64			fLength;
	size			ui;

	for (fLength = -TRAIN_LENGTH_LONG; fLength <= TRAIN_LENGTH_LONG; fLength += TRAIN_LENGTH_LONG)
	{
		for (ui = 0; ui < NUM_ROWS(afPoles); ui++)
		{
			if ((fLength + afPoles[ui][0] > psShell->fBack - psShell->fOnBack) && (fLength + afPoles[ui][0] < ((psShell->uiKind == VK_TrainFront) ? 0 : psShell->fFront + psShell->fOnFront)))
			{
				pcInside->Cylinder(2, fLength + afPoles[ui][0], afPoles[ui][1], .13, psShell->fFloor, 11, gsPole)->Keep();
			}
		}
	}
	if (psShell->uiKind == VK_TrainFront)
	{
		pcInside->Box(6.2, -5.6, psShell->fFloor, 7.5, 5.6, 5.4, gsDash);
		pcInside->Box(6.19, 1.4, 4.3, 6.22, 3.4, 4.9, gsLamp)->Keep();
		pcInside->Box(.2, -5.7, psShell->fFloor, .5, 5.7, 11, gsPanel);
	}
}


static const SCarrierShell	gasShells[] =
{
	//Kind.				Back.	Front.	Wide.	High.	Floor.			On.								Glass.												Doors.
	{VK_Bus,			-12,	12,		4,		13,		FLOOR_HIGH,		0,					0,			gasBusGlass,		NUM_ROWS(gasBusGlass),			gasBusDoors,	NUM_ROWS(gasBusDoors),		FurnishBus},
	{VK_TrainFront,		-8,		7.6,	6,		14.4,	TRAIN_FLOOR,	TRAIN_LENGTH_LONG,	0,			gasTrainFrontGlass,	NUM_ROWS(gasTrainFrontGlass),	gasTrainDoors,	NUM_ROWS(gasTrainDoors),	FurnishTrain},
	{VK_TrainMiddle,	-8,		8,		6,		14.4,	TRAIN_FLOOR,	TRAIN_LENGTH_LONG,	TRAIN_LENGTH_LONG,	gasTrainGlass,	NUM_ROWS(gasTrainGlass),	gasTrainDoors,	NUM_ROWS(gasTrainDoors),	FurnishTrain},
	{VK_TrainEnd,		-8,		8,		6,		14.4,	TRAIN_FLOOR,	0,					TRAIN_LENGTH_LONG,	gasTrainGlass,	NUM_ROWS(gasTrainGlass),	gasTrainDoors,	NUM_ROWS(gasTrainDoors),	FurnishTrain},
	{VK_TrainStart,		-8,		8,		6,		14.4,	TRAIN_FLOOR,	TRAIN_LENGTH_LONG,	0,			gasTrainGlass,		NUM_ROWS(gasTrainGlass),		gasTrainDoors,	NUM_ROWS(gasTrainDoors),	FurnishTrain},
	{VK_TrainBack,		-7.6,	8,		6,		14.4,	TRAIN_FLOOR,	0,					TRAIN_LENGTH_LONG,	gasTrainBackGlass,	NUM_ROWS(gasTrainBackGlass),	gasTrainDoors,	NUM_ROWS(gasTrainDoors),	FurnishTrain},
};


//////////////////////////////////////////////////////////////////////////
//
// The way through a pixel of a sheet's box to the eye, from the road up, for a vehicle of a heading.
//
//////////////////////////////////////////////////////////////////////////
void FindCarrierLine(int32 x, int32 y, uint8 uiHeading, SCarrierLine* psLine)
{
	float64	fForwardX;
	float64	fForwardY;
	float64	fAcross;
	float64	fDown;
	float64	fEast;
	float64	fSouth;

	fForwardX = sin(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fForwardY = -cos(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fAcross = (x - VEHICLE_WHOLE_BOX_X + .5) / 5;
	fDown = (y - VEHICLE_WHOLE_BOX_Y + .5) / 2.5;
	fEast = (fDown + fAcross) / 2;
	fSouth = (fDown - fAcross) / 2;
	psLine->o.Init(fEast * fForwardX + fSouth * fForwardY, fSouth * fForwardX - fEast * fForwardY, 0);
	psLine->d.Init(VIEW_BACK * (fForwardX + fForwardY), VIEW_BACK * (fForwardX - fForwardY), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// How light it is that way up in the city, from how it faces on a vehicle.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetTurnedBrightness(const SFloat64Vec3& n, uint8 uiHeading)
{
	float64	fForwardX;
	float64	fForwardY;

	fForwardX = sin(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fForwardY = -cos(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	return GetBrightness(SFloat64Vec3(n.x * fForwardX - n.y * fForwardY, n.x * fForwardY + n.y * fForwardX, n.z));
}


//////////////////////////////////////////////////////////////////////////
//
// The outside of the shell that's seen along a line: where the line comes out of it on its way to the eye.
//
//////////////////////////////////////////////////////////////////////////
static SShellPlace FindShellPlace(const SCarrierShell* psShell, const SCarrierLine* psLine)
{
	SShellPlace	sPlace;
	float64		fAlongOut;
	float64		fAcrossOut;
	float64		fOut;
	float64		x;
	float64		y;

	fAlongOut = (fabs(psLine->d.x) < .001) ? 1000 : (((psLine->d.x > 0) ? psShell->fFront : psShell->fBack) - psLine->o.x) / psLine->d.x;
	fAcrossOut = (fabs(psLine->d.y) < .001) ? 1000 : (((psLine->d.y > 0) ? psShell->fHalfWide : -psShell->fHalfWide) - psLine->o.y) / psLine->d.y;
	fOut = PyLesser(PyLesser(fAlongOut, fAcrossOut), psShell->fHigh);
	x = psLine->o.x + psLine->d.x * fOut;
	y = psLine->o.y + psLine->d.y * fOut;
	sPlace.z = fOut;
	sPlace.fAlong = (fOut == fAlongOut) ? y : x;
	if ((fOut < 0) || (x > psShell->fFront + .01) || (x < psShell->fBack - .01) || (fabs(y) > psShell->fHalfWide + .01))
	{
		sPlace.eFace = SF_None;
	}
	else if (fOut == fAlongOut)
	{
		sPlace.eFace = (psLine->d.x > 0) ? SF_Front : SF_Back;
	}
	else
	{
		sPlace.eFace = (fOut == fAcrossOut) ? ((psLine->d.y > 0) ? SF_Right : SF_Left) : SF_Roof;
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The pane that's there, or one that's as high if bBeside.  NULL if there's none.
//
//////////////////////////////////////////////////////////////////////////
static const SShellGlass* FindGlass(const SCarrierShell* psShell, const SShellPlace* psPlace, bool bBeside)
{
	const SShellGlass*	psGlass;
	int32				i;

	for (i = 0; i < psShell->iGlass; i++)
	{
		psGlass = &psShell->asGlass[i];
		if (psGlass->eFace != psPlace->eFace)
		{
			continue;
		}
		if (bBeside && (psPlace->z > psGlass->fLow - GLASS_BAND) && (psPlace->z < psGlass->fHigh + GLASS_BAND))
		{
			return psGlass;
		}
		if (!bBeside && (psPlace->z >= psGlass->fLow) && (psPlace->z < psGlass->fHigh) && (psPlace->fAlong >= psGlass->fFrom) && (psPlace->fAlong < psGlass->fTo))
		{
			return psGlass;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of the light is on a pane's edge that slopes that way, along the vehicle, across it and up: from 0 to 1.  It comes from
// over the left of the screen, as it does on everything (GetBrightness).
//
//////////////////////////////////////////////////////////////////////////
static float64 GetRimLight(float64 fAlong, float64 fAcross, float64 fUp, uint8 uiHeading)
{
	float64	fForwardX;
	float64	fForwardY;
	float64	fLeft;

	fForwardX = sin(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fForwardY = -cos(PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS));
	fLeft = (fAlong * fForwardY + fAcross * fForwardX) - (fAlong * fForwardX - fAcross * fForwardY);
	return PyGreater(0.0, PyLesser(1.0, .5 + fLeft * .25 + fUp * .5));
}


//////////////////////////////////////////////////////////////////////////
//
// The panes are set back into the vehicle, so there's an edge a pixel wide round each: its sill's lit, it's dark under its top, and one of
// its sides is lighter than the other.  The sill's seen from over it, so it's a pixel wider, over the bottom of the pane.  False if it isn't
// at an edge.
//
//////////////////////////////////////////////////////////////////////////
static bool PaintRim(const SCarrierShell* psShell, const SShellPlace* psPlace, uint8 uiHeading, SPaint* psPaint)
{
	const SShellGlass*	psGlass;
	float64				fPixelAlong;
	float64				fPixelUp;
	float64				fAngle;
	float64				fLight;
	float64				fSide;
	bool				bEnd;
	int32				i;

	bEnd = (psPlace->eFace == SF_Front) || (psPlace->eFace == SF_Back);
	fAngle = PyRadians(uiHeading * 360.0 / VEHICLE_HEADINGS);
	fPixelAlong = PyLesser(RIM_FAR, .2 / PyGreater(.01, fabs(bEnd ? (cos(fAngle) - sin(fAngle)) : (sin(fAngle) + cos(fAngle)))));
	fPixelUp = 1.0 / FINE_HEIGHT;
	for (i = 0; i < psShell->iGlass; i++)
	{
		psGlass = &psShell->asGlass[i];
		if ((psGlass->eFace != psPlace->eFace) || (psPlace->fAlong < psGlass->fFrom - fPixelAlong) || (psPlace->fAlong >= psGlass->fTo + fPixelAlong) ||
			(psPlace->z < psGlass->fLow - fPixelUp) || (psPlace->z >= psGlass->fHigh + fPixelUp))
		{
			continue;
		}
		if (psPlace->z < psGlass->fLow + fPixelUp)
		{
			fLight = (psPlace->z < psGlass->fLow) ? .55 : GetRimLight(0, 0, 1, uiHeading);
		}
		else if (psPlace->z >= psGlass->fHigh)
		{
			fLight = GetRimLight(0, 0, -1, uiHeading);
		}
		else if ((psPlace->fAlong < psGlass->fFrom) || (psPlace->fAlong >= psGlass->fTo))
		{
			fSide = (psPlace->fAlong < psGlass->fFrom) ? 1 : -1;	//It slopes towards the pane.
			fLight = GetRimLight(bEnd ? 0 : fSide, bEnd ? fSide : 0, 0, uiHeading) * .7;
		}
		else
		{
			return false;
		}
		*psPaint = Truncate(gsRimDark.r + (gsRimLight.r - gsRimDark.r) * fLight, gsRimDark.g + (gsRimLight.g - gsRimDark.g) * fLight, gsRimDark.b + (gsRimLight.b - gsRimDark.b) * fLight);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A door that's open, there: what's left of its two leaves at its sides, and nothing between them.  NULL if there's no door.
//
//////////////////////////////////////////////////////////////////////////
static const SShellDoor* FindDoor(const SCarrierShell* psShell, const SShellPlace* psPlace)
{
	const SShellDoor*	psDoor;
	int32				i;

	for (i = 0; i < psShell->iDoors; i++)
	{
		psDoor = &psShell->asDoors[i];
		if ((psDoor->eFace == psPlace->eFace) && (psPlace->fAlong >= psDoor->fFrom) && (psPlace->fAlong < psDoor->fTo) && (psPlace->z >= psDoor->fLow) && (psPlace->z < psDoor->fHigh))
		{
			return psDoor;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// iStage is from 1, for half open.  Each leaf's edge has the light on it.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintDoor(const SCarrierShell* psShell, const SShellDoor* psDoor, const SShellPlace* psPlace, int32 iStage)
{
	SShellPlace	sShut;
	float64		fHalf;
	float64		fIn;
	float64		fWide;
	bool		bFirst;

	fHalf = (psDoor->fTo - psDoor->fFrom) / 2;
	bFirst = psPlace->fAlong < psDoor->fFrom + fHalf;
	fIn = bFirst ? (psPlace->fAlong - psDoor->fFrom) : (psDoor->fTo - psPlace->fAlong);
	fWide = fHalf * gafLeafWide[iStage - 1];
	if (fIn >= fWide)
	{
		return Open();
	}
	if (fIn >= fWide - .2)
	{
		return Truncate(gsRimLight.r * .6, gsRimLight.g * .6, gsRimLight.b * .6);
	}
	sShut = *psPlace;
	sShut.fAlong = bFirst ? (psDoor->fFrom + fIn / gafLeafWide[iStage - 1]) : (psDoor->fTo - fIn / gafLeafWide[iStage - 1]);
	return ((iStage < CARRIER_DOOR_STAGES) && (FindGlass(psShell, &sShut, false) != NULL)) ? Open() : gsLeaf;
}


//////////////////////////////////////////////////////////////////////////
//
// The street's light on a pane that's wide enough: a line across it.  The rest of it's a hole.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintGlass(const SShellGlass* psGlass, const SShellPlace* psPlace)
{
	float64	fAcross;

	fAcross = psPlace->fAlong - psGlass->fFrom - (psPlace->z - psGlass->fLow) * .45;
	return ((psGlass->fTo - psGlass->fFrom >= STREAK_WIDE) && (fAcross > -.6) && (fAcross < -.4)) ? gsStreak : Open();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's the painted light of a window, or whoever was painted against it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPaintedLight(const SPaint& sPaint) { return (sPaint.r > 60) && (sPaint.r * 5 > sPaint.g * 6); }


//////////////////////////////////////////////////////////////////////////
//
// A wall that's seen from within, with the night at its windows and a lamp along its top.
//
//////////////////////////////////////////////////////////////////////////
static void AddWall(CSolids* pcInside, const SCarrierShell* psShell, EShellFace eFace)
{
	SFloat64Vec3	sLow;
	SFloat64Vec3	sHigh;
	bool			bEnd;

	bEnd = (eFace == SF_Front) || (eFace == SF_Back);
	sLow.Init(psShell->fBack - psShell->fOnBack, -psShell->fHalfWide, 0);
	sHigh.Init(psShell->fFront + psShell->fOnFront, psShell->fHalfWide, psShell->fHigh);
	if ((eFace == SF_Right) || (eFace == SF_Front))
	{
		SetAxis(&sLow, bEnd ? 0 : 1, (bEnd ? sHigh.x : sHigh.y) - WALL_THICK);
	}
	else
	{
		SetAxis(&sHigh, bEnd ? 0 : 1, (bEnd ? sLow.x : sLow.y) + WALL_THICK);
	}
	pcInside->Box(sLow.x, sLow.y, sLow.z, sHigh.x, sHigh.y, sHigh.z, [=](const SFloat64Vec3& p, const SFloat64Vec3& n)
	{
		SShellPlace	sPlace;

		sPlace.eFace = eFace;
		sPlace.fAlong = bEnd ? p.y : p.x;
		sPlace.z = p.z;
		if (FindGlass(psShell, &sPlace, false) != NULL)
		{
			return gsNight;
		}
		return (p.z > psShell->fFloor + 8.3) ? gsLamp : ((PyMod(p.z, 1.6) < .25) ? gsFloorLine : gsPanel);
	});
}


//////////////////////////////////////////////////////////////////////////
//
// Where each place has somebody sitting, with its back behind them.  fLength is how far along the shell its middle is.
//
//////////////////////////////////////////////////////////////////////////
static void AddSeats(CSolids* pcInside, const SCarrier* psCarrier, float64 fFloor, float64 fLength)
{
	const SCarrierPlace*	psPlace;
	SInt32Vec2				sForward;		//The way they face.
	float64					x;
	float64					y;
	float64					fHigh;
	float64					fTop;			//Of its back.
	int32					i;

	for (i = 0; i < psCarrier->uiPlaces; i++)
	{
		psPlace = &psCarrier->asPlaces[i];
		if ((psPlace->uiPose != PO_Sitting) && (psPlace->uiPose != PO_SittingForward))
		{
			continue;
		}
		x = (float64)psPlace->iAlong / WALK_UNITS + fLength;
		y = (float64)psPlace->iAcross / WALK_UNITS;
		fHigh = (float64)psPlace->iHigh / WALK_UNITS;
		sForward = GetSideStep((ECitySide)((psPlace->uiTurn + CS_East) % CS_Max));	//Along the vehicle is east here.
		fTop = fHigh + (float64)SEATED_SHOULDERS / WALK_UNITS;
		fHigh += (float64)SEATED_HIPS / WALK_UNITS;
		pcInside->Box(x - SEAT_HALF, y - SEAT_HALF, fHigh - SEAT_THICK, x + SEAT_HALF, y + SEAT_HALF, fHigh, gsSeat)->Soften();
		pcInside->Box(x - SEAT_HALF * .6, y - SEAT_HALF * .6, fFloor, x + SEAT_HALF * .6, y + SEAT_HALF * .6, fHigh - SEAT_THICK, gsDash)->Soften();
		x -= sForward.x * SEAT_HALF;
		y -= sForward.y * SEAT_HALF;
		pcInside->Box(x - ((sForward.x != 0) ? .2 : SEAT_HALF), y - ((sForward.y != 0) ? .2 : SEAT_HALF), fHigh - SEAT_THICK, x + ((sForward.x != 0) ? .2 : SEAT_HALF), y + ((sForward.y != 0) ? .2 : SEAT_HALF), fTop,
			[=](const SFloat64Vec3& p, const SFloat64Vec3& n) { return (p.z > fTop - .3) ? gsSeatEdge : gsSeat; });
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All that's in it but for the walls that it's looked through.
//
//////////////////////////////////////////////////////////////////////////
static void AddInside(CSolids* pcInside, const SCarrierShell* psShell, const SCarrierLine* psLine)
{
	pcInside->Box(psShell->fBack - psShell->fOnBack, -psShell->fHalfWide, psShell->fFloor - .2, psShell->fFront + psShell->fOnFront, psShell->fHalfWide, psShell->fFloor, [](const SFloat64Vec3& p, const SFloat64Vec3& n) { return ((fabs(p.y) < 1.1) && (PyMod(p.y, .55) < .2)) ? gsFloorLine : gsFloor; })->Soften();
	AddWall(pcInside, psShell, (psLine->d.y > 0) ? SF_Left : SF_Right);
	AddWall(pcInside, psShell, (psLine->d.x > 0) ? SF_Back : SF_Front);
	AddSeats(pcInside, GetCarrier(psShell->uiKind), psShell->fFloor, 0);
	if (psShell->fOnBack > 0)
	{
		AddSeats(pcInside, GetCarrier(VK_TrainMiddle), psShell->fFloor, -TRAIN_LENGTH_LONG);
	}
	if (psShell->fOnFront > 0)
	{
		AddSeats(pcInside, GetCarrier(VK_TrainMiddle), psShell->fFloor, TRAIN_LENGTH_LONG);
	}
	psShell->Furnish(pcInside, psShell);
}


//////////////////////////////////////////////////////////////////////////
//
// psNear is how near it is, as CVehiclePictures reads it: a grey, or black where there's nothing.
//
//////////////////////////////////////////////////////////////////////////
SPaint PaintInside(CSolids* pcInside, const SCarrierLine* psLine, uint8 uiHeading, const SPaint& sNothing, SPaint* psNear)
{
	SSolidSeen	sSeen;
	SSolidSeen	sNear;
	SPaint		sPaint;
	float64		fBright;
	float64		fNear;
	int32		iGrey;
	size		ui;

	sNear.t = -1000;
	sPaint = sNothing;
	iGrey = 0;
	for (ui = 0; ui < pcInside->NumSolids(); ui++)
	{
		if (pcInside->GetSolid(ui)->Cast(&sSeen, psLine->o, psLine->d) && (sSeen.t > sNear.t))
		{
			sNear = sSeen;
			fBright = pcInside->GetSolid(ui)->mbKeep ? 1 : GetTurnedBrightness(sSeen.n, uiHeading);
			sPaint = Times(sSeen.sPaint, fBright);
			fNear = (sSeen.p.x * psLine->d.x + sSeen.p.y * psLine->d.y) / VIEW_BACK - (pcInside->GetSolid(ui)->mbSoft ? SOFT_FURTHER : 0);
			iGrey = Greater(1, ClampByte((int32)floor(fNear * INSIDE_NEAR_UNITS + INSIDE_NEAR_MIDDLE + .5)));
		}
	}
	*psNear = Truncate(iGrey, iGrey, iGrey);
	return sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
// One way that it points, with its doors shut if iStage is 0.  pcInside and pcNear are NULL if they've been drawn.  iBox is which box of pcOutside it's in.
//
//////////////////////////////////////////////////////////////////////////
static void DrawCarrier(CSheet* pcPainted, CSheet* pcInside, CSheet* pcNear, CSheet* pcOutside, const SCarrierShell* psShell, uint8 uiHeading, int32 iStage, int32 iBox)
{
	CSolids				cInside;
	CInt32Rect			cBox;
	SCarrierLine		sLine;
	SShellPlace			sPlace;
	const SShellGlass*	psGlass;
	const SShellDoor*	psDoor;
	SPaint				sPaint;
	SPaint				sRim;
	SPaint				sNear;
	int32				x;
	int32				y;

	cBox.Init(uiHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, uiHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, (uiHeading % VEHICLE_SHEET_ACROSS + 1) * VEHICLE_WHOLE_BOX, (uiHeading / VEHICLE_SHEET_ACROSS + 1) * VEHICLE_WHOLE_BOX);
	cInside.Init();
	FindCarrierLine(0, 0, uiHeading, &sLine);
	AddInside(&cInside, psShell, &sLine);
	for (y = 0; y < VEHICLE_WHOLE_BOX; y++)
	{
		for (x = 0; x < VEHICLE_WHOLE_BOX; x++)
		{
			if (pcPainted->IsClear(cBox.GetLeft() + x, cBox.GetTop() + y))
			{
				continue;
			}
			FindCarrierLine(x, y, uiHeading, &sLine);
			sPlace = FindShellPlace(psShell, &sLine);
			sPaint = pcPainted->GetPaint(cBox.GetLeft() + x, cBox.GetTop() + y);
			psGlass = FindGlass(psShell, &sPlace, false);
			psDoor = (iStage > 0) ? FindDoor(psShell, &sPlace) : NULL;
			if (psDoor != NULL)
			{
				sPaint = PaintDoor(psShell, psDoor, &sPlace, iStage);
			}
			else if (PaintRim(psShell, &sPlace, uiHeading, &sRim))
			{
				sPaint = sRim;
			}
			else if (psGlass != NULL)
			{
				sPaint = PaintGlass(psGlass, &sPlace);
			}
			else if (IsPaintedLight(sPaint) && (FindGlass(psShell, &sPlace, true) != NULL))
			{
				sPaint = gsFrame;
			}
			if (!sPaint.bOpen)
			{
				pcOutside->SetPaint(iBox % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + x, iBox / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + y, sPaint);
			}
			if ((pcInside != NULL) && (sPlace.eFace != SF_None))
			{
				pcInside->SetPaint(cBox.GetLeft() + x, cBox.GetTop() + y, PaintInside(&cInside, &sLine, uiHeading, gsFrame, &sNear));
				pcNear->SetPaint(cBox.GetLeft() + x, cBox.GetTop() + y, sNear);
			}
		}
	}
	cInside.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SaveCarrierSheet(CSheet* pcSheet, const char* szVehicle, const char* szWhich)
{
	CChars	szFileName;
	bool	bResult;

	szFileName.Init(PICTURES_FOLDER "Vehicles/");
	szFileName.Append(szVehicle)->Append(szWhich)->Append(".png");
	bResult = pcSheet->SaveChanged(szFileName.Text());
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawCarrierSheet(const SCarrierShell* psShell)
{
	CSheet		cPainted;
	CSheet		cInside;
	CSheet		cNear;
	CSheet		cOutside;
	CSheet		cDoors;
	CChars		szFileName;
	const char*	szName;
	uint8		uiHeading;
	int32		i;
	bool		bResult;

	szName = gasVehicleKinds[psShell->uiKind].szName;
	szFileName.Init(PAINTED_FOLDER);
	szFileName.Append(szName)->Append(".png");
	cPainted.Init();
	bResult = cPainted.LoadWhole(szFileName.Text());
	szFileName.Kill();
	if (bResult && ((cPainted.GetWidth() != VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX) || (cPainted.GetHeight() != VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX)))
	{
		printf("The painted %s isn't the size of a sheet\n", szName);
		bResult = false;
	}
	if (bResult)
	{
		cInside.Init(cPainted.GetWidth(), cPainted.GetHeight());
		cNear.Init(cPainted.GetWidth(), cPainted.GetHeight());
		cOutside.Init(cPainted.GetWidth(), cPainted.GetHeight());
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
		{
			DrawCarrier(&cPainted, &cInside, &cNear, &cOutside, psShell, uiHeading, 0, uiHeading);
		}

		//Only of those that point south and west, as the doors are at its left.
		cDoors.Init(cPainted.GetWidth(), CARRIER_DOOR_STAGES * VEHICLE_WHOLE_BOX);
		for (i = 0; i < CARRIER_DOOR_STAGES * CS_Max; i++)
		{
			if (i % CS_Max >= CS_South)
			{
				DrawCarrier(&cPainted, NULL, NULL, &cDoors, psShell, (uint8)(i % CS_Max * VEHICLE_HEADINGS_A_SIDE), i / CS_Max + 1, i);
			}
		}
		bResult = SaveCarrierSheet(&cInside, szName, " inside") && SaveCarrierSheet(&cNear, szName, " inside near") && SaveCarrierSheet(&cOutside, szName, "") && SaveCarrierSheet(&cDoors, szName, " doors");
		cDoors.Kill();
		cOutside.Kill();
		cNear.Kill();
		cInside.Kill();
	}
	cPainted.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawCarrierSheets(int iArguments, char** aszArguments)
{
	bool	bResult;
	size	ui;

	bResult = true;
	for (ui = 0; ui < NUM_ROWS(gasShells); ui++)
	{
		bResult = DrawCarrierSheet(&gasShells[ui]) && bResult;
	}
	return DrawCarInsides() && bResult;
}
