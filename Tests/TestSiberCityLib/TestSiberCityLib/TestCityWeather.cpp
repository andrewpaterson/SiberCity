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
		sWind = GetAverageWind(iSecond * 1000);
		fLeast = fminf(fLeast, hypotf(sWind.x, sWind.y));
		fMost = fmaxf(fMost, hypotf(sWind.x, sWind.y));
		iWrong += (strcmp(GetWindFrom(sWind), "west") == 0) ? 0 : 1;
		sWind = GetOpenWind(0.0f, 0.0f, iSecond * 1000);
		fLeastOpen = fminf(fLeastOpen, hypotf(sWind.x, sWind.y));
		fMostOpen = fmaxf(fMostOpen, hypotf(sWind.x, sWind.y));
	}
	AssertInt(0, iWrong);
	AssertTrue(fLeast > fLeastOpen);
	AssertTrue(fMost - fLeast < (fMostOpen - fLeastOpen) / 3);

	szWeather.Init();
	AppendWeather(&szWeather, WEATHER_HOTTEST_MINUTE, 0);
	AssertTrue(szWeather.StartsWith("28 degrees, west wind, "));
	AssertTrue(szWeather.EndsWith(" km/h"));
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

	TestStatistics();
}

