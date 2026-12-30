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
#include <math.h>
#include "BaseLib/IntegerHelper.h"
#include "Guide.h"
#include "SashDrawer.h"


#define SASH_FRAME_COLOUR	0x4d656e
#define SASH_GLASS_COLOUR	0x51707c		//The sky's in it.
#define SASH_GLASS_ALPHA	80
#define SASH_GLINT_ALPHA	130
#define SASH_FRAME			1.0f			//Pixels.
#define SASH_SWINGS			1.3f			//Radians, when it's open.
#define SASH_TILTS			0.7f
#define SASH_ACROSS_DEPTH	((float32)DEPTH_UNITS * PATTERN_SIZE / GLASS_WIDTH)		//Of a pixel along a wall,
#define SASH_UP_ACROSS		((float32)GLASS_WIDTH / PATTERN_SIZE / FINE_HEIGHT)		//and how many of those one up it is.
#define BAR_COLOUR			0x3a4448
#define BAR_EDGE_COLOUR		0x667680
#define BAR_EVERY			4
#define BAR_RAIL_IN			3				//From the window's top and its foot.


//A step on the screen, and how much nearer it goes.
struct SSashStep
{
	float32		x;
	float32		y;
	float32		fNear;
};


//A pixel to the right along a wall seen from outside, and one straight out from it, by ECitySide.
static const SSashStep	gasAlong[CS_Max] = {{-1.0f, -0.5f, -SASH_ACROSS_DEPTH}, {1.0f, -0.5f, -SASH_ACROSS_DEPTH}, {1.0f, 0.5f, SASH_ACROSS_DEPTH}, {-1.0f, 0.5f, SASH_ACROSS_DEPTH}};
static const SSashStep	gasOut[CS_Max] = {{1.0f, -0.5f, -SASH_ACROSS_DEPTH}, {1.0f, 0.5f, SASH_ACROSS_DEPTH}, {-1.0f, 0.5f, SASH_ACROSS_DEPTH}, {-1.0f, -0.5f, -SASH_ACROSS_DEPTH}};


