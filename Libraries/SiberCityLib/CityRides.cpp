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
#include "CityMaker.h"
#include "CityRides.h"


#define RIDE_BUS_CELL_TICKS	10		//How long a bus takes for each game cell, with its stops and the lights.
#define RIDE_BUS_WAIT		450		//Ticks that people wait for one, on the whole.
#define RIDE_BUS_HOLDS		40		//People.
#define RIDE_CHANGE_FAR		40		//Game cells that they'd walk from one stop to another to change.
#define RIDE_NEAR_FAR		90		//And to a stop at all.
#define RIDE_WAIT_FAR		3		//Game cells from a stop's own that they stand in while they wait.
#define RIDE_WAIT_CELLS		8


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::Init(void)
{
	mpcTraffic = NULL;
	msSize.Init(0, 0);
	masStops.Init();
	masCells.Init();
	masWays.Init();
	masNear.Init();
	mauiAboard.Init();
	msFrom.Init(-1, -1);
	maiTicks.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::Kill(void)
{
	maiTicks.Kill();
	mauiAboard.Kill();
	masNear.Kill();
	masWays.Kill();
	masCells.Kill();
	masStops.Kill();
	mpcTraffic = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The city and its traffic outlive it.  Where there are no buses it knows of no way to anywhere.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::Make(CCityMaker* pcCity, CFootPaths* pcPaths, CCityTraffic* pcTraffic)
{
	size	ui;
	uint8	uiNone;
	int32	iNone;

	Kill();
	Init();
	if (pcTraffic->GetRounds()->NumLines() == 0)
	{
		return;
	}
	mpcTraffic = pcTraffic;
	msSize.Init(pcCity->mcLayout.GetWidth(), pcCity->mcLayout.GetDepth());
	uiNone = 0;
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		mauiAboard.Add(&uiNone);
	}
	AddStops(pcCity, pcPaths);
	iNone = 0;
	for (ui = 0; ui < masStops.NumElements(); ui++)
	{
		maiTicks.Add(&iNone);
	}
	AddNear(pcPaths);
	AddRides();
	FindWays();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddStops(CCityMaker* pcCity, CFootPaths* pcPaths)
{
	SCityBusStop*	psBusStop;
	SRideStop*		psStop;
	size			ui;

	for (ui = 0; ui < pcCity->mcBuses.NumStops(); ui++)
	{
		psBusStop = pcCity->mcBuses.GetStop(ui);
		psStop = masStops.Add();
		psStop->sCell.Init(psBusStop->uiX, psBusStop->uiY);
		psStop->uiFacing = (uint8)((psBusStop->uiSide + 1) & 3);
		AddWaitingCells(psStop, &pcCity->mcLayout, pcPaths);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the pavement, and not the one by the doors if there are others.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddWaitingCells(SRideStop* psStop, CCityLayout* pcLayout, CFootPaths* pcPaths)
{
	SInt32Vec2	sCell;
	int32		iFar;
	int32		iX;
	int32		iY;

	psStop->uiFirst = (uint16)masCells.NumElements();
	psStop->uiCells = 0;
	for (iFar = 1; iFar <= RIDE_WAIT_FAR; iFar++)
	{
		for (iY = -iFar; iY <= iFar; iY++)
		{
			iX = iFar - abs(iY);
			for (;;)
			{
				sCell.Init(psStop->sCell.x + iX, psStop->sCell.y + iY);
				if ((psStop->uiCells < RIDE_WAIT_CELLS) && pcPaths->IsWalkable(sCell.x, sCell.y) && (pcLayout->GetGround(sCell.x, sCell.y) == CG_Pavement))
				{
					masCells.Add(&sCell);
					psStop->uiCells++;
				}
				if (iX <= 0)
				{
					break;
				}
				iX = -iX;
			}
		}
	}
	if (psStop->uiCells == 0)
	{
		masCells.Add(&psStop->sCell);
		psStop->uiCells = 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The stops nearest each game cell, by how far they are on foot, and which of them people change between.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddNear(CFootPaths* pcPaths)
{
	SRideNear	sNear;
	SRideWay	sWay;
	SInt32Vec2	sCell;
	size		ui;
	size		uiStop;
	size		uiOther;
	uint16		uiFar;

	sNear.uiStop = CITY_NONE;
	sNear.uiFar = RIDE_FAR_NONE;
	for (ui = 0; ui < (size)msSize.x * msSize.y * RIDE_NEAREST; ui++)
	{
		masNear.Add(&sNear);
	}
	for (uiStop = 0; uiStop < masStops.NumElements(); uiStop++)
	{
		pcPaths->Measure(masStops.Get(uiStop)->sCell);
		for (sCell.y = Greater(0, masStops.Get(uiStop)->sCell.y - RIDE_NEAR_FAR); sCell.y < Lesser(msSize.y, masStops.Get(uiStop)->sCell.y + RIDE_NEAR_FAR + 1); sCell.y++)
		{
			for (sCell.x = Greater(0, masStops.Get(uiStop)->sCell.x - RIDE_NEAR_FAR); sCell.x < Lesser(msSize.x, masStops.Get(uiStop)->sCell.x + RIDE_NEAR_FAR + 1); sCell.x++)
			{
				uiFar = pcPaths->GetMeasured(sCell);
				if (uiFar <= RIDE_NEAR_FAR)
				{
					AddNearStop(sCell, (uint16)uiStop, uiFar);
				}
			}
		}
		for (uiOther = 0; uiOther < masStops.NumElements(); uiOther++)
		{
			uiFar = pcPaths->GetMeasured(masStops.Get(uiOther)->sCell);
			sWay.uiTicks = (uint16)((uiOther == uiStop) ? 0 : ((uiFar <= RIDE_CHANGE_FAR) ? uiFar * WALK_CELL_TICKS : RIDE_FAR_NONE));
			sWay.uiNext = (uint16)uiOther;
			sWay.uiLine = RIDE_ON_FOOT;
			masWays.Add(&sWay);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In its place among the nearest, if it's one.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddNearStop(SInt32Vec2 sCell, uint16 uiStop, uint16 uiFar)
{
	SRideNear*	psNear;
	int32		i;

	psNear = GetNear(sCell);
	if (uiFar >= psNear[RIDE_NEAREST - 1].uiFar)
	{
		return;
	}
	for (i = RIDE_NEAREST - 1; (i > 0) && (psNear[i - 1].uiFar > uiFar); i--)
	{
		psNear[i] = psNear[i - 1];
	}
	psNear[i].uiStop = uiStop;
	psNear[i].uiFar = uiFar;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCityRides::NumStops(void) const { return masStops.NumElements(); }
SRideStop* CCityRides::GetStop(size uiStop) { return masStops.Get(uiStop); }
SInt32Vec2 CCityRides::GetWaitingCell(size uiStop, uint32 uiWho) { return *masCells.Get(masStops.Get(uiStop)->uiFirst + uiWho % masStops.Get(uiStop)->uiCells); }
SRideWay* CCityRides::GetWay(size uiFrom, size uiTo) { return masWays.Get(uiFrom * masStops.NumElements() + uiTo); }
SRideNear* CCityRides::GetNear(SInt32Vec2 sCell) { return masNear.Get(((size)sCell.y * msSize.x + sCell.x) * RIDE_NEAREST); }


//////////////////////////////////////////////////////////////////////////
//
// From each stop to every one that a line comes to after it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddRides(void)
{
	CBusRounds*	pcRounds;
	SRideWay*	psWay;
	uint16		uiLine;
	uint16		uiFrom;
	uint16		uiTo;
	int32		iTicks;

	pcRounds = mpcTraffic->GetRounds();
	for (uiLine = 0; uiLine < pcRounds->NumLines(); uiLine++)
	{
		for (uiFrom = 0; uiFrom < pcRounds->NumCalls(uiLine); uiFrom++)
		{
			for (uiTo = (uint16)(uiFrom + 1); uiTo < pcRounds->NumCalls(uiLine); uiTo++)
			{
				psWay = GetWay(pcRounds->GetCall(uiLine, uiFrom)->uiStop, pcRounds->GetCall(uiLine, uiTo)->uiStop);
				iTicks = GetRideTicks(uiLine, uiFrom, uiTo);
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
void CCityRides::FindWays(void)
{
	SRideWay*	psWay;
	SRideWay*	psFirst;
	SRideWay*	psSecond;
	size		uiStops;
	size		uiBy;
	size		uiFrom;
	size		uiTo;

	uiStops = masStops.NumElements();
	for (uiBy = 0; uiBy < uiStops; uiBy++)
	{
		for (uiFrom = 0; uiFrom < uiStops; uiFrom++)
		{
			psFirst = GetWay(uiFrom, uiBy);
			if ((psFirst->uiTicks == RIDE_FAR_NONE) || (uiFrom == uiBy))
			{
				continue;
			}
			psWay = GetWay(uiFrom, 0);
			psSecond = GetWay(uiBy, 0);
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
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::MeasureFrom(SInt32Vec2 sFrom)
{
	SRideNear*	psNear;
	SRideWay*	psWay;
	size		ui;
	int32		iTicks;
	int32		i;

	if ((sFrom.x == msFrom.x) && (sFrom.y == msFrom.y))
	{
		return;
	}
	msFrom = sFrom;
	for (ui = 0; ui < maiTicks.NumElements(); ui++)
	{
		*maiTicks.Get(ui) = INT32_MAX;
	}
	psNear = GetNear(sFrom);
	for (i = 0; (i < RIDE_NEAREST) && (psNear[i].uiStop != CITY_NONE); i++)
	{
		psWay = GetWay(psNear[i].uiStop, 0);
		for (ui = 0; ui < maiTicks.NumElements(); ui++)
		{
			iTicks = psNear[i].uiFar * WALK_CELL_TICKS + psWay[ui].uiTicks;
			if ((psWay[ui].uiTicks != RIDE_FAR_NONE) && (iTicks < *maiTicks.Get(ui)))
			{
				*maiTicks.Get(ui) = iTicks;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From one game cell of the streets to another, walking to a stop, waiting and all.  INT32_MAX if there's no way but on foot.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRides::GetTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SRideNear*	psNear;
	int32		iLeast;
	int32		iTicks;
	int32		i;

	if ((mpcTraffic == NULL) || (sFrom.x < 0) || (sFrom.y < 0) || (sFrom.x >= msSize.x) || (sFrom.y >= msSize.y) || (sTo.x < 0) || (sTo.y < 0) || (sTo.x >= msSize.x) || (sTo.y >= msSize.y))
	{
		return INT32_MAX;
	}
	MeasureFrom(sFrom);
	iLeast = INT32_MAX;
	psNear = GetNear(sTo);
	for (i = 0; (i < RIDE_NEAREST) && (psNear[i].uiStop != CITY_NONE); i++)
	{
		iTicks = *maiTicks.Get(psNear[i].uiStop);
		iLeast = (iTicks != INT32_MAX) ? Lesser(iLeast, iTicks + psNear[i].uiFar * WALK_CELL_TICKS) : iLeast;
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, and which stops it's between.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRides::FindStops(SInt32Vec2 sFrom, SInt32Vec2 sTo, uint16* puiFrom, uint16* puiTo)
{
	SRideNear*	psFrom;
	SRideNear*	psTo;
	SRideWay*	psWay;
	int32		iLeast;
	int32		iTicks;
	int32		i;
	int32		j;

	if (GetTicks(sFrom, sTo) == INT32_MAX)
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
			psWay = GetWay(psFrom[i].uiStop, psTo[j].uiStop);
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
// Which of a line's calls is at a stop: as many as there are if it doesn't call there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::FindCall(uint16 uiLine, uint16 uiStop)
{
	uint16	uiCall;

	for (uiCall = 0; (uiCall < mpcTraffic->GetRounds()->NumCalls(uiLine)) && (mpcTraffic->GetRounds()->GetCall(uiLine, uiCall)->uiStop != uiStop); uiCall++)
	{
	}
	return uiCall;
}


//////////////////////////////////////////////////////////////////////////
//
// From one of a line's calls to a later one, and the wait before it.  A line only ever goes along streets.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRides::GetRideTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo)
{
	CBusRounds*	pcRounds;
	SRideStop*	psStop;
	SRideStop*	psNext;
	uint16		ui;
	int32		iFar;

	pcRounds = mpcTraffic->GetRounds();
	iFar = 0;
	for (ui = uiCall; ui < uiCallTo; ui++)
	{
		psStop = masStops.Get(pcRounds->GetCall(uiLine, ui)->uiStop);
		psNext = masStops.Get(pcRounds->GetCall(uiLine, (uint16)(ui + 1))->uiStop);
		iFar += abs(psStop->sCell.x - psNext->sCell.x) + abs(psStop->sCell.y - psNext->sCell.y);
	}
	return Lesser(RIDE_BUS_WAIT + iFar * RIDE_BUS_CELL_TICKS, RIDE_FAR_NONE - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// What can be got on or off there now, CITY_NONE if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::FindStop(uint16 uiLine, uint16 uiCall) { return mpcTraffic->GetRounds()->GetCall(uiLine, uiCall)->uiStop; }
uint16 CCityRides::FindStanding(uint16 uiLine, uint16 uiCall) { return mpcTraffic->FindBusAt(uiLine, uiCall); }
bool CCityRides::IsStanding(uint16 uiVehicle) { return mpcTraffic->GetVehicle(uiVehicle)->iStands > 0; }
void CCityRides::Hold(uint16 uiVehicle) { mpcTraffic->HoldBus(uiVehicle); }
int32 CCityRides::NumAboard(uint16 uiVehicle) { return *mauiAboard.Get(uiVehicle); }


//////////////////////////////////////////////////////////////////////////
//
// One that has left the first of two of a line's calls and hasn't come to the second, with room in it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::FindBetween(uint16 uiLine, uint16 uiCall, uint16 uiCallTo)
{
	SCityVehicle*	psVehicle;
	size			ui;

	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psVehicle = mpcTraffic->GetVehicle(ui);
		if ((psVehicle->uiLine == uiLine) && (psVehicle->uiLane != CITY_NONE) && (psVehicle->uiCall > uiCall) && (psVehicle->uiCall <= uiCallTo) && (*mauiAboard.Get(ui) < RIDE_BUS_HOLDS))
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The one it stands at or was at last, and never before the call that it was got on at.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityRides::GetLastStop(uint16 uiLine, uint16 uiVehicle, uint16 uiCall)
{
	SCityVehicle*	psVehicle;
	int32			iCall;

	psVehicle = mpcTraffic->GetVehicle(uiVehicle);
	iCall = (int32)psVehicle->uiCall - ((psVehicle->iStands > 0) ? 0 : 1);
	return masStops.Get(mpcTraffic->GetRounds()->GetCall(uiLine, (uint16)Greater(iCall, uiCall))->uiStop)->sCell;
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's no room.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRides::GetOn(uint16 uiVehicle)
{
	if (*mauiAboard.Get(uiVehicle) >= RIDE_BUS_HOLDS)
	{
		return false;
	}
	(*mauiAboard.Get(uiVehicle))++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::GetOff(uint16 uiVehicle) { (*mauiAboard.Get(uiVehicle))--; }

