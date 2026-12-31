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
#include <string.h>
#include "TableRows.h"
#include "CityPlaces.h"
#include "BaseLib/Atomic.h"
#include "BaseLib/NativeThread.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "FootPaths.h"
#include "ParkingPlaces.h"
#include "CityUnits.h"


#define TROUBLE_AROUND			2		//Game cells on every side of trouble that are kept off.
#define STRAIGHT_CLEAR	20		//WALK_UNITS to each side of a straight way that have to be clear, so that it cuts no corner.
#define STRAIGHT_STRETCH	16	//Half fine cells of a straight way that are looked at together where nothing's in the way: a game cell's length.
#define WALK_STEP_HEIGHT	2	//Fine cells.
#define SURFACE_VARIES		INT32_MIN
#define MEASURE_THREADS		8
#define ROOM_ROWS			4			//Of game cells, that one thread looks for room in at a time.
#define WAY_SIDES			(2 * CS_Max)	//Those of a game cell and then its corners, each between the side of the same number and the next.
#define WITHIN_COSTS		2				//What a step may add to how far it is to somewhere near: nothing or two more.
#define WITHIN_NONE			0			//Nothing that's asked is.
#define WITHIN_CELL_BITS	24
#define WITHIN_FAR_BITS		15


//A thread's share of what's measured at once.
struct SMeasureJob
{
	CFootPaths*						pcPaths;
	CArrayTemplate<SFootMeasure*>*	papsMeasures;
	size							uiFirst;		//Of those, and every uiEvery after it.
	size							uiEvery;
	CArrayTemplate<uint32>			auiReached;		//The game cells that it's come to, the nearest first.
};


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
	mauiSteps.Init();
	mauiWithin.Init();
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
	masMeasures.Init();
	mpsMeasured = NULL;
	muiMeasured = 0;
	mauiKept.Init();
	mauiStand.Init();
	mauiBays.Init();
	masLayers.Init();
	maiHigh.Init();
	mauiTrouble.Init();
	mauiMarked.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::Kill(void)
{
	size	ui;
	int32	i;
	int32	j;

	maiHigh.Kill();
	masLayers.Kill();
	mauiTrouble.Kill();
	mauiMarked.Kill();
	mauiBays.Kill();
	mauiStand.Kill();
	mauiKept.Kill();
	for (ui = 0; ui < masMeasures.NumElements(); ui++)
	{
		masMeasures.Get(ui)->auiFar.Kill();
	}
	masMeasures.Kill();
	for (i = 0; i < CITY_THREADS_MOST; i++)
	{
		for (j = 0; j < WAY_COSTS; j++)
		{
			masSearches[i].aauiFound[j].Kill();
		}
		masSearches[i].auiFrom.Kill();
		masSearches[i].auiSearch.Kill();
	}
	mauiWithin.Kill();
	mauiSteps.Kill();
	mauiWalkable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Pavements and alleys but for where there's no way past what stands there,
// crossings, and yards where nothing's in the way.  The layout and the grid
// outlive it.  pcThreads, if there are any, are only for making it.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::Make(CCityLayout* pcLayout, CCityGrid* pcGrid, CCityThreads* pcThreads)
{
	SLayoutCell*	psCell;
	size			uiCells;
	size			ui;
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
	mauiWithin.AddNum(FOOT_WITHINS);
	masMeasures.AddNum(FOOT_MEASURES);
	for (ui = 0; ui < FOOT_MEASURES; ui++)
	{
		masMeasures.Get(ui)->auiFar.Init();
	}
	ForgetMeasures();
	mauiKept.AddNum(uiCells);
	mauiKept.Zero();
	mauiStand.AddNum(uiCells);
	mauiTrouble.AddNum(uiCells);
	mauiTrouble.Zero();
	mauiMarked.AddNum(uiCells);
	mauiMarked.Zero();
	maiHigh.AddNum(uiCells);
	FindBays();
	for (y = 0; y < msSize.y; y++)
	{
		for (x = 0; x < msSize.x; x++)
		{
			psCell = pcLayout->GetCell(x, y);
			bWalkable = (((psCell->uiGround == CG_Pavement) || (psCell->uiGround == CG_Alley)) && HasSpot(x, y)) || ((psCell->uiMarks & LAYOUT_CROSSING) != 0);
			if (IsYard(x, y))
			{
				bWalkable = IsClear(x * PATTERN_SIZE + PATTERN_SIZE / 2, y * PATTERN_SIZE + PATTERN_SIZE / 2);
			}
			*mauiWalkable.Get(GetIndex(x, y)) = bWalkable ? 1 : 0;
		}
	}
	FindLayers();
	if (pcThreads != NULL)
	{
		pcThreads->Share(ShareRoom, this, (size)msSize.y, ROOM_ROWS);
	}
	else
	{
		ShareRoom(this, 0, (size)msSize.y);
	}
	masLayers.ReInit();
	FindSteps();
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
	ForgetWithin();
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
	sFrom = GetSpot(SInt32Vec2(x, y), sMiddle);
	sTo = GetSpot(SInt32Vec2(x + sOne.x + sOther.x, y + sOne.y + sOther.y), sMiddle);
	return IsStraight(GetWalkFine(sFrom), GetWalkFine(sTo));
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
	ForgetMeasures();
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
// Where vehicles drive and nobody's meant to walk: not a crossing, nor where two roads meet.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsRoad(int32 x, int32 y)
{
	SLayoutCell*	psCell;

	if (!mpcLayout->IsInside(x, y))
	{
		return false;
	}
	psCell = mpcLayout->GetCell(x, y);
	return ((psCell->uiGround == CG_Street) || (psCell->uiGround == CG_Arterial)) && ((psCell->uiMarks & LAYOUT_CROSSING) == 0) && ((psCell->uiMarks & (LAYOUT_ALONG_X | LAYOUT_ALONG_Y)) != (LAYOUT_ALONG_X | LAYOUT_ALONG_Y));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing's parked there.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::CanStandInRoad(SInt32Vec2 sFine) { return IsRoad(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) && HasRoom(sFine.x, sFine.y); }


//////////////////////////////////////////////////////////////////////////
//
// The yard of a prison and what else is round it.  Nobody walks there from the street but by its door, as in a building.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::CanStandInPrison(SInt32Vec2 sFine)
{
	SLayoutLot*	psLot;

	psLot = mpcLayout->GetLotAt(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT);
	return (psLot != NULL) && (psLot->eUse == LU_Prison) && (mpcGrid->GetLevels(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) <= mpcGrid->GetGroundLevel(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) + 1) && HasRoom(sFine.x, sFine.y);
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
// Whether the ground of two cells side by side is near enough in height to
// step from one to the other: a yard's may not be.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::CanStep(int32 iFromX, int32 iFromY, int32 iToX, int32 iToY)
{
	return abs(mpcGrid->GetGroundHeight(iFromX, iFromY) - mpcGrid->GetGroundHeight(iToX, iToY)) <= WALK_STEP_HEIGHT;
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
	SFootSearch*	psSearch;
	SInt32Vec2		sStep;
	SInt32Vec2		sCell;
	int32			iSide;

	if (!SearchWay(sFrom, sTo, uiShuns))
	{
		return false;
	}
	psSearch = GetSearch();
	pasDest->ReInit();
	sCell = sFrom;
	for (;;)
	{
		*pasDest->Add() = sCell;
		if ((sCell.x == sTo.x) && (sCell.y == sTo.y))
		{
			return true;
		}
		iSide = *psSearch->auiFrom.Get(GetIndex(sCell.x, sCell.y));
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
// Whether somebody who shuns as much as that keeps off a game cell.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsShunned(size uiCell, uint8 uiShuns) { return (uiShuns != 0) && ((*mauiMarked.Get(uiCell) != 0) || (*mauiTrouble.Get(uiCell) >= uiShuns)); }


//////////////////////////////////////////////////////////////////////////
//
// Leaves in auiFrom which side or corner each game cell of a shortest way goes on by.  False if there's none.
//
// It's searched for from the end, so that following where each cell was
// come from leads there.  How far a cell is from the end and how far it
// is at the least to the start, added, is never more than the way's
// length.  A step makes that more by as much as it's longer than it
// takes them nearer: so there are WAY_COSTS lots of cells to look at,
// those for now and those for when it's more.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::SearchWay(SInt32Vec2 sFrom, SInt32Vec2 sTo, uint8 uiShuns)
{
	SFootSearch*	psSearch;
	SInt32Vec2		sStep;
	uint32			uiFound;	//A cell, and the side or the corner of it that it was come to from.
	uint32			uiCell;
	uint32			uiStart;
	uint8			uiSteps;
	int32			iNow;
	int32			iEmpty;
	int32			iSide;
	int32			iFar;
	int32			iCost;
	int32			x;
	int32			y;

	if (!IsWalkable(sFrom.x, sFrom.y) || !IsWalkable(sTo.x, sTo.y))
	{
		return false;
	}

	//A cell is marked when it's looked at, not when it's found, as a shorter way to it may be found first.
	psSearch = GetSearch();
	psSearch->uiSearch++;
	uiStart = (uint32)GetIndex(sFrom.x, sFrom.y);
	uiFound = (uint32)GetIndex(sTo.x, sTo.y) * WAY_SIDES;
	iNow = 0;
	for (iEmpty = 0; iEmpty < WAY_COSTS; iEmpty++)
	{
		psSearch->aauiFound[iEmpty].ReInit();
	}
	psSearch->aauiFound[0].Push(&uiFound);
	for (;;)
	{
		for (iEmpty = 0; psSearch->aauiFound[iNow].IsEmpty(); iEmpty++)
		{
			if (iEmpty == WAY_COSTS)
			{
				return false;
			}
			iNow = (iNow + 1) % WAY_COSTS;
		}
		psSearch->aauiFound[iNow].Pop(&uiFound);
		uiCell = uiFound / WAY_SIDES;
		if (*psSearch->auiSearch.Get(uiCell) == psSearch->uiSearch)
		{
			continue;
		}
		*psSearch->auiSearch.Get(uiCell) = psSearch->uiSearch;
		*psSearch->auiFrom.Get(uiCell) = (uint8)(uiFound % WAY_SIDES);
		uiSteps = *mauiSteps.Get(uiCell);
		if (uiCell == uiStart)
		{
			return true;
		}

		x = (int32)(uiCell % msSize.x);
		y = (int32)(uiCell / msSize.x);
		iFar = GetLeastFar(sFrom.x - x, sFrom.y - y);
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
			iCost = GetLeastFar(sFrom.x - x - sStep.x, sFrom.y - y - sStep.y) - iFar + (IsShunned(uiCell, uiShuns) ? WAY_SHUNNED : 0);
			if (iSide >= CS_Max)
			{
				//Nobody goes by the side of what they shun either.
				if (IsShunned(GetIndex(x + sStep.x, y), uiShuns) || IsShunned(GetIndex(x, y + sStep.y), uiShuns))
				{
					continue;
				}
				uiFound = uiCell * WAY_SIDES + CS_Max + (iSide + 2) % CS_Max;
				iCost += WAY_CORNER;
			}
			else
			{
				uiFound = uiCell * WAY_SIDES + (iSide + 2) % CS_Max;
				iCost += WAY_SIDE;
			}
			psSearch->aauiFound[(iNow + iCost) % WAY_COSTS].Push(&uiFound);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one game cell can be walked to from another in no more than iMost steps, all of them to a side as Measure's are.
//
// It's the same search, but a step towards the start leaves how far it
// is as it was and any other makes it two more.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::SearchWithin(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iMost)
{
	SFootSearch*	psSearch;
	SInt32Vec2	sStep;
	uint32		uiCell;
	uint32		uiStart;
	uint8		uiSteps;
	int32		iNow;
	int32		iLeft;		//How many more steps the way may take than it would straight there, from those that are looked at now.
	int32		iEmpty;
	int32		iSide;
	int32		x;
	int32		y;
	bool		bTowards;

	if (!IsWalkable(sFrom.x, sFrom.y) || !IsWalkable(sTo.x, sTo.y))
	{
		return false;
	}

	psSearch = GetSearch();
	psSearch->uiSearch++;
	uiStart = (uint32)GetIndex(sFrom.x, sFrom.y);
	uiCell = (uint32)GetIndex(sTo.x, sTo.y);
	iNow = 0;
	iLeft = iMost - GetCellsApart(sFrom, sTo);
	for (iEmpty = 0; iEmpty < WITHIN_COSTS; iEmpty++)
	{
		psSearch->aauiFound[iEmpty].ReInit();
	}
	psSearch->aauiFound[0].Push(&uiCell);
	for (;;)
	{
		for (iEmpty = 0; psSearch->aauiFound[iNow].IsEmpty(); iEmpty++)
		{
			iLeft -= 2;
			if ((iEmpty == WITHIN_COSTS) || (iLeft < 0))
			{
				return false;
			}
			iNow = (iNow + 1) % WITHIN_COSTS;
		}
		psSearch->aauiFound[iNow].Pop(&uiCell);
		if (*psSearch->auiSearch.Get(uiCell) == psSearch->uiSearch)
		{
			continue;
		}
		*psSearch->auiSearch.Get(uiCell) = psSearch->uiSearch;
		uiSteps = *mauiSteps.Get(uiCell);
		if (uiCell == uiStart)
		{
			return true;
		}

		x = (int32)(uiCell % msSize.x);
		y = (int32)(uiCell / msSize.x);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			if (((uiSteps >> iSide) & 1) != 0)
			{
				uiCell = (uint32)GetIndex(x + sStep.x, y + sStep.y);
				if (*psSearch->auiSearch.Get(uiCell) != psSearch->uiSearch)
				{
					bTowards = abs(x + sStep.x - sFrom.x) + abs(y + sStep.y - sFrom.y) < abs(x - sFrom.x) + abs(y - sFrom.y);
					psSearch->aauiFound[(iNow + (bTowards ? 0 : 1)) % WITHIN_COSTS].Push(&uiCell);
				}
			}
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
// Nothing's known of how far anywhere is.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::ForgetMeasures(void)
{
	size	ui;

	for (ui = 0; ui < masMeasures.NumElements(); ui++)
	{
		masMeasures.Get(ui)->uiUsed = 0;
	}
	mpsMeasured = NULL;
	muiMeasured = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it isn't kept.
//
//////////////////////////////////////////////////////////////////////////
SFootMeasure* CFootPaths::FindMeasure(SInt32Vec2 sFrom)
{
	SFootMeasure*	psMeasure;
	size			ui;

	for (ui = 0; ui < FOOT_MEASURES; ui++)
	{
		psMeasure = masMeasures.Get(ui);
		if ((psMeasure->uiUsed != 0) && (psMeasure->sFrom.x == sFrom.x) && (psMeasure->sFrom.y == sFrom.y))
		{
			return psMeasure;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that hasn't been asked for the longest, to be filled from somewhere else.
//
//////////////////////////////////////////////////////////////////////////
SFootMeasure* CFootPaths::TakeMeasure(SInt32Vec2 sFrom)
{
	SFootMeasure*	psOldest;
	size			ui;

	psOldest = masMeasures.Get(0);
	for (ui = 1; ui < FOOT_MEASURES; ui++)
	{
		psOldest = (masMeasures.Get(ui)->uiUsed < psOldest->uiUsed) ? masMeasures.Get(ui) : psOldest;
	}
	if (psOldest->auiFar.NumElements() == 0)
	{
		psOldest->auiFar.AddNum((size)msSize.x * msSize.y);
	}
	psOldest->sFrom = sFrom;
	return psOldest;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is on foot from one game cell to every other, for GetMeasured.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::Measure(SInt32Vec2 sFrom)
{
	CArrayTemplate<SInt32Vec2>	asFrom;

	mpsMeasured = FindMeasure(sFrom);
	if (mpsMeasured == NULL)
	{
		asFrom.Init();
		asFrom.Add(&sFrom);
		Measure(&asFrom, 0);
		asFrom.Kill();
	}
	muiMeasured++;
	mpsMeasured->uiUsed = muiMeasured;
}


//////////////////////////////////////////////////////////////////////////
//
// The same from one of a list that's gone through in order: if it isn't known then it's measured with the next of them, on
// several threads.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::Measure(CArrayTemplate<SInt32Vec2>* pasFrom, size uiFrom)
{
	CArrayTemplate<SFootMeasure*>	apsNew;
	SFootMeasure*					psMeasure;
	size							uiPlaces;
	size							ui;

	muiMeasured++;
	mpsMeasured = FindMeasure(*pasFrom->Get(uiFrom));
	if (mpsMeasured == NULL)
	{
		apsNew.Init();
		uiPlaces = 0;
		for (ui = uiFrom; (ui < pasFrom->NumElements()) && (uiPlaces < FOOT_MEASURES); ui++)
		{
			psMeasure = FindMeasure(*pasFrom->Get(ui));
			if (psMeasure == NULL)
			{
				psMeasure = TakeMeasure(*pasFrom->Get(ui));
				psMeasure->uiUsed = 0;
				apsNew.Add(&psMeasure);
			}
			uiPlaces += (psMeasure->uiUsed != muiMeasured) ? 1 : 0;
			psMeasure->uiUsed = muiMeasured;		//So that it isn't taken for one of the others.
		}
		MeasureTogether(&apsNew);
		mpsMeasured = *apsNew.Get(0);
		apsNew.Kill();
	}
	mpsMeasured->uiUsed = muiMeasured;
}


//////////////////////////////////////////////////////////////////////////
//
// Each is by itself, and only reads what's known of the city.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::MeasureTogether(CArrayTemplate<SFootMeasure*>* papsMeasures)
{
	CWorkerThreadJobs	cJobs;
	SMeasureJob			asJobs[MEASURE_THREADS];
	size				uiJobs;
	size				ui;

	uiJobs = (size)Lesser(Lesser(NumHardwareThreads(), MEASURE_THREADS), (int32)papsMeasures->NumElements());
	for (ui = 0; ui < uiJobs; ui++)
	{
		asJobs[ui].pcPaths = this;
		asJobs[ui].papsMeasures = papsMeasures;
		asJobs[ui].uiFirst = ui;
		asJobs[ui].uiEvery = uiJobs;
		asJobs[ui].auiReached.Init();
		asJobs[ui].auiReached.AddNum((size)msSize.x * msSize.y);
	}
	if (uiJobs == 1)
	{
		RunMeasureJob(&asJobs[0]);
	}
	else
	{
		cJobs.Init((int)uiJobs);
		for (ui = 0; ui < uiJobs; ui++)
		{
			cJobs.Run(RunMeasureJob, &asJobs[ui]);
		}
		cJobs.Kill();
	}
	for (ui = 0; ui < uiJobs; ui++)
	{
		asJobs[ui].auiReached.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::RunMeasureJob(void* pvJob)
{
	SMeasureJob*	psJob;
	size			ui;

	psJob = (SMeasureJob*)pvJob;
	for (ui = psJob->uiFirst; ui < psJob->papsMeasures->NumElements(); ui += psJob->uiEvery)
	{
		psJob->pcPaths->FillMeasure(*psJob->papsMeasures->Get(ui), psJob->auiReached.GetData());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// puiReached has room for every game cell.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::FillMeasure(SFootMeasure* psMeasure, uint32* puiReached) const
{
	SInt32Vec2		sStep;
	const uint8*	puiSteps;
	uint16*			puiFar;
	int32			aiNext[CS_Max];
	uint32			uiCell;
	uint32			uiNext;
	int32			iSide;
	size			uiReached;
	size			ui;

	puiFar = psMeasure->auiFar.GetData();
	memset(puiFar, 0xff, psMeasure->auiFar.NumElements() * sizeof(uint16));	//FOOT_FAR_NONE.
	if (!mpcLayout->IsInside(psMeasure->sFrom.x, psMeasure->sFrom.y) || (mauiWalkable.GetData()[GetIndex(psMeasure->sFrom.x, psMeasure->sFrom.y)] == 0))
	{
		return;
	}

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		aiNext[iSide] = sStep.y * msSize.x + sStep.x;
	}
	puiSteps = mauiSteps.GetData();
	uiCell = (uint32)GetIndex(psMeasure->sFrom.x, psMeasure->sFrom.y);
	puiFar[uiCell] = 0;
	puiReached[0] = uiCell;
	uiReached = 1;
	for (ui = 0; ui < uiReached; ui++)
	{
		uiCell = puiReached[ui];
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			uiNext = (uint32)((int32)uiCell + aiNext[iSide]);
			if ((((puiSteps[uiCell] >> iSide) & 1) != 0) && (puiFar[uiNext] == FOOT_FAR_NONE))
			{
				puiFar[uiNext] = (uint16)(puiFar[uiCell] + 1);
				puiReached[uiReached] = uiNext;
				uiReached++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Game cells from where was last measured from.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFootPaths::GetMeasured(SInt32Vec2 sTo)
{
	return IsWalkable(sTo.x, sTo.y) ? *mpsMeasured->auiFar.Get(GetIndex(sTo.x, sTo.y)) : FOOT_FAR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the way there on foot is no longer than that: what's beside them can be a long way round, with a railway or a canal between.
// People ask it of the same places every minute that they're hungry, and it's always the same.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsWithin(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iCells)
{
	lsize*	puiWithin;
	uint64	uiAsked;
	uint64	uiWithin;

	if (GetCellsApart(sFrom, sTo) > iCells)
	{
		return false;
	}
	uiAsked = GetWithinAsked(sFrom, sTo, iCells);
	if ((uiAsked == WITHIN_NONE) || (sizeof(lsize) < sizeof(uint64)))		//What's kept is 64 bits, that have to be stored at once.
	{
		return SearchWithin(sFrom, sTo, iCells);
	}
	puiWithin = (lsize*)mauiWithin.Get(HashMix32((uint32)uiAsked + HashMix32((uint32)(uiAsked >> 32))) % FOOT_WITHINS);
	uiWithin = AtomicLoadSize(puiWithin);
	if ((uiWithin >> 1) != uiAsked)
	{
		uiWithin = (uiAsked << 1) | (SearchWithin(sFrom, sTo, iCells) ? 1 : 0);
		AtomicStoreSize(puiWithin, (lsize)uiWithin);	//Whole, as another thread may be reading it.
	}
	return (uiWithin & 1) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What was asked in one number, or WITHIN_NONE if it won't go into one.
//
//////////////////////////////////////////////////////////////////////////
uint64 CFootPaths::GetWithinAsked(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iCells) const
{
	size	uiFrom;
	size	uiTo;

	static_assert(2 * WITHIN_CELL_BITS + WITHIN_FAR_BITS + 1 <= 64, "And the answer goes with them.");
	if (!mpcLayout->IsInside(sFrom.x, sFrom.y) || !mpcLayout->IsInside(sTo.x, sTo.y) || (iCells + 1 >= (1 << WITHIN_FAR_BITS)))
	{
		return WITHIN_NONE;
	}
	uiFrom = GetIndex(sFrom.x, sFrom.y);
	uiTo = GetIndex(sTo.x, sTo.y);
	if (((uiFrom | uiTo) >> WITHIN_CELL_BITS) != 0)
	{
		return WITHIN_NONE;
	}
	return (((uint64)uiFrom << WITHIN_CELL_BITS | uiTo) << WITHIN_FAR_BITS) | (uint64)(iCells + 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::ForgetWithin(void) { mauiWithin.Zero(); }


//////////////////////////////////////////////////////////////////////////
//
// How high someone's feet are at a fine cell of the ground, in
// WALK_UNITS: on a pavement or a road.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootPaths::GetSurface(int32 iFineX, int32 iFineY)
{
	int32	iHigh;

	iHigh = FindHigh(iFineX >> PATTERN_SHIFT, iFineY >> PATTERN_SHIFT);
	return (iHigh != SURFACE_VARIES) ? iHigh : FindSurface(iFineX, iFineY);
}


//////////////////////////////////////////////////////////////////////////
//
// A whole game cell's, or SURFACE_VARIES, as it also is where nobody walks.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootPaths::FindHigh(int32 x, int32 y) { return (mpcLayout->IsInside(x, y) && (*mauiKept.Get(GetIndex(x, y)) != 0)) ? *maiHigh.Get(GetIndex(x, y)) : SURFACE_VARIES; }


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a layer of a pattern's fine cells is of that kind.
//
//////////////////////////////////////////////////////////////////////////
static bool HasKind(const SFinePattern* psPattern, uint16 uiKind, int32 z)
{
	int32	i;

	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		if (psPattern->auiKinds[GetFineIndex(i % PATTERN_SIZE, i / PATTERN_SIZE, z)] == uiKind)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::FindLayers(void)
{
	const SFinePattern*	psPattern;
	SSolidLayers*		psLayers;
	size				uiSolid;
	size				ui;
	int32				z;
	int32				i;

	masLayers.ReInit();
	masLayers.AddNum(mpcGrid->GetPatterns()->NumPatterns());
	for (ui = 0; ui < masLayers.NumElements(); ui++)
	{
		psPattern = mpcGrid->GetPatterns()->Get((uint16)ui);
		psLayers = masLayers.Get(ui);
		psLayers->uiAny = 0;
		psLayers->uiAll = 0;
		for (z = 0; z < PATTERN_SIZE; z++)
		{
			uiSolid = 0;
			for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
			{
				uiSolid += IsFineKindSolid(psPattern->auiKinds[GetFineIndex(i % PATTERN_SIZE, i / PATTERN_SIZE, z)]) ? 1 : 0;
			}
			uiSolid -= HasKind(psPattern, FK_DroppedKerb, z) ? 1 : 0;		//It slopes, so it's not as high all over.
			psLayers->uiAny |= (uint8)((uiSolid > 0) ? 1 << z : 0);
			psLayers->uiAll |= (uint8)((uiSolid == PATTERN_SIZE * PATTERN_SIZE) ? 1 << z : 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all of a game cell's as solid as the rest of it at a height, and
// if so whether that's solid.  False too where it takes more than a glance:
// on a slope or what leans, underground and among props.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsLayerEven(int32 x, int32 y, int32 iFineZ, bool* pbSolid)
{
	SSolidLayers*	psLayers;
	STurnedPattern	sPattern;
	int32			iUp;

	iUp = iFineZ - mpcGrid->GetBase(x, y);
	if (!mpcGrid->IsInside(x, y) || (mpcGrid->GetSlope(x, y) != SLOPE_FLAT) || (iUp < 0) || mpcGrid->HasProps(x, y))
	{
		return false;
	}
	sPattern = mpcGrid->GetPattern(x, y, iUp >> PATTERN_SHIFT);
	if (mpcGrid->GetPictureSlope(x, y, sPattern) != SLOPE_FLAT)
	{
		return false;
	}
	psLayers = masLayers.Get(sPattern.uiPattern);
	iUp &= PATTERN_SIZE - 1;
	*pbSolid = ((psLayers->uiAll >> iUp) & 1) != 0;
	return *pbSolid || (((psLayers->uiAny >> iUp) & 1) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing's solid in iHigh fine cells of a game cell from iFineZ up, as far as a glance goes.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsAir(int32 x, int32 y, int32 iFineZ, int32 iHigh)
{
	int32	z;
	bool	bSolid;

	for (z = iFineZ; z < iFineZ + iHigh; z++)
	{
		if (!IsLayerEven(x, y, z, &bSolid) || bSolid)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What's kept of each game cell of a row that people walk or vehicles drive
// on, before any do: how high it is, and where in it there's room for
// someone.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::FindRoom(int32 y)
{
	uint64	uiStand;
	int32	iHigh;
	int32	x;
	int32	i;
	bool	bSolid;

	static_assert(PATTERN_SIZE * PATTERN_SIZE <= 64, "There's a bit for each fine cell of a game cell.");
	for (x = 0; x < msSize.x; x++)
	{
		if (!IsWalkable(x, y) && !IsRoad(x, y))
		{
			continue;
		}
		iHigh = FindSurface(x * PATTERN_SIZE, y * PATTERN_SIZE);
		for (i = IsLayerEven(x, y, mpcGrid->GetGroundHeight(x, y) + 1, &bSolid) ? PATTERN_SIZE * PATTERN_SIZE : 1; (iHigh != SURFACE_VARIES) && (i < PATTERN_SIZE * PATTERN_SIZE); i++)
		{
			iHigh = (FindSurface(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE) == iHigh) ? iHigh : SURFACE_VARIES;
		}
		uiStand = 0;
		if (iHigh != SURFACE_VARIES)
		{
			uiStand = FindRoomOnLevel(x, y, iHigh);
		}
		else
		{
			for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
			{
				uiStand |= IsClear(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE) ? (uint64)1 << i : (uint64)0;
			}
		}
		*maiHigh.Get(GetIndex(x, y)) = iHigh;
		*mauiStand.Get(GetIndex(x, y)) = uiStand;
		*mauiKept.Get(GetIndex(x, y)) = 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What IsClear gives for each fine cell of a game cell that's as high all over.  Each column is only looked at once, although
// up to five places are beside it, and not at all where nothing stands.
//
//////////////////////////////////////////////////////////////////////////
uint64 CFootPaths::FindRoomOnLevel(int32 x, int32 y, int32 iHigh)
{
	bool	abSolid[(PATTERN_SIZE + 2) * (PATTERN_SIZE + 2)];	//With the columns beside the game cell.
	bool	abAny[3][3];										//Whether anything may be solid in it, and in those beside it.
	uint64	uiStand;
	int32	iFeet;
	int32	iAt;
	int32	iAcross;
	int32	i;
	int32	j;

	iFeet = (iHigh + WALK_UNITS / 2) / WALK_UNITS;
	for (i = 0; i < 9; i++)
	{
		abAny[i / 3][i % 3] = ((i & 1) != 0 || (i == 4)) && !IsAir(x + i % 3 - 1, y + i / 3 - 1, iFeet + 1, PERSON_HEIGHT - 1);	//Nobody's corners touch anything.
	}
	iAcross = PATTERN_SIZE + 2;
	for (j = 0; j < iAcross; j++)
	{
		for (i = 0; i < iAcross; i++)
		{
			abSolid[j * iAcross + i] = IsInBay(x * PATTERN_SIZE + i - 1, y * PATTERN_SIZE + j - 1) || (abAny[(j + PATTERN_SIZE - 1) / PATTERN_SIZE][(i + PATTERN_SIZE - 1) / PATTERN_SIZE] && mpcGrid->HasSolid(x * PATTERN_SIZE + i - 1, y * PATTERN_SIZE + j - 1, iFeet + 1, PERSON_HEIGHT - 1));
		}
	}
	uiStand = 0;
	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		iAt = (i / PATTERN_SIZE + 1) * iAcross + i % PATTERN_SIZE + 1;
		if (!abSolid[iAt] && !abSolid[iAt - 1] && !abSolid[iAt + 1] && !abSolid[iAt - iAcross] && !abSolid[iAt + iAcross])
		{
			uiStand |= (uint64)1 << i;
		}
	}
	return uiStand;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::ShareRoom(void* pvPaths, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CFootPaths*)pvPaths)->FindRoom((int32)ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's there now, and not what's known of it.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootPaths::FindSurface(int32 iFineX, int32 iFineY)
{
	int32	x;
	int32	y;
	int32	z;
	int32	iMask;
	int32	iRise;
	int32	iDown;
	uint16	uiKind;

	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	iMask = PATTERN_SIZE - 1;
	iDown = 0;
	z = mpcGrid->GetGroundHeight(x, y) + 1;
	iRise = GetGroundRise(mpcGrid->GetSlope(x, y), (uint8)((iFineX & iMask) * 2 + 1), (uint8)((iFineY & iMask) * 2 + 1));
	uiKind = mpcGrid->GetKind(iFineX, iFineY, z + GetWholeRise(iRise));
	z += IsFineKindSolid(uiKind) ? 1 : 0;
	if (uiKind == FK_DroppedKerb)
	{
		iDown = WALK_UNITS - mpcGrid->GetRamp(iFineX, iFineY, WALK_UNITS);
	}
	return z * WALK_UNITS + iRise * WALK_UNITS / GROUND_RISE_PARTS - iDown;
}


//////////////////////////////////////////////////////////////////////////
//
// Where scooters stand on the pavements.  They're walked round whether there's one there or not.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::FindBays(void)
{
	SParkingPlace*	psPlace;
	size			ui;

	mauiBays.AddNum((size)msSize.x * msSize.y);
	for (ui = 0; ui < mauiBays.NumElements(); ui++)
	{
		*mauiBays.Get(ui) = CS_Max;
	}
	for (ui = 0; ui < mpcGrid->GetParking()->NumElements(); ui++)
	{
		psPlace = mpcGrid->GetParking()->Get(ui);
		if (IsInScooterBay(mpcLayout, psPlace))
		{
			*mauiBays.Get(GetIndex(psPlace->uiX, psPlace->uiY)) = (uint8)GetSideAfter(psPlace->uiFacing);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsInBay(int32 iFineX, int32 iFineY)
{
	int32	x;
	int32	y;

	if (!mpcLayout->IsInside(iFineX >> PATTERN_SHIFT, iFineY >> PATTERN_SHIFT))
	{
		return false;
	}
	x = iFineX & (PATTERN_SIZE - 1);
	y = iFineY & (PATTERN_SIZE - 1);
	switch (*mauiBays.Get(GetIndex(iFineX >> PATTERN_SHIFT, iFineY >> PATTERN_SHIFT)))
	{
	case CS_North:	return y < SCOOTER_BAY_DEEP;
	case CS_East:	return x >= PATTERN_SIZE - SCOOTER_BAY_DEEP;
	case CS_South:	return y >= PATTERN_SIZE - SCOOTER_BAY_DEEP;
	case CS_West:	return x < SCOOTER_BAY_DEEP;
	default:		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone can stand there: nothing solid is where they'd be, nor
// at any side of it.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsClear(int32 iFineX, int32 iFineY)
{
	static const int32	aaiPlaces[][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	size				ui;
	int32				iFeet;

	iFeet = (FindSurface(iFineX, iFineY) + WALK_UNITS / 2) / WALK_UNITS;
	for (ui = 0; ui < NUM_ROWS(aaiPlaces); ui++)
	{
		//A kerb or a slope beside them is no higher than a step.
		if (IsInBay(iFineX + aaiPlaces[ui][0], iFineY + aaiPlaces[ui][1]) || mpcGrid->HasSolid(iFineX + aaiPlaces[ui][0], iFineY + aaiPlaces[ui][1], iFeet + 1, PERSON_HEIGHT - 1))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same as was found when the city was made, as nothing moves what's there.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::HasRoom(int32 iFineX, int32 iFineY)
{
	int32	x;
	int32	y;

	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	if (!mpcLayout->IsInside(x, y) || (*mauiKept.Get(GetIndex(x, y)) == 0))
	{
		return IsClear(iFineX, iFineY);
	}
	return ((*mauiStand.Get(GetIndex(x, y)) >> ((iFineY & (PATTERN_SIZE - 1)) * PATTERN_SIZE + (iFineX & (PATTERN_SIZE - 1)))) & 1) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's anywhere in a game cell for someone to be.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::HasSpot(int32 x, int32 y)
{
	int32		i;

	if (!mpcGrid->HasProps(x, y) && (*mauiBays.Get(GetIndex(x, y)) == CS_Max))
	{
		return true;
	}
	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		if (IsClear(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone passing through a game cell steps, in WALK_UNITS: the
// middle of the fine cell they keep to, or the nearest to it that nothing
// is in the way of.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CFootPaths::GetSpot(SInt32Vec2 sCell, SInt32Vec2 sKeep)
{
	SInt32Vec3	sSpot;
	SInt32Vec2	sBest;
	int32		iBest;
	int32		iFar;
	int32		x;
	int32		y;

	//Hardly anywhere is anything in the way.
	sBest = sKeep;
	iBest = HasRoom(sCell.x * PATTERN_SIZE + sKeep.x, sCell.y * PATTERN_SIZE + sKeep.y) ? 0 : INT32_MAX;
	for (y = 0; (iBest > 0) && (y < PATTERN_SIZE); y++)
	{
		for (x = 0; x < PATTERN_SIZE; x++)
		{
			iFar = (x - sKeep.x) * (x - sKeep.x) + (y - sKeep.y) * (y - sKeep.y);
			if ((iFar < iBest) && HasRoom(sCell.x * PATTERN_SIZE + x, sCell.y * PATTERN_SIZE + y))
			{
				sBest.Init(x, y);
				iBest = iFar;
			}
		}
	}
	x = sCell.x * PATTERN_SIZE + sBest.x;
	y = sCell.y * PATTERN_SIZE + sBest.y;
	sSpot.Init(x * WALK_UNITS + WALK_UNITS / 2, y * WALK_UNITS + WALK_UNITS / 2, GetSurface(x, y));
	return sSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for somebody at a fine cell of the streets.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::CanStand(SInt32Vec2 sFine) { return IsWalkable(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) && HasRoom(sFine.x, sFine.y); }


//////////////////////////////////////////////////////////////////////////
//
// How far a straight way has got after iStep of its iSteps, in WALK_UNITS from the city's corner.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetAlongStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iStep, int32 iSteps)
{
	return SInt32Vec2(sFrom.x * WALK_UNITS + WALK_UNITS / 2 + (sTo.x - sFrom.x) * WALK_UNITS * iStep / iSteps, sFrom.y * WALK_UNITS + WALK_UNITS / 2 + (sTo.y - sFrom.y) * WALK_UNITS * iStep / iSteps);
}


//////////////////////////////////////////////////////////////////////////
//
// The bits of mauiStand for the fine cells of a game cell from one to another, both of them within it.
//
//////////////////////////////////////////////////////////////////////////
static uint64 GetStandBits(int32 iLeft, int32 iNear, int32 iRight, int32 iFar)
{
	uint64	uiRow;
	uint64	uiBits;
	int32	y;

	uiRow = (((uint64)1 << (iRight - iLeft + 1)) - 1) << iLeft;
	uiBits = 0;
	for (y = iNear; y <= iFar; y++)
	{
		uiBits |= uiRow << (y * PATTERN_SIZE);
	}
	return uiBits;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room, and it's all iHigh, in every fine cell from one to another.  A game cell's are looked at together.  If it's
// false there may still be room on a straight way between them.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsOpen(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iHigh)
{
	uint64	uiBits;
	size	ui;
	int32	iLast;
	int32	x;
	int32	y;

	iLast = PATTERN_SIZE - 1;
	for (y = sFrom.y >> PATTERN_SHIFT; y <= (sTo.y >> PATTERN_SHIFT); y++)
	{
		for (x = sFrom.x >> PATTERN_SHIFT; x <= (sTo.x >> PATTERN_SHIFT); x++)
		{
			if (!IsWalkable(x, y))
			{
				return false;
			}
			ui = GetIndex(x, y);
			uiBits = GetStandBits(Greater(sFrom.x - x * PATTERN_SIZE, 0), Greater(sFrom.y - y * PATTERN_SIZE, 0), Lesser(sTo.x - x * PATTERN_SIZE, iLast), Lesser(sTo.y - y * PATTERN_SIZE, iLast));
			if ((*mauiKept.Get(ui) == 0) || (*maiHigh.Get(ui) != iHigh) || ((*mauiStand.Get(ui) & uiBits) != uiBits))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same of a stretch of a straight way, as wide as has to be clear, between two places on it in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsStretchOpen(SInt32Vec2 sOne, SInt32Vec2 sOther, bool bAcross, int32 iHigh)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		x;
	int32		y;

	x = bAcross ? 0 : STRAIGHT_CLEAR;
	y = bAcross ? STRAIGHT_CLEAR : 0;
	sFrom.Init((Lesser(sOne.x, sOther.x) - x) / WALK_UNITS, (Lesser(sOne.y, sOther.y) - y) / WALK_UNITS);
	sTo.Init((Greater(sOne.x, sOther.x) + x) / WALK_UNITS, (Greater(sOne.y, sOther.y) + y) / WALK_UNITS);
	return IsOpen(sFrom, sTo, iHigh);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone can walk straight from one fine cell to another, over ground that's as high all the way.  Only the stretches that
// aren't open are looked at a fine cell at a time.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	asLast[2];
	SInt32Vec2	sAt;
	SInt32Vec2	sFine;
	int32		iHigh;
	int32		iSteps;
	int32		iEnd;
	int32		iSide;
	int32		i;
	bool		bAcross;

	iHigh = GetSurface(sFrom.x, sFrom.y);
	asLast[0].Init(-1, -1);
	asLast[1].Init(-1, -1);
	bAcross = abs(sTo.x - sFrom.x) >= abs(sTo.y - sFrom.y);
	iSteps = GetLongerWay(sTo, sFrom) * 2;
	iEnd = 0;
	for (i = 1; i <= iSteps; i++)
	{
		if (i > iEnd)
		{
			iEnd = Lesser(i + STRAIGHT_STRETCH - 1, iSteps);
			if (IsStretchOpen(GetAlongStraight(sFrom, sTo, i, iSteps), GetAlongStraight(sFrom, sTo, iEnd, iSteps), bAcross, iHigh))
			{
				i = iEnd;
				continue;
			}
		}
		sAt = GetAlongStraight(sFrom, sTo, i, iSteps);
		for (iSide = -STRAIGHT_CLEAR; iSide <= STRAIGHT_CLEAR; iSide += 2 * STRAIGHT_CLEAR)
		{
			sFine.Init((sAt.x + (bAcross ? 0 : iSide)) / WALK_UNITS, (sAt.y + (bAcross ? iSide : 0)) / WALK_UNITS);
			if ((sFine.x == asLast[(iSide < 0) ? 0 : 1].x) && (sFine.y == asLast[(iSide < 0) ? 0 : 1].y))
			{
				continue;
			}
			if (!CanStand(sFine) || (GetSurface(sFine.x, sFine.y) != iHigh))
			{
				return false;
			}
			asLast[(iSide < 0) ? 0 : 1] = sFine;
		}
	}
	return true;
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

