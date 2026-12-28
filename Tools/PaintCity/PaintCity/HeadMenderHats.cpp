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
#include "HeadMender.h"
#include "PersonFace.h"


#define HAT_TONES		3
#define WORKER_RAISED	3
#define NECK_TOP		2		//From the head's joint, before it's raised.
#define NECK_LOW		7


//How what's on a head lies on it.
enum EHeadCover
{
	HV_Other,
	HV_Bald,			//Their sides are only skin.
	HV_Haired,			//Their left side is hair.
};


struct SHairedHead
{
	const char*	szHead;
	int32		iLow;			//How far down the left side it's only hair.
};


static const SPaint			gsTidyEye = {20, 14, 20};
static const SPaint			gsHairUnderHat = {44, 28, 20};
static const SPaint			gsWorkersNeck = {108, 72, 48};
static const SPaint			gsWorkersNeckShade = {70, 46, 32};
static const SPaint			gasHat[HAT_TONES] = {{136, 96, 32}, {179, 122, 26}, {244, 160, 29}};		//From its edge.
static const SHairedHead	gasHaired[] = {{"bob", 9}, {"long hair", 9}, {"headset", 9}, {"short hair", 1}, {"tied hair", 1}, {"beanie", 2}, {"goggles", 2}};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsWarm(const SPaint& s)
{
	return (SumOf(s) > 105) && (s.r > s.b * 1.2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsGarment(const char* szHead, const char* szOther)
{
	return strcmp(szHead, szOther) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// piLow's only for hair.
//
//////////////////////////////////////////////////////////////////////////
static EHeadCover FindCover(const char* szHead, int32* piLow)
{
	*piLow = 0;
	if (IsGarment(szHead, "mohawk") || IsGarment(szHead, "shaved"))
	{
		return HV_Bald;
	}
	for (const SHairedHead& s : gasHaired)
	{
		if (IsGarment(szHead, s.szHead))
		{
			*piLow = s.iLow;
			return HV_Haired;
		}
	}
	return HV_Other;
}


//////////////////////////////////////////////////////////////////////////
//
// Scraps by the peak.
//
//////////////////////////////////////////////////////////////////////////
static void TidyCap(CGamePixels* pcHead, bool bSchool)
{
	pcHead->RemoveIf([&](const SPixelOf<SGamePaint>& s)
	{
		if (!bSchool && (s.y >= 4) && (s.x <= -3))
		{
			return true;
		}
		return (s.y >= (bSchool ? 1 : 2)) && (s.x <= (bSchool ? -5 : -2)) && (!IsWarm(s.t.sPaint) || (s.t.sPaint.r > s.t.sPaint.g * 1.9));
	});
}


//////////////////////////////////////////////////////////////////////////
//
// Where nothing of a head in that is, whatever colour it is.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPastHead(const SPixelOf<SGamePaint>& s, const char* szHead)
{
	bool	bTied;
	bool	bGoggles;
	bool	bShort;

	bTied = IsGarment(szHead, "tied hair");
	bGoggles = IsGarment(szHead, "goggles");
	bShort = bTied || bGoggles || IsGarment(szHead, "beanie") || IsGarment(szHead, "short hair") || (IsGarment(szHead, "long hair") && (s.t.uiWhose != PW_Hair));
	if ((s.x <= -3) && (s.y >= 3) && bShort)
	{
		return true;
	}
	return ((s.x >= 4) && ((s.y >= 3) || ((s.y >= 0) && bTied))) || (bGoggles && (s.x >= 5));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsScrap(const SPixelOf<SGamePaint>& s, const char* szHead, bool bBald, int32 iLow)
{
	bool	bWarm;

	if (IsPastHead(s, szHead))
	{
		return true;
	}
	bWarm = IsWarm(s.t.sPaint);
	if (IsSame(s.t.sPaint, gsTidyEye) || (bWarm && (s.x < 5) && (s.t.uiWhose == PW_Skin)))
	{
		return false;
	}
	if (bBald)
	{
		return (s.y >= -2) && ((s.x >= 4) || ((s.x <= -2) && !bWarm) || ((s.y >= 4) && (abs(s.x) >= 3)));
	}
	if (((s.x >= 4) && (s.y >= 1) && !(bWarm && IsGarment(szHead, "goggles"))) || ((s.x >= 3) && (s.y >= 3)))
	{
		return true;
	}
	return (s.x <= -3) && (s.y >= iLow) && !(bWarm && (s.t.uiWhose == PW_Skin));
}


//////////////////////////////////////////////////////////////////////////
//
// Of the pieces that touch side by side.
//
//////////////////////////////////////////////////////////////////////////
static CPointSet FindBiggest(const CGamePixels& cHead)
{
	CPointSet	cLeft;
	CPointSet	cBest;
	CPointSet	cPiece;
	CPoints		cQueue;
	SPoint		sAt;
	size		ui;

	cLeft = cHead.GetPoints();
	while (!cLeft.IsEmpty())
	{
		cQueue.Empty();
		cQueue.Add(cLeft.TakeOne());
		cPiece = CPointSet();
		for (ui = 0; ui < cQueue.Num(); ui++)
		{
			sAt = cQueue[ui];
			cPiece.Add(sAt);
			for (const SPoint& sOff : gasRightFirst)
			{
				if (cLeft.Remove(sAt + sOff))
				{
					cQueue.Add(sAt + sOff);
				}
			}
		}
		if (cPiece.Num() > cBest.Num())
		{
			cBest = cPiece;
		}
	}
	return cBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The head's skin in shadow, where it isn't any of a head's colours.
//
//////////////////////////////////////////////////////////////////////////
static void ShadeBar(CGamePixels* pcHead, const char* szHead, bool bBald, const SPaint& sLight)
{
	bool	bNeck;

	bNeck = bBald || IsGarment(szHead, "headset");
	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		if ((s.y >= 3) && (-2 <= s.x) && (s.x <= 2) && !IsWarm(s.t.sPaint) && !IsSame(s.t.sPaint, gsTidyEye) && ((s.t.uiWhose != PW_Hair) || bNeck))
		{
			s.t.sPaint = ShadeFace(sLight, 'b');
			s.t.uiWhose = PW_Skin;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels CHeadMender::Tidy(EPaintedPerson ePerson, const CGamePixels& cHead, const SPaint& sLight) const
{
	const char*	szHead;
	CGamePixels	cTidy;
	CPointSet	cBiggest;
	EHeadCover	eCover;
	int32		iLow;
	bool		bBald;

	szHead = gasPaintedPeople[ePerson].szHead;
	cTidy = cHead;
	if (IsGarment(szHead, "cap") || IsGarment(szHead, "school cap"))
	{
		TidyCap(&cTidy, IsGarment(szHead, "school cap"));
	}
	eCover = FindCover(szHead, &iLow);
	if (eCover == HV_Other)
	{
		return cTidy;
	}
	bBald = eCover == HV_Bald;
	for (SPixelOf<SGamePaint>& s : cTidy)
	{
		//A bar down the right that isn't an ear.
		if (bBald && (s.x == 3) && (-1 <= s.y) && (s.y <= 3) && !IsWarm(s.t.sPaint))
		{
			s.t.sPaint = ShadeFace(sLight, 'b');
			s.t.uiWhose = PW_Skin;
		}
	}
	cTidy.RemoveIf([&](const SPixelOf<SGamePaint>& s) { return IsScrap(s, szHead, bBald, iLow); });
	ShadeBar(&cTidy, szHead, bBald, sLight);
	cBiggest = FindBiggest(cTidy);
	cTidy.RemoveIf([&](const SPixelOf<SGamePaint>& s) { return !cBiggest.Has(s.At()); });
	return cTidy;
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing of what it had on above the row under yLow.
//
//////////////////////////////////////////////////////////////////////////
static CGamePixels PutHatOn(const CGamePixels& cHead, const CPixels& cHat, int32 yLow)
{
	CGamePixels	cHatted;
	int32		iNear;

	iNear = cHead.Get(0, 0)->iNear;
	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		if (s.y > yLow)
		{
			cHatted.Set(s.At(), s.t);
		}
	}
	for (const SPixelOf<SPaint>& s : cHat)
	{
		cHatted.Set(s.At(), {s.t, PW_Own, iNear});
	}
	return cHatted;
}


//////////////////////////////////////////////////////////////////////////
//
// From behind, where there's no lamp.
//
//////////////////////////////////////////////////////////////////////////
static CPixels TurnHat(const CPixels& cFront)
{
	CPixels	cBack;
	SPaint	sPaint;

	for (const SPixelOf<SPaint>& s : cFront)
	{
		sPaint = s.t;
		if (!IsSame(sPaint, gasHat[0]) && !IsSame(sPaint, gasHat[1]) && !IsSame(sPaint, gasHat[2]))
		{
			sPaint = gasHat[!cFront.Has(s.x + 1, s.y) ? 0 : (!cFront.Has(s.x + 2, s.y) ? 1 : 2)];
		}
		cBack.Set(-s.x, s.y, sPaint);
	}
	return cBack;
}


//////////////////////////////////////////////////////////////////////////
//
// A row less high, and two narrower. iWay's -1 for one from behind.
//
//////////////////////////////////////////////////////////////////////////
static CPixels MakeSmallHat(const CPixels& cHat, int32 iWay)
{
	CPixels	cSmall;
	int32	x;

	for (const SPixelOf<SPaint>& s : cHat)
	{
		x = s.x * iWay;
		if ((-8 <= s.y) && (s.y <= -1) && (s.y != -7) && (x != -3) && (x != 0))
		{
			cSmall.Set((x + (x < -3) - (x > 0)) * iWay, (s.y == -8) ? -7 : s.y, s.t);
		}
	}
	return cSmall;
}


//////////////////////////////////////////////////////////////////////////
//
// What was under the old hat's edge is hair.
//
//////////////////////////////////////////////////////////////////////////
static CGamePixels TakeHatOff(const CGamePixels& cHead)
{
	CGamePixels	cBare;

	cBare = cHead;
	cBare.RemoveIf([](const SPixelOf<SGamePaint>& s)
	{
		if (s.y < 3)
		{
			return (s.y >= 0) && (abs(s.x) > 4);
		}
		return (s.y < 5) && (s.t.uiWhose != PW_Hair);
	});
	for (SPixelOf<SGamePaint>& s : cBare)
	{
		if ((0 <= s.y) && (s.y < 3))
		{
			s.t.sPaint = gsHairUnderHat;
			s.t.uiWhose = PW_Hair;
		}
	}
	return cBare;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadMender::MendHats(void)
{
	CGamePixels*	pcHead;
	CGamePixels		cUp;
	CPixels			cFront;
	CPixels			cBack;
	int32			x;

	pcHead = GetHead(PN_Worker, false);
	for (const SPixelOf<SGamePaint>& s : *pcHead)
	{
		if (s.y != -1)
		{
			cUp.Set(s.x, s.y - (s.y > -1), s.t);
		}
	}
	for (x = -1; x <= 2; x++)
	{
		cUp.Set(x, 8, *pcHead->Get(x, 8));
	}
	*pcHead = cUp;
	for (const SPixelOf<SGamePaint>& s : cUp)
	{
		if (s.y < 0)
		{
			cFront.Set(s.At(), s.t.sPaint);
		}
	}
	cBack = TurnHat(cFront);
	pcHead = GetHead(PN_Worker, true);
	*pcHead = PutHatOn(TakeHatOff(*pcHead), cBack.Move(0, 1), 0);
	pcHead = GetHead(PN_Boilerwoman, false);
	*pcHead = PutHatOn(*pcHead, MakeSmallHat(cFront, 1), -1);
	pcHead = GetHead(PN_Boilerwoman, true);
	*pcHead = PutHatOn(*pcHead, MakeSmallHat(cBack, -1), -1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadMender::OpenSuit(void)
{
	SGameFrame*	psFrame;
	SPoint		sHead;
	SPoint		sAt;
	int32		i;

	for (i = 0; i < PERSON_FRAMES; i++)
	{
		if (GetFramePose(i) == FP_Lying)
		{
			continue;
		}
		psFrame = &maasGame[PN_Boilerwoman][0].as[i];
		sHead = psFrame->sJoints.sHead;
		psFrame->ac[CP_Top].RemoveIf([&](const SPixelOf<SGamePaint>& s)
		{
			sAt = s.At() - sHead;
			return ((sAt.y <= 4) && (sAt.x >= -1) && ((sAt.x <= 5) || !IsAtWork(GetFramePose(i)))) || ((sAt.y == 5) && (0 <= sAt.x) && (sAt.x <= 2)) || ((sAt.y == 6) && (0 <= sAt.x) && (sAt.x <= 1));
		});
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pads on the worker's shoulders were painted up by his cheeks.  Whoever's head is in that suit is held above them, on a neck that's
// the suit's own, so that it isn't hanging out of anybody else's collar.
//
//////////////////////////////////////////////////////////////////////////
void CHeadMender::RaiseWorkersHead(bool bBack)
{
	SGameFrame*		psFrame;
	CGamePixels*	pcTop;
	SPoint			sAt;
	int32			i;
	int32			x;
	int32			y;
	int32			iNear;

	for (i = 0; i < PERSON_FRAMES; i++)
	{
		if (GetFramePose(i) == FP_Lying)
		{
			continue;
		}
		psFrame = &maasGame[PN_Worker][bBack].as[i];
		pcTop = &psFrame->ac[CP_Top];
		iNear = ClampNear(128 + psFrame->sJoints.iHead);
		for (y = NECK_TOP; y <= NECK_LOW; y++)
		{
			for (x = -1; x <= 2; x++)
			{
				sAt = psFrame->sJoints.sHead + SPoint{x, y};
				if (pcTop->Get(sAt) == NULL)
				{
					pcTop->Set(sAt, {(x < 2) ? gsWorkersNeck : gsWorkersNeckShade, PW_Skin, iNear});
				}
			}
		}
		psFrame->sJoints.sHead.y -= WORKER_RAISED;
	}
}

