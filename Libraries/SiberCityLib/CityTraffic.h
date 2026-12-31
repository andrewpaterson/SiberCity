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
#include "BaseLib/StdRandom.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "BusRounds.h"
#include "CityFormat.h"
#include "DriveWays.h"
#include "FootPaths.h"


class CCityMaker;


#define TRAFFIC_CELL				(PATTERN_SIZE * WALK_UNITS)		//A game cell, in the units everything here is in.
#define TRAFFIC_STREET_SPEED	112
#define TRAFFIC_VEHICLES_MOST		1000
#define TRAFFIC_TRIPS_MOST			320		//Vehicles that can be on their way from one place to park to another at once.
#define TRAFFIC_LANES				2		//Each way, at most.
#define TRAFFIC_CROSSING_VEHICLES	8		//In a junction at once, at most.
#define VEHICLE_HEADINGS			12		//Ways a vehicle may point, clockwise from north, 30 degrees apart.
#define VEHICLE_HEADINGS_A_SIDE		(VEHICLE_HEADINGS / CS_Max)


//Those that also stand parked are first, in the order their props are.
enum EVehicleKind
{
	VK_Car,
	VK_Saloon,
	VK_Van,
	VK_Truck,
	VK_Police,
	VK_Bus,
	VK_Ambulance,
	VK_RubbishTruck,
	VK_ArmouredVan,		//The enforcers'.
	VK_Scooter,
	VK_TrainFront,		//Lengths of a train's cars, that aren't on the roads: the first has the driver's cab.
	VK_TrainMiddle,
	VK_TrainEnd,		//Of a car, with another behind it,
	VK_TrainStart,		//and of one with another before it.
	VK_TrainBack,

	VK_Max,
};


struct SVehicleKind
{
	const char*	szName;
	int32		iLength;		//The room it takes on the road.
	int32		iPace;			//Of 100: how fast it goes, against the road's usual.
	int32		iPick;			//Of 100 vehicles.
	int32		iLong;			//Fine cells.
	int32		iWide;
	int32		iHigh;
};


//Whether a bus takes people.
enum EBusService
{
	SV_Running,
	SV_LastRun,		//It only sets down whoever's in it.
	SV_Empty,		//It goes by every stop, but one that it may be on its way to.
	SV_In,			//It's put away, and isn't in the city.
};


//What a lane is part of.
enum ETrafficRoad
{
	TR_Street,		//An arterial or a street.
	TR_Motorway,
	TR_SlipUp,		//From a junction to the motorway.
	TR_SlipDown,
};


enum ETrafficLight
{
	TL_Green,
	TL_Amber,
	TL_Red,
};


//One lane from a junction, or the city's edge, to the next, along x or y.  Vehicles are on it in a line, by their
//middles.  The motorway's go right across the city, and a slip road's is beside the outer one for as long as it's level
//with it: there a vehicle moves over from one to the other.
struct STrafficLane
{
	uint16		uiFrom;			//Junctions.  CITY_NONE: it comes in from outside the city, or goes out of it.
	uint16		uiTo;
	uint8		uiSide;			//ECitySide: the way it goes.
	uint8		uiKind;			//ECityGround.
	uint8		uiLane;			//0 is by the kerb.
	uint8		uiRoad;			//ETrafficRoad.
	int32		iLength;
	SInt32Vec2	sStart;
	uint16		uiJoins;		//A slip road's: the motorway's lane it's beside, and how far along that its own start is.
	int32		iJoinsAt;
	uint16		uiFirst;		//The vehicle furthest along it, and the last to come onto it.  CITY_NONE if there are none.
	uint16		uiLast;
	int32		iLetIn;			//How far along it somebody waits to come into it from the side, and has for so long that they're let in.  INT32_MAX for nobody.
};


#define TRAFFIC_BRAKE	4		//How much slower one can be the tick after.
#define URGENT_PACE		150		//How fast one goes that has its lights on, of 100 as others of its kind do.


