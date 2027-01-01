/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __BUILDING_CROSSINGS_H__
#define __BUILDING_CROSSINGS_H__
#include "BuildingBuilder.h"
#include "CityFormat.h"
#include "CrossingDetours.h"


//Somewhere there could be a walkway or a bridge.
struct SCrossingChoice
{
	SRoomCrossing	sCrossing;
	int32			iSaved;			//Game cells (CCrossingDetours).
};


//Where people get from one building to the one over the road by a walkway or a bridge: wherever that spares them the most of a way round, and not near
//another.  The places are picked once the buildings' shapes are known and before they're divided, so that a corridor is run out to each, and those that don't
//have somewhere of everybody's at both ends are left out again.
class CBuildingCrossings
{
protected:
	CCityLayout*					mpcLayout;
	CBuildingPlan*					mpcPlan;
	CGroundMaker*					mpcGround;		//NULL where it's all flat.
	CCityGrid*						mpcGrid;		//Only the streets are in it so far.
	CCrossingDetours				mcDetours;
	CArrayTemplate<SCrossingChoice>	masChoices;
	CArrayTemplate<SRoomCrossing>	masPicked;

public:
	void			Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan, CGroundMaker* pcGround, CCityGrid* pcGrid);
	void			Kill(void);

	void			Pick(void);
	size			NumPicked(void) const;
	SRoomCrossing*	GetPicked(size uiCrossing);
	void			OpenWalls(CCityRooms* pcRooms);

protected:
	void			FindOver(size uiRoad);
	bool			FindAt(SLayoutRoad* psRoad, int32 iAlong, int32 iStorey, ECrossingKind eKind);
	void			PickBest(void);
	void			DropNear(const SRoomCrossing* psCrossing);
	bool			IsEvenEnough(const SRoomCrossing* psCrossing);
	bool			IsEnd(SInt32Vec2 sCell, int32 iStorey);
	bool			IsOverAll(const SRoomCrossing* psCrossing);
	int32			GetGround(SInt32Vec2 sCell);
};


size	PutCrossings(CCityGrid* pcGrid, CCityRooms* pcRooms, CBuildingBuilder* pcBuildings);
int32	GetCrossingWidth(const SRoomCrossing* psCrossing);

//Whether whoever's only on their way somewhere else may go in at one door of a building and out by another.
bool	IsPassedThrough(ELotUse eUse);
SInt32Vec2	GetCrossingCell(const SRoomCrossing* psCrossing, int32 iAcross);
int32	GetCrossingFloor(CCityGrid* pcGrid, const SRoomCrossing* psCrossing, int32 iAcross);
bool	IsEverybodys(uint8 uiRoomKind);


#endif // __BUILDING_CROSSINGS_H__

