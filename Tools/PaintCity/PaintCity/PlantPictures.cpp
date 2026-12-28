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
#include "PropSheets.h"
#include "PlantPictures.h"


#define FOOT_ROWS		6		//The lowest of a plant's rows, whose middle is where it stands.
#define FARTHEST_PART	90		//Pixels from one of a plant's to the nearest of its model's, whose game cell it's in.
#define ROOT_ROWS		34		//The lowest of a plant's, where its roots are,
#define ROOT_LINE		3		//and how thick the black line under them can be, which they're without: it lifts them off the ground.
#define ROOT_BLACK		15.0
#define DUSK_LIGHT		84.0	//What's lighter than this is only DUSK_SHARE as much lighter: it's never bright day in the city.
#define DUSK_SHARE		.5


//One turn of a plant: where it is in its file, and in its prop's view.
struct SPlantTurn
{
	int32	iTurn;
	int32	iFrom;			//Its first column in the file.
	int32	iWidth;
	int32	iFootX;			//From its first column.
	int32	iFootY;
	int32	iLeft;
	int32	iTop;
	bool	bEmpty;
};


//////////////////////////////////////////////////////////////////////////
//
// Where it stands: the middle of its lowest rows.
//
//////////////////////////////////////////////////////////////////////////
static void FindFoot(SPlantTurn* psTurn, CSheet* pcSheet)
{
	int32	iSum;
	int32	iNum;
	int32	x;
	int32	y;

	iSum = 0;
	iNum = 0;
	psTurn->iFootY = -1;
	for (y = pcSheet->GetHeight() - 1; (y >= 0) && ((psTurn->iFootY < 0) || (y > psTurn->iFootY - FOOT_ROWS)); y--)
	{
		for (x = 0; x < psTurn->iWidth; x++)
		{
			if (!pcSheet->IsClear(psTurn->iFrom + x, y))
			{
				psTurn->iFootY = (psTurn->iFootY < 0) ? y : psTurn->iFootY;
				iSum += x;
				iNum++;
			}
		}
	}
	psTurn->bEmpty = iNum == 0;
	psTurn->iFootX = (iNum > 0) ? iSum / iNum : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the black line from under its roots, where it meets the ground.
//
//////////////////////////////////////////////////////////////////////////
static void ClearUnderRoots(SPlantTurn* psTurn, CSheet* pcSheet)
{
	int32	iTimes;
	int32	x;
	int32	y;

	//From the top, so that only what's over something clear already goes each time.
	for (iTimes = 0; iTimes < ROOT_LINE; iTimes++)
	{
		for (y = Greater(0, psTurn->iFootY - ROOT_ROWS); y <= psTurn->iFootY; y++)
		{
			for (x = psTurn->iFrom; x < psTurn->iFrom + psTurn->iWidth; x++)
			{
				if (!pcSheet->IsClear(x, y) && (GetLuminance(pcSheet->GetPaint(x, y)) < ROOT_BLACK) && ((y == pcSheet->GetHeight() - 1) || pcSheet->IsClear(x, y + 1)))
				{
					pcSheet->Set(x, y, COLOUR_CLEAR);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lowest row of a model's, but for the grass at the foot of a tree.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLowest(CModelView* pcView, bool bTree)
{
	SViewPixel*	psPixel;
	int32		x;
	int32		y;

	for (y = pcView->GetBottom() - 1; y > pcView->GetTop(); y--)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			psPixel = pcView->Get(x, y);
			if (psPixel->bSeen && !(bTree && psPixel->bWeed))
			{
				return y;
			}
		}
	}
	return pcView->GetBottom() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a part's sheet has room for a pixel of a turn.
//
//////////////////////////////////////////////////////////////////////////
static bool HasRoom(SSheetPlan* psPlan, int32 iTurn, int32 x, int32 y)
{
	SSheetTurn*	psTurn;
	int32		i;

	for (i = 0; i < psPlan->iTurns; i++)
	{
		psTurn = &psPlan->asTurns[i];
		if (psTurn->iTurn == iTurn)
		{
			return (x >= psTurn->iViewLeft) && (y >= psTurn->iViewTop) && (x < psTurn->iViewLeft + psTurn->iWidth) && (y < psTurn->iViewTop + psTurn->iHeight);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pixel at x and y can be in the game cell of the model's at xNear and yNear.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPart(uint8* puiPart, CModelView* pcModel, SSheetPlan* asPlans, int32 iTurn, int32 xNear, int32 yNear, int32 x, int32 y)
{
	SViewPixel*	psPixel;

	psPixel = pcModel->Get(xNear, yNear);
	if ((psPixel == NULL) || !psPixel->bSeen || !HasRoom(&asPlans[psPixel->uiPart], iTurn, x, y))
	{
		return false;
	}
	*puiPart = psPixel->uiPart;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell of the nearest of the model's pixels whose sheet has room for it, in squares from the pixel out.  False if none has.
//
//////////////////////////////////////////////////////////////////////////
static bool FindPart(uint8* puiPart, CModelView* pcModel, SSheetPlan* asPlans, int32 iTurn, int32 x, int32 y)
{
	int32	iFar;
	int32	i;

	for (iFar = 0; iFar < FARTHEST_PART; iFar++)
	{
		for (i = -iFar; i <= iFar; i++)
		{
			if (IsPart(puiPart, pcModel, asPlans, iTurn, x + i, y - iFar, x, y) || IsPart(puiPart, pcModel, asPlans, iTurn, x + i, y + iFar, x, y) ||
				IsPart(puiPart, pcModel, asPlans, iTurn, x - iFar, y + i, x, y) || IsPart(puiPart, pcModel, asPlans, iTurn, x + iFar, y + i, x, y))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetDusk(const SPaint& sPaint)
{
	float64	fLight;
	float64	fDim;

	fLight = GetLuminance(sPaint);
	fDim = (fLight > DUSK_LIGHT) ? (DUSK_LIGHT + (fLight - DUSK_LIGHT) * DUSK_SHARE) / fLight : 1;
	return Truncate(sPaint.r * fDim, sPaint.g * fDim, sPaint.b * fDim);
}


//////////////////////////////////////////////////////////////////////////
//
// What was there of the model, but for the grass at the foot of a tree, goes.
//
//////////////////////////////////////////////////////////////////////////
static void StartView(CModelView* pcDest, CModelView* pcModel, SPlantTurn* psTurn, int32 iHeight, bool bTree)
{
	SViewPixel*	psPixel;
	int32		x;
	int32		y;

	pcDest->Init(Lesser(pcModel->GetLeft(), psTurn->iLeft), Lesser(pcModel->GetTop(), psTurn->iTop),
				 Greater(pcModel->GetRight(), psTurn->iLeft + psTurn->iWidth), Greater(pcModel->GetBottom(), psTurn->iTop + iHeight));
	for (y = pcModel->GetTop(); y < pcModel->GetBottom(); y++)
	{
		for (x = pcModel->GetLeft(); x < pcModel->GetRight(); x++)
		{
			psPixel = pcModel->Get(x, y);
			if (psPixel->bSeen && bTree && psPixel->bWeed)
			{
				*pcDest->Get(x, y) = *psPixel;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Gives how many of its pixels there was no room for.
//
//////////////////////////////////////////////////////////////////////////
static int32 LayPixels(CModelView* pcDest, CModelView* pcModel, SSheetPlan* asPlans, CSheet* pcSheet, SPlantTurn* psTurn)
{
	SViewPixel*	psPixel;
	uint8		uiPart;
	int32		iOutside;
	int32		x;
	int32		y;

	iOutside = 0;
	for (y = 0; y < pcSheet->GetHeight(); y++)
	{
		for (x = 0; x < psTurn->iWidth; x++)
		{
			if (pcSheet->IsClear(psTurn->iFrom + x, y))
			{
				continue;
			}
			if (!FindPart(&uiPart, pcModel, asPlans, psTurn->iTurn, psTurn->iLeft + x, psTurn->iTop + y))
			{
				iOutside++;
				continue;
			}
			psPixel = pcDest->Get(psTurn->iLeft + x, psTurn->iTop + y);
			psPixel->bSeen = true;
			psPixel->bWire = false;
			psPixel->bWeed = false;
			psPixel->uiPart = uiPart;
			psPixel->sColour = GetDusk(pcSheet->GetPaint(psTurn->iFrom + x, y));
		}
	}
	return iOutside;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 LayTurn(SDrawnModel* psDrawn, SSheetPlan* asPlans, CSheet* pcSheet, SPlantTurn* psTurn)
{
	CModelView*	pcModel;
	CModelView	cView;
	bool		bTree;
	int32		iOutside;

	pcModel = &psDrawn->acViews[psTurn->iTurn];
	bTree = psDrawn->pcModel->NumParts() > 1;
	psTurn->iLeft = -psTurn->iFootX;
	psTurn->iTop = GetLowest(pcModel, bTree) - psTurn->iFootY;
	StartView(&cView, pcModel, psTurn, pcSheet->GetHeight(), bTree);
	iOutside = LayPixels(&cView, pcModel, asPlans, pcSheet, psTurn);
	cView.Crop();
	pcModel->Kill();
	*pcModel = cView;
	return iOutside;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void LayTurns(SDrawnModel* psDrawn, CSheet* pcSheet)
{
	SSheetPlan	asPlans[PLANT_PARTS];
	SPlantTurn	sTurn;
	int32		iOutside;
	int32		i;

	for (i = 0; i < psDrawn->pcModel->NumParts(); i++)
	{
		PlanPropSheet(&asPlans[i], psDrawn, i);
	}
	iOutside = 0;
	for (i = 0; i < MODEL_TURNS; i++)
	{
		sTurn.iTurn = i;
		sTurn.iWidth = pcSheet->GetWidth() / MODEL_TURNS;
		sTurn.iFrom = i * sTurn.iWidth;
		FindFoot(&sTurn, pcSheet);
		if (!sTurn.bEmpty)
		{
			ClearUnderRoots(&sTurn, pcSheet);
			FindFoot(&sTurn, pcSheet);
			iOutside += LayTurn(psDrawn, asPlans, pcSheet, &sTurn);
		}
	}
	if (iOutside > 0)
	{
		printf("%s: no room for %d pixels of its picture\n", psDrawn->pcModel->mszName.Text(), (int)iOutside);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LayPlant(SDrawnModel* psDrawn)
{
	CFileUtil	cFileUtil;
	CSheet		cSheet;
	CChars		szFile;
	bool		bResult;

	szFile.Init(PLANTS_FOLDER);
	szFile.Append(&psDrawn->pcModel->mszName)->Append(".png");
	bResult = (psDrawn->pcModel->NumParts() <= PLANT_PARTS) && cFileUtil.Exists(szFile.Text()) && cSheet.LoadWhole(szFile.Text());
	szFile.Kill();
	if (bResult)
	{
		LayTurns(psDrawn, &cSheet);
		cSheet.Kill();
	}
	return bResult;
}

