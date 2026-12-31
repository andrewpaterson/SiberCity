/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "Commands.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunCommand(const SCommand* asCommands, int iCommands, const char* szGroup, int iArguments, char** aszArguments)
{
	int	i;

	for (i = 0; i < iCommands; i++)
	{
		if ((iArguments > 0) && (strcmp(aszArguments[0], asCommands[i].szName) == 0) && (iArguments - 1 >= asCommands[i].iLeast))
		{
			return asCommands[i].fRun(iArguments - 1, &aszArguments[1]);
		}
	}
	for (i = 0; i < iCommands; i++)
	{
		printf("PaintCity %s%s %s\n    %s\n", szGroup, asCommands[i].szName, asCommands[i].szArguments, asCommands[i].szWhat);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsAsked(const char* szName, int iArguments, char** aszArguments)
{
	return (iArguments == 0) || IsStringInList(szName, aszArguments, iArguments);
}

