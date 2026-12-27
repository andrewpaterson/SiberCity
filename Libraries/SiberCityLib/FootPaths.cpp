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
#include "BaseLib/NativeThread.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "FootPaths.h"


#define TROUBLE_AROUND			2		//Game cells on every side of trouble that are kept off.
#define STRAIGHT_CLEAR	20		//WALK_UNITS to each side of a straight way that have to be clear, so that it cuts no corner.
#define WALK_STEP_HEIGHT	2	//Fine cells.
#define SURFACE_UNKNOWN		INT32_MIN
#define SURFACE_VARIES		(INT32_MIN + 1)
#define MEASURE_THREADS		8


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

	mpcLayout = NULL;
	mpcGrid = NULL;
	msSize.Init(0, 0);
	mauiWalkable.Init();
	mauiSteps.Init();
	mauiSearch.Init();
	masWithin.Init();
	mauiFrom.Init();
	for (i = 0; i < WAY_COSTS; i++)
	{
		aauiFound[i].Init();
	}
	muiSearch = 0;
	masMeasures.Init();
	mpsMeasured = NULL;
	muiMeasured = 0;
	mauiStand.Init();
	mauiKnown.Init();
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

	maiHigh.Kill();
	mauiTrouble.Kill();
	mauiMarked.Kill();
	mauiKnown.Kill();
	mauiStand.Kill();
	for (ui = 0; ui < masMeasures.NumElements(); ui++)
	{
		masMeasures.Get(ui)->auiFar.Kill();
	}
	masMeasures.Kill();
	for (i = 0; i < WAY_COSTS; i++)
	{
		aauiFound[i].Kill();
	}
	mauiFrom.Kill();
	masWithin.Kill();
	mauiSearch.Kill();
	mauiSteps.Kill();
	mauiWalkable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Pavements and alleys but for where there's no way past what stands there,
// crossings, and yards where nothing's in the way.  The layout and the grid
// outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::Make(CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	SLayoutCell*	psCell;
	size			uiCells;
	size			ui;
	int32			iUnknown;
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
	mauiSearch.AddNum(uiCells);
	mauiSearch.Zero();
	mauiFrom.AddNum(uiCells);
	masWithin.AddNum(FOOT_WITHINS);
	masMeasures.AddNum(FOOT_MEASURES);
	for (ui = 0; ui < FOOT_MEASURES; ui++)
	{
		masMeasures.Get(ui)->auiFar.Init();
	}
	ForgetMeasures();
	mauiStand.AddNum(uiCells);
	mauiKnown.AddNum(uiCells);
	mauiStand.Zero();
	mauiKnown.Zero();
	mauiTrouble.AddNum(uiCells);
	mauiTrouble.Zero();
	mauiMarked.AddNum(uiCells);
	mauiMarked.Zero();
	iUnknown = SURFACE_UNKNOWN;
	for (ui = 0; ui < uiCells; ui++)
	{
		maiHigh.Add(&iUnknown);
	}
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
	FindSteps();
}


