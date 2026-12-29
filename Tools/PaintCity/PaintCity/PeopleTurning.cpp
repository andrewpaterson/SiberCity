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
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/CityWalkers.h"
#include "SiberCityLib/VehiclePictures.h"
#include "PaintedFigure.h"
#include "PeopleGuides.h"
#include "PersonCutout.h"
#include "PersonGuides.h"
#include "Sheet.h"
#include "PeopleTurning.h"


#define TURNING_BACKDROP	Rgb(0x20, 0x2a, 0x2c)
#define TURNING_ACROSS		6
#define TURNED_FEET_X		32
#define TURNED_FEET_Y		57
#define TURNED_WIDE			64
#define TURNED_HIGH			72
#define MIRRORED_WAYS		9		//What two ways that are each other's mirror images add up to.


//The ways that are painted, of VEHICLE_HEADINGS: each other is one of these in a mirror.
struct STurnedWay
{
	uint8		uiHeading;
	EFigurePose	ePose;
	float64		fTurn;		//From east.
};


//The first was painted with their other poses, for the rest to match.  From behind, an arm that hung down would hide that the legs are theirs.
static const STurnedWay	gasTurnedWays[GUIDE_CELLS] =
{
	{3,		FP_Sitting,			0},
	{9,		FP_SittingForward,	180},
	{4,		FP_Sitting,			30},
	{2,		FP_Sitting,			-30},
	{8,		FP_Sitting,			150},
	{10,	FP_Sitting,			210},
};
static const uint8		gauiSeats[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};		//Of the bus's places: all but its driver's.


