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
#ifndef __VEHICLE_MOVERS_H__
#define __VEHICLE_MOVERS_H__
#include "AreaMover.h"
#include "VehiclePictures.h"


class CAreaMovers;
class CCityBehaviour;
class CCitySimulation;
class COwnedVehicles;
class CVehicleDoors;
struct SVehiclePicture;


//The vehicles of a city that are in an area, driven and parked, and its trains, with whoever's seen in them, found for CAreaMovers.
class CVehicleMovers
{
protected:
	CAreaMovers*		mpcMovers;	//Whose it is.  It has this.
	CVehiclePictures	mcVehiclePictures;

public:
	void	Init(CAreaMovers* pcMovers, const char* szDirectory);
	void	Kill(void);

	void	FindVehicles(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);
	void	FindParked(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);
	void	FindOpenDoors(Ptr<CCityArea> pArea, COwnedVehicles* pcVehicles, CVehicleDoors* pcDoors);
	void	FindTrains(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);

protected:
	void	MakeVehicle(Ptr<CCityArea> pArea, SAreaMover* psDest, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading);
	void	AddVehicle(Ptr<CCityArea> pArea, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading, uint16 uiVehicle, uint32 uiMover = MOVER_NOBODY, uint16 uiDriven = BEHAVIOUR_NONE, int32 iOver = 0);

	bool	AddCarrier(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, int32 iTick);
	void	AddCarriedIn(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, SAreaMover* psOutside, int32 iTick);
	void	AddCarried(SAreaMover* psCarrier, SAreaMover* psCarried);
};


#endif // __VEHICLE_MOVERS_H__

