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
#include "CityRoutes.h"
#include "CityTraffic.h"


#define RUN_FASTER		2					//Whoever runs than whoever walks.
#define PACE_WAITS		1					//As good as standing.
#define BESIDE_CATCH	(3 * WALK_UNITS)	//As far as this from whoever they walk beside, and that one goes at half their pace.


//How someone's getting along.
enum EWalkLeg
{
	WK_None,		//They aren't going anywhere.
	WK_Waiting,		//For their way to be found.
	WK_Indoors,
	WK_Street,
	WK_Over,		//On a walkway between two buildings.
	WK_AtStop,		//Waiting for a bus or a train, or on their way up to it,
	WK_GettingOn,
	WK_Riding,		//on it, out of sight,
	WK_GettingOff,	//and on their way down from the platform.
	WK_Hidden,		//Indoors where nobody's looking, or in a closed bridge: they take the time it would.
	WK_Beside,		//At somebody's side, wherever they go.
};


struct SCityWalker
{
	SPlace						sFrom;
	SPlace						sGoal;
	SInt32Vec3					sPlace;		//Where their feet are, in WALK_UNITS: as far aside of the line they follow as sPassing has them.
	SInt32Vec3					sNext;		//Where they're walking to in a straight line.
	SInt32Vec3					sLineFrom;	//Where that line began,
	SInt32Vec3					sLineTo;	//and the sNext that it was to: another begins if that isn't sNext.
	SInt32Vec2					sKeep;		//Which of a game cell's fine cells they keep to out of doors.
	uint32						uiWalked;	//How far since they set off, for the walk's frames.
	int32						iHidden;	//Ticks until they can be seen again: until they're there if their leg's hidden, or in a lift.
	bool						bUnseen;	//They're beside somebody who can't be seen.
	uint16						uiRoute;	//Which leg of the trip they're on, or as many as there are if they've got there.
	uint16						uiRide;		//The vehicle they're on, if they're getting on or riding.
	uint16						uiStep;		//Which of the way's game cells, of the steps indoors, of the crossing's cells or of the turns up to a stop sNext is.
	int16						iStorey;
	uint8						uiLeg;		//EWalkLeg.
	uint8						uiPace;		//How far they walk in a tick, in WALK_UNITS.
	uint8						uiFacing;	//ECitySide.
	bool						bRunning;
	bool						bGoingOn;	//They were walking already when they were given this way, and go on from where they are.
	int32						iStopped;	//The tick that they were last stopped on while they walked.
	uint16						uiStood;	//Ticks since they last moved.
	uint16						uiWaited;		//Ticks that they've waited, on this way, for whoever's where they're going.
	uint16						uiBeside;	//Whom they're beside, or PASS_NONE.
	uint8						uiPaceMost;	//What they walk at so that whoever's beside them keeps up.  0 if nobody is.
	uint8						uiShuns;	//What a street's known for, of 255, that they go round.  0 if they don't care.
	uint8						uiRoadFrom;	//How many there have to be in front of them until they'd sooner walk in the road.  0 if they never would.
	uint8						uiCutsFrom;	//How many game cells nearer it has to be until they cross where there's no crossing.  0 if they never would.
	bool						bStill;		//They stand where they are, to look at something.
	uint16						uiRoom;		//Of asRoom, the place that sNext is.
	SPassing					sPassing;
	CArrayTemplate<SRouteLeg>	asRoute;	//The parts of the trip.
	CArrayTemplate<SInt32Vec2>	asWay;		//The game cells of the streets.
	CArrayTemplate<SIndoorStep>	asIndoors;
	CArrayTemplate<SWayRoom>	asRoom;		//Along the leg that they're on, if they're seen on it.

