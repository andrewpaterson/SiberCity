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
#ifndef __CROSSING_DETOURS_H__
#define __CROSSING_DETOURS_H__
#include "BuildingPlan.h"
#include "CityRooms.h"


//How much shorter it is over a walkway or a bridge from one building to the one over the road than by the streets: from the door by the stair of the one along
//the pavements and the alleys, and over the roads where people cross them, to the door by the stair of the other.  Only the layout and the buildings' shapes are known
//yet, so what stands in the streets isn't in the way.
class CCrossingDetours
{
protected:
	CCityLayout*				mpcLayout;
	CBuildingPlan*				mpcPlan;
	CArrayTemplate<uint16>		mauiFar;	//By game cell, from the building that was last measured from, or CITY_NONE.
	CArrayTemplate<SInt32Vec2>	masReached;	//Those that aren't.
	uint16						muiLot;		//That building's, and which of its units it was.
	uint8						muiUnit;

public:
	void	Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan);
	void	Kill(void);

	int32	GetSaved(const SRoomCrossing* psCrossing);

protected:
	void	Measure(SInt32Vec2 sBuilt);
	void	Forget(void);
	void	Come(SInt32Vec2 sCell, int32 iFar);
	bool	IsOpen(SInt32Vec2 sCell);
	size	FindDoors(SInt32Vec2 sBuilt, SInt32Vec2* psDoors);
	bool	FindDoor(SInt32Vec2 sBuilt, SInt32Vec2* psDoor);
};


#endif // __CROSSING_DETOURS_H__

