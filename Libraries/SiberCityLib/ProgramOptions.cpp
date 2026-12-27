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
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/StringHelper.h"
#include "ProgramOptions.h"


//////////////////////////////////////////////////////////////////////////
//
// Which of the options the next argument is, and what comes after it, stepping over both.  PROGRAM_OPTION_BAD if it's none of
// them or there's nothing after it that needs something.
//
//////////////////////////////////////////////////////////////////////////
int32 ReadProgramOption(const SProgramOption* asOptions, int32 iOptions, int argc, char* argv[], int* piArgument, const char** pszValue)
{
	int32	iOption;

	*pszValue = NULL;
	for (iOption = 0; iOption < iOptions; iOption++)
	{
		if (StringCompare(argv[*piArgument], asOptions[iOption].szName) == 0)
		{
			(*piArgument)++;
			if (asOptions[iOption].szValue == NULL)
			{
				return iOption;
			}
			if (*piArgument >= argc)
			{
				return PROGRAM_OPTION_BAD;
			}
			*pszValue = argv[*piArgument];
			(*piArgument)++;
			return iOption;
		}
	}
	return PROGRAM_OPTION_BAD;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing but digits, after a sign if there's one.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadWhole(const char* szValue, int64* piNumber)
{
	const char*	szDigits;
	char*		szEnd;

	szDigits = (szValue[0] == '-') ? szValue + 1 : szValue;
	if ((szDigits[0] < '0') || (szDigits[0] > '9'))
	{
		return false;
	}
	*piNumber = strtoll(szValue, &szEnd, 10);	//The most there is if it's more than that.
	return szEnd[0] == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// False if it isn't a number from iLeast to iMost, and then *piNumber is as it was.
//
//////////////////////////////////////////////////////////////////////////
bool ReadOptionNumber(const char* szValue, int32 iLeast, int32 iMost, int32* piNumber)
{
	int64	iNumber;

	if (!ReadWhole(szValue, &iNumber) || (iNumber < iLeast) || (iNumber > iMost))
	{
		return false;
	}
	*piNumber = (int32)iNumber;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ReadOptionSeed(const char* szValue, uint32* puiSeed)
{
	int64	iSeed;

	if (!ReadWhole(szValue, &iSeed) || (iSeed < 0) || (iSeed > UINT32_MAX))
	{
		return false;
	}
	*puiSeed = (uint32)iSeed;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PrintUsage(const char* szProgram, const SProgramOption* asOptions, int32 iOptions)
{
	int32	iOption;

	printf("%s", szProgram);
	for (iOption = 0; iOption < iOptions; iOption++)
	{
		printf(" [%s%s%s]", asOptions[iOption].szName, (asOptions[iOption].szValue != NULL) ? " " : "", (asOptions[iOption].szValue != NULL) ? asOptions[iOption].szValue : "");
	}
	printf("\n");
}

