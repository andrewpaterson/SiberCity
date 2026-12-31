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
#include "CityRides.h"
#include "RideWays.h"


#define RIDE_CHANGE_FAR		44		//Game cells that they'd walk from one stop to another to change: over two main streets, if they're at a corner.
#define RIDE_NEAR_FAR		90		//And to a stop at all.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRideWays::Init(CCityRides* pcRides)
{
	mpcRides = pcRides;
	mpcStops = pcRides->GetStops();
	masWays.Init();
	masNear.Init();
	msSize.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRideWays::Kill(void)
{
	masNear.Kill();
	masWays.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The stops nearest each game cell, by how far they are on foot, and which of them people change between.
//
//////////////////////////////////////////////////////////////////////////
void CRideWays::AddNear(void)
{
	SRideNear	sNear;
	SRideWay	sWay;
	SRideStop*	psStop;
	SInt32Vec2	sFoot;
	SInt32Vec2	sCell;
	size		ui;
	size		uiStop;
	size		uiOther;
	uint16		uiFar;
	uint8		uiFoot;
	size		uiMeasured;
	CArrayTemplate<SInt32Vec2>	asFeet;		//Every stop's.

	asFeet.Init();
	for (uiStop = 0; uiStop < mpcStops->NumStops(); uiStop++)
	{
		for (uiFoot = 0; uiFoot < mpcStops->Get(uiStop)->uiFeet; uiFoot++)
		{
			asFeet.Add(&mpcStops->Get(uiStop)->asFeet[uiFoot]);
		}
	}
	uiMeasured = 0;
	sNear.uiStop = CITY_NONE;
	sNear.uiFar = RIDE_FAR_NONE;
	for (ui = 0; ui < (size)msSize.x * msSize.y * RIDE_NEAREST; ui++)
	{
		masNear.Add(&sNear);
	}
	sWay.uiTicks = RIDE_FAR_NONE;
	sWay.uiLine = RIDE_ON_FOOT;
	for (ui = 0; ui < mpcStops->NumStops() * mpcStops->NumStops(); ui++)
	{
		sWay.uiNext = (uint16)(ui % mpcStops->NumStops());
		masWays.Add(&sWay);
	}
	for (uiStop = 0; uiStop < mpcStops->NumStops(); uiStop++)
	{
		psStop = mpcStops->Get(uiStop);
		Get(uiStop, uiStop)->uiTicks = 0;
		for (uiFoot = 0; uiFoot < psStop->uiFeet; uiFoot++)
		{
			sFoot = psStop->asFeet[uiFoot];
			mpcRides->GetPaths()->GetMeasures()->Measure(&asFeet, uiMeasured);
			uiMeasured++;
			for (sCell.y = Greater(0, sFoot.y - RIDE_NEAR_FAR); sCell.y < Lesser(msSize.y, sFoot.y + RIDE_NEAR_FAR + 1); sCell.y++)
			{
				for (sCell.x = Greater(0, sFoot.x - RIDE_NEAR_FAR); sCell.x < Lesser(msSize.x, sFoot.x + RIDE_NEAR_FAR + 1); sCell.x++)
				{
					uiFar = mpcRides->GetPaths()->GetMeasures()->GetMeasured(sCell);
					if (uiFar <= RIDE_NEAR_FAR)
					{
						AddNearStop(sCell, (uint16)uiStop, uiFar);
					}
				}
			}
			for (uiOther = 0; uiOther < mpcStops->NumStops(); uiOther++)
			{
				uiFar = GetFarOnFoot(mpcStops->Get(uiOther));
				if ((uiFar <= RIDE_CHANGE_FAR) && (uiFar * WALK_CELL_TICKS < Get(uiStop, uiOther)->uiTicks))
				{
					Get(uiStop, uiOther)->uiTicks = (uint16)(uiFar * WALK_CELL_TICKS);
				}
			}
		}
	}
	asFeet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// To the nearer of its feet, from where the paths were measured from last.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRideWays::GetFarOnFoot(SRideStop* psStop)
{
	uint16	uiFar;
	uint8	uiFoot;

	uiFar = FOOT_FAR_NONE;
	for (uiFoot = 0; uiFoot < psStop->uiFeet; uiFoot++)
	{
		uiFar = Lesser(uiFar, mpcRides->GetPaths()->GetMeasures()->GetMeasured(psStop->asFeet[uiFoot]));
	}
	return uiFar;
}


//////////////////////////////////////////////////////////////////////////
//
// In its place among the nearest, if it's one, and once only however many feet it has.
//
//////////////////////////////////////////////////////////////////////////
void CRideWays::AddNearStop(SInt32Vec2 sCell, uint16 uiStop, uint16 uiFar)
{
	SRideNear*	psNear;
	int32		iWas;
	int32		i;

	psNear = GetNear(sCell);
	for (iWas = 0; (iWas < RIDE_NEAREST - 1) && (psNear[iWas].uiStop != uiStop); iWas++)
	{
	}
	if (uiFar >= psNear[iWas].uiFar)
	{
		return;
	}
	for (i = iWas; (i > 0) && (psNear[i - 1].uiFar > uiFar); i--)
	{
		psNear[i] = psNear[i - 1];
	}
	psNear[i].uiStop = uiStop;
	psNear[i].uiFar = uiFar;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SRideWay* CRideWays::Get(size uiFrom, size uiTo) { return masWays.Get(uiFrom * mpcStops->NumStops() + uiTo); }
SRideNear* CRideWays::GetNear(SInt32Vec2 sCell) { return masNear.Get(((size)sCell.y * msSize.x + sCell.x) * RIDE_NEAREST); }


//////////////////////////////////////////////////////////////////////////
//
// From each stop to every one that a line comes to after it.
//
//////////////////////////////////////////////////////////////////////////
void CRideWays::AddRides(void)
{
	SRideWay*	psWay;
	uint16		uiLine;
	uint16		uiFrom;
	uint16		uiTo;
	int32		iTicks;

	for (uiLine = 0; uiLine < mpcRides->NumLines(); uiLine++)
	{
		for (uiFrom = 0; uiFrom < mpcRides->NumCalls(uiLine); uiFrom++)
		{
			for (uiTo = (uint16)(uiFrom + 1); uiTo < mpcRides->NumCalls(uiLine); uiTo++)
			{
				psWay = Get(mpcRides->FindStop(uiLine, uiFrom), mpcRides->FindStop(uiLine, uiTo));
				iTicks = mpcRides->GetRideTicks(uiLine, uiFrom, uiTo);
				if (iTicks < psWay->uiTicks)
				{
					psWay->uiTicks = (uint16)iTicks;
					psWay->uiLine = uiLine;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By as many lines as it takes, if that's sooner: by way of each stop in turn (Floyd and Warshall's).
//
//////////////////////////////////////////////////////////////////////////
void CRideWays::FindWays(void)
{
	SRideWay*	psWay;
	SRideWay*	psFirst;
	SRideWay*	psSecond;
	size		uiStops;
	size		uiBy;
	size		uiFrom;
	size		uiTo;

	uiStops = mpcStops->NumStops();
	for (uiBy = 0; uiBy < uiStops; uiBy++)
	{
		for (uiFrom = 0; uiFrom < uiStops; uiFrom++)
		{
			psFirst = Get(uiFrom, uiBy);
			if ((psFirst->uiTicks == RIDE_FAR_NONE) || (uiFrom == uiBy))
			{
				continue;
			}
			psWay = Get(uiFrom, 0);
			psSecond = Get(uiBy, 0);
			for (uiTo = 0; uiTo < uiStops; uiTo++)
			{
				if ((int32)psFirst->uiTicks + psSecond[uiTo].uiTicks < psWay[uiTo].uiTicks)
				{
					psWay[uiTo].uiTicks = (uint16)(psFirst->uiTicks + psSecond[uiTo].uiTicks);
					psWay[uiTo].uiNext = psFirst->uiNext;
					psWay[uiTo].uiLine = psFirst->uiLine;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From one game cell of the streets to another, walking to a stop, waiting and all.  INT32_MAX if there's no way but on foot.
//
//////////////////////////////////////////////////////////////////////////
int32 CRideWays::GetTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	uint16	uiFrom;
	uint16	uiTo;

	return FindStops(sFrom, sTo, &uiFrom, &uiTo);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, and which stops it's between, which aren't written to if there's no way.
//
//////////////////////////////////////////////////////////////////////////
int32 CRideWays::FindStops(SInt32Vec2 sFrom, SInt32Vec2 sTo, uint16* puiFrom, uint16* puiTo)
{
	SRideNear*	psFrom;
	SRideNear*	psTo;
	SRideWay*	psWay;
	int32		iLeast;
	int32		iTicks;
	int32		i;
	int32		j;

	if ((mpcRides->GetLayout() == NULL) || !mpcRides->GetLayout()->IsInside(sFrom.x, sFrom.y) || !mpcRides->GetLayout()->IsInside(sTo.x, sTo.y))
	{
		return INT32_MAX;
	}
	iLeast = INT32_MAX;
	psFrom = GetNear(sFrom);
	psTo = GetNear(sTo);
	for (i = 0; (i < RIDE_NEAREST) && (psFrom[i].uiStop != CITY_NONE); i++)
	{
		for (j = 0; (j < RIDE_NEAREST) && (psTo[j].uiStop != CITY_NONE); j++)
		{
			psWay = Get(psFrom[i].uiStop, psTo[j].uiStop);
			iTicks = (psFrom[i].uiFar + psTo[j].uiFar) * WALK_CELL_TICKS + psWay->uiTicks;
			if ((psWay->uiTicks != RIDE_FAR_NONE) && (iTicks < iLeast))
			{
				iLeast = iTicks;
				*puiFrom = psFrom[i].uiStop;
				*puiTo = psTo[j].uiStop;
			}
		}
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// Once there are stops, in a city of so many game cells.
//
//////////////////////////////////////////////////////////////////////////
void CRideWays::Make(SInt32Vec2 sSize)
{
	msSize = sSize;
	AddNear();
	AddRides();
	FindWays();
}

