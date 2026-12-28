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
#define STAIR_BUSY			10		//With so many on a stair, even those who go only a storey take the lift.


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
	bool	bStair;		//It's not to go by any stair.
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
	CArrayTemplate<uint16>		mauiOnStairs;				//How many people are, by its cores.
	CFloorPatterns				mcPatterns;					//All the storeys'.
	CArrayTemplate<SIndoorFloor>	masFloors;				//INDOOR_BESIDE for each of INDOOR_ROWS.
	uint32						muiUses;
	size						muiNoWay;					//Rooms that can't be got to.
	CArrayTemplate<SInt32Vec2>	masLine;
	CArrayTemplate<uint16>		mauiRoomsLeft;				//Of the lot that's being made, those no door or stair has been found for,
	CArrayTemplate<uint16>		mauiCoresLeft;				//and its stairs.

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths);

	size			NumDoors(void) const;
	SStreetDoor*	GetDoor(size uiDoor);
	SRoomWay*		GetRoomWay(size uiRoom);
	size			NumCores(void) const;
	SRoomCore*		GetCore(size uiCore);
	uint16			GetRoomAt(SPlace sPlace);
	uint16			GetHomeOf(uint16 uiRoom);
	uint16			GetDoorOf(SPlace sPlace);
	SInt32Vec2		GetStreetCell(SPlace sPlace);
	uint16			GetLotOf(SPlace sPlace);
	bool			IsSameLot(SPlace sOne, SPlace sOther);
	bool			IsSamePart(SPlace sOne, SPlace sOther);
	size			NumNoWay(void) const;

	bool			FindWay(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo);
	bool			FindWayRound(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, SPlace sAvoided, bool bStair);
	int32			GetFar(SPlace sFrom, SPlace sTo);
	void			ClearStairs(void);
	void			AddOnStair(uint16 uiCore);
	bool			CanStand(SPlace sPlace);
	int32			GetFloorHeight(SInt32Vec2 sFine, int32 iStorey);

protected:
	void			ForgetFloors(void);
	void			MakeLot(size uiLot);
	void			FindPart(size uiFirst, size uiDoor, CRoomFloor* pcFloor);
	void			FindLeft(SLotRooms* psLot, bool bGround);
	void			ReachFromDoors(size uiLot, size uiFirst, bool bOthers);
	void			KeepNearest(uint16* puiDoor, uint16 uiDoor, SInt32Vec2 sCell);
	void			AddDoors(size uiLot, CRoomFloor* pcFloor);
	bool			IsWayOut(CRoomFloor* pcFloor, SInt32Vec2 sCell, ECitySide eSide);
	void			ReachFromCore(uint16 uiCore, bool bOthers);
	SPlace			GetStandNear(size uiLot, SPlace sPlace);
	CRoomFloor*		GetFloor(size uiLot, int32 iStorey);
	bool			FindWayBy(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, const SIndoorShun* psShun);
	SInt32Vec2		AddStart(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiLot, SPlace sFrom);
	uint16			GetCoreOf(SPlace sPlace);
	bool			AddCoreWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun);
	bool			AddLiftWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun);
	bool			AddStairWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun);
	bool			AddLine(CArrayTemplate<SIndoorStep>* pasDest, size uiLot, int32 iStorey, SInt32Vec2 sFrom, SInt32Vec2 sTo, const SIndoorShun* psShun);
	void			AddStep(CArrayTemplate<SIndoorStep>* pasDest, SInt32Vec2 sPlace, int32 iStorey, bool bLift, uint16 uiCore);
};


SInt32Vec2	GetBesideWall(SInt32Vec2 sCell, ECitySide eSide, int32 iOut);
SIndoorStep	MakeFootStep(SPlace sPlace);


#endif // __INDOOR_WAYS_H__