//Somebody sitting, each way, and as they are in the city.
struct STurned
{
	CPixels	ac[VEHICLE_HEADINGS];
	CPixels	acSides[CS_Max];
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPixels GetPaintedSitting(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack)
{
	CPersonCutout	cCutout;
	SPersonPoses	sPoses;

	cCutout.Init(pcPaintings, ePerson, bBack, &sPoses);
	cCutout.Cut(true);
	return sPoses.ac[FP_Sitting];
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SFitted FitTurned(const CPaintings* pcPaintings, EPaintedPerson ePerson, int32 iWay)
{
	return FitCell((iWay == 0) ? GetPaintedSitting(pcPaintings, ePerson, false) : DrawTurned(ePerson, gasTurnedWays[iWay].ePose, gasTurnedWays[iWay].fTurn).cPixels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakeTurnedGuide(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	SCells	sSheet;
	char	szName[PAINTING_NAME];
	int32	i;

	for (i = 0; i < GUIDE_CELLS; i++)
	{
		sSheet.ac[i] = FitTurned(pcPaintings, ePerson, i).cPixels;
	}
	snprintf(szName, PAINTING_NAME, "guides/%s turned x", gasPaintedPeople[ePerson].szName);
	return SaveCells(sSheet, szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static CPixels Mirror(const CPixels& cPixels)
{
	CPixels	cMirrored;

	for (const SPixelOf<SPaint>& s : cPixels)
	{
		cMirrored.Set(TURNED_FEET_X * 2 - 1 - s.x, s.y, s.t);
	}
	return cMirrored;
}


//////////////////////////////////////////////////////////////////////////
//
// False if they haven't been painted, and it says so.
//
//////////////////////////////////////////////////////////////////////////
static bool FindTurned(STurned* psDest, const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	const CPixels*	pcPainted;
	SCells			sCells;
	SFitted			sFitted;
	CPixels			cPixels;
	char			szName[PAINTING_NAME];
	int32			i;

	snprintf(szName, PAINTING_NAME, "painted/%s turned", gasPaintedPeople[ePerson].szName);
	pcPainted = pcPaintings->Find(szName);
	if (pcPainted == NULL)
	{
		printf("There's no " PEOPLE_PAINTED_FOLDER "%s x.png\n", szName);
		return false;
	}
	sCells = SplitCells(*pcPainted);
	for (i = 0; i < GUIDE_CELLS; i++)
	{
		sFitted = FitTurned(pcPaintings, ePerson, i);
		cPixels = sCells.ac[i].Move(sFitted.iLeft, sFitted.iUp);
		KeepBiggest(&cPixels);
		psDest->ac[gasTurnedWays[i].uiHeading] = cPixels;
		psDest->ac[(MIRRORED_WAYS + VEHICLE_HEADINGS - gasTurnedWays[i].uiHeading) % VEHICLE_HEADINGS] = Mirror(cPixels);
	}
	psDest->acSides[CS_East] = GetPaintedSitting(pcPaintings, ePerson, false);
	psDest->acSides[CS_West] = GetPaintedSitting(pcPaintings, ePerson, true);
	psDest->acSides[CS_South] = Mirror(psDest->acSides[CS_East]);
	psDest->acSides[CS_North] = Mirror(psDest->acSides[CS_West]);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the four sides is how they're drawn in the city.
//
//////////////////////////////////////////////////////////////////////////
static const CPixels& GetTurned(const STurned* psTurned, uint8 uiHeading, bool bNearest)
{
	return bNearest ? psTurned->acSides[GetCarrierFacing(&GetCarrier(VK_Bus)->asPlaces[gauiSeats[0]], uiHeading)] : psTurned->ac[uiHeading];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPoint GetBoxCorner(uint8 uiHeading)
{
	return {uiHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, uiHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void CopyVehicle(CSheet* pcSheet, CSheet* pcVehicle, uint8 uiHeading, const SPoint& sTo)
{
	SPoint	sFrom;
	int32	x;
	int32	y;

	sFrom = GetBoxCorner(uiHeading);
	for (y = 0; y < VEHICLE_WHOLE_BOX; y++)
	{
		for (x = 0; x < VEHICLE_WHOLE_BOX; x++)
		{
			if (!pcVehicle->IsClear(sFrom.x + x, sFrom.y + y))
			{
				pcSheet->SetPaint(sTo.x + x, sTo.y + y, pcVehicle->GetPaint(sFrom.x + x, sFrom.y + y));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's drawn past the edges of what they're in.
//
//////////////////////////////////////////////////////////////////////////
static void PutInSeat(CSheet* pcSheet, CSheet* pcInside, const CPixels& cPixels, uint8 uiSeat, uint8 uiHeading, const SPoint& sTo)
{
	SInt32Vec3	sAt;
	SPoint		sFrom;
	int32		x;
	int32		y;

	sFrom = GetBoxCorner(uiHeading);
	sAt.Init(0, 0, 0);
	sAt = GetCarrierPlace(&GetCarrier(VK_Bus)->asPlaces[uiSeat], sAt, uiHeading);
	for (const SPixelOf<SPaint>& s : cPixels)
	{
		x = VEHICLE_WHOLE_BOX_X + s.x - TURNED_FEET_X + (int32)floor(5.0 * (sAt.x - sAt.y) / WALK_UNITS + .5);
		y = VEHICLE_WHOLE_BOX_Y + s.y - TURNED_FEET_Y + (int32)floor((2.5 * (sAt.x + sAt.y) - 6.0 * sAt.z) / WALK_UNITS + .5);
		if ((x >= 0) && (y >= 0) && (x < VEHICLE_WHOLE_BOX) && (y < VEHICLE_WHOLE_BOX) && !pcInside->IsClear(sFrom.x + x, sFrom.y + y))
		{
			pcSheet->SetPaint(sTo.x + x, sTo.y + y, s.t);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's furthest is drawn first.
//
//////////////////////////////////////////////////////////////////////////
static void SortSeats(uint8* auiDest, uint8 uiHeading)
{
	SInt32Vec3	sAt;
	int32		aiNear[sizeof(gauiSeats)];
	int32		iNear;
	size		ui;
	size		uiPlace;

	for (ui = 0; ui < sizeof(gauiSeats); ui++)
	{
		sAt.Init(0, 0, 0);
		sAt = GetCarrierPlace(&GetCarrier(VK_Bus)->asPlaces[gauiSeats[ui]], sAt, uiHeading);
		iNear = sAt.x + sAt.y;
		for (uiPlace = ui; (uiPlace > 0) && (aiNear[uiPlace - 1] > iNear); uiPlace--)
		{
			aiNear[uiPlace] = aiNear[uiPlace - 1];
			auiDest[uiPlace] = auiDest[uiPlace - 1];
		}
		aiNear[uiPlace] = iNear;
		auiDest[uiPlace] = gauiSeats[ui];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Six ways to a row, as they are and under that with every way painted.  With its top off if there's no pcOutside.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowInBus(const STurned* psTurned, const char* szName, CSheet* pcInside, CSheet* pcOutside)
{
	CSheet	cBuses;
	SPoint	sTo;
	char	szFile[MOST_PATH];
	uint8	auiSeats[sizeof(gauiSeats)];
	uint8	uiHeading;
	int32	iRow;
	size	ui;
	bool	bResult;

	cBuses.Init(TURNING_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_HEADINGS / TURNING_ACROSS * 2 * VEHICLE_WHOLE_BOX);
	cBuses.FillSquare(0, 0, cBuses.GetWidth(), cBuses.GetHeight(), TURNING_BACKDROP);
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		SortSeats(auiSeats, uiHeading);
		for (iRow = 0; iRow < 2; iRow++)
		{
			sTo = {uiHeading % TURNING_ACROSS * VEHICLE_WHOLE_BOX, (uiHeading / TURNING_ACROSS * 2 + iRow) * VEHICLE_WHOLE_BOX};
			CopyVehicle(&cBuses, pcInside, uiHeading, sTo);
			for (ui = 0; ui < sizeof(gauiSeats); ui++)
			{
				PutInSeat(&cBuses, pcInside, GetTurned(psTurned, uiHeading, iRow == 0), auiSeats[ui], uiHeading, sTo);
			}
			if (pcOutside != NULL)
			{
				CopyVehicle(&cBuses, pcOutside, uiHeading, sTo);
			}
		}
	}
	snprintf(szFile, sizeof(szFile), PEOPLE_PAINTED_FOLDER "made/turning %s%s.png", szName, (pcOutside == NULL) ? " open" : "");
	bResult = cBuses.SaveChanged(szFile);
	cBuses.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The same two rows, of all twelve ways.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowAlone(const STurned* psTurned, const char* szName)
{
	CPixels	cAlone;
	char	szFile[PAINTING_NAME];
	uint8	uiHeading;
	int32	iRow;

	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		for (iRow = 0; iRow < 2; iRow++)
		{
			for (const SPixelOf<SPaint>& s : GetTurned(psTurned, uiHeading, iRow == 0))
			{
				cAlone.Set(uiHeading * TURNED_WIDE + s.x, iRow * TURNED_HIGH + s.y, s.t);
			}
		}
	}
	snprintf(szFile, sizeof(szFile), "made/turned %s", szName);
	return SavePage(cAlone, VEHICLE_HEADINGS * TURNED_WIDE, 2 * TURNED_HIGH, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowTurning(int iArguments, char** aszArguments)
{
	CPaintings		cPaintings;
	CSheet			cInside;
	CSheet			cOutside;
	STurned			sTurned;
	EPaintedPerson	ePerson;
	int32			i;
	bool			bResult;

	cInside.Init();
	cOutside.Init();
	bResult = cPaintings.Init() && cInside.LoadWhole(PICTURES_FOLDER "Vehicles/bus inside.png") && cOutside.LoadWhole(PICTURES_FOLDER "Vehicles/bus.png");
	for (i = 0; bResult && (i < iArguments); i++)
	{
		sTurned = STurned();
		ePerson = FindPerson(aszArguments[i]);
		bResult = (ePerson != PN_None) && FindTurned(&sTurned, &cPaintings, ePerson) && ShowAlone(&sTurned, aszArguments[i]) &&
			ShowInBus(&sTurned, aszArguments[i], &cInside, &cOutside) && ShowInBus(&sTurned, aszArguments[i], &cInside, NULL);
	}
	cOutside.Kill();
	cInside.Kill();
	return bResult;
}

