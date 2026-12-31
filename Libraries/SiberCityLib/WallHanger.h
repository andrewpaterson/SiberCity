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
#ifndef __WALL_HANGER_H__
#define __WALL_HANGER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "CitySides.h"


class CBuildingBuilder;
class CBuildingFittings;
class CBuildingPlan;
class CCityGrid;
class CCityLayout;
class CCityRooms;
struct SGlazing;
struct SWallCell;


//Where something that's hung goes, and what's done to the wall behind it.
struct SHangPlace
{
	int32	iUp;		//From the bottom of the storey, in fine cells.
	int32	iShift;		//Along the wall from where it usually is.
	bool	bSolid;		//It's over a window, that has to go.
};


//Finds where there's room on a wall for something, and hangs it there.  Nothing is hung where there isn't room for it, or over another building's
//ground, or lower than a person over ground that's walked on.
//
//Nothing's over a window's glass but what goes with one or is stood on, as an awning and a balcony are.  What's small goes to the nearest clear
//wall in its game cell, what's large has the window behind it built up, and what can have neither isn't hung.
class CWallHanger
{
protected:
	CBuildingFittings*			mpcFittings;	//Whose it is.  It has this.
	CCityGrid*					mpcGrid;
	CBuildingPlan*				mpcPlan;
	CBuildingBuilder*			mpcBuildings;
	CCityLayout*				mpcLayout;
	CArrayTemplate<SInt32Vec3>	masCrossed;		//Each game cell over which there's a walkway or a bridge, and the height of its floor.
	SInt32Vec2					msCradle;		//The game cell whose wall the lot's cradle hangs on, or -1, -1,
	ECitySide					meCradle;		//and which wall.

public:
	void	Init(CBuildingFittings* pcFittings, CCityRooms* pcRooms);
	void	Kill(void);

	void	Start(void);
	void	SetCradle(int32 x, int32 y, ECitySide eSide);

	bool	CanHang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp);
	bool	Hang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp);
	bool	Hang(const SWallCell* psWall, int32 iUp, uint16 uiProp);
	void	HangAbove(const SWallCell* psWall, int32 iUp, uint16 uiProp);
	bool	HangStoreys(int32 x, int32 y, ECitySide eSide, uint16 uiFoot, uint16 uiProp);

	bool	CanHangOutside(int32 x, int32 y, int32 iStorey, int32 iUp, uint16 uiProp);
	bool	HangOutside(int32 x, int32 y, int32 iStorey, int32 iUp, uint16 uiProp);

	bool	IsWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	IsWallAbove(int32 x, int32 y, ECitySide eSide);
	bool	IsClearWall(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	IsOnCrossing(int32 x, int32 y, int32 iHeight, uint16 uiProp);
	void	GetGlass(int32 x, int32 y, ECitySide eSide, int32 iLevel, SGlazing* psDest);

protected:
	void	FindCrossings(CCityRooms* pcRooms);

	bool	HasRoom(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, int32 iShift, uint16 uiProp);
	bool	IsOpenTo(SInt32Vec2 sCell);
	bool	IsByGlassLift(int32 x, int32 y);
	bool	IsBeforeGlassLift(SInt32Vec2 sCell);
	bool	IsUnderCradle(int32 x, int32 y, ECitySide eSide, int32 iStorey);

	bool	FindPlace(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp, SHangPlace* psDest);
	bool	FindClearPlace(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp, SHangPlace* psDest);
	bool	IsOverGlass(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, int32 iShift, uint16 uiProp);
	bool	CanBuildUp(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp);
	void	BuildUp(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp);
};


#endif // __WALL_HANGER_H__

