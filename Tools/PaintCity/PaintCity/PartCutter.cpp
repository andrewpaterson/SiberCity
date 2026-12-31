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
#include "PartCutter.h"
#include "PersonCutout.h"
#include "PersonFace.h"
#include "PythonMath.h"
#include "SiberCityLib/CityNumbers.h"


#define LEAST_BIT	5
#define HAIR_SWUNG	18		//How far out from the head's joint long hair can be,
#define HAIR_HUNG	16		//and how far down.
#define HAIR_OUT	2		//How far from any of the figure is out past it.
#define HIDDEN_CLOTH	90		//Darker is an outline or a fold.


const ECutPart	gaeCutOrder[CP_Max] = {CP_Head, CP_Top, CP_Legs, CP_Pack};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPaints GetColours(const CNearPixels& cPixels)
{
	CPaints	cPaints;

	for (const SPixelOf<SNearPaint>& s : cPixels)
	{
		AddNew(&cPaints, s.t.sPaint);
	}
	return cPaints;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, bool bBack, float64 fTurn)
{
	mePerson = ePerson;
	mbBack = bBack;
	mfTurn = fTurn;
	mbAtWork = false;
	mcOwnHead = GetHead(pcPaintings, ePerson, bBack);
	mcPalette = GetPalette(pcPaintings, ePerson);
	mcSkins = GetPaints(GetShades(ePerson, WS_Top, BT_Skin));
	for (const SPaint& s : GetPaints(GetShades(ePerson, WS_Top, BT_Light)))
	{
		if ((s.b > s.r) || (s.g > s.r))
		{
			mcLit.Add(s);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::CutPose(SCutPerson* psDest, const CPixels& cPixels, EFigurePose ePose)
{
	mbAtWork = IsAtWork(ePose);
	Cut(psDest, cPixels, MakeModel(&gasPaintedPeople[mePerson], ePose, 0, mbBack), GetHeadJoint(mePerson, ePose, 0, mbBack), {0, 0}, NEAR_REACH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::CutTurned(SCutPerson* psDest, const CPixels& cPixels, EFigurePose ePose, int32 iFrame)
{
	SPersonModel	sModel;
	SPoint			sMoved;

	sModel = MakeModel(&gasPaintedPeople[mePerson], ePose, iFrame, mbBack, mfTurn);
	sMoved = FindPartMoved(cPixels, sModel.ac[CP_Head]);
	sModel.ac[CP_Head] = sModel.ac[CP_Head].Move(sMoved.x, sMoved.y);
	msHead = GetHeadJoint(mePerson, ePose, iFrame, mbBack, mfTurn) + sMoved;
	mcSwung = CPointSet();
	TakeHead(cPixels, sModel, (ePose == FP_Walking) || (ePose == FP_Running));
	if ((strcmp(gasPaintedPeople[mePerson].szHead, "long hair") == 0) || (strcmp(gasPaintedPeople[mePerson].szHead, "dreads") == 0))
	{
		TakeHair(cPixels, sModel);
	}
	mbAtWork = false;
	Cut(psDest, cPixels, sModel, msHead, {0, 0}, NEAR_REACH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPartCutter::IsOwnHead(const SPoint& sAt) const
{
	return mcOwnHead.Get(sAt) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPartCutter::IsSwungHair(const SPoint& sAt) const
{
	return mcSwung.Has(sAt);
}


//////////////////////////////////////////////////////////////////////////
//
// A collar that's right by it isn't.  With bChin, a face that was painted further forward than the model's is.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::TakeHead(const CPixels& cPixels, const SPersonModel& sModel, bool bChin)
{
	CSeenPixels			cSeen;
	const SSeenPaint*	psSeen;
	CPaints				cHeads;
	CPaints				cTops;

	cSeen = GetSeen(sModel);
	cHeads = GetColours(sModel.ac[CP_Head]);
	cTops = GetColours(sModel.ac[CP_Top]);
	mcOwnHead = CPixels();
	for (const SPixelOf<SPaint>& s : cPixels)
	{
		psSeen = GetNearest(cSeen, s.At(), 8);
		if (psSeen == NULL)
		{
			continue;
		}
		if ((psSeen->uiPart != CP_Head) && !(bChin && (psSeen->uiPart == CP_Top) && (s.y <= msHead.y + FACE_LOW) && (Least(s.t, cHeads) < Least(s.t, cTops))))
		{
			continue;
		}
		if ((s.y > msHead.y + 1) && (MostOf(s.t) > LINE_DARK) && (Least(s.t, cTops) < .5 * Least(s.t, cHeads)))
		{
			continue;
		}
		mcOwnHead.Set(s.At() - msHead, s.t);
	}
	if (bChin)
	{
		//A hand that's swung up beside it is as much their skin's colour as their face.
		KeepBiggest(&mcOwnHead);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of it that hangs from the head or swings out behind it, however far that is, by its colours.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::TakeHair(const CPixels& cPixels, const SPersonModel& sModel)
{
	static const SPoint	asBeside[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
	CPaints				cHair;
	CPaints				cClothes;
	CPaints				cOthers;
	CListOf<SPoint>		cEdge;
	const SPaint*		psPaint;
	SPoint				sAt;
	int32				i;
	bool				bOut;

	cHair = GetPaints(GetShades(mePerson, WS_Top, BT_Hair));
	//Steel's too like silver hair to tell them apart, and it's hardly ever beside it.
	cClothes = GetPaints(GetShades(mePerson, WS_Top, BT_Cloth));
	for (const SPaint& s : GetPaints(GetShades(mePerson, WS_Top, BT_Light)))
	{
		cClothes.Add(s);
	}
	cOthers = cClothes;
	for (const SPaint& s : mcSkins)
	{
		cOthers.Add(s);
	}
	for (const SPixelOf<SPaint>& s : mcOwnHead)
	{
		cEdge.Add(s.At());
	}
	for (i = 0; i < (int32)cEdge.Num(); i++)
	{
		for (const SPoint& sWay : asBeside)
		{
			sAt = cEdge[i] + sWay;
			psPaint = cPixels.Get(sAt + msHead);
			//Fair hair's shadows are a skin's colour, and out where no arm is they're only hair.
			bOut = (GetNearest(sModel.ac[CP_Top], sAt + msHead, HAIR_OUT) == NULL);
			if ((psPaint != NULL) && !mcOwnHead.Has(sAt) && (abs(sAt.x) <= HAIR_SWUNG) && (sAt.y <= HAIR_HUNG) && (MostOf(*psPaint) > LINE_DARK) && (Least(*psPaint, cHair) <= Least(*psPaint, bOut ? cClothes : cOthers)))
			{
				mcOwnHead.Set(sAt, *psPaint);
				cEdge.Add(sAt);
				if (!sModel.ac[CP_Top].Has(sAt + msHead) && !sModel.ac[CP_Legs].Has(sAt + msHead))
				{
					mcSwung.Add(sAt);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The head's as high as the figure's, and the hips are where the figure's are, so that anybody's legs and top go together
// without bobbing.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::CutStep(SCutPerson* psDest, const CPixels& cPixels, EFigurePose ePose, int32 iStep)
{
	SPersonModel	sModel;
	SPoint			sHead;
	const SPaint*	psPaint;
	float64			fBest;
	float64			f;
	int32			iCost;
	int32			xBest;
	int32			x;

	sModel = MakeModel(&gasPaintedPeople[mePerson], ePose, iStep - 1, mbBack);
	sHead = GetHeadJoint(mePerson, ePose, iStep - 1, mbBack);
	fBest = 1e30;
	xBest = 0;
	for (x = -3; x <= 3; x++)
	{
		iCost = 0;
		for (const SPixelOf<SPaint>& s : mcOwnHead)
		{
			psPaint = cPixels.Get(s.x + sHead.x + x, s.y + sHead.y);
			iCost += Far((psPaint == NULL) ? Rgb(255, 0, 255) : *psPaint, s.t);
		}
		f = (float64)iCost / mcOwnHead.Num() + abs(x) * .5;
		if (f < fBest)
		{
			fBest = f;
			xBest = x;
		}
	}
	sHead.x += xBest;
	mbAtWork = false;
	Cut(psDest, cPixels, sModel, sHead, FindMoved(RemoveOutline(cPixels), GetSeen(sModel)), FAR_REACH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::StartCut(const CPixels& cPixels, const SPersonModel& sModel, const SPoint& sMoved)
{
	int32	i;

	msModel.bPack = sModel.bPack;
	for (i = 0; i < CP_Max; i++)
	{
		msModel.ac[i] = sModel.ac[i].Move(sMoved.x, sMoved.y);
	}
	mcSeen = GetSeen(msModel);
	myLow = Greater(msModel.ac[CP_Top].GetLow(), msModel.ac[CP_Pack].GetLow()) + 2;
	mcTops = GetColours(msModel.ac[CP_Top]);
	mcLegs = GetColours(msModel.ac[CP_Legs]);
	mcHeads = GetColours(msModel.ac[CP_Head]);
	mcCloth.Empty();
	for (const SPaint& s : mcTops)
	{
		if (!HasPaint(mcSkins, s))
		{
			mcCloth.Add(s);
		}
	}
	//A foot that was painted where the model has nothing isn't theirs.
	mcPixels = cPixels;
	if (miReach <= NEAR_REACH)
	{
		mcPixels.RemoveIf([this](const SPixelOf<SPaint>& s) { return (s.y >= myLow - 7) && (GetNearest(mcSeen, s.At(), 10) == NULL); });
	}
	mcPixels = RemoveOutline(mcPixels);
	mcHead = CPixels();
	for (const SPixelOf<SPaint>& s : mcOwnHead)
	{
		if (IsNearHead(s.At() + msHead, 12))
		{
			mcHead.Set(s.At() + msHead, s.t);
		}
	}
	mcParts = CSlotMap();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPartCutter::IsPart(const SPoint& sAt, ECutPart ePart) const
{
	const uint8*	puiPart;

	puiPart = mcParts.Get(sAt);
	return (puiPart != NULL) && (*puiPart == ePart);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPartCutter::IsByPart(const SPoint& sAt, ECutPart ePart) const
{
	const SSeenPaint*	psSeen;

	for (const SPoint& s : gasRightFirst)
	{
		psSeen = mcSeen.Get(sAt + s);
		if ((psSeen != NULL) && (psSeen->uiPart == ePart))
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
bool CPartCutter::IsNearHead(const SPoint& sAt, int32 iMost) const
{
	return GetNearest(msModel.ac[CP_Head], sAt, iMost) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPoints CPartCutter::GetPart(ECutPart ePart) const
{
	CPoints	cPoints;

	for (const SPixelOf<uint8>& s : mcParts)
	{
		if (s.t == ePart)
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
static CPointSet ToSet(const CPoints& cPoints)
{
	CPointSet	cSet;

	for (const SPoint& s : cPoints)
	{
		cSet.Add(s);
	}
	return cSet;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPartCutter::IsHead(const SPoint& sAt, const SPaint& sPaint, const CPaints& cFace) const
{
	const SPaint*		psHead;
	const SSeenPaint*	psSeen;
	int32				iFace;

	psHead = mcHead.Get(sAt);
	if ((psHead == NULL) || (Far(*psHead, sPaint) >= 60) || !IsNearHead(sAt, 8))
	{
		return false;
	}
	psSeen = mcSeen.Get(sAt);
	if ((psSeen == NULL) || (psSeen->uiPart == CP_Head))
	{
		return true;
	}
	if ((psSeen->uiPart != CP_Pack) && (MostOf(sPaint) < 70) && IsByPart(sAt, CP_Head))
	{
		return true;
	}
	iFace = cFace.IsEmpty() ? MOST_FAR : Least(sPaint, cFace);
	return (psSeen->uiPart == CP_Top) && (iFace < 60);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ECutPart CPartCutter::FindNearestPart(const SPoint& sAt, const SPaint& sPaint) const
{
	const SSeenPaint*	psSeen;
	ECutPart			eBest;
	int32				iBest;
	int32				i;
	bool				bInHead;

	eBest = CP_None;
	iBest = 0x7fffffff;
	bInHead = mcHead.Has(sAt);
	for (const SNearSpot& s : gcNear)
	{
		if ((s.iFar > miReach * miReach + 1) && (eBest != CP_None))
		{
			break;
		}
		psSeen = mcSeen.Get(sAt + s.sOff);
		if ((psSeen != NULL) && ((psSeen->uiPart != CP_Head) || bInHead))
		{
			i = Far(psSeen->sPaint, sPaint) + s.iFar * 14;
			if (i < iBest)
			{
				iBest = i;
				eBest = (ECutPart)psSeen->uiPart;
			}
		}
	}
	return eBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FindParts(void)
{
	CPaints		cFace;
	ECutPart	ePart;

	for (const SPaint& s : mcHeads)
	{
		if (MostOf(s) > 70)
		{
			cFace.Add(s);
		}
	}
	for (const SPixelOf<SPaint>& s : mcPixels)
	{
		if (IsHead(s.At(), s.t, cFace))
		{
			ePart = CP_Head;
		}
		else
		{
			ePart = (s.y > myLow) ? CP_Legs : FindNearestPart(s.At(), s.t);
		}
		if (ePart != CP_None)
		{
			mcParts.Set(s.At(), (uint8)ePart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a place is beside, that isn't of eNot.
//
//////////////////////////////////////////////////////////////////////////
static ECutPart FindBeside(const CSlotMap& cParts, const SPoint& sAt, ECutPart eNot)
{
	const uint8*	puiPart;

	for (const SNearSpot& s : gcNear)
	{
		if (s.iFar >= 3)
		{
			break;
		}
		puiPart = cParts.Get(sAt + s.sOff);
		if ((s.iFar > 0) && (puiPart != NULL) && (*puiPart != eNot))
		{
			return (ECutPart)*puiPart;
		}
	}
	return CP_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::SpreadParts(void)
{
	CSlotMap	cNew;
	CPoints		cLeft;
	CPoints		cStill;
	ECutPart	ePart;

	for (const SPixelOf<SPaint>& s : mcPixels)
	{
		if (!mcParts.Has(s.At()))
		{
			cLeft.Add(s.At());
		}
	}
	while (!cLeft.IsEmpty())
	{
		cNew = CSlotMap();
		cStill.Empty();
		for (const SPoint& s : cLeft)
		{
			ePart = FindBeside(mcParts, s, CP_Head);
			if (ePart != CP_None)
			{
				cNew.Set(s, (uint8)ePart);
			}
			else
			{
				cStill.Add(s);
			}
		}
		if (cNew.IsEmpty())
		{
			break;
		}
		mcParts.SetAll(cNew);
		cLeft = cStill;
	}
	for (const SPoint& s : cLeft)
	{
		mcParts.Set(s, CP_Top);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The band on the elbow that's beside the worker's pack is the sleeve's: the pack has nothing so orange but its lamp.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FixBand(void)
{
	const SPaint*	psPaint;
	CPointSet		cOrange;
	int32			xRight;
	int32			xPack;

	for (const SPoint& s : GetPart(CP_Pack))
	{
		psPaint = mcPixels.Get(s);
		if (psPaint->r > psPaint->b * 2 + 40)
		{
			cOrange.Add(s);
		}
	}
	for (const CPointSet& cPiece : Pieces(cOrange))
	{
		xRight = -0x7fffffff;
		xPack = -0x7fffffff;
		for (const SPoint& s : cPiece)
		{
			xRight = Greater(xRight, s.x);
		}
		for (const SPoint& s : GetPart(CP_Pack))
		{
			xPack = Greater(xPack, s.x);
		}
		if ((cPiece.Num() > 4) || (xRight >= xPack - 1))
		{
			for (const SPoint& s : cPiece)
			{
				mcParts.Set(s, CP_Top);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FixPack(void)
{
	const SPaint*	psPaint;
	bool			bWorker;

	bWorker = (mePerson == PN_Worker) && mbBack;
	if (bWorker)
	{
		for (SPixelOf<uint8>& s : mcParts)
		{
			psPaint = mcPixels.Get(s.At());
			if ((s.t == CP_Head) && (s.x > msHead.x + 4) && (psPaint->r < psPaint->b + 12) && (s.y < msHead.y + 2))
			{
				s.t = CP_Pack;
			}
		}
	}
	if (msModel.bPack)
	{
		//An aerial's the pack's.
		for (SPixelOf<uint8>& s : mcParts)
		{
			if ((s.t == CP_Top) && (s.y < msHead.y - 1) && !IsNearHead(s.At(), 12) && (Least(*mcPixels.Get(s.At()), mcSkins) > 70))
			{
				s.t = CP_Pack;
			}
		}
	}
	if (bWorker)
	{
		FixBand();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::SmoothParts(void)
{
	CSlotMap		cSmooth;
	const uint8*	puiPart;
	int32			aiCounts[CP_Max];
	uint8			auiFound[CP_Max];
	uint8			uiMost;
	int32			iFound;
	int32			iRound;
	int32			i;

	for (iRound = 0; iRound < 2; iRound++)
	{
		cSmooth = mcParts;
		for (const SPixelOf<uint8>& s : mcParts)
		{
			if (s.t == CP_Head)
			{
				continue;
			}
			memset(aiCounts, 0, sizeof(aiCounts));
			iFound = 0;
			for (i = 0; i < 9; i++)
			{
				puiPart = mcParts.Get(s.x + i / 3 - 1, s.y + i % 3 - 1);
				if ((puiPart != NULL) && (i != 4) && (*puiPart != CP_Head))
				{
					if (aiCounts[*puiPart] == 0)
					{
						auiFound[iFound] = *puiPart;
						iFound++;
					}
					aiCounts[*puiPart]++;
				}
			}
			if (iFound == 0)
			{
				continue;
			}
			uiMost = auiFound[0];
			for (i = 1; i < iFound; i++)
			{
				uiMost = (aiCounts[auiFound[i]] > aiCounts[uiMost]) ? auiFound[i] : uiMost;
			}
			if ((uiMost != s.t) && (aiCounts[s.t] <= 1))
			{
				cSmooth.Set(s.At(), uiMost);
			}
		}
		mcParts = cSmooth;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPartCutter::IsHand(const SPaint& sPaint) const
{
	return (sPaint.r > sPaint.g + 20) && (sPaint.g >= sPaint.b - 4) && (SumOf(sPaint) > 200);
}


//////////////////////////////////////////////////////////////////////////
//
// Hair that's blown about, and the rim of a hood, are the head's.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FixHair(void)
{
	CPoints	cGone;
	SPaint	sPaint;

	for (const SPixelOf<uint8>& s : mcParts)
	{
		sPaint = *mcPixels.Get(s.At());
		if ((s.t == CP_Top) && (s.y < msHead.y + 3) && !IsHand(sPaint) && IsNearHead(s.At(), 24) && ((Least(sPaint, mcHeads) < .7 * Least(sPaint, mcTops)) || (s.y < msHead.y - 3)))
		{
			cGone.Add(s.At());
		}
	}
	for (const SPoint& s : cGone)
	{
		mcParts.Remove(s);
		mcPixels.Remove(s);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A hem that's over the trousers is the jacket's, and what's worn on a wrist is the arm's.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FixHem(void)
{
	CPoints	cEdge;
	SPaint	sPaint;
	int32	i;

	for (i = 0; i < (mbBack ? 4 : 1); i++)
	{
		cEdge.Empty();
		for (const SPoint& s : GetPart(CP_Legs))
		{
			if (IsPart({s.x, s.y - 1}, CP_Top) || IsPart({s.x - 1, s.y}, CP_Top) || IsPart({s.x + 1, s.y}, CP_Top))
			{
				cEdge.Add(s);
			}
		}
		for (const SPoint& s : cEdge)
		{
			sPaint = *mcPixels.Get(s);
			if (s.y >= myLow + 3)
			{
				continue;
			}
			if (((MostOf(sPaint) > 50) && (Least(sPaint, mcTops) < .45 * Least(sPaint, mcLegs))) || (!mcLit.IsEmpty() && (Least(sPaint, mcLit) < 50) && (Least(sPaint, mcLegs) > 90)))
			{
				mcParts.Set(s, CP_Top);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Trousers above the belt are still trousers, and a hand beside them is still a hand.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FixWaist(void)
{
	CPoints	cEdge;
	SPaint	sPaint;
	int32	i;
	bool	bBareLegs;

	for (i = 0; i < 5; i++)
	{
		cEdge.Empty();
		for (const SPoint& s : GetPart(CP_Top))
		{
			if (IsPart({s.x, s.y + 1}, CP_Legs))
			{
				cEdge.Add(s);
			}
		}
		for (const SPoint& s : cEdge)
		{
			sPaint = *mcPixels.Get(s);
			if ((MostOf(sPaint) > 34) && (Least(sPaint, mcLegs) < .6 * Least(sPaint, mcTops)))
			{
				mcParts.Set(s, CP_Legs);
			}
		}
	}
	bBareLegs = false;
	for (const SPaint& s : mcLegs)
	{
		bBareLegs = bBareLegs || HasPaint(mcSkins, s);
	}
	if (bBareLegs)
	{
		return;
	}
	for (SPixelOf<uint8>& s : mcParts)
	{
		sPaint = *mcPixels.Get(s.At());
		if ((s.t == CP_Legs) && (s.y < myLow + 4) && IsHand(sPaint) && (Least(sPaint, mcSkins) < .6 * Least(sPaint, mcLegs)))
		{
			s.t = CP_Top;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLowest(const CPointSet& cPoints)
{
	int32	y;

	y = -0x7fffffff;
	for (const SPoint& s : cPoints)
	{
		y = Greater(y, s.y);
	}
	return y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FixScraps(void)
{
	CListOf<CPointSet>	cPieces;
	size				ui;

	cPieces = SortedPieces(ToSet(GetPart(CP_Legs)));
	for (ui = 0; ui + 1 < cPieces.Num(); ui++)
	{
		if ((cPieces[ui].Num() < 14) && (GetLowest(cPieces[ui]) < myLow + 3))
		{
			for (const SPoint& s : cPieces[ui])
			{
				mcParts.Set(s, CP_Top);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Skin is where the model has it, and is a skin's colour.
//
//////////////////////////////////////////////////////////////////////////
bool CPartCutter::IsSkin(const SPoint& sAt, const SPaint& sPaint, ECutPart ePart) const
{
	const SNearPaint*	psNear;
	int32				iBest;
	int32				i;
	bool				bBest;
	bool				bSkin;

	iBest = 0x7fffffff;
	bBest = false;
	for (const SNearSpot& s : gcNear)
	{
		if (s.iFar > 10)
		{
			break;
		}
		psNear = msModel.ac[ePart].Get(sAt + s.sOff);
		if (psNear != NULL)
		{
			i = Far(psNear->sPaint, sPaint) + s.iFar * 10;
			if (i <= iBest)
			{
				bSkin = HasPaint(mcSkins, psNear->sPaint);
				bBest = (i < iBest) ? bSkin : (bBest && bSkin);
				iBest = i;
			}
		}
	}
	if (bBest && (sPaint.r > sPaint.g + 12) && (sPaint.g >= sPaint.b - 4))
	{
		return true;
	}
	i = mcCloth.IsEmpty() ? MOST_FAR : Least(sPaint, mcCloth);
	return (ePart == CP_Top) && (sPaint.r > sPaint.g + 20) && (sPaint.g >= sPaint.b - 4) && (Least(sPaint, mcSkins) < .6 * i);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FillParts(void)
{
	const SNearPaint*	psNear;
	SPaint				sPaint;
	int32				i;

	for (i = 0; i < CP_Max; i++)
	{
		mpsDest->as[i].cPixels = CNearPixels();
		mpsDest->as[i].cSkin = CPointSet();
	}
	for (const SPixelOf<uint8>& s : mcParts)
	{
		sPaint = *mcPixels.Get(s.At());
		psNear = GetNearest(msModel.ac[s.t], s.At(), ALL_NEAR);
		mpsDest->as[s.t].cPixels.Set(s.At(), {sPaint, (psNear == NULL) ? 0 : psNear->fNear});
		if (((s.t == CP_Top) || (s.t == CP_Legs)) && IsSkin(s.At(), sPaint, (ECutPart)s.t))
		{
			mpsDest->as[s.t].cSkin.Add(s.At());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::RemoveBits(void)
{
	static const ECutPart	aeParts[] = {CP_Top, CP_Legs, CP_Pack};
	CListOf<CPointSet>		cPieces;
	CNearPixels*			pcPart;
	SNearPaint				sNear;
	ECutPart				eBeside;
	size					ui;

	for (ECutPart ePart : aeParts)
	{
		pcPart = &mpsDest->as[ePart].cPixels;
		cPieces = SortedPieces(pcPart->GetPoints());
		for (ui = 0; ui + 1 < cPieces.Num(); ui++)
		{
			if (cPieces[ui].Num() >= LEAST_BIT)
			{
				continue;
			}
			for (const SPoint& s : cPieces[ui])
			{
				eBeside = FindBeside(mcParts, s, ePart);
				sNear = *pcPart->Get(s);
				pcPart->Remove(s);
				if (eBeside != CP_None)
				{
					mpsDest->as[eBeside].cPixels.Set(s, sNear);
					mcParts.Set(s, (uint8)eBeside);
				}
				else
				{
					mcParts.Remove(s);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Once some of it's known.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FindRestOfHands(void)
{
	SCutPart*	psTop;
	int32		iBeside;
	int32		iRound;
	int32		i;

	psTop = &mpsDest->as[CP_Top];
	for (iRound = 0; iRound < 2; iRound++)
	{
		for (const SPixelOf<SNearPaint>& s : psTop->cPixels)
		{
			if (psTop->cSkin.Has(s.At()) || (s.t.sPaint.r <= s.t.sPaint.g + 16) || (s.t.sPaint.g < s.t.sPaint.b - 4) || (Least(s.t.sPaint, mcSkins) >= .9 * Least(s.t.sPaint, mcCloth)))
			{
				continue;
			}
			iBeside = 0;
			for (i = 0; i < 9; i++)
			{
				iBeside += psTop->cSkin.Has(s.x + i / 3 - 1, s.y + i % 3 - 1);
			}
			if (iBeside > 1)
			{
				psTop->cSkin.Add(s.At());
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's behind the face isn't brighter than it.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::DarkenByHead(void)
{
	bool	bBright;

	for (SPixelOf<SNearPaint>& s : mpsDest->as[CP_Top].cPixels)
	{
		//An arm that's held up in front isn't behind it.
		bBright = (MostOf(s.t.sPaint) > 95) && (!mbAtWork || mbBack || (s.x <= msHead.x + 5));
		if (mbBack ? ((s.x > msHead.x + 2) && (s.y < msHead.y + 5) && bBright && (Spread(s.t.sPaint) < 60)) : ((s.y < msHead.y + 4) && bBright))
		{
			s.t.sPaint = Darken(s.t.sPaint, .58);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::PutFaceOn(void)
{
	CPixels			cFace;
	const SPaint*	psWas;
	const SPaint*	psNow;

	cFace = MakeNewFace(mePerson, mcOwnHead);
	for (SPixelOf<SNearPaint>& s : mpsDest->as[CP_Head].cPixels)
	{
		psWas = mcOwnHead.Get(s.At() - msHead);
		if (psWas != NULL)
		{
			psNow = cFace.Get(s.At() - msHead);
			s.t.sPaint = IsSame(*psWas, *psNow) ? s.t.sPaint : *psNow;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody was painted with a light under a hood, and with a head that has none on, it'd be seen: it's the cloth nearest to it.
//
//////////////////////////////////////////////////////////////////////////
SPaint CPartCutter::GetHidden(const CNearPixels& cSeen, ECutPart ePart, const SPixelOf<SNearPaint>& s, ECutPart eOver) const
{
	SPaint	sPaint;
	int32	iBest;
	int32	iFar;

	sPaint = s.t.sPaint;
	if ((mfTurn != 0) && (ePart == CP_Top) && (eOver == CP_Head) && IsLit(sPaint) && !HasPaint(mcSkins, sPaint))
	{
		iBest = INT_MAX;
		for (const SPixelOf<SNearPaint>& sSeen : cSeen)
		{
			iFar = (sSeen.x - s.x) * (sSeen.x - s.x) + (sSeen.y - s.y) * (sSeen.y - s.y);
			if ((iFar < iBest) && (SumOf(sSeen.t.sPaint) > HIDDEN_CLOTH))
			{
				iBest = iFar;
				sPaint = sSeen.t.sPaint;
			}
		}
	}
	return NearestOf(mePerson, sPaint, mcPalette);
}


//////////////////////////////////////////////////////////////////////////
//
// What's hidden here is always behind what was painted.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::FillHidden(void)
{
	const uint8*	puiPart;
	CNearPixels		cSeen;
	float64			fNear;
	int32			i;

	for (i = 0; i < CP_Max; i++)
	{
		cSeen = mpsDest->as[i].cPixels;
		for (const SPixelOf<SNearPaint>& s : msModel.ac[i])
		{
			puiPart = mcParts.Get(s.At());
			if ((puiPart != NULL) && (*puiPart != i))
			{
				fNear = mpsDest->as[*puiPart].cPixels.Get(s.At())->fNear - .05;
				mpsDest->as[i].cPixels.Set(s.At(), {GetHidden(cSeen, (ECutPart)i, s, (ECutPart)*puiPart), PyLesser(s.t.fNear, fNear)});
				if (HasPaint(mcSkins, s.t.sPaint))
				{
					mpsDest->as[i].cSkin.Add(s.At());
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A hand may have been painted a few pixels from the model's, and no further: what's skin elsewhere is brown cloth.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::KeepSkin(void)
{
	CPointSet	acBare[CP_Max];
	CPointSet	cSkin;
	SCutPart*	psPart;
	int32		i;

	for (i = CP_Legs; i <= CP_Top; i++)
	{
		for (const SPixelOf<SNearPaint>& s : msModel.ac[i])
		{
			if (HasPaint(mcSkins, s.t.sPaint))
			{
				acBare[i].Add(s.At());
			}
		}
	}
	for (i = 0; i < CP_Max; i++)
	{
		psPart = &mpsDest->as[i];
		cSkin = CPointSet();
		for (const SPoint& s : psPart->cSkin)
		{
			//Rust on the workwoman's clothes is as brown as the hands are: only what's by the model's own skin is skin.
			if ((mePerson == PN_Workwoman) && ((i == CP_Legs) || ((i == CP_Top) && !IsNear(acBare[CP_Top], s, 5))))
			{
				continue;
			}
			if (IsNear(acBare[i], s, (miReach > NEAR_REACH) ? 13 : 5) && psPart->cPixels.Has(s) && !IsShirt(mePerson, psPart->cPixels.Get(s)->sPaint))
			{
				cSkin.Add(s);
			}
		}
		psPart->cSkin = cSkin;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A dress's skirt stays with the legs, so that they walk whatever pose the arms are in.
//
//////////////////////////////////////////////////////////////////////////
void CPartCutter::Cut(SCutPerson* psDest, const CPixels& cPixels, const SPersonModel& sModel, const SPoint& sHead, const SPoint& sMoved, int32 iReach)
{
	mpsDest = psDest;
	msHead = sHead;
	miReach = iReach;
	StartCut(cPixels, sModel, sMoved);
	FindParts();
	SpreadParts();
	FixPack();
	SmoothParts();
	FixHair();
	FixHem();
	FixWaist();
	FixScraps();
	FillParts();
	RemoveBits();
	FindRestOfHands();
	DarkenByHead();
	if (!mbBack && (mfTurn == 0))
	{
		PutFaceOn();
	}
	FillHidden();
	KeepSkin();
	psDest->sMoved = {0, 0};
	psDest->sHead = sHead;
}

