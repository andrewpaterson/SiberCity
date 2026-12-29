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
#include "AreaDepths.h"


//////////////////////////////////////////////////////////////////////////
//
// The store outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDepths::Init(CPictureStore* pcStore, int32 iWidth, int32 iHeight)
{
	mpcStore = pcStore;
	miWidth = iWidth;
	miHeight = iHeight;
	macPictures.Init();
	maiDepths.Init();
	maiDepths.AddNum((size)iWidth * iHeight);
	Clear();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDepths::Kill(void)
{
	size	ui;

	maiDepths.Kill();
	for (ui = 0; ui < macPictures.NumElements(); ui++)
	{
		macPictures.Get(ui)->Kill();
	}
	macPictures.Kill();
	mpcStore = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDepths::Clear(void)
{
	memset(maiDepths.GetData(), 0xff, maiDepths.NumElements() * sizeof(int32));
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell's picture over those already there, as it's drawn.  iDepth
// is its northern corner's.  With pcPieces it's only that piece of it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDepths::Add(size uiPicture, int32 iLeft, int32 iTop, int32 iDepth, CDepthPicture* pcPieces, int32 iPiece)
{
	CDepthPicture*	pcPicture;
	uint16*			puiSource;
	uint16*			puiPieces;
	int32*			piDest;
	int32			x;
	int32			y;

	uiPicture = mpcStore->GetShape(uiPicture);
	while (macPictures.NumElements() <= uiPicture)
	{
		macPictures.Add()->Init();
	}
	pcPicture = macPictures.Get(uiPicture);
	if (pcPicture->GetWidth() == 0)
	{
		mpcStore->DrawDepths(pcPicture, uiPicture);
	}
	for (y = Greater(0, -iTop); y < Lesser(pcPicture->GetHeight(), miHeight - iTop); y++)
	{
		puiSource = pcPicture->GetRow(y);
		puiPieces = (pcPieces != NULL) ? pcPieces->GetRow(y) : NULL;
		piDest = maiDepths.GetData() + (size)(iTop + y) * miWidth;
		for (x = Greater(0, -iLeft); x < Lesser(pcPicture->GetWidth(), miWidth - iLeft); x++)
		{
			if ((puiSource[x] != 0) && ((puiPieces == NULL) || (puiPieces[x] == iPiece + 1)))
			{
				piDest[iLeft + x] = iDepth + puiSource[x] - 1;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaDepths::GetWidth(void) const { return miWidth; }
int32 CAreaDepths::GetHeight(void) const { return miHeight; }
int32 CAreaDepths::Get(int32 x, int32 y) { return *maiDepths.Get((size)y * miWidth + x); }
int32* CAreaDepths::GetRow(int32 y) { return maiDepths.GetData() + (size)y * miWidth; }


//////////////////////////////////////////////////////////////////////////
//
// A picture's own, or NULL if it hasn't been added to the area.
//
//////////////////////////////////////////////////////////////////////////
CDepthPicture* CAreaDepths::GetPicture(size uiPicture)
{
	uiPicture = mpcStore->GetShape(uiPicture);
	return ((uiPicture < macPictures.NumElements()) && (macPictures.Get(uiPicture)->GetWidth() != 0)) ? macPictures.Get(uiPicture) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pixel of a picture that was added there is what's seen, and not
// something in front of it.  None of one that wasn't added is.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaDepths::IsSeen(size uiPicture, int32 iLeft, int32 iTop, int32 iDepth, int32 x, int32 y)
{
	CDepthPicture*	pcPicture;
	uint16			uiDepth;

	pcPicture = GetPicture(uiPicture);
	if ((pcPicture == NULL) || (iLeft + x < 0) || (iTop + y < 0) || (iLeft + x >= miWidth) || (iTop + y >= miHeight))
	{
		return false;
	}
	uiDepth = pcPicture->Get(x, y);
	return (uiDepth != 0) && (Get(iLeft + x, iTop + y) == iDepth + uiDepth - 1);
}

