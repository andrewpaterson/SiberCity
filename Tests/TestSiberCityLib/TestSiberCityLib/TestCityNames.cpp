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
#include "BaseLib/Logger.h"
#include "SiberCityLib/CityNames.h"
#include "TestLib/Assert.h"


#define NAMES_TRIED		20000
#define NAMES_LOGGED	50
#define NAMES_LONGEST	24


//////////////////////////////////////////////////////////////////////////
//
// A seed's name is always the same, and it goes after what's there.
//
//////////////////////////////////////////////////////////////////////////
static void TestNameIsTheSeeds(void)
{
	CChars	szFirst;
	CChars	szAgain;

	szFirst.Init("Welcome to ");
	AppendCityName(&szFirst, 7);
	szAgain.Init("Welcome to ");
	AppendCityName(&szAgain, 7);
	AssertString(szFirst.Text(), szAgain.Text());
	AssertTrue(szFirst.StartsWith("Welcome to "));
	AssertTrue(szFirst.Length() > 14);
	szAgain.Kill();
	szFirst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Seeds that are one after the other don't often have one name, every kind of name turns up, and none's put together badly or is a
// real place's.
//
//////////////////////////////////////////////////////////////////////////
static void TestNamesDiffer(void)
{
	CChars	szName;
	CChars	szLast;
	uint32	ui;
	int32	iSame;
	int32	iAfrican;
	int32	iRoyal;
	int32	iPorts;
	int32	iWrong;
	int32	iReal;

	iSame = 0;
	iAfrican = 0;
	iRoyal = 0;
	iPorts = 0;
	iWrong = 0;
	iReal = 0;
	szLast.Init();
	for (ui = 0; ui < NAMES_TRIED; ui++)
	{
		szName.Init();
		AppendCityName(&szName, ui);
		if (ui < NAMES_LOGGED)
		{
			gcLogger.Info2("City: ", szName.Text(), NULL);
		}
		iSame += szName.Equals(szLast.Text()) ? 1 : 0;
		iAfrican += (szName.StartsWith("Kwa") || szName.EndsWith("ini") || szName.EndsWith("eni") || szName.EndsWith("eng") || szName.EndsWith("ing")) ? 1 : 0;
		iRoyal += (szName.StartsWith("King ") || szName.StartsWith("Queen ")) ? 1 : 0;
		iPorts += (szName.StartsWith("Port ") || szName.StartsWith("Fort ")) ? 1 : 0;
		iWrong += ((szName.Length() < 4) || (szName.Length() > NAMES_LONGEST)) ? 1 : 0;
		iWrong += (szName.EndsWith(' ') || szName.Contains("  ") || szName.Contains("fordford") || szName.Contains("villeville")) ? 1 : 0;
		iReal += (szName.Equals("Port Alfred") || szName.Equals("Pietersburg") || szName.Equals("Witbank") || szName.Equals("Harrismith") || szName.Equals("Bloemfontein")) ? 1 : 0;
		szLast.Kill();
		szLast.Init(szName.Text());
		szName.Kill();
	}
	szLast.Kill();
	AssertInt(0, iWrong);
	AssertInt(0, iReal);
	AssertTrue(iSame < NAMES_TRIED / 100);
	AssertTrue((iAfrican > NAMES_TRIED * 8 / 100) && (iAfrican < NAMES_TRIED * 12 / 100));
	AssertTrue(iRoyal > NAMES_TRIED * 2 / 100);
	AssertTrue(iPorts > NAMES_TRIED * 4 / 100);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityNames(void)
{
	BeginTests();

	TestNameIsTheSeeds();
	TestNamesDiffer();

	TestStatistics();
}

