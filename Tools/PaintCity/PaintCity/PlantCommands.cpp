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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "Commands.h"
#include "HedgePieces.h"
#include "LayerSheets.h"
#include "PlantCommands.h"
#include "PlantLayers.h"
#include "PlantPictures.h"
#include "PotPlants.h"
#include "TextFiles.h"


#define ALL_PLANTS		"all"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GetTreeName(CChars* pszDest, int32 iTree)
{
	SSizedTree	sTree;

	GetSizedTree(&sTree, iTree);
	*pszDest = sTree.szName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GetHedgeName(CChars* pszDest, int32 iHedge) { pszDest->Init(GetGrownHedge(iHedge)->szName); }
static void GetPotPlantName(CChars* pszDest, int32 iPot) { pszDest->Init(GetGrownPot(iPot)->szName); }


//////////////////////////////////////////////////////////////////////////
//
// False if one that's asked for isn't one of them, and it says what they are.
//
//////////////////////////////////////////////////////////////////////////
static bool FindAsked(CListOf<int32>* pcDest, int32 iNum, void (*fGetName)(CChars* pszDest, int32 iPlant), int iArguments, char** aszArguments)
{
	CChars	szName;
	bool	bFound;
	int		iName;
	int32	i;

	for (iName = 0; iName < iArguments; iName++)
	{
		bFound = false;
		for (i = 0; i < iNum; i++)
		{
			fGetName(&szName, i);
			if ((strcmp(aszArguments[iName], ALL_PLANTS) == 0) || szName.Equals(aszArguments[iName]))
			{
				pcDest->Add(i);
				bFound = true;
			}
			szName.Kill();
		}
		if (!bFound)
		{
			printf("%s isn't one of:", aszArguments[iName]);
			for (i = 0; i < iNum; i++)
			{
				fGetName(&szName, i);
				printf("%s %s", (i == 0) ? "" : ",", szName.Text());
				szName.Kill();
			}
			printf("\n");
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// All are drawn first, as that's what takes the time.
//
//////////////////////////////////////////////////////////////////////////
static bool MakeTrees(int iArguments, char** aszArguments)
{
	CArrayTemplate<SPlantDrawing>	asDrawings;
	CListOf<int32>					cAsked;
	CLayerSheets					cSheets;
	SSizedTree						sTree;
	CChars							szWhole;
	CFileUtil						cFileUtil;
	bool							bResult;

	if (!FindAsked(&cAsked, NumSizedTrees(), GetTreeName, iArguments - 2, &aszArguments[2]))
	{
		return false;
	}
	szWhole.Init(aszArguments[1]);
	szWhole.Append("/whole");
	cFileUtil.MakeDirs(false, aszArguments[1], szWhole.Text(), NULL);
	szWhole.Kill();
	asDrawings.Init();
	for (int32 iTree : cAsked)
	{
		GetSizedTree(&sTree, iTree);
		AddTreeDrawings(&asDrawings, &sTree, aszArguments[0], aszArguments[1]);
		sTree.szName.Kill();
	}
	bResult = DrawPlants(&asDrawings);
	KillDrawings(&asDrawings);
	if (!bResult)
	{
		return false;
	}
	for (int32 iTree : cAsked)
	{
		GetSizedTree(&sTree, iTree);
		cSheets.Init(&sTree, aszArguments[1]);
		bResult = cSheets.Make() && bResult;
		cSheets.Kill();
		sTree.szName.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool MakeHedges(int iArguments, char** aszArguments)
{
	CArrayTemplate<SPlantDrawing>	asDrawings;
	CListOf<int32>					cAsked;
	CHedgePieces					cPieces;
	CFileUtil						cFileUtil;
	bool							bResult;

	if (!FindAsked(&cAsked, NumGrownHedges(), GetHedgeName, iArguments - 2, &aszArguments[2]))
	{
		return false;
	}
	cFileUtil.MakeDirs(false, aszArguments[1], NULL);
	asDrawings.Init();
	for (int32 iHedge : cAsked)
	{
		AddHedgeDrawings(&asDrawings, GetGrownHedge(iHedge), aszArguments[0], aszArguments[1]);
	}
	bResult = DrawPlants(&asDrawings);
	KillDrawings(&asDrawings);
	if (!bResult)
	{
		return false;
	}
	for (int32 iHedge : cAsked)
	{
		cPieces.Init(GetGrownHedge(iHedge), aszArguments[1]);
		bResult = cPieces.Make() && bResult;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The balcony's picture has some of them on it, so it's made again too.
//
//////////////////////////////////////////////////////////////////////////
static bool MakePots(int iArguments, char** aszArguments)
{
	CArrayTemplate<SPlantDrawing>	asDrawings;
	CListOf<int32>					cAsked;
	CFileUtil						cFileUtil;
	bool							bResult;

	if (!FindAsked(&cAsked, NumGrownPots(), GetPotPlantName, iArguments - 2, &aszArguments[2]))
	{
		return false;
	}
	cFileUtil.MakeDirs(false, aszArguments[1], PLANTS_FOLDER "pots", NULL);
	asDrawings.Init();
	for (int32 iPot : cAsked)
	{
		AddPotDrawings(&asDrawings, GetGrownPot(iPot), aszArguments[0], aszArguments[1]);
	}
	bResult = DrawPlants(&asDrawings);
	KillDrawings(&asDrawings);
	for (int32 iPot : cAsked)
	{
		bResult = bResult && MakePot(GetGrownPot(iPot), aszArguments[1]);
	}
	return bResult && MakeBalcony();
}


//////////////////////////////////////////////////////////////////////////
//
// A tree and its stage, as "birch lush 2", and its sheet of layers.  False if it isn't one, and it says so.  The tree's name is to be killed if it is.
//
//////////////////////////////////////////////////////////////////////////
static bool LoadLayers(SSizedTree* psTree, CSheet* pcDest, const char* szProp, const char* szTurn, int32* piTurn)
{
	CChars	szName;
	CChars	szFile;
	bool	bFound;
	int32	iStage;
	int32	i;

	*piTurn = szTurn[0] - '1';
	bFound = false;
	for (i = 0; !bFound && (i < NumSizedTrees()); i++)
	{
		GetSizedTree(psTree, i);
		for (iStage = 0; iStage < PLANT_STAGES; iStage++)
		{
			GetPlantPropName(&szName, psTree->szName.Text(), iStage);
			bFound = szName.Equals(szProp) || bFound;
			szName.Kill();
		}
		if (!bFound)
		{
			psTree->szName.Kill();
		}
	}
	if (bFound && ((strlen(szTurn) != 1) || (*piTurn < 0) || (*piTurn >= SWAY_TURNS)))
	{
		psTree->szName.Kill();
		bFound = false;
	}
	if (!bFound)
	{
		printf("%s %s isn't a tree, its stage and a turn, as \"birch lush 2\" 1\n", szProp, szTurn);
		return false;
	}
	szFile.Init(PLANT_LAYERS_FOLDER);
	szFile.Append(szProp)->Append(".png");
	bFound = pcDest->LoadWhole(szFile.Text());
	szFile.Kill();
	if (!bFound)
	{
		psTree->szName.Kill();
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TakeTurnOut(int iArguments, char** aszArguments)
{
	SSizedTree	sTree;
	CSheet		cSheet;
	CSheet		cTurn;
	bool		bResult;
	int32		iWide;
	int32		iTurn;
	int32		x;
	int32		y;

	if (!LoadLayers(&sTree, &cSheet, aszArguments[0], aszArguments[1], &iTurn))
	{
		return false;
	}
	iWide = cSheet.GetWidth() / SWAY_TURNS;
	cTurn.Init(iWide, SWAY_SHEET);
	for (y = 0; y < SWAY_SHEET; y++)
	{
		for (x = 0; x < iWide; x++)
		{
			cTurn.Set(x, y, cSheet.Get(iTurn * iWide + x, y));
		}
	}
	bResult = cTurn.SaveChanged(aszArguments[2]);
	cTurn.Kill();
	cSheet.Kill();
	sTree.szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of its layers' pixels weren't painted, and so stay as they were.  Each layer keeps its shape, so that it still fits the others and moves as it did.
//
//////////////////////////////////////////////////////////////////////////
static int32 PutTurnIn(CSheet* pcSheet, CSheet* pcPainted, int32 iTurn)
{
	int32	iMissed;
	int32	iWide;
	int32	x;
	int32	y;

	iMissed = 0;
	iWide = pcPainted->GetWidth();
	for (y = 0; y < SWAY_SHEET; y++)
	{
		for (x = 0; x < iWide; x++)
		{
			if (!pcSheet->IsClear(iTurn * iWide + x, y))
			{
				if (pcPainted->IsClear(x, y))
				{
					iMissed++;
				}
				else
				{
					pcSheet->SetPaint(iTurn * iWide + x, y, pcPainted->GetPaint(x, y));
				}
			}
		}
	}
	return iMissed;
}


//////////////////////////////////////////////////////////////////////////
//
// The tree in its four turns, put together from its sheet.
//
//////////////////////////////////////////////////////////////////////////
static bool BuildWhole(const SSizedTree* psTree, CSheet* pcSheet, const char* szProp)
{
	CSwayPlaces	cPlaces;
	CSheet		cWhole;
	CChars		szText;
	CChars		szFile;
	bool		bResult;

	szFile.Init(PLANT_LAYERS_FOLDER);
	szFile.Append(psTree->szName.Text())->Append(".txt");
	bResult = ReadText(&szText, szFile.Text());
	szFile.Kill();
	if (!bResult)
	{
		return false;
	}
	cPlaces.Init();
	bResult = cPlaces.Read(szText.Text());
	szText.Kill();
	if (bResult)
	{
		cWhole.Init(psTree->psSize->iWide * SWAY_TURNS, psTree->psSize->iHigh);
		PutLayersTogether(&cWhole, pcSheet, &cPlaces);
		szFile.Init(PLANTS_FOLDER);
		szFile.Append(szProp)->Append(".png");
		bResult = cWhole.SaveChanged(szFile.Text());
		szFile.Kill();
		cWhole.Kill();
	}
	cPlaces.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool PutTurnBack(int iArguments, char** aszArguments)
{
	SSizedTree	sTree;
	CSheet		cSheet;
	CSheet		cPainted;
	CChars		szFile;
	bool		bResult;
	int32		iMissed;
	int32		iWide;
	int32		iTurn;

	if (!LoadLayers(&sTree, &cSheet, aszArguments[0], aszArguments[1], &iTurn))
	{
		return false;
	}
	iWide = cSheet.GetWidth() / SWAY_TURNS;
	bResult = cPainted.LoadWhole(aszArguments[2]);
	if (bResult && ((cPainted.GetWidth() != iWide) || (cPainted.GetHeight() != SWAY_SHEET)))
	{
		printf("%s: it's %d by %d, and not %d by %d\n", aszArguments[2], (int)cPainted.GetWidth(), (int)cPainted.GetHeight(), (int)iWide, SWAY_SHEET);
		bResult = false;
	}
	if (bResult)
	{
		iMissed = PutTurnIn(&cSheet, &cPainted, iTurn);
		szFile.Init(PLANT_LAYERS_FOLDER);
		szFile.Append(aszArguments[0])->Append(".png");
		bResult = cSheet.SaveChanged(szFile.Text()) && BuildWhole(&sTree, &cSheet, aszArguments[0]);
		szFile.Kill();
		printf("%s: turn %d is in, with %d pixels that weren't painted\n", aszArguments[0], (int)iTurn + 1, (int)iMissed);
	}
	cPainted.Kill();
	cSheet.Kill();
	sTree.szName.Kill();
	return bResult;
}


static const SCommand	gasPlantCommands[] =
{
	{"trees",	3,	MakeTrees,		"<TreeBuilder> <work folder> all|<tree>...",	"trees' and shrubs' layers, " PLANT_LAYERS_FOLDER ", from TreeBuilder's drawings.  Those stay in the work folder and are used again: "
																					"delete a plant's to have it drawn anew.  The trees put together are in <work folder>/whole"},
	{"hedges",	3,	MakeHedges,		"<TreeBuilder> <work folder> all|<hedge>...",	"hedges, " PLANTS_FOLDER "<hedge> hedge <stage>.png, a piece of each a game cell long in its four turns"},
	{"pots",	3,	MakePots,		"<TreeBuilder> <work folder> all|<plant>...",	"the small plants that stand in props' models, " PLANTS_FOLDER "pots, and the balcony that has some on it"},
	{"out",		3,	TakeTurnOut,	"<tree and stage> <turn> <picture.png>",		"a turn's layers, to paint.  \"birch lush 2\" is a tree and its stage, and a turn's 1 to 4"},
	{"in",		3,	PutTurnBack,	"<tree and stage> <turn> <painted.png>",		"puts them back, painted, and then the tree itself.  Only their colours are taken"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunPlantCommand(int iArguments, char** aszArguments)
{
	return RunCommand(gasPlantCommands, sizeof(gasPlantCommands) / sizeof(SCommand), "plants ", iArguments, aszArguments);
}

