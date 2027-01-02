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
#include "FootPaths.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define TROUBLE_AROUND		2				//Game cells on every side of trouble that are kept off.
#define WAY_SIDES			(2 * CS_Max)	//Those of a game cell and then its corners, each between the side of the same number and the next.
#define WAY_ENDS			WAY_SIDES		//In place of one of those, where a way ends.
#define WAY_FOUND_SIDES		16				//What a game cell's multiplied by to have one of those with it.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::Init(void)
{
	int32	i;
	int32	j;

	mpcLayout = NULL;
	mpcGrid = NULL;
	msSize.Init(0, 0);
	mauiWalkable.Init();
	mauiKept.Init();
	mauiSteps.Init();
	for (i = 0; i < CITY_THREADS_MOST; i++)
	{
		masSearches[i].auiSearch.Init();
		masSearches[i].auiFrom.Init();
		for (j = 0; j < WAY_COSTS; j++)
		{
			masSearches[i].aauiFound[j].Init();
		}
		masSearches[i].uiSearch = 0;
	}
	mauiTrouble.Init();
	mauiMarked.Init();
	mcRoom.Init(this);
	mcMeasures.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::Kill(void)
{
	int32	i;
	int32	j;

	mcMeasures.Kill();
	mcRoom.Kill();
	mauiTrouble.Kill();
	mauiMarked.Kill();
	for (i = 0; i < CITY_THREADS_MOST; i++)
	{
		for (j = 0; j < WAY_COSTS; j++)
		{
			masSearches[i].aauiFound[j].Kill();
		}
		masSearches[i].auiFrom.Kill();
		masSearches[i].auiSearch.Kill();
	}
	mauiSteps.Kill();
	mauiKept.Kill();
	mauiWalkable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the streets are known for.  The rest is found again as it's asked for.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItems(pcFile, &mauiTrouble));
	return WriteFew(pcFile, &mauiMarked);
}
bool CFootPaths::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadAllItems(pcFile, &mauiTrouble));
	return ReadFew(pcFile, &mauiMarked);
}


//////////////////////////////////////////////////////////////////////////
//
// Pavements and alleys but for where there's no way past what stands there,
// crossings, and yards and the ground under the motorway where nothing's in the way.  The layout and the grid
// outlive it.  pcThreads, if there are any, are only for making it.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::Make(CCityLayout* pcLayout, CCityGrid* pcGrid, CCityThreads* pcThreads)
{
	SLayoutCell*	psCell;
	size			uiCells;
	int32			x;
	int32			y;
	bool			bWalkable;

	Kill();
	Init();
	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
	msSize.Init(pcLayout->GetWidth(), pcLayout->GetDepth());
	uiCells = (size)msSize.x * msSize.y;
	mauiWalkable.AddNum(uiCells);
	mauiSteps.AddNum(uiCells);
	mcMeasures.Make();
	mauiTrouble.AddNum(uiCells);
	mauiTrouble.Zero();
	mauiMarked.AddNum(uiCells);
	mauiMarked.Zero();
	mcRoom.Make();
	FindKept();
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			psCell = pcLayout->GetCell(x, y);
			bWalkable = (((psCell->uiGround == CG_Pavement) || (psCell->uiGround == CG_Alley)) && mcRoom.HasSpot(x, y)) || ((psCell->uiMarks & LAYOUT_CROSSING) != 0);
			if (IsYard(x, y) || IsUnderMotorway(x, y))
			{
				bWalkable = mcRoom.IsClear(x * PATTERN_SIZE + PATTERN_SIZE / 2, y * PATTERN_SIZE + PATTERN_SIZE / 2);
			}
			*mauiWalkable.Get(GetIndex(x, y)) = bWalkable ? 1 : 0;
		}
	}
	mcRoom.Fill(pcThreads);
	FindSteps();
}


