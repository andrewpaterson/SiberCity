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
#include <string.h>
#include "CityLayout.h"
#include "RunPicture.h"


#define DEPTH_BEHIND	(DEPTH_UNITS * 3 / 2)	//What something stands on and leans against is as near as it is, or a little nearer.


//////////////////////////////////////////////////////////////////////////
//
// How near what moves is becomes its pixels' depths, once all that moves is drawn.  What was there is kept in its place: 0 where there was
// nothing, as -1 is where nothing moves.
//
//////////////////////////////////////////////////////////////////////////
void SAreaRows::Settle(void) const
{
	int32	iDepth;
	size	uiEnd;
	size	ui;

	uiEnd = (size)iEnd * iWidth;
	for (ui = (size)iTop * iWidth; ui < uiEnd; ui++)
	{
		if (piMoved[ui] >= 0)
		{
			iDepth = Greater(0, piDepths[ui]);
			piDepths[ui] = piMoved[ui];
			piMoved[ui] = iDepth;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A colour as an area has it in memory: red, green, blue, or the other way round.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetOrderedColour(ARGB32 sColour, bool bBlueFirst)
{
	return bBlueFirst ? ((sColour & 0xff00ff00) | ((sColour >> 16) & 0xff) | ((sColour & 0xff) << 16)) : sColour;
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing in it.
//
//////////////////////////////////////////////////////////////////////////
void CRunPicture::Init(void)
{
	masRuns.Init();
	mauiRows.Init();
	mauiColours.Init();
	mauiDepths.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// pcDepths may be NULL.  With pcPieces it's only that piece of the picture.
//
//////////////////////////////////////////////////////////////////////////
void CRunPicture::Init(CColourPicture* pcColours, CDepthPicture* pcDepths, CDepthPicture* pcPieces, int32 iPiece, bool bBlueFirst)
{
	uint32	uiRuns;
	size	ui;
	int32	y;

	Init();
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		uiRuns = (uint32)masRuns.NumElements();
		mauiRows.Add(&uiRuns);
		AddRuns(pcColours, pcDepths, pcPieces, iPiece, y);
	}
	uiRuns = (uint32)masRuns.NumElements();
	mauiRows.Add(&uiRuns);
	for (ui = 0; ui < mauiColours.NumElements(); ui++)
	{
		*mauiColours.Get(ui) = GetOrderedColour(*mauiColours.Get(ui), bBlueFirst);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRunPicture::Kill(void)
{
	mauiDepths.Kill();
	mauiColours.Kill();
	mauiRows.Kill();
	masRuns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In place of what it had: all of a picture that's as big as that and has depths, as another is made in every frame.  Whatever its colours have where
// they're opaque is made so.
//
//////////////////////////////////////////////////////////////////////////
void CRunPicture::Remake(const ARGB32* psColours, const uint16* puiDepths, int32 iWidth, int32 iHeight, bool bBlueFirst)
{
	SPixelRun*	psRun;
	uint32*		puiTo;
	uint16*		puiDepthsTo;
	uint32		uiRuns;
	uint32		uiPixels;
	int32		x;
	int32		y;

	masRuns.ReInit();
	mauiRows.ReInit();
	mauiColours.Resize((size)iWidth * iHeight);
	mauiDepths.Resize((size)iWidth * iHeight);
	puiTo = mauiColours.GetData();
	puiDepthsTo = mauiDepths.GetData();
	uiPixels = 0;
	for (y = 0; y < iHeight; y++)
	{
		uiRuns = (uint32)masRuns.NumElements();
		mauiRows.Add(&uiRuns);
		x = 0;
		while (x < iWidth)
		{
			if (psColours[x] == COLOUR_CLEAR)
			{
				x++;
				continue;
			}
			psRun = masRuns.Add();
			psRun->iX = (int16)x;
			psRun->iY = (int16)y;
			psRun->bDepths = true;
			psRun->uiFirst = uiPixels;
			for (; (x < iWidth) && (psColours[x] != COLOUR_CLEAR); x++)
			{
				puiTo[uiPixels] = GetOrderedColour(psColours[x], bBlueFirst) | COLOUR_OPAQUE;
				puiDepthsTo[uiPixels] = (uint16)(puiDepths[x] - 1);
				uiPixels++;
			}
			psRun->uiPixels = (uint16)(uiPixels - psRun->uiFirst);
		}
		psColours += iWidth;
		puiDepths += iWidth;
	}
	uiRuns = (uint32)masRuns.NumElements();
	mauiRows.Add(&uiRuns);
	mauiColours.Resize(uiPixels);
	mauiDepths.Resize(uiPixels);
}


//////////////////////////////////////////////////////////////////////////
//
// Those of one row.
//
//////////////////////////////////////////////////////////////////////////
void CRunPicture::AddRuns(CColourPicture* pcColours, CDepthPicture* pcDepths, CDepthPicture* pcPieces, int32 iPiece, int32 y)
{
	SPixelRun*	psRun;
	ARGB32		sColour;
	uint16		uiDepth;
	int32		x;

	psRun = NULL;
	for (x = 0; x < pcColours->GetWidth(); x++)
	{
		sColour = pcColours->Get(x, y);
		if ((sColour == COLOUR_CLEAR) || ((pcPieces != NULL) && (pcPieces->Get(x, y) != iPiece + 1)))
		{
			psRun = NULL;
			continue;
		}
		uiDepth = (uint16)((pcDepths != NULL) ? pcDepths->Get(x, y) : 0);
		if ((psRun == NULL) || (psRun->bDepths != (uiDepth != 0)))
		{
			psRun = masRuns.Add();
			psRun->iX = (int16)x;
			psRun->iY = (int16)y;
			psRun->uiPixels = 0;
			psRun->bDepths = uiDepth != 0;
			psRun->uiFirst = (uint32)mauiColours.NumElements();
		}
		psRun->uiPixels++;
		uiDepth = (uint16)((uiDepth != 0) ? uiDepth - 1 : 0);
		mauiColours.Add(&sColour);
		mauiDepths.Add(&uiDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CRunPicture::GetHeight(void) const { return (int32)mauiRows.NumElements() - 1; }
bool CRunPicture::IsEmpty(void) const { return masRuns.IsEmpty(); }
size CRunPicture::NumLooks(void) const { return IsEmpty() ? 1 : mauiColours.NumElements() / mauiDepths.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// Which of its colours a pixel's is, or as many as there are if it's clear.
//
//////////////////////////////////////////////////////////////////////////
size CRunPicture::FindPixel(int32 x, int32 y)
{
	SPixelRun*	psRun;
	uint32		ui;

	for (ui = *mauiRows.Get((size)y); ui < *mauiRows.Get((size)y + 1); ui++)
	{
		psRun = masRuns.Get(ui);
		if ((x >= psRun->iX) && (x < psRun->iX + psRun->uiPixels))
		{
			return (size)psRun->uiFirst + (x - psRun->iX);
		}
	}
	return mauiDepths.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The looks that come after how it is: the first of psChanging's frames is the second look.
//
//////////////////////////////////////////////////////////////////////////
void CRunPicture::AddFrames(SChangingPicture* psChanging, bool bBlueFirst)
{
	SChangingPixel*	psPixel;
	size			uiPixels;
	size			uiAt;
	size			ui;
	int32			i;

	uiPixels = mauiDepths.NumElements();
	mauiColours.Resize(uiPixels * (size)(psChanging->iFrames + 1));
	for (i = 1; i <= psChanging->iFrames; i++)
	{
		memcpy(mauiColours.GetData() + (size)i * uiPixels, mauiColours.GetData(), uiPixels * sizeof(uint32));
	}
	for (ui = 0; ui < psChanging->asPixels.NumElements(); ui++)
	{
		psPixel = psChanging->asPixels.Get(ui);
		uiAt = FindPixel(psPixel->uiX, psPixel->uiY);
		for (i = 1; (uiAt < uiPixels) && (i <= psChanging->iFrames); i++)
		{
			*mauiColours.Get((size)i * uiPixels + uiAt) = GetOrderedColour(*psChanging->asColours.Get((size)(i - 1) * psChanging->asPixels.NumElements() + ui), bBlueFirst);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of its looks over a picture that's as big as it is.
//
//////////////////////////////////////////////////////////////////////////
void CRunPicture::GetColours(CColourPicture* pcDest, size uiLook, bool bBlueFirst)
{
	SPixelRun*	psRun;
	size		uiFirst;
	size		ui;
	int32		i;

	for (ui = 0; ui < masRuns.NumElements(); ui++)
	{
		psRun = masRuns.Get(ui);
		uiFirst = uiLook * mauiDepths.NumElements() + psRun->uiFirst;
		for (i = 0; i < psRun->uiPixels; i++)
		{
			pcDest->Set(psRun->iX + i, psRun->iY, GetOrderedColour(*mauiColours.Get(uiFirst + i), bBlueFirst));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What of it's in those rows, over what's there already.
//
//////////////////////////////////////////////////////////////////////////
void CRunPicture::DrawRows(const SAreaRows* psRows, SInt32Vec2 sPlace, int32 iDepth, size uiLook)
{
	const SPixelRun*	psRun;
	const SPixelRun*	psEnd;
	const uint32*		puiColours;		//Its look's.
	const uint16*		puiDepths;
	int32*				piDepths;
	size				uiAt;		//The first pixel of it, on the area,
	size				uiFirst;	//and in the picture.
	int32				iFrom;
	int32				iTo;
	int32				iLeft;
	int32				i;

	iFrom = Greater(0, psRows->iTop - sPlace.y);
	iTo = Lesser(GetHeight(), psRows->iEnd - sPlace.y);
	if (iFrom >= iTo)
	{
		return;
	}
	puiColours = mauiColours.GetData() + uiLook * mauiDepths.NumElements();
	psEnd = masRuns.GetData() + *mauiRows.Get((size)iTo);
	for (psRun = masRuns.GetData() + *mauiRows.Get((size)iFrom); psRun < psEnd; psRun++)
	{
		iLeft = Greater(0, sPlace.x + psRun->iX);
		i = Lesser(psRows->iWidth, sPlace.x + psRun->iX + psRun->uiPixels) - iLeft;		//How many of them are on the area.
		if (i <= 0)
		{
			continue;
		}
		uiAt = (size)(sPlace.y + psRun->iY) * psRows->iWidth + iLeft;
		uiFirst = (size)psRun->uiFirst + (iLeft - sPlace.x - psRun->iX);
		memcpy(psRows->puiColours + uiAt, puiColours + uiFirst, (size)i * sizeof(uint32));
		if (psRun->bDepths)
		{
			piDepths = psRows->piDepths + uiAt;
			puiDepths = mauiDepths.GetData() + uiFirst;
			for (i--; i >= 0; i--)
			{
				piDepths[i] = iDepth + puiDepths[i];
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same, but only where it isn't behind what's there already by more than DEPTH_BEHIND.
//
//////////////////////////////////////////////////////////////////////////
void CRunPicture::DrawNearer(const SAreaRows* psRows, SInt32Vec2 sPlace, int32 iDepth)
{
	const SPixelRun*	psRun;
	const SPixelRun*	psEnd;
	size				uiAt;
	size				uiFirst;
	int32				iFrom;
	int32				iTo;
	int32				iLeft;
	int32				iNear;
	int32				i;

	iFrom = Greater(0, psRows->iTop - sPlace.y);
	iTo = Lesser(GetHeight(), psRows->iEnd - sPlace.y);
	if (iFrom >= iTo)
	{
		return;
	}
	psEnd = masRuns.GetData() + *mauiRows.Get((size)iTo);
	for (psRun = masRuns.GetData() + *mauiRows.Get((size)iFrom); psRun < psEnd; psRun++)
	{
		iLeft = Greater(0, sPlace.x + psRun->iX);
		i = Lesser(psRows->iWidth, sPlace.x + psRun->iX + psRun->uiPixels) - iLeft;
		uiAt = (size)(sPlace.y + psRun->iY) * psRows->iWidth + iLeft;
		uiFirst = (size)psRun->uiFirst + (iLeft - sPlace.x - psRun->iX);
		for (; i > 0; i--, uiAt++, uiFirst++)
		{
			iNear = iDepth + mauiDepths.GetData()[uiFirst];
			if (iNear + DEPTH_BEHIND >= psRows->piDepths[uiAt])
			{
				psRows->puiColours[uiAt] = mauiColours.GetData()[uiFirst];
				psRows->piDepths[uiAt] = iNear;
			}
		}
	}
}

