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
#define COMES_WITH_CAR		30		//Minutes later that they may be there, as whoever's caught can be brought in by car.


//////////////////////////////////////////////////////////////////////////
//
// Whether they're an officer who's after somebody and hasn't caught them yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsChasing(uint16 uiWho)
{
	return (uiWho != BEHAVIOUR_NONE) && IsArrestTask(GetTaskOf(uiWho)) && (GetThem(uiWho) != BEHAVIOUR_NONE) && (FindCaseOf(GetThem(uiWho), CS_Caught) == NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've been told to go to somebody, whom they're to catch, to keep alive or to stand by.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsSent(uint16 uiWho)
{
	uint16	uiTask;

	uiTask = GetTaskOf(uiWho);
	return IsArrestTask(uiTask) || (uiTask == PTA_GiveAid) || (uiTask == PTA_StandBy);
}


//////////////////////////////////////////////////////////////////////////
//
// And that it can't wait.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHurryingTo(uint16 uiWho) { return IsChasing(uiWho) || ((uiWho != BEHAVIOUR_NONE) && (GetTaskOf(uiWho) == PTA_GiveAid) && IsGoing(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// Those with a car near them may be there sooner by that, and have it for the way back.  They'd run to it, so it's as far as somebody
// could walk in twice the time.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetComing(uint16 uiOfficer, SPlace sTo)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sFrom;
	uint16			uiVehicle;
	uint16			uiWalk;
	int32			iTicks;

	uiWalk = CPersonWorld::GetComing(uiOfficer, sTo);
	uiVehicle = mcVehicles.GetOfPost(GetPerson(uiOfficer)->uiPost);
	if ((uiVehicle == BEHAVIOUR_NONE) || (mcDrives.GetWays() == NULL))
	{
		return uiWalk;
	}
	psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace);
	sFrom = msParts.pcWays->GetStreetCell(GetPlace(uiOfficer));
	if (GetCellsApart(sFrom, SInt32Vec2(psPlace->uiX, psPlace->uiY)) > COMES_FROM_CAR)
	{
		return uiWalk;
	}
	iTicks = mcDrives.ReckonCall(uiVehicle, sFrom, msParts.pcWays->GetStreetCell(sTo));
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

	sFrom = msParts.pcWays->GetStreetCell(GetPlace(uiWho));
	sStreet = msParts.pcWays->GetStreetCell(sTo);
	msParts.pcPaths->Measure(sStreet);
	iTicks = (int32)msParts.pcPaths->GetMeasured(sFrom) * WALK_CELL_TICKS / RUN_FASTER;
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
uint16 CCityBehaviour::GetHeldIn(uint16 uiWho)
{
	SCase*	psCase;
	uint16	uiVehicle;

	psCase = FindCaseOf(uiWho, CS_Caught);
	if ((psCase == NULL) || (psCase->uiOfficer == BEHAVIOUR_NONE) || !IsArrestTask(GetTaskOf(psCase->uiOfficer)) || (GetThem(psCase->uiOfficer) != uiWho) || (GetPerson(psCase->uiOfficer)->uiPost == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	uiVehicle = mcVehicles.GetOfPost(GetPerson(psCase->uiOfficer)->uiPost);
	return ((uiVehicle != BEHAVIOUR_NONE) && (mcDrives.GetDriver(uiVehicle) == psCase->uiOfficer)) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's caught sets out for the car once the officer has taken it.  False if they go on foot.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::SeatHeld(SCase* psCase)
{
	uint16	uiVehicle;
	uint16	uiWho;

	uiWho = psCase->uiWho;
	uiVehicle = GetHeldIn(uiWho);
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		return false;
	}
	mcWalkers.SetPaceMost(uiWho, 0);		//Neither waits for the other on the way.
	mcWalkers.SetPaceMost(psCase->uiOfficer, 0);
	if ((mcDrives.GetState(uiVehicle) == DR_Taken) && !mcDrives.IsRider(uiVehicle, uiWho) && mcWalkers.IsWalking(uiWho) && !mcWalkers.IsCrossing(uiWho) && !mcWalkers.IsAboard(uiWho) && (muiTicks % HELD_LOOKS == 0))
	{
		SetPlace(uiWho, mcWalkers.GetPlace(uiWho));
		mcWalkers.Stop(uiWho);
		Follow(uiWho);
	}
	return true;
}
