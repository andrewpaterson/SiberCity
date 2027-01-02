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
#ifndef __CITY_ROUTES_H__
#define __CITY_ROUTES_H__
#include "BaseLib/DataOnDisk.h"
#include "CityRides.h"
#include "DoorDetours.h"
#include "FireEscapes.h"
#include "IndoorWays.h"


//How a part of a trip is made.
enum ERouteLeg
{
	RL_Indoors,		//From one place in a building, or on its lot, to another.
	RL_Over,		//A walkway or a bridge.
	RL_Climb,		//In at a window from the street.
	RL_Escape,		//Out by a door upstairs and down a fire escape.
	RL_Street,
	RL_Ride,		//By bus or train.
	RL_Drive,		//In somebody's own vehicle.
};


struct SRouteLeg
{
	uint8		uiKind;		//ERouteLeg.
	bool		bBack;		//Over a crossing from its second end to its first.
	uint16		uiCrossing;	//Of CCityRoutes'.  CITY_NONE if it isn't over one.  Of its fire escapes if it's down one of those.
	uint16		uiLine;		//What's ridden, and from which of its calls to which.  Or the COwnedVehicles' number of what's driven, and from which place to
							//park to which.  CITY_NONE if it's neither.
	uint16		uiCall;
	uint16		uiCallTo;
	SPlace		sFrom;
	SPlace		sTo;		//On a street both are the middles of game cells.
};

DATA_OF_FIXED_WIDTH(SRouteLeg, 18);


//A walkway or a bridge that both ends can be walked to of.
struct SRouteCrossing
{
	SRoomCrossing	sCrossing;
	uint16			auiLots[2];
	SPlace			asPlaces[2];	//Just inside its doors.
	uint16			auiDoors[2];	//The doors to the street that whoever's only passing goes in and out by, or CITY_NONE if they can't: it's by the stairs and
									//the corridors that are everybody's.
	int32			iThrough;		//From the one door to the other over it, in fine cells,
	int32			iSaved;			//and how much shorter that is than along the streets.
};


//A way there might be out of a building to a street, or in from one: by a door, that may be of another building.
struct SRouteEnd
{
	uint16		uiDoor;			//CITY_NONE for someone who's on a street already.
	uint16		uiCrossing;		//CITY_NONE if none's gone over.
	bool		bBack;
	uint16		uiEscape;		//The fire escape that it's by, and not by a door, or CITY_NONE.
	SPlace		sInside;		//The two sides of the door, where it's nearest to them if it's a wide one.
	SInt32Vec2	sStreet;		//The game cell outside.
	int32		iFar;			//From the street to where they are, in fine cells,
	bool		bMeasured;		//by the way that's walked, not just reckoned.
	int32		iRound;			//How much longer the way along the streets is from there than it looks, once that is.
};


#define ROUTE_ENDS		32
#define ROUTE_DOORS		20		//Of those, how many can be by a building's own doors: one on columns has a gap between each two.
#define ROUTE_RIDE_FAR	30		//Game cells.  Nobody waits for a bus or a train to go less far.


//How to get from one place in the city to another: through buildings, over the walkways between them, along streets
//and by bus or train.  Whoever's on foot goes up into a building and over its walkway where that's shorter than along the streets.
//Which way is the shorter is reckoned, and only those that could be the shortest are looked for.
class CCityRoutes
{
protected:
	CCityGrid*						mpcGrid;
	CFootPaths*						mpcPaths;
	CIndoorWays*					mpcWays;
	CCityRides*						mpcRides;	//NULL if nobody rides.
	CArrayTemplate<SRouteCrossing>	masCrossings;
	CArrayTemplate<uint8>			mauiSides;		//For each of those, which of its sides each game cell's on (GetSideOf).
	CArrayTemplate<SInt32Vec2>		masWay;
	CFireEscapes					mcEscapes;
	CDoorDetours					mcDetours;

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRides* pcRides = NULL);

	void			Plan(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, bool bOnFoot = false, int32 iCellTicks = WALK_CELL_TICKS, bool bEscapes = false);
	void			AddClimb(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo);
	void			InsertDrive(CArrayTemplate<SRouteLeg>* pasDest, size uiAt, SInt32Vec2 sFrom, SInt32Vec2 sTo, SInt32Vec2 sGetIn, SInt32Vec2 sGetOut);
	bool			LeaveByEscape(CArrayTemplate<SRouteLeg>* pasLegs, size uiLeg, SPlace sFrom);
	CCityRides*		GetRides(void);
	CFireEscapes*	GetEscapes(void);
	size			NumCrossings(void) const;
	SRouteCrossing*	GetCrossing(size uiCrossing);
	SInt32Vec3		GetSpotOver(size uiCrossing, int32 iAcross);