//////////////////////////////////////////////////////////////////////////
//
// Which lots have a parking place on them.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::FindKept(void)
{
	SParkingPlace*	psPlace;
	SLayoutCell*	psCell;
	size			ui;

	mauiKept.AddNum(mpcLayout->GetLots()->NumElements());
	mauiKept.Zero();
	for (ui = 0; ui < mpcGrid->GetParking()->NumElements(); ui++)
	{
		psPlace = mpcGrid->GetParking()->Get(ui);
		psCell = mpcLayout->GetCell(psPlace->uiX, psPlace->uiY);
		if (psCell->uiLot != CITY_NONE)
		{
			*mauiKept.Get(psCell->uiLot) = 1;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To the game cell at a corner.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetCornerStep(int32 iCorner)
{
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;

	sOne = GetSideStep((ECitySide)iCorner);
	sOther = GetSideStep((ECitySide)((iCorner + 1) % CS_Max));
	return SInt32Vec2(sOne.x + sOther.x, sOne.y + sOther.y);
}


//////////////////////////////////////////////////////////////////////////
//
// How long a way over so many game cells is if nothing's between: as many corners as it can go by, and sides for the rest.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLeastFar(int32 x, int32 y)
{
	x = abs(x);
	y = abs(y);
	return (x + y) * WAY_SIDE - Lesser(x, y) * (2 * WAY_SIDE - WAY_CORNER);
}


//////////////////////////////////////////////////////////////////////////
//
// Which ways each game cell can be left by, so that Measure needn't work
// it out for everybody's home.  One that can't be walked on has none.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::FindSteps(void)
{
	SInt32Vec2	sStep;
	uint8		uiSteps;
	int32		iSide;
	int32		x;
	int32		y;

	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			uiSteps = 0;
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				if (IsWalkable(x, y) && IsWalkable(x + sStep.x, y + sStep.y) && CanStep(x, y, x + sStep.x, y + sStep.y))
				{
					uiSteps |= (uint8)(1 << iSide);
				}
			}
			*mauiSteps.Get(GetIndex(x, y)) = uiSteps;
		}
	}
	FindCorners();
	mcMeasures.Forget();
}


