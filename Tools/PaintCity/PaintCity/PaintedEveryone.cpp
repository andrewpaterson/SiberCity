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
#include "PaintedEveryone.h"
#include "HeadMender.h"
#include "PoseMender.h"
#include "PaintingSheets.h"
#include "PeopleSheets.h"
#include "TurnedCutout.h"
#include "PersonLegs.h"
#include "PersonRuns.h"
#include "SiberCityLib/CityNumbers.h"



#define CUT_AT_ONCE		8				//Frames of someone that are one thread's job.
#define THIGH		12		//How far under the hips a hand can hang.
#define OFF_THIGH	90		//How different from every colour of their thighs what isn't theirs is.
#define SLIVER		3			//Less wide than this beside a head isn't a shoulder.
#define SLIVER_LOW	3			//How far under their head's joint one can be.
#define FILL_FAR	24			//How far off what's painted beside something filled in can be.
#define SHOULDER	2			//How far under their head's joint a shoulder is.
#define TOWEL_DARK	100			//Darker than this is an edge or a deep fold.
#define TOWEL_LONG	14
#define JACKET_DARK	70			//Darker than this is an edge.
#define COLLAR_WIDE	9			//How far to each side of their head's joint their collar goes,
#define COLLAR_HIGH	4			//over it,
#define COLLAR_LOW	8			//and under it.
#define LOOSE_CUFF	14			//Fewer pixels than this on their own aren't an arm or a boot.
#define MOST_PAST	12		//How far off, across, more of somebody can be.
#define SHINY_SUM	1.5		//Of what their top is over all: what's brighter shines,
#define SHINY_SPREAD	90		//and what's this much more vivid is lit.
#define HEAD_BEHIND		-1		//Not one of the faces between.
#define CUT_JOBS		((PERSON_FRAMES + CUT_AT_ONCE - 1) / CUT_AT_ONCE)


//Somebody's head that another has from one way.
struct SLentHead
{
	EPaintedPerson	ePerson;
	EPaintedPerson	eFrom;
	int32			iFace;		//Of gauiTurnedCells, or HEAD_BEHIND.
};


