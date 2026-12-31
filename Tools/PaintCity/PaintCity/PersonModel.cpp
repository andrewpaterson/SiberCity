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
#include "PersonModel.h"
#include "PythonMath.h"
#include "SiberCityLib/CityNumbers.h"


#define MOST_MOVED	3
#define PART_MOVED	5
#define PART_GONE	300		//As unlike as nothing is.
#define PART_COVERED	150		//For each of their pixels above it.
#define PART_FURTHER	4.0


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ECutPart GetPartOf(EWardrobeSlot eSlot)
{
	switch (eSlot)
	{
	case WS_Top:	return CP_Top;
	case WS_Pack:	return CP_Pack;
	case WS_Head:	return CP_Head;
	default:		return CP_Legs;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSlot(CNearPixels* pcDest, const SPaintedPerson* psPerson, EWardrobeSlot eSlot, SPaintedPose* psPose, bool bBack, float64 fTurn = 0)
{
	CFigurePicture		cPicture;
	SFigurePixel*		psPixel;
	const SNearPaint*	psThere;
	SShades				asShades[BT_Max];
	bool				abShades[BT_Max];
	int32				x;
	int32				y;
	size				ui;

	memset(abShades, 0, sizeof(abShades));
	DrawPaintedSlot(&cPicture, psPerson, eSlot, psPose, bBack, fTurn);
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		psPixel = cPicture.GetSeen(ui, &x, &y);
		psThere = pcDest->Get(x, y);
		if ((psThere == NULL) || (psPixel->fNear > psThere->fNear))
		{
			if (!abShades[psPixel->uiTag])
			{
				asShades[psPixel->uiTag] = GetShades(psPerson, eSlot, psPixel->uiTag);
				abShades[psPixel->uiTag] = true;
			}
			pcDest->Set(x, y, {ShadeOf(asShades[psPixel->uiTag], psPixel->fBright), psPixel->fNear});
		}
	}
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPersonModel MakeModel(const SPaintedPerson* psPerson, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn)
{
	SPersonModel	sModel;
	SPaintedPose	sPose;
	int32			iSlot;

	PosePainted(&sPose, psPerson, ePose, iFrame);
	for (iSlot = 0; iSlot < WS_Max; iSlot++)
	{
		AddSlot(&sModel.ac[GetPartOf((EWardrobeSlot)iSlot)], psPerson, (EWardrobeSlot)iSlot, &sPose, bBack, fTurn);
	}
	sModel.bPack = psPerson->szPack != NULL;
	return sModel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNearPixels MakeModelSlot(const SPaintedPerson* psPerson, EWardrobeSlot eSlot, EFigurePose ePose, int32 iFrame, bool bBack)
{
	CNearPixels		cPixels;
	SPaintedPose	sPose;

	PosePainted(&sPose, psPerson, ePose, iFrame);
	AddSlot(&cPixels, psPerson, eSlot, &sPose, bBack);
	return cPixels;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSeenPixels GetSeen(const SPersonModel& sModel)
{
	CSeenPixels			cSeen;
	const SSeenPaint*	psThere;
	int32				i;

	for (i = 0; i < CP_Max; i++)
	{
		for (const SPixelOf<SNearPaint>& s : sModel.ac[i])
		{
			psThere = cSeen.Get(s.At());
			if ((psThere == NULL) || (s.t.fNear > psThere->fNear))
			{
				cSeen.Set(s.At(), {(uint8)i, s.t.sPaint, s.t.fNear});
			}
		}
	}
	return cSeen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels RemoveOutline(const CPixels& cPixels)
{
	CPixels	cBare;

	for (const SPixelOf<SPaint>& s : cPixels)
	{
		if ((MostOf(s.t) > LINE_DARK) || !IsAtEdge(cPixels, s.x, s.y))
		{
			cBare.Set(s.At(), s.t);
		}
	}
	return cBare;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of either is in both, less how different their colours are there.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetAlike(const CPixels& cPixels, const CSeenPixels& cSeen, int32 x, int32 y)
{
	const SPaint*	psPaint;
	int32			iHit;
	int32			iColour;

	iHit = 0;
	iColour = 0;
	for (const SPixelOf<SSeenPaint>& s : cSeen)
	{
		psPaint = cPixels.Get(s.x + x, s.y + y);
		if (psPaint != NULL)
		{
			iHit++;
			iColour += Far(s.t.sPaint, *psPaint);
		}
	}
	return (float64)iHit / ((int32)cPixels.Num() + (int32)cSeen.Num() - iHit) - (float64)iColour / Greater(1, iHit) / 1500;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint FindMoved(const CPixels& cPixels, const CSeenPixels& cSeen)
{
	SPoint	sBest;
	float64	fBest;
	float64	f;
	int32	x;
	int32	y;

	sBest = {0, 0};
	fBest = -1e30;
	for (x = -MOST_MOVED; x <= MOST_MOVED; x++)
	{
		for (y = -MOST_MOVED; y <= MOST_MOVED; y++)
		{
			f = GetAlike(cPixels, cSeen, x, y) - .004 * (abs(x) + abs(y));
			if (f >= fBest)
			{
				fBest = f;
				sBest = {x, y};
			}
		}
	}
	return sBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The part's the top of them, a head, so little of them is above it.  Hair that was painted another colour can look more like their coat.
//
//////////////////////////////////////////////////////////////////////////
SPoint FindPartMoved(const CPixels& cPixels, const CNearPixels& cPart)
{
	const SPaint*	psPaint;
	SPoint			sBest;
	float64			fBest;
	float64			f;
	int32			iCost;
	int32			iTop;
	int32			iLeft;
	int32			iRight;
	int32			x;
	int32			y;

	iTop = INT_MAX;
	iLeft = INT_MAX;
	iRight = INT_MIN;
	for (const SPixelOf<SNearPaint>& s : cPart)
	{
		iTop = Lesser(iTop, s.y);
		iLeft = Lesser(iLeft, s.x);
		iRight = Greater(iRight, s.x);
	}

	fBest = 1e30;
	sBest = {0, 0};
	for (y = -PART_MOVED; y <= PART_MOVED; y++)
	{
		for (x = -PART_MOVED; x <= PART_MOVED; x++)
		{
			iCost = 0;
			for (const SPixelOf<SNearPaint>& s : cPart)
			{
				psPaint = cPixels.Get(s.x + x, s.y + y);
				iCost += (psPaint == NULL) ? PART_GONE : Far(*psPaint, s.t.sPaint);
			}
			for (const SPixelOf<SPaint>& s : cPixels)
			{
				if ((s.y < iTop + y) && (s.x >= iLeft + x) && (s.x <= iRight + x))
				{
					iCost += PART_COVERED;
				}
			}
			f = (float64)iCost / Greater(1, (int32)cPart.Num()) + (abs(x) + abs(y)) * PART_FURTHER;
			if (f < fBest)
			{
				fBest = f;
				sBest = {x, y};
			}
		}
	}
	return sBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPaints GetPaints(const SShades& sShades)
{
	CPaints	cPaints;

	for (const SPaint& s : sShades.as)
	{
		cPaints.Add(s);
	}
	return cPaints;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool HasPaint(const CPaints& cPaints, const SPaint& sPaint)
{
	for (const SPaint& s : cPaints)
	{
		if (IsSame(s, sPaint))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsShirt(EPaintedPerson ePerson, const SPaint& sPaint)
{
	return (ePerson == PN_Homewoman2) && (sPaint.r > 1.6 * sPaint.g) && (sPaint.g - sPaint.b < 11);
}

