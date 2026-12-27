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
#ifndef __CITY_CHANCE_H__
#define __CITY_CHANCE_H__
#include "BaseLib/PrimitiveTypes.h"


int32	GetChance(int32 x, int32 y, int32 iWhat);
int32	SumWeights(const int32* piWeight, size uiStride, size uiCount);
int32	SumWeights(const int32* paiWeights, size uiCount);
size	PickWeighted(const int32* piWeight, size uiStride, size uiCount, int32 iChance);
size	PickWeighted(const int32* paiWeights, size uiCount, int32 iChance);


#endif // __CITY_CHANCE_H__