	void	Init(CRandom* pcRandom);
	void	Kill(void);
};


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
	CArrayTemplate<SCityWalker>	masWalkers;		//By who they are.
	CArrayTemplate<uint16>		mauiWalking;	//Those who are.
	CArrayTemplate<uint16>		mauiWaiting;	//The first is next to have their way found.
	SInt32Vec2					msShown;		//The middle of what's watched, a game cell,
	int32						miShownFar;		//and how far it is to its edges.  -1 if nothing is.
	int32						miTick;
	CCityPassing				mcPassing;		//Those who are seen.
	CDoorTurns					mcTurns;		//At the doors of lifts, and of what's ridden.
	CArrayTemplate<SStander>	masStanders;
	CArrayTemplate<SBlocked>	masBlocked;		//Since the last tick.
	CArrayTemplate<SBlocked>	masShoves;		//The same: whoever came up out of the road, and whom they pushed.
	CArrayTemplate<SIndoorStep>	masRound;		//A way round somebody.
	CArrayTemplate<SInt32Vec2>	masOther;		//Another way along the streets.

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRoutes* pcRoutes, CCityTraffic* pcTraffic, size uiPeople, uint32 uiSeed);
	bool			SetShown(SInt32Vec2 sMiddle, int32 iFar);
	bool			IsShown(SPlace sPlace);

	void			Start(uint16 uiWho, SPlace sFrom, SPlace sTo);
	void			Stop(uint16 uiWho);
	void			SetRunning(uint16 uiWho, bool bRunning);
	bool			Advance(uint16 uiWho, int32 iTicks);
	void			Tick(CArrayTemplate<uint16>* pauiArrived);

	SCityWalker*	Get(uint16 uiWho);
	bool			IsWalking(uint16 uiWho);
	bool			IsSeen(uint16 uiWho);
	bool			IsCrossing(uint16 uiWho);
	bool			IsOnFoot(SCityWalker* psWalker);
	bool			IsOnRide(SCityWalker* psWalker);
	bool			IsAboard(uint16 uiWho);
	SPlace			GetPlace(uint16 uiWho);
	size			NumWalking(void) const;
	uint16			GetWalking(size ui);
	bool			IsStood(uint16 uiWho);
	SInt32Vec3		GetLine(SCityWalker* psWalker);

	void			SetKeep(uint16 uiWho, int32 iKeep);
	void			ClearStanders(void);
	void			AddStander(uint16 uiWho, SInt32Vec3 sPlace);
	CCityPassing*	GetPassing(void);
	size			NumBlocked(void) const;
	SBlocked*		GetBlocked(size uiBlocked);
	void			GiveWay(uint16 uiWho, uint16 uiTo);
	void			SetBlockedFor(uint16 uiWho, uint16 uiOther, int32 iTicks);
	bool			WalkBeside(uint16 uiWho, uint16 uiWith);
	void			WaitForOther(uint16 uiWho, uint16 uiWith);
	bool			IsBeside(uint16 uiWho);
	void			LeaveSide(uint16 uiWho);
	void			SetPaceMost(uint16 uiWho, uint8 uiPaceMost);
	int32			GetFarBack(uint16 uiWho, uint16 uiTo);
	bool			IsHeldUp(uint16 uiWho);
	bool			IsAtStop(uint16 uiWho);
	bool			IsAtPlatform(uint16 uiWho);
	bool			IsByLift(uint16 uiWho);
	uint8			FindLook(uint16 uiWho);
	bool			IsBehindBlocked(uint16 uiWho);
	bool			IsOnStair(uint16 uiWho);
	bool			GoRound(uint16 uiWho, uint16 uiBy);
	void			SetShuns(uint16 uiWho, uint8 uiShuns);
	void			SetRoadFrom(uint16 uiWho, uint8 uiRoadFrom);
	void			SetCutsFrom(uint16 uiWho, uint8 uiCutsFrom);
	uint8			GetRoadside(uint16 uiWho);
	bool			IsInRoad(uint16 uiWho);
	bool			IsRunning(uint16 uiWho);
	size			NumShoves(void) const;
	SBlocked*		GetShove(size uiShove);
	bool			Confront(uint16 uiWho, uint16 uiOther);
	void			SetStill(uint16 uiWho, bool bStill);
	bool			IsStill(uint16 uiWho);
	void			FaceWhat(uint16 uiWho, SInt32Vec3 sPlace);
	bool			IsWayNear(uint16 uiWho, SInt32Vec3 sPlace, int32 iFar);
	bool			GoAnotherWay(uint16 uiWho);

