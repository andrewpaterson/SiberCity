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
#include "BuildingBuilder.h"
#include "FineKind.h"
#include "GroundSlabs.h"


#define SLAB_CHANCE		900		//What GetChance is asked for a slab.
#define MIRROR_CHANCE	901


const SGroundSlab	gasGroundSlabs[] =
{
	{FK_Asphalt,	"asphalt slab",			44},
	{FK_Asphalt,	"worn asphalt slab",	15},
	{FK_Asphalt,	"crazed asphalt slab",	14},
	{FK_Asphalt,	"patched asphalt slab",	13},
	{FK_Asphalt,	"sunken asphalt slab",	8},
	{FK_Asphalt,	"puddled asphalt slab",	4},
	{FK_Asphalt,	"wet asphalt slab",		1},	//The last two would be known again if there were many.
	{FK_Asphalt,	"mended asphalt slab",	1},
	{FK_Concrete,	"yard slab",			68},
	{FK_Concrete,	"stained yard slab",	32},

	{FK_Cobble,		"cobble slab",			86},
	{FK_Cobble,		"wet cobble slab",		14},
	{FK_Earth,		"waste ground slab",	60},
	{FK_Earth,		"rubble ground slab",	40},

	{FK_Grass,		"grass slab",			70},	//Made by scripts/propmodels/grass.py.
	{FK_Grass,		"flowered grass slab",	30},
	{FK_PatchyGrass,	"patchy grass slab",	55},
	{FK_PatchyGrass,	"worn patchy grass slab",	45},
	{FK_DryGrass,	"dry grass slab",		55},
	{FK_DryGrass,	"worn dry grass slab",	45},

	{FK_Water,		"water slab",			80},	//Made by scripts/propmodels/water.py.
	{FK_Water,		"lit water slab",		6},
	{FK_Water,		"lamplit water slab",	5},
	{FK_Water,		"neon water slab",		5},
	{FK_Water,		"oily water slab",		4},

	//Roofs'.
	{FK_RoofingFelt,	"roofing felt slab",			80},
	{FK_RoofingFelt,	"patched roofing felt slab",	20},
	{FK_RoofGravel,		"roof gravel slab",				72},
	{FK_RoofGravel,		"walked roof gravel slab",		28},
	{FK_CorrugatedSteel,	"steel roof slab",			100},
	{FK_CapsuleShell,	"plain shell roof slab",		80},
	{FK_CapsuleShell,	"shell roof slab",				20},
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size NumGroundSlabs(void)
{
	return sizeof(gasGroundSlabs) / sizeof(SGroundSlab);
}


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then there are none.
//
//////////////////////////////////////////////////////////////////////////
void CGroundSlabs::Init(const char* szDirectory)
{
	size	ui;

	masParts.Init();
	for (ui = 0; (szDirectory != NULL) && (ui < NumGroundSlabs()); ui++)
	{
		if (!Load(szDirectory, gasGroundSlabs[ui].szName))
		{
			masParts.Kill();
			masParts.Init();
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CGroundSlabs::Kill(void)
{
	masParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A slab's picture is its diamond, with what's laid next to it in the
// corners.  A part is cut out with its own corners, as a tile is.  After a
// slab's parts are the same with the slab mirrored, east for south.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundSlabs::Load(const char* szDirectory, const char* szName)
{
	CFileUtil		cFileUtil;
	CColourPicture	cPainted;
	CChars			szFileName;
	SSlabPart*		psPart;
	bool			bResult;
	bool			bMirrored;
	int32			iPart;
	int32			x;
	int32			y;
	int32			iLeft;
	int32			iTop;
	int32			i;

	GetPaintedFileName(&szFileName, szDirectory, "Grounds", szName);
	cPainted.Init();
	bResult = cFileUtil.Exists(szFileName.Text()) && cPainted.Load(szFileName.Text()) && (cPainted.GetWidth() == SLAB_WIDTH) && (cPainted.GetHeight() == SLAB_HEIGHT);
	for (iPart = 0; bResult && (iPart < 2 * SLAB_PARTS); iPart++)
	{
		bMirrored = iPart >= SLAB_PARTS;
		x = iPart % SLAB_CELLS;
		y = (iPart % SLAB_PARTS) / SLAB_CELLS;
		iLeft = (SLAB_CELLS - 1 + x - y) * GROUND_WIDTH / 2;
		iTop = (x + y) * GROUND_HEIGHT / 2;
		psPart = masParts.Add();
		for (i = 0; i < GROUND_WIDTH * GROUND_HEIGHT; i++)
		{
			psPart->asPixels[i] = cPainted.Get(bMirrored ? (SLAB_WIDTH - 1 - iLeft - i % GROUND_WIDTH) : (iLeft + i % GROUND_WIDTH), iTop + i / GROUND_WIDTH) | COLOUR_BLACK;
		}
	}
	cPainted.Kill();
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CGroundSlabs::HasSlabs(uint16 uiKind)
{
	size	ui;

	for (ui = 0; (masParts.NumElements() != 0) && (ui < NumGroundSlabs()); ui++)
	{
		if (gasGroundSlabs[ui].uiKind == uiKind)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's laid on buildings too, and not only on the ground.
//
//////////////////////////////////////////////////////////////////////////
bool CGroundSlabs::IsRoof(uint16 uiKind)
{
	return (uiKind == FK_RoofingFelt) || (uiKind == FK_RoofGravel) || (uiKind == FK_CorrugatedSteel) || (uiKind == FK_CapsuleShell);
}


//////////////////////////////////////////////////////////////////////////
//
// The part a game cell shows, or SLAB_NONE.  x and y aren't below 0.
//
//////////////////////////////////////////////////////////////////////////
size CGroundSlabs::Find(uint16 uiKind, int32 x, int32 y)
{
	size	ui;
	int32	iChance;
	int32	iPart;

	if (HasSlabs(uiKind))
	{
		iPart = (y % SLAB_CELLS) * SLAB_CELLS + x % SLAB_CELLS;
		iPart += (GetChance(x / SLAB_CELLS, y / SLAB_CELLS, MIRROR_CHANCE) < 50) ? SLAB_PARTS : 0;
		iChance = GetChance(x / SLAB_CELLS, y / SLAB_CELLS, SLAB_CHANCE);
		for (ui = 0; ui < NumGroundSlabs(); ui++)
		{
			if (gasGroundSlabs[ui].uiKind == uiKind)
			{
				iChance -= gasGroundSlabs[ui].iWeight;
				if (iChance < 0)
				{
					return ui * 2 * SLAB_PARTS + (size)iPart;
				}
			}
		}
	}
	return SLAB_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CGroundSlabs::Get(size uiPart) { return masParts.Get(uiPart)->asPixels; }
size CGroundSlabs::NumParts(void) const { return masParts.NumElements(); }

