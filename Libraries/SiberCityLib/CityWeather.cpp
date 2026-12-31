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
#include <math.h>
#include "ProceduralLib/BehaviourWorld.h"
#include "CityNumbers.h"
#include "CityWeather.h"
#include "CityWind.h"


#define WIND_KILOMETRES		3.6f		//An hour, for each metre a second.
#define WIND_FROM_WAYS		8


//////////////////////////////////////////////////////////////////////////
//
// It warms up quickly after sunrise, and cools down slowly through the evening and the night.
//
//////////////////////////////////////////////////////////////////////////
float32 GetOutdoorDegrees(int32 iMinuteOfDay)
{
	int32	iPast;
	float32	fPart;		//Of the way from the coldest to the hottest, in half a turn, and back in the other half.

	iPast = (iMinuteOfDay + MINUTES_IN_DAY - WEATHER_COLDEST_MINUTE) % MINUTES_IN_DAY;
	fPart = (float32)iPast / (WEATHER_HOTTEST_MINUTE - WEATHER_COLDEST_MINUTE);
	if (fPart > 1.0f)
	{
		fPart = 1.0f + (float32)(iPast - (WEATHER_HOTTEST_MINUTE - WEATHER_COLDEST_MINUTE)) / (MINUTES_IN_DAY - (WEATHER_HOTTEST_MINUTE - WEATHER_COLDEST_MINUTE));
	}
	return (WEATHER_COLDEST + WEATHER_HOTTEST) / 2 - (WEATHER_HOTTEST - WEATHER_COLDEST) / 2 * cosf(fPart * ONCE_ROUND / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// The way that the air goes over the roofs, in metres a second, up to a moment of the wind's.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 GetAverageWind(int64 iMilliseconds)
{
	SFloat32Vec2	sSum;
	int32			i;

	sSum.Init(0.0f, 0.0f);
	for (i = 0; i < WEATHER_WIND_SECONDS; i++)
	{
		sSum += GetOpenWind(0.0f, 0.0f, iMilliseconds - i * 1000);
	}
	return SFloat32Vec2(sSum.x / WEATHER_WIND_SECONDS, sSum.y / WEATHER_WIND_SECONDS);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a wind's from, as winds are named.  x is eastwards and y southwards.
//
//////////////////////////////////////////////////////////////////////////
const char* GetWindFrom(SFloat32Vec2 sWind)
{
	static const char*	aszFrom[WIND_FROM_WAYS] = {"west", "north west", "north", "north east", "east", "south east", "south", "south west"};
	int32				iWay;

	iWay = (int32)lroundf(atan2f(sWind.y, sWind.x) * WIND_FROM_WAYS / ONCE_ROUND);
	return aszFrom[(iWay + WIND_FROM_WAYS) % WIND_FROM_WAYS];
}


//////////////////////////////////////////////////////////////////////////
//
// The font has no sign for them.
//
//////////////////////////////////////////////////////////////////////////
void AppendDegrees(CChars* pszDest, float32 fDegrees) { pszDest->Append((int32)lroundf(fDegrees))->Append(" degrees"); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AppendWeather(CChars* pszDest, int32 iMinuteOfDay, int64 iMilliseconds)
{
	SFloat32Vec2	sWind;

	sWind = GetAverageWind(iMilliseconds);
	AppendDegrees(pszDest, GetOutdoorDegrees(iMinuteOfDay));
	pszDest->Append(", ")->Append(GetWindFrom(sWind))->Append(" wind, ")->Append((int32)lroundf(hypotf(sWind.x, sWind.y) * WIND_KILOMETRES))->Append(" km/h");
}

