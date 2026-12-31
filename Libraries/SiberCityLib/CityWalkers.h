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
#ifndef __CITY_WALKERS_H__
#define __CITY_WALKERS_H__
#include "CityPassing.h"
#include "DoorTurns.h"
#include "LiftCars.h"
#include "CityRoutes.h"
#include "CityThreads.h"
#include "CityTraffic.h"
#include "WayRooms.h"
#include "CityUnits.h"


#define PACE_SLOWEST	17					//WALK_UNITS a tick: 20 is 1.4 m in a second.
#define PACE_FASTEST	24
#define RUN_FASTER		2					//Whoever runs than whoever walks.
#define JOG_PERCENT		160					//Of their walk, for whoever jogs.
#define BREATH_RUN		2					//What a tick of running takes, of SCityWalker's uiBreath.
#define PACE_WAITS		1					//As good as standing.
#define BESIDE_CATCH	(3 * WALK_UNITS)	//As far as this from whoever they walk beside, and that one goes at half their pace.


class CCityDrives;
struct SWindowClimb;


//Somewhere that someone can let another by.
struct SRefuge
{
	bool	bHere;			//They've only to move over.
	uint16	uiRoom;			//The place of their way that it's beside,
	int16	iLane;			//how far to the left of it,
	int32	iFar;			//and how many places back that is.
};


//Two who can't get by each other.
struct SBlocked
{
	uint16	uiWho;
	uint16	uiOther;
};


//Someone who isn't going anywhere, but stands where others walk.
struct SStander
{
	uint16		uiWho;
	SInt32Vec3	sPlace;
};


//What the traffic's told of one who's walking.
struct SWalkerTold
{
	SInt32Vec2	sCell;		//Where they are,
	SInt32Vec2	sGoing;		//and the next that they're in.
	bool		bStreet;	//They're on foot along one, or there's nothing to tell but
	bool		bInRoad;	//this.
};


//Somebody who's on their way into a lift, or out of it, while nobody else is in their way.
struct SLiftWalk
{
	uint16		uiCore;		//Whose it is, and
	int32		iStorey;	//which storey's doors they're at.
	bool		bOut;
	bool		bStands;	//Neither: they're where they stand in one of its cars, whose doors are open.
	bool		bGlass;		//They're in a glass one, where they're seen all the way, and iStorey's the one that it was at last.
	SInt32Vec3	sPlace;		//In WALK_UNITS.
};


