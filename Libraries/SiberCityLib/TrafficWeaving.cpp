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
#include "BaseLib/IntegerHelper.h"
#include "CitySides.h"
#include "CityTraffic.h"
#include "TrafficWeaving.h"
#include "SavedItems.h"
#include "TrafficSpeeds.h"
#include "CityUnits.h"


#define WEAVE_ASIDE			374						//How far to the right of its lane's middle one goes past: two that meet over the middle of the road have room.
#define WEAVE_CLEAR			16						//What's left at least between it and what it goes past,
#define WEAVE_STOP			24						//and before what's in its way.
#define WEAVE_BEFORE		40						//How far past something it is before it moves over in front of it.
#define WEAVE_SPEED			60						//A tick, past what stands: 15 km an hour.
#define WEAVE_FASTER		24						//Or so much more than what it goes past.
#define WEAVE_MEETS			20						//And by one that comes the other way, as fast as somebody walks.
#define WEAVE_SLIDE			5						//Sideways, however slowly it goes.
#define WEAVE_SLOW			50						//What's before it goes no faster than this when it begins to,
#define WEAVE_FAST			70						//and it doesn't go on past what's faster than this.
#define WEAVE_NEAR			(4 * TRAFFIC_CELL)		//How near that is.
#define WEAVE_AFTER			(5 * TRAFFIC_CELL)		//And if there's nothing within this it comes back.
#define WEAVE_FROM			(3 * TRAFFIC_CELL)		//Of a lane's start, and
#define WEAVE_TO			(3 * TRAFFIC_CELL)		//of its end that it doesn't begin within.
#define WEAVE_BEFORE_THERE	(8 * TRAFFIC_CELL)		//How far before where it's going to it's back in the line.
#define WEAVE_BEHIND		(2 * TRAFFIC_CELL)		//And nobody else is this near behind it there when it begins.
#define WEAVE_GO_FIRST		1						//How many come in before the same one as it stands: it'd never get over the junction otherwise.
#define WEAVE_LOOK			(12 * TRAFFIC_CELL)		//How far off it looks for others.
#define WEAVE_BUS			(4 * TRAFFIC_CELL)		//How near the end of its lane a bus that turns there isn't gone past.
#define WEAVE_SEEN			(24 * TRAFFIC_CELL)		//How far off the others look for one.
#define WEAVE_HEIGHT		(12 * WALK_UNITS)		//As far over a road is another.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficWeaving::Init(CCityTraffic* pcTraffic)
{
	mpcTraffic = pcTraffic;
	mpcNetwork = pcTraffic->GetNetwork();
	mauiWeaving.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficWeaving::Kill(void)
{
	mauiWeaving.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficWeaving::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &mauiWeaving); }
bool CTrafficWeaving::Read(CFileReader* pcFile) { return ReadItems(pcFile, &mauiWeaving, mpcTraffic->NumVehicles()); }


