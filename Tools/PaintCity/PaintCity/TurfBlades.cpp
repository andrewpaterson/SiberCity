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


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::Init(int32 iLong, int32 iWidth, int32 iHeight)
{
	miLong = iLong;
	miWidth = iWidth;
	miHeight = iHeight;
	miAcross = iWidth + 2 * BLADES_BESIDE;
	miDown = iHeight + BLADES_ABOVE;
	masPlaces = (SBladePlace*)malloc((size)miAcross * miDown * sizeof(SBladePlace));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::Kill(void) { free(masPlaces); }
SBladePlace* CTurfBlades::Get(int32 x, int32 y) { return &masPlaces[(y + BLADES_ABOVE) * miAcross + x + BLADES_BESIDE]; }
bool CTurfBlades::IsGrowing(SBladePlace* psPlace)
{
	SBladePlace*	psFoot;

	psFoot = (psPlace->iFootY == BLADE_NOWHERE) ? NULL : Get(psPlace->iFootX, psPlace->iFootY);
	return (psFoot != NULL) && psFoot->bOn && psFoot->bGreen;
}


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
		for (y = iPlace / miAcross - 1; y <= iPlace / miAcross + 1; y++)
		{
			for (x = iPlace % miAcross - 1; x <= iPlace % miAcross + 1; x++)
			{
				iNear = y * miAcross + x;
				if ((x >= 0) && (y >= 0) && (x < miAcross) && (y < miDown) && !pabSeen[iNear] && IsBlade(x - BLADES_BESIDE, y - BLADES_ABOVE))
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
	int32*	aiLowest;		//Of each blade from the lowest up, and
	int32*	aiSum;			//the sum of how far across those in that row are, and
	int32*	aiNum;			//how many they are.
	int32	iBottom;
	int32	iBlade;
	int32	iPass;
	int32	x;
	int32	y;
	size	ui;

	aiLowest = (int32*)calloc((size)3 * miDown, sizeof(int32));
	aiSum = aiLowest + miDown;
	aiNum = aiSum + miDown;
	iBottom = 0;
	for (ui = 0; ui < paiJoined->NumElements(); ui++)
	{
		iBottom = Greater(iBottom, paiJoined->GetValue(ui) / miAcross);
	}
	for (iPass = 0; iPass < 3; iPass++)
	{
		for (ui = 0; ui < paiJoined->NumElements(); ui++)
		{
			x = paiJoined->GetValue(ui) % miAcross;
			y = paiJoined->GetValue(ui) / miAcross;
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
				masPlaces[y * miAcross + x].iFootX = aiSum[iBlade] / aiNum[iBlade] - BLADES_BESIDE;
				masPlaces[y * miAcross + x].iFootY = aiLowest[iBlade] - BLADES_ABOVE;
			}
		}
	}
	free(aiLowest);
}


//////////////////////////////////////////////////////////////////////////
//
// A blade that's not the picture's own is still one, as there's no blade in the ground under it.
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::Find(void)
{
	CArrayInt	aiJoined;
	bool*		abSeen;
	int32		i;

	abSeen = (bool*)calloc((size)miAcross * miDown, sizeof(bool));
	for (i = 0; i < miAcross * miDown; i++)
	{
		masPlaces[i].iFootX = BLADE_NOWHERE;
		masPlaces[i].iFootY = BLADE_NOWHERE;
	}
	for (i = 0; i < miAcross * miDown; i++)
	{
		if (!abSeen[i] && IsBlade(i % miAcross - BLADES_BESIDE, i / miAcross - BLADES_ABOVE))
		{
			aiJoined.Init();
			FindJoined(&aiJoined, i, abSeen);
			SetFeet(&aiJoined);
			aiJoined.Kill();
		}
	}
	free(abSeen);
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
		psPlace->iFootY = Lesser(y + FLOWER_STALK, miHeight - 1);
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
// The part of the picture that's sSize from sFrom.  What's round that goes past the edges of what these are of where that's cut close.
//
//////////////////////////////////////////////////////////////////////////
void CTurfBlades::Draw(CSheet* pcSheet, int32 iLeft, SInt32Vec2 sFrom, SInt32Vec2 sSize)
{
	SBladePlace*	psPlace;
	int32			iDown;
	int32			xPlace;
	int32			yPlace;
	int32			x;
	int32			y;

	iDown = sSize.y + BLADES_ABOVE;
	for (y = 0; y < iDown; y++)
	{
		for (x = 0; x < sSize.x + 2 * BLADES_BESIDE; x++)
		{
			xPlace = sFrom.x + x - BLADES_BESIDE;
			yPlace = sFrom.y + y - BLADES_ABOVE;
			if ((xPlace < -BLADES_BESIDE) || (xPlace >= miWidth + BLADES_BESIDE) || (yPlace < -BLADES_ABOVE) || (yPlace >= miHeight))
			{
				continue;
			}
			psPlace = Get(xPlace, yPlace);
			if (IsGrowing(psPlace) && (abs(psPlace->iFootX - xPlace) < BLADE_FOOT_MIDDLE))
			{
				pcSheet->SetPaint(iLeft + x, y, psPlace->sPainted);
				pcSheet->SetPaint(iLeft + x, y + iDown, Rgb(BLADE_FOOT_MIDDLE + psPlace->iFootX - xPlace, psPlace->iFootY - yPlace, miLong));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTurfBlades::Save(const char* szFileName)
{
	CSheet	cSheet;
	bool	bResult;

	cSheet.Init(miAcross, 2 * miDown);
	Draw(&cSheet, 0, SInt32Vec2(0, 0), SInt32Vec2(miWidth, miHeight));
	bResult = cSheet.SaveChanged(szFileName);
	cSheet.Kill();
	return bResult;
}