//Where roads meet: the square both cover, with the places people cross at its sides.
struct STrafficJunction
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sHalf;									//From its middle to its sides.
	bool		bLights;
	bool		bSlip;									//It's a slip road's, with no more of a crossing road than that.
	int32		iLightsAt;								//How far ahead of the others' its lights are, in ticks.
	int32		iMain;									//Ticks that the larger road's light is green for.
	bool		bMainAlongX;							//Its larger road is, whose light is green for longer.
	uint8		uiBuses;								//Whether buses are coming to it by that road, 1, and by the other, 2,
	uint8		uiComing;								//and whether anything is.
	uint8		uiUrgent;								//The same of those that have been called and have their lights on,
	uint8		uiUrgentNear;							//and of those of them that are nearly there.
	bool		bAsked;									//Somebody's waiting to go over one of its crossings, since its lights last let people.
	int32		iHeld;									//How long a light has stayed green for one.
	uint16		aauiIn[CS_Max][TRAFFIC_LANES];			//The lanes on each side of it that come in, and that go out.
	uint16		aauiOut[CS_Max][TRAFFIC_LANES];
	uint16		auiVehicles[TRAFFIC_CROSSING_VEHICLES];	//Those let in, until their backs are out of it.
	int32		iVehicles;
	int32		aaiPeople[CS_Max][2];					//How many people are on the crossing at each side, or have still to go
														//over it: where vehicles come in, and where they go out.
	int32		aiWaited[CS_Max];						//How long a vehicle has waited to go over it.
};


//How far something that's driven from one place to park to another has got.
enum ETripState
{
	TS_None,			//Nothing's driven.
	TS_ComingOut,
	TS_OnRoad,
	TS_GoingIn,
	TS_There,			//It's stopped, until whoever sent it says that it's done.
	TS_Standing,		//The same, but in the road, and the others go round it until it's sent somewhere else.
	TS_SettingOff,		//It's to go on from there.
};


//What a vehicle covers, along a lane from its start, and to the lane's left from its middle.
struct SLaneExtent
{
	int32	iBack;
	int32	iFront;
	int32	iRight;
	int32	iLeft;
};


//Whether a scooter goes past what stands or crawls before it.
enum EWeaving
{
	PW_None,
	PW_Past,			//It's beside its lane's line, and not in it.  Nobody in the line knows of it.
	PW_Back,			//It's in the line again, but still to one side until nothing's between.
};


struct SCityTrip
{
	uint16		uiFrom;			//Places to park, of the grid's.
	uint16		uiTo;
	uint8		uiState;		//ETripState.
	bool		bMarked;		//All of the way off the road is kept for it.
	bool		bOver;			//It has leave to go over the pavement.
	uint16		uiAt;			//Which of its lanes it's on.
	uint16		auiLanes[DRIVE_LANES_MOST];	//CITY_NONE after the last.
	SDriveWay	sWay;			//Off the road, out or in.
	int32		iGone;			//How far it is along that,
	int32		iCleared;		//and how much of it isn't kept for it any more.
	int32		iWaited;		//Ticks that it has stood for others to be out of its way, in or out.
};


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
	int32		iAside;			//How far to its lane's left it still is, while it moves over to it from another.
	SInt32Vec3	sPlace;			//Its middle, on the road's surface.
	uint16		uiLine;			//The bus line it's on, one way along it.  CITY_NONE if it goes where it likes.
	uint16		uiCall;			//The stop it comes to next or stands at, in the line's order, or as many as there are.
	int32		iStands;		//Ticks until it goes on from the stop, or comes back into the city.
	int32		iStood;			//How long it has stood there.
	uint8		uiService;		//EBusService.
	uint16		uiCallOnly;		//Where an empty one stands all the same, or CITY_NONE.
	uint16		uiTrip;			//Its own trip, or CITY_NONE if it just drives about.
	uint8		uiWeaves;		//EWeaving.
	uint8		uiLetBefore;	//How many scooters have come into the line right before it as it stood, since it came onto the lane.
};


