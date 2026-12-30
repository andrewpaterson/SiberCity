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
#include "BuildingPlanner.h"
#include "GroundMaker.h"
#include "BuildingFeatures.h"


#define DOOR_STEP_HEIGHT	2		//Fine cells a door may be above or below the ground outside and have no steps.


class COpenGround;


//A wall that has none of its windows, as something large is on it.
struct SSolidWall
{
	int32	x;
	int32	y;
	int32	iStorey;
	int32	iSides;		//A bit for each ECitySide,
	bool	bFan;		//or it has a fan in place of its window, and is as it was otherwise.
};


//Puts a building on each lot from its use, its storeys and the side its front is on, and lays out the open ground of the
//rest: parks, car parks, yards and vacant lots.  What kind of building it is, and where it's how high, is CBuildingPlanner's
//to say.
//
//A storey is two levels, a floor and the walls round it.  One that people live in is divided into rooms (CRoomPlanner).  The
//others have only a stair, a lift, columns and what the use puts there as props.  The walls are where the building ends, so buildings side by side each have their own, and so do a
//building's units.
//
//A lot is level and the roads and yards round it may not be at its height.  A door is where the ground outside is nearest to
//it, with steps up to it if that's lower.  Where it's too low for them, or higher, there's only a wall, but a front door has
//to be got to and a lot that's too low for one of its own is raised.
//
//The outsides of a block's highest tier step back as they go up, a bay lower than the next, and what's left at each step is a
//terrace with a fence round it.
class CBuildingBuilder
{
protected:
	CCityLayout*										mpcLayout;
	CCityGrid*											mpcGrid;
	CGroundMaker*										mpcGround;		//Planned, or NULL if it's all level.
	CCityRooms*											mpcRooms;		//NULL if no storey is to be divided.
	CBuildingFeatures									mcFeatures;
	size												muiRoomsCutOff;
	CArrayLotBuilding									masBuildings;	//One for each lot.
	CArrayTemplate<SBuiltCell>							masCells;		//What's on each game cell.
	CHashMapTemplate<SBuildingFeatures, STurnedPattern>	mcMade;
	CArrayTemplate<SSolidWall>							masSolid;		//In the order they were made so.
	CArrayTemplate<bool>								mabSolid;		//For each game cell, whether it has any.

public:
	void			Init(CCityLayout* pcLayout, CCityGrid* pcGrid, CGroundMaker* pcGround = NULL, CCityRooms* pcRooms = NULL);
	void			Kill(void);

	void			Build(void);
	size			PutSteps(void);
	void			HangSigns(void);
	void			SetOpenGround(COpenGround* pcOpen);
	SLotBuilding*	GetBuilding(size uiLot);
	CCityRooms*		GetRooms(void);
	size			NumRoomsCutOff(void) const;
	int32			GetStoreys(int32 x, int32 y);
	uint8			GetStyle(int32 x, int32 y, int32 iStorey);
	int32			GetFloors(int32 x, int32 y);
	bool			IsBuilt(int32 x, int32 y, int32 iStorey);
	SBuildingUnit*	GetUnit(int32 x, int32 y);
	int32			GetUnitNumber(int32 x, int32 y);
	int32			GetLevels(int32 x, int32 y);
	SBuiltCell*		GetCell(int32 x, int32 y);
	SLotBuilding*	GetBuildingAt(int32 x, int32 y);
	int32			GetDrop(int32 x, int32 y, ECitySide eSide);
	bool			HasBackDoor(int32 x, int32 y, ECitySide eSide);
	bool			IsSameUnit(int32 x, int32 y, int32 iOtherX, int32 iOtherY);
	bool			IsAtFront(int32 x, int32 y);
	SInt32Vec2		GetWallPlace(SLayoutLot* psLot, int32 iAlong);
	bool			IsForStar(int32 x, int32 y, int32 iStorey);		//Whether it's the wall over a police station's door, that's kept blank.
	bool			IsPost(int32 x, int32 y);
	bool			IsWay(int32 x, int32 y);
	bool			IsBeforeDoor(int32 x, int32 y);
	bool			GetFeatures(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest);
	bool			CanMakeSolid(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	void			MakeSolid(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	void			PutFan(int32 x, int32 y, int32 iStorey);
	void			ChangeWall(int32 x, int32 y, int32 iStorey, int32 iSides, bool bFan);

protected:
	void			StepBuilding(size uiLot);
	int32			GetStepDown(SLotBuilding* psBuilding, int32 x, int32 y, ECitySide eSide, int32 iStoreys);
	void			PlaceDoors(size uiLot);
	int32			FindUnitDoor(size uiLot, int32 iUnit);
	int32			FindBackDoor(size uiLot, ECitySide eSide);
	bool			HasWallOver(int32 x, int32 y, ECitySide eSide);
	int32			GetDoorCost(int32 x, int32 y, ECitySide eSide);
	SInt32Vec2		GetOutside(int32 x, int32 y, ECitySide eSide);
	void			BuildColumn(int32 x, int32 y);
	STurnedPattern	GetMade(int32 x, int32 y, SBuildingFeatures* psFeatures);
	uint8			GetLook(int32 x, int32 y, SBuildingFeatures* psFeatures);
	void			PutThing(int32 x, int32 y, int32 iLevel, uint16 uiProp, uint8 uiTurn);
	void			PutDesk(int32 x, int32 y, int32 iLevel);
	void			PutLooseChair(int32 x, int32 y, int32 iLevel);

};


#endif // __BUILDING_BUILDER_H__

