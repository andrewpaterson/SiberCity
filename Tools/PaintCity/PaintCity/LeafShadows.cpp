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
#include <stdlib.h>
#include "LeafShadows.h"
#include "PythonMath.h"


#define UNDER_WIDE		18		//How far apart the dark lines are, at the least, in pixels.
#define UNDER_HIGH		9
#define UNDER_LONG		5		//How far one goes to each side of its middle, at the most.
#define UNDER_SHORTEST	5
#define UNDER_LEAST		.55		//How much of the plant's most a clump stands out from what's under it, to have one.
#define UNDER_ENDS		.4		//Where a line stops, of how much its clump stands out in the middle.
#define UNDER_CLEAR		3		//Leaves there have to be over and under a line, in pixels.
#define UNDER_STRAIGHT	.15		//How much of the most it has to stand out more, for the line to go up, or down.
#define UNDER_SHADES	3
#define CLUMP_LEAVES	10		//Pixels of leaves there have to be of the 15 that a clump's light is told from.
#define DROPS_LEFT_OUT	200		//One in so many of the greatest.


//How much lighter leaves near a line are, of all there is from dark to light.
struct SUnderShade
{
	int32	iDown;
	float64	fMore;
};


static const SUnderShade	gasUnderShades[UNDER_SHADES] = {{-1, .25}, {1, -.45}, {2, -.25}};


typedef CPixelMap<float64>		CLeafLights;


//////////////////////////////////////////////////////////////////////////
//
// How light the leaves round a place are.  False if there are too few.
//
//////////////////////////////////////////////////////////////////////////
static bool GetClumpLight(const CLeafLights& cLights, int32 xAt, int32 yAt, float64* pfLight)
{
	const float64*	pfNear;
	SPySum			sSum;
	int32			iNear;
	int32			x;
	int32			y;

	sSum.Init();
	iNear = 0;
	for (x = xAt - 2; x <= xAt + 2; x++)
	{
		for (y = yAt - 1; y <= yAt + 1; y++)
		{
			pfNear = cLights.Get(x, y);
			if (pfNear != NULL)
			{
				sSum.Add(*pfNear);
				iNear++;
			}
		}
	}
	*pfLight = (iNear != 0) ? sSum.Get() / iNear : 0;
	return iNear >= CLUMP_LEAVES;
}


//////////////////////////////////////////////////////////////////////////
//
// How much lighter it is just over each leaf than just under it, wherever there are leaves enough both ways.
//
//////////////////////////////////////////////////////////////////////////
static CLeafLights FindDrops(const CPlantPixels& cPlant)
{
	CLeafLights	cLights;
	CLeafLights	cDrops;
	float64		fOver;
	float64		fUnder;
	bool		bClear;
	int32		i;

	for (const CPlantPixels::SPixel& s : cPlant)
	{
		if (s.t.eKind == PK_Leaf)
		{
			cLights.Set(s.x, s.y, s.t.fLight);
		}
	}
	for (const CLeafLights::SPixel& s : cLights)
	{
		bClear = true;
		for (i = -UNDER_CLEAR; i <= UNDER_CLEAR; i++)
		{
			bClear = bClear && cLights.Has(s.x, s.y + i);
		}
		if (bClear && GetClumpLight(cLights, s.x, s.y - 2, &fOver) && GetClumpLight(cLights, s.x, s.y + 1, &fUnder))
		{
			cDrops.Set(s.x, s.y, fOver - fUnder);
		}
	}
	return cDrops;
}


