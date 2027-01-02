/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CitySides.h"
#include "CityUnits.h"
#include "Facades.h"
#include "OutdoorSpots.h"
#include "Props.h"
#include "SwingSeats.h"


#define SEAT_QUARTER	(WALK_UNITS / 4)
#define SEAT_ASIDE		SEAT_QUARTER		//How far to the side of a seat somebody can be and still be on it,
#define SEAT_RISES		WALK_UNITS			//and over it.


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then there are none.
//
//////////////////////////////////////////////////////////////////////////
void CSwingSeats::Init(const char* szDirectory)
{
	CColourPicture	cSheet;
	CInt32Rect		cBox;
	CChars			szFileName;
	int32			iTurn;
	int32			i;

	cSheet.Init();
	mbLoaded = false;
	if (szDirectory != NULL)
	{
		GetPaintedFileName(&szFileName, szDirectory, "Turning", "swings");
		mbLoaded = cSheet.LoadSized(szFileName.Text(), SWING_WAYS * TURNING_BOX, PATTERN_TURNS * TURNING_BOX);
		szFileName.Kill();
	}
	for (iTurn = 0; iTurn < PATTERN_TURNS; iTurn++)
	{
		for (i = 0; i < SWING_WAYS; i++)
		{
			maacSeats[iTurn][i].Init();
			if (mbLoaded)
			{
				maacSeats[iTurn][i].Kill();
				maacSeats[iTurn][i].Init(TURNING_BOX, TURNING_BOX);
				GetSheetBox(&cBox, iTurn * SWING_WAYS + i, SWING_WAYS, TURNING_BOX, TURNING_BOX);
				maacSeats[iTurn][i].Draw(&cSheet, &cBox, 0, 0);
			}
		}
	}
	cSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwingSeats::Kill(void)
{
	int32	iTurn;
	int32	i;

	for (iTurn = 0; iTurn < PATTERN_TURNS; iTurn++)
	{
		for (i = 0; i < SWING_WAYS; i++)
		{
			maacSeats[iTurn][i].Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if they weren't loaded.
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CSwingSeats::Get(uint8 uiTurn, int32 iOut)
{
	return mbLoaded ? &maacSeats[uiTurn][Greater(0, Lesser(iOut + SWING_FAR, SWING_WAYS - 1))] : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsSwings(uint16 uiProp) { return (uiProp == PR_Swings) || (uiProp == PR_Swings + 1); }


//////////////////////////////////////////////////////////////////////////
//
// So that each seat's found once, with the part that it hangs in.
//
//////////////////////////////////////////////////////////////////////////
bool IsSeatOnPart(uint8 uiPlace, uint16 uiProp)
{
	return FindPlaything(PR_Swings)->asPlaces[uiPlace].iAlong / (PATTERN_SIZE * 4) == uiProp - PR_Swings;
}


//////////////////////////////////////////////////////////////////////////
//
// The corner of the game cell that the first of their two parts is in, in fine cells, from either of them.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetSwingsHome(SInt32Vec2 sCell, int32 iHeight, uint16 uiProp, uint8 uiTurn)
{
	SInt32Vec2	sAlong;

	if (uiProp != PR_Swings)
	{
		sAlong = GetSideStep((ECitySide)((uiTurn + CS_East) & (CS_Max - 1)));
		sCell.Init(sCell.x - sAlong.x, sCell.y - sAlong.y);
	}
	return SInt32Vec3(sCell.x * PATTERN_SIZE, sCell.y * PATTERN_SIZE, iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// It's as far out as whoever's on it is, and hangs still if none of them are.
//
//////////////////////////////////////////////////////////////////////////
SSwingSeat GetSwingSeat(SInt32Vec3 sHome, uint8 uiTurn, uint8 uiPlace, const SInt32Vec3* asPlayers, size uiPlayers)
{
	const SPlayPlace*	psPlace;
	SSwingSeat			sSeat;
	SInt32Vec3			sFrom;
	SInt32Vec2			sAhead;
	SInt32Vec2			sRight;
	int32				iFar;
	size				ui;

	psPlace = &FindPlaything(PR_Swings)->asPlaces[uiPlace];
	sSeat.sRest = GetAtStall(sHome, uiTurn, psPlace->iAlong, psPlace->iOut, psPlace->iHigh);
	sSeat.iOut = 0;
	sAhead = GetSideStep((ECitySide)((uiTurn + psPlace->uiFaces) & (CS_Max - 1)));
	sRight = GetSideStep((ECitySide)((uiTurn + psPlace->uiFaces + 1) & (CS_Max - 1)));
	for (ui = 0; ui < uiPlayers; ui++)
	{
		sFrom.Init(asPlayers[ui].x - sSeat.sRest.x, asPlayers[ui].y - sSeat.sRest.y, asPlayers[ui].z - sSeat.sRest.z);
		iFar = sFrom.x * sAhead.x + sFrom.y * sAhead.y;
		if ((abs(sFrom.x * sRight.x + sFrom.y * sRight.y) <= SEAT_ASIDE) && (abs(iFar) <= SWING_FAR * SEAT_QUARTER) && (sFrom.z >= 0) && (sFrom.z <= SEAT_RISES))
		{
			sSeat.iOut = (iFar + ((iFar < 0) ? -SEAT_QUARTER / 2 : SEAT_QUARTER / 2)) / SEAT_QUARTER;
			break;
		}
	}
	sSeat.sPlace = sSeat.sRest;
	sSeat.sPlace.x += sAhead.x * sSeat.iOut * SEAT_QUARTER;
	sSeat.sPlace.y += sAhead.y * sSeat.iOut * SEAT_QUARTER;
	sSeat.iDepth = sSeat.sPlace.x + sSeat.sPlace.y - SEAT_ASIDE - SEAT_QUARTER / 2 - 1;		//They can be that far from where it's drawn.
	return sSeat;
}

