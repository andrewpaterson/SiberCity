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
#include "PartMender.h"
#include "PythonMath.h"
#include "SiberCityLib/CityLayout.h"


#define ALL_LIMBS		0xffffffff
#define LEAST_HANGING	40			//Pixels: more than that isn't a scrap.
#define LOW_KNEE_STEP	4			//At this one the hand was painted out by the knee.


static const SPoint	gsFeet = {FIGURE_FEET_X, FIGURE_FEET_Y};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 FindClosestLimb(const CLimbPixels& cFigure, const SPoint& sAt)
{
	uint8	uiLimb;
	int32	iLeast;
	int32	i;

	uiLimb = LB_None;
	iLeast = 0x7fffffff;
	for (const SPixelOf<SLimbPixel>& s : cFigure)
	{
		i = GetFarSquared(s.At(), sAt);
		if ((i < iLeast) || ((i == iLeast) && (s.t.uiLimb < uiLimb)))
		{
			iLeast = i;
			uiLimb = s.t.uiLimb;
		}
	}
	return uiLimb;
}


//////////////////////////////////////////////////////////////////////////
//
// An arm that's been made whole was painted somewhere else.
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::RemoveLooseTop(CGamePixels* pcTop, const CLimbPixels& cFigure, const SPoint& sAt, uint32 uiBare) const
{
	CListOf<CPointSet>	cBits;
	size				ui;
	bool				bNear;

	if (uiBare != 0)
	{
		pcTop->RemoveIf([&](const SPixelOf<SGamePaint>& s)
		{
			return !IsAnyNear(cFigure, s.At() + sAt, 2, ALL_LIMBS) && ((LIMB_BIT(FindClosestLimb(cFigure, s.At() + sAt)) & uiBare) != 0);
		});
	}
	cBits = GetBits(pcTop->GetPoints());
	for (ui = 0; ui + 1 < cBits.Num(); ui++)
	{
		bNear = cBits[ui].Num() >= LEAST_HANGING;
		for (const SPoint& s : cBits[ui])
		{
			bNear = bNear || IsAnyNear(cFigure, s + sAt, 2, ALL_LIMBS);
		}
		if (!bNear)
		{
			for (const SPoint& s : cBits[ui])
			{
				pcTop->Remove(s);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the hand was there and nothing of the figure's is.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWhereHandWas(const CLimbPixels& cFigure, const CPointSet& cWas, const SPoint& sAt)
{
	return !cFigure.Has(sAt) && IsNear(cWas, sAt, 8) && !IsAnyNear(cFigure, sAt, 1, ALL_LIMBS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::RemoveLowered(int32 iStep, const SLimbSamples& sLegs)
{
	const SLimbFigure*	psPainted;
	const SLimbFigure*	psShown;
	const SLimbPixel*	psFigure;
	CGamePixels*		pcLegs;
	CPointSet			cWas;
	CPoints				cBehind;
	CLimbSample			cSample;
	SLimbColour			sColour;
	SPoint				sAt;
	int32				iLeast;

	psPainted = GetPainted(0)->Get(iStep);
	psShown = GetShown(0)->Get(iStep);
	pcLegs = GetPart(0, iStep, CP_Legs);
	for (const SPixelOf<SLimbPixel>& s : psPainted->ac[CP_Top])
	{
		if (s.t.uiLimb == LB_LeftHand)
		{
			cWas.Add(s.At());
		}
	}
	if (cWas.IsEmpty())
	{
		return;
	}
	pcLegs->RemoveIf([&](const SPixelOf<SGamePaint>& s) { return IsWhereHandWas(psShown->ac[CP_Legs], cWas, s.At() + gsFeet); });
	for (const SPixelOf<SGamePaint>& s : *pcLegs)
	{
		iLeast = 99;
		for (const SPoint& sWas : cWas)
		{
			iLeast = Lesser(iLeast, GetFarSquared(s.At() + gsFeet, sWas));
		}
		if (iLeast <= ((iStep == LOW_KNEE_STEP) ? 26 : 2))
		{
			cBehind.Add(s.At());
		}
	}
	for (const SPoint& s : cBehind)
	{
		psFigure = psShown->ac[CP_Legs].Get(s + gsFeet);
		if (psFigure == NULL)
		{
			if (pcLegs->Get(s)->sPaint.r > pcLegs->Get(s)->sPaint.b + 40)
			{
				pcLegs->Remove(s);
			}
			continue;
		}
		cSample.Empty();
		for (const SLimbSample& sSample : sLegs.ac[psFigure->uiLimb])
		{
			if (sSample.iStep != iStep)
			{
				cSample.Add(sSample);
			}
		}
		sColour = FindPainted(cSample, GetOnLimb(*psFigure, psPainted));
		if (sColour.bFound)
		{
			pcLegs->Set(s, {sColour.sPaint, sColour.uiWhose, pcLegs->Get(s)->iNear});
		}
	}
	sAt = GetTopAt(0, iStep);
	GetPart(0, iStep, CP_Top)->RemoveIf([&](const SPixelOf<SGamePaint>& s) { return IsWhereHandWas(psShown->ac[CP_Top], cWas, s.At() + sAt); });
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the figure has skin there, or it's on a foot or a shin.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBareLeg(const CLimbPixels& cFigure, const SPoint& sAt)
{
	const SLimbPixel*	psNearest;
	const SLimbPixel*	psPixel;

	psNearest = NULL;
	for (const SNearSpot& s : gcNear)
	{
		if (s.iFar > 4)
		{
			break;
		}
		psPixel = cFigure.Get(sAt + s.sOff);
		if (psPixel != NULL)
		{
			if (IsBare(psPixel->uiTag) || (psPixel->uiTag == BT_Shin))
			{
				return true;
			}
			psNearest = (psNearest == NULL) ? psPixel : psNearest;
		}
	}
	return (psNearest != NULL) && ((LIMB_BIT(psNearest->uiLimb) & (LIMB_BIT(LB_LeftFoot) | LIMB_BIT(LB_RightFoot) | LIMB_BIT(LB_LeftShin) | LIMB_BIT(LB_RightShin))) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::ClotheLegs(CGamePixels* pcLegs, const CLimbPixels& cFigure) const
{
	const SLimbPixel*	psFigure;
	CPoints				cCloth;
	CPoints				cSkin;
	SGamePaint			sWas;
	SPoint				sNearest;
	SPaint				sSkin;

	sSkin = gasSkins[gasPaintedPeople[mePerson].eSkin];
	for (const SPixelOf<SGamePaint>& s : *pcLegs)
	{
		psFigure = cFigure.Get(s.At() + gsFeet);
		if ((s.t.uiWhose == PW_Own) && (psFigure != NULL) && ((LIMB_BIT(psFigure->uiLimb) & SEAT_BITS) != 0))
		{
			cCloth.Add(s.At());
		}
		if (s.t.uiWhose == PW_Skin)
		{
			cSkin.Add(s.At());
		}
	}
	for (const SPoint& s : cSkin)
	{
		if (IsBareLeg(cFigure, s + gsFeet))
		{
			continue;
		}
		if (!cFigure.Has(s + gsFeet))
		{
			pcLegs->Remove(s);
			continue;
		}
		if (cCloth.IsEmpty())
		{
			continue;
		}
		sNearest = cCloth[0];
		for (const SPoint& sCloth : cCloth)
		{
			sNearest = (GetFarSquared(sCloth, s) < GetFarSquared(sNearest, s)) ? sCloth : sNearest;
		}
		sWas = *pcLegs->Get(s);
		if ((fabs((float64)sWas.sPaint.g / Greater(1, sWas.sPaint.r) - (float64)sSkin.g / sSkin.r) < .12) && (SumOf(sWas.sPaint) > .55 * SumOf(sSkin)))
		{
			sWas.sPaint = pcLegs->Get(sNearest)->sPaint;
		}
		pcLegs->Set(s, {sWas.sPaint, PW_Own, sWas.iNear});
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::RemoveLoose(void)
{
	SLimbSamples	sLegs;
	uint32			uiBare;
	int32			iGait;
	int32			iStep;

	uiBare = FindBareArms();
	uiBare |= ((uiBare & (LIMB_BIT(LB_LeftArm) | LIMB_BIT(LB_LeftHand))) != 0) ? LIMB_BIT(LB_LeftHand) : 0;
	uiBare |= ((uiBare & (LIMB_BIT(LB_RightArm) | LIMB_BIT(LB_RightHand))) != 0) ? LIMB_BIT(LB_RightHand) : 0;
	if (mbBack)
	{
		sLegs = TakeSamples(mePerson, mpsGame, GetPainted(0), FP_Walking, CP_Legs);
	}
	for (iGait = 0; iGait < GAITS; iGait++)
	{
		for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
		{
			RemoveLooseTop(GetPart(iGait, iStep, CP_Top), GetShown(iGait)->Get(iStep)->ac[CP_Top], GetTopAt(iGait, iStep), uiBare);
			if (mbBack && (iGait == 0))
			{
				RemoveLowered(iStep, sLegs);
			}
			ClotheLegs(GetPart(iGait, iStep, CP_Legs), GetShown(iGait)->Get(iStep)->ac[CP_Legs]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPartMender::IsTrunk(int32 iGait, int32 iStep, const SPoint& sAt) const
{
	const SLimbPixel*	psPixel;

	psPixel = GetNearest(GetPainted(iGait)->Get(iStep)->ac[CP_Top], sAt + gsFeet, ALL_NEAR);
	return (psPixel == NULL) || (psPixel->uiLimb == LB_Body);
}


//A place by the neck in each step.
struct SNeckStep
{
	bool	bThere;
	bool	bTrunk;
	SPaint	sPaint;
	uint8	uiWhose;
	int32	iNear;		//Than the head.
};


struct SNeckSteps
{
	SNeckStep	as[FIGURE_STEPS];
};


//////////////////////////////////////////////////////////////////////////
//
// The colour that's most like the rest, and the middle of how near they are.
//
//////////////////////////////////////////////////////////////////////////
static SGamePaint FindNeckPaint(const SNeckSteps& sSteps)
{
	SGamePaint			sBest;
	CListOf<int32>		cNears;
	int32				iLeast;
	int32				i;

	iLeast = 0x7fffffff;
	sBest = {};
	for (const SNeckStep& s : sSteps.as)
	{
		if (!s.bThere || !s.bTrunk)
		{
			continue;
		}
		i = 0;
		for (const SNeckStep& sOther : sSteps.as)
		{
			i += (sOther.bThere && sOther.bTrunk) ? Far(s.sPaint, sOther.sPaint) : 0;
		}
		if (i < iLeast)
		{
			iLeast = i;
			sBest = {s.sPaint, s.uiWhose, 0};
		}
		cNears.Add(s.iNear);
	}
	cNears.Sort([](int32 a, int32 b) { return a < b; });
	sBest.iNear = PyRound((cNears[(cNears.Num() - 1) / 2] + cNears[cNears.Num() / 2]) / 2.0);
	return sBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MendNeckOf(int32 iGait, const CPointSet& cNeck)
{
	CPixelMap<SNeckSteps>	cSteps;
	const SGameJoints*		psJoints;
	SNeckSteps				sNone;
	SGamePaint				sBest;
	SPoint					sAt;
	int32					iThere;
	int32					iTrunk;
	int32					i;

	sNone = {};
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		psJoints = &mpsGame->Get(GetMendedGait(iGait), i + 1)->sJoints;
		for (const SPixelOf<SGamePaint>& s : *GetPart(iGait, i + 1, CP_Top))
		{
			sAt = s.At() - psJoints->sHead;
			if (cNeck.Has(sAt))
			{
				if (!cSteps.Has(sAt))
				{
					cSteps.Set(sAt, sNone);
				}
				cSteps.Get(sAt)->as[i] = {true, IsTrunk(iGait, i + 1, s.At() + psJoints->sHips), s.t.sPaint, s.t.uiWhose, s.t.iNear - psJoints->iHead};
			}
		}
	}
	for (const SPixelOf<SNeckSteps>& s : cSteps)
	{
		iThere = 0;
		iTrunk = 0;
		for (const SNeckStep& sStep : s.t.as)
		{
			iThere += sStep.bThere;
			iTrunk += sStep.bThere && sStep.bTrunk;
		}
		if (iThere - iTrunk > 2)
		{
			//An arm goes past it.
			continue;
		}
		sBest = (iTrunk >= 4) ? FindNeckPaint(s.t) : SGamePaint{};
		for (i = 0; i < FIGURE_STEPS; i++)
		{
			psJoints = &mpsGame->Get(GetMendedGait(iGait), i + 1)->sJoints;
			sAt = s.At() + psJoints->sHead;
			if (iTrunk < 4)
			{
				if (s.t.as[i].bThere && s.t.as[i].bTrunk)
				{
					GetPart(iGait, i + 1, CP_Top)->Remove(sAt);
				}
			}
			else if (!s.t.as[i].bThere || s.t.as[i].bTrunk)
			{
				GetPart(iGait, i + 1, CP_Top)->Set(sAt, {sBest.sPaint, sBest.uiWhose, ClampNear(sBest.iNear + psJoints->iHead)});
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MendNeck(const CPointSet& cNeck)
{
	int32	iGait;

	for (iGait = 0; iGait < GAITS; iGait++)
	{
		MendNeckOf(iGait, cNeck);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far a colour's hue is from another's.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetHueOff(const SPaint& a, const SPaint& b)
{
	int32	iA;
	int32	iB;

	iA = Greater(1, SumOf(a));
	iB = Greater(1, SumOf(b));
	return fabs((float64)a.r / iA - (float64)b.r / iB) + fabs((float64)a.g / iA - (float64)b.g / iB) + fabs((float64)a.b / iA - (float64)b.b / iB);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPointSet FindChest(const SGameFrame* psFrame, const SPaint& sSkin, bool bRobe, float64 fOff)
{
	CPointSet	cSkin;
	CPoints		cOther;
	CPoints		cRedder;
	SPoint		sAt;
	int32		iBeside;

	for (const SPixelOf<SGamePaint>& s : psFrame->ac[CP_Top])
	{
		sAt = s.At() - psFrame->sJoints.sHead;
		if ((abs(sAt.x) > 4) || (sAt.y < 3) || (sAt.y > (bRobe ? 20 : 12)))
		{
			continue;
		}
		if ((s.t.uiWhose == PW_Skin) || ((GetHueOff(s.t.sPaint, sSkin) <= fOff) && (SumOf(s.t.sPaint) > 90)))
		{
			cSkin.Add(s.At());
		}
		else if (s.t.sPaint.r > s.t.sPaint.b * 1.5)
		{
			cOther.Add(s.At());
		}
	}
	//The darkest of it is redder.
	for (const SPoint& s : cOther)
	{
		iBeside = 0;
		for (const SPoint& sOff : gasRightFirst)
		{
			iBeside += cSkin.Has(s + sOff);
		}
		if (iBeside >= 2)
		{
			cRedder.Add(s);
		}
	}
	for (const SPoint& s : cRedder)
	{
		cSkin.Add(s);
	}
	return cSkin;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MendChest(void)
{
	const char*	szTop;
	SGameFrame*	psFrame;
	SPaint		sSkin;
	float64		fCloth;
	int32		yTop;
	int32		i;
	bool		bRobe;

	szTop = gasPaintedPeople[mePerson].szTop;
	bRobe = strcmp(szTop, "house robe") == 0;
	if (!bRobe && (strcmp(szTop, "t-shirt") != 0))
	{
		return;
	}
	sSkin = gasSkins[gasPaintedPeople[mePerson].eSkin];
	fCloth = 1e30;
	for (const SPaint& s : GetPaints(GetShades(mePerson, WS_Top, BT_Cloth)))
	{
		fCloth = PyLesser(fCloth, GetHueOff(s, sSkin));
	}
	if ((fCloth < .2) && !bRobe)
	{
		return;
	}
	for (i = 0; i < PERSON_FRAMES; i++)
	{
		if (GetFramePose(i) == FP_Lying)
		{
			continue;
		}
		psFrame = &mpsGame->as[i];
		for (const CPointSet& cBit : GetBits(FindChest(psFrame, sSkin, bRobe, (fCloth > .2) ? .1 : .07)))
		{
			yTop = 0x7fffffff;
			for (const SPoint& s : cBit)
			{
				yTop = Lesser(yTop, s.y);
			}
			if ((cBit.Num() > 2) && (bRobe || (yTop - psFrame->sJoints.sHead.y <= 7)))
			{
				for (const SPoint& s : cBit)
				{
					psFrame->ac[CP_Top].Get(s)->uiWhose = PW_Skin;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::FindBack(CNearMap* pcBack, const CPointSet& cNeck) const
{
	const SGameJoints*	psJoints;
	const int32*		piWas;
	SPoint				sAt;
	int32				i;

	for (i = 0; i < GAITS * FIGURE_STEPS; i++)
	{
		psJoints = &mpsGame->Get(GetMendedGait(i / FIGURE_STEPS), i % FIGURE_STEPS + 1)->sJoints;
		for (const SPixelOf<SGamePaint>& s : *GetPart(i / FIGURE_STEPS, i % FIGURE_STEPS + 1, CP_Top))
		{
			sAt = s.At() - psJoints->sHead;
			if (cNeck.Has(sAt) && IsTrunk(i / FIGURE_STEPS, i % FIGURE_STEPS + 1, s.At() + psJoints->sHips))
			{
				piWas = pcBack->Get(sAt);
				pcBack->Set(sAt, Greater((piWas == NULL) ? NOT_NEAR : *piWas, s.t.iNear - psJoints->iHead));
			}
		}
	}
}

