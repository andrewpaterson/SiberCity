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
static const uint16	gauiByWood[] = {PR_TarpShelter, PR_ShackStovePipe, PR_ShackAerial};

//There's oil or old tyres by these.
static const uint16	gauiByOil[] = {PR_CarOnBlocks, PR_BurntCar, PR_TyreStack, PR_CoalConveyor, PR_Generator};

//As their models in PaintCity have them, but for the cells beside one that it doesn't use.  A prop's are together.
static const SPropFire	gasPropFires[] =
{
	{PR_OilDrum,	FL_Drum,	1.0f,	1.0f,	4.0f},
	{PR_FireDrum,	FL_Drum,	2.0f,	2.0f,	4.0f},
	{PR_Furnace,	FL_Mouth,	3.5f,	6.06f,	2.0f},
	{PR_WokRange,	FL_Wok,		1.8f,	1.7f,	3.4f},
	{PR_WokRange,	FL_Wok,		5.2f,	1.7f,	3.4f},
	{PR_WeldingBench,	FL_Weld,	4.9f,	2.0f,	4.2f},
};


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
// A drum's flame is over its picture, and is seen when that isn't.  Not all oil drums burn, but whatever else has a fire in it always
// does.  All but the oil drums, and candles in the street, are in rooms where no wind gets to them.
//
//////////////////////////////////////////////////////////////////////////
bool HasTallFlame(uint16 uiProp) { return (uiProp == PR_OilDrum) || (uiProp == PR_FireDrum); }
bool IsFlameLit(uint16 uiProp, uint32 uiOwn) { return (uiProp != PR_OilDrum) || IsFireLit(uiOwn); }
bool IsFlameIndoors(uint16 uiProp) { return (uiProp != PR_OilDrum) && (uiProp != PR_Shrine) && (uiProp != PR_GroundCandles); }


//////////////////////////////////////////////////////////////////////////
//
// How many flames a prop has, and the first of them.
//
//////////////////////////////////////////////////////////////////////////
int32 GetFires(uint16 uiProp, const SPropFire** ppsFires)
{
	int32	iFires;
	size	ui;

	iFires = 0;
	for (ui = 0; ui < sizeof(gasPropFires) / sizeof(gasPropFires[0]); ui++)
	{
		if (gasPropFires[ui].uiProp == uiProp)
		{
			*ppsFires = (iFires == 0) ? &gasPropFires[ui] : *ppsFires;
			iFires++;
		}
	}
	return iFires;
}


//////////////////////////////////////////////////////////////////////////
//
// Where that is, in fine cells from the prop's corner as it stands.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 GetFirePlace(const SPropFire* psFire, const SPropShape* psShape, uint8 uiTurn)
{
	float32	fWide;
	float32	fDeep;

	fWide = (float32)psShape->asSizes[0].x;
	fDeep = (float32)psShape->asSizes[0].y;
	switch (uiTurn)
	{
	case CS_East:	return SFloat32Vec3(fDeep - psFire->fY, psFire->fX, psFire->fZ);
	case CS_South:	return SFloat32Vec3(fWide - psFire->fX, fDeep - psFire->fY, psFire->fZ);
	case CS_West:	return SFloat32Vec3(psFire->fY, fWide - psFire->fX, psFire->fZ);
	default:		return SFloat32Vec3(psFire->fX, psFire->fY, psFire->fZ);
	}
}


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
	psNear = NULL;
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

