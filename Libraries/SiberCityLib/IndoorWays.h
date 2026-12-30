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
#ifndef __INDOOR_WAYS_H__
#define __INDOOR_WAYS_H__
#include "CityPlaces.h"
#include "FootPaths.h"
#include "RoomFloor.h"


#define INDOOR_ROWS			256		//A storey that's walked on is kept in one of these rows, by which it is,
#define INDOOR_BESIDE		4		//with the others of that row that were walked on last.
#define INDOOR_LIFT_TICKS	30		//Of waiting for one,
#define INDOOR_LIFT_STOREY	8		//and of going by each storey.
#define STAIR_BUSY			10		//With so many on a stair, even those who go only a storey take the lift,
#define LIFT_BUSY			4		//unless so many wait for that.
#define LIFT_GLASS_FURTHER	112		//Fine cells more that they'd go to a glass one.


//A door between a building and the street, or a gap in the fence round it.
struct SStreetDoor
{
	SInt32Vec2	sInside;		//The fine cell someone's at when they've come in,
	SInt32Vec2	sOutside;		//and the game cell outside.
	uint16		uiPart;			//The first of the doors that can be walked to from it without going out.
};


//How a room is got to.  Either may be CITY_NONE.
struct SRoomWay
{
	uint16		uiCore;			//The city's, of the stair it's got to by, over the ground.
	uint16		uiDoor;			//The one to the street.
};


//The end of one straight line of a way through a building.
struct SIndoorStep
{
	SInt32Vec2	sPlace;			//A fine cell.
	int16		iStorey;
	bool		bLift;			//They've gone from the step before in the lift.
	bool		bHead;			//It's the last step of a flight, a fine cell under its storey's floor.
	uint16		uiCore;			//Whose lift or stair they've come by, CITY_NONE along a floor.
};


//A storey that's kept.
struct SIndoorFloor
{
	CRoomFloor	cFloor;
	uint32		uiUsed;		//When it last was, 0 if there's none.
};


//What a way isn't to go by.
struct SIndoorShun
{
	SPlace	sPlace;		//On its storey it's to go no nearer to there
	int32	iFar;		//than this many fine cells, if that isn't 0.
	bool	bStair;		//It's not to go by any stair,
	bool	bLift;		//or by the lift.
	bool	bGoods;		//They're carrying something, and go by a goods lift sooner than by a stair.
};


//Ways inside the buildings that are divided into rooms: round what stands there, through the doors, up and down the stairs
//or in the lift, and out to the street.
class CIndoorWays
{
protected:
	CCityGrid*					mpcGrid;
	CCityRooms*					mpcRooms;
	CFootPaths*					mpcPaths;
	CArrayTemplate<SStreetDoor>	masDoors;
	CArrayTemplate<SRoomWay>	masRooms;					//By the city's rooms.
	CArrayTemplate<uint16>		mauiCoreDoors;				//By its cores.
	CArrayTemplate<uint16>		mauiGroundDoors;			//By game cell, that of the ground of a divided lot where it's in no room.  CITY_NONE for all other ground.
	CArrayTemplate<uint16>		mauiYardDoors;				//For each lot the door of what's on it, if its ground's got to by that as its rooms are: a prison's yard.
	CArrayTemplate<uint16>		mauiOnStairs;				//How many people are, by its cores,
	CArrayTemplate<uint16>		mauiAtLifts;				//and how many wait for the lift.
	CFloorPatterns				mcPatterns;					//All the storeys'.
	CArrayTemplate<SIndoorFloor>	masFloors;				//INDOOR_BESIDE for each of INDOOR_ROWS.
	uint32						muiUses;
	size						muiNoWay;					//Rooms that can't be got to.
	CArrayTemplate<SInt32Vec2>	masLine;

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CCityThreads* pcThreads = NULL);

	size			NumDoors(void) const;
	SStreetDoor*	GetDoor(size uiDoor);
	SRoomWay*		GetRoomWay(size uiRoom);
	size			NumCores(void) const;
	SRoomCore*		GetCore(size uiCore);
	uint16			GetCoreOf(SPlace sPlace);
	uint16			GetRoomAt(SPlace sPlace);
	uint16			GetHomeOf(uint16 uiRoom);
	uint16			GetDoorOf(SPlace sPlace);
	SInt32Vec2		GetStreetCell(SPlace sPlace);
	uint16			GetLotOf(SPlace sPlace);
	bool			IsSameLot(SPlace sOne, SPlace sOther);
	bool			IsSamePart(SPlace sOne, SPlace sOther);
	size			NumNoWay(void) const;

	bool			FindWay(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, bool bGoods = false);
	bool			FindWayRound(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, SPlace sAvoided, bool bStair, bool bGoods = false);
	bool			FindWayByStair(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo);
	int32			GetFar(SPlace sFrom, SPlace sTo);
	void			ClearStairs(void);
	void			AddOnStair(uint16 uiCore);
	void			AddAtLift(uint16 uiCore);
	bool			CanStand(SPlace sPlace);
	int32			GetFloorHeight(SInt32Vec2 sFine, int32 iStorey);

protected:
	void			ForgetFloors(void);
	void			MakeLots(CCityThreads* pcThreads);
	SPlace			GetStandNear(size uiLot, SPlace sPlace);
	CRoomFloor*		GetFloor(size uiLot, int32 iStorey);
	bool			FindWayBy(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, const SIndoorShun* psShun);
	SInt32Vec2		AddStart(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiLot, SPlace sFrom);
	bool			AddCoreWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun);
	uint16			FindLiftFrom(uint16 uiCore, SInt32Vec2 sAt, int32 iHighest);
	bool			AddLiftWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun);
	bool			AddStairWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun);
	bool			AddLine(CArrayTemplate<SIndoorStep>* pasDest, size uiLot, int32 iStorey, SInt32Vec2 sFrom, SInt32Vec2 sTo, const SIndoorShun* psShun);
	void			AddStep(CArrayTemplate<SIndoorStep>* pasDest, SInt32Vec2 sPlace, int32 iStorey, bool bLift, uint16 uiCore);
};


SInt32Vec2	GetStairFoot(const SRoomCore* psCore);
SInt32Vec2	GetBesideWall(SInt32Vec2 sCell, ECitySide eSide, int32 iOut);
SIndoorStep	MakeFootStep(SPlace sPlace);


#endif // __INDOOR_WAYS_H__

