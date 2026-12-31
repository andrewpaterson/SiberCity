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
#include <string.h>
#include "PartMender.h"
#include "PythonMath.h"
#include "SiberCityLib/CityNumbers.h"


#define LEAST_TOP_BIT	4


//////////////////////////////////////////////////////////////////////////
//
// From a part's joint.
//
//////////////////////////////////////////////////////////////////////////
static CLimbPixels FromJoint(const CLimbPixels& cPixels, const SPoint& sAt)
{
	return cPixels.Move(-sAt.x, -sAt.y);
}


//////////////////////////////////////////////////////////////////////////
//
// And what an arm was painted with that they've bare, where it was painted past the figure's.
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::RemoveArms(CGamePixels* pcTop, const CLimbPixels& cPainted, const SLimbFigure* psPainted, const CLimbSample& cBody, uint32 uiArms, uint32 uiBare) const
{
	const SLimbPixel*	psFigure;
	CPoints				cGone;
	SLimbColour			sColour;
	SPoint				sFit;
	SPoint				sAt;

	sFit = FindFit(pcTop->GetPoints(), cPainted.GetPoints());
	for (SPixelOf<SGamePaint>& s : *pcTop)
	{
		sAt = s.At() - sFit;
		psFigure = GetNearest(cPainted, sAt, ALL_NEAR);
		if (psFigure == NULL)
		{
			continue;
		}
		if ((LIMB_BIT(psFigure->uiLimb) & uiArms) != 0)
		{
			cGone.Add(s.At());
		}
		else if ((psFigure->uiLimb == LB_Body) && cPainted.Has(sAt) && IsAnyNear(cPainted, sAt, 8, uiBare))
		{
			sColour = FindPainted(cBody, GetOnLimb(*cPainted.Get(sAt), psPainted));
			if (sColour.bFound && (Far(sColour.sPaint, s.t.sPaint) > 75) && (MostOf(s.t.sPaint) > 110))
			{
				s.t.sPaint = sColour.sPaint;
				s.t.uiWhose = sColour.uiWhose;
			}
		}
	}
	for (const SPoint& s : cGone)
	{
		pcTop->Remove(s);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With what was behind them filled in.
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::PutArms(CGamePixels* pcTop, const CLimbPixels& cPainted, const CLimbPixels& cShown, const SLimbFigure* psShown, const SLimbSamples& sSamples, uint32 uiArms, const SPoint& sAt, int32 iNear) const
{
	const SLimbPixel*	psWas;
	CPointSet			cHand;
	SLimbColour			sColour;
	SShades				sShades;
	bool				bArm;

	if (mbBareHands && ((uiArms & LIMB_BIT(LB_LeftHand)) != 0))
	{
		cHand = FindHand(cShown, psShown, LB_LeftHand);
	}
	for (const SPixelOf<SLimbPixel>& s : cShown)
	{
		bArm = (LIMB_BIT(s.t.uiLimb) & uiArms) != 0;
		psWas = cPainted.Get(s.At());
		if (!bArm && (pcTop->Has(s.At()) || (psWas == NULL) || (((LIMB_BIT(psWas->uiLimb) & uiArms) != 0) && (s.t.uiLimb != LB_Body))))
		{
			continue;
		}
		if (bArm && (s.t.uiTag == BT_Mesh))
		{
			sColour = GetNet(mePerson, s.t, s.At() + sAt, psShown);
		}
		else
		{
			sShades = GetShades(mePerson, WS_Top, s.t.uiTag);
			sColour = FindPainted(sSamples.ac[s.t.uiLimb], GetOnLimb(s.t, psShown));
			if (!sColour.bFound)
			{
				sColour = {true, ShadeOf(sShades, s.t.fBright), PW_Own};
			}
			if (bArm && (cHand.Has(s.At()) || (s.t.uiTag == BT_Skin)))
			{
				sColour = {true, LightSkin(mePerson, s.t.fBright), PW_Skin};
			}
			else if (bArm && (sColour.uiWhose == PW_Skin))
			{
				sColour = {true, Nearest(sColour.sPaint, GetPaints(sShades)), PW_Own};
			}
		}
		pcTop->Set(s.At(), {sColour.sPaint, sColour.uiWhose, ClampNear(128 + GetGameNear(s.t.fNear, s.y + sAt.y) - iNear)});
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Their own, out of the steps it was painted best in, with what was behind it filled in.
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MakeArmsOf(int32 iGait, uint32 uiArms, uint32 uiBare)
{
	SLimbSamples		sSamples;
	const SLimbFigure*	psPainted;
	const SLimbFigure*	psShown;
	CLimbPixels			cPainted;
	CLimbPixels			cShown;
	CGamePixels*		pcTop;
	CPointSet			cKeep;
	SPoint				sAt;
	int32				iStep;

	sSamples = TakeSamples(mePerson, mpsGame, GetPainted(iGait), GetMendedGait(iGait), CP_Top);
	for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
	{
		sAt = GetTopAt(iGait, iStep);
		pcTop = GetPart(iGait, iStep, CP_Top);
		psPainted = GetPainted(iGait)->Get(iStep);
		psShown = GetShown(iGait)->Get(iStep);
		cPainted = FromJoint(psPainted->ac[CP_Top], sAt);
		cShown = FromJoint(psShown->ac[CP_Top], sAt);
		RemoveArms(pcTop, cPainted, psPainted, sSamples.ac[LB_Body], uiArms, uiBare);
		PutArms(pcTop, cPainted, cShown, psShown, sSamples, uiArms, sAt, GetTopNear(iGait, iStep));
		cKeep = CPointSet();
		for (const SPixelOf<SLimbPixel>& s : cShown)
		{
			if (((LIMB_BIT(s.t.uiLimb) & uiArms) == 0) || IsBare(s.t.uiTag))
			{
				cKeep.Add(s.At());
			}
		}
		for (const SPixelOf<SGamePaint>& s : *pcTop)
		{
			if (!cShown.Has(s.At()))
			{
				cKeep.Add(s.At());
			}
		}
		Settle(pcTop, cKeep);
		RemoveBits(pcTop, LEAST_TOP_BIT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MakeArms(void)
{
	uint32	uiBare;
	uint32	uiArms;
	int32	iGait;

	uiBare = FindBareArms();
	for (iGait = 0; iGait < GAITS; iGait++)
	{
		uiArms = uiBare;
		if (mbBack && (iGait == 0))
		{
			uiArms |= LIMB_BIT(LB_LeftArm) | LIMB_BIT(LB_LeftHand);
		}
		if (uiArms != 0)
		{
			MakeArmsOf(iGait, uiArms, uiBare);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By the hips, and off the figure's own top.
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::RemoveScraps(CGamePixels* pcTop, const CPointSet& cFigure, const CPointSet& cBare, int32 yWaist) const
{
	static const uint8	auiTags[] = {BT_Cloth, BT_Trim, BT_Dark, BT_Metal, BT_Light};
	CPaints				cLegs;
	CPaints				cTop;
	bool				bSkirt;

	bSkirt = HasSkirt(mePerson);
	cLegs = GetPaints(GetShades(mePerson, WS_Middle, BT_Cloth));
	cLegs.AddAll(GetPaints(GetShades(mePerson, WS_Legs, BT_Dark)));
	for (uint8 uiTag : auiTags)
	{
		cTop.AddAll(GetPaints(GetShades(mePerson, WS_Top, uiTag)));
	}
	pcTop->RemoveIf([&](const SPixelOf<SGamePaint>& s)
	{
		if ((s.y < yWaist) || IsNear(cFigure, s.At(), 2))
		{
			return false;
		}
		return bSkirt || (Least(s.t.sPaint, cLegs) < Least(s.t.sPaint, cTop)) || ((s.t.uiWhose == PW_Skin) && !IsNear(cBare, s.At(), 5));
	});
}


//////////////////////////////////////////////////////////////////////////
//
// Skin that none of the figure's is by is brown cloth.
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::RemoveBrown(CGamePixels* pcTop, const CPointSet& cBare) const
{
	CPointSet	cSkin;
	int32		iOn;

	for (const SPixelOf<SGamePaint>& s : *pcTop)
	{
		if (s.t.uiWhose == PW_Skin)
		{
			cSkin.Add(s.At());
		}
	}
	for (const CPointSet& cBit : GetBits(cSkin))
	{
		iOn = 0;
		for (const SPoint& s : cBit)
		{
			iOn += IsNear(cBare, s, 2);
		}
		if (iOn * 3 >= (int32)cBit.Num())
		{
			continue;
		}
		for (const SPoint& s : cBit)
		{
			if (!IsNear(cBare, s, 2))
			{
				pcTop->Get(s)->uiWhose = PW_Own;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::PutHand(CGamePixels* pcTop, const CLimbPixels& cFigure, const CPointSet& cHand, const SPoint& sAt, int32 iNear) const
{
	const SLimbPixel*	psFigure;
	const SGamePaint*	psWas;
	SPaint				sPaint;
	int32				iSkin;

	iSkin = SumOf(gasSkins[gasPaintedPeople[mePerson].eSkin]);
	for (const SPoint& s : cHand)
	{
		psFigure = cFigure.Get(s);
		sPaint = LightSkin(mePerson, psFigure->fBright);
		psWas = pcTop->Get(s);
		if ((psWas != NULL) && (psWas->uiWhose == PW_Skin) && (.5 * iSkin < SumOf(psWas->sPaint)))
		{
			sPaint = psWas->sPaint;
		}
		pcTop->Set(s, {sPaint, PW_Skin, (psWas != NULL) ? psWas->iNear : ClampNear(128 + GetGameNear(psFigure->fNear, s.y + sAt.y) - iNear)});
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's left of a bigger one, or of a glove. cBare's what else of the figure is bare.
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::RemoveOldHand(CGamePixels* pcTop, const CPointSet& cFigure, const CPointSet& cHand, const CPointSet& cBare) const
{
	static const uint8	auiTags[] = {BT_Cloth, BT_Trim, BT_Dark, BT_Metal, BT_Light};
	CPointSet			cRest;
	CPoints				cSkin;
	CPaints				cTop;

	for (uint8 uiTag : auiTags)
	{
		cTop.AddAll(GetPaints(GetShades(mePerson, WS_Top, uiTag)));
	}
	cRest = cFigure.Without(cHand);
	pcTop->RemoveIf([&](const SPixelOf<SGamePaint>& s)
	{
		return !cFigure.Has(s.At()) && IsNear(cHand, s.At(), 8) && !IsNear(cHand, s.At(), 1) && !IsNear(cRest, s.At(), 2);
	});
	for (const SPixelOf<SGamePaint>& s : *pcTop)
	{
		if ((s.t.uiWhose == PW_Skin) && !cHand.Has(s.At()) && !IsNear(cBare, s.At(), 1) && IsNear(cHand, s.At(), 13) && !IsNear(cHand, s.At(), 1))
		{
			cSkin.Add(s.At());
		}
	}
	for (const SPoint& s : cSkin)
	{
		if (cFigure.Has(s))
		{
			pcTop->Set(s, {Nearest(pcTop->Get(s)->sPaint, cTop), PW_Own, pcTop->Get(s)->iNear});
		}
		else
		{
			pcTop->Remove(s);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool HasHandThere(const CGamePixels& cTop, const CPointSet& cHand, bool bRunning, int32 iSkin)
{
	int32	iBy;
	int32	iPainted;

	iBy = 0;
	for (const SPoint& s : cHand)
	{
		iBy += GetNearest(cTop, s, 2) != NULL;
	}
	//The arm may not have been painted where the figure's is.
	if (cHand.IsEmpty() || (iBy * 3 < 2 * (int32)cHand.Num()))
	{
		return false;
	}
	if (!bRunning)
	{
		return true;
	}
	//A running fist is painted well enough wherever there is one.
	iPainted = 0;
	for (const SPixelOf<SGamePaint>& s : cTop)
	{
		iPainted += (s.t.uiWhose == PW_Skin) && (SumOf(s.t.sPaint) > .45 * iSkin) && IsNear(cHand, s.At(), 2);
	}
	return iPainted < 4;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MendHands(void)
{
	const SLimbFigure*	psFigure;
	CGamePixels*		pcTop;
	CLimbPixels			cFigure;
	CPointSet			cPlaces;
	CPointSet			cBare;
	CPointSet			cHand;
	SPoint				sAt;
	int32				iGait;
	int32				iStep;
	int32				i;

	for (i = 0; i < GAITS * FIGURE_STEPS; i++)
	{
		iGait = i / FIGURE_STEPS;
		iStep = i % FIGURE_STEPS + 1;
		sAt = GetTopAt(iGait, iStep);
		pcTop = GetPart(iGait, iStep, CP_Top);
		psFigure = GetShown(iGait)->Get(iStep);
		cFigure = FromJoint(psFigure->ac[CP_Top], sAt);
		cPlaces = cFigure.GetPoints();
		cBare = CPointSet();
		for (const SPixelOf<SLimbPixel>& s : cFigure)
		{
			if (IsBare(s.t.uiTag))
			{
				cBare.Add(s.At());
			}
		}
		RemoveScraps(pcTop, cPlaces, cBare, GetPlace(psFigure->as[LB_Seat].sFrom, mbBack).sHips.y - (sAt.y - FIGURE_FEET_Y) - 5);
		RemoveBrown(pcTop, cBare);
		for (ELimb eHand : {LB_LeftHand, LB_RightHand})
		{
			cHand = mbBareHands ? FindHand(cFigure, psFigure, eHand) : CPointSet();
			if (HasHandThere(*pcTop, cHand, iGait != 0, SumOf(gasSkins[gasPaintedPeople[mePerson].eSkin])))
			{
				PutHand(pcTop, cFigure, cHand, sAt, GetTopNear(iGait, iStep));
				cBare = cBare.Either(cHand);
				RemoveOldHand(pcTop, cPlaces, cHand, cBare.Without(cHand));
			}
		}
		RemoveBits(pcTop, LEAST_TOP_BIT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MendSame(ELimb eLimb, int32 iGait, const int32* aiSteps, int32 iSteps)
{
	CLimbSample			cSample;
	const SLimbFigure*	psFigure;
	const SLimbPixel*	psPixel;
	SLimbColour			sColour;
	SPoint				sAt;
	int32				i;

	cSample = TakeSteps(TakeSamples(mePerson, mpsGame, GetPainted(iGait), GetMendedGait(iGait), CP_Top).ac[eLimb], aiSteps, iSteps);
	for (i = 0; i < GAITS * FIGURE_STEPS; i++)
	{
		sAt = GetTopAt(i / FIGURE_STEPS, i % FIGURE_STEPS + 1);
		psFigure = GetShown(i / FIGURE_STEPS)->Get(i % FIGURE_STEPS + 1);
		for (SPixelOf<SGamePaint>& s : *GetPart(i / FIGURE_STEPS, i % FIGURE_STEPS + 1, CP_Top))
		{
			psPixel = psFigure->ac[CP_Top].Get(s.At() + sAt);
			if ((psPixel != NULL) && (psPixel->uiLimb == eLimb) && (s.t.uiWhose == PW_Own))
			{
				sColour = FindPainted(cSample, GetOnLimb(*psPixel, psFigure));
				if (sColour.bFound)
				{
					s.t.sPaint = sColour.sPaint;
					s.t.uiWhose = sColour.uiWhose;
				}
			}
		}
	}
}


//Where something stuck out of a trunk, and in which steps.
struct SStuckOut
{
	int32	iStep;
	SPoint	sAt;
};


typedef CListOf<SStuckOut>	CStuckOut;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MendTrunkOf(int32 iGait)
{
	static const int32		aiCoatSteps[] = {8};
	CPixelMap<CStuckOut>	cAll;
	CLimbSample				cSample;
	const SLimbFigure*		psFigure;
	const SLimbPixel*		psPixel;
	const CStuckOut*		pcBeside;
	SFloat64Vec3			sNeck;
	SLimbColour				sColour;
	SPoint					sAt;
	SPoint					sFrom;
	int32					iStep;
	int32					iBeside;
	int32					i;

	cSample = TakeSamples(mePerson, mpsGame, GetPainted(iGait), GetMendedGait(iGait), CP_Top).ac[LB_Body];
	if (cSample.IsEmpty())
	{
		return;
	}
	if ((mePerson == PN_Coatwoman) && mbBack && (iGait == 0))
	{
		//Not the one that's most like the figure's.
		PutFirst(&cSample, aiCoatSteps, 1);
	}
	for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
	{
		sAt = GetTopAt(iGait, iStep);
		psFigure = GetShown(iGait)->Get(iStep);
		sNeck = GetOnScreen(psFigure->as[LB_Body].sTo, mbBack);
		for (SPixelOf<SGamePaint>& s : *GetPart(iGait, iStep, CP_Top))
		{
			psPixel = psFigure->ac[CP_Top].Get(s.At() + sAt);
			if (psPixel == NULL)
			{
				psPixel = GetNearest(psFigure->ac[CP_Top], s.At() + sAt, ALL_NEAR);
				if ((psPixel != NULL) && (psPixel->uiLimb == LB_Body))
				{
					sFrom = {PyRound(s.x + sAt.x - sNeck.x), PyRound(s.y + sAt.y - sNeck.y)};
					if (!cAll.Has(sFrom))
					{
						cAll.Set(sFrom, CStuckOut());
					}
					cAll.Get(sFrom)->Add({iStep, s.At()});
				}
			}
			else if (psPixel->uiLimb == LB_Body)
			{
				sColour = FindPainted(cSample, GetOnLimb(*psPixel, psFigure));
				if (sColour.bFound)
				{
					s.t.sPaint = sColour.sPaint;
					s.t.uiWhose = sColour.uiWhose;
				}
			}
		}
	}
	for (const SPixelOf<CStuckOut>& s : cAll)
	{
		iBeside = 0;
		for (i = 0; i < 9; i++)
		{
			pcBeside = cAll.Get(s.x + i / 3 - 1, s.y + i % 3 - 1);
			iBeside += (pcBeside != NULL) ? (int32)pcBeside->Num() : 0;
		}
		if ((iBeside < 14) && (s.t.Num() < 4))
		{
			for (const SStuckOut& sOut : s.t)
			{
				GetPart(iGait, sOut.iStep, CP_Top)->Remove(sOut.sAt);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartMender::MendTrunk(void)
{
	int32	iGait;

	for (iGait = 0; iGait < GAITS; iGait++)
	{
		MendTrunkOf(iGait);
	}
}

