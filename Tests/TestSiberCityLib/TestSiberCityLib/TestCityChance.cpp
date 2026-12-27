/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "SiberCityLib/CityChance.h"
#include "TestLib/Assert.h"


struct SWeighed
{
	uint8	uiOther;
	int32	iWeight;
};


//////////////////////////////////////////////////////////////////////////
//
// The same place and number give the same answer, of 100, and as often one as
// another.
//
//////////////////////////////////////////////////////////////////////////
static void TestChanceIsEven(void)
{
	int32	aiTens[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	int32	iChance;
	int32	iSame;
	int32	x;
	int32	y;
	int32	i;

	iSame = 0;
	for (y = 0; y < 100; y++)
	{
		for (x = 0; x < 100; x++)
		{
			iChance = GetChance(x, y, CH_Pavement);
			AssertInt(iChance, GetChance(x, y, CH_Pavement));
			AssertTrue((iChance >= 0) && (iChance < 100));
			aiTens[iChance / 10]++;
			iSame += (iChance == GetChance(x, y, CH_PavementDesign)) ? 1 : 0;
		}
	}
	for (i = 0; i < 10; i++)
	{
		AssertTrue((aiTens[i] > 800) && (aiTens[i] < 1200));
	}
	AssertTrue(iSame < 200);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPickWeighted(void)
{
	int32		aiWeights[5] = {0, 3, 0, 2, 0};
	int32		aiNone[2] = {0, 0};
	SWeighed	asRows[3] = {{9, 1}, {9, 0}, {9, 4}};

	AssertInt(5, SumWeights(aiWeights, 5));
	AssertSize(1, PickWeighted(aiWeights, 5, 0));
	AssertSize(1, PickWeighted(aiWeights, 5, 2));
	AssertSize(3, PickWeighted(aiWeights, 5, 3));
	AssertSize(3, PickWeighted(aiWeights, 5, 4));
	AssertSize(1, PickWeighted(aiWeights, 5, 5));		//Round again.
	AssertSize(2, PickWeighted(aiNone, 2, 7));

	AssertInt(5, SumWeights(&asRows[0].iWeight, sizeof(SWeighed), 3));
	AssertSize(0, PickWeighted(&asRows[0].iWeight, sizeof(SWeighed), 3, 0));
	AssertSize(2, PickWeighted(&asRows[0].iWeight, sizeof(SWeighed), 3, 1));
	AssertSize(2, PickWeighted(&asRows[0].iWeight, sizeof(SWeighed), 3, 4));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityChance(void)
{
	BeginTests();

	TestChanceIsEven();
	TestPickWeighted();

	TestStatistics();
}

