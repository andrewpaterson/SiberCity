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
//////////////////////////////////////////////////////////////////////////
//
// How those who wait at work to be sent for pass the time.
//
//////////////////////////////////////////////////////////////////////////
#include "ProceduralLib/PersonTasks.h"
#include "CityBehaviour.h"
#include "CityOnCall.h"


#define NEAR_FAR		4		//Game cells from their post, each way, that they stroll.
#define NEAR_SEAT_FAR	7		//The same, to a bench.
#define NEAR_IN_ROOM	20		//Fine cells, each way, if their post's in a room,
#define NEAR_SEAT_IN	64		//and to a seat.
#define NEAR_TRIES		16
#define ON_CALL_STEP	2		//Of their tasks, the first once they've clocked on.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityOnCall::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they can be sent somewhere: they're at their post, or near it with nothing to do.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOnCall::IsWaiting(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	if (psStep == NULL)
	{
		return false;
	}
	return (mpcPeople->GetWork()->IsAtPost(uiWho) && !mpcPeople->IsGoing(uiWho)) ||
		((mpcPeople->GetSteps()->Get(uiWho)->uiStep >= ON_CALL_STEP) && (psStep->uiState == 0) && ((psStep->uiAt == PAT_NearPost) || (psStep->uiAt == PAT_SeatNear) || (psStep->uiAt == AT_Found) || (psStep->uiAct == TA_Do)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody wants them already, or their hours are over: then they don't go for a stroll first.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOnCall::IsSentFor(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	return (psStep == NULL) || (mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) || mpcPeople->IsEnough(uiWho, psStep, ITEM_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to stand in the room that their post's in, and not in anybody's way.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnCall::FindNearInRoom(uint16 uiWho, uint16 uiRoom, SStepAt* psAt)
{
	SPlace		sPost;
	SPlace		sPlace;
	SInt32Vec2	sFine;
	int32		i;

	sPost = mpcPeople->GetWork()->Get(mpcPeople->GetPerson(uiWho)->uiPost)->sPlace;
	for (i = 0; i < NEAR_TRIES; i++)
	{
		sFine = mpcPeople->GetOutdoors()->GetAnyNear(GetPlaceFine(sPost), NEAR_IN_ROOM);
		if ((sFine.x < 0) || (sFine.y < 0))
		{
			continue;
		}
		sPlace = MakeCityPlace(sFine, GetPlaceStorey(sPost));
		if (mpcPeople->GetStanding()->IsOutOfTheWay(sPlace, uiRoom) && mpcPeople->GetStanding()->IsFreeOfOthers(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere near their post to stand, another each time, or where they are if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnCall::FindNear(uint16 uiWho, SStepAt* psAt)
{
	SInt32Vec2	sPost;
	SInt32Vec2	sCell;
	SPlace		sPlace;
	uint16		uiRoom;
	int32		i;

	if (IsSentFor(uiWho))
	{
		return;
	}
	sPlace = mpcPeople->GetWork()->Get(mpcPeople->GetPerson(uiWho)->uiPost)->sPlace;
	uiRoom = mpcPeople->GetRoomAt(sPlace);
	if (uiRoom != CITY_NONE)
	{
		FindNearInRoom(uiWho, uiRoom, psAt);
		return;
	}
	sPost = GetPlaceCell(sPlace);
	for (i = 0; i < NEAR_TRIES; i++)
	{
		sCell = mpcPeople->GetOutdoors()->GetAnyNear(sPost, NEAR_FAR);
		if (mpcPeople->GetParts()->pcPaths->IsWalkable(sCell.x, sCell.y) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sPost, sCell, NEAR_FAR * 2) && mpcPeople->GetOutdoors()->FindPlace(uiWho, sCell, psAt))
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bench by their post, or a seat where they work if that's indoors.  They stay on their feet if there's none.
//
//////////////////////////////////////////////////////////////////////////
void CCityOnCall::FindSeatNear(uint16 uiWho, SStepAt* psAt)
{
	SInt32Vec2	sPost;
	SPlace		sPlace;
	uint32		uiSpot;
	uint16		uiWork;
	int32		iNearest;

	if (IsSentFor(uiWho))
	{
		return;
	}
	sPlace = mpcPeople->GetWork()->Get(mpcPeople->GetPerson(uiWho)->uiPost)->sPlace;
	uiWork = mpcPeople->GetWorkArea(uiWho);
	if ((mpcPeople->GetRoomAt(sPlace) != CITY_NONE) && (uiWork != BEHAVIOUR_NONE))
	{
		iNearest = NEAR_SEAT_IN;
		mpcPeople->GetSpots()->FindSeatIn(uiWho, uiWork, 0, &iNearest, psAt);
		mpcPeople->GetSpots()->FindSeatIn(uiWho, mpcPeople->GetArea(uiWork)->uiStaff, 0, &iNearest, psAt);
		return;
	}
	sPost = GetPlaceCell(sPlace);
	uiSpot = mpcPeople->GetOutdoors()->FindSpot(uiWho, PTA_SitOutside, sPost, -1, NEAR_SEAT_FAR);
	if ((uiSpot != HOME_SPOTS_NONE) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sPost, GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace), NEAR_SEAT_FAR * 2))
	{
		psAt->sPlace = mpcPeople->GetSpot(uiSpot)->sPlace;
		psAt->uiOffer = mpcPeople->GetSpot(uiSpot)->uiOffer;
	}
}

