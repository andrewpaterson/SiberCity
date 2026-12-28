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
#include "PoseMender.h"
#include "ClothesMatcher.h"
#include "PartMender.h"
#include "PythonMath.h"
#include "SiberCityLib/CityLayout.h"


#define BOOT_ROWS		9			//How high boots are from the lowest of their column,
#define BOOT_REACH		13			//and from the lowest of all: the farther boot is higher up a picture.
#define SHOE_ROWS		4
#define SHIN_LIGHTER	90			//Than the dark boots they were painted in.
#define WALK_STEPS		8
#define STRIPE_SPOTS	20
#define THIGH_LIGHT		110			//The punk's skin is lighter than this.
#define SMOOTH_ROUNDS	3
#define AROUND			9			//Of a place and the 8 beside it.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPoint GetAround(const SPoint& sAt, int32 i)
{
	return {sAt.x + i / 3 - 1, sAt.y + i % 3 - 1};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsGrey(const SPaint& s)
{
	return (Spread(s) < 48) && (s.b >= s.r - 6);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsLitBlue(const SPaint& s)
{
	return s.b > s.r + 90;
}


//////////////////////////////////////////////////////////////////////////
//
// Those of a part's pixels that fIs says, in the one of some colours that's as light.
//
//////////////////////////////////////////////////////////////////////////
template<class F>
static void Recolour(CGamePixels* pcPart, const CPaints& cColours, F fIs)
{
	SPaint	sBest;
	int32	iLight;

	if (cColours.IsEmpty())
	{
		return;
	}
	for (SPixelOf<SGamePaint>& s : *pcPart)
	{
		if (!fIs(s))
		{
			continue;
		}
		iLight = SumOf(s.t.sPaint);
		sBest = cColours[0];
		for (const SPaint& sColour : cColours)
		{
			sBest = (abs(SumOf(sColour) - iLight) < abs(SumOf(sBest) - iLight)) ? sColour : sBest;
		}
		s.t.sPaint = sBest;
		s.t.uiWhose = PW_Own;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The colours of those of a part's pixels that fIs says.
//
//////////////////////////////////////////////////////////////////////////
template<class F>
static CPaints TakeColours(const CGamePixels& cPart, F fIs)
{
	CPaints	cColours;

	for (const SPixelOf<SGamePaint>& s : cPart)
	{
		if (fIs(s))
		{
			cColours.Add(s.t.sPaint);
		}
	}
	return cColours;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::Init(EPaintedPerson ePerson, bool bBack, SGamePerson* psGame)
{
	mePerson = ePerson;
	mbBack = bBack;
	mpsGame = psGame;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels* CPoseMender::GetPart(ECutPart ePart, EFigurePose ePose, int32 iStep) const
{
	return &mpsGame->Get(ePose, iStep)->ac[ePart];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint CPoseMender::GetHips(EFigurePose ePose, int32 iStep) const
{
	return mpsGame->Get(ePose, iStep)->sJoints.sHips;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint CPoseMender::GetHead(EFigurePose ePose, int32 iStep) const
{
	return mpsGame->Get(ePose, iStep)->sJoints.sHead;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::HideFists(void)
{
	SPoint	sHead;
	int32	iStep;

	for (iStep = 4; iStep <= 6; iStep++)
	{
		sHead = GetHead(FP_Running, iStep);
		GetPart(CP_Top, FP_Running, iStep)->RemoveIf([&](const SPixelOf<SGamePaint>& s)
		{
			return ((s.x < sHead.x) && (s.y < sHead.y + 1)) || ((s.x < sHead.x - 4) && (s.y < sHead.y + 3));
		});
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsDarkThere(const CGamePixels& cPixels, int32 x, int32 y)
{
	const SGamePaint*	ps;

	ps = cPixels.Get(x, y);
	return (ps == NULL) || (MostOf(ps->sPaint) < 34);
}


//////////////////////////////////////////////////////////////////////////
//
// How far right on a row what's to go is, or left of all of it if nothing is.
//
//////////////////////////////////////////////////////////////////////////
static int32 FindStripEnd(const CGamePixels& cLegs, int32 y, int32 xLeft, int32 xRight, bool bSkirt, bool* pbGap)
{
	const SGamePaint*	ps;
	int32				xFirst;
	int32				xGap;
	int32				xBare;
	int32				iPast;
	int32				iSeen;
	int32				x;
	bool				bPast;

	*pbGap = false;
	for (xFirst = xLeft; (xFirst <= xRight) && IsDarkThere(cLegs, xFirst, y); xFirst++)
	{
	}
	if (xFirst > xRight)
	{
		return xLeft - 1;
	}
	for (xGap = xFirst + 1; (xGap < xFirst + 5) && !IsDarkThere(cLegs, xGap, y); xGap++)
	{
	}
	iPast = 0;
	for (x = xGap + 1; x <= xRight; x++)
	{
		iPast += !IsDarkThere(cLegs, x, y);
	}
	if ((xGap < xFirst + 5) && (iPast >= 3))
	{
		*pbGap = true;
		return xGap;
	}
	xBare = xLeft - 1;
	iSeen = 0;
	for (x = xLeft; (x <= xRight) && (iSeen < 4); x++)
	{
		ps = cLegs.Get(x, y);
		iSeen += ps != NULL;
		xBare = ((ps != NULL) && (ps->uiWhose == PW_Skin)) ? x : xBare;
	}
	bPast = false;
	for (x = xBare + 1; x <= xRight; x++)
	{
		bPast = bPast || (!IsDarkThere(cLegs, x, y) && (cLegs.Get(x, y)->uiWhose == PW_Own));
	}
	return (bSkirt && bPast) ? xBare : xLeft - 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::RemoveFarStrip(void)
{
	CGamePixels*		pcLegs;
	const SGamePaint*	ps;
	int32				xLeft;
	int32				xRight;
	int32				xEnd;
	int32				yTop;
	int32				yLow;
	int32				x;
	int32				y;
	bool				bGap;

	pcLegs = GetPart(CP_Legs, FP_Running, 8);
	yTop = pcLegs->GetTop();
	yLow = pcLegs->GetLow();
	xLeft = pcLegs->GetLeft();
	xRight = pcLegs->GetRight();
	for (y = yTop; y < yLow - 14; y++)
	{
		xEnd = FindStripEnd(*pcLegs, y, xLeft, xRight, HasSkirt(mePerson), &bGap);
		//Only what's bare goes if it wasn't for a gap.
		for (x = xLeft; x <= xEnd; x++)
		{
			ps = pcLegs->Get(x, y);
			if ((ps != NULL) && (bGap || (ps->uiWhose == PW_Skin)))
			{
				pcLegs->Remove(x, y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::RemoveFloating(void)
{
	CListOf<CPointSet>	cBits;
	CGamePixels*		pcTop;
	EFigurePose			ePose;
	int32				iMost;
	int32				i;
	size				ui;

	for (i = 0; i < PERSON_FRAMES; i++)
	{
		ePose = GetFramePose(i);
		if ((ePose == FP_Walking) || (ePose == FP_Running) || (ePose == FP_Lying))
		{
			continue;
		}
		pcTop = &mpsGame->as[i].ac[CP_Top];
		cBits = GetBits(pcTop->GetPoints());
		for (ui = 0; ui + 1 < cBits.Num(); ui++)
		{
			iMost = 0;
			for (const SPoint& s : cBits[ui])
			{
				iMost = Greater(iMost, MostOf(pcTop->Get(s)->sPaint));
			}
			if ((cBits[ui].Num() >= 14) || (iMost >= 70))
			{
				continue;
			}
			for (const SPoint& s : cBits[ui])
			{
				pcTop->Remove(s);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The skin round a place, dark to light.
//
//////////////////////////////////////////////////////////////////////////
static CPaints FindSkinAround(const CGamePixels& cPart, const SPoint& sAt)
{
	const SGamePaint*	ps;
	CPaints				cSkin;
	int32				i;

	for (i = 0; i < AROUND; i++)
	{
		ps = cPart.Get(GetAround(sAt, i));
		if ((ps != NULL) && (ps->uiWhose == PW_Skin))
		{
			cSkin.Add(ps->sPaint);
		}
	}
	cSkin.Sort([](const SPaint& a, const SPaint& b) { return SumOf(a) < SumOf(b); });
	return cSkin;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::LowerFarShoulders(void)
{
	SGameFrame*		psFrame;
	CGamePixels*	pcTop;
	SGamePaint*		ps;
	CPoints			cSpecks;
	CPaints			cSkin;
	SPoint			sHead;
	int32			yNear;
	int32			i;

	for (i = 0; i < PERSON_FRAMES; i++)
	{
		if (GetFramePose(i) == FP_Lying)
		{
			continue;
		}
		psFrame = &mpsGame->as[i];
		pcTop = &psFrame->ac[CP_Top];
		sHead = psFrame->sJoints.sHead;
		yNear = 0x7fffffff;
		for (const SPixelOf<SGamePaint>& s : *pcTop)
		{
			if ((-8 <= s.x - sHead.x) && (s.x - sHead.x <= -4) && (s.y > sHead.y - 1))
			{
				yNear = Lesser(yNear, s.y);
			}
		}
		if (yNear == 0x7fffffff)
		{
			continue;
		}
		pcTop->RemoveIf([&](const SPixelOf<SGamePaint>& s) { return (s.x > sHead.x) && (s.y < yNear - 1); });
		//Specks of what the figure had on there.
		cSpecks.Empty();
		for (const SPixelOf<SGamePaint>& s : *pcTop)
		{
			if ((s.y < sHead.y + 7) && IsGrey(s.t.sPaint) && (s.t.uiWhose == PW_Own) && (FindSkinAround(*pcTop, s.At()).Num() >= 3))
			{
				cSpecks.Add(s.At());
			}
		}
		for (const SPoint& s : cSpecks)
		{
			cSkin = FindSkinAround(*pcTop, s);
			ps = pcTop->Get(s);
			ps->sPaint = cSkin[cSkin.Num() / 2];
			ps->uiWhose = PW_Skin;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::RemoveTuft(void)
{
	SPoint	sHead;
	int32	iStep;

	for (EFigurePose ePose : {FP_Walking, FP_Running})
	{
		for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
		{
			sHead = GetHead(ePose, iStep);
			GetPart(CP_Top, ePose, iStep)->RemoveIf([&](const SPixelOf<SGamePaint>& s)
			{
				return (s.x < sHead.x - 4) && (s.y < sHead.y + 9) && (s.t.uiWhose != PW_Skin) && IsGrey(s.t.sPaint);
			});
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::DimLoader(void)
{
	for (int32 iStep : {3, 7})
	{
		for (SPixelOf<SGamePaint>& s : *GetPart(CP_Top, FP_Running, iStep))
		{
			if (LeastOf(s.t.sPaint) > 120)
			{
				s.t.sPaint = Darken(s.t.sPaint, .42);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::ClotheGangwoman(void)
{
	CGamePixels*	pcTop;
	SPoint			sHead;
	int32			iSkin;
	auto			fIsCloth = [](const SPixelOf<SGamePaint>& s) { return (s.t.uiWhose == PW_Own) && (Spread(s.t.sPaint) < 30) && (MostOf(s.t.sPaint) < 75); };

	if (mbBack)
	{
		pcTop = GetPart(CP_Top, FP_RunningForward);
		sHead = GetHead(FP_RunningForward, 0);
		Recolour(pcTop, TakeColours(*pcTop, fIsCloth), [&](const SPixelOf<SGamePaint>& s) { return (s.t.uiWhose != PW_Own) && (s.x > sHead.x - 6) && (s.y > sHead.y + 10); });
		return;
	}
	iSkin = SumOf(gasSkins[gasPaintedPeople[PN_Gangwoman].eSkin]);
	for (EFigurePose ePose : {FP_Leaning, FP_LeaningToHead, FP_LeaningInPockets})
	{
		pcTop = GetPart(CP_Top, ePose);
		sHead = GetHead(ePose, 0);
		auto	fIsShaded = [&](const SPixelOf<SGamePaint>& s) { return (s.t.uiWhose == PW_Skin) && (SumOf(s.t.sPaint) < .8 * iSkin) && (s.y < sHead.y + 18); };

		pcTop->RemoveIf([&](const SPixelOf<SGamePaint>& s) { return fIsShaded(s) && (s.y < sHead.y + 10) && ((s.x < sHead.x - 6) || (s.x > sHead.x + 4)); });
		Recolour(pcTop, TakeColours(*pcTop, fIsCloth), fIsShaded);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::RemoveOldHand(void)
{
	for (EFigurePose ePose : {FP_StandingToHead, FP_StandingReaching, FP_StandingInPockets})
	{
		GetPart(CP_Legs, ePose)->RemoveIf([](const SPixelOf<SGamePaint>& s) { return (s.x < -5) && (-21 < s.y) && (s.y < -12); });
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::PutBootOn(void)
{
	CGamePixels*	pcLegs;

	for (EFigurePose ePose : {FP_Leaning, FP_LeaningToHead, FP_LeaningInPockets})
	{
		pcLegs = GetPart(CP_Legs, ePose);
		for (const SPixelOf<SGamePaint>& s : *GetPart(CP_Legs, FP_Standing))
		{
			if ((s.x <= 0) && (s.y >= -7) && (MostOf(s.t.sPaint) < 130) && !pcLegs->Has(s.x - 4, s.y + 1))
			{
				pcLegs->Set(s.x - 4, s.y + 1, s.t);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPoint CPoseMender::GetNearShoulder(EFigurePose ePose, int32 iStep) const
{
	SPaintedPose	sPose;

	PosePainted(&sPose, &gasPaintedPeople[mePerson], ePose, Greater(0, iStep - 1));
	return GetPlace(sPose.sArms.asSides[1].sShoulder, mbBack).sHips;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::MendCoatSteel(void)
{
	CGamePixels		cSteel;			//From the shoulder.
	CGamePixels*	pcTop;
	CGamePixels*	pcLegs;
	SGamePaint*		ps;
	SPoint			sShoulder;
	SPoint			sHips;
	SPoint			sAt;
	int32			iStep;

	sShoulder = GetNearShoulder(FP_Standing, 0);
	for (const SPixelOf<SGamePaint>& s : *GetPart(CP_Top, FP_Standing))
	{
		sAt = s.At() + GetHips(FP_Standing, 0) - sShoulder;
		if (IsGrey(s.t.sPaint) && (MostOf(s.t.sPaint) > 72) && (abs(sAt.x) <= 4) && (abs(sAt.y) <= 5))
		{
			cSteel.Set(sAt, s.t);
		}
	}
	for (EFigurePose ePose : {FP_Walking, FP_Running})
	{
		for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
		{
			pcTop = GetPart(CP_Top, ePose, iStep);
			sShoulder = GetNearShoulder(ePose, iStep);
			sHips = GetHips(ePose, iStep);
			Recolour(pcTop, TakeColours(*pcTop, [](const SPixelOf<SGamePaint>& s) { return (s.t.uiWhose == PW_Own) && (44 < MostOf(s.t.sPaint)) && (MostOf(s.t.sPaint) <= 80) && (Spread(s.t.sPaint) < 24); }),
				[&](const SPixelOf<SGamePaint>& s) { return IsGrey(s.t.sPaint) && (MostOf(s.t.sPaint) > 92) && (s.y + sHips.y < sShoulder.y + 7); });
			for (const SPixelOf<SGamePaint>& s : cSteel)
			{
				ps = pcTop->Get(s.At() + sShoulder - sHips);
				if (ps != NULL)
				{
					ps->sPaint = s.t.sPaint;
					ps->uiWhose = PW_Own;
				}
			}
		}
	}
	//The hem's edge, that's splashed up her coat in one step.
	pcLegs = GetPart(CP_Legs, FP_Walking, 2);
	Recolour(pcLegs, TakeColours(*pcLegs, [](const SPixelOf<SGamePaint>& s) { return IsGrey(s.t.sPaint) && (44 < MostOf(s.t.sPaint)) && (MostOf(s.t.sPaint) < 90); }),
		[](const SPixelOf<SGamePaint>& s) { return (s.t.sPaint.r > s.t.sPaint.b * 2) && (s.t.sPaint.r > 80) && (s.y < -7); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::MendCrouchingShin(void)
{
	SGameFrame*			psForward;
	SGameFrame*			psReaching;
	const SGamePaint*	psWas;
	CGamePixels*		pcLegs;
	CPoints				cShin;
	SGamePaint			sPaint;
	SPoint				sHips;

	psForward = mpsGame->Get(FP_CrouchingForward);
	psReaching = mpsGame->Get(FP_CrouchingReaching);
	pcLegs = &psReaching->ac[CP_Legs];
	sHips = psReaching->sJoints.sHips;
	for (const SPixelOf<SGamePaint>& s : psReaching->ac[CP_Top])
	{
		if (!psForward->ac[CP_Top].Has(s.At()) && (s.y + sHips.y > -15))
		{
			cShin.Add(s.At());
		}
	}
	for (const SPoint& s : cShin)
	{
		sPaint = *psReaching->ac[CP_Top].Get(s);
		psReaching->ac[CP_Top].Remove(s);
		sPaint.iNear = ClampNear(sPaint.iNear + psReaching->sJoints.iHips);
		psWas = pcLegs->Get(s + sHips);
		if ((psWas == NULL) || (sPaint.iNear >= psWas->iNear))
		{
			pcLegs->Set(s + sHips, sPaint);
		}
	}
	psForward->ac[CP_Top] = psReaching->ac[CP_Top];
	psForward->ac[CP_Legs] = *pcLegs;
	psForward->sJoints = psReaching->sJoints;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle one of what's light enough round a dark speck, or as it is if there's only one.
//
//////////////////////////////////////////////////////////////////////////
static SGamePaint SmoothSpeck(const CGamePixels& cLegs, const SPoint& sAt)
{
	CListOf<SGamePaint>	cAround;
	const SGamePaint*	ps;
	SGamePaint			sSmooth;
	int32				i;

	for (i = 0; i < AROUND; i++)
	{
		ps = cLegs.Get(GetAround(sAt, i));
		if ((ps != NULL) && (SumOf(ps->sPaint) >= 150))
		{
			cAround.Add(*ps);
		}
	}
	sSmooth = *cLegs.Get(sAt);
	if (cAround.Num() >= 2)
	{
		cAround.Sort([](const SGamePaint& a, const SGamePaint& b) { return SumOf(a.sPaint) < SumOf(b.sPaint); });
		sSmooth.sPaint = cAround[cAround.Num() / 2].sPaint;
		sSmooth.uiWhose = cAround[cAround.Num() / 2].uiWhose;
	}
	return sSmooth;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::SmoothThigh(void)
{
	CGamePixels*	pcLegs;
	int32			iStep;
	int32			i;

	for (iStep = 4; iStep <= 6; iStep++)
	{
		pcLegs = GetPart(CP_Legs, FP_Walking, iStep);
		for (i = 0; i < SMOOTH_ROUNDS; i++)
		{
			for (SPixelOf<SGamePaint>& s : *pcLegs)
			{
				if ((s.x < 2) && (-23 < s.y) && (s.y < -10) && (SumOf(s.t.sPaint) < 100))
				{
					s.t = SmoothSpeck(*pcLegs, s.At());
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Most of the way from the shoulder to the hand.
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::StripeArm(CGamePixels* pcTop, const SArmJoints* psArm, const SPoint& sHips, const SPaint& sStripe) const
{
	SFloat64Vec3	asAt[3];
	SGamePaint*		ps;
	float64			fFrom;
	float64			fTo;
	float64			f;
	int32			iBone;
	int32			i;

	asAt[0] = GetOnScreen(psArm->sShoulder, mbBack);
	asAt[1] = GetOnScreen(psArm->sElbow, mbBack);
	asAt[2] = GetOnScreen(psArm->sHand, mbBack);
	for (iBone = 0; iBone < 2; iBone++)
	{
		fFrom = (iBone == 0) ? .3 : 0.;
		fTo = (iBone == 0) ? 1. : .7;
		for (i = 0; i <= STRIPE_SPOTS; i++)
		{
			f = fFrom + (fTo - fFrom) * i / STRIPE_SPOTS;
			ps = pcTop->Get(PyRound(asAt[iBone].x + (asAt[iBone + 1].x - asAt[iBone].x) * f - sHips.x), PyRound(asAt[iBone].y + (asAt[iBone + 1].y - asAt[iBone].y) * f - sHips.y));
			if ((ps != NULL) && (ps->uiWhose == PW_Own))
			{
				ps->sPaint = sStripe;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::StripeSleeve(void)
{
	SPaintedPose	sPose;
	CGamePixels*	pcTop;
	CPaints			cLit;
	int32			iStep;

	cLit = TakeColours(*GetPart(CP_Top, FP_Standing), [](const SPixelOf<SGamePaint>& s) { return IsLitBlue(s.t.sPaint); });
	cLit.Sort([](const SPaint& a, const SPaint& b) { return SumOf(a) < SumOf(b); });
	for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
	{
		pcTop = GetPart(CP_Top, FP_Running, iStep);
		PosePainted(&sPose, &gasPaintedPeople[mePerson], FP_Running, iStep - 1);
		Recolour(pcTop, TakeColours(*pcTop, [](const SPixelOf<SGamePaint>& s) { return (s.t.uiWhose == PW_Own) && !IsLitBlue(s.t.sPaint) && (60 < MostOf(s.t.sPaint)) && (MostOf(s.t.sPaint) < 130) && (s.t.sPaint.b > s.t.sPaint.r); }),
			[](const SPixelOf<SGamePaint>& s) { return IsLitBlue(s.t.sPaint); });
		StripeArm(pcTop, &sPose.sArms.asSides[mbBack ? 1 : 0], GetHips(FP_Running, iStep), cLit[cLit.Num() / 2]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBoot(const CGamePixels& cLegs, const SPixelOf<SGamePaint>& s)
{
	int32	yLow;

	yLow = cLegs.GetLow();
	if ((s.t.uiWhose != PW_Own) || (s.y <= yLow - BOOT_REACH))
	{
		return false;
	}
	while ((yLow > s.y) && (cLegs.Get(s.x, yLow) == NULL))
	{
		yLow--;
	}
	return s.y > yLow - BOOT_ROWS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsSameClothes(EFigurePose ePose)
{
	return (ePose != FP_Walking) && (ePose != FP_Lying);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool HasBoots(const char* szLegs) { return (strcmp(szLegs, "bare") != 0) && (strcmp(szLegs, "sandals") != 0); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever sits, leans or crouches with their back to us has a hem or a knee as low as their boots, and so has whoever crouches in
// a skirt or a coat.
//
//////////////////////////////////////////////////////////////////////////
static bool HasLowHem(EFigurePose ePose, bool bBack, bool bSkirt)
{
	if ((ePose == FP_CrouchingForward) || (ePose == FP_CrouchingReaching))
	{
		return bBack || bSkirt;
	}
	return bBack && (((ePose >= FP_Leaning) && (ePose <= FP_LeaningInPockets)) || ((ePose >= FP_Sitting) && (ePose <= FP_SittingReaching)) || (ePose == FP_SittingTypingRight) || (ePose == FP_SittingTypingLeft));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::MatchBoots(void)
{
	CPaints			cColours;
	CGamePixels*	pcLegs;
	CGamePixels		cLegs;
	int32			i;

	for (i = 0; i < WALK_STEPS; i++)
	{
		pcLegs = GetPart(CP_Legs, FP_Walking, i);
		for (const SPaint& s : TakeColours(*pcLegs, [&](const SPixelOf<SGamePaint>& s) { return IsBoot(*pcLegs, s) && (s.y > pcLegs->GetLow() - BOOT_ROWS); }))
		{
			cColours.Add(s);
		}
	}
	for (i = 0; i < PERSON_FRAMES; i++)
	{
		if (IsSameClothes(GetFramePose(i)) && !HasLowHem(GetFramePose(i), mbBack, HasSkirt(mePerson)))
		{
			pcLegs = &mpsGame->as[i].ac[CP_Legs];
			cLegs = *pcLegs;
			Recolour(pcLegs, cColours, [&](const SPixelOf<SGamePaint>& s) { return IsBoot(cLegs, s); });
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::BareShins(void)
{
	CPaints			cSkin;
	CGamePixels*	pcLegs;
	CGamePixels		cLegs;
	SPaint			sBest;
	int32			iLight;
	int32			i;

	cSkin = TakeColours(*GetPart(CP_Legs, FP_Walking), [](const SPixelOf<SGamePaint>& s) { return s.t.uiWhose == PW_Skin; });
	if (cSkin.IsEmpty())
	{
		return;
	}
	for (i = 0; i < PERSON_FRAMES; i++)
	{
		if (GetFramePose(i) == FP_Lying)
		{
			continue;
		}
		pcLegs = &mpsGame->as[i].ac[CP_Legs];
		cLegs = *pcLegs;
		for (SPixelOf<SGamePaint>& s : *pcLegs)
		{
			if (!IsBoot(cLegs, s) || !IsGrey(s.t.sPaint) || (MostOf(s.t.sPaint) < 34) || (cLegs.Get(s.x, s.y + SHOE_ROWS) == NULL))
			{
				continue;
			}
			iLight = SumOf(s.t.sPaint) + SHIN_LIGHTER;
			sBest = cSkin[0];
			for (const SPaint& sSkin : cSkin)
			{
				sBest = (abs(SumOf(sSkin) - iLight) < abs(SumOf(sBest) - iLight)) ? sSkin : sBest;
			}
			s.t.sPaint = sBest;
			s.t.uiWhose = PW_Skin;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Not what's steel or lit on it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCloth(const CGamePixels& cPart, const SPixelOf<SGamePaint>& s, bool bLegs)
{
	return (s.t.uiWhose == PW_Own) && !IsLitBlue(s.t.sPaint) && !IsGrey(s.t.sPaint) && !(bLegs && IsBoot(cPart, s));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::MatchCoat(void)
{
	const ECutPart	aeParts[] = {CP_Legs, CP_Top};
	CPaints			cColours;
	CGamePixels*	pcPart;
	CGamePixels		cPart;
	bool			bLegs;
	int32			i;

	for (ECutPart ePart : aeParts)
	{
		bLegs = ePart == CP_Legs;
		pcPart = GetPart(ePart, FP_Walking);
		cColours = TakeColours(*pcPart, [&](const SPixelOf<SGamePaint>& s) { return IsCloth(*pcPart, s, bLegs); });
		for (i = 0; i < PERSON_FRAMES; i++)
		{
			if (IsSameClothes(GetFramePose(i)))
			{
				pcPart = &mpsGame->as[i].ac[ePart];
				cPart = *pcPart;
				Recolour(pcPart, cColours, [&](const SPixelOf<SGamePaint>& s) { return IsCloth(cPart, s, bLegs); });
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::ReddenDress(void)
{
	CPaints	cRed;

	cRed = TakeColours(*GetPart(CP_Legs, FP_LeaningInPockets), [](const SPixelOf<SGamePaint>& s) { return (s.t.sPaint.r > s.t.sPaint.b * 1.8) && (s.t.sPaint.r > 90); });
	for (ECutPart ePart : {CP_Legs, CP_Top})
	{
		Recolour(GetPart(ePart, FP_LeaningInPockets), cRed, [&](const SPixelOf<SGamePaint>& s) { return (s.y < ((ePart == CP_Legs) ? -7 : 99)) && (s.t.sPaint.b >= s.t.sPaint.r - 4) && (MostOf(s.t.sPaint) > 44); });
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::ReddenGown(void)
{
	CPaints	cRed;
	int32	iStep;

	for (int32 i : {1, 8})
	{
		cRed.AddAll(TakeColours(*GetPart(CP_Legs, FP_Walking, i), [](const SPixelOf<SGamePaint>& s) { return (s.t.uiWhose == PW_Own) && (s.t.sPaint.r > s.t.sPaint.g * 1.6) && (s.t.sPaint.r > 50); }));
	}
	for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
	{
		Recolour(GetPart(CP_Legs, FP_Walking, iStep), cRed, [](const SPixelOf<SGamePaint>& s) { return (s.t.uiWhose == PW_Own) && (MostOf(s.t.sPaint) > 38) && (s.t.sPaint.r < s.t.sPaint.g * 1.6); });
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::DyeThighs(void)
{
	CPaints	cOlive;
	int32	i;

	cOlive = TakeColours(*GetPart(CP_Legs, FP_Walking), [](const SPixelOf<SGamePaint>& s) { return (s.t.uiWhose == PW_Own) && (s.t.sPaint.r > s.t.sPaint.b) && (s.t.sPaint.g * 10 >= s.t.sPaint.r * 9); });
	for (i = 0; i < PERSON_FRAMES; i++)
	{
		Recolour(&mpsGame->as[i].ac[CP_Top], cOlive, [](const SPixelOf<SGamePaint>& s) { return (s.y > 0) && (MostOf(s.t.sPaint) < THIGH_LIGHT) && (s.t.sPaint.r * 10 > s.t.sPaint.g * 12) && (s.t.sPaint.r > s.t.sPaint.b); });
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::MendBack(void)
{
	switch (mePerson)
	{
	case PN_Loader:			DimLoader();			break;
	case PN_Coatwoman:		MendCoatSteel();		break;
	case PN_Suitwoman:
	case PN_Meshman:		MendCrouchingShin();	break;
	case PN_Barewoman:
	case PN_Bareman:		SmoothThigh();			break;
	case PN_Dresschild:		ReddenDress();			break;
	case PN_Robewoman:		ReddenGown();			break;
	default:				break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::MendFront(void)
{
	switch (mePerson)
	{
	case PN_Towelwoman:		RemoveTuft();		break;
	case PN_Suitwoman:		RemoveOldHand();	break;
	case PN_Coatwoman:		PutBootOn();		break;
	default:				break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseMender::Mend(void)
{
	CClothesMatcher	cMatcher;

	if (mbBack)
	{
		HideFists();
		RemoveFarStrip();
	}
	RemoveFloating();
	if (gasPaintedPeople[mePerson].Is(PG_Bather))
	{
		LowerFarShoulders();
	}
	if (mePerson == PN_Gangwoman)
	{
		ClotheGangwoman();
	}
	if (mePerson == PN_Officewoman)
	{
		StripeSleeve();
	}
	if (mbBack)
	{
		MendBack();
	}
	else
	{
		MendFront();
	}
	if (HasBoots(gasPaintedPeople[mePerson].szLegs))
	{
		MatchBoots();
	}
	if (mePerson == PN_Singer)
	{
		BareShins();
	}
	if ((mePerson == PN_Seer) || (mePerson == PN_Medicwoman))
	{
		MatchCoat();
	}
	if (!gasPaintedPeople[mePerson].Is(PG_Bather))
	{
		cMatcher.Init(mePerson, mbBack, mpsGame);
		cMatcher.Match();
	}
	if (mePerson == PN_Punk)
	{
		DyeThighs();
	}
}

