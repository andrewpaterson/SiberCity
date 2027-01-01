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
#define STAKE_BLUER		8		//A stake's painted blue, and has this much more of it than of red.  It has more of it than of green too, which a dark leaf doesn't.
#define STAKE_FOOT		4		//One goes down to these last rows.


static const SSmallPlant gasSmallPlants[] =
{
	//					Hold			Scatter	Halves	Bare
	{PR_Weeds,			SWH_Plant,		false,	false,	false},
	{PR_TallWeeds,		SWH_Plant,		false,	true,	false},
	{PR_Reeds,			SWH_Plant,		true,	false,	false},
	{PR_SaplingWell,	SWH_Sapling,	false,	false,	false},
	{PR_SaplingThin,	SWH_Sapling,	false,	false,	false},
	{PR_SaplingDead,	SWH_Sapling,	false,	false,	true},
	{PR_BagPile,		SWH_Bags,		true,	false,	false},
	{PR_BagPile2,		SWH_Bags,		true,	false,	false},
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
	meHold = psPlant->eHold;
	mbScattered = psPlant->bScattered;
	mbHalves = psPlant->bHalves;
	if (!Begin(psPicture, pcDepths, sHome))
	{
		pcDest->Init(SInt32Vec2(0, 0), SFloat32Vec2(0.0f, 0.0f), 1.0f);
		return;
	}
	mbLong = ((GetSize().y > PLANT_LONG) && (meHold != SWH_Bags)) || (meHold == SWH_Sapling);
	miStakeTop = miFoot;
	mabStake.Init();
	if (meHold == SWH_Sapling)
	{
		FindStake();
	}

	pcDest->Init(GetSize(), SFloat32Vec2((float32)msMiddle.x, (float32)msMiddle.y), (float32)GetSize().y / FINE_HEIGHT);
	if (mbHalves)
	{
		mcHalves.Init(mpcPicture, miLeft, miTop, miRight, miFoot);
		AddLayers(pcDest, PLP_Plant);
		AddLayers(pcDest, PLP_Right);
		mcHalves.Kill();
	}
	else
	{
		AddLayers(pcDest, PLP_Plant);
	}
	if (miStakeTop < miFoot)
	{
		AddCard(pcDest, SWH_Still, PLP_Stake);
	}
	mabStake.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something's painted there of the part that's being cut out.
//
//////////////////////////////////////////////////////////////////////////
bool CPlantCutter::IsIn(int32 x, int32 y, int32 iPart)
{
	if ((mpcPicture->Get(x, y) == COLOUR_CLEAR) || (IsStake(x, y) != (iPart == PLP_Stake)))
	{
		return false;
	}
	return !mbHalves || (mcHalves.IsRight(x, y) == (iPart == PLP_Right));
}
bool CPlantCutter::IsStake(int32 x, int32 y)
{
	return !mabStake.IsEmpty() && (x >= 0) && (y >= 0) && (x < mpcPicture->GetWidth()) && (y < mpcPicture->GetHeight()) && *mabStake.Get((size)y * mpcPicture->GetWidth() + x);
}


//////////////////////////////////////////////////////////////////////////
//
// It's what's blue and joined to what's blue at the foot, with the tie, and any speck that's between two pixels of it.
//
//////////////////////////////////////////////////////////////////////////
void CPlantCutter::FindStake(void)
{
	CArrayTemplate<int32>	aiJoined;
	ARGB32					sColour;
	int32					iWidth;
	int32					iAt;
	int32					x;
	int32					y;
	int32					i;
	size					ui;

	iWidth = mpcPicture->GetWidth();
	mabStake.Resize((size)iWidth * mpcPicture->GetHeight());
	memset(mabStake.GetData(), 0, mabStake.NumElements() * sizeof(bool));
	aiJoined.Init();
	for (iAt = (miFoot - STAKE_FOOT) * iWidth; iAt < miFoot * iWidth; iAt++)
	{
		aiJoined.Add(&iAt);
	}
	for (ui = 0; ui < aiJoined.NumElements(); ui++)
	{
		x = *aiJoined.Get(ui) % iWidth;
		y = *aiJoined.Get(ui) / iWidth;
		sColour = mpcPicture->Get(x, y);
		if ((sColour == COLOUR_CLEAR) || IsStake(x, y) || ((int32)Get8BitBlueColour(sColour) - (int32)Get8BitRedColour(sColour) <= STAKE_BLUER) ||
			(Get8BitBlueColour(sColour) <= Get8BitGreenColour(sColour)))
		{
			continue;
		}
		*mabStake.Get((size)y * iWidth + x) = true;
		miStakeTop = Lesser(miStakeTop, y);
		for (i = 0; i < 9; i++)
		{
			iAt = (Greater(0, y + i / 3 - 1)) * iWidth + Lesser(iWidth - 1, Greater(0, x + i % 3 - 1));
			aiJoined.Add(&iAt);
		}
	}
	for (y = miStakeTop; y < miFoot; y++)
	{
		for (x = miLeft; x < miRight; x++)
		{
			if ((mpcPicture->Get(x, y) != COLOUR_CLEAR) && IsStake(x - 1, y) && IsStake(x + 1, y))
			{
				*mabStake.Get((size)y * iWidth + x) = true;
			}
		}
	}
	aiJoined.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The whole plant, or a half of it, and its other part if it has one.
//
//////////////////////////////////////////////////////////////////////////
void CPlantCutter::AddLayers(CSwayView* pcDest, EPlantPart ePart)
{
	SSwayLayer*	psLayer;
	float32		fHigh;		//In fine cells.
	float32		fMiddle;

	psLayer = AddCard(pcDest, meHold, ePart);
	if (psLayer == NULL)
	{
		return;
	}
	SetCorners(psLayer);
	fHigh = pcDest->GetHigh();
	fMiddle = mbHalves ? ((float32)psLayer->sCard.x + (float32)psLayer->sSize.x / 2.0f - (float32)msMiddle.x) * PATTERN_SIZE / CELL_HALF_WIDTH / 2.0f : 0.0f;
	psLayer->sMiddle.Init(fMiddle, -fMiddle, mbLong ? fHigh / 2.0f : fHigh);
	if (mbLong)
	{
		psLayer = pcDest->Add(SWH_PlantPart, SInt32Vec2(0, 0), SInt32Vec2(0, 0), msCorner);
		psLayer->sJoint.Init(0.0f, 0.0f, fHigh / 2.0f);
		psLayer->sMiddle.Init(fMiddle, -fMiddle, fHigh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The row that it bends from.  Stalks at the sides of a game cell come up farther up the screen than those in its middle, so it's the row that they do in on
// average.  It's one row for all of them, as stalks a pixel wide would break up if those next to each other bent from different ones.  A sapling is held by its stake.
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
		return miStakeTop;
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
	float32			fHigh;		//Of the plant's 1.
	int32			iBend;
	int32			iColumn;	//From the plant's left and top.
	int32			iRow;
	int32			x;
	int32			y;

	iBend = FindBend();
	for (x = 0; x <= psLayer->sQuads.x; x++)
	{
		iColumn = psLayer->sCard.x + x * SWAY_QUAD;
		for (y = 0; y <= psLayer->sQuads.y; y++)
		{
			psCorner = psLayer->masCorners.Get((size)y * (psLayer->sQuads.x + 1) + x);
			iRow = psLayer->sCard.y + y * SWAY_QUAD;
			fHigh = fmaxf(0.0f, (float32)(iBend - miTop - iRow) / (float32)(iBend - miTop));
			psCorner->fHigh = fHigh * (float32)(iBend - miTop) / FINE_HEIGHT;
			psCorner->fAcross = (float32)(iColumn - msMiddle.x) * PATTERN_SIZE / CELL_HALF_WIDTH;
			psCorner->fLean = 0.0f;
			psCorner->sFromJoint.Init(0.0f, 0.0f, psCorner->fHigh);
			psCorner->fWeight = powf(fHigh, PLANT_BEND);
			psCorner->fPartWeight = 0.0f;
			if (mbLong)
			{
				psCorner->fWeight = (fHigh <= 0.5f) ? powf(fHigh * 2.0f, PLANT_BEND) : 1.0f + PLANT_BEND * (fHigh * 2.0f - 1.0f);
				psCorner->fPartWeight = powf(fmaxf(0.0f, fHigh * 2.0f - 1.0f), PLANT_BEND);
			}
		}
	}
}

