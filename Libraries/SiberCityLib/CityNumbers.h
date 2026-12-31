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
#ifndef __CITY_NUMBERS_H__
#define __CITY_NUMBERS_H__
#include "BaseLib/PrimitiveTypes.h"


class CRandom;


//Sums that every part of the city does, and that aren't any one part's.


#define ONCE_ROUND		6.2831853f	//In radians.


int32	Lesser(int32 i1, int32 i2);
int32	Greater(int32 i1, int32 i2);
int32	GetPercent(int32 iOf, int32 iPercent);
int32	GetPartWay(int32 iFrom, int32 iTo, int32 iPart, int32 iParts);
uint32	MixNumber(uint32 uiNumber);
bool	IsLikely(CRandom* pcRandom, int32 iPercent);


#endif // __CITY_NUMBERS_H__

