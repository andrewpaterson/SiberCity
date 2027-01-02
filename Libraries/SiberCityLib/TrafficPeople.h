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
#ifndef __TRAFFIC_PEOPLE_H__
#define __TRAFFIC_PEOPLE_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "CitySides.h"


class CFileReader;
class CFileWriter;
class CCityTraffic;
class CTrafficNetwork;
struct SCityVehicle;
struct STrafficJunction;


//Those on foot whom a city's traffic has to mind.  They ask before they step onto a crossing (CanCross), and don't get leave while a vehicle
//has it.  Whoever's running doesn't ask: they go as soon as none that's on its way would hit them (IsClear), and vehicles stop for
//whoever's in front of them (AddInRoad).
class CTrafficPeople
{
protected:
	CCityTraffic*				mpcTraffic;	//Whose it is.  It has this.
	CTrafficNetwork*			mpcNetwork;
	CArrayTemplate<SInt32Vec2>	masInRoad;	//Those who are in the road without having asked.

public:
	void		Init(CCityTraffic* pcTraffic);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	void		Clear(void);
	void		Add(SInt32Vec2 sCell, SInt32Vec2 sGoing);
	bool		CanCross(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	void		AddInRoad(SInt32Vec2 sPlace);
	SInt32Vec2	GetPlaceAhead(SCityVehicle* psVehicle, int32 iFar, int32 iWay, SInt32Vec2* psHeading);
	bool		IsStandingBetween(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	bool		IsStandingBy(SInt32Vec2 sPlace, int32 iFar);
	bool		IsClear(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace, int32 iAfter, bool bAnywhere, bool bStandingWait = false);
	int32		GetTicksUntilBy(SInt32Vec2 sPlace, int32 iMost, uint8* puiKind);
	int32		GetRoomTo(SCityVehicle* psVehicle);
	uint16		FindToHit(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace);
	bool		IsOver(SCityVehicle* psVehicle, SInt32Vec2 sPlace);
	bool		IsRunInto(SCityVehicle* psVehicle, int32 iFar, SInt32Vec2 sPlace);
	void		AddWaited(STrafficJunction* psJunction, ECitySide eSide);
	bool		IsAnybodyInRoad(void);
	bool		IsAnybodyNear(SInt32Vec2 sPlace, int32 iFar);
	void		ForgetWaits(void);

protected:
	int32		GetWayAhead(SCityVehicle* psVehicle);
	bool		IsCovering(SCityVehicle* psVehicle, int32 iFar, int32 iWay, SInt32Vec2 sPlace, int32 iBeside);
	bool		WouldHit(SCityVehicle* psVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace, int32 iAfter);
	int32		GetFarAhead(SCityVehicle* psVehicle, uint16 uiLane, int32 iBefore, SInt32Vec2 sPlace);
};


#endif // __TRAFFIC_PEOPLE_H__

