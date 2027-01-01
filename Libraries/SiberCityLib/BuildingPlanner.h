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
#ifndef __BUILDING_PLANNER_H__
#define __BUILDING_PLANNER_H__
#include "BaseLib/StdRandom.h"
#include "BuildingPlan.h"


struct SBuildingKind
{
	const char*		szName;
	int32			iLengthLeast;	//Of the lot's front, in game cells.
	int32			iDepthLeast;
	int32			aiWeights[LU_Max];
};


//Decides what's built on each lot: one of a number of kinds of building, each with a procedure of its own that says how the
//lot is divided, how high each part of it is, its walls and what's left open.  CBuildingPlan has it.
//
//The city is only looked at from the south east.  A storey hides the 2.4 game cells behind it, so what a lot has in front
//of its street, or of its own court, is kept low.
class CBuildingPlanner
{
protected:
	CCityLayout*				mpcLayout;
	CBuildingPlan*				mpcPlan;		//What it's all put in.
	CRandom						mcRandom;		//Each lot's is by its place.

	//The lot being planned.
	SLayoutLot*					mpsLot;
	SLayoutLot					msLeft;			//What's left of it, if there have to be gaps between what's built and higher ground.
	int32						maiGaps[CS_Max];	//How wide those are, in game cells.
	SLotBuilding*				mpsBuilding;
	int32						miLength;		//Along its front, and
	int32						miDepth;		//back from it.
	int32						miStoreysMost;
	bool						mbPlanned;		//Every lot has been, once.
	bool						mbWholeShanty;	//Of a lot that people have put up shacks on, it's all rows of them.
	bool						mbStreetBehind;	//Its street is on the far side of it, where the building would hide it.
	uint8						muiStyle;		//One its use has.

public:
	void	Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan);
	void	Kill(void);

	void	PlanAll(CGroundMaker* pcGround);

protected:
	void	Plan(size uiLot);
	void	PlanAgain(size uiLot, int32 iStoreys);
	void	PlanHigher(size uiLot, int32 iStoreys, int32 iFloor);
	int32	CountFloor(size uiLot);
	bool	FindGaps(size uiLot, CGroundMaker* pcGround);
	bool	IsSunk(SLayoutLot* psLot, ECitySide eSide, CGroundMaker* pcGround);
	int32	GetGapWide(SLayoutLot* psLot, ECitySide eSide);
	EBuildingKind	PickKind(size uiLot);
	bool	CanBe(EBuildingKind eKind);
	size	NumPlanned(size uiLot);
	bool	HasNeighbourLike(size uiLot, EBuildingKind eKind);
	bool	IsRoadBeside(bool bFar);
	uint8	PickStyle(const uint8* puiStyles, int32 iStyles, int32 iNot);

	void	AddUnit(int32 iDoorAlong);
	void	AddWholeUnit(void);
	int32	LimitStoreys(int32 iLeast, int32 iMore, int32 iMost);
	int32	GetWorksYard(void);
	int32	GetRowUnits(void);
	void	SetCoreBox(int32 iStoreys, uint8 uiStyle);
	void	Set(int32 iAlong, int32 iBack, int32 iWide, int32 iDeep, int32 iLow, int32 iStoreys, uint8 uiStyle);
	SBuiltCell*	GetCell(int32 x, int32 y);
	void	SetCell(int32 x, int32 y, int32 iLow, int32 iStoreys, uint8 uiStyle, int32 iUnit);
	void	PickLooks(size uiLot);
	bool	IsLookNear(size uiLot, int32 iUnit, uint8 uiLook, bool bColour);
	bool	IsLotNear(SLayoutLot* psOther);
	void	PlaceCores(void);
	void	PlaceCore(int32 iUnit);
	void	DropWalledIn(void);
	void	PlaceGlassLift(void);
	bool	FindCore(int32 iUnit, SInt32Vec2 sSize, CInt32Rect* pcHighest, SInt32Vec2* psBest);
	bool	IsCoreClear(int32 x, int32 y, SInt32Vec2 sSize, int32 iUnit);

	void	PlanBlock(void);
	void	PlanShopRow(void);
	void	PlanCourt(void);
	void	PlanTerraces(void);
	void	PlanCapsules(void);
	void	CutLoose(int32 iStoreys);
	void	PlanStilts(void);
	void	PlanCorner(void);
	void	PlanWorks(void);
	void	PlanMachineHall(void);
	void	PlanMarketHall(void);
	void	PlanGrown(void);
	void	PlanSmall(void);
	void	PlanHouseRow(void);
	void	PlanShanty(void);
	void	PlanSheds(void);
	void	PlanUnderMotorway(void);
	bool	IsShantyLot(void);
	bool	IsWholeShanty(void);
	void	PlanShowroom(void);
	void	PlanStack(void);
};


extern const SBuildingKind	gasBuildingKinds[BK_Max];


#endif // __BUILDING_PLANNER_H__

