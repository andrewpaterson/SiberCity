/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "WallSheets.h"


#define BAND_RAIL_TOP		30		//The rows of a cell that are over its glass,
#define BAND_GLASS_TOP		36		//and its glass,
#define BAND_GLASS_END		54		//and what's under it.
#define BAND_RAIL_ROWS		6
#define BAND_UPRIGHT		5		//How wide what's between two cells' windows is,
#define BAND_PAIR_LEFT		15		//and where what's between the two of a pair is.
#define BAND_PAIR_RIGHT		25
#define BAND_TILE			5		//How wide a tile of it is, with its joint, and how high one beside the glass.
#define BAND_TILE_HIGH		6


//////////////////////////////////////////////////////////////////////////
//
// How light a pixel of the frame is to its wall, before what it's made of: light from above is on its upper edges, and there's shadow
// next to the glass.  What's between two windows is the same from its left as from its right, as a band's end is the other way round.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetBandShade(int32 x, int32 y, bool bPair)
{
	const float64	afOver[BAND_RAIL_ROWS] = {1.5, 1.28, 1.24, 1.2, 1.12, .4};
	const float64	afUnder[BAND_RAIL_ROWS] = {1.62, 1.36, 1.26, 1.2, 1.06, .5};
	int32			iLeft;
	int32			iRight;
	int32			iIn;

	if (y < BAND_GLASS_TOP)
	{
		return afOver[y - BAND_RAIL_TOP];
	}
	if (y >= BAND_GLASS_END)
	{
		return afUnder[y - BAND_GLASS_END];
	}
	iLeft = WALL_CELL_WIDE - BAND_UPRIGHT;
	iRight = WALL_CELL_WIDE;
	if (bPair && (x < BAND_PAIR_RIGHT))
	{
		iLeft = (x < BAND_UPRIGHT) ? 0 : BAND_PAIR_LEFT;
		iRight = (x < BAND_UPRIGHT) ? BAND_UPRIGHT : BAND_PAIR_RIGHT;
	}
	iIn = Lesser(x - iLeft, iRight - 1 - x);
	return (iIn == 0) ? .45 : ((iIn == 1) ? 1.3 : 1.18);
}


//////////////////////////////////////////////////////////////////////////
//
// And what it's made of.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetBandGrain(int32 x, int32 y, EWallBand eBand)
{
	bool	bRail;
	int32	iDown;

	bRail = (y < BAND_GLASS_TOP) || (y >= BAND_GLASS_END);
	iDown = (y < BAND_GLASS_TOP) ? (y - BAND_RAIL_TOP) : (y - BAND_GLASS_END);
	switch (eBand)
	{
	case BF_Slab:
		if (bRail && (x == WALL_CELL_WIDE / 2))
		{
			return .62;
		}
		if (bRail && (iDown == 3) && ((x == 8) || (x == 31)))
		{
			return .55;
		}
		break;
	case BF_Tile:
		if (bRail ? (x % BAND_TILE == BAND_TILE - 1) : ((y - BAND_GLASS_TOP) % BAND_TILE_HIGH == BAND_TILE_HIGH - 1))
		{
			return .66;
		}
		if (bRail && (x % BAND_TILE == 0) && (iDown == 1))
		{
			return 1.3;		//Its glaze shines.
		}
		return bRail ? (1 + .05 * (x / BAND_TILE * 5 % 3 - 1)) : 1;
	default:
		break;
	}
	return ((x * 7 + y * 13) % 23 == 0) ? .9 : 1;		//Its pores.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBandGlass(int32 x, int32 y, bool bPair)
{
	if ((y < BAND_GLASS_TOP) || (y >= BAND_GLASS_END) || (x >= WALL_CELL_WIDE - BAND_UPRIGHT))
	{
		return false;
	}
	return !bPair || ((x >= BAND_UPRIGHT) && ((x < BAND_PAIR_LEFT) || (x >= BAND_PAIR_RIGHT)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawWallBand(CSheet* pcSheet, int32 iCell, EWallBand eBand, bool bPair, const SFloat64Vec3& sWall)
{
	float64	f;
	int32	xCell;
	int32	yCell;
	int32	x;
	int32	y;

	FindWallCell(&xCell, &yCell, iCell);
	for (y = BAND_RAIL_TOP; y < BAND_GLASS_END + BAND_RAIL_ROWS; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			if (!IsBandGlass(x, y, bPair))
			{
				f = GetBandShade(x, y, bPair) * GetBandGrain(x, y, eBand);
				pcSheet->SetPaint(xCell + x, yCell + y, Truncate(sWall.x * f, sWall.y * f, sWall.z * f));
			}
		}
	}
}
