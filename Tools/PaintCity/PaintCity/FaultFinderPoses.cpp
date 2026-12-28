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
#include "PeopleSheets.h"
#include "PythonMath.h"


#define FLOATS_BRIGHT	50			//Something brighter than this that's off the figure is seen.
#define SMALL_PIECE		20


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 NumFaultPoses(void)
{
	return FP_Max - 3;
}


//////////////////////////////////////////////////////////////////////////
//
// All but walking, running and lying.
//
//////////////////////////////////////////////////////////////////////////
EFigurePose GetFaultPose(int32 iPose)
{
	if (iPose >= FP_Walking)
	{
		iPose++;
	}
	if (iPose >= FP_Running)
	{
		iPose++;
	}
	return (EFigurePose)iPose;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseFaults::AddPose(EFaultCheck eCheck, float64 fSize, ECutPart ePart, const char* szLimb, int32 iPose, const char* szNote, const CPoints& cPoints)
{
	CFaultMarks	cMarks;
	char		szWhole[FAULT_NOTE];

	for (const SPoint& s : cPoints)
	{
		cMarks.Add({iPose + 1, ePart, s});
	}
	snprintf(szWhole, FAULT_NOTE, "%s: %s", gasPosePairs[GetFaultPose(iPose)].szName, szNote);
	Add(eCheck, fSize, ePart, szLimb, 2u << iPose, szWhole, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever walks or runs with something in their hands has the legs of a walk or a run.
//
//////////////////////////////////////////////////////////////////////////
void CPoseFaults::Find(bool bFarFist)
{
	uint32	uiSkipped;
	int32	i;

	mpcFaults = &mpsDest->cPoses;
	meAct = FA_Poses;
	uiSkipped = 0;
	for (i = 0; i < NumFaultPoses(); i++)
	{
		mcLooks.Add(SBesideFigure());
		PutBeside(&mcLooks[i], mpsGame, mePerson, GetFaultPose(i), 0, mbBack, bFarFist);
		uiSkipped |= IsOnFoot(GetFaultPose(i)) ? 1u << i : 0;
	}
	FindInPart(CP_Top, 0);
	FindInPart(CP_Legs, uiSkipped);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseFaults::FindInPart(ECutPart ePart, uint32 uiSkipped)
{
	SLimbLooks*	psLimb;
	int32		i;

	for (ELimb eLimb : FindLimbs(ePart, uiSkipped))
	{
		psLimb = new SLimbLooks;
		LookAt(psLimb, ePart, eLimb);
		CheckLimb(psLimb, uiSkipped);
		delete psLimb;
	}
	for (i = 0; i < NumFaultPoses(); i++)
	{
		if ((uiSkipped & (1u << i)) == 0)
		{
			CheckBits(ePart, i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseFaults::CheckLimb(const SLimbLooks* psLimb, uint32 uiSkipped)
{
	SKindSizes	asGame[MOST_LOOKS];
	SKindSizes	asFigure[MOST_LOOKS];
	SKindSizes	asOff[MOST_LOOKS];
	SKindSizes	asFigureOff[MOST_LOOKS];
	int32		aiPoses[MOST_LOOKS];
	CPoints		cMissing;
	char		szNote[FAULT_NOTE];
	float64		fSkin;
	float64		fSize;
	int32		iPoses;
	int32		i;

	iPoses = 0;
	for (i = 0; i < NumFaultPoses(); i++)
	{
		if ((uiSkipped & (1u << i)) != 0)
		{
			continue;
		}
		asGame[iPoses] = psLimb->asGame[i];
		asFigure[iPoses] = psLimb->asFigure[i];
		aiPoses[iPoses] = i;
		iPoses++;
		cMissing = FindMissing(psLimb, i);
		snprintf(szNote, FAULT_NOTE, "%d of the figure's %d", (int)cMissing.Num(), (int)psLimb->acFigure[i].Num());
		AddPose(FC_Missing, (float64)cMissing.Num(), psLimb->ePart, GetLimbName(psLimb->eLimb), i, szNote, cMissing);
	}
	FindShares(asOff, asGame, iPoses);
	FindShares(asFigureOff, asFigure, iPoses);
	fSize = GetUsualSize(asGame, iPoses);
	fSkin = GetUsualSkin(psLimb, uiSkipped);
	for (i = 0; i < iPoses; i++)
	{
		CheckColours(psLimb, aiPoses[i], asOff[i], asFigureOff[i], fSize);
		if ((fSkin > .2) && (psLimb->eLimb != LB_Skirt))
		{
			CheckSkin(psLimb, aiPoses[i], fSkin, fSize);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseFaults::CheckColours(const SLimbLooks* psLimb, int32 iPose, const SKindSizes& sOff, const SKindSizes& sFigureOff, float64 fSize)
{
	const SGamePaint*	psPaint;
	CPoints				cMarks;
	char				szNote[FAULT_NOTE];
	float64				fMost;
	float64				f;
	int32				iMost;
	int32				iKind;

	fMost = 0;
	iMost = PK_Max;
	for (iKind = 0; iKind < PK_Max; iKind++)
	{
		f = GetEyeCatch(iKind) * (fabs(sOff.Get(iKind)) - .8 * fabs(sFigureOff.Get(iKind)));
		if (sOff.Has(iKind) && ((iMost == PK_Max) || (f > fMost)))
		{
			fMost = f;
			iMost = iKind;
		}
	}
	if (iMost == PK_Max)
	{
		return;
	}
	for (const SPoint& s : psLimb->acGame[iPose])
	{
		psPaint = mcLooks[iPose].acGame[psLimb->ePart].Get(s);
		if ((sOff.Get(iMost) > 0) && (GetKind(psPaint->sPaint, psPaint->uiWhose) == iMost))
		{
			cMarks.Add(s);
		}
	}
	f = psLimb->asGame[iPose].Get(iMost);
	snprintf(szNote, FAULT_NOTE, "%s is %d of it, usually %d", GetKindName(iMost), (int)f, (int)(f - sOff.Get(iMost)));
	AddPose(FC_Changes, fMost / pow(PyGreater(fSize, psLimb->asGame[iPose].GetAll()), .5), psLimb->ePart, GetLimbName(psLimb->eLimb), iPose, szNote, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPoseFaults::CheckSkin(const SLimbLooks* psLimb, int32 iPose, float64 fUsual, float64 fSize)
{
	CPoints	cMarks;
	char	szNote[FAULT_NOTE];
	float64	fGame;
	float64	fFigure;

	for (const SPoint& s : psLimb->acGame[iPose])
	{
		if (mcLooks[iPose].acGame[psLimb->ePart].Get(s)->uiWhose == PW_Skin)
		{
			cMarks.Add(s);
		}
	}
	fGame = psLimb->asGame[iPose].Get(PK_Skin);
	fFigure = psLimb->asFigure[iPose].Get(PK_Skin);
	snprintf(szNote, FAULT_NOTE, "skin %d, the figure's %d", (int)fGame, (int)fFigure);
	AddPose(FC_Skin, fabs(fGame - fUsual * fFigure) / pow(fSize, .5) * 3, psLimb->ePart, GetLimbName(psLimb->eLimb), iPose, szNote, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
// Skin where the figure has none, and in a top what's by itself or off the figure altogether.
//
//////////////////////////////////////////////////////////////////////////
void CPoseFaults::CheckBits(ECutPart ePart, int32 iPose)
{
	const SBesideFigure*	psLook;
	CPointSet				cStrays;
	CPoints					cPoints;
	char					szNote[FAULT_NOTE];
	bool					bNear;

	cPoints = FindMarked(ePart, iPose);
	snprintf(szNote, FAULT_NOTE, "%d pixels", (int)cPoints.Num());
	AddPose(FC_Marked, (float64)cPoints.Num(), ePart, "", iPose, szNote, cPoints);
	if (ePart != CP_Top)
	{
		return;
	}
	psLook = &mcLooks[iPose];
	for (const CPoints& cBit : FindBits(psLook->acGame[ePart].GetPoints()))
	{
		for (const SPoint& s : cBit)
		{
			if (cBit.Num() < SMALL_PIECE)
			{
				cStrays.Add(s);
			}
		}
	}
	for (const SPixelOf<SGamePaint>& s : psLook->acGame[ePart])
	{
		bNear = false;
		for (const CFigurePaints& cFigure : psLook->acFigure)
		{
			bNear = bNear || (GetNearest(cFigure, s.At(), NEAR_LIMB) != NULL);
		}
		if (!bNear && (MostOf(s.t.sPaint) > FLOATS_BRIGHT))
		{
			cStrays.Add(s.At());
		}
	}
	cPoints.Empty();
	for (const SPoint& s : cStrays)
	{
		cPoints.Add(s);
	}
	snprintf(szNote, FAULT_NOTE, "%d pixels", (int)cPoints.Num());
	AddPose(FC_Strays, (float64)cPoints.Num(), ePart, "", iPose, szNote, cPoints);
}

