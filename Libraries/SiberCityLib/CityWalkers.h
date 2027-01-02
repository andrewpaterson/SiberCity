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
#include "WalkerCompany.h"
#include "WalkerMeetings.h"
#include "WalkerLifts.h"
#include "WalkerRiding.h"
#include "WalkerDriving.h"
#include "WalkerRoadside.h"


class CFileReader;
class CFileWriter;


#define PACE_SLOWEST	17					//WALK_UNITS a tick: 20 is 1.4 m in a second.
#define PACE_FASTEST	24
#define RUN_FASTER		2					//Whoever runs than whoever walks.
#define JOG_PERCENT		160					//Of their walk, for whoever jogs.
#define BREATH_RUN		2					//What a tick of running takes, of SCityWalker's uiBreath.
#define PACE_WAITS		1					//As good as standing.
#define BESIDE_CATCH	(3 * WALK_UNITS)	//As far as this from whoever they walk beside, and that one goes at half their pace.


class CCityDrives;
struct SWindowClimb;


//What the traffic's told of one who's walking.
struct SWalkerTold
{
	SInt32Vec2	sCell;		//Where they are,
	SInt32Vec2	sGoing;		//and the next that they're in.
	bool		bStreet;	//They're on foot along one, or there's nothing to tell but
	bool		bInRoad;	//this.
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
	CArrayTemplate<uint16>		mauiWaiting;	//The first is next to have their way found.
	SInt32Vec2					msShown;		//The middle of what's watched, a game cell,
	int32						miShownFar;		//and how far it is to its edges.  -1 if nothing is.
	int32						miTick;
	CWayRooms					mcWayRooms;
	CCityPassing				mcPassing;		//Those who are seen.
	CDoorTurns					mcTurns;		//At the doors of lifts, and of what's ridden.
	CCityThreads*				mpcThreads;		//May be NULL.
	CArrayTemplate<SWalkerTold>	masTold;		//Of each of those who are walking, in their order.
	CArrayTemplate<uint8>		mauiGone;		//By who they are: 1 if they've gone on in this tick with nobody to mind (GoAlone).
	CArrayTemplate<SInt32Vec2>	masOthersInRoad;	//Those who aren't walking and are there all the same, until the traffic's been told.
	CArrayTemplate<SInt32Vec2>	masOther;		//Another way along the streets.
	CWalkerCompany				mcCompany;
	CWalkerMeetings				mcMeetings;
	CWalkerLifts				mcLifts;
	CWalkerRiding				mcRiding;
	CWalkerDriving				mcDriving;
	CWalkerRoadside				mcRoadside;

public:
	void				Init(void);
	void				Kill(void);
	bool				Write(CFileWriter* pcFile);
	bool				Read(CFileReader* pcFile);		//Once it's made.

