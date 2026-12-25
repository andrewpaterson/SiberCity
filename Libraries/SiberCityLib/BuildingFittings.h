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
#ifndef __BUILDING_FITTINGS_H__
#define __BUILDING_FITTINGS_H__
#include "BuildingBuilder.h"
#include "PropPlacer.h"


//Hangs on the buildings what stands out from them or crosses between them: balconies, galleries, fire escapes, awnings,
//signs, screens, pipes and cables, and walkways and bridges over alleys and streets.  They're all props, so no pattern of
//the city is different for them.  It's done once the ground has its heights.
//
//Only a wall that faces south or east is seen, so only those have any.  Nothing is hung where there isn't room for it, or
//over another building's ground, or lower than a person over ground that's walked on.
class CBuildingFittings
{
protected:
	CCityLayout*		mpcLayout;
	CBuildingBuilder*	mpcBuildings;
	CCityGrid*			mpcGrid;
	CPropPlacer			mcPlacer;

	//The lot being fitted.
	SLayoutLot*			mpsLot;
	SLotBuilding*		mpsBuilding;

public:
	void	Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid);
	void	Kill(void);

	void	HangAll(void);

protected:
	int32	GetLotChance(int32 iWhat);
	bool	IsWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	IsHome(void);
	bool	IsIndustry(void);
	SInt32Vec2	GetBeside(int32 x, int32 y, ECitySide eSide);

	bool	Hang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp);

	void	FitWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	void	FitHomeWall(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iAlong);
	void	FitWorkWall(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iAlong);
	void	HangWallLamp(int32 x, int32 y, ECitySide eSide, int32 iAlong);
	void	HangCradle(void);
	bool	IsDark(int32 x, int32 y, int32 iStorey);
	void	FitShopFront(int32 x, int32 y, ECitySide eSide);
	void	PasteWall(int32 x, int32 y, ECitySide eSide);
	void	FitPipes(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iAlong);
	void	HangGalleries(void);
	void	HangFireEscape(ECitySide eSide);
	void	HangTallSign(void);
	void	HangScreen(void);
	void	PutWorks(void);
	void	Cross(size uiRoad);
	bool	CrossAt(SLayoutRoad* psRoad, int32 iAlong, int32 iStorey, int32 iUp, uint16 uiProp);
};


#endif // __BUILDING_FITTINGS_H__

