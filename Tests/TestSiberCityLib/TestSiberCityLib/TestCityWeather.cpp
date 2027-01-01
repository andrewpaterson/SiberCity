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
#include <string.h>
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "ProceduralLib/BehaviourWorld.h"
#include "SiberCityLib/CityWeather.h"
#include "SiberCityLib/CityWind.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// It's coldest at sunrise and hottest in the afternoon, goes the one way between them and never jumps, and the next day's the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestDegreesOutdoors(void)
{
	int32	iMinute;
	int32	iWrong;
	float32	fNow;
	float32	fNext;
	bool	bWarmer;

	AssertFloat(WEATHER_COLDEST, GetOutdoorDegrees(WEATHER_COLDEST_MINUTE), 3);
	AssertFloat(WEATHER_HOTTEST, GetOutdoorDegrees(WEATHER_HOTTEST_MINUTE), 3);
	AssertFloat(GetOutdoorDegrees(0), GetOutdoorDegrees(MINUTES_IN_DAY), 3);
	AssertTrue(GetOutdoorDegrees(21 * 60) > GetOutdoorDegrees(9 * 60));
	iWrong = 0;
	for (iMinute = 0; iMinute < MINUTES_IN_DAY; iMinute++)
	{
		fNow = GetOutdoorDegrees(iMinute);
		fNext = GetOutdoorDegrees((iMinute + 1) % MINUTES_IN_DAY);
		bWarmer = (iMinute >= WEATHER_COLDEST_MINUTE) && (iMinute < WEATHER_HOTTEST_MINUTE);
		iWrong += ((fabsf(fNext - fNow) > 0.05f) || (bWarmer && (fNext < fNow)) || (!bWarmer && (fNext > fNow))) ? 1 : 0;
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// It's named by where it's from, and hardly changes while gusts go by.
//
//////////////////////////////////////////////////////////////////////////
static void TestWindAveraged(void)
{
	SFloat32Vec2	sWind;
	CChars			szWeather;
	int32			iSecond;
	int32			iWrong;
	float32			fLeast;
	float32			fMost;
	float32			fLeastOpen;
	float32			fMostOpen;

	AssertString("west", GetWindFrom(SFloat32Vec2(1.0f, 0.0f)));
	AssertString("east", GetWindFrom(SFloat32Vec2(-1.0f, 0.0f)));
	AssertString("east", GetWindFrom(SFloat32Vec2(-1.0f, -0.01f)));
	AssertString("north", GetWindFrom(SFloat32Vec2(0.0f, 1.0f)));
	AssertString("south", GetWindFrom(SFloat32Vec2(0.0f, -1.0f)));
	AssertString("north west", GetWindFrom(SFloat32Vec2(1.0f, 1.0f)));
	AssertString("south east", GetWindFrom(SFloat32Vec2(-1.0f, -1.0f)));

	fLeast = 1000.0f;
	fMost = 0.0f;
	fLeastOpen = 1000.0f;
	fMostOpen = 0.0f;
	iWrong = 0;
	for (iSecond = 0; iSecond < 600; iSecond++)
	{
		sWind = GetAverageWind(iSecond * 1000, GetUsualWind());
		fLeast = fminf(fLeast, hypotf(sWind.x, sWind.y));
		fMost = fmaxf(fMost, hypotf(sWind.x, sWind.y));
		iWrong += (strcmp(GetWindFrom(sWind), "west") == 0) ? 0 : 1;
		sWind = GetOpenWind(0.0f, 0.0f, iSecond * 1000, GetUsualWind());
		fLeastOpen = fminf(fLeastOpen, hypotf(sWind.x, sWind.y));
		fMostOpen = fmaxf(fMostOpen, hypotf(sWind.x, sWind.y));
	}
	AssertInt(0, iWrong);
	AssertTrue(fLeast > fLeastOpen);
	AssertTrue(fMost - fLeast < (fMostOpen - fLeastOpen) / 3);

	szWeather.Init();
	AppendWeather(&szWeather, WEATHER_HOTTEST_MINUTE, GetUsualWind(), 0);
	AssertTrue(szWeather.StartsWith("28 degrees, west wind, "));
	AssertTrue(szWeather.EndsWith(" km/h"));
	szWeather.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The wind of a minute, averaged, in kilometres an hour, as the weather's line says it.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetKilometres(SWindNow sNow, int64 iMilliseconds)
{
	SFloat32Vec2	sWind;

	sWind = GetAverageWind(iMilliseconds, sNow);
	return hypotf(sWind.x, sWind.y) * 3.6f;
}


//////////////////////////////////////////////////////////////////////////
//
// Each day has a wind of its own, that's the same whenever it's asked for and isn't another city's.  It's from 8 to 30 km/h and mostly from
// the west, stronger in the afternoon than at night, and never jumps: not from one minute to the next, and not from one day to the next.
//
//////////////////////////////////////////////////////////////////////////
static void TestWindOfDays(void)
{
	SWindNow	sNow;
	SWindNow	sNext;
	SWindNow	sDay;
	CChars		szWeather;
	uint32		uiSeed;
	uint32		uiDay;
	int32		iMinute;
	int32		iWest;
	int32		iOther;		//From the north west or the south west.
	int32		iJumps;
	int32		iOut;
	int32		iSame;
	float32		fLeast;
	float32		fMost;
	float32		fAfternoons;
	float32		fNights;
	float32		fSpeed;

	iWest = 0;
	iOther = 0;
	iJumps = 0;
	iOut = 0;
	iSame = 0;
	fLeast = 1000.0f;
	fMost = 0.0f;
	fAfternoons = 0.0f;
	fNights = 0.0f;
	for (uiSeed = 1; uiSeed <= 4; uiSeed++)
	{
		for (uiDay = 0; uiDay < 120; uiDay++)
		{
			sDay = GetDayWind(uiSeed, uiDay);
			sNow = GetWindOfDay(uiSeed, uiDay, MINUTES_IN_DAY / 2);
			AssertFloat(sDay.fAngle, sNow.fAngle, 4);
			iOut += ((sDay.fSpeed < WEATHER_WIND_LEAST) || (sDay.fSpeed > WEATHER_WIND_MOST) || (fabsf(sDay.fAngle - WEATHER_WIND_ANGLE) > WEATHER_WIND_TURNS)) ? 1 : 0;
			iSame += ((uiDay > 0) && (fabsf(sDay.fSpeed - GetDayWind(uiSeed, uiDay - 1).fSpeed) < 0.001f)) ? 1 : 0;
			iSame += (fabsf(sDay.fSpeed - GetDayWind(uiSeed + 1, uiDay).fSpeed) < 0.001f) ? 1 : 0;
			fAfternoons += GetWindOfDay(uiSeed, uiDay, WEATHER_WINDIEST_MINUTE).fSpeed;
			fNights += GetWindOfDay(uiSeed, uiDay, (WEATHER_WINDIEST_MINUTE + MINUTES_IN_DAY / 2) % MINUTES_IN_DAY).fSpeed;
			for (iMinute = 0; iMinute < MINUTES_IN_DAY; iMinute += 7)
			{
				sNow = GetWindOfDay(uiSeed, uiDay, iMinute);
				sNext = (iMinute + 7 < MINUTES_IN_DAY) ? GetWindOfDay(uiSeed, uiDay, iMinute + 7) : GetWindOfDay(uiSeed, uiDay + 1, iMinute + 7 - MINUTES_IN_DAY);
				iJumps += ((fabsf(sNext.fSpeed - sNow.fSpeed) > 0.12f) || (fabsf(sNext.fAngle - sNow.fAngle) > 0.02f)) ? 1 : 0;
				if (iMinute % 49 == 0)
				{
					fSpeed = GetKilometres(sNow, (int64)uiDay * 7000 + iMinute * 13);
					fLeast = fminf(fLeast, fSpeed);
					fMost = fmaxf(fMost, fSpeed);
					if (strcmp(GetWindFrom(GetAverageWind(0, sNow)), "west") == 0)
					{
						iWest++;
					}
					else
					{
						iOther++;
						AssertTrue((strcmp(GetWindFrom(GetAverageWind(0, sNow)), "south west") == 0) || (strcmp(GetWindFrom(GetAverageWind(0, sNow)), "north west") == 0));
					}
				}
			}
		}
	}
	gcLogger.Info2("Winds from ", IntToString((int32)lroundf(fLeast)), " to ", IntToString((int32)lroundf(fMost)), " km/h, ", IntToString(iWest), " from the west and ", IntToString(iOther), " from beside it; afternoons ", IntToString((int32)lroundf(fAfternoons / 480 * 3.6f)), " and nights ", IntToString((int32)lroundf(fNights / 480 * 3.6f)), NULL);
	AssertInt(0, iOut);
	AssertInt(0, iSame);
	AssertInt(0, iJumps);
	AssertTrue((fLeast >= 6.5f) && (fLeast < 10.0f));		//Less or more than 8 to 30 as a lull or its end is in the minute.
	AssertTrue((fMost <= 33.0f) && (fMost > 26.0f));
	AssertFloat(8.4f, WEATHER_WIND_LEAST * (1.0f - WEATHER_WIND_RISES) * 3.6f, 1);
	AssertFloat(29.3f, WEATHER_WIND_MOST * (1.0f + WEATHER_WIND_RISES) * 3.6f, 1);
	AssertTrue(iWest > iOther * 2);
	AssertTrue(iOther > 0);
	AssertTrue(fAfternoons > fNights * 1.5f);

	//The same day again is the same, and the first day has no day before it to come from.
	AssertFloat(GetWindOfDay(3, 17, 600).fSpeed, GetWindOfDay(3, 17, 600).fSpeed, 6);
	AssertFloat(GetDayWind(3, 0).fAngle, GetWindOfDay(3, 0, 0).fAngle, 4);

	//What's said of it is the day's.
	sNow.fAngle = ONCE_ROUND / 8;
	sNow.fSpeed = 8.0f;
	szWeather.Init();
	AppendWeather(&szWeather, WEATHER_COLDEST_MINUTE, sNow, 0);
	AssertTrue(szWeather.StartsWith("16 degrees, north west wind, 2"));
	szWeather.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityWeather(void)
{
	BeginTests();

	TestDegreesOutdoors();
	TestWindAveraged();
	TestWindOfDays();

	TestStatistics();
}

