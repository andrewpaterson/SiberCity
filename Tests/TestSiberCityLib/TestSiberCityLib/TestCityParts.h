/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __TEST_CITY_PARTS_H__
#define __TEST_CITY_PARTS_H__
#include "SiberCityLib/CitySimulation.h"


//What's compared of two cities, each by a number that comes from all of it.
enum ECityPart
{
	CP_Clock,
	CP_People,
	CP_Steps,
	CP_Things,
	CP_Props,
	CP_Air,
	CP_Chance,
	CP_Money,
	CP_Vehicles,
	CP_Walkers,
	CP_Traffic,
	CP_Trains,
	CP_Now,			//CCitySimulation::WriteNow, byte for byte.
	CP_Max
};


struct SCityParted
{
	uint32	auiHashes[CP_Max];
};


const char*	GetCityPartName(int32 iPart);
void		FindParted(SCityParted* psDest, CCity* pcCity, CCitySimulation* pcSimulation);


#endif // __TEST_CITY_PARTS_H__

