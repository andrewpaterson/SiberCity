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
#ifndef __CITY_FIRES_H__
#define __CITY_FIRES_H__
#include "CityGrid.h"
#include "LiveFlames.h"


//What burns in an oil drum.
enum ECityFire
{
	CF_None,
	CF_Wood,
	CF_Oil,
};


//Where a prop has a flame, in fine cells from its corner as it stands when it faces south.
struct SPropFire
{
	uint16		uiProp;
	EFlameKind	eKind;
	float32		fX;			//The middle of its foot.
	float32		fY;
	float32		fZ;
};


uint32		GetFireNumber(CCityGrid* pcGrid, int32 x, int32 y, const SCityProp* psProp);
bool		IsFireLit(uint32 uiOwn);
bool		HasTallFlame(uint16 uiProp);
bool		IsFlameLit(uint16 uiProp, uint32 uiOwn);
bool		IsFlameIndoors(uint16 uiProp);

int32				GetFires(uint16 uiProp, const SPropFire** ppsFires);
SFloat32Vec3		GetFirePlace(const SPropFire* psFire, const SPropShape* psShape, uint8 uiTurn);
ECityFire	GetFire(CCityGrid* pcGrid, int32 x, int32 y, const SCityProp* psProp);


#endif // __CITY_FIRES_H__

