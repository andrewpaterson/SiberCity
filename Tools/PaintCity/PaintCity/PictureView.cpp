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
#include "PictureView.h"
#include "SiberCityLib/CityNumbers.h"
#include "Sheet.h"


#define ZOOM_GAP	3			//Between two of them, before they're enlarged.


//A picture and the piece of it that's wanted.
struct SZoomed
{
	CSheet	cSheet;
	int		x;
	int		y;
	int		iWide;
	int		iHigh;
};


static const SPaint	gsZoomGround = {16, 24, 28};


//////////////////////////////////////////////////////////////////////////
//
// "Pictures/Props/Bed.png,0,64,32,32", or only the file for all of it.
//
//////////////////////////////////////////////////////////////////////////
static bool LoadZoomed(SZoomed* psDest, char* szAsked)
{
	char*	szPiece;

	szPiece = strchr(szAsked, ',');
	if (szPiece != NULL)
	{
		if (sscanf(szPiece, ",%d,%d,%d,%d", &psDest->x, &psDest->y, &psDest->iWide, &psDest->iHigh) != 4)
		{
			printf("%s: it's a file, or file,x,y,wide,high for a piece of it\n", szAsked);
			return false;
		}
		*szPiece = 0;
	}
	if (!psDest->cSheet.LoadWhole(szAsked))
	{
		return false;
	}
	if (szPiece == NULL)
	{
		psDest->x = 0;
		psDest->y = 0;
		psDest->iWide = psDest->cSheet.GetWidth();
		psDest->iHigh = psDest->cSheet.GetHeight();
	}
	psDest->iWide = Lesser(psDest->iWide, psDest->cSheet.GetWidth() - psDest->x);
	psDest->iHigh = Lesser(psDest->iHigh, psDest->cSheet.GetHeight() - psDest->y);
	if ((psDest->x < 0) || (psDest->y < 0) || (psDest->iWide < 1) || (psDest->iHigh < 1))
	{
		printf("%s: that piece isn't in it, it's %d by %d\n", szAsked, (int)psDest->cSheet.GetWidth(), (int)psDest->cSheet.GetHeight());
		psDest->cSheet.Kill();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What's clear is as the ground.
//
//////////////////////////////////////////////////////////////////////////
static void DrawZoomed(CSheet* pcDest, SZoomed* psZoomed, int32 iLeft, int32 iScale)
{
	int32	x;
	int32	y;

	for (y = 0; y < psZoomed->iHigh; y++)
	{
		for (x = 0; x < psZoomed->iWide; x++)
		{
			if (!psZoomed->cSheet.IsClear(psZoomed->x + x, psZoomed->y + y))
			{
				pcDest->FillSquare((iLeft + x) * iScale, y * iScale, iScale, iScale, psZoomed->cSheet.GetPaint(psZoomed->x + x, psZoomed->y + y));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveZoomed(SZoomed* asZoomed, int32 iZoomed, int32 iScale, const char* szTo)
{
	CSheet	cSheet;
	int32	iWide;
	int32	iHigh;
	int32	i;
	bool	bResult;

	iWide = 0;
	iHigh = 0;
	for (i = 0; i < iZoomed; i++)
	{
		iWide += asZoomed[i].iWide + ZOOM_GAP;
		iHigh = Greater(iHigh, asZoomed[i].iHigh);
	}
	cSheet.Init(iWide * iScale, iHigh * iScale);
	cSheet.FillSquare(0, 0, cSheet.GetWidth(), cSheet.GetHeight(), gsZoomGround);
	iWide = 0;
	for (i = 0; i < iZoomed; i++)
	{
		DrawZoomed(&cSheet, &asZoomed[i], iWide, iScale);
		iWide += asZoomed[i].iWide + ZOOM_GAP;
	}
	bResult = cSheet.SaveChanged(szTo);
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ZoomPictures(int iArguments, char** aszArguments)
{
	SZoomed*	asZoomed;
	int32		iScale;
	int32		iZoomed;
	int32		i;
	bool		bResult;

	iScale = atoi(aszArguments[1]);
	if (iScale < 1)
	{
		printf("%s: how much they're enlarged comes after the picture that's made\n", aszArguments[1]);
		return false;
	}
	asZoomed = new SZoomed[iArguments];
	iZoomed = 0;
	bResult = true;
	for (i = 2; bResult && (i < iArguments); i++)
	{
		bResult = LoadZoomed(&asZoomed[iZoomed], aszArguments[i]);
		iZoomed += bResult ? 1 : 0;
	}
	bResult = bResult && SaveZoomed(asZoomed, iZoomed, iScale, aszArguments[0]);
	for (i = 0; i < iZoomed; i++)
	{
		asZoomed[i].cSheet.Kill();
	}
	delete[] asZoomed;
	return bResult;
}

