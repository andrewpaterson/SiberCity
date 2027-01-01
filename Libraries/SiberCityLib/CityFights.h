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
#ifndef __CITY_FIGHTS_H__
#define __CITY_FIGHTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec3.h"
#include "CityTraffic.h"
#include "IndoorWays.h"
#include "StandingPlaces.h"


class CObjectReader;
class CObjectWriter;


#define FIGHT_ROAD_TICKS	100		//At most, that anybody's in the road for in a fight.


//What the two of them are at for a moment.
enum EFightMove
{
	FM_Circle,
	FM_Swing,
	FM_Shove,

	FM_Num,
};


//How a fight gets into the road.
enum EFightRoad
{
	FR_Never,		//There's none near, or it has been.
	FR_Out,			//One's shoving the other that way.
	FR_Back,
};


//One of two who fight, as they're drawn.
struct SCityFighter
{
	SInt32Vec2	sFeet;		//In WALK_UNITS.
	uint32		uiWalked;
	uint16		uiWho;
	uint8		uiFacing;	//ECitySide.
	uint8		uiPose;		//PERSON_POSE.
};


struct SCityFight
{
	SCityFighter	asWho[2];	//Whoever began it is the first.
	SInt32Vec2		sMiddle;	//Between the two of them, in WALK_UNITS,
	SInt32Vec2		sHome;		//and where that was when they came together.
	SInt32Vec2		sVia;		//Where whoever began it goes first, to get round what's between them,
	SPlace			sPlace;		//Where the second was when it began, whose room they stay in.
	int32			iStorey;
	int32			iAngle;		//Which way the second is from the first.
	int32			iTicks;		//Since they came together.  Less than 0 until they have.
	int32			iInRoad;	//Ticks that either was in the road for.
	int32			iWaited;	//Ticks that they've been at the kerb.
	uint32			uiNumber;	//No other has it.
	uint16			uiBegan;	//The minute, as CPersonWorld's fights have it.
	uint8			uiRoad;		//EFightRoad,
	uint8			uiToRoad;	//and the ECitySide that it's on.
	uint8			uiMove;		//EFightMove,
	uint8			uiStrikes;	//and which of the two makes it.
	bool			bHeld;		//Somebody has hold of them.
	bool			bVia;		//and whether they've still to get there.
};


//The two of each fight that's watched, who go round each other, swing and shove, and sometimes end up in the road for a moment.
//Whether there's a fight, and how it ends, is CPersonWorld's to say.
class CCityFights
{
protected:
	CIndoorWays*					mpcWays;
	CFootPaths*						mpcPaths;
	CCityTraffic*					mpcTraffic;		//May be NULL.
	CStandingPlaces*				mpcStanding;
	CArrayTemplate<SCityFight>		masFights;
	uint32							muiNumber;		//The last's.

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CIndoorWays* pcWays, CFootPaths* pcPaths, CCityTraffic* pcTraffic, CStandingPlaces* pcStanding);
	void			SetNumber(uint32 uiNumber);
	bool			Write(CObjectWriter* pcFile);
	bool			Read(CObjectReader* pcFile);
	void			Add(uint16 uiWho, uint16 uiOther, uint16 uiBegan, SPlace sPlace, SInt32Vec3 sFeet, SInt32Vec3 sOther);
	void			Remove(size uiFight);
	void			Tick(void);

	size			Num(void) const;
	SCityFight*		Get(size uiFight);
	SCityFight*		FindOf(uint16 uiWho);
	SCityFighter*	FindFighter(uint16 uiWho);
	bool			IsInRoad(SInt32Vec2 sFeet);

protected:
	void			PassFight(SCityFight* psFight);
	void			ComeTogether(SCityFight* psFight);
	void			FindRoad(SCityFight* psFight);
	void			ChooseMove(SCityFight* psFight);
	void			GoRound(SCityFight* psFight, int32 iTurn);
	bool			Push(SCityFight* psFight, SInt32Vec2 sBy);
	void			PassRoad(SCityFight* psFight);
	void			WaitAtKerb(SCityFight* psFight);
	void			MoveBoth(SCityFight* psFight);
	void			Move(SCityFight* psFight, SCityFighter* psWho, SInt32Vec2 sTo, int32 iPace);
	void			Pose(SCityFight* psFight, int32 iInto);
	void			FaceBoth(SCityFight* psFight);
	SInt32Vec2		GetApart(int32 iAngle, int32 iFar);
	bool			CanBeAt(SCityFight* psFight, SInt32Vec2 sFeet);
	bool			CanBothBe(SCityFight* psFight, SInt32Vec2 sMiddle, int32 iAngle);
	bool			CanComeBy(SCityFight* psFight, SInt32Vec2 sFeet);
	bool			CanGetTo(SCityFight* psFight, SInt32Vec2 sFrom, SInt32Vec2 sTo);
	bool			CanBothGetTo(SCityFight* psFight, SInt32Vec2 sMiddle, int32 iAngle);
	void			FindMeeting(SCityFight* psFight);
	void			FindWayRound(SCityFight* psFight, int32 iMost);
};


#endif // __CITY_FIGHTS_H__

