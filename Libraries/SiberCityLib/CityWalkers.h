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
#include "CityRoutes.h"
#include "CityTraffic.h"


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
};


struct SCityWalker
{
	SPlace						sFrom;
	SPlace						sGoal;
	SInt32Vec3					sPlace;		//Where their feet are, in WALK_UNITS.
	SInt32Vec3					sNext;		//Where they're walking to in a straight line.
	SInt32Vec2					sKeep;		//Which of a game cell's fine cells they keep to out of doors.
	uint32						uiWalked;	//How far since they set off, for the walk's frames.
	int32						iHidden;	//Ticks until they can be seen again.
	uint16						uiRoute;	//Which leg of the trip they're on, or as many as there are if they've got there.
	uint16						uiRide;		//The vehicle they're on, if they're getting on or riding.
	uint16						uiStep;		//Which of the way's game cells, of the steps indoors or of the crossing's cells sNext is.
	int16						iStorey;
	uint8						uiLeg;		//EWalkLeg.
	uint8						uiPace;		//How far they walk in a tick, in WALK_UNITS.
	uint8						uiFacing;	//ECitySide.
	bool						bRunning;
	bool						bGoingOn;	//They were walking already when they were given this way, and go on from where they are.
	int32						iStopped;	//The tick that they were last stopped on while they walked.
	CArrayTemplate<SRouteLeg>	asRoute;	//The parts of the trip.
	CArrayTemplate<SInt32Vec2>	asWay;		//The game cells of the streets.
	CArrayTemplate<SIndoorStep>	asIndoors;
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
	bool			IsOnRide(SCityWalker* psWalker);
	bool			IsAboard(uint16 uiWho);
	SPlace			GetPlace(uint16 uiWho);
	size			NumWalking(void) const;
	uint16			GetWalking(size ui);

protected:
	int32			GetPace(SCityWalker* psWalker);
	void			Begin(uint16 uiWho);
	bool			IsThere(SCityWalker* psWalker);
	bool			IsOnFoot(SCityWalker* psWalker);
	bool			IsGoingOn(SCityWalker* psWalker);
	bool			IsOnPlatform(SCityWalker* psWalker);
	SRouteLeg*		GetLeg(SCityWalker* psWalker);
	void			StartLeg(SCityWalker* psWalker, uint16 uiRoute);
	void			StartIndoors(SCityWalker* psWalker, SPlace sFrom, SPlace sTo);
	int32			GetHiddenTicks(SCityWalker* psWalker, SPlace sFrom, SPlace sTo);
	void			FindHidden(void);
	void			StartOver(SCityWalker* psWalker);
	void			StartStreet(SCityWalker* psWalker);
	void			StartRide(SCityWalker* psWalker);
	void			Ride(SCityWalker* psWalker);
	void			WaitForRide(SCityWalker* psWalker);
	void			LeaveRide(SCityWalker* psWalker);
	void			GoDown(SCityWalker* psWalker);
	int32			SkipRide(SCityWalker* psWalker, int32 iTicks);
	int32			Step(SCityWalker* psWalker, int32 iPace);
	uint16			GetWho(SCityWalker* psWalker);
	void			TakeStepOver(SCityWalker* psWalker);
	void			Walk(SCityWalker* psWalker, int32 iPace);
	void			TakeStep(SCityWalker* psWalker);
	void			TakeIndoorStep(SCityWalker* psWalker);
	bool			MustWait(SCityWalker* psWalker);
	void			Face(SCityWalker* psWalker);
	void			TellTraffic(void);
};


#endif // __CITY_WALKERS_H__

