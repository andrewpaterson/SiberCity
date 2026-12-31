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
#include "BaseLib/Atomic.h"
#include "BaseLib/NativeThread.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include <stdlib.h>
#include <string.h>
#include "CityPlaces.h"
#include "FootPaths.h"
#include "FootMeasures.h"
#include "CityUnits.h"


#define MEASURE_THREADS		8
#define WITHIN_COSTS		2				//What a step may add to how far it is to somewhere near: nothing or two more.
#define WITHIN_NONE			0			//Nothing that's asked is.
#define WITHIN_CELL_BITS	24
#define WITHIN_FAR_BITS		15


//A thread's share of what's measured at once.
struct SMeasureJob
{
	CFootMeasures*					pcMeasures;
	CArrayTemplate<SFootMeasure*>*	papsMeasures;
	size							uiFirst;		//Of those, and every uiEvery after it.
	size							uiEvery;
	CArrayTemplate<uint32>			auiReached;		//The game cells that it's come to, the nearest first.
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFootMeasures::Init(CFootPaths* pcPaths)
{
	mpcPaths = pcPaths;
	masMeasures.Init();
	mauiWithin.Init();
	mpsMeasured = NULL;
	muiMeasured = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFootMeasures::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masMeasures.NumElements(); ui++)
	{
		masMeasures.Get(ui)->auiFar.Kill();
	}
	mauiWithin.Kill();
	masMeasures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one game cell can be walked to from another in no more than iMost steps, all of them to a side as Measure's are.
//
// It's the same search, but a step towards the start leaves how far it
// is as it was and any other makes it two more.
//
//////////////////////////////////////////////////////////////////////////
bool CFootMeasures::SearchWithin(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iMost)
{
	SFootSearch*	psSearch;
	SInt32Vec2		sStep;
	uint32			uiCell;
	uint32			uiStart;
	const uint8*	puiSteps;
	uint8			uiSteps;
	int32			iWide;
	int32			iNow;
	int32			iLeft;		//How many more steps the way may take than it would straight there, from those that are looked at now.
	int32			iEmpty;
	int32			iSide;
	int32			x;
	int32			y;
	bool			bTowards;

	if (!mpcPaths->IsWalkable(sFrom.x, sFrom.y) || !mpcPaths->IsWalkable(sTo.x, sTo.y))
	{
		return false;
	}

	psSearch = mpcPaths->GetSearch();
	psSearch->uiSearch++;
	puiSteps = mpcPaths->GetSteps();
	iWide = mpcPaths->GetSize()->x;
	uiStart = (uint32)mpcPaths->GetIndex(sFrom.x, sFrom.y);
	uiCell = (uint32)mpcPaths->GetIndex(sTo.x, sTo.y);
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
		uiSteps = puiSteps[uiCell];
		if (uiCell == uiStart)
		{
			return true;
		}

		x = (int32)(uiCell % iWide);
		y = (int32)(uiCell / iWide);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			if (((uiSteps >> iSide) & 1) != 0)
			{
				uiCell = (uint32)mpcPaths->GetIndex(x + sStep.x, y + sStep.y);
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
// Nothing's known of how far anywhere is.
//
//////////////////////////////////////////////////////////////////////////
void CFootMeasures::Forget(void)
{
	size	ui;

	for (ui = 0; ui < masMeasures.NumElements(); ui++)
	{
		masMeasures.Get(ui)->uiUsed = 0;
	}
	mauiWithin.Zero();
	mpsMeasured = NULL;
	muiMeasured = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it isn't kept.
//
//////////////////////////////////////////////////////////////////////////
SFootMeasure* CFootMeasures::Find(SInt32Vec2 sFrom)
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
SFootMeasure* CFootMeasures::Take(SInt32Vec2 sFrom)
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
		psOldest->auiFar.AddNum((size)mpcPaths->GetSize()->x * mpcPaths->GetSize()->y);
	}
	psOldest->sFrom = sFrom;
	return psOldest;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is on foot from one game cell to every other, for GetMeasured.
//
//////////////////////////////////////////////////////////////////////////
void CFootMeasures::Measure(SInt32Vec2 sFrom)
{
	CArrayTemplate<SInt32Vec2>	asFrom;

	mpsMeasured = Find(sFrom);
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
void CFootMeasures::Measure(CArrayTemplate<SInt32Vec2>* pasFrom, size uiFrom)
{
	CArrayTemplate<SFootMeasure*>	apsNew;
	SFootMeasure*					psMeasure;
	size							uiPlaces;
	size							ui;

	muiMeasured++;
	mpsMeasured = Find(*pasFrom->Get(uiFrom));
	if (mpsMeasured == NULL)
	{
		apsNew.Init();
		uiPlaces = 0;
		for (ui = uiFrom; (ui < pasFrom->NumElements()) && (uiPlaces < FOOT_MEASURES); ui++)
		{
			psMeasure = Find(*pasFrom->Get(ui));
			if (psMeasure == NULL)
			{
				psMeasure = Take(*pasFrom->Get(ui));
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
void CFootMeasures::MeasureTogether(CArrayTemplate<SFootMeasure*>* papsMeasures)
{
	CWorkerThreadJobs	cJobs;
	SMeasureJob			asJobs[MEASURE_THREADS];
	size				uiJobs;
	size				ui;

	uiJobs = (size)Lesser(Lesser(NumHardwareThreads(), MEASURE_THREADS), (int32)papsMeasures->NumElements());
	for (ui = 0; ui < uiJobs; ui++)
	{
		asJobs[ui].pcMeasures = this;
		asJobs[ui].papsMeasures = papsMeasures;
		asJobs[ui].uiFirst = ui;
		asJobs[ui].uiEvery = uiJobs;
		asJobs[ui].auiReached.Init();
		asJobs[ui].auiReached.AddNum((size)mpcPaths->GetSize()->x * mpcPaths->GetSize()->y);
	}
	if (uiJobs == 1)
	{
		RunJob(&asJobs[0]);
	}
	else
	{
		cJobs.Init((int)uiJobs);
		for (ui = 0; ui < uiJobs; ui++)
		{
			cJobs.Run(RunJob, &asJobs[ui]);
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
void CFootMeasures::RunJob(void* pvJob)
{
	SMeasureJob*	psJob;
	size			ui;

	psJob = (SMeasureJob*)pvJob;
	for (ui = psJob->uiFirst; ui < psJob->papsMeasures->NumElements(); ui += psJob->uiEvery)
	{
		psJob->pcMeasures->Fill(*psJob->papsMeasures->Get(ui), psJob->auiReached.GetData());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// puiReached has room for every game cell.
//
//////////////////////////////////////////////////////////////////////////
void CFootMeasures::Fill(SFootMeasure* psMeasure, uint32* puiReached) const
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
	if (!mpcPaths->IsWalkable(psMeasure->sFrom.x, psMeasure->sFrom.y))
	{
		return;
	}

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		aiNext[iSide] = sStep.y * mpcPaths->GetSize()->x + sStep.x;
	}
	puiSteps = mpcPaths->GetSteps();
	uiCell = (uint32)mpcPaths->GetIndex(psMeasure->sFrom.x, psMeasure->sFrom.y);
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
uint16 CFootMeasures::GetMeasured(SInt32Vec2 sTo)
{
	return mpcPaths->IsWalkable(sTo.x, sTo.y) ? *mpsMeasured->auiFar.Get(mpcPaths->GetIndex(sTo.x, sTo.y)) : FOOT_FAR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the way there on foot is no longer than that: what's beside them can be a long way round, with a railway or a canal between.
// People ask it of the same places every minute that they're hungry, and it's always the same.
//
//////////////////////////////////////////////////////////////////////////
bool CFootMeasures::IsWithin(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iCells)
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
uint64 CFootMeasures::GetWithinAsked(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iCells) const
{
	size	uiFrom;
	size	uiTo;

	static_assert(2 * WITHIN_CELL_BITS + WITHIN_FAR_BITS + 1 <= 64, "And the answer goes with them.");
	if (!mpcPaths->GetLayout()->IsInside(sFrom.x, sFrom.y) || !mpcPaths->GetLayout()->IsInside(sTo.x, sTo.y) || (iCells + 1 >= (1 << WITHIN_FAR_BITS)))
	{
		return WITHIN_NONE;
	}
	uiFrom = mpcPaths->GetIndex(sFrom.x, sFrom.y);
	uiTo = mpcPaths->GetIndex(sTo.x, sTo.y);
	if (((uiFrom | uiTo) >> WITHIN_CELL_BITS) != 0)
	{
		return WITHIN_NONE;
	}
	return (((uint64)uiFrom << WITHIN_CELL_BITS | uiTo) << WITHIN_FAR_BITS) | (uint64)(iCells + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's measured yet.
//
//////////////////////////////////////////////////////////////////////////
void CFootMeasures::Make(void)
{
	size	ui;

	mauiWithin.AddNum(FOOT_WITHINS);
	masMeasures.AddNum(FOOT_MEASURES);
	for (ui = 0; ui < FOOT_MEASURES; ui++)
	{
		masMeasures.Get(ui)->auiFar.Init();
	}
	Forget();
}


