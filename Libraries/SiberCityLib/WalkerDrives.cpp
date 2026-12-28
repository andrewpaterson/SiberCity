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
#include "CityDrives.h"
#include "CityWalkers.h"
#include "DriveWays.h"


#define DRIVE_CODE_TICKS	40	//How long they stand at the door, tapping in its code.
#define DRIVE_OUT_TICKS		10	//One in this many of those who get out does on each tick.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetDrives(CCityDrives* pcDrives) { mpcDrives = pcDrives; }
bool CCityWalkers::IsAtVehicle(SCityWalker* psWalker) { return (psWalker->uiLeg == WK_ToVehicle) || (psWalker->uiLeg == WK_GettingIn) || (psWalker->uiLeg == WK_Driving) || (psWalker->uiLeg == WK_FromVehicle); }


//////////////////////////////////////////////////////////////////////////
//
// All of the way that's out of doors is driven instead if there's a car they can have and it's sooner, but for the walks to it and from it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::DriveInstead(SCityWalker* psWalker)
{
	SRouteLeg*		psLeg;
	SDriveChosen	sChosen;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;
	size			uiFirst;
	size			uiEnd;
	size			ui;
	int32			iTicks;
	bool			bRides;

	uiFirst = psWalker->asRoute.NumElements();
	uiEnd = 0;
	bRides = false;
	for (ui = 0; ui < psWalker->asRoute.NumElements(); ui++)
	{
		psLeg = psWalker->asRoute.Get(ui);
		if ((psLeg->uiKind == RL_Street) || (psLeg->uiKind == RL_Ride))
		{
			uiFirst = (ui < uiFirst) ? ui : uiFirst;
			uiEnd = ui + 1;
			bRides = bRides || (psLeg->uiKind == RL_Ride);
		}
	}
	if (uiFirst >= uiEnd)
	{
		return;
	}
	sFrom = GetPlaceCell(psWalker->asRoute.Get(uiFirst)->sFrom);
	sTo = GetPlaceCell(psWalker->asRoute.Get(uiEnd - 1)->sTo);
	iTicks = bRides ? mpcRoutes->GetRides()->GetTicks(sFrom, sTo) : GetCellsApart(sFrom, sTo) * WALK_CELL_TICKS;
	if (mpcDrives->Choose(GetWho(psWalker), sFrom, sTo, Lesser(iTicks, GetCellsApart(sFrom, sTo) * WALK_CELL_TICKS * 2), &sChosen))
	{
		psWalker->asRoute.RemoveRange(uiFirst, uiEnd);
		mpcRoutes->InsertDrive(&psWalker->asRoute, uiFirst, sFrom, sTo, mpcDrives->GetWays()->GetFoot(sChosen.uiFrom)->sCell, mpcDrives->GetWays()->GetFoot(sChosen.uiTo)->sCell);
		psLeg = psWalker->asRoute.Get(uiFirst + 1);
		psLeg->uiLine = sChosen.uiVehicle;
		psLeg->uiCall = sChosen.uiFrom;
		psLeg->uiCallTo = sChosen.uiTo;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the pavement to it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StartDrive(SCityWalker* psWalker)
{
	if (!IsOnFoot(psWalker))
	{
		psWalker->sPlace = mpcPaths->GetSpot(GetPlaceCell(psWalker->GetLeg()->sFrom), psWalker->sKeep);
	}
	Settle(psWalker);
	psWalker->uiLeg = WK_ToVehicle;
	psWalker->uiWaited = 0;
	psWalker->iStorey = 0;
	psWalker->iHidden = 0;
	if (!mpcDrives->IsRider(psWalker->GetLeg()->uiLine, GetWho(psWalker)))
	{
		GoWithoutIt(psWalker);
		return;
	}
	TurnToVehicle(psWalker, psWalker->GetLeg()->uiCall);
}


//////////////////////////////////////////////////////////////////////////
//
// To the turn that uiStep is on the way to where it's parked.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TurnToVehicle(SCityWalker* psWalker, uint16 uiPlace)
{
	psWalker->sNext = mpcDrives->GetWays()->GetFootTurn(uiPlace, psWalker->uiStep);
	Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody drives it after all, or it's gone without them.  They go back to the pavement, and walk.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::GoWithoutIt(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;

	psLeg = psWalker->GetLeg();
	psLeg->uiLine = CITY_NONE;
	psLeg->uiCallTo = psLeg->uiCall;
	psLeg->sTo = psLeg->sFrom;
	psWalker->asRoute.Get(psWalker->uiRoute + 1)->sFrom = psLeg->sFrom;
	psWalker->uiLeg = WK_FromVehicle;
	TurnToVehicle(psWalker, psLeg->uiCall);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of getting to it, tapping in its code, being driven or getting away from it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Drive(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	uint16		uiWho;

	psLeg = psWalker->GetLeg();
	uiWho = GetWho(psWalker);
	if ((psWalker->uiLeg != WK_FromVehicle) && !mpcDrives->IsRider(psLeg->uiLine, uiWho))
	{
		GoWithoutIt(psWalker);
		return;
	}
	switch (psWalker->uiLeg)
	{
	case WK_ToVehicle:
		if (Step(psWalker, GetPace(psWalker)) < 0)
		{
			return;
		}
		psWalker->uiStep++;
		if (psWalker->uiStep < mpcDrives->GetWays()->GetFoot(psLeg->uiCall)->iTurns)
		{
			TurnToVehicle(psWalker, psLeg->uiCall);
			return;
		}
		psWalker->uiStep--;
		psWalker->uiLeg = WK_GettingIn;
		FaceTo(psWalker, mpcDrives->GetWays()->GetVehicleAt(psLeg->uiCall));
		return;
	case WK_GettingIn:
		psWalker->uiWaited++;
		if (psWalker->uiWaited >= DRIVE_CODE_TICKS)
		{
			mpcDrives->GetIn(psLeg->uiLine, uiWho);
			psWalker->uiLeg = WK_Driving;
		}
		return;
	case WK_Driving:
		if (mpcDrives->IsThere(psLeg->uiLine) && ((miTick + uiWho) % DRIVE_OUT_TICKS == 0))
		{
			mpcDrives->Leave(psLeg->uiLine, uiWho);
			psWalker->uiLeg = WK_FromVehicle;
			psWalker->uiStep = (uint16)(mpcDrives->GetWays()->GetFoot(psLeg->uiCallTo)->iTurns - 1);
			psWalker->sPlace = mpcDrives->GetWays()->GetFootTurn(psLeg->uiCallTo, psWalker->uiStep);
			psWalker->sNext = psWalker->sPlace;
			Settle(psWalker);
		}
		return;
	default:
		if (Step(psWalker, GetPace(psWalker)) < 0)
		{
			return;
		}
		if (psWalker->uiStep == 0)
		{
			NextLeg(psWalker);
			return;
		}
		psWalker->uiStep--;
		TurnToVehicle(psWalker, psLeg->uiCallTo);
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who has been on their way for some time already has driven it all.  Returns how many of the ticks that took.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::SkipDrive(SCityWalker* psWalker, int32 iTicks)
{
	int32	iDrive;

	if ((psWalker->uiLeg == WK_FromVehicle) || !mpcDrives->IsRider(psWalker->GetLeg()->uiLine, GetWho(psWalker)))
	{
		Drive(psWalker);
		return 1;
	}
	iDrive = mpcDrives->Skip(psWalker->GetLeg()->uiLine);
	NextLeg(psWalker);
	return Lesser(iDrive, iTicks);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever they were going to drive, or to come along in, isn't theirs any more.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LeaveDrive(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	size		ui;

	for (ui = psWalker->uiRoute; (mpcDrives != NULL) && (ui < psWalker->asRoute.NumElements()); ui++)
	{
		psLeg = psWalker->asRoute.Get(ui);
		if ((psLeg->uiKind == RL_Drive) && (psLeg->uiLine != CITY_NONE))
		{
			mpcDrives->Leave(psLeg->uiLine, GetWho(psWalker));
		}
	}
}

