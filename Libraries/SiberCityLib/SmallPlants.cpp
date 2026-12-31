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
#include "CityLayout.h"
#include "SmallPlants.h"


#define PLANT_BEND		1.5f	//More than 1, so that it bends more the higher it is.
#define PLANT_SIDE		0.25f	//How much of each side of a wide bush goes with only that side's spring.


static const SSmallPlant gasSmallPlants[] =
{
	{PR_Weeds,		false,	false,	false},
	{PR_TallWeeds,	false,	false,	true},
	{PR_Reeds,		false,	true,	false},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size NumSmallPlants(void) { return sizeof(gasSmallPlants) / sizeof(SSmallPlant); }
const SSmallPlant* GetSmallPlant(size uiPlant) { return &gasSmallPlants[uiPlant]; }


//////////////////////////////////////////////////////////////////////////
//
// pcDepths is the picture's.  sHome is where the prop is in its game cell.
//
//////////////////////////////////////////////////////////////////////////
void CPlantCutter::Cut(CSwayView* pcDest, const SSmallPlant* psPlant, SPropPicture* psPicture, CDepthPicture* pcDepths, SInt32Vec2 sHome)
{
	SInt32Vec2	sSize;

	mpcPicture = &psPicture->cColours;
	mpcDepths = pcDepths;
	mbScattered = psPlant->bScattered;
	mbHalves = psPlant->bHalves;
	miNearer = (sHome.x + sHome.y) * DEPTH_UNITS;
	msCorner = GetFineScreenPlace(SInt32Vec3(sHome.x, sHome.y, 0));
	msCorner += psPicture->sCorner;
	msMiddle = GetFineScreenPlace(SInt32Vec3(PATTERN_SIZE / 2, PATTERN_SIZE / 2, 0));
	if (!FindSides())
	{
		pcDest->Init(SInt32Vec2(0, 0), SFloat32Vec2(0.0f, 0.0f), 1.0f);
		return;
	}
	sSize.Init(miRight - miLeft, miFoot - miTop);
	msCorner += SInt32Vec2(miLeft, miTop);
	msMiddle -= msCorner;
	mbLong = !psPlant->bBush && (sSize.y > PLANT_LONG);
	mbWide = psPlant->bBush && (sSize.x > PLANT_WIDE);

	pcDest->Init(sSize, SFloat32Vec2((float32)msMiddle.x, (float32)msMiddle.y), (float32)sSize.y / FINE_HEIGHT);
	if (!mbHalves)
	{
		AddLayers(pcDest, false);
		return;
	}
	mcHalves.Init(mpcPicture, miLeft, miTop, miRight, miFoot);
	AddLayers(pcDest, false);
	AddLayers(pcDest, true);
	mcHalves.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something's painted there of the half that's being cut out, or of the plant if it isn't in halves.
//
//////////////////////////////////////////////////////////////////////////
bool CPlantCutter::IsIn(int32 x, int32 y, bool bRight) { return (mpcPicture->Get(x, y) != COLOUR_CLEAR) && (!mbHalves || (mcHalves.IsRight(x, y) == bRight)); }


//////////////////////////////////////////////////////////////////////////
//
// The whole plant, or a half of it, on a card that's no larger than it has to be, and its other part if it has one.
//
//////////////////////////////////////////////////////////////////////////
void CPlantCutter::AddLayers(CSwayView* pcDest, bool bRight)
{
	SSwayLayer*	psLayer;
	SInt32Vec2	sCard;		//Its left and top, from the plant's.
	SInt32Vec2	sEnd;
	float32		fHigh;		//In fine cells.
	float32		fAside;
	float32		fMiddle;
	int32		iDepth;
	int32		x;
	int32		y;

	sCard.Init(miRight - miLeft, miFoot - miTop);
	sEnd.Init(0, 0);
	for (y = 0; y < miFoot - miTop; y++)
	{
		for (x = 0; x < miRight - miLeft; x++)
		{
			if (IsIn(miLeft + x, miTop + y, bRight))
			{
				sCard.Init(Lesser(sCard.x, x), Lesser(sCard.y, y));
				sEnd.Init(Greater(sEnd.x, x + 1), Greater(sEnd.y, y + 1));
			}
		}
	}
	if (sEnd.x == 0)
	{
		return;
	}

	psLayer = pcDest->Add(SWH_Plant, sCard, SInt32Vec2(sEnd.x - sCard.x, sEnd.y - sCard.y), msCorner);
	for (y = sCard.y; y < sEnd.y; y++)
	{
		for (x = sCard.x; x < sEnd.x; x++)
		{
			iDepth = 0;
			if (IsIn(miLeft + x, miTop + y, bRight))
			{
				iDepth = mpcDepths->Get(miLeft + x, miTop + y) - 1 + miNearer;
				*psLayer->masPixels.Get((size)(y - sCard.y) * psLayer->sSize.x + x - sCard.x) = mpcPicture->Get(miLeft + x, miTop + y);
			}
			psLayer->maiDepths.Add(&iDepth);
		}
	}
	SetCorners(psLayer);
	fHigh = pcDest->GetHigh();
	fAside = mbWide ? (float32)(miRight - miLeft) / 4.0f * PATTERN_SIZE / CELL_HALF_WIDTH / 2.0f : 0.0f;
	fMiddle = mbHalves ? ((float32)(sCard.x + sEnd.x) / 2.0f - (float32)msMiddle.x) * PATTERN_SIZE / CELL_HALF_WIDTH / 2.0f : 0.0f;
	psLayer->sMiddle.Init(fMiddle - fAside, fAside - fMiddle, mbLong ? fHigh / 2.0f : fHigh);
	if (mbLong || mbWide)
	{
		psLayer = pcDest->Add(SWH_PlantPart, SInt32Vec2(0, 0), SInt32Vec2(0, 0), msCorner);
		psLayer->sJoint.Init(0.0f, 0.0f, mbLong ? fHigh / 2.0f : 0.0f);
		psLayer->sMiddle.Init(fMiddle + fAside, -fAside - fMiddle, fHigh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's nothing on the picture.
//
//////////////////////////////////////////////////////////////////////////
bool CPlantCutter::FindSides(void)
{
	int32	x;
	int32	y;

	miTop = mpcPicture->GetHeight();
	miFoot = 0;
	miLeft = mpcPicture->GetWidth();
	miRight = 0;
	for (y = 0; y < mpcPicture->GetHeight(); y++)
	{
		for (x = 0; x < mpcPicture->GetWidth(); x++)
		{
			if (mpcPicture->Get(x, y) != COLOUR_CLEAR)
			{
				miTop = Lesser(miTop, y);
				miFoot = Greater(miFoot, y + 1);
				miLeft = Lesser(miLeft, x);
				miRight = Greater(miRight, x + 1);
			}
		}
	}
	return miFoot > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The row that it bends from.  Stalks at the sides of a game cell come up farther up the screen than those in its middle, so it's the row that they do in on
// average.  It's one row for all of them, as stalks a pixel wide would break up if those next to each other bent from different ones.
//
//////////////////////////////////////////////////////////////////////////
int32 CPlantCutter::FindBend(void)
{
	int32	iColumns;
	int32	iFeet;
	int32	x;
	int32	y;

	if (!mbScattered)
	{
		return miFoot;
	}
	iColumns = 0;
	iFeet = 0;
	for (x = miLeft; x < miRight; x++)
	{
		for (y = miFoot - 1; (y >= miTop) && (mpcPicture->Get(x, y) == COLOUR_CLEAR); y--)
		{
		}
		if (y >= miTop)
		{
			iColumns++;
			iFeet += y + 1;
		}
	}
	return iFeet / iColumns;
}


//////////////////////////////////////////////////////////////////////////
//
// fWeight is how much of the first spring's movement is seen at a corner, and fPartWeight the second's.  The upper part of a long plant goes straight on
// from the lower one's end, and bends from there.
//
//////////////////////////////////////////////////////////////////////////
void CPlantCutter::SetCorners(SSwayLayer* psLayer)
{
	SSwayCorner*	psCorner;
	float32			fHigh;		//Of the plant's 1, and
	float32			fBent;
	float32			fSide;		//how much it goes with the right side's spring.
	int32			iBend;
	int32			iColumn;	//From the plant's left and top.
	int32			iRow;
	int32			x;
	int32			y;

	iBend = FindBend();
	for (x = 0; x <= psLayer->sQuads.x; x++)
	{
		iColumn = psLayer->sCard.x + x * SWAY_QUAD;
		fSide = ((float32)iColumn / (float32)(miRight - miLeft) - PLANT_SIDE) / (1.0f - 2.0f * PLANT_SIDE);
		fSide = fminf(1.0f, fmaxf(0.0f, fSide));
		for (y = 0; y <= psLayer->sQuads.y; y++)
		{
			psCorner = psLayer->masCorners.Get((size)y * (psLayer->sQuads.x + 1) + x);
			iRow = psLayer->sCard.y + y * SWAY_QUAD;
			fHigh = fmaxf(0.0f, (float32)(iBend - miTop - iRow) / (float32)(iBend - miTop));
			fBent = powf(fHigh, PLANT_BEND);
			psCorner->fHigh = fHigh * (float32)(iBend - miTop) / FINE_HEIGHT;
			psCorner->fAcross = (float32)(iColumn - msMiddle.x) * PATTERN_SIZE / CELL_HALF_WIDTH;
			psCorner->fLean = 0.0f;
			psCorner->sFromJoint.Init(0.0f, 0.0f, psCorner->fHigh);
			psCorner->fWeight = fBent;
			psCorner->fPartWeight = 0.0f;
			if (mbLong)
			{
				psCorner->fWeight = (fHigh <= 0.5f) ? powf(fHigh * 2.0f, PLANT_BEND) : 1.0f + PLANT_BEND * (fHigh * 2.0f - 1.0f);
				psCorner->fPartWeight = powf(fmaxf(0.0f, fHigh * 2.0f - 1.0f), PLANT_BEND);
			}
			else if (mbWide)
			{
				psCorner->fWeight = fBent * (1.0f - fSide);
				psCorner->fPartWeight = fBent * fSide;
			}
		}
	}
}

