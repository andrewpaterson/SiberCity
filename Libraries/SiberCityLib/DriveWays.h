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
#ifndef __DRIVE_WAYS_H__
#define __DRIVE_WAYS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "CityFormat.h"
#include "CityUnits.h"


class CCityMaker;
class CCityTraffic;
class CFootPaths;


#define DRIVE_WAY_POINTS	24
#define DRIVE_LONGER(i)		((i) * 5 / 4)			//Ticks: than the lanes say, with the lights and whoever's in the way.
#define DRIVE_AS_WALKED(i)	((i) * 2 / 5)			//Ticks on foot that so many in a seat are no worse than.
#define DRIVE_LANES_MOST	96		//That a vehicle goes along from one place to another.
#define DRIVE_LEAVES		(2 * TRAFFIC_CELL)		//How far before its way in something leaves its lane, or past it if it backs in from there.
#define DRIVE_JOINS			(3 * TRAFFIC_CELL / 2)	//How far past its way out it's in the lane.


//The corners of a way that's driven off the road, from one end to the other.  They're rounded, but for one where it stops and goes on
//backwards.
struct SDriveWay
{
	int32		iPoints;
	SInt32Vec2	asPoints[DRIVE_WAY_POINTS];
	int32		aiRound[DRIVE_WAY_POINTS];	//How far from each it begins to turn.
	int32		iLength;
	int32		iBack;			//How far along it goes backwards from.
	int32		iBackEnd;		//And until where.
	int32		iKerb;			//Out: how far along it is when it's just before the pavement, or before the road if there's none.  In: when it's off the
								//road,
	int32		iOver;			//and when it's all over the pavement.
};


//How a place to park is come to from the road.
struct SDriveEnd
{
	uint16		uiLane;			//The lane by it.  CITY_NONE if nothing can be driven there.
	bool		bKerb;			//It's at the lane's own kerb,
	bool		bInRoad;		//and whatever stops there stands in the lane, for the others to go round it.
	bool		bBacked;		//It's backed into all of the way from the road.
	int32		iAlong;			//How far along the lane it is, or its way in.
	int32		iAside;			//How far to the lane's left, at a kerb.
	int32		iTicks;			//How long it takes to be off the road or on it.
};


//How a vehicle that stands in a place is walked to.
struct SDriveFoot
{
	SInt32Vec2	sCell;			//The game cell of the pavement that it's walked to from,
	int32		iTurns;			//and how many turns there are from there, with the one at its door.
};


//What was passed on the way from a place to the road.
struct SDriveWalk
{
	uint8		uiSide;			//That the road's on.
	bool		bStraight;		//It's straight in front of the place.
	int32		iCells;
	int32		iPavement;		//How many of those are pavement.
};


