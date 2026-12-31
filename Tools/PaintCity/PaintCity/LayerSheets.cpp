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
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextParser.h"
#include "LayerSheets.h"
#include "PlantLayers.h"
#include "PythonMath.h"
#include "TextFiles.h"


#define TREE_TURN_WIDE	188		//A turn of TreeBuilder's at scale 1,
#define TREE_TURN_HIGH	224
#define TREE_FOOT_X		94		//and where its trunk stands in it.
#define TREE_FOOT_Y		180
#define TREE_RAYS		10
#define WHOLE_TREE		-1		//Instead of a layer.
#define LAYER_GAP		2		//Between them on the sheet.
#define BOX_BITS		22		//As PIL has them when it makes a picture smaller.
#define BELOW_LEAST		8		//Pixels in a row, for a bush's leaves to be that far below its foot.
#define BELOW_LIGHT		100
#define MEND_ABOVE		10		//Rows over a trunk's foot, where what branches left in it isn't filled any more.
#define MEND_REACH		3
#define STEM_ROWS		6		//How far up behind the leaves a bush's stem goes.
#define STEM_REACH		9		//How far from the middle its dead one's looked for.


//A box round a layer, of what it has in any of the stages.
struct SLayerBox
{
	int32	iLayer;
	SPoint	sFrom;
	SPoint	sTo;
	SPoint	sSheet;

	int32	Wide(void) const { return sTo.x - sFrom.x; }
	int32	High(void) const { return sTo.y - sFrom.y; }
};


