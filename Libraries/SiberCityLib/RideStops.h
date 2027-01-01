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
#ifndef __RIDE_STOPS_H__
#define __RIDE_STOPS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "RoomSpots.h"


class CCity;
class CCityRides;


#define RIDE_FEET		1
#define RIDE_CLIMB		3			//How many turns there are on the way up to a platform: the bottom and the top of the stairs, and where they wait.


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
	uint16		uiFirstSeat;	//Of those in its shelter.
	uint16		uiSeats;
};


//Where people get on and off in a city: every bus stop, and then the two platforms of each station.  Whoever waits stands in a game cell by the
//kerb, or goes up a platform's stairs.
class CRideStops
{
protected:
	CCityRides*					mpcRides;			//Whose it is.  It has this.
	CArrayTemplate<SRideStop>	masStops;
	CArrayTemplate<SInt32Vec2>	masCells;
	CArrayTemplate<SRoomSpot>	masSeats;
	uint16						muiFirstPlatform;	//Two of the stops for each station come after the buses' own.

public:
	void		Init(CCityRides* pcRides);
	void		Kill(void);

	void		Make(CCity* pcCity);

	size		NumStops(void) const;
	SRideStop*	Get(size uiStop);
	SRoomSpot*	GetSeat(size uiStop, uint16 uiSeat);
	uint16		GetFirstPlatform(void);

	SInt32Vec2	GetFoot(size uiStop);
	int32		NumTurns(size uiStop);
	SInt32Vec3	GetTurn(size uiStop, SInt32Vec2 sFoot, int32 iTurn, uint32 uiWho, SInt32Vec2 sKeep);
	SInt32Vec3	GetDoors(size uiStop, SInt32Vec2 sFoot, uint32 uiWho, SInt32Vec2 sKeep);
	SInt32Vec3	GetBusDoor(uint16 uiBus);
	SInt32Vec3	GetByBusDoor(uint16 uiBus);
	SInt32Vec2	GetPlatformCell(SRideStop* psStop, int32 iAcross, int32 iAlong);

	bool		IsByBusStop(SInt32Vec2 sCell);
	uint16		FindPlatformNear(SInt32Vec2 sCell, SInt32Vec2* psFoot);

protected:
	void		AddStops(CCity* pcCity);
	void		AddWaitingCells(SRideStop* psStop);
	void		AddSeats(CCity* pcCity, SRideStop* psStop);
	void		AddPlatforms(void);
	void		AddFoot(SRideStop* psStop);

	SInt32Vec3	GetPlatformPlace(SRideStop* psStop, int32 iAcross, int32 iAlong);
};


#endif // __RIDE_STOPS_H__

