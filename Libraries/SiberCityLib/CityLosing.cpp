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
#include "CityBehaviour.h"
#include "CityMaker.h"
#include "HomeTables.h"


#define SEEN_FAR	10		//Fine cells that somebody sees something lying from.


//////////////////////////////////////////////////////////////////////////
//
// Where they are, or are just then on the way, unless that's in a road or on a stair, or they're on a ride.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindWhereAbout(uint16 uiWho, SPlace* psDest)
{
	SCityWalker*	psWalker;

	*psDest = GetPlace(uiWho);
	if (!mcWalkers.IsWalking(uiWho))
	{
		return !IsShutIn(uiWho);
	}
	psWalker = mcWalkers.Get(uiWho);
	if (!mcWalkers.IsOnFoot(psWalker) || (psWalker->uiLeg == WK_Over) || mcWalkers.IsCrossing(uiWho) || mcWalkers.IsInRoad(uiWho) || mcWalkers.IsOnStair(uiWho))
	{
		return false;
	}
	*psDest = MakeCityPlace(GetWalkFine(psWalker->sPlace), psWalker->iStorey);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindWhereLost(uint16 uiWho, SPlace* psDest) { return !IsHome(uiWho) && FindWhereAbout(uiWho, psDest) && (GetPlaceStorey(*psDest) != CITY_PLACE_INSIDE); }


//////////////////////////////////////////////////////////////////////////
//
// The nearest who'd take it.  What lies in somebody's home is only seen by whoever's there, as those outside aren't within its walls.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindPasser(uint32 uiItem)
{
	SPlace	sPlace;
	SPlace	sAt;
	uint16	uiFound;
	uint16	uiWho;
	int32	iNearest;
	int32	iFar;

	sPlace = mpItems->GetPlace(uiItem);
	uiFound = BEHAVIOUR_NONE;
	iNearest = SEEN_FAR + 1;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if ((GetCreature(uiWho)->uiLife != CLF_Well) || !FindWhereAbout(uiWho, &sAt) || (GetPlaceStorey(sAt) != GetPlaceStorey(sPlace)))
		{
			continue;
		}
		iFar = msParts.pcWays->GetFar(sAt, sPlace);
		if ((iFar < iNearest) && (GetRoomAt(sAt) == GetRoomAt(sPlace)) && !IsFindTask(GetTaskOf(uiWho)) && WouldTake(uiWho, uiItem))
		{
			uiFound = uiWho;
			iNearest = iFar;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Each police station's, where whoever comes in would stand.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddLostProperty(void)
{
	SHomeArea*	psArea;
	uint32		uiSpot;
	uint16		ui;

	for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		psArea = GetArea(ui);
		if ((psArea->uiHome == CITY_NONE) || (msParts.pcCity->mcRooms.GetHome(psArea->uiHome)->uiKind != HK_Police))
		{
			continue;
		}
		uiSpot = msParts.pcHomes->FindSpot(ui, PAT_Round);
		uiSpot = (uiSpot == HOME_SPOTS_NONE) ? msParts.pcHomes->FindSpot(ui, PAT_Seat) : uiSpot;
		uiSpot = ((uiSpot == HOME_SPOTS_NONE) && (psArea->uiSpots > 0)) ? psArea->uiFirstSpot : uiSpot;
		if (uiSpot != HOME_SPOTS_NONE)
		{
			mpItems->AddHolder(GetSpot(uiSpot)->sPlace, HOLDER_LOST, LOST_ROOM);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to where they are, so whoever's at one has that one's.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindLostProperty(uint16 uiWho)
{
	uint32	uiHolder;
	uint32	uiNearest;
	size	ui;
	int32	iFar;
	int32	iLeast;

	uiNearest = ITEM_NONE;
	iLeast = INT32_MAX;
	for (ui = 0; ui < mauiLostProperty.NumElements(); ui++)
	{
		uiHolder = *mauiLostProperty.Get(ui);
		iFar = msParts.pcWays->GetFar(GetPlace(uiWho), mpItems->GetHolder(uiHolder)->sPlace);
		if (iFar < iLeast)
		{
			iLeast = iFar;
			uiNearest = uiHolder;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside whoever else is there about something.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindAtPolice(uint16 uiWho, SStepAt* psAt)
{
	SPlace	sPlace;
	uint32	uiHolder;

	uiHolder = FindLostProperty(uiWho);
	if (uiHolder == ITEM_NONE)
	{
		return false;
	}
	psAt->sPlace = mpItems->GetHolder(uiHolder)->sPlace;
	if (mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace) && mcStanding.Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's parted from somebody who lives there can't get in any more: they change the code of their door.  Of anybody else who moves out
// they don't mind, and in a building of pods there's one code for them all.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShutOut(uint16 uiWho, uint16 uiHousehold)
{
	SCreatureTie*	psTie;
	SHomeArea*		psArea;
	uint16			uiOther;

	if ((mpHouseholds->Get(uiHousehold)->uiDwelling == BEHAVIOUR_NONE) || (GetPerson(uiWho)->uiHousehold == uiHousehold))
	{
		return;
	}
	psArea = GetArea(mpHouseholds->Get(uiHousehold)->uiDwelling);
	if (IsSleepersKind(psArea->uiKind))
	{
		return;
	}
	for (uiOther = mpHouseholds->Get(uiHousehold)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		psTie = mpTies->Find(uiOther, uiWho);
		if ((psTie != NULL) && (psTie->uiKind == PTI_Parted))
		{
			mcCodes.Change(psArea->uiHome);
			return;
		}
	}
}
