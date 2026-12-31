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
#include "IndoorWays.h"
#include "IndoorFloors.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorFloors::Init(CIndoorWays* pcWays)
{
	mpcWays = pcWays;
	mcPatterns.Init(NULL);
	masFloors.Init();
	muiUses = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorFloors::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masFloors.NumElements(); ui++)
	{
		masFloors.Get(ui)->cFloor.Kill();
	}
	masFloors.Kill();
	mcPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One that's loaded, or in place of whichever hasn't been used for longest.
//
//////////////////////////////////////////////////////////////////////////
CRoomFloor* CIndoorFloors::Get(size uiLot, int32 iStorey)
{
	SIndoorFloor*	psRow;
	SIndoorFloor*	psOldest;
	int32			i;

	muiUses++;
	psRow = masFloors.Get((size)(HashMix32((uint32)uiLot * CITY_LEVELS_MAX + (uint32)iStorey) % INDOOR_ROWS) * INDOOR_BESIDE);
	psOldest = psRow;
	for (i = 0; i < INDOOR_BESIDE; i++)
	{
		if ((psRow[i].uiUsed != 0) && (psRow[i].cFloor.GetLot() == uiLot) && (psRow[i].cFloor.GetStorey() == iStorey))
		{
			psRow[i].uiUsed = muiUses;
			return &psRow[i].cFloor;
		}
		psOldest = (psRow[i].uiUsed < psOldest->uiUsed) ? &psRow[i] : psOldest;
	}
	psOldest->uiUsed = muiUses;
	psOldest->cFloor.LoadStorey(uiLot, iStorey);
	return &psOldest->cFloor;
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody who's on a stair, or against something, first gets to or last leaves: the place itself for anybody else.
//
//////////////////////////////////////////////////////////////////////////
SPlace CIndoorFloors::GetStandNear(size uiLot, SPlace sPlace)
{
	CRoomFloor*	pcFloor;
	SInt32Vec2	sStand;

	pcFloor = Get(uiLot, GetPlaceStorey(sPlace));
	return (pcFloor->CanStand(GetPlaceFine(sPlace)) || !pcFloor->FindStand(GetPlaceFine(sPlace), &sStand)) ? sPlace : MakeCityPlace(sStand, GetPlaceStorey(sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for somebody there, in a room or out on a lot.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorFloors::CanStand(SPlace sPlace)
{
	uint16	uiLot;

	uiLot = mpcWays->GetLotOf(sPlace);
	return (uiLot != CITY_NONE) && Get(uiLot, GetPlaceStorey(sPlace))->CanStand(GetPlaceFine(sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// None is kept yet.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorFloors::Make(void)
{
	size	ui;

	mcPatterns.Init(mpcWays->GetGrid()->GetPatterns());
	masFloors.AddNum(INDOOR_ROWS * INDOOR_BESIDE);
	for (ui = 0; ui < masFloors.NumElements(); ui++)
	{
		masFloors.Get(ui)->cFloor.Init(mpcWays->GetGrid(), mpcWays->GetRooms(), &mcPatterns);
		masFloors.Get(ui)->uiUsed = 0;
	}
}

