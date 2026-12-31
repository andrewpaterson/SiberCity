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
#include "PeopleLooks.h"
#include "PaintedFigure.h"
#include "PeopleGuides.h"
#include "PeopleSheets.h"
#include "PythonMath.h"
#include "TextFiles.h"
#include "SiberCityLib/CityNumbers.h"


#define CROWD_SEED		7
#define CHECK_SEED		3
#define CHECKED_EACH	6			//People put together of each build.
#define CROWD_ACROSS	12
#define WALKS_ON_SHEET	8
#define STRIP_WIDE		64
#define STRIP_HIGH		68
#define UNLIKE			40


//The people of a build, and how many of them are shown put together from each other.
struct SCrowdGroup
{
	const char*		szName;
	const char*		szTitle;
	EFigureBuild	eBuild;
	int32			iShown;			//0 for every way there is.
	int32			iWalks;
};


//How far what the game draws of a pose is from what was cut out, over all that were looked at, and the worst of them.
struct SPoseOff
{
	int32			iOff;
	int32			iAll;
	int32			iWorst;
	SMixedPerson	sPerson;
	bool			bBack;
	int32			iStep;
};


typedef CListOf<SMixedPerson>		CMixedPeople;
typedef CListOf<EPaintedPerson>		CPeopleList;


static const SCrowdGroup	gasGroups[] = {{"men", "Men", FB_Man, 24, 16}, {"women", "Women", FB_Woman, 16, 16}, {"children", "Children", FB_Child, 0, 8}};


