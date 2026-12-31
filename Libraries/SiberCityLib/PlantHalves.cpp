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
#include <math.h>
#include "CityLayout.h"
#include "PlantHalves.h"


#define HALVES_DARK			110		//Red, green and blue together: a stem's dark side isn't any lighter.
#define HALVES_UNLIKE		60		//Colours this far apart are two stems', or a stem's and a leaf's.
#define HALVES_CUT_DARK		0.15f	//What it costs to part two pixels, if one of them is dark,
#define HALVES_CUT_UNLIKE	0.5f	//if they're unlike, and
#define HALVES_CUT_STEM		3.0f	//if they're one stem's.
#define HALVES_CUT_LOW		0.02f	//How much of that it still costs at the foot.
#define HALVES_HIGHER		1.5f
#define HALVES_ASIDE		0.0005f	//For each pixel that the line's from the middle, and
#define HALVES_FOOT_ASIDE	0.2f	//more at the foot,
#define HALVES_FOOT			6.0f	//which is soon nothing farther up.
#define HALVES_STEP			0.01f	//For each pixel that it goes to the side.
#define HALVES_STEPS		4		//The most that it does in a row.
#define HALVES_NEVER		1.0e9f


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantHalves::Init(CColourPicture* pcPicture, int32 iLeft, int32 iTop, int32 iRight, int32 iFoot)
{
	mpcPicture = pcPicture;
	miLeft = iLeft;
	miTop = iTop;
	miWide = iRight - iLeft;
	miHigh = iFoot - iTop;
	maiLine.Init();
	FindLine();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantHalves::Kill(void) { maiLine.Kill(); }
bool CPlantHalves::IsRight(int32 x, int32 y) { return x - miLeft >= *maiLine.Get((size)(y - miTop)); }
ARGB32 CPlantHalves::Get(int32 x, int32 y) { return ((x >= 0) && (x < miWide)) ? mpcPicture->Get(miLeft + x, miTop + y) : COLOUR_CLEAR; }


//////////////////////////////////////////////////////////////////////////
//
// What it costs to have the line between two pixels that are next to each other.
//
//////////////////////////////////////////////////////////////////////////
float32 CPlantHalves::GetCut(ARGB32 sColour, ARGB32 sOther)
{
	if ((sColour == COLOUR_CLEAR) || (sOther == COLOUR_CLEAR))
	{
		return 0.0f;
	}
	if ((GetLightness(sColour) <= HALVES_DARK) || (GetLightness(sOther) <= HALVES_DARK))
	{
		return HALVES_CUT_DARK;
	}
	return (GetUnlikeness(sColour, sOther) > HALVES_UNLIKE) ? HALVES_CUT_UNLIKE : HALVES_CUT_STEM;
}


//////////////////////////////////////////////////////////////////////////
//
// What it costs for the line to go from one column in the row above to another in this one: a cut for every two pixels that touch, if only at a corner, and
// are then in different halves.  A stem that slants touches itself at nothing but corners.
//
//////////////////////////////////////////////////////////////////////////
float32 CPlantHalves::GetStep(int32 iAbove, int32 x, int32 y)
{
	float32	fCost;
	int32	iUpper;
	int32	iLower;

	fCost = 0.0f;
	for (iUpper = Lesser(x, iAbove) - 1; iUpper <= Greater(x, iAbove); iUpper++)
	{
		for (iLower = iUpper - 1; iLower <= iUpper + 1; iLower++)
		{
			fCost += ((iUpper >= iAbove) != (iLower >= x)) ? GetCut(Get(iUpper, y - 1), Get(iLower, y)) : 0.0f;
		}
	}
	return fCost;
}


//////////////////////////////////////////////////////////////////////////
//
// Of what's painted in its lowest row.
//
//////////////////////////////////////////////////////////////////////////
float32 CPlantHalves::GetMiddle(void)
{
	int32	iFirst;
	int32	iLast;
	int32	x;

	iFirst = miWide;
	iLast = 0;
	for (x = 0; x < miWide; x++)
	{
		if (Get(x, miHigh - 1) != COLOUR_CLEAR)
		{
			iFirst = Lesser(iFirst, x);
			iLast = x + 1;
		}
	}
	return (float32)(iFirst + iLast) / 2.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// The cheapest line from the top row to the lowest: the cheapest way to get to each column is found a row at a time, and then the best is followed back up.
// It stays in the middle half of the plant.
//
//////////////////////////////////////////////////////////////////////////
void CPlantHalves::FindLine(void)
{
	CArrayTemplate<float32>	afCosts;	//The cheapest way to each column of the row above, and
	CArrayTemplate<float32>	afNext;		//of this one.
	CArrayTemplate<int32>	aiFrom;		//The column above that it comes from, for every row.
	float32					fMiddle;
	float32					fHigher;	//How much a cut costs in this row.
	float32					fAside;
	float32					fCost;
	float32					fOwn;
	int32					iFirst;
	int32					iLast;
	int32					iAbove;
	int32					i;
	int32					x;
	int32					y;

	fMiddle = GetMiddle();
	iFirst = miWide / 4;
	iLast = miWide * 3 / 4;
	afCosts.Init();
	afCosts.Resize((size)miWide + 1);
	afNext.Init();
	afNext.Resize((size)miWide + 1);
	aiFrom.Init();
	aiFrom.Resize((size)(miWide + 1) * miHigh);
	for (y = 0; y < miHigh; y++)
	{
		fHigher = powf(1.0f - (float32)y / (float32)miHigh, HALVES_HIGHER) + HALVES_CUT_LOW;
		fAside = HALVES_ASIDE + HALVES_FOOT_ASIDE * powf((float32)y / (float32)miHigh, HALVES_FOOT);
		for (x = iFirst; x <= iLast; x++)
		{
			fOwn = GetCut(Get(x - 1, y), Get(x, y)) * fHigher + fAside * fabsf((float32)x - fMiddle);
			*afNext.Get(x) = (y == 0) ? fOwn : HALVES_NEVER;
			*aiFrom.Get((size)y * (miWide + 1) + x) = x;
			for (iAbove = Greater(iFirst, x - HALVES_STEPS); (y > 0) && (iAbove <= Lesser(iLast, x + HALVES_STEPS)); iAbove++)
			{
				fCost = *afCosts.Get(iAbove) + fOwn + HALVES_STEP * fabsf((float32)(x - iAbove)) + GetStep(iAbove, x, y) * fHigher;
				if (fCost < *afNext.Get(x))
				{
					*afNext.Get(x) = fCost;
					*aiFrom.Get((size)y * (miWide + 1) + x) = iAbove;
				}
			}
		}
		for (x = iFirst; x <= iLast; x++)
		{
			*afCosts.Get(x) = *afNext.Get(x);
		}
	}

	x = iFirst;
	for (i = iFirst; i <= iLast; i++)
	{
		x = (*afCosts.Get(i) < *afCosts.Get(x)) ? i : x;
	}
	maiLine.Resize((size)miHigh);
	for (y = miHigh - 1; y >= 0; y--)
	{
		*maiLine.Get(y) = x;
		x = *aiFrom.Get((size)y * (miWide + 1) + x);
	}
	aiFrom.Kill();
	afNext.Kill();
	afCosts.Kill();
}

