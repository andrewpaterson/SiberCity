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
#include "SiberCityLib/CityLayout.h"
#include "PersonGuides.h"
#include "PythonMath.h"


#define HAIR_WIDE		8		//Pixels from a head's joint that hair hangs to, at most.
#define HAIR_LONG		18
#define SILVER_LONG		10		//There are pale bands on the sleeves under it.
#define PALETTE_COLOURS		40
#define PALETTE_APART		300			//How far each is from the others, squared.
#define SCORED_HEAD			14			//Rows of it, for how much it's changed.


struct SPaintCount
{
	SPaint	sPaint;
	int32	iCount;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels GetStanding(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack)
{
	char	szName[PAINTING_NAME];

	snprintf(szName, PAINTING_NAME, "painted/pair %s", gasPaintedPeople[ePerson].szName);
	return Crop(pcPaintings->Get(szName), bBack ? 64 : 0, 0, 64, 128);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void CountPaints(CListOf<SPaintCount>* pcCounts, const CPixels& cPixels)
{
	SPaint	sPaint;
	size	ui;

	for (const SPixelOf<SPaint>& s : cPixels)
	{
		sPaint = Rgb(s.t.r / 8 * 8 + 4, s.t.g / 8 * 8 + 4, s.t.b / 8 * 8 + 4);
		for (ui = 0; (ui < pcCounts->Num()) && !IsSame((*pcCounts)[ui].sPaint, sPaint); ui++)
		{
		}
		if (ui == pcCounts->Num())
		{
			pcCounts->Add({sPaint, 0});
		}
		(*pcCounts)[ui].iCount++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPaints GetPalette(const CPaintings* pcPaintings, EPaintedPerson ePerson)
{
	CListOf<SPaintCount>	cCounts;
	CPaints					cPalette;
	bool					bNew;

	CountPaints(&cCounts, GetStanding(pcPaintings, ePerson, false));
	CountPaints(&cCounts, GetStanding(pcPaintings, ePerson, true));
	cCounts.Sort([](const SPaintCount& a, const SPaintCount& b) { return a.iCount > b.iCount; });
	for (const SPaintCount& sCount : cCounts)
	{
		bNew = cPalette.Num() < PALETTE_COLOURS;
		for (const SPaint& s : cPalette)
		{
			bNew = bNew && (OffSquared(sCount.sPaint, s) > PALETTE_APART);
		}
		if (bNew)
		{
			cPalette.Add(sCount.sPaint);
		}
	}
	return cPalette;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a head's painted from its joint.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetHeadSize(EPaintedPerson ePerson)
{
	return PyRound(gasPaintedPeople[ePerson].GetBuild()->fHead * 7);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBesideHead(const CSlotMap& cSlots, int32 xAt, int32 yAt)
{
	const uint8*	puiSlot;
	int32			x;
	int32			y;

	for (y = yAt - 1; y <= yAt + 1; y++)
	{
		for (x = xAt - 1; x <= xAt + 1; x++)
		{
			puiSlot = cSlots.Get(x, y);
			if ((puiSlot != NULL) && (*puiSlot == WS_Head))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's fair or silver hair that hangs down a back, and neither the jacket nor skin.  sAt's from the head's joint.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLongHair(EPaintedPerson ePerson, const SPoint& sAt, const SPaint& s)
{
	if (!gasPaintedPeople[ePerson].Is(PG_LongHair) || (abs(sAt.x) > HAIR_WIDE) || (sAt.y > HAIR_LONG))
	{
		return false;
	}
	if (gasPaintedPeople[ePerson].eHair == HC_White)
	{
		return (Spread(s) < 45) && (SumOf(s) > 130) && (sAt.y <= SILVER_LONG);
	}
	return (s.r > 50) && (s.g > s.b * 1.35) && (s.r < s.g * 1.7);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels GetHead(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack)
{
	SDrawnPerson	sDrawn;
	CPixels			cHead;
	SPoint			sJoint;
	int32			iSize;

	if (!gasPaintedPeople[ePerson].Is(PG_Matched) && (gasPaintedPeople[ePerson].eHeadOf != PN_None))
	{
		ePerson = gasPaintedPeople[ePerson].eHeadOf;
	}
	sDrawn = DrawPerson(ePerson, FP_Standing, 0, bBack);
	sJoint = GetHeadJoint(ePerson, FP_Standing, 0, bBack);
	iSize = GetHeadSize(ePerson);
	for (const SPixelOf<SPaint>& s : GetStanding(pcPaintings, ePerson, bBack))
	{
		if (((IsBesideHead(sDrawn.cSlots, s.x, s.y) || ((s.y < sJoint.y - 2) && (abs(s.x - sJoint.x) < iSize + 6))) && (s.y <= sJoint.y + iSize - 1)) || (bBack && IsLongHair(ePerson, s.At() - sJoint, s.t)))
		{
			cHead.Set(s.x - sJoint.x, s.y - sJoint.y, s.t);
		}
	}
	return cHead;
}


//////////////////////////////////////////////////////////////////////////
//
// Three across while they're upright, and then two, which are wider.
//
//////////////////////////////////////////////////////////////////////////
SFallCell GetFallCell(EFigurePose ePose)
{
	switch (ePose)
	{
	case FP_FallingHit:			return {CELL_WIDE, 0, CELL_WIDE};
	case FP_FallingKneeling:	return {2 * CELL_WIDE, 0, CELL_WIDE + 2};
	case FP_FallingOnHands:		return {0, CELL_HIGH, CELL_HIGH};
	case FP_Fallen:				return {CELL_HIGH, CELL_HIGH, CELL_HIGH};
	default:					return {0, 0, CELL_WIDE};
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsHandAtHead(EFigurePose ePose)
{
	switch (ePose)
	{
	case FP_StandingToHead:
	case FP_LeaningToHead:
	case FP_WalkingToHead:
	case FP_DawdlingToHead:
	case FP_SittingToHead:
	case FP_StandingReaching:
	case FP_SittingReaching:
	case FP_CrouchingReaching:
	case FP_StandingLifting:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's left of the line that was round the figure's own head.
//
//////////////////////////////////////////////////////////////////////////
static void RemoveLooseLine(CPixels* pcPixels, int32 yTo)
{
	const SPaint*	psBeside;
	SPaint			sLine;
	bool			bLoose;

	sLine = PAINTED_OUTLINE;
	for (const SPixelOf<SPaint>& s : *pcPixels)
	{
		bLoose = IsSame(s.t, sLine) && (s.y < yTo);
		for (const SPoint& sBeside : gasRightFirst)
		{
			psBeside = pcPixels->Get(s.At() + sBeside);
			bLoose = bLoose && ((psBeside == NULL) || IsSame(*psBeside, sLine));
		}
		if (bLoose)
		{
			pcPixels->Remove(s.At());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDrawnPerson DrawHeaded(EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack, const CPixels& cHead)
{
	return PutHeadOn(DrawPerson(ePerson, ePose, iFrame, bBack), ePerson, ePose, iFrame, bBack, 0, cHead);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDrawnPerson PutHeadOn(SDrawnPerson sDrawn, EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack, float64 fTurn, const CPixels& cHead)
{
	SDrawnPerson	sBehind;
	SPoint			sJoint;
	SPoint			sAt;
	const SPaint*	psBehind;
	const uint8*	puiSlot;
	int32			iSize;

	if (ePose == FP_Lying)
	{
		return sDrawn;
	}
	sJoint = GetHeadJoint(ePerson, ePose, iFrame, bBack, fTurn);
	iSize = GetHeadSize(ePerson);
	sBehind = DrawPersonsSlot(ePerson, WS_Top, ePose, iFrame, bBack, fTurn);
	for (const SPixelOf<uint8>& s : sDrawn.cSlots)
	{
		if ((s.t == WS_Head) && (s.y <= sJoint.y + iSize - 1))
		{
			psBehind = sBehind.cPixels.Get(s.At());
			if (psBehind != NULL)
			{
				sDrawn.cPixels.Set(s.At(), *psBehind);
			}
			else
			{
				sDrawn.cPixels.Remove(s.At());
			}
		}
	}
	RemoveLooseLine(&sDrawn.cPixels, sJoint.y + iSize - 1);
	for (const SPixelOf<SPaint>& s : cHead)
	{
		sAt = s.At() + sJoint;
		puiSlot = sDrawn.cSlots.Get(sAt);
		//A hand or an arm in front of the face stays there.
		if ((puiSlot == NULL) || (*puiSlot == WS_Head) || (s.y <= 1) || !IsHandAtHead(ePose))
		{
			sDrawn.cPixels.Set(sAt, s.t);
		}
	}
	return sDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCells SplitCells(const CPixels& cSheet)
{
	SCells	sCells;
	int32	iColumn;
	int32	i;

	for (i = 0; i < GUIDE_CELLS; i++)
	{
		iColumn = i % CELLS_ACROSS;
		sCells.ac[i] = Crop(cSheet, iColumn * CELL_WIDE, i / CELLS_ACROSS * CELL_HIGH, CELL_WIDE + ((iColumn == CELLS_ACROSS - 1) ? 2 : 0), CELL_HIGH);
	}
	return sCells;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFitted FitCell(const CPixels& cPixels)
{
	SFitted	sFitted;

	sFitted.iLeft = PyFloor(cPixels.GetLeft() + cPixels.GetRight() + 1, 2) - CELL_WIDE / 2;
	sFitted.iUp = cPixels.GetLow() - (CELL_HIGH - 3);
	sFitted.cPixels = cPixels.Move(-sFitted.iLeft, -sFitted.iUp);
	return sFitted;
}


//////////////////////////////////////////////////////////////////////////
//
// The most that they agree with one of them moved a pixel or not at all, each way.
//
//////////////////////////////////////////////////////////////////////////
static float64 ScoreOutline(const CPixels& cGuide, const CPixels& cPainted)
{
	float64	fBest;
	int32	iBoth;
	int32	x;
	int32	y;

	fBest = 0;
	for (x = -1; x <= 1; x++)
	{
		for (y = -1; y <= 1; y++)
		{
			iBoth = 0;
			for (const SPixelOf<SPaint>& s : cPainted)
			{
				iBoth += cGuide.Has(s.x + x, s.y + y);
			}
			fBest = PyGreater(fBest, (float64)iBoth / ((int32)cPainted.Num() + (int32)cGuide.Num() - iBoth));
		}
	}
	return fBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 HueOff(const SPaint& a, const SPaint& b)
{
	int32	iA;
	int32	iB;

	iA = SumOf(a) + 30;
	iB = SumOf(b) + 30;
	return fabs((float64)a.r / iA - (float64)b.r / iB) + fabs((float64)a.g / iA - (float64)b.g / iB) + fabs((float64)a.b / iA - (float64)b.b / iB);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SBestCell ScoreCell(const CPixels& cGuide, const CPixels& cPainted)
{
	SBestCell		sCell;
	const SPaint*	psPainted;
	SPaint			sNone;
	int32			iTop;
	int32			iHead;
	int32			iClothes;

	if (cPainted.IsEmpty())
	{
		return {true, -1, 0, 1, 1, cPainted};
	}
	sCell = {true, 0, ScoreOutline(cGuide, cPainted), 0, 0, cPainted};
	sNone = Rgb(255, 0, 255);
	iTop = cGuide.GetTop();
	iHead = 0;
	iClothes = 0;
	for (const SPixelOf<SPaint>& s : cGuide)
	{
		psPainted = cPainted.Get(s.At());
		if (s.y < iTop + SCORED_HEAD)
		{
			sCell.fHead += PyLesser(1, Off(s.t, (psPainted == NULL) ? sNone : *psPainted) / 200.0);
			iHead++;
		}
		else if ((psPainted != NULL) && (MostOf(s.t) > 30))
		{
			sCell.fHue += PyLesser(1, HueOff(s.t, *psPainted) * 3);
			iClothes++;
		}
	}
	sCell.fHead /= iHead;
	sCell.fHue /= Greater(1, iClothes);
	sCell.fScore = sCell.fOutline - sCell.fHead * .4 - sCell.fHue * .6;
	return sCell;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SBestCells FindBest(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack, int32 iSheet)
{
	SBestCells	sBest;
	SBestCell	sCell;
	SCells		sGuide;
	SCells		sTake;
	char		szName[PAINTING_NAME];
	int32		i;

	for (SBestCell& s : sBest.as)
	{
		s.bPainted = false;
	}
	snprintf(szName, PAINTING_NAME, "guides/%s %s %d", gasPaintedPeople[ePerson].szName, GetSideName(bBack), (int)iSheet);
	sGuide = SplitCells(pcPaintings->Get(szName));
	snprintf(szName, PAINTING_NAME, "painted/%s %s %d", gasPaintedPeople[ePerson].szName, GetSideName(bBack), (int)iSheet);
	for (const CPixels* pcTake : pcPaintings->FindTakes(szName, true))
	{
		sTake = SplitCells(*pcTake);
		for (i = 0; i < GUIDE_CELLS; i++)
		{
			sCell = ScoreCell(sGuide.ac[i], sTake.ac[i]);
			if (!sBest.as[i].bPainted || (sCell.fScore > sBest.as[i].fScore))
			{
				sBest.as[i] = sCell;
			}
		}
	}
	return sBest;
}

