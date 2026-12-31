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

	CBlades::Init();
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
// A blade's place is on the slab until its part's added.
//
//////////////////////////////////////////////////////////////////////////
void CGroundBlades::AddSlab(CColourPicture* pcSheet, bool bMirrored)
{
	CArrayTemplate<SGroundBlade>	asSlab;
	int32							i;

	asSlab.Init();
	ReadBlades(&asSlab, pcSheet, 0, SInt32Vec2(SLAB_WIDTH, SLAB_HEIGHT), bMirrored);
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
	SBladeList		sList;
	int32			x;
	int32			y;
	int32			i;

	for (i = 0; i < ((pasSlab == NULL) ? SLAB_PARTS : 1); i++)
	{
		sList.uiFirst = (uint32)masBlades.NumElements();
		sList.uiBlades = 0;
		masLists.Add(&sList);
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
			masLists.Get(masLists.NumElements() - 1)->uiBlades++;
		}
	}
}