//The traffic of a city: vehicles that come in by the roads that leave it, drive about on the left and leave again.
//
//Each keeps behind the one ahead, and stops at a junction until it has leave to cross: its light is green, nobody is on
//the crossings it goes over, no one else in the junction is in its way and there's room where it's going.  So nothing
//ever stops in a junction.  One that has waited long for a gap, as to turn right over the traffic coming the other way, is
//let go first by those it's waiting for.  People ask before they step onto a crossing (CanCross), and don't get leave while a vehicle
//has it.  Whoever's running doesn't ask: they go as soon as none that's on its way would hit them (IsClear),
//and vehicles stop for whoever's in front of them (AddInRoad).
//
//Buses go up and down their lines and stand at every stop, all of them until somebody says which are in (StoreBuses).
//
//An ambulance or a police car with its lights on goes faster, the lights change for it, and it doesn't wait for a green one when nothing's in
//its way.  Whoever's ahead of it goes to the kerb and stops until it's by.  Nobody else goes into a junction that it's nearly at.  One that
//stops in the road stands by the kerb in its lane, and the others go round it.
//
//Others go from one place to park to another when they're told to (SetOff), along the lanes by the shortest way.  Off the road what's
//ahead of one is kept for it alone, and nobody steps out before it on the pavement once it has leave to go over that.
//
//A scooter goes past those that stand or crawl on a main road, to the right of its lane's line, and comes back into that before the first
//of them or where there's a gap (Weave).
//
//It only reads the city, and the same city always has the same traffic.
class CCityTraffic
{
protected:
	CCityMaker*							mpcCity;
	CFootPaths*							mpcPaths;
	CRandom								mcRandom;
	CArrayTemplate<STrafficLane>		masLanes;
	CArrayTemplate<STrafficJunction>	masJunctions;
	CArrayTemplate<SCityVehicle>		masVehicles;
	CArrayTemplate<uint16>				mauiCrossings;	//By game cell: which junction's, and which of its sides, or CITY_NONE.
	CArrayTemplate<uint16>				mauiNodes;		//Each road graph node's junction, or CITY_NONE.
	CArrayTemplate<SInt32Vec2>			masInRoad;		//Those who are in the road without having asked.
	CBusRounds							mcRounds;
	CDriveWays							mcDriveWays;
	CArrayTemplate<uint16>				mauiWeaving;	//Those that are out of their lane's line, or not quite back in it.
	CArrayTemplate<SCityTrip>			masTrips;		//Those of the vehicles from muiFirstTrip on.
	size								muiFirstTrip;
	CArrayTemplate<uint8>				mauiDriven;		//By game cell off the road: whether it's kept for a vehicle, and if anybody may step into it.
	int32								miTick;
	int32								miMinute;		//Of the day.
	bool								mbEverywhere;	//They go about every road, and don't only pass by on the motorway.
	bool								mbUrgent;		//Something has its lights on, or isn't back from making way for that yet.

public:
	void				Init(void);
	void				Kill(void);

	void				Make(CCityMaker* pcCity, CFootPaths* pcPaths, size uiMost, int32 iMinute = 12 * 60);
	void				FillStreets(size uiMost);
	void				SetMinute(int32 iMinute);
	void				Tick(void);