struct SStageJob
{
	CLayerSheets*	pcSheets;
	int32			iStage;
	bool			bDone;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStageJob(void* pvJob)
{
	SStageJob*	psJob;

	psJob = (SStageJob*)pvJob;
	psJob->bDone = psJob->pcSheets->MakeStage(psJob->iStage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetPlantPropName(CChars* pszDest, const char* szTree, int32 iStage)
{
	const char*	szNumber;

	szNumber = FindTreeNumber(szTree);
	pszDest->Init(szTree, 0, (size)(szNumber - szTree));
	pszDest->Append(" ")->Append(GetPlantStageName(iStage))->Append(szNumber);
}


//////////////////////////////////////////////////////////////////////////
//
// A tree's picture in the work folder, without what's after its stage.
//
//////////////////////////////////////////////////////////////////////////
static void GetDrawingName(CChars* pszDest, const char* szWork, const char* szTree, int32 iStage)
{
	pszDest->Init(szWork);
	pszDest->Append("/")->Append(szTree)->Append(" ")->Append(GetPlantStageName(iStage));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddTreeDrawings(CArrayTemplate<SPlantDrawing>* pasDrawings, const SSizedTree* psTree, const char* szBuilder, const char* szWork)
{
	SPlantDrawing*	psDrawing;
	int32			i;

	for (i = 0; i < PLANT_STAGES; i++)
	{
		psDrawing = pasDrawings->Add();
		psDrawing->szBuilder = szBuilder;
		psDrawing->szOptions.Init(psTree->psTree->szOptions);
		psDrawing->szOptions.Append(" --age ")->Append(psTree->iAge)->Append(" --stage ")->Append(GetPlantStageName(i));
		GetDrawingName(&psDrawing->szTo, szWork, psTree->szName.Text(), i);
		psDrawing->iScale = DRAWN_SCALE;
		psDrawing->iRays = TREE_RAYS;
		psDrawing->iLayers = psTree->psSize->iLayers;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLayerSheets::Init(const SSizedTree* psTree, const char* szWork)
{
	int32	i;

	for (i = 0; i < PLANT_STAGES; i++)
	{
		masStages[i] = SLayerStage();
	}
	for (i = 0; i < DRAWN_TURNS; i++)
	{
		masOrders[i] = SLayerOrder();
	}
	mpsTree = psTree;
	mszWork = szWork;
	masDrawn.Init();
	mcPlaces.Init();
	miSheetWide = SWAY_SHEET;
	msCut.sSize = *psTree->psSize;
	msCut.iTurnWide = TREE_TURN_WIDE;
	msCut.fFootAcross = TREE_FOOT_X;
	msCut.iFootDown = TREE_FOOT_Y;
	msCut.fFactor = 1;
	msCut.iUp = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLayerSheets::Kill(void)
{
	mcPlaces.Kill();
	masDrawn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayerSheets::LoadDrawing(CSheet* pcDest, int32 iStage, int32 iLayer)
{
	CChars	szFile;
	bool	bResult;

	GetDrawingName(&szFile, mszWork, mpsTree->szName.Text(), iStage);
	if (iLayer != WHOLE_TREE)
	{
		szFile.Append(" layer ")->Append(iLayer);
	}
	szFile.Append(".png");
	bResult = pcDest->LoadWhole(szFile.Text());
	if (bResult && ((pcDest->GetWidth() != TREE_TURN_WIDE * DRAWN_SCALE * DRAWN_TURNS) || (pcDest->GetHeight() != TREE_TURN_HIGH * DRAWN_SCALE)))
	{
		printf("%s: isn't the size that TreeBuilder's drawings are\n", szFile.Text());
		pcDest->Kill();
		bResult = false;
	}
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A line that says what each number is, and then a line for each layer of each turn.
//
//////////////////////////////////////////////////////////////////////////
bool CLayerSheets::ReadDrawn(void)
{
	CTextParser	cParser;
	SDrawnLayer	sDrawn;
	CChars		szFile;
	CChars		szText;
	bool		bResult;
	int32		i;

	GetDrawingName(&szFile, mszWork, mpsTree->szName.Text(), 0);
	szFile.Append(" layers.txt");
	bResult = ReadText(&szText, szFile.Text());
	if (bResult)
	{
		cParser.Init(szText.Text());
		cParser.FindEndOfLine();
		cParser.SkipWhitespace();
		while (bResult && !cParser.mbOutsideText)
		{
			bResult = (cParser.GetInteger(&sDrawn.iTurn) == TRITRUE) && (cParser.GetInteger(&sDrawn.iLayer) == TRITRUE) && (cParser.GetFloat(&sDrawn.fDepth) == TRITRUE);
			for (i = 0; bResult && (i < 6); i++)
			{
				bResult = cParser.GetFloat(&sDrawn.afPlaces[i]) == TRITRUE;
			}
			bResult = bResult && (cParser.GetFloat(&sDrawn.fWeight) == TRITRUE) && (sDrawn.iTurn >= 1) && (sDrawn.iTurn <= DRAWN_TURNS) && (sDrawn.iLayer >= 0) && (sDrawn.iLayer < SWAY_LAYERS);
			sDrawn.iTurn--;
			masDrawn.Add(&sDrawn);
			cParser.SkipWhitespace();
		}
		cParser.Kill();
		szText.Kill();
		if (!bResult)
		{
			printf("%s: isn't what TreeBuilder writes of a tree's layers\n", szFile.Text());
		}
	}
	szFile.Kill();
	return bResult && (NumLayers() != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Each turn has the same ones, numbered from the trunk's 0.
//
//////////////////////////////////////////////////////////////////////////
int32 CLayerSheets::NumLayers(void)
{
	int32	iLayers;
	size	ui;

	iLayers = 0;
	for (ui = 0; ui < masDrawn.NumElements(); ui++)
	{
		iLayers += (masDrawn.Get(ui)->iTurn == 0) ? 1 : 0;
	}
	return iLayers;
}


//////////////////////////////////////////////////////////////////////////
//
// The average of iNum pixels of 255 that iHave of are light, as PIL works it out.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetBoxLight(int32 iLights, int32 iNum)
{
	return (iLights * (int32)(.5 + (1 << BOX_BITS) / (float64)iNum) + (1 << (BOX_BITS - 1))) >> BOX_BITS;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a line's pixels are one of it when it's made smaller: those whose middles are in that.
//
//////////////////////////////////////////////////////////////////////////
static void GetBoxPart(int32 iAt, int32 iFrom, int32 iTo, int32* piFirst, int32* piEnd)
{
	float64	fScale;
	float64	fMiddle;
	float64	fHalf;

	fScale = (float64)iFrom / iTo;
	fHalf = .5 * fScale;
	fMiddle = (iAt + .5) * fScale;
	*piFirst = Greater(0, (int32)(fMiddle - fHalf + .5));
	*piEnd = Lesser(iFrom, (int32)(fMiddle + fHalf + .5));
	while ((*piFirst < *piEnd) && ((*piFirst - fMiddle + .5) * (1 / fScale) <= -.5))
	{
		(*piFirst)++;
	}
	while ((*piFirst < *piEnd) && ((*piEnd - 1 - fMiddle + .5) * (1 / fScale) > .5))
	{
		(*piEnd)--;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of a row there's something in, once a turn's been made smaller: iWide by iHigh.
//
//////////////////////////////////////////////////////////////////////////
static int32 NumInRow(CSheet* pcDrawing, int32 iTurn, int32 iWide, int32 iHigh, int32 iRow)
{
	int32	iFull;
	int32	iFirst;
	int32	iEnd;
	int32	iFirstRow;
	int32	iEndRow;
	int32	iInRow;
	int32	iLights;
	int32	iNum;
	int32	i;
	int32	x;
	int32	y;

	iFull = pcDrawing->GetWidth() / DRAWN_TURNS;
	GetBoxPart(iRow, pcDrawing->GetHeight(), iHigh, &iFirstRow, &iEndRow);
	iNum = 0;
	for (i = 0; i < iWide; i++)
	{
		GetBoxPart(i, iFull, iWide, &iFirst, &iEnd);
		iLights = 0;
		for (y = iFirstRow; y < iEndRow; y++)
		{
			iInRow = 0;
			for (x = iFirst; x < iEnd; x++)
			{
				iInRow += IsDrawn(pcDrawing, iTurn * iFull + x, y) ? 255 : 0;
			}
			iLights += GetBoxLight(iInRow, iEnd - iFirst);
		}
		iNum += (GetBoxLight(iLights, iEndRow - iFirstRow) >= BELOW_LIGHT) ? 1 : 0;
	}
	return iNum;
}


//////////////////////////////////////////////////////////////////////////
//
// How much TreeBuilder's drawings are shrunk by, and how far up a bush goes so that its leaves don't hang below its foot.
//
//////////////////////////////////////////////////////////////////////////
bool CLayerSheets::Fit(void)
{
	CSheet	cLush;
	SPoint	sFrom;
	SPoint	sTo;
	float64	fHigh;
	float64	fFar;
	int32	iTop;
	int32	iBelow;
	int32	iWide;
	int32	iHigh;
	int32	iFoot;
	int32	iTurn;
	int32	y;

	if (!LoadDrawing(&cLush, 0, WHOLE_TREE))
	{
		return false;
	}
	iTop = cLush.GetHeight();
	fFar = 0;
	for (iTurn = 0; iTurn < DRAWN_TURNS; iTurn++)
	{
		if (!FindDrawn(&cLush, iTurn, &sFrom, &sTo))
		{
			printf("%s: there's nothing in one of its turns\n", mpsTree->szName.Text());
			cLush.Kill();
			return false;
		}
		iTop = Lesser(iTop, sFrom.y);
		fFar = PyGreater(fFar, PyGreater(TREE_FOOT_X - sFrom.x / (float64)DRAWN_SCALE, sTo.x / (float64)DRAWN_SCALE - TREE_FOOT_X));
	}
	fHigh = TREE_FOOT_Y - iTop / (float64)DRAWN_SCALE;
	msCut.fFactor = PyLesser(mpsTree->iHigh / fHigh, (msCut.sSize.iWide / 2.0 - 2) / fFar);
	if (mpsTree->psTree->bBush)
	{
		iWide = PyRound(TREE_TURN_WIDE * msCut.fFactor);
		iHigh = PyRound(TREE_TURN_HIGH * msCut.fFactor);
		iFoot = PyRound(TREE_FOOT_Y * msCut.fFactor);
		iBelow = 0;
		for (iTurn = 0; iTurn < DRAWN_TURNS; iTurn++)
		{
			for (y = iFoot + iBelow; y < iHigh; y++)
			{
				iBelow = (NumInRow(&cLush, iTurn, iWide, iHigh, y) >= BELOW_LEAST) ? y - iFoot : iBelow;
			}
		}
		msCut.iUp = iBelow + mpsTree->psTree->iStem;
		msCut.fFactor = PyLesser((mpsTree->iHigh - msCut.iUp * .6) / fHigh, msCut.fFactor);
	}
	cLush.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The places in small groups that touch nothing else: a leaf or two whose twig's too thin to show, which would hang in the air.
//
//////////////////////////////////////////////////////////////////////////
static CPoints FindLoose(const CPlantPixels& cPlant, int32 iMost)
{
	CPoints	cFound;

	for (const CPointSet& cPiece : Pieces(cPlant.GetPoints()))
	{
		if (cPiece.Num() <= (size)iMost)
		{
			for (const SPoint& s : cPiece)
			{
				cFound.Add(s);
			}
		}
	}
	return cFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the trunk to a place, one way from it.  NULL if it's not near.
//
//////////////////////////////////////////////////////////////////////////
static const SPaint* FindTrunk(const CPixels& cTrunk, int32 x, int32 y, int32 iAcross, int32 iDown)
{
	const SPaint*	psPaint;
	int32			i;

	psPaint = NULL;
	for (i = 1; (i <= MEND_REACH) && (psPaint == NULL); i++)
	{
		psPaint = cTrunk.Get(x + iAcross * i, y + iDown * i);
	}
	return psPaint;
}


//////////////////////////////////////////////////////////////////////////
//
// Fills what branches left in the trunk where they were taken off it: only where there's wood in the whole tree without its leaves.
//
//////////////////////////////////////////////////////////////////////////
static void MendTrunk(CPixels* pcTrunk, const CPlantPixels& cWood, int32 iLowest)
{
	const SPaint*	psLeft;
	const SPaint*	psRight;
	const SPaint*	psOver;
	const SPaint*	psBelow;
	CPixels			cMore;
	int32			iRight;
	int32			iTop;
	int32			iTimes;
	int32			x;
	int32			y;

	for (iTimes = 0; iTimes < 2; iTimes++)
	{
		cMore = CPixels();
		iRight = pcTrunk->GetRight();
		iTop = pcTrunk->GetTop();
		for (x = pcTrunk->GetLeft(); x < iRight; x++)
		{
			for (y = iTop; y < iLowest; y++)
			{
				if (cWood.Has(x, y) && !pcTrunk->Has(x, y))
				{
					psLeft = FindTrunk(*pcTrunk, x, y, -1, 0);
					psRight = FindTrunk(*pcTrunk, x, y, 1, 0);
					psOver = FindTrunk(*pcTrunk, x, y, 0, -1);
					psBelow = FindTrunk(*pcTrunk, x, y, 0, 1);
					if (((psLeft != NULL) && (psRight != NULL)) || ((psOver != NULL) && (psBelow != NULL)))
					{
						cMore.Set(x, y, (psLeft != NULL) ? *psLeft : *psOver);
					}
				}
			}
		}
		pcTrunk->SetAll(cMore);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bush's stem, from under its leaves to the ground, as wide as its dead one is at the foot.
//
//////////////////////////////////////////////////////////////////////////
static void AddStem(const SSizedTree* psTree, CPixels* pcTrunk, const CPlantPixels& cWood, int32 iUp)
{
	const SPlantRamp*	psRamp;
	int32				iMiddle;
	int32				iLevel;
	int32				iLeft;
	int32				iRight;
	int32				iWide;
	int32				iFirst;
	int32				iFlare;
	int32				x;
	int32				y;

	psRamp = psTree->psTree->sLook.psWood;
	iMiddle = psTree->psSize->iWide / 2;
	iLevel = psTree->psSize->iFoot - iUp;
	iLeft = iMiddle + STEM_REACH;
	iRight = iMiddle - STEM_REACH;
	for (x = iMiddle - STEM_REACH + 1; x < iMiddle + STEM_REACH; x++)
	{
		if (cWood.Has(x, iLevel - 2))
		{
			iLeft = Lesser(iLeft, x);
			iRight = Greater(iRight, x);
		}
	}
	iWide = 3;
	if ((psTree->psTree->iStem != 0) && (iLeft <= iRight))
	{
		iWide = Greater(3, Lesser(7, iRight - iLeft + 1));
	}
	iFirst = iMiddle - iWide / 2;
	for (y = iLevel - STEM_ROWS; y < psTree->psSize->iFoot; y++)
	{
		iFlare = (y >= psTree->psSize->iFoot - 2) ? 1 : 0;
		for (x = iFirst - iFlare; x < iFirst + iWide + iFlare; x++)
		{
			pcTrunk->Set(x, y, GetRampPaint(psRamp, Greater(1, Lesser(psRamp->iNum - 1, 1 + (iFirst + iWide - 1 + iFlare - x) * 3 / (iWide + 2 * iFlare)))));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From a thread of its own.
//
//////////////////////////////////////////////////////////////////////////
bool CLayerSheets::MakeStage(int32 iStage)
{
	const SPlantLook*	psLook;
	SLayerStage*		psStage;
	CPlantPixels		acWhole[DRAWN_TURNS];
	CPlantPixels		cWood;
	SPlantShades		sShades;
	CSheet				cSheet;
	int32				iTurn;
	int32				iLayer;

	psLook = &mpsTree->psTree->sLook;
	psStage = &masStages[iStage];
	if (!LoadDrawing(&cSheet, iStage, WHOLE_TREE))
	{
		return false;
	}
	for (iTurn = 0; iTurn < DRAWN_TURNS; iTurn++)
	{
		acWhole[iTurn] = ShrinkPlant(psLook, mpsTree->psTree->fTwigs, iStage, &cSheet, iTurn, msCut);
	}
	cSheet.Kill();
	sShades = GetPlantShades(acWhole);
	for (iLayer = 0; iLayer < NumLayers(); iLayer++)
	{
		if (!LoadDrawing(&cSheet, iStage, iLayer))
		{
			return false;
		}
		for (iTurn = 0; iTurn < DRAWN_TURNS; iTurn++)
		{
			psStage->acLayers[iTurn].Add(ColourPlant(psLook, iStage, ShrinkPlant(psLook, mpsTree->psTree->fTwigs, iStage, &cSheet, iTurn, msCut), sShades, false));
		}
		cSheet.Kill();
	}

	if (!LoadDrawing(&cSheet, PLANT_DEAD, WHOLE_TREE))
	{
		return false;
	}
	for (iTurn = 0; iTurn < DRAWN_TURNS; iTurn++)
	{
		for (const SPoint& s : FindLoose(acWhole[iTurn], mpsTree->psTree->iLoose))
		{
			acWhole[iTurn].Remove(s);
			for (CPixels& cLayer : psStage->acLayers[iTurn])
			{
				cLayer.Remove(s);
			}
		}
		cWood = ShrinkPlant(psLook, mpsTree->psTree->fTwigs, PLANT_DEAD, &cSheet, iTurn, msCut);
		if (!psStage->acLayers[iTurn][0].IsEmpty())
		{
			MendTrunk(&psStage->acLayers[iTurn][0], cWood, mpsTree->psSize->iFoot - MEND_ABOVE);
		}
		if (mpsTree->psTree->bBush)
		{
			AddStem(mpsTree, &psStage->acLayers[iTurn][0], cWood, msCut.iUp);
		}
		psStage->acWhole[iTurn] = ColourPlant(psLook, iStage, acWhole[iTurn], sShades, false);
	}
	cSheet.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How far each layer's colour is from the whole tree's at each of its pixels, a row of layers for each, and -1 where a layer has nothing.
//
//////////////////////////////////////////////////////////////////////////
static CListOf<int32> CompareLayers(const CListOf<CPixels>& cLayers, const CPixels& cWhole)
{
	const SPaint*	psPaint;
	CListOf<int32>	cApart;

	cApart.Reserve(cWhole.Num() * cLayers.Num());
	for (const CPixels::SPixel& s : cWhole)
	{
		for (const CPixels& cLayer : cLayers)
		{
			psPaint = cLayer.Get(s.x, s.y);
			cApart.Add((psPaint == NULL) ? -1 : Off(*psPaint, s.t));
		}
	}
	return cApart;
}


//////////////////////////////////////////////////////////////////////////
//
// How far the layers in an order are from the whole tree's own drawing.
//
//////////////////////////////////////////////////////////////////////////
static int64 GetDisagreement(const CListOf<int32>& cApart, size uiLayers, const CListOf<int32>& cOrder)
{
	const int32*	piApart;
	int64			iSum;
	size			ui;
	size			uiPlace;

	iSum = 0;
	for (ui = 0; ui < cApart.Num(); ui += uiLayers)
	{
		piApart = &cApart[ui];
		for (uiPlace = cOrder.Num(); uiPlace > 0; uiPlace--)
		{
			if (piApart[cOrder[uiPlace - 1]] >= 0)
			{
				iSum += piApart[cOrder[uiPlace - 1]];
				break;
			}
		}
	}
	return iSum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CListOf<int32> PutAt(const CListOf<int32>& cOrder, int32 iLayer, size uiPlace)
{
	CListOf<int32>	cTried;

	for (int32 iOther : cOrder)
	{
		if (cTried.Num() == uiPlace)
		{
			cTried.Add(iLayer);
		}
		if (iOther != iLayer)
		{
			cTried.Add(iOther);
		}
	}
	if (cTried.Num() < cOrder.Num())
	{
		cTried.Add(iLayer);
	}
	return cTried;
}


//////////////////////////////////////////////////////////////////////////
//
// Moves any layer that the whole tree's own drawing shows to be in the wrong place.
//
//////////////////////////////////////////////////////////////////////////
static CListOf<int32> ImproveOrder(const CListOf<int32>& cNearest, const CListOf<CPixels>& cLayers, const CPixels& cWhole)
{
	CListOf<int32>	cApart;
	CListOf<int32>	cOrder;
	CListOf<int32>	cTried;
	int64			iLeast;
	int64			iWrong;
	bool			bBetter;
	size			ui;

	cApart = CompareLayers(cLayers, cWhole);
	cOrder = cNearest;
	iLeast = GetDisagreement(cApart, cLayers.Num(), cOrder);
	do
	{
		bBetter = false;
		for (int32 iLayer : CListOf<int32>(cOrder))
		{
			for (ui = 0; ui < cOrder.Num(); ui++)
			{
				cTried = PutAt(cOrder, iLayer, ui);
				iWrong = GetDisagreement(cApart, cLayers.Num(), cTried);
				if (iWrong < iLeast)
				{
					iLeast = iWrong;
					cOrder = cTried;
					bBetter = true;
				}
			}
		}
	}
	while (bBetter);
	return cOrder;
}


//////////////////////////////////////////////////////////////////////////
//
// The layers by how near they are, and then as the lush tree's drawing has them.  Those that were moved share the depths of those they passed, so that depths go
// up with the order.
//
//////////////////////////////////////////////////////////////////////////
void CLayerSheets::SetOrder(int32 iTurn)
{
	struct SGroup {float64 fNear; int32 iNum;};
	CListOf<float64>	cNear;
	CListOf<int32>		cOrder;
	CListOf<SGroup>		cGroups;
	SGroup				sLast;
	SGroup*				psGroup;
	int32				i;
	size				ui;

	for (i = 0; i < NumLayers(); i++)
	{
		cNear.Add(0);
	}
	for (ui = 0; ui < masDrawn.NumElements(); ui++)
	{
		if (masDrawn.Get(ui)->iTurn == iTurn)
		{
			cOrder.Add(masDrawn.Get(ui)->iLayer);
			cNear[masDrawn.Get(ui)->iLayer] = masDrawn.Get(ui)->fDepth * msCut.fFactor;
		}
	}
	cOrder.Sort([&cNear](int32 i1, int32 i2) { return cNear[i1] < cNear[i2]; });
	cOrder = ImproveOrder(cOrder, masStages[0].acLayers[iTurn], masStages[0].acWhole[iTurn]);

	for (int32 iLayer : cOrder)
	{
		cGroups.Add({cNear[iLayer], 1});
		while ((cGroups.Num() > 1) && (cGroups[cGroups.Num() - 2].fNear >= cGroups.Tail().fNear))
		{
			sLast = cGroups.Tail();
			cGroups.RemoveTail();
			psGroup = &cGroups.Tail();
			psGroup->fNear = (psGroup->fNear * psGroup->iNum + sLast.fNear * sLast.iNum) / (psGroup->iNum + sLast.iNum);
			psGroup->iNum += sLast.iNum;
		}
	}
	ui = 0;
	for (const SGroup& sGroup : cGroups)
	{
		for (i = 0; i < sGroup.iNum; i++)
		{
			cNear[cOrder[ui]] = sGroup.fNear;
			ui++;
		}
	}
	masOrders[iTurn].cOrder = cOrder;
	for (ui = 0; ui < cNear.Num(); ui++)
	{
		masOrders[iTurn].cDepths.Add(PyRound(cNear[ui] - cNear[SWAY_TRUNK]));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Gives what's in front, with nothing moved, the whole tree's colours.  Branches grow through each other, so the dark inside of a layer in front can be over the
// lit leaves of one behind it.  The trunk keeps its own, as leaves would be left on it when they move, and nothing takes a colour from it.
//
//////////////////////////////////////////////////////////////////////////
static void MatchColours(CListOf<CPixels>* pcLayers, const CListOf<int32>& cOrder, const CPixels& cWhole)
{
	const SPaint*	psTrunk;
	SPaint*			psFront;
	int32			iFront;
	size			ui;

	for (const CPixels::SPixel& s : cWhole)
	{
		psFront = NULL;
		iFront = SWAY_TRUNK;
		for (ui = cOrder.Num(); (ui > 0) && (psFront == NULL); ui--)
		{
			iFront = cOrder[ui - 1];
			psFront = (*pcLayers)[iFront].Get(s.x, s.y);
		}
		psTrunk = (*pcLayers)[SWAY_TRUNK].Get(s.x, s.y);
		if ((psFront != NULL) && (iFront != SWAY_TRUNK) && ((psTrunk == NULL) || !IsSame(*psTrunk, s.t)))
		{
			*psFront = s.t;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool HasBoxRoom(const CListOf<SLayerBox>& cPlaced, const SLayerBox& sBox, int32 x, int32 y)
{
	for (const SLayerBox& s : cPlaced)
	{
		if ((x < s.sSheet.x + s.Wide() + LAYER_GAP) && (s.sSheet.x < x + sBox.Wide() + LAYER_GAP) && (y < s.sSheet.y + s.High() + LAYER_GAP) && (s.sSheet.y < y + sBox.High() + LAYER_GAP))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As high up and then as far left as it fits, beside or under some that are there already.
//
//////////////////////////////////////////////////////////////////////////
static bool PlaceBox(const CListOf<SLayerBox>& cPlaced, SLayerBox* psBox, int32 iSheetWide)
{
	CListOf<int32>	cAcross;
	CListOf<int32>	cDown;
	bool			bPlaced;

	cAcross.Add(0);
	cDown.Add(0);
	for (const SLayerBox& s : cPlaced)
	{
		cAcross.Add(s.sSheet.x + s.Wide() + LAYER_GAP);
		cDown.Add(s.sSheet.y + s.High() + LAYER_GAP);
	}
	bPlaced = false;
	for (int32 y : cDown)
	{
		for (int32 x : cAcross)
		{
			if ((x + psBox->Wide() <= iSheetWide) && (y + psBox->High() <= SWAY_SHEET) && (!bPlaced || (y < psBox->sSheet.y) || ((y == psBox->sSheet.y) && (x < psBox->sSheet.x))) &&
				HasBoxRoom(cPlaced, *psBox, x, y))
			{
				psBox->sSheet = {x, y};
				bPlaced = true;
			}
		}
	}
	return bPlaced;
}


//////////////////////////////////////////////////////////////////////////
//
// Rounded as it's written, as a float32's own nearest tenth may be another.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetTenths(float64 f)
{
	return (float32)(rint(f * 10.0) / 10.0);
}


//////////////////////////////////////////////////////////////////////////
//
// The tallest are placed first.  A layer has the same box in every stage, for what holds it in all of them.  False if there's no room.
//
//////////////////////////////////////////////////////////////////////////
bool CLayerSheets::PlaceTurn(int32 iTurn)
{
	CListOf<SLayerBox>	cBoxes;
	CListOf<SLayerBox>	cPlaced;
	SLayerBox			sBox;
	SSwayPlace			sPlace;
	SDrawnLayer*		psDrawn;
	float64				afPlaces[6];
	int32				iStage;
	int32				i;
	size				ui;

	for (i = 0; i < NumLayers(); i++)
	{
		sBox = {i, {0x7fffffff, 0x7fffffff}, {0, 0}, {0, 0}};
		for (iStage = 0; iStage < PLANT_STAGES; iStage++)
		{
			for (const CPixels::SPixel& s : masStages[iStage].acLayers[iTurn][i])
			{
				sBox.sFrom = {Lesser(sBox.sFrom.x, s.x), Lesser(sBox.sFrom.y, s.y)};
				sBox.sTo = {Greater(sBox.sTo.x, s.x + 1), Greater(sBox.sTo.y, s.y + 1)};
			}
		}
		if (sBox.sTo.x != 0)
		{
			cBoxes.Add(sBox);
		}
	}
	cBoxes.Sort([](const SLayerBox& s1, const SLayerBox& s2) { return s1.High() > s2.High(); });
	for (SLayerBox& s : cBoxes)
	{
		if (!PlaceBox(cPlaced, &s, miSheetWide))
		{
			return false;
		}
		cPlaced.Add(s);
	}

	for (int32 iLayer : masOrders[iTurn].cOrder)
	{
		for (const SLayerBox& s : cPlaced)
		{
			if (s.iLayer != iLayer)
			{
				continue;
			}
			psDrawn = NULL;
			for (ui = 0; ui < masDrawn.NumElements(); ui++)
			{
				psDrawn = ((masDrawn.Get(ui)->iTurn == iTurn) && (masDrawn.Get(ui)->iLayer == iLayer)) ? masDrawn.Get(ui) : psDrawn;
			}
			for (i = 0; i < 6; i += 3)
			{
				afPlaces[i] = (psDrawn->afPlaces[i] - TREE_FOOT_X) * msCut.fFactor + msCut.sSize.iWide / 2;
				afPlaces[i + 1] = (psDrawn->afPlaces[i + 1] - TREE_FOOT_Y) * msCut.fFactor + (msCut.sSize.iFoot - msCut.iUp);
				afPlaces[i + 2] = psDrawn->afPlaces[i + 2] * msCut.fFactor + 0.0;		//So that it's never -0.
			}
			sPlace.iTurn = iTurn;
			sPlace.iLayer = iLayer;
			sPlace.iDepth = masOrders[iTurn].cDepths[iLayer];
			sPlace.sJoint.Init(GetTenths(afPlaces[0]), GetTenths(afPlaces[1]));
			sPlace.fJointNear = GetTenths(afPlaces[2]);
			sPlace.sMiddle.Init(GetTenths(afPlaces[3]), GetTenths(afPlaces[4]));
			sPlace.fMiddleNear = GetTenths(afPlaces[5]);
			sPlace.iWeight = PyRound(psDrawn->fWeight);
			sPlace.sSheet.Init(s.sSheet.x, s.sSheet.y);
			sPlace.sSize.Init(s.Wide(), s.High());
			sPlace.sPlace.Init(s.sFrom.x, s.sFrom.y);
			sPlace.sCorner.Init(0, 0);
			mcPlaces.Add(&sPlace);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Its layers go with the plants' pictures, and the tree put together in the work folder's "whole", to be looked at first.
//
//////////////////////////////////////////////////////////////////////////
bool CLayerSheets::Save(int32 iStage)
{
	SSwayPlace*	psPlace;
	CSheet		cSheet;
	CSheet		cWhole;
	CChars		szProp;
	CChars		szFile;
	bool		bResult;
	int32		iTurn;
	int32		i;

	cSheet.Init(miSheetWide * SWAY_TURNS, SWAY_SHEET);
	cSheet.Fill(COLOUR_CLEAR);
	for (iTurn = 0; iTurn < SWAY_TURNS; iTurn++)
	{
		for (i = 0; i < mcPlaces.NumLayers(iTurn); i++)
		{
			psPlace = mcPlaces.Get(iTurn, i);
			for (const CPixels::SPixel& s : masStages[iStage].acLayers[iTurn][psPlace->iLayer])
			{
				cSheet.SetPaint(iTurn * miSheetWide + psPlace->sSheet.x + s.x - psPlace->sPlace.x, psPlace->sSheet.y + s.y - psPlace->sPlace.y, s.t);
			}
		}
	}
	cWhole.Init(msCut.sSize.iWide * SWAY_TURNS, msCut.sSize.iHigh);
	PutLayersTogether(&cWhole, &cSheet, &mcPlaces);

	GetPlantPropName(&szProp, mpsTree->szName.Text(), iStage);
	szFile.Init(PLANT_LAYERS_FOLDER);
	szFile.Append(&szProp)->Append(".png");
	bResult = cSheet.SaveChanged(szFile.Text());
	szFile.Kill();
	szFile.Init(mszWork);
	szFile.Append("/whole/")->Append(&szProp)->Append(".png");
	bResult = cWhole.SaveChanged(szFile.Text()) && bResult;
	szFile.Kill();
	szProp.Kill();
	cWhole.Kill();
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// In the view that's worst: how many of the whole tree's pixels the layers put together leave clear and how many they have that it hasn't, in percent of its own,
// and how far their colours are from its.
//
//////////////////////////////////////////////////////////////////////////
void CLayerSheets::SayHowNear(void) const
{
	const CPixels*	pcWhole;
	CPixels			cSeen;
	float64			fMissing;
	float64			fMore;
	float64			fOff;
	int32			iMissing;
	int32			iMore;
	int64			iOff;
	int32			iStage;
	int32			iTurn;

	fMissing = 0;
	fMore = 0;
	fOff = 0;
	for (iStage = 0; iStage < PLANT_STAGES; iStage++)
	{
		for (iTurn = 0; iTurn < DRAWN_TURNS; iTurn++)
		{
			pcWhole = &masStages[iStage].acWhole[iTurn];
			cSeen = CPixels();
			for (int32 iLayer : masOrders[iTurn].cOrder)
			{
				cSeen.SetAll(masStages[iStage].acLayers[iTurn][iLayer]);
			}
			iMissing = (int32)pcWhole->Num();
			iMore = (int32)cSeen.Num();
			iOff = 0;
			for (const CPixels::SPixel& s : *pcWhole)
			{
				if (cSeen.Has(s.x, s.y))
				{
					iMissing--;
					iMore--;
					iOff += Off(*cSeen.Get(s.x, s.y), s.t);
				}
			}
			fMissing = PyGreater(fMissing, 100.0 * iMissing / Greater(1, (int32)pcWhole->Num()));
			fMore = PyGreater(fMore, 100.0 * iMore / Greater(1, (int32)pcWhole->Num()));
			fOff = PyGreater(fOff, (float64)iOff / Greater(1, (int32)pcWhole->Num()));
		}
	}
	printf("%s: at most %.1f%% of a view missing and %.1f%% too many, and colours %.0f of 765 off\n", mpsTree->szName.Text(), fMissing, fMore, fOff);
}


//////////////////////////////////////////////////////////////////////////
//
// As narrow as they fit on, and as wide as the text will say it is.  It says so if they don't.
//
//////////////////////////////////////////////////////////////////////////
bool CLayerSheets::PlaceTurns(void)
{
	int32	iTurn;

	iTurn = 0;
	for (miSheetWide = SWAY_SHEET; miSheetWide <= SWAY_SHEET_WIDEST; miSheetWide += SWAY_SHEET)
	{
		mcPlaces.Kill();
		mcPlaces.Init();
		for (iTurn = 0; (iTurn < DRAWN_TURNS) && PlaceTurn(iTurn); iTurn++)
		{
		}
		if (iTurn == DRAWN_TURNS)
		{
			return true;
		}
	}
	printf("%s: turn %d's layers don't fit on %d by %d\n", mpsTree->szName.Text(), (int)iTurn + 1, SWAY_SHEET_WIDEST, SWAY_SHEET);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// "<tree>.txt" says where the layers are on every stage's sheet.
//
//////////////////////////////////////////////////////////////////////////
bool CLayerSheets::Make(void)
{
	SStageJob	asJobs[PLANT_STAGES];
	CChars		szFile;
	CChars		szText;
	bool		bResult;
	int32		iTurn;
	int32		i;

	if (!ReadDrawn() || !Fit())
	{
		return false;
	}
	for (i = 0; i < PLANT_STAGES; i++)
	{
		asJobs[i] = {this, i, false};
	}
	RunPictureJobs(MakeStageJob, asJobs, sizeof(SStageJob), PLANT_STAGES);
	bResult = true;
	for (i = 0; i < PLANT_STAGES; i++)
	{
		bResult = bResult && asJobs[i].bDone;
	}
	for (iTurn = 0; bResult && (iTurn < DRAWN_TURNS); iTurn++)
	{
		SetOrder(iTurn);
		for (i = 0; i < PLANT_STAGES; i++)
		{
			MatchColours(&masStages[i].acLayers[iTurn], masOrders[iTurn].cOrder, masStages[i].acWhole[iTurn]);
		}
	}
	bResult = bResult && PlaceTurns();
	for (i = 0; bResult && (i < PLANT_STAGES); i++)
	{
		bResult = Save(i);
	}
	if (!bResult)
	{
		return false;
	}

	SayHowNear();
	szFile.Init(PLANT_LAYERS_FOLDER);
	szFile.Append(mpsTree->szName.Text())->Append(".txt");
	szText.Init();
	mcPlaces.Write(&szText);
	bResult = WriteChanged(szFile.Text(), &szText);
	szText.Kill();
	szFile.Kill();
	return bResult;
}

