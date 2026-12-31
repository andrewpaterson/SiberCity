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
#ifndef __COMMANDS_H__
#define __COMMANDS_H__


//What's asked for on the command line: iArguments and aszArguments are what comes after its name.  False if it couldn't be done, and
//it says why.
typedef bool (*PaintFunction)(int iArguments, char** aszArguments);


struct SCommand
{
	const char*		szName;
	int				iLeast;			//Arguments it needs.
	PaintFunction	fRun;
	const char*		szArguments;
	const char*		szWhat;
};


bool	RunCommand(const SCommand* asCommands, int iCommands, const char* szGroup, int iArguments, char** aszArguments);	//Says what there is if it's none of them.
bool	IsAsked(const char* szName, int iArguments, char** aszArguments);		//Whether it's one of them, or there are none, which asks for everything.


#endif // __COMMANDS_H__

