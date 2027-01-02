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
#include "BaseLib/DataOnDisk.h"
#include "CityPlaces.h"
#include "FootPaths.h"
#include "RoomFloor.h"
#include "IndoorDoors.h"
#include "IndoorFloors.h"


class CFileReader;
class CFileWriter;


#define INDOOR_LIFT_TICKS	30		//Of waiting for one,
#define INDOOR_LIFT_STOREY	8		//and of going by each storey.
#define STAIR_BUSY			10		//With so many on a stair, even those who go only a storey take the lift,
#define LIFT_BUSY			4		//unless so many wait for that.
#define LIFT_GLASS_FURTHER	112		//Fine cells more that they'd go to a glass one,
#define LIFT_WAIT_FURTHER	24		//and for each who waits for another.


//The end of one straight line of a way through a building.
struct SIndoorStep
{
	SInt32Vec2	sPlace;			//A fine cell.
	int16		iStorey;
	bool		bLift;			//They've gone from the step before in the lift.
	bool		bHead;			//It's the last step of a flight, a fine cell under its storey's floor.
	uint16		uiCore;			//Whose lift or stair they've come by, CITY_NONE along a floor.
	uint16		uiSpare;
};

DATA_OF_FIXED_WIDTH(SIndoorStep, 16);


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
//or in the lift, and out to the street.  Its doors (CIndoorDoors) are how each room's got to from the street, and its floors (CIndoorFloors) the storeys that are
//walked on.
class CIndoorWays
{
protected:
	CCityGrid*					mpcGrid;
	CCityRooms*					mpcRooms;
	CFootPaths*					mpcPaths;
	CArrayTemplate<uint16>		mauiOnStairs;				//How many people are, by its cores,
	CArrayTemplate<uint16>		mauiAtLifts;				//and how many wait for the lift.
	CArrayTemplate<SInt32Vec2>	masLine;
	CIndoorDoors				mcDoors;
	CIndoorFloors				mcFloors;

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CCityThreads* pcThreads = NULL);

	SRoomCore*		GetCore(size uiCore);
	uint16			GetCoreOf(SPlace sPlace);
	uint16			GetRoomAt(SPlace sPlace);
	uint16			GetHomeOf(uint16 uiRoom);
	uint16			GetLotOf(SPlace sPlace);
	int32			GetFloorHeight(SInt32Vec2 sFine, int32 iStorey);

	bool			IsSameLot(SPlace sOne, SPlace sOther);
	bool			IsSamePart(SPlace sOne, SPlace sOther);

	bool			FindWay(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, bool bGoods = false);
	bool			FindWayRound(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, SPlace sAvoided, bool bStair, bool bGoods = false);
	bool			FindWayByStair(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo);
	int32			GetFar(SPlace sFrom, SPlace sTo);
	int32			GetFarByStair(SPlace sFrom, SPlace sTo);
	SInt32Vec2		GetGroundFine(SPlace sPlace);

	void			ClearStairs(void);
	void			AddOnStair(uint16 uiCore);
	void			AddAtLift(uint16 uiCore);

	CCityGrid*		GetGrid(void);
	CCityRooms*		GetRooms(void);
	CFootPaths*		GetPaths(void);
	CIndoorDoors*	GetDoors(void);
	CIndoorFloors*	GetFloors(void);

protected:
	bool			FindWayBy(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, const SIndoorShun* psShun);
	SInt32Vec2		AddStart(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiLot, SPlace sFrom);
	bool			AddLine(CArrayTemplate<SIndoorStep>* pasDest, size uiLot, int32 iStorey, SInt32Vec2 sFrom, SInt32Vec2 sTo, const SIndoorShun* psShun);
	void			AddStep(CArrayTemplate<SIndoorStep>* pasDest, SInt32Vec2 sPlace, int32 iStorey, bool bLift, uint16 uiCore);

	bool			AddCoreWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun);
	bool			AddLiftWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun);
	bool			AddStairWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun);
	uint16			FindLiftFrom(uint16 uiCore, SInt32Vec2 sAt, int32 iHighest);
	uint16			FindStairFrom(uint16 uiCore);
};


SInt32Vec2	GetStairFoot(const SRoomCore* psCore);
SInt32Vec2	GetBesideWall(SInt32Vec2 sCell, ECitySide eSide, int32 iOut);
SIndoorStep	MakeFootStep(SPlace sPlace);


#endif // __INDOOR_WAYS_H__

