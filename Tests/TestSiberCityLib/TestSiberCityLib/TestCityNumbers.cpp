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
#include "SiberCityLib/CityNumbers.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGetPercent(void)
{
	AssertInt(0, GetPercent(0, 8));
	AssertInt(7, GetPercent(99, 8));
	AssertInt(250, GetPercent(1000, 25));
	AssertInt(1546188225, GetPercent(INT32_MAX, 72));
}


//////////////////////////////////////////////////////////////////////////
//
// It comes to the same places whichever way it goes.
//
//////////////////////////////////////////////////////////////////////////
void TestGetPartWay(void)
{
	int32	i;

	for (i = 0; i <= 3; i++)
	{
		AssertInt(5 + i, GetPartWay(5, 8, i, 3));
		AssertInt(8 - i, GetPartWay(8, 5, i, 3));
	}
	AssertInt(11, GetPartWay(10, 12, 2, 5));
	AssertInt(9, GetPartWay(10, 8, 2, 5));
	AssertInt(10, GetPartWay(10, 8, 1, 5));
	AssertInt(7, GetPartWay(7, 7, 2, 5));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityNumbers(void)
{
	BeginTests();

	TestGetPercent();
	TestGetPartWay();

	TestStatistics();
}

