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
#include "BaseLib/PointerFunctions.h"
#include "AreaChanges.h"
#include "CandleFlames.h"
#include "CitySides.h"


#define CANDLE_WIDEST		5		//Pixels: what's painted as wider than this is two beside each other, and so is what's
#define CANDLE_WIDE			3		//wider than this and isn't round.
#define CANDLE_UNDER		5		//Rows of what it stands on that say how near it is.
#define CANDLE_NEARER		(DEPTH_UNITS / 2)	//Than what's painted.
#define CANDLE_ROUND		90		//Ticks.  In each it flutters for a while, and
#define CANDLE_FLUTTERS		30		//for this many.
#define CANDLE_CALM_TICKS	12		//How long it looks the same for when it doesn't, and
#define CANDLE_TICKS		3		//when it does, or there's a wind.
#define CANDLE_APART		37		//Ticks that each on a prop is ahead of the one before it, so that two beside each other don't change together.
#define CANDLE_WIND			30.0f	//Pixels a second that lean it well over,
#define CANDLE_LEAN			1.6f	//which is this far aside for each row up.
#define CANDLE_BREEZE		0.25f	//Of that, and it flutters all the time.
#define CANDLE_HIGHEST		3		//Rows over what's painted.


//The lowest of what's over the painted flame, up to its tip.
static const uint32	gauiCandleColours[CANDLE_HIGHEST] = {0xffd878, 0xffa848, 0xe8683c};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool HasCandles(uint16 uiProp) { return (uiProp == PR_Shrine) || (uiProp == PR_Altar) || (uiProp == PR_CandleRack) || (uiProp == PR_GroundCandles); }


