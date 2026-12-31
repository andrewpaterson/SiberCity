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
#include "BaseLib/IntegerHelper.h"
#include "CityWalkers.h"
#include "CityUnits.h"


#define ROAD_OUT		104		//How far from the kerb they walk, between it and what drives by.
#define ROAD_FAR		960		//They'd go so far over to get there.
#define ROAD_STEP		32
#define ROAD_PLACES		10		//There has to be room for so many places along the way until they step off,
#define ROAD_KNOWN		20		//and it's known for as many as this.
#define ROAD_CROWD_FAR	1536	//How far in front of them it's too full,
#define ROAD_CROWD_WIDE	768		//and to each side.
#define ROAD_AFTER		4		//Looks until they've had enough of it.
#define ROAD_CLEAR		160		//Ticks that nothing may come by for, before they step off.
#define ROAD_WARNED		100		//With no more than this they come up,
#define ROAD_CLOSE		60		//and with no more than this they run.
#define ROAD_LEAST		6		//Looks that they stay out for, if nothing comes.
#define ROAD_OTHERS		256		//They don't step off right behind or before another who's there.
#define ROAD_PUSH_AFTER	10		//Ticks until they push whoever's in their way.
#define SHOVE_TICKS		6
#define SHOVE_FAR		14		//In each of them.
#define CONFRONT_FAR	512
#define DOWN_STEP		24		//How fast they get down from the kerb, and up it.
#define CUT_WIDE		8		//Game cells: the widest road that's crossed where there's no crossing.
#define CUTS_MOST		4		//On one way.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetRoadFrom(uint16 uiWho, uint8 uiRoadFrom) { Get(uiWho)->uiRoadFrom = uiRoadFrom; }
void CCityWalkers::SetCutsFrom(uint16 uiWho, uint8 uiCutsFrom) { Get(uiWho)->uiCutsFrom = uiCutsFrom; }
uint8 CCityWalkers::GetRoadside(uint16 uiWho) { return (IsWalking(uiWho) && IsWatched(Get(uiWho))) ? Get(uiWho)->sPassing.uiRoadside : (uint8)RO_None; }
bool CCityWalkers::IsRunning(uint16 uiWho) { return DoesRun(Get(uiWho)); }
bool CCityWalkers::IsUrgent(SCityWalker* psWalker) { return psWalker->bRunning || psWalker->sPassing.bRoadRuns; }
bool CCityWalkers::DoesRun(SCityWalker* psWalker) { return IsUrgent(psWalker) || IsHastening(psWalker); }
bool CCityWalkers::IsInRoad(uint16 uiWho) { return IsWalking(uiWho) && IsWatched(Get(uiWho)) && IsOffKerb(Get(uiWho)); }
size CCityWalkers::NumShoves(void) const { return masShoves.NumElements(); }
SBlocked* CCityWalkers::GetShove(size uiShove) { return masShoves.Get(uiShove); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they've stepped off the pavement themselves, which isn't so on a crossing.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsOffKerb(SCityWalker* psWalker) { return (psWalker->uiLeg == WK_Street) && mpcPaths->IsRoad(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL); }


//////////////////////////////////////////////////////////////////////////
//
// How far to one side of a place there's somewhere to walk at the edge of the road, less than 0 to the right.  0 if there isn't:
// there has to be pavement as far as the kerb, and nothing parked there.
//
//////////////////////////////////////////////////////////////////////////
int16 CCityWalkers::GetRoadBeside(SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iSide)
{
	SInt32Vec2	sFine;
	int32		iFar;
	int32		iKerb;

	iKerb = 0;
	for (iFar = ROAD_STEP; iFar <= ROAD_FAR; iFar += ROAD_STEP)
	{
		sFine = GetWalkFine(GetPassBeside(sPlace, sLeft, iFar * iSide));
		if (mpcPaths->CanStandInRoad(sFine))
		{
			iKerb = (iKerb == 0) ? iFar : iKerb;
			if (iFar >= iKerb + ROAD_OUT)
			{
				return (int16)(iFar * iSide);
			}
		}
		else if ((iKerb != 0) || !mpcPaths->IsWalkable(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT))
		{
			return 0;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// On whichever side the road's nearer to a place along their way.  Not by a bus stop.
//
//////////////////////////////////////////////////////////////////////////
int16 CCityWalkers::FindRoad(SCityWalker* psWalker, size uiRoom)
{
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	SInt32Vec2	sCell;
	int16		iLeft;
	int16		iRight;

	psRoom = psWalker->asRoom.Get(uiRoom);
	sCell = GetWalkCell(psRoom->sPlace);
	if ((psRoom->iRoad == PASS_ROAD_UNKNOWN) && (mcWayRooms.IsInTraffic(sCell) || ((mpcRoutes->GetRides() != NULL) && mpcRoutes->GetRides()->IsByBusStop(sCell))))
	{
		psRoom->iRoad = 0;
	}
	if (psRoom->iRoad == PASS_ROAD_UNKNOWN)
	{
		sLeft = mcWayRooms.GetLeftAt(psWalker, uiRoom);
		iLeft = GetRoadBeside(psRoom->sPlace, sLeft, 1);
		iRight = GetRoadBeside(psRoom->sPlace, sLeft, -1);
		psRoom->iRoad = ((iLeft != 0) && ((iRight == 0) || (iLeft <= -iRight))) ? iLeft : iRight;
	}
	return psRoom->iRoad;
}


//////////////////////////////////////////////////////////////////////////
//
// How much there is of the road at each of the places ahead that's to be known, or as many as they've left.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LearnRoadAhead(SCityWalker* psWalker)
{
	size	uiEnd;
	size	ui;

	uiEnd = (size)Lesser((int32)mcWayRooms.GetNow(psWalker) + ROAD_KNOWN, (int32)psWalker->asRoom.NumElements());
	for (ui = mcWayRooms.GetNow(psWalker); ui < uiEnd; ui++)
	{
		FindRoad(psWalker, ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room at the edge of the road, on one side all along, for so many places ahead.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsRoadAhead(SCityWalker* psWalker, int32 iPlaces)
{
	size	uiNow;
	int16	iBefore;
	int16	iRoad;
	int32	i;

	LearnRoadAhead(psWalker);
	uiNow = mcWayRooms.GetNow(psWalker);
	if (uiNow + ROAD_KNOWN > psWalker->asRoom.NumElements())
	{
		return false;		//They're nearly at the end of their way.
	}
	iBefore = 0;
	for (i = 0; i < iPlaces; i++)
	{
		iRoad = FindRoad(psWalker, uiNow + i);
		if ((iRoad == 0) || ((iBefore != 0) && ((iRoad > 0) != (iBefore > 0))))
		{
			return false;
		}
		iBefore = iRoad;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's something for them at all just now: they're by themselves, on their way along a street and not crossing one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::CanWalkInRoad(SCityWalker* psWalker)
{
	return (psWalker->uiRoadFrom != 0) && (psWalker->uiLeg == WK_Street) && IsWatched(psWalker) && mcPassing.IsWalker(GetWho(psWalker)) && (psWalker->uiPaceMost == 0) && !psWalker->bRunning && !psWalker->bStill &&
		(psWalker->sPassing.uiState == PS_None) && !mcWayRooms.IsInTraffic(GetWalkCell(psWalker->GetLine())) && !psWalker->asRoom.IsEmpty();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd sooner be in the road: it's been too full in front of them for a while, there's room beside it and nothing's
// coming.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::WouldStepOff(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SWayRoom*	psRoom;
	SInt32Vec3	sAt;
	SInt32Vec2	sLeft;
	uint8		uiKind;

	psPassing = &psWalker->sPassing;
	if ((mcPassing.CountAhead(GetWho(psWalker), ROAD_CROWD_FAR, ROAD_CROWD_WIDE) < psWalker->uiRoadFrom) || ((psPassing->uiEaseTo == PASS_EASE_WHOLE) && (psPassing->uiHeld == 0) && !psPassing->bCrowd))
	{
		psPassing->uiRoadFor = 0;
		return false;
	}
	if ((psPassing->uiRoadFor < ROAD_AFTER) || !IsRoadAhead(psWalker, ROAD_PLACES))
	{
		return false;
	}
	sLeft = mcWayRooms.GetLeftAt(psWalker, mcWayRooms.GetNow(psWalker));
	psRoom = psWalker->asRoom.Get(mcWayRooms.GetNow(psWalker));
	sAt = GetPassBeside(psWalker->GetLine(), sLeft, psRoom->iRoad);
	return (mcPassing.CountInRoad(sAt, ROAD_OTHERS) == 0) && (mpcTraffic->GetTicksUntilBy(GetFlat(sAt), ROAD_CLEAR, &uiKind) == ROAD_CLEAR);
}


//////////////////////////////////////////////////////////////////////////
//
// Off the kerb if it's too full in front of them, and up again when there's room, somebody's in their way or something comes.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::LookAtRoad(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	uint8		uiKind;
	int32		iTicks;

	psPassing = &psWalker->sPassing;
	psPassing->uiRoadFor = (uint8)Lesser(psPassing->uiRoadFor + 1, UINT8_MAX);
	if (psPassing->uiRoadside == RO_None)
	{
		if (CanWalkInRoad(psWalker) && WouldStepOff(psWalker))
		{
			psPassing->uiRoadside = RO_Out;
			psPassing->uiRoadFor = 0;
		}
		return;
	}
	if (!mcPassing.IsWalker(GetWho(psWalker)))
	{
		EndRoadside(psWalker);
		return;
	}

	uiKind = VK_Max;
	iTicks = mpcTraffic->GetTicksUntilBy(GetFlat(psWalker->sPlace), ROAD_WARNED, &uiKind);
	if (iTicks < ROAD_WARNED)
	{
		psPassing->uiRoadside = RO_Back;
		psPassing->uiRoadBy = uiKind;
		psPassing->bRoadRuns = IsOffKerb(psWalker) && (psPassing->bRoadRuns || (iTicks < ROAD_CLOSE));
	}
	else if (psPassing->uiRoadside == RO_Out)
	{
		if (!CanWalkInRoad(psWalker) || ((psPassing->uiHeld > ROAD_PUSH_AFTER) && IsOffKerb(psWalker)) ||
			((psPassing->uiRoadFor >= ROAD_LEAST) && (mcPassing.CountAhead(GetWho(psWalker), ROAD_CROWD_FAR, ROAD_CROWD_WIDE) <= psWalker->uiRoadFrom / 2)))
		{
			psPassing->uiRoadside = RO_Back;
		}
		else
		{
			LearnRoadAhead(psWalker);		//So that it's known where something's parked.
		}
	}
	if ((psPassing->uiRoadside == RO_Back) && !IsOffKerb(psWalker))
	{
		EndRoadside(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're on the pavement, or as good as.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::EndRoadside(SCityWalker* psWalker)
{
	psWalker->sPassing.uiRoadside = RO_None;
	psWalker->sPassing.uiRoadFor = 0;
	psWalker->sPassing.uiRoadBy = VK_Max;
	psWalker->sPassing.bRoadRuns = false;
}


//////////////////////////////////////////////////////////////////////////
//
// They're to get up out of the road, and push whoever's in their way if they've waited or there isn't the time to.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::ComeUp(SCityWalker* psWalker)
{
	SPassing*	psPassing;

	psPassing = &psWalker->sPassing;
	if (!IsOffKerb(psWalker))
	{
		EndRoadside(psWalker);
	}
	else if ((psPassing->uiHeldBy != PASS_NONE) && (psPassing->uiHeld > (psPassing->bRoadRuns ? 0 : ROAD_PUSH_AFTER)))
	{
		Shove(psWalker, psPassing->uiHeldBy);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever's there, who stumbles a step away from the road.  Those who only stand there are brushed by.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Shove(SCityWalker* psWalker, uint16 uiOther)
{
	SPassing*	psTheirs;
	SBlocked*	psShove;
	SInt32Vec2	sAway;
	int32		iFar;

	mcPassing.Push(&psWalker->sPassing);
	if (!mcPassing.IsWalker(uiOther))
	{
		return;
	}
	psTheirs = &Get(uiOther)->sPassing;
	sAway.Init(-psWalker->sPassing.sAside.x, -psWalker->sPassing.sAside.y);		//Straight up from the road.
	iFar = Greater(Greater(abs(sAway.x), abs(sAway.y)), 1);
	psTheirs->sShove.Init(sAway.x * SHOVE_FAR / iFar, sAway.y * SHOVE_FAR / iFar);
	psTheirs->uiShoved = SHOVE_TICKS;
	psShove = masShoves.Add();
	psShove->uiWho = GetWho(psWalker);
	psShove->uiOther = uiOther;
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of that, if there's room.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::Stumble(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SInt32Vec3	sTo;

	psPassing = &psWalker->sPassing;
	if (psPassing->uiShoved == 0)
	{
		return;
	}
	psPassing->uiShoved--;
	sTo.Init(psWalker->sPlace.x + psPassing->sShove.x, psWalker->sPlace.y + psPassing->sShove.y, psWalker->sPlace.z);
	if ((psWalker->uiLeg == WK_Street) && mpcPaths->CanStand(GetWalkFine(sTo)))
	{
		psWalker->sPlace = sTo;
		psPassing->sAside.Init(psPassing->sAside.x + psPassing->sShove.x, psPassing->sAside.y + psPassing->sShove.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The road's lower than the pavement that their line's on.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::SetDown(SCityWalker* psWalker)
{
	int32	iDown;

	iDown = IsOffKerb(psWalker) ? psWalker->sPlace.z - mpcPaths->GetSurface(psWalker->sPlace.x / WALK_UNITS, psWalker->sPlace.y / WALK_UNITS) : 0;
	psWalker->sPassing.iDown = (int16)((psWalker->sPassing.iDown < iDown) ? Lesser(psWalker->sPassing.iDown + DOWN_STEP, iDown) : Greater(psWalker->sPassing.iDown - DOWN_STEP, iDown));
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody has it out with whoever pushed them, once both are on the pavement.  False if they can't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::Confront(uint16 uiWho, uint16 uiOther)
{
	if (!mcPassing.IsWalker(uiWho) || !mcPassing.IsWalker(uiOther) || IsOffKerb(Get(uiWho)) || IsOffKerb(Get(uiOther)) || (Get(uiWho)->sPassing.uiState != PS_None) || (Get(uiOther)->sPassing.uiState != PS_None) ||
		(GetPassFar(Get(uiWho)->sPlace, Get(uiOther)->sPlace) > CONFRONT_FAR))
	{
		return false;
	}
	Block(uiWho, uiOther);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the next step's off the kerb where there's no crossing.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsAtCut(SCityWalker* psWalker) { return GetKerb(psWalker) == WB_Road; }


//////////////////////////////////////////////////////////////////////////
//
// WB_None if that was the last of their way.
//
//////////////////////////////////////////////////////////////////////////
EWayKerb CCityWalkers::GetKerb(SCityWalker* psWalker)
{
	if ((mpcTraffic == NULL) || ((size)psWalker->uiStep + 1 >= psWalker->asWay.NumElements()))
	{
		return WB_None;
	}
	if ((psWalker->uiKerb == WB_Unknown) || (psWalker->uiKerbStep != psWalker->uiStep))
	{
		psWalker->uiKerb = (uint8)FindKerb(psWalker);
		psWalker->uiKerbStep = psWalker->uiStep;
	}
	return (EWayKerb)psWalker->uiKerb;
}


//////////////////////////////////////////////////////////////////////////
//
// There's another step on their way.
//
//////////////////////////////////////////////////////////////////////////
EWayKerb CCityWalkers::FindKerb(SCityWalker* psWalker)
{
	SInt32Vec2	sNext;

	sNext = *psWalker->asWay.Get(psWalker->uiStep + 1);
	if (mcWayRooms.IsInTraffic(*psWalker->asWay.Get(psWalker->uiStep)) || !mcWayRooms.IsInTraffic(sNext))
	{
		return WB_None;
	}
	return mpcPaths->IsRoad(sNext.x, sNext.y) ? WB_Road : WB_Crossing;
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells nearer it is straight over the road from a place on the way to a later one, or 0 if there's none.  Nothing may
//be parked in between.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWalkers::FindCut(CArrayTemplate<SInt32Vec2>* pasWay, size uiFrom, ECitySide eSide, size* puiTo)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sCell;
	size		ui;
	int32		iFar;
	int32		i;

	sStep = GetSideStep(eSide);
	sCell = *pasWay->Get(uiFrom);
	for (iFar = 1; iFar <= CUT_WIDE + 1; iFar++)
	{
		sCell.Init(sCell.x + sStep.x, sCell.y + sStep.y);
		if (!mpcPaths->IsRoad(sCell.x, sCell.y))
		{
			break;
		}
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			if (!mpcPaths->CanStandInRoad(SInt32Vec2(sCell.x * PATTERN_SIZE + ((sStep.x != 0) ? i : PATTERN_SIZE / 2), sCell.y * PATTERN_SIZE + ((sStep.y != 0) ? i : PATTERN_SIZE / 2))))
			{
				return 0;
			}
		}
	}
	if ((iFar == 1) || (iFar > CUT_WIDE + 1) || !mpcPaths->IsWalkable(sCell.x, sCell.y) || mcWayRooms.IsInTraffic(sCell))
	{
		return 0;
	}
	for (ui = uiFrom + iFar + 1; ui < pasWay->NumElements(); ui++)
	{
		if ((pasWay->Get(ui)->x == sCell.x) && (pasWay->Get(ui)->y == sCell.y))
		{
			*puiTo = ui;
			return (int32)(ui - uiFrom) - iFar;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes a way straight over the road where that's enough nearer than by the crossings, for those who would.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::CutAcross(SCityWalker* psWalker)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sCell;
	size		uiFrom;
	size		uiTo;
	size		uiBest;
	size		uiBestTo;
	int32		iSide;
	int32		iCuts;
	int32		iNearer;
	int32		iMost;
	int32		iFar;

	for (iCuts = 0; (psWalker->uiCutsFrom != 0) && (mpcTraffic != NULL) && (iCuts < CUTS_MOST); iCuts++)
	{
		iMost = psWalker->uiCutsFrom - 1;
		uiBest = 0;
		uiBestTo = 0;
		for (uiFrom = 0; uiFrom < psWalker->asWay.NumElements(); uiFrom++)
		{
			for (iSide = 0; (iSide < CS_Max) && !mcWayRooms.IsInTraffic(*psWalker->asWay.Get(uiFrom)); iSide++)
			{
				iNearer = FindCut(&psWalker->asWay, uiFrom, (ECitySide)iSide, &uiTo);
				if (iNearer > iMost)
				{
					iMost = iNearer;
					uiBest = uiFrom;
					uiBestTo = uiTo;
				}
			}
		}
		if (uiBestTo == 0)
		{
			return;
		}
		sCell = *psWalker->asWay.Get(uiBest);
		iFar = (int32)(uiBestTo - uiBest) - iMost;
		sStep.Init((psWalker->asWay.Get(uiBestTo)->x - sCell.x) / iFar, (psWalker->asWay.Get(uiBestTo)->y - sCell.y) / iFar);
		for (uiFrom = uiBest + 1; uiFrom < uiBest + iFar; uiFrom++)
		{
			sCell.Init(sCell.x + sStep.x, sCell.y + sStep.y);
			*psWalker->asWay.Get(uiFrom) = sCell;
		}
		psWalker->asWay.RemoveRange(uiBest + iFar, uiBestTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's been no gap in the traffic: they go round after all, if they can.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::GoByCrossing(SCityWalker* psWalker)
{
	SInt32Vec2	sCell;

	sCell = GetWalkCell(psWalker->GetLine());
	if (mcWayRooms.IsInTraffic(sCell) || !mpcPaths->IsWalkable(sCell.x, sCell.y) || !mpcPaths->FindWay(&masOther, sCell, GetPlaceCell(psWalker->GetLeg()->sTo), psWalker->uiShuns))
	{
		return;
	}
	psWalker->uiCutsFrom = 0;
	TakeWay(psWalker, sCell);
}