//Everybody who's on their way somewhere: out of one building, along the streets and into another.  The streets are walked
//by everyone, as traffic waits for them.  Indoors is walked where the city's being watched, and anywhere else only
//takes as long as it would.
class CCityWalkers
{
protected:
	CFootPaths*					mpcPaths;
	CIndoorWays*				mpcWays;
	CCityRoutes*				mpcRoutes;
	CCityTraffic*				mpcTraffic;		//May be NULL.
	CCityDrives*				mpcDrives;		//The same, if nobody has a car.
	CArrayTemplate<SCityWalker>	masWalkers;		//By who they are.
	CArrayTemplate<uint16>		mauiWalking;	//Those who are.
	CArrayTemplate<uint16>		mauiAtSides;	//Those of them who are beside somebody, and maybe some who were until this tick.
	CArrayTemplate<uint16>		mauiWaiting;	//The first is next to have their way found.
	SInt32Vec2					msShown;		//The middle of what's watched, a game cell,
	int32						miShownFar;		//and how far it is to its edges.  -1 if nothing is.
	int32						miTick;
	CWayRooms					mcWayRooms;
	CCityPassing				mcPassing;		//Those who are seen.
	CDoorTurns					mcTurns;		//At the doors of lifts, and of what's ridden.
	CLiftCars					mcLifts;
	CArrayTemplate<SStander>	masStanders;
	CArrayTemplate<SBlocked>	masBlocked;		//Since the last tick.
	CArrayTemplate<SBlocked>	masShoves;		//The same: whoever came up out of the road, and whom they pushed.
	CArrayTemplate<SRideTaken>	masTaken;		//The same: whoever got on a bus or a train.
	CCityThreads*				mpcThreads;		//May be NULL.
	CArrayTemplate<SWalkerTold>	masTold;		//Of each of those who are walking, in their order.
	CArrayTemplate<SInt32Vec2>	masOthersInRoad;	//Those who aren't walking and are there all the same, until the traffic's been told.
	CArrayTemplate<SIndoorStep>	masRound;		//A way round somebody.
	CArrayTemplate<SInt32Vec2>	masOther;		//Another way along the streets.

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRoutes* pcRoutes, CCityTraffic* pcTraffic, size uiPeople, uint32 uiSeed, CCityThreads* pcThreads = NULL);
	void			SetDrives(CCityDrives* pcDrives);
	bool			SetShown(SInt32Vec2 sMiddle, int32 iFar);
	bool			IsShown(SPlace sPlace);

	void			Start(uint16 uiWho, SPlace sFrom, SPlace sTo);
	void			Stop(uint16 uiWho);
	void			LeaveQueue(uint16 uiWho);
	void			SetRunning(uint16 uiWho, bool bRunning);
	void			SetHaste(uint16 uiWho, uint8 uiHaste);
	void			SetBreath(uint16 uiWho, uint16 uiMost);
	void			SetJogs(uint16 uiWho, bool bJogs);
	void			SetVia(uint16 uiWho, SPlace sVia);
	void			SetClimb(uint16 uiWho, SWindowClimb* psClimb);
	bool			IsClimbing(uint16 uiWho);
	bool			Advance(uint16 uiWho, int32 iTicks);
	void			Tick(CArrayTemplate<uint16>* pauiArrived);

	SCityWalker*	Get(uint16 uiWho);
	EWayKerb		GetKerb(SCityWalker* psWalker);
	bool			IsWalking(uint16 uiWho);
	bool			IsSeen(uint16 uiWho);
	bool			IsCrossing(uint16 uiWho);
	bool			IsOnFoot(SCityWalker* psWalker);
	bool			IsOnRide(SCityWalker* psWalker);
	bool			IsAtVehicle(SCityWalker* psWalker);
	bool			IsAboard(uint16 uiWho);
	void			TakeWheel(uint16 uiWho, uint16 uiBus, SPlace sAt);
	void			PassStop(uint16 uiWho, SPlace sAt);
	uint16			GetWheel(uint16 uiWho);
	SPlace			GetPlace(uint16 uiWho);
	size			NumWalking(void) const;
	uint16			GetWalking(size ui);
	bool			IsStood(uint16 uiWho);

	void			SetKeep(uint16 uiWho, int32 iKeep);
	void			ClearStanders(void);
	void			AddStander(uint16 uiWho, SInt32Vec3 sPlace);
	void			AddInRoad(SInt32Vec2 sPlace);
	CCityPassing*	GetPassing(void);
	size			NumBlocked(void) const;
	SBlocked*		GetBlocked(size uiBlocked);
	void			GiveWay(uint16 uiWho, uint16 uiTo);
	void			SetBlockedFor(uint16 uiWho, uint16 uiOther, int32 iTicks);
	bool			WalkBeside(uint16 uiWho, uint16 uiWith);
	void			WaitForOther(uint16 uiWho, uint16 uiWith);
	bool			IsBeside(uint16 uiWho);
	size			NumAtSides(void) const;
	uint16			GetAtSide(size ui);
	void			LeaveSide(uint16 uiWho);
	void			SetPaceMost(uint16 uiWho, uint8 uiPaceMost);
	int32			GetFarBack(uint16 uiWho, uint16 uiTo);
	bool			IsHeldUp(uint16 uiWho);
	bool			IsAtStop(uint16 uiWho);
	bool			IsGettingIn(uint16 uiWho);
	bool			IsAtBack(uint16 uiWho);
	bool			IsStowed(uint16 uiWho);
	bool			IsInVehicle(uint16 uiWho);
	bool			IsAtPlatform(uint16 uiWho);
	bool			IsByLift(uint16 uiWho);
	bool			FindInLift(uint16 uiWho, int32 iEarly, SLiftWalk* psDest);
	bool			IsLiftWatched(uint16 uiCore);
	bool			IsInCar(uint16 uiWho);
	bool			IsBetween(uint16 uiWho);
	CLiftCars*		GetLifts(void);
	uint8			FindLook(uint16 uiWho);
	uint8			GetHeadingShown(uint16 uiWho);
	bool			IsBehindBlocked(uint16 uiWho);
	bool			IsOnStair(uint16 uiWho);
	int32			GetStoreyShown(uint16 uiWho);
	bool			GoRound(uint16 uiWho, uint16 uiBy);
	void			SetShuns(uint16 uiWho, uint8 uiShuns);
	void			SetGoods(uint16 uiWho, bool bGoods);
	void			GoUp(uint16 uiWho, uint16 uiPlatform, SPlace sFoot);
	void			ComeDown(uint16 uiWho);
	bool			IsOnDuty(uint16 uiWho);
	bool			ComeIn(uint16 uiWho, uint16 uiPlatform, uint16 uiTrain);
	void			LeaveCity(uint16 uiWho, uint16 uiPlatform, SPlace sFoot);
	bool			HasLeftCity(uint16 uiWho);
	bool			IsRiding(uint16 uiWho);
	bool			IsRidingWith(uint16 uiWho, uint16 uiOther);
	bool			Doze(uint16 uiWho);
	void			Wake(uint16 uiWho);
	void			GetOffNext(uint16 uiWho);
	bool			IsWaitingUp(uint16 uiWho);
	void			SetNoRides(uint16 uiWho, bool bNoRides);
	CArrayTemplate<SRideTaken>*	GetTaken(void);
	void			SetRoadFrom(uint16 uiWho, uint8 uiRoadFrom);
	void			SetCutsFrom(uint16 uiWho, uint8 uiCutsFrom);
	uint8			GetRoadside(uint16 uiWho);
	bool			IsInRoad(uint16 uiWho);
	bool			IsRunning(uint16 uiWho);
	size			NumShoves(void) const;
	SBlocked*		GetShove(size uiShove);
	bool			Confront(uint16 uiWho, uint16 uiOther);
	void			SetStill(uint16 uiWho, bool bStill);
	void			SetKnocks(uint16 uiWho, uint16 uiUnit);
	void			SetStranger(uint16 uiWho, bool bStranger);
	void			StandAt(uint16 uiWho, SInt32Vec3 sFeet, int32 iStorey);
	bool			IsStill(uint16 uiWho);
	void			FaceWhat(uint16 uiWho, SInt32Vec3 sPlace);
	bool			IsWayNear(uint16 uiWho, SInt32Vec3 sPlace, int32 iFar);
	bool			GoAnotherWay(uint16 uiWho);

