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
#include "BuildingCrossings.h"
#include "BaseLib/StdRandom.h"
#include "BuildingPlanner.h"
#include "CityRooms.h"


#define PLAN_SIDE		64		//Game cells: more than any building is long.


//Marks on the storey's cells while it's searched.  What's still seen once the rooms are cut was too little for one, and is
//left over for those beside it.
#define PLAN_SEEN		0xfffe
#define PLAN_LEFT_OVER	PLAN_SEEN
#define PLAN_ONE		0xfffd
#define PLAN_ROOF		0xfffc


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
	SP_Stack,		//One or two homes of one room, round a stair that takes as little as it can.
	SP_House,		//One home, or one for every few storeys, round its own stair.

	SP_Shop,		//One shop, from the front of its unit to the back.
	SP_Arcade,		//Shops along a passage.

	SP_OfficeGround,	//What's everybody's in an office building, and some offices.
	SP_Offices,		//Closed: a desk or two to a room.
	SP_Management,
	SP_Agencies,	//Over shops: one-room firms.
	SP_PoliceGround,	//The front desk and the cells.
	SP_Police,
	SP_PrisonGround,	//What all of them use, and cells.
	SP_Prison,
	SP_Hospital,	//Those who come in are seen to, and
	SP_Wards,		//those who stay are over them.
	SP_SchoolGround,
	SP_School,
	SP_OpenOffice,	//One big room with a few small ones by the stair, as are the rest.
	SP_Terminals,
	SP_Exchange,
	SP_Squat,
	SP_Machines,
	SP_Market,
	SP_Factory,
	SP_Assembly,
	SP_Workshop,
	SP_Warehouse,
	SP_StoreFloor,	//A warehouse's, over its ground.
	SP_Depot,
	SP_Power,
	SP_Pumps,
	SP_Loft,		//The head of the stair, and no more.

	SP_Max,
};


//A room of the storey being planned.
struct SPlanRoom
{
	uint8			uiKind;		//ERoomKind.
	uint16			uiHome;		//The city's.  CITY_NONE for everybody's.
	bool			bReached;	//There's a door on the way to it.
};


//One of the rooms that a storey of offices has, in the order they're cut.  A firm's come after everybody's.
struct SOfficeRoom
{
	uint8			uiPlan;		//EStoreyPlan.
	uint8			uiRoom;		//ERoomKind.
	uint8			uiWide;		//Game cells.
	uint8			uiChance;	//Of 100.
	bool			bFirm;
};


//A storey with firms on it: whose it is, and what's in it but the rooms that it's to have.
struct SFirmStorey
{
	uint8			uiPlan;		//EStoreyPlan.
	uint8			uiHome;		//EHomeKind, or HK_None if it's nobody's.
	uint8			uiRoom;		//ERoomKind: all that's left, or one after another along the corridors.
	uint8			uiNarrowest;	//Game cells, if it's one after another.
	uint8			uiWidest;
};


//A kind of shop there may be.
struct SShopKind
{
	uint8			uiFront;	//ERoomKind: what its customers come into.
	uint8			uiBack;		//RK_None if that's all of it.
	uint8			uiLeast;	//Game cells of all of it.
	uint16			uiMost;
	uint8			uiFrontShare;	//How much of its depth the front is, of 100.
	uint8			uiWeight;	//How many there are for those of the other kinds.
	bool			bToilets;	//It has its own where it's got a building to itself.
};


#define SHOP_KINDS		15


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


//Divides the storeys of buildings that people live in, and offices, into rooms, once the buildings' shapes and doors are
//known.
//
//Each storey is a way and what's beside it.  The way goes round the stair, along the building, to the doors at the ground
//and wherever else it's needed for no room to be far from it.  Beside it are strips that are cut into flats, and each
//flat into rooms: its bathroom and kitchen by the way, and the rooms that want windows behind them.  What's left over
//goes to the room it's beside.
//
//Offices are cut a room at a time, or are one big room round the stair with small ones against its corridor.
//
//A shop in a row has its customers in front and its back room behind.  A larger building's shops are along a passage from the
//street to its stair and its other doors.  Of the kinds there's space for, a shop's is the one there are fewest of so far for
//how many there should be, so a city has some of each.
class CRoomPlanner
{
protected:
	CCityLayout*				mpcLayout;
	CArrayTemplate<SBuiltCell>*	mpasCells;
	CCityRooms*					mpcRooms;
	CBuildingCrossings*			mpcCrossings;	//NULL if nothing goes over the roads.
	CRandom						mcRandom;		//Each lot's is by its place.
	size						muiCutOff;
	int32						maiShops[SHOP_KINDS];	//How many of each there are so far.
	int32						miStations;		//The same, of power, water and data.
	int32						miStackShops;	//And of shops under the slum's homes.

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
	uint16						muiFirm;		//Whose rooms are being cut.  CITY_NONE if it has none yet.
	uint16						mauiCells[PLAN_SIDE * PLAN_SIDE];	//EPlanCell, x + y * PLAN_SIDE from the lot's north west.
	CArrayTemplate<SPlanRoom>	masRooms;
	int32						miWashrooms;	//Game cells of them that a storey of beds has yet to have, and
	int32						miCommons;		//of what's to sit in.

public:
	void			Init(CCityLayout* pcLayout, CArrayTemplate<SBuiltCell>* pasCells, CCityRooms* pcRooms, CBuildingCrossings* pcCrossings);
	void			Kill(void);

