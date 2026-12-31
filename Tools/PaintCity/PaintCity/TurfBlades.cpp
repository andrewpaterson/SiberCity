/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "TurfBlades.h"


#define BLADE_CONTRAST		.2		//The least that a blade's lighter or darker than the ground, as the logarithm of how many times.
#define BLADE_DARKEST		2		//Added to both, or the darkest colours would all be blades.
#define FLOWER_STALK		5		//Pixels from a flower that's on no blade to its foot.
#define BLADE_PLACES		(BLADES_WIDTH * BLADES_HEIGHT)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::Init(int32 iLong)
{
	miLong = iLong;
	masPlaces = (SBladePlace*)malloc(BLADE_PLACES * sizeof(SBladePlace));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::Kill(void) { free(masPlaces); }
SBladePlace* CTurfBlades::Get(int32 x, int32 y) { return &masPlaces[(y + BLADES_ABOVE) * BLADES_WIDTH + x + BLADES_BESIDE]; }
bool CTurfBlades::IsOnSlab(int32 x, int32 y) { return fabs(x + .5 - SLAB_WIDE / 2) / 2 + fabs(y + .5 - SLAB_HIGH / 2) <= SLAB_HIGH / 2; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTurfBlades::IsBlade(int32 x, int32 y)
{
	SBladePlace*	psPlace;

	psPlace = Get(x, y);
	return fabs(log((GetLuminance(psPlace->sPainted) + BLADE_DARKEST) / (GetLuminance(psPlace->sPlain) + BLADE_DARKEST))) > BLADE_CONTRAST;
}


//////////////////////////////////////////////////////////////////////////
//
// All the places that are joined to iFirst, by a side or by a corner.
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::FindJoined(CArrayInt* paiJoined, int32 iFirst, bool* pabSeen)
{
	int32	iPlace;
	int32	iNear;
	int32	x;
	int32	y;
	size	ui;

	paiJoined->Add(iFirst);
	pabSeen[iFirst] = true;
	for (ui = 0; ui < paiJoined->NumElements(); ui++)
	{
		iPlace = paiJoined->GetValue(ui);
		for (y = iPlace / BLADES_WIDTH - 1; y <= iPlace / BLADES_WIDTH + 1; y++)
		{
			for (x = iPlace % BLADES_WIDTH - 1; x <= iPlace % BLADES_WIDTH + 1; x++)
			{
				iNear = y * BLADES_WIDTH + x;
				if ((x >= 0) && (y >= 0) && (x < BLADES_WIDTH) && (y < BLADES_HEIGHT) && !pabSeen[iNear] && IsBlade(x - BLADES_BESIDE, y - BLADES_ABOVE))
				{
					pabSeen[iNear] = true;
					paiJoined->Add(iNear);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Blades one over another are as many as fit in the rows that they have.
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::SetFeet(CArrayInt* paiJoined)
{
	int32	aiLowest[BLADES_HEIGHT];	//Of each blade from the lowest up, and
	int32	aiSum[BLADES_HEIGHT];		//the sum of how far across those in that row are, and
	int32	aiNum[BLADES_HEIGHT];		//how many they are.
	int32	iBottom;
	int32	iBlade;
	int32	iPass;
	int32	x;
	int32	y;
	size	ui;

	memset(aiLowest, 0, sizeof(aiLowest));
	memset(aiSum, 0, sizeof(aiSum));
	memset(aiNum, 0, sizeof(aiNum));
	iBottom = 0;
	for (ui = 0; ui < paiJoined->NumElements(); ui++)
	{
		iBottom = Greater(iBottom, paiJoined->GetValue(ui) / BLADES_WIDTH);
	}
	for (iPass = 0; iPass < 3; iPass++)
	{
		for (ui = 0; ui < paiJoined->NumElements(); ui++)
		{
			x = paiJoined->GetValue(ui) % BLADES_WIDTH;
			y = paiJoined->GetValue(ui) / BLADES_WIDTH;
			iBlade = (iBottom - y) / miLong;
			if (iPass == 0)
			{
				aiLowest[iBlade] = Greater(aiLowest[iBlade], y);
			}
			else if (iPass == 1)
			{
				aiSum[iBlade] += (y == aiLowest[iBlade]) ? x : 0;
				aiNum[iBlade] += (y == aiLowest[iBlade]) ? 1 : 0;
			}
			else
			{
				masPlaces[y * BLADES_WIDTH + x].iFootX = aiSum[iBlade] / aiNum[iBlade] - BLADES_BESIDE;
				masPlaces[y * BLADES_WIDTH + x].iFootY = aiLowest[iBlade] - BLADES_ABOVE;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A blade that's not the slab's is still one, as there's no blade in the ground under it.
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::Find(void)
{
	CArrayInt	aiJoined;
	bool		abSeen[BLADE_PLACES];
	int32		i;

	memset(abSeen, 0, sizeof(abSeen));
	for (i = 0; i < BLADE_PLACES; i++)
	{
		masPlaces[i].iFootX = BLADE_NOWHERE;
		masPlaces[i].iFootY = BLADE_NOWHERE;
	}
	for (i = 0; i < BLADE_PLACES; i++)
	{
		if (!abSeen[i] && IsBlade(i % BLADES_WIDTH - BLADES_BESIDE, i / BLADES_WIDTH - BLADES_ABOVE))
		{
			aiJoined.Init();
			FindJoined(&aiJoined, i, abSeen);
			SetFeet(&aiJoined);
			aiJoined.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::AddFlower(int32 x, int32 y, const SPaint& sPaint)
{
	SBladePlace*	psPlace;

	psPlace = Get(x, y);
	if ((psPlace->iFootY == BLADE_NOWHERE) || (psPlace->iFootY == y))
	{
		psPlace->iFootX = x;
		psPlace->iFootY = Lesser(y + FLOWER_STALK, SLAB_HIGH - 1);
	}
	psPlace->sPainted = sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
// What's painted but isn't different enough to be a blade is part of the ground.
//
//////////////////////////////////////////////////////////////////////////
SPaint CTurfBlades::GetGround(int32 x, int32 y)
{
	SBladePlace*	psPlace;

	psPlace = Get(x, y);
	return (psPlace->iFootY == BLADE_NOWHERE) ? psPlace->sPainted : psPlace->sPlain;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTurfBlades::Save(const char* szFileName)
{
	CSheet			cSheet;
	SBladePlace*	psPlace;
	bool			bResult;
	int32			x;
	int32			y;

	cSheet.Init(BLADES_WIDTH, 2 * BLADES_HEIGHT);
	for (y = -BLADES_ABOVE; y < SLAB_HIGH; y++)
	{
		for (x = -BLADES_BESIDE; x < SLAB_WIDE + BLADES_BESIDE; x++)
		{
			psPlace = Get(x, y);
			if ((psPlace->iFootY != BLADE_NOWHERE) && IsOnSlab(psPlace->iFootX, psPlace->iFootY) && Get(psPlace->iFootX, psPlace->iFootY)->bGreen && (abs(psPlace->iFootX - x) < BLADE_FOOT_MIDDLE))
			{
				cSheet.SetPaint(x + BLADES_BESIDE, y + BLADES_ABOVE, psPlace->sPainted);
				cSheet.SetPaint(x + BLADES_BESIDE, y + BLADES_ABOVE + BLADES_HEIGHT, Rgb(BLADE_FOOT_MIDDLE + psPlace->iFootX - x, psPlace->iFootY - y, miLong));
			}
		}
	}
	bResult = cSheet.SaveChanged(szFileName);
	cSheet.Kill();
	return bResult;
}

