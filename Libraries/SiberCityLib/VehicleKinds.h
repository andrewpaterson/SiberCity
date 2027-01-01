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
#ifndef __VEHICLE_KINDS_H__
#define __VEHICLE_KINDS_H__
#include "BaseLib/PrimitiveTypes.h"
#include "CitySides.h"


#define VEHICLE_HEADINGS		12		//Ways a vehicle may point, clockwise from north, 30 degrees apart.
#define VEHICLE_HEADINGS_A_SIDE	(VEHICLE_HEADINGS / CS_Max)
#define VEHICLE_COLOURS			4		//How many each kind that also stands parked has: the one it's painted in is the first.


//Those that also stand parked are first, in the order their props are.
enum EVehicleKind
{
	VK_Car,
	VK_Saloon,
	VK_Van,
	VK_Truck,
	VK_Police,
	VK_Bus,
	VK_Ambulance,
	VK_RubbishTruck,
	VK_ArmouredVan,		//The enforcers'.
	VK_Scooter,
	VK_Bakkie,
	VK_TrainFront,		//Lengths of a train's cars, that aren't on the roads: the first has the driver's cab.
	VK_TrainMiddle,
	VK_TrainEnd,		//Of a car, with another behind it,
	VK_TrainStart,		//and of one with another before it.
	VK_TrainBack,

	VK_Max,
};


struct SVehicleKind
{
	const char*	szName;
	int32		iLength;		//The room it takes on the road.
	int32		iPace;			//Of 100: how fast it goes, against the road's usual.
	int32		iPick;			//Of 100 vehicles.
	int32		iLong;			//Fine cells.
	int32		iWide;
	int32		iHigh;
};


extern const SVehicleKind	gasVehicleKinds[];


#endif // __VEHICLE_KINDS_H__

