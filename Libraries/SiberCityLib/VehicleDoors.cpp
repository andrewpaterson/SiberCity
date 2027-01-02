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
#include "CityTraffic.h"
#include "VehicleDoors.h"
#include "SavedItems.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVehicleDoors::Init(void)
{
	masDoors.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVehicleDoors::Kill(void)
{
	masDoors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CVehicleDoors::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masDoors); }
bool CVehicleDoors::Read(CFileReader* pcFile) { return ReadItems(pcFile, &masDoors, UINT16_MAX); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool HasBackDoors(uint8 uiKind) { return (uiKind == VK_Van) || (uiKind == VK_Truck) || (uiKind == VK_Ambulance) || (uiKind == VK_ArmouredVan); }
size CVehicleDoors::NumOpen(void) const { return masDoors.NumElements(); }
SVehicleDoor* CVehicleDoors::GetOpen(size ui) { return masDoors.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// NULL if it's shut.
//
//////////////////////////////////////////////////////////////////////////
SVehicleDoor* CVehicleDoors::Find(uint16 uiVehicle, uint8 uiDoor)
{
	size	ui;

	for (ui = 0; ui < masDoors.NumElements(); ui++)
	{
		if ((masDoors.Get(ui)->uiVehicle == uiVehicle) && (masDoors.Get(ui)->uiDoor == uiDoor))
		{
			return masDoors.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// It opens, or stays open.  To be asked for each tick, for as long as somebody's there.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleDoors::Want(uint16 uiVehicle, uint8 uiDoor)
{
	SVehicleDoor*	psDoor;

	psDoor = Find(uiVehicle, uiDoor);
	if (psDoor == NULL)
	{
		psDoor = masDoors.Add();
		psDoor->uiVehicle = uiVehicle;
		psDoor->uiDoor = uiDoor;
		psDoor->uiOpen = 0;
		psDoor->uiSpare = 0;
	}
	psDoor->uiLeft = VEHICLE_DOOR_LINGERS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVehicleDoors::Tick(void)
{
	SVehicleDoor*	psDoor;
	size			ui;

	for (ui = masDoors.NumElements(); ui > 0; ui--)
	{
		psDoor = masDoors.Get(ui - 1);
		if (psDoor->uiLeft > 0)
		{
			psDoor->uiLeft--;
			psDoor->uiOpen = (uint8)((psDoor->uiOpen < VEHICLE_DOOR_TICKS) ? (psDoor->uiOpen + 1) : VEHICLE_DOOR_TICKS);
		}
		else if (psDoor->uiOpen > 1)
		{
			psDoor->uiOpen--;
		}
		else
		{
			masDoors.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CVehicleDoors::IsWide(uint16 uiVehicle, uint8 uiDoor)
{
	SVehicleDoor*	psDoor;

	psDoor = Find(uiVehicle, uiDoor);
	return (psDoor != NULL) && (psDoor->uiOpen == VEHICLE_DOOR_TICKS);
}


//////////////////////////////////////////////////////////////////////////
//
// All of them.
//
//////////////////////////////////////////////////////////////////////////
bool CVehicleDoors::IsShut(uint16 uiVehicle)
{
	uint8	uiDoor;

	for (uiDoor = 0; uiDoor < VD_Max; uiDoor++)
	{
		if (Find(uiVehicle, uiDoor) != NULL)
		{
			return false;
		}
	}
	return true;
}