protected:
	bool			DoesRun(SCityWalker* psWalker);
	bool			IsUrgent(SCityWalker* psWalker);
	bool			IsHastening(SCityWalker* psWalker);
	void			AddBreath(SCityWalker* psWalker, int32 iBy);
	void			PassBreath(SCityWalker* psWalker);
	void			PlanRound(SCityWalker* psWalker);
	void			PlanClimb(SCityWalker* psWalker);
	void			StartClimb(SCityWalker* psWalker);
	void			Climb(SCityWalker* psWalker);
	int32			GetPace(SCityWalker* psWalker);
	int32			GetPaceAlone(SCityWalker* psWalker);
	void			Begin(uint16 uiWho);
	bool			AdvanceBy(SCityWalker* psWalker, int32 iTicks, bool bAmongOthers);
	bool			IsThere(SCityWalker* psWalker);
	bool			IsLineInRoad(SCityWalker* psWalker);
	bool			IsLineOnStair(SCityWalker* psWalker);
	bool			CanSetOffFrom(SPlace sPlace);
	bool			FindOffStair(SCityWalker* psWalker, SPlace* psDest);
	bool			FindOffStairFrom(SCityWalker* psWalker, int32 iFrom, int32 iWay, SPlace* psDest);
	SPlace			GetLinePlace(SCityWalker* psWalker);
	bool			IsCellShown(SInt32Vec2 sCell);
	bool			IsGoingOn(SCityWalker* psWalker);
	bool			IsOnPlatform(SCityWalker* psWalker);
	void			StartLeg(SCityWalker* psWalker, uint16 uiRoute);
	void			NextLeg(SCityWalker* psWalker);
	void			StartIndoors(SCityWalker* psWalker, SPlace sFrom, SPlace sTo);
	int32			GetHiddenTicks(SCityWalker* psWalker, SPlace sFrom, SPlace sTo);
	void			Hide(SCityWalker* psWalker, int32 iTicks);
	void			FindHidden(void);
	void			StartOver(SCityWalker* psWalker);
	void			StartStreet(SCityWalker* psWalker);
	void			LayWay(SCityWalker* psWalker, bool bSkipFirst);
	void			TakeWay(SCityWalker* psWalker, SInt32Vec2 sCell);
	int32			GetWayLeft(SCityWalker* psWalker);
	uint8			CountParty(SCityWalker* psWalker);
	void			AddTaken(SCityWalker* psWalker);
	bool			ClimbToStop(SCityWalker* psWalker);
	void			WakePastStop(SCityWalker* psWalker, uint16 uiCall);
	SCityWalker*	StartAtPlatform(uint16 uiWho, uint16 uiPlatform, SPlace sFoot);
	void			StartRide(SCityWalker* psWalker);
	void			Ride(SCityWalker* psWalker);
	void			WaitForRide(SCityWalker* psWalker);
	void			TakeTurn(SCityWalker* psWalker, uint16 uiCall, SPlace sFoot);
	void			LeaveRide(SCityWalker* psWalker);
	void			WalkInstead(SCityWalker* psWalker);
	void			GoDown(SCityWalker* psWalker);
	int32			SkipRide(SCityWalker* psWalker, int32 iTicks);
	void			DriveInstead(SCityWalker* psWalker);
	void			StartDrive(SCityWalker* psWalker);
	void			TurnToVehicle(SCityWalker* psWalker, uint16 uiPlace);
	void			GoWithoutIt(SCityWalker* psWalker);
	void			GetIn(SCityWalker* psWalker);
	void			GetOut(SCityWalker* psWalker);
	bool			TakeOut(SCityWalker* psWalker);
	void			Drive(SCityWalker* psWalker);
	int32			SkipDrive(SCityWalker* psWalker, int32 iTicks);
	void			LeaveDrive(SCityWalker* psWalker);
	int32			Step(SCityWalker* psWalker, int32 iPace);
	bool			IsOnLine(SCityWalker* psWalker, SInt32Vec3 sLine);
	uint16			GetWho(SCityWalker* psWalker);
	void			Walk(SCityWalker* psWalker, int32 iPace);
	void			Put(SCityWalker* psWalker, SInt32Vec3 sPlace);
	void			Settle(SCityWalker* psWalker);
	void			LookAhead(void);
	bool			IsWatched(SCityWalker* psWalker);
	void			AddPassed(SCityWalker* psWalker);
	void			LookAtRoad(SCityWalker* psWalker);
	bool			WouldStepOff(SCityWalker* psWalker);
	bool			CanWalkInRoad(SCityWalker* psWalker);
	void			LearnRoadAhead(SCityWalker* psWalker);
	bool			IsRoadAhead(SCityWalker* psWalker, int32 iPlaces);
	int16			FindRoad(SCityWalker* psWalker, size uiRoom);
	int16			GetRoadBeside(SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iSide);
	bool			IsOffKerb(SCityWalker* psWalker);
	void			CutAcross(SCityWalker* psWalker);
	int32			FindCut(CArrayTemplate<SInt32Vec2>* pasWay, size uiFrom, ECitySide eSide, size* puiTo);
	bool			IsAtCut(SCityWalker* psWalker);
	EWayKerb		FindKerb(SCityWalker* psWalker);
	void			GoByCrossing(SCityWalker* psWalker);
	void			EndRoadside(SCityWalker* psWalker);
	void			ComeUp(SCityWalker* psWalker);
	void			Shove(SCityWalker* psWalker, uint16 uiOther);
	void			Stumble(SCityWalker* psWalker);
	void			SetDown(SCityWalker* psWalker);
	bool			StepOut(SCityWalker* psWalker);
	void			WalkAmong(SCityWalker* psWalker);
	void			LimitStep(SCityWalker* psWalker, SInt32Vec3 sWas);
	SInt32Vec2		Glide(SCityWalker* psWalker, int32 iPace);
	void			Meet(SCityWalker* psWalker);
	void			Block(uint16 uiWho, uint16 uiOther);
	void			StandBefore(SCityWalker* psWalker, uint16 uiOther);
	bool			FindRefuge(SCityWalker* psWalker, SCityWalker* psOther, SRefuge* psDest);
	bool			FindRefugeBeside(SInt32Vec3 sAt, SInt32Vec2 sLeft, SWayRoom* psRoom, SCityWalker* psOther, int16* piLane);
	bool			TakeRefuge(SCityWalker* psWalker, SCityWalker* psOther);
	bool			IsRefuge(SInt32Vec3 sPlace, SCityWalker* psOther);
	void			GoBack(SCityWalker* psWalker);
	void			StandAside(SCityWalker* psWalker);
	void			EndAside(SCityWalker* psWalker);
	void			FaceTo(SCityWalker* psWalker, SInt32Vec3 sPlace);
	void			FaceSquare(SCityWalker* psWalker, SInt32Vec3 sPlace);
	void			SetSide(SCityWalker* psWalker, uint8 uiSide);
	void			TurnOn(SCityWalker* psWalker);
	void			TakeStep(SCityWalker* psWalker);
	void			TakeIndoorStep(SCityWalker* psWalker);
	void			TakeRound(SCityWalker* psWalker, SPlace sFrom);
	bool			MustWait(SCityWalker* psWalker);
	bool			WaitAtKerb(SCityWalker* psWalker);
	bool			CanDash(SCityWalker* psWalker, int32 iAfter);
	bool			IsHeldInMiddle(SCityWalker* psWalker, int32 iPace);
	bool			IsBeforeVehicle(SCityWalker* psWalker);
	SIndoorStep*	FindLift(SCityWalker* psWalker);
	bool			IsHeldAtLift(SCityWalker* psWalker);
	bool			IsHeldAtDoor(SCityWalker* psWalker);
	bool			KnockAtDoor(SCityWalker* psWalker);
	bool			IsInUnit(SInt32Vec2 sWalk, int32 iStorey, uint16 uiUnit);
	bool			WaitAtPlace(SCityWalker* psWalker);
	bool			IsAtLift(SCityWalker* psWalker);
	void			CallLift(SCityWalker* psWalker);
	bool			GoByStair(SCityWalker* psWalker, SIndoorStep* psLift);
	void			HoldPlaces(SCityWalker* psWalker, int32 iTo);
	int32			GetLiftWalkFar(SCityWalker* psWalker, SIndoorStep* psStep);
	void			RideLift(SCityWalker* psWalker);
	bool			ShowInCar(uint16 uiWho, SLiftWalk* psDest);
	bool			TakeRoomOut(SCityWalker* psWalker);
	bool			IsBehindLift(SCityWalker* psWalker, uint16 uiBy);
	void			TellDoors(SCityWalker* psWalker);
	void			FindKerbs(SCityWalker* psWalker, SInt32Vec2* psFrom, SInt32Vec2* psTo);
	bool			IsNearKerb(SCityWalker* psWalker);
	void			Face(SCityWalker* psWalker);
	void			TellTraffic(void);
	void			FindTold(SCityWalker* psWalker, SWalkerTold* psTold);
	static void		ShareTold(void* pvWalkers, size uiFrom, size uiEnd);
	void			KeepBeside(uint16 uiWho);
	SInt32Vec2		GetAside(SCityWalker* psWith);
	SInt32Vec2		GetBeside(SCityWalker* psWith);
};


#endif // __CITY_WALKERS_H__

