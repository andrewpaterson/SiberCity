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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/PointerFunctions.h"
#include "LiveFlames.h"


#define FLAME_COLOURS		5
#define FLAME_FOOT_HALF		7.6f
#define FLAME_STEPS			2		//For each tick that it's drawn in,
#define FLAME_STEP			0.9f	//of this long.  Longer than 1, and the flame comes apart.
#define FLAME_TIMES_A_SECOND	(FLAME_STEP * FLAME_STEPS * 20.0f)	//Of the field's, as there are 20 ticks in one.
#define FLAME_TICKS_MOST	3		//That it goes on by at once, if it wasn't drawn in some.
#define FLAME_BEFORE		30		//Steps, for one that's only just seen to be burning already.
#define SPARK_HOT			6.0f
#define SPARK_WARM			2.5f


//From the coolest that's seen to the hottest.
static const float32	gafFlameHeats[FLAME_COLOURS] = {0.10f, 0.22f, 0.38f, 0.56f, 0.78f};
static const uint32	gauiFlameColours[FLAME_COLOURS] = {0x7a2a5e, 0xc63a5c, 0xf0703a, 0xffb04a, 0xffe9b4};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLiveFlames::Init(void)
{
	miFlames = 0;
	masSeen.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLiveFlames::Kill(void)
{
	int32	i;

	masSeen.Kill();
	for (i = 0; i < miFlames; i++)
	{
		mapsFlames[i]->cPicture.Kill();
		SafeFree(mapsFlames[i]);
	}
	miFlames = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CLiveFlames::NumFlames(void) { return miFlames; }


//////////////////////////////////////////////////////////////////////////
//
// Those on the area since they were last cleared, for the smoke that comes of
// them.
//
//////////////////////////////////////////////////////////////////////////
void CLiveFlames::ClearSeen(void) { masSeen.ReInit(); }
void CLiveFlames::AddSeen(SFlameSeen* psSeen) { masSeen.Add(psSeen); }


//////////////////////////////////////////////////////////////////////////
//
// NULL if it isn't.
//
//////////////////////////////////////////////////////////////////////////
SFlameSeen* CLiveFlames::FindSeen(uint32 uiOwn)
{
	size	ui;

	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		if (masSeen.Get(ui)->uiOwn == uiOwn)
		{
			return masSeen.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's known, or a new one: in the place of whichever hasn't been
// seen for longest, once there are as many as there can be.  If all of them
// are seen now, it looks like one of those.
//
//////////////////////////////////////////////////////////////////////////
SLiveFlame* CLiveFlames::Find(uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind)
{
	SLiveFlame*	psFlame;
	int32		iOldest;
	int32		i;

	iOldest = 0;
	for (i = 0; i < miFlames; i++)
	{
		if (mapsFlames[i]->uiOwn == uiOwn)
		{
			return mapsFlames[i];
		}
		iOldest = (mapsFlames[i]->iTick < mapsFlames[iOldest]->iTick) ? i : iOldest;
	}
	if (miFlames < LIVE_FLAMES_MOST)
	{
		psFlame = NewMalloc<SLiveFlame>();
		psFlame->cPicture.Init(LIVE_FLAME_WIDTH, LIVE_FLAME_HEIGHT);
		mapsFlames[miFlames] = psFlame;
		miFlames++;
	}
	else
	{
		psFlame = mapsFlames[iOldest];
		if (psFlame->iTick == iTick)
		{
			return mapsFlames[uiOwn % LIVE_FLAMES_MOST];
		}
	}
	psFlame->uiOwn = uiOwn;
	psFlame->iTick = iTick;
	psFlame->cField.Init(uiOwn, FLAME_STEP);
	for (i = 0; i < FLAME_BEFORE; i++)
	{
		psFlame->cField.Step(sWind);
	}
	Draw(psFlame);
	return psFlame;
}


//////////////////////////////////////////////////////////////////////////
//
// How it looks in a tick of the animation's clock.  However often it's drawn
// in one it only goes on once.  It catches up with a few that it wasn't drawn
// in, as when frames are slow, and not with all of them.
//
//////////////////////////////////////////////////////////////////////////
SLiveFlame* CLiveFlames::Get(uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind)
{
	SLiveFlame*	psFlame;
	int32		iSteps;
	int32		i;

	sWind.Init(sWind.x / FLAME_TIMES_A_SECOND, sWind.y / FLAME_TIMES_A_SECOND);
	psFlame = Find(uiOwn, iTick, sWind);
	if (psFlame->iTick != iTick)
	{
		iSteps = (iTick > psFlame->iTick) ? Lesser(iTick - psFlame->iTick, FLAME_TICKS_MOST) * FLAME_STEPS : FLAME_STEPS;
		psFlame->iTick = iTick;
		for (i = 0; i < iSteps; i++)
		{
			psFlame->cField.Step(sWind);
		}
		Draw(psFlame);
	}
	return psFlame;
}


//////////////////////////////////////////////////////////////////////////
//
// In bands of colour by how hot it is.  Its foot is round, as it's what's
// inside something round.
//
//////////////////////////////////////////////////////////////////////////
void CLiveFlames::Draw(SLiveFlame* psFlame)
{
	SFlameSpark*	psSpark;
	float32			fAside;
	float32			fHeat;
	int32			iFoot;
	int32			iLeft;		//The field's, in the picture.
	int32			i;
	int32			x;
	int32			y;

	psFlame->cPicture.Fill(COLOUR_CLEAR);
	iLeft = LIVE_FLAME_WIDTH / 2 - psFlame->cField.GetFoot();
	for (x = 0; x < FLAME_FIELD_WIDTH; x++)
	{
		fAside = ((float32)x + 0.5f - (float32)psFlame->cField.GetFoot()) / FLAME_FOOT_HALF;
		iFoot = (fabsf(fAside) < 1.0f) ? (int32)(sqrtf(1.0f - fAside * fAside) * LIVE_FLAME_FOOT + 0.5f) : 0;
		for (y = -LIVE_FLAME_FOOT; y < FLAME_FIELD_HEIGHT; y++)
		{
			fHeat = 0.0f;
			if (y >= -iFoot)
			{
				fHeat = (y >= 0) ? psFlame->cField.GetHeat(x, y) : psFlame->cField.GetHeat(x, 0) * (1.0f + (float32)y * 0.5f / (float32)(iFoot + 1));		//Less at the rim.
			}
			for (i = FLAME_COLOURS - 1; (i >= 0) && (fHeat <= gafFlameHeats[i]); i--)
			{
			}
			psFlame->cPicture.Set(iLeft + x, LIVE_FLAME_OVER + FLAME_FIELD_HEIGHT - 1 - y, (i >= 0) ? GetColour(gauiFlameColours[i]) : COLOUR_CLEAR);
		}
	}
	for (i = 0; i < FLAME_SPARKS; i++)
	{
		psSpark = psFlame->cField.GetSpark(i);
		x = (int32)floorf(psSpark->x) + LIVE_FLAME_WIDTH / 2;
		y = LIVE_FLAME_OVER + FLAME_FIELD_HEIGHT - 1 - (int32)psSpark->y;
		if ((psSpark->fLeft > 0.0f) && (psFlame->cPicture.Get(x, y) == COLOUR_CLEAR))
		{
			psFlame->cPicture.Set(x, y, GetColour(gauiFlameColours[(psSpark->fLeft > SPARK_HOT) ? 3 : ((psSpark->fLeft > SPARK_WARM) ? 2 : 1)]));
		}
	}
}

