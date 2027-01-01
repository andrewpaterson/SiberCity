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
