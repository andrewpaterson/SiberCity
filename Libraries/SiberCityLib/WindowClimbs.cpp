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
#define ESCAPE_BY_WALL		1.0f	//The same, on a fire escape's platform.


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
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPlace(SWindowClimb* psDest, SCityWindow* psWindow, float32 fAlong, float32 fOut, int32 iHigh)
{
	SInt32Vec3	sPlace;

	sPlace = GetPlaceByWall(SInt32Vec2(psWindow->uiX, psWindow->uiY), (ECitySide)psWindow->uiSide, fAlong, fOut, iHigh);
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
// Whether somebody could get in at a window of the ground floor, or at one by a fire escape, if it were open: it opens far enough, has no bars, and the street
// can be walked along under it.
//
//////////////////////////////////////////////////////////////////////////
bool FindWindowClimb(CCity* pcCity, CIndoorWays* pcWays, CFootPaths* pcPaths, CFireEscapes* pcEscapes, SCityWindow* psWindow, SWindowClimb* psDest)
{
	SInt32Vec2	sFine;
	uint16		uiEscape;
	int32		iFoot;
	int32		iFloor;
	int32		iSill;

	if (((psWindow->uiFlags & (WINDOW_LOW | WINDOW_BY_ESCAPE)) == 0) || ((psWindow->uiFlags & WINDOW_BARRED) != 0) || ((psWindow->uiOpens != WN_Swings) && (psWindow->uiOpens != WN_Slides)))
	{
		return false;
	}
	uiEscape = ((psWindow->uiFlags & WINDOW_LOW) != 0) ? (uint16)CITY_NONE : pcEscapes->Find(SInt32Vec2(psWindow->uiX, psWindow->uiY), (ECitySide)psWindow->uiSide);
	psDest->sStreet = (uiEscape != CITY_NONE) ? pcEscapes->Get(uiEscape)->sStreet : GetBeside(psWindow->uiX, psWindow->uiY, (ECitySide)psWindow->uiSide);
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
		if (uiEscape != CITY_NONE)
		{
			pcEscapes->AddWayIn(&psDest->asLine, uiEscape);
		}
		AddWayUpEscape(&psDest->asLine, SInt32Vec2(psWindow->uiX, psWindow->uiY), (ECitySide)psWindow->uiSide, iFoot, iFloor - (psWindow->uiStorey - 1) * STOREY_HEIGHT * WALK_UNITS, psWindow->uiStorey, uiEscape == CITY_NONE);
		AddPlace(psDest, psWindow, PATTERN_SIZE / 2, ESCAPE_BY_WALL, psDest->asLine.Tail()->z);
	}
	AddPlace(psDest, psWindow, PATTERN_SIZE / 2, -1.0f, iSill);
	psDest->asLine.Add();
	*psDest->asLine.Tail() = GetFineMiddle(sFine, iFloor);
	return (pcCity->GetRooms()->GetRoom(psWindow->uiRoom)->uiHome != CITY_NONE);
}

