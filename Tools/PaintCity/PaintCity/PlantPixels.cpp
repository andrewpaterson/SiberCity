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
#include "PlantPixels.h"
#include "PythonMath.h"


#ifdef __GNUC__
#pragma GCC optimize("fp-contract=off")		//Each product and sum rounded by itself, as Python's are, or a few leaves come out another colour.
#endif // __GNUC__


#define DRAWN_CLEAR		90		//Of 255: what's no more than that is nothing.
#define SOFT_REACH		2		//How far round a pixel its light's evened out.
#define OVER_ROWS		3		//How far over and under a leaf others are looked for.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsDrawn(CSheet* pcDrawing, int32 x, int32 y)
{
	return Get8BitAlphaColour(pcDrawing->Get(x, y)) > DRAWN_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool FindDrawn(CSheet* pcDrawing, int32 iTurn, SPoint* psFrom, SPoint* psTo)
{
	int32	iWide;
	int32	x;
	int32	y;

	iWide = pcDrawing->GetWidth() / DRAWN_TURNS;
	*psFrom = {iWide, pcDrawing->GetHeight()};
	*psTo = {0, 0};
	for (y = 0; y < pcDrawing->GetHeight(); y++)
	{
		for (x = 0; x < iWide; x++)
		{
			if (IsDrawn(pcDrawing, iTurn * iWide + x, y))
			{
				*psFrom = {Lesser(psFrom->x, x), Lesser(psFrom->y, y)};
				*psTo = {Greater(psTo->x, x + 1), y + 1};
			}
		}
	}
	return psTo->y != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetDrawnLight(int32 r, int32 g, int32 b)
{
	return .3 * r + .55 * g + .15 * b;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static EPlantKind GetPlantKind(const SPlantLook* psLook, int32 iStage, int32 r, int32 g, int32 b)
{
	bool	bYellow;

	if (iStage == PLANT_DEAD)
	{
		return PK_Wood;
	}
	if ((psLook->apsFlowers[iStage] != NULL) && psLook->fIsFlower(r, g, b))
	{
		return PK_Flower;
	}
	if ((psLook->fIsLeaf != NULL) && (iStage != PLANT_DYING))
	{
		return psLook->fIsLeaf(r, g, b) ? PK_Leaf : PK_Wood;
	}
	bYellow = (psLook->eYellow == PY_Always) || (iStage == PLANT_DYING) || ((psLook->eYellow == PY_Thin) && (iStage == PLANT_DYING - 1));
	if (bYellow)
	{
		return ((r > b * 1.55) || ((g > r * 1.02) && (g > b * 1.15))) ? PK_Leaf : PK_Wood;
	}
	return ((g > b * 1.12) && (g > r * 1.02)) ? PK_Leaf : PK_Wood;
}


//////////////////////////////////////////////////////////////////////////
//
// Each pixel's what most of the drawing's are there, and as light as those are on average.
//
//////////////////////////////////////////////////////////////////////////
CPlantPixels ShrinkPlant(const SPlantLook* psLook, float64 fTwigs, int32 iStage, CSheet* pcDrawing, int32 iTurn, const SPlantCut& sCut)
{
	CPlantPixels	cPlant;
	SPySum			asSums[PK_Kinds];
	int32			aiFound[PK_Kinds];
	ARGB32			sColour;
	float64			fStep;
	float64			fLeft;
	float64			fLeast;
	EPlantKind		eKind;
	int32			iFrom;
	int32			iFirstRow;
	int32			iEndRow;
	int32			iFirst;
	int32			iEnd;
	int32			iColumn;
	int32			iRow;
	int32			x;
	int32			y;
	int32			i;

	fStep = DRAWN_SCALE / sCut.fFactor;
	iFrom = iTurn * (pcDrawing->GetWidth() / DRAWN_TURNS);
	for (y = 0; y < sCut.sSize.iHigh; y++)
	{
		iFirstRow = Greater(0, PyRound((y - sCut.sSize.iFoot + sCut.iUp) * fStep + sCut.iFootDown * DRAWN_SCALE));
		iEndRow = Lesser(pcDrawing->GetHeight(), PyRound((y - sCut.sSize.iFoot + sCut.iUp + 1) * fStep + sCut.iFootDown * DRAWN_SCALE));
		for (x = 0; x < sCut.sSize.iWide; x++)
		{
			for (i = 0; i < PK_Kinds; i++)
			{
				asSums[i].Init();
				aiFound[i] = 0;
			}
			fLeft = (x - sCut.sSize.iWide / 2) * fStep + sCut.fFootAcross * DRAWN_SCALE;
			iFirst = Greater(0, PyRound(fLeft));
			iEnd = Lesser(sCut.iTurnWide * DRAWN_SCALE, PyRound(fLeft + fStep));
			for (iColumn = iFirst; iColumn < iEnd; iColumn++)
			{
				for (iRow = iFirstRow; iRow < iEndRow; iRow++)
				{
					if (IsDrawn(pcDrawing, iFrom + iColumn, iRow))
					{
						sColour = pcDrawing->Get(iFrom + iColumn, iRow);
						eKind = GetPlantKind(psLook, iStage, Get8BitRedColour(sColour), Get8BitGreenColour(sColour), Get8BitBlueColour(sColour));
						asSums[eKind].Add(GetDrawnLight(Get8BitRedColour(sColour), Get8BitGreenColour(sColour), Get8BitBlueColour(sColour)));
						aiFound[eKind]++;
					}
				}
			}
			eKind = (aiFound[PK_Flower] > aiFound[PK_Leaf]) ? PK_Flower : PK_Leaf;
			eKind = (aiFound[PK_Wood] > aiFound[eKind]) ? PK_Wood : eKind;
			fLeast = (eKind == PK_Wood) ? fTwigs : ((iStage == PLANT_DYING) || (iStage == PLANT_DYING - 1)) ? .30 : .36;

			//A small drawing's pixels can be only one of its own, and that's enough.
			fLeast = PyLesser(fStep * fStep * fLeast, (iEnd - iFirst) * (iEndRow - iFirstRow));
			if ((aiFound[eKind] != 0) && (aiFound[PK_Leaf] + aiFound[PK_Flower] + aiFound[PK_Wood] >= fLeast))
			{
				cPlant.Set(x, y, {asSums[eKind].Get() / aiFound[eKind], eKind});
			}
		}
	}
	return cPlant;
}


//////////////////////////////////////////////////////////////////////////
//
// A few of the darkest and lightest are left out.
//
//////////////////////////////////////////////////////////////////////////
SPlantShades GetPlantShades(const CPlantPixels* acTurns)
{
	CListOf<float64>	acLights[PK_Kinds];
	SPlantShades		sShades;
	bool				bLeaves;
	int32				i;

	bLeaves = false;
	sShades.iTop = 0;
	sShades.iBottom = 0;
	for (i = 0; i < DRAWN_TURNS; i++)
	{
		for (const CPlantPixels::SPixel& s : acTurns[i])
		{
			acLights[s.t.eKind].Add(s.t.fLight);
			if (s.t.eKind != PK_Wood)
			{
				sShades.iTop = bLeaves ? Lesser(sShades.iTop, s.y) : s.y;
				sShades.iBottom = bLeaves ? Greater(sShades.iBottom, s.y) : s.y;
				bLeaves = true;
			}
		}
	}
	sShades.iBottom++;
	for (i = 0; i < PK_Kinds; i++)
	{
		sShades.afLow[i] = 0;
		sShades.afHigh[i] = 255;
		if (!acLights[i].IsEmpty())
		{
			acLights[i].Sort([](float64 f1, float64 f2) { return f1 < f2; });
			sShades.afLow[i] = acLights[i][(size)(acLights[i].Num() * .04)];
			sShades.afHigh[i] = acLights[i][(size)(acLights[i].Num() * .96)] + .001;
		}
	}
	return sShades;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint GetRampPaint(const SPlantRamp* psRamp, int32 iTone)
{
	uint32	uiColour;

	uiColour = psRamp->auiColours[iTone];
	return Rgb((uiColour >> 16) & 0xff, (uiColour >> 8) & 0xff, uiColour & 0xff);
}


//////////////////////////////////////////////////////////////////////////
//
// How light those of its own kind are round it, on average.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetSoftLight(const CPlantPixels& cPlant, const CPlantPixels::SPixel& sAt)
{
	const SPlantPixel*	psNear;
	SPySum				sSum;
	int32				iNear;
	int32				x;
	int32				y;

	sSum.Init();
	iNear = 0;
	for (x = sAt.x - SOFT_REACH; x <= sAt.x + SOFT_REACH; x++)
	{
		for (y = sAt.y - SOFT_REACH; y <= sAt.y + SOFT_REACH; y++)
		{
			psNear = cPlant.Get(x, y);
			if ((psNear != NULL) && (psNear->eKind == sAt.t.eKind))
			{
				sSum.Add(psNear->fLight);
				iNear++;
			}
		}
	}
	return sSum.Get() / iNear;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the few rows from a place, up or down, how many haven't leaves.
//
//////////////////////////////////////////////////////////////////////////
static int32 NumBare(const CPlantPixels& cPlant, int32 x, int32 y, int32 iWay)
{
	const SPlantPixel*	psNear;
	int32				iBare;
	int32				i;

	iBare = 0;
	for (i = 1; i <= OVER_ROWS; i++)
	{
		psNear = cPlant.Get(x, y + i * iWay);
		iBare += ((psNear == NULL) || (psNear->eKind == PK_Wood)) ? 1 : 0;
	}
	return iBare;
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves are lighter at the top of the plant and of each spray, and wood by its light alone.
//
//////////////////////////////////////////////////////////////////////////
CPixels ColourPlant(const SPlantLook* psLook, int32 iStage, const CPlantPixels& cPlant, const SPlantShades& sShades, bool bSloped)
{
	const SPlantRamp*	apsRamps[PK_Kinds];
	const SPlantRamp*	psRamp;
	CPixels				cColoured;
	float64				fLow;
	float64				fHigh;
	float64				fHere;
	float64				fSoft;
	float64				fTone;
	int32				iRow;

	apsRamps[PK_Leaf] = (iStage == PLANT_DEAD) ? NULL : psLook->apsLeaves[iStage];
	apsRamps[PK_Flower] = (iStage == PLANT_DEAD) ? NULL : psLook->apsFlowers[iStage];
	apsRamps[PK_Wood] = (iStage == PLANT_DEAD) ? psLook->psDead : psLook->psWood;
	for (const CPlantPixels::SPixel& s : cPlant)
	{
		fLow = sShades.afLow[s.t.eKind];
		fHigh = sShades.afHigh[s.t.eKind];
		fHere = (s.t.fLight - fLow) / (fHigh - fLow);
		fSoft = (GetSoftLight(cPlant, s) - fLow) / (fHigh - fLow);
		if (s.t.eKind == PK_Wood)
		{
			fTone = PyGreater(0, .7 * fHere + .3 * fSoft);
			if (psLook->bPale)
			{
				fTone = .22 + .78 * pow(PyLesser(1, fTone), .62);
			}
		}
		else
		{
			iRow = bSloped ? s.y - PyFloor(s.x, 2) : s.y;
			fTone = .40 * fHere + .27 * fSoft + .13 * (1 - (float64)(iRow - sShades.iTop) / (sShades.iBottom - sShades.iTop)) + .07 * NumBare(cPlant, s.x, s.y, -1) -
				.05 * NumBare(cPlant, s.x, s.y, 1) + .08;
		}
		psRamp = apsRamps[s.t.eKind];
		cColoured.Set(s.x, s.y, GetRampPaint(psRamp, Greater(0, Lesser(psRamp->iNum - 1, (int32)(fTone * psRamp->iNum)))));
	}
	return cColoured;
}

