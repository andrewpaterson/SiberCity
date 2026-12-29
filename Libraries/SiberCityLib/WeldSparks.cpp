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
#include <math.h>
#include "BaseLib/IntegerHelper.h"
#include "AreaChanges.h"
#include "WeldSparks.h"


#define WELD_ROUND			150		//Ticks.  In each round it welds once,
#define WELD_LEAST			50		//for at least this long, and
#define WELD_MORE			60		//up to so much longer.
#define WELD_SPARKS			3		//That may be thrown in a tick.
#define WELD_SPARK_TICKS	20		//The longest that one's seen for.
#define WELD_SPARK_ASIDE	1.3f	//Pixels a tick, at the most.
#define WELD_SPARK_DOWN		0.6f
#define WELD_GRAVITY		0.32f	//In each tick, for each.
#define WELD_FLOOR			24		//How far down the floor is, and
#define WELD_FLOOR_MORE		6		//how much further it may be, as they don't all fall the same way.
#define WELD_LIES			4		//Ticks that one's on the floor for before it's gone.


//From the hottest, as they cool.
static const uint32	gauiSparkColours[] = {0xffffff, 0xffe9b4, 0xffb04a, 0xf0703a, 0xa03a2a};


//////////////////////////////////////////////////////////////////////////
//
// It welds for a while in each round and is out until the next.  While it welds it flickers, and it's out for a tick now and then.
//
//////////////////////////////////////////////////////////////////////////
EWeldArc GetWeldArc(uint32 uiOwn, int32 iTick)
{
	uint32	uiChance;
	int32	iAt;

	iAt = iTick + (int32)((uiOwn >> 8) & 0xffff);
	uiChance = MixNumber(uiOwn + (uint32)(iAt / WELD_ROUND));
	if (iAt % WELD_ROUND >= WELD_LEAST + (int32)(uiChance % WELD_MORE))
	{
		return WA_Out;
	}
	uiChance = MixNumber(uiOwn ^ (uint32)(iAt * 7919));
	return (uiChance % 8 == 0) ? WA_Out : ((uiChance % 8 < 5) ? WA_Bright : WA_Lit);
}


//////////////////////////////////////////////////////////////////////////
//
// Each is thrown while it welds, falls faster and faster, and lies on the floor for a moment.  Where one is only goes by when it was
// thrown, so nothing's kept of them.  The arc is in the middle of the picture, WELD_OVER rows down.
//
//////////////////////////////////////////////////////////////////////////
void DrawWeldSparks(CColourPicture* pcDest, uint32 uiOwn, int32 iTick)
{
	EWeldArc	eArc;
	uint32		uiChance;
	float32		fAside;
	float32		fDown;
	float32		fLands;		//When it's on the floor.
	float32		fTime;
	int32		iFloor;
	int32		iColour;
	int32		iAge;
	int32		i;
	int32		x;
	int32		y;

	pcDest->Fill(COLOUR_CLEAR);
	for (iAge = WELD_SPARK_TICKS; iAge > 0; iAge--)
	{
		if (GetWeldArc(uiOwn, iTick - iAge) == WA_Out)
		{
			continue;
		}
		for (i = 0; i < WELD_SPARKS; i++)
		{
			uiChance = MixNumber(uiOwn + (uint32)(iTick - iAge) * 31 + (uint32)i * 7907);
			if (uiChance % 3 == 0)
			{
				continue;
			}
			fAside = ((float32)((uiChance >> 4) & 0xff) / 127.5f - 1.0f) * WELD_SPARK_ASIDE;
			fDown = (float32)((uiChance >> 12) & 0xff) / 255.0f * WELD_SPARK_DOWN;
			iFloor = WELD_FLOOR + (int32)((uiChance >> 20) % (WELD_FLOOR_MORE + 1));
			fLands = (sqrtf(fDown * fDown + 2.0f * WELD_GRAVITY * (float32)iFloor) - fDown) / WELD_GRAVITY;
			if ((float32)iAge > fLands + WELD_LIES)
			{
				continue;
			}
			fTime = fminf((float32)iAge, fLands);
			x = WELD_WIDTH / 2 + (int32)floorf(fAside * fTime + 0.5f);
			y = WELD_OVER + (int32)(fDown * fTime + 0.5f * WELD_GRAVITY * fTime * fTime);
			iColour = ((float32)iAge > fLands) ? 4 : Lesser(3, iAge / 3);
			pcDest->Set(x, y, GetColour(gauiSparkColours[iColour]));
			if ((iColour < 3) && (iAge > 3))
			{
				pcDest->Set(x, y - 1, GetColour(gauiSparkColours[iColour + 1]));		//It's fast enough to be a streak.
			}
		}
	}

	//What's round the arc itself.
	eArc = GetWeldArc(uiOwn, iTick);
	if (eArc == WA_Bright)
	{
		for (i = -4; i <= 4; i++)
		{
			if (abs(i) > 2)
			{
				pcDest->Set(WELD_WIDTH / 2 + i, WELD_OVER, GetColour(0x8ccdf5));
				pcDest->Set(WELD_WIDTH / 2, WELD_OVER + i, GetColour(0x8ccdf5));
			}
		}
	}
}