protected:
	int32			FindEnds(SRouteEnd* pasEnds, SPlace sPlace, SPlace sOther, bool bEscapes);
	int32			FindOver(SPlace sFrom, SPlace sTo, uint16* puiCrossing, bool* pbBack);
	int32			FindShortest(SRouteEnd* pasOut, int32 iOuts, SPlace sFrom, SRouteEnd* pasIn, int32 iIns, SPlace sTo, int32 iOver, SRouteEnd** ppsOut, SRouteEnd** ppsIn);
	int32			GetLeastFar(SRouteEnd* psOut, SRouteEnd* psIn);
	int32			GetLikelyFar(SRouteEnd* psOut, SRouteEnd* psIn);
	int32			FindLikeliest(SRouteEnd* pasOut, int32 iOuts, SPlace sFrom, SRouteEnd* pasIn, int32 iIns, SPlace sTo);
	void			Measure(SRouteEnd* psEnd, SPlace sPlace, SInt32Vec2 sFar);
	int32			GetIndoorsFar(SRouteEnd* psOut, SRouteEnd* psIn);
	bool			IsByDoor(SRouteEnd* psEnd);
	void			SetByDoor(SRouteEnd* psEnd, SPlace sPlace, SPlace sOther, uint16 uiDoor);
	void			SetDoor(SRouteEnd* psEnd, SPlace sPlace, SPlace sOther, uint16 uiDoor);
	void			GoStraightOut(CArrayTemplate<SRouteLeg>* pasDest, size uiStreet, uint16 uiDoor);
	void			GoStraightIn(CArrayTemplate<SRouteLeg>* pasDest, size uiIndoors, uint16 uiDoor);
	int32			FindAlong(uint16 uiDoor, SInt32Vec2 sFine, SInt32Vec2 sStreet, SInt32Vec2 sFar, bool bOut);
	int32			FindOnLine(SStreetDoor* psDoor, SInt32Vec2 sFine, SInt32Vec2 sSeen);
	SPlace			GetInside(uint16 uiDoor);
	SPlace			AddWayOver(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, uint16 uiCrossing, bool bBack);
	int32			GetFarOver(uint16 uiCrossing, bool bBack, SPlace sFrom);
	int32			GetStreetFar(SRouteEnd* psOut, SRouteEnd* psIn);
	void			AddLeg(CArrayTemplate<SRouteLeg>* pasDest, ERouteLeg eKind, SPlace sFrom, SPlace sTo);
	void			AddStreet(CArrayTemplate<SRouteLeg>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo, bool bOnFoot, int32 iCellTicks);
	void			AddOver(CArrayTemplate<SRouteLeg>* pasDest, uint16 uiCrossing, bool bBack);

	void			FindThrough(CCityRooms* pcRooms, SRouteCrossing* psCrossing);
	int32			FindPublicDoor(CCityRooms* pcRooms, SPlace sPlace, uint16* puiDoor);
	int32			GetPublicFar(CCityRooms* pcRooms, SPlace sFrom, SPlace sTo);
	bool			GoThrough(CArrayTemplate<SRouteLeg>* pasDest);
	void			FindSides(size uiCrossing);
	int32			GetSideOf(size uiCrossing, SInt32Vec2 sCell);
	int32			GetLeastThrough(SRouteCrossing* psCrossing, bool bBack, SInt32Vec2 sFrom, SInt32Vec2 sTo);
	int32			GetWayFar(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	void			AddEscape(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, uint16 uiEscape);
};


SPlace	GetStreetPlace(SInt32Vec2 sCell);


#endif // __CITY_ROUTES_H__

