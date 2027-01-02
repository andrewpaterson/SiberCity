/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "SiberCityLib/CityGrid.h"
#include "SiberCityLib/CityGround.h"
#include "SiberCityLib/CityNumbers.h"
#include "TestLib/Assert.h"


#define TEST_LAND	400		//Game cells a side.


//////////////////////////////////////////////////////////////////////////
//
// It's never under the city's lowest ground or over what was asked for, it has hills, and there's no step in it.
//
//////////////////////////////////////////////////////////////////////////
static void TestLandInRange(void)
{
	CCityGround	cGround;
	int32		iLowest;
	int32		iHighest;
	int32		iSteepest;
	int32		iLand;
	int32		x;
	int32		y;

	cGround.Init(TEST_LAND, TEST_LAND, 1, CITY_RELIEF);
	AssertInt(CITY_RELIEF, cGround.GetRelief());
	iLowest = CITY_RELIEF * LAND_PARTS;
	iHighest = 0;
	iSteepest = 0;
	for (y = 0; y <= TEST_LAND; y++)
	{
		for (x = 0; x <= TEST_LAND; x++)
		{
			iLand = cGround.GetLand(x, y);
			iLowest = (iLand < iLowest) ? iLand : iLowest;
			iHighest = (iLand > iHighest) ? iLand : iHighest;
			iSteepest = (x > 0) ? Greater(iSteepest, abs(iLand - cGround.GetLand(x - 1, y))) : iSteepest;
			iSteepest = (y > 0) ? Greater(iSteepest, abs(iLand - cGround.GetLand(x, y - 1))) : iSteepest;
		}
	}
	AssertTrue(iLowest >= 0);
	AssertTrue(iHighest <= CITY_RELIEF * LAND_PARTS);
	AssertTrue(iHighest - iLowest > CITY_RELIEF * LAND_PARTS / 4);
	AssertTrue(iSteepest <= CITY_RELIEF * LAND_PARTS * 3 / 2 / 100);
	cGround.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same seed has the same land, and another has another.
//
//////////////////////////////////////////////////////////////////////////
static void TestLandBySeed(void)
{
	CCityGround	cGround;
	CCityGround	cSame;
	CCityGround	cOther;
	int32		iWrong;
	int32		iSame;
	int32		i;

	cGround.Init(TEST_LAND, TEST_LAND, 1, CITY_RELIEF);
	cSame.Init(TEST_LAND, TEST_LAND, 1, CITY_RELIEF);
	cOther.Init(TEST_LAND, TEST_LAND, 2, CITY_RELIEF);
	iWrong = 0;
	iSame = 0;
	for (i = 0; i < TEST_LAND; i++)
	{
		iWrong += (cGround.GetLand(i, TEST_LAND - i) != cSame.GetLand(i, TEST_LAND - i)) ? 1 : 0;
		iSame += (cGround.GetLand(i, TEST_LAND - i) == cOther.GetLand(i, TEST_LAND - i)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertTrue(iSame < TEST_LAND / 10);
	cOther.Kill();
	cSame.Kill();
	cGround.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's to be lowest is, with the land beside it, and that rises from there no faster than a street can.  It's nowhere higher for it.
//
//////////////////////////////////////////////////////////////////////////
static void TestLandLowest(void)
{
	CCityGround	cGround;
	CCityGround	cHills;
	CInt32Rect	cLine;
	int32		iHigh;
	int32		iHigher;
	int32		iSteep;
	int32		x;
	int32		y;

	cGround.Init(TEST_LAND, TEST_LAND, 1, CITY_RELIEF);
	cHills.Init(TEST_LAND, TEST_LAND, 1, CITY_RELIEF);
	cLine.Init(0, 180, TEST_LAND, 200);
	AssertFalse(cGround.IsLowest(0, 0, TEST_LAND, TEST_LAND));
	cGround.AddLowest(&cLine);
	iHigh = 0;
	iHigher = 0;
	iSteep = 0;
	for (y = 0; y <= TEST_LAND; y++)
	{
		for (x = 0; x <= TEST_LAND; x++)
		{
			iHigh += ((y >= 180) && (y <= 200) && (cGround.GetLand(x, y) != 0)) ? 1 : 0;
			iHigher += (cGround.GetLand(x, y) > cHills.GetLand(x, y)) ? 1 : 0;
			iSteep += ((y > 200) && (cGround.GetLand(x, y) > (y - 200) * LAND_PARTS / 3)) ? 1 : 0;
		}
	}
	AssertInt(0, iHigh);
	AssertInt(0, iHigher);
	AssertInt(0, iSteep);
	AssertInt(cHills.GetLand(100, 0), cGround.GetLand(100, 0));

	AssertTrue(cGround.IsLowest(10, 190, 12, 191));
	AssertTrue(cGround.IsLowest(10, 170, 12, 180));
	AssertTrue(cGround.IsLowest(10, 200, 12, 210));
	AssertFalse(cGround.IsLowest(10, 170, 12, 179));
	AssertFalse(cGround.IsLowest(10, 201, 12, 210));
	cHills.Kill();
	cGround.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As often as it has to be, down to flat.
//
//////////////////////////////////////////////////////////////////////////
static void TestLandFlattened(void)
{
	CCityGround	cGround;
	int32		iBefore;
	int32		iOver;
	int32		i;
	int32		j;

	cGround.Init(TEST_LAND, TEST_LAND, 1, CITY_RELIEF);
	iBefore = cGround.GetLand(150, 150);
	cGround.Flatten();
	AssertInt(CITY_RELIEF * 3 / 4, cGround.GetRelief());
	AssertTrue(abs(cGround.GetLand(150, 150) - iBefore * 3 / 4) <= 2);
	iOver = 0;
	for (i = 0; i < 20; i++)
	{
		for (j = 0; j < TEST_LAND; j++)
		{
			iOver += (cGround.GetLand(j, j) > cGround.GetRelief() * LAND_PARTS) ? 1 : 0;
		}
		cGround.Flatten();
	}
	AssertInt(0, iOver);
	AssertInt(0, cGround.GetRelief());
	AssertInt(0, cGround.GetLand(150, 150));
	cGround.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityGround(void)
{
	BeginTests();

	TestLandInRange();
	TestLandBySeed();
	TestLandLowest();
	TestLandFlattened();

	TestStatistics();
}

