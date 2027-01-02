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
#ifndef __WALKER_LIFTS_H__
#define __WALKER_LIFTS_H__
#include "LiftCars.h"
#include "CityUnits.h"
#include "BaseLib/ArrayTemplate.h"


class CFileReader;
class CFileWriter;
class CCityWalkers;
struct SCityWalker;
struct SIndoorStep;


//Somebody who's on their way into a lift, or out of it, while nobody else is in their way.
struct SLiftWalk
{
	uint16		uiCore;		//Whose it is, and
	int32		iStorey;	//which storey's doors they're at.
	bool		bOut;
	bool		bStands;	//Neither: they're where they stand in one of its cars.
	uint16		uiCar;		//That car, in which they're seen all the way, and iStorey's the one that it was at last.  LIFT_CAR_NONE if nobody watches it.
	SInt32Vec3	sPlace;		//In WALK_UNITS.
};


//Whoever goes by lift: waiting for one and making way at its door, or taking the stair instead.
class CWalkerLifts
{
protected:
	CCityWalkers*				mpcWalkers;	//Whose it is.  It has this.
	CLiftCars					mcLiftCars;
	CArrayTemplate<SIndoorStep>	masByStair;	//A way without a lift.

public:
	void			Init(CCityWalkers* pcWalkers);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			TellDoors(SCityWalker* psWalker);
	SIndoorStep*	Find(SCityWalker* psWalker);
	bool			IsHeldAt(SCityWalker* psWalker);
	bool			WaitAtPlace(SCityWalker* psWalker);
	bool			IsAt(SCityWalker* psWalker);
	bool			IsBehind(SCityWalker* psWalker, uint16 uiBy);
	bool			StepOut(SCityWalker* psWalker);
	bool			FindIn(uint16 uiWho, int32 iEarly, SLiftWalk* psDest);
	bool			IsWatched(uint16 uiCore);
	bool			IsInCar(uint16 uiWho);
	CLiftCars*		GetCars(void);
	void			Call(SCityWalker* psWalker);
	void			Ride(SCityWalker* psWalker);
	void			Tick(void);
	bool			IsBy(uint16 uiWho);

protected:
	bool			TakeRoomOut(SCityWalker* psWalker);
	void			HoldPlaces(SCityWalker* psWalker, int32 iTo);
	bool			GoByStair(SCityWalker* psWalker, SIndoorStep* psLift);
	int32			GetWalkFar(SCityWalker* psWalker, SIndoorStep* psStep);
	bool			ShowInCar(uint16 uiWho, SLiftWalk* psDest);
};


#endif // __WALKER_LIFTS_H__

