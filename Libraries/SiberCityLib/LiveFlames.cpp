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
#include "CityNumbers.h"
#include "LiveFlames.h"


#define FLAME_COLOURS		5
#define FLAME_STEPS			2		//For each tick that it's drawn in,
#define FLAME_STEP			0.9f	//of this long.  Longer than 1, and the flame comes apart.
#define FLAME_TIMES_A_SECOND	(FLAME_STEP * FLAME_STEPS * 20.0f)	//Of the field's, as there are 20 ticks in one.
#define FLAME_TICKS_MOST	3		//That it goes on by at once, if it wasn't drawn in some.
#define FLAME_BEFORE		30		//Steps, for one that's only just seen to be burning already.
#define SPARK_HOT			6.0f
#define SPARK_WARM			2.5f

#define MOUTH_FLATTER		2		//Rows of the field for one of a furnace's fire,
#define MOUTH_BED			2		//that lies on this many of what burns.
#define MOUTH_BACK			9		//How far up the back of it glows,
#define MOUTH_MOST			18		//and up to where there's any of it: there are dials over it.

#define WOK_LOW				0.42f	//How strongly it burns under one,
#define WOK_FLARES			1200	//until about so many ticks have gone by,
#define WOK_FLARING			0.85f	//when it flares up as strongly as this
#define WOK_FLARE			18		//for this many.
#define WOK_COOLS			8		//Ticks after that until it's all blue.
#define WOK_WIDER			1.45f	//It's spread by the wok.
#define WOK_HALF			9.0f	//Half of how wide one is across its rim, on the screen,
#define WOK_FLAT			0.5f	//and how much less deep that looks.
#define WOK_RIM				5.0f	//Pixels up from its foot.
#define WOK_FOOT_HALF		5.5f
#define WOK_NEARER			1.2f	//Fine cells.
#define WOK_LICKS			2		//Rows of it in front of the foot,
#define WOK_LOW_MOST		8		//as many as there ever are of it when it's low,
#define WOK_FLARE_MOST		14		//and when it flares,
#define WOK_FLARE_ROUND		0.04f	//which is lower to its sides.


//Gas under a wok, by the same heats, that never has the hottest until it flares.
static const uint32	gauiGasColours[FLAME_COLOURS] = {0x2c4c9c, 0x3f78d0, 0x78b8f0, 0xc4e8ff, 0xc4e8ff};

//Behind a furnace's fire, from the lowest.
static const uint32	gauiMouthColours[] = {0xf0703a, 0xb84a2a, 0x7a2a22};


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
SLiveFlame* CLiveFlames::Find(uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind, EFlameKind eKind, SFlameMouth* psMouth)
{
	SLiveFlame*	psFlame;
	SInt32Vec2	sSize;
	int32		iOldest;
	int32		i;

	iOldest = 0;
	for (i = 0; i < miFlames; i++)
	{
		if ((mapsFlames[i]->uiOwn == uiOwn) && (mapsFlames[i]->eKind == eKind))
		{
			return mapsFlames[i];
		}
		iOldest = (mapsFlames[i]->iTick < mapsFlames[iOldest]->iTick) ? i : iOldest;
	}
	if (miFlames < LIVE_FLAMES_MOST)
	{
		psFlame = NewMalloc<SLiveFlame>();
		mapsFlames[miFlames] = psFlame;
		miFlames++;
	}
	else
	{
		psFlame = mapsFlames[iOldest];
		if (psFlame->iTick == iTick)
		{
			return FindLike(uiOwn, eKind);
		}
		psFlame->cPicture.Kill();
	}
	sSize = GetFlameSize(eKind);
	psFlame->cPicture.Init(sSize.x, sSize.y);
	psFlame->eKind = eKind;
	psFlame->uiOwn = uiOwn;
	psFlame->iTick = iTick;
	psFlame->cField.Init(uiOwn, FLAME_STEP);
	for (i = 0; i < FLAME_BEFORE; i++)
	{
		psFlame->cField.Step(sWind, GetFlameStrength(eKind, uiOwn, iTick));
	}
	Draw(psFlame, psMouth);
	return psFlame;
}


