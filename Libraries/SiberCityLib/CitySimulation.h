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
#include "BaseLib/StdRandom.h"
#include "CityMaker.h"
#include "CityRailway.h"
#include "CityTraffic.h"
#include "FootPaths.h"


#define SIMULATION_TICKS_IN_SECOND	20		//Of walking.  The city's clock is faster: a minute of it is this many.
#define SIMULATION_TICKS_IN_MINUTE	20
#define SIMULATION_MINUTES_IN_DAY	1440

#define SIMULATION_PEOPLE_MOST		20000	//A city with homes for more has this many of them.
#define SIMULATION_PATHS_EACH_TICK	32		//Whoever is left over sets off on the next.

#define PERSON_LOOKS				30


enum EPersonDoing
{
	PD_AtHome,
	PD_ToWork,
	PD_AtWork,
	PD_ToHome,

	PD_Max,
};


//Someone who lives in the city.  Those with nowhere to work stay at home.
struct SCityPerson
{
	uint16						uiHome;			//Lots.  uiWork may be CITY_NONE.
	uint16						uiWork;
	uint16						uiLeaves;		//The minutes of the day they set off for work, and for home.
	uint16						uiReturns;
	uint8						uiDoing;		//EPersonDoing.
	uint8						uiFacing;		//ECitySide.
	uint8						uiLook;			//Which of PERSON_LOOKS.
	uint8						uiPace;			//How far they walk in a tick, in WALK_UNITS.
	SInt32Vec3					sPlace;			//Where their feet are if they're walking, in WALK_UNITS.
	SInt32Vec3					sNext;			//Where they're walking to in the next game cell.
	uint32						uiWalked;		//How far since they set off, for the walk's frames.
	uint16						uiStep;			//Which of the way's game cells sNext is in.
	SInt32Vec2					sKeep;			//Which of a game cell's fine cells they keep to.
	CArrayTemplate<SInt32Vec2>	asWay;			//The game cells from door to door, empty if they're not walking.
};


//What goes on in a city: people live in its homes, walk to work in the morning and walk back, and vehicles
//drive about (CCityTraffic), and trains run (CCityRailway).  The same city always goes the same way.  It only reads the city.
//
//It's the PC's, to try the city with: how the machines with a W65C816 do it is still to be planned.
class CCitySimulation
{
protected:
	CCityMaker*						mpcCity;
	CFootPaths						mcPaths;
	CCityTraffic					mcTraffic;
	CCityRailway					mcRailway;
	CRandom							mcRandom;
	CArrayTemplate<SCityPerson>		masPeople;
	int32							miDay;			//From 1.
	int32							miMinute;		//Of the day.
	int32							miTick;			//Of the minute.
	int32							miTicks;		//Since it was made.
	size							auiDoing[PD_Max];

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CCityMaker* pcCity, int32 iMinute, size uiMost = SIMULATION_PEOPLE_MOST, size uiVehiclesMost = TRAFFIC_VEHICLES_MOST);
	void			Tick(void);

	size			NumPeople(void) const;
	SCityPerson*	GetPerson(size uiPerson);
	size			NumDoing(EPersonDoing eDoing) const;
	CCityTraffic*	GetTraffic(void);
	CCityRailway*	GetRailway(void);
	int32			GetTicks(void) const;
	int32			GetDay(void) const;
	int32			GetMinute(void) const;
	void			AppendTime(CChars* pszDest) const;

protected:
	void			AddPeople(size uiMost);
	uint16			PickWork(CArrayTemplate<uint16>* pauiJobs, uint16 uiHome);
	void			SetDoing(SCityPerson* psPerson, EPersonDoing eDoing);
	void			StartDay(SCityPerson* psPerson);
	bool			SetOff(SCityPerson* psPerson, EPersonDoing eDoing);
	void			Walk(SCityPerson* psPerson, int32 iPace);
	void			TakeStep(SCityPerson* psPerson);
	bool			MustWait(SCityPerson* psPerson);
	void			TellTraffic(void);
};


#endif // __CITY_SIMULATION_H__