//What people do with their arms as they stand, that's painted by itself where it's been.
static const EFigurePose	gaeHeldOut[] = {FP_StandingForward, FP_StandingHandsUp, FP_StandingAiming, FP_StandingAimingLong, FP_StandingGunLow, FP_StandingRaising, FP_StandingReaching, FP_StandingInPockets};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPaintedEveryone::Init(void)
{
	mcJobs.Init();
	return mcPaintings.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::Kill(void)
{
	mcJobs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::RunTask(void* pvTask)
{
	SPersonTask*	psTask;

	psTask = (SPersonTask*)pvTask;
	(psTask->pcEveryone->*psTask->fStage)(psTask->ePerson, psTask->iPart);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::ForEveryone(PersonStage fStage, int32 iParts, EPaintedPerson eEnd)
{
	CListOf<SPersonTask>	cTasks;
	int32					iPerson;
	int32					iPart;

	for (iPerson = PN_None + 1; iPerson < eEnd; iPerson++)
	{
		for (iPart = 0; iPart < iParts; iPart++)
		{
			cTasks.Add({this, fStage, (EPaintedPerson)iPerson, iPart});
		}
	}
	for (SPersonTask& sTask : cTasks)
	{
		mcJobs.Run(RunTask, &sTask);
	}
	mcJobs.Wait();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::CutPersonsPoses(EPaintedPerson ePerson, int32 iSide)
{
	CPersonCutout	cCutout;

	cCutout.Init(&mcPaintings, ePerson, iSide != 0, &maasPoses[ePerson][iSide]);
	cCutout.Cut();
	for (EFigurePose ePose : gaeHeldOut)
	{
		if (IsTurnedPose(&mcPaintings, ePerson, iSide, ePose, 0))
		{
			maasPoses[ePerson][iSide].ac[ePose] = GetTurnedPose(&mcPaintings, ePerson, iSide, ePose, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::CutPoses(void)
{
	ForEveryone(&CPaintedEveryone::CutPersonsPoses, PAINTED_SIDES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::CleanPersonsSteps(EPaintedPerson ePerson, int32 iGaitAndSide)
{
	CPaintedSteps	cPainted;
	CAnimatedSteps	cAnimated;
	SPersonSteps*	psDest;
	EGait			eGait;
	int32			iSide;
	int32			i;
	bool			bBack;

	eGait = (EGait)(iGaitAndSide / PAINTED_SIDES);
	iSide = iGaitAndSide % PAINTED_SIDES;
	bBack = iSide != 0;
	psDest = &maaasSteps[ePerson][eGait][iSide];
	if (IsTurnedPose(&mcPaintings, ePerson, iSide, GetGaitPose(eGait), 1))
	{
		psDest->szNote[0] = 0;
		for (i = 0; i < FIGURE_STEPS; i++)
		{
			psDest->ac[i] = GetTurnedPose(&mcPaintings, ePerson, iSide, GetGaitPose(eGait), i + 1);
		}
	}
	else if (HasPaintedSteps(&mcPaintings, ePerson, eGait, bBack))
	{
		cPainted.Init(&mcPaintings, ePerson, eGait, bBack);
		cPainted.Make(psDest);
	}
	else if (cAnimated.Init(&mcPaintings, ePerson, eGait, bBack))
	{
		cAnimated.Clean(psDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::CleanSteps(void)
{
	ForEveryone(&CPaintedEveryone::CleanPersonsSteps, GT_Max * PAINTED_SIDES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::ListOddSteps(void) const
{
	const SPersonSteps*	psSteps;
	int32				iPerson;
	int32				i;

	for (i = 0; i < GT_Max * PAINTED_SIDES; i++)
	{
		for (iPerson = PN_None + 1; iPerson < PN_Max; iPerson++)
		{
			psSteps = &maaasSteps[iPerson][i / PAINTED_SIDES][i % PAINTED_SIDES];
			if (psSteps->szNote[0] != 0)
			{
				printf("%s %s %s: %s\n", gasPaintedPeople[iPerson].szName, gasPosePairs[GetGaitPose((EGait)(i / PAINTED_SIDES))].szName, GetSideName(i % PAINTED_SIDES != 0), psSteps->szNote);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const CPixels& CPaintedEveryone::GetStep(EPaintedPerson ePerson, EGait eGait, int32 iStep, bool bBack) const
{
	return maaasSteps[ePerson][eGait][bBack ? 1 : 0].ac[iStep - 1];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const CPixels& CPaintedEveryone::GetPose(EPaintedPerson ePerson, EFigurePose ePose, bool bBack) const
{
	return maasPoses[ePerson][bBack ? 1 : 0].ac[ePose];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MendPersonsLegs(EPaintedPerson ePerson, int32 iPart)
{
	EFigurePose	ePose;

	if (ePerson != PN_Executive)
	{
		if (iPart == 0)
		{
			MendTrousers(&mcPaintings, ePerson, &maasPoses[ePerson][1]);
		}
		return;
	}
	if (iPart < FP_Max)
	{
		if (!IsCutWhole((EFigurePose)iPart))
		{
			MendSeam(&maasPoses[ePerson][1].ac[iPart], (EFigurePose)iPart, 0);
		}
		return;
	}
	iPart -= FP_Max;
	ePose = GetGaitPose((EGait)(iPart / FIGURE_STEPS));
	MendSeam(&maaasSteps[ePerson][iPart / FIGURE_STEPS][1].ac[iPart % FIGURE_STEPS], ePose, iPart % FIGURE_STEPS + 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MendLegs(void)
{
	ForEveryone(&CPaintedEveryone::MendPersonsLegs, FP_Max + GT_Max * FIGURE_STEPS, PN_Whole);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::CutPersonsParts(EPaintedPerson ePerson, int32 iPart)
{
	CPartCutter	cCutter;
	SCutPerson*	psDest;
	EFigurePose	ePose;
	int32		iSide;
	int32		iFrame;
	int32		iStep;

	iSide = iPart / CUT_JOBS;
	iPart %= CUT_JOBS;
	cCutter.Init(&mcPaintings, ePerson, iSide != 0);
	for (iFrame = iPart * CUT_AT_ONCE; iFrame < Lesser(PERSON_FRAMES, (iPart + 1) * CUT_AT_ONCE); iFrame++)
	{
		ePose = GetFramePose(iFrame);
		if (IsOnlyHead(ePerson) && (ePose != FP_Standing))
		{
			continue;
		}
		iStep = GetFrameStep(iFrame);
		psDest = &maasCut[ePerson][iSide].as[iFrame];
		if (iStep != 0)
		{
			cCutter.CutStep(psDest, GetStep(ePerson, (ePose == FP_Running) ? GT_Run : GT_Walk, iStep, iSide != 0), ePose, iStep);
		}
		else if (!IsCutWhole(ePose))
		{
			cCutter.CutPose(psDest, GetPose(ePerson, ePose, iSide != 0), GetPaintedPose(ePerson, ePose));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::CutParts(void)
{
	ForEveryone(&CPaintedEveryone::CutPersonsParts, PAINTED_SIDES * CUT_JOBS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SCutPerson* CPaintedEveryone::GetCut(EPaintedPerson ePerson, int32 iFrame, bool bBack) const
{
	return &maasCut[ePerson][bBack ? 1 : 0].as[iFrame];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MakePersonsParts(EPaintedPerson ePerson, int32 iPart)
{
	CGameParts	cParts;
	SCutPerson*	psCut;
	EFigurePose	ePose;
	int32		iSide;
	int32		iFrame;
	int32		i;

	iSide = iPart / CUT_JOBS;
	iPart %= CUT_JOBS;
	cParts.Init(&mcPaintings, ePerson, iSide != 0);
	for (iFrame = iPart * CUT_AT_ONCE; iFrame < Lesser(PERSON_FRAMES, (iPart + 1) * CUT_AT_ONCE); iFrame++)
	{
		ePose = GetFramePose(iFrame);
		if (IsOnlyHead(ePerson) && (ePose != FP_Standing) && (ePose != FP_Lying))
		{
			continue;
		}
		psCut = &maasCut[ePerson][iSide].as[iFrame];
		if (IsCutWhole(ePose))
		{
			cParts.CutWhole(psCut, GetPose(ePerson, ePose, iSide != 0), ePose);
		}
		cParts.MakeFrame(&maasGame[ePerson][iSide].as[iFrame], psCut, GetPaintedPose(ePerson, ePose), GetFrameStep(iFrame), (ePose == FP_Standing) || (ePose == FP_Lying));
		for (i = 0; IsOnlyHead(ePerson) && (i < CP_Max); i++)
		{
			if (i != CP_Head)
			{
				maasGame[ePerson][iSide].as[iFrame].ac[i] = CGamePixels();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFigurePose CPaintedEveryone::GetPaintedPose(EPaintedPerson ePerson, EFigurePose ePose) const
{
	return ((ePose == FP_Sitting) && IsPaintedTurned(&mcPaintings, ePerson)) ? FP_SittingInLap : ePose;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MakePersonsTurned(EPaintedPerson ePerson, int32 iFace)
{
	const STurnedWay*	psWay;
	SGamePerson*		psDest;
	CPartCutter			cCutter;
	CGameParts			cParts;
	SCutPerson			asCut[2];
	CPixels				cSitting;
	int32				iWay;
	int32				i;

	if (!IsPaintedTurned(&mcPaintings, ePerson))
	{
		return;
	}
	iWay = gauiTurnedCells[iFace];
	psWay = &gasTurnedWays[iWay];
	psDest = &maasTurned[ePerson][iFace];
	cSitting = GetPaintedTurned(&mcPaintings, ePerson, iWay, true);
	cCutter.Init(&mcPaintings, ePerson, psWay->bBack, psWay->fTurn);
	cParts.Init(&mcPaintings, ePerson, psWay->bBack, psWay->fTurn);
	cCutter.CutTurned(&asCut[0], cSitting, FP_SittingInLap);
	cParts.MakeFrame(psDest->Get(FP_Sitting), &asCut[0], FP_SittingInLap, 0, true);
	psDest->Get(FP_Standing)->ac[CP_Head] = psDest->Get(FP_Sitting)->ac[CP_Head];
	psDest->Get(FP_Sitting)->ac[CP_Head] = CGamePixels();
	if (IsOnlyHead(ePerson))
	{
		for (i = 0; i < CP_Head; i++)
		{
			psDest->Get(FP_Sitting)->ac[i] = CGamePixels();
		}
		return;
	}
	cCutter.CutTurned(&asCut[1], SwapTurnedArms(&mcPaintings, ePerson, iWay, FP_SittingForward, FP_SittingInLap, cSitting), FP_SittingForward);
	cParts.MakeFrame(psDest->Get(FP_SittingForward), &asCut[1], FP_SittingForward, 0, false);
	MakeTurnedUp(psDest, ePerson, iWay);
	MendMohawk(&psDest->Get(FP_Standing)->ac[CP_Head], ePerson, iWay);
}


//////////////////////////////////////////////////////////////////////////
//
// Their top was filled in behind their head as it was painted here.  Where that was past the head that they're drawn with, what's outermost of
// it goes: a chin's shape in their jacket's colour.
//
//////////////////////////////////////////////////////////////////////////
//
// A sliver of a collar that stands up right beside their head.
//
//////////////////////////////////////////////////////////////////////////
//
// What isn't joined to the rest of them, as a cuff that shows past their head isn't, and a pixel that sticks out by itself.
//
//////////////////////////////////////////////////////////////////////////
static void RemoveSpecks(SGameFrame* psFrame, const CGamePixels& cHead)
{
	static const SPoint	asBeside[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
	SPoint				asFrom[CP_Max];
	CPointSet			cAll;
	CPointSet			cDone;
	CPointSet			cGone;
	CListOf<SPoint>		cPiece;
	int32				iBeside;
	int32				i;

	asFrom[CP_Legs] = {0, 0};
	asFrom[CP_Top] = psFrame->sJoints.sHips;
	asFrom[CP_Pack] = psFrame->sJoints.sHips;
	asFrom[CP_Head] = psFrame->sJoints.sHips + psFrame->sJoints.sHead;
	for (i = 0; i < CP_Max; i++)
	{
		for (const SPixelOf<SGamePaint>& s : (i == CP_Head) ? cHead : psFrame->ac[i])
		{
			cAll.Add(s.At() + asFrom[i]);
		}
	}
	for (const SPoint& s : cAll)
	{
		iBeside = 0;
		for (const SPoint& sWay : asBeside)
		{
			iBeside += cAll.Has(s + sWay);
		}
		if (iBeside <= 1)
		{
			cGone.Add(s);
		}
		if (cDone.Has(s))
		{
			continue;
		}
		cPiece = CListOf<SPoint>();
		cPiece.Add(s);
		cDone.Add(s);
		for (i = 0; i < (int32)cPiece.Num(); i++)
		{
			for (const SPoint& sWay : asBeside)
			{
				if (cAll.Has(cPiece[i] + sWay) && !cDone.Has(cPiece[i] + sWay))
				{
					cDone.Add(cPiece[i] + sWay);
					cPiece.Add(cPiece[i] + sWay);
				}
			}
		}
		if (cPiece.Num() < LOOSE_CUFF)
		{
			for (const SPoint& sPiece : cPiece)
			{
				cGone.Add(sPiece);
			}
		}
	}
	for (i = 0; i < CP_Head; i++)
	{
		psFrame->ac[i].RemoveIf([&](const SPixelOf<SGamePaint>& s) { return cGone.Has(s.At() + asFrom[i]); });
	}
}


//////////////////////////////////////////////////////////////////////////
static void TrimBesideHead(CGamePixels* pcPart, const SPoint& sHead, const CGamePixels& cHead)
{
	CPointSet		cSeen;
	CPointSet		cGone;
	int32			iLeft;
	int32			iRight;

	for (const SPixelOf<SGamePaint>& s : *pcPart)
	{
		if (cHead.Get(s.At() - sHead) == NULL)
		{
			cSeen.Add(s.At());
		}
	}
	for (const SPoint& s : cSeen)
	{
		for (iLeft = s.x; cSeen.Has({iLeft - 1, s.y}); iLeft--)
		{
		}
		for (iRight = s.x; cSeen.Has({iRight + 1, s.y}); iRight++)
		{
		}
		if ((s.y <= sHead.y + SLIVER_LOW) && (iRight - iLeft < SLIVER) && ((cHead.Get(SPoint{iLeft - 1, s.y} - sHead) != NULL) || (cHead.Get(SPoint{iRight + 1, s.y} - sHead) != NULL)))
		{
			cGone.Add(s);
		}
	}
	pcPart->RemoveIf([&](const SPixelOf<SGamePaint>& s) { return cGone.Has(s.At()); });
}


//////////////////////////////////////////////////////////////////////////
//
// What was filled in behind their head, and shows past a smaller one that somebody else has on this top, has the colours of what's painted beside it: from
// behind it could be the lit edge of a collar that's only in front.  It's never the shine on a pad, or a light, that's nearest.
//
//////////////////////////////////////////////////////////////////////////
static void PaintBehindHead(SGameFrame* psFrame, const CPartCutter& cCutter)
{
	CPixelMap<SGamePaint>	cPainted;
	const SGamePaint*		psNearest;
	CPointSet				cGone;
	SPoint					sHead;
	int32					iSum;
	int32					iSpread;

	sHead = psFrame->sJoints.sHead;
	iSum = 0;
	iSpread = 0;
	for (const SPixelOf<SGamePaint>& s : psFrame->ac[CP_Top])
	{
		if (!cCutter.IsOwnHead(s.At() - sHead))
		{
			cPainted.Set(s.At(), s.t);
			iSum += SumOf(s.t.sPaint);
			iSpread += Spread(s.t.sPaint);
		}
	}
	if (cPainted.IsEmpty())
	{
		return;
	}
	iSum /= (int32)cPainted.Num();
	iSpread /= (int32)cPainted.Num();
	auto	fIsShiny = [&](const SPixelOf<SGamePaint>& s) { return (SumOf(s.t.sPaint) > iSum * SHINY_SUM) || (Spread(s.t.sPaint) > iSpread + SHINY_SPREAD); };
	auto	fIsBeside = [&](const SPoint& s) { return (s.y < SHOULDER) && (cCutter.IsOwnHead(s + SPoint{-1, 0}) || cCutter.IsOwnHead(s + SPoint{1, 0}) || cCutter.IsOwnHead(s + SPoint{0, 1})); };
	cPainted.RemoveIf(fIsShiny);
	for (SPixelOf<SGamePaint>& s : psFrame->ac[CP_Top])
	{
		if (cCutter.IsOwnHead(s.At() - sHead) || (fIsBeside(s.At() - sHead) && fIsShiny(s)))
		{
			psNearest = GetNearest(cPainted, s.At(), FILL_FAR);
			if (psNearest != NULL)
			{
				s.t.sPaint = psNearest->sPaint;
				s.t.uiWhose = psNearest->uiWhose;
			}
			else if (fIsShiny(s))
			{
				cGone.Add(s.At());
			}
		}
	}
	psFrame->ac[CP_Top].RemoveIf([&](const SPixelOf<SGamePaint>& s) { return cGone.Has(s.At()); });
}


//////////////////////////////////////////////////////////////////////////
static void TrimBehindHead(SGameFrame* psFrame, const CPartCutter& cCutter, const CGamePixels& cHead)
{
	static const int32	aiWays[] = {-1, 1};
	CPointSet			cPast;
	CPointSet			cOuter;
	CGamePixels*		pcTop;
	SPoint				sHead;
	int32				iAway;
	bool				bInside;

	pcTop = &psFrame->ac[CP_Top];
	sHead = psFrame->sJoints.sHead;
	for (const SPixelOf<SGamePaint>& s : *pcTop)
	{
		if (cCutter.IsOwnHead(s.At() - sHead) && (cHead.Get(s.At() - sHead) == NULL))
		{
			cPast.Add(s.At());
		}
	}
	for (const SPoint& s : cPast)
	{
		for (int32 iWay : aiWays)
		{
			bInside = false;
			for (iAway = iWay; abs(iAway) <= MOST_PAST; iAway += iWay)
			{
				bInside = bInside || (cHead.Get(s + SPoint{iAway, 0} - sHead) != NULL) || ((pcTop->Get(s + SPoint{iAway, 0}) != NULL) && !cPast.Has(s + SPoint{iAway, 0}));
			}
			if (!bInside)
			{
				cOuter.Add(s);
			}
		}
	}
	pcTop->RemoveIf([&](const SPixelOf<SGamePaint>& s) { return cOuter.Has(s.At()); });
}


//////////////////////////////////////////////////////////////////////////
//
// A hand that hung over somebody's towel was cut out with it.  A leg never has any of the towel under it, and what has is painted as the
// towel beside it is.
//
//////////////////////////////////////////////////////////////////////////
static void CleanTowel(SGameFrame* psFrame)
{
	CPixelMap<SGamePaint>	cTowel;
	const SGamePaint*		psNearest;
	int32					y;

	for (const SPixelOf<SGamePaint>& s : psFrame->ac[CP_Legs])
	{
		if ((s.t.uiWhose == PW_Own) && (s.t.sPaint.b > s.t.sPaint.r) && (SumOf(s.t.sPaint) > TOWEL_DARK))
		{
			cTowel.Set(s.At(), s.t);
		}
	}
	for (SPixelOf<SGamePaint>& s : psFrame->ac[CP_Legs])
	{
		if ((s.t.uiWhose != PW_Skin) && (s.t.sPaint.r <= s.t.sPaint.b))
		{
			continue;
		}
		for (y = 1; y <= TOWEL_LONG; y++)
		{
			if (cTowel.Get({s.x, s.y + y}) != NULL)
			{
				psNearest = GetNearest(cTowel, s.At(), FILL_FAR);
				psNearest = (psNearest == NULL) ? cTowel.Get({s.x, s.y + y}) : psNearest;
				s.t.sPaint = psNearest->sPaint;
				s.t.uiWhose = PW_Own;
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bit of a hand or a cuff that was painted over their thighs isn't any colour that their legs are when they stand.
//
//////////////////////////////////////////////////////////////////////////
static void CleanThighs(SGameFrame* psFrame, const CGamePixels& cStanding)
{
	const SGamePaint*	psNearest;
	int32				iBest;
	int32				i;

	for (SPixelOf<SGamePaint>& s : psFrame->ac[CP_Legs])
	{
		if (s.y > psFrame->sJoints.sHips.y + THIGH)
		{
			continue;
		}
		iBest = 0x7fffffff;
		psNearest = NULL;
		for (const SPixelOf<SGamePaint>& sOther : cStanding)
		{
			i = Far(s.t.sPaint, sOther.t.sPaint);
			if ((sOther.y <= psFrame->sJoints.sHips.y + THIGH) && (i < iBest))
			{
				iBest = i;
				psNearest = &sOther.t;
			}
		}
		if ((psNearest != NULL) && (iBest > OFF_THIGH))
		{
			s.t.sPaint = psNearest->sPaint;
			s.t.uiWhose = psNearest->uiWhose;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shade on bare legs may be nearer to some red cloth of theirs than to any skin that their figure has.  Only one of those who go
// bare legged wears anything red so low.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBareLegged(EPaintedPerson ePerson)
{
	const char*	szLegs;

	szLegs = gasPaintedPeople[ePerson].szLegs;
	return (szLegs != NULL) && ((strcmp(szLegs, "sandals") == 0) || (strcmp(szLegs, "bare") == 0)) && (ePerson != PN_Robewoman);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void BareLegs(CGamePixels* pcLegs)
{
	for (SPixelOf<SGamePaint>& s : *pcLegs)
	{
		if ((s.t.uiWhose == PW_Own) && (s.t.sPaint.r > s.t.sPaint.g + 20) && (s.t.sPaint.g >= s.t.sPaint.b - 10))
		{
			s.t.uiWhose = PW_Skin;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For the gang's woman whose skin's as brown as her jacket.  From behind it's her collar that's by her head, and none of her skin.
//
//////////////////////////////////////////////////////////////////////////
static void CoverNeck(SGameFrame* psFrame)
{
	CPixelMap<SGamePaint>	cJacket;
	const SGamePaint*		psNearest;
	SPoint					sHead;
	SPoint					sAway;

	sHead = psFrame->sJoints.sHead;
	for (const SPixelOf<SGamePaint>& s : psFrame->ac[CP_Top])
	{
		if ((s.t.uiWhose == PW_Own) && (Spread(s.t.sPaint) < SHINY_SPREAD) && (SumOf(s.t.sPaint) > JACKET_DARK))
		{
			cJacket.Set(s.At(), s.t);
		}
	}
	for (SPixelOf<SGamePaint>& s : psFrame->ac[CP_Top])
	{
		sAway = s.At() - sHead;
		if ((s.t.uiWhose == PW_Skin) && (abs(sAway.x) <= COLLAR_WIDE) && (sAway.y >= -COLLAR_HIGH) && (sAway.y <= COLLAR_LOW))
		{
			psNearest = GetNearest(cJacket, s.At(), FILL_FAR);
			if (psNearest != NULL)
			{
				s.t.uiWhose = PW_Own;
				s.t.sPaint = psNearest->sPaint;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From behind, their back was filled in under their towel as they stand and hold something, and it showed through as they walked.  It goes
// no further than the edge of the towel.
//
//////////////////////////////////////////////////////////////////////////
static void EndAtTowel(SGameFrame* psFrame)
{
	CPixelMap<int32>	cEdges;
	const int32*		piEdge;
	SPoint				sHips;

	sHips = psFrame->sJoints.sHips;
	for (const SPixelOf<SGamePaint>& s : psFrame->ac[CP_Legs])
	{
		if ((s.t.uiWhose == PW_Own) && (s.t.sPaint.b > s.t.sPaint.r) && (SumOf(s.t.sPaint) > TOWEL_DARK))
		{
			piEdge = cEdges.Get({s.x, 0});
			cEdges.Set({s.x, 0}, (piEdge == NULL) ? s.y : Lesser(*piEdge, s.y));
		}
	}
	psFrame->ac[CP_Top].RemoveIf([&](const SPixelOf<SGamePaint>& s)
	{
		piEdge = cEdges.Get({s.x + sHips.x, 0});
		return (s.t.uiWhose == PW_Skin) && (piEdge != NULL) && (s.y + sHips.y > *piEdge);
	});
}


//////////////////////////////////////////////////////////////////////////
//
// The head that they stand with is the one that they have in everything.
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MakeTurnedFrame(SGamePerson* psDest, EPaintedPerson ePerson, int32 iWay, EFigurePose ePose, int32 iStep, const CPixels& cPixels)
{
	const STurnedWay*	psWay;
	CPartCutter			cCutter;
	CGameParts			cParts;
	SCutPerson			sCut;
	CGamePixels			cHead;

	psWay = &gasTurnedWays[iWay];
	cHead = psDest->Get(FP_Standing)->ac[CP_Head];
	cCutter.Init(&mcPaintings, ePerson, psWay->bBack, psWay->fTurn);
	cParts.Init(&mcPaintings, ePerson, psWay->bBack, psWay->fTurn);
	cCutter.CutTurned(&sCut, cPixels, ePose, Greater(0, iStep - 1));
	*psDest->Get(ePose, iStep) = SGameFrame();
	cParts.MakeFrame(psDest->Get(ePose, iStep), &sCut, ePose, iStep, ePose == FP_Standing);
	if ((ePose == FP_Standing) && (iWay < FIGURE_SIDES))
	{
		//Which was mended already.
		psDest->Get(FP_Standing)->ac[CP_Head] = cHead;
	}
	if (IsBareLegged(ePerson))
	{
		BareLegs(&psDest->Get(ePose, iStep)->ac[CP_Legs]);
	}
	if ((ePerson == PN_Gangwoman2) && psWay->bBack)
	{
		CoverNeck(psDest->Get(ePose, iStep));
	}
	if (gasPaintedPeople[ePerson].Is(PG_Bather) && psWay->bBack && (ePose == FP_StandingForward))
	{
		EndAtTowel(psDest->Get(ePose, iStep));
	}
	for (ECutPart ePart : {CP_Top, CP_Pack})
	{
		psDest->Get(ePose, iStep)->ac[ePart].RemoveIf([&](const SPixelOf<SGamePaint>& s) { return cCutter.IsSwungHair(s.At() - psDest->Get(ePose, iStep)->sJoints.sHead); });
	}
	TrimBehindHead(psDest->Get(ePose, iStep), cCutter, psDest->Get(FP_Standing)->ac[CP_Head]);
	for (ECutPart ePart : {CP_Top, CP_Pack})
	{
		TrimBesideHead(&psDest->Get(ePose, iStep)->ac[ePart], psDest->Get(ePose, iStep)->sJoints.sHead, psDest->Get(FP_Standing)->ac[CP_Head]);
	}
	PaintBehindHead(psDest->Get(ePose, iStep), cCutter);
	RemoveSpecks(psDest->Get(ePose, iStep), psDest->Get(FP_Standing)->ac[CP_Head]);
	if (iStep != 0)
	{
		if (gasPaintedPeople[ePerson].Is(PG_Bather))
		{
			CleanTowel(psDest->Get(ePose, iStep));
		}
		else
		{
			CleanThighs(psDest->Get(ePose, iStep), psDest->Get(FP_Standing)->ac[CP_Legs]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An arm that hung down was cut out with their legs where it was over them.  It isn't there when they stand on those legs with their arms
// up, so whatever's past the legs that they were painted holding something with is their top's.
//
//////////////////////////////////////////////////////////////////////////
static void ReturnArm(SGameFrame* psStanding, const CGamePixels& cHolding)
{
	CPointSet		cArm;
	CPointSet		cBeside;
	CGamePixels*	pcLegs;
	bool			bPast;
	int32			x;
	int32			y;

	pcLegs = &psStanding->ac[CP_Legs];
	if (cHolding.IsEmpty())
	{
		return;
	}
	for (const SPixelOf<SGamePaint>& s : *pcLegs)
	{
		if ((s.y > psStanding->sJoints.sHips.y + THIGH) || (cHolding.Get(s.At()) != NULL))
		{
			continue;
		}
		bPast = true;
		for (y = -1; y <= 1; y++)
		{
			for (x = -1; x <= 1; x++)
			{
				bPast = bPast && (cHolding.Get(s.x + x, s.y + y) == NULL);
			}
		}
		(bPast ? cArm : cBeside).Add(s.At());
	}
	for (const SPoint& s : cBeside)
	{
		for (x = -1; x <= 1; x++)
		{
			if (cArm.Has(s + SPoint{x, 0}))
			{
				cArm.Add(s);
				break;
			}
		}
	}
	for (const SPoint& s : cArm)
	{
		if (psStanding->ac[CP_Top].Get(s - psStanding->sJoints.sHips) == NULL)
		{
			psStanding->ac[CP_Top].Set(s - psStanding->sJoints.sHips, *pcLegs->Get(s));
		}
		pcLegs->Remove(s);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever carries something as they go has the top that they stand and hold it with, and stands on the legs that they do without it.
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MakeTurnedUp(SGamePerson* psDest, EPaintedPerson ePerson, int32 iWay)
{
	static const EFigurePose	aaeSteps[][2] = {{FP_Walking, FP_WalkingForward}, {FP_Running, FP_RunningForward}};
	CPixels						cStanding;
	int32						iStep;

	if (!IsTurnedPose(&mcPaintings, ePerson, iWay, FP_StandingForward, 0))
	{
		return;
	}
	if (IsTurnedPose(&mcPaintings, ePerson, iWay, FP_Standing, 0))
	{
		cStanding = GetTurnedPose(&mcPaintings, ePerson, iWay, FP_Standing, 0);
		MakeTurnedFrame(psDest, ePerson, iWay, FP_Standing, 0, cStanding);
	}
	for (EFigurePose ePose : gaeHeldOut)
	{
		if (IsTurnedPose(&mcPaintings, ePerson, iWay, ePose, 0))
		{
			MakeTurnedFrame(psDest, ePerson, iWay, ePose, 0, GetTurnedPose(&mcPaintings, ePerson, iWay, ePose, 0));
		}
		else if (!cStanding.IsEmpty())
		{
			MakeTurnedFrame(psDest, ePerson, iWay, ePose, 0, SwapTurnedArms(&mcPaintings, ePerson, iWay, ePose, FP_Standing, cStanding));
		}
		if (ePose == FP_StandingForward)
		{
			ReturnArm(psDest->Get(FP_Standing), psDest->Get(ePose)->ac[CP_Legs]);
		}
		LendPose(psDest, ePose, FP_Standing, true);
	}
	for (const EFigurePose* aeSteps : aaeSteps)
	{
		if (!IsTurnedPose(&mcPaintings, ePerson, iWay, aeSteps[0], 1))
		{
			continue;
		}
		for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
		{
			MakeTurnedFrame(psDest, ePerson, iWay, aeSteps[0], iStep, GetTurnedPose(&mcPaintings, ePerson, iWay, aeSteps[0], iStep));
		}
		LendPose(psDest, aeSteps[1], FP_StandingForward, false);
	}
	LendPose(psDest, FP_WalkingGunLow, FP_StandingGunLow, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MakeTurned(void)
{
	ForEveryone(&CPaintedEveryone::MakePersonsTurned, TURNED_FACES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::LendPersonsPoses(EPaintedPerson ePerson, int32 iSide)
{
	LendPoses(&maasGame[ePerson][iSide], ePerson, iSide != 0, IsPaintedTurned(&mcPaintings, ePerson));
	MakeTurnedUp(&maasGame[ePerson][iSide], ePerson, iSide);		//For whoever borrows from them.

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MakeParts(void)
{
	ForEveryone(&CPaintedEveryone::MakePersonsParts, PAINTED_SIDES * CUT_JOBS);
	ForEveryone(&CPaintedEveryone::LendPersonsPoses, PAINTED_SIDES, PN_Whole);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MendPersonsParts(EPaintedPerson ePerson, int32 iPart)
{
	CPartMender	cMender;

	cMender.Init(ePerson, &maasGame[ePerson][0], &maasGame[ePerson][1]);
	cMender.Mend(maacNecks[gasPaintedPeople[ePerson].eBuild], maacHung[gasPaintedPeople[ePerson].eBuild], maacBacks[ePerson]);
	cMender.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// By the nearest back that anybody of their build has, from behind.
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::HangPersonsHair(EPaintedPerson ePerson)
{
	CNearMap		cNearest;
	const int32*	piWas;
	int32			iOther;

	for (iOther = PN_None + 1; iOther < PN_Max; iOther++)
	{
		if (gasPaintedPeople[iOther].eBuild != gasPaintedPeople[ePerson].eBuild)
		{
			continue;
		}
		for (const SPixelOf<int32>& s : maacBacks[iOther][1])
		{
			piWas = cNearest.Get(s.At());
			cNearest.Set(s.At(), Greater((piWas == NULL) ? NOT_NEAR : *piWas, s.t));
		}
	}
	HangHair(&maasGame[ePerson][1].Get(FP_Standing)->ac[CP_Head], cNearest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MendParts(void)
{
	int32	iPerson;
	int32	i;

	for (i = 0; i < PN_Max * PAINTED_SIDES; i++)
	{
		iPerson = i / PAINTED_SIDES;
		for (const SPixelOf<SGamePaint>& s : maasGame[iPerson][i % PAINTED_SIDES].Get(FP_Standing)->ac[CP_Head])
		{
			if (s.y >= 1)
			{
				maacHung[gasPaintedPeople[iPerson].eBuild][i % PAINTED_SIDES].Add(s.At());
				if (!gasPaintedPeople[iPerson].Is(PG_LongHair) && !IsOnlyHead((EPaintedPerson)iPerson))
				{
					maacNecks[gasPaintedPeople[iPerson].eBuild][i % PAINTED_SIDES].Add(s.At());
				}
			}
		}
	}
	ForEveryone(&CPaintedEveryone::MendPersonsParts, 1, PN_Whole);
	for (iPerson = PN_None + 1; iPerson < PN_Max; iPerson++)
	{
		HangPersonsHair((EPaintedPerson)iPerson);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The gangs' men were painted with heads that are smaller than anybody's, and with their collar cut out along with them.  There they've the head
// of somebody whose hair's the same, in their own skin and hair.
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::LendHeads(void)
{
	static const SLentHead	asLent[] =
	{
		{PN_Gangman, PN_Punk, HEAD_BEHIND}, {PN_Gangman, PN_Punk, 1}, {PN_Gangman, PN_Punk, 2}, {PN_Gangman, PN_Punk, 3},
		{PN_Gangman2, PN_Bruiser, HEAD_BEHIND}, {PN_Gangman2, PN_Bruiser, 0}, {PN_Gangman2, PN_Bruiser, 1}, {PN_Gangman2, PN_Bruiser, 2}, {PN_Gangman2, PN_Bruiser, 3},
	};
	SGamePerson*	psTo;
	SGamePerson*	psFrom;

	for (const SLentHead& s : asLent)
	{
		psTo = (s.iFace == HEAD_BEHIND) ? &maasGame[s.ePerson][1] : &maasTurned[s.ePerson][s.iFace];
		psFrom = (s.iFace == HEAD_BEHIND) ? &maasGame[s.eFrom][1] : &maasTurned[s.eFrom][s.iFace];
		psTo->Get(FP_Standing)->ac[CP_Head] = DyeHead(psFrom->Get(FP_Standing)->ac[CP_Head], s.eFrom, s.ePerson);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MendHeads(void)
{
	CHeadMender	cMender;

	cMender.Init(&mcPaintings, maasGame);
	cMender.Mend();
	LendHeads();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MendPersonsPoses(EPaintedPerson ePerson, int32 iSide)
{
	CPoseMender	cMender;

	cMender.Init(ePerson, iSide != 0, &maasGame[ePerson][iSide]);
	cMender.Mend();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MendPoses(void)
{
	ForEveryone(&CPaintedEveryone::MendPersonsPoses, PAINTED_SIDES, PN_Whole);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// A hand that hangs from nothing: its arm was cut out with the legs that were there before.
//
//////////////////////////////////////////////////////////////////////////
static void RemoveLooseHands(CGamePixels* pcTop)
{
	CListOf<CPointSet>	cPieces;
	bool				bHand;
	size				ui;

	cPieces = SortedPieces(pcTop->GetPoints());
	for (ui = 0; ui + 1 < cPieces.Num(); ui++)
	{
		bHand = true;
		for (const SPoint& s : cPieces[ui])
		{
			bHand = bHand && (pcTop->Get(s)->uiWhose == PW_Skin);
		}
		if (bHand)
		{
			pcTop->RemoveIf([&](const SPixelOf<SGamePaint>& s) { return cPieces[ui].Has(s.At()); });
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever works on their feet does it on the legs that they stand on.  Theirs were cut from older paintings, with their feet well apart and turned out.
//
//////////////////////////////////////////////////////////////////////////
static void StandToWork(SGamePerson* psPerson)
{
	int32	i;

	for (i = FP_Standing + 1; i < FP_Max; i++)
	{
		if (gasPosePairs[i].eLegs == LP_Standing)
		{
			LendPose(psPerson, (EFigurePose)i, FP_Standing, true);
			RemoveLooseHands(&psPerson->Get((EFigurePose)i)->ac[CP_Top]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MakePersonsUp(EPaintedPerson ePerson, int32 iSide)
{
	MakeTurnedUp(&maasGame[ePerson][iSide], ePerson, iSide);
	StandToWork(&maasGame[ePerson][iSide]);
}


//////////////////////////////////////////////////////////////////////////
//
// After everything's mended, as they were painted right all the way round.
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MakeUp(void)
{
	ForEveryone(&CPaintedEveryone::MakePersonsUp, PAINTED_SIDES, PN_Whole);
}


//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::CutPacks(void)
{
	CPackPainter	cPainter;
	int32			i;

	for (i = 0; i < PAINTED_PACKS * PAINTED_SIDES; i++)
	{
		cPainter.Init(&mcPaintings, &gasPaintedPacks[i / PAINTED_SIDES], maasGame);
		cPainter.Cut(&maasPacks[i / PAINTED_SIDES][i % PAINTED_SIDES], i % PAINTED_SIDES != 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::MakeCut(void)
{
	CutPoses();
	CleanSteps();
	MendLegs();
	CutParts();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedEveryone::Make(bool bMended)
{
	MakeCut();
	MakeParts();
	MakeTurned();
	CutPacks();
	if (bMended)
	{
		MendParts();
		MendHeads();
		MendPoses();
	}
	MakeUp();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPaintedEveryone::SaveSheets(const CPaintingSheets& cSheets) const
{
	CSheet	cSheet;
	bool	bResult;

	bResult = true;
	for (const SPaintingSheet& s : cSheets)
	{
		DrawPaintingSheet(&cSheet, &s, (s.ePerson == PN_None) ? 0 : GetFaceBright(&mcPaintings, s.ePerson));
		bResult = SavePaintingSheet(&cSheet, &s) && bResult;
		cSheet.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPaintedEveryone::Write(void)
{
	CPaintingSheets	cSheets;
	CPaintingSheets	cTurned;
	int32			i;
	bool			bResult;

	for (i = PN_None + 1; i < PN_Max; i++)
	{
		cSheets.Add({(EPaintedPerson)i, NULL, FIGURE_SIDES, {&maasGame[i][0], &maasGame[i][1]}});
		if (IsPaintedTurned(&mcPaintings, (EPaintedPerson)i))
		{
			cTurned.Add({(EPaintedPerson)i, NULL, TURNED_FACES, {&maasTurned[i][0], &maasTurned[i][1], &maasTurned[i][2], &maasTurned[i][3]}});
		}
	}
	for (i = 0; i < PAINTED_PACKS; i++)
	{
		cSheets.Add({PN_None, &gasPaintedPacks[i], FIGURE_SIDES, {&maasPacks[i][0], &maasPacks[i][1]}});
	}
	bResult = SaveSheets(cSheets);
	bResult = SaveSheets(cTurned) && bResult;
	return WritePaintingTables(cSheets) && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PaintEveryone(int iArguments, char** aszArguments)
{
	CPaintedEveryone*	pcEveryone;
	bool				bResult;

	pcEveryone = new CPaintedEveryone;
	bResult = pcEveryone->Init();
	if (bResult)
	{
		pcEveryone->Make(true);
		pcEveryone->ListOddSteps();
		bResult = pcEveryone->Write();
	}
	pcEveryone->Kill();
	delete pcEveryone;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SGamePerson (*CPaintedEveryone::GetGame(void))[PAINTED_SIDES]
{
	return maasGame;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SGamePerson* CPaintedEveryone::GetPack(int32 iPack, bool bBack) const
{
	return &maasPacks[iPack][bBack ? 1 : 0];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const CPaintings* CPaintedEveryone::GetPaintings(void) const
{
	return &mcPaintings;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SGamePerson* CPaintedEveryone::GetGame(EPaintedPerson ePerson, bool bBack)
{
	return &maasGame[ePerson][bBack ? 1 : 0];
}

