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
#include "FlowerBeds.h"


#define BED_FLOWERS_HIGH	1.5f	//How high the flowers are over the earth.


//////////////////////////////////////////////////////////////////////////
//
// pcDepths is the picture's.  sHome is where they are in their game cell.
//
//////////////////////////////////////////////////////////////////////////
void CBedFlowerCutter::Cut(CSwayView* pcDest, SPropPicture* psPicture, CDepthPicture* pcDepths, SInt32Vec2 sHome)
{
	SSwayLayer*	psLayer;

	if (!Begin(psPicture, pcDepths, sHome))
	{
		pcDest->Init(SInt32Vec2(0, 0), SFloat32Vec2(0.0f, 0.0f), BED_FLOWERS_HIGH);
		return;
	}
	pcDest->Init(GetSize(), SFloat32Vec2((float32)msMiddle.x, (float32)msMiddle.y), BED_FLOWERS_HIGH);
	psLayer = AddCard(pcDest, SWH_Flowers, 0);
	psLayer->sMiddle.Init(0.0f, 0.0f, BED_FLOWERS_HIGH);
	SetCorners(psLayer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBedFlowerCutter::IsIn(int32 x, int32 y, int32 iPart) { return mpcPicture->Get(x, y) != COLOUR_CLEAR; }


//////////////////////////////////////////////////////////////////////////
//
// How high the flowers near there are over the earth, of the highest's 1.  They're all that moves by it.
//
//////////////////////////////////////////////////////////////////////////
float32 CBedFlowerCutter::GetHigh(int32 x, int32 y)
{
	float32	fHigh;
	float32	fDown;		//The foot of what's seen there, from the game cell's corner on the screen.
	int32	iFlowers;
	int32	iDown;
	int32	iAside;

	fHigh = 0.0f;
	iFlowers = 0;
	for (iDown = Greater(miTop, y - SWAY_QUAD); iDown < Lesser(miFoot, y + SWAY_QUAD); iDown++)
	{
		for (iAside = Greater(miLeft, x - SWAY_QUAD); iAside < Lesser(miRight, x + SWAY_QUAD); iAside++)
		{
			if (IsIn(iAside, iDown, 0) && (mpcDepths->Get(iAside, iDown) != 0))
			{
				fDown = (float32)(mpcDepths->Get(iAside, iDown) - 1 + miNearer) / DEPTH_UNITS * CELL_HALF_HEIGHT / PATTERN_SIZE;
				fHigh += fmaxf(0.0f, (fDown - (float32)(msCorner.y + iDown - miTop)) / FINE_HEIGHT);
				iFlowers++;
			}
		}
	}
	return (iFlowers > 0) ? fminf(1.0f, fHigh / (float32)iFlowers / BED_FLOWERS_HIGH) : 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBedFlowerCutter::SetCorners(SSwayLayer* psLayer)
{
	SSwayCorner*	psCorner;
	int32			iColumn;	//From the flowers' left and top.
	int32			iRow;
	int32			x;
	int32			y;

	for (y = 0; y <= psLayer->sQuads.y; y++)
	{
		for (x = 0; x <= psLayer->sQuads.x; x++)
		{
			psCorner = psLayer->masCorners.Get((size)y * (psLayer->sQuads.x + 1) + x);
			iColumn = psLayer->sCard.x + x * SWAY_QUAD;
			iRow = psLayer->sCard.y + y * SWAY_QUAD;
			psCorner->fWeight = GetHigh(miLeft + iColumn, miTop + iRow);
			psCorner->fHigh = (float32)(msMiddle.y - iRow) / FINE_HEIGHT;
			psCorner->fAcross = (float32)(iColumn - msMiddle.x) * PATTERN_SIZE / CELL_HALF_WIDTH;
			psCorner->sFromJoint.Init(0.0f, 0.0f, psCorner->fWeight * BED_FLOWERS_HIGH);
		}
	}
}

