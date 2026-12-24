/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __BUILDING_BUILDER_H__
#define __BUILDING_BUILDER_H__
#include "BuildingPatterns.h"


#define BUILDING_TIERS		3
#define BUILDING_NARROWEST	6	//Game cells.  Nothing is set back or stepped in to less than this.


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


//A lot's building: each tier stands on the last and is within it, so every cell of it is built from the ground up.
struct SLotBuilding
{
	uint8			uiStyle;
	bool			bCore;			//It has a stair and a lift, from the ground to its top storey.
	int32			iTiers;			//0 where nothing is built.
	CInt32Rect		acTiers[BUILDING_TIERS];
	int32			aiStoreys[BUILDING_TIERS];	//From the ground to each tier's top.
	SInt32Vec2		sStair;			//The foot of the flights; the head is the next cell away from eStairSide.
	ECitySide		eStairSide;
	SInt32Vec2		sLift;
	ECitySide		eLiftSide;
};


typedef CArrayTemplate<SLotBuilding>	CArrayLotBuilding;


//Puts a building on each lot from its use, its storeys and the side its front is on, and lays out the open ground of the
//rest: parks, car parks, yards and vacant lots.
//
//A storey is two levels, a floor and the walls round it, with no rooms: only a stair, a lift, columns and what the use
//puts there as props.  The walls are where the building ends, so buildings side by side each have their own.
//
//The outsides of the highest tier step back as they go up, a bay lower than the next, and what's left at each step is a
//terrace with a fence round it.
class CBuildingBuilder
{
protected:
	CCityLayout*										mpcLayout;
	CCityGrid*											mpcGrid;
	CArrayLotBuilding									masBuildings;	//One for each lot.
	CArrayTemplate<uint8>								mauiStoreys;	//Built on each game cell.
	CHashMapTemplate<SBuildingFeatures, STurnedPattern>	mcMade;

public:
	void			Init(CCityLayout* pcLayout, CCityGrid* pcGrid);
	void			Kill(void);

	void			Build(void);
	void			HangSigns(void);
	SLotBuilding*	GetBuilding(size uiLot);
	int32			GetStoreys(int32 x, int32 y);
	int32			GetLevels(int32 x, int32 y);
	bool			GetFeatures(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest);

protected:
	void			PlanBuilding(size uiLot);
	void			PlaceCore(SLotBuilding* psBuilding);
	void			StepBuilding(size uiLot);
	int32			GetStepDown(SLotBuilding* psBuilding, int32 x, int32 y, ECitySide eSide, int32 iStoreys);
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
	uint8			GetIndoorThing(int32 x, int32 y, int32 iStorey);

	SLayoutLot*		GetLot(int32 x, int32 y);
	bool			IsNearCore(int32 x, int32 y);
	bool			IsWay(int32 x, int32 y);
};


int32	GetChance(int32 x, int32 y, int32 iWhat);


extern const SLotPlan	gasLotPlans[];


#endif // __BUILDING_BUILDER_H__

