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
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "Loads.h"
#include "TableRows.h"
#include "Valuables.h"
#include "VehicleKinds.h"


//By EThingSize.
static const int32	gaiThingBulks[] = { 1, 14, 60, 240 };


//Behind the seats, by EVehicleKind.  The police, ambulances and buses have no room for anybody's things.
static const int32	gaiVehicleRooms[] = { 64, 48, 400, 900, 0, 0, 0, 1400, 400, 8, 250 };
static_assert(NUM_ROWS(gaiVehicleRooms) == VK_TrainFront, "One for each kind that goes on the roads.");


//////////////////////////////////////////////////////////////////////////
//
// A bag of shopping is as big as what's in it, and what somebody owns goes by its size.
//
//////////////////////////////////////////////////////////////////////////
int32 GetBulk(uint8 uiKind, uint8 uiState)
{
	switch (uiKind)
	{
	case PIT_Food:
	case PIT_Rubbish:	return 1;
	case PIT_Bag:		return uiState;
	case PIT_Sack:
	case PIT_Washing:	return 14;
	case PIT_Valuable:	return GetBulkOfThing(uiState);
	case PIT_Crate:		return 20;
	case PIT_MedicBag:	return 8;
	case PIT_CashBag:	return 8;
	default:			return 0;
	}
}
int32 GetBulkOfThing(uint8 uiThing) { return gaiThingBulks[GetValuable(uiThing)->uiSize]; }
int32 GetRoomIn(uint8 uiVehicleKind) { return (uiVehicleKind < VK_TrainFront) ? gaiVehicleRooms[uiVehicleKind] : 0; }
int32 CountFitting(int32 iBulk, int32 iRoom) { return (iRoom > 0) ? iRoom / iBulk : 0; }
bool IsForGoods(uint8 uiVehicleKind) { return (uiVehicleKind == VK_Van) || (uiVehicleKind == VK_Truck) || (uiVehicleKind == VK_Bakkie); }

