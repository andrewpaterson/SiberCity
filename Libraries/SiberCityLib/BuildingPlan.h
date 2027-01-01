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
#ifndef __BUILDING_PLAN_H__
#define __BUILDING_PLAN_H__
#include "BuildingLooks.h"
#include "BuildingPatterns.h"
#include "CityGrid.h"
#include "CityRooms.h"
#include "GroundMaker.h"


#define LOW_STOREYS			5	//The most of what isn't a tower,
#define LOW_STOREYS_FRONT	3	//and with its street behind it.
#define DOOR_STEP_HEIGHT	2	//Fine cells a door may be above or below the ground outside and have no steps.
#define DOOR_HIGHEST		9	//And how many it may be above it with steps up to it.
#define BUILDING_TIERS		3
#define BUILDING_NARROWEST	6	//Game cells.  Nothing is set back or stepped in to less than this.
#define BUILDING_UNITS		6	//The most a building is divided into.
#define POST_EVERY			4	//Game cells both ways between the posts under what's over an open storey.
#define UNIT_CORE			4	//Game cells each way that a stair and a lift need, with room round them.
#define UNIT_CORE_LONG		7	//And along two stairs, one behind the other.
#define UNIT_LIFTS			3	//The most of each that a unit has.
#define UNIT_STAIRS			2
#define LOBBY_STOREYS		4	//What's as high, and is everybody's, has a lobby with a few doors side by side, and two lifts.


#define SHACK_LARGEST	8	//Game cells each way.  What's larger on a roof, that only the roof leads to, is a storey of the building's own.


//What's built on a game cell of a lot.  Below uiLow there's only what holds the rest up.
struct SBuiltCell
{
	uint8	uiStoreys;	//From the ground to its roof.  0 where nothing is.
	uint8	uiLow;		//The first storey there is.  As many as uiStoreys is a roof and nothing under it.
	uint8	uiStyle;
	uint8	uiShack;	//Its highest storey's own style and 1, if that's a shack on a roof, or 0.
	uint8	uiUnit;		//Of its building's units.
};


//Some of a building with walls between it and the rest, and a door of its own.
struct SBuildingUnit
{
	int32		iDoorAlong;		//The place along the lot's front its door is in line with,
	int32		iDoorsBefore;	//and how many more there are beside it, to each side.
	int32		iDoorsAfter;
	int32		iStoreys;		//The highest of its cells.
	uint8		uiLook;			//How its outside walls are painted (BuildingLooks.h).
	bool		bCore;			//It has a stair, from the ground to its top storey.
	int32		iCoreLong;		//Game cells along the stairs, with room round them.
	bool		bRoofHead;		//Which is only the stair's head, and a shack beside it on the roof,
	bool		bRoofGarden;	//or a garden on the roof, which the head was put up for.
	int32		iStairs;
	SInt32Vec2	sStair;			//The foot of the first one's flights; the head is the next cell away from eStairSide.
	SInt32Vec2	sSecondStair;
	ECitySide	eStairSide;		//East or south, so that whoever goes up is seen from behind and not from under the steps.
	int32		iLifts;			//With all their doors on the same side, the first one's nearest to the first stair.
	SInt32Vec2	asLifts[UNIT_LIFTS];
	ECitySide	eLiftSide;
	bool		bGlass;			//And one with glass walls, up the corner of it that's nearest to whoever looks at the city.
	SInt32Vec2	sGlass;
	ECitySide	eGlassSide;		//Its doors, which are towards the rest of the storey.
};


//The game cell of the two that a unit's flights are in that's nearer to the north west.
SInt32Vec2	GetStairCorner(const SBuildingUnit* psUnit);
SInt32Vec2	GetStairFootOf(const SBuildingUnit* psUnit, int32 iStair);
CInt32Rect	GetCoreRect(const SBuildingUnit* psUnit);
bool		IsStairAlongX(const SBuildingUnit* psUnit);
bool		IsDoorAlong(const SBuildingUnit* psUnit, int32 iAlong);
int32		FindStairAt(const SBuildingUnit* psUnit, int32 x, int32 y, bool* pbHead);
int32		FindLiftAt(const SBuildingUnit* psUnit, int32 x, int32 y);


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


