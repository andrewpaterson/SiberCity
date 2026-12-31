/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CitySides.h"
#include "WindowClimbs.h"
#include "WindowOpening.h"
#include "CityUnits.h"


#define CLIMB_SILL			5		//Fine cells over the floor that a sill is,
#define CLIMB_INSIDE		10		//and how far into the room there may be nowhere to stand.
#define CLIMB_BEFORE		1.6f	//How far from the wall somebody stands before it.
#define LADDER_OUT			5.6f	//Outside a drop ladder,
#define ESCAPE_OUT			3.5f	//past a fire escape's flight on its platform,
#define FLIGHT_OUT			2.0f	//and on its flight.
#define FLIGHT_FOOT			0.7f	//From the left of it, as it's seen from the street: where a flight starts,
#define FLIGHT_HEAD			7.6f	//where it ends,
#define FLIGHT_BY_SILL		2.8f	//and where it's as high as a sill.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SWindowClimb::Init(void)
{
	sStreet.Init(0, 0);
	sInside.Init(0, 0);
	asLine.Init();
}
void SWindowClimb::Kill(void) { asLine.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// A place before a wall: so many fine cells along it from the left as it's seen from the street, and so many out from it, which are less than 0 inside.
//
//////////////////////////////////////////////////////////////////////////
static void AddPlace(SWindowClimb* psDest, SCityWindow* psWindow, float32 fAlong, float32 fOut, int32 iHigh)
{
	SInt32Vec3	sPlace;
	float32		x;
	float32		y;

	switch (psWindow->uiSide)
	{
	case CS_North:	x = PATTERN_SIZE - fAlong;	y = -fOut;						break;
	case CS_South:	x = fAlong;					y = PATTERN_SIZE + fOut;		break;
	case CS_West:	x = -fOut;					y = fAlong;						break;
	default:		x = PATTERN_SIZE + fOut;	y = PATTERN_SIZE - fAlong;		break;
	}
	sPlace.Init((int32)(((float32)(psWindow->uiX * PATTERN_SIZE) + x) * WALK_UNITS), (int32)(((float32)(psWindow->uiY * PATTERN_SIZE) + y) * WALK_UNITS), iHigh);
	psDest->asLine.Add(&sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest place to a window that somebody can stand at in its room.
//
//////////////////////////////////////////////////////////////////////////
static bool FindInside(CIndoorWays* pcWays, SCityWindow* psWindow, SPlace* psDest)
{
	SInt32Vec2	sBy;
	SPlace		sPlace;
	int32		iBest;
	int32		iFar;
	int32		x;
	int32		y;

	sBy = GetBesideWall(SInt32Vec2(psWindow->uiX, psWindow->uiY), (ECitySide)psWindow->uiSide, -2);
	iBest = INT32_MAX;
	for (y = Greater(sBy.y - CLIMB_INSIDE, 0); y <= sBy.y + CLIMB_INSIDE; y++)
	{
		for (x = Greater(sBy.x - CLIMB_INSIDE, 0); x <= sBy.x + CLIMB_INSIDE; x++)
		{
			iFar = (x - sBy.x) * (x - sBy.x) + (y - sBy.y) * (y - sBy.y);
			sPlace = MakeCityPlace(SInt32Vec2(x, y), psWindow->uiStorey);
			if ((iFar < iBest) && (pcWays->GetRoomAt(sPlace) == psWindow->uiRoom) && pcWays->GetFloors()->CanStand(sPlace))
			{
				iBest = iFar;
				*psDest = sPlace;
			}
		}
	}
	return iBest != INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// Up the ladder, round by the platforms and up each flight, and part of the way up the one before the window.
//
//////////////////////////////////////////////////////////////////////////
static void AddFireEscape(SWindowClimb* psDest, SCityWindow* psWindow, int32 iFoot, int32 iFloor)
{
	int32	iStorey;
	int32	iHigh;

	iHigh = iFloor - psWindow->uiStorey * STOREY_HEIGHT * WALK_UNITS;
	AddPlace(psDest, psWindow, PATTERN_SIZE / 2, LADDER_OUT, iFoot);
	AddPlace(psDest, psWindow, PATTERN_SIZE / 2, LADDER_OUT, iHigh + STOREY_HEIGHT * WALK_UNITS);
	AddPlace(psDest, psWindow, PATTERN_SIZE / 2, ESCAPE_OUT, iHigh + STOREY_HEIGHT * WALK_UNITS);
	for (iStorey = 1; iStorey <= psWindow->uiStorey; iStorey++)
	{
		iHigh += STOREY_HEIGHT * WALK_UNITS;
		AddPlace(psDest, psWindow, FLIGHT_FOOT, ESCAPE_OUT, iHigh);
		AddPlace(psDest, psWindow, FLIGHT_FOOT, FLIGHT_OUT, iHigh);
		if (iStorey < psWindow->uiStorey)
		{
			AddPlace(psDest, psWindow, FLIGHT_HEAD, FLIGHT_OUT, iHigh + STOREY_HEIGHT * WALK_UNITS);
			AddPlace(psDest, psWindow, FLIGHT_HEAD, ESCAPE_OUT, iHigh + STOREY_HEIGHT * WALK_UNITS);
		}
	}
	AddPlace(psDest, psWindow, FLIGHT_BY_SILL, FLIGHT_OUT, iFloor + CLIMB_SILL * WALK_UNITS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody could get in at a window of the ground floor, or at one by a fire escape, if it were open: it opens far enough, has no bars, and the street
// can be walked along under it.
//
//////////////////////////////////////////////////////////////////////////
bool FindWindowClimb(CCity* pcCity, CIndoorWays* pcWays, CFootPaths* pcPaths, SCityWindow* psWindow, SWindowClimb* psDest)
{
	SInt32Vec2	sFine;
	int32		iFoot;
	int32		iFloor;
	int32		iSill;

	if (((psWindow->uiFlags & (WINDOW_LOW | WINDOW_BY_ESCAPE)) == 0) || ((psWindow->uiFlags & WINDOW_BARRED) != 0) || ((psWindow->uiOpens != WN_Swings) && (psWindow->uiOpens != WN_Slides)))
	{
		return false;
	}
	psDest->sStreet = GetBeside(psWindow->uiX, psWindow->uiY, (ECitySide)psWindow->uiSide);
	if (!pcPaths->IsWalkable(psDest->sStreet.x, psDest->sStreet.y) || pcPaths->GetRoom()->IsRoad(psDest->sStreet.x, psDest->sStreet.y) || !FindInside(pcWays, psWindow, &psDest->sInside))
	{
		return false;
	}

	psDest->asLine.ReInit();
	sFine = GetBesideWall(SInt32Vec2(psWindow->uiX, psWindow->uiY), (ECitySide)psWindow->uiSide, 2);
	iFoot = pcPaths->GetRoom()->GetSurface(sFine.x, sFine.y);
	sFine = GetPlaceFine(psDest->sInside);
	iFloor = pcWays->GetFloorHeight(sFine, psWindow->uiStorey);
	iSill = Greater(iFloor + CLIMB_SILL * WALK_UNITS, iFoot);		//On a hillside the street may be over it.
	if ((psWindow->uiFlags & WINDOW_LOW) != 0)
	{
		AddPlace(psDest, psWindow, PATTERN_SIZE / 2, CLIMB_BEFORE, iFoot);
		AddPlace(psDest, psWindow, PATTERN_SIZE / 2, CLIMB_BEFORE / 2, iSill);
	}
	else
	{
		AddFireEscape(psDest, psWindow, iFoot, iFloor);
	}
	AddPlace(psDest, psWindow, PATTERN_SIZE / 2, -1.0f, iSill);
	psDest->asLine.Add();
	*psDest->asLine.Tail() = GetFineMiddle(sFine, iFloor);
	return (pcCity->GetRooms()->GetRoom(psWindow->uiRoom)->uiHome != CITY_NONE);
}

