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
#ifndef __ROOF_SHACKS_H__
#define __ROOF_SHACKS_H__
#include "BaseLib/Int32Vec2.h"
#include "BuildingPlan.h"


//Rooms of old sheet that people have built for themselves on the roofs of buildings.  Each is a cell or two more of its
//building's own storeys, so that it's divided, furnished and lived in as they are.  Where nobody could come out onto the roof the
//stair goes up through it too, and so it does to a roof that's to have a garden, for those who live under it to tend.
class CRoofShacks
{
protected:
	CCityLayout*	mpcLayout;
	CBuildingPlan*	mpcPlan;
	SLayoutLot*		mpsLot;
	SLotBuilding*	mpsBuilding;
	int32			miUnit;
	int32			miRoof;		//The storey that a shack would be, which is that of the roof it's on.
	bool			mbHead;		//Whether the stair has to go up to it.

public:
	void	Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan);
	void	Kill(void);

	void	AddAll(void);

protected:
	void	AddTo(size uiLot);
	void	AddHeadsTo(size uiLot);
	void	RaiseHead(void);
	bool	Add(void);
	bool	IsRoof(int32 x, int32 y);
	bool	IsHead(int32 x, int32 y);
	bool	IsRoomFor(SInt32Vec2 sShack, SInt32Vec2 sSize);
	bool	IsComeOutOn(SInt32Vec2 sShack, SInt32Vec2 sSize);
	void	Raise(int32 x, int32 y);
};


#endif // __ROOF_SHACKS_H__

