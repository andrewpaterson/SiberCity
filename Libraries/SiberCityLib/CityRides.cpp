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
#include "BaseLib/IntegerHelper.h"
#include "Carriers.h"
#include "ServiceHours.h"
#include "CityMaker.h"
#include "CityRides.h"
#include "GroundMaker.h"
#include "LineBuilder.h"
#include "LinePlanner.h"


#define RIDE_BUS_CELL_TICKS	10		//How long a bus takes for each game cell, with its stops and the lights.
#define RIDE_BUS_WAIT		500		//Ticks that people wait for one, on the whole.
#define RIDE_TRAIN_TICKS(CELLS)	((CELLS) * 5 / 2)	//A train's, but for its stops,
#define RIDE_TRAIN_STOP		270		//what each of those takes, with slowing down for it,
#define RIDE_TRAIN_WAIT		700		//how long it's waited for,
#define RIDE_TRAIN_CLIMB	300		//and how long the stairs and the platform take, up and down.
#define RIDE_CHANGE_FAR		40		//Game cells that they'd walk from one stop to another to change.
#define RIDE_NEAR_FAR		90		//And to a stop at all.
#define RIDE_WAIT_FAR		3		//Game cells from a stop's own that they stand in while they wait.
#define RIDE_WAIT_CELLS		8
#define PLATFORM_WAIT_FIRST	2		//Game cells along a platform from the stairs that people wait at,
#define PLATFORM_WAIT_LAST	11
#define PLATFORM_WAIT_DEEP	3		//and fine cells from its edge, at the least.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::Init(void)
{
	mpcLayout = NULL;
	mpcPaths = NULL;
	mpcTraffic = NULL;
	mpcRailway = NULL;
	muiBusLines = 0;
	muiFirstPlatform = 0;
	msSize.Init(0, 0);
	masStops.Init();
	masCells.Init();
	masWays.Init();
	masNear.Init();
	mauiAboard.Init();
	miMinute = 12 * 60;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::Kill(void)
{
	mauiAboard.Kill();
	masNear.Kill();
	masWays.Kill();
	masCells.Kill();
	masStops.Kill();
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// All of them outlive it.  Where there are no buses or trains it knows of no way to anywhere.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::Make(CCityMaker* pcCity, CFootPaths* pcPaths, CCityTraffic* pcTraffic, CCityRailway* pcRailway)
{
	size	ui;
	uint8	uiNone;

	Kill();
	Init();
	if ((pcTraffic->GetRounds()->NumLines() == 0) && (pcRailway->NumStations() == 0))
	{
		return;
	}
	mpcLayout = &pcCity->mcLayout;
	mpcPaths = pcPaths;
	mpcTraffic = pcTraffic;
	mpcRailway = pcRailway;
	muiBusLines = (uint16)pcTraffic->GetRounds()->NumLines();
	msSize.Init(pcCity->mcLayout.GetWidth(), pcCity->mcLayout.GetDepth());
	uiNone = 0;
	for (ui = 0; ui < pcTraffic->NumVehicles() + pcRailway->NumTrains(); ui++)
	{
		mauiAboard.Add(&uiNone);
	}
	AddStops(pcCity);
	AddPlatforms();
	AddNear();
	AddRides();
	FindWays();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddStops(CCityMaker* pcCity)
{
	SCityBusStop*	psBusStop;
	SRideStop*		psStop;
	size			ui;

	for (ui = 0; ui < pcCity->mcBuses.NumStops(); ui++)
	{
		psBusStop = pcCity->mcBuses.GetStop(ui);
		psStop = masStops.Add();
		memset(psStop, 0, sizeof(SRideStop));
		psStop->asFeet[0].Init(psBusStop->uiX, psBusStop->uiY);
		psStop->uiFeet = 1;
		psStop->uiFacing = (uint8)GetSideAfter(psBusStop->uiSide);
		AddWaitingCells(psStop);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the pavement, and not the one by the doors if there are others.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddWaitingCells(SRideStop* psStop)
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
				sCell.Init(psStop->asFeet[0].x + iX, psStop->asFeet[0].y + iY);
				if ((psStop->uiCells < RIDE_WAIT_CELLS) && mpcPaths->IsWalkable(sCell.x, sCell.y) && (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Pavement))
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
		masCells.Add(&psStop->asFeet[0]);
		psStop->uiCells = 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two to a station, one for each way, as trains keep to the left.  One that has no stairs that can be walked to is left with no
// feet, and so is never near anywhere.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddPlatforms(void)
{
	SRideStop*	psStop;
	size		ui;
	int32		iWay;
	bool		bAlongX;

	muiFirstPlatform = (uint16)masStops.NumElements();
	for (ui = 0; ui < mpcRailway->NumStations(); ui++)
	{
		bAlongX = mpcLayout->GetLines()->Get(mpcLayout->GetStations()->Get(ui)->uiLine)->bAlongX;
		for (iWay = 0; iWay < 2; iWay++)
		{
			psStop = masStops.Add();
			memset(psStop, 0, sizeof(SRideStop));
			psStop->uiPlatform = (uint8)(iWay + 1);
			psStop->uiStation = (uint16)ui;
			psStop->uiFacing = (uint8)(bAlongX ? GetSideOver(true, iWay == 0) : GetSideOver(false, iWay != 0));
			AddFoot(psStop, true);
			AddFoot(psStop, false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the street's come to from the stairs at one end of a platform.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddFoot(SRideStop* psStop, bool bFirst)
{
	SInt32Vec2	sCell;
	int32		iFar;
	int32		iAcross;

	for (iFar = 1; iFar <= 2; iFar++)
	{
		for (iAcross = LINE_LANE_WIDTH - 1; iAcross >= 0; iAcross--)
		{
			sCell = GetPlatformCell(psStop, iAcross, bFirst ? -STATION_STAIRS - iFar : PLATFORM_LENGTH + STATION_STAIRS - 1 + iFar);
			if (mpcPaths->IsWalkable(sCell.x, sCell.y))
			{
				psStop->asFeet[psStop->uiFeet] = sCell;
				psStop->uiFeet++;
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// iAcross is from the platform's outer side towards the rails, and iAlong from its north or west end.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityRides::GetPlatformCell(SRideStop* psStop, int32 iAcross, int32 iAlong)
{
	SInt32Vec3	sPlace;

	sPlace = GetPlatformPlace(psStop, iAcross * PATTERN_SIZE + PATTERN_SIZE / 2, iAlong * PATTERN_SIZE + PATTERN_SIZE / 2);
	return GetWalkCell(sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// The same by fine cells, in WALK_UNITS and as high as the platform's top.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityRides::GetPlatformPlace(SRideStop* psStop, int32 iAcross, int32 iAlong)
{
	SLayoutStation*	psStation;
	SInt32Vec3		sPlace;
	bool			bAlongX;
	bool			bFar;
	int32			x;
	int32			y;

	psStation = mpcLayout->GetStations()->Get(psStop->uiStation);
	bAlongX = mpcLayout->GetLines()->Get(psStation->uiLine)->bAlongX;
	bFar = bAlongX == (psStop->uiPlatform == 2);
	x = bAlongX ? iAlong : iAcross;
	y = bAlongX ? iAcross : iAlong;
	sPlace.x = (!bAlongX && bFar) ? psStation->cRect.GetRight() * PATTERN_SIZE - 1 - x : psStation->cRect.GetLeft() * PATTERN_SIZE + x;
	sPlace.y = (bAlongX && bFar) ? psStation->cRect.GetBottom() * PATTERN_SIZE - 1 - y : psStation->cRect.GetTop() * PATTERN_SIZE + y;
	sPlace.x = sPlace.x * WALK_UNITS + WALK_UNITS / 2;
	sPlace.y = sPlace.y * WALK_UNITS + WALK_UNITS / 2;
	sPlace.z = (GetLineHeight(LK_Railway) + PLATFORM_Z) * WALK_UNITS;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The stops nearest each game cell, by how far they are on foot, and which of them people change between.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddNear(void)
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
	for (uiStop = 0; uiStop < masStops.NumElements(); uiStop++)
	{
		for (uiFoot = 0; uiFoot < masStops.Get(uiStop)->uiFeet; uiFoot++)
		{
			asFeet.Add(&masStops.Get(uiStop)->asFeet[uiFoot]);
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
	for (ui = 0; ui < masStops.NumElements() * masStops.NumElements(); ui++)
	{
		sWay.uiNext = (uint16)(ui % masStops.NumElements());
		masWays.Add(&sWay);
	}
	for (uiStop = 0; uiStop < masStops.NumElements(); uiStop++)
	{
		psStop = masStops.Get(uiStop);
		GetWay(uiStop, uiStop)->uiTicks = 0;
		for (uiFoot = 0; uiFoot < psStop->uiFeet; uiFoot++)
		{
			sFoot = psStop->asFeet[uiFoot];
			mpcPaths->Measure(&asFeet, uiMeasured);
			uiMeasured++;
			for (sCell.y = Greater(0, sFoot.y - RIDE_NEAR_FAR); sCell.y < Lesser(msSize.y, sFoot.y + RIDE_NEAR_FAR + 1); sCell.y++)
			{
				for (sCell.x = Greater(0, sFoot.x - RIDE_NEAR_FAR); sCell.x < Lesser(msSize.x, sFoot.x + RIDE_NEAR_FAR + 1); sCell.x++)
				{
					uiFar = mpcPaths->GetMeasured(sCell);
					if (uiFar <= RIDE_NEAR_FAR)
					{
						AddNearStop(sCell, (uint16)uiStop, uiFar);
					}
				}
			}
			for (uiOther = 0; uiOther < masStops.NumElements(); uiOther++)
			{
				uiFar = GetFarOnFoot(masStops.Get(uiOther));
				if ((uiFar <= RIDE_CHANGE_FAR) && (uiFar * WALK_CELL_TICKS < GetWay(uiStop, uiOther)->uiTicks))
				{
					GetWay(uiStop, uiOther)->uiTicks = (uint16)(uiFar * WALK_CELL_TICKS);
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
uint16 CCityRides::GetFarOnFoot(SRideStop* psStop)
{
	uint16	uiFar;
	uint8	uiFoot;

	uiFar = FOOT_FAR_NONE;
	for (uiFoot = 0; uiFoot < psStop->uiFeet; uiFoot++)
	{
		uiFar = Lesser(uiFar, mpcPaths->GetMeasured(psStop->asFeet[uiFoot]));
	}
	return uiFar;
}


//////////////////////////////////////////////////////////////////////////
//
// In its place among the nearest, if it's one, and once only however many feet it has.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddNearStop(SInt32Vec2 sCell, uint16 uiStop, uint16 uiFar)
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
//////////////////////////////////////////////////////////////////////////
size CCityRides::NumStops(void) const { return masStops.NumElements(); }
SRideStop* CCityRides::GetStop(size uiStop) { return masStops.Get(uiStop); }
int32 CCityRides::NumTurns(size uiStop) { return (masStops.Get(uiStop)->uiPlatform != 0) ? RIDE_CLIMB : 1; }
SRideWay* CCityRides::GetWay(size uiFrom, size uiTo) { return masWays.Get(uiFrom * masStops.NumElements() + uiTo); }
SRideNear* CCityRides::GetNear(SInt32Vec2 sCell) { return masNear.Get(((size)sCell.y * msSize.x + sCell.x) * RIDE_NEAREST); }


//////////////////////////////////////////////////////////////////////////
//
// Whether people wait there for a bus, or get on or off.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRides::IsByBusStop(SInt32Vec2 sCell)
{
	SRideStop*	psStop;
	size		ui;
	int32		i;

	for (ui = 0; ui < masCells.NumElements(); ui++)
	{
		if ((masCells.Get(ui)->x == sCell.x) && (masCells.Get(ui)->y == sCell.y))
		{
			return true;
		}
	}
	for (ui = 0; ui < masStops.NumElements(); ui++)
	{
		psStop = masStops.Get(ui);
		for (i = 0; (psStop->uiPlatform == 0) && (i < psStop->uiFeet); i++)
		{
			if ((psStop->asFeet[i].x == sCell.x) && (psStop->asFeet[i].y == sCell.y))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of its feet is the nearer.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityRides::GetFoot(size uiStop, SInt32Vec2 sNear)
{
	SRideStop*	psStop;
	int32		iFirst;
	int32		iSecond;

	psStop = masStops.Get(uiStop);
	if (psStop->uiFeet < 2)
	{
		return psStop->asFeet[0];
	}
	iFirst = abs(psStop->asFeet[0].x - sNear.x) + abs(psStop->asFeet[0].y - sNear.y);
	iSecond = abs(psStop->asFeet[1].x - sNear.x) + abs(psStop->asFeet[1].y - sNear.y);
	return psStop->asFeet[(iFirst <= iSecond) ? 0 : 1];
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone who has come to one of a stop's feet goes next, and last to where they wait.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityRides::GetTurn(size uiStop, SInt32Vec2 sFoot, int32 iTurn, uint32 uiWho, SInt32Vec2 sKeep)
{
	SRideStop*	psStop;
	SInt32Vec3	sPlace;
	int32		iAlong;
	int32		iAcross;
	bool		bFirst;

	psStop = masStops.Get(uiStop);
	if (psStop->uiPlatform == 0)
	{
		return mpcPaths->GetSpot(*masCells.Get(psStop->uiFirst + uiWho % psStop->uiCells), sKeep);
	}

	bFirst = abs(GetPlatformCell(psStop, 0, 0).x - sFoot.x) + abs(GetPlatformCell(psStop, 0, 0).y - sFoot.y) < PLATFORM_LENGTH;
	iAcross = LINE_LANE_WIDTH * PATTERN_SIZE - 1 - PLATFORM_WAIT_DEEP - sKeep.x % PLATFORM_WAIT_DEEP;
	switch (iTurn)
	{
	case 0:		iAlong = -STATION_STAIRS * PATTERN_SIZE;	break;
	case 1:		iAlong = 0;									break;
	default:	iAlong = PLATFORM_WAIT_FIRST * PATTERN_SIZE + (int32)(uiWho % ((PLATFORM_WAIT_LAST - PLATFORM_WAIT_FIRST) * PATTERN_SIZE));	break;
	}
	sPlace = GetPlatformPlace(psStop, iAcross, bFirst ? iAlong : PLATFORM_LENGTH * PATTERN_SIZE - 1 - iAlong);
	sPlace.z = (iTurn == 0) ? mpcPaths->GetSpot(sFoot, sKeep).z : sPlace.z;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they get on and off.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityRides::GetDoors(size uiStop, SInt32Vec2 sFoot, uint32 uiWho, SInt32Vec2 sKeep)
{
	SRideStop*	psStop;
	SInt32Vec3	sPlace;
	SInt32Vec2	sStep;

	psStop = masStops.Get(uiStop);
	if (psStop->uiPlatform == 0)
	{
		return mpcPaths->GetSpot(sFoot, sKeep);
	}
	sPlace = GetTurn(uiStop, sFoot, RIDE_CLIMB - 1, uiWho, sKeep);
	sStep = GetSideStep((ECitySide)psStop->uiFacing);
	return SInt32Vec3(sPlace.x + sStep.x * PLATFORM_WAIT_DEEP * WALK_UNITS, sPlace.y + sStep.y * PLATFORM_WAIT_DEEP * WALK_UNITS, sPlace.z);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL in a town that has no buses either, so that there's nothing to ride.
//
//////////////////////////////////////////////////////////////////////////
CCityRailway* CCityRides::GetRailway(void) { return mpcRailway; }
size CCityRides::NumTrains(void) { return (mpcRailway != NULL) ? mpcRailway->NumTrains() : 0; }


//////////////////////////////////////////////////////////////////////////
//
// The buses', and the railway's one each way.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::NumLines(void) { return (uint16)(muiBusLines + ((mpcRailway->NumStations() > 0) ? 2 : 0)); }
bool CCityRides::IsTrain(uint16 uiLine) { return uiLine >= muiBusLines; }
uint16 CCityRides::GetFirstTrainLine(void) { return muiBusLines; }
uint16 CCityRides::NumCalls(uint16 uiLine) { return IsTrain(uiLine) ? (uint16)mpcRailway->NumStations() : mpcTraffic->GetRounds()->NumCalls(uiLine); }


//////////////////////////////////////////////////////////////////////////
//
// From each stop to every one that a line comes to after it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::AddRides(void)
{
	SRideWay*	psWay;
	uint16		uiLine;
	uint16		uiFrom;
	uint16		uiTo;
	int32		iTicks;

	for (uiLine = 0; uiLine < NumLines(); uiLine++)
	{
		for (uiFrom = 0; uiFrom < NumCalls(uiLine); uiFrom++)
		{
			for (uiTo = (uint16)(uiFrom + 1); uiTo < NumCalls(uiLine); uiTo++)
			{
				psWay = GetWay(FindStop(uiLine, uiFrom), FindStop(uiLine, uiTo));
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
// From one game cell of the streets to another, walking to a stop, waiting and all.  INT32_MAX if there's no way but on foot.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRides::GetTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo)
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
int32 CCityRides::FindStops(SInt32Vec2 sFrom, SInt32Vec2 sTo, uint16* puiFrom, uint16* puiTo)
{
	SRideNear*	psFrom;
	SRideNear*	psTo;
	SRideWay*	psWay;
	int32		iLeast;
	int32		iTicks;
	int32		i;
	int32		j;

	if ((mpcLayout == NULL) || !mpcLayout->IsInside(sFrom.x, sFrom.y) || !mpcLayout->IsInside(sTo.x, sTo.y))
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

	for (uiCall = 0; (uiCall < NumCalls(uiLine)) && (FindStop(uiLine, uiCall) != uiStop); uiCall++)
	{
	}
	return uiCall;
}


//////////////////////////////////////////////////////////////////////////
//
// The trains that stop at a platform.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::GetPlatformLine(size uiStop) { return (uint16)(muiBusLines + masStops.Get(uiStop)->uiPlatform - 1); }


//////////////////////////////////////////////////////////////////////////
//
// The train that comes into the city by a line in this tick, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::FindComingIn(uint16 uiLine)
{
	size	ui;

	for (ui = 0; ui < mpcRailway->NumTrains(); ui++)
	{
		if (mpcRailway->IsComingIn(ui) && (muiBusLines + mpcRailway->GetWay(mpcRailway->GetTrain(ui)) == uiLine))
		{
			return (uint16)(mpcTraffic->NumVehicles() + ui);
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a train that has left it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRides::IsOutOfCity(uint16 uiVehicle) { return IsTrainVehicle(uiVehicle) && !mpcRailway->GetTrain(GetTrainOf(uiVehicle))->bRunning; }


//////////////////////////////////////////////////////////////////////////
//
// Which of its line's calls it's standing at or is on its way to.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::GetCallNow(uint16 uiVehicle) { return IsTrainVehicle(uiVehicle) ? mpcRailway->GetTrain(GetTrainOf(uiVehicle))->uiStation : mpcTraffic->GetVehicle(uiVehicle)->uiCall; }


//////////////////////////////////////////////////////////////////////////
//
// The platform whose stairs are the nearest, and the foot of those.  CITY_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::FindPlatformNear(SInt32Vec2 sCell, SInt32Vec2* psFoot)
{
	SRideStop*	psStop;
	uint16		uiNearest;
	size		ui;
	int32		iNearest;
	int32		i;

	uiNearest = CITY_NONE;
	iNearest = INT32_MAX;
	for (ui = 0; ui < masStops.NumElements(); ui++)
	{
		psStop = masStops.Get(ui);
		for (i = 0; (psStop->uiPlatform != 0) && (i < psStop->uiFeet); i++)
		{
			if (GetCellsApart(psStop->asFeet[i], sCell) < iNearest)
			{
				iNearest = GetCellsApart(psStop->asFeet[i], sCell);
				uiNearest = (uint16)ui;
				*psFoot = psStop->asFeet[i];
			}
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// How long one that takes iTicks while they run takes whoever sets out for it now, or INT32_MAX if there'll be none.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::SetMinute(int32 iMinute) { miMinute = iMinute; }
int32 CCityRides::GetTicksNow(int32 iTicks) { return GetServiceTicks(iTicks, miMinute); }


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever waits for one has missed the last that would set them down before midnight.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRides::IsOver(uint16 uiLine, uint16 uiCall, uint16 uiCallTo) { return GetTicksNow(GetRideTicks(uiLine, uiCall, uiCallTo)) == INT32_MAX; }


//////////////////////////////////////////////////////////////////////////
//
// From one of a line's calls to a later one, and the wait before it.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRides::GetRideTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo)
{
	return Lesser(IsTrain(uiLine) ? GetTrainTicks(uiLine, uiCall, uiCallTo) : GetBusTicks(uiLine, uiCall, uiCallTo), RIDE_FAR_NONE - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A line only ever goes along streets.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRides::GetBusTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo)
{
	SRideStop*	psStop;
	SRideStop*	psNext;
	uint16		ui;
	int32		iFar;

	iFar = 0;
	for (ui = uiCall; ui < uiCallTo; ui++)
	{
		psStop = masStops.Get(FindStop(uiLine, ui));
		psNext = masStops.Get(FindStop(uiLine, (uint16)(ui + 1)));
		iFar += abs(psStop->asFeet[0].x - psNext->asFeet[0].x) + abs(psStop->asFeet[0].y - psNext->asFeet[0].y);
	}
	return RIDE_BUS_WAIT + iFar * RIDE_BUS_CELL_TICKS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRides::GetTrainTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;

	sFrom = GetPlatformCell(masStops.Get(FindStop(uiLine, uiCall)), 0, 0);
	sTo = GetPlatformCell(masStops.Get(FindStop(uiLine, uiCallTo)), 0, 0);
	return RIDE_TRAIN_WAIT + RIDE_TRAIN_CLIMB + RIDE_TRAIN_TICKS(GetCellsApart(sFrom, sTo)) + (uiCallTo - uiCall) * RIDE_TRAIN_STOP;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::FindStop(uint16 uiLine, uint16 uiCall)
{
	int32	iWay;

	if (!IsTrain(uiLine))
	{
		return mpcTraffic->GetRounds()->GetCall(uiLine, uiCall)->uiStop;
	}
	iWay = uiLine - muiBusLines;
	return (uint16)(muiFirstPlatform + mpcRailway->GetStation(iWay, uiCall) * 2 + iWay);
}


//////////////////////////////////////////////////////////////////////////
//
// The trains come after the traffic's vehicles.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRides::IsTrainVehicle(uint16 uiVehicle) { return uiVehicle >= mpcTraffic->NumVehicles(); }
size CCityRides::GetTrainOf(uint16 uiVehicle) { return uiVehicle - mpcTraffic->NumVehicles(); }
bool CCityRides::IsInService(uint16 uiVehicle) { return IsTrainVehicle(uiVehicle) || (mpcTraffic->GetVehicle(uiVehicle)->uiService == SV_Running); }
uint8 CCityRides::GetHolds(uint16 uiVehicle) { return (uint8)(IsTrainVehicle(uiVehicle) ? GetTrainHolds() : GetCarrierHolds(VK_Bus)); }


//////////////////////////////////////////////////////////////////////////
//
// What can be got on or off there now, CITY_NONE if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::FindStanding(uint16 uiLine, uint16 uiCall)
{
	size	uiTrain;

	if (!IsTrain(uiLine))
	{
		return mpcTraffic->FindBusAt(uiLine, uiCall);
	}
	uiTrain = mpcRailway->FindStopped(uiLine - muiBusLines, uiCall);
	return (uiTrain < mpcRailway->NumTrains()) ? (uint16)(mpcTraffic->NumVehicles() + uiTrain) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityRides::IsStanding(uint16 uiVehicle)
{
	return IsTrainVehicle(uiVehicle) ? mpcRailway->IsStopped(GetTrainOf(uiVehicle)) : (mpcTraffic->GetVehicle(uiVehicle)->iStands > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// For someone who's getting on.  Trains don't wait.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::Hold(uint16 uiVehicle)
{
	if (!IsTrainVehicle(uiVehicle))
	{
		mpcTraffic->HoldBus(uiVehicle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that has left the first of two of a line's calls and hasn't left the second, with room in it for so many.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRides::FindBetween(uint16 uiLine, uint16 uiCall, uint16 uiCallTo, uint8 uiPeople)
{
	size	uiEnd;
	size	ui;

	ui = IsTrain(uiLine) ? mpcTraffic->NumVehicles() : 0;
	uiEnd = IsTrain(uiLine) ? mauiAboard.NumElements() : mpcTraffic->NumVehicles();
	for (; ui < uiEnd; ui++)
	{
		if (IsBetween((uint16)ui, uiLine, uiCall, uiCallTo) && IsInService((uint16)ui) && (*mauiAboard.Get(ui) + uiPeople <= GetHolds((uint16)ui)))
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityRides::IsBetween(uint16 uiVehicle, uint16 uiLine, uint16 uiCall, uint16 uiCallTo)
{
	SCityVehicle*	psVehicle;
	SCityTrain*		psTrain;

	if (IsTrain(uiLine))
	{
		psTrain = mpcRailway->GetTrain(GetTrainOf(uiVehicle));
		return psTrain->bRunning && (mpcRailway->GetWay(psTrain) == uiLine - muiBusLines) && (psTrain->uiStation > uiCall) && (psTrain->uiStation <= uiCallTo);
	}
	psVehicle = mpcTraffic->GetVehicle(uiVehicle);
	return (psVehicle->uiLine == uiLine) && (psVehicle->uiLane != CITY_NONE) && (psVehicle->uiCall > uiCall) && (psVehicle->uiCall <= uiCallTo);
}


//////////////////////////////////////////////////////////////////////////
//
// By the one it stands at or was at last, and never before the call that it was got on at.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityRides::GetLastStop(uint16 uiLine, uint16 uiVehicle, uint16 uiCall)
{
	int32	iCall;

	iCall = GetCallNow(uiVehicle);
	iCall -= IsStanding(uiVehicle) ? 0 : 1;
	return masStops.Get(FindStop(uiLine, (uint16)Greater(iCall, uiCall)))->asFeet[0];
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody and whoever's at their side.  False if there's no room for all of them, or it takes nobody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRides::GetOn(uint16 uiVehicle, uint8 uiPeople)
{
	if (!IsInService(uiVehicle) || (*mauiAboard.Get(uiVehicle) + uiPeople > GetHolds(uiVehicle)))
	{
		return false;
	}
	*mauiAboard.Get(uiVehicle) = (uint8)(*mauiAboard.Get(uiVehicle) + uiPeople);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::GetOff(uint16 uiVehicle, uint8 uiPeople) { *mauiAboard.Get(uiVehicle) = (uint8)(*mauiAboard.Get(uiVehicle) - uiPeople); }
int32 CCityRides::NumAboard(uint16 uiVehicle) { return *mauiAboard.Get(uiVehicle); }

