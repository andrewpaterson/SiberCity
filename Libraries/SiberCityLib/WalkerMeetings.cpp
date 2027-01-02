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
#include "WalkerMeetings.h"
#include "SavedItems.h"


#define LANE_ROOM_LOOK	10	//How many places ahead people see that there'll be less room.
#define SIDEWAYS_AFTER	6	//Ticks of being held up until someone turns sideways to get by,
#define SIDEWAYS_TICKS	40	//and how long they go like that.
#define STAIR_MEET		224	//On a stair they turn as soon as somebody who comes the other way is as near as that,
#define STAIR_TURNED	6	//and turn back so many ticks after they're by.
#define QUEUE_ROWS		5	//Those who wait at a kerb when it comes into sight stand in so many rows at most.
#define BLOCKED_AFTER	20	//Ticks until two who are in each other's way have it out,
#define BLOCKED_TICKS	60	//and how long that takes if nobody says who gives way.
#define HELD_UP_TICKS	10
#define STUCK_AFTER		20	//Ticks, a second of them, of hardly getting on until they look for a way round, and then look again.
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
#define KERB_SLOWER		30	//How many steps from a kerb they go at half the pace if it isn't clear,
#define KERB_QUEUE		(3 * TRAFFIC_CELL)	//and how far from it they keep behind whoever waits there.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::Init(CCityWalkers* pcWalkers)
{
	mpcWalkers = pcWalkers;
	masBlocked.Init();
	masRound.Init();
	masStanders.Init();
	mcDetour.Init(pcWalkers);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::Kill(void)
{
	mcDetour.Kill();
	masStanders.Kill();
	masRound.Kill();
	masBlocked.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerMeetings::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItems(pcFile, &masBlocked));
	return WriteItems(pcFile, &masStanders);
}
bool CWalkerMeetings::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadItems(pcFile, &masBlocked, UINT16_MAX));
	return ReadItems(pcFile, &masStanders, mpcWalkers->NumPeople());
}


