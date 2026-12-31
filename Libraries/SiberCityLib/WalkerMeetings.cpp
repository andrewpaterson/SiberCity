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


#define LANE_ROOM_LOOK	10	//How many places ahead people see that there'll be less room.
#define SIDEWAYS_AFTER	6	//Ticks of being held up until someone turns sideways to get by,
#define SIDEWAYS_TICKS	40	//and how long they go like that.
#define BLOCKED_AFTER	20	//Ticks until two who are in each other's way have it out,
#define BLOCKED_TICKS	60	//and how long that takes if nobody says who gives way.
#define HELD_UP_TICKS	10
#define ROUND_WORTH		2	//How many times as far another way may be,
#define ROUND_ANYWAY	32	//and so many fine cells on top.
#define MEET_FAR		160	//They aren't face to face if they're further off.
#define SQUEEZE_STANDER	30	//Ticks until they push by someone who only stands there,
#define SQUEEZE_WALKER	300	//and by anybody.
#define SQUEEZE_CROWD	20	//The same in a crowd, where those behind them would all be held up as long.
#define SQUEEZE_QUARREL	140	//And by two who have it out, or whoever waits behind them.
#define QUEUE_LOOK		8	//As many of those before them as they see past.
#define REFUGE_FAR		60	//How many places back they'd go,
#define REFUGE_SEEN		80	//and how much of the other's way they keep clear of.
#define REFUGE_CLEAR	144
#define ASIDE_TICKS		300	//The longest that they'd wait there.
#define KERB_SLOWER		30	//and from which they go at half the pace if it isn't clear.


//////////////////////////////////////////////////////////////////////////
//
// Among those who mind each other, with where they're going.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::AddPassed(SCityWalker* psWalker)
{
	SPassed*	psPassed;
	SInt32Vec3	sLine;

	if (psWalker->asRoom.IsEmpty())
	{
		mcWayRooms.Find(psWalker);
	}
	sLine = psWalker->GetLine();
	psPassed = mcPassing.Add(GetWho(psWalker), &psWalker->sPassing, psWalker->sPlace, GetPace(psWalker));
	mcPassing.FindAhead(psPassed, sLine, &psWalker->asRoom, mcWayRooms.GetNow(psWalker));
	psPassed->bRunning = psWalker->bRunning;
	psPassed->bWaits = (sLine.x == psWalker->sNext.x) && (sLine.y == psWalker->sNext.y) && MustWait(psWalker);
	psPassed->bWaits = psPassed->bWaits || IsHeldAtLift(psWalker) || IsHeldAtDoor(psWalker);
	psPassed->bEnds = ((size)psWalker->uiRoute + 1 >= psWalker->asRoute.NumElements()) && !psWalker->asRoom.IsEmpty() &&
		(GetPassFar(psPassed->sGoal, psWalker->asRoom.Tail()->sPlace) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody who's seen on foot sees who else is there.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LookAhead(void)
{
	SCityWalker*	psWalker;
	size			ui;
	uint16			uiWho;

	mcPassing.Begin();
	mpcWays->ClearStairs();
	if (miShownFar < 0)
	{
		return;
	}
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		TellDoors(Get(GetWalking(ui)));
	}
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		uiWho = *mauiWalking.Get(ui);
		psWalker = Get(uiWho);
		if (IsWatched(psWalker))
		{
			AddPassed(psWalker);
		}
	}
	for (ui = 0; ui < mauiWalking.NumElements(); ui++)
	{
		uiWho = *mauiWalking.Get(ui);
		if (IsBeside(uiWho) && IsSeen(uiWho))
		{
			mcPassing.Add(uiWho, NULL, Get(uiWho)->sPlace, 0)->uiBeside = Get(uiWho)->uiBeside;
		}
	}
	for (ui = 0; ui < masStanders.NumElements(); ui++)
	{
		if (mcPassing.Get(masStanders.Get(ui)->uiWho) == NULL)
		{
			mcPassing.Add(masStanders.Get(ui)->uiWho, NULL, masStanders.Get(ui)->sPlace, 0);
		}
	}
	for (ui = 0; (mpcTraffic != NULL) && (ui < mauiWalking.NumElements()); ui++)
	{
		LookAtRoad(Get(GetWalking(ui)));
	}
	mcPassing.Look();
}


