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
#ifndef __WAY_POINTS_H__
#define __WAY_POINTS_H__
#include "BaseLib/StdRandom.h"
#include "WayRooms.h"


class CCityRides;
class CCitySimulation;
class CCityTraffic;
class CCityWalkers;
struct SCityTrip;
struct SCityVehicle;
struct SDriveWay;


//How somebody gets to a point of their way from the one before it.
enum EWayKind
{
	WY_Street,		//On foot out of doors, up to a platform, and to what they drive.
	WY_Indoors,		//And over a walkway.
	WY_Climb,
	WY_Ride,
	WY_Drive,
	WY_Unknown,		//It hasn't been found, and may not be straight there.
	WY_Max,
};


struct SWayPoint
{
	SInt32Vec3	sPlace;		//In WALK_UNITS: where their feet are, or the road under what they're in.
	int16		iStorey;
	uint8		uiKind;		//EWayKind.
	bool		bAway;		//They're out of the city between the one before it and this.
};


//One leg of a trip, or all that a vehicle does.
struct SWayPart
{
	uint8		uiKind;		//EWayKind of most of it.
	bool		bStraight;	//There's no way to be found, so it's only from its one end to its other.
	size		uiFrom;		//The point that it begins at, which is the last one of the part before it,
	size		uiTo;		//and the one that it ends at.
	int32		iLength;	//In WALK_UNITS, but for what's out of the city.
};


//The way that somebody has still to go, or a vehicle, from where they are to where they want to be: for a debug view, and never for them to go by.
//
//The leg that they're on is by the steps that they hold.  Those after it aren't found until they get there, so they're found here in the same way,
//and kept until the trip's another.  It can turn out different by then, as how many are on a stair or trouble in a street can change it.
//Whatever only drives about chooses as it goes, and has no more of a way than its next lane.  A bus has one to its next stop.
//
//It only reads the city, and is only asked between its ticks.
class CWayPoints
{
protected:
	CCitySimulation*			mpcSimulation;
	CCityWalkers*				mpcWalkers;
	CCityTraffic*				mpcTraffic;
	CRandom						mcRandom;		//Its own: the city's goes on as it would.
	SCityWalker					msLater;		//Somebody with one leg at a time of who's asked about.
	CArrayTemplate<SWayPoint>	masPoints;
	CArrayTemplate<SWayPart>	masParts;
	uint16						muiWho;			//Whose masRoute is, or BEHAVIOUR_NONE,
	uint16						muiRoute;		//and the leg of it that they were on.
	CArrayTemplate<SRouteLeg>	masRoute;
	CArrayTemplate<SWayPoint>	masLater;		//All after that leg.
	CArrayTemplate<SWayPart>	masLaterParts;	//Their points are counted from the end of that leg.
	int32						miFound;		//How often those have been.

public:
	void		Init(CCitySimulation* pcSimulation);
	void		Kill(void);

	void		Clear(void);
	void		FindPerson(uint16 uiWho);
	void		FindOwned(uint16 uiVehicle);
	void		FindVehicle(uint16 uiTraffic);

	size		NumPoints(void) const;
	SWayPoint*	GetPoint(size uiPoint);
	size		NumParts(void) const;
	SWayPart*	GetPart(size uiPart);
	int32		GetLength(void);
	int32		NumFound(void) const;

protected:
	void		Add(SInt32Vec3 sPlace, int32 iStorey, EWayKind eKind, bool bAway = false);
	void		BeginPart(EWayKind eKind);
	void		EndPart(void);
	SInt32Vec3	GetOnGround(SInt32Vec2 sPlace);
	SInt32Vec3	GetSpot(SCityWalker* psWalker, SPlace sPlace);
	SInt32Vec3	GetPlaceSpot(SPlace sPlace);

	bool		AddAboard(SCityWalker* psWalker);
	void		AddNow(SCityWalker* psWalker, uint16 uiWho);
	void		AddAllLater(SCityWalker* psWalker, uint16 uiWho);
	bool		IsLaterKept(SCityWalker* psWalker, uint16 uiWho);
	void		AddLater(SCityWalker* psWalker, uint16 uiWho, SRouteLeg* psLeg);
	void		AddStraight(EWayKind eKind, SPlace sTo);
	void		AddSteps(SCityWalker* psWalker, size uiFrom);
	void		AddClimb(CArrayTemplate<SInt32Vec3>* pasClimb, size uiFrom, int32 iStorey);

	CCityRides*	GetRides(void);
	void		AddUpToRide(SCityWalker* psWalker, uint16 uiWho, int32 iFrom);
	void		AddDownFromRide(SCityWalker* psWalker, uint16 uiWho, int32 iFrom);
	void		AddRide(SCityWalker* psWalker, uint16 uiWho);
	void		AddRestOfRide(SCityWalker* psWalker, uint16 uiWho);
	void		AddByTrain(SCityWalker* psWalker, uint16 uiWho);
	void		AddBusLanes(uint16 uiLine, uint16 uiLane, int32 iAlong, uint16 uiCallTo, EWayKind eKind);

	void		AddToVehicle(uint16 uiPlace, int32 iFrom);
	void		AddFromVehicle(SCityWalker* psWalker, uint16 uiPlace, int32 iFrom);
	void		AddDrive(SCityWalker* psWalker);
	void		AddParked(uint16 uiPlace);
	void		AddOffRoad(SDriveWay* psWay, int32 iFrom);
	void		AddTripLanes(const uint16* puiLanes, int32 iAt, uint16 uiLane, int32 iAlong, uint16 uiTo);
	void		AddTraffic(SCityVehicle* psVehicle, uint16 uiCallTo);
	void		AddTrip(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void		AddAbout(SCityVehicle* psVehicle);

	SInt32Vec3	GetOnLane(uint16 uiLane, int32 iAlong);
	void		AddLane(uint16 uiLane, int32 iFrom, int32 iTo, EWayKind eKind);
	void		AddAcross(uint16 uiLane, uint16 uiNext, int32 iFrom, EWayKind eKind);
};


EWayKind	GetLegKind(uint8 uiLeg);
const char*	GetWayKindName(uint8 uiKind);


#endif // __WAY_POINTS_H__