//What's built on every lot and where: how high each game cell is, which of its building's units it's in, and where those have their
//doors, their stairs and their lifts.  Once planned nothing changes it.  CBuildingBuilder makes it.
//
//A lot is level and the roads and yards round it may not be at its height.  A door is where the ground outside is nearest to
//it, with steps up to it if that's lower.  Where it's too low for them, or higher, there's only a wall, but a front door has
//to be got to and a lot that's too low for one of its own is raised.
//
//The outsides of a block's highest tier step back as they go up, a bay lower than the next, and what's left at each step is a
//terrace with a fence round it.
class CBuildingPlan
{
protected:
	CCityLayout*				mpcLayout;
	CCityGrid*					mpcGrid;
	CGroundMaker*				mpcGround;		//Planned, or NULL if it's all level.
	CCityRooms*					mpcRooms;		//NULL if no storey is to be divided.
	size						muiRoomsCutOff;
	CArrayLotBuilding			masBuildings;	//One for each lot.
	CArrayTemplate<SBuiltCell>	masCells;		//What's on each game cell.

public:
	void			Init(CCityLayout* pcLayout, CCityGrid* pcGrid, CGroundMaker* pcGround = NULL, CCityRooms* pcRooms = NULL);
	void			Kill(void);

	void			Plan(void);
	CCityRooms*		GetRooms(void);
	size			NumRoomsCutOff(void) const;

	size			NumBuildings(void) const;
	SLotBuilding*	GetBuilding(size uiLot);
	SLotBuilding*	GetBuildingAt(int32 x, int32 y);
	SBuiltCell*		GetCell(int32 x, int32 y);
	SBuildingUnit*	GetUnit(int32 x, int32 y);
	int32			GetUnitNumber(int32 x, int32 y);
	int32			GetStoreys(int32 x, int32 y);
	int32			GetFloors(int32 x, int32 y);
	int32			GetLevels(int32 x, int32 y);
	uint8			GetStyle(int32 x, int32 y, int32 iStorey);
	bool			IsBuilt(int32 x, int32 y, int32 iStorey);
	bool			IsSameUnit(int32 x, int32 y, int32 iOtherX, int32 iOtherY);
	bool			IsCore(int32 x, int32 y);
	bool			IsNearCore(int32 x, int32 y);
	bool			IsPost(int32 x, int32 y);
	bool			IsAtFront(int32 x, int32 y);
	bool			HasLobby(size uiLot, int32 iUnit);
	bool			IsForStar(int32 x, int32 y, int32 iStorey);		//Whether it's the wall over a police station's door, that's kept blank.

	SInt32Vec2		GetWallPlace(SLayoutLot* psLot, int32 iAlong);
	SInt32Vec2		GetOutside(int32 x, int32 y, ECitySide eSide);
	int32			GetDrop(int32 x, int32 y, ECitySide eSide);
	bool			HasBackDoor(int32 x, int32 y, ECitySide eSide);
	bool			IsWay(int32 x, int32 y);
	bool			IsBeforeDoor(int32 x, int32 y);
	bool			HasRoofDoor(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool			IsBeforeRoofDoor(int32 x, int32 y, int32 iStorey);

protected:
	void			PlanRooms(void);
	void			SetShackStyles(void);
	void			StepBuilding(size uiLot);
	int32			GetStepDown(SLotBuilding* psBuilding, int32 x, int32 y, ECitySide eSide, int32 iStoreys);
	void			PlaceDoors(size uiLot);
	int32			FindUnitDoor(size uiLot, int32 iUnit);
	void			WidenDoor(size uiLot, int32 iUnit);
	bool			CanBeDoor(SLayoutLot* psLot, int32 iAlong, int32 iBeside);
	int32			FindBackDoor(size uiLot, ECitySide eSide);
	bool			HasWallOver(int32 x, int32 y, ECitySide eSide);
	int32			GetDoorCost(int32 x, int32 y, ECitySide eSide);
};


#endif // __BUILDING_PLAN_H__
