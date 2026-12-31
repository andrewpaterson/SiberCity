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
#include "BlindPainter.h"
#include "WindowGlass.h"


#define SLAT_HEIGHT			3
#define SLAT_CORD			18			//A cord down it every so many columns,
#define SLAT_CORD_FROM		9			//from here.
#define SHEET_CREASE		13			//Rows from one crease in a sheet to the next.
#define BLIND_LIGHT_COLOUR	0xffa850	//What comes through from a room that's lit.
#define BLIND_LIGHT_ALPHA	150
#define BLIND_UNLIT			40			//Of 100 of its cloth's brightness.


//Steel's first, that offices have.
static const uint32	gauiCloths[BLIND_CLOTHS] = {0x98a4a8, 0xb8a888, 0x7c8a6c, 0x8c5a50, 0x64788c};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetClothShade(bool bSheet, int32 x, int32 y)
{
	if (bSheet)
	{
		return (y % SHEET_CREASE == 0) ? 90 : 100;
	}
	if (x % SLAT_CORD == SLAT_CORD_FROM)
	{
		return 72;
	}
	return (y % SLAT_HEIGHT == 0) ? 104 : ((y % SLAT_HEIGHT == SLAT_HEIGHT - 1) ? 66 : 92);
}


//////////////////////////////////////////////////////////////////////////
//
// All of a storey, which nothing's seen through.  iLight, of 100, is how bright it is behind it.
//
//////////////////////////////////////////////////////////////////////////
void PaintBlind(ARGB32* pasDest, int32 iBlind, int32 iLight)
{
	ARGB32	sCloth;
	int32	x;
	int32	y;

	sCloth = ScaleColour(GetColour(gauiCloths[iBlind % BLIND_CLOTHS]), BLIND_UNLIT * 100 + (100 - BLIND_UNLIT) * iLight, 100 * 100);
	sCloth = MixColour(SetAlpha(GetColour(BLIND_LIGHT_COLOUR), BLIND_LIGHT_ALPHA * iLight / 100), sCloth);
	for (y = 0; y < GLASS_HEIGHT; y++)
	{
		for (x = 0; x < GLASS_WIDTH; x++)
		{
			pasDest[y * GLASS_WIDTH + x] = ScaleColour(sCloth, GetClothShade(iBlind >= BLIND_CLOTHS, x, y), 104);
		}
	}
}

