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
#include "BaseLib/FileUtil.h"
#include "GroundBlades.h"


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then there are none.
//
//////////////////////////////////////////////////////////////////////////
void CGroundBlades::Init(const char* szDirectory)
{
	CColourPicture	cSheet;
	CFileUtil		cFileUtil;
	CChars			szFileName;
	CChars			szName;
	bool			bRead;
	size			ui;
	int32			i;

	masBlades.Init();
	masPixels.Init();
	mauiFirst.Init();
	for (ui = 0; (szDirectory != NULL) && (ui < NumGroundSlabs()); ui++)
	{
		szName.Init(gasGroundSlabs[ui].szName);
		szName.Append(BLADES_NAME);
		GetPaintedFileName(&szFileName, szDirectory, "Grounds", szName.Text());
		cSheet.Init();
		bRead = cFileUtil.Exists(szFileName.Text()) && cSheet.LoadSized(szFileName.Text(), BLADES_WIDTH, 2 * BLADES_HEIGHT);
		for (i = 0; i < 2; i++)
		{
			if (bRead)
			{
				AddSlab(&cSheet, i == 1);
			}
			else
			{
				AddPart(NULL, 0);
			}
		}
		cSheet.Kill();
		szFileName.Kill();
		szName.Kill();
	}
	*mauiFirst.Add() = (uint32)masBlades.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundBlades::Kill(void)
{
	mauiFirst.Kill();
	masPixels.Kill();
	masBlades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell of its slab that a place on the slab's picture is in, along x or along y.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetSlabCell(int32 x, int32 y, bool bAlongX)
{
	int32	iAcross;
	int32	iDown;
	int32	iCell;

	iAcross = 2 * x + 1 - SLAB_WIDTH;			//All in halves of a pixel, down as if the ground were seen from right over it.
	iDown = 2 * (2 * y + 1);
	iCell = (bAlongX ? (iDown + iAcross) : (iDown - iAcross)) / (2 * GROUND_WIDTH);
	return Lesser(Greater(iCell, 0), SLAB_CELLS - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels are found by their feet: first how many each foot has, and then what they are.  A blade's place is on the slab until its part's added.
//
//////////////////////////////////////////////////////////////////////////
void CGroundBlades::AddSlab(CColourPicture* pcSheet, bool bMirrored)
{
	CArrayTemplate<SGroundBlade>	asSlab;		//One for every pixel of the slab, most of them with nothing in them.
	SGroundBlade*					psBlade;
	SBladePixel*					psPixel;
	uint32							uiRed;		//Of what says where the foot is.
	uint32							uiGreen;
	uint32							uiBlue;
	uint32							uiAlpha;
	size							uiPixels;
	int32							iPass;
	int32							iAcross;
	int32							iUp;
	int32							iX;
	int32							iY;
	int32							x;
	int32							y;
	int32							i;

	asSlab.Init();
	asSlab.AddNum(SLAB_WIDTH * SLAB_HEIGHT);
	memset(asSlab.GetData(), 0, asSlab.NumElements() * sizeof(SGroundBlade));
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (y = 0; y < BLADES_HEIGHT; y++)
		{
			for (x = 0; x < BLADES_WIDTH; x++)
			{
				if ((pcSheet->Get(x, y) == COLOUR_CLEAR) || (pcSheet->Get(x, y + BLADES_HEIGHT) == COLOUR_CLEAR))
				{
					continue;
				}
				Get32BitColour(&uiRed, &uiGreen, &uiBlue, &uiAlpha, pcSheet->Get(x, y + BLADES_HEIGHT));
				iAcross = BLADE_FOOT_MIDDLE - (int32)uiRed;
				iUp = Lesser((int32)uiGreen, BLADE_LONGEST - 1);
				iX = Lesser(Greater(x - BLADES_BESIDE - iAcross, 0), SLAB_WIDTH - 1);
				iY = Lesser(Greater(y - BLADES_ABOVE + iUp, 0), SLAB_HEIGHT - 1);
				iX = bMirrored ? (SLAB_WIDTH - 1 - iX) : iX;
				psBlade = asSlab.Get((size)iY * SLAB_WIDTH + iX);
				if (iPass == 1)
				{
					psPixel = masPixels.Get((size)psBlade->uiFirst + psBlade->uiPixels);
					psPixel->iAcross = (int8)(bMirrored ? -iAcross : iAcross);
					psPixel->uiUp = (uint8)iUp;
					psPixel->sColour = pcSheet->Get(x, y) | COLOUR_OPAQUE;
				}
				psBlade->iX = (int16)iX;
				psBlade->iY = (int16)iY;
				psBlade->uiPixels++;
				psBlade->uiUp = (uint8)Greater((int32)psBlade->uiUp, iUp);
				psBlade->uiLong = (uint8)Lesser(Greater((int32)uiBlue, 1), BLADE_LONGEST);
			}
		}
		if (iPass == 0)
		{
			uiPixels = masPixels.NumElements();
			for (i = 0; i < SLAB_WIDTH * SLAB_HEIGHT; i++)
			{
				asSlab.Get(i)->uiFirst = (uint32)uiPixels;
				uiPixels += asSlab.Get(i)->uiPixels;
				asSlab.Get(i)->uiPixels = 0;
			}
			masPixels.Resize(uiPixels);
		}
	}
	for (i = 0; i < SLAB_PARTS; i++)
	{
		AddPart(&asSlab, i);
	}
	asSlab.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those whose feet are in the part's game cell.  With no pasSlab it's for all of a slab's parts, and they have none.
//
//////////////////////////////////////////////////////////////////////////
void CGroundBlades::AddPart(CArrayTemplate<SGroundBlade>* pasSlab, int32 iPart)
{
	SGroundBlade*	psBlade;
	SGroundBlade	sAdded;
	int32			x;
	int32			y;
	int32			i;

	for (i = 0; i < ((pasSlab == NULL) ? SLAB_PARTS : 1); i++)
	{
		*mauiFirst.Add() = (uint32)masBlades.NumElements();
	}
	x = iPart % SLAB_CELLS;
	y = iPart / SLAB_CELLS;
	for (i = 0; (pasSlab != NULL) && (i < SLAB_WIDTH * SLAB_HEIGHT); i++)
	{
		psBlade = pasSlab->Get(i);
		if ((psBlade->uiPixels != 0) && (GetSlabCell(psBlade->iX, psBlade->iY, true) == x) && (GetSlabCell(psBlade->iX, psBlade->iY, false) == y))
		{
			sAdded = *psBlade;
			sAdded.iX = (int16)(sAdded.iX - (SLAB_CELLS - 1 + x - y) * GROUND_WIDTH / 2);
			sAdded.iY = (int16)(sAdded.iY - (x + y) * GROUND_HEIGHT / 2);
			masBlades.Add(&sAdded);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A part's blades, the farthest first, and one blade's pixels.
//
//////////////////////////////////////////////////////////////////////////
int32 CGroundBlades::NumBlades(size uiPart) { return (uiPart + 1 < mauiFirst.NumElements()) ? (int32)(*mauiFirst.Get(uiPart + 1) - *mauiFirst.Get(uiPart)) : 0; }
SGroundBlade* CGroundBlades::GetBlades(size uiPart) { return masBlades.Get(*mauiFirst.Get(uiPart)); }
const SBladePixel* CGroundBlades::GetPixels(const SGroundBlade* psBlade) { return masPixels.Get(psBlade->uiFirst); }

