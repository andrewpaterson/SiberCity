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
#include "SiberCityLib/CityNumbers.h"
#include "PeopleSheets.h"
#include "PersonSteps.h"


#define SAME_HEAD		90			//How different what's painted of the head can be from the finished one, and still be it.
#define HAND_AT_HEAD	150			//And what's drawn over it, from a hand that's in front.
#define ODD_HEAD		110			//How different a head is that's worth a look.
#define ODD_SMALL		.8			//And how big someone is, to how big they were in the first picture.
#define ODD_BIG			1.2


static const SPaint	gsHand = {150, 88, 54};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFigurePose GetGaitPose(EGait eGait)
{
	return (eGait == GT_Run) ? FP_Running : FP_Walking;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AppendNote(char* szNote, const char* szText)
{
	size	uiLength;

	uiLength = strlen(szNote);
	snprintf(&szNote[uiLength], STEPS_NOTE - uiLength, "%s%s", (uiLength == 0) ? "" : ", ", szText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAnimatedSteps::IsPose(EPaintedPerson ePerson, EGait eGait, bool bBack) const
{
	return (mePerson == ePerson) && (meGait == eGait) && (mbBack == bBack);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::GetName(char* szDest) const
{
	snprintf(szDest, PAINTING_NAME, "walks/%s %s %s", gasPaintedPeople[mePerson].szName, gasPosePairs[GetGaitPose(meGait)].szName, GetSideName(mbBack));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAnimatedSteps::Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, EGait eGait, bool bBack)
{
	CPixels			cHead;
	const CPixels*	pcFirst;
	const SPaint*	psFirst;
	SPoint			sAt;
	char			szName[PAINTING_NAME];

	mpcPaintings = pcPaintings;
	mePerson = ePerson;
	meGait = eGait;
	mbBack = bBack;
	GetName(szName);
	pcFirst = pcPaintings->Find(szName);
	if (pcFirst == NULL)
	{
		return false;
	}
	for (const SPaintedPlace& sPlace : pcPaintings->mcAnimations)
	{
		if ((sPlace.ePerson == ePerson) && (sPlace.ePose == GetGaitPose(eGait)) && (sPlace.bBack == bBack))
		{
			msMoved = {sPlace.iLeft, sPlace.iUp};
		}
	}
	mcPalette = GetPalette(pcPaintings, ePerson);
	mcFirst = *pcFirst;
	msJoint = GetHeadJoint(ePerson, GetGaitPose(eGait), 0, bBack);
	cHead = GetHead(pcPaintings, ePerson, bBack);
	miHeadTop = cHead.GetTop();
	for (const SPixelOf<SPaint>& s : cHead)
	{
		sAt = s.At() + msJoint - msMoved;
		psFirst = mcFirst.Get(sAt);
		if ((psFirst != NULL) && (Far(*psFirst, s.t) < SAME_HEAD))
		{
			mcHead.Set(sAt, *psFirst);
		}
	}
	mxLeft = mcHead.GetLeft();
	mxRight = mcHead.GetRight();
	myTop = mcHead.GetTop();
	myLow = mcHead.GetLow();
	myMiddle = myTop + (myLow - myTop) * 6 / 10;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAnimatedSteps::IsHead(const SPoint& sAt) const
{
	return mcHead.Has(sAt - msOff);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::FindHead(const CPixels& cPixels)
{
	int32	iCost;
	int32	x;
	int32	y;

	miCost = 0x7fffffff;
	for (x = -6; x <= 6; x++)
	{
		for (y = -11; y <= 7; y++)
		{
			iCost = 0;
			for (const SPixelOf<SPaint>& s : mcHead)
			{
				iCost += Far(cPixels.Get(s.x + x, s.y + y), &s.t);
			}
			if (iCost < miCost)
			{
				miCost = iCost;
				msOff = {x, y};
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A fist or a pack that's gone up beside the head isn't any of it.
//
//////////////////////////////////////////////////////////////////////////
bool CAnimatedSteps::IsGrowth(const CPixels& cPixels, const CPointSet& cPiece) const
{
	const SPaint*	psPaint;
	int32			iOther;
	int32			iOver;
	int32			iLeast;
	int32			iSize;
	int32			yTop;

	iOther = 0;
	iOver = 0;
	yTop = 0x7fffffff;
	iSize = (int32)cPiece.Num();
	for (const SPoint& s : cPiece)
	{
		psPaint = cPixels.Get(s);
		if (MostOf(*psPaint) > 60)
		{
			iLeast = MOST_FAR;
			for (const SPixelOf<SPaint>& sHair : mcHead)
			{
				iLeast = (sHair.y <= myMiddle) ? Lesser(iLeast, Far(*psPaint, sHair.t)) : iLeast;
			}
			iOther += iLeast > 45;
		}
		iOver += (mxLeft <= s.x - msOff.x) && (s.x - msOff.x <= mxRight);
		yTop = Lesser(yTop, s.y);
	}
	return ((iSize < 14) && (iOver > 0)) || (iOver * 10 >= iSize * 7) || ((iOther * 4 < iSize) && (yTop < myTop + msOff.y));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::RemoveGrown(CPixels* pcPixels) const
{
	CPointSet	cNew;
	SPoint		sAt;
	int32		i;
	bool		bNear;

	for (const SPixelOf<SPaint>& s : *pcPixels)
	{
		sAt = s.At() - msOff;
		if ((sAt.y <= myMiddle) && !mcFirst.Has(sAt))
		{
			bNear = false;
			for (i = 0; (i < 63) && !bNear; i++)
			{
				bNear = mcHead.Has(sAt.x - 3 + i % 7, sAt.y - 1 + i / 7);
			}
			if (bNear)
			{
				cNew.Add(s.At());
			}
		}
	}
	for (const CPointSet& cPiece : Pieces(cNew))
	{
		if (IsGrowth(*pcPixels, cPiece))
		{
			for (const SPoint& s : cPiece)
			{
				pcPixels->Remove(s);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::PutHeadOn(CPixels* pcPixels) const
{
	const SPaint*	psPaint;
	bool			bWhole;

	bWhole = IsPose(PN_Boilerwoman, GT_Run, false) || IsPose(PN_Suitman, GT_Walk, false);
	for (const SPixelOf<SPaint>& s : mcHead)
	{
		psPaint = pcPixels->Get(s.At() + msOff);
		if ((s.y <= myMiddle) || (psPaint == NULL) || (Far(*psPaint, s.t) < HAND_AT_HEAD) || bWhole)
		{
			pcPixels->Set(s.At() + msOff, s.t);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A lamp that was painted on his forehead, and where his head's risen too far, a row or two less of his thighs.
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::LowerSuitman(CPixels* pcPixels)
{
	CPixels	cLowered;
	int32	iUp;
	int32	yCut;

	pcPixels->RemoveIf([this](const SPixelOf<SPaint>& s)
	{
		return (!IsHead(s.At()) && (s.y <= myMiddle + msOff.y) && (s.x >= mxLeft + msOff.x) && !mcFirst.Has(s.At()) && (s.t.r > 70)) || (s.y < myTop + msOff.y);
	});
	iUp = Greater(0, -3 - msOff.y);
	yCut = pcPixels->GetLow() - 22;
	if (iUp == 0)
	{
		return;
	}
	for (const SPixelOf<SPaint>& s : *pcPixels)
	{
		if ((s.y < yCut) || (s.y >= yCut + iUp))
		{
			cLowered.Set(s.x, (s.y < yCut) ? s.y + iUp : s.y, s.t);
		}
	}
	*pcPixels = cLowered;
	msOff.y += iUp;
}


//////////////////////////////////////////////////////////////////////////
//
// That flies off or up behind the head, a fin that grew behind a helmet, and a lamp that grew.
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::RemoveHair(CPixels* pcPixels) const
{
	int32	xLeft;
	int32	xRight;
	int32	yLow;

	xLeft = mxLeft + msOff.x;
	xRight = mxRight + msOff.x;
	yLow = myLow + msOff.y;
	if (mePerson == PN_Homewoman2)
	{
		pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s) { return (LeastOf(s.t) > 95) && !IsHead(s.At()); });
		if (!mbBack)
		{
			pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s) { return (s.x < xLeft) && (s.y < yLow - 2); });
		}
	}
	if (IsPose(PN_Guardwoman, GT_Run, false))
	{
		pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s) { return (s.x < xLeft) && (s.y < yLow - 1); });
	}
	if (IsClose(mePerson) && gasPaintedPeople[mePerson].GetBuild()->bWoman && !gasPaintedPeople[mePerson].Is(PG_Bather))
	{
		pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s) { return (s.y < yLow - 1) && !IsHead(s.At()) && (s.x < xRight); });
	}
	if ((mePerson == PN_Suitwoman) || (mePerson == PN_Suitwoman2))
	{
		pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s) { return (s.y < yLow + 2) && (s.x < xLeft - 1) && !IsHead(s.At()); });
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::DarkenFists(CPixels* pcPixels) const
{
	int32	yTo;

	yTo = mcFirst.GetLow() - 22;
	for (SPixelOf<SPaint>& s : *pcPixels)
	{
		if (!IsHead(s.At()) && (LeastOf(s.t) >= 185) && (s.y < yTo))
		{
			s.t = gsHand;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::RemoveThreads(CPixels* pcPixels) const
{
	int32	yTo;
	int32	i;

	yTo = myLow + msOff.y + 4;
	for (i = 0; i < 3; i++)
	{
		pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s)
		{
			const SPaint*	psBeside;
			int32			iBright;
			int32			j;

			iBright = 0;
			for (j = 0; j < 9; j++)
			{
				psBeside = pcPixels->Get(s.x - 1 + j % 3, s.y - 1 + j / 3);
				iBright += (psBeside != NULL) && (MostOf(*psBeside) >= 60);
			}
			return (s.y < yTo) && (MostOf(s.t) < 60) && (iBright < 2);
		});
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bit of strap, or of the hair, that stood up behind the head, and a strip of a coat's edge that flew up over its hood.
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::RemoveWisps(CPixels* pcPixels) const
{
	int32	yLow;

	yLow = myLow + msOff.y;
	if ((IsPose(PN_Scavenger, GT_Run, false) || IsPose(PN_Coatman, GT_Run, false)) && ((miStep == 5) || (miStep == 6)))
	{
		pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s) { return (s.x < mxLeft + msOff.x) && (s.y < yLow - 1); });
	}
	if (IsPose(PN_Coatwoman, GT_Run, false))
	{
		pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s) { return (s.y < yLow - 3) && !IsHead(s.At()) && (s.x < mxRight + msOff.x + 2); });
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CAnimatedSteps::LevelHead(const CPixels& cPixels) const
{
	CPixels			cLevel;
	CListOf<int32>	cRows;
	int32			iUp;
	int32			iRows;
	int32			iBelow;
	int32			yFrom;
	int32			i;
	bool			bRow;

	iUp = GetHeadJoint(mePerson, GetGaitPose(meGait), miStep - 1, mbBack).y - (msJoint.y + msOff.y);
	if (iUp == 0)
	{
		return cPixels;
	}
	iRows = abs(iUp);
	yFrom = FIGURE_FEET_Y + GetHipsPlace(mePerson, GetGaitPose(meGait), miStep - 1, mbBack).y - iUp + 2;
	for (i = 0; i < iRows; i++)
	{
		cRows.Add(yFrom + (2 * i + 1) * 10 / (2 * iRows));
	}
	for (const SPixelOf<SPaint>& s : cPixels)
	{
		iBelow = 0;
		bRow = cRows.Has(s.y);
		for (int32 y : cRows)
		{
			iBelow += y > s.y;
		}
		if (iUp < 0)
		{
			cLevel.Set(s.x, s.y - iBelow, s.t);
			if (bRow)
			{
				cLevel.Set(s.x, s.y - iBelow - 1, s.t);
			}
		}
		else if (!bRow)
		{
			//What's above comes down by the rows that go below it.
			cLevel.Set(s.x, s.y + iBelow, s.t);
		}
	}
	return cLevel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::AddNote(char* szNote, const CPixels& cPixels) const
{
	char	szText[STEPS_NOTE];
	float64	fHead;
	float64	fSize;

	fHead = (float64)miCost / mcHead.Num();
	fSize = (float64)cPixels.Num() / mcFirst.Num();
	if ((fHead > ODD_HEAD) || (fSize <= ODD_SMALL) || (fSize >= ODD_BIG))
	{
		snprintf(szText, STEPS_NOTE, "%d (head %d, size %.2f)", (int)miStep, (int)fHead, fSize);
		AppendNote(szNote, szText);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CAnimatedSteps::CleanStep(const CPixels& cPainted)
{
	CPixels	cPixels;

	cPixels = cPainted;
	::Clean(&cPixels);
	FindHead(cPixels);
	RemoveGrown(&cPixels);
	PutHeadOn(&cPixels);
	if (IsPose(PN_Suitman, GT_Walk, false))
	{
		LowerSuitman(&cPixels);
	}
	RemoveHair(&cPixels);
	if (mePerson == PN_Meshwoman)
	{
		DarkenFists(&cPixels);
	}
	::Clean(&cPixels);
	PaintNearest(&cPixels, mePerson, mcPalette);
	DimBoots(&cPixels, mePerson);
	if ((mePerson == PN_Homewoman2) && !mbBack)
	{
		RemoveThreads(&cPixels);
	}
	return cPixels;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnimatedSteps::Clean(SPersonSteps* psDest)
{
	CPixels	cPixels;
	char	szName[PAINTING_NAME];

	psDest->szNote[0] = 0;
	for (miStep = 1; miStep <= FIGURE_STEPS; miStep++)
	{
		GetName(szName);
		snprintf(&szName[strlen(szName)], PAINTING_NAME - strlen(szName), " frame%d", (int)miStep);
		cPixels = CleanStep(mpcPaintings->Get(szName));
		AddNote(psDest->szNote, cPixels);
		//Bits that are left in the air.
		KeepBiggest(&cPixels);
		RemoveWisps(&cPixels);
		cPixels = MendPerson(mePerson, mbBack, cPixels.Move(msMoved.x, msMoved.y), msJoint + msOff, miHeadTop);
		psDest->ac[miStep - 1] = LevelHead(cPixels).InRows(PAINTED_WIDE, PAINTED_HIGH);
	}
}

