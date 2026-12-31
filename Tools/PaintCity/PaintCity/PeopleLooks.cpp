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
#include "FaultFigure.h"
#include "FaultFinder.h"
#include "PaintingSheets.h"
#include "PeopleSheets.h"
#include "PersonGuides.h"
#include "SiberCityLib/CityNumbers.h"


#define CUTOUTS_ACROSS	((FP_Max + 1) / 2)
#define PEOPLE_ON_SHEET		2
#define POSES_ACROSS		11
#define RULER_STEP			5
#define RULER_ROW			3			//On somebody's picture.
#define RULER_COLUMN		9
#define TOO_BARE			.08
#define BARE_SHOWN			25
#define CHANGED_ACROSS		20
#define CHANGED_ROWS		5
#define PACK_LOOKS			7


//How bare a part of somebody's painted, and how bare it is on their figure.
struct SBareness
{
	float64			fOver;
	EPaintedPerson	ePerson;
	bool			bBack;
	int32			iFrame;
	ECutPart		ePart;
	float64			fPainted;
	float64			fFigure;
};


//Skins and hair that people have in the game, and none that anybody was painted in.
static const SPaint	gasGameSkins[] = {{224, 168, 132}, {240, 188, 152}, {200, 154, 120}, {176, 124, 88}, {138, 90, 64}, {110, 70, 52}, {216, 160, 124}, {156, 106, 76}};
static const SPaint	gasGameHair[] = {{42, 38, 36}, {74, 48, 34}, {28, 26, 30}, {106, 76, 52}, {128, 84, 44}, {110, 40, 36}, {154, 58, 90}, {58, 106, 112}, {138, 134, 128}};
static const int32	gaaiShownSkins[][2] = {{0, 1}, {1, 4}, {3, 2}, {5, 0}, {6, 5}, {2, 8}, {4, 6}};		//Of those.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CListOf<EPaintedPerson> GetEverybody(void)
{
	CListOf<EPaintedPerson>	cPeople;

	FindPeople(&cPeople, 0, NULL);
	return cPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody, mended, for the viewer to draw.  NULL if what's painted can't be read, and it says so.
//
//////////////////////////////////////////////////////////////////////////
static CPaintedEveryone* MakeViewed(CPeopleViewer* pcViewer)
{
	CPaintedEveryone*	pcEveryone;

	pcEveryone = MakeEveryone(true);
	if (pcEveryone != NULL)
	{
		pcViewer->Init(pcEveryone->GetPaintings(), pcEveryone->GetGame());
	}
	return pcEveryone;
}


//////////////////////////////////////////////////////////////////////////
//
// From in front, and then from behind.
//
//////////////////////////////////////////////////////////////////////////
static void AddPoses(CViewRows* pcRows, const CPeopleViewer* pcViewer, EPaintedPerson ePerson)
{
	CViewRow	cRow;
	EFigurePose	ePose;
	int32		iSide;
	int32		i;

	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		cRow.Empty();
		for (i = 0; i < FP_Max - 2; i++)
		{
			ePose = GetFramePose(i);
			cRow.Add(pcViewer->Draw(ePerson, ePose, GetShownStep(ePose), iSide != 0));
		}
		pcRows->Add(cRow.Slice(0, POSES_ACROSS));
		pcRows->Add(cRow.Slice(POSES_ACROSS, cRow.Num()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddGaits(CViewRows* pcRows, const CPeopleViewer* pcViewer, EPaintedPerson ePerson)
{
	CViewRow	cRow;
	int32		iRow;
	int32		iStep;

	for (iRow = 0; iRow < 2 * FIGURE_SIDES; iRow++)
	{
		cRow.Empty();
		for (iStep = 1; iStep <= FIGURE_STEPS; iStep++)
		{
			cRow.Add(pcViewer->Draw(ePerson, (iRow < FIGURE_SIDES) ? FP_Walking : FP_Running, iStep, iRow % FIGURE_SIDES != 0));
		}
		pcRows->Add(cRow);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowPeople(int iArguments, char** aszArguments)
{
	CListOf<EPaintedPerson>	cPeople;
	CPaintedEveryone*		pcEveryone;
	CPeopleViewer			cViewer;
	CViewRows				cPoses;
	CViewRows				cGaits;
	char					szName[PAINTING_NAME];
	size					ui;
	bool					bResult;

	if (!FindPeople(&cPeople, iArguments, aszArguments))
	{
		return false;
	}
	pcEveryone = MakeViewed(&cViewer);
	if (pcEveryone == NULL)
	{
		return false;
	}
	bResult = true;
	for (ui = 0; ui < cPeople.Num(); ui += PEOPLE_ON_SHEET)
	{
		cPoses.Empty();
		cGaits.Empty();
		printf("%02d", (int)ui / PEOPLE_ON_SHEET);
		for (EPaintedPerson ePerson : cPeople.Slice(ui, ui + PEOPLE_ON_SHEET))
		{
			AddPoses(&cPoses, &cViewer, ePerson);
			AddGaits(&cGaits, &cViewer, ePerson);
			printf(" %s", gasPaintedPeople[ePerson].szName);
		}
		printf("\n");
		snprintf(szName, PAINTING_NAME, "look/poses%02d.png", (int)ui / PEOPLE_ON_SHEET);
		bResult = SaveView(cPoses, szName, {3, 44, 62, 10, 2}) && bResult;
		snprintf(szName, PAINTING_NAME, "look/walks%02d.png", (int)ui / PEOPLE_ON_SHEET);
		bResult = SaveView(cGaits, szName, {3, 48, 62, 8, 2}) && bResult;
	}
	ForgetEveryone(pcEveryone);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The figure that somebody was painted over, as the game would draw it.
//
//////////////////////////////////////////////////////////////////////////
static CPixels DrawFigureOf(EPaintedPerson ePerson, EFigurePose ePose, int32 iStep, bool bBack)
{
	SBesideFigure		sFigure;
	CFigurePaints		cNearest;
	CPixels				cDrawn;
	const SFigurePaint*	psThere;

	DrawFigurePaints(&sFigure, ePerson, ePose, Greater(0, iStep - 1), bBack);
	for (const CFigurePaints& cPart : sFigure.acFigure)
	{
		for (const SPixelOf<SFigurePaint>& s : cPart)
		{
			psThere = cNearest.Get(s.At());
			if ((psThere == NULL) || (s.t.fNear > psThere->fNear))
			{
				cNearest.Set(s.At(), s.t);
				cDrawn.Set(s.At(), s.t.sPaint);
			}
		}
	}
	return cDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// Every 5 pixels from the feet, along the top and down the left.
//
//////////////////////////////////////////////////////////////////////////
static void AddRuler(CPixels* pcPixels)
{
	SPaint	sMark;
	SPaint	sFeet;
	int32	i;

	sMark = Rgb(120, 120, 120);
	sFeet = Rgb(255, 255, 0);
	for (i = -20; i <= 30; i += RULER_STEP)
	{
		pcPixels->Set(i + FIGURE_FEET_X, RULER_ROW, (i == 0) ? sFeet : sMark);
	}
	for (i = -50; i <= 0; i += RULER_STEP)
	{
		pcPixels->Set(RULER_COLUMN, i + FIGURE_FEET_Y, (i == 0) ? sFeet : sMark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "worker:Walking:3:b": b for from behind and f for in front, and a * after it for the figure instead.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawAsked(CPixels* pcDest, const CPeopleViewer* pcViewer, char* szAsked)
{
	const char*		aszParts[4];
	EPaintedPerson	ePerson;
	EFigurePose		ePose;
	int32			iStep;
	int32			iPart;
	char*			sz;

	memset(aszParts, 0, sizeof(aszParts));
	aszParts[0] = szAsked;
	iPart = 0;
	for (sz = szAsked; *sz != 0; sz++)
	{
		if ((*sz == ':') && (iPart < 3))
		{
			*sz = 0;
			iPart++;
			aszParts[iPart] = sz + 1;
		}
	}
	ePerson = FindPerson(aszParts[0]);
	ePose = (iPart == 3) ? FindPose(aszParts[1]) : FP_Max;
	iStep = (iPart == 3) ? atoi(aszParts[2]) : 0;
	if ((ePerson == PN_None) || (ePose == FP_Max) || (iStep > FIGURE_STEPS) || (IsOnFoot(ePose) != (iStep > 0)))
	{
		printf("%s: it's person:pose:step:side, as worker:Walking:3:b is, with a step from 1 to %d for who's on foot and 0 for the rest\n", szAsked, FIGURE_STEPS);
		return false;
	}
	*pcDest = (strchr(aszParts[3], '*') != NULL) ? DrawFigureOf(ePerson, ePose, iStep, aszParts[3][0] == 'b') : pcViewer->Draw(ePerson, ePose, iStep, aszParts[3][0] == 'b');
	AddRuler(pcDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowClose(int iArguments, char** aszArguments)
{
	CPaintedEveryone*	pcEveryone;
	CPeopleViewer		cViewer;
	CViewRow			cRow;
	CPixels				cPixels;
	int32				iScale;
	int32				iAcross;
	int					i;
	bool				bResult;

	iScale = atoi(aszArguments[0]);
	iAcross = atoi(aszArguments[1]);
	if ((iScale < 1) || (iAcross < 1))
	{
		printf("How much it's enlarged and how many there are to a row come first\n");
		return false;
	}
	pcEveryone = MakeViewed(&cViewer);
	if (pcEveryone == NULL)
	{
		return false;
	}
	bResult = true;
	for (i = 2; bResult && (i < iArguments); i++)
	{
		bResult = DrawAsked(&cPixels, &cViewer, aszArguments[i]);
		cRow.Add(cPixels);
	}
	bResult = bResult && SaveInLines(cRow, iAcross, "close.png", {iScale, 50, 62, 8, 2});
	ForgetEveryone(pcEveryone);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowPale(int iArguments, char** aszArguments)
{
	CListOf<EPaintedPerson>	cPeople;
	CPaintedEveryone*		pcEveryone;
	CPeopleViewer			cViewer;
	CViewRows				cRows;
	CViewRow				cRow;
	int32					iFrame;
	int32					iSide;
	bool					bResult;

	if (!FindPeople(&cPeople, iArguments, aszArguments))
	{
		return false;
	}
	pcEveryone = MakeViewed(&cViewer);
	if (pcEveryone == NULL)
	{
		return false;
	}
	for (EPaintedPerson ePerson : cPeople)
	{
		for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
		{
			cRow.Empty();
			for (iFrame = 0; iFrame < PERSON_FRAMES; iFrame++)
			{
				if ((GetFrameStep(iFrame) != 0) || !IsOnFoot(GetFramePose(iFrame)))
				{
					cRow.Add(cViewer.Draw(Alone(ePerson), GetFramePose(iFrame), GetFrameStep(iFrame), iSide != 0, &gasGameSkins[1], &gasGameHair[1]));
				}
			}
			cRows.Add(cRow);
		}
	}
	bResult = SaveView(cRows, "pale.png", {2, 52, 62, 8, 2});
	ForgetEveryone(pcEveryone);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveSkins(const CPeopleViewer* pcViewer)
{
	CViewRows	cRows;
	CViewRow	cRow;

	for (EPaintedPerson ePerson : GetEverybody())
	{
		cRow.Add(pcViewer->Draw(ePerson, FP_Standing, 0, false));
	}
	cRows.Add(cRow);
	for (const int32* piShown : gaaiShownSkins)
	{
		cRow.Empty();
		for (EPaintedPerson ePerson : GetEverybody())
		{
			cRow.Add(pcViewer->Draw(Alone(ePerson), FP_Standing, 0, false, &gasGameSkins[piShown[0]], &gasGameHair[piShown[1]]));
		}
		cRows.Add(cRow);
	}
	return SaveView(cRows, "game skins.png", {3, 30, 60, 18, 2});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveLying(const CPeopleViewer* pcViewer)
{
	CListOf<EPaintedPerson>	cPeople;
	CViewRows				cRows;
	CViewRow				cRow;
	size					ui;
	int32					iSide;

	cPeople = GetEverybody();
	for (ui = 0; ui < cPeople.Num(); ui += POSES_ACROSS)
	{
		for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
		{
			cRow.Empty();
			for (EPaintedPerson ePerson : cPeople.Slice(ui, ui + POSES_ACROSS))
			{
				cRow.Add(pcViewer->Draw(ePerson, FP_Lying, 0, iSide != 0));
			}
			cRows.Add(cRow);
		}
	}
	return SaveView(cRows, "game lying.png", {3, 60, 50, 2, 20});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowSkins(int iArguments, char** aszArguments)
{
	CPaintedEveryone*	pcEveryone;
	CPeopleViewer		cViewer;
	bool				bResult;

	pcEveryone = MakeViewed(&cViewer);
	if (pcEveryone == NULL)
	{
		return false;
	}
	bResult = SaveSkins(&cViewer) && SaveLying(&cViewer) && CheckGameParts(pcEveryone, &cViewer);
	ForgetEveryone(pcEveryone);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// As the game puts them on somebody who wasn't painted with them.
//
//////////////////////////////////////////////////////////////////////////
bool ShowPacks(int iArguments, char** aszArguments)
{
	static const EFigurePose	aePoses[PACK_LOOKS] = {FP_Standing, FP_Walking, FP_Leaning, FP_Sitting, FP_Running, FP_Running, FP_CrouchingForward};
	static const int32			aiSteps[PACK_LOOKS] = {0, 3, 0, 0, 1, 5, 0};
	CPaintedEveryone*			pcEveryone;
	CPeopleViewer				cViewer;
	CViewRows					cRows;
	CViewRow					cRow;
	const SPaintedPack*			psPack;
	EFigurePose					ePose;
	int32						iPack;
	int32						i;
	bool						bResult;

	pcEveryone = MakeViewed(&cViewer);
	if (pcEveryone == NULL)
	{
		return false;
	}
	for (iPack = 0; iPack < PAINTED_PACKS; iPack++)
	{
		psPack = &gasPaintedPacks[iPack];
		cRow.Empty();
		for (i = 0; i < (psPack->Is("blanket") ? 1 : PACK_LOOKS) * FIGURE_SIDES; i++)
		{
			ePose = psPack->Is("blanket") ? FP_Lying : aePoses[i / FIGURE_SIDES];
			pcEveryone->GetGame(psPack->eWearer, i % FIGURE_SIDES != 0)->Get(ePose, aiSteps[i / FIGURE_SIDES])->ac[CP_Pack] = pcEveryone->GetPack(iPack, i % FIGURE_SIDES != 0)->Get(ePose, aiSteps[i / FIGURE_SIDES])->ac[CP_Pack];
			cRow.Add(cViewer.Draw(psPack->eWearer, ePose, aiSteps[i / FIGURE_SIDES], i % FIGURE_SIDES != 0));
		}
		cRows.Add(cRow);
	}
	bResult = SaveView(cRows, "packs look.png", {3, 50, 62, 4, 2});
	ForgetEveryone(pcEveryone);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowCutouts(int iArguments, char** aszArguments)
{
	CListOf<EPaintedPerson>	cPeople;
	CPaintedEveryone*		pcEveryone;
	CViewRows				cRows;
	CViewRow				cRow;
	char					szName[PAINTING_NAME];
	int32					iRow;
	int32					i;
	bool					bResult;

	if (!FindPeople(&cPeople, iArguments, aszArguments))
	{
		return false;
	}
	pcEveryone = new CPaintedEveryone;
	bResult = pcEveryone->Init();
	if (bResult)
	{
		pcEveryone->MakeCut();
		if (iArguments == 0)
		{
			pcEveryone->ListOddSteps();
		}
		for (EPaintedPerson ePerson : cPeople)
		{
			cRows.Empty();
			for (iRow = 0; iRow < 2 * FIGURE_SIDES; iRow++)
			{
				cRow.Empty();
				for (i = iRow % 2 * CUTOUTS_ACROSS; i < Lesser(FP_Max, (iRow % 2 + 1) * CUTOUTS_ACROSS); i++)
				{
					cRow.Add(pcEveryone->GetPose(ePerson, (EFigurePose)i, iRow >= FIGURE_SIDES));
				}
				cRows.Add(cRow);
			}
			for (iRow = 0; iRow < GT_Max * FIGURE_SIDES; iRow++)
			{
				cRow.Empty();
				for (i = 1; i <= FIGURE_STEPS; i++)
				{
					cRow.Add(pcEveryone->GetStep(ePerson, (EGait)(iRow / FIGURE_SIDES), i, iRow % FIGURE_SIDES != 0));
				}
				cRows.Add(cRow);
			}
			snprintf(szName, PAINTING_NAME, "cutouts/%s.png", gasPaintedPeople[ePerson].szName);
			bResult = SaveView(cRows, szName, {3, 54, 66, 6, 4}) && bResult;
		}
	}
	ForgetEveryone(pcEveryone);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels aren't the same.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountChanged(const CPixels& a, const CPixels& b)
{
	const SPaint*	psPaint;
	int32			iChanged;

	iChanged = 0;
	for (const SPixelOf<SPaint>& s : a)
	{
		psPaint = b.Get(s.At());
		iChanged += (psPaint == NULL) || !IsSame(s.t, *psPaint);
	}
	for (const SPixelOf<SPaint>& s : b)
	{
		iChanged += !a.Has(s.At());
	}
	return iChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody as they were on the sheets, with their joints as they are.
//
//////////////////////////////////////////////////////////////////////////
static bool LoadPeople(SGamePerson (*aasDest)[FIGURE_SIDES], CPaintedEveryone* pcEveryone, const char* szFolder)
{
	char	szFile[MOST_PATH];
	int32	iFrame;
	int32	iSide;

	for (EPaintedPerson ePerson : GetEverybody())
	{
		snprintf(szFile, sizeof(szFile), "%s/%s.png", szFolder, gasPaintedPeople[ePerson].szName);
		if (!LoadPaintingSheet(aasDest[ePerson], szFile))
		{
			return false;
		}
		for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
		{
			for (iFrame = 0; iFrame < PERSON_FRAMES; iFrame++)
			{
				aasDest[ePerson][iSide].as[iFrame].sJoints = pcEveryone->GetGame(ePerson, iSide != 0)->as[iFrame].sJoints;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each with how it was before it.
//
//////////////////////////////////////////////////////////////////////////
static CViewRow FindChanged(const CPeopleViewer* pcWas, const CPeopleViewer* pcNow)
{
	CViewRow	cChanged;
	CPixels		cWas;
	CPixels		cNow;
	EFigurePose	ePose;
	int32		iChanged;
	int32		iStep;
	int32		i;

	for (EPaintedPerson ePerson : GetEverybody())
	{
		for (i = 0; i < PERSON_FRAMES * FIGURE_SIDES; i++)
		{
			ePose = GetFramePose(i % PERSON_FRAMES);
			iStep = Greater(GetFrameStep(i % PERSON_FRAMES), GetShownStep(ePose));
			cWas = pcWas->Draw(ePerson, ePose, iStep, i >= PERSON_FRAMES);
			cNow = pcNow->Draw(ePerson, ePose, iStep, i >= PERSON_FRAMES);
			iChanged = CountChanged(cWas, cNow);
			if (iChanged != 0)
			{
				printf("%3d  %-14s %-20s %-5s step %d: %d pixels\n", (int)cChanged.Num() / 2, gasPaintedPeople[ePerson].szName, gasPosePairs[ePose].szName, GetSideName(i >= PERSON_FRAMES), (int)iStep, (int)iChanged);
				cChanged.Add(cWas);
				cChanged.Add(cNow);
			}
		}
	}
	return cChanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowChanged(int iArguments, char** aszArguments)
{
	CPaintedEveryone*	pcEveryone;
	SGamePerson			(*aasWas)[FIGURE_SIDES];
	CPeopleViewer		cWas;
	CPeopleViewer		cNow;
	CViewRow			cChanged;
	char				szName[PAINTING_NAME];
	size				ui;
	bool				bResult;

	pcEveryone = MakeEveryone(true);
	if (pcEveryone == NULL)
	{
		return false;
	}
	aasWas = new SGamePerson[PN_Max][FIGURE_SIDES];
	bResult = LoadPeople(aasWas, pcEveryone, aszArguments[0]);
	if (bResult)
	{
		cWas.Init(pcEveryone->GetPaintings(), aasWas);
		cNow.Init(pcEveryone->GetPaintings(), pcEveryone->GetGame());
		cChanged = FindChanged(&cWas, &cNow);
		printf("%d pictures aren't as they were\n", (int)cChanged.Num() / 2);
		for (ui = 0; ui < cChanged.Num(); ui += CHANGED_ACROSS * CHANGED_ROWS)
		{
			snprintf(szName, PAINTING_NAME, "changed/%02d.png", (int)ui / (CHANGED_ACROSS * CHANGED_ROWS));
			bResult = SaveInLines(cChanged.Slice(ui, ui + CHANGED_ACROSS * CHANGED_ROWS), CHANGED_ACROSS, szName, {2, 46, 62, 8, 2}) && bResult;
		}
	}
	delete[] aasWas;
	ForgetEveryone(pcEveryone);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddBareness(CListOf<SBareness>* pcDest, const SGamePerson* psGame, EPaintedPerson ePerson, bool bBack, int32 iFrame)
{
	SPersonModel	sModel;
	SBareness		sBare;
	CPaints			cSkins;
	int32			iPainted;
	int32			iFigure;

	sModel = MakeModel(&gasPaintedPeople[ePerson], GetFramePose(iFrame), Greater(0, GetFrameStep(iFrame) - 1), bBack);
	cSkins = GetPaints(GetShades(ePerson, WS_Top, BT_Skin));
	for (ECutPart ePart : {CP_Top, CP_Legs})
	{
		iPainted = 0;
		iFigure = 0;
		for (const SPixelOf<SGamePaint>& s : psGame->as[iFrame].ac[ePart])
		{
			iPainted += s.t.uiWhose == PW_Skin;
		}
		for (const SPixelOf<SNearPaint>& s : sModel.ac[ePart])
		{
			iFigure += HasPaint(cSkins, s.t.sPaint);
		}
		sBare = {0, ePerson, bBack, iFrame, ePart, (float64)iPainted / Greater(1, (int32)psGame->as[iFrame].ac[ePart].Num()), (float64)iFigure / Greater(1, (int32)sModel.ac[ePart].Num())};
		sBare.fOver = sBare.fPainted - sBare.fFigure;
		pcDest->Add(sBare);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CheckSkins(int iArguments, char** aszArguments)
{
	CPaintedEveryone*	pcEveryone;
	CListOf<SBareness>	cAll;
	int32				iFrame;
	int32				iSide;
	int32				iBare;

	pcEveryone = MakeEveryone(true);
	if (pcEveryone == NULL)
	{
		return false;
	}
	for (EPaintedPerson ePerson : GetEverybody())
	{
		for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
		{
			for (iFrame = 0; iFrame < PERSON_FRAMES; iFrame++)
			{
				if (GetFramePose(iFrame) != FP_Lying)
				{
					AddBareness(&cAll, pcEveryone->GetGame(ePerson, iSide != 0), ePerson, iSide != 0, iFrame);
				}
			}
		}
	}
	ForgetEveryone(pcEveryone);
	cAll.Sort([](const SBareness& a, const SBareness& b) { return a.fOver > b.fOver; });
	iBare = 0;
	for (const SBareness& s : cAll)
	{
		if (s.fOver > TOO_BARE)
		{
			if (iBare < BARE_SHOWN)
			{
				printf("%-14s %-5s %-20s %d %-4s %.2f, and %.2f on their figure\n", gasPaintedPeople[s.ePerson].szName, GetSideName(s.bBack), gasPosePairs[GetFramePose(s.iFrame)].szName, (int)GetFrameStep(s.iFrame), (s.ePart == CP_Top) ? "top" : "legs", s.fPainted, s.fFigure);
			}
			iBare++;
		}
	}
	printf("%d too bare of %d\n", (int)iBare, (int)cAll.Num());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of its outline's the guide's, and how much its head's changed and its clothes' hues, for each of its six pictures.
//
//////////////////////////////////////////////////////////////////////////
static void ListTake(const CPixels& cGuide, const CPixels& cTake, const char* szName)
{
	SCells		sGuide;
	SCells		sTake;
	SBestCell	sCell;
	int32		i;

	sGuide = SplitCells(cGuide);
	sTake = SplitCells(cTake);
	printf("%-34s", szName);
	for (i = 0; i < GUIDE_CELLS; i++)
	{
		sCell = ScoreCell(sGuide.ac[i], sTake.ac[i]);
		printf("%s%.2f %.2f %.2f", (i == 0) ? "" : "  ", sCell.fOutline, sCell.fHead, sCell.fHue);
	}
	printf("\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ListScores(int iArguments, char** aszArguments)
{
	CPaintings				cPaintings;
	CListOf<EPaintedPerson>	cPeople;
	char					szName[PAINTING_NAME];
	char					szGuide[PAINTING_NAME];
	int32					i;

	if (!FindPeople(&cPeople, iArguments, aszArguments) || !cPaintings.Init())
	{
		return false;
	}
	for (EPaintedPerson ePerson : cPeople)
	{
		for (i = 0; i < 2 * FIGURE_SIDES; i++)
		{
			snprintf(szGuide, PAINTING_NAME, "guides/%s %s %d", gasPaintedPeople[ePerson].szName, GetSideName(i >= 2), (int)i % 2);
			snprintf(szName, PAINTING_NAME, "painted/%s %s %d", gasPaintedPeople[ePerson].szName, GetSideName(i >= 2), (int)i % 2);
			for (const CPixels* pcTake : cPaintings.FindTakes(szName, true))
			{
				ListTake(cPaintings.Get(szGuide), *pcTake, cPaintings.GetName(pcTake));
			}
		}
	}
	return true;
}