protected:
	bool			DoesRun(SCityWalker* psWalker);
	int32			GetPace(SCityWalker* psWalker);
	int32			GetPaceAlone(SCityWalker* psWalker);
	void			Begin(uint16 uiWho);
	bool			AdvanceBy(SCityWalker* psWalker, int32 iTicks, bool bAmongOthers);
	bool			IsThere(SCityWalker* psWalker);
	bool			IsLineInRoad(SCityWalker* psWalker);
	SPlace			GetLinePlace(SCityWalker* psWalker);
	bool			IsCellShown(SInt32Vec2 sCell);
	bool			IsGoingOn(SCityWalker* psWalker);
	bool			IsOnPlatform(SCityWalker* psWalker);
	SRouteLeg*		GetLeg(SCityWalker* psWalker);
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
	void			StartRide(SCityWalker* psWalker);
	void			Ride(SCityWalker* psWalker);
	void			WaitForRide(SCityWalker* psWalker);
	void			TakeTurn(SCityWalker* psWalker, uint16 uiCall, SPlace sFoot);
	void			LeaveRide(SCityWalker* psWalker);
	void			GoDown(SCityWalker* psWalker);
	int32			SkipRide(SCityWalker* psWalker, int32 iTicks);
	int32			Step(SCityWalker* psWalker, int32 iPace);
	bool			IsOnLine(SCityWalker* psWalker, SInt32Vec3 sLine);
	uint16			GetWho(SCityWalker* psWalker);
	size			NumSteps(SCityWalker* psWalker);
	SInt32Vec3		GetStepSpot(SCityWalker* psWalker, size uiStep);
	int32			GetKnownRoom(SCityWalker* psWalker, size uiStep);
	void			Walk(SCityWalker* psWalker, int32 iPace);
	void			Put(SCityWalker* psWalker, SInt32Vec3 sPlace);
	void			Settle(SCityWalker* psWalker);
	void			Straighten(CArrayTemplate<SInt32Vec2>* pasWay, SInt32Vec2 sKeep);
	SInt32Vec2		GetMiddle(SCityWalker* psWalker);
	SInt32Vec3		GetStreetSpot(SCityWalker* psWalker, size uiStep);
	void			FindRoom(SCityWalker* psWalker);
	void			AddRoom(SCityWalker* psWalker, SInt32Vec3 sFrom, SInt32Vec3 sTo, uint16 uiStep, int32 iStorey, int32 iKnown);
	int32			GetRoomBeside(SCityWalker* psWalker, SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iStorey, int32 iSide);
	size			GetRoomNow(SCityWalker* psWalker);
	uint16			GetRoomOf(SCityWalker* psWalker, uint16 uiStep);
	SInt32Vec2		GetLeftAt(SCityWalker* psWalker, size uiRoom);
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
	bool			IsInTraffic(SInt32Vec2 sCell);
	void			CutAcross(SCityWalker* psWalker);
	int32			FindCut(CArrayTemplate<SInt32Vec2>* pasWay, size uiFrom, ECitySide eSide, size* puiTo);
	bool			IsAtCut(SCityWalker* psWalker);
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
	void			TakeStep(SCityWalker* psWalker);
	void			TakeIndoorStep(SCityWalker* psWalker);
	bool			MustWait(SCityWalker* psWalker);
	bool			CanDash(SCityWalker* psWalker, int32 iAfter);
	bool			IsHeldInMiddle(SCityWalker* psWalker, int32 iPace);
	SIndoorStep*	FindLift(SCityWalker* psWalker);
	bool			IsHeldAtLift(SCityWalker* psWalker);
	bool			WaitAtPlace(SCityWalker* psWalker);
	bool			IsAtLift(SCityWalker* psWalker);
	bool			TakeRoomOut(SCityWalker* psWalker);
	bool			IsBehindLift(SCityWalker* psWalker, uint16 uiBy);
	void			TellDoors(SCityWalker* psWalker);
	void			FindKerbs(SCityWalker* psWalker, SInt32Vec2* psFrom, SInt32Vec2* psTo);
	bool			IsNearKerb(SCityWalker* psWalker);
	void			Face(SCityWalker* psWalker);
	void			TellTraffic(void);
	void			KeepBeside(uint16 uiWho);
	SInt32Vec2		GetAside(SCityWalker* psWith);
	SInt32Vec2		GetBeside(SCityWalker* psWith);
};


#endif // __CITY_WALKERS_H__

