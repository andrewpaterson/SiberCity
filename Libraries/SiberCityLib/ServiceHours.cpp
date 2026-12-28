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
#include "CityLayout.h"
#include "ProceduralLib/BehaviourStepper.h"
#include "ServiceHours.h"


#define SERVICE_WAIT_MOST	60			//Minutes that somebody waits for the first of the morning, and would sooner walk than wait longer.
#define TRAINS_FULL_FROM	(6 * 60)	//Every train runs from then
#define TRAINS_FULL_UNTIL	(20 * 60)	//until then, and before and after that one goes each way.
#define TRAINS_LAST			(22 * 60 + 30)	//None comes into the city any more, so that they're through it by midnight.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool IsServiceOn(int32 iMinute) { return iMinute >= SERVICE_FROM; }


//////////////////////////////////////////////////////////////////////////
//
// How long it takes whoever sets out at iMinute to go by bus or train, which takes iTicks while they run, or INT32_MAX if they stop before that or don't
// begin soon enough.
//
//////////////////////////////////////////////////////////////////////////
int32 GetServiceTicks(int32 iTicks, int32 iMinute)
{
	int32	iWait;

	iWait = Greater(SERVICE_FROM - iMinute, 0);
	if ((iTicks == INT32_MAX) || (iWait > SERVICE_WAIT_MOST) || (iMinute + iWait + iTicks / TICKS_IN_MINUTE > MINUTES_IN_DAY))
	{
		return INT32_MAX;
	}
	return iTicks + iWait * TICKS_IN_MINUTE;
}


//////////////////////////////////////////////////////////////////////////
//
// The minutes that the ride to somebody's work can take at most, for them to be there when it begins and home before midnight.  Whoever's done just before
// the first of the morning waits for that.
//
//////////////////////////////////////////////////////////////////////////
int32 GetRideMost(const STimetableEntry* psHours)
{
	int32	iThere;
	int32	iHome;

	iThere = Greater(psHours->uiFrom - SERVICE_FROM, 0);
	iHome = (psHours->uiTo >= SERVICE_FROM) ? MINUTES_IN_DAY - psHours->uiTo : ((psHours->uiTo >= SERVICE_FROM - SERVICE_WAIT_MOST) ? MINUTES_IN_DAY : 0);
	return Lesser(iThere, Greater(iHome, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// How many trains go each way, of those that may come into the city then.
//
//////////////////////////////////////////////////////////////////////////
int32 GetTrainsWanted(int32 iMinute)
{
	if ((iMinute < SERVICE_FROM) || (iMinute >= TRAINS_LAST))
	{
		return 0;
	}
	return ((iMinute >= TRAINS_FULL_FROM) && (iMinute < TRAINS_FULL_UNTIL)) ? 2 : 1;
}

