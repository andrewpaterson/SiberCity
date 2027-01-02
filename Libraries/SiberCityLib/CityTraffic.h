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
#ifndef __CITY_TRAFFIC_H__
#define __CITY_TRAFFIC_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/StdRandom.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "BusRounds.h"
#include "CityFormat.h"
#include "DriveWays.h"
#include "FootPaths.h"
#include "VehicleKinds.h"
#include "TrafficNetwork.h"
#include "TrafficLights.h"
#include "TrafficPeople.h"
#include "TrafficBuses.h"
#include "TrafficTrips.h"
#include "TrafficUrgent.h"
#include "TrafficOvertaking.h"
#include "TrafficWeaving.h"


class CFileReader;
class CFileWriter;
class CCity;


#define TRAFFIC_STREET_SPEED	112
#define TRAFFIC_VEHICLES_MOST		1000

#define TRAFFIC_BRAKE	4		//How much slower one can be the tick after.
#define URGENT_PACE		150		//How fast one goes that has its lights on, of 100 as others of its kind do.


struct SCityVehicle
{
	uint8		uiKind;			//EVehicleKind.
	uint8		uiColour;		//Which of its kind's.
	uint8		uiHeading;		//Of VEHICLE_HEADINGS.
	bool		bCrossing;		//It's in a junction, between uiLane and uiNext.
	bool		bLetIn;			//It has the next junction's leave to cross it.
	bool		bMakesWay;		//It's to one side of its lane, or on its way back, as one with its lights on goes past.  Or it's that one.
	bool		bSlows;			//It went slower the last tick than the one before.
	bool		bFlees;			//The police are after it, and it goes as they do with their lights on.
	bool		bOffRoad;		//It's on its trip's way off the road, whether it's in a lane's line too or not.
	bool		bChangesLane;	//It's in its lane's line, but still on its way over from the other.
	uint16		uiLane;			//CITY_NONE: it isn't in the city.
	uint16		uiNext;			//The lane it takes at the end of this one, or the slip road it leaves the motorway by, CITY_NONE if it leaves the
								//city there.
	uint16		uiAhead;		//Who's in front of it and behind it in its lane.
	uint16		uiBehind;
	uint16		uiLeaving;		//The junction it's still partly in, or CITY_NONE.
	int32		iAlong;			//How far its middle is along the lane, or the way across the junction.
	int32		iWay;			//How long that way is, once it has leave to cross.
	int32		iSpeed;			//A tick.
	int32		iWaited;		//How many ticks it has stood at a junction whose light it has.
	int32		iPace;
	int32		iAside;			//How far to its lane's left it is: while it moves over to it from another, makes way or stands at a stop.
	SInt32Vec3	sPlace;			//Its middle, on the road's surface.
	uint16		uiLine;			//The bus line it's on, one way along it.  CITY_NONE if it goes where it likes.
	uint16		uiCall;			//The stop it comes to next or stands at, in the line's order, or as many as there are.
	int32		iStands;		//Ticks until it goes on from the stop, or comes back into the city.
	int32		iStood;			//How long it has stood there.
	uint8		uiService;		//EBusService.
	uint8		uiPad;
	uint16		uiCallOnly;		//Where an empty one stands all the same, or CITY_NONE.
	uint16		uiTrip;			//Its own trip, or CITY_NONE if it just drives about.
	uint8		uiWeaves;		//EWeaving.
	uint8		uiPadWeaves;
	uint16		uiShaken;		//Ticks more that it stands by where it has hit somebody, once it has stopped there.
	uint8		uiLetBefore;	//How many scooters have come into the line right before it as it stood, since it came onto the lane.
	uint8		uiPadEnd;
};

DATA_OF_FIXED_WIDTH(SCityVehicle, 80);


//The traffic of a city: vehicles that come in by the roads that leave it, drive about on the left and leave again.
//
//Each keeps behind the one ahead, and stops at a junction until it has leave to cross: its light is green, nobody is on
//the crossings it goes over, no one else in the junction is in its way and there's room where it's going.  So nothing
//ever stops in a junction.  One that has waited long for a gap, as to turn right over the traffic coming the other way, is
//let go first by those it's waiting for.
//
//It only reads the city, and the same city always has the same traffic.
class CCityTraffic
{
protected:
	CCity*								mpcCity;
	CFootPaths*							mpcPaths;
	CRandom								mcRandom;
	CArrayTemplate<SCityVehicle>		masVehicles;
	int32								miTick;
	int32								miMinute;		//Of the day.
	bool								mbEverywhere;	//They go about every road, and don't only pass by on the motorway.
	CTrafficNetwork						mcNetwork;
	CTrafficLights						mcLights;
	CTrafficPeople						mcPeople;
	CTrafficBuses						mcBuses;
	CTrafficTrips						mcTrips;
	CTrafficUrgent						mcUrgent;
	CTrafficWeaving						mcWeaving;
	CTrafficOvertaking					mcOvertaking;

public:
	void				Init(void);
	void				Kill(void);

