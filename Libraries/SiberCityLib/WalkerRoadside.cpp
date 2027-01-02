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
#include "WalkerRoadside.h"
#include "CityUnits.h"
#include "SavedItems.h"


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
#define ROAD_STANDS_OUT		(6 * TRAFFIC_CELL)	//Nobody steps off the kerb so near to something that stands in the road, and
#define ROAD_STANDS_BACK	(2 * TRAFFIC_CELL)	//whoever's walking in it gets up again before this, and
#define ROAD_STANDS_NEAR	(TRAFFIC_CELL / 4)	//goes no nearer if they can't.
#define KERB_LOOKS		4		//Every so many ticks somebody at a crossing looks whether there's a gap.
#define KERB_NEAR	50					//Ticks from a kerb that someone who's running looks how to get across the road,
#define ROAD_WIDE	(7 * TRAFFIC_CELL)	//Wide enough to stand in the middle of, between those who go one way and the other.
#define MIDDLE_LONG		200					//Ticks that they stand there, and then only what moves is waited for.
#define MIDDLE_LONGEST		(3 * 820)			//Ticks, three rounds of the lights, until they squeeze between those that stand there as close as they can.
#define VEHICLE_NEAR	150			//How far before the game cells that something drives through on the pavement they stop.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRoadside::Init(CCityWalkers* pcWalkers)
{
	mpcWalkers = pcWalkers;
	masShoves.Init();
	masByCrossing.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRoadside::Kill(void)
{
	masByCrossing.Kill();
	masShoves.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masShoves); }
