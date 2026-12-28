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
#include <math.h>
#include "FaultFinder.h"
#include "PaintedFigure.h"


#define MISSING_REACH	2			//How far off something of theirs may be, squared, before it's missing.
#define SKIN_REACH		5			//And how far from the figure's skin theirs may be.
#define SMALL_BIT		4			//Fewer pixels of skin by themselves than this aren't a hand.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 FindMost(const float64* af, int32 iNum)
{
	int32	iMost;
	int32	i;

	iMost = 0;
	for (i = 1; i < iNum; i++)
	{
		if (af[i] > af[iMost])
		{
			iMost = i;
		}
	}
	return iMost;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 FindWorst(const float64* af, int32 iNum, float64 fShare)
{
	uint32	uiWorst;
	float64	fLeast;
	int32	i;

	uiWorst = 0;
	fLeast = fShare * af[FindMost(af, iNum)];
	for (i = 0; i < iNum; i++)
	{
		if (af[i] >= fLeast)
		{
			uiWorst |= 2u << i;
		}
	}
	return uiWorst;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ListNumbers(char* szDest, size uiRoom, const float64* af, int32 iNum)
{
	int32	iLength;
	int32	i;

	iLength = 0;
	for (i = 0; i < iNum; i++)
	{
		iLength += snprintf(&szDest[iLength], uiRoom - iLength, "%s%d", (i == 0) ? "[" : ", ", (int)af[i]);
	}
	snprintf(&szDest[iLength], uiRoom - iLength, "]");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonLooker::Init(SPersonFaults* psDest, const SGamePerson* psGame, EPaintedPerson ePerson, bool bBack)
{
	mpsDest = psDest;
	mpcFaults = NULL;
	mpsGame = psGame;
	mePerson = ePerson;
	mpsPerson = &gasPaintedPeople[ePerson];
	mbBack = bBack;
	mbNet = false;
	for (const char* sz : {mpsPerson->szHead, mpsPerson->szTop, mpsPerson->szMiddle, mpsPerson->szLegs})
	{
		mbNet = mbNet || (strstr(sz, "mesh") != NULL) || (strstr(sz, "net") != NULL);
	}
	mcBare = GetPaints(GetShades(ePerson, WS_Top, BT_Skin));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonLooker::Add(EFaultCheck eCheck, float64 fSize, ECutPart ePart, const char* szLimb, uint32 uiSteps, const char* szNote, const CFaultMarks& cMarks)
{
	SFault	sFault;

	if (fSize >= gasFaultChecks[eCheck].fLeast)
	{
		sFault = {eCheck, RoundTo(fSize, 1), 0, mePerson, mbBack, ePart, szLimb, meAct, uiSteps, PN_None, 0, "", cMarks};
		snprintf(sFault.szNote, FAULT_NOTE, "%s", szNote);
		mpcFaults->Add(sFault);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonLooker::IsSkin(const SFigurePaint& s) const
{
	return (s.uiTag == BT_Skin) || HasPaint(mcBare, s.sPaint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CListOf<ELimb> CPersonLooker::FindLimbs(ECutPart ePart, uint32 uiSkipped) const
{
	CListOf<ELimb>	cLimbs;
	uint32			uiFound;
	int32			iLimb;
	size			ui;

	uiFound = 0;
	for (ui = 0; ui < mcLooks.Num(); ui++)
	{
		if ((uiSkipped & (1u << ui)) == 0)
		{
			for (const SPixelOf<SFigurePaint>& s : mcLooks[ui].acFigure[ePart])
			{
				uiFound |= LIMB_BIT(s.t.uiLimb);
			}
		}
	}
	for (iLimb = 0; iLimb < LB_Max; iLimb++)
	{
		if ((uiFound & LIMB_BIT(iLimb)) != 0)
		{
			cLimbs.Add((ELimb)iLimb);
		}
	}
	return cLimbs;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonLooker::LookAt(SLimbLooks* psDest, ECutPart ePart, ELimb eLimb) const
{
	const SBesideFigure*	psLook;
	int32					i;

	psDest->ePart = ePart;
	psDest->eLimb = eLimb;
	psDest->bWhole = (ePart == CP_Legs) && !mpsPerson->IsOnePiece();
	psDest->iLooks = (int32)mcLooks.Num();
	for (i = 0; i < psDest->iLooks; i++)
	{
		psLook = &mcLooks[i];
		for (const SPixelOf<SGamePaint>& s : psLook->acGame[ePart])
		{
			if ((psDest->bWhole || psLook->IsInFront(ePart, s.At())) && (psLook->acLimbs[ePart].Get(s.At())->uiLimb == eLimb))
			{
				psDest->acGame[i].Add(s.At());
				psDest->asGame[i].Add(GetKind(s.t.sPaint, s.t.uiWhose), 1);
			}
		}
		for (const SPixelOf<SFigurePaint>& s : psLook->acFigure[ePart])
		{
			if ((s.t.uiLimb == eLimb) && (psDest->bWhole || psLook->IsFigureInFront(ePart, s.At())))
			{
				psDest->acFigure[i].Add(s.At());
				psDest->asFigure[i].Add(IsSkin(s.t) ? PK_Skin : GetKind(s.t.sPaint), 1);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPoints CPersonLooker::FindMissing(const SLimbLooks* psLimb, int32 iLook) const
{
	CPoints		cMissing;
	CPointSet	cFigure;
	bool		bInside;

	for (const SPoint& s : psLimb->acFigure[iLook])
	{
		cFigure.Add(s);
	}
	for (const SPoint& s : cFigure)
	{
		bInside = true;
		for (const SPoint& sBeside : gasRightFirst)
		{
			bInside = bInside && cFigure.Has(s + sBeside);
		}
		if (bInside && (GetNearest(mcLooks[iLook].acGame[psLimb->ePart], s, MISSING_REACH) == NULL))
		{
			cMissing.Add(s);
		}
	}
	return cMissing;
}


//////////////////////////////////////////////////////////////////////////
//
// Off the figure altogether, it's an arm that's held differently.
//
//////////////////////////////////////////////////////////////////////////
CPoints CPersonLooker::FindMarked(ECutPart ePart, int32 iLook) const
{
	const SBesideFigure*	psLook;
	const SFigurePaint*		psFigure;
	CFigurePaints			cBare;
	CPointSet				cSkin;
	CPointSet				cMarked;
	CPoints					cPoints;

	psLook = &mcLooks[iLook];
	for (const SPixelOf<SFigurePaint>& s : psLook->acFigure[ePart])
	{
		if (IsSkin(s.t) || (s.t.uiTag == BT_Net))
		{
			cBare.Set(s.At(), s.t);
		}
	}
	for (const SPixelOf<SGamePaint>& s : psLook->acGame[ePart])
	{
		if ((s.t.uiWhose == PW_Skin) && psLook->IsInFront(ePart, s.At()))
		{
			cSkin.Add(s.At());
		}
	}
	for (const CPoints& cBit : FindBits(cSkin))
	{
		if (!mbNet && (cBit.Num() < SMALL_BIT) && (cSkin.Num() > cBit.Num()))
		{
			for (const SPoint& s : cBit)
			{
				cMarked.Add(s);
			}
		}
	}
	for (const SPoint& s : cSkin)
	{
		psFigure = GetNearest(cBare, s, SKIN_REACH);
		if ((psFigure == NULL) && (psLook->acLimbs[ePart].Get(s)->iFar < SKIN_REACH))
		{
			cMarked.Add(s);
		}
	}
	for (const SPoint& s : cMarked)
	{
		cPoints.Add(s);
	}
	return cPoints;
}