//////////////////////////////////////////////////////////////////////////
//
// Which ways each game cell can be left by, so that Measure needn't work
// it out for everybody's home.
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
				if (IsWalkable(x + sStep.x, y + sStep.y) && CanStep(x, y, x + sStep.x, y + sStep.y))
				{
					uiSteps |= (uint8)(1 << iSide);
				}
			}
			*mauiSteps.Get(GetIndex(x, y)) = uiSteps;
		}
	}
	ForgetWithin();
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever can't be walked to from the most of the city isn't walkable at all, so that nobody lives, works or goes there: a yard
// that's shut in, or one so far over or under the street that there's no stepping out of it.  Returns how many game cells that is.
//
//////////////////////////////////////////////////////////////////////////
size CFootPaths::DropCutOff(void)
{
	uint32	uiBefore;	//The last search that was made before these, each of which marks a part of the city as its own.
	uint32	uiBest;
	size	uiMost;
	size	uiPart;
	size	uiDropped;
	size	ui;

	uiBefore = muiSearch;
	uiBest = 0;
	uiMost = 0;
	for (ui = 0; ui < mauiWalkable.NumElements(); ui++)
	{
		if ((*mauiWalkable.Get(ui) != 0) && (*mauiSearch.Get(ui) <= uiBefore))
		{
			uiPart = Reach(SInt32Vec2((int32)(ui % msSize.x), (int32)(ui / msSize.x)));
			if (uiPart > uiMost)
			{
				uiMost = uiPart;
				uiBest = muiSearch;
			}
		}
	}
	uiDropped = 0;
	for (ui = 0; ui < mauiWalkable.NumElements(); ui++)
	{
		if ((*mauiWalkable.Get(ui) != 0) && (*mauiSearch.Get(ui) != uiBest))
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
// False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::FindWay(CArrayTemplate<SInt32Vec2>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo, uint8 uiShuns)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sCell;

	if (!SearchWay(sFrom, sTo, uiShuns, INT32_MAX))
	{
		return false;
	}
	pasDest->ReInit();
	sCell = sFrom;
	for (;;)
	{
		*pasDest->Add() = sCell;
		if ((sCell.x == sTo.x) && (sCell.y == sTo.y))
		{
			return true;
		}
		sStep = GetSideStep((ECitySide)*mauiFrom.Get(GetIndex(sCell.x, sCell.y)));
		sCell.Init(sCell.x + sStep.x, sCell.y + sStep.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves in mauiFrom which side each game cell of a shortest way goes on by.  False if there's none, or if it would take more
// than iMost steps, a shunned cell counting as two more.
//
// It's searched for from the end, so that following where each cell was
// come from leads there.  How far a cell is from the end and how far it
// is straight to the start, added, is never more than the way's length;
// a step towards the start leaves that as it was and any other makes it
// two more, as one onto a cell that's shunned does whichever way it is:
// so there are WAY_COSTS lots of cells to look at, those for now and
// those for when it's two and four more.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::SearchWay(SInt32Vec2 sFrom, SInt32Vec2 sTo, uint8 uiShuns, int32 iMost)
{
	SInt32Vec2	sStep;
	uint32		uiFound;	//A cell, and the side of it that it was come to from.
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
	bool		bShunned;

	if (!IsWalkable(sFrom.x, sFrom.y) || !IsWalkable(sTo.x, sTo.y))
	{
		return false;
	}

	//A cell is marked when it's looked at, not when it's found, as a shorter way to it may be found first.
	muiSearch++;
	uiStart = (uint32)GetIndex(sFrom.x, sFrom.y);
	uiFound = (uint32)GetIndex(sTo.x, sTo.y) * CS_Max;
	iNow = 0;
	iLeft = iMost - GetCellsApart(sFrom, sTo);
	for (iEmpty = 0; iEmpty < WAY_COSTS; iEmpty++)
	{
		aauiFound[iEmpty].ReInit();
	}
	aauiFound[0].Push(&uiFound);
	for (;;)
	{
		for (iEmpty = 0; aauiFound[iNow].IsEmpty(); iEmpty++)
		{
			iLeft -= 2;
			if ((iEmpty == WAY_COSTS) || (iLeft < 0))
			{
				return false;
			}
			iNow = (iNow + 1) % WAY_COSTS;
		}
		aauiFound[iNow].Pop(&uiFound);
		uiCell = uiFound / CS_Max;
		if (*mauiSearch.Get(uiCell) == muiSearch)
		{
			continue;
		}
		*mauiSearch.Get(uiCell) = muiSearch;
		*mauiFrom.Get(uiCell) = (uint8)(uiFound % CS_Max);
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
				if (*mauiSearch.Get(uiCell) != muiSearch)
				{
					bTowards = abs(x + sStep.x - sFrom.x) + abs(y + sStep.y - sFrom.y) < abs(x - sFrom.x) + abs(y - sFrom.y);
					bShunned = (uiShuns != 0) && ((*mauiMarked.Get(uiCell) != 0) || (*mauiTrouble.Get(uiCell) >= uiShuns));
					uiFound = uiCell * CS_Max + (iSide + 2) % CS_Max;
					aauiFound[(iNow + (bTowards ? 0 : 1) + (bShunned ? 1 : 0)) % WAY_COSTS].Push(&uiFound);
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
	SInt32Vec2	sStep;
	size		uiReached;
	uint32		uiCell;
	uint8		uiSteps;
	int32		iSide;
	int32		x;
	int32		y;

	muiSearch++;
	aauiFound[0].ReInit();
	uiReached = 0;
	if (IsWalkable(sFrom.x, sFrom.y))
	{
		uiCell = (uint32)GetIndex(sFrom.x, sFrom.y);
		*mauiSearch.Get(uiCell) = muiSearch;
		aauiFound[0].Push(&uiCell);
	}
	while (!aauiFound[0].IsEmpty())
	{
		aauiFound[0].Pop(&uiCell);
		uiReached++;
		uiSteps = *mauiSteps.Get(uiCell);
		x = (int32)(uiCell % msSize.x);
		y = (int32)(uiCell / msSize.x);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			uiCell = (uint32)GetIndex(x + sStep.x, y + sStep.y);
			if ((((uiSteps >> iSide) & 1) != 0) && (*mauiSearch.Get(uiCell) != muiSearch))
			{
				*mauiSearch.Get(uiCell) = muiSearch;
				aauiFound[0].Push(&uiCell);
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
	return mpcLayout->IsInside(x, y) && (*mauiSearch.Get(GetIndex(x, y)) == muiSearch);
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
	SFootWithin*	psWithin;
	uint32			uiHash;

	if (GetCellsApart(sFrom, sTo) > iCells)
	{
		return false;
	}
	uiHash = HashMix32((uint32)(sFrom.y * msSize.x + sFrom.x) + HashMix32((uint32)(sTo.y * msSize.x + sTo.x) + HashMix32((uint32)iCells)));
	psWithin = masWithin.Get(uiHash % FOOT_WITHINS);
	if ((psWithin->iCells != iCells) || (psWithin->sFrom.x != sFrom.x) || (psWithin->sFrom.y != sFrom.y) || (psWithin->sTo.x != sTo.x) || (psWithin->sTo.y != sTo.y))
	{
		psWithin->sFrom = sFrom;
		psWithin->sTo = sTo;
		psWithin->iCells = iCells;
		psWithin->bWithin = SearchWay(sFrom, sTo, 0, iCells);
	}
	return psWithin->bWithin;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFootPaths::ForgetWithin(void)
{
	size	ui;

	for (ui = 0; ui < masWithin.NumElements(); ui++)
	{
		masWithin.Get(ui)->iCells = -1;
	}
}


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
// A whole game cell's, or SURFACE_VARIES.  Each is looked at once, the
// first time that it matters, as nothing moves the ground.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootPaths::FindHigh(int32 x, int32 y)
{
	int32*	piHigh;
	int32	i;

	if (!mpcLayout->IsInside(x, y))
	{
		return SURFACE_VARIES;
	}
	piHigh = maiHigh.Get(GetIndex(x, y));
	if (*piHigh == SURFACE_UNKNOWN)
	{
		*piHigh = FindSurface(x * PATTERN_SIZE, y * PATTERN_SIZE);
		for (i = 1; (*piHigh != SURFACE_VARIES) && (i < PATTERN_SIZE * PATTERN_SIZE); i++)
		{
			if (FindSurface(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE) != *piHigh)
			{
				*piHigh = SURFACE_VARIES;
			}
		}
	}
	return *piHigh;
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

	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	iMask = PATTERN_SIZE - 1;
	z = mpcGrid->GetGroundHeight(x, y) + 1;
	iRise = GetGroundRise(mpcGrid->GetSlope(x, y), (uint8)((iFineX & iMask) * 2 + 1), (uint8)((iFineY & iMask) * 2 + 1));
	z += IsFineKindSolid(mpcGrid->GetKind(iFineX, iFineY, z + GetWholeRise(iRise))) ? 1 : 0;
	return z * WALK_UNITS + iRise * WALK_UNITS / GROUND_RISE_PARTS;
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
		if (mpcGrid->HasSolid(iFineX + aaiPlaces[ui][0], iFineY + aaiPlaces[ui][1], iFeet + 1, PERSON_HEIGHT - 1))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, looked at once for each fine cell, the first time that it matters, as nothing moves what's there.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::HasRoom(int32 iFineX, int32 iFineY)
{
	size	uiCell;
	uint64	uiBit;
	int32	x;
	int32	y;

	static_assert(PATTERN_SIZE * PATTERN_SIZE <= 64, "There's a bit for each fine cell of a game cell.");
	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	if (!mpcLayout->IsInside(x, y))
	{
		return IsClear(iFineX, iFineY);
	}
	uiCell = GetIndex(x, y);
	uiBit = (uint64)1 << ((iFineY & (PATTERN_SIZE - 1)) * PATTERN_SIZE + (iFineX & (PATTERN_SIZE - 1)));
	if ((*mauiKnown.Get(uiCell) & uiBit) == 0)
	{
		*mauiStand.Get(uiCell) |= IsClear(iFineX, iFineY) ? uiBit : (uint64)0;
		*mauiKnown.Get(uiCell) |= uiBit;
	}
	return (*mauiStand.Get(uiCell) & uiBit) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's anywhere in a game cell for someone to be.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::HasSpot(int32 x, int32 y)
{
	int32		i;

	if (!mpcGrid->HasProps(x, y))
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
// Whether someone can walk straight from one fine cell to another, over ground that's as high all the way.
//
//////////////////////////////////////////////////////////////////////////
bool CFootPaths::IsStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	asLast[2];
	SInt32Vec2	sAt;
	SInt32Vec2	sFine;
	int32		iHigh;
	int32		iSteps;
	int32		iSide;
	int32		i;
	bool		bAcross;

	iHigh = GetSurface(sFrom.x, sFrom.y);
	asLast[0].Init(-1, -1);
	asLast[1].Init(-1, -1);
	bAcross = abs(sTo.x - sFrom.x) >= abs(sTo.y - sFrom.y);
	iSteps = GetLongerWay(sTo, sFrom) * 2;
	for (i = 1; i <= iSteps; i++)
	{
		sAt.Init(sFrom.x * WALK_UNITS + WALK_UNITS / 2 + (sTo.x - sFrom.x) * WALK_UNITS * i / iSteps, sFrom.y * WALK_UNITS + WALK_UNITS / 2 + (sTo.y - sFrom.y) * WALK_UNITS * i / iSteps);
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

