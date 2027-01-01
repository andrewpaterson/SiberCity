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
#include "BuildingCrossings.h"
#include "BuildingPlan.h"
#include "CityRooms.h"
#include "StoreyPlan.h"
#include "StoreyWays.h"
#include "StoreyDoors.h"
#include "HomeCutter.h"
#include "ShopCutter.h"
#include "FirmCutter.h"
#include "RoomDivider.h"


//Divides the storeys of buildings that people live in, and offices, into rooms, once the buildings' shapes and doors are
//known.
//
//Each storey is a way and what's beside it.  The way goes round the stair, along the building, to the doors at the ground
//and wherever else it's needed for no room to be far from it.  Beside it are strips that are cut into flats, and each
//flat into rooms: its bathroom and kitchen by the way, and the rooms that want windows behind them.  What's left over
//goes to the room it's beside.
//
//What a storey is divided as is picked here (EStoreyPlan), and each kind's rooms are cut by a part: homes, shops, and firms and works.
//A room that's come out far bigger than its kind fills is divided last of all.
class CRoomPlanner
{
protected:
	CCityLayout*				mpcLayout;
	CBuildingPlan*				mpcPlan;
	CCityRooms*					mpcRooms;
	CBuildingCrossings*			mpcCrossings;	//NULL if nothing goes over the roads.
	CRandom						mcRandom;		//Each lot's is by its place.
	int32						miStations;		//How many of power, water and data there are so far.

	CStoreyPlan					mcStorey;
	CStoreyWays					mcWays;
	CStoreyDoors				mcDoors;
	CHomeCutter					mcHomes;
	CShopCutter					mcShops;
	CFirmCutter					mcFirms;
	CRoomDivider				mcDivider;

public:
	void				Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan, CCityRooms* pcRooms, CBuildingCrossings* pcCrossings);
	void				Kill(void);

	void				Plan(size uiLot);
	size				NumCutOff(void) const;

	CCityLayout*		GetLayout(void);
	CCityRooms*			GetCityRooms(void);
	CBuildingCrossings*	GetCrossings(void);
	CRandom*			GetRandom(void);
	CStoreyPlan*		GetStorey(void);
	CStoreyWays*		GetWays(void);
	CStoreyDoors*		GetDoors(void);
	CHomeCutter*		GetHomes(void);
	CShopCutter*		GetShops(void);
	CFirmCutter*		GetFirms(void);

protected:
	EStoreyPlan		PickPlan(int32 iStorey);
	EStoreyPlan		PickOfficePlan(int32 iStorey);
	EStoreyPlan		PickWorksPlan(int32 iStorey);
	void			PlanUnit(int32 iUnit);
	void			AddCores(void);
	int32			GetGlassStoreys(void);
	void			PlanStorey(void);
	ERoomKind		GetWayKind(void);
	void			WriteRooms(void);
};


#endif // __ROOM_PLANNER_H__

