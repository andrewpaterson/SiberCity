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
#include "FaultFigure.h"
#include "PaintedFigure.h"
#include "SiberCityLib/CityNumbers.h"


#define MOST_BESIDE		2			//How far the figure's moved to be where they are, each way.


struct SPixelKind
{
	const char*	szName;
	float64		fEyeCatch;
};


static const SPixelKind		gasPixelKinds[PK_Max] = {{"white", 5}, {"lit", 5}, {"skin", 4}, {"hair", 2}, {"green", 1.5}, {"brown", 1.2}, {"grey", .8}, {"dark", .7}};
static const char* const	gaszLimbs[LB_Max] = {"body", "l arm", "l foot", "l hand", "l shin", "l thigh", "r arm", "r foot", "r hand", "r shin", "r thigh", "seat", "skirt"};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SKindSizes::SKindSizes()
{
	uiKinds = 0;
	memset(af, 0, sizeof(af));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SKindSizes::Add(EPixelKind eKind, float64 f)
{
	uiKinds |= 1 << eKind;
	af[eKind] += f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 SKindSizes::GetAll(void) const
{
	float64	fAll;

	fAll = 0;
	for (float64 f : af)
	{
		fAll += f;
	}
	return fAll;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SBesideFigure::IsInFront(ECutPart ePart, const SPoint& sAt) const
{
	const uint8*	puiPart;

	puiPart = cFront.Get(sAt);
	return (puiPart != NULL) && (*puiPart == ePart);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SBesideFigure::IsFigureInFront(ECutPart ePart, const SPoint& sAt) const
{
	const uint8*	puiPart;

	puiPart = cFigureFront.Get(sAt);
	return (puiPart != NULL) && (*puiPart == ePart);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPixelKind GetKind(const SPaint& sPaint, uint8 uiWhose)
{
	int32	iMost;
	int32	iLeast;

	if (uiWhose != PW_Own)
	{
		return (uiWhose == PW_Skin) ? PK_Skin : PK_Hair;
	}
	iMost = MostOf(sPaint);
	iLeast = LeastOf(sPaint);
	if (iMost < 52)
	{
		return PK_Dark;
	}
	if (iLeast > 150)
	{
		return PK_White;
	}
	if ((iMost - iLeast > 95) && (iMost > 150))
	{
		return PK_Lit;
	}
	if ((iMost - iLeast < 12) || (sPaint.b >= iMost - 4))
	{
		return PK_Grey;
	}
	return (sPaint.r == iMost) ? PK_Brown : PK_Green;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetEyeCatch(int32 iKind)
{
	return gasPixelKinds[iKind].fEyeCatch;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetKindName(int32 iKind)
{
	return gasPixelKinds[iKind].szName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetLimbName(ELimb eLimb)
{
	return gaszLimbs[eLimb];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 Median(CListOf<float64> cNumbers)
{
	size	uiMiddle;

	cNumbers.Sort([](float64 a, float64 b) { return a < b; });
	uiMiddle = cNumbers.Num() / 2;
	return (cNumbers.Num() % 2 != 0) ? cNumbers[uiMiddle] : (cNumbers[uiMiddle - 1] + cNumbers[uiMiddle]) / 2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CListOf<CPoints> FindBits(CPointSet cPoints)
{
	CListOf<CPoints>	cBits;
	CPoints				cBit;
	SPoint				sAt;
	int32				x;
	int32				y;
	size				ui;

	while (!cPoints.IsEmpty())
	{
		cBit.Empty();
		cBit.Add(cPoints.TakeOne());
		for (ui = 0; ui < cBit.Num(); ui++)
		{
			for (x = -1; x <= 1; x++)
			{
				for (y = -1; y <= 1; y++)
				{
					sAt = cBit[ui] + SPoint{x, y};
					if (cPoints.Has(sAt))
					{
						cPoints.Remove(sAt);
						cBit.Add(sAt);
					}
				}
			}
		}
		cBits.Add(cBit);
	}
	return cBits;
}


//////////////////////////////////////////////////////////////////////////
//
// That of the nearest pixel that's on one, or the first by name of those as near as each other.
//
//////////////////////////////////////////////////////////////////////////
static ELimb FindLimbBeside(const CSlotMap& cLimbs, const SPoint& sAt, ELimb eElse)
{
	const uint8*	puiLimb;
	ELimb			eLimb;
	int32			iFar;

	eLimb = eElse;
	iFar = ALL_NEAR + 1;
	for (const SNearSpot& s : gcNear)
	{
		if (s.iFar > iFar)
		{
			break;
		}
		puiLimb = cLimbs.Get(sAt + s.sOff);
		if ((puiLimb != NULL) && ((iFar > ALL_NEAR) || (*puiLimb < eLimb)))
		{
			eLimb = (ELimb)*puiLimb;
			iFar = s.iFar;
		}
	}
	return eLimb;
}


//////////////////////////////////////////////////////////////////////////
//
// What's worn on whichever limb it's nearest is of that one.
//
//////////////////////////////////////////////////////////////////////////
static void FindLimbsOfWorn(CFigurePaints* pcPart, ECutPart ePart)
{
	CSlotMap	cLimbs;

	for (const SPixelOf<SFigurePaint>& s : *pcPart)
	{
		if (s.t.uiLimb != LB_None)
		{
			cLimbs.Set(s.At(), s.t.uiLimb);
		}
	}
	for (SPixelOf<SFigurePaint>& s : *pcPart)
	{
		if (s.t.uiLimb == LB_None)
		{
			s.t.uiLimb = (uint8)FindLimbBeside(cLimbs, s.At(), (ePart == CP_Top) ? LB_Body : LB_Seat);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Knee pads don't say which knee they're on, so they're counted with the seat.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetFaultLimb(ECutPart ePart, uint16 uiBone)
{
	ELimb	eLimb;

	if ((ePart == CP_Legs) && (uiBone == BB_Pad))
	{
		return LB_Seat;
	}
	eLimb = GetLimb(ePart, uiBone);
	switch (eLimb)
	{
	case LB_LeftFoot:	return LB_LeftShin;
	case LB_RightFoot:	return LB_RightShin;
	default:			return (uint8)eLimb;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawFigurePaints(SBesideFigure* psDest, EPaintedPerson ePerson, EFigurePose ePose, int32 iFrame, bool bBack)
{
	const SPaintedPerson*	psPerson;
	const SFigurePaint*		psThere;
	const SFigurePixel*		psPixel;
	CFigurePicture			cPicture;
	SPaintedPose			sPose;
	ECutPart				ePart;
	int32					iSlot;
	int32					x;
	int32					y;
	size					ui;

	psPerson = &gasPaintedPeople[ePerson];
	PosePainted(&sPose, psPerson, ePose, iFrame);
	for (iSlot = 0; iSlot < WS_Max; iSlot++)
	{
		ePart = GetPartOf((EWardrobeSlot)iSlot);
		DrawPaintedSlot(&cPicture, psPerson, (EWardrobeSlot)iSlot, &sPose, bBack);
		for (ui = 0; ui < cPicture.NumSeen(); ui++)
		{
			psPixel = cPicture.GetSeen(ui, &x, &y);
			psThere = psDest->acFigure[ePart].Get(x, y);
			if ((psThere == NULL) || (psPixel->fNear > psThere->fNear))
			{
				psDest->acFigure[ePart].Set(x, y, {GetFaultLimb(ePart, psPixel->uiBone), psPixel->uiTag, ShadeOf(GetShades(psPerson, (EWardrobeSlot)iSlot, psPixel->uiTag), psPixel->fBright), psPixel->fNear});
			}
		}
		cPicture.Kill();
	}
	FindLimbsOfWorn(&psDest->acFigure[CP_Legs], CP_Legs);
	FindLimbsOfWorn(&psDest->acFigure[CP_Top], CP_Top);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PutGameOn(SBesideFigure* psDest, const SGamePerson* psGame, EFigurePose ePose, int32 iStep)
{
	const SGameFrame*	psFrame;
	const SGameJoints*	psJoints;
	const uint8*		puiThere;
	SGamePaint			sPaint;
	SPoint				sFrom;
	SPoint				sAt;
	int32				iNear;
	int32				iPart;

	psFrame = psGame->Get(ePose, iStep);
	psJoints = &psFrame->sJoints;
	for (iPart = 0; iPart < CP_Max; iPart++)
	{
		sFrom = {FIGURE_FEET_X, FIGURE_FEET_Y};
		iNear = 0;
		if (iPart != CP_Legs)
		{
			sFrom = sFrom + psJoints->sHips;
			iNear = psJoints->iHips;
		}
		if (iPart == CP_Head)
		{
			sFrom = sFrom + psJoints->sHead;
			iNear += psJoints->iHead;
			psFrame = psGame->Get(FP_Standing);
		}
		for (const SPixelOf<SGamePaint>& s : psFrame->ac[iPart])
		{
			sAt = s.At() + sFrom;
			sPaint = s.t;
			sPaint.iNear += iNear;
			psDest->acGame[iPart].Set(sAt, sPaint);
			puiThere = psDest->cFront.Get(sAt);
			if ((puiThere == NULL) || (sPaint.iNear >= psDest->acGame[*puiThere].Get(sAt)->iNear))
			{
				psDest->cFront.Set(sAt, (uint8)iPart);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far the figure is from where they are.
//
//////////////////////////////////////////////////////////////////////////
static SPoint FindBeside(const SBesideFigure* psBeside)
{
	CPointSet	cFigure;
	SPoint		sBest;
	float64		fBest;
	float64		f;
	int32		iBoth;
	int32		x;
	int32		y;

	for (const CFigurePaints& cPart : psBeside->acFigure)
	{
		for (const SPixelOf<SFigurePaint>& s : cPart)
		{
			cFigure.Add(s.At());
		}
	}
	sBest = {0, 0};
	fBest = -1e30;
	for (x = -MOST_BESIDE; x <= MOST_BESIDE; x++)
	{
		for (y = -MOST_BESIDE; y <= MOST_BESIDE; y++)
		{
			iBoth = 0;
			for (const SPoint& s : cFigure)
			{
				iBoth += psBeside->cFront.Has(s.x + x, s.y + y);
			}
			f = iBoth - .5 * (abs(x) + abs(y));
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
//
//////////////////////////////////////////////////////////////////////////
static void FindFigureFront(SBesideFigure* psDest)
{
	const uint8*	puiThere;
	int32			iPart;

	for (iPart = 0; iPart < CP_Max; iPart++)
	{
		for (const SPixelOf<SFigurePaint>& s : psDest->acFigure[iPart])
		{
			puiThere = psDest->cFigureFront.Get(s.At());
			if ((puiThere == NULL) || (s.t.fNear > psDest->acFigure[*puiThere].Get(s.At())->fNear))
			{
				psDest->cFigureFront.Set(s.At(), (uint8)iPart);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SLimbNear FindLimbNear(const CFigurePaints& cPart, const SPoint& sAt)
{
	const SFigurePaint*	psPaint;

	for (const SNearSpot& s : gcNear)
	{
		if (s.iFar > NEAR_LIMB)
		{
			break;
		}
		psPaint = cPart.Get(sAt + s.sOff);
		if (psPaint != NULL)
		{
			return {psPaint->uiLimb, s.iFar};
		}
	}
	return {LB_None, NO_LIMB_NEAR};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PutBeside(SBesideFigure* psDest, const SGamePerson* psGame, EPaintedPerson ePerson, EFigurePose ePose, int32 iStep, bool bBack, bool bFarFist)
{
	SPoint	sMoved;

	*psDest = SBesideFigure();
	PutGameOn(psDest, psGame, ePose, iStep);
	DrawFigurePaints(psDest, ePerson, ePose, Greater(0, iStep - 1), bBack);
	if (!bFarFist && bBack && (ePose == FP_Running) && (iStep >= 4) && (iStep <= 6))
	{
		psDest->acFigure[CP_Top].RemoveIf([](const SPixelOf<SFigurePaint>& s) { return s.t.uiLimb == LB_RightHand; });
	}
	sMoved = FindBeside(psDest);
	for (CFigurePaints& cPart : psDest->acFigure)
	{
		cPart = cPart.Move(sMoved.x, sMoved.y);
	}
	FindFigureFront(psDest);
	for (ECutPart e : {CP_Legs, CP_Top})
	{
		for (const SPixelOf<SGamePaint>& s : psDest->acGame[e])
		{
			psDest->acLimbs[e].Set(s.At(), FindLimbNear(psDest->acFigure[e], s.At()));
		}
	}
}

