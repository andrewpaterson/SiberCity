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
#ifndef __PROP_GROUPS_H__
#define __PROP_GROUPS_H__
#include "BuildingBuilder.h"
#include "PropPlacer.h"


#define PROP_GROUP_ITEMS	8


//One thing of a group, on the game cell that many across and down from the group's corner.
struct SGroupItem
{
	uint16			uiProp;		//PR_Max after the last.
	uint8			uiX;
	uint8			uiY;
	uint8			uiTurn;
	uint8			uiUp;		//Fine cells over what the group stands on.
};


//Things that belong together, the farthest from the viewer first.  The first is always there; any of the others is left out
//where there isn't room.
struct SPropGroup
{
	const char*		szName;
	int32			aiWeights[LU_Max];	//How often it's picked, by what the lot is used for.
	SGroupItem		asItems[PROP_GROUP_ITEMS];
};


//Puts groups of things on a city's roofs, so that machines, tanks and aerials stand together with bare roof between.
class CPropGroups
{
protected:
	CCityLayout*		mpcLayout;
	CBuildingBuilder*	mpcBuildings;
	CCityGrid*			mpcGrid;
	CPropPlacer			mcPlacer;

public:
	void	Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid);
	void	Kill(void);

	void	FitRoofs(void);

protected:
	void	FitRoof(SLayoutLot* psLot);
	bool	IsOpenRoof(int32 x, int32 y, int32 iStoreys);
	bool	PutOnRoof(const SPropGroup* psGroup, int32 x, int32 y, bool bTurned);
};


const SPropGroup*	PickGroup(const SPropGroup* pasGroups, size uiGroups, ELotUse eUse, int32 iChance);
size				GetRoofGroups(const SPropGroup** ppasGroups);


#endif // __PROP_GROUPS_H__

