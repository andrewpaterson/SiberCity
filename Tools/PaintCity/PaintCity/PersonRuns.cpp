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
#include "SiberCityLib/CityLayout.h"
#include "PersonRuns.h"
#include "PythonMath.h"


#define LEGS_ROWS		22			//Up from the lowest.
#define TOP_FROM		2			//Rows of the top that are compared, from the head's joint.
#define TOP_TO			17
#define ODD_LEGS		.66			//Of a guide's outline: less is worth a look.
#define ODD_TOP			.8
#define NUM_SPOILT(a)	(sizeof(a) / sizeof(SSpoiltStep))


//A picture that isn't used.
struct SSpoiltStep
{
	EPaintedPerson	ePerson;
	int32			iSheet;
	int32			iStep;
};


//Runs whose tops aren't: a box, a bag or a sign that's missing, or cloth of another colour.
static const SSpoiltStep	gasSpoilt[] =
{
	{PN_Mechanic, 0, 1}, {PN_Mechanic, 0, 2}, {PN_Mechanic, 0, 3}, {PN_Mechanic, 0, 4}, {PN_Loader, 1, 8}, {PN_Loader, 4, 1}, {PN_Loader, 4, 2}, {PN_Loader, 4, 8}, {PN_Gangwoman, 4, 1},
	{PN_Schoolchild, 4, 1}, {PN_Grandmother, 0, 1}, {PN_Grandmother, 0, 2}, {PN_Grandmother, 0, 3}, {PN_Grandmother, 0, 4}, {PN_Grandmother, 1, 8}, {PN_Docker, 0, 1}, {PN_Docker, 0, 4}, {PN_Docker, 1, 8},
};


