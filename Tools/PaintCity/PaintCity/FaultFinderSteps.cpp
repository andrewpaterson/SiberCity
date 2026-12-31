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
#include "HeadMender.h"
#include "PersonFace.h"
#include "PythonMath.h"
#include "SiberCityLib/CityNumbers.h"


#define ALWAYS_THERE	.8			//How much of what comes and goes on the figure too is let off.
#define MOST_ALIKE		95			//Colours further off than this aren't the same thing.
#define MOST_DARK		52
#define SHOWS			50			//Something brighter than this that floats by itself is seen.
#define LEAST_JUDGED	9			//Limbs with no more pixels than this aren't in sight.
#define BIG_BIT			20
#define SPLIT_DARK		34


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void ListWhatOf(char* szNote, const char* szFirst, const float64* af, const char* szThen, const float64* afFigure)
{
	char	szOurs[FAULT_NOTE];
	char	szFigure[FAULT_NOTE];

	ListNumbers(szOurs, FAULT_NOTE, af, FIGURE_STEPS);
	szFigure[0] = 0;
	if (afFigure != NULL)
	{
		ListNumbers(szFigure, FAULT_NOTE, afFigure, FIGURE_STEPS);
	}
	snprintf(szNote, FAULT_NOTE, "%s%s%s%s", szFirst, szOurs, szThen, szFigure);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MarkAll(CFaultMarks* pcMarks, int32 iStep, ECutPart ePart, const CPoints& cPoints)
{
	for (const SPoint& s : cPoints)
	{
		pcMarks->Add({iStep, ePart, s});
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void FindShares(SKindSizes* asDest, const SKindSizes* asKinds, int32 iLooks)
{
	CListOf<float64>	cShares;
	uint32				uiKinds;
	float64				fUsual;
	int32				iKind;
	int32				i;

	uiKinds = 0;
	for (i = 0; i < iLooks; i++)
	{
		uiKinds |= asKinds[i].uiKinds;
	}
	for (iKind = 0; iKind < PK_Max; iKind++)
	{
		cShares.Empty();
		for (i = 0; i < iLooks; i++)
		{
			if (asKinds[i].GetAll() > 5)
			{
				cShares.Add(asKinds[i].Get(iKind) / asKinds[i].GetAll());
			}
		}
		if (((uiKinds & (1 << iKind)) == 0) || cShares.IsEmpty())
		{
			continue;
		}
		fUsual = Median(cShares);
		for (i = 0; i < iLooks; i++)
		{
			if (asKinds[i].GetAll() > 5)
			{
				asDest[i].Add((EPixelKind)iKind, asKinds[i].Get(iKind) - fUsual * asKinds[i].GetAll());
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far each kind's share goes up and down over the steps, by how much it catches the eye.
//
//////////////////////////////////////////////////////////////////////////
static SKindSizes FindRanges(const SKindSizes* asShares)
{
	SKindSizes	sRanges;
	float64		fMost;
	float64		fLeast;
	uint32		uiKinds;
	int32		iKind;
	int32		i;

	for (iKind = 0; iKind < PK_Max; iKind++)
	{
		uiKinds = 0;
		fMost = asShares[0].Get(iKind);
		fLeast = fMost;
		for (i = 0; i < FIGURE_STEPS; i++)
		{
			uiKinds |= asShares[i].uiKinds;
			fMost = PyGreater(fMost, asShares[i].Get(iKind));
			fLeast = PyLesser(fLeast, asShares[i].Get(iKind));
		}
		if ((uiKinds & (1 << iKind)) != 0)
		{
			sRanges.Add((EPixelKind)iKind, GetEyeCatch(iKind) * (fMost - fLeast));
		}
	}
	return sRanges;
}


//////////////////////////////////////////////////////////////////////////
//
// PK_Max if there's nothing known.
//
//////////////////////////////////////////////////////////////////////////
static EPixelKind FindMostKind(const SKindSizes& sSizes)
{
	EPixelKind	eMost;
	int32		iKind;

	eMost = PK_Max;
	for (iKind = 0; iKind < PK_Max; iKind++)
	{
		if (sSizes.Has(iKind) && ((eMost == PK_Max) || (sSizes.Get(iKind) > sSizes.Get(eMost))))
		{
			eMost = (EPixelKind)iKind;
		}
	}
	return eMost;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::Find(bool bFarFist)
{
	mpcFaults = &mpsDest->cAlone;
	FindInGait(FA_Walking, bFarFist);
	FindInGait(FA_Running, bFarFist);
	CheckHead();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::FindInGait(EFaultAct eAct, bool bFarFist)
{
	SLimbLooks*	psLimb;
	SLimbKinds*	psKinds;
	int32		i;

	meAct = eAct;
	mcLooks.Empty();
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		mcLooks.Add(SBesideFigure());
		PutBeside(&mcLooks[i], mpsGame, mePerson, (eAct == FA_Walking) ? FP_Walking : FP_Running, i + 1, mbBack, bFarFist);
	}
	for (ECutPart ePart : {CP_Top, CP_Legs})
	{
		for (ELimb eLimb : FindLimbs(ePart, 0))
		{
			psLimb = new SLimbLooks;
			LookAt(psLimb, ePart, eLimb);
			CheckColours(psLimb);
			CheckSkin(psLimb);
			CheckMissing(psLimb);
			CheckGlints(psLimb);
			CheckLight(psLimb);
			CheckMoves(psLimb);
			CheckSplits(psLimb);
			psKinds = &mpsDest->aasLimbs[eAct][eLimb];
			psKinds->bThere = true;
			memcpy(psKinds->asGame, psLimb->asGame, sizeof(psKinds->asGame));
			memcpy(psKinds->asFigure, psLimb->asFigure, sizeof(psKinds->asFigure));
			delete psLimb;
		}
		CheckBits(ePart);
	}
	for (i = 0; (i < FIGURE_STEPS) && (eAct == FA_Walking); i++)
	{
		for (const SPixelOf<SGamePaint>& s : mcLooks[i].acGame[CP_Legs])
		{
			if (!mcLooks[i].IsInFront(CP_Legs, s.At()))
			{
				mpsDest->acHiddenLegs[i].Add(s.At());
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetUsualSize(const SKindSizes* asKinds, int32 iLooks)
{
	CListOf<float64>	cSizes;
	float64				fUsual;
	int32				i;

	for (i = 0; i < iLooks; i++)
	{
		cSizes.Add(asKinds[i].GetAll());
	}
	fUsual = Median(cSizes);
	return (fUsual == 0) ? 1 : fUsual;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckColours(const SLimbLooks* psLimb)
{
	SKindSizes	asShares[FIGURE_STEPS];
	SKindSizes	asFigure[FIGURE_STEPS];
	SKindSizes	sRanges;
	SKindSizes	sFigure;
	CFaultMarks	cMarks;
	EPixelKind	eKind;
	float64		afOff[FIGURE_STEPS];
	float64		afCounts[FIGURE_STEPS];
	float64		fMost;
	char		szNote[FAULT_NOTE];
	char		szFirst[FAULT_NOTE];
	uint32		uiSteps;
	int32		iKind;
	int32		i;

	FindShares(asShares, psLimb->asGame, FIGURE_STEPS);
	FindShares(asFigure, psLimb->asFigure, FIGURE_STEPS);
	sRanges = FindRanges(asShares);
	sFigure = FindRanges(asFigure);
	fMost = 0;
	for (iKind = 0; iKind < PK_Max; iKind++)
	{
		sRanges.af[iKind] -= ALWAYS_THERE * sFigure.Get(iKind);
		for (i = 0; i < FIGURE_STEPS; i++)
		{
			fMost = PyGreater(fMost, fabs(asShares[i].Get(iKind)));
		}
	}
	if (fMost <= 0)
	{
		return;
	}
	eKind = FindMostKind(sRanges);
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		afOff[i] = fabs(asShares[i].Get(eKind));
		afCounts[i] = psLimb->asGame[i].Get(eKind);
	}
	uiSteps = FindWorst(afOff, FIGURE_STEPS, .6);
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		for (const SPoint& s : psLimb->acGame[i])
		{
			const SGamePaint*	psPaint = mcLooks[i].acGame[psLimb->ePart].Get(s);

			if (((uiSteps & (2u << i)) != 0) && (asShares[i].Get(eKind) > 0) && (GetKind(psPaint->sPaint, psPaint->uiWhose) == eKind))
			{
				cMarks.Add({i + 1, psLimb->ePart, s});
			}
		}
	}
	snprintf(szFirst, FAULT_NOTE, "%s by step ", GetKindName(eKind));
	ListWhatOf(szNote, szFirst, afCounts, "", NULL);
	Add(FC_Changes, sRanges.Get(eKind) / pow(GetUsualSize(psLimb->asGame, FIGURE_STEPS), .5), psLimb->ePart, GetLimbName(psLimb->eLimb), uiSteps, szNote, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetUsualSkin(const SLimbLooks* psLimb, uint32 uiSkipped)
{
	CListOf<float64>	cShares;
	int32				i;

	for (i = 0; i < psLimb->iLooks; i++)
	{
		if (((uiSkipped & (1u << i)) == 0) && (psLimb->asFigure[i].Get(PK_Skin) > 3))
		{
			cShares.Add(psLimb->asGame[i].Get(PK_Skin) / psLimb->asFigure[i].Get(PK_Skin));
		}
	}
	return cShares.IsEmpty() ? 0 : Median(cShares);
}


//////////////////////////////////////////////////////////////////////////
//
// Only the worst step's is marked.
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckSkin(const SLimbLooks* psLimb)
{
	CFaultMarks	cMarks;
	float64		afGame[FIGURE_STEPS];
	float64		afFigure[FIGURE_STEPS];
	float64		afOff[FIGURE_STEPS];
	float64		fUsual;
	float64		fMost;
	float64		fLeast;
	char		szNote[FAULT_NOTE];
	int32		iWorst;
	int32		i;

	fUsual = GetUsualSkin(psLimb, 0);
	if ((fUsual <= .2) || (psLimb->eLimb == LB_Skirt))
	{
		return;
	}
	fMost = -1e30;
	fLeast = 1e30;
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		afGame[i] = psLimb->asGame[i].Get(PK_Skin);
		afFigure[i] = psLimb->asFigure[i].Get(PK_Skin);
		afOff[i] = afGame[i] - fUsual * afFigure[i];
		fMost = PyGreater(fMost, afOff[i]);
		fLeast = PyLesser(fLeast, afOff[i]);
		afOff[i] = fabs(afOff[i]);
	}
	iWorst = FindMost(afOff, FIGURE_STEPS);
	for (const SPoint& s : psLimb->acGame[iWorst])
	{
		if (mcLooks[iWorst].acGame[psLimb->ePart].Get(s)->uiWhose == PW_Skin)
		{
			cMarks.Add({iWorst + 1, psLimb->ePart, s});
		}
	}
	ListWhatOf(szNote, "skin by step ", afGame, ", the figure's ", afFigure);
	Add(FC_Skin, (fMost - fLeast) / pow(GetUsualSize(psLimb->asGame, FIGURE_STEPS), .5) * 3, psLimb->ePart, GetLimbName(psLimb->eLimb), FindWorst(afOff, FIGURE_STEPS, .6), szNote, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckMissing(const SLimbLooks* psLimb)
{
	CPoints		cMissing;
	CFaultMarks	cMarks;
	float64		af[FIGURE_STEPS];
	char		szNote[FAULT_NOTE];
	int32		i;

	for (i = 0; i < FIGURE_STEPS; i++)
	{
		cMissing = FindMissing(psLimb, i);
		af[i] = (float64)cMissing.Num();
		MarkAll(&cMarks, i + 1, psLimb->ePart, cMissing);
	}
	ListWhatOf(szNote, "by step ", af, "", NULL);
	Add(FC_Missing, af[FindMost(af, FIGURE_STEPS)], psLimb->ePart, GetLimbName(psLimb->eLimb), FindWorst(af, FIGURE_STEPS, .6), szNote, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBright(EPixelKind eKind)
{
	return (eKind == PK_White) || (eKind == PK_Lit);
}


//////////////////////////////////////////////////////////////////////////
//
// It's too small to change how much of a limb's bright, but it's the first thing that's seen. Only where the limb's in sight,
// and less how much the figure's comes and goes.
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckGlints(const SLimbLooks* psLimb)
{
	const SGamePaint*	psPaint;
	CFaultMarks			cMarks;
	CPointSet			cBright;
	CPoints				cGlint;
	float64				af[FIGURE_STEPS];
	float64				afFigure[FIGURE_STEPS];
	float64				fMost;
	float64				fLeast;
	char				szNote[FAULT_NOTE];
	int32				i;

	fMost = -1;
	fLeast = 1e30;
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		cBright = CPointSet();
		cGlint.Empty();
		for (const SPoint& s : psLimb->acGame[i])
		{
			psPaint = mcLooks[i].acGame[psLimb->ePart].Get(s);
			if (IsBright(GetKind(psPaint->sPaint, psPaint->uiWhose)))
			{
				cBright.Add(s);
			}
		}
		for (const CPoints& cBit : FindBits(cBright))
		{
			cGlint = (cBit.Num() > cGlint.Num()) ? cBit : cGlint;
		}
		af[i] = (float64)cGlint.Num();
		afFigure[i] = 0;
		for (const SPoint& s : psLimb->acFigure[i])
		{
			afFigure[i] += IsBright(GetKind(mcLooks[i].acFigure[psLimb->ePart].Get(s)->sPaint));
		}
		if (psLimb->acGame[i].Num() > LEAST_JUDGED)
		{
			fMost = PyGreater(fMost, af[i]);
			fLeast = PyLesser(fLeast, af[i]);
		}
		MarkAll(&cMarks, i + 1, psLimb->ePart, cGlint);
	}
	if (fMost < 0)
	{
		return;
	}
	ListWhatOf(szNote, "by step ", af, ", the figure's ", afFigure);
	fMost -= fLeast;
	fLeast = afFigure[0];
	for (float64 f : afFigure)
	{
		fLeast = PyLesser(fLeast, f);
	}
	Add(FC_Glints, fMost - (afFigure[FindMost(afFigure, FIGURE_STEPS)] - fLeast), psLimb->ePart, GetLimbName(psLimb->eLimb), FindWorst(af, FIGURE_STEPS, .6), szNote, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetLight(const SPaint& sPaint)
{
	return .3 * sPaint.r + .59 * sPaint.g + .11 * sPaint.b;
}


//////////////////////////////////////////////////////////////////////////
//
// Their light beside the figure's, which knows how the pose lights it.
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckLight(const SLimbLooks* psLimb)
{
	CListOf<float64>	cKnown;
	CFaultMarks			cMarks;
	float64				afLight[FIGURE_STEPS];
	float64				afOff[FIGURE_STEPS];
	float64				fGame;
	float64				fFigure;
	float64				fUsual;
	char				szNote[FAULT_NOTE];
	int32				iLength;
	int32				iWorst;
	int32				i;

	for (i = 0; i < FIGURE_STEPS; i++)
	{
		afLight[i] = 0;
		if ((psLimb->acGame[i].Num() > LEAST_JUDGED) && (psLimb->acFigure[i].Num() > LEAST_JUDGED))
		{
			fGame = 0;
			fFigure = 0;
			for (const SPoint& s : psLimb->acGame[i])
			{
				fGame += GetLight(mcLooks[i].acGame[psLimb->ePart].Get(s)->sPaint);
			}
			for (const SPoint& s : psLimb->acFigure[i])
			{
				fFigure += GetLight(mcLooks[i].acFigure[psLimb->ePart].Get(s)->sPaint);
			}
			afLight[i] = (fGame / psLimb->acGame[i].Num() + 12) / (fFigure / psLimb->acFigure[i].Num() + 12);
			cKnown.Add(afLight[i]);
		}
	}
	if (cKnown.Num() <= 3)
	{
		return;
	}
	fUsual = Median(cKnown);
	iLength = snprintf(szNote, FAULT_NOTE, "light by step");
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		afOff[i] = (afLight[i] != 0) ? fabs(afLight[i] / fUsual - 1) : 0;
		iLength += (afLight[i] != 0) ? snprintf(&szNote[iLength], FAULT_NOTE - iLength, " %.1f", afLight[i] / fUsual) : snprintf(&szNote[iLength], FAULT_NOTE - iLength, " -");
	}
	snprintf(&szNote[iLength], FAULT_NOTE - iLength, " of the usual");
	iWorst = FindMost(afOff, FIGURE_STEPS);
	MarkAll(&cMarks, iWorst + 1, psLimb->ePart, psLimb->acGame[iWorst]);
	Add(FC_Light, afOff[iWorst] * pow((float64)psLimb->acGame[iWorst].Num(), .5), psLimb->ePart, GetLimbName(psLimb->eLimb), FindWorst(afOff, FIGURE_STEPS, .7), szNote, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of two pictures of the same thing aren't alike, moved to where they're most so.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnlike(const CPixels& a, const CPixels& b)
{
	const SPaint*	psOther;
	int32			iLeast;
	int32			i;
	int32			x;
	int32			y;

	iLeast = 0x7fffffff;
	for (x = -1; x <= 1; x++)
	{
		for (y = -1; y <= 1; y++)
		{
			i = 0;
			for (const SPixelOf<SPaint>& s : a)
			{
				psOther = b.Get(s.x + x, s.y + y);
				if (psOther != NULL)
				{
					i += (Far(s.t, *psOther) > MOST_ALIKE) || ((MostOf(s.t) >= MOST_DARK) && (MostOf(*psOther) >= MOST_DARK) && (GetKind(s.t) != GetKind(*psOther)));
				}
			}
			iLeast = Lesser(iLeast, i);
		}
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// What's on a body or a skirt from one step to the next, less how much of that the figure's does.
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckMoves(const SLimbLooks* psLimb)
{
	CPixels	acGame[FIGURE_STEPS];
	CPixels	acFigure[FIGURE_STEPS];
	float64	af[FIGURE_STEPS];
	float64	afRounded[FIGURE_STEPS];
	float64	fMost;
	float64	fNext;
	char	szNote[FAULT_NOTE];
	uint32	uiSteps;
	int32	i;

	if ((psLimb->eLimb != LB_Body) && (psLimb->eLimb != LB_Skirt))
	{
		return;
	}
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		for (const SPoint& s : psLimb->acGame[i])
		{
			acGame[i].Set(s, mcLooks[i].acGame[psLimb->ePart].Get(s)->sPaint);
		}
		for (const SPoint& s : psLimb->acFigure[i])
		{
			if (mcLooks[i].IsFigureInFront(psLimb->ePart, s))
			{
				acFigure[i].Set(s, mcLooks[i].acFigure[psLimb->ePart].Get(s)->sPaint);
			}
		}
	}
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		af[i] = CountUnlike(acGame[i], acGame[(i + 1) % FIGURE_STEPS]) - .6 * CountUnlike(acFigure[i], acFigure[(i + 1) % FIGURE_STEPS]);
		afRounded[i] = PyRound(af[i]);
	}
	ListWhatOf(szNote, "pixels unlike the next step's ", afRounded, "", NULL);
	uiSteps = FindWorst(af, FIGURE_STEPS, .7);
	i = FindMost(af, FIGURE_STEPS);
	fMost = af[i];
	af[i] = -1e30;
	fNext = af[FindMost(af, FIGURE_STEPS)];
	Add(FC_Moves, fMost * .5 + fNext * .5, psLimb->ePart, GetLimbName(psLimb->eLimb), uiSteps, szNote, CFaultMarks());
}


//////////////////////////////////////////////////////////////////////////
//
// Where a skirt opens between the legs.
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckSplits(const SLimbLooks* psLimb)
{
	const SGamePaint*	psPaint;
	CPointSet			cSkirt;
	CFaultMarks			cMarks;
	float64				af[FIGURE_STEPS];
	char				szNote[FAULT_NOTE];
	int32				iLow;
	int32				i;

	if (psLimb->eLimb != LB_Skirt)
	{
		return;
	}
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		cSkirt = CPointSet();
		iLow = -PAINTED_HIGH;
		for (const SPixelOf<SFigurePaint>& s : mcLooks[i].acFigure[psLimb->ePart])
		{
			if (s.t.uiLimb == LB_Skirt)
			{
				cSkirt.Add(s.At());
				iLow = Greater(iLow, s.y);
			}
		}
		af[i] = 0;
		for (const SPoint& s : cSkirt)
		{
			psPaint = mcLooks[i].acGame[psLimb->ePart].Get(s);
			if ((s.y <= iLow - 2) && cSkirt.Has(s.x - 2, s.y) && cSkirt.Has(s.x - 1, s.y) && cSkirt.Has(s.x + 1, s.y) && cSkirt.Has(s.x + 2, s.y) && ((psPaint == NULL) || (MostOf(psPaint->sPaint) < SPLIT_DARK)))
			{
				af[i]++;
				cMarks.Add({i + 1, psLimb->ePart, s});
			}
		}
	}
	ListWhatOf(szNote, "gaps by step ", af, "", NULL);
	Add(FC_Splits, af[FindMost(af, FIGURE_STEPS)], psLimb->ePart, GetLimbName(psLimb->eLimb), FindWorst(af, FIGURE_STEPS, .6), szNote, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
// A scrap's in the legs' place and not the top's, and more like the legs.
//
//////////////////////////////////////////////////////////////////////////
CPoints CStepFaults::FindScraps(int32 iLook) const
{
	const SBesideFigure*	psLook;
	CPoints					cScraps;
	CPaints					cTop;
	CPaints					cLegs;

	psLook = &mcLooks[iLook];
	for (const SPixelOf<SGamePaint>& s : psLook->acGame[CP_Top])
	{
		if (psLook->IsInFront(CP_Top, s.At()) && (psLook->acLimbs[CP_Top].Get(s.At())->iFar <= 1))
		{
			AddNew(&cTop, s.t.sPaint);
		}
	}
	for (const SPixelOf<SGamePaint>& s : psLook->acGame[CP_Legs])
	{
		if (psLook->IsInFront(CP_Legs, s.At()))
		{
			AddNew(&cLegs, s.t.sPaint);
		}
	}
	if (cTop.IsEmpty() || cLegs.IsEmpty())
	{
		return cScraps;
	}
	for (const SPixelOf<SGamePaint>& s : psLook->acGame[CP_Top])
	{
		if (psLook->IsInFront(CP_Top, s.At()) && (psLook->acLimbs[CP_Top].Get(s.At())->iFar > 2) && (MostOf(s.t.sPaint) > 40) && (GetNearest(psLook->acFigure[CP_Legs], s.At(), 2) != NULL))
		{
			if (Least(s.t.sPaint, cLegs) <= Lesser(20, Least(s.t.sPaint, cTop) + 8))
			{
				cScraps.Add(s.At());
			}
		}
	}
	return cScraps;
}


//////////////////////////////////////////////////////////////////////////
//
// Hair, chins and the like cut out with a top, which float about anybody else's head.
//
//////////////////////////////////////////////////////////////////////////
CPoints CStepFaults::FindStrays(int32 iLook) const
{
	const SBesideFigure*	psLook;
	CPoints					cStrays;
	CPointSet				cTop;
	CPointSet				cLoose;
	CPointSet				cHead;
	int32					iLow;
	int32					x;
	int32					y;

	psLook = &mcLooks[iLook];
	cTop = psLook->acGame[CP_Top].GetPoints();
	for (const CPoints& cBit : FindBits(cTop))
	{
		for (const SPoint& s : cBit)
		{
			if (cBit.Num() < BIG_BIT)
			{
				cLoose.Add(s);
			}
		}
	}
	for (const SPixelOf<SGamePaint>& s : psLook->acGame[CP_Head])
	{
		for (x = -1; x <= 1; x++)
		{
			for (y = -1; y <= 1; y++)
			{
				cHead.Add(s.x + x, s.y + y);
			}
		}
	}
	iLow = psLook->acGame[CP_Head].GetLow() - 3;
	for (const SPixelOf<SGamePaint>& s : psLook->acGame[CP_Top])
	{
		if ((MostOf(s.t.sPaint) > SHOWS) && (GetNearest(psLook->acFigure[CP_Top], s.At(), NEAR_LIMB) == NULL) && (GetNearest(psLook->acFigure[CP_Pack], s.At(), NEAR_LIMB) == NULL))
		{
			if (cLoose.Has(s.At()) || (cHead.Has(s.At()) && (s.y < iLow)))
			{
				cStrays.Add(s.At());
			}
		}
	}
	return cStrays;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::AddBits(EFaultCheck eCheck, ECutPart ePart, const CPoints* acBits)
{
	CFaultMarks	cMarks;
	float64		af[FIGURE_STEPS];
	float64		fMost;
	float64		fLeast;
	float64		fAll;
	char		szNote[FAULT_NOTE];
	uint32		uiSteps;
	int32		i;

	fMost = 0;
	fLeast = 1e30;
	fAll = 0;
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		af[i] = (float64)acBits[i].Num();
		fMost = PyGreater(fMost, af[i]);
		fLeast = PyLesser(fLeast, af[i]);
		fAll += af[i];
		MarkAll(&cMarks, i + 1, ePart, acBits[i]);
	}
	if ((fMost - fLeast <= 1) && (eCheck == FC_Marked))
	{
		return;
	}
	uiSteps = 0;
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		uiSteps |= (af[i] >= PyGreater(1, .6 * fMost)) ? 2u << i : 0;
	}
	ListWhatOf(szNote, "pixels by step ", af, "", NULL);
	Add(eCheck, fMost + .25 * (fAll - fMost), ePart, "", uiSteps, szNote, cMarks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckBits(ECutPart ePart)
{
	CPoints	acMarked[FIGURE_STEPS];
	CPoints	acScraps[FIGURE_STEPS];
	CPoints	acStrays[FIGURE_STEPS];
	int32	i;

	for (i = 0; i < FIGURE_STEPS; i++)
	{
		acMarked[i] = FindMarked(ePart, i);
		if (ePart == CP_Top)
		{
			acScraps[i] = FindScraps(i);
			acStrays[i] = FindStrays(i);
		}
	}
	AddBits(FC_Marked, ePart, acMarked);
	AddBits(FC_Scraps, ePart, acScraps);
	AddBits(FC_Strays, ePart, acStrays);
}


//////////////////////////////////////////////////////////////////////////
//
// The head's the same picture in every step.
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckHead(void)
{
	SBesideFigure	sFigure;
	CFigurePaints	cBare;
	CFaultMarks		cMarks;
	SPoint			sJoint;
	char			szNote[FAULT_NOTE];
	int32			iSkin;

	meAct = FA_Walking;
	DrawFigurePaints(&sFigure, mePerson, FP_Standing, 0, mbBack);
	sJoint = GetHeadJoint(mePerson, FP_Standing, 0, mbBack);
	for (const SPixelOf<SFigurePaint>& s : sFigure.acFigure[CP_Head])
	{
		if (IsSkin(s.t))
		{
			cBare.Set(s.At() - sJoint, s.t);
		}
	}
	iSkin = 0;
	for (const SPixelOf<SGamePaint>& s : mpsGame->Get(FP_Standing)->ac[CP_Head])
	{
		if (s.t.uiWhose == PW_Skin)
		{
			iSkin++;
			if ((GetNearest(cBare, s.At(), 5) == NULL) || ((s.t.sPaint.r < s.t.sPaint.b + 8) && (SumOf(s.t.sPaint) > 40)))
			{
				cMarks.Add({1, CP_Head, s.At()});
			}
		}
	}
	snprintf(szNote, FAULT_NOTE, "%d of the head's %d pixels of skin", (int)cMarks.Num(), (int)iSkin);
	Add(FC_Marked, (float64)cMarks.Num(), CP_Head, "", 2, szNote, cMarks);
	CheckEyes();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const char* GetWhoseName(int32 iWhose)
{
	static const char* const	aszWhose[PW_Max + 1] = {"their own", "skin", "hair", "nothing"};

	return aszWhose[iWhose];
}


//////////////////////////////////////////////////////////////////////////
//
// A face that was painted again has its eyes where it was painted with them: two of one colour, two apart.
//
//////////////////////////////////////////////////////////////////////////
static bool HasPaintedEyes(const CGamePixels& cHead)
{
	CPoints	cEyes;

	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		if ((s.t.uiWhose == PW_Own) && IsSame(s.t.sPaint, GetEyePaint()))
		{
			cEyes.Add(s.At());
		}
	}
	return (cEyes.Num() == 2) && (cEyes[0].y == cEyes[1].y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStepFaults::CheckEyes(void)
{
	const CGamePixels*	pcHead;
	const SFaceEyes*	psEyes;
	const SGamePaint*	psPaint;
	CFaultMarks			cMarks;
	int32				aiWhose[2];
	char				szNote[FAULT_NOTE];
	int32				iLength;
	int32				i;
	bool				bOver;

	psEyes = FindEyes(mePerson);
	if (mbBack || (psEyes == NULL))
	{
		return;
	}
	pcHead = &mpsGame->Get(FP_Standing)->ac[CP_Head];
	for (i = 0; i < 2; i++)
	{
		cMarks.Add({1, CP_Head, {(i == 0) ? psEyes->xNear : psEyes->xFar, psEyes->y}});
		psPaint = pcHead->Get(cMarks[i].sAt);
		aiWhose[i] = (psPaint == NULL) ? PW_Max : psPaint->uiWhose;
	}
	if (HasPaintedEyes(*pcHead))
	{
		aiWhose[0] = PW_Own;
		aiWhose[1] = PW_Own;
	}
	bOver = (strcmp(mpsPerson->szHead, "goggles") == 0) || (strcmp(mpsPerson->szHead, "visor") == 0) || (strcmp(mpsPerson->szHead, "gas mask") == 0);
	iLength = bOver ? snprintf(szNote, FAULT_NOTE, "eyes drawn under %s", mpsPerson->szHead) : 0;
	if ((aiWhose[0] != PW_Own) || (aiWhose[1] != PW_Own))
	{
		iLength += snprintf(&szNote[iLength], FAULT_NOTE - iLength, "%sthe near one's marked as %s and the far one as %s", bOver ? ", " : "", GetWhoseName(aiWhose[0]), GetWhoseName(aiWhose[1]));
	}
	if (iLength != 0)
	{
		Add(FC_Eyes, 3 + 3 * ((aiWhose[0] == PW_Hair) || (aiWhose[1] == PW_Hair)) + 3 * (aiWhose[0] != aiWhose[1]) + 9 * bOver, CP_Head, "eyes", 2, szNote, cMarks);
	}
}

