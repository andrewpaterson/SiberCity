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
#ifndef __PROGRAM_OPTIONS_H__
#define __PROGRAM_OPTIONS_H__
#include "BaseLib/PrimitiveTypes.h"


#define PROGRAM_OPTION_BAD	-1


//Something a program can be told on its command line.
struct SProgramOption
{
	const char*	szName;
	const char*	szValue;	//What's to come after it, as its usage says it, or NULL if nothing is.
};


//How MakeCity and the viewer read their command lines: each has a table of its options, and refuses one that isn't in it, one
//without its value and a number that isn't one or is out of its range.
int32	ReadProgramOption(const SProgramOption* asOptions, int32 iOptions, int argc, char* argv[], int* piArgument, const char** pszValue);
bool	ReadOptionNumber(const char* szValue, int32 iLeast, int32 iMost, int32* piNumber);
bool	ReadOptionSeed(const char* szValue, uint32* puiSeed);
void	PrintUsage(const char* szProgram, const SProgramOption* asOptions, int32 iOptions);


#endif // __PROGRAM_OPTIONS_H__

