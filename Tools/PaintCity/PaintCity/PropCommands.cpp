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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/CityLayout.h"
#include "Commands.h"
#include "PropBacks.h"
#include "PropCommands.h"
#include "PropMoves.h"
#include "PropSheets.h"
#include "PropTables.h"
#include "PropTakes.h"


#define TURNING_WAYS		12		//Round a circle, in rows of so many.
#define TURNING_ACROSS		4
#define RING_WAYS			24		//For each turn of what they're on.
#define RING_ACROSS			12
#define TURNING_BOX			96
#define TURNING_MIDDLE_X	48		//Where the middle of its game cell is in each.
#define TURNING_MIDDLE_Y	88

#define PAGE_WIDE			1000
#define PAGE_EDGE			6
#define PAGE_GAP			8

#define PLAIN_SHEETS		"again plain "
#define PLAIN_WIDE			240
#define PLAIN_LARGER		3


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SaveCells(FILE* pf, SDrawnModel* psDrawn)
{
	CModel*	pcModel;
	int32	x;
	int32	y;
	int32	z;
	uint16	uiKind;

	pcModel = psDrawn->pcModel;
	for (z = 0; z < MODEL_HIGHEST; z++)
	{
		for (y = 0; y < pcModel->miDeep * MODEL_CELLS; y++)
		{
			for (x = 0; x < pcModel->miWide * MODEL_CELLS; x++)
			{
				uiKind = psDrawn->auiKinds[pcModel->GetCellIndex(x, y, z)];
				if (uiKind != MODEL_NO_KIND)
				{
					fprintf(pf, "c %d %d %d %d\n", (int)x, (int)y, (int)z, (int)uiKind);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SaveView(FILE* pf, CModelView* pcView, int32 iTurn)
{
	SViewPixel*	psPixel;
	int32		x;
	int32		y;

	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			psPixel = pcView->Get(x, y);
			if (psPixel->bSeen)
			{
				fprintf(pf, "p %d %d %d %d %d %d %d %d %d %d\n", (int)iTurn, (int)x, (int)y, (int)psPixel->sColour.r, (int)psPixel->sColour.g, (int)psPixel->sColour.b,
					(int)psPixel->uiPart, (int)psPixel->bKeep, (int)psPixel->bWire, (int)psPixel->bTurned);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One line for each prop, each of its cells that has something and each pixel seen of it, to compare with another's.
//
//////////////////////////////////////////////////////////////////////////
static bool SaveProps(int iArguments, char** aszArguments)
{
	CModels			cModels;
	CDrawnModels	cDrawn;
	SDrawnModel*	psDrawn;
	FILE*			pf;
	size			ui;
	int32			iTurn;

	pf = fopen(aszArguments[0], "wb");
	if (pf == NULL)
	{
		printf("%s: can't be written\n", aszArguments[0]);
		return false;
	}
	cModels.Init();
	AddEveryModel(&cModels);
	cDrawn.Init(&cModels, iArguments - 1, &aszArguments[1]);
	for (ui = 0; ui < cDrawn.NumDrawn(); ui++)
	{
		psDrawn = cDrawn.Get(ui);
		fprintf(pf, "prop %s;%d %d\n", psDrawn->pcModel->mszName.Text(), (int)psDrawn->pcModel->miWide, (int)psDrawn->pcModel->miDeep);
		SaveCells(pf, psDrawn);
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			SaveView(pf, &psDrawn->acViews[iTurn], iTurn);
		}
	}
	fclose(pf);
	printf("%s has %d props\n", aszArguments[0], (int)cDrawn.NumDrawn());
	cDrawn.Kill();
	cModels.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool WriteBoxes(int iArguments, char** aszArguments)
{
	CModels			cModels;
	CDrawnModels	cDrawn;
	bool			bResult;

	cModels.Init();
	AddEveryModel(&cModels);
	cDrawn.Init(&cModels);
	bResult = WritePropTables(&cDrawn);
	cDrawn.Kill();
	cModels.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each is a prop's, and says which isn't.
//
//////////////////////////////////////////////////////////////////////////
static bool AreNames(CModels* pcModels, int iNames, char** aszNames)
{
	int	i;

	for (i = 0; i < iNames; i++)
	{
		if (pcModels->Get(aszNames[i]) == NULL)
		{
			printf("nothing's called %s\n", aszNames[i]);
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool Finish(int iArguments, char** aszArguments)
{
	CModels			cModels;
	CDrawnModels	cDrawn;
	CPropPaintings	cPaintings;
	bool			bResult;

	cModels.Init();
	AddEveryModel(&cModels);
	if (!cModels.HasAll(iArguments, aszArguments))
	{
		cModels.Kill();
		return false;
	}
	bResult = cPaintings.Init();
	if (bResult)
	{
		cDrawn.Init(&cModels, iArguments, aszArguments);
		bResult = FinishProps(&cDrawn, &cPaintings);
		cDrawn.Kill();
	}
	cPaintings.Kill();
	cModels.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawGuides(int iArguments, char** aszArguments)
{
	CModels			cModels;
	CDrawnModels	cDrawn;
	bool			bResult;

	cModels.Init();
	AddEveryModel(&cModels);
	cDrawn.Init(&cModels);
	bResult = DrawPropGuides(&cDrawn, aszArguments[0], aszArguments[1], iArguments - 2, &aszArguments[2]);
	cDrawn.Kill();
	cModels.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Only the part of it that turns.
//
//////////////////////////////////////////////////////////////////////////
static void DrawWay(CSheet* pcSheet, CModel* pcModel, int32 iTurn, int32 iBox, int32 iAcross)
{
	CModelView	cView;
	SViewPixel*	psPixel;
	int32		x;
	int32		y;

	pcModel->Draw(&cView, iTurn);
	for (y = cView.GetTop(); y < cView.GetBottom(); y++)
	{
		for (x = cView.GetLeft(); x < cView.GetRight(); x++)
		{
			psPixel = cView.Get(x, y);
			psPixel->bSeen = psPixel->bSeen && psPixel->bTurned;
		}
	}
	OutlineView(&cView);
	for (y = cView.GetTop(); y < cView.GetBottom(); y++)
	{
		for (x = cView.GetLeft(); x < cView.GetRight(); x++)
		{
			if (cView.IsSeen(x, y))
			{
				pcSheet->SetPaint(iBox % iAcross * TURNING_BOX + x + TURNING_MIDDLE_X, iBox / iAcross * TURNING_BOX + y - MODEL_CELLS * 5 / 2 + TURNING_MIDDLE_Y, cView.Get(x, y)->sColour);
			}
		}
	}
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The models are named after which way round they are.  With more than one
// turn, a sheet has all the ways of the first and then those of the next.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawWays(CModels* pcModels, const char* szThing, int32 iWays, int32 iTurns, int32 iAcross)
{
	CSheet	cSheet;
	CChars	szName;
	bool	bResult;
	int32	i;

	cSheet.Init(iAcross * TURNING_BOX, iWays * iTurns / iAcross * TURNING_BOX);
	for (i = 0; i < iWays * iTurns; i++)
	{
		szName.Init(szThing);
		szName.Append(" ")->Append(i % iWays);
		DrawWay(&cSheet, pcModels->Get(szName.Text()), i / iWays, i, iAcross);
		szName.Kill();
	}
	szName.Init(PICTURES_FOLDER "Turning/");
	szName.Append(szThing)->Append(".png");
	bResult = cSheet.SaveChanged(szName.Text());
	szName.Kill();
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawTurning(int iArguments, char** aszArguments)
{
	CFileUtil	cFileUtil;
	CModels		cModels;
	bool		bResult;

	cModels.Init();
	AddTurningModels(&cModels, TURNING_WAYS);
	AddRingModels(&cModels, RING_WAYS);
	cFileUtil.TouchDir(PICTURES_FOLDER "Turning");
	bResult = DrawWays(&cModels, "mesh dish", TURNING_WAYS, 1, TURNING_ACROSS);
	bResult = DrawWays(&cModels, "bar scanner", TURNING_WAYS, 1, TURNING_ACROSS) && bResult;
	bResult = DrawWays(&cModels, "brass rings", RING_WAYS, MODEL_TURNS, RING_ACROSS) && bResult;
	cModels.Kill();
	printf("what turns is drawn\n");
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// How some models look, side by side, or draws them on pcPage if it isn't NULL. Gives how high a page that is.
//
//////////////////////////////////////////////////////////////////////////
static int32 LayOutPage(CSheet* pcPage, CDrawnModels* pcDrawn)
{
	CModelView*	pcView;
	int32		iLeft;
	int32		iTop;
	int32		iRight;
	int32		iBottom;
	int32		iAcross;
	int32		iDown;
	int32		iHigh;
	int32		x;
	int32		y;
	size		ui;

	iAcross = PAGE_EDGE;
	iDown = PAGE_EDGE;
	iHigh = 0;
	for (ui = 0; ui < pcDrawn->NumDrawn(); ui++)
	{
		pcView = &pcDrawn->Get(ui)->acViews[0];
		pcView->FindSeen(&iLeft, &iTop, &iRight, &iBottom);
		if (iAcross + iRight - iLeft > PAGE_WIDE)
		{
			iAcross = PAGE_EDGE;
			iDown += iHigh + PAGE_GAP;
			iHigh = 0;
		}
		for (y = iTop; (pcPage != NULL) && (y < iBottom); y++)
		{
			for (x = iLeft; x < iRight; x++)
			{
				if (pcView->IsSeen(x, y))
				{
					pcPage->SetPaint(iAcross + x - iLeft, iDown + y - iTop, pcView->Get(x, y)->sColour);
				}
			}
		}
		iAcross += iRight - iLeft + PAGE_GAP;
		iHigh = Greater(iHigh, iBottom - iTop);
	}
	return iDown + iHigh + PAGE_EDGE;
}


//////////////////////////////////////////////////////////////////////////
//
// Those whose names start with any of these.
//
//////////////////////////////////////////////////////////////////////////
static void AddNamesStarting(CArrayTemplate<char*>* paszDest, CModels* pcModels, int iStarts, char** aszStarts)
{
	char*	szName;
	size	ui;
	int		i;

	for (ui = 0; ui < pcModels->NumModels(); ui++)
	{
		szName = pcModels->Get(ui)->mszName.Text();
		for (i = 0; i < iStarts; i++)
		{
			if (strncmp(szName, aszStarts[i], strlen(aszStarts[i])) == 0)
			{
				paszDest->Add(&szName);
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool Look(int iArguments, char** aszArguments)
{
	CArrayTemplate<char*>	aszNames;
	CModels					cModels;
	CDrawnModels			cDrawn;
	CSheet					cPage;
	bool					bResult;

	cModels.Init();
	AddEveryModel(&cModels);
	aszNames.Init();
	AddNamesStarting(&aszNames, &cModels, iArguments - 1, &aszArguments[1]);
	if ((iArguments > 1) && (aszNames.NumElements() == 0))
	{
		printf("nothing's called that\n");
		aszNames.Kill();
		cModels.Kill();
		return false;
	}
	cDrawn.Init(&cModels, (int32)aszNames.NumElements(), aszNames.GetData());
	cPage.Init(PAGE_WIDE + 10, LayOutPage(NULL, &cDrawn));
	cPage.Fill(Set32BitColour((uint8)38, (uint8)48, (uint8)52));
	LayOutPage(&cPage, &cDrawn);
	bResult = cPage.SaveChanged(aszArguments[0]);
	printf("%d models\n", (int)cDrawn.NumDrawn());
	cPage.Kill();
	cDrawn.Kill();
	aszNames.Kill();
	cModels.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What's been painted of the oldest props. A tape drive's back is the mainframe's.
//
//////////////////////////////////////////////////////////////////////////
static bool InitPlainPaintings(CPropPaintings* pcPaintings)
{
	bool	bResult;

	bResult = pcPaintings->Init(PLAIN_SHEETS);
	pcPaintings->CopyTurn("mainframe", "tape drive", 1);
	pcPaintings->CopyTurn("mainframe", "tape drive", 2);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SavePlainPage(CDrawnModels* pcDrawn, const char* szFile)
{
	SSheetPlan	asPlans[MODEL_TURNS];
	SSheetTurn*	psTurn;
	CModelView*	pcView;
	CSheet		cPage;
	int32		iHigh;
	int32		x;
	int32		y;
	int32		i;
	size		ui;
	bool		bResult;

	iHigh = 0;
	for (ui = 0; ui < pcDrawn->NumDrawn(); ui++)
	{
		PlanPropSheet(&asPlans[ui], pcDrawn->Get(ui), 0);
		iHigh += asPlans[ui].iHeight;
	}
	cPage.Init(PLAIN_WIDE * PLAIN_LARGER, iHigh * PLAIN_LARGER);
	cPage.Fill(Set32BitColour((uint8)24, (uint8)30, (uint8)34));
	iHigh = 0;
	for (ui = 0; ui < pcDrawn->NumDrawn(); ui++)
	{
		for (i = 0; i < asPlans[ui].iTurns; i++)
		{
			psTurn = &asPlans[ui].asTurns[i];
			pcView = &pcDrawn->Get(ui)->acViews[psTurn->iTurn];
			for (y = 0; y < psTurn->iHeight * PLAIN_LARGER; y++)
			{
				for (x = 0; x < psTurn->iWidth * PLAIN_LARGER; x++)
				{
					if (pcView->IsSeen(psTurn->iViewLeft + x / PLAIN_LARGER, psTurn->iViewTop + y / PLAIN_LARGER))
					{
						cPage.SetPaint(psTurn->iLeft * PLAIN_LARGER + x, (iHigh + psTurn->iTop) * PLAIN_LARGER + y, pcView->Get(psTurn->iViewLeft + x / PLAIN_LARGER, psTurn->iViewTop + y / PLAIN_LARGER)->sColour);
					}
				}
			}
		}
		iHigh += asPlans[ui].iHeight;
	}
	bResult = cPage.SaveChanged(szFile);
	cPage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool LookPlain(CDrawnModels* pcDrawn, const char* szFile)
{
	CPropPaintings	cPaintings;
	SDrawnModel*	psDrawn;
	bool			bResult;
	size			ui;
	int32			iTurn;

	bResult = InitPlainPaintings(&cPaintings);
	for (ui = 0; bResult && (ui < pcDrawn->NumDrawn()); ui++)
	{
		psDrawn = pcDrawn->Get(ui);
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			PaintView(&psDrawn->acViews[iTurn], psDrawn->pcModel->mszName.Text(), iTurn, &cPaintings);
		}
	}
	bResult = bResult && SavePlainPage(pcDrawn, szFile);
	cPaintings.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool FinishPlain(CDrawnModels* pcDrawn)
{
	CPropPaintings	cPaintings;
	bool			bResult;

	bResult = InitPlainPaintings(&cPaintings) && FinishProps(pcDrawn, &cPaintings);
	cPaintings.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool RunPlain(int iArguments, char** aszArguments)
{
	char			aszNames[4][20] = {"swivel chair:0123", "mainframe:0123", "tape drive:03", "billboard:0123"};
	char*			apszNames[4] = {aszNames[0], aszNames[1], aszNames[2], aszNames[3]};
	CModels			cModels;
	CDrawnModels	cDrawn;
	bool			bResult;

	cModels.Init();
	AddPlainModels(&cModels);
	cDrawn.Init(&cModels);
	if ((iArguments == 2) && (strcmp(aszArguments[0], "look") == 0))
	{
		bResult = LookPlain(&cDrawn, aszArguments[1]);
	}
	else if ((iArguments == 2) && (strcmp(aszArguments[0], "guides") == 0))
	{
		bResult = DrawPropGuides(&cDrawn, "again plain", aszArguments[1], 4, apszNames);
	}
	else if (strcmp(aszArguments[0], "finish") == 0)
	{
		bResult = FinishPlain(&cDrawn);
	}
	else
	{
		printf("PaintCity props plain look <out.png>, guides <strip.png> or finish\n");
		bResult = false;
	}
	cDrawn.Kill();
	cModels.Kill();
	return bResult;
}


static const SCommand	gasPropCommands[] =
{
	{"boxes",	0,	WriteBoxes,		"",								"the tables in SiberCityLib's PropBoxes.cpp and the props' numbers in its Props.h, from their models"},
	{"guides",	3,	DrawGuides,		"<tag> <strip.png> <names...>",	"guides to paint, several props on each.  A name may end in its turns: \"roof hut:03\""},
	{"finish",	0,	Finish,			"[names...]",					"Pictures/Props, painted where there's a painting"},
	{"takes",	2,	LookAtTakes,	"<out.png> <names or sheets...>",	"a page of what was painted again: each one's guide and its takes, and how much of it they've lost.  \"radio:2\" is one turn"},
	{"choose",	2,	ChooseTakes,	"<name> <take>...",				"which take is used, in better.json.  \"radio:2\" 0 is none of them for that turn"},
	{"backs",	1,	FindPlainBacks,	"<out.png> [names...]",			"a page of those whose backs are still plain, or all that are named, in their four turns"},
	{"turning",	0,	DrawTurning,	"",								"Pictures/Turning, what turns, each way round"},
	{"moves",	1,	LookAtMoves,	"<out.png>",					"What turns or changes in a room, each frame as the city draws it"},
	{"plain",	1,	RunPlain,		"look <out.png> | guides <strip.png> | finish",	"the swivel chair, mainframe, tape drive and billboard, whose cells are in Props.cpp"},
	{"look",	1,	Look,			"<out.png> [names...]",			"a page of models: those whose names start so"},
	{"save",	1,	SaveProps,		"<file> [names...]",			"their cells and pixels as text, to compare with another's"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunPropCommand(int iArguments, char** aszArguments)
{
	return RunCommand(gasPropCommands, sizeof(gasPropCommands) / sizeof(SCommand), "props ", iArguments, aszArguments);
}

