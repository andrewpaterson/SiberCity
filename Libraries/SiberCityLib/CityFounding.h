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
#ifndef __CITY_FOUNDING_H__
#define __CITY_FOUNDING_H__
#include "BusShifts.h"
#include "CityBehaviour.h"
#include "FoundingPeople.h"
#include "FoundingGangs.h"
#include "FoundingWork.h"
#include "FoundingServices.h"
#include "FoundingVehicles.h"


#define CITY_FIRST_DAY	7		//Of the people's, a Monday: the week's rent is paid on it.


//Puts the first people in a city: their homes, work, schools, ties and belongings, and has them in the middle of a day.  It's
//made for that and dropped (CCityBehaviour::Init): whatever happens to them after it is CCityBehaviour's.
class CCityFounding
{
protected:
	CCityBehaviour*		mpcPeople;
	CFoundingPeople		mcHouseholds;
	CFoundingGangs		mcGangs;
	CFoundingWork		mcWork;
	CFoundingServices	mcServices;
	CFoundingVehicles	mcVehicles;

public:
	void				Init(CCityBehaviour* pcPeople);
	void				Kill(void);

	void				Make(CPeoplePlan* pcPlan, uint16 uiMinute);

	CCityBehaviour*		GetPeople(void);
	CFoundingPeople*	GetHouseholds(void);
	CFoundingGangs*		GetGangs(void);
	CFoundingWork*		GetWork(void);
	CFoundingServices*	GetServices(void);
	CFoundingVehicles*	GetVehicles(void);

protected:
	void		MeasureEveryWay(void);
	void		PutWhereTheyAre(uint16 uiWho);
	void		PassTime(uint16 uiMinutes);
	void		Begin(uint16 uiMinute);
};


#endif // __CITY_FOUNDING_H__

