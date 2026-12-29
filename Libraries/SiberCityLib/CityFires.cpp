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
#include "BaseLib/IntegerHelper.h"
#include "AreaChanges.h"
#include "CityFires.h"


#define FIRES_ONE_IN		3		//How many of the oil drums burn,
#define FIRES_OIL_ONE_IN	4		//and how many of those burn oil, if nothing that's near says which.
#define FIRES_NEAR			3		//Game cells to each side of one that what's near it is in.


//Whoever lives in these burns what wood they find.
static const uint16	gauiByWood[] = {PR_TarpShelter, PR_Shack, PR_RoofShack};

//There's oil or old tyres by these.
static const uint16	gauiByOil[] = {PR_CarOnBlocks, PR_BurntCar, PR_TyreStack, PR_CoalConveyor, PR_Generator};


//////////////////////////////////////////////////////////////////////////
//
// Its own number (GetOwnNumber), with its level from the ground's as an area's pictures have it.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetFireNumber(CCityGrid* pcGrid, int32 x, int32 y, const SCityProp* psProp)
{
	return GetOwnNumber((uint16)x, (uint16)y, (uint16)Greater(0, psProp->uiLevel - pcGrid->GetGroundLevel(x, y)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an oil drum burns, by that number.
//
//////////////////////////////////////////////////////////////////////////
bool IsFireLit(uint32 uiOwn) { return uiOwn % FIRES_ONE_IN == 0; }


//////////////////////////////////////////////////////////////////////////
//
// Props that a live flame may be drawn in.  Not all oil drums burn, but a fire drum is only there for its fire, in a squat's room where
// no wind gets to it.
//
//////////////////////////////////////////////////////////////////////////
bool HasFlame(uint16 uiProp) { return (uiProp == PR_OilDrum) || (uiProp == PR_FireDrum); }
bool IsFlameLit(uint16 uiProp, uint32 uiOwn) { return (uiProp == PR_FireDrum) || ((uiProp == PR_OilDrum) && IsFireLit(uiOwn)); }
bool IsFlameIndoors(uint16 uiProp) { return uiProp == PR_FireDrum; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsAnyOf(uint16 uiProp, const uint16* puiProps, size uiProps)
{
	size	ui;

	for (ui = 0; ui < uiProps; ui++)
	{
		if (puiProps[ui] == uiProp)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What burns in a prop of that game cell, by what's near it: CF_None if it isn't an oil drum that burns.
//
//////////////////////////////////////////////////////////////////////////
ECityFire GetFire(CCityGrid* pcGrid, int32 x, int32 y, const SCityProp* psProp)
{
	SCityProp*	psNear;
	size		uiProps;
	uint32		uiOwn;
	bool		bOil;
	int32		iX;
	int32		iY;

	uiOwn = GetFireNumber(pcGrid, x, y, psProp);
	if ((psProp->uiProp != PR_OilDrum) || !IsFireLit(uiOwn))
	{
		return CF_None;
	}
	bOil = false;
	for (iY = y - FIRES_NEAR; iY <= y + FIRES_NEAR; iY++)
	{
		for (iX = x - FIRES_NEAR; iX <= x + FIRES_NEAR; iX++)
		{
			uiProps = pcGrid->IsInside(iX, iY) ? pcGrid->GetProps(iX, iY, &psNear) : 0;
			for (; uiProps > 0; uiProps--, psNear++)
			{
				if (abs(psNear->uiLevel - psProp->uiLevel) > 1)
				{
					continue;
				}
				if (IsAnyOf(psNear->uiProp, gauiByWood, sizeof(gauiByWood) / sizeof(gauiByWood[0])))
				{
					return CF_Wood;
				}
				bOil = bOil || IsAnyOf(psNear->uiProp, gauiByOil, sizeof(gauiByOil) / sizeof(gauiByOil[0]));
			}
		}
	}
	return (bOil || (MixNumber(uiOwn) % FIRES_OIL_ONE_IN == 0)) ? CF_Oil : CF_Wood;
}

