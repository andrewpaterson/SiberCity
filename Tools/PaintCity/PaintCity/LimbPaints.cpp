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
#include "LimbPaints.h"
#include "PythonMath.h"
#include "SiberCityLib/CityNumbers.h"


#define SURE_ON_LIMB	(2.6 * .6)		//Pixels from where it's looked for.
#define STRIPE_LEAST	6				//Of its pixels: a leg with fewer faces away.
#define STRIPED_LIMBS	4


static const SPaint	gsNetDark = {14, 16, 20};
static const SPaint	gsNet = {22, 24, 32};
static const SPaint	gsStripe = {255, 84, 0};


//How far out to the side a pixel of a leg is, on one of its rows or columns.
struct SStripeSpot
{
	int32	iRow;
	float64	fOut;
	SPoint	sAt;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static EWardrobeSlot GetPaintSlot(ECutPart ePart)
{
	return (ePart == CP_Legs) ? WS_Middle : WS_Top;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's behind another of the figure's parts.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBehind(const SLimbFigure* psFigure, ECutPart ePart, const SPoint& sAt, float64 fNear)
{
	const SLimbPixel*	psOther;
	int32				i;

	for (i = 0; i < CP_Max; i++)
	{
		if (i != ePart)
		{
			psOther = psFigure->ac[i].Get(sAt);
			if ((psOther != NULL) && (psOther->fNear > fNear))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPoint GetPartAt(const SGameJoints& sJoints, ECutPart ePart)
{
	SPoint	sAt;

	sAt = {FIGURE_FEET_X, FIGURE_FEET_Y};
	return (ePart == CP_Legs) ? sAt : sAt + sJoints.sHips;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TakeStep(SLimbSamples* psDest, EPaintedPerson ePerson, const SGameFrame* psFrame, const SLimbFigure* psFigure, int32 iStep, ECutPart ePart)
{
	SLimbSample			asLimbs[LB_Max];
	CGamePixels			cPixels;
	const SGamePaint*	psPaint;
	SPaint				sLike;
	SPoint				sAt;
	SPoint				sOff;
	int32				i;

	sAt = GetPartAt(psFrame->sJoints, ePart);
	cPixels = psFrame->ac[ePart].Move(sAt.x, sAt.y);
	sOff = FindFit(cPixels.GetPoints(), psFigure->ac[ePart].GetPoints());
	for (SLimbSample& s : asLimbs)
	{
		s.fGood = 0;
		s.iStep = iStep;
	}
	for (const SPixelOf<SLimbPixel>& s : psFigure->ac[ePart])
	{
		psPaint = cPixels.Get(s.At() + sOff);
		if ((psPaint == NULL) || IsBehind(psFigure, ePart, s.At(), s.t.fNear))
		{
			continue;
		}
		sLike = ShadeOf(GetShades(ePerson, GetPaintSlot(ePart), s.t.uiTag), s.t.fBright);
		asLimbs[s.t.uiLimb].cPaints.Add({GetOnLimb(s.t, psFigure), psPaint->sPaint, psPaint->uiWhose});
		asLimbs[s.t.uiLimb].fGood += 1 - Lesser(200, Far(psPaint->sPaint, sLike)) / 200.0;
	}
	for (i = 0; i < LB_Max; i++)
	{
		if (!asLimbs[i].cPaints.IsEmpty())
		{
			psDest->ac[i].Add(asLimbs[i]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLimbSamples TakeSamples(EPaintedPerson ePerson, const SGamePerson* psGame, const SLimbSteps* psSteps, EFigurePose ePose, ECutPart ePart)
{
	SLimbSamples	sSamples;
	int32			iStep;

	for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
	{
		TakeStep(&sSamples, ePerson, psGame->Get(ePose, iStep), psSteps->Get(iStep), iStep, ePart);
	}
	for (CLimbSample& cSample : sSamples.ac)
	{
		cSample.Sort([](const SLimbSample& a, const SLimbSample& b) { return a.fGood > b.fGood; });
	}
	return sSamples;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLimbSample TakeSteps(const CLimbSample& cSample, const int32* aiSteps, int32 iSteps)
{
	CLimbSample	cSome;
	int32		i;

	for (i = 0; i < iSteps; i++)
	{
		for (const SLimbSample& s : cSample)
		{
			if (s.iStep == aiSteps[i])
			{
				cSome.Add(s);
			}
		}
	}
	return cSome;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PutFirst(CLimbSample* pcSample, const int32* aiSteps, int32 iSteps)
{
	CLimbSample	cFirst;
	int32		i;

	cFirst = TakeSteps(*pcSample, aiSteps, iSteps);
	for (const SLimbSample& s : *pcSample)
	{
		for (i = 0; (i < iSteps) && (aiSteps[i] != s.iStep); i++)
		{
		}
		if (i == iSteps)
		{
			cFirst.Add(s);
		}
	}
	*pcSample = cFirst;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLimbSample TakeOwn(const CLimbSample& cSample)
{
	CLimbSample	cOwn;

	for (const SLimbSample& s : cSample)
	{
		cOwn.Add({s.fGood, s.iStep, {}});
		for (const SLimbPaint& sPaint : s.cPaints)
		{
			if (sPaint.uiWhose != PW_Skin)
			{
				cOwn.Tail().cPaints.Add(sPaint);
			}
		}
	}
	return cOwn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLimbColour FindPainted(const CLimbSample& cSample, const SOnLimb& sOn)
{
	SLimbColour			sBest;
	const SLimbPaint*	psNearest;
	float64				fNearest;
	float64				fBest;
	float64				f;

	sBest.bFound = false;
	fBest = 0;
	for (const SLimbSample& s : cSample)
	{
		psNearest = NULL;
		fNearest = 0;
		for (const SLimbPaint& sPaint : s.cPaints)
		{
			f = (sPaint.sOn.fAlong - sOn.fAlong) * (sPaint.sOn.fAlong - sOn.fAlong) + (sPaint.sOn.fAcross - sOn.fAcross) * (sPaint.sOn.fAcross - sOn.fAcross);
			if ((psNearest == NULL) || (f < fNearest))
			{
				psNearest = &sPaint;
				fNearest = f;
			}
		}
		if (psNearest == NULL)
		{
			continue;
		}
		f = PyHypot(psNearest->sOn.fAlong - sOn.fAlong, psNearest->sOn.fAcross - sOn.fAcross);
		if (f <= SURE_ON_LIMB)
		{
			return {true, psNearest->sPaint, psNearest->uiWhose};
		}
		if (!sBest.bFound || (f < fBest))
		{
			sBest = {true, psNearest->sPaint, psNearest->uiWhose};
			fBest = f;
		}
	}
	return sBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLimbColour GetNet(EPaintedPerson ePerson, const SLimbPixel& sPixel, const SPoint& sAt, const SLimbFigure* psFigure)
{
	SPoint	sJoint;
	SPaint	sSkin;
	int32	iShade;
	bool	bLeft;

	sJoint = {0, 0};
	if ((sPixel.uiLimb != LB_Body) && (sPixel.uiLimb != LB_Seat) && (sPixel.uiLimb != LB_Skirt))
	{
		sJoint = GetPlace(psFigure->as[sPixel.uiLimb].sFrom, psFigure->bBack).sHips;
	}
	if (PyRemainder(sAt.x + sAt.y + sJoint.x + sJoint.y, 2) != 0)
	{
		//No darker than half lit, or an arm behind them looks like cloth.
		iShade = Greater(2, Lesser(PAINTED_SHADES - 1, (int32)(sPixel.fBright * 5 + .1)));
		sSkin = GetShades(ePerson, WS_Top, BT_Skin).as[iShade];
		bLeft = (LB_LeftArm <= sPixel.uiLimb) && (sPixel.uiLimb <= LB_LeftThigh);
		return {true, Darken(sSkin, bLeft ? .93 : .84), PW_Skin};
	}
	return {true, (sPixel.fBright < .7) ? gsNetDark : gsNet, PW_Own};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint LightSkin(EPaintedPerson ePerson, float64 fBright)
{
	static const float64	afLights[] = {.55, .74, .90, 1.};

	return Darken(gasSkins[gasPaintedPeople[ePerson].eSkin], afLights[Greater(0, Lesser(3, (int32)(fBright * 4.1)))]);
}


//////////////////////////////////////////////////////////////////////////
//
// What it's to be, or as it is.
//
//////////////////////////////////////////////////////////////////////////
static SGamePaint SettlePixel(const CGamePixels& cPixels, const CPointSet& cKeep, const SPixelOf<SGamePaint>& s, bool* pbChanged)
{
	const SGamePaint*	apsBeside[8];
	const SGamePaint*	psBeside;
	const SGamePaint*	psMost;
	int32				iBeside;
	int32				iLeast;
	int32				iFar;
	int32				i;
	int32				j;

	iBeside = 0;
	for (i = 0; i < 9; i++)
	{
		if (i == 4)
		{
			continue;
		}
		psBeside = cPixels.Get(s.x + i / 3 - 1, s.y + i % 3 - 1);
		if ((psBeside != NULL) && !cKeep.Has(s.x + i / 3 - 1, s.y + i % 3 - 1))
		{
			if (Far(s.t.sPaint, psBeside->sPaint) < 34)
			{
				return s.t;
			}
			apsBeside[iBeside] = psBeside;
			iBeside++;
		}
	}
	if ((iBeside < 4) || (MostOf(s.t.sPaint) > 105))
	{
		return s.t;
	}
	psMost = NULL;
	iLeast = 0;
	for (i = 0; i < iBeside; i++)
	{
		iFar = 0;
		for (j = 0; j < iBeside; j++)
		{
			iFar += Far(apsBeside[i]->sPaint, apsBeside[j]->sPaint);
		}
		if ((psMost == NULL) || (iFar < iLeast))
		{
			psMost = apsBeside[i];
			iLeast = iFar;
		}
	}
	*pbChanged = true;
	return {psMost->sPaint, psMost->uiWhose, s.t.iNear};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Settle(CGamePixels* pcPixels, const CPointSet& cKeep)
{
	CGamePixels	cWas;
	int32		iRound;
	bool		bChanged;

	for (iRound = 0; iRound < 2; iRound++)
	{
		cWas = *pcPixels;
		bChanged = false;
		for (SPixelOf<SGamePaint>& s : *pcPixels)
		{
			if (!cKeep.Has(s.At()))
			{
				s.t = SettlePixel(cWas, cKeep, s, &bChanged);
			}
		}
		if (!bChanged)
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsMostlyBare(const SLimbSteps* psSteps, const SLimbSteps* psMore)
{
	const SLimbFigure*	psFigure;
	int32				iBare;
	int32				iAll;
	int32				i;

	iBare = 0;
	iAll = 0;
	for (i = 0; i < 2 * FIGURE_STEPS; i++)
	{
		if ((i >= FIGURE_STEPS) && (psMore == NULL))
		{
			break;
		}
		psFigure = (i < FIGURE_STEPS) ? &psSteps->as[i] : &psMore->as[i - FIGURE_STEPS];
		for (ELimb eHand : {LB_LeftHand, LB_RightHand})
		{
			for (const SPoint& s : FindHand(psFigure->ac[CP_Top], psFigure, eHand))
			{
				iAll++;
				iBare += psFigure->ac[CP_Top].Get(s)->uiTag == BT_Skin;
			}
		}
	}
	return iBare >= .1 * iAll;
}


//////////////////////////////////////////////////////////////////////////
//
// The furthest out to its own side of each row of a leg, or of each column if it's more across than down.
//
//////////////////////////////////////////////////////////////////////////
static CListOf<SStripeSpot> FindStripe(const SLimbFigure* psFigure, ELimb eLimb, const SFloat64Vec3& sSide)
{
	CListOf<SStripeSpot>	cStripe;
	SStripeSpot				sSpot;
	SStripeSpot*			psRow;
	SLimbEnds				sEnds;
	SFloat64Vec3			d;
	SFloat64Vec3			f;
	SFloat64Vec3			sFrom;
	SFloat64Vec3			sTo;
	float64					t;
	float64					fOut;
	bool					bLeft;
	bool					bDown;
	bool					bThigh;

	bLeft = (eLimb == LB_LeftThigh) || (eLimb == LB_LeftShin);
	bThigh = (eLimb == LB_LeftThigh) || (eLimb == LB_RightThigh);
	sEnds = psFigure->as[eLimb];
	d = Less(sEnds.sTo, sEnds.sFrom);
	sFrom = GetOnScreen(sEnds.sFrom, psFigure->bBack);
	sTo = GetOnScreen(sEnds.sTo, psFigure->bBack);
	bDown = fabs(sTo.y - sFrom.y) >= fabs(sTo.x - sFrom.x);
	for (const SPixelOf<SLimbPixel>& s : psFigure->ac[CP_Legs])
	{
		if (s.t.uiLimb != eLimb)
		{
			continue;
		}
		t = Dot(Less(s.t.sAt, sEnds.sFrom), d) / Dot(d, d);
		f = Less(s.t.sAt, Sum(sEnds.sFrom, Scale(d, t)));
		fOut = Dot(f, sSide) / Length(sSide) * (bLeft ? 1 : -1);
		if ((Length(f) <= 0) || (fOut <= .45 * Length(f)) || ((t >= .72) && !bThigh))
		{
			continue;
		}
		sSpot = {bDown ? s.y : s.x, fOut / Length(f), {s.x - FIGURE_FEET_X, s.y - FIGURE_FEET_Y}};
		psRow = NULL;
		for (SStripeSpot& sRow : cStripe)
		{
			psRow = (sRow.iRow == sSpot.iRow) ? &sRow : psRow;
		}
		if (psRow == NULL)
		{
			cStripe.Add(sSpot);
		}
		else if ((sSpot.fOut > psRow->fOut) || ((sSpot.fOut == psRow->fOut) && ((sSpot.sAt.x > psRow->sAt.x) || ((sSpot.sAt.x == psRow->sAt.x) && (sSpot.sAt.y > psRow->sAt.y)))))
		{
			*psRow = sSpot;
		}
	}
	return cStripe;
}


//////////////////////////////////////////////////////////////////////////
//
// One stripe down the outside of each leg, to the boot, wherever that can be seen: a pixel for each one along it. What was
// painted of any is taken off.
//
//////////////////////////////////////////////////////////////////////////
static void PaintStripe(CGamePixels* pcLegs, const SLimbFigure* psFigure)
{
	static const ELimb		aeLimbs[STRIPED_LIMBS] = {LB_LeftThigh, LB_LeftShin, LB_RightThigh, LB_RightShin};
	CListOf<SStripeSpot>	cStripe;
	CPaints					cDark;
	SFloat64Vec3			sSide;

	for (const SPixelOf<SGamePaint>& s : *pcLegs)
	{
		if (Spread(s.t.sPaint) < 40)
		{
			cDark.Add(s.t.sPaint);
		}
	}
	cDark.Sort([](const SPaint& a, const SPaint& b) { return SumOf(a) < SumOf(b); });
	for (SPixelOf<SGamePaint>& s : *pcLegs)
	{
		if (s.t.sPaint.r > s.t.sPaint.b + 70)
		{
			s.t.sPaint = cDark[cDark.Num() / 3];
		}
	}
	sSide = Less(psFigure->as[LB_LeftThigh].sFrom, psFigure->as[LB_RightThigh].sFrom);
	for (ELimb eLimb : aeLimbs)
	{
		cStripe = FindStripe(psFigure, eLimb, sSide);
		if (cStripe.Num() < STRIPE_LEAST)
		{
			continue;
		}
		for (const SStripeSpot& s : cStripe)
		{
			if (pcLegs->Has(s.sAt))
			{
				pcLegs->Get(s.sAt)->sPaint = gsStripe;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One pixel of a limb, from the figure's.
//
//////////////////////////////////////////////////////////////////////////
static SLimbColour DressPixel(EPaintedPerson ePerson, ECutPart ePart, const SPixelOf<SLimbPixel>& s, const SLimbFigure* psFigure, const CLimbSample& cSample, const CLimbSample& cOwn, bool bHand)
{
	SLimbColour	sColour;
	SPaint		sWas;

	if (s.t.uiTag == BT_Mesh)
	{
		sColour = GetNet(ePerson, s.t, s.At(), psFigure);
	}
	else
	{
		sColour = FindPainted(cSample, GetOnLimb(s.t, psFigure));
	}
	if (!sColour.bFound)
	{
		sColour = {true, ShadeOf(GetShades(ePerson, GetPaintSlot(ePart), s.t.uiTag), s.t.fBright), PW_Own};
	}
	if (bHand)
	{
		return {true, LightSkin(ePerson, s.t.fBright), PW_Skin};
	}
	if ((ePart == CP_Top) && (s.t.uiTag != BT_Mesh) && (sColour.uiWhose == PW_Skin) && ((s.t.uiTag != BT_Skin) || IsArm(s.t.uiLimb)))
	{
		//Skin that was painted over a sleeve.
		sWas = sColour.sPaint;
		sColour = FindPainted(cOwn, GetOnLimb(s.t, psFigure));
		if (!sColour.bFound)
		{
			sColour = {true, Nearest(sWas, GetPaints(GetShades(ePerson, WS_Top, (s.t.uiTag != BT_Skin) ? s.t.uiTag : BT_Cloth))), PW_Own};
		}
	}
	return sColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DressLimbs(SGamePerson* psGame, EPaintedPerson ePerson, EFigurePose ePose, const SLimbSteps* psPainted, const SLimbSteps* psShown)
{
	static const int32	aiShinSteps[] = {1, 3, 4};
	SLimbSamples		sSamples;
	SLimbSamples		sOwn;
	const SLimbFigure*	psFigure;
	SGameFrame*			psFrame;
	CGamePixels			cPixels;
	CPointSet			cKeep;
	CPointSet			cHands;
	SLimbColour			sColour;
	SPoint				sAt;
	int32				iNear;
	int32				iStep;
	int32				i;
	bool				bBare;

	bBare = IsMostlyBare(psPainted, NULL);
	for (ECutPart ePart : {CP_Top, CP_Legs})
	{
		sSamples = TakeSamples(ePerson, psGame, psPainted, ePose, ePart);
		for (i = 0; i < LB_Max; i++)
		{
			sOwn.ac[i] = TakeOwn(sSamples.ac[i]);
		}
		if ((ePerson == PN_Gangwoman2) && psPainted->as[0].bBack && (ePose == FP_Running))
		{
			//The one that's most like the figure's has something on it that it shouldn't.
			PutFirst(&sSamples.ac[LB_LeftShin], aiShinSteps, 3);
		}
		for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
		{
			psFigure = psShown->Get(iStep);
			psFrame = psGame->Get(ePose, iStep);
			sAt = GetPartAt(psFrame->sJoints, ePart);
			iNear = (ePart == CP_Legs) ? 0 : psFrame->sJoints.iHips;
			cPixels = CGamePixels();
			cKeep = CPointSet();
			cHands = CPointSet();
			if ((ePart == CP_Top) && bBare)
			{
				cHands = FindHand(psFigure->ac[CP_Top], psFigure, LB_LeftHand).Either(FindHand(psFigure->ac[CP_Top], psFigure, LB_RightHand));
			}
			for (const SPixelOf<SLimbPixel>& s : psFigure->ac[ePart])
			{
				sColour = DressPixel(ePerson, ePart, s, psFigure, sSamples.ac[s.t.uiLimb], sOwn.ac[s.t.uiLimb], cHands.Has(s.At()));
				if ((s.t.uiTag == BT_Mesh) || (s.t.uiLimb == LB_Body))
				{
					cKeep.Add(s.At() - sAt);
				}
				cPixels.Set(s.At() - sAt, {sColour.sPaint, sColour.uiWhose, ClampNear(128 + GetGameNear(s.t.fNear, s.y) - iNear)});
			}
			Settle(&cPixels, cKeep);
			if ((ePart == CP_Legs) && (ePerson == PN_Suitman))
			{
				PaintStripe(&cPixels, psFigure);
			}
			psFrame->ac[ePart] = cPixels;
		}
	}
}