	void				ClearPeople(void);
	void				AddPerson(SInt32Vec2 sCell, SInt32Vec2 sGoing);
	bool				IsOnCrossing(SInt32Vec2 sCell);
	bool				CanCross(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	void				AskToWalk(SInt32Vec2 sCell);
	void				AddInRoad(SInt32Vec2 sPlace);
	bool				IsClear(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace, int32 iAfter, bool bAnywhere, bool bStandingWait = false);
	bool				IsStandingBetween(SInt32Vec2 sFrom, SInt32Vec2 sTo);
	int32				GetTicksUntilBy(SInt32Vec2 sPlace, int32 iMost, uint8* puiKind);

	uint16				FindBusAt(uint16 uiLine, uint16 uiCall);
	void				HoldBus(uint16 uiBus);
	CBusRounds*			GetRounds(void);
	void				StoreBuses(void);
	uint16				FindStoredBus(uint16 uiLine);
	bool				BringOut(uint16 uiBus, uint16 uiLine, uint16 uiLane, int32 iAlong);
	void				BringIn(uint16 uiBus, uint16 uiLine);
	bool				CanStoreBus(uint16 uiBus);
	void				StoreBus(uint16 uiBus);
	SInt32Vec2			GetLaneCell(uint16 uiLane, int32 iAlong);
	int32				GetFarAlong(uint16 uiLine, uint16 uiCall);
	int32				GetLineLength(uint16 uiLine);

	CDriveWays*			GetDriveWays(void);
	uint16				SetOff(uint8 uiKind, uint8 uiColour, uint16 uiFrom, uint16 uiTo);
	SCityTrip*			GetTrip(uint16 uiVehicle);
	bool				IsThere(uint16 uiVehicle);
	void				EndTrip(uint16 uiVehicle);
	bool				IsStanding(const SCityVehicle* psVehicle);
	bool				IsStandingIn(uint16 uiPlace);
	void				TakeAway(uint16 uiPlace);
	bool				IsDriven(SInt32Vec2 sCell);
	bool				IsHeld(SInt32Vec2 sCell);

	size				NumVehicles(void) const;
	size				NumTrips(void) const;
	bool				IsAbout(const SCityVehicle* psVehicle);
	bool				IsUrgent(const SCityVehicle* psVehicle);
	void				DriveAway(uint16 uiVehicle);
	int32				GetQuicken(const SCityVehicle* psVehicle);
	int32				GetTurnSpeed(const SCityVehicle* psVehicle);
	SCityVehicle*		GetVehicle(size uiVehicle);
	size				NumLanes(void) const;
	STrafficLane*		GetLane(size uiLane);
	int32				GetLaneSpeed(STrafficLane* psLane);
	int32				NumInLane(uint16 uiLane);
	size				NumJunctions(void) const;
	STrafficJunction*	GetJunction(size uiJunction);
	SInt32Vec2			GetWayPlace(uint16 uiFrom, uint16 uiTo, int32 iAlong, int32 iLength, SInt32Vec2* psHeading);
	ETrafficLight		GetLight(STrafficJunction* psJunction, ECitySide eSide);
	bool				FindLight(int32 x, int32 y, ECitySide eSide, ETrafficLight* peLight);

protected:
	void				AddJunctions(void);
	STrafficJunction*	AddJunction(SInt32Vec2 sMiddle, SInt32Vec2 sHalf);
	STrafficLane*		AddLane(ECitySide eSide, uint8 uiKind, int32 iLane, ETrafficRoad eRoad);
	void				AddLanes(size uiNode, ECitySide eSide);
	void				MarkCrossings(size uiJunction);
	void				AddMotorway(SLayoutLine* psLine);
	void				AddSlip(SLayoutLine* psLine, SLayoutLot* psLot, size uiFirstLane);
	int32				GetRoadHeight(SInt32Vec2 sPlace);
	bool				IsOnMotorway(SCityVehicle* psVehicle);
	uint16				AddSlipJunction(SLayoutLine* psLine, SLayoutLot* psLot);
	void				SplitLanes(uint16 uiJunction, bool bAlongX);
	uint16				GetCrossing(SInt32Vec2 sCell);
	uint16				GetDrivableEdge(size uiNode, ECitySide eSide);
	void				AddVehicles(size uiMost);
	bool				IsPassing(SCityVehicle* psVehicle);
	int32				NumMayComeIn(void);
	int32				GetWayInWeight(STrafficLane* psLane);
	void				AddBuses(size uiMost);
	void				NoticeWhoComes(void);

	void				AddTrips(void);
	void				DriveTrip(SCityVehicle* psVehicle);
	void				ComeBackIn(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void				ComeOut(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void				WaitToComeOut(SCityTrip* psTrip);
	void				SetPace(SCityVehicle* psVehicle, uint8 uiColour);
	uint16				SetOffInRoad(uint8 uiColour, uint16 uiFrom, uint16 uiTo);
	SCityVehicle*		FindStanding(uint16 uiPlace);
	void				LeaveKerb(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void				GoIn(SCityVehicle* psVehicle, SCityTrip* psTrip);
	void				Roll(SCityVehicle* psVehicle, SCityTrip* psTrip, int32 iStop);
	void				AskToGoIn(SCityVehicle* psVehicle, SCityTrip* psTrip);
	bool				HasWaitedLonger(SCityTrip* psTrip, uint16 uiPlace, int32 iMore);
	bool				HasRoomToTurnIn(SCityVehicle* psVehicle, SDriveEnd* psEnd);
	void				DriveRound(SCityVehicle* psVehicle, SCityTrip* psTrip);
	bool				IsOnLastLane(SCityVehicle* psVehicle);
	int32				GetTail(SCityVehicle* psVehicle);
	int32				GetTripEnd(SCityTrip* psTrip);
	int32				GetTripStop(SCityVehicle* psVehicle, SCityTrip* psTrip);
	bool				IsGoingToKerb(SCityVehicle* psVehicle);
	void				StopThere(SCityVehicle* psVehicle, SCityTrip* psTrip);
	bool				IsWayFree(SDriveWay* psWay);
	void				MarkWay(SDriveWay* psWay, int32 iFrom, int32 iTo, bool bKept);
	void				HoldPeople(SDriveWay* psWay, bool bHeld);
	bool				IsAnybodyOn(SDriveWay* psWay);

	bool				CanMakeWay(SCityVehicle* psVehicle);
	bool				GoesPast(SCityVehicle* psUrgent, SCityVehicle* psOther);
	bool				GoesRound(SCityVehicle* psVehicle, SCityVehicle* psOther);
	bool				IsByStanding(SCityVehicle* psVehicle);
	int32				GetAsideToMakeWay(STrafficLane* psLane);
	int32				GetAsideToGetBy(STrafficLane* psLane);
	int32				FindWayMade(SCityVehicle* psVehicle);
	void				MoveAside(SCityVehicle* psVehicle, int32 iAside);
	int32				GetSpeedMakingWay(SCityVehicle* psVehicle, int32 iAside);
	bool				CanGetBy(SCityVehicle* psVehicle, SCityVehicle* psOther);
	uint16				GetNextAhead(SCityVehicle* psVehicle);
	void				GetBy(SCityVehicle* psVehicle);
	void				SwapWithAhead(SCityVehicle* psVehicle, SCityVehicle* psOther);

	bool				CanWeave(SCityVehicle* psVehicle);
	void				StartWeaving(SCityVehicle* psVehicle);
	void				Weave(SCityVehicle* psVehicle);
	bool				GetExtent(SCityVehicle* psVehicle, SCityVehicle* psBeside, SLaneExtent* psDest);
	int32				GetRoomBeside(SCityVehicle* psVehicle, int32 iTo);
	bool				IsWeavingTowards(SCityVehicle* psVehicle, bool bStarts);
	uint16				GetFirstBefore(uint16 uiLane, int32 iAlong);
	bool				ComeBackIntoLine(SCityVehicle* psVehicle);
	bool				IsBesideLine(SCityVehicle* psVehicle);
	void				GetBackInLine(SCityVehicle* psVehicle);
	bool				IsByWeaving(SCityVehicle* psVehicle, int32 iAside);
	int32				GetRoomToWeaving(SCityVehicle* psVehicle, int32 iAside);

	void				FindWeaving(void);
	int32				GetWeavingIn(uint16 uiLane);
	bool				IsClearAt(uint16 uiLane, int32 iAlong, uint8 uiKind);
	void				AddVehicle(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong);
	void				InsertVehicle(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong);
	void				RemoveVehicle(SCityVehicle* psVehicle);
	bool				CanMoveOver(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong);
	bool				MoveOver(SCityVehicle* psVehicle);
	uint16				PickSlip(uint16 uiLane, int32 iAlong);
	void				ComeIn(SCityVehicle* psVehicle);
	void				ComeBack(SCityVehicle* psBus);
	void				PickNext(SCityVehicle* psVehicle);

	SBusCall*			GetNextCall(SCityVehicle* psVehicle);
	bool				IsPassedBy(SCityVehicle* psBus);
	void				PassCalls(SCityVehicle* psBus);
	void				StandAtStop(SCityVehicle* psBus);
	void				ArriveAtStop(SCityVehicle* psBus);
	void				Drive(SCityVehicle* psVehicle);
	bool				IsTurning(SCityVehicle* psVehicle);
	int32				GetRoomAhead(SCityVehicle* psVehicle);
	int32				GetRoomToLetIn(SCityVehicle* psVehicle);
	int32				GetRoom(SCityVehicle* psVehicle);
	int32				GetRoomToPeople(SCityVehicle* psVehicle);
	bool				AskToCross(SCityVehicle* psVehicle);
	bool				IsTurnOfAnother(SCityVehicle* psVehicle);
	int32				GetRoomKept(SCityVehicle* psVehicle);
	bool				IsInTheWay(uint16 uiFrom, uint16 uiTo, uint16 uiOtherFrom, uint16 uiOtherTo);
	bool				HasRoom(uint16 uiLane, int32 iLength);
	ECitySide			GetSideIn(SCityVehicle* psVehicle);
	ECitySide			GetSideOut(SCityVehicle* psVehicle);
	void				LetIn(SCityVehicle* psVehicle);
	void				MoveOn(SCityVehicle* psVehicle);
	void				Leave(SCityVehicle* psVehicle);
	void				GiveLeaveBack(SCityVehicle* psVehicle);
	void				TakeOut(uint16 uiJunction, SCityVehicle* psVehicle);
	void				SetPlace(SCityVehicle* psVehicle);
	bool				IsStraight(SCityVehicle* psVehicle, uint16 uiLane);

	SInt32Vec2			GetLanePlace(uint16 uiLane, int32 iAlong);
	int32				GetWayLength(uint16 uiFrom, uint16 uiTo);
	bool				IsBus(SCityVehicle* psVehicle);
	bool				IsHeldUp(STrafficJunction* psJunction, STrafficLane* psLane);
	uint8				GetRoadBit(STrafficJunction* psJunction, STrafficLane* psLane);
	SInt32Vec2			GetPlaceAhead(SCityVehicle* psVehicle, int32 iFar, int32 iWay, SInt32Vec2* psHeading);
	bool				IsCovering(SCityVehicle* psVehicle, int32 iFar, int32 iWay, SInt32Vec2 sPlace, int32 iBeside);
	int32				GetWayAhead(SCityVehicle* psVehicle);
	int32				GetFarAhead(SCityVehicle* psVehicle, uint16 uiLane, int32 iBefore, SInt32Vec2 sPlace);
	bool				WouldHit(SCityVehicle* psVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace, int32 iAfter);
	uint16				GetIndex(SCityVehicle* psVehicle);
};


uint8	GetNearestHeading(int32 x, int32 y);
int32	GetSquareRoot(int32 iSquare);


extern const SVehicleKind	gasVehicleKinds[];


#endif // __CITY_TRAFFIC_H__

