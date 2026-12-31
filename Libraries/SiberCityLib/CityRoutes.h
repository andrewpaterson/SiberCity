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
#include "CityRides.h"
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


//A walkway or a bridge that both ends can be walked to of.
struct SRouteCrossing
{
	SRoomCrossing	sCrossing;
	uint16			auiLots[2];
	SPlace			asPlaces[2];	//Just inside its doors.
};


//A way there might be out of a building to a street, or in from one: by a door, that may be of another building.
struct SRouteEnd
{
	uint16		uiDoor;			//CITY_NONE for someone who's on a street already.
	uint16		uiCrossing;		//CITY_NONE if none's gone over.
	bool		bBack;
	uint16		uiEscape;		//The fire escape that it's by, and not by a door, or CITY_NONE.
	SInt32Vec2	sStreet;		//The game cell outside.
	int32		iFar;			//From the street to where they are, in fine cells.
};


#define ROUTE_ENDS		8
#define ROUTE_RIDE_FAR	30		//Game cells.  Nobody waits for a bus or a train to go less far.


//How to get from one place in the city to another: through buildings, over the walkways between them, along streets
//and by bus or train.
//Which way is the shorter is reckoned, and looked for only where that says it's not by the nearest doors.
class CCityRoutes
{
protected:
	CCityGrid*						mpcGrid;
	CFootPaths*						mpcPaths;
	CIndoorWays*					mpcWays;
	CCityRides*						mpcRides;	//NULL if nobody rides.
	CArrayTemplate<SRouteCrossing>	masCrossings;
	CArrayTemplate<SInt32Vec2>		masWay;
	CFireEscapes					mcEscapes;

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
	int32			FindEnds(SRouteEnd* pasEnds, SPlace sPlace, bool bEscapes);
	bool			FindOver(SPlace sFrom, SPlace sTo, uint16* puiCrossing, bool* pbBack);
	SPlace			GetInside(uint16 uiDoor);
	SPlace			AddWayOver(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, uint16 uiCrossing, bool bBack);
	int32			GetFarOver(uint16 uiCrossing, bool bBack, SPlace sFrom);
	int32			GetStreetFar(SRouteEnd* psOut, SRouteEnd* psIn);
	void			AddLeg(CArrayTemplate<SRouteLeg>* pasDest, ERouteLeg eKind, SPlace sFrom, SPlace sTo);
	void			AddStreet(CArrayTemplate<SRouteLeg>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo, bool bOnFoot, int32 iCellTicks);
	void			AddOver(CArrayTemplate<SRouteLeg>* pasDest, uint16 uiCrossing, bool bBack);
	void			AddEscape(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, uint16 uiEscape);
};


SPlace	GetStreetPlace(SInt32Vec2 sCell);


#endif // __CITY_ROUTES_H__

