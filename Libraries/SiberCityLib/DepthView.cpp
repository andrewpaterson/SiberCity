/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include <string.h>
#include "CityNumbers.h"
#include "CityUnits.h"
#include "DepthView.h"
#include "TableRows.h"


#define DEPTH_VIEW_DARKEST		40		//Percent, at the far side of a game cell.


//From the farthest to the nearest.
static const uint32	gauiDepthHues[] =
{
	0x3050ff,
	0x20d0ff,
	0x30e050,
	0xffe030,
	0xff3020,
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDepthView::Init(void)
{
	mpcUnder = NULL;
	memset(maauiColours, 0, sizeof(maauiColours));
	miFar = 0;
	miNear = 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDepthView::Kill(void) { mpcUnder = NULL; }


//////////////////////////////////////////////////////////////////////////
//
// One of the hues, or between two of them.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetDepthHue(int32 iHue)
{
	ARGB32	sFar;
	ARGB32	sNear;
	int32	iAt;
	int32	iFirst;
	int32	iPart;

	iAt = iHue * (int32)(NUM_ROWS(gauiDepthHues) - 1);
	iFirst = iAt / DEPTH_VIEW_HUES;
	iPart = iAt % DEPTH_VIEW_HUES;
	sFar = GetColour(gauiDepthHues[iFirst]);
	sNear = GetColour(gauiDepthHues[iFirst + 1]);
	return ScaleColour(sFar, DEPTH_VIEW_HUES - iPart, DEPTH_VIEW_HUES) + (ScaleColour(sNear, iPart, DEPTH_VIEW_HUES) & 0xffffff);
}


//////////////////////////////////////////////////////////////////////////
//
// The hues go from the ground at the area's upper edge to the top of what stands below its lower one, as high as is shown but
// for what's higher than the area.  That ground's as high as its middle's.
//
//////////////////////////////////////////////////////////////////////////
void CDepthView::Find(CCityArea* pcArea, CAreaOver* pcUnder)
{
	ARGB32	sHue;
	int32	iMiddle;
	int32	iAbove;		//Pixels from there to each edge.
	int32	iBelow;
	int32	iHigh;
	int32	i;
	int32	j;

	mpcUnder = pcUnder;
	iMiddle = (pcArea->GetMiddle().x + pcArea->GetMiddle().y) * TRAFFIC_CELL;
	iAbove = pcArea->GetHeight() / 2 - CELL_HALF_HEIGHT - pcArea->GetOffset().y;
	iBelow = pcArea->GetHeight() - iAbove;
	iHigh = Greater(0, Lesser(pcArea->GetLevels() * LEVEL_HEIGHT, pcArea->GetHeight()));
	miFar = iMiddle - iAbove * TRAFFIC_CELL / CELL_HALF_HEIGHT;
	miNear = iMiddle + (iBelow + iHigh) * TRAFFIC_CELL / CELL_HALF_HEIGHT;
	for (i = 0; i < DEPTH_VIEW_HUES; i++)
	{
		sHue = GetDepthHue(i);
		for (j = 0; j < DEPTH_VIEW_STEPS; j++)
		{
			maauiColours[i][j] = GetOrderedColour(ScaleColour(sHue, DEPTH_VIEW_DARKEST + (100 - DEPTH_VIEW_DARKEST) * j / (DEPTH_VIEW_STEPS - 1), 100), pcArea->GetDrawer()->IsBlueFirst());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the area's own order.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDepthView::GetColourAt(int32 iDepth)
{
	int32	iHue;

	if (iDepth < 0)
	{
		return COLOUR_BLACK;
	}
	iHue = (int32)((int64)(iDepth - miFar) * DEPTH_VIEW_HUES / (miNear - miFar));
	return maauiColours[Lesser(Greater(0, iHue), DEPTH_VIEW_HUES - 1)][iDepth % TRAFFIC_CELL * DEPTH_VIEW_STEPS / TRAFFIC_CELL];
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDepthView::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	size	uiEnd;
	size	ui;

	if (mpcUnder != NULL)
	{
		mpcUnder->DrawRows(psRows, pcGlow);
	}
	uiEnd = (size)psRows->iEnd * psRows->iWidth;
	for (ui = (size)psRows->iTop * psRows->iWidth; ui < uiEnd; ui++)
	{
		psRows->puiColours[ui] = GetColourAt(psRows->piDepths[ui]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CDepthView::GetFar(void) const { return miFar; }
int32 CDepthView::GetNear(void) const { return miNear; }

