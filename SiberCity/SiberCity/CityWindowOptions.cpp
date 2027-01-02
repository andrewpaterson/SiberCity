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
#include "BaseLib/NativeThread.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/ProgramOptions.h"
#include "CityWindowOptions.h"


#define CITY_WINDOW_PASS_DAYS	30	//The most of --pass.
#define CITY_WINDOW_THREADS		6	//As many as help, where the machine runs that many at once.


enum ECityWindowOption
{
	CWO_Seed,
	CWO_Place,
	CWO_Time,
	CWO_Pass,
	CWO_Threads,
	CWO_Who,
	CWO_Press,
	CWO_Map,
	CWO_ScreenSaver,
	CWO_Debug,
	CWO_Path,
	CWO_Snapshot,
	CWO_Exit,
	CWO_Max,
};


//What each does is said by SCityWindowOptions.
static const SProgramOption	gasOptions[CWO_Max] =
{
	{"--seed", "<seed>"},
	{"--place", "<x,y>|<x,y,levels>"},
	{"--time", "<hour:minute>"},
	{"--pass", "<minutes>"},
	{"--threads", "<number>"},
	{"--who", "<someone's number>"},
	{"--press", "<x,y>"},
	{"--map", "<its colours' number>"},
	{"--screensaver", NULL},
	{"--debug", NULL},
	{"--path", NULL},
	{"--snapshot", "<file>"},
	{"--exit", NULL},
};


//////////////////////////////////////////////////////////////////////////
//
// What the city begins as if nothing's said.
//
//////////////////////////////////////////////////////////////////////////
void SCityWindowOptions::Init(void)
{
	uiSeed = 1;
	sMiddle.Init(CITY_CELLS_ACROSS / 2, CITY_CELLS_ACROSS / 2);
	iLevels = 1;		//The ground floor, looked down into.
	iStartMinute = SIMULATION_START_MINUTE;
	iPassMinutes = -1;
	iThreads = Lesser(NumHardwareThreads(), CITY_WINDOW_THREADS);
	iWho = -1;
	sPress.Init(-1, -1);
	eMapColours = CMC_District;
	bScreenSaver = false;
	bDebug = false;
	bPath = false;
	szSnapshot.Init();
	bExit = false;
	bSeed = false;
	bPlace = false;
	bMapColours = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCityWindowOptions::Kill(void) { szSnapshot.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// By the end of a day everybody's as far on in it as they'd be if they had always lived there.  A picture's wanted at once.
//
//////////////////////////////////////////////////////////////////////////
int32 SCityWindowOptions::GetPassMinutes(void)
{
	if (iPassMinutes >= 0)
	{
		return iPassMinutes;
	}
	return szSnapshot.Empty() ? MINUTES_IN_DAY : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The levels are as they were if it has none.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadPlace(const char* szPlace, SCityWindowOptions* psOptions)
{
	int		x;
	int		y;
	int		iLevels;
	int		iRead;

	iRead = sscanf(szPlace, "%d,%d,%d", &x, &y, &iLevels);
	if (iRead < 2)
	{
		return false;
	}
	psOptions->sMiddle.Init(x, y);
	psOptions->iLevels = (iRead == 3) ? iLevels : psOptions->iLevels;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ReadTime(const char* szTime, SCityWindowOptions* psOptions)
{
	int		iHour;
	int		iMinute;

	if ((sscanf(szTime, "%d:%d", &iHour, &iMinute) != 2) || (iHour < 0) || (iHour >= 24) || (iMinute < 0) || (iMinute >= 60))
	{
		return false;
	}
	psOptions->iStartMinute = iHour * 60 + iMinute;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ReadOption(int32 iOption, const char* szValue, SCityWindowOptions* psOptions)
{
	int32	iMapColours;

	switch (iOption)
	{
	case CWO_Seed:
		psOptions->bSeed = true;
		return ReadOptionSeed(szValue, &psOptions->uiSeed);

	case CWO_Place:
		psOptions->bPlace = true;
		return ReadPlace(szValue, psOptions);

	case CWO_Time:
		return ReadTime(szValue, psOptions);

	case CWO_Pass:
		return ReadOptionNumber(szValue, 0, CITY_WINDOW_PASS_DAYS * MINUTES_IN_DAY, &psOptions->iPassMinutes);

	case CWO_Threads:
		return ReadOptionNumber(szValue, 1, CITY_THREADS_MOST, &psOptions->iThreads);

	case CWO_Who:
		return ReadOptionNumber(szValue, 0, INT32_MAX, &psOptions->iWho);

	case CWO_Press:
		return sscanf(szValue, "%d,%d", &psOptions->sPress.x, &psOptions->sPress.y) == 2;

	case CWO_Map:
		if (!ReadOptionNumber(szValue, 0, CMC_Max - 1, &iMapColours))
		{
			return false;
		}
		psOptions->eMapColours = (ECityMapColours)iMapColours;
		psOptions->bMapColours = true;
		return true;

	case CWO_ScreenSaver:
		psOptions->bScreenSaver = true;
		return true;

	case CWO_Debug:
		psOptions->bDebug = true;
		return true;

	case CWO_Path:
		psOptions->bPath = true;
		return true;

	case CWO_Snapshot:
		psOptions->szSnapshot.Set(szValue);
		return !psOptions->szSnapshot.Empty();

	case CWO_Exit:
		psOptions->bExit = true;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// False, and what there is to say is printed, if one isn't among them, or isn't followed by what it wants.
//
//////////////////////////////////////////////////////////////////////////
bool ReadCityWindowOptions(int argc, char* argv[], SCityWindowOptions* psOptions)
{
	const char*	szValue;
	int32		iOption;
	int			i;

	i = 1;
	while (i < argc)
	{
		iOption = ReadProgramOption(gasOptions, CWO_Max, argc, argv, &i, &szValue);
		if (!ReadOption(iOption, szValue, psOptions))
		{
			PrintUsage("SiberCity", gasOptions, CWO_Max);
			return false;
		}
	}
	return true;
}