//////////////////////////////////////////////////////////////////////////
//
// A painted flame's pale yellow, which none of what else is on those is.
//
//////////////////////////////////////////////////////////////////////////
bool IsCandleColour(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (Get8BitRedColour(sColour) >= 225) && (Get8BitGreenColour(sColour) >= 175) && (Get8BitBlueColour(sColour) <= 180) && (Get8BitRedColour(sColour) >= Get8BitBlueColour(sColour) + 65);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCandleFlames::Init(CPictureStore* pcStore)
{
	mpcStore = pcStore;
	mapsProps.Init();
	mapsPictures.Init();
	muiDrawn = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCandleFlames::Kill(void)
{
	size	ui;

	for (ui = 0; ui < mapsPictures.NumElements(); ui++)
	{
		(*mapsPictures.Get(ui))->cDepths.Kill();
		(*mapsPictures.Get(ui))->cColours.Kill();
		free(*mapsPictures.Get(ui));
	}
	for (ui = 0; ui < mapsProps.NumElements(); ui++)
	{
		(*mapsProps.Get(ui))->asCandles.Kill();
		free(*mapsProps.Get(ui));
	}
	mapsPictures.Kill();
	mapsProps.Kill();
	muiDrawn = 0;
	mpcStore = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// None of the pictures that have been drawn are used any more.
//
//////////////////////////////////////////////////////////////////////////
void CCandleFlames::Restart(void) { muiDrawn = 0; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCandleProp* CCandleFlames::Find(size uiPicture)
{
	SCandleProp*	psProp;
	size			ui;

	for (ui = 0; ui < mapsProps.NumElements(); ui++)
	{
		if ((*mapsProps.Get(ui))->uiPicture == uiPicture)
		{
			return *mapsProps.Get(ui);
		}
	}
	psProp = NewMalloc<SCandleProp>();
	psProp->uiPicture = uiPicture;
	psProp->iMiddle = 0;
	psProp->asCandles.Init();
	LookAt(psProp);
	mapsProps.Add(&psProp);
	return psProp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCandleFlames::LookAt(SCandleProp* psProp)
{
	CArrayTemplate<uint8>	auiSeen;
	CDepthPicture			cDepths;
	CColourPicture*			pcColours;
	int32					x;
	int32					y;

	pcColours = &mpcStore->GetProp(psProp->uiPicture)->cColours;
	cDepths.Init();
	mpcStore->DrawDepths(&cDepths, psProp->uiPicture);
	auiSeen.Init();
	auiSeen.AddNum((size)pcColours->GetWidth() * pcColours->GetHeight());
	auiSeen.Zero();
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			if ((*auiSeen.Get((size)y * pcColours->GetWidth() + x) == 0) && IsCandleColour(pcColours->Get(x, y)))
			{
				AddCandle(psProp, pcColours, &cDepths, &auiSeen, SInt32Vec2(x, y));
			}
		}
	}
	if (!psProp->asCandles.IsEmpty())
	{
		psProp->iMiddle = psProp->asCandles.Get(psProp->asCandles.NumElements() / 2)->iDepth;
	}
	auiSeen.Kill();
	cDepths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The flame that's there, with all that touches it: two, if it's wider than one can be.
//
//////////////////////////////////////////////////////////////////////////
void CCandleFlames::AddCandle(SCandleProp* psProp, CColourPicture* pcColours, CDepthPicture* pcDepths, CArrayTemplate<uint8>* pauiSeen, SInt32Vec2 sTop)
{
	CArrayTemplate<SInt32Vec2>	asReached;
	CInt32Rect					cBox;
	SInt32Vec2					sHere;
	SInt32Vec2					sBeside;
	size						ui;
	int32						iHalf;
	int32						iSide;

	cBox.Init(sTop.x, sTop.y, sTop.x + 1, sTop.y + 1);
	asReached.Init();
	asReached.Add(&sTop);
	*pauiSeen->Get((size)sTop.y * pcColours->GetWidth() + sTop.x) = 1;
	for (ui = 0; ui < asReached.NumElements(); ui++)
	{
		sHere = *asReached.Get(ui);
		cBox.GrowToContain(sHere.x, sHere.y);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sBeside = GetBeside(sHere.x, sHere.y, (ECitySide)iSide);
			if (IsCandleColour(pcColours->Get(sBeside.x, sBeside.y)) && (*pauiSeen->Get((size)sBeside.y * pcColours->GetWidth() + sBeside.x) == 0))
			{
				*pauiSeen->Get((size)sBeside.y * pcColours->GetWidth() + sBeside.x) = 1;
				asReached.Add(&sBeside);
			}
		}
	}
	asReached.Kill();
	if ((cBox.GetWidth() > CANDLE_WIDEST) || ((cBox.GetWidth() > CANDLE_WIDE) && (cBox.GetWidth() > cBox.GetHeight() + 1)))
	{
		iHalf = cBox.GetLeft() + cBox.GetWidth() / 2;
		AddTop(psProp, pcColours, pcDepths, cBox.GetLeft(), iHalf, &cBox);
		AddTop(psProp, pcColours, pcDepths, iHalf, cBox.GetRight(), &cBox);
		return;
	}
	AddTop(psProp, pcColours, pcDepths, cBox.GetLeft(), cBox.GetRight(), &cBox);
}


//////////////////////////////////////////////////////////////////////////
//
// The one between those columns of a box, by its highest row.  It's as near as the nearest of it, or of what's just under it: some of a
// painting is outside the shape that it's of.
//
//////////////////////////////////////////////////////////////////////////
void CCandleFlames::AddTop(SCandleProp* psProp, CColourPicture* pcColours, CDepthPicture* pcDepths, int32 iLeft, int32 iRight, CInt32Rect* pcBox)
{
	SCandle	sCandle;
	int32	x;
	int32	y;

	sCandle.iDepth = 0;
	for (y = pcBox->GetTop(); y < pcBox->GetBottom() + CANDLE_UNDER; y++)
	{
		for (x = iLeft; x < iRight; x++)
		{
			sCandle.iDepth = Greater(sCandle.iDepth, (int32)pcDepths->Get(x, y));
		}
	}
	for (y = pcBox->GetTop(); y < pcBox->GetBottom(); y++)
	{
		sCandle.iWidth = 0;
		for (x = iLeft; x < iRight; x++)
		{
			if (IsCandleColour(pcColours->Get(x, y)))
			{
				sCandle.sTop.Init((sCandle.iWidth == 0) ? x : sCandle.sTop.x, y);
				sCandle.iWidth++;
			}
		}
		if (sCandle.iWidth > 0)
		{
			sCandle.iRows = pcBox->GetBottom() - y;
			psProp->asCandles.Add(&sCandle);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCandlePicture* CCandleFlames::GetPicture(SInt32Vec2 sSize)
{
	SCandlePicture*	psPicture;

	if (muiDrawn == mapsPictures.NumElements())
	{
		psPicture = NewMalloc<SCandlePicture>();
		psPicture->cColours.Init();
		psPicture->cDepths.Init();
		mapsPictures.Add(&psPicture);
	}
	psPicture = *mapsPictures.Get(muiDrawn);
	muiDrawn++;
	if ((psPicture->cColours.GetWidth() != sSize.x) || (psPicture->cColours.GetHeight() != sSize.y))
	{
		psPicture->cColours.Kill();
		psPicture->cDepths.Kill();
		psPicture->cColours.Init(sSize.x, sSize.y);
		psPicture->cDepths.Init(sSize.x, sSize.y);
	}
	psPicture->cColours.Fill(COLOUR_CLEAR);
	psPicture->cDepths.Fill(0);
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// Its upper left is CANDLE_ASIDE to the left of the prop's own picture's, and CANDLE_OVER over it.  It's only good until the next Restart.
//
//////////////////////////////////////////////////////////////////////////
SCandlePicture* CCandleFlames::Draw(SCandleProp* psProp, uint32 uiOwn, int32 iTick, float32 fWind)
{
	SCandlePicture*	psPicture;
	CColourPicture*	pcColours;
	size			ui;

	pcColours = &mpcStore->GetProp(psProp->uiPicture)->cColours;
	psPicture = GetPicture(SInt32Vec2(pcColours->GetWidth() + 2 * CANDLE_ASIDE, pcColours->GetHeight() + CANDLE_OVER));
	for (ui = 0; ui < psProp->asCandles.NumElements(); ui++)
	{
		DrawFlame(psPicture, psProp->asCandles.Get(ui), psProp->iMiddle, MixNumber(uiOwn + (uint32)ui), iTick + (int32)((uiOwn >> 8) & 0xffff) + (int32)ui * CANDLE_APART, fWind);
	}
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// What's over the painted flame: one row of it or two when the air's still, and up to three for a moment as it flutters.  Each row is
// further aside than the one under it by how much it leans, and it's lower as it's blown over.
//
//////////////////////////////////////////////////////////////////////////
void CCandleFlames::DrawFlame(SCandlePicture* psPicture, SCandle* psCandle, int32 iMiddle, uint32 uiOwn, int32 iTick, float32 fWind)
{
	uint32	uiLook;
	float32	fLean;
	float32	fAside;
	int32	iHigh;
	int32	iWide;
	int32	iLeft;
	int32	iRow;
	int32	i;
	bool	bFlutters;

	fLean = tanhf(fWind / CANDLE_WIND);
	bFlutters = (iTick % CANDLE_ROUND < CANDLE_FLUTTERS) || (fabsf(fLean) > CANDLE_BREEZE);
	uiLook = MixNumber(uiOwn + (uint32)(iTick / (bFlutters ? CANDLE_TICKS : CANDLE_CALM_TICKS)));
	iHigh = bFlutters ? 1 + (int32)((uiLook >> 4) % CANDLE_HIGHEST) : 1 + (int32)((uiLook >> 4) % 2);
	if (fabsf(fLean) > 0.5f)
	{
		iHigh = Lesser(iHigh, CANDLE_HIGHEST - 1);
	}
	fAside = fLean * CANDLE_LEAN * (0.6f + (float32)((uiLook >> 8) & 0xff) / 320.0f);
	if (bFlutters && (fabsf(fLean) < 0.5f))
	{
		fAside += (float32)((int32)((uiLook >> 16) % 3) - 1) * 0.5f;		//To one side or the other by itself.
	}
	for (iRow = 0; iRow < iHigh; iRow++)
	{
		iWide = (iRow == 0) ? Greater(1, psCandle->iWidth - 1) : 1;
		iLeft = psCandle->sTop.x + (int32)floorf((float32)(psCandle->iWidth - iWide) * 0.5f + fAside * (float32)(iRow + 1) + 0.5f);
		if ((iWide < psCandle->iWidth) && ((uiOwn & 1) != 0) && (fabsf(fAside) < 0.5f))
		{
			iLeft = psCandle->sTop.x;		//Half of them are to the left of their middle, which is between two pixels.
		}
		for (i = iLeft; i < iLeft + iWide; i++)
		{
			psPicture->cColours.Set(CANDLE_ASIDE + i, CANDLE_OVER + psCandle->sTop.y - 1 - iRow, GetColour(gauiCandleColours[(iRow == iHigh - 1) ? Greater(1, iRow) : 0]));
			psPicture->cDepths.Set(CANDLE_ASIDE + i, CANDLE_OVER + psCandle->sTop.y - 1 - iRow, (uint16)(MOVER_DEPTH_MIDDLE + psCandle->iDepth - iMiddle + CANDLE_NEARER));
		}
	}
	if (fabsf(fAside) >= 1.0f)
	{
		//What's painted leans as well.
		i = (fAside > 0.0f) ? psCandle->sTop.x + psCandle->iWidth : psCandle->sTop.x - 1;
		psPicture->cColours.Set(CANDLE_ASIDE + i, CANDLE_OVER + psCandle->sTop.y, GetColour(gauiCandleColours[1]));
		psPicture->cDepths.Set(CANDLE_ASIDE + i, CANDLE_OVER + psCandle->sTop.y, (uint16)(MOVER_DEPTH_MIDDLE + psCandle->iDepth - iMiddle + CANDLE_NEARER));
	}
}