//And those whose legs aren't.
static const SSpoiltStep	gasLame[] = {{PN_Schoolchild, 2, 1}, {PN_Schoolchild, 4, 1}};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsSpoilt(const SSpoiltStep* asSpoilt, size uiNum, EPaintedPerson ePerson, const SPaintedStep& sStep)
{
	size	ui;

	for (ui = 0; ui < uiNum; ui++)
	{
		if ((asSpoilt[ui].ePerson == ePerson) && (asSpoilt[ui].iSheet == sStep.iSheet) && (asSpoilt[ui].iStep == sStep.iStep))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// In a towel, or in nothing, the figure does as it is.
//
//////////////////////////////////////////////////////////////////////////
CTakes FindStepTakes(const CPaintings* pcPaintings, EPaintedPerson ePerson, EGait eGait, bool bBack, int32 iSheet)
{
	CTakes			cTakes;
	const CPixels*	pcGuide;
	char			szName[PAINTING_NAME];

	snprintf(szName, PAINTING_NAME, "painted/%s %s %s %d", gasPaintedPeople[ePerson].szName, (eGait == GT_Run) ? "run" : "walk", GetSideName(bBack), (int)iSheet);
	if (!gasPaintedPeople[ePerson].Is(PG_Bather))
	{
		return pcPaintings->FindTakes(szName, false);
	}
	if ((eGait == GT_Run) && bBack)
	{
		snprintf(szName, PAINTING_NAME, "guides/%s run back %d", gasPaintedPeople[ePerson].szName, (int)iSheet);
		pcGuide = pcPaintings->Find(szName);
		if (pcGuide != NULL)
		{
			cTakes.Add(pcGuide);
		}
	}
	return cTakes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool HasPaintedSteps(const CPaintings* pcPaintings, EPaintedPerson ePerson, EGait eGait, bool bBack)
{
	return !FindStepTakes(pcPaintings, ePerson, eGait, bBack, 0).IsEmpty() && !FindStepTakes(pcPaintings, ePerson, eGait, bBack, 1).IsEmpty();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedSteps::DrawGuides(void)
{
	SDrawnPerson	sDrawn;
	int32			i;

	for (i = 0; i < FIGURE_STEPS; i++)
	{
		sDrawn = DrawHeaded(mePerson, GetGaitPose(meGait), i, mbBack, mcHead);
		masJoints[i] = GetHeadJoint(mePerson, GetGaitPose(meGait), i, mbBack);
		masGuides[i].cPixels = sDrawn.cPixels.Move(-masJoints[i].x, -masJoints[i].y);
		masGuides[i].cSlots = sDrawn.cSlots.Move(-masJoints[i].x, -masJoints[i].y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedSteps::Init(const CPaintings* pcPaintings, EPaintedPerson ePerson, EGait eGait, bool bBack)
{
	size	ui;

	mpcPaintings = pcPaintings;
	mePerson = ePerson;
	meGait = eGait;
	mbBack = bBack;
	mcPalette = GetPalette(pcPaintings, ePerson);
	mcHead = GetHead(pcPaintings, ePerson, bBack);
	DrawGuides();
	for (const SPaintedPlace& sPlace : (eGait == GT_Run) ? pcPaintings->mcRuns : pcPaintings->macWalks[bBack ? 1 : 0])
	{
		if (sPlace.ePerson == ePerson)
		{
			TakeSheet(sPlace);
		}
	}
	for (ui = 0; ui < mcPainted.Num(); ui++)
	{
		ScoreStep(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the head's joint, and moved to where its head is the finished one's place.
//
//////////////////////////////////////////////////////////////////////////
CPixels CPaintedSteps::PutByHead(const CPixels& cPixels) const
{
	SPoint	sBest;
	float64	fBest;
	float64	fCost;
	int32	iCost;
	int32	x;
	int32	y;

	sBest = {0, 0};
	fBest = 1e30;
	for (x = -3; x <= 3; x++)
	{
		for (y = -3; y <= 3; y++)
		{
			iCost = 0;
			for (const SPixelOf<SPaint>& s : mcHead)
			{
				iCost += Far(cPixels.Get(s.x + x, s.y + y), &s.t);
			}
			fCost = (float64)iCost / mcHead.Num() + 4 * (abs(x) + abs(y));
			if (fCost < fBest)
			{
				fBest = fCost;
				sBest = {x, y};
			}
		}
	}
	return cPixels.Move(-sBest.x, -sBest.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedSteps::TakeSheet(const SPaintedPlace& sPlace)
{
	CPixels	cPixels;
	SPoint	sJoint;

	sJoint = masJoints[sPlace.iStep - 1];
	for (const CPixels* pcTake : FindStepTakes(mpcPaintings, mePerson, meGait, mbBack, sPlace.iSheet))
	{
		cPixels = SplitCells(*pcTake).ac[sPlace.iCell];
		if (!cPixels.IsEmpty())
		{
			Clean(&cPixels);
			mcPainted.Add({sPlace.iStep, sPlace.iSheet, PutByHead(cPixels.Move(sPlace.iLeft - sJoint.x, sPlace.iUp - sJoint.y))});
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of what's in either, how much is in both.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetShared(const CPointSet& a, const CPointSet& b)
{
	int32	iBoth;

	iBoth = (int32)a.NumBoth(b);
	return (float64)iBoth / Greater(1, (int32)a.Num() + (int32)b.Num() - iBoth);
}


//////////////////////////////////////////////////////////////////////////
//
// How much of the legs' outline agrees with the guide's.
//
//////////////////////////////////////////////////////////////////////////
float64 CPaintedSteps::ScoreLegs(int32 iStep, const CPixels& cPixels) const
{
	const CPixels*	pcGuide;
	CPointSet		cGuide;
	CPointSet		cPainted;
	float64			fBest;
	int32			yFrom;
	int32			x;
	int32			y;

	pcGuide = &masGuides[iStep - 1].cPixels;
	yFrom = pcGuide->GetLow() - LEGS_ROWS;
	for (const SPixelOf<SPaint>& s : *pcGuide)
	{
		if (s.y > yFrom)
		{
			cGuide.Add(s.At());
		}
	}
	fBest = 0;
	for (x = -1; x <= 1; x++)
	{
		for (y = -1; y <= 1; y++)
		{
			cPainted = CPointSet();
			for (const SPixelOf<SPaint>& s : cPixels)
			{
				if (s.y + y > yFrom)
				{
					cPainted.Add(s.x + x, s.y + y);
				}
			}
			fBest = PyGreater(fBest, GetShared(cGuide, cPainted));
		}
	}
	return fBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The rows of a top, moved to one side.
//
//////////////////////////////////////////////////////////////////////////
static CPointSet GetTopRows(const CPixels& cPixels, int32 x)
{
	CPointSet	cRows;

	for (const SPixelOf<SPaint>& s : cPixels)
	{
		if ((TOP_FROM <= s.y) && (s.y <= TOP_TO))
		{
			cRows.Add(s.x + x, s.y);
		}
	}
	return cRows;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetHueOff(const SPaint& a, const SPaint& b)
{
	int32	iA;
	int32	iB;

	iA = SumOf(a) + 30;
	iB = SumOf(b) + 30;
	return fabs((float64)a.r / iA - (float64)b.r / iB) + fabs((float64)a.g / iA - (float64)b.g / iB) + fabs((float64)a.b / iA - (float64)b.b / iB);
}


//////////////////////////////////////////////////////////////////////////
//
// How well a picture's top keeps to the guide's, from the head's joint: its outline, its colours, and whether the pack's
// there.
//
//////////////////////////////////////////////////////////////////////////
SStepScore CPaintedSteps::ScoreTop(int32 iStep, const CPixels& cPixels) const
{
	const SDrawnPerson*	psGuide;
	const SPaint*		psGuidePaint;
	const SPaint*		psPaint;
	const uint8*		puiSlot;
	CPointSet			cGuide;
	SPaint				sNone;
	float64				fOutline;
	float64				fHue;
	float64				fPack;
	int32				iPack;
	int32				iTop;
	int32				x;

	psGuide = &masGuides[iStep - 1];
	cGuide = GetTopRows(psGuide->cPixels, 0);
	fOutline = 0;
	for (x = -1; x <= 1; x++)
	{
		fOutline = PyGreater(fOutline, GetShared(cGuide, GetTopRows(cPixels, x)));
	}
	fHue = 0;
	iTop = 0;
	for (const SPoint& s : cGuide)
	{
		puiSlot = psGuide->cSlots.Get(s);
		psPaint = cPixels.Get(s);
		psGuidePaint = psGuide->cPixels.Get(s);
		if ((psPaint != NULL) && (puiSlot != NULL) && (*puiSlot == WS_Top) && (MostOf(*psGuidePaint) > 30))
		{
			fHue += PyLesser(1, 3 * GetHueOff(*psGuidePaint, *psPaint));
			iTop++;
		}
	}
	sNone = Rgb(0, 0, 0);
	iPack = 0;
	fPack = 0;
	for (const SPixelOf<SPaint>& s : psGuide->cPixels)
	{
		puiSlot = psGuide->cSlots.Get(s.At());
		if ((puiSlot != NULL) && (*puiSlot == WS_Pack) && (MostOf(s.t) > 30))
		{
			psPaint = cPixels.Get(s.At());
			fPack += Lesser(150, Off(s.t, (psPaint == NULL) ? sNone : *psPaint));
			iPack++;
		}
	}
	fPack = (iPack > 12) ? fPack / iPack / 150 : 0;
	return {fOutline - .5 * (fHue / Greater(1, iTop)) - .5 * fPack, fOutline, 0};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedSteps::ScoreStep(size uiPainted)
{
	const SPaintedStep*	psStep;
	SStepScore			sTop;
	float64				fLegs;
	int32				iOther;

	psStep = &mcPainted[uiPainted];
	if ((meGait == GT_Walk) || !IsSpoilt(gasLame, NUM_SPOILT(gasLame), mePerson, *psStep))
	{
		fLegs = ScoreLegs(psStep->iStep, psStep->cPixels);
		macLegs[psStep->iStep - 1].Add({fLegs, fLegs, uiPainted});
		if ((meGait == GT_Walk) && ((psStep->iStep == 3) || (psStep->iStep == 7)))
		{
			//One foot passes the other in the third of a walk and in the seventh, and either will do for both.
			iOther = 10 - psStep->iStep;
			fLegs = ScoreLegs(iOther, psStep->cPixels) - .1;
			macLegs[iOther - 1].Add({fLegs, fLegs, uiPainted});
		}
	}
	if ((meGait == GT_Run) && IsSpoilt(gasSpoilt, NUM_SPOILT(gasSpoilt), mePerson, *psStep))
	{
		return;
	}
	//The arms swing back the way they came, so the pictures on either side of the fifth have the same ones.
	sTop = ScoreTop(psStep->iStep, psStep->cPixels);
	sTop.uiPainted = uiPainted;
	macTops[psStep->iStep - 1].Add(sTop);
	iOther = 10 - psStep->iStep;
	if ((psStep->iStep > 1) && (iOther != psStep->iStep))
	{
		macTops[iOther - 1].Add(sTop);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const SStepScore* FindBestScore(const CListOf<SStepScore>& cScores)
{
	const SStepScore*	psBest;

	psBest = &cScores[0];
	for (const SStepScore& s : cScores)
	{
		psBest = (s.fScore > psBest->fScore) ? &s : psBest;
	}
	return psBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CPaintedSteps::GetWaist(int32 iStep) const
{
	return FIGURE_FEET_Y + GetHipsPlace(mePerson, GetGaitPose(meGait), iStep - 1, mbBack).y - masJoints[iStep - 1].y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsTopSlot(uint8 uiSlot)
{
	return (uiSlot == WS_Top) || (uiSlot == WS_Head) || (uiSlot == WS_Pack);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPaintedSteps::IsTopMine(int32 iStep, const SPoint& sAt, int32 yWaist) const
{
	const CSlotMap*	pcSlots;
	const uint8*	puiSlot;

	pcSlots = &masGuides[iStep - 1].cSlots;
	puiSlot = pcSlots->Get(sAt);
	//A coat's skirts go with the legs.
	if (gasPaintedPeople[mePerson].IsOnePiece() || ((puiSlot == NULL) && (meGait == GT_Run)))
	{
		return sAt.y < yWaist;
	}
	if (meGait == GT_Run)
	{
		return IsTopSlot(*puiSlot);
	}
	//What was painted a little outside the figure goes with whatever of it is nearest, so a hand comes with its own arm.
	puiSlot = GetNearest(*pcSlots, sAt, ALL_NEAR);
	return (puiSlot != NULL) ? IsTopSlot(*puiSlot) : (sAt.y < yWaist);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedSteps::RemoveLoose(int32 iStep, CPixels* pcPixels, int32 yWaist) const
{
	const CSlotMap*	pcSlots;

	pcSlots = &masGuides[iStep - 1].cSlots;
	pcPixels->RemoveIf([&](const SPixelOf<SPaint>& s)
	{
		int32	i;

		for (i = 0; i < 9; i++)
		{
			if (pcSlots->Has(s.x - 1 + i % 3, s.y - 1 + i / 3))
			{
				return false;
			}
		}
		return (yWaist - 7 < s.y) && (s.y < yWaist + 11);
	});
	KeepBiggest(pcPixels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPaintedSteps::JoinStep(int32 iStep, const CPixels& cLegs, const CPixels& cTop) const
{
	CPixels			cJoined;
	const uint8*	puiSlot;
	int32			yWaist;

	yWaist = GetWaist(iStep);
	for (const SPixelOf<SPaint>& s : cLegs)
	{
		if (!IsTopMine(iStep, s.At(), yWaist))
		{
			cJoined.Set(s.At(), s.t);
		}
	}
	for (const SPixelOf<SPaint>& s : cTop)
	{
		if (IsTopMine(iStep, s.At(), yWaist))
		{
			cJoined.Set(s.At(), s.t);
		}
	}
	if (meGait == GT_Walk)
	{
		RemoveLoose(iStep, &cJoined, yWaist);
	}
	for (const SPixelOf<SPaint>& s : mcHead)
	{
		puiSlot = masGuides[iStep - 1].cSlots.Get(s.At());
		if ((puiSlot == NULL) || (*puiSlot == WS_Head))
		{
			cJoined.Set(s.At(), s.t);
		}
	}
	return cJoined.Move(masJoints[iStep - 1].x, masJoints[iStep - 1].y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels CPaintedSteps::FinishStep(int32 iStep, const CPixels& cJoined) const
{
	CPixels	cPixels;
	CPaints	cCold;

	cPixels = cJoined;
	if (!gasPaintedPeople[mePerson].Is(PG_Bather))
	{
		PaintNearest(&cPixels, mePerson, mcPalette);
	}
	DimBoots(&cPixels, mePerson);
	if ((mePerson == PN_Meshman) && (meGait == GT_Walk) && mbBack && ((iStep == 5) || (iStep == 8)))
	{
		//Worn thighs that came out as brown as skin.
		for (const SPaint& s : mcPalette)
		{
			if (s.b >= s.r)
			{
				cCold.Add(s);
			}
		}
		for (SPixelOf<SPaint>& s : cPixels)
		{
			if ((s.y > 36) && (s.t.r > s.t.b + 22) && (s.x > ((iStep == 5) ? 33 : 27)))
			{
				s.t = NearestOf(mePerson, Rgb(36, 40, 50), cCold);
			}
		}
	}
	Clean(&cPixels);
	return MendPerson(mePerson, mbBack, cPixels, masJoints[iStep - 1], mcHead.GetTop());
}


//////////////////////////////////////////////////////////////////////////
//
// What's joined up and biggest of what's grey there, with the line round it.
//
//////////////////////////////////////////////////////////////////////////
CPointSet CPaintedSteps::FindBox(const CPixels& cStep, CPixels* pcBox) const
{
	CPointSet	cLeft;
	CPointSet	cPiece;
	CPointSet	cBiggest;
	CPoints		cStack;
	SPoint		sJoint;
	SPoint		sAt;

	sJoint = masJoints[3];
	for (const SPixelOf<SPaint>& s : cStep)
	{
		sAt = s.At() - sJoint;
		if ((-3 <= sAt.x) && (sAt.x <= 10) && (3 <= sAt.y) && (sAt.y <= 13) && (s.t.b >= s.t.r))
		{
			pcBox->Set(sAt, s.t);
		}
	}
	cLeft = pcBox->GetPoints();
	while (!cLeft.IsEmpty())
	{
		cPiece = CPointSet();
		cStack.Add(cLeft.TakeOne());
		cPiece.Add(cStack.Tail());
		while (!cStack.IsEmpty())
		{
			sAt = cStack.Tail();
			cStack.RemoveTail();
			for (const SPoint& s : gasRightFirst)
			{
				if (cLeft.Remove(sAt + s))
				{
					cPiece.Add(sAt + s);
					cStack.Add(sAt + s);
				}
			}
		}
		if (cPiece.Num() > cBiggest.Num())
		{
			cBiggest = cPiece;
		}
	}
	return cBiggest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedSteps::PutBoxOn(SPersonSteps* psSteps, const CPixels& cFourth) const
{
	static const int32	aiSteps[] = {1, 2, 6, 8};
	CPixels				cBox;
	CPointSet			cPlaces;

	cPlaces = FindBox(cFourth, &cBox);
	for (int32 iStep : aiSteps)
	{
		for (const SPoint& s : cPlaces)
		{
			if (psSteps->ac[iStep - 1].Has(s + masJoints[iStep - 1]))
			{
				psSteps->ac[iStep - 1].Set(s + masJoints[iStep - 1], NearestOf(mePerson, *cBox.Get(s), mcPalette));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPaintedSteps::Make(SPersonSteps* psDest)
{
	const SStepScore*	psLegs;
	const SStepScore*	psTop;
	CPaints				cPalette;
	CPixels				cJoined;
	CPixels				cFourth;
	char				szText[STEPS_NOTE];
	int32				i;

	psDest->szNote[0] = 0;
	if (mePerson == PN_Student)
	{
		//Grey trousers, and never olive.
		for (const SPaint& s : mcPalette)
		{
			if ((s.g <= s.b + 16) || (abs(s.r - s.g) >= 20))
			{
				cPalette.Add(s);
			}
		}
		mcPalette = cPalette;
	}
	for (i = 1; i <= FIGURE_STEPS; i++)
	{
		psLegs = FindBestScore(macLegs[i - 1]);
		psTop = FindBestScore(macTops[i - 1]);
		if ((psLegs->fScore < ODD_LEGS) || (psTop->fOutline < ODD_TOP))
		{
			snprintf(szText, STEPS_NOTE, "%d (legs %.2f of %d, arms %.2f of picture %d's %d)", (int)i, psLegs->fScore, (int)mcPainted[psLegs->uiPainted].iSheet, psTop->fOutline, (int)mcPainted[psTop->uiPainted].iStep, (int)mcPainted[psTop->uiPainted].iSheet);
			AppendNote(psDest->szNote, szText);
		}
		cJoined = JoinStep(i, mcPainted[psLegs->uiPainted].cPixels, mcPainted[psTop->uiPainted].cPixels);
		if (i == 4)
		{
			cFourth = cJoined;
		}
		psDest->ac[i - 1] = FinishStep(i, cJoined);
	}
	if ((mePerson == PN_Child) && (meGait == GT_Run))
	{
		PutBoxOn(psDest, cFourth);
	}
	for (CPixels& cPixels : psDest->ac)
	{
		cPixels = cPixels.InRows(PAINTED_WIDE, PAINTED_HIGH);
	}
}

