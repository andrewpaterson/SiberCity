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
#ifndef __WALL_FITTINGS_H__
#define __WALL_FITTINGS_H__
#include "BaseLib/Int32Vec2.h"
#include "BuildingBuilder.h"
#include "CitySides.h"


class CBuildingFittings;
class CBuildingPlan;
class CCityGrid;
class CWallHanger;


//A storey of a game cell's wall on one of the sides that's seen, with open air outside it.
struct SWallCell
{
	int32				x;
	int32				y;
	ECitySide			eSide;
	int32				iStorey;
	int32				iAlong;			//Along the wall, from the lot's corner.
	SInt32Vec2			sBeside;		//The game cell outside it, and
	ECityGround			eBeside;		//what's on the ground there.
	SBuildingFeatures	sFeatures;		//Of the storey's lower level.
};


//What's on each storey of a wall, a game cell of it at a time: ledges, pipes, lamps, tubes and signs of neon, posters, and what goes with a home, a
//works or a shop's front.
class CWallFittings
{
protected:
	CBuildingFittings*	mpcFittings;	//Whose it is.  It has this.
	CCityGrid*			mpcGrid;
	CBuildingPlan*		mpcPlan;
	CWallHanger*		mpcHanger;

public:
	void	Init(CBuildingFittings* pcFittings);

	void	FitWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	void	ShapeWall(int32 x, int32 y, ECitySide eSide);
	void	LightWall(const SWallCell* psWall);
	void	PasteWall(const SWallCell* psWall);
	bool	FindWall(int32 x, int32 y, ECitySide eSide, int32 iStorey, SWallCell* psDest);

protected:
	void	FitHomeWall(const SWallCell* psWall);
	void	FitWorkWall(const SWallCell* psWall);
	void	FitShopFront(const SWallCell* psWall);
	void	FitPipes(const SWallCell* psWall);
	void	EdgeWall(const SWallCell* psWall);
	void	StandAgainst(const SWallCell* psWall, uint16 uiFoot, uint16 uiMore);
	void	WetUnder(const SWallCell* psWall);
	void	HangWallLamp(const SWallCell* psWall);

	bool	IsDarkAt(int32 x, int32 y, int32 iStorey);
	bool	IsDarkAbove(int32 x, int32 y);
};


#endif // __WALL_FITTINGS_H__

