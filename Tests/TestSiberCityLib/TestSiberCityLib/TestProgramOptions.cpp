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
#include <string.h>
#include "SiberCityLib/ProgramOptions.h"
#include "TestLib/Assert.h"


enum ETestOption
{
	TO_Seed,
	TO_Exit,
	TO_Levels,
	TO_Max,
};


static const SProgramOption	gasTestOptions[TO_Max] =
{
	{"--seed", "<seed>"},
	{"--exit", NULL},
	{"--levels", "<how many>"},
};


//////////////////////////////////////////////////////////////////////////
//
// Each is found with what comes after it, wherever it is, and one that's nothing after it doesn't take the next.
//
//////////////////////////////////////////////////////////////////////////
static void TestOptionsFound(void)
{
	char		aszWords[6][16] = {"Program", "--levels", "--exit", "--exit", "--seed", "7"};
	char*		apszWords[6];
	const char*	szValue;
	int32		i;
	int			iArgument;

	for (i = 0; i < 6; i++)
	{
		apszWords[i] = aszWords[i];
	}
	iArgument = 1;
	AssertInt(TO_Levels, ReadProgramOption(gasTestOptions, TO_Max, 6, apszWords, &iArgument, &szValue));
	AssertString("--exit", szValue);	//It's what comes after, whatever that is.
	AssertInt(3, iArgument);
	AssertInt(TO_Exit, ReadProgramOption(gasTestOptions, TO_Max, 6, apszWords, &iArgument, &szValue));
	AssertTrue(szValue == NULL);
	AssertInt(4, iArgument);
	AssertInt(TO_Seed, ReadProgramOption(gasTestOptions, TO_Max, 6, apszWords, &iArgument, &szValue));
	AssertString("7", szValue);
	AssertInt(6, iArgument);

	iArgument = 4;
	AssertInt(PROGRAM_OPTION_BAD, ReadProgramOption(gasTestOptions, TO_Max, 5, apszWords, &iArgument, &szValue));	//Nothing's after it.
	iArgument = 5;
	AssertInt(PROGRAM_OPTION_BAD, ReadProgramOption(gasTestOptions, TO_Max, 6, apszWords, &iArgument, &szValue));
	strcpy(aszWords[4], "--sead");
	iArgument = 4;
	AssertInt(PROGRAM_OPTION_BAD, ReadProgramOption(gasTestOptions, TO_Max, 6, apszWords, &iArgument, &szValue));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestOptionNumbers(void)
{
	uint32	uiSeed;
	int32	iNumber;

	iNumber = 3;
	AssertTrue(ReadOptionNumber("1439", 0, 1439, &iNumber));
	AssertInt(1439, iNumber);
	AssertTrue(ReadOptionNumber("-5", -5, 5, &iNumber));
	AssertInt(-5, iNumber);
	AssertFalse(ReadOptionNumber("1440", 0, 1439, &iNumber));
	AssertFalse(ReadOptionNumber("-1", 0, 1439, &iNumber));
	AssertFalse(ReadOptionNumber("", 0, 1439, &iNumber));
	AssertFalse(ReadOptionNumber("-", 0, 1439, &iNumber));
	AssertFalse(ReadOptionNumber("12a", 0, 1439, &iNumber));
	AssertFalse(ReadOptionNumber(" 12", 0, 1439, &iNumber));
	AssertFalse(ReadOptionNumber("99999999999999999999", 0, INT32_MAX, &iNumber));
	AssertInt(-5, iNumber);

	uiSeed = 1;
	AssertTrue(ReadOptionSeed("4294967295", &uiSeed));
	AssertTrue(uiSeed == UINT32_MAX);
	AssertFalse(ReadOptionSeed("4294967296", &uiSeed));
	AssertFalse(ReadOptionSeed("-1", &uiSeed));
	AssertFalse(ReadOptionSeed("--exit", &uiSeed));
	AssertTrue(uiSeed == UINT32_MAX);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProgramOptions(void)
{
	BeginTests();

	TestOptionsFound();
	TestOptionNumbers();

	TestStatistics();
}

