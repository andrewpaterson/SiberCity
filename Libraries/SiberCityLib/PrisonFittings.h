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
#ifndef __PRISON_FITTINGS_H__
#define __PRISON_FITTINGS_H__
#include "BuildingBuilder.h"
#include "CityGrid.h"
#include "CityLayout.h"
#include "PropPlacer.h"


//What stands on a prison's ground: a wall round all of it with a tower at each corner, a gate where the way in is, and what's in the yard.
//It keeps out of the way of what's there already: the stops, whatever's parked and the lines' fittings.
class CPrisonFittings
{
protected:
	CCityLayout*		mpcLayout;
	CBuildingBuilder*	mpcBuildings;
	CCityGrid*			mpcGrid;
	CPropPlacer			mcPlacer;
	int32				miWallIn;		//Game cells from the edge of the lot to its wall.

public:
	void		Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid);
	void		Kill(void);

	void		FitAll(void);

protected:
	int32		PickWallIn(SLayoutLot* psLot);
	void		FitWall(SLayoutLot* psLot);
	void		FitTowers(SLayoutLot* psLot);
	void		FitYard(SLayoutLot* psLot);
	int32		FindGate(SLayoutLot* psLot);
	void		PutGate(SLayoutLot* psLot, int32 iAlong);
	CInt32Rect	GetWallRect(SLayoutLot* psLot);
	SInt32Vec2	GetRimCell(SLayoutLot* psLot, ECitySide eSide, int32 iAlong);
	bool		Put(SInt32Vec2 sCell, int32 iUp, uint16 uiProp, uint8 uiTurn);
};


#endif // __PRISON_FITTINGS_H__

