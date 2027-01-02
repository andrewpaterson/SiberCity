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
#ifndef __VEHICLE_DOORS_H__
#define __VEHICLE_DOORS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/PrimitiveTypes.h"


class CFileReader;
class CFileWriter;


#define VEHICLE_DOOR_TICKS		8		//Until one that's shut is wide open.
#define VEHICLE_DOOR_LINGERS	6		//Ticks that it stays so once nobody wants it open.


//Which of a vehicle's.
enum EVehicleDoor
{
	VD_Side,		//Its driver's, that everybody else gets in by too.
	VD_Back,		//Both of a van's, a truck's or an ambulance's.

	VD_Max,
};


//One that isn't shut.
struct SVehicleDoor
{
	uint16	uiVehicle;		//COwnedVehicles' number of it.
	uint8	uiDoor;			//EVehicleDoor.
	uint8	uiOpen;			//Of VEHICLE_DOOR_TICKS.
	uint8	uiLeft;			//Ticks that it's still wanted open.
	uint8	uiSpare;
};

DATA_OF_FIXED_WIDTH(SVehicleDoor, 6);


//The doors of the city's owned vehicles that are open, or on their way to be or to shut.  They open for whoever gets in or out, or puts
//something in the back, and nothing's driven off until its own are shut.
class CVehicleDoors
{
protected:
	CArrayTemplate<SVehicleDoor>	masDoors;

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			Want(uint16 uiVehicle, uint8 uiDoor);
	void			Tick(void);

	bool			IsWide(uint16 uiVehicle, uint8 uiDoor);
	bool			IsShut(uint16 uiVehicle);
	size			NumOpen(void) const;
	SVehicleDoor*	GetOpen(size ui);

protected:
	SVehicleDoor*	Find(uint16 uiVehicle, uint8 uiDoor);
};


bool	HasBackDoors(uint8 uiKind);


#endif // __VEHICLE_DOORS_H__

