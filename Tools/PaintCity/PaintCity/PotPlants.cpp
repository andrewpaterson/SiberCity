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
#include "LeafShadows.h"
#include "PlantPictures.h"
#include "PotPlants.h"
#include "PropSheets.h"
#include "PythonMath.h"
#include "StandingPlant.h"


#define POT_RAYS		10
#define POT_LOOSE		3		//Pixels that touch nothing else, and would hang in the air.
#define POT_EDGE		2		//Pixels between the widest plant and its turn's sides.
#define EMPTY_BALCONY	PICTURES_FOLDER "Props/balcony 40725b47.png"
#define GREEN_BALCONY	PICTURES_FOLDER "Props/balcony plants 486c459b.png"


//////////////////////////////////////////////////////////////////////////
//
// A tree's stages that are drawn: it's lush, or well, thin and dead.
//
//////////////////////////////////////////////////////////////////////////
static bool HasStage(const SGrownPot* psPot, int32 iStage)
{
	if (!psPot->bStages)
	{
		return iStage == 0;
	}
	return (iStage != 0) && (iStage != PLANT_DYING);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void GetPotName(CChars* pszDest, const SGrownPot* psPot, int32 iStage)
{
	pszDest->Init(psPot->szName);
	if (psPot->bStages)
	{
		pszDest->Append(" ")->Append(GetPlantStageName(iStage));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void GetPotFile(CChars* pszDest, const char* szPlant)
{
	pszDest->Init(PLANTS_FOLDER "pots/");
	pszDest->Append(szPlant)->Append(".png");
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void GetPotDrawing(CChars* pszDest, const SGrownPot* psPot, const char* szWork, int32 iStage)
{
	CChars	szName;

	GetPotName(&szName, psPot, iStage);
	pszDest->Init(szWork);
	pszDest->Append("/")->Append(&szName);
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void AddPotDrawings(CArrayTemplate<SPlantDrawing>* pasDrawings, const SGrownPot* psPot, const char* szBuilder, const char* szWork)
{
	SPlantDrawing*	psDrawing;
	int32			i;

	for (i = 0; i < PLANT_STAGES; i++)
	{
		if (HasStage(psPot, i))
		{
			psDrawing = pasDrawings->Add();
			psDrawing->szBuilder = szBuilder;
			psDrawing->szOptions.Init(psPot->szOptions);
			psDrawing->szOptions.Append(" --stage ")->Append(GetPlantStageName(i));
			GetPotDrawing(&psDrawing->szTo, psPot, szWork, i);
			psDrawing->iScale = DRAWN_SCALE;
			psDrawing->iRays = POT_RAYS;
			psDrawing->iLayers = 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much its drawings are shrunk by, from the one with the most leaves.
//
//////////////////////////////////////////////////////////////////////////
static bool FitPot(SPlantCut* psCut, const SGrownPot* psPot, CSheet* pcDrawing)
{
	SPoint	sFrom;
	SPoint	sTo;
	float64	fHigh;
	float64	fFar;
	int32	iTurn;

	fHigh = 0;
	fFar = 0;
	for (iTurn = 0; iTurn < DRAWN_TURNS; iTurn++)
	{
		if (!FindDrawn(pcDrawing, iTurn, &sFrom, &sTo))
		{
			printf("%s: there's nothing in one of its turns\n", psPot->szName);
			return false;
		}
		fHigh = PyGreater(fHigh, TREE_FOOT_Y - sFrom.y / (float64)DRAWN_SCALE);
		fFar = PyGreater(fFar, PyGreater(TREE_FOOT_X - sFrom.x / (float64)DRAWN_SCALE, sTo.x / (float64)DRAWN_SCALE - TREE_FOOT_X));
	}
	psCut->sSize = {POT_WIDE, POT_HIGH, POT_FOOT, 1, 1};
	psCut->iTurnWide = TREE_TURN_WIDE;
	psCut->fFootAcross = TREE_FOOT_X;
	psCut->iFootDown = TREE_FOOT_Y;
	psCut->fFactor = PyLesser(psPot->iHigh / fHigh, (POT_WIDE / 2 - POT_EDGE) / fFar);
	psCut->iUp = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool MakePotStage(const SGrownPot* psPot, CSheet* pcDrawing, const SPlantCut& sCut, int32 iStage)
{
	CPlantPixels	acTurns[DRAWN_TURNS];
	SPlantShades	sShades;
	CPixels			cColoured;
	CPointSet		cLines;
	CSheet			cSheet;
	CChars			szName;
	CChars			szFile;
	bool			bResult;
	int32			iTurn;

	for (iTurn = 0; iTurn < DRAWN_TURNS; iTurn++)
	{
		acTurns[iTurn] = ShrinkPlant(&psPot->sLook, psPot->fTwigs, iStage, pcDrawing, iTurn, sCut);
		for (const CPointSet& cPiece : Pieces(acTurns[iTurn].GetPoints()))
		{
			for (const SPoint& s : cPiece)
			{
				if (cPiece.Num() <= POT_LOOSE)
				{
					acTurns[iTurn].Remove(s);
				}
			}
		}
	}
	sShades = GetPlantShades(acTurns);
	cSheet.Init(POT_WIDE * DRAWN_TURNS, POT_HIGH);
	cSheet.Fill(COLOUR_CLEAR);
	for (iTurn = 0; iTurn < DRAWN_TURNS; iTurn++)
	{
		cLines = FindUndersides(acTurns[iTurn]);
		cColoured = ColourPlant(&psPot->sLook, iStage, HangOver(acTurns[iTurn], cLines, sShades), sShades, false);
		for (const CPixels::SPixel& s : InkPlant(cColoured, cLines))
		{
			if ((s.x >= 0) && (s.x < POT_WIDE) && (s.y >= 0) && (s.y < POT_HIGH))
			{
				cSheet.SetPaint(iTurn * POT_WIDE + s.x, s.y, s.t);
			}
		}
	}
	GetPotName(&szName, psPot, iStage);
	GetPotFile(&szFile, szName.Text());
	bResult = cSheet.SaveChanged(szFile.Text());
	szFile.Kill();
	szName.Kill();
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool MakePot(const SGrownPot* psPot, const char* szWork)
{
	SPlantCut	sCut;
	CSheet		cDrawing;
	CChars		szFile;
	bool		bFitted;
	bool		bResult;
	int32		i;

	bFitted = false;
	bResult = true;
	for (i = 0; bResult && (i < PLANT_STAGES); i++)
	{
		if (!HasStage(psPot, i))
		{
			continue;
		}
		GetPotDrawing(&szFile, psPot, szWork, i);
		szFile.Append(".png");
		bResult = cDrawing.LoadWhole(szFile.Text());
		szFile.Kill();
		if (bResult)
		{
			bFitted = bFitted || FitPot(&sCut, psPot, &cDrawing);
			bResult = bFitted && MakePotStage(psPot, &cDrawing, sCut, i);
			cDrawing.Kill();
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The balcony's own picture was painted before there were models, so there's one here only to say what's in front of what.
//
//////////////////////////////////////////////////////////////////////////
static void AddGreenBalcony(CModel* pcModel)
{
	pcModel->Box(0, 0, 0, 8, 5, 1, Rgb(60, 70, 74), FK_SteelGirder);
	pcModel->Box(0, 0, 1, 1, 5, 5, Rgb(60, 70, 74), FK_CorrugatedSteel);
	pcModel->Box(7, 0, 1, 8, 5, 5, Rgb(60, 70, 74), FK_CorrugatedSteel);
	pcModel->Box(0, 4, 1, 8, 5, 5, Rgb(60, 70, 74), FK_CorrugatedSteel);
	pcModel->Room(1, 2, 1, 4, 4, 5, FK_PlanterBox);
	pcModel->Room(1, 2, 5, 4, 4, 7, FK_Leaves);
	pcModel->Room(5, 3, 1, 7, 4, 6, FK_Leaves);
	AddStandingPlant(pcModel, "clipped box", SFloat64Vec3(2.5, 2.4, 4.4), 1);
	AddStandingPlant(pcModel, "small clipped box", SFloat64Vec3(5.9, 2.7, 3.6), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever's seen of the plants goes over the empty one's picture, which is as much lower as it has less above it.
//
//////////////////////////////////////////////////////////////////////////
bool MakeBalcony(void)
{
	SDrawnModel	sDrawn;
	SSheetPlan	sPlan;
	SSheetTurn*	psTurn;
	SViewPixel*	psPixel;
	CModel		cModel;
	CSheet		cEmpty;
	CSheet		cGreen;
	bool		bResult;
	int32		iLower;
	int32		i;
	int32		x;
	int32		y;

	if (!cEmpty.LoadWhole(EMPTY_BALCONY))
	{
		return false;
	}
	cModel.Init("balcony plants", 1, 1, 1);
	AddGreenBalcony(&cModel);
	memset(&sDrawn, 0, sizeof(SDrawnModel));
	sDrawn.pcModel = &cModel;
	sDrawn.auiKinds = (uint16*)calloc(cModel.NumCells(), sizeof(uint16));
	cModel.FillCells(sDrawn.auiKinds);
	for (i = 0; i < MODEL_TURNS; i++)
	{
		cModel.Draw(&sDrawn.acViews[i], i);
	}
	PlanPropSheet(&sPlan, &sDrawn, 0);
	iLower = sPlan.iHeight - cEmpty.GetHeight();
	bResult = (sPlan.iWidth == cEmpty.GetWidth()) && (iLower >= 0);
	if (bResult)
	{
		cGreen.Init(sPlan.iWidth, sPlan.iHeight);
		cGreen.Fill(COLOUR_CLEAR);
		for (y = 0; y < cEmpty.GetHeight(); y++)
		{
			for (x = 0; x < cEmpty.GetWidth(); x++)
			{
				cGreen.Set(x, y + iLower, cEmpty.Get(x, y));
			}
		}
		for (i = 0; i < sPlan.iTurns; i++)
		{
			psTurn = &sPlan.asTurns[i];
			for (y = 0; y < psTurn->iHeight; y++)
			{
				for (x = 0; x < psTurn->iWidth; x++)
				{
					psPixel = sDrawn.acViews[psTurn->iTurn].Get(psTurn->iViewLeft + x, psTurn->iViewTop + y);
					if ((psPixel != NULL) && psPixel->bSeen && psPixel->bPlainEdge)
					{
						cGreen.SetPaint(psTurn->iLeft + x, psTurn->iTop + y, psPixel->sColour);
					}
				}
			}
		}
		bResult = cGreen.SaveChanged(GREEN_BALCONY);
		cGreen.Kill();
	}
	else
	{
		printf("%s: is %d by %d, and not as wide as %d\n", EMPTY_BALCONY, (int)cEmpty.GetWidth(), (int)cEmpty.GetHeight(), (int)sPlan.iWidth);
	}
	for (i = 0; i < MODEL_TURNS; i++)
	{
		sDrawn.acViews[i].Kill();
	}
	free(sDrawn.auiKinds);
	cModel.Kill();
	cEmpty.Kill();
	return bResult;
}

