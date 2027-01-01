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
#include "Carriers.h"
#include "City.h"
#include "CityRides.h"
#include "CityTraffic.h"
#include "RideStops.h"
#include "LineBuilder.h"
#include "LinePlanner.h"
#include "OutdoorSpots.h"
#include "CityUnits.h"


#define RIDE_WAIT_FAR		3		//Game cells from a stop's own that they stand in while they wait.
#define RIDE_WAIT_CELLS		8
#define PLATFORM_WAIT_FIRST	2		//Game cells along a platform from the stairs that people wait at,
#define PLATFORM_WAIT_LAST	11
#define PLATFORM_WAIT_DEEP	3		//and fine cells from its edge, at the least.
#define BUS_DOOR_OUT		(5 * WALK_UNITS / 2)	//How far out of a bus's door they stand to step up into it: its side's at the kerb.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRideStops::Init(CCityRides* pcRides)
{
	mpcRides = pcRides;
	masStops.Init();
	masCells.Init();
	masSeats.Init();
	muiFirstPlatform = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRideStops::Kill(void)
{
	masSeats.Kill();
	masCells.Kill();
	masStops.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRideStops::AddStops(CCity* pcCity)
{
	SCityBusStop*	psBusStop;
	SRideStop*		psStop;
	size			ui;

	for (ui = 0; ui < pcCity->GetBuses()->NumStops(); ui++)
	{
		psBusStop = pcCity->GetBuses()->GetStop(ui);
		psStop = masStops.Add();
		memset(psStop, 0, sizeof(SRideStop));
		psStop->asFeet[0].Init(psBusStop->uiX, psBusStop->uiY);
		psStop->uiFeet = 1;
		psStop->uiFacing = (uint8)GetSideAfter(psBusStop->uiSide);
		AddWaitingCells(psStop);
		AddSeats(pcCity, psStop);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the pavement, and not the one by the doors if there are others.
//
//////////////////////////////////////////////////////////////////////////
void CRideStops::AddWaitingCells(SRideStop* psStop)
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
				if ((psStop->uiCells < RIDE_WAIT_CELLS) && mpcRides->GetPaths()->IsWalkable(sCell.x, sCell.y) && (mpcRides->GetLayout()->GetGround(sCell.x, sCell.y) == CG_Pavement))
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
// Those of the bench in a shelter that's by it.
//
//////////////////////////////////////////////////////////////////////////
void CRideStops::AddSeats(CCity* pcCity, SRideStop* psStop)
{
	COutdoorSpots				cSpots;
	CArrayTemplate<SRoomSpot>	asFound;
	size						ui;
	int32						x;
	int32						y;

	psStop->uiFirstSeat = (uint16)masSeats.NumElements();
	cSpots.Init(pcCity->GetGrid(), mpcRides->GetPaths());
	asFound.Init();
	for (y = Greater(psStop->asFeet[0].y - RIDE_WAIT_FAR, 0); y <= Lesser(psStop->asFeet[0].y + RIDE_WAIT_FAR, pcCity->GetGrid()->GetDepth() - 1); y++)
	{
		for (x = Greater(psStop->asFeet[0].x - RIDE_WAIT_FAR, 0); x <= Lesser(psStop->asFeet[0].x + RIDE_WAIT_FAR, pcCity->GetGrid()->GetWidth() - 1); x++)
		{
			cSpots.FindAt(&asFound, x, y);
		}
	}
	for (ui = 0; ui < asFound.NumElements(); ui++)
	{
		if (asFound.Get(ui)->uiProp == PR_BusShelter)
		{
			masSeats.Add(asFound.Get(ui));
		}
	}
	psStop->uiSeats = (uint16)(masSeats.NumElements() - psStop->uiFirstSeat);
	asFound.Kill();
	cSpots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two to a station, one for each way, as trains keep to the left.  One that has no stairs that can be walked to is left with no
// feet, and so is never near anywhere.
//
//////////////////////////////////////////////////////////////////////////
void CRideStops::AddPlatforms(void)
{
	SRideStop*	psStop;
	size		ui;
	int32		iWay;
	bool		bAlongX;

	muiFirstPlatform = (uint16)masStops.NumElements();
	for (ui = 0; ui < mpcRides->GetRailway()->NumStations(); ui++)
	{
		bAlongX = mpcRides->GetLayout()->GetLines()->Get(mpcRides->GetLayout()->GetStations()->Get(ui)->uiLine)->bAlongX;
		for (iWay = 0; iWay < 2; iWay++)
		{
			psStop = masStops.Add();
			memset(psStop, 0, sizeof(SRideStop));
			psStop->uiPlatform = (uint8)(iWay + 1);
			psStop->uiStation = (uint16)ui;
			psStop->uiFacing = (uint8)(bAlongX ? GetSideOver(true, iWay == 0) : GetSideOver(false, iWay != 0));
			AddFoot(psStop);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the street's come to from the stairs at the end of a platform.
//
//////////////////////////////////////////////////////////////////////////
void CRideStops::AddFoot(SRideStop* psStop)
{
	SInt32Vec2	sCell;
	int32		iFar;
	int32		iAcross;

	for (iFar = 1; iFar <= 2; iFar++)
	{
		for (iAcross = LINE_LANE_WIDTH - 1; iAcross >= 0; iAcross--)
		{
			sCell = GetPlatformCell(psStop, iAcross, PLATFORM_LENGTH + STATION_STAIRS - 1 + iFar);
			if (mpcRides->GetPaths()->IsWalkable(sCell.x, sCell.y))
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
SInt32Vec2 CRideStops::GetPlatformCell(SRideStop* psStop, int32 iAcross, int32 iAlong)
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
SInt32Vec3 CRideStops::GetPlatformPlace(SRideStop* psStop, int32 iAcross, int32 iAlong)
{
	SLayoutStation*	psStation;
	SInt32Vec3		sPlace;
	bool			bAlongX;
	bool			bFar;
	int32			x;
	int32			y;

	psStation = mpcRides->GetLayout()->GetStations()->Get(psStop->uiStation);
	bAlongX = mpcRides->GetLayout()->GetLines()->Get(psStation->uiLine)->bAlongX;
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
//
//////////////////////////////////////////////////////////////////////////
size CRideStops::NumStops(void) const { return masStops.NumElements(); }
SRideStop* CRideStops::Get(size uiStop) { return masStops.Get(uiStop); }
SRoomSpot* CRideStops::GetSeat(size uiStop, uint16 uiSeat) { return masSeats.Get(masStops.Get(uiStop)->uiFirstSeat + uiSeat); }
int32 CRideStops::NumTurns(size uiStop) { return (masStops.Get(uiStop)->uiPlatform != 0) ? RIDE_CLIMB : 1; }


//////////////////////////////////////////////////////////////////////////
//
// Whether people wait there for a bus, or get on or off.
//
//////////////////////////////////////////////////////////////////////////
bool CRideStops::IsByBusStop(SInt32Vec2 sCell)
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
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRideStops::GetFoot(size uiStop) { return masStops.Get(uiStop)->asFeet[0]; }


//////////////////////////////////////////////////////////////////////////
//
// Where someone who has come to a stop's foot goes next, and last to where they wait.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CRideStops::GetTurn(size uiStop, SInt32Vec2 sFoot, int32 iTurn, uint32 uiWho, SInt32Vec2 sKeep)
{
	SRideStop*	psStop;
	SInt32Vec3	sPlace;
	int32		iAlong;
	int32		iAcross;
	int32		iLow;

	psStop = masStops.Get(uiStop);
	if (psStop->uiPlatform == 0)
	{
		return mpcRides->GetPaths()->GetRoom()->GetSpot(*masCells.Get(psStop->uiFirst + uiWho % psStop->uiCells), sKeep);
	}

	iAcross = LINE_LANE_WIDTH * PATTERN_SIZE - 1 - PLATFORM_WAIT_DEEP - sKeep.x % PLATFORM_WAIT_DEEP;
	iLow = mpcRides->GetPaths()->GetRoom()->GetSpot(sFoot, sKeep).z;
	switch (iTurn)
	{
	case 0:		iAlong = -STATION_STAIRS * PATTERN_SIZE;	break;
	case 1:		iAlong = ((GetLineHeight(LK_Railway) + PLATFORM_Z) * WALK_UNITS - iLow) / WALK_UNITS - STATION_STAIRS * PATTERN_SIZE;	break;	//They're as steep as they're high.
	default:	iAlong = PLATFORM_WAIT_FIRST * PATTERN_SIZE + (int32)(uiWho % ((PLATFORM_WAIT_LAST - PLATFORM_WAIT_FIRST) * PATTERN_SIZE));	break;
	}
	sPlace = GetPlatformPlace(psStop, iAcross, PLATFORM_LENGTH * PATTERN_SIZE - 1 - iAlong);
	sPlace.z = (iTurn == 0) ? iLow : sPlace.z;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they get on and off a train, at the platform's edge.  A bus's door is GetBusDoor.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CRideStops::GetDoors(size uiStop, SInt32Vec2 sFoot, uint32 uiWho, SInt32Vec2 sKeep)
{
	SRideStop*	psStop;
	SInt32Vec3	sPlace;
	SInt32Vec2	sStep;

	psStop = masStops.Get(uiStop);
	sPlace = GetTurn(uiStop, sFoot, RIDE_CLIMB - 1, uiWho, sKeep);
	sStep = GetSideStep((ECitySide)psStop->uiFacing);
	return SInt32Vec3(sPlace.x + sStep.x * PLATFORM_WAIT_DEEP * WALK_UNITS, sPlace.y + sStep.y * PLATFORM_WAIT_DEEP * WALK_UNITS, sPlace.z);
}


//////////////////////////////////////////////////////////////////////////
//
// A bus's front door where it is now, as high as its floor: whoever's got on is walked on from there (GetCarrierWalk).  And the pavement just
// outside it.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec3 GetFromBusDoor(SCityVehicle* psBus, int32 iOut)
{
	const SCarrier*	psCarrier;
	SCarrierPlace	sDoor;

	psCarrier = GetCarrier(VK_Bus);
	memset(&sDoor, 0, sizeof(SCarrierPlace));
	sDoor.iAlong = psCarrier->iDoor;
	sDoor.iAcross = (int16)(psCarrier->iSide - iOut);
	sDoor.iHigh = psCarrier->iFloor;
	return GetCarrierPlace(&sDoor, psBus->sPlace, psBus->uiHeading);
}
SInt32Vec3 CRideStops::GetBusDoor(uint16 uiBus) { return GetFromBusDoor(mpcRides->GetTraffic()->GetVehicle(uiBus), 0); }
SInt32Vec3 CRideStops::GetByBusDoor(uint16 uiBus)
{
	SInt32Vec3	sPlace;

	sPlace = GetFromBusDoor(mpcRides->GetTraffic()->GetVehicle(uiBus), BUS_DOOR_OUT);
	sPlace.z = mpcRides->GetPaths()->GetRoom()->GetSurface(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The platform whose stairs are the nearest, and the foot of those.  CITY_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRideStops::FindPlatformNear(SInt32Vec2 sCell, SInt32Vec2* psFoot)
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
// The buses' own, and then two for each station.
//
//////////////////////////////////////////////////////////////////////////
void CRideStops::Make(CCity* pcCity)
{
	AddStops(pcCity);
	AddPlatforms();
}
uint16 CRideStops::GetFirstPlatform(void) { return muiFirstPlatform; }

