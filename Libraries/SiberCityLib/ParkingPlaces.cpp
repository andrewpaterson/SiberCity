/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CitySides.h"
#include "CityTraffic.h"
#include "ParkingPlaces.h"
#include "Props.h"


//////////////////////////////////////////////////////////////////////////
//
// The one behind a place's own, with a vehicle's tail in it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetTailCell(const SParkingPlace* psPlace) { return GetBeside(psPlace->uiX, psPlace->uiY, GetOppositeSide(psPlace->uiFacing)); }


//////////////////////////////////////////////////////////////////////////
//
// Where the middle of whatever stands there is, in WALK_UNITS and at the height of its wheels.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetParkedMiddle(CCityGrid* pcGrid, const SParkingPlace* psPlace)
{
	SInt32Vec2	sTail;
	int32		iAside;

	sTail = GetTailCell(psPlace);
	iAside = psPlace->uiAside * WALK_UNITS;
	return SInt32Vec3((psPlace->uiX + sTail.x + 1) * TRAFFIC_CELL / 2 + (IsAlongX(psPlace->uiFacing) ? 0 : iAside), (psPlace->uiY + sTail.y + 1) * TRAFFIC_CELL / 2 + (IsAlongX(psPlace->uiFacing) ? iAside : 0),
		(pcGrid->GetBase(psPlace->uiX, psPlace->uiY) + psPlace->uiLevel * PATTERN_SIZE + PROP_FOOT) * WALK_UNITS);
}


//////////////////////////////////////////////////////////////////////////
//
// How far a car park's bay is along from its game cell, 0 anywhere else.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetAside(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutLot*	psLot;
	int32		iAlong;
	int32		iBack;

	psLot = pcLayout->GetLotAt(x, y);
	if ((psLot == NULL) || (psLot->eUse != LU_CarPark))
	{
		return 0;
	}
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	return (uint8)(((iAlong - CAR_PARK_LANE) % PARKING_BAY_CELLS == 1) ? PARKING_BAY_ASIDE : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// While the city's made a vehicle stands in every place, for what's put there afterwards to keep off it.  This is once it's all made:
// they're gone for good, and what's kept is where they were.  Those that are the city's own say that only its own go there.
//
//////////////////////////////////////////////////////////////////////////
void FindParkingPlaces(CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	SParkingPlace	sPlace;
	SCityProp*		psProp;
	size			uiProps;
	int32			x;
	int32			y;

	pcGrid->GetParking()->ReInit();
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (!IsVehicle(psProp->uiProp))
				{
					continue;
				}
				psProp->uiState |= PROP_GONE;
				if (!IsTail(psProp->uiProp))
				{
					sPlace.uiX = (uint16)x;
					sPlace.uiY = (uint16)y;
					sPlace.uiLevel = psProp->uiLevel;
					sPlace.uiFacing = (uint8)(psProp->uiPlace >> PROP_TURN_SHIFT);
					sPlace.uiAside = GetAside(pcLayout, x, y);
					sPlace.uiKeptFor = IsOwnVehicle(psProp->uiProp) ? GetVehicleKind(psProp->uiProp) : (uint8)PARKING_FOR_ANY;
					pcGrid->GetParking()->Add(&sPlace);
				}
			}
		}
	}
}

