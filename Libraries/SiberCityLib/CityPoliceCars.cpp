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


#define COMES_FROM_CAR		60		//Game cells from an officer that their car is, and they still take it.
#define HELD_LOOKS			20		//Ticks between looks at whether whoever's caught is to go by car.
#define BROUGHT_ON_FOOT		70		//Game cells that somebody's walked to the prison.
#define COMES_WITH_CAR		30		//Minutes later that they may be there, as whoever's caught can be brought in by car.


//////////////////////////////////////////////////////////////////////////
//
// Whether they're an officer who's after somebody and hasn't caught them yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCases::IsChasing(uint16 uiWho)
{
	return (uiWho != BEHAVIOUR_NONE) && IsArrestTask(mpcPeople->GetTaskOf(uiWho)) && (mpcPeople->GetThem(uiWho) != BEHAVIOUR_NONE) && (FindOf(mpcPeople->GetThem(uiWho), CS_Caught) == NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've been told to go to somebody, whom they're to catch, to keep alive or to stand by.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCases::IsSent(uint16 uiWho)
{
	uint16	uiTask;

	uiTask = mpcPeople->GetTaskOf(uiWho);
	return IsArrestTask(uiTask) || (uiTask == PTA_KeepBack) || (uiTask == PTA_Enforce) || (uiTask == PTA_GiveAid) || (uiTask == PTA_StandBy);
}


//////////////////////////////////////////////////////////////////////////
//
// And that it can't wait.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHurryingTo(uint16 uiWho) { return GetCases()->IsChasing(uiWho) || ((uiWho != BEHAVIOUR_NONE) && ((GetTaskOf(uiWho) == PTA_GiveAid) || (GetTaskOf(uiWho) == PTA_Enforce)) && IsGoing(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// Those with a car near them may be there sooner by that, and have it for the way back.  They'd run to it, so it's as far as somebody
// could walk in twice the time.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCases::GetComing(uint16 uiOfficer, SPlace sTo)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sFrom;
	uint16			uiVehicle;
	uint16			uiWalk;
	int32			iTicks;

	uiWalk = CPersonCases::GetComing(uiOfficer, sTo);
	uiVehicle = mpcPeople->GetVehicles()->GetOfPost(mpcPeople->GetPerson(uiOfficer)->uiPost);
	if ((uiVehicle == BEHAVIOUR_NONE) || (mpcPeople->GetDrives()->GetWays() == NULL))
	{
		return uiWalk;
	}
	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	sFrom = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiOfficer));
	if (GetCellsApart(sFrom, SInt32Vec2(psPlace->uiX, psPlace->uiY)) > COMES_FROM_CAR)
	{
		return uiWalk;
	}
	iTicks = mpcPeople->GetDrives()->ReckonCall(uiVehicle, sFrom, mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(sTo));
	if (iTicks == INT32_MAX)
	{
		return uiWalk;
	}
	iTicks = Lesser(iTicks * RUN_FASTER / TICKS_IN_MINUTE, (int32)uiWalk);
	return (uint16)Greater(iTicks - COMES_WITH_CAR, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// By the streets that there are, at a run, or in a car if they've one near them that's sooner.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetRunThere(uint16 uiWho, SPlace sTo)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sFrom;
	SInt32Vec2		sStreet;
	uint16			uiVehicle;
	int32			iTicks;
	int32			iDriven;

	sFrom = msParts.pcWays->GetDoors()->GetStreetCell(GetPlace(uiWho));
	sStreet = msParts.pcWays->GetDoors()->GetStreetCell(sTo);
	msParts.pcPaths->GetMeasures()->Measure(sStreet);
	iTicks = (int32)msParts.pcPaths->GetMeasures()->GetMeasured(sFrom) * WALK_CELL_TICKS / RUN_FASTER;
	uiVehicle = mcVehicles.GetOfPost(GetPerson(uiWho)->uiPost);
	if ((uiVehicle != BEHAVIOUR_NONE) && (mcDrives.GetWays() != NULL))
	{
		psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace);
		if (GetCellsApart(sFrom, SInt32Vec2(psPlace->uiX, psPlace->uiY)) <= COMES_FROM_CAR)
		{
			iDriven = mcDrives.ReckonCall(uiVehicle, sFrom, sStreet);
			iTicks = Lesser(iTicks, iDriven);
		}
	}
	return (uint16)Lesser(iTicks / TICKS_IN_MINUTE, (int32)UINT16_MAX);
}


