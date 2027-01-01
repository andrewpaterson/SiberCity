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
#ifndef __CITY_TOUR_H__
#define __CITY_TOUR_H__
#include "BaseLib/StdRandom.h"
#include "ProceduralLib/BehaviourPlace.h"


class CCity;


#define CITY_TOUR_MILLISECONDS	60000	//In one place, of the window's time and not the city's.
#define CITY_TOUR_SIGHTS		70		//Of 100 places gone to, how many are where something's going on (CCitySights).  The rest are anywhere.
#define CITY_TOUR_EDGE			12		//Game cells from the city's edge that anywhere is at least, so it isn't half empty.


//The screen saver: while it's on the view goes somewhere else by itself every so often.  This says when, and whether it's to something that's
//going on or just anywhere.  Time's in milliseconds, from whenever.
class CCityTour
{
protected:
	CRandom		mcRandom;
	int64		miDue;		//When it next goes.
	bool		mbOn;

public:
	void		Init(uint32 uiSeed);
	void		Kill(void);

	void		Start(int64 iNow);
	void		Stop(void);
	bool		IsOn(void) const;

	bool		TakeDue(int64 iNow);
	int32		GetWait(int64 iNow) const;
	bool		PickSight(void);
	SPlace		PickPlace(CCity* pcCity);
};


#endif // __CITY_TOUR_H__