bool CWalkerRoadside::Read(CFileReader* pcFile) { return ReadItems(pcFile, &masShoves, UINT16_MAX); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRoadside::SetRoadFrom(uint16 uiWho, uint8 uiRoadFrom) { mpcWalkers->Get(uiWho)->uiRoadFrom = uiRoadFrom; }
void CWalkerRoadside::SetCutsFrom(uint16 uiWho, uint8 uiCutsFrom) { mpcWalkers->Get(uiWho)->uiCutsFrom = uiCutsFrom; }
uint8 CWalkerRoadside::GetRoadside(uint16 uiWho) { return (mpcWalkers->IsWalking(uiWho) && mpcWalkers->IsWatched(mpcWalkers->Get(uiWho))) ? mpcWalkers->Get(uiWho)->sPassing.uiRoadside : (uint8)RO_None; }
bool CWalkerRoadside::IsRunning(uint16 uiWho) { return DoesRun(mpcWalkers->Get(uiWho)); }
bool CWalkerRoadside::IsUrgent(SCityWalker* psWalker) { return psWalker->bRunning || psWalker->sPassing.bRoadRuns; }
bool CWalkerRoadside::DoesRun(SCityWalker* psWalker) { return IsUrgent(psWalker) || mpcWalkers->IsHastening(psWalker); }
bool CWalkerRoadside::IsInRoad(uint16 uiWho) { return mpcWalkers->IsWalking(uiWho) && mpcWalkers->IsWatched(mpcWalkers->Get(uiWho)) && IsOffKerb(mpcWalkers->Get(uiWho)); }
size CWalkerRoadside::NumShoves(void) const { return masShoves.NumElements(); }
SBlocked* CWalkerRoadside::GetShove(size uiShove) { return masShoves.Get(uiShove); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're on a crossing that they weren't let onto, or have stepped off the pavement themselves where there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::IsOnRed(SCityWalker* psWalker) { return (psWalker->uiLeg == WK_Street) && !psWalker->bRunning && psWalker->sPassing.bRoadRuns && mpcWalkers->GetWayRooms()->IsInTraffic(GetWalkCell(psWalker->GetLine())) && !IsOffKerb(psWalker); }
bool CWalkerRoadside::IsOffKerb(SCityWalker* psWalker) { return (psWalker->uiLeg == WK_Street) && mpcWalkers->GetPaths()->GetRoom()->IsRoad(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL); }


//////////////////////////////////////////////////////////////////////////
//
// How far to one side of a place there's somewhere to walk at the edge of the road, less than 0 to the right.  0 if there isn't:
// there has to be pavement as far as the kerb, and nothing parked there.
//
//////////////////////////////////////////////////////////////////////////
int16 CWalkerRoadside::GetRoadBeside(SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iSide)
{
	SInt32Vec2	sFine;
	int32		iFar;
	int32		iKerb;

	iKerb = 0;
	for (iFar = ROAD_STEP; iFar <= ROAD_FAR; iFar += ROAD_STEP)
	{
		sFine = GetWalkFine(GetPassBeside(sPlace, sLeft, iFar * iSide));
		if (mpcWalkers->GetPaths()->GetRoom()->CanStandInRoad(sFine))
		{
			iKerb = (iKerb == 0) ? iFar : iKerb;
			if (iFar >= iKerb + ROAD_OUT)
			{
				return (int16)(iFar * iSide);
			}
		}
		else if ((iKerb != 0) || !mpcWalkers->GetPaths()->IsWalkable(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT))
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
int16 CWalkerRoadside::FindRoad(SCityWalker* psWalker, size uiRoom)
{
	SWayRoom*	psRoom;
	SInt32Vec2	sLeft;
	SInt32Vec2	sCell;
	int16		iLeft;
	int16		iRight;

	psRoom = psWalker->asRoom.Get(uiRoom);
	sCell = GetWalkCell(psRoom->sPlace);
	if ((psRoom->iRoad == PASS_ROAD_UNKNOWN) && (mpcWalkers->GetWayRooms()->IsInTraffic(sCell) || ((mpcWalkers->GetRoutes()->GetRides() != NULL) && mpcWalkers->GetRoutes()->GetRides()->GetStops()->IsByBusStop(sCell))))
	{
		psRoom->iRoad = 0;
	}
	if (psRoom->iRoad == PASS_ROAD_UNKNOWN)
	{
		sLeft = mpcWalkers->GetWayRooms()->GetLeftAt(psWalker, uiRoom);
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
void CWalkerRoadside::LearnRoadAhead(SCityWalker* psWalker)
{
	size	uiEnd;
	size	ui;

	uiEnd = (size)Lesser((int32)mpcWalkers->GetWayRooms()->GetNow(psWalker) + ROAD_KNOWN, (int32)psWalker->asRoom.NumElements());
	for (ui = mpcWalkers->GetWayRooms()->GetNow(psWalker); ui < uiEnd; ui++)
	{
		FindRoad(psWalker, ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room at the edge of the road, on one side all along, for so many places ahead.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::IsRoadAhead(SCityWalker* psWalker, int32 iPlaces)
{
	size	uiNow;
	int16	iBefore;
	int16	iRoad;
	int32	i;

	LearnRoadAhead(psWalker);
	uiNow = mpcWalkers->GetWayRooms()->GetNow(psWalker);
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
bool CWalkerRoadside::CanWalkInRoad(SCityWalker* psWalker)
{
	return (psWalker->uiRoadFrom != 0) && (psWalker->uiLeg == WK_Street) && mpcWalkers->IsWatched(psWalker) && mpcWalkers->GetPassing()->IsWalker(mpcWalkers->GetWho(psWalker)) && (psWalker->uiPaceMost == 0) && !psWalker->bRunning && !psWalker->bStill &&
		(psWalker->sPassing.uiState == PS_None) && !mpcWalkers->GetWayRooms()->IsInTraffic(GetWalkCell(psWalker->GetLine())) && !psWalker->asRoom.IsEmpty();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd sooner be in the road: it's been too full in front of them for a while, there's room beside it and nothing's
// coming.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::WouldStepOff(SCityWalker* psWalker)
{
	SPassing*	psPassing;
	SWayRoom*	psRoom;
	SInt32Vec3	sAt;
	SInt32Vec2	sLeft;
	uint8		uiKind;

	psPassing = &psWalker->sPassing;
	if ((mpcWalkers->GetPassing()->CountAhead(mpcWalkers->GetWho(psWalker), ROAD_CROWD_FAR, ROAD_CROWD_WIDE) < psWalker->uiRoadFrom) || ((psPassing->uiEaseTo == PASS_EASE_WHOLE) && (psPassing->uiHeld == 0) && !psPassing->bCrowd))
	{
		psPassing->uiRoadFor = 0;
		return false;
	}
	if ((psPassing->uiRoadFor < ROAD_AFTER) || !IsRoadAhead(psWalker, ROAD_PLACES))
	{
		return false;
	}
	sLeft = mpcWalkers->GetWayRooms()->GetLeftAt(psWalker, mpcWalkers->GetWayRooms()->GetNow(psWalker));
	psRoom = psWalker->asRoom.Get(mpcWalkers->GetWayRooms()->GetNow(psWalker));
	sAt = GetPassBeside(psWalker->GetLine(), sLeft, psRoom->iRoad);
	return (mpcWalkers->GetPassing()->CountInRoad(sAt, ROAD_OTHERS) == 0) && !mpcWalkers->GetTraffic()->GetPeople()->IsStandingBy(GetFlat(sAt), ROAD_STANDS_OUT) && (mpcWalkers->GetTraffic()->GetPeople()->GetTicksUntilBy(GetFlat(sAt), ROAD_CLEAR, &uiKind) == ROAD_CLEAR);
}


//////////////////////////////////////////////////////////////////////////
//
// Off the kerb if it's too full in front of them, and up again when there's room, somebody's in their way or something comes.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRoadside::LookAtRoad(SCityWalker* psWalker)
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
	if (!mpcWalkers->GetPassing()->IsWalker(mpcWalkers->GetWho(psWalker)))
	{
		End(psWalker);
		return;
	}

	uiKind = VK_Max;
	iTicks = mpcWalkers->GetTraffic()->GetPeople()->GetTicksUntilBy(GetFlat(psWalker->sPlace), ROAD_WARNED, &uiKind);
	if (iTicks < ROAD_WARNED)
	{
		psPassing->uiRoadside = RO_Back;
		psPassing->uiRoadBy = uiKind;
		psPassing->bRoadRuns = IsOffKerb(psWalker) && (psPassing->bRoadRuns || (iTicks < ROAD_CLOSE));
	}
	else if (psPassing->uiRoadside == RO_Out)
	{
		if (!CanWalkInRoad(psWalker) || mpcWalkers->GetTraffic()->GetPeople()->IsStandingBy(GetFlat(psWalker->sPlace), ROAD_STANDS_BACK) || ((psPassing->uiHeld > ROAD_PUSH_AFTER) && IsOffKerb(psWalker)) ||
			((psPassing->uiRoadFor >= ROAD_LEAST) && (mpcWalkers->GetPassing()->CountAhead(mpcWalkers->GetWho(psWalker), ROAD_CROWD_FAR, ROAD_CROWD_WIDE) <= psWalker->uiRoadFrom / 2)))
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
		End(psWalker);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're on the pavement, or as good as.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRoadside::End(SCityWalker* psWalker)
{
	psWalker->sPassing.uiRoadside = RO_None;
	psWalker->sPassing.uiRoadFor = 0;
	psWalker->sPassing.uiRoadBy = VK_Max;
	psWalker->sPassing.bRoadRuns = false;
	psWalker->sPassing.bMisjudges = false;
}


//////////////////////////////////////////////////////////////////////////
//
// They're to get up out of the road, and push whoever's in their way if they've waited or there isn't the time to.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRoadside::ComeUp(SCityWalker* psWalker)
{
	SPassing*	psPassing;

	psPassing = &psWalker->sPassing;
	if (!IsOffKerb(psWalker))
	{
		End(psWalker);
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
void CWalkerRoadside::Shove(SCityWalker* psWalker, uint16 uiOther)
{
	SPassing*	psTheirs;
	SBlocked*	psShove;
	SInt32Vec2	sAway;
	int32		iFar;

	mpcWalkers->GetPassing()->Push(&psWalker->sPassing);
	if (!mpcWalkers->GetPassing()->IsWalker(uiOther))
	{
		return;
	}
	psTheirs = &mpcWalkers->Get(uiOther)->sPassing;
	sAway.Init(-psWalker->sPassing.sAside.x, -psWalker->sPassing.sAside.y);		//Straight up from the road.
	iFar = Greater(Greater(abs(sAway.x), abs(sAway.y)), 1);
	psTheirs->sShove.Init(sAway.x * SHOVE_FAR / iFar, sAway.y * SHOVE_FAR / iFar);
	psTheirs->uiShoved = SHOVE_TICKS;
	psShove = masShoves.Add();
	psShove->uiWho = mpcWalkers->GetWho(psWalker);
	psShove->uiOther = uiOther;
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of that, if there's room.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRoadside::Stumble(SCityWalker* psWalker)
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
	if ((psWalker->uiLeg == WK_Street) && mpcWalkers->GetPaths()->GetRoom()->CanStand(GetWalkFine(sTo)))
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
void CWalkerRoadside::SetDown(SCityWalker* psWalker)
{
	int32	iDown;

	iDown = IsOffKerb(psWalker) ? psWalker->sPlace.z - mpcWalkers->GetPaths()->GetRoom()->GetSurface(psWalker->sPlace.x / WALK_UNITS, psWalker->sPlace.y / WALK_UNITS) : 0;
	psWalker->sPassing.iDown = (int16)((psWalker->sPassing.iDown < iDown) ? Lesser(psWalker->sPassing.iDown + DOWN_STEP, iDown) : Greater(psWalker->sPassing.iDown - DOWN_STEP, iDown));
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody has it out with whoever pushed them, once both are on the pavement.  False if they can't.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::Confront(uint16 uiWho, uint16 uiOther)
{
	if (!mpcWalkers->GetPassing()->IsWalker(uiWho) || !mpcWalkers->GetPassing()->IsWalker(uiOther) || IsOffKerb(mpcWalkers->Get(uiWho)) || IsOffKerb(mpcWalkers->Get(uiOther)) || (mpcWalkers->Get(uiWho)->sPassing.uiState != PS_None) || (mpcWalkers->Get(uiOther)->sPassing.uiState != PS_None) ||
		(GetPassFar(mpcWalkers->Get(uiWho)->sPlace, mpcWalkers->Get(uiOther)->sPlace) > CONFRONT_FAR))
	{
		return false;
	}
	mpcWalkers->GetMeetings()->Block(uiWho, uiOther);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the next step's off the kerb where there's no crossing.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::IsAtCut(SCityWalker* psWalker) { return GetKerb(psWalker) == WB_Road; }


//////////////////////////////////////////////////////////////////////////
//
// WB_None if that was the last of their way.
//
//////////////////////////////////////////////////////////////////////////
EWayKerb CWalkerRoadside::GetKerb(SCityWalker* psWalker)
{
	if ((mpcWalkers->GetTraffic() == NULL) || ((size)psWalker->uiStep + 1 >= psWalker->asWay.NumElements()))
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
EWayKerb CWalkerRoadside::FindKerb(SCityWalker* psWalker)
{
	SInt32Vec2	sNext;

	sNext = *psWalker->asWay.Get(psWalker->uiStep + 1);
	if (mpcWalkers->GetWayRooms()->IsInTraffic(*psWalker->asWay.Get(psWalker->uiStep)) || !mpcWalkers->GetWayRooms()->IsInTraffic(sNext))
	{
		return WB_None;
	}
	return mpcWalkers->GetPaths()->GetRoom()->IsRoad(sNext.x, sNext.y) ? WB_Road : WB_Crossing;
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells nearer it is straight over the road from a place on the way to a later one, or 0 if there's none.  Nothing may
//be parked in between.
//
//////////////////////////////////////////////////////////////////////////
int32 CWalkerRoadside::FindCut(CArrayTemplate<SInt32Vec2>* pasWay, size uiFrom, ECitySide eSide, size* puiTo)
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
		if (!mpcWalkers->GetPaths()->GetRoom()->IsRoad(sCell.x, sCell.y))
		{
			break;
		}
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			if (!mpcWalkers->GetPaths()->GetRoom()->CanStandInRoad(SInt32Vec2(sCell.x * PATTERN_SIZE + ((sStep.x != 0) ? i : PATTERN_SIZE / 2), sCell.y * PATTERN_SIZE + ((sStep.y != 0) ? i : PATTERN_SIZE / 2))))
			{
				return 0;
			}
		}
	}
	if ((iFar == 1) || (iFar > CUT_WIDE + 1) || !mpcWalkers->GetPaths()->IsWalkable(sCell.x, sCell.y) || mpcWalkers->GetWayRooms()->IsInTraffic(sCell))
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
void CWalkerRoadside::CutAcross(SCityWalker* psWalker)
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

	for (iCuts = 0; (psWalker->uiCutsFrom != 0) && (mpcWalkers->GetTraffic() != NULL) && (iCuts < CUTS_MOST); iCuts++)
	{
		iMost = psWalker->uiCutsFrom - 1;
		uiBest = 0;
		uiBestTo = 0;
		for (uiFrom = 0; uiFrom < psWalker->asWay.NumElements(); uiFrom++)
		{
			for (iSide = 0; (iSide < CS_Max) && !mpcWalkers->GetWayRooms()->IsInTraffic(*psWalker->asWay.Get(uiFrom)); iSide++)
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
void CWalkerRoadside::GoByCrossing(SCityWalker* psWalker)
{
	SInt32Vec2	sCell;

	sCell = GetWalkCell(psWalker->GetLine());
	if (mpcWalkers->GetWayRooms()->IsInTraffic(sCell) || !mpcWalkers->GetPaths()->IsWalkable(sCell.x, sCell.y) || !mpcWalkers->GetPaths()->FindWay(&masByCrossing, sCell, GetPlaceCell(psWalker->GetLeg()->sTo), psWalker->uiShuns))
	{
		return;
	}
	psWalker->uiCutsFrom = 0;
	mpcWalkers->TakeWay(psWalker, sCell, &masByCrossing);
}


//////////////////////////////////////////////////////////////////////////
//
// What was found on the last tick is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRoadside::Forget(void) { masShoves.ReInit(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're at a kerb and can't cross the road yet.  Whoever's running doesn't mind the lights, but only what's coming.  Nor does
// whoever cuts across where there's no crossing, if they're by themselves, but they look for a gap before anything gets there, and only
// every few ticks.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::MustWait(SCityWalker* psWalker)
{
	if ((mpcWalkers->GetTraffic() == NULL) || (psWalker->uiLeg != WK_Street) || ((size)psWalker->uiStep + 1 >= psWalker->asWay.NumElements()))
	{
		return false;
	}
	if (psWalker->sPassing.bMisjudges)
	{
		return false;
	}
	if (psWalker->bRunning || IsAtCut(psWalker))
	{
		return !CanDash(psWalker, 0);
	}
	return !IsLetAcross(psWalker) && (!Jaywalks(psWalker) || ((psWalker->uiStood % KERB_LOOKS) != 0) || !CanDash(psWalker, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the lights and what's on the junction let them walk over the crossing that's next, and whether they'd go without that on this
// trip, which is only for whoever's by themselves.  In between, whether that's what somebody at a kerb waits to do.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::IsLetAcross(SCityWalker* psWalker) { return mpcWalkers->GetTraffic()->GetPeople()->CanCross(*psWalker->asWay.Get(psWalker->uiStep), *psWalker->asWay.Get(psWalker->uiStep + 1)); }
bool CWalkerRoadside::IsWaitingToJaywalk(SCityWalker* psWalker) { return !psWalker->bRunning && Jaywalks(psWalker) && IsAtKerb(psWalker); }
bool CWalkerRoadside::Jaywalks(SCityWalker* psWalker) { return (psWalker->uiCutsFrom != 0) && (psWalker->uiPaceMost == 0) && (psWalker->uiBeside == PASS_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// For whoever steps from one place on their way to the next.  Whoever crosses where there's no crossing runs until they're over, and so
// does whoever sets out on a crossing before the lights let them.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::RunsOver(SCityWalker* psWalker)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;

	sFrom = *psWalker->asWay.Get(psWalker->uiStep - 1);
	sTo = *psWalker->asWay.Get(psWalker->uiStep);
	if (mpcWalkers->GetPaths()->GetRoom()->IsRoad(sTo.x, sTo.y) || mpcWalkers->GetPaths()->GetRoom()->IsRoad(sFrom.x, sFrom.y))
	{
		return true;
	}
	if (mpcWalkers->GetWayRooms()->IsInTraffic(sFrom))
	{
		return psWalker->sPassing.bRoadRuns;
	}
	return (mpcWalkers->GetTraffic() != NULL) && mpcWalkers->GetWayRooms()->IsInTraffic(sTo) && Jaywalks(psWalker) && !mpcWalkers->GetTraffic()->GetPeople()->CanCross(sFrom, sTo);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, and they ask the lights for their turn and face the way they're to cross.  It's only for the tick, as MustWait may be asked
// from any of the city's threads.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::WaitAtKerb(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;
	SInt32Vec3	sOver;

	if (!MustWait(psWalker))
	{
		return false;
	}
	mpcWalkers->GetTraffic()->GetLights()->AskToWalk(*psWalker->asWay.Get(psWalker->uiStep + 1));
	sLine = psWalker->GetLine();
	sOver = mpcWalkers->GetWayRooms()->GetStreetSpot(psWalker, psWalker->uiStep + 1);
	mpcWalkers->FaceTo(psWalker, SInt32Vec3(psWalker->sPlace.x + sOver.x - sLine.x, psWalker->sPlace.y + sOver.y - sLine.y, 0));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've come to the kerb and stand there until they may cross.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::IsAtKerb(SCityWalker* psWalker) { return mpcWalkers->IsOnFoot(psWalker) && (GetWalkFar(psWalker->sNext, psWalker->GetLine()) == 0) && MustWait(psWalker); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the next step would take them out in front of something that's crossing the pavement.  Whoever's in the road already goes on, as
// it waits for them.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::IsBeforeVehicle(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;
	SInt32Vec2	sAhead;
	int32		iFar;

	if ((mpcWalkers->GetTraffic() == NULL) || (psWalker->uiLeg != WK_Street))
	{
		return false;
	}
	sLine = psWalker->GetLine();
	iFar = GetWalkFar(psWalker->sNext, sLine);
	if (iFar == 0)
	{
		return false;
	}
	sAhead.Init(sLine.x + (psWalker->sNext.x - sLine.x) * Lesser(iFar, VEHICLE_NEAR) / iFar, sLine.y + (psWalker->sNext.y - sLine.y) * Lesser(iFar, VEHICLE_NEAR) / iFar);
	//What's hardly ever so is asked first, as this is for everybody in the street in every tick.
	return mpcWalkers->GetTraffic()->GetTrips()->IsHeld(SInt32Vec2(sAhead.x / TRAFFIC_CELL, sAhead.y / TRAFFIC_CELL)) && !mpcWalkers->GetTraffic()->GetTrips()->IsDriven(GetWalkCell(sLine)) && !IsOffKerb(psWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// The places on both sides of the crossing that they're on, or that their way's next step is onto.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerRoadside::FindKerbs(SCityWalker* psWalker, SInt32Vec2* psFrom, SInt32Vec2* psTo)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	size		uiFrom;
	size		uiTo;

	uiFrom = psWalker->uiStep;
	while ((uiFrom > 0) && mpcWalkers->GetWayRooms()->IsInTraffic(*psWalker->asWay.Get(uiFrom)))
	{
		uiFrom--;
	}
	uiTo = uiFrom + 1;
	while ((uiTo + 1 < psWalker->asWay.NumElements()) && mpcWalkers->GetWayRooms()->IsInTraffic(*psWalker->asWay.Get(uiTo)))
	{
		uiTo++;
	}
	sFrom = mpcWalkers->GetWayRooms()->GetStreetSpot(psWalker, uiFrom);
	sTo = mpcWalkers->GetWayRooms()->GetStreetSpot(psWalker, uiTo);
	psFrom->Init(sFrom.x + psWalker->sPassing.sAside.x, sFrom.y + psWalker->sPassing.sAside.y);
	psTo->Init(sTo.x + psWalker->sPassing.sAside.x, sTo.y + psWalker->sPassing.sAside.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's off the kerb would walk into something that stands in the road.  They can only go aside, which is up onto the
// pavement, until they aren't.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::IsBehindStanding(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;
	SInt32Vec2	sAhead;
	int32		iFar;

	if ((psWalker->sPassing.uiRoadside == RO_None) || (mpcWalkers->GetTraffic() == NULL) || !IsOffKerb(psWalker))
	{
		return false;
	}
	sLine = psWalker->GetLine();
	iFar = Greater(GetWalkFar(psWalker->sNext, sLine), 1);
	sAhead.Init(psWalker->sPlace.x + (psWalker->sNext.x - sLine.x) * ROAD_STANDS_NEAR / iFar, psWalker->sPlace.y + (psWalker->sNext.y - sLine.y) * ROAD_STANDS_NEAR / iFar);
	return mpcWalkers->GetTraffic()->GetPeople()->IsStandingBy(sAhead, 0) && !mpcWalkers->GetTraffic()->GetPeople()->IsStandingBy(GetFlat(psWalker->sPlace), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's at a kerb in iAfter ticks can run across the road there, or as far as the middle of a wide one.  True if it isn't
// a kerb.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::CanDash(SCityWalker* psWalker, int32 iAfter)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		iPace;
	bool		bCut;

	if (GetKerb(psWalker) == WB_None)
	{
		return true;
	}
	FindKerbs(psWalker, &sFrom, &sTo);
	iPace = psWalker->uiPace * RUN_FASTER;
	bCut = !psWalker->bRunning || IsAtCut(psWalker);
	if (bCut && mpcWalkers->GetTraffic()->GetPeople()->IsStandingBetween(sFrom, sTo))
	{
		return false;
	}
	return mpcWalkers->GetTraffic()->GetPeople()->IsClear(sFrom, sTo, iPace, iAfter, bCut) || ((GetLongerWay(sTo, sFrom) >= ROAD_WIDE) &&
		mpcWalkers->GetTraffic()->GetPeople()->IsClear(sFrom, SInt32Vec2((sFrom.x + sTo.x) / 2, (sFrom.y + sTo.y) / 2), iPace, iAfter, bCut));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's running would come to the middle of a wide road this tick, and has to let something by there.  Whoever has
// stood there for long goes on between those that stand in the road too, but not through one until that has been in their way for longer.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::IsHeldInMiddle(SCityWalker* psWalker, int32 iPace)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	SInt32Vec3	sPlace;
	int32		iWide;
	int32		iFar;

	if (!IsUrgent(psWalker) || (mpcWalkers->GetTraffic() == NULL) || (psWalker->uiLeg != WK_Street) || (psWalker->uiStep == 0) || !mpcWalkers->GetWayRooms()->IsInTraffic(*psWalker->asWay.Get(psWalker->uiStep)))
	{
		return false;
	}
	FindKerbs(psWalker, &sFrom, &sTo);
	sPlace = psWalker->sPlace;
	iWide = GetLongerWay(sTo, sFrom);
	iFar = GetLongerWay(GetFlat(sPlace), sFrom);
	if ((iWide < ROAD_WIDE) || (iFar > iWide / 2) || (iFar + iPace <= iWide / 2))
	{
		return false;
	}
	return !mpcWalkers->GetTraffic()->GetPeople()->IsClear(GetFlat(sPlace), sTo, iPace, 0, mpcWalkers->GetPaths()->GetRoom()->IsRoad(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL), psWalker->uiStood > MIDDLE_LONG) ||
		((psWalker->uiStood <= MIDDLE_LONGEST) && mpcWalkers->GetTraffic()->GetPeople()->IsStandingBetween(GetFlat(sPlace), sTo));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's running is about to cross a road.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerRoadside::IsNearKerb(SCityWalker* psWalker)
{
	EWayKerb	eKerb;

	eKerb = (psWalker->uiLeg == WK_Street) ? GetKerb(psWalker) : WB_None;
	return ((eKerb == WB_Road) || ((eKerb == WB_Crossing) && psWalker->bRunning)) && (GetWalkFar(psWalker->sNext, psWalker->GetLine()) <= KERB_NEAR * mpcWalkers->GetPace(psWalker));
}

