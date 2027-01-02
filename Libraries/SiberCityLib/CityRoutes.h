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


//A way there might be out of a building to a street, or in from one: by a door, that may be of another building, or by any place along a wide one.
struct SRouteEnd
{
	uint16		uiDoor;			//CITY_NONE for someone who's on a street already.
	uint16		uiCrossing;		//CITY_NONE if none's gone over.
	bool		bBack;
	uint16		uiEscape;		//The fire escape that it's by, and not by a door, or CITY_NONE.
	SPlace		sInside;		//The two sides of the door.
	SInt32Vec2	sStreet;		//The game cell outside.
	int32		iFar;			//From the street to where they are, in fine cells: what it can't be less than until bWalked, and then by the way that's walked.
	bool		bWalked;
};


#define ROUTE_RIDE_FAR	30		//Game cells.  Nobody waits for a bus or a train to go less far.


//How to get from one place in the city to another: through buildings, over the walkways between them, along streets
//and by bus or train.  Whoever's on foot goes up into a building and over its walkway where that's shorter than along the streets.
//The streets are looked through from every way out of the one building to every way into the other together (CFootPaths::FindWayBetween), with how far it is
//indoors to each, so that they go by the two that are the least far.  Indoors is in a straight line until the way that's walked is needed, as that takes long to
//find: that's never shorter, so once the best two are both by what's walked no other could be better.  Whoever drives or rides walks by those that are from where they get out.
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
	CArrayTemplate<SRouteEnd>		masOut;			//While a trip's planned: the ways out of where it's from,
	CArrayTemplate<SRouteEnd>		masIn;			//the ways in to where it goes,
	CArrayTemplate<SWayEnd>			masFrom;		//and where those are on the streets.
	CArrayTemplate<SWayEnd>			masTo;
	CFireEscapes					mcEscapes;
	CDoorDetours					mcDetours;

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRides* pcRides = NULL);

	void			Plan(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, bool bOnFoot = false, int32 iCellTicks = WALK_CELL_TICKS, bool bEscapes = false);
	void			AddClimb(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo);
	size			PlanDrive(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, SInt32Vec2 sGetIn, SInt32Vec2 sGetOut, bool bEscapes = false);
	void			PlanRest(CArrayTemplate<SRouteLeg>* pasLegs, size uiLeg, SPlace sTo, bool bOnFoot = true);
	bool			LeaveByEscape(CArrayTemplate<SRouteLeg>* pasLegs, size uiLeg, SPlace sFrom);
	CCityRides*		GetRides(void);
	CFireEscapes*	GetEscapes(void);
	size			NumCrossings(void) const;
	SRouteCrossing*	GetCrossing(size uiCrossing);
	SInt32Vec3		GetSpotOver(size uiCrossing, int32 iAcross);

protected:
	void			FindEnds(CArrayTemplate<SRouteEnd>* pasEnds, SPlace sPlace, bool bEscapes);
	static bool		IsOneDoor(CArrayTemplate<SRouteEnd>* pasEnds);
	void			AddDoors(CArrayTemplate<SRouteEnd>* pasEnds, SPlace sPlace, int32 iBefore, uint16 uiCrossing, bool bBack);
	SRouteEnd*		AddEnd(CArrayTemplate<SRouteEnd>* pasEnds, uint16 uiCrossing, bool bBack, int32 iFar, bool bWalked);
	bool			Measure(CArrayTemplate<SRouteEnd>* pasEnds, size uiEnd, SPlace sPlace);
	void			SetDoor(SRouteEnd* psEnd, uint16 uiDoor, int32 iAlong);
	int32			FindShortest(SPlace sFrom, SPlace sTo, SRouteEnd** ppsOut, SRouteEnd** ppsIn);
	static void		FindStreets(CArrayTemplate<SRouteEnd>* pasEnds, CArrayTemplate<SWayEnd>* pasDest);
	int32			FindOver(SPlace sFrom, SPlace sTo, uint16* puiCrossing, bool* pbBack);
	int32			GetFarOver(uint16 uiCrossing, bool bBack, SPlace sFrom);
	void			GoStraight(SRouteEnd* psEnd, SPlace sPlace, bool bOut);
	SInt32Vec2		FindSeen(SRouteEnd* psEnd, bool bOut);
	int32			FindOnLine(SStreetDoor* psDoor, SInt32Vec2 sFine, SInt32Vec2 sSeen);
	SPlace			GetInside(uint16 uiDoor);
	void			AddWayOut(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SRouteEnd* psOut);
	void			AddWayIn(CArrayTemplate<SRouteLeg>* pasDest, SRouteEnd* psIn, SPlace sTo);
	SPlace			AddWayOver(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, uint16 uiCrossing, bool bBack);
	SRouteLeg*		AddLeg(CArrayTemplate<SRouteLeg>* pasDest, ERouteLeg eKind, SPlace sFrom, SPlace sTo);
	void			AddTrip(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, bool bOnFoot, bool bEscapes);
	bool			FindRide(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalked, uint16* puiStop, uint16* puiStopTo);
	void			AddRides(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, uint16 uiStop, uint16 uiStopTo, bool bEscapes);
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