//////////////////////////////////////////////////////////////////////////
//
// Where to the side of their line they'll be next: a little nearer to the lane they mean to be in, or to as much of it as there
// is room for.  They're back on the line by the end of their way.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityWalkers::Glide(SCityWalker* psWalker, int32 iPace)
{
	SPassing*	psPassing;
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	SInt32Vec2	sTo;
	size		uiNow;
	size		uiNum;
	size		ui;
	int32		iAside;
	int32		iNow;
	int32		iMost;
	int32		iBy;
	int32		iFar;
	bool		bLast;
	bool		bRoad;

	psPassing = &psWalker->sPassing;
	uiNum = psWalker->asRoom.NumElements();
	iBy = GetPassOver(iPace, false);
	sTo.Init(0, 0);
	if ((uiNum > 0) && mcPassing.IsWalker(GetWho(psWalker)))
	{
		uiNow = mcWayRooms.GetNow(psWalker);
		psRoom = psWalker->asRoom.Get(uiNow);
		sLeft = mcWayRooms.GetLeftAt(psWalker, uiNow);
		iAside = GetPassTo(psPassing, psPassing->iLane, psRoom->iLeft, psRoom->iRight, psRoom->iRoad);
		bRoad = psPassing->uiRoadside == RO_Out;
		bLast = (size)psWalker->uiRoute + 1 >= psWalker->asRoute.NumElements();
		for (ui = uiNow; (ui < uiNum) && (ui < uiNow + LANE_ROOM_LOOK); ui++)
		{
			psRoom = psWalker->asRoom.Get(ui);
			iMost = (iAside > 0) ? psRoom->iLeft : psRoom->iRight;
			iMost = (bRoad && ((psRoom->iRoad > 0) == (iAside > 0)) && (psRoom->iRoad != PASS_ROAD_UNKNOWN)) ? Greater(iMost, abs(psRoom->iRoad)) : iMost;
			iMost += (int32)(ui - uiNow) * PASS_ROOM_FAR / (bRoad ? 2 : 4);
			iMost = bLast ? Lesser(iMost, (int32)(uiNum - 1 - uiNow) * PASS_ROOM_FAR / 2) : iMost;
			iAside = (iAside > 0) ? Lesser(iAside, iMost) : Greater(iAside, -iMost);
		}
		sTo = GetPassOffset(sLeft, iAside);
		iNow = GetPassLane(psPassing->sAside, sLeft);
		psRoom = psWalker->asRoom.Get(uiNow);
		iBy = GetPassOver(iPace, (psPassing->uiEaseTo == 0) || (psPassing->uiHeld > 0) || (iNow > psRoom->iLeft) || (iNow < -psRoom->iRight) || (psPassing->uiRoadside != RO_None));
	}
	sTo.Init(sTo.x - psPassing->sAside.x, sTo.y - psPassing->sAside.y);
	iFar = Greater(abs(sTo.x), abs(sTo.y));
	if (iFar > iBy)
	{
		sTo.Init(sTo.x * iBy / iFar, sTo.y * iBy / iFar);
	}
	return SInt32Vec2(psPassing->sAside.x + sTo.x, psPassing->sAside.y + sTo.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Round a corner, what's left of a step along the way and the one to its side may come to more than a step.  They're that much
// further from their line instead.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LimitStep(SCityWalker* psWalker, SInt32Vec3 sWas)
{
	SInt32Vec3	sLine;
	int32		iPace;

	if (!IsOnFoot(psWalker))
	{
		return;
	}
	iPace = GetPace(psWalker);
	sLine = psWalker->GetLine();
	psWalker->sPlace.x = Lesser(Greater(psWalker->sPlace.x, sWas.x - iPace), sWas.x + iPace);
	psWalker->sPlace.y = Lesser(Greater(psWalker->sPlace.y, sWas.y - iPace), sWas.y + iPace);
	psWalker->sPassing.sAside.Init(psWalker->sPlace.x - sLine.x, psWalker->sPlace.y - sLine.y);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of walking, by or round whoever else is there.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::WalkAmong(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SInt32Vec3	sLine;
	SInt32Vec3	sGo;
	SInt32Vec3	sWas;
	SInt32Vec2	sWasAside;
	SInt32Vec2	sAside;
	uint16		uiWho;
	uint16		uiBy;
	int32		iPace;
	int32		iFar;
	bool		bWaits;

	uiWho = GetWho(psWalker);
	psPassing = &psWalker->sPassing;
	iPace = GetPace(psWalker);
	CallLift(psWalker);
	if (!mcPassing.IsWalker(uiWho))
	{
		psPassing->uiState = PS_None;
		psPassing->uiEase = PASS_EASE_WHOLE;
		psPassing->uiHeld = 0;
		if ((psPassing->sAside.x == 0) && (psPassing->sAside.y == 0))
		{
			if (!IsHeldInMiddle(psWalker, iPace) && !IsBeforeVehicle(psWalker))
			{
				Walk(psWalker, iPace);
			}
			return;
		}
	}
	if (psPassing->uiState != PS_None)
	{
		Meet(psWalker);
		return;
	}
	Stumble(psWalker);

	psPassing->uiSideways = psWalker->bRunning ? (uint8)Greater((int32)psPassing->uiSideways, 2) : psPassing->uiSideways;		//They brush past.
	psPassing->uiEase = (uint8)((psPassing->uiEase < psPassing->uiEaseTo) ? psPassing->uiEase + 1 : Greater((int32)psPassing->uiEaseTo, psPassing->uiEase - 2));
	iPace = iPace * psPassing->uiEase / PASS_EASE_WHOLE;
	if (psPassing->uiSqueeze > 0)
	{
		psPassing->uiSqueeze--;
		iPace = psPassing->bCrowd ? GetPace(psWalker) : GetPace(psWalker) / 2;
	}

	sLine = psWalker->GetLine();
	iFar = GetWalkFar(psWalker->sNext, sLine);
	bWaits = (iFar == 0) && WaitAtKerb(psWalker);
	if (psWalker->bStill)
	{
		bWaits = true;
		iPace = 0;
	}
	else if ((iFar > 0) && (iFar <= KERB_SLOWER * iPace) && IsNearKerb(psWalker) && !CanDash(psWalker, iFar / iPace))
	{
		iPace = (iPace + 1) / 2;		//So as not to have to stop.
	}
	else if (IsHeldInMiddle(psWalker, iPace) || IsBeforeVehicle(psWalker) || IsHeldAtLift(psWalker) || KnockAtDoor(psWalker) || WaitAtPlace(psWalker))
	{
		bWaits = true;
		iPace = 0;
	}
	else if (IsAtLift(psWalker))
	{
		TakeStep(psWalker);
		return;
	}
	sGo.Init(0, 0, 0);
	if (iFar > 0)
	{
		sGo.Init((psWalker->sNext.x - sLine.x) * Lesser(iPace, iFar) / iFar, (psWalker->sNext.y - sLine.y) * Lesser(iPace, iFar) / iFar, 0);
	}
	sAside = Glide(psWalker, GetPace(psWalker));
	if (Greater(abs(sGo.x + sAside.x - psPassing->sAside.x), abs(sGo.y + sAside.y - psPassing->sAside.y)) > GetPace(psWalker))
	{
		sAside = psPassing->sAside;
	}
	if (!mcPassing.CanMove(uiWho, SInt32Vec3(sLine.x + sGo.x + sAside.x, sLine.y + sGo.y + sAside.y, sLine.z), &uiBy))
	{
		if (mcPassing.CanMove(uiWho, SInt32Vec3(psWalker->sPlace.x + sGo.x, psWalker->sPlace.y + sGo.y, sLine.z), &uiBy))
		{
			sAside = psPassing->sAside;
		}
		else
		{
			iPace = 0;
			psPassing->uiHeldBy = uiBy;
			bWaits = bWaits || IsBehindLift(psWalker, uiBy);
			sAside = mcPassing.CanMove(uiWho, SInt32Vec3(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z), &uiBy) ? sAside : psPassing->sAside;
		}
	}

	sWasAside = psPassing->sAside;
	psWalker->sPlace.Init(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z);
	psPassing->sAside = sAside;
	if (iPace > 0)
	{
		sWas = SInt32Vec3(sLine.x + sWasAside.x, sLine.y + sWasAside.y, sLine.z);
		Walk(psWalker, iPace);
		LimitStep(psWalker, sWas);
		psPassing->uiHeld = (iPace * PASS_EASE_WHOLE < GetPace(psWalker)) ? psPassing->uiHeld : (uint16)0;
	}
	else if (!bWaits)
	{
		psPassing->uiHeld++;
	}
	SetDown(psWalker);
	mcPassing.Move(uiWho, psWalker->sPlace);
	psPassing->uiSideways = (uint8)Greater((int32)psPassing->uiSideways - 1, 0);
	if (psPassing->uiRoadside == RO_Back)
	{
		ComeUp(psWalker);
		return;
	}
	if (psPassing->uiHeld < SIDEWAYS_AFTER)
	{
		return;
	}
	if (psPassing->uiHeld < BLOCKED_AFTER)
	{
		psPassing->uiSideways = SIDEWAYS_TICKS;
		return;
	}

	uiBy = mcPassing.FindBlocker(uiWho);
	if (psPassing->bCrowd && (psPassing->uiHeld < SQUEEZE_QUARREL) && IsBehindBlocked(uiWho))
	{
		return;			//They look on, for a while.
	}
	if ((uiBy != PASS_NONE) && psPassing->bCrowd)
	{
		mcPassing.Squeeze(psPassing);
	}
	else if ((uiBy != PASS_NONE) && (IsOffKerb(psWalker) || IsOffKerb(Get(uiBy))))
	{
		mcPassing.Squeeze(psPassing);		//It's no place to stand and have it out.
	}
	else if ((uiBy != PASS_NONE) && (Get(uiBy)->sPassing.uiState == PS_None) && (GetPassFar(psWalker->sPlace, Get(uiBy)->sPlace) > MEET_FAR))
	{
		GiveWay(uiWho, uiBy);			//They've both stopped for one another, and needn't have.
	}
	else if ((uiBy != PASS_NONE) && (Get(uiBy)->sPassing.uiState == PS_None))
	{
		Block(uiWho, uiBy);
	}
	else if ((psPassing->uiHeld >= (psPassing->bCrowd ? SQUEEZE_CROWD : SQUEEZE_WALKER)) || ((psPassing->uiHeld >= SQUEEZE_STANDER) && (psPassing->uiHeldBy != PASS_NONE) &&
		(!mcPassing.IsWalker(psPassing->uiHeldBy) || Get(psPassing->uiHeldBy)->bStill)))
	{
		mcPassing.Squeeze(psPassing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's two who stand before one another that hold them up, or hold up whoever does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsBehindBlocked(uint16 uiWho)
{
	uint16	uiBy;
	int32	i;

	uiBy = Get(uiWho)->sPassing.uiHeldBy;
	for (i = 0; (i < QUEUE_LOOK) && (uiBy != PASS_NONE) && mcPassing.IsWalker(uiBy); i++)
	{
		if (Get(uiBy)->sPassing.uiState == PS_Blocked)
		{
			return true;
		}
		uiBy = Get(uiBy)->sPassing.uiHeldBy;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who can't get by stop, until somebody says who gives way or a while's gone by.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Block(uint16 uiWho, uint16 uiOther)
{
	SBlocked*	psBlocked;

	StandBefore(Get(uiWho), uiOther);
	StandBefore(Get(uiOther), uiWho);
	SetBlockedFor(uiWho, uiOther, BLOCKED_TICKS);
	psBlocked = masBlocked.Add();
	psBlocked->uiWho = uiWho;
	psBlocked->uiOther = uiOther;
}


//////////////////////////////////////////////////////////////////////////
//
// One of two who can't get by each other.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StandBefore(SCityWalker* psWalker, uint16 uiOther)
{
	psWalker->sPassing.uiState = PS_Blocked;
	psWalker->sPassing.uiFor = uiOther;
	psWalker->sPassing.uiHeld = 0;
	FaceTo(psWalker, Get(uiOther)->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone goes back to where they can be passed, and the other goes on.  If there's nowhere for them to then the other does, and
// if there isn't for either they push by.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::GiveWay(uint16 uiWho, uint16 uiTo)
{
	SCityWalker*	psWalker;
	SCityWalker*	psOther;

	psWalker = Get(uiWho);
	psOther = Get(uiTo);
	psWalker->sPassing.EndMeeting();
	if (psOther->sPassing.uiState == PS_Blocked)
	{
		psOther->sPassing.EndMeeting();
	}
	if (!mcPassing.IsWalker(uiWho) || !mcPassing.IsWalker(uiTo) || !IsOnFoot(psWalker) || !IsOnFoot(psOther) || TakeRefuge(psWalker, psOther))
	{
		return;
	}
	if ((psOther->sPassing.uiState != PS_None) || !TakeRefuge(psOther, psWalker))
	{
		mcPassing.Squeeze(&psWalker->sPassing);
		mcPassing.Squeeze(&psOther->sPassing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest place that the other can get by, there or behind them.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::FindRefuge(SCityWalker* psWalker, SCityWalker* psOther, SRefuge* psDest)
{
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	size		uiNow;
	size		ui;

	uiNow = psWalker->asRoom.IsEmpty() ? 0 : mcWayRooms.GetNow(psWalker);
	if (!psWalker->asRoom.IsEmpty())
	{
		//They may only have to stand where they are.
		psRoom = psWalker->asRoom.Get(uiNow);
		sLeft = mcWayRooms.GetLeftAt(psWalker, uiNow);
		if (FindRefugeBeside(psWalker->GetLine(), sLeft, psRoom, psOther, &psDest->iLane))
		{
			psDest->bHere = true;
			psDest->uiRoom = (uint16)uiNow;
			psDest->iFar = 0;
			return true;
		}
	}
	for (ui = uiNow; (ui > 0) && (uiNow - ui < REFUGE_FAR); ui--)
	{
		psRoom = psWalker->asRoom.Get(ui - 1);
		if ((psWalker->uiLeg == WK_Indoors) && psWalker->asIndoors.Get(psRoom->uiStep)->bLift)
		{
			return false;
		}
		if ((psWalker->uiLeg == WK_Street) && mcWayRooms.IsInTraffic(GetWalkCell(psRoom->sPlace)))
		{
			return false;
		}
		sLeft = mcWayRooms.GetLeftAt(psWalker, ((ui == 1) && (psWalker->asRoom.NumElements() > 1)) ? 1 : ui - 1);
		if (FindRefugeBeside(psRoom->sPlace, sLeft, psRoom, psOther, &psDest->iLane))
		{
			psDest->bHere = false;
			psDest->uiRoom = (uint16)(ui - 1);
			psDest->iFar = (int32)(uiNow - ui) + 1;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// As far as there's room to one side of a place or the other, the left first.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::FindRefugeBeside(SInt32Vec3 sAt, SInt32Vec2 sLeft, SWayRoom* psRoom, SCityWalker* psOther, int16* piLane)
{
	*piLane = psRoom->iLeft;
	if (IsRefuge(GetPassBeside(sAt, sLeft, *piLane), psOther))
	{
		return true;
	}
	*piLane = (int16)-psRoom->iRight;
	return IsRefuge(GetPassBeside(sAt, sLeft, *piLane), psOther);
}


//////////////////////////////////////////////////////////////////////////
//
// They go there.  False if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::TakeRefuge(SCityWalker* psWalker, SCityWalker* psOther)
{
	SRefuge	sRefuge;

	if (psWalker->sPassing.bCrowd || !FindRefuge(psWalker, psOther, &sRefuge))		//Everybody behind them would have to go back too.
	{
		return false;
	}
	if (!sRefuge.bHere)
	{
		psWalker->uiRoom = (uint16)(mcWayRooms.GetNow(psWalker) - 1);
	}
	psWalker->sPassing.uiState = (uint16)(sRefuge.bHere ? PS_Aside : PS_Back);
	psWalker->sPassing.uiBackTo = sRefuge.uiRoom;
	psWalker->sPassing.iLane = sRefuge.iLane;
	psWalker->sPassing.uiFor = GetWho(psOther);
	psWalker->sPassing.uiLeft = ASIDE_TICKS;
	psWalker->sPassing.uiHeld = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many places back along their way they'd have to go to let another by, or INT32_MAX if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetFarBack(uint16 uiWho, uint16 uiTo)
{
	SRefuge	sRefuge;

	return FindRefuge(Get(uiWho), Get(uiTo), &sRefuge) ? sRefuge.iFar : INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who are blocked stand there for so long, if nobody says which gives way before.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetBlockedFor(uint16 uiWho, uint16 uiOther, int32 iTicks)
{
	Get(uiWho)->sPassing.uiLeft = (uint16)iTicks;
	Get(uiOther)->sPassing.uiLeft = (uint16)(iTicks + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd be walking if it weren't for others.  Not those who wait at a kerb, or have it out with somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsHeldUp(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = Get(uiWho);
	if (!mcPassing.IsWalker(uiWho) || !IsOnFoot(psWalker) || (psWalker->uiStood < HELD_UP_TICKS) || (psWalker->sPassing.uiState == PS_Blocked))
	{
		return false;
	}
	return (psWalker->sPassing.uiHeldBy != PASS_NONE) && !((psWalker->uiLeg == WK_Street) && (psWalker->GetLine().x == psWalker->sNext.x) && (psWalker->GetLine().y == psWalker->sNext.y));
}


//////////////////////////////////////////////////////////////////////////
//
// The side that what they wait for comes from, or CS_Max if they don't wait for anything.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityWalkers::FindLook(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SIndoorStep*	psLift;
	SInt32Vec3		sLift;

	psWalker = Get(uiWho);
	if (IsAtStop(uiWho))
	{
		return (uint8)GetSideAfter(psWalker->uiFacing);		//They look at the road, and what drives there keeps left.
	}
	psLift = FindLift(psWalker);
	if (psLift == NULL)
	{
		return CS_Max;
	}
	sLift = GetFineMiddle(psLift->sPlace, psWalker->sPlace.z);
	if (abs(sLift.x - psWalker->sPlace.x) >= abs(sLift.y - psWalker->sPlace.y))
	{
		return (uint8)((sLift.x >= psWalker->sPlace.x) ? CS_East : CS_West);
	}
	return (uint8)((sLift.y >= psWalker->sPlace.y) ? CS_South : CS_North);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's there already isn't, though the way that they came by is kept until the next tick: when another part of the city is
// shown, whoever's in it is brought up to now, and may have got there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsOnStair(uint16 uiWho)
{
	SCityWalker*	psWalker;
	int32			iFrom;

	psWalker = Get(uiWho);
	if (IsThere(psWalker) || (psWalker->uiLeg != WK_Indoors) || ((size)psWalker->uiStep >= psWalker->asIndoors.NumElements()))
	{
		return false;
	}
	iFrom = (psWalker->uiStep > 0) ? psWalker->asIndoors.Get(psWalker->uiStep - 1)->iStorey : GetPlaceStorey(psWalker->GetLeg()->sFrom);
	return (iFrom != psWalker->asIndoors.Get(psWalker->uiStep)->iStorey) && !psWalker->asIndoors.Get(psWalker->uiStep)->bLift;
}


//////////////////////////////////////////////////////////////////////////
//
// The storey that they're seen on.  Whoever's on a flight is on the one it goes
// up from until they're off it at the top, so that all of it is looked at with
// them.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::GetStoreyShown(uint16 uiWho)
{
	SCityWalker*	psWalker;
	int32			iFrom;

	psWalker = Get(uiWho);
	if (!IsOnStair(uiWho))
	{
		return psWalker->iStorey;
	}
	iFrom = (psWalker->uiStep > 0) ? psWalker->asIndoors.Get(psWalker->uiStep - 1)->iStorey : GetPlaceStorey(psWalker->GetLeg()->sFrom);
	return Lesser(iFrom, psWalker->iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
// Along masRound from where they are, instead of the way that they were on.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::TakeRound(SCityWalker* psWalker, SPlace sFrom)
{
	SIndoorStep	sStep;

	sStep = MakeFootStep(sFrom);
	psWalker->asIndoors.ReInit();
	psWalker->asIndoors.Add(&sStep);
	psWalker->asIndoors.InsertArrayAfterEnd(&masRound);
	psWalker->GetLeg()->sFrom = sFrom;
	psWalker->iStorey = sStep.iStorey;
	psWalker->uiStep = 0;
	psWalker->asRoom.ReInit();
	psWalker->sPassing.EndMeeting();
	psWalker->sPassing.uiHeldBy = PASS_NONE;
	psWalker->sLift.uiState = LR_None;
	psWalker->sLift.uiTicks = 0;
	TakeIndoorStep(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Another way through a building to where they're going, past whoever's in the way or by the lift if that's on the stairs.
// False if there's none, or it's much longer.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::GoRound(uint16 uiWho, uint16 uiBy)
{
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;
	SPlace			sFrom;
	SInt32Vec2		sAt;
	SInt32Vec2		sTo;
	size			ui;
	int32			iFar;
	bool			bStair;

	psWalker = Get(uiWho);
	if ((psWalker->uiLeg != WK_Indoors) || IsOnStair(uiWho) || !mcPassing.IsWalker(uiBy) || (Get(uiBy)->uiLeg != WK_Indoors))
	{
		return false;
	}
	psLeg = psWalker->GetLeg();
	sFrom = GetPlace(uiWho);
	bStair = IsOnStair(uiBy);
	if (!mpcWays->CanStand(sFrom) || !mpcWays->FindWayRound(&masRound, sFrom, psLeg->sTo, GetPlace(uiBy), bStair, psWalker->bGoods))
	{
		return false;
	}
	sAt = GetPlaceFine(sFrom);
	iFar = 0;
	for (ui = 0; ui < masRound.NumElements(); ui++)
	{
		sTo = masRound.Get(ui)->sPlace;
		iFar += GetLongerWay(sTo, sAt);
		sAt = sTo;
	}
	if (iFar > mpcWays->GetFar(sFrom, psLeg->sTo) * ROUND_WORTH + ROUND_ANYWAY)
	{
		return false;
	}
	TakeRound(psWalker, sFrom);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone there is clear of the rest of another's way, or of the way back that they're on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsRefuge(SInt32Vec3 sPlace, SCityWalker* psOther)
{
	size	uiFrom;
	size	uiTo;
	size	ui;

	if (psOther->asRoom.IsEmpty())
	{
		return true;
	}
	if (psOther->sPassing.uiState == PS_Back)
	{
		uiFrom = psOther->sPassing.uiBackTo;
		uiTo = (size)psOther->uiRoom + 1;
	}
	else
	{
		uiFrom = mcWayRooms.GetNow(psOther);
		uiTo = (uiFrom + REFUGE_SEEN < psOther->asRoom.NumElements()) ? uiFrom + REFUGE_SEEN : psOther->asRoom.NumElements();
	}
	for (ui = uiFrom; ui < uiTo; ui++)
	{
		if (GetPassFar(sPlace, psOther->asRoom.Get(ui)->sPlace) < REFUGE_CLEAR)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of having it out with somebody, going back for them or letting them by.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Meet(SCityWalker* psWalker)
{
	SPassing*	psPassing;

	psPassing = &psWalker->sPassing;
	psPassing->uiLeft = (uint16)Greater((int32)psPassing->uiLeft - 1, 0);
	if (psPassing->bCrowd && (psPassing->uiState == PS_Aside))
	{
		EndAside(psWalker);		//Nobody waits for a whole crowd to get by.
	}
	else if (psPassing->uiState == PS_Back)
	{
		psPassing->uiBackTo = psPassing->bCrowd ? psWalker->uiRoom : psPassing->uiBackTo;
		GoBack(psWalker);
	}
	else if (psPassing->uiState == PS_Aside)
	{
		StandAside(psWalker);
	}
	else if (psPassing->uiLeft == 0)
	{
		GiveWay(GetWho(psWalker), psPassing->uiFor);
	}
	mcPassing.Move(GetWho(psWalker), psWalker->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Along their way the other way round.  uiRoom is the place that they're going back to first.  Whoever comes after them has to go
// back as well.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::GoBack(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SInt32Vec3	sLine;
	SInt32Vec3	sTo;
	uint16		uiWho;
	uint16		uiBy;
	int32		iPace;
	int32		iFar;

	uiWho = GetWho(psWalker);
	psPassing = &psWalker->sPassing;
	sLine = psWalker->GetLine();
	sTo = psWalker->asRoom.Get(psWalker->uiRoom)->sPlace;
	iPace = GetPace(psWalker);
	iFar = GetWalkFar(sTo, sLine);
	if (iFar > iPace)
	{
		sTo.Init(sLine.x + (sTo.x - sLine.x) * iPace / iFar, sLine.y + (sTo.y - sLine.y) * iPace / iFar, sLine.z + (sTo.z - sLine.z) * iPace / iFar);
	}
	if (!mcPassing.CanMove(uiWho, SInt32Vec3(sTo.x + psPassing->sAside.x, sTo.y + psPassing->sAside.y, sTo.z), &uiBy) && (psPassing->uiLeft > 0))
	{
		psPassing->uiHeldBy = uiBy;
		psPassing->uiHeld++;
		if ((psPassing->uiHeld >= BLOCKED_AFTER) && (!mcPassing.IsWalker(uiBy) || (Get(uiBy)->sPassing.uiState != PS_Back)))
		{
			psPassing->uiHeld = 0;
			if (!mcPassing.IsWalker(uiBy) || (Get(uiBy)->sPassing.uiState != PS_None) || !TakeRefuge(Get(uiBy), psWalker))
			{
				mcPassing.Squeeze(psPassing);
			}
		}
		return;
	}
	psPassing->uiHeld = 0;
	psPassing->uiSqueeze = (uint8)Greater((int32)psPassing->uiSqueeze - 1, 0);
	psWalker->uiWalked += (uint32)Lesser(iPace, iFar);
	FaceTo(psWalker, SInt32Vec3(psWalker->sPlace.x + psWalker->asRoom.Get(psWalker->uiRoom)->sPlace.x - sLine.x, psWalker->sPlace.y + psWalker->asRoom.Get(psWalker->uiRoom)->sPlace.y - sLine.y, 0));
	psWalker->sPlace.Init(sTo.x + psPassing->sAside.x, sTo.y + psPassing->sAside.y, sTo.z);
	if (iFar > iPace)
	{
		return;
	}
	psWalker->uiStep = psWalker->asRoom.Get(psWalker->uiRoom)->uiStep;
	if (psWalker->uiLeg == WK_Indoors)
	{
		psWalker->iStorey = psWalker->asIndoors.Get(psWalker->uiStep)->iStorey;
	}
	if ((psWalker->uiRoom > psPassing->uiBackTo) && (psPassing->uiLeft > 0))
	{
		psWalker->uiRoom--;
		return;
	}
	psWalker->uiRoom = mcWayRooms.GetLastOf(psWalker, psWalker->uiStep);
	psWalker->sNext = psWalker->asRoom.Get(psWalker->uiRoom)->sPlace;
	psPassing->uiState = PS_Aside;
	psPassing->uiLeft = ASIDE_TICKS;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside their way, facing whoever they let by, until they have.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::StandAside(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SInt32Vec3	sLine;
	SInt32Vec2	sAside;
	SInt32Vec2	sLeft;
	SInt32Vec2	sTo;
	uint16		uiBy;
	int32		iBy;
	int32		iFar;

	psPassing = &psWalker->sPassing;
	sLine = psWalker->GetLine();
	sLeft = mcWayRooms.GetLeftAt(psWalker, mcWayRooms.GetNow(psWalker));
	iBy = Greater(GetPace(psWalker) / 2, 1);
	sTo = GetPassOffset(sLeft, psPassing->iLane);
	sTo.Init(sTo.x - psPassing->sAside.x, sTo.y - psPassing->sAside.y);
	iFar = Greater(abs(sTo.x), abs(sTo.y));
	if (iFar > 0)
	{
		sAside.Init(psPassing->sAside.x + sTo.x * Lesser(iBy, iFar) / iFar, psPassing->sAside.y + sTo.y * Lesser(iBy, iFar) / iFar);
		if (mcPassing.CanMove(GetWho(psWalker), SInt32Vec3(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z), &uiBy))
		{
			psPassing->sAside = sAside;
			psWalker->sPlace.Init(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z);
			psWalker->uiWalked += (uint32)Lesser(iBy, iFar);
		}
	}
	FaceTo(psWalker, Get(psPassing->uiFor)->sPlace);
	if ((psPassing->uiLeft == 0) || !mcPassing.IsWalker(psPassing->uiFor) || (Get(psPassing->uiFor)->sPassing.uiState == PS_Aside) ||
		(mcPassing.IsClearOf(psWalker->sPlace, psPassing->uiFor) && mcPassing.IsClearOf(sLine, psPassing->uiFor) && (Get(psPassing->uiFor)->sPassing.uiHeld == 0)))
	{
		EndAside(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They go on along their way.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::EndAside(SCityWalker* psWalker)
{
	psWalker->sPassing.EndMeeting();
	psWalker->sPassing.uiHeldBy = PASS_NONE;
	Face(psWalker);
}
