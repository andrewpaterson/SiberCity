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
#include "FlowerBeds.h"


#define BED_HALF_LONG		3.8f	//Its kerb's outside, from its middle, in fine cells: as PaintCity's model has it.
#define BED_HALF_WIDE		3.0f
#define BED_KERB			0.6f	//How wide that is.
#define BED_TOP				0.9f	//How high it and the earth are.
#define BED_BARE_ENDS		0.8f	//Nothing grows this near its corners at the left and the right.
#define BED_FLOWERS_HIGH	1.5f	//How high the flowers are over the earth.
#define KERB_COLOURED		26		//The kerb's greyer than this and
#define KERB_DARK			48		//lighter.
#define EARTH_REDDER		6		//Earth has this much more red than blue,
#define EARTH_COLOURED		40		//and isn't as strong a colour as this,
#define EARTH_LIGHT			100		//or as light.
#define EARTH_SHUFFLE		2654435761u


//////////////////////////////////////////////////////////////////////////
//
// pcDepths is the picture's.
//
//////////////////////////////////////////////////////////////////////////
void CFlowerBedCutter::Cut(CSwayView* pcDest, const SPropShape* psShape, uint8 uiTurn, SPropPicture* psPicture, CDepthPicture* pcDepths)
{
	SSwayLayer*	psLayer;

	if (!Begin(psPicture, pcDepths, psShape->asHomes[uiTurn]))
	{
		pcDest->Init(SInt32Vec2(0, 0), SFloat32Vec2(0.0f, 0.0f), BED_FLOWERS_HIGH);
		return;
	}
	msHalf.Init(BED_HALF_LONG, BED_HALF_WIDE);
	if (psShape->asSizes[uiTurn].x < psShape->asSizes[uiTurn].y)
	{
		msHalf.Init(BED_HALF_WIDE, BED_HALF_LONG);
	}
	masEarth.Init();
	FindEarth();
	pcDest->Init(GetSize(), SFloat32Vec2((float32)msMiddle.x, (float32)msMiddle.y), BED_FLOWERS_HIGH);
	AddCard(pcDest, SWH_Still, BDP_Bed);
	psLayer = AddCard(pcDest, SWH_Flowers, BDP_Flowers);
	if (psLayer != NULL)
	{
		psLayer->sMiddle.Init(0.0f, 0.0f, BED_FLOWERS_HIGH);
		SetCorners(psLayer);
	}
	masEarth.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a pixel of the picture would be, from the bed's middle in fine cells, if it were on the top of the kerb.  And the pixel that's at such a place.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CFlowerBedCutter::GetOnTop(int32 x, int32 y)
{
	float32	fAside;		//Along x less y, and
	float32	fDown;		//along both.

	fAside = ((float32)(x - miLeft - msMiddle.x) + 0.5f) * PATTERN_SIZE / CELL_HALF_WIDTH;
	fDown = ((float32)(y - miTop - msMiddle.y) + 0.5f + BED_TOP * FINE_HEIGHT) * PATTERN_SIZE / CELL_HALF_HEIGHT;
	return SFloat32Vec2((fDown + fAside) / 2.0f, (fDown - fAside) / 2.0f);
}
SInt32Vec2 CFlowerBedCutter::GetSeen(SFloat32Vec2 sOnTop)
{
	return SInt32Vec2(miLeft + msMiddle.x + (int32)floorf((sOnTop.x - sOnTop.y) * CELL_HALF_WIDTH / PATTERN_SIZE),
		miTop + msMiddle.y + (int32)floorf((sOnTop.x + sOnTop.y) * CELL_HALF_HEIGHT / PATTERN_SIZE - BED_TOP * FINE_HEIGHT));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's as far inside the kerb's outside as that on its two far sides.
//
//////////////////////////////////////////////////////////////////////////
bool CFlowerBedCutter::IsOnTop(SFloat32Vec2 sOnTop, float32 fInside) { return (sOnTop.x >= fInside - msHalf.x) && (sOnTop.y >= fInside - msHalf.y); }


//////////////////////////////////////////////////////////////////////////
//
// Nothing hides the two near sides of the kerb, as what grows behind them is farther up the screen.
//
//////////////////////////////////////////////////////////////////////////
bool CFlowerBedCutter::IsIn(int32 x, int32 y, int32 iPart)
{
	SFloat32Vec2	sOnTop;
	ARGB32			sColour;
	bool			bBed;

	sColour = mpcPicture->Get(x, y);
	if (sColour == COLOUR_CLEAR)
	{
		return false;
	}
	sOnTop = GetOnTop(x, y);
	if ((sOnTop.x > msHalf.x - BED_KERB) || (sOnTop.y > msHalf.y - BED_KERB) || (fabsf(sOnTop.x - sOnTop.y) > msHalf.x + msHalf.y - BED_BARE_ENDS))
	{
		bBed = true;
	}
	else if (IsOnTop(sOnTop, BED_KERB))
	{
		bBed = (Get8BitRedColour(sColour) >= Get8BitGreenColour(sColour)) && (Get8BitGreenColour(sColour) >= Get8BitBlueColour(sColour)) &&
			(Get8BitRedColour(sColour) >= Get8BitBlueColour(sColour) + EARTH_REDDER) && (GetSpread(sColour) < EARTH_COLOURED) && (GetBrightest(sColour) < EARTH_LIGHT);
	}
	else
	{
		bBed = IsOnTop(sOnTop, 0.0f) && (GetSpread(sColour) < KERB_COLOURED) && (GetBrightest(sColour) >= KERB_DARK);
	}
	return bBed == (iPart == BDP_Bed);
}


//////////////////////////////////////////////////////////////////////////
//
// The colours of what's seen of it.
//
//////////////////////////////////////////////////////////////////////////
void CFlowerBedCutter::FindEarth(void)
{
	SFloat32Vec2	sOnTop;
	ARGB32			sColour;
	int32			x;
	int32			y;

	for (y = miTop; y < miFoot; y++)
	{
		for (x = miLeft; x < miRight; x++)
		{
			sOnTop = GetOnTop(x, y);
			if (IsOnTop(sOnTop, BED_KERB) && (sOnTop.x <= msHalf.x - BED_KERB) && (sOnTop.y <= msHalf.y - BED_KERB) && IsIn(x, y, BDP_Bed))
			{
				sColour = mpcPicture->Get(x, y);
				masEarth.Add(&sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bed also has what the flowers hide of it.  Its place on the opposite side of the kerb is as far from the outside.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CFlowerBedCutter::GetPart(int32 x, int32 y, int32 iPart, int32* piDepth)
{
	SFloat32Vec2	sOnTop;
	SInt32Vec2		sSeen;

	if ((iPart != BDP_Bed) || !IsIn(x, y, BDP_Flowers))
	{
		return CPlantCard::GetPart(x, y, iPart, piDepth);
	}
	sOnTop = GetOnTop(x, y);
	if (!IsOnTop(sOnTop, 0.0f))
	{
		return COLOUR_CLEAR;
	}
	*piDepth = (int32)((sOnTop.x + sOnTop.y + (float32)PATTERN_SIZE) * DEPTH_UNITS);
	if (IsOnTop(sOnTop, BED_KERB) && !masEarth.IsEmpty())
	{
		return *masEarth.Get(((uint32)(y * mpcPicture->GetWidth() + x) * EARTH_SHUFFLE >> 8) % masEarth.NumElements());
	}
	sSeen = GetSeen(SFloat32Vec2(fminf(-sOnTop.x, msHalf.x - BED_KERB / 4.0f), fminf(-sOnTop.y, msHalf.y - BED_KERB / 4.0f)));
	return mpcPicture->Get(sSeen.x, sSeen.y);
}


//////////////////////////////////////////////////////////////////////////
//
// How high the flowers near there are over the earth, of the highest's 1.  They're all that moves by it.
//
//////////////////////////////////////////////////////////////////////////
float32 CFlowerBedCutter::GetHigh(int32 x, int32 y)
{
	float32	fHigh;
	float32	fDown;		//The foot of what's seen there, from the game cell's corner on the screen.
	int32	iFlowers;
	int32	iDown;
	int32	iAside;

	fHigh = 0.0f;
	iFlowers = 0;
	for (iDown = Greater(miTop, y - SWAY_QUAD); iDown < Lesser(miFoot, y + SWAY_QUAD); iDown++)
	{
		for (iAside = Greater(miLeft, x - SWAY_QUAD); iAside < Lesser(miRight, x + SWAY_QUAD); iAside++)
		{
			if (IsIn(iAside, iDown, BDP_Flowers) && (mpcDepths->Get(iAside, iDown) != 0))
			{
				fDown = (float32)(mpcDepths->Get(iAside, iDown) - 1 + miNearer) / DEPTH_UNITS * CELL_HALF_HEIGHT / PATTERN_SIZE;
				fHigh += fmaxf(0.0f, (fDown - (float32)(msCorner.y + iDown - miTop)) / FINE_HEIGHT - BED_TOP);
				iFlowers++;
			}
		}
	}
	return (iFlowers > 0) ? fminf(1.0f, fHigh / (float32)iFlowers / BED_FLOWERS_HIGH) : 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowerBedCutter::SetCorners(SSwayLayer* psLayer)
{
	SSwayCorner*	psCorner;
	int32			iColumn;	//From the bed's left and top.
	int32			iRow;
	int32			x;
	int32			y;

	for (y = 0; y <= psLayer->sQuads.y; y++)
	{
		for (x = 0; x <= psLayer->sQuads.x; x++)
		{
			psCorner = psLayer->masCorners.Get((size)y * (psLayer->sQuads.x + 1) + x);
			iColumn = psLayer->sCard.x + x * SWAY_QUAD;
			iRow = psLayer->sCard.y + y * SWAY_QUAD;
			psCorner->fWeight = GetHigh(miLeft + iColumn, miTop + iRow);
			psCorner->fHigh = (float32)(msMiddle.y - iRow) / FINE_HEIGHT;
			psCorner->fAcross = (float32)(iColumn - msMiddle.x) * PATTERN_SIZE / CELL_HALF_WIDTH;
			psCorner->sFromJoint.Init(0.0f, 0.0f, psCorner->fWeight * BED_FLOWERS_HIGH);
		}
	}
}