//////////////////////////////////////////////////////////////////////////
//
// Before anybody goes on: who is beside a line.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficWeaving::FindAll(void)
{
	SCityVehicle*	psVehicle;
	size			ui;
	uint16			uiVehicle;

	mauiWeaving.ReInit();
	for (ui = 0; ui < mpcTraffic->GetTrips()->Num(); ui++)
	{
		psVehicle = mpcTraffic->GetTrips()->GetDriven(ui);
		if ((psVehicle->uiWeaves != PW_None) && (mpcTraffic->GetTrips()->GetOf(psVehicle)->uiState == TS_OnRoad) && (psVehicle->uiLane != CITY_NONE))
		{
			uiVehicle = mpcTraffic->GetIndex(psVehicle);
			mauiWeaving.Add(&uiVehicle);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many go past the line of a lane.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficWeaving::NumIn(uint16 uiLane)
{
	SCityVehicle*	psVehicle;
	size			ui;
	int32			iWeaving;

	iWeaving = 0;
	for (ui = 0; ui < mauiWeaving.NumElements(); ui++)
	{
		psVehicle = mpcTraffic->GetVehicle(*mauiWeaving.Get(ui));
		iWeaving += ((psVehicle->uiWeaves == PW_Past) && (psVehicle->uiLane == uiLane)) ? 1 : 0;
	}
	return iWeaving;
}


//////////////////////////////////////////////////////////////////////////
//
// What a vehicle covers, as it points now, along the lane that another is in.  False if it's on a road over or under that one's.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficWeaving::GetExtent(SCityVehicle* psVehicle, SCityVehicle* psBeside, SLaneExtent* psDest)
{
	static const int32	aiCosines[] = {1000, 866, 500, 0, 500, 866};

	const SVehicleKind*	psKind;
	STrafficLane*		psLane;
	SInt32Vec2			sStep;
	int32				x;
	int32				y;
	int32				iAlong;
	int32				iAside;
	int32				iTurned;
	int32				iLong;
	int32				iWide;

	psKind = &gasVehicleKinds[psVehicle->uiKind];
	psLane = mpcNetwork->GetLane(psBeside->uiLane);
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	x = psVehicle->sPlace.x - psLane->sStart.x;
	y = psVehicle->sPlace.y - psLane->sStart.y;
	iAlong = x * sStep.x + y * sStep.y;
	iAside = x * sStep.y - y * sStep.x;
	iTurned = (psVehicle->uiHeading + VEHICLE_HEADINGS - psLane->uiSide * VEHICLE_HEADINGS_A_SIDE) % (VEHICLE_HEADINGS / 2);
	iLong = (psKind->iLong * aiCosines[iTurned] + psKind->iWide * aiCosines[(iTurned + VEHICLE_HEADINGS_A_SIDE) % (VEHICLE_HEADINGS / 2)]) * WALK_UNITS / 2000;
	iWide = (psKind->iWide * aiCosines[iTurned] + psKind->iLong * aiCosines[(iTurned + VEHICLE_HEADINGS_A_SIDE) % (VEHICLE_HEADINGS / 2)]) * WALK_UNITS / 2000;
	psDest->iBack = iAlong - iLong;
	psDest->iFront = iAlong + iLong;
	psDest->iRight = iAside - iWide;
	psDest->iLeft = iAside + iWide;
	return Absolute(psVehicle->sPlace.z - psBeside->sPlace.z) < WEAVE_HEIGHT;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is to another that comes out into its lane, or changes to or from that, and will be across where this one goes.  INT32_MAX if that one doesn't.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficWeaving::GetRoomToOneAcross(SCityVehicle* psVehicle, SCityVehicle* psOther)
{
	bool	bChanges;
	bool	bComesOut;

	bChanges = psOther->bChangesLane && (psOther->uiLane != CITY_NONE) && ((psOther->uiLane == psVehicle->uiLane) || (mpcNetwork->GetLane(psOther->uiLane)->uiBeside == psVehicle->uiLane));
	bComesOut = (psOther->uiLane == psVehicle->uiLane) && mpcTraffic->GetTrips()->IsComingOut(psOther);
	if (!bChanges && !bComesOut)
	{
		return INT32_MAX;
	}
	return mpcTraffic->GetTrips()->GetTail(psOther) - psVehicle->iAlong - (gasVehicleKinds[psVehicle->uiKind].iLength + gasVehicleKinds[psOther->uiKind].iLength) / 2 - WEAVE_STOP;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it can go beside the line, with what it covers from where it is over to iTo kept clear.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficWeaving::GetRoomBeside(SCityVehicle* psVehicle, int32 iTo)
{
	STrafficLane*	psLane;
	SCityVehicle*	psOther;
	SLaneExtent		sOwn;
	SLaneExtent		sOther;
	size			ui;
	int32			iRoom;
	int32			iOut;

	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	GetExtent(psVehicle, psVehicle, &sOwn);
	sOwn.iRight += Lesser(iTo - psVehicle->iAside, 0) - WEAVE_CLEAR;
	sOwn.iLeft += WEAVE_CLEAR;
	iRoom = INT32_MAX;
	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(ui);
		if ((psOther == psVehicle) || !mpcTraffic->IsAbout(psOther) || (Absolute(psOther->sPlace.x - psVehicle->sPlace.x) > WEAVE_LOOK) || (Absolute(psOther->sPlace.y - psVehicle->sPlace.y) > WEAVE_LOOK))
		{
			continue;
		}
		if (!GetExtent(psOther, psVehicle, &sOther))
		{
			continue;
		}
		if (mpcTraffic->IsBus(psOther) && (!psOther->bMakesWay || psOther->bLetIn) && (psOther->uiLane == psVehicle->uiLane) && mpcTraffic->IsTurning(psOther) && (psOther->bCrossing || (psLane->iLength - psOther->iAlong < WEAVE_BUS)) && (sOther.iBack >= sOwn.iFront))
		{
			sOther.iRight = Lesser(sOther.iRight, sOwn.iRight);		//Its tail's to swing out.
		}
		iOut = GetRoomToOneAcross(psVehicle, psOther);
		iRoom = (iOut >= GetBrakingFar(psVehicle->iSpeed) - psVehicle->iSpeed) ? Lesser(iRoom, iOut) : iRoom;		//Or else it's by before that one's there.
		if ((sOther.iBack + sOther.iFront > sOwn.iBack + sOwn.iFront) && (sOther.iRight < sOwn.iLeft) && (sOther.iLeft > sOwn.iRight))
		{
			iRoom = Lesser(iRoom, sOther.iBack - sOwn.iFront - WEAVE_STOP);
		}
	}
	return iRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody comes the other way over the middle of the road, and it's this one that gives way: there are fewer going its way.
// With as many each way one that's there already goes before one that would begin.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficWeaving::IsTowards(SCityVehicle* psVehicle, bool bStarts)
{
	STrafficLane*	psLane;
	SCityVehicle*	psOther;
	SLaneExtent		sOwn;
	SLaneExtent		sOther;
	size			ui;
	int32			iGoing;
	int32			iComing;

	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	GetExtent(psVehicle, psVehicle, &sOwn);
	iGoing = NumIn(psVehicle->uiLane);
	for (ui = 0; ui < mauiWeaving.NumElements(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(*mauiWeaving.Get(ui));
		if ((psOther->uiWeaves != PW_Past) || (mpcNetwork->GetLane(psOther->uiLane)->uiSide != (uint8)GetOppositeSide(psLane->uiSide)) || !GetExtent(psOther, psVehicle, &sOther) ||
			(sOther.iFront < sOwn.iBack) || (sOther.iBack - sOwn.iFront > WEAVE_LOOK) || (sOther.iLeft < -2 * TRAFFIC_CELL) || (sOther.iRight > 0))
		{
			continue;
		}
		iComing = NumIn(psOther->uiLane);
		if (bStarts ? (iComing > iGoing) : ((iComing > iGoing) || ((iComing == iGoing) && (psOther < psVehicle))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever in a lane's line is next before that place.  CITY_NONE for nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficWeaving::GetFirstBefore(uint16 uiLane, int32 iAlong)
{
	uint16	ui;

	for (ui = mpcNetwork->GetLane(uiLane)->uiLast; (ui != CITY_NONE) && (mpcTraffic->GetVehicle(ui)->iAlong < iAlong); ui = mpcTraffic->GetVehicle(ui)->uiAhead)
	{
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a scooter leaves its lane's line, to go past what's before it.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficWeaving::CanWeave(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	SCityVehicle*	psOther;
	SLaneExtent		sOwn;
	SLaneExtent		sOther;
	size			ui;

	if ((psVehicle->uiKind != VK_Scooter) || (psVehicle->uiWeaves != PW_None) || (psVehicle->uiLane == CITY_NONE) || (psVehicle->uiAhead == CITY_NONE) || psVehicle->bCrossing || psVehicle->bMakesWay ||
		psVehicle->bOffRoad || psVehicle->bFlees || (psVehicle->uiLeaving != CITY_NONE) || (psVehicle->iAside != 0))
	{
		return false;
	}
	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	psOther = mpcTraffic->GetVehicle(psVehicle->uiAhead);
	if ((psLane->uiRoad != TR_Street) || (psLane->uiKind != CG_Arterial) || (psLane->uiTo == CITY_NONE) || (psVehicle->iAlong < WEAVE_FROM) || (psLane->iLength - psVehicle->iAlong < WEAVE_TO) ||
		(psOther->iSpeed > WEAVE_SLOW) || (psOther->iAlong - psVehicle->iAlong > WEAVE_NEAR) || mpcTraffic->IsUrgent(psOther) || mpcTraffic->GetTrips()->IsStanding(psOther))
	{
		return false;
	}
	if (mpcTraffic->GetTrips()->IsOnLastLane(psVehicle) && (mpcTraffic->GetTrips()->GetStop(psVehicle, mpcTraffic->GetTrips()->GetOf(psVehicle)) - psVehicle->iAlong < 2 * WEAVE_BEFORE_THERE))
	{
		return false;
	}
	if (mpcTraffic->GetOvertaking()->IsNear(psVehicle))
	{
		return false;
	}

	//Nobody's beside it, or comes up there.
	GetExtent(psVehicle, psVehicle, &sOwn);
	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(ui);
		if (Absolute(GetRoomToOneAcross(psVehicle, psOther)) < WEAVE_LOOK)
		{
			return false;
		}
		if ((psOther != psVehicle) && mpcTraffic->IsAbout(psOther) && (Absolute(psOther->sPlace.x - psVehicle->sPlace.x) < WEAVE_LOOK) && (Absolute(psOther->sPlace.y - psVehicle->sPlace.y) < WEAVE_LOOK) && GetExtent(psOther, psVehicle, &sOther) &&
			(sOther.iFront > sOwn.iBack - WEAVE_BEHIND) && (sOther.iBack < sOwn.iFront + TRAFFIC_CELL) && (sOther.iLeft > sOwn.iRight - WEAVE_ASIDE - WEAVE_CLEAR) && (sOther.iRight < sOwn.iRight - WEAVE_ASIDE / 2))
		{
			return false;
		}
	}
	return !IsTowards(psVehicle, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Out of the line.  Whoever was behind it closes up, and it looks out for itself until it's back.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficWeaving::Start(SCityVehicle* psVehicle)
{
	uint16	uiVehicle;

	mpcTraffic->RemoveVehicle(psVehicle);
	psVehicle->uiWeaves = PW_Past;
	uiVehicle = mpcTraffic->GetIndex(psVehicle);
	mauiWeaving.Add(&uiVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of going past them: to the first of those that stand at a junction, or as far as there's a gap, or they go as fast.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficWeaving::Weave(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	SCityVehicle*	psBefore;
	uint16			uiBefore;
	int32			iRoom;
	int32			iMost;
	int32			iSpeed;
	bool			bYields;
	bool			bBack;

	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	uiBefore = GetFirstBefore(psVehicle->uiLane, psVehicle->iAlong);
	psBefore = (uiBefore != CITY_NONE) ? mpcTraffic->GetVehicle(uiBefore) : NULL;
	iRoom = psLane->iLength - psVehicle->iAlong - gasVehicleKinds[psVehicle->uiKind].iLength / 2 - TRAFFIC_STOP_GAP - WEAVE_STOP_SHORT;
	iRoom = mpcTraffic->GetTrips()->IsOnLastLane(psVehicle) ? Lesser(iRoom, mpcTraffic->GetTrips()->GetStop(psVehicle, mpcTraffic->GetTrips()->GetOf(psVehicle)) - WEAVE_BEFORE_THERE - psVehicle->iAlong) : iRoom;
	bYields = IsTowards(psVehicle, false);
	bBack = bYields || (psBefore == NULL) || (psBefore->iAlong - psVehicle->iAlong > WEAVE_AFTER) || (psBefore->iSpeed > WEAVE_FAST) || (iRoom < TRAFFIC_CELL);
	if (bBack && ComeBackIntoLine(psVehicle))
	{
		mpcTraffic->Drive(psVehicle);
		return;
	}
	iRoom = Lesser(iRoom, GetRoomBeside(psVehicle, -WEAVE_ASIDE));
	iRoom = Greater(mpcTraffic->GetPeople()->IsAnybodyInRoad() ? Lesser(iRoom, mpcTraffic->GetPeople()->GetRoomTo(psVehicle)) : iRoom, 0);
	iMost = (psBefore != NULL) ? Greater(WEAVE_SPEED, psBefore->iSpeed + WEAVE_FASTER) : WEAVE_SPEED;
	iMost = (bBack && (psBefore != NULL)) ? Lesser(iMost, Greater(psBefore->iSpeed * 3 / 4, WEAVE_MEETS)) : iMost;
	iMost = bYields ? Greater(psVehicle->iSpeed - TRAFFIC_BRAKE, 0) : iMost;
	iMost = Lesser(Lesser(iMost, mpcNetwork->GetLaneSpeed(psLane)), GetSpeedFor(0, iRoom));
	iSpeed = Lesser(Lesser(psVehicle->iSpeed + mpcTraffic->GetQuicken(psVehicle), Greater(iMost, psVehicle->iSpeed - TRAFFIC_BRAKE)), iRoom);
	psVehicle->bSlows = iSpeed < psVehicle->iSpeed;
	psVehicle->iSpeed = iSpeed;
	psVehicle->iAlong += iSpeed;
	psVehicle->iAside = Greater(psVehicle->iAside - Greater(iSpeed, WEAVE_SLIDE), -WEAVE_ASIDE);
}


//////////////////////////////////////////////////////////////////////////
//
// Into the line where it is, if whoever's behind it there stands, or has room to slow down.  It's still to one side of it.  False if it can't now.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficWeaving::ComeBackIntoLine(SCityVehicle* psVehicle)
{
	SCityVehicle*	psOther;
	uint16			uiBefore;
	uint16			uiBehind;
	int32			iGap;
	int32			iWaited;
	int32			iFrom;
	int32			iAlong;

	iWaited = 0;
	iAlong = psVehicle->iAlong;
	iFrom = mpcNetwork->GetLane(psVehicle->uiLane)->iLength - iAlong - gasVehicleKinds[psVehicle->uiKind].iLength / 2 - TRAFFIC_STOP_GAP - WEAVE_STOP_SHORT;
	iFrom = ((iFrom <= 0) && (psVehicle->iSpeed == 0)) ? iAlong + WEAVE_STOP_SHORT + 1 : iAlong;		//It stops short of whoever stands at the crossing, but is as far as it can go.
	uiBefore = GetFirstBefore(psVehicle->uiLane, iFrom);
	uiBehind = (uiBefore != CITY_NONE) ? mpcTraffic->GetVehicle(uiBefore)->uiBehind : mpcNetwork->GetLane(psVehicle->uiLane)->uiFirst;
	if ((uiBefore != CITY_NONE) && (psVehicle->iSpeed > TRAFFIC_BRAKE))
	{
		psOther = mpcTraffic->GetVehicle(uiBefore);
		if (GetGap(psVehicle->uiKind, psOther->uiKind, mpcTraffic->GetTrips()->GetTail(psOther) - psVehicle->iAlong) - GetGapMore(mpcTraffic->GetIndex(psVehicle)) < GetBrakingFar(psVehicle->iSpeed))
		{
			return false;
		}
	}
	if (uiBehind != CITY_NONE)
	{
		psOther = mpcTraffic->GetVehicle(uiBehind);
		iGap = GetGap(psVehicle->uiKind, psOther->uiKind, psVehicle->iAlong - psOther->iAlong) - TRAFFIC_GAP_MORE;
		iGap -= Greater(psOther->iSpeed * psOther->iSpeed - psVehicle->iSpeed * psVehicle->iSpeed, 0) / (2 * TRAFFIC_BRAKE);
		if (iGap < 0)
		{
			if ((psOther->iSpeed != 0) || (!psOther->bMakesWay && !mpcTraffic->IsBus(psOther) && (psOther->uiKind != VK_Scooter) && !mpcTraffic->GetTrips()->IsOnLastLane(psOther) && (psOther->uiLetBefore >= WEAVE_GO_FIRST)))
			{
				return false;
			}
			psOther->uiLetBefore++;
			iWaited = psOther->iWaited;		//It's that one's turn at the junction that it takes.
		}
	}
	mpcTraffic->InsertVehicle(psVehicle, psVehicle->uiLane, iFrom);
	psVehicle->iAlong = iAlong;
	psVehicle->iWaited = iWaited;
	psVehicle->uiWeaves = PW_Back;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anything's between it and the middle of its lane still, or by the kerb beside that.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficWeaving::IsBesideLine(SCityVehicle* psVehicle)
{
	SCityVehicle*	psOther;
	SLaneExtent		sOwn;
	SLaneExtent		sOther;
	size			ui;

	GetExtent(psVehicle, psVehicle, &sOwn);
	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(ui);
		if ((psOther != psVehicle) && mpcTraffic->IsAbout(psOther) && (Absolute(psOther->sPlace.x - psVehicle->sPlace.x) < WEAVE_LOOK) && (Absolute(psOther->sPlace.y - psVehicle->sPlace.y) < WEAVE_LOOK) && GetExtent(psOther, psVehicle, &sOther) &&
			(sOther.iFront > sOwn.iBack - WEAVE_BEFORE) && (sOther.iBack < sOwn.iFront + WEAVE_BEFORE + psVehicle->iSpeed) && (sOther.iLeft > sOwn.iLeft) && (sOther.iRight < TRAFFIC_CELL))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Nearer to the middle of its lane, once nothing's beside it there.  It only does as it stands if it has to be there before it can go on.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficWeaving::GetBackInLine(SCityVehicle* psVehicle)
{
	if (IsBesideLine(psVehicle))
	{
		return;
	}
	psVehicle->iAside = Lesser(psVehicle->iAside + Greater(psVehicle->iSpeed * 2 / 3, mpcTraffic->GetTrips()->IsOnLastLane(psVehicle) ? WEAVE_SLIDE : 0), 0);
	psVehicle->uiWeaves = (uint8)((psVehicle->iAside == 0) ? PW_None : PW_Back);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one that would go farther to the right, as to get by somebody who makes way, has a scooter there.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficWeaving::IsBy(SCityVehicle* psVehicle, int32 iAside)
{
	SCityVehicle*	psOther;
	SLaneExtent		sOwn;
	SLaneExtent		sOther;
	size			ui;

	if (mauiWeaving.IsEmpty() || psVehicle->bCrossing || (iAside >= psVehicle->iAside))
	{
		return false;
	}
	GetExtent(psVehicle, psVehicle, &sOwn);
	for (ui = 0; ui < mauiWeaving.NumElements(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(*mauiWeaving.Get(ui));
		if ((psOther != psVehicle) && GetExtent(psOther, psVehicle, &sOther) && (sOther.iFront > sOwn.iBack - WEAVE_CLEAR) && (sOther.iBack < sOwn.iFront + WEAVE_BEFORE + GetBrakingFar(psVehicle->iSpeed)) &&
			(sOther.iRight < sOwn.iRight) && (sOther.iLeft > sOwn.iRight + iAside - psVehicle->iAside - WEAVE_CLEAR))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How far one that's to the right of its lane, or goes there, can go before it's by a scooter.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficWeaving::GetRoomTo(SCityVehicle* psVehicle, int32 iAside)
{
	SCityVehicle*	psOther;
	SLaneExtent		sOwn;
	SLaneExtent		sOther;
	size			ui;
	int32			iRoom;

	iRoom = INT32_MAX;
	if (mauiWeaving.IsEmpty() || psVehicle->bCrossing)
	{
		return iRoom;
	}
	GetExtent(psVehicle, psVehicle, &sOwn);
	sOwn.iRight += Lesser(iAside - psVehicle->iAside, 0) - WEAVE_CLEAR;
	for (ui = 0; ui < mauiWeaving.NumElements(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(*mauiWeaving.Get(ui));
		if ((psOther != psVehicle) && (Absolute(psOther->sPlace.x - psVehicle->sPlace.x) < WEAVE_SEEN) && (Absolute(psOther->sPlace.y - psVehicle->sPlace.y) < WEAVE_SEEN) && GetExtent(psOther, psVehicle, &sOther) && (sOther.iBack + sOther.iFront > sOwn.iBack + sOwn.iFront) && (sOther.iRight < sOwn.iLeft) && (sOther.iLeft > sOwn.iRight))
		{
			iRoom = Lesser(iRoom, sOther.iBack - sOwn.iFront - WEAVE_STOP);
		}
	}
	return iRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody goes past a line.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficWeaving::IsAny(void) { return !mauiWeaving.IsEmpty(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a scooter that's out of its lane's line is as near something as iFar.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficWeaving::IsNear(SCityVehicle* psVehicle, int32 iFar)
{
	SCityVehicle*	psOther;
	size			ui;

	for (ui = 0; ui < mauiWeaving.NumElements(); ui++)
	{
		psOther = mpcTraffic->GetVehicle(*mauiWeaving.Get(ui));
		if ((psOther != psVehicle) && (Absolute(psOther->sPlace.x - psVehicle->sPlace.x) < iFar) && (Absolute(psOther->sPlace.y - psVehicle->sPlace.y) < iFar))
		{
			return true;
		}
	}
	return false;
}

