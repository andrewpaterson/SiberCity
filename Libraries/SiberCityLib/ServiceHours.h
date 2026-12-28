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
#ifndef __SERVICE_HOURS_H__
#define __SERVICE_HOURS_H__
#include "ProceduralLib/BehaviourTimetable.h"


#define SERVICE_FROM	(5 * 60)	//The city's buses and trains run from then until midnight.


bool	IsServiceOn(int32 iMinute);
int32	GetServiceTicks(int32 iTicks, int32 iMinute);
int32	GetRideMost(const STimetableEntry* psHours);
int32	GetTrainsWanted(int32 iMinute);


#endif // __SERVICE_HOURS_H__

