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
#ifndef __WAY_ROOMS_H__
#define __WAY_ROOMS_H__
#include "BaseLib/DataOnDisk.h"
#include "CityPassing.h"
#include "CityRoutes.h"
#include "CityTraffic.h"
#include "LiftCars.h"


class CFileReader;
class CFileWriter;


#define HEADING_NONE	0xff


//How someone's getting along.
enum EWalkLeg
{
	WK_None,		//They aren't going anywhere.
	WK_Waiting,		//For their way to be found.
	WK_Indoors,
	WK_Street,
	WK_Over,		//On a walkway or a bridge between two buildings.
	WK_Climbing,	//In at a window from the street, or down a fire escape.
	WK_AtStop,		//Waiting for a bus or a train, or on their way up to it,
	WK_GettingOn,
	WK_Riding,		//on it, out of sight,
	WK_GettingOff,	//and on their way down from the platform.
	WK_ToVehicle,	//Off the pavement to what they're going to drive or ride along in,
	WK_GettingIn,	//at its door,
	WK_Driving,		//in it, out of sight,
	WK_FromVehicle,	//and back to the pavement.
	WK_Hidden,		//Indoors where nobody's looking, or in a closed bridge: they take the time it would.
	WK_Beside,		//At somebody's side, wherever they go.
};


//What the step after the one that somebody's on takes them onto from a pavement.
enum EWayKerb
{
	WB_Unknown,		//It hasn't been looked at.
	WB_None,		//Nothing, or they're in the road already.
	WB_Crossing,
	WB_Road,		//Where there's no crossing.
};


//Why somebody runs who could as well walk.
enum EWalkHaste
{
	HA_None,
	HA_Late,		//They should be there by now, or won't be in time at a walk.
	HA_Jog,			//For the sake of it.
	HA_Courier,		//Between their scooter and a door, whatever they're carrying.
};


//Somebody who has just got on a bus or a train.
struct SRideTaken
{
	uint16	uiWho;
	uint16	uiWith;		//Whom they're beside, or themselves.
	bool	bTrain;
	uint8	uiSpare;
};

DATA_OF_FIXED_WIDTH(SRideTaken, 6);


//Whether somebody paid for the ride that they're on.
enum ERideTicket
{
	TKT_Paid,		//Or rides free.
	TKT_None,
	TKT_Caught,		//They had none, and have been fined.
};


//All of somebody who walks but the way that they've to go.
struct SWalkerNow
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
	uint16						uiRoute;	//Which leg of the trip they're on, or as many as there are if they've got there.
	uint16						uiRide;		//The vehicle they're on, if they're getting on or riding,
	uint8						uiParty;	//and how many places there they and whoever's at their side have.
	bool						bDrives;	//It's a bus that they drive, and they stay in it until they're told that they don't any more.
	bool						bOnDuty;	//They mind the platform that they've gone up to, and stay there until they're told to come down.
	bool						bLeaves;	//They ride or drive until they're out of the city.
	bool						bDozes;		//They're asleep on what they ride in, and don't get off.
	uint8						uiTicket;	//ERideTicket, of the last ride that they had on this way.
	uint16						uiStep;		//Which of the way's game cells, of the steps indoors, of the crossing's cells or of the turns up to a stop sNext is.
	uint16						uiRoom;		//Of asRoom, the place that sNext is.
	uint16						uiKerbStep;	//The uiStep that uiKerb is of.
	uint8						uiKerb;		//EWayKerb.  It's asked of everybody each tick, and is the same until their next step or another way.
	bool						bStill;		//They stand where they are, to look at something.
	int16						iStorey;
	uint8						uiLeg;		//EWalkLeg.
	uint8						uiPace;		//How far they walk in a tick, in WALK_UNITS.
	uint8						uiFacing;	//ECitySide, the nearest to the way that they're going: what's at their side goes by it.
	uint8						uiHeading;	//The way that they're drawn facing, of VEHICLE_HEADINGS, once they've turned to it,
	uint8						uiTurned;	//and how far round they are by now.  HEADING_NONE if they were put where they are and have nothing to turn from.
	bool						bRunning;	//Whatever it takes out of them: they're after somebody, or get away, or go to somebody's aid.
	uint8						uiHaste;	//EWalkHaste: they run for as long as they've breath, where there's room.
	bool						bJogs;		//They're out for a jog, and not for a walk.
	uint16						uiBreath;	//How much more they can run, BREATH_RUN for each tick of it,
	uint16						uiBreathMost;	//and how much once they've rested.
	bool						bPuffed;	//It's gone, and they walk until they've half of it again.
	bool						bVia;		//They go round by sVia, on foot.
	bool						bClimbs;	//They get in at a window that's over sVia, and are at sClimbsTo then.
	bool						bGoingOn;	//They were walking already when they were given this way, and go on from where they are.
	int32						iBreathAt;	//The tick that uiBreath is right at.
	SPlace						sVia;
	SPlace						sClimbsTo;
	int32						iStopped;	//The tick that they were last stopped on while they walked.
	uint16						uiStood;	//Ticks since they last moved.
	uint16						uiWaited;		//Ticks that they've waited, on this way, for whoever's where they're going.
	uint16						uiKnocks;	//Whose door they've to be let in at, or CITY_NONE: an SCityHome.
	uint16						uiKnocked;	//Ticks that they've stood at it.
	bool						bStranger;	//They don't know the code of the door where they're going, and nobody's let them in yet.
	bool						bUnseen;	//They're beside somebody who can't be seen.
	uint16						uiBeside;	//Whom they're beside, or PASS_NONE,
	uint8						uiBesideAt;	//and which of BESIDE_MOST places they have: at their side, behind them, or behind whoever's at their side.
	uint8						uiPaceMost;	//What they walk at so that whoever's beside them keeps up.  0 if nobody is.
	uint8						uiShuns;	//What a street's known for, of 255, that they go round.  0 if they don't care.
	bool						bGoods;		//They're carrying something.
	bool						bNoRides;	//They walk where others would go by bus or train.
	uint8						uiRoadFrom;	//How many there have to be in front of them until they'd sooner walk in the road.  0 if they never would.
	uint8						uiCutsFrom;	//How many game cells nearer it has to be until they cross where there's no crossing.  0 if they don't, and then they wait for the lights too.
	uint8						uiSeat;		//1 more than which of a bus stop's they wait on, or 0 if they stand.
	uint8						uiBack;		//EBackUse, of what they're going in.
	bool						bStowed;	//What they were carrying is in the back of it.
	SLiftRide					sLift;		//In a lift that's watched.
	SPassing					sPassing;
};

