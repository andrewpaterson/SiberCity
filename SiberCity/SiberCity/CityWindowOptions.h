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
#ifndef __CITY_WINDOW_OPTIONS_H__
#define __CITY_WINDOW_OPTIONS_H__
#include "BaseLib/Chars.h"
#include "BaseLib/Int32Vec2.h"
#include "SiberCityLib/BoardPalette.h"
#include "SiberCityLib/CityMap.h"


//What the program's told on its command line: --seed, the city's seed; --place, "x,y" or "x,y,levels", the area to begin with;
//--time, "hour:minute", when to begin; --pass, minutes that go by from then before anything's seen; --threads, how many work at
//the city's time, which goes the same way whatever it is; --who, someone's number, to follow; --board, SFT65 or HCP65, whose colours to begin with; --map, the number of the map's colours (ECityMapColours);
//--press, "x,y", the pixel of the area that's pressed just before a snapshot;
//--snapshot <file> saves the window as a PNG there, and --exit then closes it, which is how it's looked at on the reference
//screen (SiberCityRef).
struct SCityWindowOptions
{
	uint32			uiSeed;
	SInt32Vec2		sMiddle;
	int32			iLevels;
	int32			iStartMinute;	//Of the day.
	int32			iPassMinutes;
	int32			iThreads;
	int32			iWho;			//Or -1.
	SInt32Vec2		sPress;			//Or -1, -1.
	EBoard			eColours;		//Or BD_Max for full colour.
	ECityMapColours	eMapColours;
	CChars			szSnapshot;		//Empty if none is to be saved.
	bool			bExit;

	void	Init(void);
	void	Kill(void);
};


bool	ReadCityWindowOptions(int argc, char* argv[], SCityWindowOptions* psOptions);


#endif // __CITY_WINDOW_OPTIONS_H__