	void				Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRoutes* pcRoutes, CCityTraffic* pcTraffic, size uiPeople, uint32 uiSeed, CCityThreads* pcThreads = NULL);
	void				SetDrives(CCityDrives* pcDrives);
	bool				SetShown(SInt32Vec2 sMiddle, int32 iFar);
	bool				IsShown(SPlace sPlace);

	void				Start(uint16 uiWho, SPlace sFrom, SPlace sTo);
	void				Stop(uint16 uiWho);
	void				LeaveQueue(uint16 uiWho);
	void				SetRunning(uint16 uiWho, bool bRunning);
	void				SetHaste(uint16 uiWho, uint8 uiHaste);
	void				SetBreath(uint16 uiWho, uint16 uiMost);
	uint16				GetBreath(uint16 uiWho, uint16 uiMost);
	void				SetJogs(uint16 uiWho, bool bJogs);
	void				SetVia(uint16 uiWho, SPlace sVia);
	void				SetClimb(uint16 uiWho, SWindowClimb* psClimb);
	bool				IsClimbing(uint16 uiWho);
	SInt32Vec3			GetClimbBehind(uint16 uiWho, int32 iFar);
	bool				Advance(uint16 uiWho, int32 iTicks);
	void				Tick(CArrayTemplate<uint16>* pauiArrived);

	size				NumPeople(void) const;
	SCityWalker*		Get(uint16 uiWho);
	bool				IsWalking(uint16 uiWho);
	bool				IsSeen(uint16 uiWho);
	bool				IsCrossing(uint16 uiWho);
	bool				IsOnFoot(SCityWalker* psWalker);
	int32				GetFeetHigh(SCityWalker* psWalker);
	bool				IsAboard(uint16 uiWho);
	SPlace				GetPlace(uint16 uiWho);
	size				NumWalking(void) const;
	uint16				GetWalking(size ui);
	bool				IsStood(uint16 uiWho);

	void				SetKeep(uint16 uiWho, int32 iKeep);
	void				AddInRoad(SInt32Vec2 sPlace);
	CCityPassing*		GetPassing(void);
	bool				IsBetween(uint16 uiWho);
	uint8				GetHeadingShown(uint16 uiWho);
	void				SetShuns(uint16 uiWho, uint8 uiShuns);
	void				SetGoods(uint16 uiWho, bool bGoods);
	void				SetStill(uint16 uiWho, bool bStill);
	void				SetKnocks(uint16 uiWho, uint16 uiUnit);
	void				SetStranger(uint16 uiWho, bool bStranger);
	void				StandAt(uint16 uiWho, SInt32Vec3 sFeet, int32 iStorey);
	bool				IsStill(uint16 uiWho);
	void				FaceWhat(uint16 uiWho, SInt32Vec3 sPlace);
	bool				IsWayNear(uint16 uiWho, SInt32Vec3 sPlace, int32 iFar);
	bool				GoAnotherWay(uint16 uiWho);

	CFootPaths*			GetPaths(void);
	CIndoorWays*		GetWays(void);
	CCityRoutes*		GetRoutes(void);
	CCityTraffic*		GetTraffic(void);
	CCityDrives*		GetDrives(void);
	CWayRooms*			GetWayRooms(void);
	CDoorTurns*			GetTurns(void);
	CWalkerCompany*		GetCompany(void);
	CWalkerMeetings*	GetMeetings(void);
	CWalkerLifts*		GetLifts(void);
	CWalkerRiding*		GetRiding(void);
	CWalkerDriving*		GetDriving(void);
	CWalkerRoadside*	GetRoadside(void);
	int32				GetTick(void);
	SPlace				GetLinePlace(SCityWalker* psWalker);
	int32				GetPace(SCityWalker* psWalker);
	bool				IsThere(SCityWalker* psWalker);
	uint16				GetWho(SCityWalker* psWalker);
	void				Walk(SCityWalker* psWalker, int32 iPace);
	bool				IsWatched(SCityWalker* psWalker);
	void				FaceTo(SCityWalker* psWalker, SInt32Vec3 sPlace);
	void				TakeStep(SCityWalker* psWalker);
	void				TakeRound(SCityWalker* psWalker, SPlace sFrom, CArrayTemplate<SIndoorStep>* pasRound);
	bool				LeaveByEscape(SCityWalker* psWalker, SPlace sFrom);
	bool				IsAnyShown(void);
	bool				IsHeldAtDoor(SCityWalker* psWalker);
	bool				KnockAtDoor(SCityWalker* psWalker);
	void				Face(SCityWalker* psWalker);
	bool				IsCellShown(SInt32Vec2 sCell);
	void				StartLeg(SCityWalker* psWalker, uint16 uiRoute);
	void				NextLeg(SCityWalker* psWalker);
	int32				Step(SCityWalker* psWalker, int32 iPace);
	void				Settle(SCityWalker* psWalker);
	void				SetSide(SCityWalker* psWalker, uint8 uiSide);
	void				AddWalking(uint16 uiWho);
	SCityWalker*		MakeReady(uint16 uiWho, SPlace sFrom, SPlace sGoal);
	void				FaceSquare(SCityWalker* psWalker, SInt32Vec3 sPlace);
	bool				IsHastening(SCityWalker* psWalker);
	void				TakeWay(SCityWalker* psWalker, SInt32Vec2 sCell, CArrayTemplate<SInt32Vec2>* pasWay);
	void				TakeDetour(SCityWalker* psWalker, CArrayTemplate<SInt32Vec2>* pasWay);

protected:
	void			AddBreath(SCityWalker* psWalker, int32 iBy);
	void			PassBreath(SCityWalker* psWalker);
	void			PlanRound(SCityWalker* psWalker);
	void			PlanClimb(SCityWalker* psWalker);
	void			StartClimb(SCityWalker* psWalker);
	void			StartEscape(SCityWalker* psWalker);
	void			StartClimbing(SCityWalker* psWalker, bool bShown);
	void			Climb(SCityWalker* psWalker);
	int32			GetPaceAlone(SCityWalker* psWalker);
	void			Begin(uint16 uiWho);
	bool			AdvanceBy(SCityWalker* psWalker, int32 iTicks, bool bAmongOthers);
	bool			IsLineInRoad(SCityWalker* psWalker);
	bool			IsLineOnStair(SCityWalker* psWalker);
	bool			CanSetOffFrom(SPlace sPlace);
	bool			FindOffStair(SCityWalker* psWalker, SPlace* psDest);
	bool			FindOffStairFrom(SCityWalker* psWalker, int32 iFrom, int32 iWay, SPlace* psDest);
	bool			IsGoingOn(SCityWalker* psWalker);
	void			StartIndoors(SCityWalker* psWalker, SPlace sFrom, SPlace sTo);
	int32			GetHiddenTicks(SCityWalker* psWalker, SPlace sFrom, SPlace sTo);
	void			Hide(SCityWalker* psWalker, int32 iTicks);
	void			FindHidden(void);
	void			StartOver(SCityWalker* psWalker);
	void			StartStreet(SCityWalker* psWalker);
	void			LayWay(SCityWalker* psWalker, bool bSkipFirst);
	int32			GetWayLeft(SCityWalker* psWalker);
	bool			IsOnLine(SCityWalker* psWalker, SInt32Vec3 sLine);
	void			Put(SCityWalker* psWalker, SInt32Vec3 sPlace);
	void			TurnOn(SCityWalker* psWalker);
	void			TakeIndoorStep(SCityWalker* psWalker);
	bool			IsInUnit(SInt32Vec2 sWalk, int32 iStorey, uint16 uiUnit);
	void			TellTraffic(void);
	void			FindTold(SCityWalker* psWalker, SWalkerTold* psTold);
	static void		ShareAlone(void* pvWalkers, size uiFrom, size uiEnd);
	bool			GoAlone(SCityWalker* psWalker);
	void			EndTick(SCityWalker* psWalker, uint32 uiWalked);
	static void		ShareTold(void* pvWalkers, size uiFrom, size uiEnd);
};


#endif // __CITY_WALKERS_H__