//////////////////////////////////////////////////////////////////////////
//
// The car that whoever's held is brought in: what the officer who has them has taken.  BEHAVIOUR_NONE if they go on foot.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCases::GetHeldIn(uint16 uiWho)
{
	SCase*	psCase;
	uint16	uiVehicle;

	psCase = FindOf(uiWho, CS_Caught);
	if ((psCase == NULL) || (psCase->uiOfficer == BEHAVIOUR_NONE) || !IsArrestTask(mpcPeople->GetTaskOf(psCase->uiOfficer)) || (mpcPeople->GetThem(psCase->uiOfficer) != uiWho) || (mpcPeople->GetPerson(psCase->uiOfficer)->uiPost == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	uiVehicle = mpcPeople->GetVehicles()->GetOfPost(mpcPeople->GetPerson(psCase->uiOfficer)->uiPost);
	return ((uiVehicle != BEHAVIOUR_NONE) && (mpcPeople->GetDrives()->GetDriver(uiVehicle) == psCase->uiOfficer)) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's caught sets out for the car once the officer has taken it.  False if they go on foot.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCases::SeatHeld(SCase* psCase)
{
	uint16	uiVehicle;
	uint16	uiWho;

	uiWho = psCase->uiWho;
	uiVehicle = GetHeldIn(uiWho);
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		return false;
	}
	mpcPeople->GetWalkers()->GetCompany()->SetPaceMost(uiWho, 0);		//Neither waits for the other on the way.
	mpcPeople->GetWalkers()->GetCompany()->SetPaceMost(psCase->uiOfficer, 0);
	if (mpcPeople->GetTicks() % HELD_LOOKS == 0)
	{
		mpcPeople->GetChildren()->TurnTo(uiVehicle, uiWho);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// On foot if it isn't far, or in a car of theirs that's near.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCases::CanBringThere(uint16 uiOfficer, SPlace sTo)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sFrom;
	uint16			uiVehicle;

	if (uiOfficer == BEHAVIOUR_NONE)
	{
		return false;
	}
	sFrom = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiOfficer));
	if (GetCellsApart(sFrom, mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(sTo)) <= BROUGHT_ON_FOOT)
	{
		return true;
	}
	uiVehicle = mpcPeople->GetVehicles()->GetOfPost(mpcPeople->GetPerson(uiOfficer)->uiPost);
	if ((uiVehicle == BEHAVIOUR_NONE) || (mpcPeople->GetDrives()->GetWays() == NULL))
	{
		return false;
	}
	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	return GetCellsApart(sFrom, SInt32Vec2(psPlace->uiX, psPlace->uiY)) <= COMES_FROM_CAR;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever of the police is at work, has a car standing by them and isn't after anybody: the one who'd be there soonest.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCases::FindFetcher(SPlace sPlace)
{
	SInt32Vec2	sTo;
	uint16		uiPost;
	uint16		uiWho;
	uint16		uiVehicle;
	uint16		uiFound;
	int32		iTicks;
	int32		iBest;

	uiFound = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	sTo = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(sPlace);
	for (uiPost = 0; (uiPost < mpcPeople->GetWork()->Num()) && (mpcPeople->GetDrives()->GetWays() != NULL); uiPost++)
	{
		uiWho = mpcPeople->GetWork()->GetAtWork(uiPost);
		uiVehicle = mpcPeople->GetVehicles()->GetOfPost(uiPost);
		if ((uiWho == BEHAVIOUR_NONE) || (uiVehicle == BEHAVIOUR_NONE) || (mpcPeople->GetWork()->Get(uiPost)->uiDress != PDR_Police) || mpcPeople->GetCrimes()->IsBusyWithLaw(uiWho) || IsSent(uiWho))
		{
			continue;
		}
		iTicks = mpcPeople->GetDrives()->ReckonCall(uiVehicle, mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiWho)), sTo);
		if (iTicks < iBest)
		{
			iBest = iTicks;
			uiFound = uiWho;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Not in a car on the road, nor on a bus or a train between stops.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCases::MayBeCaught(uint16 uiWho) { return !mpcPeople->GetWalkers()->IsWalking(uiWho) || (!mpcPeople->GetWalkers()->IsAboard(uiWho) && !mpcPeople->GetWalkers()->GetDriving()->IsInVehicle(uiWho)); }

