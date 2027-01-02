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
#ifndef __OPEN_GROUND_H__
#define __OPEN_GROUND_H__
#include "BuildingBuilder.h"
#include "CityLayers.h"


#define BANK_RISE		PATTERN_SIZE	//The most that a bank a game cell across goes up: a level.
#define YARD_AS_LOT		0xff


//How a plant does, from the air it has, its water and what's paved round it.
enum EPlantHealth
{
	PH_Lush,
	PH_Well,
	PH_Thin,
	PH_Dying,
	PH_Dead,

	PH_Max,
};


//What stands on a game cell of open ground.
enum EOpenThing
{
	OT_None,
	OT_Tree,		//Its north west cell, of 2 by 2.
	OT_TreePart,	//Another of them, or a fountain's.
	OT_StreetTree,	//In a planter, or a plane or a jacaranda in the ground.
	OT_Shrub,
	OT_Sapling,
	OT_FlowerBed,
	OT_Fountain,	//Its north west cell too.
	OT_Lamp,
	OT_Bin,
	OT_Bench,
	OT_Reeds,
	OT_Lilies,
	OT_NeonSign,	//In the park's colour.
	OT_NeonArch,

	OT_Max,
};


//What runs along the sides of a lot that isn't built up to them.
enum EOpenEdge
{
	OE_None,
	OE_Hedge,
	OE_Railing,
	OE_LowWall,
	OE_GuardRail,
	OE_RazorFence,
	OE_TornFence,
	OE_BrokenWall,

	OE_Max,
};


enum EParkPlan
{
	PP_Cross,		//Two paths across it.
	PP_Pond,		//Water, with a path round it.
	PP_Garden,		//A fountain, flower beds and hedges.
	PP_Grove,		//Trees, and a path that wanders through them.
	PP_Square,		//Paved, with trees in planters.

	PP_Max,
};


struct SOpenCell
{
	uint16	uiHeight;	//Its ground's where that isn't its lot's, or GROUND_NONE.
	uint8	uiYard;		//EYardKind, or YARD_AS_LOT.
	uint8	uiThing;	//EOpenThing.
	uint8	uiSide;		//A bench's.
	uint8	uiBank;		//1 if one may go up from it.
};


//Plans a city's open ground before anything's built: how its plants do, where the ground goes up in banks and not at a wall,
//how each park is laid out, and where trees are.  CGroundFittings puts it all there once the ground has its heights.
//
//Where the next ground is more than a bank's rise higher or lower, the cells beside it go up to it in terraces, a rise each,
//and there's a bank against each.  Beside a building, before a door and on a way to one the ground stays as it is, with a
//wall.
class COpenGround
{
protected:
	CCityLayout*				mpcLayout;
	CBuildingBuilder*			mpcBuildings;
	CBuildingPlan*				mpcPlan;
	CGroundMaker*				mpcGround;		//NULL if it's all level.
	CCityLayers*				mpcLayers;
	CArrayTemplate<SOpenCell>	masCells;
	CArrayTemplate<uint8>		mauiPlans;		//EParkPlan, by lot: only a park's means anything.

public:
	void			Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CGroundMaker* pcGround, CCityLayers* pcLayers);
	void			Kill(void);

	void			Plan(void);
	SOpenCell*		GetCell(int32 x, int32 y);
	int32			GetAir(int32 x, int32 y);
	EPlantHealth	GetHealth(int32 x, int32 y);
	EOpenEdge		GetEdge(size uiLot);
	EParkPlan		GetParkPlan(size uiLot);
	SInt32Vec2		GetPondMiddle(size uiLot);
	SInt32Vec2		GetPondHalf(size uiLot);
	bool			IsOpen(int32 x, int32 y);

	static EPlantHealth	GetHealthIn(int32 iAir);

protected:
	EPlantHealth	GetHealthWith(int32 x, int32 y, int32 iChance);
	bool			CanBank(int32 x, int32 y);
	void			PlanBank(int32 x, int32 y);
	EParkPlan		PickParkPlan(size uiLot);
	void			PlanPark(size uiLot);
	void			SinkPark(size uiLot);
	void			PlanParkCell(SLayoutLot* psLot, EParkPlan ePlan, int32 x, int32 y);
	void			PlanGarden(size uiLot);
	void			PlanGrass(int32 x, int32 y);
	bool			IsEarth(int32 x, int32 y);
	bool			HasRoots(int32 x, int32 y);
	void			PlanRoots(int32 x, int32 y);
	void			PlanNeon(size uiLot);
	bool			PlanArch(SLayoutLot* psLot);
	bool			IsThingNear(SInt32Vec2 sCell, EOpenThing eThing, int32 iFar);
	ECitySide		GetPathBeside(int32 x, int32 y);
	bool			IsPath(int32 x, int32 y);
	void			PutTwoByTwo(int32 x, int32 y, EOpenThing eThing);
	bool			HasWaterNear(int32 x, int32 y);
	bool			IsFree(int32 x, int32 y);
};


bool	IsParkEdge(CCityLayout* pcLayout, int32 x, int32 y);


#endif // __OPEN_GROUND_H__

