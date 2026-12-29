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
#ifndef __PEOPLE_WORK_H__
#define __PEOPLE_WORK_H__
#include "SiberCityLib/PersonPaintings.h"


#define HOLDING_NEAREST		4		//Quarters of a fine cell between two people.
#define HOLDING_FURTHEST	9


bool	FindWear(CPersonPaintings* pcPaintings, SPersonWear* psDest, const char* szName);		//What the game would have on whoever was painted, and it says so if nobody was.
bool	ShowWork(int iArguments, char** aszArguments);		//<people...>: at everything that's done with the hands at work, as the game draws it.
bool	ShowHolding(int iArguments, char** aszArguments);	//<people...>: each two of them holding each other.


#endif // __PEOPLE_WORK_H__

