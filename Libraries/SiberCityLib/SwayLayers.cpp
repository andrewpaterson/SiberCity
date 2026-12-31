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
#include "CityNumbers.h"
#include "SwayLayers.h"


#define SWAY_NUMBERS		18			//On each line.
#define SWAY_LINE			176
#define SWAY_ROOTS			12			//How high up a trunk its roots go at the most, in pixels.
#define SWAY_FARTHEST		1.35f		//What's farther out than so many times that goes no farther sideways.
#define SWAY_BEND			1.4f		//More than 1, so that a branch bends more towards its end.
#define SWAY_LEAST_ACROSS	10.0f		//Pixels from its joint that a branch gets as near as its middle in, at the least, if it comes straight towards us.
#define SWAY_EDGE_OPAQUE	0xfe000000	//In place of COLOUR_OPAQUE, for what's edge.


static const char* const gaszTreeHealths[] = {" lush", " well", " thin", " dying", " dead"};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsSwayPainted(ARGB32 sPixel) { return (sPixel != COLOUR_CLEAR) && !IsSwayEdge(sPixel); }


//////////////////////////////////////////////////////////////////////////
//
// The part of the trunk's lean that's seen at a height: more the higher it is, as a trunk bends.
//
//////////////////////////////////////////////////////////////////////////
float32 GetSwayLean(float32 fHigh, float32 fHighest)
{
	float32	fUp;

	fUp = fmaxf(0.0f, fHigh / fHighest);
	return fUp * fUp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwayPlaces::Init(void) { masPlaces.Init(); }
void CSwayPlaces::Kill(void) { masPlaces.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSwayPlaces::IsRight(SSwayPlace* psPlace)
{
	return (psPlace->iTurn >= 0) && (psPlace->iTurn < SWAY_TURNS) && (psPlace->iLayer >= 0) && (psPlace->iLayer <= SWAY_STILL) &&
		(psPlace->sSheet.x >= 0) && (psPlace->sSheet.y >= 0) && (psPlace->sSize.x > 0) && (psPlace->sSize.y > 0) &&
		(psPlace->sSheet.x + psPlace->sSize.x <= SWAY_SHEET_WIDEST) && (psPlace->sSheet.y + psPlace->sSize.y <= SWAY_SHEET);
}


//////////////////////////////////////////////////////////////////////////
//
// After a line that says what each number is, a line for each layer of each turn.  False if there's anything else, and then it has no layers.
//
//////////////////////////////////////////////////////////////////////////
bool CSwayPlaces::Read(const char* szText)
{
	CTextParser		cParser;
	SSwayPlace	sPlace;
	float32			afNumbers[SWAY_NUMBERS];
	bool			bResult;
	int32			i;

	masPlaces.ReInit();
	cParser.Init(szText);
	cParser.FindEndOfLine();
	cParser.SkipWhitespace();
	bResult = true;
	while (bResult && !cParser.mbOutsideText)
	{
		for (i = 0; bResult && (i < SWAY_NUMBERS); i++)
		{
			bResult = cParser.GetFloat(&afNumbers[i]) == TRITRUE;
		}
		if (bResult)
		{
			sPlace.iTurn = (int32)afNumbers[0] - 1;
			sPlace.iLayer = (int32)afNumbers[1];
			sPlace.iDepth = (int32)afNumbers[2];
			sPlace.sJoint.Init(afNumbers[3], afNumbers[4]);
			sPlace.fJointNear = afNumbers[5];
			sPlace.sMiddle.Init(afNumbers[6], afNumbers[7]);
			sPlace.fMiddleNear = afNumbers[8];
			sPlace.iWeight = (int32)afNumbers[9];
			sPlace.sSheet.Init((int32)afNumbers[10], (int32)afNumbers[11]);
			sPlace.sSize.Init((int32)afNumbers[12], (int32)afNumbers[13]);
			sPlace.sPlace.Init((int32)afNumbers[14], (int32)afNumbers[15]);
			sPlace.sCorner.Init((int32)afNumbers[16], (int32)afNumbers[17]);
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
void CSwayPlaces::Write(CChars* pszDest)
{
	SSwayPlace*	psPlace;
	char				szLine[SWAY_LINE];
	size				ui;

	pszDest->Append("turn layer depth joint-x joint-y joint-near middle-x middle-y middle-near weight sheet-x sheet-y wide high left top corner-x corner-y\n");
	for (ui = 0; ui < masPlaces.NumElements(); ui++)
	{
		psPlace = masPlaces.Get(ui);
		snprintf(szLine, SWAY_LINE, "%d %d %d %.1f %.1f %.1f %.1f %.1f %.1f %d %d %d %d %d %d %d %d %d\n", psPlace->iTurn + 1, psPlace->iLayer, psPlace->iDepth,
			psPlace->sJoint.x, psPlace->sJoint.y, psPlace->fJointNear, psPlace->sMiddle.x, psPlace->sMiddle.y, psPlace->fMiddleNear, psPlace->iWeight, psPlace->sSheet.x, psPlace->sSheet.y,
			psPlace->sSize.x, psPlace->sSize.y, psPlace->sPlace.x, psPlace->sPlace.y, psPlace->sCorner.x, psPlace->sCorner.y);
		pszDest->Append(szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSwayPlaces::GetSheetWide(void)
{
	int32	iRight;
	size	ui;

	iRight = 1;
	for (ui = 0; ui < masPlaces.NumElements(); ui++)
	{
		iRight = Greater(iRight, masPlaces.Get(ui)->sSheet.x + masPlaces.Get(ui)->sSize.x);
	}
	return (iRight + SWAY_SHEET - 1) / SWAY_SHEET * SWAY_SHEET;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwayPlaces::Add(SSwayPlace* psPlace) { masPlaces.Add(psPlace); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSwayPlaces::NumLayers(int32 iTurn)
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
SSwayPlace* CSwayPlaces::Get(int32 iTurn, int32 iLayer)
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
bool IsSwayEdge(ARGB32 sPixel) { return (sPixel & COLOUR_OPAQUE) == SWAY_EDGE_OPAQUE; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SSwayLayer::IsSwinging(void) const { return (eHold != SWH_Still) && (eHold != SWH_Trunk); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwayView::Init(CSwayPlaces* pcPlaces, CColourPicture* pcSheet, int32 iTurn)
{
	SSwayLayer*	psLayer;
	SSwayPlace*	psPlace;
	int32		i;

	masLayers.Init();
	msSize.Init(0, 0);
	for (i = 0; i < pcPlaces->NumLayers(iTurn); i++)
	{
		psPlace = pcPlaces->Get(iTurn, i);
		msSize.Init(Greater(msSize.x, psPlace->sPlace.x + psPlace->sSize.x), Greater(msSize.y, psPlace->sPlace.y + psPlace->sSize.y));
		psLayer = masLayers.Add();
		psLayer->sPlace = *psPlace;
		psLayer->eHold = (psPlace->iLayer == SWAY_STILL) ? SWH_Still : ((psPlace->iLayer == SWAY_TRUNK) ? SWH_Trunk : SWH_Branches);
		psLayer->sStiff.Init(0.0f, 0.0f, 0.0f);
	}
	FindFoot();
	for (i = 0; i < NumLayers(); i++)
	{
		Cut(Get(i), pcSheet);
		CutQuads(Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a prop's own picture is cut into has its layers added one by one.
//
//////////////////////////////////////////////////////////////////////////
void CSwayView::Init(SInt32Vec2 sSize, SFloat32Vec2 sFoot, float32 fHigh)
{
	masLayers.Init();
	msSize = sSize;
	msFoot = sFoot;
	mfHigh = fHigh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSwayLayer* CSwayView::Add(ESwayHold eHold, SInt32Vec2 sPlace, SInt32Vec2 sSize, SInt32Vec2 sCorner)
{
	SSwayLayer*	psLayer;

	psLayer = masLayers.Add();
	memset(&psLayer->sPlace, 0, sizeof(SSwayPlace));
	psLayer->sPlace.iLayer = NumLayers();
	psLayer->sPlace.sSize = sSize;
	psLayer->sPlace.sPlace = sPlace;
	psLayer->sPlace.sCorner = sCorner;
	psLayer->eHold = eHold;
	psLayer->sStiff.Init(0.0f, 0.0f, 0.0f);
	psLayer->sJoint.Init(0.0f, 0.0f, 0.0f);
	psLayer->sMiddle.Init(0.0f, 0.0f, 0.0f);
	psLayer->sCard = sPlace;
	psLayer->sSize = sSize;
	psLayer->masPixels.Init();
	psLayer->masPixels.Resize((size)sSize.x * sSize.y);
	memset(psLayer->masPixels.GetData(), 0, psLayer->masPixels.NumElements() * sizeof(ARGB32));
	psLayer->maiDepths.Init();
	psLayer->sQuads.Init((sSize.x + SWAY_QUAD - 1) / SWAY_QUAD, (sSize.y + SWAY_QUAD - 1) / SWAY_QUAD);
	psLayer->masCorners.Init();
	psLayer->masCorners.Resize((size)(psLayer->sQuads.x + 1) * (psLayer->sQuads.y + 1));
	memset(psLayer->masCorners.GetData(), 0, psLayer->masCorners.NumElements() * sizeof(SSwayCorner));
	return psLayer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwayView::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masLayers.NumElements(); ui++)
	{
		masLayers.Get(ui)->masCorners.Kill();
		masLayers.Get(ui)->maiDepths.Kill();
		masLayers.Get(ui)->masPixels.Kill();
	}
	masLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSwayView::NumLayers(void) const { return (int32)masLayers.NumElements(); }
SSwayLayer* CSwayView::Get(int32 iLayer) { return masLayers.Get(iLayer); }
SInt32Vec2 CSwayView::GetSize(void) const { return msSize; }
SInt32Vec2 CSwayView::GetCorner(void) { return masLayers.IsEmpty() ? SInt32Vec2(0, 0) : masLayers.Get(0)->sPlace.sCorner; }
int32 CSwayView::GetFootDepth(void) { return (int32)((msFoot.y + GetCorner().y) * PATTERN_SIZE / CELL_HALF_HEIGHT * DEPTH_UNITS); }
float32 CSwayView::GetHigh(void) const { return mfHigh; }


//////////////////////////////////////////////////////////////////////////
//
// The trunk's joint is where it leaves the ground.
//
//////////////////////////////////////////////////////////////////////////
void CSwayView::FindFoot(void)
{
	SSwayPlace*	psPlace;
	int32		i;

	msFoot.Init(0.0f, 0.0f);
	for (i = 0; i < NumLayers(); i++)
	{
		psPlace = &Get(i)->sPlace;
		if (psPlace->iLayer == SWAY_TRUNK)
		{
			msFoot = psPlace->sJoint;
		}
	}
	mfHigh = 1.0f;
	for (i = 0; i < NumLayers(); i++)
	{
		mfHigh = fmaxf(mfHigh, (msFoot.y - (float32)Get(i)->sPlace.sPlace.y) / FINE_HEIGHT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A place on the tree's picture that's so much nearer than its foot, as x, y and z from there, all in fine cells.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSwayView::GetFromFoot(float32 x, float32 y, float32 fNear)
{
	float32	fAcross;	//x - y.

	fAcross = (x - msFoot.x) * PATTERN_SIZE / CELL_HALF_WIDTH;
	return SFloat32Vec3((fNear + fAcross) / 2.0f, (fNear - fAcross) / 2.0f, (fNear * CELL_HALF_HEIGHT / PATTERN_SIZE - (y - msFoot.y)) / FINE_HEIGHT);
}


//////////////////////////////////////////////////////////////////////////
//
// Its edge is what's clear in it and next to what isn't, across or up and down.  What's still has none, and the trunk has none under it, as that would lift it
// off the ground.  Nor do the steps along the bottom of its roots.
//
//////////////////////////////////////////////////////////////////////////
void CSwayView::Cut(SSwayLayer* psLayer, CColourPicture* pcSheet)
{
	SSwayPlace*	psPlace;
	ARGB32		sPixel;
	ARGB32		sEdge;
	int32		iFrom;
	int32		iRoots;		//The first row that can be under one.
	size		uiAt;
	bool		bNext;
	int32		x;
	int32		y;

	psPlace = &psLayer->sPlace;
	psLayer->sCard.Init(psPlace->sPlace.x - 1, psPlace->sPlace.y - 1);
	psLayer->sSize.Init(psPlace->sSize.x + 2, psPlace->sSize.y + 2);
	psLayer->maiDepths.Init();
	psLayer->masPixels.Init();
	psLayer->masPixels.Resize((size)psLayer->sSize.x * psLayer->sSize.y);
	memset(psLayer->masPixels.GetData(), 0, psLayer->masPixels.NumElements() * sizeof(ARGB32));
	iFrom = psPlace->iTurn * (pcSheet->GetWidth() / SWAY_TURNS) + psPlace->sSheet.x;
	for (y = 0; y < psPlace->sSize.y; y++)
	{
		for (x = 0; x < psPlace->sSize.x; x++)
		{
			sPixel = pcSheet->Get(iFrom + x, psPlace->sSheet.y + y);
			*psLayer->masPixels.Get((size)(y + 1) * psLayer->sSize.x + x + 1) = sPixel;
		}
	}
	if (psPlace->iLayer == SWAY_STILL)
	{
		return;
	}
	sEdge = (SWAY_EDGE & ~COLOUR_OPAQUE) | SWAY_EDGE_OPAQUE;
	iRoots = (psPlace->iLayer == SWAY_TRUNK) ? FindRoots(psLayer) : psLayer->sSize.y;
	for (y = 0; y < psLayer->sSize.y; y++)
	{
		for (x = 0; x < psLayer->sSize.x; x++)
		{
			uiAt = (size)y * psLayer->sSize.x + x;
			if (*psLayer->masPixels.Get(uiAt) == COLOUR_CLEAR)
			{
				bNext = (x > 0) && IsSwayPainted(*psLayer->masPixels.Get(uiAt - 1));
				bNext |= (x < psLayer->sSize.x - 1) && IsSwayPainted(*psLayer->masPixels.Get(uiAt + 1));
				bNext |= (y > 0) && (psPlace->iLayer != SWAY_TRUNK) && IsSwayPainted(*psLayer->masPixels.Get(uiAt - psLayer->sSize.x));
				bNext |= (y < psLayer->sSize.y - 1) && IsSwayPainted(*psLayer->masPixels.Get(uiAt + psLayer->sSize.x));
				if (bNext && ((y < iRoots) || !IsUnderRoot(psLayer, x, y)))
				{
					*psLayer->masPixels.Get(uiAt) = sEdge;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CSwayView::FindRoots(SSwayLayer* psLayer)
{
	size	uiLast;

	for (uiLast = psLayer->masPixels.NumElements(); (uiLast > 0) && !IsSwayPainted(*psLayer->masPixels.Get(uiLast - 1)); uiLast--)
	{
	}
	return (int32)uiLast / psLayer->sSize.x + 1 - SWAY_ROOTS;
}


//////////////////////////////////////////////////////////////////////////
//
// Straight under one, or beside the lowest row of one, where the next step up of its bottom is.
//
//////////////////////////////////////////////////////////////////////////
bool CSwayView::IsUnderRoot(SSwayLayer* psLayer, int32 x, int32 y)
{
	ARGB32*	psPixel;
	ARGB32*	psBelow;
	int32	iAcross;

	psPixel = psLayer->masPixels.Get((size)y * psLayer->sSize.x + x);
	if ((y > 0) && IsSwayPainted(psPixel[-psLayer->sSize.x]))
	{
		return true;
	}
	if (y == psLayer->sSize.y - 1)
	{
		return false;
	}
	psBelow = psPixel + psLayer->sSize.x;
	for (iAcross = -Lesser(x, 1); iAcross <= Lesser(psLayer->sSize.x - 1 - x, 1); iAcross++)
	{
		if (IsSwayPainted(psBelow[iAcross]) && ((iAcross == 0) || IsSwayPainted(psPixel[iAcross])))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The card's as near as the joint is where that's on it, and gets nearer or farther until it's as near as the middle, as far out as that is.  Its corners can
// be past its edges.
//
//////////////////////////////////////////////////////////////////////////
void CSwayView::CutQuads(SSwayLayer* psLayer)
{
	SSwayPlace*		psPlace;
	SSwayCorner*	psCorner;
	SFloat32Vec3	sPlace;
	float32			fPixels;	//From the joint to the middle, on the screen, and
	float32			fReach;		//in fine cells.
	float32			fOut;		//How far out a corner is, of the middle's 1.
	int32			x;
	int32			y;

	psPlace = &psLayer->sPlace;
	psLayer->sQuads.Init((psLayer->sSize.x + SWAY_QUAD - 1) / SWAY_QUAD, (psLayer->sSize.y + SWAY_QUAD - 1) / SWAY_QUAD);
	psLayer->sJoint = GetFromFoot(psPlace->sJoint.x, psPlace->sJoint.y, psPlace->fJointNear);
	psLayer->sMiddle = GetFromFoot(psPlace->sMiddle.x, psPlace->sMiddle.y, psPlace->fMiddleNear);
	fPixels = fmaxf(SWAY_LEAST_ACROSS, (psPlace->sMiddle - psPlace->sJoint).Magnitude());
	fReach = fmaxf(SWAY_LEAST_REACH, (psLayer->sMiddle - psLayer->sJoint).Magnitude());
	psLayer->masCorners.Init();
	for (y = 0; y <= psLayer->sQuads.y; y++)
	{
		for (x = 0; x <= psLayer->sQuads.x; x++)
		{
			sPlace.Init((float32)(psLayer->sCard.x + x * SWAY_QUAD), (float32)(psLayer->sCard.y + y * SWAY_QUAD), 0.0f);
			fOut = fminf(SWAY_FARTHEST, (SFloat32Vec2(sPlace.x, sPlace.y) - psPlace->sJoint).Magnitude() / fPixels);
			sPlace = GetFromFoot(sPlace.x, sPlace.y, psPlace->fJointNear + (psPlace->fMiddleNear - psPlace->fJointNear) * fOut);
			psCorner = psLayer->masCorners.Add();
			psCorner->sFromJoint = sPlace - psLayer->sJoint;
			psCorner->fWeight = psLayer->IsSwinging() ? powf(fminf(SWAY_FARTHEST, psCorner->sFromJoint.Magnitude() / fReach), SWAY_BEND) : 0.0f;
			psCorner->fPartWeight = 0.0f;
			psCorner->fHigh = sPlace.z;
			psCorner->fAcross = 0.0f;
			psCorner->fShake = 0.0f;
			psCorner->fLean = (psPlace->iLayer != SWAY_STILL) ? GetSwayLean(sPlace.z, mfHigh) : 0.0f;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that nothing's said of are as near as the farthest there is.
//
//////////////////////////////////////////////////////////////////////////
void CSwayView::SetDepth(int32 iLayer, int32 x, int32 y, int32 iDepth)
{
	SSwayLayer*	psLayer;
	int32		iNone;

	psLayer = Get(iLayer);
	x -= psLayer->sCard.x;
	y -= psLayer->sCard.y;
	iNone = 0;
	while (psLayer->maiDepths.NumElements() < psLayer->masPixels.NumElements())
	{
		psLayer->maiDepths.Add(&iNone);
	}
	if ((x >= 0) && (y >= 0) && (x < psLayer->sSize.x) && (y < psLayer->sSize.y))
	{
		*psLayer->maiDepths.Get((size)y * psLayer->sSize.x + x) = iDepth;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetSwayName(CChars* pszDest, const char* szProp)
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
