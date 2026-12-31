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
#include "PythonMath.h"
#include "SiberCityLib/CityNumbers.h"


#define TOLD_OF		3				//The worst that something shows on.
#define THIGHS_FROM	22				//How far up from the bottom of somebody's legs their knees are.
#define HIPS_HIGH	9
#define SOLE_ROWS	12				//What's called their feet.


struct SPaintTally
{
	SPaint	sPaint;
	int32	iSeen;
	int32	iHidden;
};


//How much of a limb is of each kind over all of its steps, as a share, and how big it is.
struct SKindShares
{
	SKindSizes	sShares;
	float64		fSize;
};


struct SApart
{
	float64		fApart;
	float64		fSize;			//The smaller's.
	int32		iKind;			//The one that's most to blame.
	SKindSizes	sFirst;
	SKindSizes	sSecond;
};


//What each check marks: red skin, yellow something missing, orange scraps and what was hidden, white bright spots, pink colours, blue
//markings that move, and green eyes and what flickers about the head.
const SFaultCheck	gasFaultChecks[FC_Max] =
{
	{"changes", "its colours change from step to step", 2.5, {255, 0, 255}},
	{"skin", "how much skin it has jumps", 3, {255, 60, 60}},
	{"missing", "some of it isn't there", 11, {255, 255, 0}},
	{"strays", "bits left on it that aren't part of it", 3, {255, 140, 0}},
	{"filled", "what was hidden shows under others' clothes, and isn't like the rest", 5, {255, 140, 0}},
	{"scraps", "bits that belong to something else", 4, {255, 140, 0}},
	{"marked", "marked as skin where there's none", 3, {255, 60, 60}},
	{"eyes", NULL, 1, {0, 255, 120}},
	{"order", "goes in front of the top and behind it", 8, {0, 255, 120}},
	{"views", "not the same in front and behind", 2.5, {}},
	{"gaits", "not the same walking and running", 2.5, {}},
	{"stride", "feet too far apart or too close", 4, {}},
	{"moves", "what's on it isn't in the same place from step to step", 10, {120, 120, 255}},
	{"light", "a limb goes darker or lighter than the pose explains", 2.8, {80, 200, 255}},
	{"splits", "the skirt opens between the legs", 6, {255, 255, 0}},
	{"glints", "a bright spot comes and goes", 3, {255, 255, 255}},
};


