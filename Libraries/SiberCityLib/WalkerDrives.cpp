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
#define DRIVE_BACK_TICKS	50	//Or at its back.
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
	iTicks = bRides ? mpcRoutes->GetRides()->GetTicksNow(mpcRoutes->GetRides()->GetTicks(sFrom, sTo)) : GetCellsApart(sFrom, sTo) * WALK_CELL_TICKS;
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
	psWalker->bStowed = false;
	if (!mpcDrives->IsRider(psWalker->GetLeg()->uiLine, GetWho(psWalker)))
	{
		GoWithoutIt(psWalker);
		return;
	}
	psWalker->uiBack = mpcDrives->GetBackUse(psWalker->GetLeg()->uiLine, GetWho(psWalker));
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

	psWalker->bStowed = false;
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
// At its door, or at its back if that's uiStep.  Whoever has put something in there goes round to the door.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::GetIn(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	int32		iTurns;
	int32		iTicks;
	bool		bBack;

	psLeg = psWalker->GetLeg();
	iTurns = mpcDrives->GetWays()->GetFoot(psLeg->uiCall)->iTurns;
	bBack = psWalker->uiStep == iTurns;
	iTicks = bBack ? DRIVE_BACK_TICKS : DRIVE_CODE_TICKS;
	psWalker->uiWaited++;
	if (mpcDrives->HasDoors(psLeg->uiLine) && (bBack || (psWalker->uiWaited >= iTicks - VEHICLE_DOOR_TICKS)))
	{
		mpcDrives->GetDoors()->Want(psLeg->uiLine, (uint8)(bBack ? VD_Back : VD_Side));
	}
	if (psWalker->uiWaited < iTicks)
	{
		return;
	}
	if (bBack && (psWalker->uiBack == BU_Goods))
	{
		psWalker->bStowed = true;
		psWalker->uiWaited = 0;
		psWalker->uiStep = (uint16)(iTurns - 1);
		psWalker->uiLeg = WK_ToVehicle;
		TurnToVehicle(psWalker, psLeg->uiCall);
		return;
	}
	mpcDrives->GetIn(psLeg->uiLine, GetWho(psWalker));
	psWalker->uiLeg = WK_Driving;
}


//////////////////////////////////////////////////////////////////////////
//
// One after another, once it stands where it was driven to and its door's open.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::GetOut(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	uint8		uiDoor;
	bool		bDoors;

	psLeg = psWalker->GetLeg();
	if (!mpcDrives->IsThere(psLeg->uiLine))
	{
		return;
	}
	if ((psWalker->uiBack == BU_None) && (mpcDrives->GetBackUse(psLeg->uiLine, GetWho(psWalker)) == BU_Goods))
	{
		psWalker->uiBack = BU_Goods;		//It was in there already.
		psWalker->bStowed = true;
	}
	uiDoor = (uint8)((psWalker->uiBack == BU_Patient) ? VD_Back : VD_Side);
	bDoors = mpcDrives->HasDoors(psLeg->uiLine);
	if (bDoors)
	{
		mpcDrives->GetDoors()->Want(psLeg->uiLine, uiDoor);
	}
	if ((bDoors && !mpcDrives->GetDoors()->IsWide(psLeg->uiLine, uiDoor)) || ((miTick + GetWho(psWalker)) % DRIVE_OUT_TICKS != 0))
	{
		return;
	}
	mpcDrives->Leave(psLeg->uiLine, GetWho(psWalker));
	psWalker->uiLeg = WK_FromVehicle;
	psWalker->uiWaited = 0;
	psWalker->uiStep = (uint16)(mpcDrives->GetWays()->GetFoot(psLeg->uiCallTo)->iTurns - ((uiDoor == VD_Back) ? 0 : 1));
	psWalker->sPlace = mpcDrives->GetWays()->GetFootTurn(psLeg->uiCallTo, psWalker->uiStep);
	psWalker->sNext = psWalker->sPlace;
	Settle(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// They've got to a turn, and what they brought is still in the back.  False once they have it, or if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::TakeOut(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	int32		iTurns;

	if (!psWalker->bStowed)
	{
		return false;
	}
	psLeg = psWalker->GetLeg();
	iTurns = mpcDrives->GetWays()->GetFoot(psLeg->uiCallTo)->iTurns;
	if (psWalker->uiStep != iTurns)
	{
		psWalker->uiStep = (uint16)iTurns;
		TurnToVehicle(psWalker, psLeg->uiCallTo);
		return true;
	}
	if (psWalker->uiWaited == 0)
	{
		FaceSquare(psWalker, mpcDrives->GetWays()->GetVehicleAt(psLeg->uiCallTo));
	}
	psWalker->uiWaited++;
	mpcDrives->GetDoors()->Want(psLeg->uiLine, VD_Back);
	psWalker->bStowed = psWalker->uiWaited < DRIVE_BACK_TICKS;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// While they put something in there or take it out, or are about to be lifted in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsAtBack(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	if (!IsWalking(uiWho) || (psWalker->uiBack == BU_None) || (psWalker->uiWaited == 0))
	{
		return false;
	}
	if (psWalker->uiLeg == WK_FromVehicle)
	{
		return psWalker->bStowed;
	}
	return (psWalker->uiLeg == WK_GettingIn) && (psWalker->uiStep == mpcDrives->GetWays()->GetFoot(psWalker->GetLeg()->uiCall)->iTurns);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of getting to it, tapping in its code, being driven or getting away from it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Drive(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	int32		iTurns;

	psLeg = psWalker->GetLeg();
	if ((psWalker->uiLeg != WK_FromVehicle) && !mpcDrives->IsRider(psLeg->uiLine, GetWho(psWalker)))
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
		iTurns = mpcDrives->GetWays()->GetFoot(psLeg->uiCall)->iTurns;
		if ((psWalker->uiStep < iTurns) || ((psWalker->uiStep == iTurns) && (psWalker->uiBack != BU_None) && !psWalker->bStowed))
		{
			TurnToVehicle(psWalker, psLeg->uiCall);
			return;
		}
		psWalker->uiStep--;
		psWalker->uiLeg = WK_GettingIn;
		FaceSquare(psWalker, mpcDrives->GetWays()->GetVehicleAt(psLeg->uiCall));
		return;
	case WK_GettingIn:
		GetIn(psWalker);
		return;
	case WK_Driving:
		GetOut(psWalker);
		return;
	default:
		if ((Step(psWalker, GetPace(psWalker)) < 0) || TakeOut(psWalker))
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
	psWalker->bStowed = false;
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

	psWalker->bStowed = false;
	for (ui = psWalker->uiRoute; (mpcDrives != NULL) && (ui < psWalker->asRoute.NumElements()); ui++)
	{
		psLeg = psWalker->asRoute.Get(ui);
		if ((psLeg->uiKind == RL_Drive) && (psLeg->uiLine != CITY_NONE))
		{
			mpcDrives->Leave(psLeg->uiLine, GetWho(psWalker));
		}
	}
}

