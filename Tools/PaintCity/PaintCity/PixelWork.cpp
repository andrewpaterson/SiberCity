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
#include "SiberCityLib/CityNumbers.h"
#include "PixelWork.h"


#define LEAST_PIECE		6
#define CLEAR_HUE		30		//How light a colour has to be before its hue counts for much.


const SPoint	gasRightFirst[NEIGHBOURS] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
const SPoint	gasLeftFirst[NEIGHBOURS] = {{-1, 0}, {1, 0}, {0, 1}, {0, -1}};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CListOf<SNearSpot> MakeNear(void)
{
	CListOf<SNearSpot>	cNear;
	int32				x;
	int32				y;
	int32				i;

	for (i = 0; i < NEAR_SPOTS; i++)
	{
		x = i / 9 - 4;
		y = i % 9 - 4;
		cNear.Add({{x, y}, x * x + y * y});
	}
	cNear.Sort([](const SNearSpot& a, const SNearSpot& b) { return a.iFar < b.iFar; });
	return cNear;
}


const CListOf<SNearSpot>	gcNear = MakeNear();


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 Off(const SPaint& a, const SPaint& b)
{
	return abs(a.r - b.r) + abs(a.g - b.g) + abs(a.b - b.b);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 Far(const SPaint& a, const SPaint& b)
{
	return Lesser(MOST_FAR, Off(a, b));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 Far(const SPaint* psA, const SPaint* psB)
{
	return ((psA == NULL) || (psB == NULL)) ? MOST_FAR : Far(*psA, *psB);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 OffSquared(const SPaint& a, const SPaint& b)
{
	return (a.r - b.r) * (a.r - b.r) + (a.g - b.g) * (a.g - b.g) + (a.b - b.b) * (a.b - b.b);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 Least(const SPaint& sPaint, const CPaints& cPaints)
{
	int32	iLeast;

	iLeast = 0x7fffffff;
	for (const SPaint& s : cPaints)
	{
		iLeast = Lesser(iLeast, Far(sPaint, s));
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint Nearest(const SPaint& sPaint, const CPaints& cPaints)
{
	const SPaint*	psNearest;
	float64			fNearest;
	float64			f;

	psNearest = NULL;
	fNearest = 0;
	for (const SPaint& s : cPaints)
	{
		f = (s.r - sPaint.r) * (s.r - sPaint.r) * .3 + (s.g - sPaint.g) * (s.g - sPaint.g) * .59 + (s.b - sPaint.b) * (s.b - sPaint.b) * .11;
		if ((psNearest == NULL) || (f < fNearest))
		{
			psNearest = &s;
			fNearest = f;
		}
	}
	return *psNearest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 MostOf(const SPaint& sPaint)
{
	return Greater(sPaint.r, Greater(sPaint.g, sPaint.b));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 LeastOf(const SPaint& sPaint)
{
	return Lesser(sPaint.r, Lesser(sPaint.g, sPaint.b));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 Spread(const SPaint& sPaint)
{
	return MostOf(sPaint) - LeastOf(sPaint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 SumOf(const SPaint& sPaint)
{
	return sPaint.r + sPaint.g + sPaint.b;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 Lum(const SPaint& sPaint)
{
	return sPaint.r * 3 + sPaint.g * 6 + sPaint.b;
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart the shares that red, green and blue have of so much of each are.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetSharesApart(const SPaint& a, int32 iA, const SPaint& b, int32 iB)
{
	return fabs((float64)a.r / iA - (float64)b.r / iB) + fabs((float64)a.g / iA - (float64)b.g / iB) + fabs((float64)a.b / iA - (float64)b.b / iB);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetHueApart(const SPaint& a, const SPaint& b)
{
	return GetSharesApart(a, Greater(1, SumOf(a)), b, Greater(1, SumOf(b)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetClearHueApart(const SPaint& a, const SPaint& b)
{
	return GetSharesApart(a, SumOf(a) + CLEAR_HUE, b, SumOf(b) + CLEAR_HUE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsLit(const SPaint& sPaint)
{
	return (MostOf(sPaint) > 150) && (Spread(sPaint) > 90);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint Darken(const SPaint& sPaint, float64 f)
{
	return Rgb((int32)(sPaint.r * f), (int32)(sPaint.g * f), (int32)(sPaint.b * f));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPointSet TakePiece(CPointSet* pcLeft)
{
	CPointSet	cPiece;
	CPoints		cStack;
	SPoint		sAt;
	SPoint		s;
	int32		x;
	int32		y;

	cStack.Add(pcLeft->TakeOne());
	cPiece.Add(cStack.Tail());
	while (!cStack.IsEmpty())
	{
		sAt = cStack.Tail();
		cStack.RemoveTail();
		for (x = -1; x <= 1; x++)
		{
			for (y = -1; y <= 1; y++)
			{
				s = {sAt.x + x, sAt.y + y};
				if (pcLeft->Remove(s))
				{
					cPiece.Add(s);
					cStack.Add(s);
				}
			}
		}
	}
	return cPiece;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CListOf<CPointSet> Pieces(const CPointSet& cPoints)
{
	CListOf<CPointSet>	cPieces;
	CPointSet			cLeft;

	cLeft = cPoints;
	while (!cLeft.IsEmpty())
	{
		cPieces.Add(TakePiece(&cLeft));
	}
	return cPieces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CListOf<CPointSet> SortedPieces(const CPointSet& cPoints)
{
	CListOf<CPointSet>	cPieces;

	cPieces = Pieces(cPoints);
	cPieces.Sort([](const CPointSet& a, const CPointSet& b) { return a.Num() < b.Num(); });
	return cPieces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KeepBiggest(CPixels* pcPixels)
{
	CListOf<CPointSet>	cPieces;
	size				ui;

	cPieces = SortedPieces(pcPixels->GetPoints());
	for (ui = 0; ui + 1 < cPieces.Num(); ui++)
	{
		for (const SPoint& s : cPieces[ui])
		{
			pcPixels->Remove(s);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Clean(CPixels* pcPixels)
{
	for (const CPointSet& cPiece : Pieces(pcPixels->GetPoints()))
	{
		if (cPiece.Num() < LEAST_PIECE)
		{
			for (const SPoint& s : cPiece)
			{
				pcPixels->Remove(s);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SortByLight(CPaints* pcPaints)
{
	pcPaints->Sort([](const SPaint& a, const SPaint& b) { return Lum(a) < Lum(b); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPoints ByLight(const CPoints& cPoints, const CPixels& cPixels)
{
	CPoints	cSorted;

	cSorted = cPoints;
	cSorted.Sort([&cPixels](const SPoint& a, const SPoint& b) { return Lum(*cPixels.Get(a)) < Lum(*cPixels.Get(b)); });
	return cSorted;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KeepMiddle(CPaints* pcPaints)
{
	CPaints	cMiddle;

	cMiddle = pcPaints->Slice(pcPaints->Num() / 12, pcPaints->Num() * 11 / 12);
	if (!cMiddle.IsEmpty())
	{
		*pcPaints = cMiddle;
	}
}


struct SShadeOf
{
	SPaint	sPaint;
	size	uiSum;		//Of how far along each of them is.
	size	uiNum;
	SPaint	sTo;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ShadeAs(CPixels* pcPixels, const CPoints& cPoints, const CPaints& cPaints)
{
	CListOf<SShadeOf>	cShades;
	CListOf<size>		cWhich;
	const SPaint*		psPaint;
	size				uiShade;
	size				ui;

	for (ui = 0; ui < cPoints.Num(); ui++)
	{
		psPaint = pcPixels->Get(cPoints[ui]);
		for (uiShade = 0; (uiShade < cShades.Num()) && !IsSame(cShades[uiShade].sPaint, *psPaint); uiShade++)
		{
		}
		if (uiShade == cShades.Num())
		{
			cShades.Add({*psPaint, 0, 0, {}});
		}
		cShades[uiShade].uiSum += ui;
		cShades[uiShade].uiNum++;
		cWhich.Add(uiShade);
	}
	for (SShadeOf& s : cShades)
	{
		ui = s.uiSum / s.uiNum * cPaints.Num() / cPoints.Num();
		s.sTo = cPaints[(ui < cPaints.Num()) ? ui : cPaints.Num() - 1];
	}
	for (ui = 0; ui < cPoints.Num(); ui++)
	{
		pcPixels->Set(cPoints[ui], cShades[cWhich[ui]].sTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels Crop(const CPixels& cPixels, int32 xFrom, int32 yFrom, int32 iWide, int32 iHigh)
{
	CPixels			cCrop;
	const SPaint*	psPaint;
	int32			x;
	int32			y;

	for (y = 0; y < iHigh; y++)
	{
		for (x = 0; x < iWide; x++)
		{
			psPaint = cPixels.Get(xFrom + x, yFrom + y);
			if (psPaint != NULL)
			{
				cCrop.Set(x, y, *psPaint);
			}
		}
	}
	return cCrop;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsAtEdge(const CPixels& cPixels, int32 x, int32 y)
{
	for (const SPoint& s : gasRightFirst)
	{
		if (!cPixels.Has(x + s.x, y + s.y))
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
void AddNew(CPaints* pcPaints, const SPaint& sPaint)
{
	for (const SPaint& s : *pcPaints)
	{
		if (IsSame(s, sPaint))
		{
			return;
		}
	}
	pcPaints->Add(sPaint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetFarSquared(const SPoint& a, const SPoint& b)
{
	return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsNear(const CPointSet& cPoints, const SPoint& sAt, int32 iMost)
{
	for (const SNearSpot& s : gcNear)
	{
		if (s.iFar > iMost)
		{
			return false;
		}
		if (cPoints.Has(sAt + s.sOff))
		{
			return true;
		}
	}
	return false;
}