//////////////////////////////////////////////////////////////////////////
//
// From any pixel of its glass, of a picture that's at sPlace on the area with its corner iDepth near.
//
//////////////////////////////////////////////////////////////////////////
void FindWallPlace(SWallPlace* psDest, const SGlassPixel* psPixel, SInt32Vec2 sPlace, int32 iDepth)
{
	const SSashStep*	psAlong;

	psAlong = &gasAlong[psPixel->uiSide];
	psDest->bThere = true;
	psDest->fX = (float32)(sPlace.x + psPixel->uiX) - psAlong->x * (float32)psPixel->uiAcross;
	psDest->fY = (float32)(sPlace.y + psPixel->uiY - psPixel->uiDown) - psAlong->y * (float32)psPixel->uiAcross;
	psDest->fDepth = (float32)(iDepth + psPixel->uiDepth) - psAlong->fNear * (float32)psPixel->uiAcross;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SSashStep AddSteps(const SSashStep* psFirst, float32 fFirst, const SSashStep* psSecond, float32 fSecond)
{
	SSashStep	sSum;

	sSum.x = psFirst->x * fFirst + psSecond->x * fSecond;
	sSum.y = psFirst->y * fFirst + psSecond->y * fSecond;
	sSum.fNear = psFirst->fNear * fFirst + psSecond->fNear * fSecond;
	return sSum;
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't seen through: the signs near it light it.  Those with no depth aren't there.
//
//////////////////////////////////////////////////////////////////////////
void PutSolid(const SAreaRows* psRows, CAreaGlow* pcGlow, ARGB32* pasColours, const int32* piDepths, int32 x, int32 y, int32 iWide)
{
	size	uiRow;
	int32	i;

	uiRow = (size)y * psRows->iWidth;
	pcGlow->LightPixels(pasColours, piDepths, x, y, iWide);
	for (i = 0; i < iWide; i++)
	{
		if (piDepths[i] >= 0)
		{
			psRows->puiColours[uiRow + (size)(x + i)] = GetOrderedColour(pasColours[i], psRows->bBlueFirst);
			psRows->piDepths[uiRow + (size)(x + i)] = piDepths[i];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How a place on a sash looks, which is fWide by fHigh.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetSashColour(float32 fAcross, float32 fDown, float32 fWide, float32 fHigh)
{
	float32	fGlint;

	if ((fAcross < SASH_FRAME) || (fDown < SASH_FRAME) || (fAcross >= fWide - SASH_FRAME) || (fDown >= fHigh - SASH_FRAME))
	{
		return GetColour(SASH_FRAME_COLOUR);
	}
	fGlint = fAcross + fDown * 0.5f - fWide * 0.7f;
	return SetAlpha(GetColour(SASH_GLASS_COLOUR), ((fGlint >= 0.0f) && (fGlint < 2.0f)) ? SASH_GLINT_ALPHA : SASH_GLASS_ALPHA);
}


//////////////////////////////////////////////////////////////////////////
//
// One that swings turns on its side that's nearer whoever's looking, so that it's never seen edge on, and one that tilts turns on its top.  Each pixel
// of the area is looked up on it, so that it has no holes.
//
//////////////////////////////////////////////////////////////////////////
void DrawSash(const SAreaRows* psRows, CAreaGlow* pcGlow, const SOpenSash* psSash)
{
	ARGB32				asColours[GLOW_PIXELS];
	int32				aiDepths[GLOW_PIXELS];
	const SPaneBox*		psPane;
	const SSashStep*	psAlong;
	SSashStep			sDown;
	SSashStep			sAcross;		//From where it turns, or from its left.
	SSashStep			sCorner;		//Where it turns, at its top.
	ARGB32				sColour;
	float32				fTurned;
	float32				fWide;
	float32				fHigh;
	float32				fWay;
	float32				fOf;
	float32				fA;
	float32				fD;
	size				uiAt;
	int32				iLeft;
	int32				iRight;
	int32				iTop;
	int32				iEnd;
	int32				iDepth;
	int32				x;
	int32				y;
	bool				bSolid;

	if (!psSash->sWall.bThere || (psSash->iOpen <= 0))
	{
		return;
	}
	psPane = &psSash->sOpening.sPane;
	psAlong = &gasAlong[psSash->eSide];
	fWide = (float32)(psPane->iRight - psPane->iLeft);
	fHigh = (float32)(psPane->iEnd - psPane->iTop);
	sDown.x = 0.0f;
	sDown.y = 1.0f;
	sDown.fNear = 0.0f;
	fWay = 1.0f;
	sAcross = *psAlong;
	if (psSash->sOpening.eOpens == WN_Tilts)
	{
		fTurned = SASH_TILTS * (float32)psSash->iOpen / WINDOW_OPEN;
		sDown = AddSteps(&sDown, cosf(fTurned), &gasOut[psSash->eSide], sinf(fTurned) * SASH_UP_ACROSS);
	}
	else
	{
		fTurned = SASH_SWINGS * (float32)psSash->iOpen / WINDOW_OPEN;
		fWay = ((psSash->eSide == CS_South) || (psSash->eSide == CS_North)) ? -1.0f : 1.0f;
		sAcross = AddSteps(psAlong, cosf(fTurned) * fWay, &gasOut[psSash->eSide], sinf(fTurned));
	}
	fA = (fWay > 0.0f) ? (float32)psPane->iLeft : (float32)psPane->iRight - 1.0f;
	sCorner.x = psSash->sWall.fX + psAlong->x * fA;
	sCorner.y = psSash->sWall.fY + psAlong->y * fA + (float32)psPane->iTop;
	sCorner.fNear = psSash->sWall.fDepth + psAlong->fNear * fA;

	fOf = sAcross.x * sDown.y - sAcross.y * sDown.x;
	if (fabsf(fOf) < 0.01f)
	{
		return;
	}
	iLeft = (int32)floorf(sCorner.x + fminf(0.0f, sAcross.x * fWide) + fminf(0.0f, sDown.x * fHigh));
	iRight = (int32)ceilf(sCorner.x + fmaxf(0.0f, sAcross.x * fWide) + fmaxf(0.0f, sDown.x * fHigh)) + 1;
	iTop = (int32)floorf(sCorner.y + fminf(0.0f, sAcross.y * fWide) + fminf(0.0f, sDown.y * fHigh));
	iEnd = (int32)ceilf(sCorner.y + fmaxf(0.0f, sAcross.y * fWide) + fmaxf(0.0f, sDown.y * fHigh)) + 1;
	iLeft = Greater(iLeft, 0);
	iRight = Lesser(Lesser(iRight, psRows->iWidth), iLeft + GLOW_PIXELS);
	for (y = Greater(iTop, psRows->iTop); y < Lesser(iEnd, psRows->iEnd); y++)
	{
		bSolid = false;
		for (x = iLeft; x < iRight; x++)
		{
			aiDepths[x - iLeft] = -1;
			fA = (((float32)x - sCorner.x) * sDown.y - ((float32)y - sCorner.y) * sDown.x) / fOf;
			fD = (((float32)y - sCorner.y) * sAcross.x - ((float32)x - sCorner.x) * sAcross.y) / fOf;
			if ((fA < 0.0f) || (fD < 0.0f) || (fA >= fWide) || (fD >= fHigh))
			{
				continue;
			}
			iDepth = (int32)(sCorner.fNear + sAcross.fNear * fA + sDown.fNear * fD);
			uiAt = (size)y * psRows->iWidth + (size)x;
			if (iDepth < psRows->piDepths[uiAt])
			{
				continue;
			}
			sColour = GetSashColour(fA, fD, fWide, fHigh);
			if (Get8BitAlphaColour(sColour) == 255)
			{
				asColours[x - iLeft] = sColour;
				aiDepths[x - iLeft] = Greater(iDepth, 0);
				bSolid = true;
			}
			else
			{
				psRows->puiColours[uiAt] = MixColour(GetOrderedColour(sColour, psRows->bBlueFirst), psRows->puiColours[uiAt]);
			}
		}
		if (bSolid)
		{
			PutSolid(psRows, pcGlow, asColours, aiDepths, iLeft, y, iRight - iLeft);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A place on a window whose left half has slid some way over its right half: clear where there's no glass left, and sGlass over itself where there are both.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetSlidAt(const SPaneBox* psPane, int32 iOpen, int32 iAcross, int32 iDown, ARGB32 sGlass)
{
	int32	iHalf;
	int32	iSlid;
	bool	bSlid;
	bool	bStill;

	iHalf = (psPane->iRight - psPane->iLeft) / 2;
	iSlid = iAcross - psPane->iLeft - iHalf * iOpen / WINDOW_OPEN;
	if ((iSlid == 0) || (iSlid == iHalf - 1) || (iAcross == psPane->iLeft + iHalf))
	{
		return GetColour(SASH_FRAME_COLOUR);
	}
	bSlid = (iSlid > 0) && (iSlid < iHalf);
	bStill = iAcross > psPane->iLeft + iHalf;
	if (bSlid && bStill)
	{
		return SetAlpha(sGlass, 255 - (255 - Get8BitAlphaColour(sGlass)) * (255 - Get8BitAlphaColour(sGlass)) / 255);
	}
	return (bSlid || bStill) ? sGlass : COLOUR_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// What burglar bars are at a place on a window, or COLOUR_CLEAR between them.  They're upright, on a rail near the top and one near the foot.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetBarAt(const SGlazing* psGlazing, int32 iAcross, int32 iDown)
{
	const SGlassBox*	psBox;
	int32				i;

	for (i = 0; i < psGlazing->uiBoxes; i++)
	{
		psBox = &psGlazing->asBoxes[i];
		if ((iAcross < psBox->uiLeft) || (iAcross >= psBox->uiRight) || (iDown < psBox->uiTop) || (iDown >= psBox->uiEnd))
		{
			continue;
		}
		if ((iDown == psBox->uiTop + BAR_RAIL_IN) || (iDown == psBox->uiEnd - 1 - BAR_RAIL_IN))
		{
			return GetColour(BAR_EDGE_COLOUR);
		}
		return ((iAcross - psBox->uiLeft) % BAR_EVERY == BAR_EVERY / 2) ? GetColour(BAR_COLOUR) : COLOUR_CLEAR;
	}
	return COLOUR_CLEAR;
}

