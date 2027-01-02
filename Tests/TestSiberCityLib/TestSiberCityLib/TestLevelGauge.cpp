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
#include "SiberCityLib/LevelGauge.h"
#include "TestLib/Assert.h"


#define TEST_GAUGE_LEVELS	41
#define TEST_GAUGE_LOWEST	(-16)


//////////////////////////////////////////////////////////////////////////
//
// The levels fill the gauge from the bottom up with no gap between them, and
// pressing any row of one shows it and those under it.
//
//////////////////////////////////////////////////////////////////////////
void TestLevelGaugeRows(int32 iHeight)
{
	int32	iLevel;
	int32	iTop;
	int32	iBottom;
	int32	iLast;
	int32	y;
	int32	iWrong;

	iLast = iHeight;
	iWrong = 0;
	for (iLevel = TEST_GAUGE_LOWEST; iLevel < TEST_GAUGE_LEVELS; iLevel++)
	{
		GetGaugeLevel(iLevel, TEST_GAUGE_LOWEST, TEST_GAUGE_LEVELS, iHeight, &iTop, &iBottom);
		AssertInt(iLast, iBottom);
		AssertTrue(iTop < iBottom);
		for (y = iTop; y < iBottom; y++)
		{
			iWrong += (GetGaugeLevelsAt(y, TEST_GAUGE_LOWEST, TEST_GAUGE_LEVELS, iHeight) == iLevel + 1) ? 0 : 1;
		}
		iLast = iTop;
	}
	AssertInt(0, iLast);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// A drag can go past either end.
//
//////////////////////////////////////////////////////////////////////////
void TestLevelGaugeEnds(void)
{
	AssertInt(TEST_GAUGE_LEVELS, GetGaugeLevelsAt(-100, TEST_GAUGE_LOWEST, TEST_GAUGE_LEVELS, 574));
	AssertInt(TEST_GAUGE_LEVELS, GetGaugeLevelsAt(0, TEST_GAUGE_LOWEST, TEST_GAUGE_LEVELS, 574));
	AssertInt(TEST_GAUGE_LOWEST + 1, GetGaugeLevelsAt(573, TEST_GAUGE_LOWEST, TEST_GAUGE_LEVELS, 574));
	AssertInt(TEST_GAUGE_LOWEST + 1, GetGaugeLevelsAt(5000, TEST_GAUGE_LOWEST, TEST_GAUGE_LEVELS, 574));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLevelGauge(void)
{
	BeginTests();

	TestLevelGaugeRows(574);
	TestLevelGaugeRows(600);
	TestLevelGaugeRows(57);
	TestLevelGaugeEnds();

	TestStatistics();
}

