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
#ifndef __CITY_GANGS_H__
#define __CITY_GANGS_H__
#include "BaseLib/PrimitiveTypes.h"


#define GANG_NAMES		16
#define GANG_LEAST		15		//People that one has.
#define GANG_MOST		30
#define GANGS_FREE_BIG	4		//In a city with two slums.  There's one in others.


//What one's called and the colour that it's known by, on the map as well.  A gang keeps its number of these for as long as there is one,
//and no two have the same.
struct SGangName
{
	const char*	szName;
	uint8		uiRed;
	uint8		uiGreen;
	uint8		uiBlue;
};


extern const SGangName	gasGangNames[GANG_NAMES];


#endif // __CITY_GANGS_H__

