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
#ifndef __CITY_RIDES_H__
#define __CITY_RIDES_H__
#include "CityPlaces.h"
#include "CityRailway.h"
#include "CityTraffic.h"


#define RIDE_ON_FOOT	0xffff		//In place of a line: from one stop to another near it.
#define RIDE_NEAREST	4			//How many stops are known for each game cell.
#define RIDE_FAR_NONE	0xffff
#define RIDE_FEET		2
#define RIDE_CLIMB		3			//How many turns there are on the way up to a platform: the bottom and the top of the stairs, and where they wait.
#define WALK_CELL_TICKS	26			//How long most take to walk along a game cell.


//Where people wait, get on and get off: by the kerb for a bus, or a platform for a train, with stairs up to it.
struct SRideStop
{
	SInt32Vec2	asFeet[RIDE_FEET];	//The game cells of the street that it's come to from: by a bus's doors, or by a platform's stairs.
	uint8		uiFeet;
	uint8		uiPlatform;	//0 if there's none, or 1 more than the way its trains go.
	uint16		uiStation;	//Of the city's, for a platform.
	uint8		uiFacing;	//ECitySide: the way that those who wait look.
	uint16		uiFirst;	//Of the game cells they stand in for a bus.
	uint16		uiCells;
};


//The best way there is from one stop to another.
struct SRideWay
{
	uint16		uiTicks;	//With the wait, RIDE_FAR_NONE if there's none.
	uint16		uiNext;		//The first stop it comes to where they get off, or that they walk to.
	uint16		uiLine;		//What gets them there, or RIDE_ON_FOOT.
};


//A stop that a game cell's near.
struct SRideNear
{
	uint16		uiStop;		//CITY_NONE if there's no other.
	uint16		uiFar;		//Game cells on foot.
};


//Where in a city can be got to by bus or train, and how: which stops are near, which lines go from each to where, and how long all
//of it takes, waiting too.  It's reckoned once, from how fast they usually get along while they run, and then only looked up.
//
//It also knows what's standing at each stop, and how many are aboard.
class CCityRides
{
protected:
	CCityLayout*					mpcLayout;		//NULL if nothing's ridden.
	CFootPaths*						mpcPaths;
	CCityTraffic*					mpcTraffic;
	CCityRailway*					mpcRailway;
	uint16							muiBusLines;	//The two lines after these are the railway's, one each way.
	uint16							muiFirstPlatform;	//Two of the stops for each station come after the buses' own.
	SInt32Vec2						msSize;
	CArrayTemplate<SRideStop>		masStops;
	CArrayTemplate<SInt32Vec2>		masCells;
	CArrayTemplate<SRideWay>		masWays;		//By the stop it's from, and then the one it's to.
	CArrayTemplate<SRideNear>		masNear;		//RIDE_NEAREST for each game cell, the nearest first.
	CArrayTemplate<uint8>			mauiAboard;		//By vehicle, the trains after the traffic's.
	int32							miMinute;		//Of the day.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCityMaker* pcCity, CFootPaths* pcPaths, CCityTraffic* pcTraffic, CCityRailway* pcRailway);
	CCityRailway*	GetRailway(void);
	size			NumTrains(void);
	void		SetMinute(int32 iMinute);

	size		NumStops(void) const;
	SRideStop*	GetStop(size uiStop);
	bool		IsByBusStop(SInt32Vec2 sCell);
	SInt32Vec2	GetFoot(size uiStop, SInt32Vec2 sNear);
	int32		NumTurns(size uiStop);
	SInt32Vec3	GetTurn(size uiStop, SInt32Vec2 sFoot, int32 iTurn, uint32 uiWho, SInt32Vec2 sKeep);
	SInt32Vec3	GetDoors(size uiStop, SInt32Vec2 sFoot, uint32 uiWho, SInt32Vec2 sKeep);
	SRideWay*	GetWay(size uiFrom, size uiTo);

	int32		GetTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	int32		GetTicksNow(int32 iTicks);
	int32		FindStops(SInt32Vec2 sFrom, SInt32Vec2 sTo, uint16* puiFrom, uint16* puiTo);

	uint16		NumLines(void);
	bool		IsTrain(uint16 uiLine);
	uint16		GetFirstTrainLine(void);
	uint16		NumCalls(uint16 uiLine);
	uint16		FindCall(uint16 uiLine, uint16 uiStop);
	uint16		FindStop(uint16 uiLine, uint16 uiCall);
	uint16		GetPlatformLine(size uiStop);
	uint16		FindComingIn(uint16 uiLine);
	bool		IsOutOfCity(uint16 uiVehicle);
	uint16		GetCallNow(uint16 uiVehicle);
	uint16		FindPlatformNear(SInt32Vec2 sCell, SInt32Vec2* psFoot);
	int32		GetRideTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	bool		IsOver(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	uint16		FindStanding(uint16 uiLine, uint16 uiCall);
	uint16		FindBetween(uint16 uiLine, uint16 uiCall, uint16 uiCallTo, uint8 uiPeople);
	bool		IsStanding(uint16 uiVehicle);
	SInt32Vec2	GetLastStop(uint16 uiLine, uint16 uiVehicle, uint16 uiCall);
	bool		GetOn(uint16 uiVehicle, uint8 uiPeople);
	void		GetOff(uint16 uiVehicle, uint8 uiPeople);
	void		Hold(uint16 uiVehicle);
	int32		NumAboard(uint16 uiVehicle);

protected:
	void		AddStops(CCityMaker* pcCity);
	void		AddWaitingCells(SRideStop* psStop);
	void		AddPlatforms(void);
	void		AddFoot(SRideStop* psStop, bool bFirst);
	SInt32Vec2	GetPlatformCell(SRideStop* psStop, int32 iAcross, int32 iAlong);
	SInt32Vec3	GetPlatformPlace(SRideStop* psStop, int32 iAcross, int32 iAlong);
	void		AddNear(void);
	uint16		GetFarOnFoot(SRideStop* psStop);
	bool		IsTrainVehicle(uint16 uiVehicle);
	size		GetTrainOf(uint16 uiVehicle);
	uint8		GetHolds(uint16 uiVehicle);
	int32		GetBusTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	int32		GetTrainTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	bool		IsInService(uint16 uiVehicle);
	bool		IsBetween(uint16 uiVehicle, uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	void		AddNearStop(SInt32Vec2 sCell, uint16 uiStop, uint16 uiFar);
	void		AddRides(void);
	void		FindWays(void);
	SRideNear*	GetNear(SInt32Vec2 sCell);
};


#endif // __CITY_RIDES_H__