//How vehicles get about: from each place to park to the lane that goes by it, and along the lanes from there to another place's.  It
//only reads the city.  Where a road goes out of the city it can be left by one side and come back to by the other.  Which way there is off the road is found once for all of the places, from the kerbs back into the lots.
//
//Only the thread that runs the city may ask for a route or whether there's room, as what they work it out with is kept here.
class CDriveWays
{
protected:
	CCityMaker*					mpcCity;
	CCityTraffic*				mpcTraffic;		//Whose lanes they are.
	CFootPaths*					mpcPaths;
	CArrayTemplate<SDriveEnd>	masEnds;		//By place.
	CArrayTemplate<SDriveFoot>	masFeet;		//The same.
	CArrayTemplate<uint8>		mauiToRoad;		//By game cell: a bit for each ECitySide that's nearer the road.  None if nothing's driven there.
	CArrayTemplate<uint16>		mauiFar;		//And how many game cells that is, while they're found.
	CArrayTemplate<uint8>		mauiFree;		//By game cell: 0 until it's looked at, 1 if a vehicle fits there and 2 if it doesn't.
	CArrayTemplate<uint8>		mauiOpen;		//By game cell: a bit for each ECitySide that's been looked at, and DRIVE_OPEN_SHIFT up those that are open.
	CArrayTemplate<uint8>		mauiLots;		//By lot: 1 if there's a place in it.
	CArrayTemplate<SInt32Vec2>	masCells;
	CArrayTemplate<int32>		maiTicks;		//By lane, while a route's found.
	CArrayTemplate<uint16>		mauiBefore;

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCityMaker* pcCity, CCityTraffic* pcTraffic, CFootPaths* pcPaths);

	SDriveEnd*	GetEnd(size uiPlace);
	bool		IsKerbFree(uint16 uiLane, int32 iFrom, int32 iTo);
	bool		IsReached(uint16 uiPlace);
	CCityMaker*	GetCity(void);
	int32		GetTicks(uint16 uiFrom, uint16 uiTo);
	int32		FindRoute(uint16 uiLane, int32 iAlong, uint16 uiTo, uint16* pauiLanes);
	bool		FindWayOut(uint16 uiPlace, SDriveWay* psDest);
	bool		FindWayIn(uint16 uiPlace, SDriveWay* psDest);
	SDriveFoot*	GetFoot(uint16 uiPlace);
	SInt32Vec3	GetFootTurn(uint16 uiPlace, int32 iTurn);
	int32		GetTrouble(uint16 uiFrom, uint16 uiTo, SInt32Vec2 sFrom, SInt32Vec2 sTo);
	bool		IsWalkShort(uint16 uiPlace, SInt32Vec2 sTo);
	SInt32Vec3	GetVehicleAt(uint16 uiPlace);
	void		GetSpot(SDriveWay* psWay, int32 iAlong, SInt32Vec2* psPlace, SInt32Vec2* psHeading);

protected:
	void		TakePlaces(void);
	void		FindFeet(void);
	bool		FindFootAtKerb(uint16 uiPlace, SDriveFoot* psDest);
	bool		FindFootOfWay(uint16 uiPlace, SDriveFoot* psDest);
	void		FindFromRoads(void);
	void		AddKerbs(uint16 uiLane);
	bool		FindKerbLane(SParkingPlace* psPlace, SDriveEnd* psEnd);
	bool		FindInRoad(SParkingPlace* psPlace, SDriveEnd* psEnd);
	bool		FindWays(uint16 uiPlace, SDriveEnd* psEnd);
	bool		HasRoomToBack(SDriveEnd* psEnd);
	bool		FindLaneBeside(SInt32Vec2 sPlace, ECitySide eToRoad, SDriveEnd* psEnd);
	bool		IsRoom(int32 x, int32 y);
	bool		IsOpen(SInt32Vec2 sFrom, ECitySide eSide);
	bool		FindOpen(SInt32Vec2 sFrom, ECitySide eSide);
	bool		HasThing(int32 iFineX, int32 iFineY);
	uint8*		GetToRoad(SInt32Vec2 sCell);
	bool		IsDriven(SInt32Vec2 sCell);
	bool		IsBeside(SInt32Vec2 sCell, uint8 uiSide);
	bool		IsPavement(SInt32Vec2 sCell);
	uint8		PickSide(SInt32Vec2 sCell, uint8 uiAlong, bool bTurns);
	int32		FindMiddle(SInt32Vec2 sCell, uint8 uiAlong);
	bool		WalkToRoad(uint16 uiPlace, SDriveWay* psDest, SDriveWalk* psWalk);
	void		AddPoint(SDriveWay* psWay, SInt32Vec2 sPoint);
	void		Finish(SDriveWay* psWay);
	SInt32Vec2	GetFront(SParkingPlace* psPlace);
	int32		GetLaneTicks(uint16 uiLane, int32 iFar);
	void		TryLane(uint16 uiBefore, uint16 uiLane, int32 iTicks);
	void		TryLanesAfter(uint16 uiLane, int32 iTicks);
	void		TryLanesBack(uint16 uiLane, int32 iTicks);
};


#endif // __DRIVE_WAYS_H__

