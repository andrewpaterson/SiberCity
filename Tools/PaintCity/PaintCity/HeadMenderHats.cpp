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
#include "SiberCityLib/CityNumbers.h"


#define HAT_TONES		3
#define NECK_TOP		2		//From the head's joint, before it's raised.
#define NECK_LOW		7
#define MOHAWK_FROM		-3		//From the head's joint, down
#define MOHAWK_TO		3		//to the nape,
#define MOHAWK_NAPE		2		//which is in the shade from here.
#define MOHAWK_DARK		60		//Percent of how light it is along its middle that its sides are.
#define ON_NECK_WHOLE	1		//The lowest row that's of the head and not of the neck.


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


//Where the hair down the back of a shaved head is, from the head's joint.
struct SMohawk
{
	int32	iWay;			//Of gasTurnedWays.
	bool	bGang;			//The gang man's is narrower.
	int32	iLeft;
	int32	iRight;
};


static const SMohawk		gasMohawks[] = {{1, false, -1, 2}, {4, false, 0, 2}, {5, false, -2, 1}, {1, true, -2, 0}, {4, true, 0, 2}, {5, true, -2, 1}};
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
// From behind, where there's no lamp and no peak: it only dips over somebody's eyes, and the brim behind is level.
//
//////////////////////////////////////////////////////////////////////////
static CPixels TurnHat(const CPixels& cFront)
{
	CPixels	cBack;
	SPaint	sPaint;
	int32	iBrim;
	int32	iLeft;
	int32	iRight;
	int32	x;

	for (const SPixelOf<SPaint>& s : cFront)
	{
		sPaint = s.t;
		if (!IsSame(sPaint, gasHat[0]) && !IsSame(sPaint, gasHat[1]) && !IsSame(sPaint, gasHat[2]))
		{
			sPaint = gasHat[!cFront.Has(s.x + 1, s.y) ? 0 : (!cFront.Has(s.x + 2, s.y) ? 1 : 2)];
		}
		cBack.Set(-s.x, s.y, sPaint);
	}
	iBrim = cBack.GetLow();
	iLeft = 0;
	iRight = 0;
	for (const SPixelOf<SPaint>& s : cBack)
	{
		iLeft = (s.y == iBrim - 1) ? Lesser(iLeft, s.x) : iLeft;
		iRight = (s.y == iBrim - 1) ? Greater(iRight, s.x) : iRight;
	}
	cBack.RemoveIf([&](const SPixelOf<SPaint>& s) { return s.y >= iBrim; });
	for (x = iLeft; x <= iRight; x++)
	{
		cBack.Set(x, iBrim, gasHat[((x == iLeft) || (x >= iRight - 2)) ? 0 : 1]);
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
// Whoever has a mohawk was painted with it only on the crown, so that from behind they'd as much skin as from the side.  It goes on down to their
// nape, in the shades that it has on top.
//
//////////////////////////////////////////////////////////////////////////
void MendMohawk(CGamePixels* pcHead, EPaintedPerson ePerson, int32 iWay)
{
	const SMohawk*		psMohawk;
	const SGamePaint*	psWas;
	SPaint				sLight;
	SPaint				sPaint;
	int32				i;
	int32				x;
	int32				y;

	psMohawk = NULL;
	for (i = 0; i < (int32)(sizeof(gasMohawks) / sizeof(SMohawk)); i++)
	{
		if ((gasMohawks[i].iWay == iWay) && (gasMohawks[i].bGang == (ePerson == PN_Gangman)))
		{
			psMohawk = &gasMohawks[i];
		}
	}
	if ((psMohawk == NULL) || !IsGarment(gasPaintedPeople[ePerson].szHead, "mohawk"))
	{
		return;
	}
	sLight = {0, 0, 0};
	for (const SPixelOf<SGamePaint>& s : *pcHead)
	{
		if ((s.t.uiWhose == PW_Hair) && (SumOf(s.t.sPaint) > SumOf(sLight)))
		{
			sLight = s.t.sPaint;
		}
	}
	for (y = MOHAWK_FROM; y <= MOHAWK_TO; y++)
	{
		for (x = psMohawk->iLeft; x <= psMohawk->iRight; x++)
		{
			psWas = pcHead->Get(x, y);
			if (psWas == NULL)
			{
				continue;
			}
			sPaint = sLight;
			if ((x == psMohawk->iLeft) || (x == psMohawk->iRight) || (y >= MOHAWK_NAPE))
			{
				sPaint = Rgb(sLight.r * MOHAWK_DARK / 100, sLight.g * MOHAWK_DARK / 100, sLight.b * MOHAWK_DARK / 100);
			}
			pcHead->Set(x, y, {sPaint, PW_Hair, psWas->iNear});
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The gangs' men had theirs two pixels to the left of the neck that's under it.  What's between is a neck that leans.
//
//////////////////////////////////////////////////////////////////////////
static CGamePixels PutOnNeck(const CGamePixels& cHead)
{
	CGamePixels	cMoved;

	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		cMoved.Set(s.x + ((s.y <= ON_NECK_WHOLE) ? 2 : ((s.y == ON_NECK_WHOLE + 1) ? 1 : 0)), s.y, s.t);
	}
	return cMoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadMender::MendBacks(void)
{
	int32	i;

	*GetHead(PN_Gangman, true) = PutOnNeck(*GetHead(PN_Gangman, true));
	*GetHead(PN_Gangman2, true) = PutOnNeck(*GetHead(PN_Gangman2, true));
	for (i = PN_None + 1; i < PN_Max; i++)
	{
		MendMohawk(GetHead((EPaintedPerson)i, true), (EPaintedPerson)i, 1);
	}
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
		if (IsCutWhole(GetFramePose(i)))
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
		if (IsCutWhole(GetFramePose(i)))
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

