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
#include "RoomPlanner.h"


#define DOOR_STEP_HEIGHT	2		//Fine cells a door may be above or below the ground outside and have no steps.


class COpenGround;


//How the outside walls of a building's unit are laid out: columns of windows, in every so many of them one of something else,
//and a storey at the top or the bottom that isn't like the rest.
struct SWallLayout
{
	int32	iBay;			//Game cells from one odd column to the next.  0 if every one of its walls is glass.
	int32	iFirst;
	uint8	uiOdd;			//EWallFront of the odd column, WF_Dark for one like the rest.
	uint8	uiWindow;		//The dark one of its shape of window, and
	uint8	uiOther;		//of every second column's.
	uint8	uiTop;			//The highest storey's, or WF_Dark.
	uint8	uiBottom;
	bool	bWarm;			//Its shops are lit warmly.
	bool	bGarage;		//Its shutters are doors.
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
	COpenGround*										mpcOpen;		//NULL until what isn't built on is planned.
	size												muiRoomsCutOff;
	CArrayLotBuilding									masBuildings;	//One for each lot.
	CArrayTemplate<SBuiltCell>							masCells;		//What's on each game cell.
	CHashMapTemplate<SBuildingFeatures, STurnedPattern>	mcMade;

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
	int32			GetFloors(int32 x, int32 y);
	bool			IsBuilt(int32 x, int32 y, int32 iStorey);
	SBuildingUnit*	GetUnit(int32 x, int32 y);
	int32			GetUnitNumber(int32 x, int32 y);
	int32			GetLevels(int32 x, int32 y);
	bool			IsWay(int32 x, int32 y);
	bool			IsBeforeDoor(int32 x, int32 y);
	bool			GetFeatures(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest);

protected:
	void			StepBuilding(size uiLot);
	int32			GetStepDown(SLotBuilding* psBuilding, int32 x, int32 y, ECitySide eSide, int32 iStoreys);
	void			PlaceDoors(size uiLot);
	int32			FindUnitDoor(size uiLot, int32 iUnit);
	SInt32Vec2		GetWallPlace(SLayoutLot* psLot, int32 iAlong);
	int32			FindBackDoor(size uiLot, ECitySide eSide);
	int32			GetDoorCost(int32 x, int32 y, ECitySide eSide);
	int32			GetDrop(int32 x, int32 y, ECitySide eSide);
	SInt32Vec2		GetOutside(int32 x, int32 y, ECitySide eSide);
	void			BuildColumn(int32 x, int32 y);
	uint8			GetLook(int32 x, int32 y, SBuildingFeatures* psFeatures);
	void			PutThing(int32 x, int32 y, int32 iLevel, uint16 uiProp, uint8 uiTurn);
	void			PutDesk(int32 x, int32 y, int32 iLevel);
	void			PutLooseChair(int32 x, int32 y, int32 iLevel);

	void			GetStoreyFeatures(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest);
	bool			GetCoreFeatures(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest);
	void			GetRoofFeatures(int32 x, int32 y, SBuildingFeatures* psDest);
	ERoofThing		GetPitchedRoof(int32 x, int32 y);
	void			GetYardFeatures(int32 x, int32 y, SBuildingFeatures* psDest);
	bool			HasOpenThing(int32 x, int32 y);
	void			GetBackOpening(int32 x, int32 y, SBuildingFeatures* psDest);
	void			GetSharedYardFeatures(int32 x, int32 y, SBuildingFeatures* psDest);
	void			GetCarParkFeatures(int32 x, int32 y, SBuildingFeatures* psDest);
	uint8			GetFences(int32 x, int32 y);
	uint8			GetWallFront(int32 x, int32 y, int32 iStorey);
	bool			HasWallPipe(int32 x, int32 y);
	uint8			GetRoomFront(int32 x, int32 y, int32 iStorey, uint8 uiWalls);
	bool			GetRoomFeatures(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest);
	uint8			GetBars(int32 x, int32 y, int32 iStorey, SRoomCell* psCell);
	uint8			GetIndoorThing(int32 x, int32 y, int32 iStorey);
	void			GetWallLayout(int32 x, int32 y, SWallLayout* psDest);
	uint8			GetLaidFront(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psFeatures);
	SBuiltCell*		GetCell(int32 x, int32 y);
	SLotBuilding*	GetBuildingAt(int32 x, int32 y);
	bool			HasBackDoor(int32 x, int32 y, ECitySide eSide);
	bool			IsSameUnit(int32 x, int32 y, int32 iOtherX, int32 iOtherY);
	bool			IsAtFront(int32 x, int32 y);
	bool			IsPost(int32 x, int32 y);
	bool			IsNearCore(int32 x, int32 y);
};


#endif // __BUILDING_BUILDER_H__

