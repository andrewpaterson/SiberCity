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
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/PropBlades.h"
#include "CarWrecks.h"
#include "PixelWork.h"
#include "PlantPictures.h"
#include "PropSheets.h"
#include "TurfPaints.h"


#define SHEET_SIDE			4		//Clear pixels round a picture, for what's painted to be a little bigger than its guide.
#define SHEET_TOP			8
#define SHEET_BOTTOM		2
#define SHEET_MOST			256
#define FILE_NAME_ENDING	13		//" 01234567.png"
#define SIDE_FAR			40		//As far as this from another, in all of its red, green and blue, a pixel is different: a model's grain isn't.
#define SIDE_SHARE			.04		//And with more of it different than this it's another side of the thing.


//One game cell of a prop, from its lowest and least fine cell.
struct SPartCells
{
	uint16	auiKinds[MODEL_HIGHEST][MODEL_CELLS][MODEL_CELLS];
};


//The least fine cells of a part, and one past its most.
struct SPartBox
{
	int32	x0;
	int32	y0;
	int32	z0;
	int32	x1;
	int32	y1;
	int32	z1;
};


//What hangs on a wall, that's only seen from two of its sides.  Neon does too.
static const char* const	gaszHung[] =
{
	"posters", "posters torn", "graffiti one", "graffiti two", "awning round", "awning lit", "awning slats", "wall riser", "wall louvres", "wall machine", "wall lamp", "wall cradle",
	"wall ledge", "wall cornice", "wall buttress", "buttress foot", "wide pipe", "wide pipe foot", "warm pipe", "pipe run", "shop recess", "dead bowl", "dead words", "dead arrow",
	"dead blade words", "dead blade bars", "drop ladder", "fire escape", "fire escape top", "fire escape foot", "balcony", "balcony plants", "balcony washing", "balcony cooler", "scrap balcony", "scrap balcony washing", "wall ladder", "meter tangle", "awning tin", "awning rags", "herb tins", "slum bar sign",
	"pawn sign", "medic sign", "window cage", "law star",
	"wall ledge inside", "wall ledge outside", "wall cornice inside", "wall cornice outside", "pipe run outside", "pipe run end", "wall duct outside",
	"wall duct end",
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsHung(const CChars* pszName)
{
	size	ui;

	for (ui = 0; ui < sizeof(gaszHung) / sizeof(char*); ui++)
	{
		if (pszName->Equals(gaszHung[ui]))
		{
			return true;
		}
	}
	return pszName->StartsWith("neon ") && !pszName->Equals("neon sculpture");
}


//////////////////////////////////////////////////////////////////////////
//
// Where a fine cell of a game cell goes when it's turned.
//
//////////////////////////////////////////////////////////////////////////
static void TurnCell(int32* px, int32* py, int32 iTurn)
{
	int32	x;
	int32	y;

	x = *px;
	y = *py;
	switch (iTurn)
	{
	case 1:
		*px = MODEL_CELLS - 1 - y;
		*py = x;
		break;

	case 2:
		*px = MODEL_CELLS - 1 - x;
		*py = MODEL_CELLS - 1 - y;
		break;

	case 3:
		*px = y;
		*py = MODEL_CELLS - 1 - x;
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a part's game cell is when the whole prop's turned.
//
//////////////////////////////////////////////////////////////////////////
static void TurnPart(int32* px, int32* py, CModel* pcModel, int32 iPart, int32 iTurn)
{
	int32	x;
	int32	y;

	x = iPart % pcModel->miWide;
	y = iPart / pcModel->miWide;
	*px = x;
	*py = y;
	switch (iTurn)
	{
	case 1:
		*px = pcModel->miDeep - 1 - y;
		*py = x;
		break;

	case 2:
		*px = pcModel->miWide - 1 - x;
		*py = pcModel->miDeep - 1 - y;
		break;

	case 3:
		*px = y;
		*py = pcModel->miWide - 1 - x;
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetPartKind(SDrawnModel* psDrawn, int32 iPart, int32 x, int32 y, int32 z)
{
	return psDrawn->auiKinds[psDrawn->pcModel->GetCellIndex(iPart % psDrawn->pcModel->miWide * MODEL_CELLS + x, iPart / psDrawn->pcModel->miWide * MODEL_CELLS + y, z)];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FindPartBox(SPartBox* psDest, SDrawnModel* psDrawn, int32 iPart)
{
	int32	x;
	int32	y;
	int32	z;

	psDest->x0 = MODEL_CELLS;
	psDest->y0 = MODEL_CELLS;
	psDest->z0 = MODEL_HIGHEST;
	psDest->x1 = 0;
	psDest->y1 = 0;
	psDest->z1 = 0;
	for (z = 0; z < MODEL_HIGHEST; z++)
	{
		for (y = 0; y < MODEL_CELLS; y++)
		{
			for (x = 0; x < MODEL_CELLS; x++)
			{
				if (GetPartKind(psDrawn, iPart, x, y, z) != MODEL_NO_KIND)
				{
					psDest->x0 = Lesser(psDest->x0, x);
					psDest->y0 = Lesser(psDest->y0, y);
					psDest->z0 = Lesser(psDest->z0, z);
					psDest->x1 = Greater(psDest->x1, x + 1);
					psDest->y1 = Greater(psDest->y1, y + 1);
					psDest->z1 = Greater(psDest->z1, z + 1);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The box's least corner when it's turned.
//
//////////////////////////////////////////////////////////////////////////
static void TurnBox(int32* px, int32* py, const SPartBox* psBox, int32 iTurn)
{
	const int32	aiLeft[] = {psBox->x0, MODEL_CELLS - psBox->y1, MODEL_CELLS - psBox->x1, psBox->y0};
	const int32	aiTop[] = {psBox->y0, psBox->x0, MODEL_CELLS - psBox->y1, MODEL_CELLS - psBox->x1};

	*px = aiLeft[iTurn];
	*py = aiTop[iTurn];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TurnPartCells(SPartCells* psDest, SDrawnModel* psDrawn, int32 iPart, const SPartBox* psBox, int32 iTurn)
{
	int32	iLeft;
	int32	iTop;
	int32	xTurned;
	int32	yTurned;
	int32	x;
	int32	y;
	int32	z;

	memset(psDest, 0, sizeof(SPartCells));
	TurnBox(&iLeft, &iTop, psBox, iTurn);
	for (z = 0; z < MODEL_HIGHEST; z++)
	{
		for (y = psBox->y0; y < psBox->y1; y++)
		{
			for (x = psBox->x0; x < psBox->x1; x++)
			{
				xTurned = x;
				yTurned = y;
				TurnCell(&xTurned, &yTurned, iTurn);
				psDest->auiKinds[z][yTurned - iTop][xTurned - iLeft] = GetPartKind(psDrawn, iPart, x, y, z);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PlanTurn(SSheetTurn* psDest, CModel* pcModel, int32 iPart, const SPartBox* psBox, int32 iTurn)
{
	int32	iAcross;
	int32	iDown;
	int32	iHigh;
	int32	x;
	int32	y;
	int32	xPart;
	int32	yPart;

	iAcross = (iTurn % 2 == 0) ? psBox->x1 - psBox->x0 : psBox->y1 - psBox->y0;
	iDown = (iTurn % 2 == 0) ? psBox->y1 - psBox->y0 : psBox->x1 - psBox->x0;
	iHigh = psBox->z1 - psBox->z0;
	TurnBox(&x, &y, psBox, iTurn);
	TurnPart(&xPart, &yPart, pcModel, iPart, iTurn);
	x += xPart * MODEL_CELLS;
	y += yPart * MODEL_CELLS;
	psDest->iTurn = iTurn;
	psDest->iWidth = (iAcross + iDown) * 5 + 2 * SHEET_SIDE;
	psDest->iHeight = iHigh * 6 + ((iAcross + iDown) * 20 + 7) / 8 + SHEET_TOP + SHEET_BOTTOM;
	psDest->iViewLeft = (x - y) * 5 - iDown * 5 - SHEET_SIDE;
	psDest->iViewTop = (((x + y) * 20) >> 3) - psBox->z0 * 6 - iHigh * 6 - SHEET_TOP;
}


//////////////////////////////////////////////////////////////////////////
//
// The turns in rows of as many as fit, each in as much room as the largest needs.
//
//////////////////////////////////////////////////////////////////////////
static void PlaceTurns(SSheetPlan* psPlan)
{
	int32	iWidest;
	int32	iHighest;
	int32	iAcross;
	int32	i;

	iWidest = 1;
	iHighest = 0;
	for (i = 0; i < psPlan->iTurns; i++)
	{
		iWidest = Greater(iWidest, psPlan->asTurns[i].iWidth);
		iHighest = Greater(iHighest, psPlan->asTurns[i].iHeight);
	}
	iAcross = Greater(Lesser(psPlan->iTurns, SHEET_MOST / iWidest), 1);
	for (i = 0; i < psPlan->iTurns; i++)
	{
		psPlan->asTurns[i].iLeft = i % iAcross * iWidest;
		psPlan->asTurns[i].iTop = i / iAcross * iHighest;
	}
	psPlan->iWidth = (iAcross * iWidest + 3) & ~3;
	psPlan->iHeight = ((psPlan->iTurns + iAcross - 1) / iAcross * iHighest + 3) & ~3;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of a part looks different in two turns that its cells are the same in, from 0 to 1.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetDifference(SDrawnModel* psDrawn, int32 iPart, const SSheetTurn* psOne, const SSheetTurn* psOther)
{
	SViewPixel*	psPixel;
	SViewPixel*	psBeside;
	int32		iAll;
	int32		iDifferent;
	int32		x;
	int32		y;
	bool		bSeen;
	bool		bBeside;

	iAll = 0;
	iDifferent = 0;
	for (y = 0; y < psOne->iHeight; y++)
	{
		for (x = 0; x < psOne->iWidth; x++)
		{
			psPixel = psDrawn->acViews[psOne->iTurn].Get(psOne->iViewLeft + x, psOne->iViewTop + y);
			psBeside = psDrawn->acViews[psOther->iTurn].Get(psOther->iViewLeft + x, psOther->iViewTop + y);
			bSeen = (psPixel != NULL) && psPixel->bSeen && (psPixel->uiPart == iPart);
			bBeside = (psBeside != NULL) && psBeside->bSeen && (psBeside->uiPart == iPart);
			iAll += (bSeen || bBeside) ? 1 : 0;
			iDifferent += ((bSeen != bBeside) || (bSeen && (Off(psPixel->sColour, psBeside->sColour) > SIDE_FAR))) ? 1 : 0;
		}
	}
	return (iAll > 0) ? (float64)iDifferent / iAll : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// By how it's modelled and not how it's painted, so that the city's table is right whichever painting is chosen.
//
//////////////////////////////////////////////////////////////////////////
bool HasSides(SDrawnModel* psDrawn)
{
	SPartCells	asTurned[MODEL_TURNS];
	SSheetTurn	asTurns[MODEL_TURNS];
	SPartBox	sBox;
	int32		iPart;
	int32		iTurn;
	int32		i;

	if (IsHung(&psDrawn->pcModel->mszName))
	{
		return false;
	}
	for (iPart = 0; iPart < psDrawn->pcModel->NumParts(); iPart++)
	{
		FindPartBox(&sBox, psDrawn, iPart);
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			TurnPartCells(&asTurned[iTurn], psDrawn, iPart, &sBox, iTurn);
			PlanTurn(&asTurns[iTurn], psDrawn->pcModel, iPart, &sBox, iTurn);
			for (i = 0; i < iTurn; i++)
			{
				if ((memcmp(&asTurned[i], &asTurned[iTurn], sizeof(SPartCells)) == 0) && (GetDifference(psDrawn, iPart, &asTurns[iTurn], &asTurns[i]) > SIDE_SHARE))
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PlanPropSheet(SSheetPlan* psDest, SDrawnModel* psDrawn, int32 iPart)
{
	SPartCells	asTurned[MODEL_TURNS];		//Of those that are on the sheet.
	SPartBox	sBox;
	bool		bHung;
	bool		bSame;
	int32		iTurn;
	int32		i;

	FindPartBox(&sBox, psDrawn, iPart);
	bHung = IsHung(&psDrawn->pcModel->mszName);
	psDest->iTurns = 0;
	for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
	{
		if ((bHung && ((iTurn == 1) || (iTurn == 2))) || (psDrawn->pcModel->mszName.StartsWith("neon upright ") && (iTurn != 0)))		//Uprights go up the only corner that's seen.
		{
			continue;
		}
		TurnPartCells(&asTurned[psDest->iTurns], psDrawn, iPart, &sBox, iTurn);
		bSame = false;
		for (i = 0; (i < psDest->iTurns) && !psDrawn->bSided; i++)
		{
			bSame = bSame || (memcmp(&asTurned[i], &asTurned[psDest->iTurns], sizeof(SPartCells)) == 0);
		}
		if (!bSame)
		{
			PlanTurn(&psDest->asTurns[psDest->iTurns], psDrawn->pcModel, iPart, &sBox, iTurn);
			psDest->iTurns++;
		}
	}
	PlaceTurns(psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The file that a part's sheet goes in: MakeCity's guide of it has the hash of its fine cells in its name. Of two, the last.
//
//////////////////////////////////////////////////////////////////////////
static bool FindSheetName(CChars* pszDest, CArrayChars* paszFiles, const char* szPart)
{
	size	uiLength;
	size	ui;

	uiLength = strlen(szPart);
	for (ui = paszFiles->NumElements(); ui > 0; ui--)
	{
		if ((paszFiles->Get(ui - 1)->Length() == uiLength + FILE_NAME_ENDING) && paszFiles->Get(ui - 1)->StartsWith(szPart))
		{
			pszDest->Init(paszFiles->GetText(ui - 1));
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds how many of its pixels are outside its picture to piOutside.
//
//////////////////////////////////////////////////////////////////////////
static void DrawPart(CSheet* pcSheet, SSheetPlan* psPlan, SDrawnModel* psDrawn, int32 iPart, int32* piOutside)
{
	CModelView*	pcView;
	SViewPixel*	psPixel;
	SSheetTurn*	psTurn;
	int32		xTurn;
	int32		yTurn;
	int32		x;
	int32		y;
	int32		i;

	for (i = 0; i < psPlan->iTurns; i++)
	{
		psTurn = &psPlan->asTurns[i];
		pcView = &psDrawn->acViews[psTurn->iTurn];
		for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
		{
			for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
			{
				psPixel = pcView->Get(x, y);
				if (!psPixel->bSeen || (psPixel->uiPart != iPart) || psPixel->bTurned)		//What turns is drawn over it, from Pictures/Turning.
				{
					continue;
				}
				xTurn = x - psTurn->iViewLeft;
				yTurn = y - psTurn->iViewTop;
				if ((xTurn >= 0) && (xTurn < psTurn->iWidth) && (yTurn >= 0) && (yTurn < psTurn->iHeight))
				{
					pcSheet->SetPaint(psTurn->iLeft + xTurn, psTurn->iTop + yTurn, psPixel->sColour);
				}
				else
				{
					(*piOutside)++;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the guide of it, if there's one, is the size that's planned: the city wouldn't take it otherwise.
//
//////////////////////////////////////////////////////////////////////////
static bool IsGuideSized(const char* szFile, SSheetPlan* psPlan)
{
	CFileUtil	cFileUtil;
	CChars		szGuide;
	CSheet		cGuide;
	bool		bResult;

	szGuide.Init(PICTURES_FOLDER "PropGuides/");
	szGuide.Append(szFile);
	bResult = true;
	if (cFileUtil.Exists(szGuide.Text()))
	{
		bResult = cGuide.LoadWhole(szGuide.Text()) && (cGuide.GetWidth() == psPlan->iWidth) && (cGuide.GetHeight() == psPlan->iHeight);
		cGuide.Kill();
		if (!bResult)
		{
			printf("%s: isn't %d by %d, as it should be\n", szGuide.Text(), (int)psPlan->iWidth, (int)psPlan->iHeight);
		}
	}
	szGuide.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool FinishPart(SDrawnModel* psDrawn, int32 iPart, CSheet* pcBlades, CArrayChars* paszGuides, CArrayChars* paszFinished)
{
	SSheetPlan	sPlan;
	CSheet		cSheet;
	CChars		szPart;
	CChars		szFile;
	CChars		szPath;
	int32		iOutside;
	bool		bResult;

	psDrawn->pcModel->GetPartName(&szPart, iPart);
	if (!FindSheetName(&szFile, paszGuides, szPart.Text()) && !FindSheetName(&szFile, paszFinished, szPart.Text()))
	{
		printf("no guide of %s\n", szPart.Text());
		szPart.Kill();
		return true;
	}
	PlanPropSheet(&sPlan, psDrawn, iPart);
	cSheet.Init(sPlan.iWidth, sPlan.iHeight);
	iOutside = 0;
	DrawPart(&cSheet, &sPlan, psDrawn, iPart, &iOutside);
	if (iOutside > 0)
	{
		printf("%s: %d pixels outside its pictures\n", szPart.Text(), (int)iOutside);
	}
	szPath.Init(PICTURES_FOLDER "Props/");
	szPath.Append(&szFile);
	bResult = IsGuideSized(szFile.Text(), &sPlan) && cSheet.SaveChanged(szPath.Text());
	szPath.Kill();
	if (pcBlades->GetWidth() != 0)
	{
		szPath.Init(PICTURES_FOLDER PROP_BLADES_FOLDER "/");
		szPath.Append(&szFile);
		bResult = pcBlades->SaveChanged(szPath.Text()) && bResult;
		szPath.Kill();
	}
	cSheet.Kill();
	szFile.Kill();
	szPart.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PaintProp(SDrawnModel* psDrawn, CPropPaintings* pcPaintings, CSheet* pcBlades)
{
	int32	i;

	if (LayPlant(psDrawn) || LayWreck(psDrawn))
	{
		return;
	}
	LayPropTurf(psDrawn, pcBlades);
	for (i = 0; i < MODEL_TURNS; i++)
	{
		PaintView(&psDrawn->acViews[i], psDrawn->pcModel->mszName.Text(), i, pcPaintings);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its views are painted too.
//
//////////////////////////////////////////////////////////////////////////
bool FinishProps(CDrawnModels* pcDrawn, CPropPaintings* pcPaintings)
{
	SDrawnModel*	psDrawn;
	CSheet			cBlades;
	CArrayChars		aszGuides;
	CArrayChars		aszFinished;
	bool			bResult;
	size			ui;
	int32			i;

	FindFileNames(&aszGuides, PICTURES_FOLDER "PropGuides", "png");
	FindFileNames(&aszFinished, PICTURES_FOLDER "Props", "png");
	bResult = true;
	for (ui = 0; ui < pcDrawn->NumDrawn(); ui++)
	{
		psDrawn = pcDrawn->Get(ui);
		cBlades.Init();
		PaintProp(psDrawn, pcPaintings, &cBlades);
		for (i = 0; i < psDrawn->pcModel->NumParts(); i++)
		{
			bResult = FinishPart(psDrawn, i, &cBlades, &aszGuides, &aszFinished) && bResult;
		}
		cBlades.Kill();
	}
	aszFinished.Kill();
	aszGuides.Kill();
	printf("%d props finished\n", (int)pcDrawn->NumDrawn());
	return bResult;
}