//////////////////////////////////////////////////////////////////////////
//
// One side of a line, along the clump's lower edge for as long as it stands out there.
//
//////////////////////////////////////////////////////////////////////////
static void AddSide(CPointSet* pcLine, const CLeafLights& cDrops, const SPoint& sFrom, int32 iWay, float64 fMost)
{
	static const int32	aiDown[] = {0, -1, 1};
	const float64*		pfDrop;
	SPoint				sAt;
	float64				fEnds;
	float64				fWay;
	float64				fBest;
	int32				iBest;
	int32				i;
	int32				j;

	sAt = sFrom;
	fEnds = *cDrops.Get(sFrom) * UNDER_ENDS;
	for (i = 0; i < UNDER_LONG; i++)
	{
		iBest = 0;
		fBest = 0;
		pfDrop = NULL;
		for (j = 0; j < 3; j++)
		{
			if (cDrops.Has(sAt.x + iWay, sAt.y + aiDown[j]))
			{
				fWay = *cDrops.Get(sAt.x + iWay, sAt.y + aiDown[j]) - aiDown[j] * fMost * ((i > 1) ? UNDER_STRAIGHT : 0);
				if ((pfDrop == NULL) || (fWay > fBest) || ((fWay == fBest) && (aiDown[j] > iBest)))
				{
					fBest = fWay;
					iBest = aiDown[j];
					pfDrop = cDrops.Get(sAt.x + iWay, sAt.y + iBest);
				}
			}
		}
		if ((pfDrop == NULL) || (*pfDrop < fEnds))
		{
			return;
		}
		sAt = {sAt.x + iWay, sAt.y + iBest};
		pcLine->Add(sAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsNearLine(const CPoints& cMiddles, const SPoint& sAt)
{
	for (const SPoint& s : cMiddles)
	{
		if ((abs(sAt.x - s.x) < UNDER_WIDE) && (abs(sAt.y - s.y) < UNDER_HIGH))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The clumps that stand out most first.
//
//////////////////////////////////////////////////////////////////////////
CPointSet FindUndersides(const CPlantPixels& cPlant)
{
	typedef CLeafLights::SPixel	SDrop;
	CListOf<SDrop>	cInOrder;
	CLeafLights		cDrops;
	CPointSet		cLines;
	CPointSet		cLine;
	CPoints			cMiddles;
	float64			fMost;

	cDrops = FindDrops(cPlant);
	if (cDrops.IsEmpty())
	{
		return cLines;
	}
	for (const SDrop& s : cDrops)
	{
		cInOrder.Add(s);
	}
	cInOrder.Sort([](const SDrop& s1, const SDrop& s2)
	{
		return (s1.t != s2.t) ? (s1.t > s2.t) : ((s1.x != s2.x) ? (s1.x < s2.x) : (s1.y < s2.y));
	});
	fMost = cInOrder[cInOrder.Num() / DROPS_LEFT_OUT].t;
	for (const SDrop& s : cInOrder)
	{
		if (s.t < fMost * UNDER_LEAST)
		{
			break;
		}
		if (!IsNearLine(cMiddles, s.At()))
		{
			cLine = CPointSet();
			cLine.Add(s.At());
			AddSide(&cLine, cDrops, s.At(), -1, fMost);
			AddSide(&cLine, cDrops, s.At(), 1, fMost);
			if (cLine.Num() >= UNDER_SHORTEST)
			{
				cLines.AddAll(cLine);
				cMiddles.Add(s.At());
			}
		}
	}
	return cLines;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPlantPixels HangOver(const CPlantPixels& cPlant, const CPointSet& cLines, const SPlantShades& sShades)
{
	const SPlantPixel*	psLeaf;
	CPlantPixels		cShaded;
	int32				i;

	cShaded = cPlant;
	for (const SPoint& s : cLines)
	{
		for (i = 0; i < UNDER_SHADES; i++)
		{
			psLeaf = cPlant.Get(s.x, s.y + gasUnderShades[i].iDown);
			if ((psLeaf != NULL) && (psLeaf->eKind == PK_Leaf) && !cLines.Has(s.x, s.y + gasUnderShades[i].iDown))
			{
				cShaded.Set(s.x, s.y + gasUnderShades[i].iDown, {psLeaf->fLight + (sShades.afHigh[PK_Leaf] - sShades.afLow[PK_Leaf]) * gasUnderShades[i].fMore, PK_Leaf});
			}
		}
	}
	return cShaded;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CPixels InkPlant(const CPixels& cColoured, const CPointSet& cLines)
{
	CPixels	cInked;
	int32	i;

	cInked = cColoured;
	for (const CPixels::SPixel& s : cColoured)
	{
		for (i = 0; i < NEIGHBOURS; i++)
		{
			if (!cColoured.Has(s.At() + gasRightFirst[i]))
			{
				cInked.Set(s.At() + gasRightFirst[i], PLANT_INK);
			}
		}
	}
	for (const SPoint& s : cLines)
	{
		cInked.Set(s, PLANT_INK);
	}
	return cInked;
}

