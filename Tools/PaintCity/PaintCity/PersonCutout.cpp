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
#include "SiberCityLib/CityNumbers.h"
#include "PersonCutout.h"
#include "TurnedCutout.h"


#define SHEETS_OF_ARMS	2			//The sheet that raised arms are painted on.
#define SKIN_OFF		50			//How far from one of someone's skin's colours still is one.
#define NUM_ARMS		((int32)(sizeof(gasArmsOn) / sizeof(SArmsOn)))


//A pose that's another with its arms somewhere else.
struct SArmsOn
{
	EFigurePose	ePose;
	EFigurePose	eBase;
};


static const SArmsOn	gasArmsOn[] =
{
	{FP_StandingToHead, FP_Standing}, {FP_StandingReaching, FP_Standing}, {FP_StandingInPockets, FP_Standing}, {FP_LeaningToHead, FP_Leaning}, {FP_LeaningInPockets, FP_Leaning},
	{FP_WalkingToHead, FP_Walking}, {FP_WalkingInPockets, FP_Walking}, {FP_DawdlingToHead, FP_Dawdling}, {FP_DawdlingInPockets, FP_Dawdling},
	{FP_SittingToHead, FP_Sitting}, {FP_SittingReaching, FP_Sitting}, {FP_CrouchingReaching, FP_CrouchingForward},
	{FP_SittingTypingRight, FP_Sitting}, {FP_SittingTypingLeft, FP_Sitting}, {FP_StandingHolding, FP_Standing},
	{FP_StandingOffering, FP_Standing}, {FP_StandingPanLow, FP_Standing}, {FP_StandingPanHigh, FP_Standing},
	{FP_StandingHammerHigh, FP_Standing}, {FP_StandingHammerHalf, FP_Standing}, {FP_StandingHammerLow, FP_Standing},
	{FP_StandingPulling, FP_Standing}, {FP_StandingWritingIn, FP_Standing}, {FP_StandingWritingOut, FP_Standing},
	{FP_StoopingWipingNear, FP_Standing}, {FP_StoopingWipingOut, FP_Standing}, {FP_StoopingWipingFar, FP_Standing},
	{FP_StoopingWipingIn, FP_Standing}, {FP_StandingLifting, FP_Standing},
	{FP_BendingTending, FP_Standing}, {FP_BendingTendingOut, FP_Standing}, {FP_BendingTendingUp, FP_Standing},
	{FP_StoopingWelding, FP_Standing}, {FP_StandingBowed, FP_Standing},
	{FP_WalkingBowed, FP_Dawdling}, {FP_StandingEmbracing, FP_Standing},
	{FP_CrouchingCovering, FP_CrouchingForward}, {FP_StandingHandsUp, FP_Standing}, {FP_StandingAiming, FP_Standing}, {FP_StandingAimingLong, FP_Standing},
	{FP_StandingGunLow, FP_Standing}, {FP_WalkingGunLow, FP_Walking}, {FP_StandingRaising, FP_Standing},
};
static const SPaint		gsBootSteel = {76, 90, 112};
static const SPaint		gsHand = {150, 88, 54};
static const SPaint		gsHemLine = {8, 10, 14};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsInCoat(EPaintedPerson ePerson)
{
	return (ePerson == PN_Coatman) || (ePerson == PN_Coatwoman);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsClose(EPaintedPerson ePerson)
{
	return ((ePerson >= PN_Suitwoman) && (ePerson <= PN_Gangman2)) || gasPaintedPeople[ePerson].Is(PG_Bather);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsRed(const SPaint& c)
{
	return (c.r > 1.6 * c.g) && (c.g - c.b < 11) && (c.r > 40);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint NearestOf(EPaintedPerson ePerson, SPaint sPaint, const CPaints& cPalette)
{
	CPaints	cSame;

	if ((ePerson == PN_Workwoman) && (sPaint.r > 150) && (sPaint.g > 95) && (sPaint.r - sPaint.b > 45) && (sPaint.r - sPaint.g < 100) && (sPaint.b > 60))
	{
		//Hands that came out pale.
		sPaint = Darken(sPaint, .58);
	}
	if ((ePerson == PN_Homewoman2) && (sPaint.r > 40))
	{
		for (const SPaint& s : cPalette)
		{
			if (IsRed(s) == IsRed(sPaint))
			{
				cSame.Add(s);
			}
		}
	}
	return Nearest(sPaint, cSame.IsEmpty() ? cPalette : cSame);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PaintNearest(CPixels* pcPixels, EPaintedPerson ePerson, const CPaints& cPalette)
{
	for (SPixelOf<SPaint>& s : *pcPixels)
	{
		s.t = NearestOf(ePerson, s.t, cPalette);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DimBoots(CPixels* pcPixels, EPaintedPerson ePerson)
{
	int32	yFrom;

	yFrom = pcPixels->GetLow() - (gasPaintedPeople[ePerson].GetBuild()->IsGrown() ? 9 : 5);
	for (SPixelOf<SPaint>& s : *pcPixels)
	{
		if ((s.y > yFrom) && IsLit(s.t) && (s.t.r < s.t.g + 60))
		{
			s.t = gsBootSteel;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DimHands(CPixels* pcPixels)
{
	for (SPixelOf<SPaint>& s : *pcPixels)
	{
		if ((s.t.r > 195) && (90 < s.t.g) && (s.t.g < s.t.r - 40) && (s.t.b < 90))
		{
			s.t = gsHand;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSkinColours::Init(EPaintedPerson ePerson, const CPixels& cHead)
{
	SShades	sShades;
	int32	i;

	mcColours.Empty();
	for (const SPixelOf<SPaint>& s : cHead)
	{
		if ((s.t.r > s.t.b + 35) && (Lum(s.t) > 550) && (s.y > -9))
		{
			mcColours.Add(s.t);
		}
	}
	sShades = GetShades(ePerson, WS_Top, BT_Skin);
	for (i = 1; i < PAINTED_SHADES; i++)
	{
		mcColours.Add(sShades.as[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSkinColours::Is(const SPaint& sPaint) const
{
	return Least(sPaint, mcColours) < SKIN_OFF;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack, SPersonPoses* psDest)
{
	int32	i;

	mpcPaintings = pcPaintings;
	mePerson = ePerson;
	mbBack = bBack;
	mcPalette = GetPalette(pcPaintings, ePerson);
	mcHead = GetHead(pcPaintings, ePerson, bBack);
	mcStanding = GetStanding(pcPaintings, ePerson, bBack);
	mcSkin.Init(ePerson, mcHead);
	mpsPoses = psDest;
	for (i = 0; i < FP_Max; i++)
	{
		mabThere[i] = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCutout::Is(EPaintedPerson ePerson) const
{
	return mePerson == ePerson;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::Put(EFigurePose ePose, const CPixels& cPixels)
{
	mpsPoses->ac[ePose] = cPixels;
	mabThere[ePose] = true;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of its outline has to be its guide's. An open coat swings a long way past that.
//
//////////////////////////////////////////////////////////////////////////
float64 CPersonCutout::GetLeastOutline(void) const
{
	if (IsInCoat(mePerson) || IsClose(mePerson))
	{
		return .40;
	}
	if (Is(PN_Medicman))
	{
		return .80;
	}
	return gasPaintedPeople[mePerson].Is(PG_Matched) ? .85 : .75;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's compared is a colour of cloth, and not of skin or a lamp.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCloth(const SPaint& c, int32 iLeast, const CSkinColours& cSkin)
{
	return (MostOf(c) > iLeast) && !cSkin.Is(c) && !IsLit(c);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's of the top, or of the middle and the legs.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOfHalf(const CSlotMap& cSlots, const SPoint& sAt, bool bTop)
{
	const uint8*	puiSlot;

	puiSlot = cSlots.Get(sAt);
	return (puiSlot != NULL) && (bTop ? (*puiSlot == WS_Top) : ((*puiSlot == WS_Middle) || (*puiSlot == WS_Legs)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a pale band or a dark cuff of a medic's jacket, which are never in the red's colours.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMedicBand(EPaintedPerson ePerson, const SPaint& s)
{
	return (strcmp(gasPaintedPeople[ePerson].szTop, "medic jacket") == 0) && (s.r <= s.b + 25);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPersonCutout::PaintLike(const CSlotMap& cSlots, const CPixels& cPixels) const
{
	CSlotMap	cStanding;
	CPixels		cPainted;
	CPaints		cPaints;
	CPoints		cPoints;
	int32		i;
	bool		bTop;
	bool		bRed;

	cStanding = DrawPerson(mePerson, FP_Standing, 0, mbBack).cSlots;
	cPainted = cPixels;
	for (i = 0; i < 4; i++)
	{
		//Leggings aren't mixed up with the dress over them.
		bTop = i < 2;
		bRed = i % 2 == 0;
		if (bRed && !Is(PN_Dresschild))
		{
			continue;
		}
		cPaints.Empty();
		cPoints.Empty();
		for (const SPixelOf<SPaint>& s : mcStanding)
		{
			if (IsOfHalf(cStanding, s.At(), bTop) && ((Is(PN_Dresschild) && (s.t.r > s.t.b + 25)) == bRed) && !(bTop && IsMedicBand(mePerson, s.t)) && IsCloth(s.t, 30, mcSkin))
			{
				cPaints.Add(s.t);
			}
		}
		for (const SPixelOf<SPaint>& s : cPixels)
		{
			if (IsOfHalf(cSlots, s.At(), bTop) && ((Is(PN_Dresschild) && (s.t.r > s.t.b + 25)) == bRed) && !(bTop && IsMedicBand(mePerson, s.t)) && IsCloth(s.t, 34, mcSkin))
			{
				cPoints.Add(s.At());
			}
		}
		SortByLight(&cPaints);
		KeepMiddle(&cPaints);
		if (!cPaints.IsEmpty())
		{
			ShadeAs(&cPainted, ByLight(cPoints, cPixels), cPaints);
		}
	}
	return cPainted;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::RemoveRoundHead(EFigurePose ePose, CPixels* pcPixels, int32 iLess) const
{
	SPoint	sHead;
	int32	xFrom;
	int32	xTo;

	sHead = GetHeadJoint(mePerson, ePose, 0, mbBack);
	xFrom = sHead.x + mcHead.GetLeft() - 3;
	xTo = sHead.x + mcHead.GetRight() - iLess + 3;
	pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s) { return !mcHead.Has(s.At() - sHead) && (s.y < sHead.y + 1) && (xFrom <= s.x) && (s.x <= xTo); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPersonCutout::PutByHead(EFigurePose ePose, const CPixels& cPixels) const
{
	CPixels	cMoved;
	SPoint	sHead;
	SPoint	sBest;
	int32	iBest;
	int32	iCost;
	int32	x;
	int32	y;

	sHead = GetHeadJoint(mePerson, ePose, 0, mbBack);
	iBest = 0x7fffffff;
	sBest = {0, 0};
	for (x = -7; x <= 7; x++)
	{
		for (y = -6; y <= 6; y++)
		{
			iCost = abs(x) + abs(y);
			for (const SPixelOf<SPaint>& s : mcHead)
			{
				iCost += Far(cPixels.Get(sHead.x + s.x + x, sHead.y + s.y + y), &s.t);
			}
			if (iCost < iBest)
			{
				iBest = iCost;
				sBest = {x, y};
			}
		}
	}
	cMoved = cPixels.Move(-sBest.x, -sBest.y);
	RemoveRoundHead(ePose, &cMoved, ((ePose == FP_Running) || (ePose == FP_RunningForward)) ? 4 : 0);
	return cMoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::TakePose(const SPaintedPlace& sPlace, const SBestCell& sCell)
{
	CPixels	cPixels;
	CPixels	cBuilt;

	if (!sCell.bPainted)
	{
		return;
	}
	if (sCell.fOutline < GetLeastOutline())
	{
		cBuilt = DrawHeaded(mePerson, sPlace.ePose, 0, mbBack, mcHead).cPixels;
		Put(sPlace.ePose, gasPaintedPeople[mePerson].Is(PG_Matched) ? PaintLike(DrawPerson(mePerson, sPlace.ePose, 0, mbBack).cSlots, cBuilt) : cBuilt);
		return;
	}
	cPixels = sCell.cPixels;
	if ((Is(PN_Guardwoman) || Is(PN_Officewoman)) && !mbBack)
	{
		//What was painted outside the guide's outline, a pack or a box at the hip, isn't theirs.
		cBuilt = DrawHeaded(mePerson, sPlace.ePose, 0, mbBack, mcHead).cPixels;
		cPixels.RemoveIf([&](const SPixelOf<SPaint>& s) { return !cBuilt.Has(s.x + sPlace.iLeft, s.y + sPlace.iUp); });
	}
	Clean(&cPixels);
	cPixels = cPixels.Move(sPlace.iLeft, sPlace.iUp);
	Put(sPlace.ePose, IsClose(mePerson) ? PutByHead(sPlace.ePose, cPixels) : cPixels);
}


//////////////////////////////////////////////////////////////////////////
//
// Bare feet that were painted dark.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::LightenFeet(void)
{
	static const EFigurePose	aePoses[] = {FP_Sitting, FP_SittingForward};
	CPixels						cBuilt;
	int32						yFrom;

	for (EFigurePose ePose : aePoses)
	{
		if (!mabThere[ePose])
		{
			continue;
		}
		cBuilt = DrawHeaded(mePerson, ePose, 0, mbBack, mcHead).cPixels;
		yFrom = cBuilt.GetLow() - 6;
		for (const SPixelOf<SPaint>& s : cBuilt)
		{
			if ((s.y > yFrom) && mpsPoses->ac[ePose].Has(s.At()) && (s.t.r > s.t.b + 40))
			{
				mpsPoses->ac[ePose].Set(s.At(), s.t);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The finished head goes back on each, so it's the same one everywhere.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::PutHeadOn(EFigurePose ePose)
{
	CSlotMap		cSlots;
	const uint8*	puiSlot;
	SPoint			sHead;
	SPoint			sAt;

	sHead = GetHeadJoint(mePerson, ePose, 0, mbBack);
	cSlots = DrawPerson(mePerson, ePose, 0, mbBack).cSlots;
	for (const SPixelOf<SPaint>& s : mcHead)
	{
		sAt = s.At() + sHead;
		puiSlot = cSlots.Get(sAt);
		if (mpsPoses->ac[ePose].Has(sAt) && ((puiSlot == NULL) || (*puiSlot == WS_Head)))
		{
			mpsPoses->ac[ePose].Set(sAt, s.t);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::CleanCoats(void)
{
	CPaints	cCloth;
	SPoint	sHead;
	int32	i;

	//What stood out round the finished head, of the one that was painted there.
	for (i = 0; i < FP_Max; i++)
	{
		if (mabThere[i] && !IsFalling((EFigurePose)i) && (i != FP_Standing) && (i != FP_StandingForward) && (i != FP_Running) && (i != FP_RunningForward))
		{
			RemoveRoundHead((EFigurePose)i, &mpsPoses->ac[i], 0);
		}
	}
	if (!mbBack || !Is(PN_Coatman))
	{
		return;
	}
	for (const SPaint& s : mcPalette)
	{
		if ((s.r < s.b + 4) && !IsLit(s))
		{
			cCloth.Add(s);
		}
	}
	//Rust that was painted on the back of the cloth.
	for (i = 0; i < FP_Max; i++)
	{
		if (mabThere[i])
		{
			sHead = GetHeadJoint(mePerson, (EFigurePose)i, 0, mbBack);
			for (SPixelOf<SPaint>& s : mpsPoses->ac[i])
			{
				if ((s.y > sHead.y + 8) && (s.t.r > s.t.b + 4) && !IsLit(s.t))
				{
					s.t = Nearest(s.t, cCloth);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The coat's own colour, and not a hand's or a boot's.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCoatGrey(const SPaint& c)
{
	return (85 < MostOf(c)) && (MostOf(c) < 230) && (Spread(c) < 40);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::HangCoatRow(CPixels* pcPixels, int32 y, int32 xLeft, int32 xRight) const
{
	const SPaint*	psPaint;
	int32			x;

	for (x = xLeft - 1; x <= xRight; x++)
	{
		psPaint = pcPixels->Get(x, y);
		if (x == xLeft - 1)
		{
			if (psPaint == NULL)
			{
				pcPixels->Set(x, y, gsHemLine);
			}
		}
		else if ((psPaint == NULL) || !IsCoatGrey(*psPaint))
		{
			pcPixels->Set(x, y, ((x - xLeft) % 4 == 2) ? Rgb(76, 84, 90) : ((x - xLeft < 4) ? Rgb(112, 120, 126) : Rgb(94, 102, 108)));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::HangCoat(CPixels* pcPixels) const
{
	int32	yLow;
	int32	yTop;
	int32	yWaist;
	int32	yHem;
	int32	xEdge;
	int32	xLeft;
	int32	xRight;
	int32	xGrey;
	int32	x;
	int32	y;

	yLow = pcPixels->GetLow();
	yTop = pcPixels->GetTop();
	yWaist = yTop + (yLow - yTop) * 56 / 100;
	yHem = yLow - 11;
	xEdge = 0x7fffffff;
	for (const SPixelOf<SPaint>& s : *pcPixels)
	{
		xEdge = ((s.y == yWaist) && IsCoatGrey(s.t)) ? Lesser(xEdge, s.x) : xEdge;
	}
	xLeft = xEdge;
	xRight = 0;
	for (y = yWaist; y <= yHem; y++)
	{
		xGrey = -1;
		for (const SPixelOf<SPaint>& s : *pcPixels)
		{
			xGrey = ((s.y == y) && IsCoatGrey(s.t)) ? Greater(xGrey, s.x) : xGrey;
		}
		xRight = (xGrey >= 0) ? xGrey : xRight;
		xLeft = xEdge - (y - yWaist) / 5;
		HangCoatRow(pcPixels, y, xLeft, xRight);
	}
	for (SPixelOf<SPaint>& s : *pcPixels)
	{
		if (((s.y == yHem + 1) && (s.x <= xRight)) || ((s.y == yHem) && (s.x == xLeft - 1)))
		{
			s.t = gsHemLine;
		}
		else if ((s.y > yHem) && IsCoatGrey(s.t))
		{
			s.t = Rgb(38, 42, 50);
		}
	}
	for (x = xLeft; x <= xRight; x++)
	{
		pcPixels->Set(x, yHem + 1, gsHemLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPersonCutout::TakeBox(EFigurePose ePose, EFigurePose eBase, int32 xFrom, int32 yFrom, int32 xTo, int32 yTo) const
{
	CPixels	cBox;
	SPoint	sMove;

	sMove = GetHeadJoint(mePerson, ePose, 0, mbBack) - GetHeadJoint(mePerson, eBase, 0, mbBack);
	for (const SPixelOf<SPaint>& s : mpsPoses->ac[eBase])
	{
		if ((xFrom <= s.x) && (s.x <= xTo) && (yFrom <= s.y) && (s.y <= yTo))
		{
			cBox.Set(s.At() + sMove, s.t);
		}
	}
	return cBox;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsOrange(const SPaint& c)
{
	return (c.r > 150) && (c.r > c.g * 1.7);
}


//////////////////////////////////////////////////////////////////////////
//
// His suit's the same in every pose: the steel pad on the shoulder, and nothing lit on the shins.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::MatchSuitFront(void)
{
	static const EFigurePose	aePoses[] = {FP_Leaning, FP_Walking, FP_WalkingForward};
	int32						yLow;

	mpsPoses->ac[FP_Standing].SetAll(TakeBox(FP_Standing, FP_Leaning, 17, 20, 25, 25));
	for (EFigurePose ePose : aePoses)
	{
		yLow = mpsPoses->ac[ePose].GetLow();
		for (SPixelOf<SPaint>& s : mpsPoses->ac[ePose])
		{
			if ((s.y > yLow - 14) && IsOrange(s.t))
			{
				s.t = gsBootSteel;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// And the box and its lamp on the back. From the shoulders down to the waist he's as he is strolling, with that arm down to
// its hand;
//
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//
// the other arm's behind the box.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::MatchSuitBack(void)
{
	static const EFigurePose	aePoses[] = {FP_Walking, FP_WalkingForward};
	CPixels*					pcStanding;
	CPixels						cTaken;
	CPixels						cBoxes;
	const SPaint*				psOld;

	pcStanding = &mpsPoses->ac[FP_Standing];
	cTaken = TakeBox(FP_Standing, FP_Dawdling, 0, 16, 79, 34);
	cTaken.SetAll(TakeBox(FP_Standing, FP_Dawdling, 0, 35, 27, 40));
	pcStanding->RemoveIf([&](const SPixelOf<SPaint>& s) { return ((s.y < 34) && !cTaken.Has(s.At()) && ((s.y > 20) || ((s.x < 28) && (s.y > 15)))) || ((s.y < 45) && ((s.x > 37) || (s.x < 24))); });
	for (const SPixelOf<SPaint>& s : cTaken)
	{
		psOld = pcStanding->Get(s.At());
		if (!((s.y < 21) && (psOld != NULL) && (psOld->r > psOld->b + 25)))
		{
			pcStanding->Set(s.At(), s.t);
		}
	}
	for (EFigurePose ePose : aePoses)
	{
		cBoxes = TakeBox(ePose, FP_Dawdling, 31, 16, 38, 23);
		cBoxes.SetAll(TakeBox(ePose, FP_Dawdling, 31, 24, 36, 32));
		for (const SPixelOf<SPaint>& s : cBoxes)
		{
			if (!(s.t.r > s.t.b + 25) || IsOrange(s.t))
			{
				mpsPoses->ac[ePose].Set(s.At(), s.t);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The sleeve in the colours the clothes were painted in, by how light it is, and the skin left as it is.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::PaintArms(CPixels* pcArms, const CSlotMap& cSlots, const CSlotMap& cBaseSlots, const CPixels& cPixels) const
{
	CPaints	cPaints;
	CPoints	cPoints;
	int32	i;
	bool	bTop;

	for (i = 0; i < 2; i++)
	{
		bTop = i == 0;
		cPaints.Empty();
		cPoints.Empty();
		for (const SPixelOf<SPaint>& s : cPixels)
		{
			if (IsOfHalf(cBaseSlots, s.At(), bTop) && (!Is(PN_Hoodchild) || !bTop || (s.t.b > s.t.g + 12)) && !(bTop && IsMedicBand(mePerson, s.t)) && IsCloth(s.t, 30, mcSkin))
			{
				cPaints.Add(s.t);
			}
		}
		for (const SPixelOf<SPaint>& s : *pcArms)
		{
			if (IsOfHalf(cSlots, s.At(), bTop) && !(bTop && IsMedicBand(mePerson, s.t)) && IsCloth(s.t, 34, mcSkin))
			{
				cPoints.Add(s.At());
			}
		}
		if (!cPaints.IsEmpty() && !cPoints.IsEmpty())
		{
			SortByLight(&cPaints);
			KeepMiddle(&cPaints);
			ShadeAs(pcArms, ByLight(cPoints, *pcArms), cPaints);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's of what they've on, and not of the head or the line round them.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBelowHead(const CSlotMap& cSlots, const SPoint& sAt)
{
	const uint8*	puiSlot;

	puiSlot = cSlots.Get(sAt);
	return (puiSlot != NULL) && (*puiSlot != WS_Head);
}


//////////////////////////////////////////////////////////////////////////
//
// Bands and lamps in the colours they have on the body that was painted.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::PaintArmLights(CPixels* pcArms, const CSlotMap& cSlots, const CSlotMap& cBaseSlots, const CPixels& cPixels) const
{
	CPaints			cLights;
	const SPaint*	psNearest;
	int32			iNearest;
	int32			i;

	for (const SPixelOf<SPaint>& s : cPixels)
	{
		if (IsLit(s.t) && IsBelowHead(cBaseSlots, s.At()) && !mcSkin.Is(s.t))
		{
			cLights.Add(s.t);
		}
	}
	for (SPixelOf<SPaint>& s : *pcArms)
	{
		if (!cLights.IsEmpty() && IsLit(s.t) && !mcSkin.Is(s.t) && IsBelowHead(cSlots, s.At()))
		{
			psNearest = NULL;
			iNearest = 0;
			for (const SPaint& sLight : cLights)
			{
				i = OffSquared(s.t, sLight) + ((Is(PN_Medicoveralls) && (sLight.g > 90)) ? 20000 : 0);
				if ((psNearest == NULL) || (i < iNearest))
				{
					psNearest = &sLight;
					iNearest = i;
				}
			}
			s.t = *psNearest;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsWhole3x3(const CPixels& cPixels, int32 xFrom, int32 yFrom)
{
	int32	i;

	for (i = 0; i < 9; i++)
	{
		if (!cPixels.Has(xFrom + i % 3, yFrom + i / 3))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Lines left of the painted arm, where it was further out than its guide: thin, by where that was, and outside the body.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::RemoveThinLines(CPixels* pcPixels, const CPixels& cBuilt, const CPointSet& cChanged) const
{
	CPointSet	cNear;
	CPointSet	cSolid;
	int32		yTo;
	int32		i;

	yTo = -0x7fffffff;
	for (const SPoint& s : cChanged)
	{
		yTo = Greater(yTo, s.y + 3);
		for (i = -5; i <= 5; i++)
		{
			cNear.Add(s.x + i, s.y - 3);
			cNear.Add(s.x + i, s.y);
			cNear.Add(s.x + i, s.y + 3);
		}
	}
	for (const SPixelOf<SPaint>& s : *pcPixels)
	{
		if (IsWhole3x3(*pcPixels, s.x, s.y))
		{
			for (i = 0; i < 9; i++)
			{
				cSolid.Add(s.x + i % 3, s.y + i / 3);
			}
		}
	}
	pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s) { return !cBuilt.Has(s.At()) && !cSolid.Has(s.At()) && cNear.Has(s.At()) && (s.y <= yTo); });
}


//////////////////////////////////////////////////////////////////////////
//
// Where the two figures differ, and a pixel round that.
//
//////////////////////////////////////////////////////////////////////////
static CPointSet FindChanged(const CPixels& cFrom, const CPixels& cTo)
{
	CPointSet		cEither;
	CPointSet		cChanged;
	CPointSet		cWide;
	const SPaint*	psFrom;
	const SPaint*	psTo;
	int32			x;
	int32			y;

	cEither = cFrom.GetPoints().Either(cTo.GetPoints());
	for (const SPoint& s : cEither)
	{
		psFrom = cFrom.Get(s);
		psTo = cTo.Get(s);
		if ((psFrom == NULL) || (psTo == NULL) || !IsSame(*psFrom, *psTo))
		{
			cChanged.Add(s);
		}
	}
	for (const SPoint& s : cChanged)
	{
		for (x = -1; x <= 1; x++)
		{
			for (y = -1; y <= 1; y++)
			{
				cWide.Add(s.x + x, s.y + y);
			}
		}
	}
	return cWide;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPersonCutout::SwapArms(EFigurePose ePose, EFigurePose eBase) const
{
	return PutArmsOver(DrawHeaded(mePerson, ePose, 0, mbBack, mcHead), DrawHeaded(mePerson, eBase, 0, mbBack, mcHead), mpsPoses->ac[eBase]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPersonCutout::PutArmsOver(const SDrawnPerson& sBuilt, const SDrawnPerson& sBase, const CPixels& cBase) const
{
	CPointSet		cChanged;
	CPixels			cArms;
	CPixels			cSwapped;
	const SPaint*	psPaint;

	cChanged = FindChanged(sBase.cPixels, sBuilt.cPixels);
	for (const SPoint& s : cChanged)
	{
		psPaint = sBuilt.cPixels.Get(s);
		if (psPaint != NULL)
		{
			cArms.Set(s, *psPaint);
		}
	}
	if (gasPaintedPeople[mePerson].Is(PG_Matched))
	{
		PaintArms(&cArms, sBuilt.cSlots, sBase.cSlots, cBase);
		PaintArmLights(&cArms, sBuilt.cSlots, sBase.cSlots, cBase);
	}
	for (const SPixelOf<SPaint>& s : cBase)
	{
		if (!cChanged.Has(s.At()))
		{
			cSwapped.Set(s.At(), s.t);
		}
	}
	cSwapped.SetAll(cArms);
	Clean(&cSwapped);
	if (IsClose(mePerson))
	{
		RemoveThinLines(&cSwapped, sBuilt.cPixels, cChanged);
	}
	if (IsInCoat(mePerson))
	{
		//What's left of a hand that was painted further out than its guide.
		KeepBiggest(&cSwapped);
	}
	return cSwapped;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::PutArmsOn(EFigurePose ePose, EFigurePose eBase)
{
	if (!mabThere[eBase])
	{
		return;
	}
	Put(ePose, SwapArms(ePose, eBase));
	if (Is(PN_Suitman) && mbBack && (eBase == FP_Standing) && !IsAtWork(ePose))
	{
		//What's beside the head comes with the arm, from a figure whose box is the other way round.
		mpsPoses->ac[ePose].RemoveIf([&](const SPixelOf<SPaint>& s) { return !mpsPoses->ac[eBase].Has(s.At()) && (s.y < 21); });
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static EFigurePose GetArmsBase(EFigurePose ePose)
{
	int32	i;

	for (i = 0; gasArmsOn[i].ePose != ePose; i++)
	{
	}
	return gasArmsOn[i].eBase;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCutout::IsArmKept(EFigurePose ePose, const CPixels& cPixels) const
{
	const CPixels*	pcBuilt;
	const CPixels*	pcBase;
	CPointSet		cEither;
	int32			iFromBuilt;
	int32			iFromBase;

	pcBuilt = &mpsPoses->ac[ePose];
	pcBase = &mpsPoses->ac[GetArmsBase(ePose)];
	cEither = pcBuilt->GetPoints().Either(pcBase->GetPoints());
	iFromBuilt = 0;
	iFromBase = 0;
	for (const SPoint& s : cEither)
	{
		if (Far(pcBuilt->Get(s), pcBase->Get(s)) > 60)
		{
			iFromBuilt += Far(cPixels.Get(s), pcBuilt->Get(s));
			iFromBase += Far(cPixels.Get(s), pcBase->Get(s));
		}
	}
	return iFromBuilt < .8 * iFromBase;
}


//////////////////////////////////////////////////////////////////////////
//
// Arms that were painted, where they kept to their guide.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::TakePaintedArms(void)
{
	SBestCells			sBest;
	const SBestCell*	psCell;
	CPixels				cPixels;
	char				szName[PAINTING_NAME];

	snprintf(szName, PAINTING_NAME, "guides/%s front %d", gasPaintedPeople[mePerson].szName, SHEETS_OF_ARMS);
	if (mpcPaintings->Find(szName) == NULL)
	{
		return;
	}
	sBest = FindBest(mpcPaintings, mePerson, false, SHEETS_OF_ARMS);
	if (!sBest.as[0].bPainted)
	{
		return;
	}
	for (const SPaintedPlace& sPlace : mpcPaintings->mcArms)
	{
		psCell = &sBest.as[sPlace.iCell];
		if ((sPlace.ePerson == mePerson) && (psCell->fOutline > .92) && (psCell->fHead < .5))
		{
			cPixels = psCell->cPixels;
			Clean(&cPixels);
			cPixels = cPixels.Move(sPlace.iLeft, sPlace.iUp);
			if (!Is(PN_Grandmother) && IsArmKept(sPlace.ePose, cPixels))
			{
				Put(sPlace.ePose, cPixels);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From behind it's that whatever their arms are doing, as an arm that hung down hid their legs.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::TakeLap(void)
{
	static const EFigurePose	aePoses[] = {FP_SittingForward, FP_SittingToHead, FP_SittingReaching, FP_SittingTypingRight, FP_SittingTypingLeft};
	SDrawnPerson				sLap;

	if (!IsPaintedTurned(mpcPaintings, mePerson) || IsOnlyHead(mePerson))
	{
		return;
	}
	Put(FP_Sitting, GetPaintedTurned(mpcPaintings, mePerson, mbBack ? 1 : 0, false));
	PutHeadOn(FP_Sitting);
	if (!mbBack)
	{
		return;
	}
	sLap = DrawHeaded(mePerson, FP_SittingInLap, 0, mbBack, mcHead);
	for (EFigurePose ePose : aePoses)
	{
		Put(ePose, PutArmsOver(DrawHeaded(mePerson, ePose, 0, mbBack, mcHead), sLap, mpsPoses->ac[FP_Sitting]));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each is where its guide was on the sheet.  Whoever hasn't been painted falling does it as they were built.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::TakeFalls(void)
{
	const CPixels*	pcGuide;
	SPaintedPlace	sPlace;
	SFallCell		sAt;
	SBestCell		sBest;
	SBestCell		sCell;
	SDrawnPerson	sBuilt;
	char			szName[PAINTING_NAME];
	int32			i;

	for (i = FP_FallingHit; i <= FP_Fallen; i++)
	{
		sBuilt = DrawHeaded(mePerson, (EFigurePose)i, 0, mbBack, mcHead);
		Put((EFigurePose)i, PaintLike(DrawPerson(mePerson, (EFigurePose)i, 0, mbBack).cSlots, sBuilt.cPixels));
	}
	snprintf(szName, PAINTING_NAME, "guides/fall %s %s", gasPaintedPeople[mePerson].szName, GetSideName(mbBack));
	pcGuide = mpcPaintings->Find(szName);
	if (pcGuide == NULL)
	{
		return;
	}
	snprintf(szName, PAINTING_NAME, "painted/fall %s %s", gasPaintedPeople[mePerson].szName, GetSideName(mbBack));
	for (const SPaintedPlace& s : mpcPaintings->mcFalls)
	{
		if ((s.ePerson != mePerson) || (s.bBack != mbBack))
		{
			continue;
		}
		sPlace = s;
		sAt = GetFallCell(sPlace.ePose);
		sBest.bPainted = false;
		for (const CPixels* pcTake : mpcPaintings->FindTakes(szName, true))
		{
			sCell = ScoreCell(Crop(*pcGuide, sAt.x, sAt.y, sAt.iWide, CELL_HIGH), Crop(*pcTake, sAt.x, sAt.y, sAt.iWide, CELL_HIGH));
			if (!sBest.bPainted || (sCell.fScore > sBest.fScore))
			{
				sBest = sCell;
			}
		}
		if (sBest.bPainted)
		{
			Clean(&sBest.cPixels);
			KeepBiggest(&sBest.cPixels);
			Put(sPlace.ePose, sBest.cPixels.Move(sPlace.iLeft, sPlace.iUp));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::LieDown(void)
{
	const CPixels*	pcPainted;
	char			szName[PAINTING_NAME];

	snprintf(szName, PAINTING_NAME, "painted/lie %s", gasPaintedPeople[mePerson].szName);
	pcPainted = mpcPaintings->Find(szName);
	if (pcPainted == NULL)
	{
		Put(FP_Lying, DrawPerson(mePerson, FP_Lying, 0, mbBack).cPixels);
		return;
	}
	for (const SPaintedPlace& sPlace : mpcPaintings->mcLies)
	{
		if ((sPlace.ePerson == mePerson) && (sPlace.bBack == mbBack))
		{
			Put(FP_Lying, Crop(*pcPainted, mbBack ? 64 : 0, 64, 64, 64).Move(sPlace.iLeft, sPlace.iUp));
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsWhiteCloth(const SPaint& c)
{
	return (MostOf(c) > 70) && (Spread(c) < 45);
}


//////////////////////////////////////////////////////////////////////////
//
// They were laid down in white: their clothes as they are standing up, and the face left alone.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::PaintLying(CPixels* pcPixels) const
{
	CPixels	cFront;
	CPaints	cPaints;
	CPoints	cPoints;
	int32	yFrom;

	cFront = GetStanding(mpcPaintings, mePerson, false);
	yFrom = cFront.GetTop() + 14;
	for (const SPixelOf<SPaint>& s : cFront)
	{
		if (IsWhiteCloth(s.t) && (s.y > yFrom))
		{
			cPaints.Add(s.t);
		}
	}
	for (const SPixelOf<SPaint>& s : *pcPixels)
	{
		if (IsWhiteCloth(s.t))
		{
			cPoints.Add(s.At());
		}
	}
	cPaints.Sort([](const SPaint& a, const SPaint& b) { return SumOf(a) < SumOf(b); });
	cPoints.Sort([&](const SPoint& a, const SPoint& b) { return SumOf(*pcPixels->Get(a)) < SumOf(*pcPixels->Get(b)); });
	ShadeAs(pcPixels, cPoints, cPaints);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::Finish(EFigurePose ePose)
{
	CPixels*	pcPixels;
	bool		bFeetLow;

	pcPixels = &mpsPoses->ac[ePose];
	bFeetLow = !IsFalling(ePose) && ((ePose != FP_Lying) || !mbBack);		//Or it's their head that is, or a hand.
	if ((ePose == FP_Lying) && (Is(PN_Medicman) || Is(PN_Medicoveralls)))
	{
		PaintLying(pcPixels);
		if (bFeetLow)
		{
			DimBoots(pcPixels, mePerson);
		}
	}
	else
	{
		if (!gasPaintedPeople[mePerson].Is(PG_Bather))
		{
			PaintNearest(pcPixels, mePerson, mcPalette);
		}
		if (bFeetLow)
		{
			DimBoots(pcPixels, mePerson);
		}
		if (mbBack && Is(PN_Meshwoman))
		{
			DimHands(pcPixels);
		}
		if ((ePose != FP_Lying) && !IsFalling(ePose))
		{
			*pcPixels = MendPerson(mePerson, mbBack, *pcPixels, GetHeadJoint(mePerson, ePose, 0, mbBack), mcHead.GetTop());
		}
	}
	*pcPixels = pcPixels->InRows(PAINTED_WIDE, PAINTED_HIGH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCutout::Cut(bool bPaintedArms)
{
	static const EFigurePose	aeCoats[] = {FP_Walking, FP_WalkingForward, FP_Dawdling, FP_Running, FP_RunningForward};
	SBestCells					asBest[2];
	int32						i;

	if (IsOnlyHead(mePerson))
	{
		Put(FP_Standing, mcStanding);
		LieDown();
		Finish(FP_Standing);
		Finish(FP_Lying);
		return;
	}
	asBest[0] = FindBest(mpcPaintings, mePerson, mbBack, 0);
	asBest[1] = FindBest(mpcPaintings, mePerson, mbBack, 1);
	Put(FP_Standing, mcStanding);
	for (const SPaintedPlace& sPlace : mpcPaintings->mcPoses)
	{
		if ((sPlace.ePerson == mePerson) && (sPlace.bBack == mbBack))
		{
			TakePose(sPlace, asBest[sPlace.iSheet].as[sPlace.iCell]);
		}
	}
	TakeFalls();
	if (Is(PN_Homewoman) && !mbBack)
	{
		LightenFeet();
	}
	for (i = 0; i < FP_Max; i++)
	{
		if (mabThere[i] && (i != FP_Standing) && !IsFalling((EFigurePose)i))
		{
			PutHeadOn((EFigurePose)i);
		}
	}
	if (IsInCoat(mePerson))
	{
		CleanCoats();
	}
	for (EFigurePose ePose : aeCoats)
	{
		if (Is(PN_Medicwoman) && mbBack && mabThere[ePose])
		{
			HangCoat(&mpsPoses->ac[ePose]);
		}
	}
	if (Is(PN_Suitman))
	{
		mbBack ? MatchSuitBack() : MatchSuitFront();
	}
	for (i = 0; i < NUM_ARMS; i++)
	{
		PutArmsOn(gasArmsOn[i].ePose, gasArmsOn[i].eBase);
	}
	if (!mbBack && bPaintedArms)
	{
		TakePaintedArms();
	}
	if (bPaintedArms)
	{
		TakeLap();
	}
	if (IsClose(mePerson))
	{
		//What's left of a hand that was painted further out than its guide.
		if (mbBack && mabThere[FP_CrouchingForward])
		{
			Put(FP_CrouchingReaching, mpsPoses->ac[FP_CrouchingForward]);
		}
		for (i = 0; i < FP_Max; i++)
		{
			if (mabThere[i])
			{
				KeepBiggest(&mpsPoses->ac[i]);
			}
		}
	}
	LieDown();
	for (i = 0; i < FP_Max; i++)
	{
		if (mabThere[i])
		{
			Finish((EFigurePose)i);
		}
	}
}

