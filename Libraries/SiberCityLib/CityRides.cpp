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
#include "ServiceHours.h"
#include "City.h"
#include "CityRides.h"
#include "SavedItems.h"


#define RIDE_BUS_CELL_TICKS	10		//How long a bus takes for each game cell, with its stops and the lights.
#define RIDE_BUS_WAIT		500		//Ticks that people wait for one, on the whole.
#define RIDE_TRAIN_TICKS(CELLS)	((CELLS) * 5 / 2)	//A train's, but for its stops,
#define RIDE_TRAIN_STOP		270		//what each of those takes, with slowing down for it,
#define RIDE_TRAIN_WAIT		700		//how long it's waited for,
#define RIDE_TRAIN_CLIMB	300		//and how long the stairs and the platform take, up and down.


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
	miMinute = 12 * 60;
	mcStops.Init(this);
	mcWays.Init(this);
	mcVehicles.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::Kill(void)
{
	mcVehicles.Kill();
	mcWays.Kill();
	mcStops.Kill();
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityRides::Write(CFileWriter* pcFile) { return mcVehicles.Write(pcFile); }
bool CCityRides::Read(CFileReader* pcFile) { return mcVehicles.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// All of them outlive it.  Where there are no buses or trains it knows of no way to anywhere.
//
//////////////////////////////////////////////////////////////////////////
void CCityRides::Make(CCity* pcCity, CFootPaths* pcPaths, CCityTraffic* pcTraffic, CCityRailway* pcRailway)
{
	Kill();
	Init();
	if ((pcTraffic->GetBuses()->GetRounds()->NumLines() == 0) && (pcRailway->NumStations() == 0))
	{
		return;
	}
	mpcLayout = pcCity->GetLayout();
	mpcPaths = pcPaths;
	mpcTraffic = pcTraffic;
	mpcRailway = pcRailway;
	muiBusLines = (uint16)pcTraffic->GetBuses()->GetRounds()->NumLines();
	mcVehicles.Make(pcTraffic->NumVehicles() + pcRailway->NumTrains());
	mcStops.Make(pcCity);
	mcWays.Make(SInt32Vec2(mpcLayout->GetWidth(), mpcLayout->GetDepth()));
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
uint16 CCityRides::NumCalls(uint16 uiLine) { return IsTrain(uiLine) ? (uint16)mpcRailway->NumStations() : mpcTraffic->GetBuses()->GetRounds()->NumCalls(uiLine); }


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
uint16 CCityRides::GetPlatformLine(size uiStop) { return (uint16)(muiBusLines + mcStops.Get(uiStop)->uiPlatform - 1); }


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
		psStop = mcStops.Get(FindStop(uiLine, ui));
		psNext = mcStops.Get(FindStop(uiLine, (uint16)(ui + 1)));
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

	sFrom = mcStops.GetPlatformCell(mcStops.Get(FindStop(uiLine, uiCall)), 0, 0);
	sTo = mcStops.GetPlatformCell(mcStops.Get(FindStop(uiLine, uiCallTo)), 0, 0);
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
		return mpcTraffic->GetBuses()->GetRounds()->GetCall(uiLine, uiCall)->uiStop;
	}
	iWay = uiLine - muiBusLines;
	return (uint16)(mcStops.GetFirstPlatform() + mpcRailway->GetStation(iWay, uiCall) * 2 + iWay);
}


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCityLayout* CCityRides::GetLayout(void) { return mpcLayout; }
CFootPaths* CCityRides::GetPaths(void) { return mpcPaths; }
CCityTraffic* CCityRides::GetTraffic(void) { return mpcTraffic; }


//////////////////////////////////////////////////////////////////////////
//
// Its parts.
//
//////////////////////////////////////////////////////////////////////////
CRideStops* CCityRides::GetStops(void) { return &mcStops; }
CRideWays* CCityRides::GetWays(void) { return &mcWays; }
CRideVehicles* CCityRides::GetVehicles(void) { return &mcVehicles; }


