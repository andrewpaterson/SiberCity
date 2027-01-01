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
#ifndef __PROP_PLACER_H__
#define __PROP_PLACER_H__
#include "CityGrid.h"


//Puts props into a city where there's room for them, once its ground has its heights.
class CPropPlacer
{
protected:
	CCityGrid*	mpcGrid;

public:
	void	Init(CCityGrid* pcGrid);
	void	Kill(void);

	bool	CanPut(int32 x, int32 y, int32 iHeight, uint16 uiProp, uint8 uiTurn, int32 iShift = 0);
	bool	Put(int32 x, int32 y, int32 iHeight, uint16 uiProp, uint8 uiTurn, int32 iShift = 0);
	bool	CanPutThing(int32 x, int32 y, int32 iStandsOn, uint16 uiProp, uint8 uiTurn);
	bool	PutThing(int32 x, int32 y, int32 iStandsOn, uint16 uiProp, uint8 uiTurn);
	bool	CanPutOnGround(int32 x, int32 y, uint16 uiProp, uint8 uiTurn);
	bool	PutOnGround(int32 x, int32 y, uint16 uiProp, uint8 uiTurn, int32 iUp = 0);
	bool	PutPlanted(int32 x, int32 y, uint16 uiProp, uint8 uiTurn);	//On the ground, in what it's for, if that isn't the ground.
	bool	PutPastWall(int32 x, int32 y, ECitySide eSide, int32 iHeight, uint16 uiProp);		//In the game cell beside that one, with its back to it.
	bool	PutPastCorner(int32 x, int32 y, ECitySide eSide, int32 iHeight, uint16 uiProp);		//Beyond the corner between that side and the one after it.
	int32	GetRise(int32 x, int32 y, uint16 uiProp, uint8 uiTurn);

protected:
	int32	GetPartHeight(uint16 uiPart, int32 iStandsOn);
	bool	FindPlace(int32 x, int32 y, int32 iHeight, uint16 uiProp, uint8 uiTurn, int32 iShift, SInt32Vec3* psPlace, int32* piLevel);
	bool	HasRoom(int32 x, int32 y, SInt32Vec3 sPlace, uint16 uiProp, uint8 uiTurn);
};


#endif // __PROP_PLACER_H__

