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
#include "TrafficOvertaking.h"
#include "SavedItems.h"
#include "CityTraffic.h"
#include "TrafficSpeeds.h"


#define CHANGE_EVERY			4		//Ticks from when somebody thinks of changing lane until they do again.
#define CHANGE_FROM				(3 * TRAFFIC_CELL)	//How far along a lane it's done at the earliest,
#define CHANGE_TO				(12 * TRAFFIC_CELL)	//and how much of it is left at least: enough to be all in the other one by its end.
#define CHANGE_BACK_TO			(24 * TRAFFIC_CELL)	//And for whoever only means to go past somebody, to have done that.
#define CHANGE_ACROSS			2		//How much further it goes on than to the side.
#define CHANGE_CLEAR			200		//Between it and what it leaves behind it in its old lane, side by side: its tail is out to there while its nose is turned.
#define CHANGE_APART			(10 * TRAFFIC_CELL)	//Nobody changes this near another that does, or a scooter between the lanes,
#define CHANGE_URGENT			(40 * TRAFFIC_CELL)	//or one with its lights on.
#define OVERTAKE_SEEN			(8 * TRAFFIC_CELL)	//Whoever's slower is this near, and what it takes to brake,
#define OVERTAKE_SLOWER			88		//of 100 as fast as the one behind could go, or less.
#define OVERTAKE_MORE			(3 * TRAFFIC_CELL)	//How much more room there is by the middle.
#define KERB_FREE				(14 * TRAFFIC_CELL)	//As much room by the kerb brings them back.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficOvertaking::Init(CCityTraffic* pcTraffic)
{
	mpcTraffic = pcTraffic;
	mpcNetwork = pcTraffic->GetNetwork();
	mauiChanging.Init();
	miChanges = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficOvertaking::Kill(void)
{
	mauiChanging.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &mauiChanging) && pcFile->WriteInt32(miChanges); }
