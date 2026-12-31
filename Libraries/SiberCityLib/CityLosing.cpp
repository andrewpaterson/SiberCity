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
#include "City.h"
#include "HomeTables.h"


#define SEEN_FAR	10		//Fine cells that somebody sees something lying from.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityLosing::Init(CPersonWorld* pcWorld)
{
	CPersonLosing::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
	mauiLostProperty.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityLosing::Kill(void)
{
	mauiLostProperty.Kill();
	mpcPeople = NULL;
	CPersonLosing::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where they are, or are just then on the way, unless that's in a road or on a stair, or they're on a ride.
//
//////////////////////////////////////////////////////////////////////////
bool CCityLosing::FindWhereAbout(uint16 uiWho, SPlace* psDest)
{
	SCityWalker*	psWalker;

	*psDest = mpcPeople->GetPlace(uiWho);
	if (!mpcPeople->GetWalkers()->IsWalking(uiWho))
	{
		return !mpcPeople->IsShutIn(uiWho);
	}
	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	if (!mpcPeople->GetWalkers()->IsOnFoot(psWalker) || (psWalker->uiLeg == WK_Over) || mpcPeople->GetWalkers()->IsCrossing(uiWho) || mpcPeople->GetWalkers()->GetRoadside()->IsInRoad(uiWho) || mpcPeople->GetWalkers()->GetMeetings()->IsOnStair(uiWho))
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
bool CCityLosing::FindWhereLost(uint16 uiWho, SPlace* psDest) { return !mpcPeople->IsHome(uiWho) && FindWhereAbout(uiWho, psDest) && (GetPlaceStorey(*psDest) != CITY_PLACE_INSIDE); }


//////////////////////////////////////////////////////////////////////////
//
// The nearest who'd take it.  What lies in somebody's home is only seen by whoever's there, as those outside aren't within its walls.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityLosing::FindPasser(uint32 uiItem)
{
	SPlace	sPlace;
	SPlace	sAt;
	uint16	uiFound;
	uint16	uiWho;
	int32	iNearest;
	int32	iFar;

	sPlace = mpcPeople->GetItems()->GetPlace(uiItem);
	uiFound = BEHAVIOUR_NONE;
	iNearest = SEEN_FAR + 1;
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (!mpcPeople->IsWell(uiWho) || !FindWhereAbout(uiWho, &sAt) || (GetPlaceStorey(sAt) != GetPlaceStorey(sPlace)))
		{
			continue;
		}
		iFar = mpcPeople->GetParts()->pcWays->GetFar(sAt, sPlace);
		if ((iFar < iNearest) && (mpcPeople->GetRoomAt(sAt) == mpcPeople->GetRoomAt(sPlace)) && !IsFindTask(mpcPeople->GetTaskOf(uiWho)) && WouldTake(uiWho, uiItem))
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
void CCityLosing::AddLostProperty(void)
{
	SHomeArea*	psArea;
	uint32		uiSpot;
	uint16		ui;

	for (ui = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		if ((psArea->uiHome == CITY_NONE) || (mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(psArea->uiHome)->uiKind != HK_Police))
		{
			continue;
		}
		uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(ui, PAT_Round);
		uiSpot = (uiSpot == HOME_SPOTS_NONE) ? mpcPeople->GetParts()->pcHomes->FindSpot(ui, PAT_Seat) : uiSpot;
		uiSpot = ((uiSpot == HOME_SPOTS_NONE) && (psArea->uiSpots > 0)) ? psArea->uiFirstSpot : uiSpot;
		if (uiSpot != HOME_SPOTS_NONE)
		{
			mpcPeople->GetItems()->AddHolder(mpcPeople->GetSpot(uiSpot)->sPlace, HOLDER_LOST, LOST_ROOM);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to where they are, so whoever's at one has that one's.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityLosing::FindLostProperty(uint16 uiWho)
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
		iFar = mpcPeople->GetParts()->pcWays->GetFar(mpcPeople->GetPlace(uiWho), mpcPeople->GetItems()->GetHolder(uiHolder)->sPlace);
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
bool CCityLosing::FindAtPolice(uint16 uiWho, SStepAt* psAt)
{
	SPlace	sPlace;
	uint32	uiHolder;

	uiHolder = FindLostProperty(uiWho);
	if (uiHolder == ITEM_NONE)
	{
		return false;
	}
	psAt->sPlace = mpcPeople->GetItems()->GetHolder(uiHolder)->sPlace;
	if (mpcPeople->GetStanding()->FindFree(uiWho, psAt->sPlace, &sPlace) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of all the holders are the police stations'.
//
//////////////////////////////////////////////////////////////////////////
void CCityLosing::FindHolders(void)
{
	uint32	ui;

	mauiLostProperty.ReInit();
	for (ui = 0; ui < mpcPeople->GetItems()->NumHolders(); ui++)
	{
		if (mpcPeople->GetItems()->GetHolder(ui)->uiKind == HOLDER_LOST)
		{
			mauiLostProperty.Add(&ui);
		}
	}
}