DATA_OF_FIXED_WIDTH(SWalkerNow, 224);


struct SCityWalker : public SWalkerNow
{
	CArrayTemplate<SRouteLeg>	asRoute;	//The parts of the trip.
	CArrayTemplate<SInt32Vec2>	asWay;		//The game cells of the streets.
	CArrayTemplate<SIndoorStep>	asIndoors;
	CArrayTemplate<SInt32Vec3>	asClimb;	//Where their feet go on the way in at a window.
	CArrayTemplate<SWayRoom>	asRoom;		//Along the leg that they're on, if they're seen on it.

	void		Init(CRandom* pcRandom);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	SRouteLeg*	GetLeg(void);
	SInt32Vec3	GetLine(void);
};


//The line that people take along each leg of their trips, step by step, and how much room there is beside it for them to get
//by each other.  It keeps none of it: that's in each SCityWalker.
class CWayRooms
{
protected:
	CFootPaths*		mpcPaths;
	CIndoorWays*	mpcWays;
	CCityRoutes*	mpcRoutes;
	CCityTraffic*	mpcTraffic;		//May be NULL.

public:
	void		Init(void);

	void		Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRoutes* pcRoutes, CCityTraffic* pcTraffic);

	size		NumSteps(SCityWalker* psWalker);
	SInt32Vec3	GetStepSpot(SCityWalker* psWalker, size uiStep);
	SInt32Vec3	GetStreetSpot(SCityWalker* psWalker, size uiStep);
	void		Straighten(SCityWalker* psWalker);
	bool		IsInTraffic(SInt32Vec2 sCell);

	void		Find(SCityWalker* psWalker);
	uint16		GetLastOf(SCityWalker* psWalker, uint16 uiStep);
	size		GetNow(SCityWalker* psWalker);
	SInt32Vec2	GetLeftAt(SCityWalker* psWalker, size uiRoom);
	bool		IsRoomAt(SCityWalker* psWalker, SInt32Vec3 sPlace, int32 iStorey);
	bool		IsInWall(SCityWalker* psWalker, SInt32Vec3 sLine, SInt32Vec2 sAside);

protected:
	SInt32Vec2	GetMiddle(SCityWalker* psWalker);
	SInt32Vec2	GetLeftTo(SCityWalker* psWalker, SInt32Vec3 sFrom, SInt32Vec3 sTo, size uiStep);
	int32		GetKnown(SCityWalker* psWalker, size uiStep);
	void		Add(SCityWalker* psWalker, SInt32Vec3 sFrom, SInt32Vec3 sTo, uint16 uiStep, int32 iStorey, int32 iKnown);
	void		Narrow(SCityWalker* psWalker, SWayRoom* psRoom, SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iStorey);
	int32		GetBeside(SCityWalker* psWalker, SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iStorey, int32 iSide);
};


#endif // __WAY_ROOMS_H__

