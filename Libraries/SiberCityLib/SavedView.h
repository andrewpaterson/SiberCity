/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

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
#ifndef __SAVED_VIEW_H__
#define __SAVED_VIEW_H__
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Int32Vec2.h"


//How a city was being looked at when it was saved: what its window had chosen, and not what's in the city.
struct SSavedView
{
	SInt32Vec2	sMiddle;			//These are CCityView's.
	SInt32Vec2	sOffset;
	SInt32Vec2	sPast;
	SInt32Vec2	sOpened;
	int32		iPastLevels;
	int32		iLevels;
	int32		iGround;
	int32		iStorey;
	int32		iLevelsOutside;
	int32		iMiddleStorey;
	int32		iMovedFor;
	int32		iSpeed;				//CCityClock's.
	int32		iFollowed;			//Or -1.
	int32		iMapColours;		//ECityMapColours.
	int32		iBoard;				//1 if only as much is seen as on the boards' screens, or 0.
};

DATA_OF_FIXED_WIDTH(SSavedView, 76);


#endif // __SAVED_VIEW_H__

