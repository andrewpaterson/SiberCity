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
#include <stdio.h>
#include <string.h>
#include "BaseLib/TextParser.h"
#include "CityLayout.h"
#include "TreeLayerViews.h"


#define TREE_LAYER_NUMBERS		16			//On each line.
#define TREE_LAYER_LINE			160
#define TREE_LAYER_LEAST_REACH	12.0f		//From a layer's joint to its middle, in pixels: a nearer one would swing too wildly.
#define TREE_LAYER_FARTHEST		1.35f		//What's farther out than so many times that goes no farther sideways.
#define TREE_LAYER_BEND			1.4f		//More than 1, so that a branch bends more towards its end.
#define TREE_LAYER_SMOOTH		3			//The rows above and below that a row's movement is the mean of.


static const char* const gaszTreeHealths[] = {" lush", " well", " thin", " dying", " dead"};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayerPlaces::Init(void) { masPlaces.Init(); }
void CTreeLayerPlaces::Kill(void) { masPlaces.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreeLayerPlaces::IsRight(STreeLayerPlace* psPlace)
{
	return (psPlace->iTurn >= 0) && (psPlace->iTurn < TREE_LAYER_TURNS) && (psPlace->iLayer >= 0) && (psPlace->iLayer <= TREE_LAYER_GROUND) &&
		(psPlace->sSheet.x >= 0) && (psPlace->sSheet.y >= 0) && (psPlace->sSize.x > 0) && (psPlace->sSize.y > 0) &&
		(psPlace->sSheet.x + psPlace->sSize.x <= TREE_LAYER_SHEET) && (psPlace->sSheet.y + psPlace->sSize.y <= TREE_LAYER_SHEET);
}


//////////////////////////////////////////////////////////////////////////
//
// After a line that says what each number is, a line for each layer of each turn.  False if there's anything else, and then it has no layers.
//
//////////////////////////////////////////////////////////////////////////
bool CTreeLayerPlaces::Read(const char* szText)
{
	CTextParser		cParser;
	STreeLayerPlace	sPlace;
	float32			afNumbers[TREE_LAYER_NUMBERS];
	bool			bResult;
	int32			i;

	masPlaces.ReInit();
	cParser.Init(szText);
	cParser.FindEndOfLine();
	cParser.SkipWhitespace();
	bResult = true;
	while (bResult && !cParser.mbOutsideText)
	{
		for (i = 0; bResult && (i < TREE_LAYER_NUMBERS); i++)
		{
			bResult = cParser.GetFloat(&afNumbers[i]) == TRITRUE;
		}
		if (bResult)
		{
			sPlace.iTurn = (int32)afNumbers[0] - 1;
			sPlace.iLayer = (int32)afNumbers[1];
			sPlace.iDepth = (int32)afNumbers[2];
			sPlace.sJoint.Init(afNumbers[3], afNumbers[4]);
			sPlace.sMiddle.Init(afNumbers[5], afNumbers[6]);
			sPlace.iWeight = (int32)afNumbers[7];
			sPlace.sSheet.Init((int32)afNumbers[8], (int32)afNumbers[9]);
			sPlace.sSize.Init((int32)afNumbers[10], (int32)afNumbers[11]);
			sPlace.sPlace.Init((int32)afNumbers[12], (int32)afNumbers[13]);
			sPlace.sCorner.Init((int32)afNumbers[14], (int32)afNumbers[15]);
			bResult = IsRight(&sPlace);
			masPlaces.Add(&sPlace);
			cParser.SkipWhitespace();
		}
	}
	cParser.Kill();
	if (!bResult)
	{
		masPlaces.ReInit();
	}
	return bResult && (masPlaces.NumElements() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayerPlaces::Write(CChars* pszDest)
{
	STreeLayerPlace*	psPlace;
	char				szLine[TREE_LAYER_LINE];
	size				ui;

	pszDest->Append("turn layer depth joint-x joint-y middle-x middle-y weight sheet-x sheet-y wide high left top corner-x corner-y\n");
	for (ui = 0; ui < masPlaces.NumElements(); ui++)
	{
		psPlace = masPlaces.Get(ui);
		snprintf(szLine, TREE_LAYER_LINE, "%d %d %d %.1f %.1f %.1f %.1f %d %d %d %d %d %d %d %d %d\n", psPlace->iTurn + 1, psPlace->iLayer, psPlace->iDepth, psPlace->sJoint.x, psPlace->sJoint.y,
			psPlace->sMiddle.x, psPlace->sMiddle.y, psPlace->iWeight, psPlace->sSheet.x, psPlace->sSheet.y, psPlace->sSize.x, psPlace->sSize.y, psPlace->sPlace.x, psPlace->sPlace.y,
			psPlace->sCorner.x, psPlace->sCorner.y);
		pszDest->Append(szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayerPlaces::Add(STreeLayerPlace* psPlace) { masPlaces.Add(psPlace); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CTreeLayerPlaces::NumLayers(int32 iTurn)
{
	int32	iLayers;
	size	ui;

	iLayers = 0;
	for (ui = 0; ui < masPlaces.NumElements(); ui++)
	{
		if (masPlaces.Get(ui)->iTurn == iTurn)
		{
			iLayers++;
		}
	}
	return iLayers;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
STreeLayerPlace* CTreeLayerPlaces::Get(int32 iTurn, int32 iLayer)
{
	size	ui;

	for (ui = 0; ui < masPlaces.NumElements(); ui++)
	{
		if (masPlaces.Get(ui)->iTurn == iTurn)
		{
			if (iLayer == 0)
			{
				return masPlaces.Get(ui);
			}
			iLayer--;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayerView::Init(CTreeLayerPlaces* pcPlaces, CColourPicture* pcSheet, int32 iTurn)
{
	STreeLayerPicture*	psLayer;
	STreeLayerPlace*	psPlace;
	int32				i;

	masLayers.Init();
	msSize.Init(0, 0);
	for (i = 0; i < pcPlaces->NumLayers(iTurn); i++)
	{
		psPlace = pcPlaces->Get(iTurn, i);
		msSize.Init(Greater(msSize.x, psPlace->sPlace.x + psPlace->sSize.x), Greater(msSize.y, psPlace->sPlace.y + psPlace->sSize.y));
	}
	for (i = 0; i < pcPlaces->NumLayers(iTurn); i++)
	{
		psLayer = masLayers.Add();
		psLayer->sPlace = *pcPlaces->Get(iTurn, i);
		Cut(psLayer, pcSheet);
		FindSways(psLayer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayerView::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masLayers.NumElements(); ui++)
	{
		masLayers.Get(ui)->mafSways.Kill();
		masLayers.Get(ui)->cEdge.Kill();
		masLayers.Get(ui)->cColours.Kill();
	}
	masLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CTreeLayerView::NumLayers(void) const { return (int32)masLayers.NumElements(); }
STreeLayerPicture* CTreeLayerView::Get(int32 iLayer) { return masLayers.Get(iLayer); }
SInt32Vec2 CTreeLayerView::GetSize(void) const { return msSize; }


//////////////////////////////////////////////////////////////////////////
//
// Its edge is what's clear in it and next to what isn't, across or up and down.  The ground has none, and the trunk has none under it, as that would lift it
// off the ground.
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayerView::Cut(STreeLayerPicture* psLayer, CColourPicture* pcSheet)
{
	STreeLayerPlace*	psPlace;
	bool				bUnder;
	int32				x;
	int32				y;

	psPlace = &psLayer->sPlace;
	psLayer->cColours.Init(psPlace->sSize.x, psPlace->sSize.y);
	psLayer->cEdge.Init(psPlace->sSize.x + 2, psPlace->sSize.y + 2);
	for (y = 0; y < psPlace->sSize.y; y++)
	{
		for (x = 0; x < psPlace->sSize.x; x++)
		{
			psLayer->cColours.Set(x, y, pcSheet->Get(psPlace->iTurn * TREE_LAYER_SHEET + psPlace->sSheet.x + x, psPlace->sSheet.y + y));
		}
	}
	if (psPlace->iLayer == TREE_LAYER_GROUND)
	{
		return;
	}
	for (y = -1; y <= psPlace->sSize.y; y++)
	{
		for (x = -1; x <= psPlace->sSize.x; x++)
		{
			bUnder = (psPlace->iLayer != TREE_LAYER_TRUNK) && (psLayer->cColours.Get(x, y - 1) != COLOUR_CLEAR);
			if ((psLayer->cColours.Get(x, y) == COLOUR_CLEAR) && ((psLayer->cColours.Get(x - 1, y) != COLOUR_CLEAR) || (psLayer->cColours.Get(x + 1, y) != COLOUR_CLEAR) ||
				bUnder || (psLayer->cColours.Get(x, y + 1) != COLOUR_CLEAR)))
			{
				psLayer->cEdge.Set(x + 1, y + 1, TREE_LAYER_EDGE);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A row goes as far as its pixels would by themselves, on the whole.  One that has none goes as the nearest that has.  Rows next to each other are made
// alike, as a branch would be torn between two that aren't.
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayerView::FindSways(STreeLayerPicture* psLayer)
{
	CArrayTemplate<float32>	afRows;
	STreeLayerPlace*		psPlace;
	float32					fReach;
	float32					fAcross;
	float32					fDown;
	float32					fSum;
	int32					iPixels;
	int32					x;
	int32					y;
	int32					i;

	psPlace = &psLayer->sPlace;
	fAcross = psPlace->sMiddle.x - psPlace->sJoint.x;
	fDown = psPlace->sMiddle.y - psPlace->sJoint.y;
	fReach = fmaxf(TREE_LAYER_LEAST_REACH, sqrtf(fAcross * fAcross + fDown * fDown));
	afRows.Init();
	for (y = 0; y < psPlace->sSize.y; y++)
	{
		fSum = 0.0f;
		iPixels = 0;
		for (x = 0; x < psPlace->sSize.x; x++)
		{
			if (psLayer->cColours.Get(x, y) != COLOUR_CLEAR)
			{
				fAcross = psPlace->sPlace.x + x - psPlace->sJoint.x;
				fDown = psPlace->sPlace.y + y - psPlace->sJoint.y;
				fSum += powf(fminf(TREE_LAYER_FARTHEST, sqrtf(fAcross * fAcross + fDown * fDown) / fReach), TREE_LAYER_BEND);
				iPixels++;
			}
		}
		fSum = (iPixels > 0) ? fSum / iPixels : (y > 0) ? *afRows.Get(y - 1) : 0.0f;
		afRows.Add(&fSum);
	}

	psLayer->mafSways.Init();
	for (y = 0; y < msSize.y; y++)
	{
		fSum = 0.0f;
		for (i = -TREE_LAYER_SMOOTH; i <= TREE_LAYER_SMOOTH; i++)
		{
			fSum += *afRows.Get(Greater(0, Lesser(y + i - psPlace->sPlace.y, psPlace->sSize.y - 1)));
		}
		fSum /= TREE_LAYER_SMOOTH * 2 + 1;
		psLayer->mafSways.Add(&fSum);
	}
	afRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayerView::Draw(CColourPicture* pcDest)
{
	STreeLayerPicture*	psLayer;
	size				ui;

	for (ui = 0; ui < masLayers.NumElements(); ui++)
	{
		psLayer = masLayers.Get(ui);
		pcDest->Draw(&psLayer->cEdge, psLayer->sPlace.sPlace.x - 1, psLayer->sPlace.sPlace.y - 1);
	}
	for (ui = 0; ui < masLayers.NumElements(); ui++)
	{
		psLayer = masLayers.Get(ui);
		pcDest->Draw(&psLayer->cColours, psLayer->sPlace.sPlace.x, psLayer->sPlace.sPlace.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetTreeLayersName(CChars* pszDest, const char* szProp)
{
	const char*	szHealth;
	size		ui;

	pszDest->Init(szProp);
	for (ui = 0; ui < sizeof(gaszTreeHealths) / sizeof(gaszTreeHealths[0]); ui++)
	{
		szHealth = strstr(szProp, gaszTreeHealths[ui]);
		if (szHealth != NULL)
		{
			pszDest->Kill();
			pszDest->Init(szProp, 0, szHealth - szProp);
			pszDest->Append(szHealth + strlen(gaszTreeHealths[ui]));
			return;
		}
	}
}
