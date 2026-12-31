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
#ifndef __CITY_SIMULATION_H__
#define __CITY_SIMULATION_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "CityBehaviour.h"
#include "CityHomes.h"
#include "CityMaker.h"
#include "CityRailway.h"
#include "CityRoutes.h"
#include "CityThreads.h"
#include "CityTraffic.h"
#include "FootPaths.h"
#include "IndoorWays.h"


#define SIMULATION_TICKS_IN_SECOND	20		//Of walking.  The city's clock is faster: a minute of it is TICKS_IN_MINUTE, a second and a half.

#define SIMULATION_START_MINUTE		(8 * 60)	//Of the day, where nobody says: most people are on their way to work.
#define SIMULATION_PEOPLE_MOST		20000	//A city with homes for more has this many of them.


//What goes on in a city: people live in it (CCityBehaviour), vehicles drive about (CCityTraffic), and trains run
//(CCityRailway).  The same city always goes the same way, wherever nobody looks and however many threads it has.  It only
//reads the city.
//
//It's the PC's, to try the city with: how the machines with a W65C816 do it is still to be planned.
class CCitySimulation : public CObject
{
CONSTRUCTABLE(CCitySimulation);
DESTRUCTABLE(CCitySimulation);
protected:
	CCityThreads					mcThreads;		//These eight aren't objects.
	CFootPaths						mcPaths;
	CIndoorWays						mcWays;
	CCityRoutes						mcRoutes;
	CCityRides 						mcRides;
	CCityHomes						mcHomes;
	CCityTraffic					mcTraffic;
	CCityRailway					mcRailway;
	Ptr<CCityBehaviour>				mpBehaviour;
	int32							miDay;			//From 1.
	int32							miMinute;		//Of the day.
	int32							miTick;			//Of the minute.
	int32							miTicks;		//Since it was made.

public:
	void			Init(CCityMaker* pcCity, int32 iMinute, size uiPeopleMost = SIMULATION_PEOPLE_MOST, size uiVehiclesMost = TRAFFIC_VEHICLES_MOST, int32 iThreads = 1, bool bFillStreets = false);
	void			Class(void) override;
	void			Free(void) override;

	bool			Save(CObjectWriter* pcFile) override;
	bool			Load(CObjectReader* pcFile) override;

	void			Tick(void);

	CCityBehaviour*	GetBehaviour(void);
	CCityThreads*	GetThreads(void);
	CCityTraffic*	GetTraffic(void);
	CCityRailway*	GetRailway(void);
	CIndoorWays*	GetWays(void);
	CCityRides*	GetRides(void);
	CCityHomes*		GetHomes(void);
	CFootPaths*		GetPaths(void);
	int32			GetTicks(void) const;
	int32			GetDay(void) const;
	int32			GetMinute(void) const;
	void			AppendTime(CChars* pszDest) const;
};


#endif // __CITY_SIMULATION_H__

