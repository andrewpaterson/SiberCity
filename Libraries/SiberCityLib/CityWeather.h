/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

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
#ifndef __CITY_WEATHER_H__
#define __CITY_WEATHER_H__
#include "BaseLib/Chars.h"
#include "BaseLib/Float32Vec2.h"


#define WEATHER_COLDEST			16.0f		//Degrees outdoors, just before the sun's up,
#define WEATHER_HOTTEST			28.0f		//and in the middle of the afternoon.
#define WEATHER_COLDEST_MINUTE	(6 * 60)	//Of the day.
#define WEATHER_HOTTEST_MINUTE	(15 * 60)
#define WEATHER_WIND_SECONDS	60			//That the wind's averaged over.


//The city's weather, that's the same every day: how warm it is outdoors by the minute of the day, and the open wind without its gusts.  There's no rain.
float32			GetOutdoorDegrees(int32 iMinuteOfDay);
SFloat32Vec2	GetAverageWind(int64 iMilliseconds);
const char*		GetWindFrom(SFloat32Vec2 sWind);
void			AppendDegrees(CChars* pszDest, float32 fDegrees);
void			AppendWeather(CChars* pszDest, int32 iMinuteOfDay, int64 iMilliseconds);


#endif // __CITY_WEATHER_H__

