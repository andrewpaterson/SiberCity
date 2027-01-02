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
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "CityWalkers.h"
#include "WalkerCompany.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define BESIDE_FAR			88					//Between the middles of two who walk side by side.
#define BESIDE_BACK			140					//And from one pair to the next.
#define BESIDE_TIGHT		24					//How much nearer to a wall than somebody by themselves they'd go for it.
#define BESIDE_BEHIND		48					//As far from where they'd be as this, and the other goes a little slower.
#define BESIDE_SLOWER		3					//By so much.
#define BESIDE_FROM			(3 * TRAFFIC_CELL)
#define BESIDE_FROM_HIGH	TRAFFIC_CELL
#define BESIDE_LOST			(4 * TRAFFIC_CELL)
#define WAIT_ARRIVED		8					//Game cells from where they're going that someone who stands still is there.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerCompany::Init(CCityWalkers* pcWalkers)
{
	mpcWalkers = pcWalkers;
	mauiAtSides.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerCompany::Kill(void)
{
	mauiAtSides.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerCompany::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &mauiAtSides); }
bool CWalkerCompany::Read(CFileReader* pcFile) { return ReadItems(pcFile, &mauiAtSides, mpcWalkers->NumPeople()); }


//////////////////////////////////////////////////////////////////////////
//
// Two who are to walk together have set off apart.  Whoever's nearer to where the first of them is going all but stops, until the
// other's there.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerCompany::WaitForOther(uint16 uiWho, uint16 uiWith)
{
	SInt32Vec2	sGoal;
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	bool		bFirst;

	sGoal = GetPlaceCell(mpcWalkers->Get(uiWho)->sGoal);
	sOne = GetPlaceCell(mpcWalkers->GetPlace(uiWho));
	sOther = GetPlaceCell(mpcWalkers->GetPlace(uiWith));
	bFirst = mpcWalkers->IsWalking(uiWith) ? (GetCellsApart(sOne, sGoal) <= GetCellsApart(sOther, sGoal)) : (GetLongerWay(sOther, sGoal) > WAIT_ARRIVED);
	mpcWalkers->Get(uiWho)->uiPaceMost = (bFirst && !mpcWalkers->IsCrossing(uiWho)) ? PACE_WAITS : 0;		//Not in the traffic's way.
	mpcWalkers->Get(uiWith)->uiPaceMost = (!bFirst && !mpcWalkers->IsCrossing(uiWith)) ? PACE_WAITS : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// From now on they go where somebody else does, at their side or behind them if somebody's there already, until that one's there.  False,
// and they go on by themselves, if they aren't near them or there are enough with them.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerCompany::WalkBeside(uint16 uiWho, uint16 uiWith)
{
	SCityWalker*	psWalker;
	SCityWalker*	psWith;
	uint8			uiAt;

	psWalker = mpcWalkers->Get(uiWho);
	psWith = mpcWalkers->Get(uiWith);
	uiAt = FindFreePlace(uiWith);
	if ((uiAt == BESIDE_MOST) || !mpcWalkers->IsOnFoot(psWalker) || !mpcWalkers->IsOnFoot(psWith) || (GetPassFar(psWalker->sPlace, psWith->sPlace) > BESIDE_FROM) || (abs(psWalker->sPlace.z - psWith->sPlace.z) > BESIDE_FROM_HIGH))
	{
		return false;
	}
	psWalker->uiLeg = WK_Beside;
	psWalker->uiBeside = uiWith;
	psWalker->uiBesideAt = uiAt;
	psWalker->sLift.uiPlace = LIFT_PLACE_NONE;		//They have none yet in a car that's been called already.
	mauiAtSides.Add(&uiWho);
	psWalker->sPassing.uiState = PS_None;
	psWith->uiPaceMost = (uint8)Lesser(psWalker->uiPace, psWith->uiPace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of the places with somebody that nobody has, or BESIDE_MOST.
//
//////////////////////////////////////////////////////////////////////////
uint8 CWalkerCompany::FindFreePlace(uint16 uiWith)
{
	uint16	uiWho;
	size	ui;
	uint8	uiTaken;
	uint8	uiAt;

	uiTaken = 0;
	for (ui = 0; ui < mauiAtSides.NumElements(); ui++)
	{
		uiWho = *mauiAtSides.Get(ui);
		uiTaken |= (IsBeside(uiWho) && (mpcWalkers->Get(uiWho)->uiBeside == uiWith)) ? (uint8)(1 << mpcWalkers->Get(uiWho)->uiBesideAt) : (uint8)0;
	}
	for (uiAt = 0; (uiAt < BESIDE_MOST) && ((uiTaken & (1 << uiAt)) != 0); uiAt++)
	{
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// How many walk with somebody.
//
//////////////////////////////////////////////////////////////////////////
int32 CWalkerCompany::CountBeside(uint16 uiWith)
{
	uint16	uiWho;
	size	ui;
	int32	iCount;

	iCount = 0;
	for (ui = 0; ui < mauiAtSides.NumElements(); ui++)
	{
		uiWho = *mauiAtSides.Get(ui);
		iCount += (IsBeside(uiWho) && (mpcWalkers->Get(uiWho)->uiBeside == uiWith)) ? 1 : 0;
	}
	return iCount;
}
bool CWalkerCompany::IsBeside(uint16 uiWho) { return mpcWalkers->Get(uiWho)->uiLeg == WK_Beside; }
void CWalkerCompany::SetPaceMost(uint16 uiWho, uint8 uiPaceMost) { mpcWalkers->Get(uiWho)->uiPaceMost = uiPaceMost; }


//////////////////////////////////////////////////////////////////////////
//
// Right beside somebody who isn't on their way anywhere for the moment, such as at a stop.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CWalkerCompany::GetAside(SCityWalker* psWith)
{
	SInt32Vec2	sAside;

	sAside = GetSideStep(GetSideAfter(psWith->uiFacing));
	return SInt32Vec2(psWith->sPlace.x + sAside.x * BESIDE_FAR, psWith->sPlace.y + sAside.y * BESIDE_FAR);
}


//////////////////////////////////////////////////////////////////////////
//
// To the right of whoever they're beside, or to the left or behind if there isn't the room.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CWalkerCompany::GetBeside(SCityWalker* psWith)
{
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	int32		iLane;

	if (!mpcWalkers->IsOnFoot(psWith) || psWith->asRoom.IsEmpty())
	{
		return GetAside(psWith);
	}
	psRoom = psWith->asRoom.Get(mpcWalkers->GetWayRooms()->GetNow(psWith));
	sLeft = mpcWalkers->GetWayRooms()->GetLeftAt(psWith, mpcWalkers->GetWayRooms()->GetNow(psWith));
	iLane = GetPassLane(psWith->sPassing.sAside, sLeft);
	if (iLane - BESIDE_FAR >= -psRoom->iRight - BESIDE_TIGHT)
	{
		return GetFlat(GetPassBeside(psWith->sPlace, sLeft, -BESIDE_FAR));
	}
	if (iLane + BESIDE_FAR <= psRoom->iLeft + BESIDE_TIGHT)
	{
		return GetFlat(GetPassBeside(psWith->sPlace, sLeft, BESIDE_FAR));
	}
	return GetFlat(GetPassBeside(psWith->sPlace, SInt32Vec2(sLeft.y, -sLeft.x), BESIDE_FAR));		//Behind.
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever has one of the places with somebody is to be: the second pair's behind the first.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CWalkerCompany::GetPlaceOf(SCityWalker* psWalker, SCityWalker* psWith)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sLeft;

	sPlace = (psWalker->uiBesideAt == 1) ? GetFlat(psWith->sPlace) : GetBeside(psWith);
	if (psWalker->uiBesideAt == 0)
	{
		return sPlace;
	}
	if (!mpcWalkers->IsOnFoot(psWith) || psWith->asRoom.IsEmpty())
	{
		sLeft = GetSideStep((ECitySide)psWith->uiFacing);
		return SInt32Vec2(sPlace.x - sLeft.x * BESIDE_BACK, sPlace.y - sLeft.y * BESIDE_BACK);
	}
	sLeft = mpcWalkers->GetWayRooms()->GetLeftAt(psWith, mpcWalkers->GetWayRooms()->GetNow(psWith));
	return GetFlat(GetPassBeside(SInt32Vec3(sPlace.x, sPlace.y, psWith->sPlace.z), SInt32Vec2(sLeft.y, -sLeft.x), BESIDE_BACK));
}


//////////////////////////////////////////////////////////////////////////
//
// They walk to the side of whoever they're beside, who goes slower until they've caught up.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerCompany::KeepBeside(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SCityWalker*	psWith;
	SInt32Vec2		sTo;
	int32			iPace;
	int32			iFar;
	int32			iMost;

	psWalker = mpcWalkers->Get(uiWho);
	psWith = mpcWalkers->Get(psWalker->uiBeside);
	if (!mpcWalkers->IsWalking(psWalker->uiBeside))
	{
		LeaveSide(uiWho);
		return;
	}
	psWalker->bUnseen = !mpcWalkers->IsSeen(psWalker->uiBeside);
	psWalker->iStorey = psWith->iStorey;
	if (psWalker->bUnseen || (GetPassFar(psWalker->sPlace, psWith->sPlace) > BESIDE_LOST))
	{
		psWalker->sPlace = psWith->sPlace;
		psWalker->sPassing.sAside = psWith->sPassing.sAside;
		return;
	}

	if (mpcWalkers->IsClimbing(psWalker->uiBeside))
	{
		KeepBehind(uiWho);
		return;
	}

	sTo = GetPlaceOf(psWalker, psWith);
	iPace = psWalker->uiPace;
	iFar = GetLongerWay(sTo, GetFlat(psWalker->sPlace));
	if (iFar > BESIDE_BEHIND)
	{
		iMost = Lesser(iPace, psWith->uiPace);
		psWith->uiPaceMost = (uint8)Lesser((int32)psWith->uiPaceMost, (iFar > BESIDE_CATCH) ? iMost / 2 : (iMost - BESIDE_SLOWER));
	}
	if (iFar > iPace)
	{
		sTo.Init(psWalker->sPlace.x + (sTo.x - psWalker->sPlace.x) * iPace / iFar, psWalker->sPlace.y + (sTo.y - psWalker->sPlace.y) * iPace / iFar);
	}
	psWalker->uiWalked += (uint32)Lesser(iFar, iPace);
	psWalker->uiStood = (Lesser(iFar, iPace) > 0) ? 0 : psWalker->uiStood;	//Tick only knows of those who go by themselves.
	psWalker->uiFacing = psWith->uiFacing;
	psWalker->uiHeading = psWith->uiHeading;
	psWalker->sPlace.Init(sTo.x, sTo.y, psWith->sPlace.z);
	psWalker->sPassing.sAside.Init(0, 0);		//They're on a line of their own until they've caught up.
	if (iFar <= BESIDE_CATCH)
	{
		psWalker->sPassing.sAside.Init(sTo.x - psWith->GetLine().x, sTo.y - psWith->GetLine().y);
	}
	mpcWalkers->GetPassing()->Move(uiWho, psWalker->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// There's no room for two side by side on a fire escape: they go down it one after the other.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerCompany::KeepBehind(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SInt32Vec3		sTo;
	SInt32Vec3		sBy;
	int32			iPace;
	int32			iFar;

	psWalker = mpcWalkers->Get(uiWho);
	sTo = mpcWalkers->GetClimbBehind(psWalker->uiBeside, BESIDE_FAR);
	sBy.Init(sTo.x - psWalker->sPlace.x, sTo.y - psWalker->sPlace.y, sTo.z - psWalker->sPlace.z);
	iPace = psWalker->uiPace;
	iFar = Greater(Greater(abs(sBy.x), abs(sBy.y)), abs(sBy.z));
	if (iFar > iPace)
	{
		sTo.Init(psWalker->sPlace.x + sBy.x * iPace / iFar, psWalker->sPlace.y + sBy.y * iPace / iFar, psWalker->sPlace.z + sBy.z * iPace / iFar);
	}
	psWalker->uiWalked += (uint32)Lesser(iFar, iPace);
	psWalker->uiStood = (iFar > 0) ? 0 : psWalker->uiStood;
	psWalker->uiFacing = mpcWalkers->Get(psWalker->uiBeside)->uiFacing;
	psWalker->uiHeading = mpcWalkers->Get(psWalker->uiBeside)->uiHeading;
	psWalker->sPlace = sTo;
	psWalker->sPassing.sAside.Init(0, 0);
	mpcWalkers->GetPassing()->Move(uiWho, psWalker->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever they were beside has got there, and they go the rest of the way by themselves.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerCompany::LeaveSide(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SPlace			sGoal;

	psWalker = mpcWalkers->Get(uiWho);
	sGoal = psWalker->sGoal;
	mpcWalkers->Start(uiWho, mpcWalkers->GetLinePlace(psWalker), sGoal);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever somebody's beside goes no faster than the slowest of them, or waits.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerCompany::SetPaces(void)
{
	SCityWalker*	psWith;
	SCityWalker*	psWalker;
	uint16			uiWho;
	size			ui;
	int32			i;

	for (i = 0; i < 2; i++)
	{
		for (ui = 0; ui < mpcWalkers->NumWalking(); ui++)
		{
			uiWho = mpcWalkers->GetWalking(ui);
			if (IsBeside(uiWho))
			{
				psWalker = mpcWalkers->Get(uiWho);
				psWith = mpcWalkers->Get(psWalker->uiBeside);
				if (psWith->uiPaceMost == PACE_WAITS)
				{
					continue;		//For one more.
				}
				psWith->uiPaceMost = (i == 0) ? psWith->uiPace : (uint8)Lesser(psWith->uiPaceMost, psWalker->uiPace);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of those who are beside somebody, once everybody else has gone on.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerCompany::Pass(void)
{
	uint32	uiWalked;
	uint16	uiWho;
	size	ui;

	SetPaces();
	mauiAtSides.ReInit();
	for (ui = mpcWalkers->NumWalking(); ui > 0; ui--)
	{
		uiWho = mpcWalkers->GetWalking(ui - 1);
		if (IsBeside(uiWho))
		{
			mauiAtSides.Add(&uiWho);
			uiWalked = mpcWalkers->Get(uiWho)->uiWalked;
			KeepBeside(uiWho);
			mpcWalkers->Get(uiWho)->uiStood = (uint16)((mpcWalkers->Get(uiWho)->uiWalked != uiWalked) ? 0 : mpcWalkers->Get(uiWho)->uiStood);
		}
	}}
size CWalkerCompany::NumAtSides(void) const { return mauiAtSides.NumElements(); }
uint16 CWalkerCompany::GetAtSide(size ui) { return *mauiAtSides.Get(ui); }

