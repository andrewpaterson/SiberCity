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
#include "ClothesMatcher.h"
#include "SiberCityLib/CityNumbers.h"
#include "Sheet.h"


#define BOOTS_HIGH		13			//From the lowest of all.
#define FEWEST_PIXELS	10			//Fewer than this have no colour to speak of.
#define SLEEVE_OFF		12			//How far the middle of a pose's colours may be from what's walked in, red, green and blue together,
#define LEGS_OFF		9			//and the same for legs, from what's as light as that.
#define DARK_LINE		30			//What's no lighter is the line round a leg, or between two.
#define AS_LIGHT		10			//Of what's walked in, one in this many is taken for what's as light as something.
#define STEEL_LIGHT		100
#define SLEEVE_WIDE		2.6			//From the middle of the arm.
#define SLEEVE_FROM		0.3			//Of the way from the shoulder to the elbow.
#define SHADES			7


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaints Middle(CPaints cPaints)
{
	SortByLight(&cPaints);
	KeepMiddle(&cPaints);
	return cPaints;
}


//////////////////////////////////////////////////////////////////////////
//
// All of some colours made into one.
//
//////////////////////////////////////////////////////////////////////////
static SPaint Mix(const CPaints& cPaints, size uiFrom, size uiTo)
{
	int32	iRed;
	int32	iGreen;
	int32	iBlue;
	int32	iNum;
	size	ui;

	iRed = 0;
	iGreen = 0;
	iBlue = 0;
	iNum = (int32)(uiTo - uiFrom);
	for (ui = uiFrom; ui < uiTo; ui++)
	{
		iRed += cPaints[ui].r;
		iGreen += cPaints[ui].g;
		iBlue += cPaints[ui].b;
	}
	return Truncate(iRed / iNum, iGreen / iNum, iBlue / iNum);
}


//////////////////////////////////////////////////////////////////////////
//
// A few shades that go from the darkest to the lightest of them.
//
//////////////////////////////////////////////////////////////////////////
static CPaints MakeShades(const CPaints& cPaints)
{
	CPaints	cShades;
	size	ui;

	for (ui = 0; ui < SHADES; ui++)
	{
		cShades.Add(Mix(cPaints, cPaints.Num() * ui / SHADES, cPaints.Num() * (ui + 1) / SHADES));
	}
	return cShades;
}


//////////////////////////////////////////////////////////////////////////
//
// What they are where they're as light as something, or their darkest or lightest if none is.  They're dark to light.
//
//////////////////////////////////////////////////////////////////////////
static SPaint FindAsLight(const CPaints& cPaints, const SPaint& sPaint)
{
	size	uiMany;
	size	uiFrom;

	uiMany = cPaints.Num() / AS_LIGHT + 1;
	for (uiFrom = 0; (uiFrom + uiMany < cPaints.Num()) && (Lum(cPaints[uiFrom + uiMany / 2]) < Lum(sPaint)); uiFrom++)
	{
	}
	return Mix(cPaints, uiFrom, uiFrom + uiMany);
}


//////////////////////////////////////////////////////////////////////////
//
// Without what's of the other hue, warm or cold, from what most of the lighter half is: straps, and the edges of steel.
//
//////////////////////////////////////////////////////////////////////////
static CPaints KeepHue(const CPaints& cPaints)
{
	CPaints	cSame;
	size	uiWarm;
	size	ui;
	bool	bWarm;

	uiWarm = 0;
	for (ui = cPaints.Num() / 2; ui < cPaints.Num(); ui++)
	{
		uiWarm += (cPaints[ui].r > cPaints[ui].b) ? 1 : 0;
	}
	bWarm = uiWarm * 2 > cPaints.Num() - cPaints.Num() / 2;
	for (const SPaint& s : cPaints)
	{
		if ((s.r > s.b) == bWarm)
		{
			cSame.Add(s);
		}
	}
	return cSame;
}


