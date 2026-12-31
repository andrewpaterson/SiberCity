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
#include "CityNumbers.h"
#include "CityThreads.h"
#include "AreaEnlarger.h"


#define AREA_ENLARGER_ROWS	16		//Of the area, that a thread takes at a time.


//////////////////////////////////////////////////////////////////////////
//
// Both are rows of pixels with nothing between them.
//
//////////////////////////////////////////////////////////////////////////
void CAreaEnlarger::Init(const uint32* puiSource, SInt32Vec2 sSource, uint32* puiDest, SInt32Vec2 sDest)
{
	mpuiSource = puiSource;
	msSource = sSource;
	mpuiDest = puiDest;
	miDestWidth = sDest.x;
	miTimes = 1;
	msCorner.Init(0, 0);
	mcPart.Init(0, 0, sDest.x, sDest.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawEnlargedRows(void* pvEnlarger, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CAreaEnlarger*)pvEnlarger)->DrawRow((int32)ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The area iTimes as large with its top left corner at sCorner, but only
// what's in pcClip of it.  No two rows of it are drawn on the same pixels, so
// the threads share them out; pcThreads can be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaEnlarger::Draw(SInt32Vec2 sCorner, int32 iTimes, CInt32Rect* pcClip, CCityThreads* pcThreads)
{
	CInt32Rect	cArea;
	CInt32Rect	cDest;
	int32		iFirst;
	int32		iPast;

	msCorner = sCorner;
	miTimes = iTimes;
	cDest = mcPart;
	cArea.Init(sCorner.x, sCorner.y, sCorner.x + msSource.x * iTimes, sCorner.y + msSource.y * iTimes);
	mcPart.ClipTo(pcClip);
	mcPart.ClipTo(&cArea);
	if ((mcPart.GetWidth() > 0) && (mcPart.GetHeight() > 0))
	{
		iFirst = (mcPart.GetTop() - sCorner.y) / iTimes;
		iPast = (mcPart.GetBottom() - 1 - sCorner.y) / iTimes + 1;
		ShareAmong((iPast - iFirst > AREA_ENLARGER_ROWS) ? pcThreads : NULL, DrawEnlargedRows, this, (size)iPast, AREA_ENLARGER_ROWS);
	}
	mcPart = cDest;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the area's rows, everywhere that it's drawn.
//
//////////////////////////////////////////////////////////////////////////
void CAreaEnlarger::DrawRow(int32 iRow)
{
	uint32*	puiFirst;
	int32	iTop;
	int32	iBottom;
	int32	y;

	iTop = Greater(msCorner.y + iRow * miTimes, mcPart.GetTop());
	iBottom = Lesser(msCorner.y + (iRow + 1) * miTimes, mcPart.GetBottom());
	if (iTop >= iBottom)
	{
		return;
	}
	puiFirst = &mpuiDest[(size)iTop * miDestWidth + mcPart.GetLeft()];
	EnlargeRow(&mpuiSource[(size)iRow * msSource.x], puiFirst);
	for (y = iTop + 1; y < iBottom; y++)
	{
		memcpy(&mpuiDest[(size)y * miDestWidth + mcPart.GetLeft()], puiFirst, (size)mcPart.GetWidth() * sizeof(uint32));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever of the area's pixels the part begins at may be cut by its left edge, and the last by its right.
//
//////////////////////////////////////////////////////////////////////////
void CAreaEnlarger::EnlargeRow(const uint32* puiFrom, uint32* puiTo)
{
	uint32*	puiEnd;
	uint32	uiPixel;
	int32	iAcross;
	int32	iLeft;		//Of the pixel that's being drawn.
	int32	i;

	puiEnd = puiTo + mcPart.GetWidth();
	iAcross = mcPart.GetLeft() - msCorner.x;
	puiFrom += iAcross / miTimes;
	iLeft = miTimes - iAcross % miTimes;
	while (puiEnd - puiTo >= miTimes)
	{
		uiPixel = *puiFrom++;
		for (i = 0; i < iLeft; i++)
		{
			puiTo[i] = uiPixel;
		}
		puiTo += iLeft;
		iLeft = miTimes;
	}
	while (puiTo < puiEnd)
	{
		uiPixel = *puiFrom++;
		for (i = 0; (i < iLeft) && (puiTo < puiEnd); i++)
		{
			*puiTo++ = uiPixel;
		}
		iLeft = miTimes;
	}
}

