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
#ifndef __SLUM_PLANNER_H__
#define __SLUM_PLANNER_H__
#include "BaseLib/StdRandom.h"
#include "CityLayout.h"


//Cuts the slum off a block of something else once the blocks have their districts: one in a small city, and two that are far apart in
//a big one.  It's an end of a block where land's cheap, by the works, the railway, the canal or the motorway if there's one, with an
//alley between it and the rest.
void	PlanSlums(CCityLayout* pcLayout, CRandom* pcRandom);


#endif // __SLUM_PLANNER_H__