//////////////////////////////////////////////////////////////////////////
//
// Among those who mind each other, with where they're going.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::AddPassed(SCityWalker* psWalker)
{
	SPassed*	psPassed;
	SInt32Vec3	sLine;

	if (psWalker->asRoom.IsEmpty())
	{
		mpcWalkers->GetWayRooms()->Find(psWalker);
		if (mpcWalkers->GetRoadside()->IsAtKerb(psWalker))
		{
			StandInQueue(psWalker);
		}
	}
	sLine = psWalker->GetLine();
	psPassed = mpcWalkers->GetPassing()->Add(mpcWalkers->GetWho(psWalker), &psWalker->sPassing, psWalker->sPlace, mpcWalkers->GetPace(psWalker));
	mpcWalkers->GetPassing()->FindAhead(psPassed, sLine, &psWalker->asRoom, mpcWalkers->GetWayRooms()->GetNow(psWalker));
	psPassed->bRunning = psWalker->bRunning;
	psPassed->bWaits = (sLine.x == psWalker->sNext.x) && (sLine.y == psWalker->sNext.y) && mpcWalkers->GetRoadside()->MustWait(psWalker);
	psPassed->bWaits = psPassed->bWaits || mpcWalkers->GetLifts()->IsHeldAt(psWalker) || mpcWalkers->IsHeldAtDoor(psWalker);
	psPassed->bOnStair = IsOnStair(mpcWalkers->GetWho(psWalker));
	psPassed->bToKerb = (GetWalkFar(psWalker->sNext, sLine) <= KERB_QUEUE) && (mpcWalkers->GetRoadside()->GetKerb(psWalker) != WB_None) && mpcWalkers->GetRoadside()->MustWait(psWalker);
	psPassed->sKerb = GetWalkCell(psWalker->sNext);
	psPassed->bEnds = ((size)psWalker->uiRoute + 1 >= psWalker->asRoute.NumElements()) && !psWalker->asRoom.IsEmpty() &&
		(GetPassFar(psPassed->sGoal, psWalker->asRoom.Tail()->sPlace) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Out of sight everybody waits at the very place where they cross.  Whoever comes into sight there stands beside whoever's there already, or
// behind them.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::StandInQueue(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;
	SInt32Vec3	sAt;
	SInt32Vec2	sLeft;
	int32		iRow;
	int32		iLane;
	int32		i;

	sLine = psWalker->GetLine();
	sLeft = mpcWalkers->GetWayRooms()->GetLeftAt(psWalker, mpcWalkers->GetWayRooms()->GetNow(psWalker));
	for (iRow = 0; iRow < QUEUE_ROWS; iRow++)
	{
		for (i = 0; i < PASS_QUEUE_WIDE; i++)
		{
			iLane = GetPassQueueLane((mpcWalkers->GetWho(psWalker) + i) % PASS_QUEUE_WIDE);		//Their own, and then the others.
			sAt = GetPassBeside(sLine, sLeft, iLane);
			sAt = GetPassBeside(sAt, SInt32Vec2(-sLeft.y, sLeft.x), -iRow * PASS_QUEUE_LANE);
			if (mpcWalkers->GetWayRooms()->IsRoomAt(psWalker, sAt, 0) && mpcWalkers->GetPassing()->IsRoomAt(sAt, PASS_QUEUE))
			{
				psWalker->sPassing.sAside.Init(sAt.x - sLine.x, sAt.y - sLine.y);
				psWalker->sPassing.iLane = (int16)iLane;
				psWalker->sPlace.Init(sAt.x, sAt.y, psWalker->sPlace.z);
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody who's seen on foot sees who else is there.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::LookAhead(void)
{
	SCityWalker*	psWalker;
	size			ui;
	uint16			uiWho;

	mpcWalkers->GetPassing()->Begin();
	mpcWalkers->GetWays()->ClearStairs();
	if (!mpcWalkers->IsAnyShown())
	{
		return;
	}
	for (ui = 0; ui < mpcWalkers->NumWalking(); ui++)
	{
		mpcWalkers->GetLifts()->TellDoors(mpcWalkers->Get(mpcWalkers->GetWalking(ui)));
	}
	for (ui = 0; ui < mpcWalkers->NumWalking(); ui++)
	{
		uiWho = mpcWalkers->GetWalking(ui);
		psWalker = mpcWalkers->Get(uiWho);
		if (mpcWalkers->IsWatched(psWalker))
		{
			AddPassed(psWalker);
		}
	}
	for (ui = 0; ui < mpcWalkers->NumWalking(); ui++)
	{
		uiWho = mpcWalkers->GetWalking(ui);
		if (mpcWalkers->GetCompany()->IsBeside(uiWho) && mpcWalkers->IsSeen(uiWho))
		{
			mpcWalkers->GetPassing()->Add(uiWho, NULL, mpcWalkers->Get(uiWho)->sPlace, 0)->uiBeside = mpcWalkers->Get(uiWho)->uiBeside;
		}
	}
	for (ui = 0; ui < masStanders.NumElements(); ui++)
	{
		if (mpcWalkers->GetPassing()->Get(masStanders.Get(ui)->uiWho) == NULL)
		{
			mpcWalkers->GetPassing()->Add(masStanders.Get(ui)->uiWho, NULL, masStanders.Get(ui)->sPlace, 0);
		}
	}
	for (ui = 0; (mpcWalkers->GetTraffic() != NULL) && (ui < mpcWalkers->NumWalking()); ui++)
	{
		mpcWalkers->GetRoadside()->LookAtRoad(mpcWalkers->Get(mpcWalkers->GetWalking(ui)));
	}
	mpcWalkers->GetPassing()->Look();
}


//////////////////////////////////////////////////////////////////////////
//
// Where to the side of their line they'll be next: a little nearer to the lane they mean to be in, or to as much of it as there
// is room for.  They're back on the line by the end of their way.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CWalkerMeetings::Glide(SCityWalker* psWalker, int32 iPace)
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
	int32		iLeft;
	int32		iRight;
	int32		iMore;
	int32		iBy;
	int32		iFar;
	bool		bLast;
	bool		bRoad;

	psPassing = &psWalker->sPassing;
	uiNum = psWalker->asRoom.NumElements();
	iBy = GetPassOver(iPace, false);
	sTo.Init(0, 0);
	if ((uiNum > 0) && mpcWalkers->GetPassing()->IsWalker(mpcWalkers->GetWho(psWalker)))
	{
		uiNow = mpcWalkers->GetWayRooms()->GetNow(psWalker);
		psRoom = psWalker->asRoom.Get(uiNow);
		sLeft = mpcWalkers->GetWayRooms()->GetLeftAt(psWalker, uiNow);
		iAside = GetPassTo(psPassing, psPassing->iLane, psRoom->iLeft, psRoom->iRight, psRoom->iRoad);
		bRoad = psPassing->uiRoadside == RO_Out;
		bLast = (size)psWalker->uiRoute + 1 >= psWalker->asRoute.NumElements();
		for (ui = (size)Lesser((int32)uiNum, (int32)uiNow + LANE_ROOM_LOOK); ui > uiNow; ui--)
		{
			psRoom = psWalker->asRoom.Get(ui - 1);
			iLeft = psRoom->iLeft;
			iRight = psRoom->iRight;
			if (bRoad && (psRoom->iRoad != PASS_ROAD_UNKNOWN))
			{
				iLeft = Greater(iLeft, (int32)psRoom->iRoad);
				iRight = Greater(iRight, -psRoom->iRoad);
			}
			iMore = (int32)(ui - 1 - uiNow) * PASS_ROOM_FAR / (bRoad ? 2 : 4);
			iAside = Greater(Lesser(iAside, iLeft + iMore), -iRight - iMore);		//The nearest has the last word.
		}
		iMore = (int32)(uiNum - 1 - uiNow) * PASS_ROOM_FAR / 2;
		iAside = bLast ? Greater(Lesser(iAside, iMore), -iMore) : iAside;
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
// They step straight over to their line, as far as they'd walk in a tick.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CWalkerMeetings::ComeOver(SInt32Vec2 sAside, int32 iPace)
{
	int32	iFar;

	iFar = Greater(abs(sAside.x), abs(sAside.y));
	return (iFar > iPace) ? SInt32Vec2(sAside.x - sAside.x * iPace / iFar, sAside.y - sAside.y * iPace / iFar) : SInt32Vec2(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Round a corner, what's left of a step along the way and the one to its side may come to more than a step.  They're that much
// further from their line instead.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::LimitStep(SCityWalker* psWalker, SInt32Vec3 sWas)
{
	SInt32Vec3	sLine;
	int32		iPace;

	if (!mpcWalkers->IsOnFoot(psWalker))
	{
		return;
	}
	iPace = mpcWalkers->GetPace(psWalker);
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
void CWalkerMeetings::WalkAmong(SCityWalker* psWalker)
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
	bool		bComesOver;

	uiWho = mpcWalkers->GetWho(psWalker);
	psPassing = &psWalker->sPassing;
	iPace = mpcWalkers->GetPace(psWalker);
	mpcWalkers->GetLifts()->Call(psWalker);
	if (!mpcWalkers->GetPassing()->IsWalker(uiWho))
	{
		psPassing->uiState = PS_None;
		psPassing->uiEase = PASS_EASE_WHOLE;
		psPassing->uiHeld = 0;
		if ((psPassing->sAside.x == 0) && (psPassing->sAside.y == 0))
		{
			if (!psWalker->bStill && !mpcWalkers->GetRoadside()->IsHeldInMiddle(psWalker, iPace) && !mpcWalkers->GetRoadside()->IsBeforeVehicle(psWalker))
			{
				mpcWalkers->Walk(psWalker, iPace);
			}
			return;
		}
	}
	if (psPassing->uiState != PS_None)
	{
		Meet(psWalker);
		return;
	}
	mpcWalkers->GetRoadside()->Stumble(psWalker);

	psPassing->uiSideways = psWalker->bRunning ? (uint8)Greater((int32)psPassing->uiSideways, 2) : psPassing->uiSideways;		//They brush past.
	if (IsOnStair(uiWho) && mpcWalkers->GetPassing()->IsMetClose(uiWho, STAIR_MEET))
	{
		psPassing->uiShoulder = STAIR_TURNED;
	}
	psPassing->uiEase = (uint8)((psPassing->uiEase < psPassing->uiEaseTo) ? psPassing->uiEase + 1 : Greater((int32)psPassing->uiEaseTo, psPassing->uiEase - 2));
	iPace = iPace * psPassing->uiEase / PASS_EASE_WHOLE;
	if (psPassing->uiSqueeze > 0)
	{
		psPassing->uiSqueeze--;
		iPace = psPassing->bCrowd ? mpcWalkers->GetPace(psWalker) : mpcWalkers->GetPace(psWalker) / 2;
	}

	sLine = psWalker->GetLine();
	iFar = GetWalkFar(psWalker->sNext, sLine);
	bWaits = (iFar == 0) && mpcWalkers->GetRoadside()->WaitAtKerb(psWalker);
	bComesOver = false;
	if (psWalker->bStill)
	{
		bWaits = true;
		iPace = 0;
	}
	else if ((iFar > 0) && (iFar <= KERB_SLOWER * iPace) && mpcWalkers->GetRoadside()->IsNearKerb(psWalker) && !mpcWalkers->GetRoadside()->CanDash(psWalker, iFar / iPace))
	{
		iPace = (iPace + 1) / 2;		//So as not to have to stop.
	}
	else if (mpcWalkers->GetRoadside()->IsHeldInMiddle(psWalker, iPace) || mpcWalkers->GetRoadside()->IsBeforeVehicle(psWalker) || mpcWalkers->GetLifts()->IsHeldAt(psWalker) || mpcWalkers->KnockAtDoor(psWalker) || mpcWalkers->GetLifts()->WaitAtPlace(psWalker))
	{
		bWaits = true;
		iPace = 0;
	}
	else if (mpcWalkers->GetRoadside()->IsBehindStanding(psWalker))
	{
		iPace = 0;			//And they push to get up, if they're held for long.
	}
	else if (mpcWalkers->GetLifts()->IsAt(psWalker))
	{
		mpcWalkers->TakeStep(psWalker);
		return;
	}
	sGo.Init(0, 0, 0);
	if (iFar > 0)
	{
		sGo.Init((psWalker->sNext.x - sLine.x) * Lesser(iPace, iFar) / iFar, (psWalker->sNext.y - sLine.y) * Lesser(iPace, iFar) / iFar, 0);
	}
	sAside = Glide(psWalker, mpcWalkers->GetPace(psWalker));
	if (Greater(abs(sGo.x + sAside.x - psPassing->sAside.x), abs(sGo.y + sAside.y - psPassing->sAside.y)) > mpcWalkers->GetPace(psWalker))
	{
		sAside = psPassing->sAside;
	}
	if ((psPassing->uiRoadside == RO_None) && mpcWalkers->GetWayRooms()->IsInWall(psWalker, SInt32Vec3(sLine.x + sGo.x, sLine.y + sGo.y, sLine.z), sAside))
	{
		sAside = ComeOver(psPassing->sAside, psWalker->bStill ? GetPassOver(mpcWalkers->GetPace(psWalker), false) : mpcWalkers->GetPace(psWalker));		//Whoever stands there only shifts.
		if ((psPassing->sAside.x != 0) || (psPassing->sAside.y != 0))
		{
			sGo.Init(0, 0, 0);
			iPace = 0;
			bWaits = true;
			bComesOver = !psWalker->bStill;
		}
	}
	if (!mpcWalkers->GetPassing()->CanMove(uiWho, SInt32Vec3(sLine.x + sGo.x + sAside.x, sLine.y + sGo.y + sAside.y, sLine.z), &uiBy))
	{
		if (mpcWalkers->GetPassing()->CanMove(uiWho, SInt32Vec3(psWalker->sPlace.x + sGo.x, psWalker->sPlace.y + sGo.y, sLine.z), &uiBy))
		{
			sAside = psPassing->sAside;
		}
		else
		{
			iPace = 0;
			psPassing->uiHeldBy = uiBy;
			bWaits = bWaits || mpcWalkers->GetLifts()->IsBehind(psWalker, uiBy);
			sAside = mpcWalkers->GetPassing()->CanMove(uiWho, SInt32Vec3(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z), &uiBy) ? sAside : psPassing->sAside;
		}
	}

	bWaits = bWaits || mpcWalkers->GetPassing()->IsInQueue(uiWho, psPassing->uiHeldBy);		//Nor do they push by.
	sWasAside = psPassing->sAside;
	psWalker->sPlace.Init(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z);
	psPassing->sAside = sAside;
	if (bComesOver && ((sAside.x != sWasAside.x) || (sAside.y != sWasAside.y)))
	{
		psWalker->uiWalked += (uint32)mpcWalkers->GetPace(psWalker);	//Not if somebody's in their way.
	}
	if (iPace > 0)
	{
		sWas = SInt32Vec3(sLine.x + sWasAside.x, sLine.y + sWasAside.y, sLine.z);
		mpcWalkers->Walk(psWalker, iPace);
		LimitStep(psWalker, sWas);
		psPassing->uiHeld = (iPace * PASS_EASE_WHOLE < mpcWalkers->GetPace(psWalker)) ? psPassing->uiHeld : (uint16)0;
	}
	else if (!bWaits)
	{
		psPassing->uiHeld++;
	}
	mpcWalkers->GetRoadside()->SetDown(psWalker);
	mpcWalkers->GetPassing()->Move(uiWho, psWalker->sPlace);
	psPassing->uiSideways = (uint8)Greater((int32)psPassing->uiSideways - 1, 0);
	psPassing->uiShoulder = (uint8)Greater((int32)psPassing->uiShoulder - 1, 0);
	if (psPassing->uiRoadside == RO_Back)
	{
		mpcWalkers->GetRoadside()->ComeUp(psWalker);
		return;
	}
	if (LookRound(psWalker, !bWaits && (psPassing->uiSqueeze == 0) && (iPace * 2 < mpcWalkers->GetPace(psWalker))) || (psPassing->uiHeld < SIDEWAYS_AFTER))
	{
		return;
	}
	if (IsOnStair(uiWho) || ((psPassing->uiHeldBy != PASS_NONE) && IsOnStair(psPassing->uiHeldBy)))
	{
		uiBy = mpcWalkers->GetPassing()->FindBlocker(uiWho);
		if ((uiBy != PASS_NONE) && (mpcWalkers->Get(uiBy)->sPassing.uiState == PS_None))
		{
			PassOnStair(psWalker);
			PassOnStair(mpcWalkers->Get(uiBy));
			return;
		}
	}
	if (psPassing->uiHeld < BLOCKED_AFTER)
	{
		psPassing->uiSideways = SIDEWAYS_TICKS;
		return;
	}

	uiBy = mpcWalkers->GetPassing()->FindBlocker(uiWho);
	if (psPassing->bCrowd && (psPassing->uiHeld < SQUEEZE_QUARREL) && IsBehindBlocked(uiWho))
	{
		return;			//They look on, for a while.
	}
	if ((uiBy != PASS_NONE) && psPassing->bCrowd)
	{
		mpcWalkers->GetPassing()->Squeeze(psPassing);
	}
	else if ((uiBy != PASS_NONE) && (mpcWalkers->GetRoadside()->IsOffKerb(psWalker) || mpcWalkers->GetRoadside()->IsOffKerb(mpcWalkers->Get(uiBy))))
	{
		mpcWalkers->GetPassing()->Squeeze(psPassing);		//It's no place to stand and have it out.
	}
	else if ((uiBy != PASS_NONE) && (mpcWalkers->Get(uiBy)->sPassing.uiState == PS_None) && (GetPassFar(psWalker->sPlace, mpcWalkers->Get(uiBy)->sPlace) > MEET_FAR))
	{
		GiveWay(uiWho, uiBy);			//They've both stopped for one another, and needn't have.
	}
	else if ((uiBy != PASS_NONE) && (mpcWalkers->Get(uiBy)->sPassing.uiState == PS_None))
	{
		Block(uiWho, uiBy);
	}
	else if ((psPassing->uiHeld >= (psPassing->bCrowd ? SQUEEZE_CROWD : SQUEEZE_WALKER)) || ((psPassing->uiHeld >= SQUEEZE_STANDER) && (psPassing->uiHeldBy != PASS_NONE) &&
		(!mpcWalkers->GetPassing()->IsWalker(psPassing->uiHeldBy) || mpcWalkers->Get(psPassing->uiHeldBy)->bStill)))
	{
		mpcWalkers->GetPassing()->Squeeze(psPassing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has been stuck for a second goes round whoever's in the way, if there's anywhere to, and looks again a second later if there isn't.  Creeping on a bit at a
// time is no better than standing.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerMeetings::LookRound(SCityWalker* psWalker, bool bStuck)
{
	SPassing*	psPassing;

	psPassing = &psWalker->sPassing;
	if (!bStuck || (psPassing->uiHeldBy == PASS_NONE))
	{
		psPassing->uiStuck = (uint8)Greater((int32)psPassing->uiStuck - 1, 0);
		return false;
	}
	psPassing->uiStuck++;
	if (psPassing->uiStuck < STUCK_AFTER)
	{
		return false;
	}
	psPassing->uiStuck = 0;
	if (psWalker->uiLeg == WK_Street)
	{
		return mcDetour.GoRound(mpcWalkers->GetWho(psWalker));
	}
	return !IsOnStair(psPassing->uiHeldBy) && GoRound(mpcWalkers->GetWho(psWalker), psPassing->uiHeldBy, true);
}


//////////////////////////////////////////////////////////////////////////
//
// They go over to their left and squeeze by.  Nobody has it out on a stair: there's always just room for two, and no other way.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::PassOnStair(SCityWalker* psWalker)
{
	psWalker->sPassing.iLane = PASS_LANE_KEPT;
	psWalker->sPassing.uiShoulder = STAIR_TURNED;
	mpcWalkers->GetPassing()->Push(&psWalker->sPassing);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's two who stand before one another that hold them up, or hold up whoever does.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerMeetings::IsBehindBlocked(uint16 uiWho)
{
	uint16	uiBy;
	int32	i;

	uiBy = mpcWalkers->Get(uiWho)->sPassing.uiHeldBy;
	for (i = 0; (i < QUEUE_LOOK) && (uiBy != PASS_NONE) && mpcWalkers->GetPassing()->IsWalker(uiBy); i++)
	{
		if (mpcWalkers->Get(uiBy)->sPassing.uiState == PS_Blocked)
		{
			return true;
		}
		uiBy = mpcWalkers->Get(uiBy)->sPassing.uiHeldBy;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who can't get by stop, until somebody says who gives way or a while's gone by.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::Block(uint16 uiWho, uint16 uiOther)
{
	SBlocked*	psBlocked;

	StandBefore(mpcWalkers->Get(uiWho), uiOther);
	StandBefore(mpcWalkers->Get(uiOther), uiWho);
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
void CWalkerMeetings::StandBefore(SCityWalker* psWalker, uint16 uiOther)
{
	psWalker->sPassing.uiState = PS_Blocked;
	psWalker->sPassing.uiFor = uiOther;
	psWalker->sPassing.uiHeld = 0;
	mpcWalkers->FaceTo(psWalker, mpcWalkers->Get(uiOther)->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone goes back to where they can be passed, and the other goes on.  If there's nowhere for them to then the other does, and
// if there isn't for either they push by.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::GiveWay(uint16 uiWho, uint16 uiTo)
{
	SCityWalker*	psWalker;
	SCityWalker*	psOther;

	psWalker = mpcWalkers->Get(uiWho);
	psOther = mpcWalkers->Get(uiTo);
	psWalker->sPassing.EndMeeting();
	if (psOther->sPassing.uiState == PS_Blocked)
	{
		psOther->sPassing.EndMeeting();
	}
	if (!mpcWalkers->GetPassing()->IsWalker(uiWho) || !mpcWalkers->GetPassing()->IsWalker(uiTo) || !mpcWalkers->IsOnFoot(psWalker) || !mpcWalkers->IsOnFoot(psOther) || TakeRefuge(psWalker, psOther))
	{
		return;
	}
	if ((psOther->sPassing.uiState != PS_None) || !TakeRefuge(psOther, psWalker))
	{
		mpcWalkers->GetPassing()->Squeeze(&psWalker->sPassing);
		mpcWalkers->GetPassing()->Squeeze(&psOther->sPassing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest place that the other can get by, there or behind them.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerMeetings::FindRefuge(SCityWalker* psWalker, SCityWalker* psOther, SRefuge* psDest)
{
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	size		uiNow;
	size		ui;

	uiNow = psWalker->asRoom.IsEmpty() ? 0 : mpcWalkers->GetWayRooms()->GetNow(psWalker);
	if (!psWalker->asRoom.IsEmpty())
	{
		//They may only have to stand where they are.
		psRoom = psWalker->asRoom.Get(uiNow);
		sLeft = mpcWalkers->GetWayRooms()->GetLeftAt(psWalker, uiNow);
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
		if ((psWalker->uiLeg == WK_Street) && mpcWalkers->GetWayRooms()->IsInTraffic(GetWalkCell(psRoom->sPlace)))
		{
			return false;
		}
		sLeft = mpcWalkers->GetWayRooms()->GetLeftAt(psWalker, ((ui == 1) && (psWalker->asRoom.NumElements() > 1)) ? 1 : ui - 1);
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
bool CWalkerMeetings::FindRefugeBeside(SInt32Vec3 sAt, SInt32Vec2 sLeft, SWayRoom* psRoom, SCityWalker* psOther, int16* piLane)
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
bool CWalkerMeetings::TakeRefuge(SCityWalker* psWalker, SCityWalker* psOther)
{
	SRefuge	sRefuge;

	if (psWalker->sPassing.bCrowd || !FindRefuge(psWalker, psOther, &sRefuge))		//Everybody behind them would have to go back too.
	{
		return false;
	}
	if (!sRefuge.bHere)
	{
		psWalker->uiRoom = (uint16)(mpcWalkers->GetWayRooms()->GetNow(psWalker) - 1);
	}
	psWalker->sPassing.uiState = (uint16)(sRefuge.bHere ? PS_Aside : PS_Back);
	psWalker->sPassing.uiBackTo = sRefuge.uiRoom;
	psWalker->sPassing.iLane = sRefuge.iLane;
	psWalker->sPassing.uiFor = mpcWalkers->GetWho(psOther);
	psWalker->sPassing.uiLeft = ASIDE_TICKS;
	psWalker->sPassing.uiHeld = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many places back along their way they'd have to go to let another by, or INT32_MAX if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
int32 CWalkerMeetings::GetFarBack(uint16 uiWho, uint16 uiTo)
{
	SRefuge	sRefuge;

	return FindRefuge(mpcWalkers->Get(uiWho), mpcWalkers->Get(uiTo), &sRefuge) ? sRefuge.iFar : INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who are blocked stand there for so long, if nobody says which gives way before.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::SetBlockedFor(uint16 uiWho, uint16 uiOther, int32 iTicks)
{
	mpcWalkers->Get(uiWho)->sPassing.uiLeft = (uint16)iTicks;
	mpcWalkers->Get(uiOther)->sPassing.uiLeft = (uint16)(iTicks + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd be walking if it weren't for others.  Not those who wait at a kerb, or have it out with somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerMeetings::IsHeldUp(uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = mpcWalkers->Get(uiWho);
	if (!mpcWalkers->GetPassing()->IsWalker(uiWho) || !mpcWalkers->IsOnFoot(psWalker) || (psWalker->uiStood < HELD_UP_TICKS) || (psWalker->sPassing.uiState == PS_Blocked))
	{
		return false;
	}
	return (psWalker->sPassing.uiHeldBy != PASS_NONE) && !((psWalker->uiLeg == WK_Street) && (psWalker->GetLine().x == psWalker->sNext.x) && (psWalker->GetLine().y == psWalker->sNext.y));
}


//////////////////////////////////////////////////////////////////////////
//
// The side that what they wait for comes from, or that vehicles do for whoever waits to cross a road.  CS_Max if they don't wait for anything.
//
//////////////////////////////////////////////////////////////////////////
uint8 CWalkerMeetings::FindLook(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SIndoorStep*	psLift;
	SInt32Vec3		sLift;

	psWalker = mpcWalkers->Get(uiWho);
	if (mpcWalkers->GetRiding()->IsAtStop(uiWho) || mpcWalkers->GetRoadside()->IsAtKerb(psWalker))
	{
		return (uint8)GetSideAfter(psWalker->uiFacing);		//They look at the road, and what drives there keeps left.
	}
	psLift = mpcWalkers->GetLifts()->Find(psWalker);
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
bool CWalkerMeetings::IsOnStair(uint16 uiWho)
{
	SCityWalker*	psWalker;
	int32			iFrom;

	psWalker = mpcWalkers->Get(uiWho);
	if (mpcWalkers->IsThere(psWalker) || (psWalker->uiLeg != WK_Indoors) || ((size)psWalker->uiStep >= psWalker->asIndoors.NumElements()))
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
int32 CWalkerMeetings::GetStoreyShown(uint16 uiWho)
{
	SCityWalker*	psWalker;
	int32			iFrom;

	psWalker = mpcWalkers->Get(uiWho);
	if (!IsOnStair(uiWho))
	{
		return psWalker->iStorey;
	}
	iFrom = (psWalker->uiStep > 0) ? psWalker->asIndoors.Get(psWalker->uiStep - 1)->iStorey : GetPlaceStorey(psWalker->GetLeg()->sFrom);
	return Lesser(iFrom, psWalker->iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
// Another way through a building to where they're going, past whoever's in the way or by the lift if that's on the stairs, or else out by a fire escape.
// If bSoon they've not waited long, and only go if it's hardly any longer and nobody else is in the way there.
// False if there's none, or it's much longer.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerMeetings::GoRound(uint16 uiWho, uint16 uiBy, bool bSoon)
{
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;
	SPassed*		psBy;
	SPlace			sFrom;
	SPlace			sBy;
	int32			iFar;
	int32			iMost;
	bool			bStair;

	psWalker = mpcWalkers->Get(uiWho);
	psBy = mpcWalkers->GetPassing()->Get(uiBy);
	if ((psWalker->uiLeg != WK_Indoors) || IsOnStair(uiWho) || (psBy == NULL) || ((psBy->psPassing != NULL) && (mpcWalkers->Get(uiBy)->uiLeg != WK_Indoors)) ||
		((psBy->psPassing == NULL) && (GetPassFar(psBy->sPlace, psWalker->sPlace) == INT32_MAX)))
	{
		return false;
	}
	psLeg = psWalker->GetLeg();
	sBy = (psBy->psPassing != NULL) ? mpcWalkers->GetPlace(uiBy) : MakeCityPlace(GetWalkFine(psBy->sPlace), psWalker->iStorey);		//Whoever isn't on their way is as high as they are.
	sFrom = mpcWalkers->GetPlace(uiWho);
	bStair = IsOnStair(uiBy);
	if (!mpcWalkers->GetWays()->GetFloors()->CanStand(sFrom))
	{
		return false;
	}
	if (!mpcWalkers->GetWays()->FindWayRound(&masRound, sFrom, psLeg->sTo, sBy, bStair, psWalker->bGoods))
	{
		return bStair && mpcWalkers->LeaveByEscape(psWalker, sFrom);
	}
	iFar = GetStepsFar(GetPlaceFine(sFrom), &masRound, 0);
	iMost = (bSoon ? GetStepsFar(GetPlaceFine(sFrom), &psWalker->asIndoors, psWalker->uiStep) : mpcWalkers->GetWays()->GetFar(sFrom, psLeg->sTo) * ROUND_WORTH) + ROUND_ANYWAY;
	if ((iFar > iMost) || (bSoon && !IsRoundClear(psWalker)))
	{
		return false;
	}
	mpcWalkers->TakeRound(psWalker, sFrom, &masRound);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many fine cells it is from a place by the steps from uiFrom on.
//
//////////////////////////////////////////////////////////////////////////
int32 CWalkerMeetings::GetStepsFar(SInt32Vec2 sAt, CArrayTemplate<SIndoorStep>* pasSteps, size uiFrom)
{
	SInt32Vec2	sTo;
	size		ui;
	int32		iFar;

	iFar = 0;
	for (ui = uiFrom; ui < pasSteps->NumElements(); ui++)
	{
		sTo = pasSteps->Get(ui)->sPlace;
		iFar += GetLongerWay(sTo, sAt);
		sAt = sTo;
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nobody else is in the way of masRound, on the storey that they're on.  They'd only be stuck behind them next.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerMeetings::IsRoundClear(SCityWalker* psWalker)
{
	SInt32Vec3	sAt;
	SInt32Vec3	sTo;
	size		ui;

	mcDetour.FindInWay(mpcWalkers->GetWho(psWalker));
	sAt = psWalker->sPlace;
	for (ui = 0; (ui < masRound.NumElements()) && (masRound.Get(ui)->iStorey == psWalker->iStorey); ui++)
	{
		sTo = GetFineMiddle(masRound.Get(ui)->sPlace, sAt.z);
		if (!mcDetour.IsClear(sAt, sTo, PASS_BRUSH_CLOSE))
		{
			return false;
		}
		sAt = sTo;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone there is clear of the rest of another's way, or of the way back that they're on.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerMeetings::IsRefuge(SInt32Vec3 sPlace, SCityWalker* psOther)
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
		uiFrom = mpcWalkers->GetWayRooms()->GetNow(psOther);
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
void CWalkerMeetings::Meet(SCityWalker* psWalker)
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
		GiveWay(mpcWalkers->GetWho(psWalker), psPassing->uiFor);
	}
	mpcWalkers->GetPassing()->Move(mpcWalkers->GetWho(psWalker), psWalker->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Along their way the other way round.  uiRoom is the place that they're going back to first.  Whoever comes after them has to go
// back as well.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::GoBack(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SInt32Vec3	sLine;
	SInt32Vec3	sTo;
	uint16		uiWho;
	uint16		uiBy;
	int32		iPace;
	int32		iFar;

	uiWho = mpcWalkers->GetWho(psWalker);
	psPassing = &psWalker->sPassing;
	sLine = psWalker->GetLine();
	sTo = psWalker->asRoom.Get(psWalker->uiRoom)->sPlace;
	iPace = mpcWalkers->GetPace(psWalker);
	iFar = GetWalkFar(sTo, sLine);
	if (iFar > iPace)
	{
		sTo.Init(sLine.x + (sTo.x - sLine.x) * iPace / iFar, sLine.y + (sTo.y - sLine.y) * iPace / iFar, sLine.z + (sTo.z - sLine.z) * iPace / iFar);
	}
	if (!mpcWalkers->GetPassing()->CanMove(uiWho, SInt32Vec3(sTo.x + psPassing->sAside.x, sTo.y + psPassing->sAside.y, sTo.z), &uiBy) && (psPassing->uiLeft > 0))
	{
		psPassing->uiHeldBy = uiBy;
		psPassing->uiHeld++;
		if ((psPassing->uiHeld >= BLOCKED_AFTER) && (!mpcWalkers->GetPassing()->IsWalker(uiBy) || (mpcWalkers->Get(uiBy)->sPassing.uiState != PS_Back)))
		{
			psPassing->uiHeld = 0;
			if (!mpcWalkers->GetPassing()->IsWalker(uiBy) || (mpcWalkers->Get(uiBy)->sPassing.uiState != PS_None) || !TakeRefuge(mpcWalkers->Get(uiBy), psWalker))
			{
				mpcWalkers->GetPassing()->Squeeze(psPassing);
			}
		}
		return;
	}
	psPassing->uiHeld = 0;
	psPassing->uiSqueeze = (uint8)Greater((int32)psPassing->uiSqueeze - 1, 0);
	psWalker->uiWalked += (uint32)Lesser(iPace, iFar);
	mpcWalkers->FaceTo(psWalker, SInt32Vec3(psWalker->sPlace.x + psWalker->asRoom.Get(psWalker->uiRoom)->sPlace.x - sLine.x, psWalker->sPlace.y + psWalker->asRoom.Get(psWalker->uiRoom)->sPlace.y - sLine.y, 0));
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
	psWalker->uiRoom = mpcWalkers->GetWayRooms()->GetLastOf(psWalker, psWalker->uiStep);
	psWalker->sNext = psWalker->asRoom.Get(psWalker->uiRoom)->sPlace;
	psPassing->uiState = PS_Aside;
	psPassing->uiLeft = ASIDE_TICKS;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside their way, facing whoever they let by, until they have.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::StandAside(SCityWalker* psWalker)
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
	sLeft = mpcWalkers->GetWayRooms()->GetLeftAt(psWalker, mpcWalkers->GetWayRooms()->GetNow(psWalker));
	iBy = Greater(mpcWalkers->GetPace(psWalker) / 2, 1);
	sTo = GetPassOffset(sLeft, psPassing->iLane);
	sTo.Init(sTo.x - psPassing->sAside.x, sTo.y - psPassing->sAside.y);
	iFar = Greater(abs(sTo.x), abs(sTo.y));
	if (iFar > 0)
	{
		sAside.Init(psPassing->sAside.x + sTo.x * Lesser(iBy, iFar) / iFar, psPassing->sAside.y + sTo.y * Lesser(iBy, iFar) / iFar);
		if (mpcWalkers->GetPassing()->CanMove(mpcWalkers->GetWho(psWalker), SInt32Vec3(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z), &uiBy))
		{
			psPassing->sAside = sAside;
			psWalker->sPlace.Init(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z);
			psWalker->uiWalked += (uint32)Lesser(iBy, iFar);
		}
	}
	mpcWalkers->FaceTo(psWalker, mpcWalkers->Get(psPassing->uiFor)->sPlace);
	if ((psPassing->uiLeft == 0) || !mpcWalkers->GetPassing()->IsWalker(psPassing->uiFor) || (mpcWalkers->Get(psPassing->uiFor)->sPassing.uiState == PS_Aside) ||
		(mpcWalkers->GetPassing()->IsClearOf(psWalker->sPlace, psPassing->uiFor) && mpcWalkers->GetPassing()->IsClearOf(sLine, psPassing->uiFor) && (mpcWalkers->Get(psPassing->uiFor)->sPassing.uiHeld == 0)))
	{
		EndAside(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They go on along their way.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::EndAside(SCityWalker* psWalker)
{
	psWalker->sPassing.EndMeeting();
	psWalker->sPassing.uiHeldBy = PASS_NONE;
	mpcWalkers->Face(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// What was found on the last tick is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::Forget(void) { masBlocked.ReInit(); }


//////////////////////////////////////////////////////////////////////////
//
// Someone who isn't on their way stands there, until ClearStanders.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerMeetings::AddStander(uint16 uiWho, SInt32Vec3 sPlace)
{
	SStander*	psStander;

	psStander = masStanders.Add();
	psStander->uiWho = uiWho;
	psStander->uiSpare = 0;
	psStander->sPlace = sPlace;
}
void CWalkerMeetings::ClearStanders(void) { masStanders.ReInit(); }
size CWalkerMeetings::NumBlocked(void) const { return masBlocked.NumElements(); }
SBlocked* CWalkerMeetings::GetBlocked(size uiBlocked) { return masBlocked.Get(uiBlocked); }

