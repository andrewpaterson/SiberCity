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
#define WEATHER_WIND_ANGLE		-0.15f		//Where the wind mostly goes, from east and clockwise, in radians, and
#define WEATHER_WIND_TURNS		0.5f		//how far to either side of that a day's may go.
#define WEATHER_WIND_SPEED		5.0f		//Metres a second that it mostly blows at.  A day's own is from
#define WEATHER_WIND_LEAST		3.2f		//this
#define WEATHER_WIND_MOST		6.4f		//to this, and
#define WEATHER_WIND_RISES		0.27f		//it's so much more than its own in the afternoon and as much less at night: 8 to 30 km/h in all,
											//and a little less or more than that with a lull or without one.
#define WEATHER_WINDIEST_MINUTE	(15 * 60)	//Of the day.


//The open wind without its gusts: where it goes, and how hard it blows.
struct SWindNow
{
	float32		fAngle;		//From east and clockwise, in radians.
	float32		fSpeed;		//Metres a second.
};


//The city's weather: how warm it is outdoors by the minute of the day, which is the same every day, and the open wind without its gusts, which
//each day has its own of and which rises and drops through the day.  There's no rain.
float32			GetOutdoorDegrees(int32 iMinuteOfDay);
SWindNow		GetUsualWind(void);
SWindNow		GetDayWind(uint32 uiSeed, uint32 uiDay);		//A day's own, that blows at noon.
SWindNow		GetWindOfDay(uint32 uiSeed, uint32 uiDay, int32 iMinuteOfDay);
SFloat32Vec2	GetAverageWind(int64 iMilliseconds, SWindNow sNow);
const char*		GetWindFrom(SFloat32Vec2 sWind);
void			AppendDegrees(CChars* pszDest, float32 fDegrees);
void			AppendWeather(CChars* pszDest, int32 iMinuteOfDay, SWindNow sNow, int64 iMilliseconds);


#endif // __CITY_WEATHER_H__

