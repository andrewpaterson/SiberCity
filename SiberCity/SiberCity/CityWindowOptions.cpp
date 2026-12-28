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
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/ProgramOptions.h"
#include "CityWindowOptions.h"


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
	CWO_Board,
	CWO_Map,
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
	{"--board", "SFT65|HCP65"},
	{"--map", "<its colours' number>"},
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
	sMiddle.Init(CITY_CELLS_IN_KILOMETRE / 2, CITY_CELLS_IN_KILOMETRE / 2);
	iLevels = 1;		//The ground floor, looked down into.
	iStartMinute = SIMULATION_START_MINUTE;
	iPassMinutes = 0;
	iThreads = Lesser(NumHardwareThreads(), CITY_WINDOW_THREADS);
	iWho = -1;
	sPress.Init(-1, -1);
	eColours = BD_Max;
	eMapColours = CMC_District;
	szSnapshot.Init();
	bExit = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCityWindowOptions::Kill(void) { szSnapshot.Kill(); }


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
static bool ReadBoard(const char* szBoard, SCityWindowOptions* psOptions)
{
	if (StringCompare(szBoard, "SFT65") == 0)
	{
		psOptions->eColours = BD_SFT65;
		return true;
	}
	if (StringCompare(szBoard, "HCP65") == 0)
	{
		psOptions->eColours = BD_HCP65;
		return true;
	}
	return false;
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
		return ReadOptionSeed(szValue, &psOptions->uiSeed);

	case CWO_Place:
		return ReadPlace(szValue, psOptions);

	case CWO_Time:
		return ReadTime(szValue, psOptions);

	case CWO_Pass:
		return ReadOptionNumber(szValue, 0, MINUTES_IN_DAY, &psOptions->iPassMinutes);

	case CWO_Threads:
		return ReadOptionNumber(szValue, 1, CITY_THREADS_MOST, &psOptions->iThreads);

	case CWO_Who:
		return ReadOptionNumber(szValue, 0, INT32_MAX, &psOptions->iWho);

	case CWO_Press:
		return sscanf(szValue, "%d,%d", &psOptions->sPress.x, &psOptions->sPress.y) == 2;

	case CWO_Board:
		return ReadBoard(szValue, psOptions);

	case CWO_Map:
		if (!ReadOptionNumber(szValue, 0, CMC_Max - 1, &iMapColours))
		{
			return false;
		}
		psOptions->eMapColours = (ECityMapColours)iMapColours;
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
