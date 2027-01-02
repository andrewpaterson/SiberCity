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
#ifndef __CITY_PASSING_H__
#define __CITY_PASSING_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "FootPaths.h"
#include "CityUnits.h"


class CFileReader;
class CFileWriter;
class CCityWalkers;


#define PASS_BODY			168					//How far apart the middles of two are who hardly touch,
#define PASS_BRUSH			(2 * WALK_UNITS)	//and of two who brush by.
#define PASS_NEAREST		112					//Nobody gets nearer unless they squeeze.
#define PASS_BODY_CLOSE		128					//The same three in a crowd, or for someone who's turned sideways.
#define PASS_BRUSH_CLOSE	80
#define PASS_NEAREST_CLOSE	72
#define PASS_QUEUE			208					//Nor nearer than this behind or beside whoever waits at the same kerb,
#define PASS_QUEUE_WIDE		4					//where they stand so many beside one another,
#define PASS_QUEUE_LANE		213					//so far apart.
#define PASS_CROWD			4					//It's one if so many others are about someone,
#define PASS_CROWD_FAR		512					//so near.
#define PASS_LANE_KEPT		96					//How far to the left of the middle most people keep,
#define PASS_LANE_MOST		160					//and the furthest to either side of it that they go,
#define PASS_LANE_STEP		32					//by so much at a time.
#define PASS_ROOM_FAR		(2 * WALK_UNITS)	//Between two places along a way whose room is known,
#define PASS_ROOM_MOST		(2 * PASS_LANE_MOST)	//and how far to each side it's looked for, so that the middle of a corridor's found from along its wall.
#define PASS_EASE_WHOLE		8					//Someone's pace is as many of these parts of it as they aren't held up by.
#define PASS_SAMPLES		12					//How far ahead people look: so many times,
#define PASS_SAMPLE_TICKS	8					//so many ticks apart.
#define PASS_LOOK_TICKS		4					//Between one look and the next.
#define PASS_NEAR			12					//As many others are minded at once.
#define PASS_BUCKETS		256
#define PASS_NONE			0xffff
#define PASS_ROAD_UNKNOWN	INT16_MAX


//How someone's getting on with whoever's in their way.
enum EPassState
{
	PS_None,
	PS_Blocked,		//They stand before one another, and neither can get by.
	PS_Back,		//They go back to where there's room to be passed,
	PS_Aside,		//and stand there until the other's by.
};


//What someone does about a pavement that's too full for them.
enum ERoadside
{
	RO_None,
	RO_Out,			//They walk along the edge of the road beside it,
	RO_Back,		//or are on their way up from there.
};


//A place along a way, and how much room there is beside it.
struct SWayRoom
{
	SInt32Vec3	sPlace;			//WALK_UNITS.
	int16		iLeft;			//How far to each side of it someone can walk.  Less than 0 if something stands on the line and they can only walk to its other side.
	int16		iRight;
	int16		iRoad;			//How far to the left someone can walk along the edge of the road, or to the right if it's less than 0.  0 if they
								//can't, and PASS_ROAD_UNKNOWN until it matters.
	uint16		uiStep;			//The step of the way that it's on.
};

DATA_OF_FIXED_WIDTH(SWayRoom, 20);


//How someone gets along among others, beside the line of their way.
struct SPassing
{
	SInt32Vec2	sAside;			//How far from their line they are, in WALK_UNITS.
	int16		iKeep;			//How far to the left of the middle of the room there is they'd rather be, or to the right if it's less than 0,
	int16		iLane;			//and mean to be.
	uint16		uiHeldBy;		//Who's in their way, or PASS_NONE.
	uint16		uiHeld;			//Ticks that they've been held up for.
	uint16		uiBackTo;		//The place along their way that they go back to.
	uint16		uiState;		//EPassState,
	uint16		uiLeft;			//and ticks until it's over, whatever happens.
	uint16		uiFor;			//Whom they stand before, or let by.
	uint8		uiEase;			//Of PASS_EASE_WHOLE: how much of their pace they go at,
	uint8		uiEaseTo;		//and are about to.
	uint8		uiSqueeze;		//Ticks more that they push by whoever's in their way.
	uint8		uiSideways;		//Ticks more that they turn sideways to get by,
	uint8		uiShoulder;		//and that they're drawn so, as they go by somebody on a stair.
	uint8		uiRoadside;		//ERoadside,
	uint8		uiRoadFor;		//and how many looks they've been at it, or have found the pavement too full.
	uint8		uiRoadBy;		//EVehicleKind: what they get out of the way of, VK_Max for nothing.
	bool		bRoadRuns;		//It's close by.
	bool		bMisjudges;		//They run out in front of something that can't stop.
	uint8		uiShoved;		//Ticks more that they stumble to one side,
	uint8		uiStuck;		//Ticks that they've hardly got on for, less those since in which they have.
	SInt32Vec2	sShove;			//so far in each.
	int16		iDown;			//How far under their line they are, in the road.
	bool		bCrowd;			//There are so many about that they brush by one another.
	uint8		uiNear;			//How many they mind.
	uint16		auiNear[PASS_NEAR];

	void	Init(void);
	void	Clear(void);
	void	EndMeeting(void);
	bool	IsClose(void) const;
};

DATA_OF_FIXED_WIDTH(SPassing, 72);


//Where someone's line will be, some time ahead.
struct SPassAt
{
	SInt32Vec3	sPlace;
	SInt32Vec2	sLeft;			//To the left of the way there, 256 long.
	int16		iLeft;			//The room to each side.
	int16		iRight;
	int16		iRoad;			//As SWayRoom has it, or 0 if it isn't known.
	int16		iSpare;
};

