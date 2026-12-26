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
#include "CityTraffic.h"
#include "IndoorWays.h"


//How someone's getting along.
enum EWalkLeg
{
	WK_None,		//They aren't going anywhere.
	WK_Waiting,		//For their way to be found.
	WK_Indoors,
	WK_Street,
	WK_Hidden,		//Indoors where nobody's looking: they take the time it would.
};


//Which part of a trip they're on.
enum EWalkPart
{
	WKP_Out,		//From where they were to the street,
	WKP_Street,		//along it,
	WKP_In,			//and in.  From one room to another in a building it's all there is.
	WKP_Done,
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
	uint16						uiDoorOut;	//CITY_NONE if they set off from the street,
	uint16						uiDoorIn;	//and if they stay there.
	uint16						uiStep;		//Which of the way's game cells, or of the steps indoors, sNext is.
	int16						iStorey;
	uint8						uiLeg;		//EWalkLeg.
	uint8						uiPart;		//EWalkPart.
	uint8						uiPace;		//How far they walk in a tick, in WALK_UNITS.
	uint8						uiFacing;	//ECitySide.
	bool						bRunning;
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
	CCityTraffic*				mpcTraffic;		//May be NULL.
	CArrayTemplate<SCityWalker>	masWalkers;		//By who they are.
	CArrayTemplate<uint16>		mauiWalking;	//Those who are.
	CArrayTemplate<uint16>		mauiWaiting;	//The first is next to have their way found.
	SInt32Vec2					msShown;		//The middle of what's watched, a game cell,
	int32						miShownFar;		//and how far it is to its edges.  -1 if nothing is.

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityTraffic* pcTraffic, size uiPeople, uint32 uiSeed);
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
	SPlace			GetPlace(uint16 uiWho);
	size			NumWalking(void) const;
	uint16			GetWalking(size ui);

protected:
	int32			GetPace(SCityWalker* psWalker);
	void			Begin(uint16 uiWho);
	void			StartPart(SCityWalker* psWalker, EWalkPart ePart);
	void			StartIndoors(SCityWalker* psWalker, SPlace sFrom, SPlace sTo, bool bFromDoor);
	void			StartStreet(SCityWalker* psWalker);
	void			Walk(SCityWalker* psWalker, int32 iPace);
	void			TakeStep(SCityWalker* psWalker);
	void			TakeIndoorStep(SCityWalker* psWalker);
	bool			MustWait(SCityWalker* psWalker);
	bool			IsBetweenLots(SCityWalker* psWalker);
	SInt32Vec2		GetStreetCell(SPlace sPlace, uint16 uiDoor);
	void			Face(SCityWalker* psWalker);
	void			TellTraffic(void);
};


#endif // __CITY_WALKERS_H__