//////////////////////////////////////////////////////////////////////////
//
// Another of the same kind, once there's no room for more, or NULL if there's none.
//
//////////////////////////////////////////////////////////////////////////
SLiveFlame* CLiveFlames::FindLike(uint32 uiOwn, EFlameKind eKind)
{
	int32	i;

	for (i = 0; i < miFlames; i++)
	{
		if (mapsFlames[(uiOwn + (uint32)i) % (uint32)miFlames]->eKind == eKind)
		{
			return mapsFlames[(uiOwn + (uint32)i) % (uint32)miFlames];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How it looks in a tick of the animation's clock.  However often it's drawn
// in one it only goes on once.  It catches up with a few that it wasn't drawn
// in, as when frames are slow, and not with all of them.
//
//////////////////////////////////////////////////////////////////////////
SLiveFlame* CLiveFlames::Get(uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind, EFlameKind eKind, SFlameMouth* psMouth)
{
	SLiveFlame*	psFlame;
	int32		iSteps;
	int32		i;

	sWind.Init(sWind.x / FLAME_TIMES_A_SECOND, sWind.y / FLAME_TIMES_A_SECOND);
	psFlame = Find(uiOwn, iTick, sWind, eKind, psMouth);
	if ((psFlame != NULL) && (psFlame->iTick != iTick))
	{
		iSteps = (iTick > psFlame->iTick) ? Lesser(iTick - psFlame->iTick, FLAME_TICKS_MOST) * FLAME_STEPS : FLAME_STEPS;
		psFlame->iTick = iTick;
		for (i = 0; i < iSteps; i++)
		{
			psFlame->cField.Step(sWind, GetFlameStrength(eKind, uiOwn, iTick));
		}
		Draw(psFlame, psMouth);
	}
	return psFlame;
}


//////////////////////////////////////////////////////////////////////////
//
// How big one's picture is, and where in it the middle of its foot is.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetFlameSize(EFlameKind eKind)
{
	switch (eKind)
	{
	case FL_Mouth:	return SInt32Vec2(MOUTH_WIDTH, MOUTH_HEIGHT);
	case FL_Wok:	return SInt32Vec2(WOK_WIDTH, WOK_HEIGHT);
	default:		return SInt32Vec2(LIVE_FLAME_WIDTH, LIVE_FLAME_HEIGHT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetFlameFoot(EFlameKind eKind)
{
	switch (eKind)
	{
	case FL_Mouth:	return SInt32Vec2(MOUTH_WIDTH / 2, MOUTH_HEIGHT - 1 - MOUTH_UNDER);
	case FL_Wok:	return SInt32Vec2(WOK_WIDTH / 2, WOK_HEIGHT - 1 - WOK_UNDER);
	default:		return SInt32Vec2(LIVE_FLAME_WIDTH / 2, LIVE_FLAME_HEIGHT - 1 - LIVE_FLAME_FOOT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much nearer it is than the middle of its foot, in fine cells: a furnace's is over its front, and a wok's is all round it.
//
//////////////////////////////////////////////////////////////////////////
float32 GetFlameNearer(EFlameKind eKind)
{
	switch (eKind)
	{
	case FL_Mouth:	return 1.0f;
	case FL_Wok:	return WOK_NEARER;
	default:		return 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a wok's flares up, or did up to so many ticks ago: now and then, each in its own time and never quite as often.
//
//////////////////////////////////////////////////////////////////////////
static bool IsFlaring(uint32 uiOwn, int32 iTick, int32 iAgo)
{
	int32	iFlare;

	iTick += (int32)(uiOwn % WOK_FLARES);
	iFlare = iTick % WOK_FLARES - (int32)(MixNumber(uiOwn + (uint32)(iTick / WOK_FLARES)) % (WOK_FLARES - WOK_FLARE - WOK_COOLS));
	return (iFlare >= 0) && (iFlare < WOK_FLARE + iAgo);
}


//////////////////////////////////////////////////////////////////////////
//
// How much of a whole one it is at a time.
//
//////////////////////////////////////////////////////////////////////////
float32 GetFlameStrength(EFlameKind eKind, uint32 uiOwn, int32 iTick)
{
	if (eKind != FL_Wok)
	{
		return 1.0f;
	}
	return IsFlaring(uiOwn, iTick, 0) ? WOK_FLARING : WOK_LOW;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether that's what fire is painted in.
//
//////////////////////////////////////////////////////////////////////////
bool IsFireColour(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (Get8BitRedColour(sColour) >= 150) && (Get8BitRedColour(sColour) >= Get8BitBlueColour(sColour) + 60) && (Get8BitRedColour(sColour) > Get8BitGreenColour(sColour));
}


//////////////////////////////////////////////////////////////////////////
//
// Which of its colours something so hot has, or -1 if it isn't seen.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetHeatColour(float32 fHeat)
{
	int32	i;

	for (i = FLAME_COLOURS - 1; (i >= 0) && (fHeat <= gafFlameHeats[i]); i--)
	{
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLiveFlames::Draw(SLiveFlame* psFlame, SFlameMouth* psMouth)
{
	psFlame->cPicture.Fill(COLOUR_CLEAR);
	switch (psFlame->eKind)
	{
	case FL_Mouth:	DrawInMouth(psFlame, psMouth);	break;
	case FL_Wok:	DrawUnderWok(psFlame);			break;
	default:		DrawInDrum(psFlame);			break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only over what's painted as fire, so none of it comes out.  It's flatter than a drum's, as there's less room over it, and what's behind
// it glows.
//
//////////////////////////////////////////////////////////////////////////
void CLiveFlames::DrawInMouth(SLiveFlame* psFlame, SFlameMouth* psMouth)
{
	SInt32Vec2	sFoot;
	float32		fHeat;
	int32		iColour;
	int32		iUp;
	int32		iField;
	int32		i;
	int32		x;
	int32		y;

	sFoot = GetFlameFoot(FL_Mouth);
	for (y = 0; y < MOUTH_HEIGHT; y++)
	{
		for (x = 0; x < MOUTH_WIDTH; x++)
		{
			iUp = sFoot.y - y + ((x - sFoot.x) * psMouth->iSlant >> 1);
			if ((iUp >= MOUTH_MOST) || !IsFireColour(psMouth->pcProp->Get(psMouth->sFoot.x + x - sFoot.x, psMouth->sFoot.y + y - sFoot.y)))
			{
				continue;
			}
			iField = Greater(0, iUp - MOUTH_BED) * MOUTH_FLATTER;
			fHeat = 0.0f;
			for (i = 0; (i < MOUTH_FLATTER) && (iField + i < FLAME_FIELD_HEIGHT); i++)
			{
				fHeat += psFlame->cField.GetHeat(psFlame->cField.GetFoot() + x - sFoot.x, iField + i) / MOUTH_FLATTER;
			}
			iColour = GetHeatColour(fHeat);
			if (iColour > 0)
			{
				psFlame->cPicture.Set(x, y, GetColour(gauiFlameColours[iColour]));
				continue;
			}
			psFlame->cPicture.Set(x, y, GetColour(gauiMouthColours[(iUp < MOUTH_BED) ? 0 : ((iUp < MOUTH_BACK) ? 1 : 2)]));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Round the wok: its rim's an ellipse on the screen, and it's narrower down to its foot, that some of it's in front of.
//
//////////////////////////////////////////////////////////////////////////
void CLiveFlames::DrawUnderWok(SLiveFlame* psFlame)
{
	const uint32*	puiColours;
	bool			bFlaring;
	SInt32Vec2		sFoot;
	float32			fAside;
	float32			fOver;
	float32			fHalf;
	float32			fLow;
	int32			iColour;
	int32			iField;
	int32			iUp;
	int32			iMost;
	int32			x;
	int32			y;

	bFlaring = IsFlaring(psFlame->uiOwn, psFlame->iTick, WOK_COOLS);
	puiColours = bFlaring ? gauiFlameColours : gauiGasColours;
	sFoot = GetFlameFoot(FL_Wok);
	for (x = 0; x < WOK_WIDTH; x++)
	{
		fAside = (float32)(x - sFoot.x) + 0.5f;
		iField = psFlame->cField.GetFoot() + (int32)floorf(fAside / WOK_WIDER);
		fLow = 1.0f - fAside * fAside / (WOK_FOOT_HALF * WOK_FOOT_HALF);
		fLow = (fLow > 0.0f) ? sqrtf(fLow) * WOK_FOOT_HALF * WOK_FLAT : 0.0f;		//How far down its foot goes there.
		iMost = bFlaring ? WOK_FLARE_MOST - (int32)(fAside * fAside * WOK_FLARE_ROUND) : WOK_LOW_MOST;
		for (y = 0; y < WOK_HEIGHT; y++)
		{
			iUp = sFoot.y - y + (int32)fLow;
			if ((iUp < 0) || (iUp >= iMost))
			{
				continue;
			}
			fOver = ((float32)(sFoot.y - y) - WOK_RIM) / WOK_FLAT;
			fHalf = (fOver >= 0.0f) ? 0.0f : WOK_FOOT_HALF + (WOK_HALF - WOK_FOOT_HALF) * fmaxf(0.0f, (float32)(sFoot.y - y) / WOK_RIM);
			if ((fAside * fAside + fOver * fOver < WOK_HALF * WOK_HALF) || ((fabsf(fAside) < fHalf) && (iUp >= WOK_LICKS)))
			{
				continue;
			}
			iColour = GetHeatColour(psFlame->cField.GetHeat(iField, iUp));
			if (iColour >= 0)
			{
				psFlame->cPicture.Set(x, y, GetColour(puiColours[iColour]));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In bands of colour by how hot it is.  Its foot is round, as it's what's
// inside something round.
//
//////////////////////////////////////////////////////////////////////////
void CLiveFlames::DrawInDrum(SLiveFlame* psFlame)
{
	SFlameSpark*	psSpark;
	float32			fAside;
	float32			fHeat;
	int32			iFoot;
	int32			iLeft;		//The field's, in the picture.
	int32			i;
	int32			x;
	int32			y;

	iLeft = LIVE_FLAME_WIDTH / 2 - psFlame->cField.GetFoot();
	for (x = 0; x < FLAME_FIELD_WIDTH; x++)
	{
		fAside = ((float32)x + 0.5f - (float32)psFlame->cField.GetFoot()) / BURNING_HALF;
		iFoot = (fabsf(fAside) < 1.0f) ? (int32)(sqrtf(1.0f - fAside * fAside) * LIVE_FLAME_FOOT + 0.5f) : 0;
		for (y = -LIVE_FLAME_FOOT; y < FLAME_FIELD_HEIGHT; y++)
		{
			fHeat = 0.0f;
			if (y >= -iFoot)
			{
				fHeat = (y >= 0) ? psFlame->cField.GetHeat(x, y) : psFlame->cField.GetHeat(x, 0) * (1.0f + (float32)y * 0.5f / (float32)(iFoot + 1));		//Less at the rim.
			}
			i = GetHeatColour(fHeat);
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

