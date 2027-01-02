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
#include "WalkerDriving.h"
#include "DriveWays.h"


#define DRIVE_CODE_TICKS	40	//How long they stand at the door, tapping in its code.
#define DRIVE_BACK_TICKS	50	//Or at its back.
#define DRIVE_OUT_TICKS		10	//One in this many of those who get out does on each tick.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::Init(CCityWalkers* pcWalkers)
{
	mpcWalkers = pcWalkers;
}
bool CWalkerDriving::IsAtVehicle(SCityWalker* psWalker) { return (psWalker->uiLeg == WK_ToVehicle) || (psWalker->uiLeg == WK_GettingIn) || (psWalker->uiLeg == WK_Driving) || (psWalker->uiLeg == WK_FromVehicle); }


//////////////////////////////////////////////////////////////////////////
//
// All of the way that's out of doors is driven instead if there's a car they can have and it's sooner, but for the walks to it and from it.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::DriveInstead(SCityWalker* psWalker)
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
	iTicks = bRides ? mpcWalkers->GetRoutes()->GetRides()->GetTicksNow(mpcWalkers->GetRoutes()->GetRides()->GetWays()->GetTicks(sFrom, sTo)) : GetCellsApart(sFrom, sTo) * WALK_CELL_TICKS;
	if (mpcWalkers->GetDrives()->Choose(mpcWalkers->GetWho(psWalker), sFrom, sTo, Lesser(iTicks, GetCellsApart(sFrom, sTo) * WALK_CELL_TICKS * 2), &sChosen))
	{
		AddDrive(psWalker, &sChosen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On foot to what they've chosen, in it, and on foot from there.
//
//////////////////////////////////////////////////////////////////////////
size CWalkerDriving::AddDrive(SCityWalker* psWalker, SDriveChosen* psChosen)
{
	SRouteLeg*	psLeg;
	size		uiDrive;

	uiDrive = mpcWalkers->GetRoutes()->PlanDrive(&psWalker->asRoute, psWalker->sFrom, psWalker->sGoal, GetFoot(psChosen->uiFrom), GetFoot(psChosen->uiTo), !psWalker->bGoods);
	psLeg = psWalker->asRoute.Get(uiDrive);
	psLeg->uiLine = psChosen->uiVehicle;
	psLeg->uiCall = psChosen->uiFrom;
	psLeg->uiCallTo = psChosen->uiTo;
	return uiDrive;
}
SInt32Vec2 CWalkerDriving::GetFoot(uint16 uiPlace) { return mpcWalkers->GetDrives()->GetWays()->GetFeet()->Get(uiPlace)->sCell; }


//////////////////////////////////////////////////////////////////////////
//
// From the pavement to it.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::Start(SCityWalker* psWalker)
{
	if (!mpcWalkers->IsOnFoot(psWalker))
	{
		psWalker->sPlace = mpcWalkers->GetPaths()->GetRoom()->GetSpot(GetPlaceCell(psWalker->GetLeg()->sFrom), psWalker->sKeep);
	}
	mpcWalkers->Settle(psWalker);
	psWalker->uiLeg = WK_ToVehicle;
	psWalker->uiWaited = 0;
	psWalker->iStorey = 0;
	psWalker->iHidden = 0;
	psWalker->bStowed = false;
	if (!mpcWalkers->GetDrives()->IsRider(psWalker->GetLeg()->uiLine, mpcWalkers->GetWho(psWalker)))
	{
		GoWithoutIt(psWalker);
		return;
	}
	psWalker->uiBack = mpcWalkers->GetDrives()->GetBackUse(psWalker->GetLeg()->uiLine, mpcWalkers->GetWho(psWalker));
	TurnTo(psWalker, psWalker->GetLeg()->uiCall);
}


//////////////////////////////////////////////////////////////////////////
//
// To the turn that uiStep is on the way to where it's parked.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::TurnTo(SCityWalker* psWalker, uint16 uiPlace)
{
	psWalker->sNext = mpcWalkers->GetDrives()->GetWays()->GetFeet()->GetTurn(uiPlace, psWalker->uiStep);
	mpcWalkers->Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody drives it after all, or it's gone without them.  They go back to the pavement, and walk.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::GoWithoutIt(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;

	psWalker->bStowed = false;
	psLeg = psWalker->GetLeg();
	psLeg->uiLine = CITY_NONE;
	psLeg->uiCallTo = psLeg->uiCall;
	psLeg->sTo = psLeg->sFrom;
	mpcWalkers->GetRoutes()->PlanRest(&psWalker->asRoute, psWalker->uiRoute, psWalker->sGoal);
	psWalker->uiLeg = WK_FromVehicle;
	TurnTo(psWalker, psWalker->GetLeg()->uiCall);
}


//////////////////////////////////////////////////////////////////////////
//
// At its door, or at its back if that's uiStep.  Whoever has put something in there goes round to the door.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::GetIn(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	int32		iTurns;
	int32		iTicks;
	bool		bBack;

	psLeg = psWalker->GetLeg();
	iTurns = mpcWalkers->GetDrives()->GetWays()->GetFeet()->Get(psLeg->uiCall)->iTurns;
	bBack = psWalker->uiStep == iTurns;
	iTicks = bBack ? DRIVE_BACK_TICKS : DRIVE_CODE_TICKS;
	psWalker->uiWaited++;
	if (mpcWalkers->GetDrives()->HasDoors(psLeg->uiLine) && (bBack || (psWalker->uiWaited >= iTicks - VEHICLE_DOOR_TICKS)))
	{
		mpcWalkers->GetDrives()->GetDoors()->Want(psLeg->uiLine, (uint8)(bBack ? VD_Back : VD_Side));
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
		TurnTo(psWalker, psLeg->uiCall);
		return;
	}
	mpcWalkers->GetDrives()->GetIn(psLeg->uiLine, mpcWalkers->GetWho(psWalker));
	psWalker->uiLeg = WK_Driving;
}


//////////////////////////////////////////////////////////////////////////
//
// One after another, once it stands where it was driven to and its door's open.  Whoever leaves the city doesn't.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::GetOut(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	uint8		uiDoor;
	bool		bDoors;

	psLeg = psWalker->GetLeg();
	if (!mpcWalkers->GetDrives()->IsThere(psLeg->uiLine) || psWalker->bLeaves)
	{
		return;
	}
	if ((psWalker->uiBack == BU_None) && (mpcWalkers->GetDrives()->GetBackUse(psLeg->uiLine, mpcWalkers->GetWho(psWalker)) == BU_Goods))
	{
		psWalker->uiBack = BU_Goods;		//It was in there already.
		psWalker->bStowed = true;
	}
	uiDoor = (uint8)((psWalker->uiBack == BU_Patient) ? VD_Back : VD_Side);
	bDoors = mpcWalkers->GetDrives()->HasDoors(psLeg->uiLine);
	if (bDoors)
	{
		mpcWalkers->GetDrives()->GetDoors()->Want(psLeg->uiLine, uiDoor);
	}
	if ((bDoors && !mpcWalkers->GetDrives()->GetDoors()->IsWide(psLeg->uiLine, uiDoor)) || ((mpcWalkers->GetTick() + mpcWalkers->GetWho(psWalker)) % DRIVE_OUT_TICKS != 0))
	{
		return;
	}
	mpcWalkers->GetDrives()->Leave(psLeg->uiLine, mpcWalkers->GetWho(psWalker));
	psWalker->uiLeg = WK_FromVehicle;
	psWalker->uiWaited = 0;
	psWalker->uiStep = (uint16)(mpcWalkers->GetDrives()->GetWays()->GetFeet()->Get(psLeg->uiCallTo)->iTurns - ((uiDoor == VD_Back) ? 0 : 1));
	psWalker->sPlace = mpcWalkers->GetDrives()->GetWays()->GetFeet()->GetTurn(psLeg->uiCallTo, psWalker->uiStep);
	psWalker->sNext = psWalker->sPlace;
	mpcWalkers->Settle(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// They've got to a turn, and what they brought is still in the back.  False once they have it, or if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDriving::TakeOut(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	int32		iTurns;

	if (!psWalker->bStowed)
	{
		return false;
	}
	psLeg = psWalker->GetLeg();
	iTurns = mpcWalkers->GetDrives()->GetWays()->GetFeet()->Get(psLeg->uiCallTo)->iTurns;
	if (psWalker->uiStep != iTurns)
	{
		psWalker->uiStep = (uint16)iTurns;
		TurnTo(psWalker, psLeg->uiCallTo);
		return true;
	}
	if (psWalker->uiWaited == 0)
	{
		mpcWalkers->FaceSquare(psWalker, mpcWalkers->GetDrives()->GetWays()->GetFeet()->GetVehicleAt(psLeg->uiCallTo));
	}
	psWalker->uiWaited++;
	mpcWalkers->GetDrives()->GetDoors()->Want(psLeg->uiLine, VD_Back);
	psWalker->bStowed = psWalker->uiWaited < DRIVE_BACK_TICKS;
	if (!psWalker->bStowed)
	{
		mpcWalkers->GetDrives()->TakeFromBack(psLeg->uiLine, mpcWalkers->GetWho(psWalker));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// While they put something in there or take it out, or are about to be lifted in.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDriving::IsAtBack(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = mpcWalkers->Get(uiWho);
	if (!mpcWalkers->IsWalking(uiWho) || (psWalker->uiBack == BU_None) || (psWalker->uiWaited == 0))
	{
		return false;
	}
	if (psWalker->uiLeg == WK_FromVehicle)
	{
		return psWalker->bStowed;
	}
	return (psWalker->uiLeg == WK_GettingIn) && (psWalker->uiStep == mpcWalkers->GetDrives()->GetWays()->GetFeet()->Get(psWalker->GetLeg()->uiCall)->iTurns);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of getting to it, tapping in its code, being driven or getting away from it.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::Drive(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	int32		iTurns;

	psLeg = psWalker->GetLeg();
	if ((psWalker->uiLeg != WK_FromVehicle) && !mpcWalkers->GetDrives()->IsRider(psLeg->uiLine, mpcWalkers->GetWho(psWalker)))
	{
		if (!mpcWalkers->GetDrives()->GetWays()->GetEnd(psLeg->uiCall)->bOutside)		//Or else they never came into the city.
		{
			GoWithoutIt(psWalker);
		}
		return;
	}
	switch (psWalker->uiLeg)
	{
	case WK_ToVehicle:
		if (mpcWalkers->Step(psWalker, mpcWalkers->GetPace(psWalker)) < 0)
		{
			return;
		}
		psWalker->uiStep++;
		iTurns = mpcWalkers->GetDrives()->GetWays()->GetFeet()->Get(psLeg->uiCall)->iTurns;
		if ((psWalker->uiStep < iTurns) || ((psWalker->uiStep == iTurns) && (psWalker->uiBack != BU_None) && !psWalker->bStowed))
		{
			TurnTo(psWalker, psLeg->uiCall);
			return;
		}
		psWalker->uiStep--;
		psWalker->uiLeg = WK_GettingIn;
		mpcWalkers->FaceSquare(psWalker, mpcWalkers->GetDrives()->GetWays()->GetFeet()->GetVehicleAt(psLeg->uiCall));
		return;
	case WK_GettingIn:
		GetIn(psWalker);
		return;
	case WK_Driving:
		GetOut(psWalker);
		return;
	default:
		if ((mpcWalkers->Step(psWalker, mpcWalkers->GetPace(psWalker)) < 0) || TakeOut(psWalker))
		{
			return;
		}
		if (psWalker->uiStep == 0)
		{
			mpcWalkers->NextLeg(psWalker);
			return;
		}
		psWalker->uiStep--;
		TurnTo(psWalker, psLeg->uiCallTo);
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who has been on their way for some time already has driven it all.  Returns how many of the ticks that took.
//
//////////////////////////////////////////////////////////////////////////
int32 CWalkerDriving::Skip(SCityWalker* psWalker, int32 iTicks)
{
	int32	iDrive;

	if ((psWalker->uiLeg == WK_FromVehicle) || !mpcWalkers->GetDrives()->IsRider(psWalker->GetLeg()->uiLine, mpcWalkers->GetWho(psWalker)))
	{
		Drive(psWalker);
		return 1;
	}
	iDrive = mpcWalkers->GetDrives()->Skip(psWalker->GetLeg()->uiLine);
	mpcWalkers->GetDrives()->TakeFromBack(psWalker->GetLeg()->uiLine, mpcWalkers->GetWho(psWalker));
	psWalker->bStowed = false;
	mpcWalkers->NextLeg(psWalker);
	return Lesser(iDrive, iTicks);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever they were going to drive, or to come along in, isn't theirs any more.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::Leave(SCityWalker* psWalker)
{
	SRouteLeg*	psLeg;
	size		ui;

	psWalker->bStowed = false;
	for (ui = psWalker->uiRoute; (mpcWalkers->GetDrives() != NULL) && (ui < psWalker->asRoute.NumElements()); ui++)
	{
		psLeg = psWalker->asRoute.Get(ui);
		if ((psLeg->uiKind == RL_Drive) && (psLeg->uiLine != CITY_NONE))
		{
			mpcWalkers->GetDrives()->Leave(psLeg->uiLine, mpcWalkers->GetWho(psWalker));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell of the streets that whoever's in one walks to from where it stops, outside where they're going.  False if they're in none.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDriving::GetGoal(uint16 uiWho, SInt32Vec2* psDest)
{
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;
	size			ui;

	if (!IsInVehicle(uiWho))
	{
		return false;
	}
	psWalker = mpcWalkers->Get(uiWho);
	for (ui = psWalker->uiRoute + 1; ui < psWalker->asRoute.NumElements(); ui++)
	{
		psLeg = psWalker->asRoute.Get(ui);
		if (psLeg->uiKind == RL_Street)
		{
			*psDest = GetPlaceCell(psLeg->sTo);		//They may go through a building on the way.
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What they're in stops in another place than it was going to, and they walk from there.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::GoElsewhere(uint16 uiWho, uint16 uiPlace)
{
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;

	if (!IsInVehicle(uiWho))
	{
		return;
	}
	psWalker = mpcWalkers->Get(uiWho);
	psLeg = psWalker->GetLeg();
	psLeg->uiCallTo = uiPlace;
	psLeg->sTo = GetStreetPlace(GetFoot(uiPlace));
	mpcWalkers->GetRoutes()->PlanRest(&psWalker->asRoute, psWalker->uiRoute, psWalker->sGoal);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody from outside the city is on their way into it, to somewhere that they walk to from where it's parked.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::ComeIn(uint16 uiWho, SDriveChosen* psChosen, SInt32Vec2 sGoal)
{
	SCityWalker*	psWalker;

	psWalker = mpcWalkers->MakeReady(uiWho, GetStreetPlace(GetFoot(psChosen->uiFrom)), GetStreetPlace(sGoal));
	psWalker->uiRoute = (uint16)AddDrive(psWalker, psChosen);
	mpcWalkers->GetDrives()->Take(uiWho, psChosen);
	mpcWalkers->GetDrives()->GetIn(psChosen->uiVehicle, uiWho);
	psWalker->uiBack = BU_None;
	psWalker->bStowed = false;
	psWalker->uiLeg = WK_Driving;
}
bool CWalkerDriving::HasGotOut(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = mpcWalkers->Get(uiWho);
	return mpcWalkers->IsWalking(uiWho) && (psWalker->uiRoute > 0) && (psWalker->asRoute.Get(psWalker->uiRoute - 1)->uiKind == RL_Drive);
}


//////////////////////////////////////////////////////////////////////////
//
// From where they are to it, and out of the city.  They stay in it until they're stopped, which is once HasLeftCity's so.  If it doesn't get on to the
// road they get out again.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDriving::LeaveCity(uint16 uiWho, SDriveChosen* psChosen, SInt32Vec2 sFrom)
{
	SCityWalker*	psWalker;

	psWalker = mpcWalkers->MakeReady(uiWho, GetStreetPlace(sFrom), GetStreetPlace(GetFoot(psChosen->uiTo)));
	AddDrive(psWalker, psChosen);
	mpcWalkers->GetDrives()->Take(uiWho, psChosen);
	psWalker->bLeaves = true;
	mpcWalkers->StartLeg(psWalker, 0);
}
bool CWalkerDriving::HasLeftCity(uint16 uiWho) { return IsInVehicle(uiWho) && mpcWalkers->Get(uiWho)->bLeaves && mpcWalkers->GetDrives()->IsThere(mpcWalkers->Get(uiWho)->GetLeg()->uiLine); }


//////////////////////////////////////////////////////////////////////////
//
// What they wait at, if they've stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDriving::IsGettingIn(uint16 uiWho) { return mpcWalkers->IsWalking(uiWho) && (mpcWalkers->Get(uiWho)->uiLeg == WK_GettingIn); }
bool CWalkerDriving::IsStowed(uint16 uiWho) { return mpcWalkers->IsWalking(uiWho) && mpcWalkers->Get(uiWho)->bStowed; }
bool CWalkerDriving::IsInVehicle(uint16 uiWho) { return mpcWalkers->IsWalking(uiWho) && (mpcWalkers->Get(uiWho)->uiLeg == WK_Driving); }