//////////////////////////////////////////////////////////////////////////
//
// Which corners each game cell can be left by.  It's the same from either end, so only the two to the south are looked at.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::FindCorners(void)
{
	SInt32Vec2	sStep;
	int32		iCorner;
	int32		x;
	int32		y;

	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			for (iCorner = CS_East; iCorner <= CS_South; iCorner++)
			{
				if (CanCutCorner(x, y, iCorner))
				{
					sStep = GetCornerStep(iCorner);
					*mauiSteps.Get(GetIndex(x, y)) |= (uint8)(1 << (CS_Max + iCorner));
					*mauiSteps.Get(GetIndex(x + sStep.x, y + sStep.y)) |= (uint8)(1 << (CS_Max + (iCorner + 2) % CS_Max));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone can go straight from a game cell to the one at its corner, which can be walked to round either side of it as well.
// A crossing's walked along a game cell at a time, so never over a corner.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::CanCutCorner(int32 x, int32 y, int32 iCorner)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	SInt32Vec2	sMiddle;
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	int32		iNext;

	iNext = (iCorner + 1) % CS_Max;
	if (((*mauiSteps.Get(GetIndex(x, y)) >> iCorner) & (*mauiSteps.Get(GetIndex(x, y)) >> iNext) & 1) == 0)
	{
		return false;
	}
	sOne = GetSideStep((ECitySide)iCorner);
	sOther = GetSideStep((ECitySide)iNext);
	if ((((*mauiSteps.Get(GetIndex(x + sOne.x, y + sOne.y)) >> iNext) & (*mauiSteps.Get(GetIndex(x + sOther.x, y + sOther.y)) >> iCorner) & 1) == 0) ||
		(((mpcLayout->GetCell(x, y)->uiMarks | mpcLayout->GetCell(x + sOne.x, y + sOne.y)->uiMarks | mpcLayout->GetCell(x + sOther.x, y + sOther.y)->uiMarks |
		mpcLayout->GetCell(x + sOne.x + sOther.x, y + sOne.y + sOther.y)->uiMarks) & LAYOUT_CROSSING) != 0))
	{
		return false;
	}
	sMiddle.Init(PATTERN_SIZE / 2, PATTERN_SIZE / 2);
	sFrom = mcRoom.GetSpot(SInt32Vec2(x, y), sMiddle);
	sTo = mcRoom.GetSpot(SInt32Vec2(x + sOne.x + sOther.x, y + sOne.y + sOther.y), sMiddle);
	return mcRoom.IsStraight(GetWalkFine(sFrom), GetWalkFine(sTo));
}


//////////////////////////////////////////////////////////////////////////
//
// Of whichever of the city's threads is asking.
//
//////////////////////////////////////////////////////////////////////////
SFootSearch* CFootPaths::GetSearch(void)
{
	SFootSearch*	psSearch;

	psSearch = &masSearches[GetCityThread()];
	if (psSearch->auiSearch.NumElements() == 0)
	{
		psSearch->auiSearch.AddNum(mauiWalkable.NumElements());
		psSearch->auiSearch.Zero();
		psSearch->auiFrom.AddNum(mauiWalkable.NumElements());
	}
	return psSearch;
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever can't be walked to from the most of the city isn't walkable at all, so that nobody lives, works or goes there: a yard
// that's shut in, or one so far over or under the street that there's no stepping out of it.  Returns how many game cells that is.
//
//////////////////////////////////////////////////////////////////////////
size CFootPaths::DropCutOff(void)
{
	SFootSearch*	psSearch;
	uint32			uiBefore;	//The last search that was made before these, each of which marks a part of the city as its own.
	uint32			uiBest;
	size			uiMost;
	size			uiPart;
	size			uiDropped;
	size			ui;

	psSearch = GetSearch();
	uiBefore = psSearch->uiSearch;
	uiBest = 0;
	uiMost = 0;
	for (ui = 0; ui < mauiWalkable.NumElements(); ui++)
	{
		if ((*mauiWalkable.Get(ui) != 0) && (*psSearch->auiSearch.Get(ui) <= uiBefore))
		{
			uiPart = Reach(SInt32Vec2((int32)(ui % msSize.x), (int32)(ui / msSize.x)));
			if (uiPart > uiMost)
			{
				uiMost = uiPart;
				uiBest = psSearch->uiSearch;
			}
		}
	}
	uiDropped = 0;
	for (ui = 0; ui < mauiWalkable.NumElements(); ui++)
	{
		if ((*mauiWalkable.Get(ui) != 0) && (*psSearch->auiSearch.Get(ui) != uiBest))
		{
			*mauiWalkable.Get(ui) = 0;
			uiDropped++;
		}
	}
	FindSteps();
	return uiDropped;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a game cell inside the city is in each of the arrays.
//
//////////////////////////////////////////////////////////////////////////
size CFootPaths::GetIndex(int32 x, int32 y) const { return (size)y * msSize.x + x; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsWalkable(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) && (*mauiWalkable.Get(GetIndex(x, y)) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The ground of a yard that the buildings round it share, or of a park: open to anybody and clear of the traffic.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsYard(int32 x, int32 y)
{
	SLayoutCell*	psCell;
	ELotUse			eUse;

	if (!mpcLayout->IsInside(x, y))
	{
		return false;
	}
	psCell = mpcLayout->GetCell(x, y);
	if (psCell->uiLot == CITY_NONE)
	{
		return false;
	}
	eUse = mpcLayout->GetLots()->Get(psCell->uiLot)->eUse;
	return (eUse == LU_Yard) || (eUse == LU_Park);
}


//////////////////////////////////////////////////////////////////////////
//
// The ground under the motorway, where no vehicles are kept: open to anybody too.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsUnderMotorway(int32 x, int32 y)
{
	SLayoutCell*	psCell;

	if (!mpcLayout->IsInside(x, y))
	{
		return false;
	}
	psCell = mpcLayout->GetCell(x, y);
	return (psCell->uiLot != CITY_NONE) && (mpcLayout->GetLots()->Get(psCell->uiLot)->eUse == LU_Undercroft) && (*mauiKept.Get(psCell->uiLot) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Which side of a game cell the steps or the trodden path of a bank go up to, and how far, or CS_Max if there's no such bank.
//
//////////////////////////////////////////////////////////////////////////
ECitySide CFootPaths::GetStepsUp(int32 x, int32 y, int32* piRise)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsStepBank(psProp->uiProp))
		{
			*piRise = GetStepBankRise(psProp->uiProp);
			return (ECitySide)GetPropTurn(psProp);
		}
	}
	*piRise = 0;
	return CS_Max;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of two cells side by side can be walked to from the other: the ground's near enough in height to step from one to the other, which a
// yard's may not be, or a bank has steps up there.  Those are only got on and off at their foot and their top.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::CanStep(int32 iFromX, int32 iFromY, int32 iToX, int32 iToY)
{
	SInt32Vec2	asCells[2];
	SInt32Vec2	sBeside;
	ECitySide	eUp;
	int32		iRise;
	int32		iApart;
	int32		i;

	asCells[0].Init(iFromX, iFromY);
	asCells[1].Init(iToX, iToY);
	iApart = mpcGrid->GetGroundHeight(iFromX, iFromY) - mpcGrid->GetGroundHeight(iToX, iToY);
	for (i = 0; i < 2; i++)
	{
		eUp = GetStepsUp(asCells[i].x, asCells[i].y, &iRise);
		if (eUp == CS_Max)
		{
			continue;
		}
		sBeside = GetBeside(asCells[i].x, asCells[i].y, eUp);
		if ((sBeside.x == asCells[1 - i].x) && (sBeside.y == asCells[1 - i].y))
		{
			iApart += (i == 0) ? iRise : -iRise;
			continue;
		}
		sBeside = GetBeside(asCells[i].x, asCells[i].y, GetOppositeSide(eUp));
		if ((sBeside.x != asCells[1 - i].x) || (sBeside.y != asCells[1 - i].y))
		{
			return false;
		}
	}
	return abs(iApart) <= WALK_STEP_HEIGHT;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells of a shortest way from one to another, both ends in it.
// Each is beside the one before: a way over a corner goes by one of the
// two that are beside both, and there's room to go straight past it.
// False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::FindWay(CArrayTemplate<SInt32Vec2>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo, uint8 uiShuns)
{
	SWayEnd		sFirst;
	SWayEnd		sLast;
	size		uiFrom;

	sFirst.sCell = sFrom;
	sFirst.iFar = 0;
	sLast.sCell = sTo;
	sLast.iFar = 0;
	if (!SearchWay(&sFirst, 1, &sLast, 1, uiShuns, &uiFrom))
	{
		return false;
	}
	FollowWay(pasDest, sFrom);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same from whichever of some to whichever of others is the least far with what's further at the two, as one search: which they are is puiFrom and puiTo.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::FindWayBetween(CArrayTemplate<SInt32Vec2>* pasDest, CArrayTemplate<SWayEnd>* pasFrom, CArrayTemplate<SWayEnd>* pasTo, size* puiFrom, size* puiTo)
{
	SInt32Vec2	sLast;
	SWayEnd*	psTo;
	size		ui;
	int32		iLeast;

	if (!SearchWay(pasFrom->GetData(), pasFrom->NumElements(), pasTo->GetData(), pasTo->NumElements(), 0, puiFrom))
	{
		return false;
	}
	sLast = FollowWay(pasDest, pasFrom->Get(*puiFrom)->sCell);
	iLeast = INT32_MAX;
	for (ui = 0; ui < pasTo->NumElements(); ui++)
	{
		psTo = pasTo->Get(ui);
		if ((psTo->sCell.x == sLast.x) && (psTo->sCell.y == sLast.y) && (psTo->iFar < iLeast))
		{
			iLeast = psTo->iFar;
			*puiTo = ui;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells of the way that was just searched for, from its beginning.  Returns the last.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CFootPaths::FollowWay(CArrayTemplate<SInt32Vec2>* pasDest, SInt32Vec2 sFrom)
{
	SFootSearch*	psSearch;
	SInt32Vec2		sStep;
	SInt32Vec2		sCell;
	int32			iSide;

	psSearch = GetSearch();
	pasDest->ReInit();
	sCell = sFrom;
	for (;;)
	{
		*pasDest->Add() = sCell;
		iSide = *psSearch->auiFrom.Get(GetIndex(sCell.x, sCell.y));
		if (iSide == WAY_ENDS)
		{
			return sCell;
		}
		if (iSide >= CS_Max)
		{
			iSide -= CS_Max;
			sStep = GetSideStep((ECitySide)iSide);
			sCell.Init(sCell.x + sStep.x, sCell.y + sStep.y);
			*pasDest->Add() = sCell;
			iSide = (iSide + 1) % CS_Max;
		}
		sStep = GetSideStep((ECitySide)iSide);
		sCell.Init(sCell.x + sStep.x, sCell.y + sStep.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How long the last way is that was found on this thread, in fine cells, with what's further at its ends, and with what's shunned on it counted as more.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootPaths::GetFoundFar(void) { return GetSearch()->iFar * PATTERN_SIZE / WAY_SIDE; }


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who shuns as much as that keeps off a game cell.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsShunned(size uiCell, uint8 uiShuns) { return (uiShuns != 0) && ((*mauiMarked.Get(uiCell) != 0) || (*mauiTrouble.Get(uiCell) >= uiShuns)); }


//////////////////////////////////////////////////////////////////////////
//
// What a way from a game cell to somewhere in a goal can't be shorter than, with what's further there.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetGoalFar(const SWayGoal* psGoal, int32 x, int32 y)
{
	return GetLeastFar(Greater(Greater(psGoal->sLeast.x - x, x - psGoal->sMost.x), 0), Greater(Greater(psGoal->sLeast.y - y, y - psGoal->sMost.y), 0)) + psGoal->iSpare;
}


//////////////////////////////////////////////////////////////////////////
//
// How much further it is from an end, in what WAY_SIDE is in.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetEndFar(const SWayEnd* psEnd) { return psEnd->iFar * WAY_SIDE / PATTERN_SIZE; }


//////////////////////////////////////////////////////////////////////////
//
// Those ends of a way that are to be looked at once a way's as long as iFar.  Returns how long it is when the next are, or INT32_MAX if there are no more.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootPaths::BeginEnds(const SWayEnd* psTo, size uiTos, const SWayGoal* psGoal, int32 iFar, CArrayTemplate<uint32>* pauiFound)
{
	uint32	uiFound;
	size	ui;
	int32	iEnd;
	int32	iNext;

	iNext = INT32_MAX;
	for (ui = 0; ui < uiTos; ui++)
	{
		if (!IsWalkable(psTo[ui].sCell.x, psTo[ui].sCell.y))
		{
			continue;
		}
		iEnd = GetGoalFar(psGoal, psTo[ui].sCell.x, psTo[ui].sCell.y) + GetEndFar(&psTo[ui]);
		if (iEnd == iFar)
		{
			uiFound = (uint32)GetIndex(psTo[ui].sCell.x, psTo[ui].sCell.y) * WAY_FOUND_SIDES + WAY_ENDS;
			pauiFound->Push(&uiFound);
		}
		iNext = ((iEnd > iFar) && (iEnd < iNext)) ? iEnd : iNext;
	}
	return iNext;
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves in auiFrom which side or corner each game cell of a shortest way goes on by, and which of psFrom it's from in puiFrom.  False if there's none.
//
// It's searched for from the end, so that following where each cell was
// come from leads there.  How far a cell is from the end and how far it
// is at the least to the start, added, is never more than the way's
// length.  A step makes that more by as much as it's longer than it
// takes them nearer: so there are WAY_COSTS lots of cells to look at,
// those for now and those for when it's more.  An end that it's further
// from is come to when a way's as long as that, and the first start
// that's come to isn't the least far if it's further from that than from
// another.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::SearchWay(const SWayEnd* psFrom, size uiFroms, const SWayEnd* psTo, size uiTos, uint8 uiShuns, size* puiFrom)
{
	SFootSearch*	psSearch;
	SWayGoal		sGoal;
	SInt32Vec2		sStep;
	uint32			uiFound;	//A cell, and the side or the corner of it that it was come to from.
	uint32			uiCell;
	uint8			uiSteps;
	size			ui;
	int32			iNow;
	int32			iEmpty;
	int32			iSide;
	int32			iFar;
	int32			iCost;
	int32			iNext;		//How long a way is when the next of its ends are looked at.
	int32			iBest;
	int32			x;
	int32			y;

	sGoal.iSpare = INT32_MAX;
	for (ui = 0; ui < uiFroms; ui++)
	{
		if (IsWalkable(psFrom[ui].sCell.x, psFrom[ui].sCell.y))
		{
			sGoal.sLeast = (sGoal.iSpare == INT32_MAX) ? psFrom[ui].sCell : SInt32Vec2(Lesser(sGoal.sLeast.x, psFrom[ui].sCell.x), Lesser(sGoal.sLeast.y, psFrom[ui].sCell.y));
			sGoal.sMost = (sGoal.iSpare == INT32_MAX) ? psFrom[ui].sCell : SInt32Vec2(Greater(sGoal.sMost.x, psFrom[ui].sCell.x), Greater(sGoal.sMost.y, psFrom[ui].sCell.y));
			sGoal.iSpare = Lesser(sGoal.iSpare, GetEndFar(&psFrom[ui]));
		}
	}
	iNext = (sGoal.iSpare != INT32_MAX) ? BeginEnds(psTo, uiTos, &sGoal, -1, NULL) : INT32_MAX;
	if (iNext == INT32_MAX)
	{
		return false;
	}

	//A cell is marked when it's looked at, not when it's found, as a shorter way to it may be found first.
	psSearch = GetSearch();
	psSearch->uiSearch++;
	psSearch->iFar = iNext;
	iBest = INT32_MAX;
	iNow = 0;
	for (iEmpty = 0; iEmpty < WAY_COSTS; iEmpty++)
	{
		psSearch->aauiFound[iEmpty].ReInit();
	}
	iNext = BeginEnds(psTo, uiTos, &sGoal, iNext, &psSearch->aauiFound[0]);
	for (;;)
	{
		for (iEmpty = 0; psSearch->aauiFound[iNow].IsEmpty(); iEmpty++)
		{
			if ((iEmpty == WAY_COSTS) && (iNext == INT32_MAX))
			{
				psSearch->iFar = iBest;
				return iBest != INT32_MAX;
			}
			psSearch->iFar = (iEmpty < WAY_COSTS) ? psSearch->iFar + 1 : iNext;
			iNow = (iNow + 1) % WAY_COSTS;
			if (psSearch->iFar == iNext)
			{
				iNext = BeginEnds(psTo, uiTos, &sGoal, iNext, &psSearch->aauiFound[iNow]);
			}
			if (psSearch->iFar >= iBest)
			{
				psSearch->iFar = iBest;
				return true;
			}
		}
		psSearch->aauiFound[iNow].Pop(&uiFound);
		uiCell = uiFound / WAY_FOUND_SIDES;
		if (*psSearch->auiSearch.Get(uiCell) == psSearch->uiSearch)
		{
			continue;
		}
		*psSearch->auiSearch.Get(uiCell) = psSearch->uiSearch;
		*psSearch->auiFrom.Get(uiCell) = (uint8)(uiFound % WAY_FOUND_SIDES);
		uiSteps = *mauiSteps.Get(uiCell);
		x = (int32)(uiCell % msSize.x);
		y = (int32)(uiCell / msSize.x);
		iFar = GetGoalFar(&sGoal, x, y);
		if (iFar == sGoal.iSpare)
		{
			for (ui = 0; ui < uiFroms; ui++)
			{
				if ((psFrom[ui].sCell.x == x) && (psFrom[ui].sCell.y == y) && (psSearch->iFar - sGoal.iSpare + GetEndFar(&psFrom[ui]) < iBest))
				{
					iBest = psSearch->iFar - sGoal.iSpare + GetEndFar(&psFrom[ui]);
					*puiFrom = ui;
				}
			}
			if (psSearch->iFar >= iBest)
			{
				return true;
			}
		}

		for (iSide = 0; iSide < WAY_SIDES; iSide++)
		{
			if (((uiSteps >> iSide) & 1) == 0)
			{
				continue;
			}
			sStep = (iSide < CS_Max) ? GetSideStep((ECitySide)iSide) : GetCornerStep(iSide - CS_Max);
			uiCell = (uint32)GetIndex(x + sStep.x, y + sStep.y);
			if (*psSearch->auiSearch.Get(uiCell) == psSearch->uiSearch)
			{
				continue;
			}
			iCost = GetGoalFar(&sGoal, x + sStep.x, y + sStep.y) - iFar + (IsShunned(uiCell, uiShuns) ? WAY_SHUNNED : 0);
			if (iSide >= CS_Max)
			{
				//Nobody goes by the side of what they shun either.
				if (IsShunned(GetIndex(x + sStep.x, y), uiShuns) || IsShunned(GetIndex(x, y + sStep.y), uiShuns))
				{
					continue;
				}
				uiFound = uiCell * WAY_FOUND_SIDES + CS_Max + (iSide + 2) % CS_Max;
				iCost += WAY_CORNER;
			}
			else
			{
				uiFound = uiCell * WAY_FOUND_SIDES + (iSide + 2) % CS_Max;
				iCost += WAY_SIDE;
			}
			psSearch->aauiFound[(iNow + iCost) % WAY_COSTS].Push(&uiFound);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a game cell's known for, of 255.  A way for somebody who shuns as much as that goes round it, if that's no more than two
// steps longer for each that it keeps off.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::SetTrouble(int32 x, int32 y, uint8 uiTrouble) { *mauiTrouble.Get(GetIndex(x, y)) = uiTrouble; }


//////////////////////////////////////////////////////////////////////////
//
// There's trouble there now, or it's over: whoever shuns anything keeps off it and the game cells around it.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::MarkTrouble(SInt32Vec2 sCell, bool bMark)
{
	uint8*	puiMarked;
	int32	x;
	int32	y;

	for (y = Greater(sCell.y - TROUBLE_AROUND, 0); y <= Lesser(sCell.y + TROUBLE_AROUND, msSize.y - 1); y++)
	{
		for (x = Greater(sCell.x - TROUBLE_AROUND, 0); x <= Lesser(sCell.x + TROUBLE_AROUND, msSize.x - 1); x++)
		{
			puiMarked = mauiMarked.Get(GetIndex(x, y));
			*puiMarked = (uint8)(*puiMarked + (bMark ? 1 : -1));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::UnmarkTroubles(void) { mauiMarked.Zero(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's trouble by a game cell.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsMarked(SInt32Vec2 sCell)
{
	return mpcLayout->IsInside(sCell.x, sCell.y) && (*mauiMarked.Get(GetIndex(sCell.x, sCell.y)) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's no building between two game cells.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsInSight(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	sCell;
	int32		iSteps;
	int32		i;

	iSteps = GetLongerWay(sTo, sFrom);
	for (i = 1; i < iSteps; i++)
	{
		sCell.Init(sFrom.x + (sTo.x - sFrom.x) * i / iSteps, sFrom.y + (sTo.y - sFrom.y) * i / iSteps);
		if ((mpcLayout->GetCell(sCell.x, sCell.y)->uiLot != CITY_NONE) && !IsWalkable(sCell.x, sCell.y))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Marks every game cell that can be walked to from one, until the next way is looked for.  Returns how many there are.
//
//////////////////////////////////////////////////////////////////////////
size CFootPaths::Reach(SInt32Vec2 sFrom)
{
	SFootSearch*	psSearch;
	SInt32Vec2	sStep;
	size		uiReached;
	uint32		uiCell;
	uint8		uiSteps;
	int32		iSide;
	int32		x;
	int32		y;

	psSearch = GetSearch();
	psSearch->uiSearch++;
	psSearch->aauiFound[0].ReInit();
	uiReached = 0;
	if (IsWalkable(sFrom.x, sFrom.y))
	{
		uiCell = (uint32)GetIndex(sFrom.x, sFrom.y);
		*psSearch->auiSearch.Get(uiCell) = psSearch->uiSearch;
		psSearch->aauiFound[0].Push(&uiCell);
	}
	while (!psSearch->aauiFound[0].IsEmpty())
	{
		psSearch->aauiFound[0].Pop(&uiCell);
		uiReached++;
		uiSteps = *mauiSteps.Get(uiCell);
		x = (int32)(uiCell % msSize.x);
		y = (int32)(uiCell / msSize.x);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			uiCell = (uint32)GetIndex(x + sStep.x, y + sStep.y);
			if ((((uiSteps >> iSide) & 1) != 0) && (*psSearch->auiSearch.Get(uiCell) != psSearch->uiSearch))
			{
				*psSearch->auiSearch.Get(uiCell) = psSearch->uiSearch;
				psSearch->aauiFound[0].Push(&uiCell);
			}
		}
	}
	return uiReached;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsReached(int32 x, int32 y)
{
	SFootSearch*	psSearch;

	psSearch = GetSearch();
	return mpcLayout->IsInside(x, y) && (*psSearch->auiSearch.Get(GetIndex(x, y)) == psSearch->uiSearch);
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of a fine cell in WALK_UNITS, as high as iHigh is in them.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetFineMiddle(SInt32Vec2 sFine, int32 iHigh) { return SInt32Vec3(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, iHigh); }


//////////////////////////////////////////////////////////////////////////
//
// The fine cell and the game cell that a place in WALK_UNITS is in, and the place without how high it is.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetWalkFine(SInt32Vec3 sPlace) { return SInt32Vec2(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS); }
SInt32Vec2 GetWalkCell(SInt32Vec3 sPlace) { return SInt32Vec2(sPlace.x / (WALK_UNITS * PATTERN_SIZE), sPlace.y / (WALK_UNITS * PATTERN_SIZE)); }
SInt32Vec2 GetFlat(SInt32Vec3 sPlace) { return SInt32Vec2(sPlace.x, sPlace.y); }


//////////////////////////////////////////////////////////////////////////
//
// The bigger of how far apart they are along x and along y.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLongerWay(SInt32Vec2 sOne, SInt32Vec2 sOther) { return Greater(abs(sOne.x - sOther.x), abs(sOne.y - sOther.y)); }


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.  A cell's steps are a bit for each ECitySide that can be stepped to, and then for each corner.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2* CFootPaths::GetSize(void) { return &msSize; }
const uint8* CFootPaths::GetSteps(void) { return mauiSteps.GetData(); }


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCityLayout* CFootPaths::GetLayout(void) { return mpcLayout; }
CCityGrid* CFootPaths::GetGrid(void) { return mpcGrid; }


//////////////////////////////////////////////////////////////////////////
//
// Its parts.
//
//////////////////////////////////////////////////////////////////////////
CFootRoom* CFootPaths::GetRoom(void) { return &mcRoom; }
CFootMeasures* CFootPaths::GetMeasures(void) { return &mcMeasures; }


