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
#ifndef __CITY_WAY_TIMES_H__
#define __CITY_WAY_TIMES_H__
#include "BaseLib/ArrayTemplate.h"
#include "ProceduralLib/BehaviourPlace.h"
#include "ProceduralLib/BehaviourTime.h"


class CCityBehaviour;
struct STimetableEntry;


//How long it takes somebody from one place to another, reckoned and not looked for: on foot, or by a bus, a train or their own car if that's sooner.
//While it's from somebody's home it's measured along the paths.
class CCityWayTimes
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.
	bool			mbFromHome;	//Ways are from someone's home, and measured and not reckoned: only until EndFromHome.
	int32			miRideMost;	//The minutes that a ride can take for the hours of somebody's work, or -1 if ways are for whoever sets out now.

public:
	void	Init(CCityBehaviour* pcPeople);

	void	MeasureToWork(uint16 uiWho);
	void	Learn(uint16 uiWho);
	int32	GetFarByAny(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk);
	int32	GetRideTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	int32	GetFarOrRide(uint16 uiWho, int32 iWalk, int32 iRide);
	void	SetFromHome(uint16 uiWho);
	void	EndFromHome(void);
	void	SetRideMost(const STimetableEntry* psHours);
	void	SetRideMost(int32 iMinutes);
	void	EndRideMost(void);
	int32	GetFarFromHome(uint16 uiWho, SInt32Vec2 sTo);
	int32	GetFarFromHome(uint16 uiWho, SInt32Vec2 sHome, SInt32Vec2 sTo, int32 iRide);
	uint16	GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo);
	int32	GetFarToDoor(SPlace sPlace);
	uint16	GetMeasured(uint16 uiWho, SPlace sPlace, int32 iFarThere);
	void	MeasureHomes(uint16 uiWho, CArrayTemplate<uint16>* pauiLongest);

protected:
	int32	GetRideFor(uint16 uiWho, SPlace sGoal, SInt32Vec2 sFrom, int32 iRide);
	int32	GetFarForThem(uint16 uiWho, SPlace sGoal, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk);
	int32	GetFarByCar(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iFar);
};


#endif // __CITY_WAY_TIMES_H__