DATA_OF_FIXED_WIDTH(SPassAt, 28);


//Someone there, as whoever's near sees them.
struct SPassedAt
{
	SPassAt		asAt[PASS_SAMPLES + 1];		//Of someone who walks at their whole pace.
	SInt32Vec3	sPlace;
	SInt32Vec3	sGoal;						//Where the last of asAt is.
	int32		iPace;
	uint16		uiWho;
	uint16		uiBeside;					//Who doesn't mind them, as they walk together.  PASS_NONE for nobody.
	uint16		uiNext;						//In the same bucket.
	bool		bRunning;
	bool		bWaits;						//At a kerb.
	bool		bOnStair;					//Where there's only just room for two, and nobody slows down for that.
	bool		bEnds;						//sGoal is where their whole way ends.
	bool		bToKerb;					//They'll have to wait at one, which is their next step or where they are,
	uint8		uiSpare;
	SInt32Vec2	sKerb;						//and this is it: a game cell.
};

DATA_OF_FIXED_WIDTH(SPassedAt, 412);


struct SPassed : public SPassedAt
{
	SPassing*	psPassing;					//NULL for someone who stands still.
};


//Those who somebody minds, the nearest first, and where each will be at every time ahead.
struct SPassNear
{
	SPassed*	apsNear[PASS_NEAR];
	SInt32Vec3	aasPlaces[PASS_NEAR][PASS_SAMPLES + 1];
	size		uiNear;
};


//Has people see one another early and get by: who'll be in whose way is found some seconds ahead, one of the two moves over a
//little at a time or lets the other by, and neither turns to do it.  Only those who are seen are put in it.
//
//They look one after another, and each takes what those before them mean to do as settled.  So of two who'd meet the first to
//look gives way, and the other finds that there's nothing to be done.
class CCityPassing
{
protected:
	CArrayTemplate<SPassed>		masPassed;
	CArrayTemplate<uint16>		mauiIndex;				//Of each person in it, or PASS_NONE.
	uint16						mauiBuckets[PASS_BUCKETS];
	size						muiSqueezes;			//How often there was no other way than to push by.

public:
	void		Init(void);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile, CCityWalkers* pcWalkers);		//Once it's made, and they're read.
	void		Make(size uiPeople);

	void		Begin(void);
	SPassed*	Add(uint16 uiWho, SPassing* psPassing, SInt32Vec3 sPlace, int32 iPace);
	void		FindAhead(SPassed* psPassed, SInt32Vec3 sLine, CArrayTemplate<SWayRoom>* pasRoom, size uiRoom);
	void		Look(void);

	SPassed*	Get(uint16 uiWho);
	size		Num(void) const;
	SPassed*	GetPassed(size ui);
	bool		IsWalker(uint16 uiWho);

	void		Move(uint16 uiWho, SInt32Vec3 sPlace);
	bool		CanMove(uint16 uiWho, SInt32Vec3 sTo, uint16* puiBy);
	uint16		FindBlocker(uint16 uiWho);
	bool		IsInQueue(uint16 uiWho, uint16 uiOther);
	bool		IsClearOf(SInt32Vec3 sPlace, uint16 uiOther);
	bool		IsRoomAt(SInt32Vec3 sPlace, int32 iNearest = PASS_NEAREST_CLOSE);
	uint16		FindStander(SInt32Vec3 sPlace);
	void		Squeeze(SPassing* psPassing);
	void		Push(SPassing* psPassing);
	bool		IsMetClose(uint16 uiWho, int32 iFar);
	int32		CountAhead(uint16 uiWho, int32 iFar, int32 iWide);
	int32		CountInRoad(SInt32Vec3 sPlace, int32 iFar);
	size		NumSqueezes(void) const;

protected:
	size		GetBucket(int32 iX, int32 iY) const;
	void		LookFrom(SPassed* psMe);
	void		FindNear(SPassed* psMe, SPassNear* psDest);
	bool		IsMinded(SPassed* psMe, SPassed* psOther);
	void		FindPlaces(SPassed* psPassed, int32 iLane, int32 iEase, SInt32Vec3* asDest);
	int32		GetSoon(SPassed* psMe, SPassed* psOther);
	int32		GetMeeting(SInt32Vec3* asMe, SInt32Vec3* asOther, bool bClose, bool bQueue, int32 iSoon, int32* piLater);
	int32		GetCost(SPassed* psMe, int32 iLane, int32 iEase, SPassNear* psNear, uint16* puiWorst);
};


int32		GetWalkFar(SInt32Vec3 sOne, SInt32Vec3 sOther);
int32		GetPassFar(SInt32Vec3 sOne, SInt32Vec3 sOther);
SInt32Vec2	GetPassLeft(SInt32Vec3 sFrom, SInt32Vec3 sTo);
SInt32Vec2	GetPassOffset(SInt32Vec2 sLeft, int32 iLane);
SInt32Vec3	GetPassBeside(SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iLane);
int32		GetPassLane(SInt32Vec2 sAside, SInt32Vec2 sLeft);
int32		GetPassAside(int32 iLane, int32 iLeft, int32 iRight);
int32		GetPassQueueLane(int32 iLane);
int32		GetPassOver(int32 iPace, bool bStands);
int32		GetPassTo(SPassing* psPassing, int32 iLane, int32 iLeft, int32 iRight, int32 iRoad);


#endif // __CITY_PASSING_H__