	void				Make(CCity* pcCity, CFootPaths* pcPaths, size uiMost, int32 iMinute = 12 * 60);
	void				GoOn(CCity* pcCity, CFootPaths* pcPaths, size uiMost, int32 iMinute, int32 iTick);
	bool				WriteChance(CFileWriter* pcFile);
	bool				ReadChance(CFileReader* pcFile);
	bool				Write(CFileWriter* pcFile);
	bool				Read(CFileReader* pcFile);		//Once it's made.
	void				FillStreets(size uiMost);
	void				SetMinute(int32 iMinute);
	void				Tick(void);

	CTrafficNetwork*	GetNetwork(void);
	CTrafficLights*		GetLights(void);
	CTrafficPeople*		GetPeople(void);
	CTrafficBuses*		GetBuses(void);
	CTrafficTrips*		GetTrips(void);
	CTrafficUrgent*		GetUrgent(void);
	CTrafficWeaving*	GetWeaving(void);
	CTrafficOvertaking*	GetOvertaking(void);
	CCity*				GetCity(void);
	CFootPaths*			GetPaths(void);
	CRandom*			GetRandom(void);
	int32				GetTick(void);

	size				NumVehicles(void) const;
	SCityVehicle*		GetVehicle(size uiVehicle);
	uint16				GetIndex(SCityVehicle* psVehicle);
	SCityVehicle*		NewVehicle(void);
	void				AddVehicle(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong);
	void				InsertVehicle(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong);
	void				PutInLine(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong);
	void				RemoveVehicle(SCityVehicle* psVehicle);

	bool				IsAbout(const SCityVehicle* psVehicle);
	bool				IsBus(SCityVehicle* psVehicle);
	bool				IsUrgent(const SCityVehicle* psVehicle);
	bool				IsTurning(SCityVehicle* psVehicle);
	bool				IsOnMotorway(SCityVehicle* psVehicle);
	ECitySide			GetSideIn(SCityVehicle* psVehicle);
	ECitySide			GetSideOut(SCityVehicle* psVehicle);
	int32				GetQuicken(const SCityVehicle* psVehicle);
	int32				GetTurnSpeed(const SCityVehicle* psVehicle);

	bool				IsClearAt(uint16 uiLane, int32 iAlong, uint8 uiKind);
	bool				HasRoom(uint16 uiLane, int32 iLength);
	bool				CanMoveOver(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong);
	int32				NumInLane(uint16 uiLane);

	void				PickNext(SCityVehicle* psVehicle);
	void				Drive(SCityVehicle* psVehicle);
	void				MoveOn(SCityVehicle* psVehicle);
	void				Leave(SCityVehicle* psVehicle);
	void				SetPlace(SCityVehicle* psVehicle);

protected:
	void				AddVehicles(size uiMost);
	bool				IsPassing(SCityVehicle* psVehicle);
	int32				NumMayComeIn(void);
	int32				GetWayInWeight(STrafficLane* psLane);
	void				ComeIn(SCityVehicle* psVehicle);
	uint16				PickSlip(uint16 uiLane, int32 iAlong);
	bool				MoveOver(SCityVehicle* psVehicle);

	int32				GetRoom(SCityVehicle* psVehicle);
	int32				GetRoomAhead(SCityVehicle* psVehicle);
	int32				GetRoomToLetIn(SCityVehicle* psVehicle);
	int32				GetRoomKept(SCityVehicle* psVehicle);
	bool				AskToCross(SCityVehicle* psVehicle);
	bool				GetsClear(SCityVehicle* psVehicle);
	bool				IsTurnOfAnother(SCityVehicle* psVehicle);
	void				LetIn(SCityVehicle* psVehicle);
	void				GiveLeaveBack(SCityVehicle* psVehicle);
	void				TakeOut(uint16 uiJunction, SCityVehicle* psVehicle);

	bool				IsStraight(SCityVehicle* psVehicle, uint16 uiLane);
	int32				GetRoadHeight(SInt32Vec2 sPlace);
};


uint8	GetNearestHeading(int32 x, int32 y);
int32	GetSquareRoot(int32 iSquare);


#endif // __CITY_TRAFFIC_H__

