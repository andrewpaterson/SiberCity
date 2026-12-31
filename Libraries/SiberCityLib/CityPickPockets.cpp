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
// Whose pocket is picked, where, and by whom.
//
//////////////////////////////////////////////////////////////////////////
#include "CityBehaviour.h"


#define PICK_CHANCE			100		//How much of who it is is chance,
#define PICK_EASY			50		//and how much each thing that makes somebody easy to rob is worth.
#define PICK_STATION_FAR	6		//Game cells from the foot of a platform's stairs.
#define PICK_ABOUT_FAR		3		//Somewhere's busy with others as near as this:
#define PICK_ABOUT_PAVEMENT	4		//so many on a pavement,
#define PICK_ABOUT_STOP		2		//and so many by a station or a stop.
#define PICK_BESIDE_FAR		2		//Game cells between two who stand by each other on a platform.
#define PICK_STAYS			10		//Minutes that somebody in a market is reckoned to be there for,
#define PICK_WAITS			6		//and that somebody waits for a bus.


//How often each kind of place is thought of before the others, by EPickPlace.
static const uint8	gauiPickPlaces[PK_Num] = { 40, 25, 20, 6, 8, 1 };


//////////////////////////////////////////////////////////////////////////
//
// The kinds of place are gone through one at a time, the likelier mostly first, until there are two at one of them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::FindPickPocket(SCrime* psDest)
{
	CArrayTemplate<uint16>	auiProne;
	uint8					auiLeft[PK_Num];
	int32					iLeft;
	int32					iDrawn;
	int32					iPlace;
	int32					i;
	bool					bFound;

	iLeft = 0;
	for (i = 0; i < PK_Num; i++)
	{
		auiLeft[i] = gauiPickPlaces[i];
		iLeft += auiLeft[i];
	}
	auiProne.Init();
	FindProne(&auiProne);
	bFound = false;
	while ((iLeft > 0) && !bFound)
	{
		iDrawn = mpcPeople->Random(1, (int16)iLeft);
		for (iPlace = 0; iDrawn > auiLeft[iPlace]; iPlace++)
		{
			iDrawn -= auiLeft[iPlace];
		}
		iLeft -= auiLeft[iPlace];
		auiLeft[iPlace] = 0;
		bFound = FindPocketAt((EPickPlace)iPlace, &auiProne, psDest);
	}
	auiProne.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The easiest of those who are at such a place and have somebody near who'd do it.  Whoever's up on a platform or aboard is robbed by somebody
// who's beside them already, as nobody could come up to them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::FindPocketAt(EPickPlace ePlace, CArrayTemplate<uint16>* pauiProne, SCrime* psDest)
{
	uint16	uiWho;
	uint16	uiBy;
	int32	iScore;
	int32	iBest;
	bool	bBeside;

	bBeside = (ePlace == PK_Platform) || (ePlace == PK_Aboard);
	iBest = INT32_MIN;
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if ((GetPickPlace(uiWho) != ePlace) || !MayBeRobbed(uiWho) || mpcPeople->GetWork()->IsWorking(uiWho) || !IsInTown(uiWho) || IsAimedAt(uiWho))
		{
			continue;
		}
		iScore = (int32)(HashMix32(mpcPeople->GetMinuteOfAll() * 65599u + uiWho) % PICK_CHANCE) + GetEasyToRob(uiWho);
		if ((iScore <= iBest) || !IsBusyAbout(uiWho, ePlace))
		{
			continue;
		}
		uiBy = bBeside ? FindPickerBeside(uiWho) : FindMugger(uiWho, GetStaysFor(uiWho, ePlace), pauiProne);
		if (uiBy != BEHAVIOUR_NONE)
		{
			iBest = iScore;
			psDest->uiWho = uiBy;
			psDest->uiAgainst = uiWho;
		}
	}
	if (iBest == INT32_MIN)
	{
		return false;
	}
	if (bBeside)
	{
		psDest->uiState = CRS_At;
		mpcPeople->SetPlace(psDest->uiWho, mpcPeople->GetWalkers()->GetPlace(psDest->uiWho));		//It isn't kept up while they're there, and it's where it's said to have happened.
		mpcPeople->SetPlace(psDest->uiAgainst, mpcPeople->GetWalkers()->GetPlace(psDest->uiAgainst));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// PK_Num if nobody would look for a pocket there.
//
//////////////////////////////////////////////////////////////////////////
EPickPlace CCityCrimes::GetPickPlace(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SPlace			sPlace;
	uint16			uiRoom;

	if (mpcPeople->GetWalkers()->IsWalking(uiWho))
	{
		psWalker = mpcPeople->GetWalkers()->Get(uiWho);
		if (mpcPeople->GetWalkers()->IsRiding(uiWho))
		{
			return PK_Aboard;
		}
		if (mpcPeople->GetWalkers()->IsAtPlatform(uiWho))
		{
			return mpcPeople->GetWalkers()->IsWaitingUp(uiWho) ? PK_Platform : PK_Num;
		}
		if (mpcPeople->GetWalkers()->IsAtStop(uiWho))
		{
			return PK_Stop;
		}
		if (!mpcPeople->GetWalkers()->IsOnFoot(psWalker))
		{
			return PK_Num;
		}
		if (psWalker->uiLeg == WK_Street)
		{
			return IsByStation(GetWalkCell(psWalker->sPlace)) ? PK_Station : PK_Pavement;
		}
	}
	sPlace = mpcPeople->GetPlace(uiWho);
	if (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE)
	{
		return PK_Num;
	}
	uiRoom = mpcPeople->GetRoomAt(sPlace);
	return ((uiRoom != CITY_NONE) && (mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(uiRoom)->uiKind == RK_Market)) ? PK_Market : PK_Num;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::IsByStation(SInt32Vec2 sCell)
{
	CCityRides*	pcRides;
	SRideStop*	psStop;
	size		ui;
	uint8		uiFoot;

	pcRides = mpcPeople->GetParts()->pcRoutes->GetRides();
	for (ui = 0; (pcRides != NULL) && (ui < pcRides->NumStops()); ui++)
	{
		psStop = pcRides->GetStop(ui);
		for (uiFoot = 0; (psStop->uiPlatform != 0) && (uiFoot < psStop->uiFeet); uiFoot++)
		{
			if (GetCellsApart(sCell, psStop->asFeet[uiFoot]) <= PICK_STATION_FAR)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A pocket's picked in a crowd.  On a platform or aboard, whoever does it is all that it takes.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::IsBusyAbout(uint16 uiWho, EPickPlace ePlace)
{
	if ((ePlace == PK_Station) || (ePlace == PK_Stop))
	{
		return CountAbout(uiWho, PICK_ABOUT_FAR) >= PICK_ABOUT_STOP;
	}
	return (ePlace != PK_Pavement) || (CountAbout(uiWho, PICK_ABOUT_FAR) >= PICK_ABOUT_PAVEMENT);
}


//////////////////////////////////////////////////////////////////////////
//
// Visitors, whoever's asleep on the way and whoever's by somebody who sings.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityCrimes::GetEasyToRob(uint16 uiWho)
{
	bool	bDozes;

	bDozes = mpcPeople->GetWalkers()->IsRiding(uiWho) && mpcPeople->GetWalkers()->Get(uiWho)->bDozes;
	return ((mpcPeople->GetVisitors()->Find(uiWho) != NULL) ? PICK_EASY : 0) + (bDozes ? PICK_EASY : 0) + (mpcPeople->GetBuskers()->IsHeardAt(mpcPeople->GetWhereabouts(uiWho)) ? PICK_EASY : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How many minutes there are to get to them in: until they've walked to the end of the street that they're in the middle of their way along, or
// as long as people mostly stay.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityCrimes::GetStaysFor(uint16 uiWho, EPickPlace ePlace)
{
	SCityWalker*	psWalker;

	if ((ePlace == PK_Market) || (ePlace == PK_Stop))
	{
		return (ePlace == PK_Market) ? PICK_STAYS : PICK_WAITS;
	}
	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	return GetCellsApart(GetWalkCell(psWalker->sPlace), GetPlaceCell(psWalker->GetLeg()->sTo)) * WALK_CELL_TICKS / TICKS_IN_MINUTE;
}


//////////////////////////////////////////////////////////////////////////
//
// Not one of their own, or somebody whom they like.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::WouldRob(uint16 uiBy, uint16 uiWho)
{
	return (uiBy != uiWho) && (mpcPeople->GetPerson(uiBy)->uiHousehold != mpcPeople->GetPerson(uiWho)->uiHousehold) && (mpcPeople->GetTies()->GetFeeling(uiBy, uiWho) < TIE_LIKED);
}


//////////////////////////////////////////////////////////////////////////
//
// In the same bus or train, or near each other on the same platform.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::IsBesideThere(uint16 uiWho, uint16 uiOther)
{
	SCityWalker*	psWalker;
	SCityWalker*	psOther;

	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	psOther = mpcPeople->GetWalkers()->Get(uiOther);
	if (mpcPeople->GetWalkers()->IsRiding(uiWho))
	{
		return mpcPeople->GetWalkers()->IsRiding(uiOther) && (psOther->uiRide == psWalker->uiRide) && (!mpcPeople->GetParts()->pcRoutes->GetRides()->IsTrain(psWalker->GetLeg()->uiLine) || (psOther->GetLeg()->uiCall == psWalker->GetLeg()->uiCall));
	}
	return mpcPeople->GetWalkers()->IsWaitingUp(uiWho) && mpcPeople->GetWalkers()->IsWaitingUp(uiOther) && (psOther->iStorey == psWalker->iStorey) && (GetCellsApart(GetWalkCell(psOther->sPlace), GetWalkCell(psWalker->sPlace)) <= PICK_BESIDE_FAR);
}


//////////////////////////////////////////////////////////////////////////
//
// The likeliest of those who are there with them, awake and with nobody at their side.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCrimes::FindPickerBeside(uint16 uiWho)
{
	uint16	uiBy;
	uint16	uiBest;
	size	ui;

	uiBest = BEHAVIOUR_NONE;
	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiBy = mpcPeople->GetWalkers()->GetWalking(ui);
		if (IsBesideThere(uiWho, uiBy) && !mpcPeople->GetWalkers()->Get(uiBy)->bDozes && !mpcPeople->GetWalkers()->IsBeside(uiBy) && (mpcPeople->GetVisitors()->Find(uiBy) == NULL) && WouldRob(uiBy, uiWho) && (GetProneness(uiBy) > ((uiBest != BEHAVIOUR_NONE) ? GetProneness(uiBest) : 0)) && !mpcPeople->HasChildAlong(uiBy))
		{
			uiBest = uiBy;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody else who's there with them, awake and not a child.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCrimes::FindWitnessBeside(uint16 uiWho, uint16 uiAgainst)
{
	uint16	uiOther;
	size	ui;

	for (ui = 0; ui < mpcPeople->GetWalkers()->NumWalking(); ui++)
	{
		uiOther = mpcPeople->GetWalkers()->GetWalking(ui);
		if ((uiOther != uiWho) && (uiOther != uiAgainst) && (mpcPeople->GetCreature(uiOther)->uiAge >= CAG_Teen) && (mpcPeople->GetCreature(uiOther)->uiLife == CLF_Well) && !mpcPeople->GetWalkers()->Get(uiOther)->bDozes && IsBesideThere(uiWho, uiOther))
		{
			return uiOther;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Off at the next stop, or down from the platform, and on foot from there.  That's where the police run after them.
//
//////////////////////////////////////////////////////////////////////////
void CCityCrimes::SlipAway(uint16 uiWho, uint16) { mpcPeople->GetWalkers()->GetOffNext(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityCrimes::IsInTown(uint16 uiWho) { return !mpcPeople->GetVisitors()->IsOut(uiWho); }