//////////////////////////////////////////////////////////////////////////
//
// To the nearest, and what's halfway to the even one. What's halfway is told by the number itself and not by it times 10.
//
//////////////////////////////////////////////////////////////////////////
float64 RoundTo(float64 f, int32 iPlaces)
{
	float64	fScale;
	float64	fDown;
	float64	fOver;

	fScale = pow(10, iPlaces);
	fDown = floor(f * fScale);
	fOver = fma(f, fScale, -(fDown + .5));
	if ((fOver > 0) || ((fOver == 0) && (fmod(fDown, 2) != 0)))
	{
		fDown++;
	}
	return fDown / fScale;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::Init(CPaintedEveryone* pcEveryone, bool bMended)
{
	mpcEveryone = pcEveryone;
	mbMended = bMended;
	mcJobs.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::Kill(void)
{
	mcJobs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::RunTask(void* pvTask)
{
	SFaultTask*	psTask;

	psTask = (SFaultTask*)pvTask;
	(psTask->pcFinder->*psTask->fStage)(psTask->ePerson, psTask->bBack);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::ForEveryone(PersonStage fStage)
{
	CListOf<SFaultTask>	cTasks;
	int32				i;

	for (i = (PN_None + 1) * FIGURE_SIDES; i < PN_Whole * FIGURE_SIDES; i++)
	{
		cTasks.Add({this, fStage, (EPaintedPerson)(i / FIGURE_SIDES), i % FIGURE_SIDES != 0});
	}
	for (SFaultTask& sTask : cTasks)
	{
		mcJobs.Run(RunTask, &sTask);
	}
	mcJobs.Wait();
}


//////////////////////////////////////////////////////////////////////////
//
// The far fist was taken off people who run away from us, once they'd been mended, where it's up beside the head.
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::FindAlone(EPaintedPerson ePerson, bool bBack)
{
	CStepFaults	cFinder;

	cFinder.Init(&maasPeople[ePerson][bBack ? 1 : 0], mpcEveryone->GetGame(ePerson, bBack), ePerson, bBack);
	cFinder.Find(!mbMended);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::FindInPoses(EPaintedPerson ePerson, bool bBack)
{
	CPoseFaults	cFinder;

	cFinder.Init(&maasPeople[ePerson][bBack ? 1 : 0], mpcEveryone->GetGame(ePerson, bBack), ePerson, bBack);
	cFinder.Find(!mbMended);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFaultyPieces CFaultFinder::Find(void)
{
	CFaults	cFaults;
	int32	i;

	ForEveryone(&CFaultFinder::FindAlone);
	ForEveryone(&CFaultFinder::FindOnOthers);
	ForEveryone(&CFaultFinder::FindInPoses);
	for (CFaults SPersonFaults::* pcFound : {&SPersonFaults::cAlone, &SPersonFaults::cOnOthers, &SPersonFaults::cPoses})
	{
		for (i = (PN_None + 1) * FIGURE_SIDES; i < PN_Whole * FIGURE_SIDES; i++)
		{
			cFaults.AddAll(maasPeople[i / FIGURE_SIDES][i % FIGURE_SIDES].*pcFound);
		}
	}
	CompareSides(&cFaults);
	CompareStrides(&cFaults);
	return GatherPieces(cFaults);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::FindOnOthers(EPaintedPerson ePerson, bool bBack)
{
	CheckOrder(ePerson, bBack, FA_Walking);
	CheckOrder(ePerson, bBack, FA_Running);
	CheckOrder(ePerson, bBack, FA_Poses);
	if (!gasPaintedPeople[ePerson].IsOnePiece())
	{
		CheckHidden(ePerson, bBack);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An arm that's raised to the head is in front of it, so those poses aren't looked at.
//
//////////////////////////////////////////////////////////////////////////
static CListOf<const SGameFrame*> GetActFrames(const SGamePerson* psPerson, EFaultAct eAct)
{
	CListOf<const SGameFrame*>	cFrames;
	int32						i;

	if (eAct != FA_Poses)
	{
		for (i = 1; i <= FIGURE_STEPS; i++)
		{
			cFrames.Add(psPerson->Get((eAct == FA_Walking) ? FP_Walking : FP_Running, i));
		}
		return cFrames;
	}
	for (i = 0; i < NumFaultPoses(); i++)
	{
		if (!IsHandAtHead(GetFaultPose(i)))
		{
			cFrames.Add(psPerson->Get(GetFaultPose(i)));
		}
	}
	return cFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a head's pixels are sometimes in front of somebody's top and sometimes behind it.
//
//////////////////////////////////////////////////////////////////////////
static CFaultMarks FindFlicker(const CGamePixels& cHead, const CListOf<const SGameFrame*>& cTops)
{
	CFaultMarks			cMarks;
	const SGamePaint*	psTop;
	size				uiFront;

	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		uiFront = 0;
		for (const SGameFrame* psFrame : cTops)
		{
			psTop = psFrame->ac[CP_Top].Get(s.At() + psFrame->sJoints.sHead);
			uiFront += (psTop == NULL) || (s.t.iNear + psFrame->sJoints.iHead >= psTop->iNear);
		}
		if ((uiFront > 0) && (uiFront < cTops.Num()))
		{
			cMarks.Add({1, CP_Head, s.At()});
		}
	}
	return cMarks;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetMiddleSize(const CListOf<SOnOther>& cOthers)
{
	CListOf<float64>	cSizes;

	for (const SOnOther& s : cOthers)
	{
		cSizes.Add(s.iSize);
	}
	return Median(cSizes);
}


//////////////////////////////////////////////////////////////////////////
//
// The worst that something shows on, and how much: they're the worst first.
//
//////////////////////////////////////////////////////////////////////////
static int32 ListWorst(char* szNote, const char* szFirst, const CListOf<SOnOther>& cOthers)
{
	int32	iLength;
	size	ui;

	iLength = snprintf(szNote, FAULT_NOTE, "%s", szFirst);
	for (ui = 0; (ui < TOLD_OF) && (ui < cOthers.Num()); ui++)
	{
		iLength += snprintf(&szNote[iLength], FAULT_NOTE - iLength, "%s%s %d", (ui == 0) ? "" : ", ", gasPaintedPeople[cOthers[ui].eOn].szName, (int)cOthers[ui].iSize);
	}
	return iLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFault MakeFault(EFaultCheck eCheck, float64 fSize, EPaintedPerson eWho, bool bBack, ECutPart ePart, const char* szLimb, EFaultAct eAct)
{
	return {eCheck, fSize, 0, eWho, bBack, ePart, szLimb, eAct, 0, PN_None, 0, "", CFaultMarks()};
}


//////////////////////////////////////////////////////////////////////////
//
// Of those that it's as bad on, the last by name is first.
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::CheckOrder(EPaintedPerson ePerson, bool bBack, EFaultAct eAct)
{
	CListOf<SOnOther>	cOthers;
	CFaultMarks			cMarks;
	SFault				sFault;
	float64				fMiddle;
	float64				fSize;
	int32				iLength;
	int32				iOwn;
	int32				iOther;

	iOwn = 0;
	for (iOther = PN_None + 1; iOther < PN_Whole; iOther++)
	{
		if (gasPaintedPeople[iOther].eBuild == gasPaintedPeople[ePerson].eBuild)
		{
			cMarks = FindFlicker(mpcEveryone->GetGame(ePerson, bBack)->Get(FP_Standing)->ac[CP_Head], GetActFrames(mpcEveryone->GetGame((EPaintedPerson)iOther, bBack), eAct));
			cOthers.Add({(EPaintedPerson)iOther, cMarks, (int32)cMarks.Num()});
			iOwn = (iOther == ePerson) ? (int32)cMarks.Num() : iOwn;
		}
	}
	cOthers.Sort([](const SOnOther& a, const SOnOther& b) { return (a.iSize != b.iSize) ? (a.iSize > b.iSize) : (strcmp(gasPaintedPeople[a.eOn].szName, gasPaintedPeople[b.eOn].szName) > 0); });
	fMiddle = GetMiddleSize(cOthers);
	fSize = cOthers[0].iSize * .5 + fMiddle * .5;
	if (fSize >= gasFaultChecks[FC_Order].fLeast)
	{
		sFault = MakeFault(FC_Order, RoundTo(fSize, 1), ePerson, bBack, CP_Head, "", eAct);
		sFault.cMarks = cOthers[0].cMarks;
		sFault.eOn = cOthers[0].eOn;
		iLength = ListWorst(sFault.szNote, "worst on ", cOthers);
		snprintf(&sFault.szNote[iLength], FAULT_NOTE - iLength, "; %d in their own things, usually %d", (int)iOwn, (int)fMiddle);
		maasPeople[ePerson][bBack ? 1 : 0].cOnOthers.Add(sFault);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void Tally(CListOf<SPaintTally>* pcTallies, const SPaint& sPaint, bool bHidden)
{
	size	ui;

	for (ui = 0; (ui < pcTallies->Num()) && !IsSame((*pcTallies)[ui].sPaint, sPaint); ui++)
	{
	}
	if (ui == pcTallies->Num())
	{
		pcTallies->Add({sPaint, 0, 0});
	}
	if (bHidden)
	{
		(*pcTallies)[ui].iHidden++;
	}
	else
	{
		(*pcTallies)[ui].iSeen++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A colour's odd if it isn't in what's seen above the knees, or there's far more of it where it's hidden.
//
//////////////////////////////////////////////////////////////////////////
static CPaints FindOddPaints(const CListOf<SPaintTally>& cTallies)
{
	CPaints	cOdd;
	CPaints	cSeen;
	float64	fShare;
	int32	iSeen;
	int32	iHidden;

	iSeen = 0;
	iHidden = 0;
	for (const SPaintTally& s : cTallies)
	{
		iSeen += s.iSeen;
		iHidden += s.iHidden;
		if (s.iSeen != 0)
		{
			cSeen.Add(s.sPaint);
		}
	}
	for (const SPaintTally& s : cTallies)
	{
		if ((s.iHidden != 0) && (MostOf(s.sPaint) > 44) && !cSeen.IsEmpty())
		{
			fShare = (float64)s.iHidden / iHidden;
			if ((Least(s.sPaint, cSeen) > 44) || ((fShare > .08) && (fShare > 4.0 * s.iSeen / iSeen)))
			{
				cOdd.Add(s.sPaint);
			}
		}
	}
	return cOdd;
}


//////////////////////////////////////////////////////////////////////////
//
// What their own top hides of their legs in a step of their walk that isn't like the rest.
//
//////////////////////////////////////////////////////////////////////////
CFaultMarks CFaultFinder::FindOdd(EPaintedPerson ePerson, bool bBack, int32 iStep) const
{
	const CGamePixels*		pcLegs;
	const CPointSet*		pcHidden;
	CListOf<SPaintTally>	cTallies;
	CPaints					cOdd;
	CFaultMarks				cMarks;
	SPoint					sFeet;
	int32					iTop;
	int32					iLow;

	sFeet = {FIGURE_FEET_X, FIGURE_FEET_Y};
	pcLegs = &mpcEveryone->GetGame(ePerson, bBack)->Get(FP_Walking, iStep)->ac[CP_Legs];
	pcHidden = &maasPeople[ePerson][bBack ? 1 : 0].acHiddenLegs[iStep - 1];
	iTop = PAINTED_HIGH;
	iLow = -PAINTED_HIGH;
	for (const SPixelOf<SGamePaint>& s : *pcLegs)
	{
		if (!pcHidden->Has(s.At() + sFeet))
		{
			iTop = Lesser(iTop, s.y);
			iLow = Greater(iLow, s.y);
		}
	}
	for (const SPixelOf<SGamePaint>& s : *pcLegs)
	{
		if ((s.y < iLow - THIGHS_FROM) || (s.y < iTop + HIPS_HIGH))
		{
			Tally(&cTallies, s.t.sPaint, pcHidden->Has(s.At() + sFeet));
		}
	}
	cOdd = FindOddPaints(cTallies);
	for (const SPixelOf<SGamePaint>& s : *pcLegs)
	{
		if (HasPaint(cOdd, s.t.sPaint) && pcHidden->Has(s.At() + sFeet))
		{
			cMarks.Add({iStep, CP_Legs, s.At() + sFeet});
		}
	}
	return cMarks;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of that shows under somebody else's top.
//
//////////////////////////////////////////////////////////////////////////
SOnOther CFaultFinder::FindShown(EPaintedPerson ePerson, bool bBack, EPaintedPerson eOn, const CFaultMarks* acOdd) const
{
	SOnOther			sOther;
	const SGameFrame*	psLegs;
	const SGameFrame*	psTop;
	const SGamePaint*	psOver;
	SPoint				sAt;
	int32				iShown;
	int32				iStep;

	sOther = {eOn, CFaultMarks(), 0};
	for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
	{
		psLegs = mpcEveryone->GetGame(ePerson, bBack)->Get(FP_Walking, iStep);
		psTop = mpcEveryone->GetGame(eOn, bBack)->Get(FP_Walking, iStep);
		iShown = 0;
		for (const SFaultMark& s : acOdd[iStep - 1])
		{
			sAt = s.sAt - SPoint{FIGURE_FEET_X, FIGURE_FEET_Y};
			psOver = psTop->ac[CP_Top].Get(sAt - psLegs->sJoints.sHips);
			if ((psOver == NULL) || (psLegs->ac[CP_Legs].Get(sAt)->iNear > psOver->iNear + psLegs->sJoints.iHips))
			{
				sOther.cMarks.Add(s);
				iShown++;
			}
		}
		sOther.iSize = Greater(sOther.iSize, iShown);
	}
	return sOther;
}


//////////////////////////////////////////////////////////////////////////
//
// What's hidden by their own top and shows under a shorter one.
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::CheckHidden(EPaintedPerson ePerson, bool bBack)
{
	CListOf<SOnOther>	cOthers;
	CFaultMarks			acOdd[FIGURE_STEPS];
	SFault				sFault;
	float64				af[FIGURE_STEPS];
	float64				fSize;
	int32				iOther;
	int32				i;

	for (i = 0; i < FIGURE_STEPS; i++)
	{
		acOdd[i] = FindOdd(ePerson, bBack, i + 1);
		af[i] = 0;
	}
	for (iOther = PN_None + 1; iOther < PN_Whole; iOther++)
	{
		if ((gasPaintedPeople[iOther].eBuild == gasPaintedPeople[ePerson].eBuild) && !gasPaintedPeople[iOther].IsOnePiece())
		{
			cOthers.Add(FindShown(ePerson, bBack, (EPaintedPerson)iOther, acOdd));
		}
	}
	cOthers.Sort([](const SOnOther& a, const SOnOther& b) { return a.iSize > b.iSize; });
	fSize = cOthers[0].iSize * .5 + GetMiddleSize(cOthers) * .5;
	if (fSize >= gasFaultChecks[FC_Filled].fLeast)
	{
		sFault = MakeFault(FC_Filled, RoundTo(fSize, 1), ePerson, bBack, CP_Legs, "hips", FA_Walking);
		sFault.cMarks = cOthers[0].cMarks;
		sFault.eOn = cOthers[0].eOn;
		for (const SFaultMark& s : sFault.cMarks)
		{
			af[s.iStep - 1]++;
		}
		sFault.uiSteps = FindWorst(af, FIGURE_STEPS, .6);
		ListWorst(sFault.szNote, "worst under ", cOthers);
		maasPeople[ePerson][bBack ? 1 : 0].cOnOthers.Add(sFault);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SKindShares GetKindShares(const SKindSizes* asSteps)
{
	SKindShares	sResult;
	float64		fAll;
	int32		iKind;
	int32		i;

	fAll = 0;
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		fAll += asSteps[i].GetAll();
	}
	fAll = (fAll == 0) ? 1 : fAll;
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		for (iKind = 0; iKind < PK_Max; iKind++)
		{
			if (asSteps[i].Has(iKind))
			{
				sResult.sShares.Add((EPixelKind)iKind, asSteps[i].Get(iKind) / fAll);
			}
		}
	}
	sResult.fSize = fAll / FIGURE_STEPS;
	return sResult;
}


//////////////////////////////////////////////////////////////////////////
//
// How unlike two lots of steps of a limb are.
//
//////////////////////////////////////////////////////////////////////////
static SApart GetApart(const SKindSizes* asFirst, const SKindSizes* asSecond)
{
	SApart		sApart;
	SKindShares	sFirst;
	SKindShares	sSecond;
	float64		fMost;
	float64		f;
	int32		iKind;

	sFirst = GetKindShares(asFirst);
	sSecond = GetKindShares(asSecond);
	sApart = {0, PyLesser(sFirst.fSize, sSecond.fSize), 0, sFirst.sShares, sSecond.sShares};
	fMost = -1;
	for (iKind = 0; iKind < PK_Max; iKind++)
	{
		f = GetEyeCatch(iKind) * fabs(sFirst.sShares.Get(iKind) - sSecond.sShares.Get(iKind));
		if (f > fMost)
		{
			fMost = f;
			sApart.iKind = iKind;
		}
		sApart.fApart += f;
	}
	sApart.fApart /= 2;
	return sApart;
}


//////////////////////////////////////////////////////////////////////////
//
// A hand that's bare from one side and gloved from the other is seen, however little it's like the rest.
//
//////////////////////////////////////////////////////////////////////////
static void CompareLimb(CFaults* pcDest, EFaultCheck eCheck, EPaintedPerson ePerson, bool bBack, ELimb eLimb, const SLimbKinds* psFirst, const SLimbKinds* psSecond)
{
	SApart	sApart;
	SFault	sFault;
	float64	fFirst;
	float64	fSecond;
	float64	fSize;

	if (!psFirst->bThere || !psSecond->bThere)
	{
		return;
	}
	sApart = GetApart(psFirst->asGame, psSecond->asGame);
	fSize = (sApart.fApart - GetApart(psFirst->asFigure, psSecond->asFigure).fApart) * pow(sApart.fSize, .5) * 1.5;
	fFirst = sApart.sFirst.Get(PK_Skin) * sApart.fSize;
	fSecond = sApart.sSecond.Get(PK_Skin) * sApart.fSize;
	if ((eCheck == FC_Views) && IsHand(eLimb) && (PyGreater(fFirst, fSecond) >= 1) && (PyLesser(sApart.sFirst.Get(PK_Skin), sApart.sSecond.Get(PK_Skin)) * sApart.fSize < .3))
	{
		fSize = PyGreater(fSize, 5);
		sApart.iKind = PK_Skin;
	}
	if (fSize >= gasFaultChecks[eCheck].fLeast)
	{
		sFault = MakeFault(eCheck, RoundTo(fSize, 1), ePerson, bBack, ((LIMB_BIT(eLimb) & (ARM_BITS | HAND_BITS | LIMB_BIT(LB_Body))) != 0) ? CP_Top : CP_Legs, GetLimbName(eLimb), FA_Walking);
		snprintf(sFault.szNote, FAULT_NOTE, "%s is %d%% of it %s and %d%% %s", GetKindName(sApart.iKind), (int)(100 * sApart.sFirst.Get(sApart.iKind)), (eCheck == FC_Views) ? "in front" : "walking", (int)(100 * sApart.sSecond.Get(sApart.iKind)), (eCheck == FC_Views) ? "behind" : "running");
		pcDest->Add(sFault);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::CompareSides(CFaults* pcDest) const
{
	static const ELimb		aeLimbs[] = {LB_Body, LB_LeftArm, LB_LeftHand, LB_RightArm, LB_RightHand, LB_LeftShin, LB_LeftThigh, LB_RightShin, LB_RightThigh, LB_Seat, LB_Skirt};
	const SPersonFaults*	psPerson;
	int32					i;

	for (i = (PN_None + 1) * FIGURE_SIDES; i < PN_Whole * FIGURE_SIDES; i++)
	{
		psPerson = &maasPeople[i / FIGURE_SIDES][i % FIGURE_SIDES];
		for (ELimb e : aeLimbs)
		{
			if ((i % FIGURE_SIDES == 0) && (e != LB_Body) && (e != LB_Seat))
			{
				CompareLimb(pcDest, FC_Views, (EPaintedPerson)(i / FIGURE_SIDES), false, e, &psPerson->aasLimbs[FA_Walking][e], &psPerson[1].aasLimbs[FA_Walking][e]);
			}
			CompareLimb(pcDest, FC_Gaits, (EPaintedPerson)(i / FIGURE_SIDES), i % FIGURE_SIDES != 0, e, &psPerson->aasLimbs[FA_Walking][e], &psPerson->aasLimbs[FA_Running][e]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart somebody's feet are.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetStride(const CGamePixels& cLegs)
{
	int32	iLow;
	int32	iLeft;
	int32	iRight;

	iLow = cLegs.GetLow();
	iLeft = PAINTED_WIDE;
	iRight = -PAINTED_WIDE;
	for (const SPixelOf<SGamePaint>& s : cLegs)
	{
		if (s.y > iLow - SOLE_ROWS)
		{
			iLeft = Lesser(iLeft, s.x);
			iRight = Greater(iRight, s.x);
		}
	}
	return iRight - iLeft + 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::CompareBuild(CFaults* pcDest, EFigureBuild eBuild, EFaultAct eAct, bool bBack) const
{
	CListOf<float64>	acStrides[FIGURE_STEPS];
	SFault				sFault;
	char				szStrides[FAULT_NOTE];
	char				szUsual[FAULT_NOTE];
	float64				aafStrides[PN_Max][FIGURE_STEPS];
	float64				afUsual[FIGURE_STEPS];
	float64				af[FIGURE_STEPS];
	float64				fMost;
	int32				iPerson;
	int32				i;

	for (iPerson = PN_None + 1; iPerson < PN_Whole; iPerson++)
	{
		for (i = 0; (i < FIGURE_STEPS) && (gasPaintedPeople[iPerson].eBuild == eBuild); i++)
		{
			aafStrides[iPerson][i] = GetStride(mpcEveryone->GetGame((EPaintedPerson)iPerson, bBack)->Get((eAct == FA_Walking) ? FP_Walking : FP_Running, i + 1)->ac[CP_Legs]);
			acStrides[i].Add(aafStrides[iPerson][i]);
		}
	}
	for (i = 0; i < FIGURE_STEPS; i++)
	{
		afUsual[i] = Median(acStrides[i]);
	}
	ListNumbers(szUsual, FAULT_NOTE, afUsual, FIGURE_STEPS);
	for (iPerson = PN_None + 1; iPerson < PN_Whole; iPerson++)
	{
		if (gasPaintedPeople[iPerson].eBuild != eBuild)
		{
			continue;
		}
		for (i = 0; i < FIGURE_STEPS; i++)
		{
			af[i] = fabs(aafStrides[iPerson][i] - afUsual[i]);
		}
		fMost = af[FindMost(af, FIGURE_STEPS)];
		if (fMost >= gasFaultChecks[FC_Stride].fLeast)
		{
			sFault = MakeFault(FC_Stride, 2 * fMost, (EPaintedPerson)iPerson, bBack, CP_Legs, "", eAct);
			sFault.uiSteps = FindWorst(af, FIGURE_STEPS, .7);
			ListNumbers(szStrides, FAULT_NOTE, aafStrides[iPerson], FIGURE_STEPS);
			snprintf(sFault.szNote, FAULT_NOTE, "feet %s apart by step, usually %s", szStrides, szUsual);
			pcDest->Add(sFault);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The builds are in the order that the first of each comes.
//
//////////////////////////////////////////////////////////////////////////
void CFaultFinder::CompareStrides(CFaults* pcDest) const
{
	uint32	uiDone;
	int32	iPerson;
	int32	i;

	for (i = 0; i < FA_Gaits * FIGURE_SIDES; i++)
	{
		uiDone = 0;
		for (iPerson = PN_None + 1; iPerson < PN_Whole; iPerson++)
		{
			if ((uiDone & (1 << gasPaintedPeople[iPerson].eBuild)) == 0)
			{
				uiDone |= 1 << gasPaintedPeople[iPerson].eBuild;
				CompareBuild(pcDest, gasPaintedPeople[iPerson].eBuild, (EFaultAct)(i / FIGURE_SIDES), i % FIGURE_SIDES != 0);
			}
		}
	}
}

