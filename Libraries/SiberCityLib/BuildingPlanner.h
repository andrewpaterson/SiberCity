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
#include "BuildingLooks.h"
#include "BuildingPatterns.h"
#include "GroundMaker.h"


#define BUILDING_TIERS		3
#define BUILDING_NARROWEST	6	//Game cells.  Nothing is set back or stepped in to less than this.
#define BUILDING_UNITS		6	//The most a building is divided into.
#define POST_EVERY			4	//Game cells both ways between the posts under what's over an open storey.
#define UNIT_CORE			4	//Game cells each way that a stair and a lift need, with room round them.


//What's built on a game cell of a lot.  Below uiLow there's only what holds the rest up.
struct SBuiltCell
{
	uint8	uiStoreys;	//From the ground to its roof.  0 where nothing is.
	uint8	uiLow;		//The first storey there is.  As many as uiStoreys is a roof and nothing under it.
	uint8	uiStyle;
	uint8	uiUnit;		//Of its building's units.
};


//Some of a building with walls between it and the rest, and a door of its own.
struct SBuildingUnit
{
	int32		iDoorAlong;		//The place along the lot's front its door is in line with.
	int32		iStoreys;		//The highest of its cells.
	uint8		uiLook;			//How its outside walls are painted (BuildingLooks.h).
	bool		bCore;			//It has a stair, from the ground to its top storey.
	bool		bLift;			//And a lift beside it.
	SInt32Vec2	sStair;			//The foot of the flights; the head is the next cell away from eStairSide.
	ECitySide	eStairSide;		//East or south, so that whoever goes up is seen from behind and not from under the steps.
	SInt32Vec2	sLift;
	ECitySide	eLiftSide;
	bool		bGlass;			//And one with glass walls, up the corner of it that's nearest to whoever looks at the city.
	SInt32Vec2	sGlass;
	ECitySide	eGlassSide;		//Its doors, which are towards the rest of the storey.
};


//The game cell of the two that a unit's flights are in that's nearer to the north west.
SInt32Vec2	GetStairCorner(const SBuildingUnit* psUnit);
bool		IsStairAlongX(const SBuildingUnit* psUnit);


struct SLotBuilding
{
	EBuildingKind	eKind;
	EWallOpening	eOpening;	//The ground storey's at the front, beside the door.
	int32			iUnits;		//0 where nothing is built.
	SBuildingUnit	asUnits[BUILDING_UNITS];
	int32			aiBackDoors[4];	//By ECitySide, the x of a door in its north or south side or the y of one in the others, -1 for none.

	//A block's: each tier stands on the last and is within it.
	int32			iTiers;
	CInt32Rect		acTiers[BUILDING_TIERS];
	int32			aiStoreys[BUILDING_TIERS];	//From the ground to each tier's top.
};


typedef CArrayTemplate<SLotBuilding>	CArrayLotBuilding;


struct SBuildingKind
{
	const char*		szName;
	int32			iLengthLeast;	//Of the lot's front, in game cells.
	int32			iDepthLeast;
	int32			aiWeights[LU_Max];
};


//Decides what's built on each lot: one of a number of kinds of building, each with a procedure of its own that says how the
//lot is divided, how high each part of it is, its walls and what's left open.  CBuildingBuilder makes it.
//
//The city is only looked at from the south east.  A storey hides the 2.4 game cells behind it, so what a lot has in front
//of its street, or of its own court, is kept low.
class CBuildingPlanner
{
protected:
	CCityLayout*				mpcLayout;
	CArrayTemplate<SBuiltCell>*	mpasCells;		//The whole city's.
	CArrayLotBuilding*			mpasBuildings;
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
	bool						mbStreetBehind;	//Its street is on the far side of it, where the building would hide it.
	uint8						muiStyle;		//One its use has.

public:
	void	Init(CCityLayout* pcLayout, CArrayTemplate<SBuiltCell>* pasCells, CArrayLotBuilding* pasBuildings);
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
	bool	IsCoreClear(int32 x, int32 y, int32 iUnit);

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
	void	PlanShowroom(void);
	void	PlanStack(void);
};


extern const SBuildingKind	gasBuildingKinds[BK_Max];


#endif // __BUILDING_PLANNER_H__

