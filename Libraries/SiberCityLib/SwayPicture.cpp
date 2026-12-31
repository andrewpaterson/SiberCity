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
#include "SwayPicture.h"


#define SWAY_LOOKS		5		//Until where something comes from is found: each gets several times nearer.
#define SWAY_PART		65536	//Of a pixel, that a row of a quad's worked out in.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwayPicture::Init(void)
{
	masPixels.Init();
	mauiDepths.Init();
	masMoved.Init();
	masShifts.Init();
	mbMoved = false;
	msSize.Init(0, 0);
	msQuads.Init(0, 0);
	msCard.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwayPicture::Kill(void)
{
	masShifts.Kill();
	masMoved.Kill();
	mauiDepths.Kill();
	masPixels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwayPicture::Clear(SInt32Vec2 sSize)
{
	msSize = sSize;
	masPixels.Resize((size)sSize.x * sSize.y);
	mauiDepths.Resize((size)sSize.x * sSize.y);
	memset(masPixels.GetData(), 0, masPixels.NumElements() * sizeof(ARGB32));
}


//////////////////////////////////////////////////////////////////////////
//
// What there's no wind for has no springs, and pcSprings is NULL.
//
//////////////////////////////////////////////////////////////////////////
void CSwayPicture::Draw(CSwayView* pcView, CSwaySprings* pcSprings)
{
	int32	i;

	Clear(SInt32Vec2(pcView->GetSize().x + SWAY_BESIDE * 2, pcView->GetSize().y + SWAY_ABOVE * 2));
	mbMoved = false;
	for (i = 0; i < pcView->NumLayers(); i++)
	{
		if (pcView->Get(i)->eHold != SWH_PlantPart)
		{
			DrawLayer(pcView->Get(i), pcSprings, i, pcView->GetFootDepth());
		}
	}
	if (mbMoved)
	{
		CloseHoles();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of dark edge among leaves is where two groups have just come apart, and would flicker.  It gets the colour next to it.
//
//////////////////////////////////////////////////////////////////////////
void CSwayPicture::CloseHoles(void)
{
	ARGB32*	psPixels;
	size	uiAt;
	int32	x;
	int32	y;

	psPixels = masPixels.GetData();
	for (y = 1; y < msSize.y - 1; y++)
	{
		for (x = 1; x < msSize.x - 1; x++)
		{
			uiAt = (size)y * msSize.x + x;
			if (IsSwayEdge(psPixels[uiAt]) && IsSwayPainted(psPixels[uiAt - 1]) && IsSwayPainted(psPixels[uiAt + 1]) && IsSwayPainted(psPixels[uiAt - msSize.x]) &&
				IsSwayPainted(psPixels[uiAt + msSize.x]))
			{
				psPixels[uiAt] = psPixels[uiAt - msSize.x];
				mauiDepths.GetData()[uiAt] = mauiDepths.GetData()[uiAt - msSize.x];
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CSwayPicture::GetSize(void) const { return msSize; }
ARGB32 CSwayPicture::Get(int32 x, int32 y) { return ((x >= 0) && (y >= 0) && (x < msSize.x) && (y < msSize.y)) ? *masPixels.Get((size)y * msSize.x + x) : COLOUR_CLEAR; }
int32 CSwayPicture::GetDepth(int32 x, int32 y) { return *mauiDepths.Get((size)y * msSize.x + x) - 1 - SWAY_BEHIND; }
void CSwayPicture::Make(CRunPicture* pcDest, bool bBlueFirst) { pcDest->Remake(masPixels.GetData(), mauiDepths.GetData(), msSize.x, msSize.y, bBlueFirst); }


//////////////////////////////////////////////////////////////////////////
//
// Where each corner of the layer's quads goes on the screen.
//
//////////////////////////////////////////////////////////////////////////
void CSwayPicture::MoveCorners(SSwayLayer* psLayer, CSwaySprings* pcSprings, int32 iLayer, SSwayShift* psLeast, SSwayShift* psMost)
{
	SFloat32Vec3	sMoved;
	SSwayShift*		psShift;
	size			ui;

	msQuads = psLayer->sQuads;
	msCard = psLayer->sCard;
	masMoved.Resize(psLayer->masCorners.NumElements());
	psLeast->x = psLeast->y = psMost->x = psMost->y = 0.0f;
	for (ui = 0; ui < masMoved.NumElements(); ui++)
	{
		sMoved = pcSprings->GetMoved(iLayer, psLayer->masCorners.Get(ui));
		psShift = masMoved.Get(ui);
		psShift->x = (sMoved.x - sMoved.y) * CELL_HALF_WIDTH / PATTERN_SIZE;
		psShift->y = (sMoved.x + sMoved.y) * CELL_HALF_HEIGHT / PATTERN_SIZE - sMoved.z * FINE_HEIGHT;
		psShift->fNear = (sMoved.x + sMoved.y) * DEPTH_UNITS;
		psLeast->x = fminf(psLeast->x, psShift->x);
		psLeast->y = fminf(psLeast->y, psShift->y);
		psMost->x = fmaxf(psMost->x, psShift->x);
		psMost->y = fmaxf(psMost->y, psShift->y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far the card's moved at a place on it, or at its nearest if that's off it: between the corners round there.
//
//////////////////////////////////////////////////////////////////////////
SSwayShift CSwayPicture::GetMoved(float32 x, float32 y)
{
	const SSwayShift*	psAbove;
	const SSwayShift*	psBelow;
	SSwayShift			sMoved;
	int32				iQuadX;
	int32				iQuadY;

	x = fminf(fmaxf((x - (float32)msCard.x) / SWAY_QUAD, 0.0f), (float32)msQuads.x);
	y = fminf(fmaxf((y - (float32)msCard.y) / SWAY_QUAD, 0.0f), (float32)msQuads.y);
	iQuadX = Lesser((int32)x, msQuads.x - 1);
	iQuadY = Lesser((int32)y, msQuads.y - 1);
	x -= (float32)iQuadX;
	y -= (float32)iQuadY;
	psAbove = masMoved.GetData() + (size)iQuadY * (msQuads.x + 1) + iQuadX;
	psBelow = psAbove + msQuads.x + 1;
	sMoved.x = (psAbove[0].x * (1.0f - x) + psAbove[1].x * x) * (1.0f - y) + (psBelow[0].x * (1.0f - x) + psBelow[1].x * x) * y;
	sMoved.y = (psAbove[0].y * (1.0f - x) + psAbove[1].y * x) * (1.0f - y) + (psBelow[0].y * (1.0f - x) + psBelow[1].y * x) * y;
	sMoved.fNear = (psAbove[0].fNear * (1.0f - x) + psAbove[1].fNear * x) * (1.0f - y) + (psBelow[0].fNear * (1.0f - x) + psBelow[1].fNear * x) * y;
	return sMoved;
}


//////////////////////////////////////////////////////////////////////////
//
// What's at a place on the screen is what's been moved there, which is found by going back as far as what's there now has been moved, and again from what
// that comes to.
//
//////////////////////////////////////////////////////////////////////////
SSwayShift CSwayPicture::FindShift(float32 x, float32 y)
{
	SSwayShift	sMoved;
	int32		i;

	sMoved = GetMoved(x, y);
	for (i = 1; i < SWAY_LOOKS; i++)
	{
		sMoved = GetMoved(x - sMoved.x, y - sMoved.y);
	}
	sMoved.x = -sMoved.x;
	sMoved.y = -sMoved.y;
	return sMoved;
}


//////////////////////////////////////////////////////////////////////////
//
// iFoot is how near the trunk's foot is.  The screen's here is the tree's own picture's, which can be gone past.
//
//////////////////////////////////////////////////////////////////////////
void CSwayPicture::DrawLayer(SSwayLayer* psLayer, CSwaySprings* pcSprings, int32 iLayer, int32 iFoot)
{
	SSwayShift	sLeast;
	SSwayShift	sMost;
	SInt32Vec2	sFrom;
	SInt32Vec2	sQuads;
	int32		iDepth;
	int32		x;
	int32		y;

	iDepth = SWAY_BEHIND + 1 + iFoot + psLayer->sPlace.iDepth;
	if ((pcSprings == NULL) || (psLayer->eHold == SWH_Still))
	{
		memset(&sLeast, 0, sizeof(SSwayShift));
		masShifts.Resize((size)psLayer->sQuads.x + 1);
		memset(masShifts.GetData(), 0, masShifts.NumElements() * sizeof(SSwayShift));
		for (y = 0; y < psLayer->sQuads.y; y++)
		{
			for (x = 0; x < psLayer->sQuads.x; x++)
			{
				DrawQuad(psLayer, psLayer->sCard.x + x * SWAY_QUAD, psLayer->sCard.y + y * SWAY_QUAD, masShifts.GetData(), masShifts.GetData(), iDepth);
			}
		}
		return;
	}

	MoveCorners(psLayer, pcSprings, iLayer, &sLeast, &sMost);
	mbMoved |= (psLayer->eHold <= SWH_Branches) && ((sLeast.x < -0.5f) || (sLeast.y < -0.5f) || (sMost.x > 0.5f) || (sMost.y > 0.5f));
	sFrom.Init(Greater(-SWAY_BESIDE, psLayer->sCard.x + (int32)floorf(sLeast.x)), Greater(-SWAY_ABOVE, psLayer->sCard.y + (int32)floorf(sLeast.y)));
	sQuads.Init((Lesser(msSize.x - SWAY_BESIDE, psLayer->sCard.x + psLayer->sSize.x + (int32)ceilf(sMost.x)) - sFrom.x + SWAY_QUAD - 1) / SWAY_QUAD,
				(Lesser(msSize.y - SWAY_ABOVE, psLayer->sCard.y + psLayer->sSize.y + (int32)ceilf(sMost.y)) - sFrom.y + SWAY_QUAD - 1) / SWAY_QUAD);
	masShifts.Resize((size)(sQuads.x + 1) * (sQuads.y + 1));
	for (y = 0; y <= sQuads.y; y++)
	{
		for (x = 0; x <= sQuads.x; x++)
		{
			*masShifts.Get((size)y * (sQuads.x + 1) + x) = FindShift((float32)(sFrom.x + x * SWAY_QUAD), (float32)(sFrom.y + y * SWAY_QUAD));
		}
	}
	for (y = 0; y < sQuads.y; y++)
	{
		for (x = 0; x < sQuads.x; x++)
		{
			DrawQuad(psLayer, sFrom.x + x * SWAY_QUAD, sFrom.y + y * SWAY_QUAD, masShifts.GetData() + (size)y * (sQuads.x + 1) + x, masShifts.GetData() + (size)(y + 1) * (sQuads.x + 1) + x, iDepth);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The left corners are the first of psAbove's and psBelow's, and the right ones the next.  The dark edge only goes where there's nothing yet.
// What hangs goes behind what it's swung behind, such as a pole of its line.
//
//////////////////////////////////////////////////////////////////////////
void CSwayPicture::DrawQuad(SSwayLayer* psLayer, int32 iLeft, int32 iTop, const SSwayShift* psAbove, const SSwayShift* psBelow, int32 iDepth)
{
	const int32*	piDepths;		//Of what's still, or NULL.
	const ARGB32*	psFrom;
	ARGB32*			psTo;
	uint16*			puiDepths;
	ARGB32			sPixel;
	float32			fDown;
	float32			fLeft;
	int32			iX;				//On the layer's card, in SWAY_PARTs, and
	int32			iY;
	int32			iNear;			//how much nearer it is.
	int32			iByX;			//What each of those goes up by for a pixel to the right.
	int32			iByY;
	int32			iByNear;
	int32			xFrom;
	int32			yFrom;
	int32			iPixelDepth;
	size			uiFrom;
	int32			i;
	int32			y;

	psFrom = psLayer->masPixels.GetData();
	piDepths = psLayer->maiDepths.IsEmpty() ? NULL : psLayer->maiDepths.GetData();
	for (y = 0; y < SWAY_QUAD; y++)
	{
		if ((iTop + y < -SWAY_ABOVE) || (iTop + y >= msSize.y - SWAY_ABOVE))
		{
			continue;
		}
		fDown = (float32)y / SWAY_QUAD;
		fLeft = psAbove[0].x + (psBelow[0].x - psAbove[0].x) * fDown;
		iByX = (int32)((psAbove[1].x + (psBelow[1].x - psAbove[1].x) * fDown - fLeft) * SWAY_PART / SWAY_QUAD) + SWAY_PART;
		iX = (int32)floorf((fLeft + 0.5f) * SWAY_PART) + (iLeft - psLayer->sCard.x) * SWAY_PART;
		fLeft = psAbove[0].y + (psBelow[0].y - psAbove[0].y) * fDown;
		iByY = (int32)((psAbove[1].y + (psBelow[1].y - psAbove[1].y) * fDown - fLeft) * SWAY_PART / SWAY_QUAD);
		iY = (int32)floorf((fLeft + 0.5f) * SWAY_PART) + (iTop + y - psLayer->sCard.y) * SWAY_PART;
		fLeft = psAbove[0].fNear + (psBelow[0].fNear - psAbove[0].fNear) * fDown;
		iByNear = (int32)((psAbove[1].fNear + (psBelow[1].fNear - psAbove[1].fNear) * fDown - fLeft) * SWAY_PART / SWAY_QUAD);
		iNear = (int32)(fLeft * SWAY_PART);
		psTo = masPixels.GetData() + (size)(iTop + y + SWAY_ABOVE) * msSize.x + iLeft + SWAY_BESIDE;
		puiDepths = mauiDepths.GetData() + (size)(iTop + y + SWAY_ABOVE) * msSize.x + iLeft + SWAY_BESIDE;
		for (i = 0; i < SWAY_QUAD; i++, iX += iByX, iY += iByY, iNear += iByNear)
		{
			xFrom = iX >> 16;
			yFrom = iY >> 16;
			if ((xFrom < 0) || (yFrom < 0) || (xFrom >= psLayer->sSize.x) || (yFrom >= psLayer->sSize.y) || (iLeft + i < -SWAY_BESIDE) || (iLeft + i >= msSize.x - SWAY_BESIDE))
			{
				continue;
			}
			uiFrom = (size)yFrom * psLayer->sSize.x + xFrom;
			sPixel = psFrom[uiFrom];
			if ((sPixel == COLOUR_CLEAR) || (IsSwayEdge(sPixel) && (psTo[i] != COLOUR_CLEAR)))
			{
				continue;
			}
			iPixelDepth = Greater(1, ((piDepths != NULL) ? piDepths[uiFrom] + SWAY_BEHIND + 1 : iDepth) + (iNear >> 16));
			if ((piDepths != NULL) && (psTo[i] != COLOUR_CLEAR) && (iPixelDepth + DEPTH_BEHIND < puiDepths[i]))
			{
				continue;
			}
			psTo[i] = sPixel;
			puiDepths[i] = (uint16)iPixelDepth;
		}
	}
}

