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
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "CityPlaces.h"
#include "StandingPlaces.h"


#define STAND_APART			2		//Fine cells between one who stands and the next,
#define STAND_FAR			14		//and how far from where they are they'd go for a place.
#define STAND_FROM_DOOR		5		//Nobody stands as near as this to a street door, on the pavement before it,
#define STAND_FROM_ROOM		2		//or as near as this to the next room.
#define STAND_OPEN_WORSE	6		//How much further they'd go to have their back to something.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::Init(void)
{
	mpcHomes = NULL;
	mpcWays = NULL;
	mpcPaths = NULL;
	mpcTraffic = NULL;
	mcWhos.Init();
	mcFronts.Init();
	masMine.Init();
	mabMine.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::Kill(void)
{
	mabMine.Kill();
	masMine.Kill();
	mcFronts.Kill();
	mcWhos.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has a place yet.
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::Make(CCityHomes* pcHomes, CIndoorWays* pcWays, CFootPaths* pcPaths, CCityTraffic* pcTraffic, size uiPeople)
{
	SPlace	sNone;
	uint32	uiSpot;
	size	ui;
	bool	bNone;

	mpcHomes = pcHomes;
	mpcWays = pcWays;
	mpcPaths = pcPaths;
	mpcTraffic = pcTraffic;
	mcWhos.ReInit();
	mcFronts.ReInit();
	masMine.ReInit();
	mabMine.ReInit();
	for (uiSpot = 0; uiSpot < pcHomes->NumSpots(); uiSpot++)
	{
		if (pcHomes->GetSpot(uiSpot)->uiUse != SU_Floor)
		{
			mcFronts.Put(&pcHomes->GetSpot(uiSpot)->sPlace, &uiSpot);
		}
	}
	sNone.Init(0, 0);
	bNone = false;
	for (ui = 0; ui < uiPeople; ui++)
	{
		masMine.Add(&sNone);
		mabMine.Add(&bNone);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's theirs, and the one that they had isn't.  False, and they've none, if somebody else has it.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::Take(uint16 uiWho, SPlace sPlace)
{
	uint16*	puiWho;

	if (*mabMine.Get(uiWho) && masMine.Get(uiWho)->Is(sPlace))
	{
		return true;
	}
	Leave(uiWho);
	puiWho = mcWhos.Get(&sPlace);
	if (puiWho != NULL)
	{
		return false;
	}
	mcWhos.Put(&sPlace, &uiWho);
	*masMine.Get(uiWho) = sPlace;
	*mabMine.Get(uiWho) = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::Leave(uint16 uiWho)
{
	if (*mabMine.Get(uiWho))
	{
		mcWhos.Remove(masMine.Get(uiWho));
		*mabMine.Get(uiWho) = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if they've none.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::GetMine(uint16 uiWho, SPlace* psDest)
{
	*psDest = *masMine.Get(uiWho);
	return *mabMine.Get(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whose it is, or STANDING_NOBODY.
//
//////////////////////////////////////////////////////////////////////////
uint16 CStandingPlaces::GetWho(SPlace sPlace)
{
	uint16*	puiWho;

	puiWho = mcWhos.Get(&sPlace);
	return (puiWho != NULL) ? *puiWho : (uint16)STANDING_NOBODY;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's where something's used from.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::IsFront(SPlace sPlace) { return mcFronts.HasKey(&sPlace); }


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing but people would be in the way there: in a room, or on a pavement.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::CanStand(SPlace sPlace)
{
	SInt32Vec2	sCell;

	if (mpcWays->GetRoomAt(sPlace) != CITY_NONE)
	{
		return mpcWays->CanStand(sPlace);
	}
	sCell = GetPlaceCell(sPlace);
	return (GetPlaceStorey(sPlace) == 0) && mpcPaths->IsWalkable(sCell.x, sCell.y) && ((mpcTraffic == NULL) || !mpcTraffic->IsOnCrossing(sCell)) && mpcPaths->CanStand(GetPlaceFine(sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody else's place is so near that the two would touch.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::IsFreeOfOthers(uint16 uiWho, SPlace sPlace)
{
	SInt32Vec2	sFine;
	uint16		uiOther;
	int32		iStorey;
	int32		x;
	int32		y;

	sFine = GetPlaceFine(sPlace);
	iStorey = GetPlaceStorey(sPlace);
	for (y = Greater(sFine.y - STAND_APART + 1, 0); y < sFine.y + STAND_APART; y++)
	{
		for (x = Greater(sFine.x - STAND_APART + 1, 0); x < sFine.x + STAND_APART; x++)
		{
			uiOther = GetWho(MakeCityPlace(SInt32Vec2(x, y), iStorey));
			if ((uiOther != STANDING_NOBODY) && (uiOther != uiWho))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd be in nobody's way: not where something's used from, nor in the way from one room to the next.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::IsClear(uint16 uiWho, SPlace sPlace, uint16 uiRoom)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sStep;
	SPlace		sBeside;
	uint16		uiBeside;
	int32		iSide;

	if ((mpcWays->GetRoomAt(sPlace) != uiRoom) || IsFront(sPlace) || !IsFreeOfOthers(uiWho, sPlace) || !CanStand(sPlace))
	{
		return false;
	}
	sFine = GetPlaceFine(sPlace);
	for (iSide = 0; (uiRoom != CITY_NONE) && (iSide < CS_Max); iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if ((sFine.x < STAND_FROM_ROOM) || (sFine.y < STAND_FROM_ROOM))
		{
			return false;
		}
		sBeside = MakeCityPlace(SInt32Vec2(sFine.x + sStep.x * STAND_FROM_ROOM, sFine.y + sStep.y * STAND_FROM_ROOM), GetPlaceStorey(sPlace));
		uiBeside = mpcWays->GetRoomAt(sBeside);
		if ((uiBeside != uiRoom) && mpcWays->CanStand(sBeside))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they could have their back to a wall, or to something that stands there.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::IsByWall(SPlace sPlace)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sStep;
	int32		iSide;

	sFine = GetPlaceFine(sPlace);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if ((sFine.x > 0) && (sFine.y > 0) && !CanStand(MakeCityPlace(SInt32Vec2(sFine.x + sStep.x, sFine.y + sStep.y), GetPlaceStorey(sPlace))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The best place about there that's nobody's, in the same room: near by, and against a wall if there's one.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::FindFree(uint16 uiWho, SPlace sNear, SPlace* psDest)
{
	SInt32Vec2	sFine;
	SPlace		sPlace;
	uint16		uiRoom;
	int32		iStorey;
	int32		iFirst;
	int32		iFar;
	int32		iWorse;
	int32		iBest;
	int32		x;
	int32		y;

	sFine = GetPlaceFine(sNear);
	iStorey = GetPlaceStorey(sNear);
	uiRoom = mpcWays->GetRoomAt(sNear);
	iFirst = (uiRoom == CITY_NONE) ? STAND_FROM_DOOR : 1;
	iBest = INT32_MAX;
	for (iFar = iFirst; (iFar <= STAND_FAR) && (iFar < iBest); iFar++)
	{
		for (y = Greater(sFine.y - iFar, 0); y <= sFine.y + iFar; y++)
		{
			for (x = Greater(sFine.x - iFar, 0); x <= sFine.x + iFar; x++)
			{
				if (Greater(abs(x - sFine.x), abs(y - sFine.y)) != iFar)
				{
					continue;
				}
				sPlace = MakeCityPlace(SInt32Vec2(x, y), iStorey);
				iWorse = iFar + (int32)(HashMix32(uiWho * 977u + (uint32)(y * 8191 + x)) & 3);
				if ((iWorse < iBest) && IsClear(uiWho, sPlace, uiRoom))
				{
					iWorse += IsByWall(sPlace) ? 0 : STAND_OPEN_WORSE;
					if (iWorse < iBest)
					{
						iBest = iWorse;
						*psDest = sPlace;
					}
				}
			}
		}
	}
	return iBest != INT32_MAX;
}