bool CTrafficOvertaking::Read(CFileReader* pcFile) { return ReadItems(pcFile, &mauiChanging, mpcTraffic->NumVehicles()) && pcFile->ReadInt32(&miChanges); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::IsAny(void) { return !mauiChanging.IsEmpty(); }
int32 CTrafficOvertaking::NumChanges(void) { return miChanges; }


//////////////////////////////////////////////////////////////////////////
//
// Those that are still partly in the lane that they left.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficOvertaking::FindAll(void)
{
	SCityVehicle*	psVehicle;
	size			ui;
	uint16			uiVehicle;

	if (mauiChanging.IsEmpty())
	{
		return;
	}
	for (ui = mauiChanging.NumElements(); ui > 0; ui--)
	{
		uiVehicle = *mauiChanging.Get(ui - 1);
		psVehicle = mpcTraffic->GetVehicle(uiVehicle);
		if ((psVehicle->uiLane == CITY_NONE) || (psVehicle->iAside == 0))
		{
			psVehicle->bChangesLane = false;
		}
		if (!psVehicle->bChangesLane)
		{
			mauiChanging.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lane that something isn't quite out of yet, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficOvertaking::GetLaneLeft(SCityVehicle* psVehicle)
{
	if (!psVehicle->bChangesLane || (psVehicle->uiLane == CITY_NONE) || (LANE_WIDE - Absolute(psVehicle->iAside) > (gasVehicleKinds[psVehicle->uiKind].iWide * WALK_UNITS + TRAFFIC_CELL) / 2 + CHANGE_CLEAR))
	{
		return CITY_NONE;
	}
	return mpcNetwork->GetLane(psVehicle->uiLane)->uiBeside;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody else changes lane by it, one way or the other.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::IsNear(SCityVehicle* psVehicle)
{
	SCityVehicle*	psOther;
	size			ui;

	for (ui = 0; ui < mauiChanging.NumElements(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(*mauiChanging.Get(ui));
		if ((psOther != psVehicle) && ((psOther->uiLane == psVehicle->uiLane) || (psOther->uiLane == mpcNetwork->GetLane(psVehicle->uiLane)->uiBeside)) && (Absolute(psOther->iAlong - psVehicle->iAlong) < CHANGE_APART))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it can turn out to one side where it is: not by a junction, nor where somebody else does or needs the room.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::MayChange(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;

	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	if ((psLane->uiBeside == CITY_NONE) || psVehicle->bCrossing || psVehicle->bLetIn || psVehicle->bMakesWay || psVehicle->bOffRoad || (psVehicle->iAside != 0) || (psVehicle->uiWeaves != PW_None) || (psVehicle->uiLeaving != CITY_NONE) || (psVehicle->iSpeed == 0) ||
		(psVehicle->iAlong < CHANGE_FROM) || (psLane->iLength - psVehicle->iAlong < CHANGE_TO) || mpcTraffic->IsBus(psVehicle) || mpcTraffic->IsUrgent(psVehicle) || mpcTraffic->GetTrips()->IsStanding(psVehicle) || mpcTraffic->GetTrips()->IsOnLastLane(psVehicle))
	{
		return false;
	}
	if (IsNear(psVehicle) || mpcTraffic->GetWeaving()->IsNear(psVehicle, CHANGE_APART))
	{
		return false;
	}
	return !mpcTraffic->GetLights()->IsAnyUrgent() || !mpcTraffic->GetUrgent()->IsNear(psVehicle, CHANGE_URGENT);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether its way goes on from the other lane: whoever turns right does so from the one by the middle, and whoever turns left or is
// nearly there is by the kerb.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::IsWanted(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	STrafficLane*	psNext;
	int32			iTurn;		//1 is right, 3 left.

	if (psVehicle->uiNext == CITY_NONE)
	{
		return false;
	}
	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	psNext = mpcNetwork->GetLane(psVehicle->uiNext);
	iTurn = (psNext->uiSide - psLane->uiSide + 4) & 3;
	if (iTurn != 0)
	{
		return (psLane->uiRoad == TR_Street) && (psLane->uiLane == ((iTurn == 1) ? 0 : 1));
	}
	return (psVehicle->uiTrip != CITY_NONE) && (psNext->uiLane != psLane->uiLane) && (psNext->uiBeside != CITY_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest in a lane that's further along it, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficOvertaking::GetAheadIn(uint16 uiLane, int32 iAlong)
{
	uint16	ui;

	for (ui = mpcNetwork->GetLane(uiLane)->uiLast; (ui != CITY_NONE) && (mpcTraffic->GetVehicle(ui)->iAlong < iAlong); ui = mpcTraffic->GetVehicle(ui)->uiAhead)
	{
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody by the kerb is behind one that's slower than they'd be, and would get on better by the middle.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::IsSlowed(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	SCityVehicle*	psSlow;
	SCityVehicle*	psOther;
	uint16			uiOther;
	int32			iFree;

	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	if ((psLane->uiLane != 0) || (psVehicle->uiAhead == CITY_NONE) || ((psVehicle->uiNext != CITY_NONE) && ((psLane->uiRoad == TR_Motorway) || mpcTraffic->IsTurning(psVehicle))) || (psLane->iLength - psVehicle->iAlong < CHANGE_BACK_TO))
	{
		return false;
	}
	psSlow = mpcTraffic->GetVehicle(psVehicle->uiAhead);
	iFree = mpcNetwork->GetLaneSpeed(mpcNetwork->GetLane(psLane->uiBeside)) * psVehicle->iPace / 100;
	if ((psSlow->iSpeed > iFree * OVERTAKE_SLOWER / 100) || (psSlow->iAlong - psVehicle->iAlong > OVERTAKE_SEEN + GetBrakingFar(psVehicle->iSpeed)))
	{
		return false;
	}
	uiOther = GetAheadIn(psLane->uiBeside, psVehicle->iAlong);
	if (uiOther == CITY_NONE)
	{
		return true;
	}
	psOther = mpcTraffic->GetVehicle(uiOther);
	return (psOther->iAlong > psSlow->iAlong + OVERTAKE_MORE) || ((psOther->iSpeed > psSlow->iSpeed * 5 / 4) && (psOther->iAlong - psVehicle->iAlong > OVERTAKE_MORE));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody by the middle has the kerb's lane before them for a good way, or nobody there who'd hold them up.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::IsKerbFree(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	SCityVehicle*	psOther;
	uint16			uiOther;

	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	if ((psLane->uiLane == 0) || mpcTraffic->IsTurning(psVehicle))
	{
		return false;
	}
	uiOther = GetAheadIn(psLane->uiBeside, psVehicle->iAlong);
	if (uiOther == CITY_NONE)
	{
		return true;
	}
	psOther = mpcTraffic->GetVehicle(uiOther);
	return psOther->iAlong - psVehicle->iAlong > KERB_FREE + GetBrakingFar(psVehicle->iSpeed);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nobody who leaves the motorway by a slip road is still partly in a lane of it nearby.  They're slow there, and take long to be out of it.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::IsClearOfSlips(SCityVehicle* psVehicle, uint16 uiLane)
{
	STrafficLane*	psSlip;
	SCityVehicle*	psOther;
	size			ui;
	uint16			uiOther;
	int32			iApart;

	for (ui = 0; (ui < mpcNetwork->NumLanes()) && (mpcNetwork->GetLane(uiLane)->uiRoad == TR_Motorway); ui++)
	{
		psSlip = mpcNetwork->GetLane((uint16)ui);
		if ((psSlip->uiRoad != TR_SlipDown) || (psSlip->uiJoins != uiLane))
		{
			continue;
		}
		for (uiOther = psSlip->uiLast; uiOther != CITY_NONE; uiOther = psOther->uiAhead)
		{
			psOther = mpcTraffic->GetVehicle(uiOther);
			iApart = psSlip->iJoinsAt + psOther->iAlong - psVehicle->iAlong;
			if ((psOther->iAside != 0) && (Absolute(iApart) < CHANGE_APART + GetBrakingFar((iApart > 0) ? psVehicle->iSpeed : psOther->iSpeed)))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nobody's beside it in the other lane or comes up too fast there, and there's enough room before it in both until it's over.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::IsRoomBeside(SCityVehicle* psVehicle, uint16 uiBeside)
{
	SCityVehicle*	psOther;
	uint16			uiOther;
	int32			iBrakes;
	int32			iClears;

	if (!mpcTraffic->CanMoveOver(psVehicle, uiBeside, psVehicle->iAlong) || !IsClearOfSlips(psVehicle, uiBeside))
	{
		return false;
	}
	iBrakes = GetBrakingFar(psVehicle->iSpeed);
	uiOther = GetAheadIn(uiBeside, psVehicle->iAlong);
	if (uiOther != CITY_NONE)
	{
		psOther = mpcTraffic->GetVehicle(uiOther);
		if (GetGap(psVehicle->uiKind, psOther->uiKind, mpcTraffic->GetTrips()->GetTail(psOther) - psVehicle->iAlong) < iBrakes - GetBrakingFar(psOther->iSpeed) + psVehicle->iSpeed)
		{
			return false;
		}
	}
	if (psVehicle->uiAhead == CITY_NONE)
	{
		return true;
	}

	//It's past the one before it once it's this far on, if that stands.
	psOther = mpcTraffic->GetVehicle(psVehicle->uiAhead);
	iClears = CHANGE_ACROSS * ((gasVehicleKinds[psVehicle->uiKind].iWide * WALK_UNITS + TRAFFIC_CELL) / 2 + CHANGE_CLEAR);
	return GetGap(psVehicle->uiKind, psOther->uiKind, mpcTraffic->GetTrips()->GetTail(psOther) - psVehicle->iAlong) > (((psOther->iSpeed * 2 < psVehicle->iSpeed) || (psOther->iSpeed == 0)) ? iClears : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Where it goes on to from its new lane.  It goes straight on in that, unless it's to be in the other by then.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficOvertaking::ChangeWay(SCityVehicle* psVehicle, uint16 uiBeside)
{
	STrafficLane*	psNext;
	SCityTrip*		psTrip;
	uint16			uiNext;
	bool			bLast;

	psTrip = (psVehicle->uiTrip != CITY_NONE) ? mpcTraffic->GetTrips()->GetOf(psVehicle) : NULL;
	uiNext = psVehicle->uiNext;
	bLast = (psTrip != NULL) && ((uiNext == CITY_NONE) || (psTrip->auiLanes[psTrip->uiAt + 2] == CITY_NONE));
	if ((uiNext != CITY_NONE) && !bLast)
	{
		psNext = mpcNetwork->GetLane(uiNext);
		if ((psNext->uiSide == mpcNetwork->GetLane(uiBeside)->uiSide) && (psNext->uiLane != mpcNetwork->GetLane(uiBeside)->uiLane) && (psNext->uiBeside != CITY_NONE))
		{
			uiNext = psNext->uiBeside;
		}
	}
	if (psTrip != NULL)
	{
		psTrip->auiLanes[psTrip->uiAt] = uiBeside;
		psTrip->auiLanes[psTrip->uiAt + 1] = uiNext;
	}
	psVehicle->uiNext = uiNext;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever would rather be in the other lane goes into its line, if there's room.  It's still where it was, and comes over as it goes on.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficOvertaking::ChangeLane(SCityVehicle* psVehicle)
{
	uint16	uiBeside;
	uint16	uiVehicle;
	int32	iAside;

	uiVehicle = mpcTraffic->GetIndex(psVehicle);
	if (((mpcTraffic->GetTick() + uiVehicle) % CHANGE_EVERY != 0) || !MayChange(psVehicle) || (!IsWanted(psVehicle) && !IsSlowed(psVehicle) && !IsKerbFree(psVehicle)))
	{
		return;
	}
	uiBeside = mpcNetwork->GetLane(psVehicle->uiLane)->uiBeside;
	if (!IsRoomBeside(psVehicle, uiBeside))
	{
		return;
	}
	iAside = (mpcNetwork->GetLane(psVehicle->uiLane)->uiLane == 0) ? LANE_WIDE : -LANE_WIDE;
	mpcTraffic->RemoveVehicle(psVehicle);
	mpcTraffic->PutInLine(psVehicle, uiBeside, psVehicle->iAlong);
	ChangeWay(psVehicle, uiBeside);
	psVehicle->iAside = iAside;
	psVehicle->bChangesLane = true;
	mauiChanging.Add(&uiVehicle);
	miChanges++;
}


//////////////////////////////////////////////////////////////////////////
//
// To the middle of its new lane, as it goes on.  By one that stands in the road there it's over once there's just room left to go by, and then
// it goes round that as the others do.  If it came any farther they'd wait for each other, as it can't go back once it has stopped.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficOvertaking::ComeOver(SCityVehicle* psVehicle)
{
	int32	iStep;
	int32	iAside;

	iStep = psVehicle->iSpeed / CHANGE_ACROSS;
	iAside = (psVehicle->iAside < 0) ? mpcTraffic->GetUrgent()->GetAsideByStanding(psVehicle) : 0;
	if ((iAside != 0) && (psVehicle->iAside + iStep >= iAside))
	{
		psVehicle->iAside = Greater(psVehicle->iAside, iAside);
		psVehicle->bMakesWay = true;
		psVehicle->bChangesLane = false;
		return;
	}
	psVehicle->iAside = (psVehicle->iAside > 0) ? Greater(psVehicle->iAside - iStep, 0) : Lesser(psVehicle->iAside + iStep, 0);
	psVehicle->bChangesLane = psVehicle->iAside != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of VEHICLE_HEADINGS its nose is turned, while it's between the lanes.  It's straight again by the time it's beside one that stands
// in the road, as there's no room for its corners there.
//
//////////////////////////////////////////////////////////////////////////
uint8 CTrafficOvertaking::GetTurned(SCityVehicle* psVehicle)
{
	int32	iAside;

	iAside = (psVehicle->iAside < 0) ? mpcTraffic->GetUrgent()->GetAsideByStanding(psVehicle) : 0;
	if ((iAside != 0) && (psVehicle->iAside + CHANGE_CLEAR >= iAside))
	{
		return 0;
	}
	if ((Absolute(psVehicle->iAside) < LANE_WIDE / 5) || (Absolute(psVehicle->iAside) > LANE_WIDE * 4 / 5))
	{
		return 0;
	}
	return (psVehicle->iAside > 0) ? 1 : VEHICLE_HEADINGS - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// How far something can go on before it's at one that's still partly in its lane, or, if it's that itself, at the one before it in the lane
// it leaves.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficOvertaking::GetRoomTo(SCityVehicle* psVehicle)
{
	SCityVehicle*	psOther;
	STrafficLane*	psLane;
	size			ui;
	uint16			uiLeft;
	uint16			uiOther;
	int32			iRoom;
	int32			iAlong;

	iRoom = INT32_MAX;
	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	for (ui = 0; ui < mauiChanging.NumElements(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(*mauiChanging.Get(ui));
		uiLeft = (psOther != psVehicle) ? GetLaneLeft(psOther) : (uint16)CITY_NONE;
		if (uiLeft == CITY_NONE)
		{
			continue;
		}
		iAlong = psVehicle->iAlong;
		if (psVehicle->bCrossing || (psVehicle->bLetIn && (uiLeft == psVehicle->uiNext)))
		{
			iAlong = (uiLeft == psVehicle->uiNext) ? iAlong - psVehicle->iWay - (psVehicle->bCrossing ? 0 : psLane->iLength) : INT32_MAX;
		}
		else if (uiLeft != psVehicle->uiLane)
		{
			iAlong = INT32_MAX;
		}
		if (psOther->iAlong > iAlong)
		{
			iRoom = Lesser(iRoom, GetGap(psVehicle->uiKind, psOther->uiKind, psOther->iAlong - iAlong));
		}
	}
	uiLeft = !psVehicle->bCrossing ? GetLaneLeft(psVehicle) : (uint16)CITY_NONE;
	uiOther = (uiLeft != CITY_NONE) ? GetAheadIn(uiLeft, psVehicle->iAlong) : (uint16)CITY_NONE;
	if (uiOther != CITY_NONE)
	{
		psOther = mpcTraffic->GetVehicle(uiOther);
		iRoom = Lesser(iRoom, GetGap(psVehicle->uiKind, psOther->uiKind, mpcTraffic->GetTrips()->GetTail(psOther) - psVehicle->iAlong));
	}
	return Greater(iRoom, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// From the start of a lane to the first that's still partly in it, or INT32_MAX.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficOvertaking::GetRoomIn(uint16 uiLane)
{
	SCityVehicle*	psOther;
	size			ui;
	int32			iRoom;

	iRoom = INT32_MAX;
	for (ui = 0; ui < mauiChanging.NumElements(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(*mauiChanging.Get(ui));
		iRoom = (GetLaneLeft(psOther) == uiLane) ? Lesser(iRoom, psOther->iAlong - gasVehicleKinds[psOther->uiKind].iLength / 2) : iRoom;
	}
	return iRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something that would be in a lane's line there isn't by one that's still partly in that.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficOvertaking::IsClearOf(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong)
{
	SCityVehicle*	psOther;
	size			ui;

	for (ui = 0; ui < mauiChanging.NumElements(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(*mauiChanging.Get(ui));
		if ((psOther != psVehicle) && (GetLaneLeft(psOther) == uiLane) && (GetGap(psVehicle->uiKind, psOther->uiKind, Absolute(psOther->iAlong - iAlong)) < 0))
		{
			return false;
		}
	}
	return true;
}

