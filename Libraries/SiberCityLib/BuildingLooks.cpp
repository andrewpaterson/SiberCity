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
#include "BaseLib/IntegerHelper.h"
#include "BuildingLooks.h"


#define TINT_MIDDLE		100		//How bright a wall is that a tint as bright as it leaves so.
#define TINT_PERCENT	68		//Of a dull pixel's colour that's the tint's.
#define TINT_DULL		44		//How far apart a pixel's red, green and blue may be for all of that, and
#define TINT_BRIGHT		84		//how far for none: a lamp or a lit window stays as it is.


const SWallTint	gasWallTints[LOOK_TINTS] =
{
	{"gunmetal",	94,		104,	112},
	{"blue steel",	74,		98,		124},
	{"olive",		98,		104,	70},
	{"charcoal",	62,		68,		78},
	{"dirty cream",	150,	140,	114},
	{"brown grey",	116,	98,		84},
	{"sea green",	70,		108,	102},
	{"dull plum",	104,	84,		106},
};


//////////////////////////////////////////////////////////////////////////
//
// 0 for the first sheet and no tint isn't one of these.
//
//////////////////////////////////////////////////////////////////////////
uint8 MakeLook(int32 iSheet, int32 iTint) { return (uint8)(1 + iSheet * LOOK_TINTS + iTint); }
int32 GetLookSheet(uint8 uiLook) { return (uiLook == LOOK_NONE) ? 0 : (uiLook - 1) / LOOK_TINTS; }


//////////////////////////////////////////////////////////////////////////
//
// -1 if it has none.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLookTint(uint8 uiLook) { return (uiLook == LOOK_NONE) ? -1 : (uiLook - 1) % LOOK_TINTS; }


//////////////////////////////////////////////////////////////////////////
//
// A painted wall's pixel in a building's colour, as light or dark beside the
// rest of the wall as it was.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 TintWall(ARGB32 sColour, uint8 uiLook)
{
	const SWallTint*	psTint;
	int32				aiWas[3];
	int32				aiTint[3];
	int32				aiIs[3];
	int32				iBright;
	int32				iTint;
	int32				iApart;
	int32				iPercent;
	int32				i;

	if (uiLook == LOOK_NONE)
	{
		return sColour;
	}
	psTint = &gasWallTints[GetLookTint(uiLook)];
	aiTint[0] = psTint->uiRed;
	aiTint[1] = psTint->uiGreen;
	aiTint[2] = psTint->uiBlue;
	aiWas[0] = (int32)(sColour & 0xff);
	aiWas[1] = (int32)((sColour >> 8) & 0xff);
	aiWas[2] = (int32)((sColour >> 16) & 0xff);
	iBright = (aiWas[0] * 3 + aiWas[1] * 6 + aiWas[2]) / 10;
	iTint = (aiTint[0] * 3 + aiTint[1] * 6 + aiTint[2]) / 10;
	iApart = Greater(Greater(aiWas[0], aiWas[1]), aiWas[2]) - Lesser(Lesser(aiWas[0], aiWas[1]), aiWas[2]);
	iPercent = TINT_PERCENT * Lesser(Greater(TINT_BRIGHT - iApart, 0), TINT_BRIGHT - TINT_DULL) / (TINT_BRIGHT - TINT_DULL);
	for (i = 0; i < 3; i++)
	{
		//Half way from the wall's own brightness to what the tint's would make it.
		aiIs[i] = aiTint[i] * iBright * (TINT_MIDDLE + iTint) / (2 * TINT_MIDDLE * iTint);
		aiIs[i] = Lesser((aiWas[i] * (100 - iPercent) + aiIs[i] * iPercent) / 100, 255);
	}
	return Set32BitColour((uint32)aiIs[0], (uint32)aiIs[1], (uint32)aiIs[2], (uint32)255);
}

