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
#ifndef __FAN_FITTINGS_H__
#define __FAN_FITTINGS_H__
#include "BaseLib/Int32Vec2.h"
#include "CitySides.h"


class CBuildingBuilder;
class CBuildingFittings;
class CBuildingPlan;
class CCityGrid;
class CCityRooms;


//The fans in the walls of galleys and works, and the vents on the roof over a galley that has no fan.
class CFanFittings
{
protected:
	CBuildingFittings*	mpcFittings;	//Whose it is.  It has this.
	CCityGrid*			mpcGrid;
	CBuildingPlan*		mpcPlan;
	CBuildingBuilder*	mpcBuildings;

public:
	void	Init(CBuildingFittings* pcFittings);

	int32	PutGalleyFans(CCityRooms* pcRooms);
	int32	PutWorksFans(CCityRooms* pcRooms);
	int32	PutGalleyVents(CCityRooms* pcRooms);

protected:
	bool	PutIn(CCityRooms* pcRooms, size uiRoom);
	int32	PutAlong(CCityRooms* pcRooms, size uiRoom, ECitySide eSide);
	bool	CanPut(CCityRooms* pcRooms, size uiRoom, int32 x, int32 y, ECitySide eSide, bool* pbWall);
	bool	IsHidden(int32 x, int32 y, ECitySide eSide, int32 iStorey);
	bool	HasIn(CCityRooms* pcRooms, size uiRoom);
	bool	PutVentFor(CCityRooms* pcRooms, uint16 uiRoom, SInt32Vec2 sDuct, bool bFlat);
	bool	PutVentAt(int32 x, int32 y, bool bFlat);
	bool	IsClearRoof(int32 x, int32 y, bool bFlat);
};


#endif // __FAN_FITTINGS_H__

