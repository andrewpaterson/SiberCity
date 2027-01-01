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
#include "DriveGround.h"
#include "DriveRoutes.h"
#include "DriveFeet.h"


class CCity;
class CCityTraffic;
class CFootPaths;


#define DRIVE_WAY_POINTS	24
#define DRIVE_LONGER(i)		((i) * 5 / 4)			//Ticks: than the lanes say, with the lights and whoever's in the way.
#define DRIVE_AS_WALKED(i)	((i) * 2 / 5)			//Ticks on foot that so many in a seat are no worse than.
#define DRIVE_LIKED(i)		((i) * 2)				//Ticks any other way that whoever has a car would sooner go by it than.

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
	bool		bOutside;		//It's beyond where the lane goes out of the city,
	uint16		uiFromLane;		//and what sets out from it comes in by this one.  It's the same one for any other,
	int32		iFromAlong;		//and so is how far along that is.
	int32		iAlong;			//How far along the lane it is, or its way in.
	int32		iAside;			//How far to the lane's left, at a kerb.
	int32		iTicks;			//How long it takes to be off the road or on it.
};


//What was passed on the way from a place to the road.
struct SDriveWalk
{
	uint8		uiSide;			//That the road's on.
	bool		bStraight;		//It's straight in front of the place.
	int32		iCells;
	int32		iPavement;		//How many of those are pavement.
};


//How vehicles get about.  This has the way from each place to park to the lane that goes by it, and back: it's found once for all of the places, and only reads
//the city.
//
//Its parts are what can be driven over off the road (CDriveGround), the lanes from one place to another (CDriveRoutes), and how whoever drives walks to where it
//stands (CDriveFeet).  Only the thread that runs the city may ask for a route or whether there's room, as what they work it out with is kept there.
class CDriveWays
{
protected:
	CCity*						mpcCity;
	CCityTraffic*				mpcTraffic;		//Whose lanes they are.
	CFootPaths*					mpcPaths;
	CArrayTemplate<SDriveEnd>	masEnds;		//By place.
	CArrayTemplate<uint16>		mauiFirstOf;	//By lane: the first of those that IsKerbFree looks at, or CITY_NONE,
	CArrayTemplate<uint16>		mauiNextOf;		//and by place, the next along the same lane.
	CDriveGround				mcGround;
	CDriveRoutes				mcRoutes;
	CDriveFeet					mcFeet;

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CCity* pcCity, CCityTraffic* pcTraffic, CFootPaths* pcPaths);

	size			NumEnds(void) const;
	SDriveEnd*		GetEnd(size uiPlace);
	bool			IsReached(uint16 uiPlace);
	bool			IsKerbFree(uint16 uiLane, int32 iFrom, int32 iTo);

	bool			FindWayOut(uint16 uiPlace, SDriveWay* psDest);
	bool			FindWayIn(uint16 uiPlace, SDriveWay* psDest);
	void			GetSpot(SDriveWay* psWay, int32 iAlong, SInt32Vec2* psPlace, SInt32Vec2* psHeading);

	CCity*			GetCity(void);
	CCityTraffic*	GetTraffic(void);
	CFootPaths*		GetPaths(void);
	CDriveGround*	GetGround(void);
	CDriveRoutes*	GetRoutes(void);
	CDriveFeet*		GetFeet(void);

protected:
	void		AddEnd(SDriveEnd* psEnd);
	bool		FindKerbLane(SParkingPlace* psPlace, SDriveEnd* psEnd);
	bool		FindInRoad(SParkingPlace* psPlace, SDriveEnd* psEnd);
	bool		FindOutside(SParkingPlace* psPlace, SDriveEnd* psEnd);
	bool		FindWays(uint16 uiPlace, SDriveEnd* psEnd);
	bool		FindLaneBeside(SInt32Vec2 sPlace, ECitySide eToRoad, SDriveEnd* psEnd);
	bool		HasRoomToBack(SDriveEnd* psEnd);
	SInt32Vec2	GetFront(SParkingPlace* psPlace);

	bool		WalkToRoad(uint16 uiPlace, SDriveWay* psDest, SDriveWalk* psWalk);
	void		AddPoint(SDriveWay* psWay, SInt32Vec2 sPoint);
	void		Finish(SDriveWay* psWay);
};


#endif // __DRIVE_WAYS_H__

