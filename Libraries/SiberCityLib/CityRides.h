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
#include "CityTraffic.h"


#define RIDE_ON_FOOT	0xffff		//In place of a line: from one stop to another near it.
#define RIDE_NEAREST	4			//How many stops are known for each game cell.
#define RIDE_FAR_NONE	0xffff
#define WALK_CELL_TICKS	26			//How long most take to walk along a game cell.


//Where people wait, get on and get off.
struct SRideStop
{
	SInt32Vec2	sCell;		//By the doors.
	uint8		uiFacing;	//ECitySide: the way that those who wait look.
	uint16		uiFirst;	//Of the game cells they stand in.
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


//Where in a city can be got to by bus, and how: which stops are near, which lines go from each to where, and how long all
//of it takes, waiting too.  It's reckoned once, from how fast buses usually get along, and then only looked up.
//
//It also knows what's standing at each stop, and how many are aboard.
class CCityRides
{
protected:
	CCityTraffic*					mpcTraffic;		//NULL if nothing's ridden.
	SInt32Vec2						msSize;
	CArrayTemplate<SRideStop>		masStops;
	CArrayTemplate<SInt32Vec2>		masCells;
	CArrayTemplate<SRideWay>		masWays;		//By the stop it's from, and then the one it's to.
	CArrayTemplate<SRideNear>		masNear;		//RIDE_NEAREST for each game cell, the nearest first.
	CArrayTemplate<uint8>			mauiAboard;		//By vehicle.
	SInt32Vec2						msFrom;			//Where maiTicks are from.
	CArrayTemplate<int32>			maiTicks;		//To each stop.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCityMaker* pcCity, CFootPaths* pcPaths, CCityTraffic* pcTraffic);

	size		NumStops(void) const;
	SRideStop*	GetStop(size uiStop);
	SInt32Vec2	GetWaitingCell(size uiStop, uint32 uiWho);
	SRideWay*	GetWay(size uiFrom, size uiTo);

	int32		GetTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	int32		FindStops(SInt32Vec2 sFrom, SInt32Vec2 sTo, uint16* puiFrom, uint16* puiTo);

	uint16		FindCall(uint16 uiLine, uint16 uiStop);
	uint16		FindStop(uint16 uiLine, uint16 uiCall);
	int32		GetRideTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	uint16		FindStanding(uint16 uiLine, uint16 uiCall);
	uint16		FindBetween(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	bool		IsStanding(uint16 uiVehicle);
	SInt32Vec2	GetLastStop(uint16 uiLine, uint16 uiVehicle, uint16 uiCall);
	bool		GetOn(uint16 uiVehicle);
	void		GetOff(uint16 uiVehicle);
	void		Hold(uint16 uiVehicle);
	int32		NumAboard(uint16 uiVehicle);

protected:
	void		AddStops(CCityMaker* pcCity, CFootPaths* pcPaths);
	void		AddWaitingCells(SRideStop* psStop, CCityLayout* pcLayout, CFootPaths* pcPaths);
	void		AddNear(CFootPaths* pcPaths);
	void		AddNearStop(SInt32Vec2 sCell, uint16 uiStop, uint16 uiFar);
	void		AddRides(void);
	void		FindWays(void);
	void		MeasureFrom(SInt32Vec2 sFrom);
	SRideNear*	GetNear(SInt32Vec2 sCell);
};


#endif // __CITY_RIDES_H__

