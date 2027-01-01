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
#ifndef __PROP_GROUPS_H__
#define __PROP_GROUPS_H__
#include "BuildingBuilder.h"
#include "PropPlacer.h"


#define PROP_GROUP_ITEMS	18


//One thing of a group, on the game cell that many across and down from the group's corner.
struct SGroupItem
{
	uint16			uiProp;		//PR_Max after the last.
	uint8			uiX = 0;
	uint8			uiY = 0;
	uint8			uiTurn = 0;
	uint8			uiOn = 0;	//Which of the group's things before it it stands on, the first being 1.  0: what the group does.
};


//The sorts of open ground that have groups.
enum EGroundPlace
{
	GP_Vacant,
	GP_Shops,
	GP_Flats,
	GP_Houses,
	GP_Core,
	GP_Workshops,
	GP_Works,
	GP_Park,
	GP_Undercroft,
	GP_Slum,

	GP_Max,
};


//Things that belong together, the farthest from the viewer first.  The first is always there; any of the others is left out
//where there isn't room.
struct SPropGroup
{
	const char*		szName;
	int32			aiWeights[LU_Max];	//How often it's picked: on a roof by what the lot is used for, and on the ground by its EGroundPlace.
	SGroupItem		asItems[PROP_GROUP_ITEMS];
	bool			bWhole = false;		//It's put where there's room for all of it, or not at all.
};


static_assert((int32)GP_Max <= (int32)LU_Max, "A group's weights are by ELotUse on a roof and by EGroundPlace on the ground: the one array must hold either.");


//How a group's put down: either of these, both or neither.
#define GROUP_TURNED		1		//What was to the east is to the south, and what faced south faces east.
#define GROUP_ROUND			2		//Turned half round first, on the same ground: what was to the east is to the west, and what faced south faces north.
#define GROUP_WAYS			4


//What a group's put on: a roof, or a lot's ground.
struct SGroupGround
{
	int32	iStoreys;	//Under the roof.  0 for the ground.
	size	uiLot;		//The only one that it may be on, on the ground.
	int32	iHeight;	//The top of it.
};


//Puts groups of things on a city's roofs and on its open ground, so that machines, tanks and aerials stand together with bare
//roof between, and a yard has what belongs in it.
class CPropGroups
{
protected:
	CCityLayout*		mpcLayout;
	CBuildingBuilder*	mpcBuildings;
	CBuildingPlan*		mpcPlan;
	CCityGrid*			mpcGrid;
	CPropPlacer			mcPlacer;

public:
	void			Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid);
	void			Kill(void);

	void			FitShacks(void);
	void			FitRoofs(void);
	void			FitGrounds(void);

protected:
	void			FitShack(SLayoutLot* psLot, uint16 uiRoom, int32 iStorey);
	bool			HasShackRoof(SInt32Vec2 sCell, int32 iStorey);
	void			FitShackRoof(SInt32Vec2 sCell, int32 iStorey, uint16 uiOn);
	void			HangShackLamps(CArrayTemplate<SInt32Vec2>* pasTops, int32 iStorey);
	bool			IsBesideShack(SLayoutLot* psLot, SInt32Vec2 sCell, int32 iStorey);
	int32			GetStandHeight(SInt32Vec2 sCell, int32 iStorey);
	void			FitRoof(SLayoutLot* psLot);
	void			PutRoofGardens(size uiLot);
	bool			IsRoofComeOutOn(SInt32Vec2 sCell, int32 iStoreys);
	int32			PickWay(int32 x, int32 y, int32 iChance);
	bool			IsOpenRoof(int32 x, int32 y, int32 iStoreys);
	bool			PutOnRoof(const SPropGroup* psGroup, int32 x, int32 y, int32 iWay);
	bool			IsOpenFor(const SGroupItem* psItem, int32 x, int32 y, const SGroupGround* psGround);
	bool			PutItems(const SPropGroup* psGroup, int32 x, int32 y, int32 iWay, const SGroupGround* psGround);
	void			FitGround(SLayoutLot* psLot);
	void			FitSquare(SLayoutLot* psLot);
	bool			PutOnSquare(const SPropGroup* psGroup, SLayoutLot* psLot, int32 iChance);
	EGroundPlace	GetGroundPlace(SLayoutLot* psLot);
	bool			IsOpenGround(int32 x, int32 y, size uiLot);
	bool			IsUsedFrom(int32 x, int32 y);
	bool			PutOnGround(const SPropGroup* psGroup, int32 x, int32 y, int32 iWay);
};


const SPropGroup*	PickGroup(const SPropGroup* pasGroups, size uiGroups, int32 iWhere, int32 iChance);
uint8				GetTurnTurned(uint16 uiProp, uint8 uiTurn);
uint8				GetItemPlace(const SPropGroup* psGroup, int32 iItem, int32 x, int32 y, int32 iWay, SInt32Vec2* psCell, SInt32Vec2* psSize);
size				GetRoofGroups(const SPropGroup** ppasGroups);
void				FindRoofGardens(SLayoutLot* psLot, CArrayTemplate<SInt32Vec2>* pasDest);
size				GetGroundGroups(const SPropGroup** ppasGroups);


#endif // __PROP_GROUPS_H__

