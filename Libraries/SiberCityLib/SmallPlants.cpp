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
	{PR_Weeds,		false,	false},
	{PR_TallWeeds,	false,	false},
	{PR_Reeds,		false,	true},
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
	SSwayLayer*	psLayer;
	SInt32Vec2	sSize;
	SInt32Vec2	sCorner;	//What's painted of the picture's, from the game cell's, on the screen.
	SInt32Vec2	sMiddle;
	float32		fHigh;		//In fine cells.
	float32		fAside;
	int32		iDepth;
	int32		x;
	int32		y;
	bool		bLong;
	bool		bWide;

	mpcPicture = &psPicture->cColours;
	mbScattered = psPlant->bScattered;
	sCorner = GetFineScreenPlace(SInt32Vec3(sHome.x, sHome.y, 0));
	sCorner += psPicture->sCorner;
	sMiddle = GetFineScreenPlace(SInt32Vec3(PATTERN_SIZE / 2, PATTERN_SIZE / 2, 0));
	if (!FindSides())
	{
		pcDest->Init(SInt32Vec2(0, 0), SFloat32Vec2(0.0f, 0.0f), 1.0f);
		return;
	}
	sSize.Init(miRight - miLeft, miFoot - miTop);
	sCorner += SInt32Vec2(miLeft, miTop);
	fHigh = (float32)(miFoot - miTop) / FINE_HEIGHT;
	bLong = !psPlant->bBush && (miFoot - miTop > PLANT_LONG);
	bWide = psPlant->bBush && (miRight - miLeft > PLANT_WIDE);

	pcDest->Init(sSize, SFloat32Vec2((float32)(sMiddle.x - sCorner.x), (float32)(sMiddle.y - sCorner.y)), fHigh);
	psLayer = pcDest->Add(SWH_Plant, SInt32Vec2(0, 0), sSize, sCorner);
	for (y = miTop; y < miFoot; y++)
	{
		for (x = miLeft; x < miRight; x++)
		{
			iDepth = (mpcPicture->Get(x, y) != COLOUR_CLEAR) ? pcDepths->Get(x, y) - 1 + (sHome.x + sHome.y) * DEPTH_UNITS : 0;
			*psLayer->masPixels.Get((size)(y - miTop) * sSize.x + x - miLeft) = mpcPicture->Get(x, y);
			psLayer->maiDepths.Add(&iDepth);
		}
	}
	SetCorners(psLayer, sMiddle.x - sCorner.x, bLong, bWide);
	fAside = bWide ? (float32)(miRight - miLeft) / 4.0f * PATTERN_SIZE / CELL_HALF_WIDTH / 2.0f : 0.0f;
	psLayer->sMiddle.Init(-fAside, fAside, bLong ? fHigh / 2.0f : fHigh);
	if (bLong || bWide)
	{
		psLayer = pcDest->Add(SWH_PlantPart, SInt32Vec2(0, 0), SInt32Vec2(0, 0), sCorner);
		psLayer->sJoint.Init(0.0f, 0.0f, bLong ? fHigh / 2.0f : 0.0f);
		psLayer->sMiddle.Init(fAside, -fAside, fHigh);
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
void CPlantCutter::SetCorners(SSwayLayer* psLayer, int32 iCornerX, bool bLong, bool bWide)
{
	SSwayCorner*	psCorner;
	float32			fHigh;		//Of the plant's 1, and
	float32			fBent;
	float32			fSide;		//how much it goes with the right side's spring.
	int32			iBend;
	int32			iColumn;
	int32			x;
	int32			y;

	iBend = FindBend();
	for (x = 0; x <= psLayer->sQuads.x; x++)
	{
		iColumn = x * SWAY_QUAD;
		fSide = ((float32)iColumn / (float32)(miRight - miLeft) - PLANT_SIDE) / (1.0f - 2.0f * PLANT_SIDE);
		fSide = fminf(1.0f, fmaxf(0.0f, fSide));
		for (y = 0; y <= psLayer->sQuads.y; y++)
		{
			psCorner = psLayer->masCorners.Get((size)y * (psLayer->sQuads.x + 1) + x);
			fHigh = fmaxf(0.0f, (float32)(iBend - miTop - y * SWAY_QUAD) / (float32)(iBend - miTop));
			fBent = powf(fHigh, PLANT_BEND);
			psCorner->fHigh = fHigh * (float32)(iBend - miTop) / FINE_HEIGHT;
			psCorner->fAcross = (float32)(iColumn - iCornerX) * PATTERN_SIZE / CELL_HALF_WIDTH;
			psCorner->fLean = 0.0f;
			psCorner->sFromJoint.Init(0.0f, 0.0f, psCorner->fHigh);
			psCorner->fWeight = fBent;
			psCorner->fPartWeight = 0.0f;
			if (bLong)
			{
				psCorner->fWeight = (fHigh <= 0.5f) ? powf(fHigh * 2.0f, PLANT_BEND) : 1.0f + PLANT_BEND * (fHigh * 2.0f - 1.0f);
				psCorner->fPartWeight = powf(fmaxf(0.0f, fHigh * 2.0f - 1.0f), PLANT_BEND);
			}
			else if (bWide)
			{
				psCorner->fWeight = fBent * (1.0f - fSide);
				psCorner->fPartWeight = fBent * fSide;
			}
		}
	}
}

