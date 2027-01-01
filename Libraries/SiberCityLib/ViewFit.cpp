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
#include "CityNumbers.h"
#include "Guide.h"
#include "ViewFit.h"


#define VIEW_FIT_WIDTHS		8	//An area's width is a multiple of it.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetAreaFit(SInt32Vec2 sSpace, SInt32Vec2 sLeast, SInt32Vec2* psArea, int32* piTimes)
{
	int32	iTimes;

	iTimes = Greater(1, Lesser(sSpace.x / sLeast.x, sSpace.y / sLeast.y));
	psArea->Init(Greater(1, (sSpace.x + iTimes - 1) / iTimes), Greater(1, (sSpace.y + iTimes - 1) / iTimes));
	psArea->x = (psArea->x + VIEW_FIT_WIDTHS - 1) / VIEW_FIT_WIDTHS * VIEW_FIT_WIDTHS;
	*piTimes = iTimes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetMapScroll(int32 iMark, int32 iMap, int32 iShown)
{
	if (iShown >= iMap)
	{
		return -((iShown - iMap) / 2);
	}
	return Greater(0, Lesser(iMark - iShown / 2, iMap - iShown));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 KeepMapScroll(int32 iScroll, int32 iMark, int32 iMap, int32 iShown)
{
	if (iShown >= iMap)
	{
		return GetMapScroll(iMark, iMap, iShown);
	}
	iScroll = Greater(iMark - iShown + 1, Lesser(iScroll, iMark));
	return Greater(0, Lesser(iScroll, iMap - iShown));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 StayMapScroll(int32 iScroll, int32 iMark, int32 iMap, int32 iShown)
{
	return ((iMark >= iScroll) && (iMark < iScroll + iShown)) ? KeepMapScroll(iScroll, iMark, iMap, iShown) : GetMapScroll(iMark, iMap, iShown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 PullMapScroll(int32 iScroll, int32 iMap, int32 iShown)
{
	return (iShown >= iMap) ? GetMapScroll(0, iMap, iShown) : Greater(0, Lesser(iScroll, iMap - iShown));
}


//////////////////////////////////////////////////////////////////////////
//
// Such a step is a cell's whole width across the screen, or its height down it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetAreaReach(SInt32Vec2 sArea) { return SInt32Vec2(sArea.x / (CELL_HALF_WIDTH * 4), sArea.y / (CELL_HALF_HEIGHT * 4)); }