	void			Plan(size uiLot, SLotBuilding* psBuilding);
	size			NumCutOff(void) const;

protected:
	EStoreyPlan		PickPlan(int32 iStorey);
	EStoreyPlan		PickOfficePlan(int32 iStorey);
	EStoreyPlan		PickWorksPlan(int32 iStorey);
	bool			IsWorks(void);
	int32			CountStorey(int32 iStorey);
	void			PlanUnit(int32 iUnit);
	int32			GetGlassStoreys(void);
	void			PlanStorey(void);
	void			DropBareHouse(void);

	uint16			Get(int32 x, int32 y);
	void			Set(int32 x, int32 y, uint16 uiCell);
	SBuiltCell*		GetBuilt(int32 x, int32 y);
	SInt32Vec2		GetInLot(SInt32Vec2 sCell);
	SRoomCell*		GetRoomCell(int32 x, int32 y);
	bool			IsBuilt(int32 x, int32 y, int32 iStorey);
	bool			IsOpenGround(int32 x, int32 y);
	bool			IsRoof(int32 x, int32 y);
	void			CutHomes(void);
	bool			IsHouse(void);
	bool			IsOffices(void);
	bool			IsWideOpen(void);
	int32			GetReach(void);

	void			LoadStorey(void);
	void			MakeWays(void);
	void			MakeWay(SInt32Vec2 sPlace);
	void			MakeWaysOver(void);
	bool			Connect(SInt32Vec2 sTo);
	SInt32Vec2		GetFrontDoor(void);
	void			MakeReception(SInt32Vec2 sDoor);
	void			RunWay(SInt32Vec2 sFrom, SInt32Vec2 sStep, int32 iMost);
	bool			AddWay(int32 iReach);
	bool			IsNearWay(int32 x, int32 y, int32 iReach);
	int32			CountNear(SInt32Vec2 sWay, SInt32Vec2 sStep, int32 iReach);
	void			MakeShacks(void);
	int32			Flood(int32 x, int32 y, uint16 uiFrom, uint16 uiTo, bool* pbBesideWay = NULL);

	bool			FindNextStrip(SPlanStrip* psDest, int32 iLeast);
	bool			FindStrip(SPlanStrip* psDest, int32 iLeast, int32 iMost, bool bCore);
	int32			FitWidth(const SPlanStrip* psStrip, int32 iFrom, int32 iWide, int32 iNarrowest);
	bool			LeaveNarrow(SPlanStrip* psStrip, int32 iFrom);
	void			CutStrip(SPlanStrip* psStrip);
	bool			HasRoom(ERoomKind eKind);
	void			CutFlats(SPlanStrip* psStrip);
	void			CutHouse(SPlanStrip* psStrip);
	void			CutStack(void);
	void			CutBeds(SPlanStrip* psStrip);
	void			CutFlat(SPlanStrip* psStrip, int32 iFrom, int32 iWide, EHomeKind eKind, bool bTurned);
	void			FillRoom(SPlanStrip* psStrip, int32 iFrom, int32 iTo, int32 iBack, int32 iBackTo, uint16 uiRoom);
	int32			GetDepth(SPlanStrip* psStrip, int32 iFrom, int32 iWide);
	EHomeKind		PickFlat(int32 iWide, int32 iDeep, int32* piWide);
	void			CutOffices(void);
	void			CutOffice(SPlanStrip* psStrip, int32 iFrom, int32 iWide);
	void			CutBesideBig(void);
	const SFirmStorey*	GetFirmStorey(void);
	ERoomKind		GetBigRoom(void);
	void			FillRest(void);
	bool			IsOfficeRoom(const SOfficeRoom* psRoom);
	uint16			GetFirm(void);
	bool			IsShops(void);
	const SShopKind*	PickShop(int32 iCells, int32 iDeep, int32 iStair);
	const SShopKind*	PickArch(int32 iCells, int32 iDeep, int32 iStair);
	const SShopKind*	PickStackShop(void);
	bool			IsStackShop(void);
	int32			GetFromFront(SInt32Vec2 sDoor, int32 x, int32 y);
	void			PlanShop(void);
	void			ChangeAll(uint16 uiFrom, uint16 uiTo);
	void			PutToilets(SInt32Vec2 sDoor, uint16 uiBack, uint16 uiFront, uint16 uiHome);
	void			CutShops(void);
	void			CutShop(SPlanStrip* psStrip, int32 iFrom, int32 iWide);
	uint16			AddRoom(ERoomKind eKind, uint16 uiHome);
	uint16			AddHome(EHomeKind eKind, int32 iBeds);

	void			NameHouseRooms(void);
	void			MendHomes(void);
	void			KeepTogether(void);
	void			GiveLeftOver(void);
	int32			CountCells(uint16 uiCell);

	ERoomKind		GetWayKind(void);
	void			WriteRooms(void);
	void			WriteWalls(void);
	void			PutDoors(void);
	bool			ReachRooms(size uiFirst, size uiEnd);
	bool			ReachFromWay(size uiFirst, size uiEnd);
	void			ReachFromRoof(size uiFirst, size uiEnd);
	bool			ReachFromRooms(size uiFirst, size uiEnd);
	bool			FindDoor(uint16 uiFrom, uint16 uiTo, SInt32Vec2* psPlace, ECitySide* peSide);
	bool			FindRoofDoor(uint16 uiCell, SInt32Vec2* psPlace, ECitySide* peSide);
	bool			FindSide(uint16 uiFrom, uint16 uiTo, bool bRoof, SInt32Vec2* psPlace, ECitySide* peSide);
	void			PutDoor(SInt32Vec2 sPlace, ECitySide eSide, bool bDoor);
	void			PutRoofDoor(SInt32Vec2 sPlace, ECitySide eSide);
	void			PutRoofDoors(void);
	void			LetOutToShacks(void);
	bool			IsComeOutOn(uint16 uiRoof, bool bWay);
};


#endif // __ROOM_PLANNER_H__

