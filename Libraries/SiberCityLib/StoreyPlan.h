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
#ifndef __STOREY_PLAN_H__
#define __STOREY_PLAN_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "BuildingPlan.h"
#include "CityRooms.h"


class CCityLayout;
struct SBuildingUnit;
struct SBuiltCell;
struct SLayoutLot;
struct SLotBuilding;
struct SRoomCell;


#define PLAN_SIDE		64		//Game cells: more than any building is long.
#define STRIP_LEAST			3		//The least depth a flat has.
#define HOUSE_STRIP_LEAST	2		//The same of a house's room.
#define FLAT_NARROWEST		3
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


//One storey of a building's unit while it's divided into rooms: what each of its game cells is of, and the rooms there are so far.  Whoever cuts
//rooms from it asks for the strips beside its ways and fills them.
class CStoreyPlan
{
protected:
	CCityLayout*				mpcLayout;
	CBuildingPlan*				mpcPlan;
	CCityRooms*					mpcRooms;
	size						muiLot;
	SLayoutLot*					mpsLot;
	SLotBuilding*				mpsBuilding;
	ECityDistrict				meDistrict;
	SBuildingUnit*				mpsUnit;
	int32						miUnit;
	int32						miStorey;
	EStoreyPlan					mePlan;
	uint16						mauiCells[PLAN_SIDE * PLAN_SIDE];	//EPlanCell, x + y * PLAN_SIDE from the lot's north west.
	CArrayTemplate<SPlanRoom>	masRooms;

public:
	void						Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan, CCityRooms* pcRooms);
	void						Kill(void);

	void						SetLot(size uiLot);
	void						SetUnit(int32 iUnit);
	void						Start(int32 iStorey, EStoreyPlan ePlan);
	void						Load(void);

	size						GetLotNumber(void);
	SLayoutLot*					GetLot(void);
	SLotBuilding*				GetBuilding(void);
	ECityDistrict				GetDistrict(void);
	int32						GetUnitNumber(void);
	SBuildingUnit*				GetUnit(void);
	int32						GetNumber(void);
	EStoreyPlan					GetPlan(void);
	CArrayTemplate<SPlanRoom>*	GetRooms(void);

	bool						IsHouse(void);
	bool						IsShops(void);
	bool						IsOffices(void);
	bool						IsWideOpen(void);
	bool						IsWorks(void);
	int32						GetReach(void);

	uint16						Get(int32 x, int32 y);
	void						Set(int32 x, int32 y, uint16 uiCell);
	SInt32Vec2					GetInLot(SInt32Vec2 sCell);
	SRoomCell*					GetRoomCell(int32 x, int32 y);
	bool						IsBuilt(int32 x, int32 y, int32 iStorey);
	bool						IsRoof(int32 x, int32 y);
	int32						CountBuilt(int32 iStorey);
	int32						CountCells(uint16 uiCell);
	SInt32Vec2					GetFrontDoor(void);
	bool						HasLobby(void);

	int32						Flood(int32 x, int32 y, uint16 uiFrom, uint16 uiTo, bool* pbBesideWay = NULL);
	void						ChangeAll(uint16 uiFrom, uint16 uiTo);
	void						KeepTogether(void);
	void						GiveLeftOver(void);

	bool						FindNextStrip(SPlanStrip* psDest, int32 iLeast);
	bool						FindStrip(SPlanStrip* psDest, int32 iLeast, int32 iMost, bool bCore);
	int32						FitWidth(const SPlanStrip* psStrip, int32 iFrom, int32 iWide, int32 iNarrowest);
	bool						LeaveNarrow(SPlanStrip* psStrip, int32 iFrom);
	int32						GetDepth(SPlanStrip* psStrip, int32 iFrom, int32 iWide);
	void						FillRoom(SPlanStrip* psStrip, int32 iFrom, int32 iTo, int32 iBack, int32 iBackTo, uint16 uiRoom);

	uint16						AddRoom(ERoomKind eKind, uint16 uiHome);
	uint16						AddRoomAfter(uint16 uiCell, const SPlanRoom* psRoom);
	uint16						AddHome(EHomeKind eKind, int32 iBeds);
	bool						HasRoom(ERoomKind eKind);

protected:
	SBuiltCell*					GetBuilt(int32 x, int32 y);
	bool						IsOpenGround(int32 x, int32 y);
};


#endif // __STOREY_PLAN_H__

