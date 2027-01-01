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
#ifndef __CITY_AIR_H__
#define __CITY_AIR_H__
#include "BaseLib/ConditionVariable.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/NativeThread.h"
#include "CityTraffic.h"
#include "StreetAir.h"


//All of a city's moving air: its wind, and what the traffic stirs in the street that's looked at.
//
//The next step of both is worked out by a thread of its own while this one is shown, so that a frame doesn't wait for it.  What's asked
//for only changes in MoveTo, and is the same with the thread as without.
class CCityAir
{
protected:
	CCityWind					mcWind;
	CStreetAir					mcStreet;
	CStreetAir					mcCalm;			//The same as mcStreet if there weren't any traffic,
	bool						mbCalm;			//if anybody wants to know.
	CCityGrid*					mpcGrid;		//Not held.
	int64						miStep;			//The street's, that's being worked out or has been.
	bool						mbStepped;		//Whether there is one yet.
	bool						mbWindStepped;	//The wind's next step is being worked out, or has been.
	SWindNow					msWeather;		//What the wind has from the next time that it's moved on.

	int32						miSteps;		//What the thread's asked for: so many of the street's steps, up to miStep,
	bool						mbWindStep;		//and whether to do one of the wind's.
	SInt32Vec2					msMiddle;
	CArrayTemplate<SAirPusher>	masPushers;

	bool						mbThreaded;
	CNativeThread				mcThread;
	CMutex						mcMutex;		//Of these two.
	CConditionVariable			mcChanged;
	bool						mbWork;
	bool						mbStop;

public:
	void			Init(CCityGrid* pcGrid, bool bThreaded = true);
	void			Kill(void);

	void			SetWeather(SWindNow sNow);		//Where the open wind goes and how hard it blows, from the next MoveTo on.
	void			MoveTo(int64 iMilliseconds, SInt32Vec2 sMiddle, CCityTraffic* pcTraffic);

	SFloat32Vec2	GetWind(SInt32Vec3 sPlace, int64 iMilliseconds);	//What the traffic stirs isn't in it.  At up to 10 seconds ago.
	SFloat32Vec2	GetAir(SInt32Vec3 sPlace, int64 iMilliseconds);		//It's in this, near the ground.  At the moment that it was last
																		//moved to.
	void			WantCalm(void);
	SFloat32Vec2	GetCalm(SInt32Vec3 sPlace, int64 iMilliseconds);	//GetAir without what the traffic stirs, once it's wanted.
	CCityWind*		GetCityWind(void);
	CStreetAir*		GetStreetAir(void);

	void			Work(void);

protected:
	SFloat32Vec2	GetOver(CStreetAir* pcStreet, SInt32Vec3 sPlace, int64 iMilliseconds);
	void			FindPushers(CCityTraffic* pcTraffic);
	void			DoSteps(void);
	void			Start(void);
	void			Wait(void);
};


#endif // __CITY_AIR_H__