//////////////////////////////////////////////////////////////////////////
//
// The punk's trousers were painted brown in some steps of his walk from in front and olive in the others, as they are from behind.
//
//////////////////////////////////////////////////////////////////////////
static CPaints KeepOlive(const CPaints& cPaints)
{
	CPaints	cOlive;

	for (const SPaint& s : cPaints)
	{
		if ((s.r > s.b) && (s.g * 10 >= s.r * 9))
		{
			cOlive.Add(s);
		}
	}
	return cOlive;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a place is from a line between two others, or a long way if it's beyond the first by more than fFrom of it.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetFarFromBone(const SFloat64Vec3& a, const SFloat64Vec3& b, float64 fFrom, const SPoint& sAt)
{
	float64	x;
	float64	y;
	float64	fLong;
	float64	f;

	x = b.x - a.x;
	y = b.y - a.y;
	fLong = x * x + y * y;
	f = (fLong == 0) ? 0 : (((sAt.x - a.x) * x + (sAt.y - a.y) * y) / fLong);
	if (f < fFrom)
	{
		return MOST_FAR;
	}
	f = (f > 1) ? 1 : f;
	return hypot(sAt.x - (a.x + x * f), sAt.y - (a.y + y * f));
}


//////////////////////////////////////////////////////////////////////////
//
// The edge of a garment has some of the skin's colour in it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBySkin(const CGamePixels& cPart, const SPoint& sAt)
{
	const SGamePaint*	ps;

	for (const SPoint& s : gasRightFirst)
	{
		ps = cPart.Get(sAt + s);
		if ((ps != NULL) && (ps->uiWhose == PW_Skin))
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
static bool IsSeat(EFigurePose ePose) { return (ePose >= FP_Sitting) && (ePose <= FP_CrouchingReaching); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClothesMatcher::Init(EPaintedPerson ePerson, bool bBack, SGamePerson* psGame)
{
	mePerson = ePerson;
	mbBack = bBack;
	mpsGame = psGame;
	mbPale = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClothesMatcher::IsSteel(const SPaint& sPaint) const
{
	return !mbPale && (Spread(sPaint) < 48) && (sPaint.b >= sPaint.r - 6) && (MostOf(sPaint) > STEEL_LIGHT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClothesMatcher::IsOnArm(const SPaintedPose* psPose, EMatchedClothes eClothes, const SPoint& sAt) const
{
	const SArmJoints*	psArm;
	SFloat64Vec3		sElbow;

	psArm = &psPose->sArms.asSides[((eClothes == MC_NearSleeve) == mbBack) ? 1 : 0];
	sElbow = GetOnScreen(psArm->sElbow, mbBack);
	return (GetFarFromBone(GetOnScreen(psArm->sShoulder, mbBack), sElbow, SLEEVE_FROM, sAt) < SLEEVE_WIDE) ||
		(GetFarFromBone(sElbow, GetOnScreen(psArm->sHand, mbBack), 0, sAt) < SLEEVE_WIDE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPoints CClothesMatcher::FindClothes(EMatchedClothes eClothes, int32 iFrame) const
{
	const SGameFrame*	psFrame;
	const CGamePixels*	pcPart;
	SPaintedPose		sPose;
	CPoints				cPoints;
	int32				yBoots;
	bool				bAll;

	psFrame = &mpsGame->as[iFrame];
	pcPart = &psFrame->ac[(eClothes == MC_Legs) ? CP_Legs : CP_Top];
	PosePainted(&sPose, &gasPaintedPeople[mePerson], GetFramePose(iFrame), Greater(0, GetFrameStep(iFrame) - 1));
	//Some of the punk's trousers were taken for skin, and none of his legs is bare.
	bAll = (mePerson == PN_Punk) && (eClothes == MC_Legs);
	yBoots = pcPart->IsEmpty() ? 0 : (pcPart->GetLow() - BOOTS_HIGH);
	for (const SPixelOf<SGamePaint>& s : *pcPart)
	{
		if (((s.t.uiWhose == PW_Own) || bAll) && !IsLit(s.t.sPaint) && !IsSteel(s.t.sPaint) && ((eClothes == MC_Legs) ? (s.y <= yBoots) : IsOnArm(&sPose, eClothes, s.At() + psFrame->sJoints.sHips)))
		{
			cPoints.Add(s.At());
		}
	}
	return cPoints;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPaints CClothesMatcher::TakePaints(EMatchedClothes eClothes, EFigurePose ePose) const
{
	const CGamePixels*	pcPart;
	CPaints				cPaints;
	int32				iFrame;

	for (iFrame = 0; iFrame < PERSON_FRAMES; iFrame++)
	{
		if (GetFramePose(iFrame) != ePose)
		{
			continue;
		}
		pcPart = &mpsGame->as[iFrame].ac[(eClothes == MC_Legs) ? CP_Legs : CP_Top];
		for (const SPoint& s : FindClothes(eClothes, iFrame))
		{
			if (!IsBySkin(*pcPart, s))
			{
				cPaints.Add(pcPart->Get(s)->sPaint);
			}
		}
	}
	return cPaints;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClothesMatcher::Shade(CGamePixels* pcPart, const CPoints& cPoints, const CPaints& cPaints) const
{
	CPixels	cPixels;
	CPoints	cByLight;

	for (const SPoint& s : cPoints)
	{
		cPixels.Set(s, pcPart->Get(s)->sPaint);
	}
	cByLight = ByLight(cPoints, cPixels);
	ShadeAs(&cPixels, cByLight, cPaints);
	for (const SPoint& s : cPoints)
	{
		pcPart->Get(s)->sPaint = *cPixels.Get(s);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The farther leg is painted darker, and more or less of it shows in each pose, so what's on them is left as light as it is.
//
//////////////////////////////////////////////////////////////////////////
void CClothesMatcher::Tint(CGamePixels* pcPart, const CPoints& cPoints, const CPaints& cPaints) const
{
	SGamePaint*	ps;

	for (const SPoint& s : cPoints)
	{
		ps = pcPart->Get(s);
		if (MostOf(ps->sPaint) > DARK_LINE)
		{
			ps->sPaint = FindAsLight(cPaints, ps->sPaint);
			ps->uiWhose = PW_Own;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClothesMatcher::MatchOne(EMatchedClothes eClothes)
{
	EMatchedClothes	eWalked;
	CPaints			cWalked;
	CPaints			cPosed;
	CPaints			cShades;
	CPaints			cHue;
	SPaint			sWalked;
	SPaint			sPosed;
	size			uiPale;
	int32			iFrame;

	//Hardly any of the farther arm shows from behind while they walk.
	eWalked = (mbBack && (eClothes == MC_FarSleeve)) ? MC_NearSleeve : eClothes;
	mbPale = true;
	cWalked = TakePaints(eWalked, FP_Walking);
	mbPale = false;
	uiPale = 0;
	for (const SPaint& s : cWalked)
	{
		uiPale += IsSteel(s) ? 1 : 0;
	}
	mbPale = (uiPale * 2 > cWalked.Num()) || gasPaintedPeople[mePerson].Is(PG_Gang);
	cWalked = TakePaints(eWalked, FP_Walking);
	if (cWalked.Num() < FEWEST_PIXELS * FIGURE_STEPS)
	{
		return;
	}
	cWalked = Middle(cWalked);
	sWalked = Mix(cWalked, 0, cWalked.Num());
	cShades = MakeShades(cWalked);
	cHue = (mePerson == PN_Punk) ? KeepOlive(cWalked) : KeepHue(cWalked);
	for (iFrame = 0; iFrame < PERSON_FRAMES; iFrame++)
	{
		if ((GetFramePose(iFrame) == FP_Lying) || ((GetFramePose(iFrame) == FP_Walking) && ((mePerson != PN_Punk) || (eClothes != MC_Legs))))
		{
			continue;
		}
		cPosed = TakePaints(eClothes, GetFramePose(iFrame));
		if (cPosed.Num() < FEWEST_PIXELS)
		{
			continue;
		}
		cPosed = Middle(cPosed);
		sPosed = Mix(cPosed, 0, cPosed.Num());
		if (eClothes == MC_Legs)
		{
			//The gangs' were painted nearly white where they sit.
			if (gasPaintedPeople[mePerson].Is(PG_Gang) && IsSeat(GetFramePose(iFrame)))
			{
				Shade(&mpsGame->as[iFrame].ac[CP_Legs], FindClothes(eClothes, iFrame), cShades);
			}
			else if ((mePerson == PN_Punk) || (Off(sPosed, FindAsLight(cHue, sPosed)) > LEGS_OFF))
			{
				Tint(&mpsGame->as[iFrame].ac[CP_Legs], FindClothes(eClothes, iFrame), cHue);
			}
		}
		else if (Off(sPosed, sWalked) > SLEEVE_OFF)
		{
			Shade(&mpsGame->as[iFrame].ac[CP_Top], FindClothes(eClothes, iFrame), cShades);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClothesMatcher::Match(void)
{
	MatchOne(MC_Legs);
	MatchOne(MC_NearSleeve);
	if (mbBack)
	{
		//From in front there's little to see of that arm but what's strapped to it.
		MatchOne(MC_FarSleeve);
	}
}

