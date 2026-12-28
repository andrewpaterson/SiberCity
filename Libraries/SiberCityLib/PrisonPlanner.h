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
#ifndef __PRISON_PLANNER_H__
#define __PRISON_PLANNER_H__
#include "BaseLib/StdRandom.h"
#include "CityLayout.h"


//Cuts the ground for a prison off a block of the works once the blocks have their districts, as CutBlock does, where a city's big enough to
//have one.  Returns which block that is, or CITY_NONE.
uint16	PlanPrison(CCityLayout* pcLayout, CRandom* pcRandom);


#endif // __PRISON_PLANNER_H__

