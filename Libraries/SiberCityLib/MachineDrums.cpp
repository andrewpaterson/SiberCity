/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include <math.h>
#include "SupportLib/ColourARGB32.h"
#include "Props.h"
#include "TableRows.h"
#include "MachineDrums.h"


#define DRUM_CLOTHES	3			//Pieces that are seen in one.
#define DRUM_ROUND		6.2831853f


static const SDrumKind	gasDrumKinds[] =
{
	{PR_WashingMachine,	1,	{1.7f, 0.0f},	1.8f,	3.0f,	0.8f,	true},
	{PR_CoinWashers,	2,	{1.7f, 5.3f},	2.2f,	3.66f,	0.9f,	true},
	{PR_CoinDryers,		2,	{1.75f, 5.25f},	2.0f,	3.66f,	0.9f,	false},
};

static const ARGB32	gasClothes[DRUM_CLOTHES] = {Set32BitColour(206u, 198u, 176u), Set32BitColour(168u, 72u, 62u), Set32BitColour(72u, 104u, 152u)};
static const ARGB32	gsDarkGlass = Set32BitColour(46u, 62u, 70u);
static const ARGB32	gsShine = Set32BitColour(96u, 118u, 126u);
static const ARGB32	gsWater = Set32BitColour(86u, 138u, 152u);
static const ARGB32	gsSuds = Set32BitColour(176u, 204u, 206u);
static const ARGB32	gsWarm = Set32BitColour(196u, 118u, 62u);


//////////////////////////////////////////////////////////////////////////
//
// NULL for what isn't one.
//
//////////////////////////////////////////////////////////////////////////
const SDrumKind* GetDrumKind(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasDrumKinds); ui++)
	{
		if (gasDrumKinds[ui].uiProp == uiProp)
		{
			return &gasDrumKinds[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The round glass from in front, with what's behind it, and clear round that.  The clothes are carried up one side and fall down the other.
//
//////////////////////////////////////////////////////////////////////////
void DrawDrum(CColourPicture* pcDest, bool bWater, int32 iTurn)
{
	ARGB32	sColour;
	float32	fAngle;
	float32	fOut;
	int32	i;
	int32	x;
	int32	y;
	float32	u;
	float32	v;

	for (y = 0; y < DRUM_SIZE; y++)
	{
		for (x = 0; x < DRUM_SIZE; x++)
		{
			u = ((float32)x + 0.5f) * 2.0f / DRUM_SIZE - 1.0f;
			v = ((float32)y + 0.5f) * 2.0f / DRUM_SIZE - 1.0f;
			if (u * u + v * v > 1.0f)
			{
				pcDest->Set(x, y, COLOUR_CLEAR);
				continue;
			}
			sColour = ((u - v > 0.5f) && (u - v < 0.9f)) ? gsShine : gsDarkGlass;
			if (iTurn < DRUM_TURNS)
			{
				sColour = bWater ? ((v > 0.25f) ? gsWater : ((v > 0.05f) ? gsSuds : gsDarkGlass)) : gsWarm;
				for (i = 0; i < DRUM_CLOTHES; i++)
				{
					fAngle = ((float32)iTurn / DRUM_TURNS + (float32)i / DRUM_CLOTHES) * DRUM_ROUND;
					fOut = (cosf(fAngle) > 0.0f) ? 0.35f : 0.6f;
					if (powf(u - sinf(fAngle) * fOut, 2.0f) + powf(v - cosf(fAngle) * fOut, 2.0f) < 0.11f)
					{
						sColour = gasClothes[i];
					}
				}
			}
			pcDest->Set(x, y, sColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of a prop's, for those of its drums that go, a bit for each.
//
//////////////////////////////////////////////////////////////////////////
int32 GetDrumFrame(int32 iGoing, int32 iTurn) { return (iGoing == 0) ? 1 : 2 + (iGoing - 1) * DRUM_TURNS + iTurn; }
