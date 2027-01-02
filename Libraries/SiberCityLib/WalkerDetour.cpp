/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "TableRows.h"
#include "WalkerDetour.h"


#define DETOUR_NONE		INT32_MAX
#define DETOUR_LONGER	(6 * TRAFFIC_CELL)	//The most that it's longer by: it takes less time than waiting does.
#define DETOUR_SEEN		((DETOUR_FAR + 1) * TRAFFIC_CELL)


//How far a way round keeps from whoever's in the way.  The first is so far that nobody's in it, whichever side of it they keep to, and the last as near as anybody gets.
static const int32	gaiClears[] = {PASS_BODY + PASS_LANE_KEPT, PASS_BODY, PASS_NEAREST};


//////////////////////////////////////////////////////////////////////////
//
// How far apart two places are, whichever's the higher.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFlatFar(SInt32Vec3 sOne, SInt32Vec3 sOther) { return GetPassFar(SInt32Vec3(sOne.x, sOne.y, 0), SInt32Vec3(sOther.x, sOther.y, 0)); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDetour::Init(CCityWalkers* pcWalkers)
{
	mpcWalkers = pcWalkers;
	miClear = 0;
	masInWay.Init();
	masWay.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDetour::Kill(void)
{
	masWay.Kill();
	masInWay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Round whoever's in their way in the street.  False if there's no such way, if it's a lot longer than the one that they're on, or if what's in their way is
// the end of a queue for a place that they've to wait at too, and they go on as they were.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDetour::GoRound(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SInt32Vec2		sCell;
	size			ui;

	psWalker = mpcWalkers->Get(uiWho);
	sCell = GetWalkCell(psWalker->sPlace);
	if ((psWalker->uiLeg != WK_Street) || !mpcWalkers->IsOnFoot(psWalker) || (psWalker->sPassing.uiRoadside != RO_None) || !mpcWalkers->GetPassing()->IsWalker(uiWho) ||
		!mpcWalkers->GetPaths()->IsWalkable(sCell.x, sCell.y) || mpcWalkers->GetWayRooms()->IsInTraffic(sCell))
	{
		return false;
	}
	FindInWay(uiWho);
	for (ui = 0; ui < NUM_ROWS(gaiClears); ui++)
	{
		miClear = gaiClears[ui];
		if (FindRound(psWalker))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, no nearer than miClear to anybody.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDetour::FindRound(SCityWalker* psWalker)
{
	SInt32Vec3	sTo;
	size		uiStep;
	int32		iSpot;
	int32		iMost;

	if (!FindRejoin(psWalker, &uiStep, &iMost))
	{
		return false;
	}
	sTo = mpcWalkers->GetWayRooms()->GetStreetSpot(psWalker, uiStep);
	if (CanGo(psWalker->sPlace, sTo))
	{
		return false;		//They needn't go round anybody.
	}
	FindSpots(psWalker);
	for (iSpot = FindNext(sTo); iSpot >= 0; iSpot = FindNext(sTo))
	{
		if (masSpots[iSpot].iFar + GetFlatFar(masSpots[iSpot].sPlace, sTo) > iMost + DETOUR_LONGER)
		{
			return false;
		}
		if ((GetCellsApart(masSpots[iSpot].sCell, *psWalker->asWay.Get(uiStep)) == 0) || CanGo(masSpots[iSpot].sPlace, sTo))
		{
			Take(psWalker, iSpot, uiStep);
			return true;
		}
		masSpots[iSpot].bDone = true;
		Spread(iSpot);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Those near them who aren't going anywhere just now, and whoever holds them up.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDetour::FindInWay(uint16 uiWho)
{
	CCityPassing*	pcPassing;
	SPassed*		psMe;
	size			ui;

	pcPassing = mpcWalkers->GetPassing();
	psMe = pcPassing->Get(uiWho);
	masInWay.ReInit();
	for (ui = 0; ui < pcPassing->Num(); ui++)
	{
		if (IsInWay(psMe, pcPassing->GetPassed(ui)))
		{
			masInWay.Add(&pcPassing->GetPassed(ui)->sPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's at their side goes where they go, and nobody in a building is in the way of those who are out of doors, or the other way round.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDetour::IsOutside(SInt32Vec3 sPlace) { return mpcWalkers->GetPaths()->IsWalkable(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL) || mpcWalkers->GetPaths()->GetRoom()->IsRoad(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL); }
bool CWalkerDetour::IsInWay(SPassed* psMe, SPassed* psOther)
{
	if ((psOther == psMe) || (psOther->uiBeside == psMe->uiWho) || (GetPassFar(psMe->sPlace, psOther->sPlace) > DETOUR_SEEN) || (IsOutside(psOther->sPlace) != IsOutside(psMe->sPlace)))
	{
		return false;
	}
	return (psOther->psPassing == NULL) || psOther->bWaits || (psOther->psPassing->uiHeld > 0) || (psOther->psPassing->uiState != PS_None) || (psOther->uiWho == psMe->psPassing->uiHeldBy) || mpcWalkers->Get(psOther->uiWho)->bStill;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a straight line goes no nearer than iClear to any of those, or no nearer than it begins.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDetour::IsClear(SInt32Vec3 sFrom, SInt32Vec3 sTo, int32 iClear)
{
	SInt32Vec3*	psAt;
	size		ui;
	int64		iLong;
	int64		iPart;
	int32		iX;
	int32		iY;

	iX = sTo.x - sFrom.x;
	iY = sTo.y - sFrom.y;
	iLong = (int64)iX * iX + (int64)iY * iY;
	for (ui = 0; ui < masInWay.NumElements(); ui++)
	{
		psAt = masInWay.Get(ui);
		iPart = (int64)(psAt->x - sFrom.x) * iX + (int64)(psAt->y - sFrom.y) * iY;		//How far along the nearest of it is, of iLong.
		if (iPart <= 0)
		{
			continue;
		}
		iPart = (iPart < iLong) ? iPart : iLong;
		if (GetFlatFar(SInt32Vec3(sFrom.x + (int32)(iX * iPart / iLong), sFrom.y + (int32)(iY * iPart / iLong), 0), *psAt) < Lesser(iClear, GetFlatFar(sFrom, *psAt)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether none of those is where they'd walk by a place.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDetour::IsClearAt(SInt32Vec3 sPlace)
{
	size	ui;

	for (ui = 0; ui < masInWay.NumElements(); ui++)
	{
		if (GetFlatFar(sPlace, *masInWay.Get(ui)) < miClear)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The first step of their way that nobody's in the way of.  They don't leave out a place where they've to wait to cross a road, nor where they're going.
// How far it is to there by the way that they're on is left in piFar.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDetour::FindRejoin(SCityWalker* psWalker, size* puiStep, int32* piFar)
{
	SInt32Vec3	sSpot;
	SInt32Vec3	sFrom;
	size		ui;

	sFrom = psWalker->sPlace;
	*piFar = 0;
	for (ui = psWalker->uiStep; ui < psWalker->asWay.NumElements(); ui++)
	{
		if (mpcWalkers->GetWayRooms()->IsInTraffic(*psWalker->asWay.Get(ui)))
		{
			return false;
		}
		sSpot = mpcWalkers->GetWayRooms()->GetStreetSpot(psWalker, ui);
		*piFar += GetFlatFar(sFrom, sSpot);
		sFrom = sSpot;
		if (IsClearAt(sSpot))
		{
			*puiStep = ui;
			return true;
		}
		if ((ui + 1 < psWalker->asWay.NumElements()) && mpcWalkers->GetWayRooms()->IsInTraffic(*psWalker->asWay.Get(ui + 1)))
		{
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells round them, and which of those they can go straight to.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDetour::FindSpots(SCityWalker* psWalker)
{
	SDetourSpot*	psSpot;
	SInt32Vec2		sCell;
	int32			i;

	sCell = GetWalkCell(psWalker->sPlace);
	for (i = 0; i < DETOUR_WIDE * DETOUR_WIDE; i++)
	{
		psSpot = &masSpots[i];
		psSpot->sCell.Init(sCell.x + i % DETOUR_WIDE - DETOUR_FAR, sCell.y + i / DETOUR_WIDE - DETOUR_FAR);
		psSpot->iFar = DETOUR_NONE;
		psSpot->iFrom = -1;
		psSpot->bDone = !mpcWalkers->GetPaths()->IsWalkable(psSpot->sCell.x, psSpot->sCell.y) || mpcWalkers->GetWayRooms()->IsInTraffic(psSpot->sCell);
		if (!psSpot->bDone)
		{
			psSpot->sPlace = mpcWalkers->GetPaths()->GetRoom()->GetSpot(psSpot->sCell, mpcWalkers->GetWayRooms()->GetMiddle(psWalker));
		}
	}
	for (i = 0; i < DETOUR_WIDE * DETOUR_WIDE; i++)
	{
		if (!masSpots[i].bDone && (GetLongerWay(masSpots[i].sCell, sCell) <= 1))
		{
			Reach(i, -1, psWalker->sPlace, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The spot to go on from: of those that have been got to, the one by which it's the shortest to sTo if nothing's in between.  -1 if there are no more.
//
//////////////////////////////////////////////////////////////////////////
int32 CWalkerDetour::FindNext(SInt32Vec3 sTo)
{
	int32	i;
	int32	iFar;
	int32	iBest;
	int32	iBestFar;

	iBest = -1;
	iBestFar = DETOUR_NONE;
	for (i = 0; i < DETOUR_WIDE * DETOUR_WIDE; i++)
	{
		if (masSpots[i].bDone || (masSpots[i].iFar == DETOUR_NONE))
		{
			continue;
		}
		iFar = masSpots[i].iFar + GetFlatFar(masSpots[i].sPlace, sTo);
		if (iFar < iBestFar)
		{
			iBest = i;
			iBestFar = iFar;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// To those beside it, and over its corners where that's straight.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDetour::Spread(int32 iSpot)
{
	int32	x;
	int32	y;

	for (y = Greater(iSpot / DETOUR_WIDE - 1, 0); y <= Lesser(iSpot / DETOUR_WIDE + 1, DETOUR_WIDE - 1); y++)
	{
		for (x = Greater(iSpot % DETOUR_WIDE - 1, 0); x <= Lesser(iSpot % DETOUR_WIDE + 1, DETOUR_WIDE - 1); x++)
		{
			if (!masSpots[y * DETOUR_WIDE + x].bDone)
			{
				Reach(y * DETOUR_WIDE + x, iSpot, masSpots[iSpot].sPlace, masSpots[iSpot].iFar);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up or down a kerb or a step there's only a way between two cells side by side.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDetour::Reach(int32 iSpot, int32 iFrom, SInt32Vec3 sFrom, int32 iFar)
{
	SDetourSpot*	psSpot;
	SInt32Vec2		sCell;
	bool			bBeside;

	psSpot = &masSpots[iSpot];
	iFar += GetFlatFar(sFrom, psSpot->sPlace);
	if (iFar >= psSpot->iFar)
	{
		return;
	}
	sCell = GetWalkCell(sFrom);
	bBeside = (GetCellsApart(sCell, psSpot->sCell) == 1) && mpcWalkers->GetPaths()->CanStep(sCell.x, sCell.y, psSpot->sCell.x, psSpot->sCell.y);
	if (bBeside ? IsClear(sFrom, psSpot->sPlace, miClear) : CanGo(sFrom, psSpot->sPlace))
	{
		psSpot->iFar = iFar;
		psSpot->iFrom = (int16)iFrom;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Straight from one place to another, over nothing that vehicles drive on and past nobody who's in the way.
//
//////////////////////////////////////////////////////////////////////////
bool CWalkerDetour::CanGo(SInt32Vec3 sFrom, SInt32Vec3 sTo)
{
	SInt32Vec3	sAt;
	int32		iSteps;
	int32		i;

	if (!IsClear(sFrom, sTo, miClear) || !mpcWalkers->GetPaths()->GetRoom()->IsStraight(GetWalkFine(sFrom), GetWalkFine(sTo)))
	{
		return false;
	}
	iSteps = GetWalkFar(sTo, sFrom) / (TRAFFIC_CELL / 2) + 1;
	for (i = 1; i < iSteps; i++)
	{
		sAt.Init(sFrom.x + (sTo.x - sFrom.x) * i / iSteps, sFrom.y + (sTo.y - sFrom.y) * i / iSteps, sFrom.z);
		if (mpcWalkers->GetWayRooms()->IsInTraffic(GetWalkCell(sAt)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By the spots that iSpot was come to by, and on from step uiStep of the way that they were on.
//
//////////////////////////////////////////////////////////////////////////
void CWalkerDetour::Take(SCityWalker* psWalker, int32 iSpot, size uiStep)
{
	size	ui;

	masWay.ReInit();
	if (GetCellsApart(masSpots[iSpot].sCell, *psWalker->asWay.Get(uiStep)) != 0)
	{
		masWay.Add(&masSpots[iSpot].sCell);
	}
	for (iSpot = masSpots[iSpot].iFrom; iSpot >= 0; iSpot = masSpots[iSpot].iFrom)
	{
		masWay.InsertAt(&masSpots[iSpot].sCell, 0);
	}
	for (ui = uiStep; ui < psWalker->asWay.NumElements(); ui++)
	{
		masWay.Add(psWalker->asWay.Get(ui));
	}
	mpcWalkers->TakeDetour(psWalker, &masWay);
}

