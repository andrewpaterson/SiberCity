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


//How a use's lots are built on.
struct SLotPlan
{
	uint8			auiStyles[4];	//One of them, by chance.
	int32			iFrontYard;		//Game cells left open at the front, sides and back.
	int32			iSideYard;
	int32			iBackYard;
	EYardKind		eYard;
	bool			bFence;
	int32			iPodium;		//The storeys a tower stands on that fill the lot.  0: it has no tower.
	EWallOpening	eFront;			//The ground storey's, beside the door.
	uint8			auiIndoor[2];	//EIndoorThing.
	ERoofThing		eRoof;			//As well as what's on any roof.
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
	SLotBuilding*	GetBuilding(size uiLot);
	CCityRooms*		GetRooms(void);
	size			NumRoomsCutOff(void) const;
	int32			GetStoreys(int32 x, int32 y);
	int32			GetFloors(int32 x, int32 y);
	bool			IsBuilt(int32 x, int32 y, int32 iStorey);
	SBuildingUnit*	GetUnit(int32 x, int32 y);
	int32			GetLevels(int32 x, int32 y);
	bool			IsWay(int32 x, int32 y);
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
	bool			IsBeforeDoor(int32 x, int32 y);
	void			BuildColumn(int32 x, int32 y);
	void			PutThing(int32 x, int32 y, int32 iLevel, uint16 uiProp, uint8 uiTurn);
	void			PutDesk(int32 x, int32 y, int32 iLevel);
	void			PutLooseChair(int32 x, int32 y, int32 iLevel);

	void			GetStoreyFeatures(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest);
	bool			GetCoreFeatures(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest);
	void			GetRoofFeatures(int32 x, int32 y, SBuildingFeatures* psDest);
	void			GetYardFeatures(int32 x, int32 y, SBuildingFeatures* psDest);
	void			GetBackOpening(int32 x, int32 y, SBuildingFeatures* psDest);
	void			GetSharedYardFeatures(int32 x, int32 y, SBuildingFeatures* psDest);
	void			GetParkFeatures(int32 x, int32 y, SBuildingFeatures* psDest);
	void			GetCarParkFeatures(int32 x, int32 y, SBuildingFeatures* psDest);
	uint8			GetFences(int32 x, int32 y);
	uint8			GetWallFront(int32 x, int32 y, int32 iStorey, bool bShop);
	uint8			GetRoomFront(int32 x, int32 y, int32 iStorey, uint8 uiWalls);
	bool			GetRoomFeatures(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest);
	uint8			GetIndoorThing(int32 x, int32 y, int32 iStorey);

	SLayoutLot*		GetLot(int32 x, int32 y);
	SBuiltCell*		GetCell(int32 x, int32 y);
	bool			IsSameUnit(int32 x, int32 y, int32 iOtherX, int32 iOtherY);
	bool			IsAtFront(int32 x, int32 y);
	bool			IsPost(int32 x, int32 y);
	bool			IsNearCore(int32 x, int32 y);
};


int32		GetChance(int32 x, int32 y, int32 iWhat);
ECitySide	GetOppositeSide(ECitySide eSide);
void		MoveSideIn(CInt32Rect* pcRect, ECitySide eSide, int32 iCells);


extern const SLotPlan	gasLotPlans[];


#endif // __BUILDING_BUILDER_H__