static const char* const	gszCrowdStart =
	"<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>A mixed crowd</title><style>\n"
	"body{background:#10181c;color:#b8c4c8;font:14px \"Segoe UI\",sans-serif;margin:24px}h1{font-size:20px;font-weight:600}h2{font-size:16px;font-weight:600}\n"
	"main{display:grid;grid-template-columns:repeat(auto-fill,minmax(620px,1fr));gap:10px}section{background:#172226;padding:8px 12px}\n"
	"h3{font-size:13px;margin:0 0 4px;font-weight:600}div{display:flex}i{display:block;width:64px;height:68px;zoom:1.5;image-rendering:pixelated;margin-right:-8px}\n"
	"i.w{animation:w 1s steps(8) infinite}i.r{animation:w .7s steps(8) infinite}@keyframes w{to{background-position:-512px 0}}</style></head><body>\n"
	"<h1>A mixed crowd</h1><p>Standing, sitting, walking and running, from the front and then from behind. None of these people was painted: each is somebody's head, somebody's top and somebody's legs.</p>";


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnePiece(EPaintedPerson ePerson)
{
	return gasPaintedPeople[ePerson].IsOnePiece();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPeopleList GetPeople(EFigureBuild eBuild, bool bNoOnePieces)
{
	CPeopleList	cPeople;
	int32		i;

	for (i = PN_None + 1; i < PN_Whole; i++)
	{
		if ((gasPaintedPeople[i].eBuild == eBuild) && !(bNoOnePieces && IsOnePiece((EPaintedPerson)i)))
		{
			cPeople.Add((EPaintedPerson)i);
		}
	}
	return cPeople;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsAlone(const SMixedPerson& s)
{
	return (s.eHead == s.eTop) && (s.eTop == s.eLegs);
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody's part about as often as anybody else's.
//
//////////////////////////////////////////////////////////////////////////
static CMixedPeople Pick(EFigureBuild eBuild, int32 iWanted, CPythonRandom* pcRandom)
{
	CMixedPeople	cPicked;
	CPeopleList		cPeople;
	CPeopleList		cWithLegs;
	SMixedPerson	sPerson;
	int32			iHeads;
	int32			iTops;
	int32			iMost;
	bool			bNew;

	cPeople = GetPeople(eBuild, false);
	cWithLegs = GetPeople(eBuild, true);
	iMost = iWanted / (int32)cPeople.Num() + 1;
	while ((int32)cPicked.Num() < iWanted)
	{
		sPerson.eHead = cPeople[pcRandom->Below((int32)cPeople.Num())];
		sPerson.eTop = cPeople[pcRandom->Below((int32)cPeople.Num())];
		sPerson.eLegs = cPeople[pcRandom->Below((int32)cPeople.Num())];
		if (IsOnePiece(sPerson.eLegs))
		{
			sPerson.eLegs = IsOnePiece(sPerson.eTop) ? sPerson.eTop : cWithLegs[pcRandom->Below((int32)cWithLegs.Num())];
		}
		iHeads = 0;
		iTops = 0;
		bNew = !IsAlone(sPerson);
		for (const SMixedPerson& s : cPicked)
		{
			iHeads += s.eHead == sPerson.eHead;
			iTops += s.eTop == sPerson.eTop;
			bNew = bNew && !((s.eHead == sPerson.eHead) && (s.eTop == sPerson.eTop) && (s.eLegs == sPerson.eLegs));
		}
		if (bNew && (iHeads <= iMost) && (iTops <= iMost))
		{
			cPicked.Add(sPerson);
		}
	}
	return cPicked;
}


//////////////////////////////////////////////////////////////////////////
//
// Every way that they can be put together.
//
//////////////////////////////////////////////////////////////////////////
static CMixedPeople PickAll(EFigureBuild eBuild)
{
	CMixedPeople	cPicked;
	CPeopleList		cPeople;
	SMixedPerson	s;

	cPeople = GetPeople(eBuild, false);
	for (EPaintedPerson eHead : cPeople)
	{
		for (EPaintedPerson eTop : cPeople)
		{
			for (EPaintedPerson eLegs : cPeople)
			{
				s = {eHead, eTop, eLegs};
				if (!IsAlone(s) && (IsOnePiece(eTop) ? (eTop == eLegs) : !IsOnePiece(eLegs)))
				{
					cPicked.Add(s);
				}
			}
		}
	}
	return cPicked;
}


//////////////////////////////////////////////////////////////////////////
//
// With the skin on it as somebody else's.
//
//////////////////////////////////////////////////////////////////////////
static void AddCutPart(CNearPixels* pcDest, const SCutPart& sPart, EPaintedPerson eOwner, EPaintedPerson eHead, const SPoint& sMoved)
{
	const SNearPaint*	psThere;
	SNearPaint			sPaint;
	SPaint				sTo;
	float64				f;

	sTo = gasSkins[gasPaintedPeople[eHead].eSkin];
	for (const SPixelOf<SNearPaint>& s : sPart.cPixels)
	{
		sPaint = s.t;
		if ((gasPaintedPeople[eOwner].eSkin != gasPaintedPeople[eHead].eSkin) && sPart.cSkin.Has(s.At()))
		{
			f = SumOf(gasSkins[gasPaintedPeople[eOwner].eSkin]);
			sPaint.sPaint = Rgb(Lesser(250, (int32)(sTo.r * SumOf(s.t.sPaint) / f)), Lesser(250, (int32)(sTo.g * SumOf(s.t.sPaint) / f)), Lesser(250, (int32)(sTo.b * SumOf(s.t.sPaint) / f)));
		}
		psThere = pcDest->Get(s.At() + sMoved);
		if ((psThere == NULL) || (sPaint.fNear > psThere->fNear))
		{
			pcDest->Set(s.At() + sMoved, sPaint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels MixCutParts(const CPaintedEveryone* pcEveryone, const SMixedPerson& sPerson, int32 iFrame, bool bBack)
{
	const SCutPerson*	psHead;
	const SCutPerson*	psTop;
	const SCutPerson*	psLegs;
	CNearPixels			cParts;
	CPixels				cDrawn;

	psHead = pcEveryone->GetCut(sPerson.eHead, iFrame, bBack);
	psTop = pcEveryone->GetCut(sPerson.eTop, iFrame, bBack);
	psLegs = pcEveryone->GetCut(sPerson.GetLegs(), iFrame, bBack);
	AddCutPart(&cParts, psHead->as[CP_Head], sPerson.eHead, sPerson.eHead, psTop->sHead - psHead->sHead);
	AddCutPart(&cParts, psTop->as[CP_Top], sPerson.eTop, sPerson.eHead, {0, 0});
	AddCutPart(&cParts, psTop->as[CP_Pack], sPerson.eHead, sPerson.eHead, {0, 0});
	AddCutPart(&cParts, psLegs->as[CP_Legs], sPerson.GetLegs(), sPerson.eHead, {0, 0});
	for (const SPixelOf<SNearPaint>& s : cParts)
	{
		cDrawn.Set(s.At(), s.t.sPaint);
	}
	for (const SPixelOf<SNearPaint>& s : cParts)
	{
		for (const SPoint& sBeside : gasLeftFirst)
		{
			if (!cDrawn.Has(s.At() + sBeside))
			{
				cDrawn.Set(s.At() + sBeside, PAINTED_OUTLINE);
			}
		}
	}
	return cDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// Standing and sitting, from in front and behind.
//
//////////////////////////////////////////////////////////////////////////
static bool SaveStill(const CPaintedEveryone* pcEveryone, const SCrowdGroup* psGroup, const CMixedPeople& cPeople)
{
	CViewRows	cRows;
	CViewRow	cRow;
	char		szName[PAINTING_NAME];
	size		ui;
	int32		i;

	for (ui = 0; ui < cPeople.Num(); ui += CROWD_ACROSS)
	{
		for (i = 0; i < 2 * FIGURE_SIDES; i++)
		{
			cRow.Empty();
			for (const SMixedPerson& s : cPeople.Slice(ui, ui + CROWD_ACROSS))
			{
				cRow.Add(MixCutParts(pcEveryone, s, FindFrame((i < FIGURE_SIDES) ? FP_Standing : FP_Sitting, 0), i % FIGURE_SIDES != 0));
			}
			cRows.Add(cRow);
		}
	}
	snprintf(szName, PAINTING_NAME, "crowd mixed %s.png", psGroup->szName);
	return SaveView(cRows, szName, {4, 38, 60, 13, 4});
}


//////////////////////////////////////////////////////////////////////////
//
// One walking, one running, and so on.
//
//////////////////////////////////////////////////////////////////////////
static bool SaveWalks(const CPaintedEveryone* pcEveryone, const SCrowdGroup* psGroup, const CMixedPeople& cPeople, int32* piSheet)
{
	CViewRows	cRows;
	CViewRow	cRow;
	char		szName[PAINTING_NAME];
	int32		i;
	int32		iStep;
	bool		bResult;

	bResult = true;
	for (i = 0; i < Lesser(psGroup->iWalks, (int32)cPeople.Num()); i++)
	{
		cRow.Empty();
		for (iStep = 0; iStep < FIGURE_STEPS * FIGURE_SIDES; iStep++)
		{
			cRow.Add(MixCutParts(pcEveryone, cPeople[i], FindFrame((i % 2 == 0) ? FP_Walking : FP_Running, iStep % FIGURE_STEPS + 1), iStep >= FIGURE_STEPS));
		}
		cRows.Add(cRow);
		if ((cRows.Num() == WALKS_ON_SHEET) && (i + 1 < psGroup->iWalks))
		{
			(*piSheet)++;
			snprintf(szName, PAINTING_NAME, "walks mixed %d.png", (int)*piSheet);
			bResult = SaveView(cRows, szName, {3, 40, 60, 12, 4}) && bResult;
			cRows.Empty();
		}
	}
	(*piSheet)++;
	snprintf(szName, PAINTING_NAME, "walks mixed %d.png", (int)*piSheet);
	return SaveView(cRows, szName, {3, 40, 60, 12, 4}) && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A picture of each step side by side, which the page moves along.
//
//////////////////////////////////////////////////////////////////////////
static bool AddStrip(CChars* pszPage, const CPaintedEveryone* pcEveryone, const SMixedPerson& sPerson, EFigurePose ePose, bool bBack, int32* piStrip)
{
	CPixels	cStrip;
	char	szName[PAINTING_NAME];
	int32	iSteps;
	int32	i;

	iSteps = IsOnFoot(ePose) ? FIGURE_STEPS : 1;
	for (i = 0; i < iSteps; i++)
	{
		cStrip.SetAll(Crop(MixCutParts(pcEveryone, sPerson, FindFrame(ePose, IsOnFoot(ePose) ? i + 1 : 0), bBack), 0, 0, STRIP_WIDE, STRIP_HIGH).Move(i * STRIP_WIDE, 0));
	}
	(*piStrip)++;
	pszPage->Append("<i")->Append((ePose == FP_Walking) ? " class=w" : (ePose == FP_Running) ? " class=r" : "")->Append(" style=\"background-image:url(crowd/")->Append(*piStrip)->Append(".png)\"></i>");
	snprintf(szName, PAINTING_NAME, "made/crowd/%d", (int)*piStrip);
	return SavePage(cStrip, iSteps * STRIP_WIDE, STRIP_HIGH, szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool AddToPage(CChars* pszPage, const CPaintedEveryone* pcEveryone, const SCrowdGroup* psGroup, const CMixedPeople& cPeople, int32* piStrip)
{
	static const EFigurePose	aePoses[] = {FP_Standing, FP_Sitting, FP_Walking, FP_Running};
	char						szWho[MOST_PATH];
	int32						i;
	bool						bResult;

	bResult = true;
	pszPage->Append("\n<h2>")->Append(psGroup->szTitle)->Append("</h2><main>");
	for (const SMixedPerson& s : cPeople)
	{
		if (IsOnePiece(s.eTop))
		{
			snprintf(szWho, sizeof(szWho), "Head of the %s, %s of the %s", gasPaintedPeople[s.eHead].szName, gasPaintedPeople[s.eTop].szMiddle, gasPaintedPeople[s.eTop].szName);
		}
		else
		{
			snprintf(szWho, sizeof(szWho), "Head of the %s, top of the %s, legs of the %s", gasPaintedPeople[s.eHead].szName, gasPaintedPeople[s.eTop].szName, gasPaintedPeople[s.eLegs].szName);
		}
		pszPage->Append("\n<section><h3>")->Append(szWho)->Append("</h3><div>");
		for (i = 0; i < 4 * FIGURE_SIDES; i++)
		{
			bResult = AddStrip(pszPage, pcEveryone, s, aePoses[i % 4], i >= 4, piStrip) && bResult;
		}
		pszPage->Append("</div></section>");
	}
	pszPage->Append("</main>");
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowCrowd(int iArguments, char** aszArguments)
{
	CPaintedEveryone*	pcEveryone;
	CPythonRandom		cRandom;
	CMixedPeople		acPeople[sizeof(gasGroups) / sizeof(SCrowdGroup)];
	CChars				szPage;
	int32				iSheet;
	int32				iStrip;
	size				ui;
	bool				bResult;

	pcEveryone = new CPaintedEveryone;
	if (!pcEveryone->Init())
	{
		ForgetEveryone(pcEveryone);
		return false;
	}
	pcEveryone->MakeCut();
	cRandom.Init(CROWD_SEED);
	iSheet = 0;
	iStrip = 0;
	bResult = MakeFolder(LOOK_FOLDER "crowd");
	szPage.Init(gszCrowdStart);
	for (ui = 0; ui < sizeof(gasGroups) / sizeof(SCrowdGroup); ui++)
	{
		acPeople[ui] = (gasGroups[ui].iShown == 0) ? PickAll(gasGroups[ui].eBuild) : Pick(gasGroups[ui].eBuild, gasGroups[ui].iShown, &cRandom);
		bResult = SaveStill(pcEveryone, &gasGroups[ui], acPeople[ui]) && SaveWalks(pcEveryone, &gasGroups[ui], acPeople[ui], &iSheet) && bResult;
		bResult = AddToPage(&szPage, pcEveryone, &gasGroups[ui], acPeople[ui], &iStrip) && bResult;
	}
	szPage.Append("\n</body></html>");
	bResult = WriteChanged(LOOK_FOLDER "crowd.html", &szPage) && bResult;
	szPage.Kill();
	cRandom.Kill();
	ForgetEveryone(pcEveryone);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Pixels of either that aren't in the other or aren't near its colour.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountOff(const CPixels& a, const CPixels& b)
{
	const SPaint*	psPaint;
	SPaint			sNone;
	int32			iOff;

	sNone = Rgb(255, 0, 255);
	iOff = 0;
	for (const SPixelOf<SPaint>& s : a)
	{
		psPaint = b.Get(s.At());
		iOff += Far(s.t, (psPaint == NULL) ? sNone : *psPaint) > UNLIKE;
	}
	for (const SPixelOf<SPaint>& s : b)
	{
		iOff += !a.Has(s.At()) && (Far(s.t, sNone) > UNLIKE);
	}
	return iOff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void CheckPerson(SPoseOff* asOff, const CPaintedEveryone* pcEveryone, const CPeopleViewer* pcViewer, const SMixedPerson& sPerson)
{
	SPoseOff*	psOff;
	CPixels		cCut;
	EFigurePose	ePose;
	int32		iFrame;
	int32		iOff;
	int32		i;

	for (i = 0; i < PERSON_FRAMES * FIGURE_SIDES; i++)
	{
		iFrame = i / FIGURE_SIDES;
		ePose = GetFramePose(iFrame);
		if ((ePose == FP_Lying) || (IsOnFoot(ePose) && (GetFrameStep(iFrame) == 0)))
		{
			continue;
		}
		cCut = MixCutParts(pcEveryone, sPerson, iFrame, i % FIGURE_SIDES != 0);
		iOff = CountOff(cCut, pcViewer->Draw(sPerson, ePose, GetFrameStep(iFrame), i % FIGURE_SIDES != 0));
		psOff = &asOff[ePose];
		psOff->iOff += iOff;
		psOff->iAll += (int32)cCut.Num();
		if (iOff > psOff->iWorst)
		{
			psOff->iWorst = iOff;
			psOff->sPerson = sPerson;
			psOff->bBack = i % FIGURE_SIDES != 0;
			psOff->iStep = GetFrameStep(iFrame);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ShowWorst(const SPoseOff* asOff, const CPaintedEveryone* pcEveryone, const CPeopleViewer* pcViewer)
{
	const SPoseOff*	psOff;
	CViewRows		cRows;
	EFigurePose		ePose;
	int32			iFrame;

	cRows.Add(CViewRow());
	cRows.Add(CViewRow());
	for (iFrame = 0; iFrame < PERSON_FRAMES; iFrame++)
	{
		ePose = GetFramePose(iFrame);
		psOff = &asOff[ePose];
		if ((psOff->iAll == 0) || (GetFrameStep(iFrame) > 1))
		{
			continue;
		}
		printf("%-22s %.2f%% worst %d: head %s, top %s, legs %s, %s", gasPosePairs[ePose].szName, 100.0 * psOff->iOff / psOff->iAll, (int)psOff->iWorst, gasPaintedPeople[psOff->sPerson.eHead].szName, gasPaintedPeople[psOff->sPerson.eTop].szName, gasPaintedPeople[psOff->sPerson.eLegs].szName, GetSideName(psOff->bBack));
		printf((psOff->iStep == 0) ? "\n" : ", step %d\n", (int)psOff->iStep);
		cRows[0].Add(MixCutParts(pcEveryone, psOff->sPerson, FindFrame(ePose, psOff->iStep), psOff->bBack));
		cRows[1].Add(pcViewer->Draw(psOff->sPerson, ePose, psOff->iStep, psOff->bBack));
	}
	return SaveView(cRows, "game worst.png", {4, 40, 62, 12, 2});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CheckGameParts(CPaintedEveryone* pcEveryone, const CPeopleViewer* pcViewer)
{
	CPythonRandom	cRandom;
	SPoseOff		asOff[FP_Max];

	memset(asOff, 0, sizeof(asOff));
	pcEveryone->CutParts();
	cRandom.Init(CHECK_SEED);
	for (const SCrowdGroup& sGroup : gasGroups)
	{
		for (const SMixedPerson& s : Pick(sGroup.eBuild, CHECKED_EACH, &cRandom))
		{
			CheckPerson(asOff, pcEveryone, pcViewer, s);
		}
	}
	cRandom.Kill();
	return ShowWorst(asOff, pcEveryone, pcViewer);
}

