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
#ifndef __BUILDING_BUILDER_H__
#define __BUILDING_BUILDER_H__
#include "BuildingFeatures.h"
#include "BuildingPlan.h"


class COpenGround;


//What's done to a wall once it's built.
enum EWallChange
{
	WC_Solid,		//It has none of its windows, as something large is on it.
	WC_Fan,			//It has a fan in place of its window, and is as it was otherwise.
	WC_Door,		//Or a door, out to a fire escape.
	WC_Gate,		//A way through whatever's along that side of a yard: a gate in its fence, or nothing where a hedge, a rail or a wall would be.
};


struct SSolidWall
{
	int32	x;
	int32	y;
	int32	iStorey;
	int32	iSides;		//A bit for each ECitySide.  None for a fan.
	uint8	uiChange;	//EWallChange.
};


//Makes what CBuildingPlan has planned: every storey's floor and walls, the roofs, the open ground of the rest of the lots, what the use of a
//building puts in it as props, its signs, and the steps up to its doors.
//
//A storey is two levels, a floor and the walls round it.  One that people live in is divided into rooms (CRoomPlanner).  The others have only a
//stair, a lift, columns and what the use puts there.  The walls are where the building ends, so buildings side by side each have their own, and
//so do a building's units.
class CBuildingBuilder
{
protected:
	CBuildingPlan*										mpcPlan;
	CCityLayout*										mpcLayout;
	CCityGrid*											mpcGrid;
	CCityRooms*											mpcRooms;		//The plan's.
	CBuildingFeatures									mcFeatures;
	CHashMapTemplate<SBuildingFeatures, STurnedPattern>	mcMade;
	CArrayTemplate<SSolidWall>							masSolid;		//In the order they were made so.
	CArrayTemplate<bool>								mabSolid;		//For each game cell, whether it has any.

public:
	void			Init(CBuildingPlan* pcPlan, CCityLayout* pcLayout, CCityGrid* pcGrid);
	void			Kill(void);

	CBuildingPlan*	GetPlan(void);
	void			SetOpenGround(COpenGround* pcOpen);
	void			Build(void);
	size			PutSteps(void);
	void			HangSigns(void);
	bool			GetFeatures(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest);
	bool			CanMakeSolid(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	void			MakeSolid(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	void			PutFan(int32 x, int32 y, int32 iStorey);
	void			PutDoor(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	void			ChangeWall(int32 x, int32 y, int32 iStorey, int32 iSides, EWallChange eChange);
	void			PutGate(int32 x, int32 y, ECitySide eSide);
	bool			HasGate(int32 x, int32 y, ECitySide eSide);
	bool			IsByGate(int32 x, int32 y);

protected:
	void			BuildColumn(int32 x, int32 y);
	void			RemakeBands(int32 x, int32 y, int32 iStorey);
	bool			GetWallFeatures(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest);
	uint8			GetBandEnds(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psFeatures);
	STurnedPattern	GetMade(int32 x, int32 y, SBuildingFeatures* psFeatures);
	uint8			GetLook(int32 x, int32 y, SBuildingFeatures* psFeatures);
	bool			HasOwnGate(int32 x, int32 y, ECitySide eSide);
	void			PutThing(int32 x, int32 y, int32 iLevel, uint16 uiProp, uint8 uiTurn);
	void			PutDesk(int32 x, int32 y, int32 iLevel);
	void			PutLooseChair(int32 x, int32 y, int32 iLevel);
};


#endif // __BUILDING_BUILDER_H__

