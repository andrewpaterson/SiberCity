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
#ifndef __CITY_UNITS_H__
#define __CITY_UNITS_H__
#include "CityFormat.h"


//What people and vehicles that move are measured in.


#define WALK_UNITS		64		//In a fine cell, each way.
#define TRAFFIC_CELL	(PATTERN_SIZE * WALK_UNITS)		//A game cell.
#define PERSON_HEIGHT	8		//Fine cells.


#endif // __CITY_UNITS_H__

