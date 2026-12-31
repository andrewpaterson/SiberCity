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
#ifndef __RIDE_WAYS_H__
#define __RIDE_WAYS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


class CCityRides;
class CRideStops;
struct SRideStop;


#define RIDE_ON_FOOT	0xffff		//In place of a line: from one stop to another near it.
#define RIDE_NEAREST	4			//How many stops are known for each game cell.
#define RIDE_FAR_NONE	0xffff
#define WALK_CELL_TICKS	26			//How long most take to walk along a game cell.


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


//The best way from each stop to every other, by bus, by train or on foot between two that are near, and which stops are near each game cell.
class CRideWays
{
protected:
	CCityRides*					mpcRides;	//Whose it is.  It has this.
	CRideStops*					mpcStops;
	CArrayTemplate<SRideWay>	masWays;	//By the stop it's from, and then the one it's to.
	CArrayTemplate<SRideNear>	masNear;	//RIDE_NEAREST for each game cell, the nearest first.
	SInt32Vec2					msSize;

public:
	void		Init(CCityRides* pcRides);
	void		Kill(void);

	void		Make(SInt32Vec2 sSize);

	SRideWay*	Get(size uiFrom, size uiTo);
	int32		GetTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	int32		FindStops(SInt32Vec2 sFrom, SInt32Vec2 sTo, uint16* puiFrom, uint16* puiTo);

protected:
	void		AddNear(void);
	void		AddNearStop(SInt32Vec2 sCell, uint16 uiStop, uint16 uiFar);
	uint16		GetFarOnFoot(SRideStop* psStop);
	SRideNear*	GetNear(SInt32Vec2 sCell);

	void		AddRides(void);
	void		FindWays(void);
};


#endif // __RIDE_WAYS_H__

