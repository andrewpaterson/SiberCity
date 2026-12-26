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
#include "StandardLib/Objects.h"
#include "CityLayout.h"
#include "ShownPicture.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShownPicture::Init(void)
{
	mauiShown.Init();
	msSize.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShownPicture::Kill(void)
{
	mauiShown.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// All of the next one is to be shown, as if it had changed everywhere.
//
//////////////////////////////////////////////////////////////////////////
void CShownPicture::Forget(void)
{
	mauiShown.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the parts of the picture, right and bottom exclusive, that every pixel that's changed is in, and at most
// SHOWN_MOST_PARTS of them.  It's what's shown from now on.
//
//////////////////////////////////////////////////////////////////////////
void CShownPicture::FindChanged(Ptr<CImage> pPicture, CArrayTemplate<CInt32Rect>* pacParts)
{
	const uint32*	puiPicture;
	CInt32Rect		cAll;
	int32			iTop;

	puiPicture = (const uint32*)pPicture->GetConstData();
	if (mauiShown.IsEmpty() || (msSize.x != (int32)pPicture->GetWidth()) || (msSize.y != (int32)pPicture->GetHeight()))
	{
		msSize.Init((int32)pPicture->GetWidth(), (int32)pPicture->GetHeight());
		mauiShown.ReInit();
		mauiShown.AddNum((size)msSize.x * msSize.y);
		memcpy(mauiShown.GetData(), puiPicture, (size)msSize.x * msSize.y * sizeof(uint32));
		cAll.Init(0, 0, msSize.x, msSize.y);
		pacParts->Add(&cAll);
		return;
	}
	for (iTop = 0; iTop < msSize.y; iTop += SHOWN_TILE)
	{
		FindInTiles(puiPicture, iTop, Lesser(iTop + SHOWN_TILE, msSize.y), pacParts);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those in one row of tiles: each run of tiles that have changed is a part.
//
//////////////////////////////////////////////////////////////////////////
void CShownPicture::FindInTiles(const uint32* puiPicture, int32 iTop, int32 iBottom, CArrayTemplate<CInt32Rect>* pacParts)
{
	CInt32Rect	cPart;
	size		uiFirst;
	size		uiPixels;
	int32		iFrom;
	int32		x;

	uiFirst = (size)iTop * msSize.x;
	uiPixels = (size)(iBottom - iTop) * msSize.x;
	if (memcmp(&puiPicture[uiFirst], mauiShown.GetData() + uiFirst, uiPixels * sizeof(uint32)) == 0)
	{
		return;
	}
	iFrom = -1;
	for (x = 0; x < msSize.x; x += SHOWN_TILE)
	{
		if (IsTileChanged(puiPicture, x, Lesser(x + SHOWN_TILE, msSize.x), iTop, iBottom))
		{
			iFrom = (iFrom == -1) ? x : iFrom;
		}
		else if (iFrom != -1)
		{
			cPart.Init(iFrom, iTop, x, iBottom);
			AddPart(&cPart, pacParts);
			iFrom = -1;
		}
	}
	if (iFrom != -1)
	{
		cPart.Init(iFrom, iTop, msSize.x, iBottom);
		AddPart(&cPart, pacParts);
	}
	memcpy(mauiShown.GetData() + uiFirst, &puiPicture[uiFirst], uiPixels * sizeof(uint32));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CShownPicture::IsTileChanged(const uint32* puiPicture, int32 iLeft, int32 iRight, int32 iTop, int32 iBottom)
{
	size	uiFirst;
	int32	y;

	for (y = iTop; y < iBottom; y++)
	{
		uiFirst = (size)y * msSize.x + iLeft;
		if (memcmp(&puiPicture[uiFirst], mauiShown.GetData() + uiFirst, (size)(iRight - iLeft) * sizeof(uint32)) != 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPartPixels(CInt32Rect* pcPart) { return pcPart->GetWidth() * pcPart->GetHeight(); }


//////////////////////////////////////////////////////////////////////////
//
// While there are too many, the two that become one are those that show the least that neither of them did.  Any two
// that show nothing more as one always do.
//
//////////////////////////////////////////////////////////////////////////
void CShownPicture::AddPart(CInt32Rect* pcPart, CArrayTemplate<CInt32Rect>* pacParts)
{
	CInt32Rect	cBoth;
	CInt32Rect	cBest;
	size		uiBest;
	size		uiBestOther;
	size		ui;
	size		uiOther;
	int32		iMore;
	int32		iBestMore;

	pacParts->Add(pcPart);
	while (pacParts->NumElements() > 1)
	{
		uiBest = 0;
		uiBestOther = 0;
		iBestMore = 0;
		for (ui = 0; ui < pacParts->NumElements(); ui++)
		{
			for (uiOther = ui + 1; uiOther < pacParts->NumElements(); uiOther++)
			{
				cBoth.Init(pacParts->Get(ui));
				cBoth.GrowToContain(pacParts->Get(uiOther));
				iMore = GetPartPixels(&cBoth) - GetPartPixels(pacParts->Get(ui)) - GetPartPixels(pacParts->Get(uiOther));
				if ((uiBestOther == 0) || (iMore < iBestMore))
				{
					cBest.Init(&cBoth);
					uiBest = ui;
					uiBestOther = uiOther;
					iBestMore = iMore;
				}
			}
		}
		if ((iBestMore > 0) && (pacParts->NumElements() <= SHOWN_MOST_PARTS))
		{
			return;
		}
		pacParts->Get(uiBest)->Init(&cBest);
		pacParts->RemoveAt(uiBestOther);
	}
}

