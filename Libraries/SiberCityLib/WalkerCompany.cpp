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
#include "CityUnits.h"


#define BESIDE_FAR			88					//Between the middles of two who walk side by side.
#define BESIDE_TIGHT		24					//How much nearer to a wall than somebody by themselves they'd go for it.
#define BESIDE_BEHIND		48					//As far from where they'd be as this, and the other goes a little slower.
#define BESIDE_SLOWER		3					//By so much.
#define BESIDE_FROM			(3 * TRAFFIC_CELL)
#define BESIDE_FROM_HIGH	TRAFFIC_CELL
#define BESIDE_LOST			(4 * TRAFFIC_CELL)
#define WAIT_ARRIVED		8					//Game cells from where they're going that someone who stands still is there.


//////////////////////////////////////////////////////////////////////////
//
// Two who are to walk together have set off apart.  Whoever's nearer to where the first of them is going all but stops, until the
// other's there.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::WaitForOther(uint16 uiWho, uint16 uiWith)
{
	SInt32Vec2	sGoal;
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	bool		bFirst;

	sGoal = GetPlaceCell(Get(uiWho)->sGoal);
	sOne = GetPlaceCell(GetPlace(uiWho));
	sOther = GetPlaceCell(GetPlace(uiWith));
	bFirst = IsWalking(uiWith) ? (GetCellsApart(sOne, sGoal) <= GetCellsApart(sOther, sGoal)) : (GetLongerWay(sOther, sGoal) > WAIT_ARRIVED);
	Get(uiWho)->uiPaceMost = (bFirst && !IsCrossing(uiWho)) ? PACE_WAITS : 0;		//Not in the traffic's way.
	Get(uiWith)->uiPaceMost = (!bFirst && !IsCrossing(uiWith)) ? PACE_WAITS : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// From now on they go where somebody else does, at their side, until that one's there.  False, and they go on by themselves, if
// they aren't near them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::WalkBeside(uint16 uiWho, uint16 uiWith)
{
	SCityWalker*	psWalker;
	SCityWalker*	psWith;

	psWalker = Get(uiWho);
	psWith = Get(uiWith);
	if (!IsOnFoot(psWalker) || !IsOnFoot(psWith) || (GetPassFar(psWalker->sPlace, psWith->sPlace) > BESIDE_FROM) || (abs(psWalker->sPlace.z - psWith->sPlace.z) > BESIDE_FROM_HIGH))
	{
		return false;
	}
	psWalker->uiLeg = WK_Beside;
	psWalker->uiBeside = uiWith;
	psWalker->sLift.uiPlace = LIFT_PLACE_NONE;		//They have none yet in a car that's been called already.
	mauiAtSides.Add(&uiWho);
	psWalker->sPassing.uiState = PS_None;
	psWith->uiPaceMost = (uint8)Lesser(psWalker->uiPace, psWith->uiPace);
	return true;
}


bool CCityWalkers::IsBeside(uint16 uiWho) { return Get(uiWho)->uiLeg == WK_Beside; }
void CCityWalkers::SetPaceMost(uint16 uiWho, uint8 uiPaceMost) { Get(uiWho)->uiPaceMost = uiPaceMost; }


//////////////////////////////////////////////////////////////////////////
//
// Right beside somebody who isn't on their way anywhere for the moment, such as at a stop.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityWalkers::GetAside(SCityWalker* psWith)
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
SInt32Vec2 CCityWalkers::GetBeside(SCityWalker* psWith)
{
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	int32		iLane;

	if (!IsOnFoot(psWith) || psWith->asRoom.IsEmpty())
	{
		return GetAside(psWith);
	}
	psRoom = psWith->asRoom.Get(mcWayRooms.GetNow(psWith));
	sLeft = mcWayRooms.GetLeftAt(psWith, mcWayRooms.GetNow(psWith));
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
// They walk to the side of whoever they're beside, who goes slower until they've caught up.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::KeepBeside(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SCityWalker*	psWith;
	SInt32Vec2		sTo;
	int32			iPace;
	int32			iFar;

	psWalker = Get(uiWho);
	psWith = Get(psWalker->uiBeside);
	if (!IsWalking(psWalker->uiBeside))
	{
		LeaveSide(uiWho);
		return;
	}
	psWalker->bUnseen = !IsSeen(psWalker->uiBeside);
	psWalker->iStorey = psWith->iStorey;
	if (psWalker->bUnseen || (GetPassFar(psWalker->sPlace, psWith->sPlace) > BESIDE_LOST))
	{
		psWalker->sPlace = psWith->sPlace;
		psWalker->sPassing.sAside = psWith->sPassing.sAside;
		return;
	}

	sTo = GetBeside(psWith);
	iPace = psWalker->uiPace;
	iFar = GetLongerWay(sTo, GetFlat(psWalker->sPlace));
	psWith->uiPaceMost = (uint8)Lesser(iPace, psWith->uiPace);
	if (iFar > BESIDE_BEHIND)
	{
		psWith->uiPaceMost = (uint8)((iFar > BESIDE_CATCH) ? psWith->uiPaceMost / 2 : (psWith->uiPaceMost - BESIDE_SLOWER));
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
	mcPassing.Move(uiWho, psWalker->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever they were beside has got there, and they go the rest of the way by themselves.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LeaveSide(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SPlace			sGoal;

	psWalker = Get(uiWho);
	sGoal = psWalker->sGoal;
	Start(uiWho, GetLinePlace(psWalker), sGoal);
}
