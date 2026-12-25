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
#ifndef __ROOM_PLANNER_H__
#define __ROOM_PLANNER_H__
#include "BaseLib/StdRandom.h"
#include "BuildingPlanner.h"
#include "CityRooms.h"


#define PLAN_SIDE		64		//Game cells: more than any building is long.


//What a game cell of the storey being planned is.  PC_Room and on are its rooms.
enum EPlanCell
{
	PC_Outside,
	PC_Free,
	PC_Way,			//Corridor, or a house's hall.
	PC_Core,
	PC_Room,
};


//How a storey is divided.
enum EStoreyPlan
{
	SP_Open,		//It isn't.
	SP_Flats,
	SP_Hotel,
	SP_Penthouses,
	SP_Pods,
	SP_Dormitory,
	SP_Shanty,		//A home for each part that's by itself.
	SP_House,		//One home, or one for every few storeys, round its own stair.
};


//A room of the storey being planned.
struct SPlanRoom
{
	uint8			uiKind;		//ERoomKind.
	uint16			uiHome;		//The city's.  CITY_NONE for everybody's.
	bool			bReached;	//There's a door on the way to it.
};


//Some of a way with room beside it, along which rooms are cut.
struct SPlanStrip
{
	SInt32Vec2		sFirst;		//The first of the way's cells, and
	SInt32Vec2		sAlong;		//the step to the next.
	SInt32Vec2		sBack;		//The step away from the way.
	int32			iLength;
	int32			aiDepths[PLAN_SIDE];
	int32			iCells;
	bool			bWayFirst;	//Its first is of the way, and
	bool			bCore;		//some of the rest are of the stair, that rooms can be against but not come out into.
};


//Divides the storeys of buildings that people live in into rooms, once the buildings' shapes and doors are known.
//
//Each storey is a way and what's beside it.  The way goes round the stair, along the building, to the doors at the ground
//and wherever else it's needed for no room to be far from it.  Beside it are strips that are cut into flats, and each
//flat into rooms: its bathroom and kitchen by the way, and the rooms that want windows behind them.  What's left over
//goes to the room it's beside.
class CRoomPlanner
{
protected:
	CCityLayout*				mpcLayout;
	CArrayTemplate<SBuiltCell>*	mpasCells;
	CCityRooms*					mpcRooms;
	CRandom						mcRandom;		//Each lot's is by its place.
	size						muiCutOff;

	//The lot.
	size						muiLot;
	SLayoutLot*					mpsLot;
	SLotBuilding*				mpsBuilding;
	ECityDistrict				meDistrict;

	//The storey, a unit's.
	SBuildingUnit*				mpsUnit;
	int32						miUnit;
	int32						miStorey;
	EStoreyPlan					mePlan;
	uint16						muiHouse;		//The home it is, if it's a house's.
	int32						miHouseStorey;	//Of the house's own, and
	int32						miHouseStoreys;	//how many of them it has.
	bool						mbHouseBath;	//Its bathroom's been made.
	uint16						mauiCells[PLAN_SIDE * PLAN_SIDE];	//EPlanCell, x + y * PLAN_SIDE from the lot's north west.
	CArrayTemplate<SPlanRoom>	masRooms;

public:
	void			Init(CCityLayout* pcLayout, CArrayTemplate<SBuiltCell>* pasCells, CCityRooms* pcRooms);
	void			Kill(void);

	void			Plan(size uiLot, SLotBuilding* psBuilding);
	size			NumCutOff(void) const;

protected:
	EStoreyPlan		PickPlan(int32 iStorey);
	void			PlanUnit(int32 iUnit);
	void			PlanStorey(void);

	uint16			Get(int32 x, int32 y);
	void			Set(int32 x, int32 y, uint16 uiCell);
	SBuiltCell*		GetBuilt(int32 x, int32 y);
	bool			IsRoof(int32 x, int32 y);
	bool			IsHouse(void);

	void			LoadStorey(void);
	void			MakeWays(void);
	bool			Connect(SInt32Vec2 sTo);
	SInt32Vec2		GetFrontDoor(void);
	void			RunWay(SInt32Vec2 sFrom, SInt32Vec2 sStep);
	bool			AddWay(int32 iReach);
	bool			IsNearWay(int32 x, int32 y, int32 iReach);
	int32			CountNear(SInt32Vec2 sWay, SInt32Vec2 sStep, int32 iReach);
	void			MakeShacks(void);
	int32			Flood(int32 x, int32 y, uint16 uiFrom, uint16 uiTo);

	bool			FindStrip(SPlanStrip* psDest, int32 iLeast, int32 iMost, bool bCore);
	void			CutStrip(SPlanStrip* psStrip);
	void			CutFlats(SPlanStrip* psStrip);
	void			CutHouse(SPlanStrip* psStrip);
	void			CutBeds(SPlanStrip* psStrip);
	void			CutFlat(SPlanStrip* psStrip, int32 iFrom, int32 iWide, EHomeKind eKind, bool bTurned);
	void			FillRoom(SPlanStrip* psStrip, int32 iFrom, int32 iTo, int32 iBack, int32 iBackTo, uint16 uiRoom);
	int32			GetDepth(SPlanStrip* psStrip, int32 iFrom, int32 iWide);
	EHomeKind		PickFlat(int32 iWide, int32 iDeep, int32* piWide);
	uint16			AddRoom(ERoomKind eKind, uint16 uiHome);
	uint16			AddHome(EHomeKind eKind, int32 iBeds);

	void			NameHouseRooms(void);
	void			MendHomes(void);
	void			KeepTogether(void);
	void			GiveLeftOver(void);
	int32			CountCells(uint16 uiCell);

	void			WriteRooms(void);
	void			WriteWalls(void);
	void			PutDoors(void);
	bool			ReachRooms(size uiFirst, size uiEnd);
	bool			FindDoor(uint16 uiFrom, uint16 uiTo, SInt32Vec2* psPlace, ECitySide* peSide);
	bool			FindRoofDoor(uint16 uiCell, SInt32Vec2* psPlace, ECitySide* peSide);
	void			PutDoor(SInt32Vec2 sPlace, ECitySide eSide, bool bDoor);
	void			PutRoofDoor(SInt32Vec2 sPlace, ECitySide eSide);
	void			PutRoofDoors(void);
};


#endif // __ROOM_PLANNER_H__

