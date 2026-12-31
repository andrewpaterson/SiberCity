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
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/CityNumbers.h"
#include "GrownPlants.h"
#include "PlantLayers.h"
#include "PlantPictures.h"
#include "TextFiles.h"
#include "TreePainter.h"


//////////////////////////////////////////////////////////////////////////
//
// The trunk has none under it, as it isn't lifted off the ground.
//
//////////////////////////////////////////////////////////////////////////
static void PutEdge(CSheet* pcWhole, CSheet* pcSheet, SSwayPlace* psPlace)
{
	int32	iWide;
	int32	iFrom;
	int32	xTo;
	int32	yTo;
	int32	x;
	int32	y;
	int32	i;

	iWide = pcWhole->GetWidth() / SWAY_TURNS;
	iFrom = psPlace->iTurn * (pcSheet->GetWidth() / SWAY_TURNS) + psPlace->sSheet.x;
	for (y = 0; y < psPlace->sSize.y; y++)
	{
		for (x = 0; x < psPlace->sSize.x; x++)
		{
			if (pcSheet->IsClear(iFrom + x, psPlace->sSheet.y + y))
			{
				continue;
			}
			for (i = 0; i < NEIGHBOURS; i++)
			{
				xTo = psPlace->sPlace.x + x + gasLeftFirst[i].x;
				yTo = psPlace->sPlace.y + y + gasLeftFirst[i].y;
				if ((xTo >= 0) && (yTo >= 0) && (xTo < iWide) && (yTo < pcWhole->GetHeight()) && !((psPlace->iLayer == SWAY_TRUNK) && (gasLeftFirst[i].y > 0)))
				{
					pcWhole->Set(psPlace->iTurn * iWide + xTo, yTo, SWAY_EDGE);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PutLayer(CSheet* pcWhole, CSheet* pcSheet, SSwayPlace* psPlace)
{
	int32	iTo;
	int32	iFrom;
	int32	x;
	int32	y;

	iTo = psPlace->iTurn * (pcWhole->GetWidth() / SWAY_TURNS) + psPlace->sPlace.x;
	iFrom = psPlace->iTurn * (pcSheet->GetWidth() / SWAY_TURNS) + psPlace->sSheet.x;
	for (y = 0; y < psPlace->sSize.y; y++)
	{
		for (x = 0; x < psPlace->sSize.x; x++)
		{
			if (!pcSheet->IsClear(iFrom + x, psPlace->sSheet.y + y))
			{
				pcWhole->SetPaint(iTo + x, psPlace->sPlace.y + y, pcSheet->GetPaint(iFrom + x, psPlace->sSheet.y + y));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All the edges are behind all the layers, as the game draws them.
//
//////////////////////////////////////////////////////////////////////////
void PutLayersTogether(CSheet* pcWhole, CSheet* pcSheet, CSwayPlaces* pcPlaces)
{
	int32	iTurn;
	int32	i;

	pcWhole->Fill(COLOUR_CLEAR);
	for (iTurn = 0; iTurn < SWAY_TURNS; iTurn++)
	{
		for (i = 0; i < pcPlaces->NumLayers(iTurn); i++)
		{
			PutEdge(pcWhole, pcSheet, pcPlaces->Get(iTurn, i));
		}
		for (i = 0; i < pcPlaces->NumLayers(iTurn); i++)
		{
			PutLayer(pcWhole, pcSheet, pcPlaces->Get(iTurn, i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPlantLayers::Load(const char* szName)
{
	CFileUtil	cFileUtil;
	CChars		szText;
	CChars		szFile;
	CChars		szTree;
	bool		bResult;

	szFile.Init(PLANT_LAYERS_FOLDER);
	szFile.Append(szName)->Append(".png");
	bResult = cFileUtil.Exists(szFile.Text()) && mcSheet.LoadWhole(szFile.Text());
	szFile.Kill();
	if (!bResult)
	{
		return false;
	}

	GetSwayName(&szTree, szName);
	szFile.Init(PLANT_LAYERS_FOLDER);
	szFile.Append(&szTree)->Append(".txt");
	mcPainted.Init();
	mcPlaces.Init();
	mbAll = true;
	mbRepainted = false;
	bResult = ReadText(&szText, szFile.Text());
	if (bResult)
	{
		bResult = mcPainted.Read(szText.Text());
		szText.Kill();
		if (!bResult)
		{
			printf("%s: doesn't say where the layers are\n", szFile.Text());
		}
		bResult = bResult && Repaint(szName, szTree.Text());
	}
	if (!bResult)
	{
		Kill();
	}
	szFile.Kill();
	szTree.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantLayers::Kill(void)
{
	mcPlaces.Kill();
	mcPainted.Kill();
	mcSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves it as TreeBuilder drew it if there's nothing to paint it with.  False if what's under its leaves can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CPlantLayers::Repaint(const char* szName, const char* szTree)
{
	const SGrownTree*	psTree;
	const STreePaint*	psPaint;
	int32				iHealth;
	CTreePainter		cPainter;
	CSheet				cDead;
	CChars				szFile;
	bool				bResult;

	psTree = FindGrownTree(szTree);
	psPaint = (psTree != NULL) ? GetTreePaint(psTree->szName) : NULL;
	iHealth = GetTreeHealth(szName);
	if ((psPaint == NULL) || (iHealth < 0))
	{
		return true;
	}
	szFile.Init(PLANT_LAYERS_FOLDER);
	szFile.Append(szName);
	szFile.Replace(GetTreeHealthName(iHealth), " dead");
	szFile.Append(".png");
	bResult = cDead.LoadWhole(szFile.Text());
	szFile.Kill();
	if (bResult)
	{
		cPainter.Paint(&mcSheet, &cDead, &mcPainted, psPaint, iHealth);
		mbRepainted = true;
	}
	cDead.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantLayers::PutTogether(CSheet* pcWhole)
{
	if (mbRepainted)
	{
		PutLayersTogether(pcWhole, &mcSheet, &mcPainted);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's been taken from under the whole tree's roots goes from its layers too.
//
//////////////////////////////////////////////////////////////////////////
void CPlantLayers::LayTurn(int32 iTurn, SInt32Vec2 sCorner, CModelView* pcGround, CSheet* pcWhole, int32 iFrom)
{
	SSwayPlace	sPlace;
	int32			iLeft;
	int32			i;
	int32			x;
	int32			y;

	LayGround(iTurn, sCorner, pcGround);
	for (i = 0; i < mcPainted.NumLayers(iTurn); i++)
	{
		sPlace = *mcPainted.Get(iTurn, i);
		sPlace.sCorner = sCorner;
		mcPlaces.Add(&sPlace);
		iLeft = iTurn * (mcSheet.GetWidth() / SWAY_TURNS) + sPlace.sSheet.x;
		for (y = sPlace.sSheet.y; y < sPlace.sSheet.y + sPlace.sSize.y; y++)
		{
			for (x = iLeft; x < iLeft + sPlace.sSize.x; x++)
			{
				if (pcWhole->IsClear(iFrom + sPlace.sPlace.x + x - iLeft, sPlace.sPlace.y + y - sPlace.sSheet.y))
				{
					mcSheet.Set(x, y, COLOUR_CLEAR);
				}
				else if (!mcSheet.IsClear(x, y))
				{
					mcSheet.SetPaint(x, y, GetDusk(mcSheet.GetPaint(x, y)));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's behind all the others, and as low on the turn's part of the sheet as there's room, and then as far left.  The sheet's made wider if there's none.
//
//////////////////////////////////////////////////////////////////////////
void CPlantLayers::LayGround(int32 iTurn, SInt32Vec2 sCorner, CModelView* pcGround)
{
	SSwayPlace	sPlace;
	int32			iSheetWide;
	int32			iLeft;
	int32			iTop;
	int32			iRight;
	int32			iBottom;
	int32			x;
	int32			y;

	if ((mcPainted.NumLayers(iTurn) == 0) || !pcGround->FindSeen(&iLeft, &iTop, &iRight, &iBottom))
	{
		return;
	}
	iSheetWide = mcSheet.GetWidth() / SWAY_TURNS;
	sPlace.iTurn = iTurn;
	sPlace.iLayer = SWAY_STILL;
	sPlace.iDepth = mcPainted.Get(iTurn, 0)->iDepth;
	sPlace.sJoint.Init(0.0f, 0.0f);
	sPlace.fJointNear = 0.0f;
	sPlace.sMiddle.Init(0.0f, 0.0f);
	sPlace.fMiddleNear = 0.0f;
	sPlace.iWeight = 0;
	sPlace.sSize.Init(iRight - iLeft, iBottom - iTop);
	sPlace.sSheet.Init(0, SWAY_SHEET - sPlace.sSize.y);
	sPlace.sPlace.Init(iLeft - sCorner.x, iTop - sCorner.y);
	sPlace.sCorner = sCorner;
	while (!HasRoom(&sPlace) && (sPlace.sSheet.y > 0))
	{
		sPlace.sSheet.x++;
		if (sPlace.sSheet.x + sPlace.sSize.x > iSheetWide)
		{
			sPlace.sSheet.x = 0;
			sPlace.sSheet.y--;
		}
	}
	if (!HasRoom(&sPlace) && (iSheetWide < SWAY_SHEET_WIDEST))
	{
		sPlace.sSheet.Init(iSheetWide, 0);
		WidenSheet();
		iSheetWide += SWAY_SHEET;
	}
	mbAll = HasRoom(&sPlace) && mbAll;
	mcPlaces.Add(&sPlace);
	for (y = iTop; y < iBottom; y++)
	{
		for (x = iLeft; x < iRight; x++)
		{
			if (pcGround->IsSeen(x, y))
			{
				mcSheet.SetPaint(iTurn * iSheetWide + sPlace.sSheet.x + x - iLeft, sPlace.sSheet.y + y - iTop, pcGround->Get(x, y)->sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By SWAY_SHEET for each turn, at its right.
//
//////////////////////////////////////////////////////////////////////////
void CPlantLayers::WidenSheet(void)
{
	CSheet	cNarrow;
	int32	iNarrow;
	int32	iWide;
	int32	x;
	int32	y;

	iNarrow = mcSheet.GetWidth() / SWAY_TURNS;
	iWide = iNarrow + SWAY_SHEET;
	cNarrow.Init(iNarrow * SWAY_TURNS, SWAY_SHEET);
	for (y = 0; y < SWAY_SHEET; y++)
	{
		for (x = 0; x < iNarrow * SWAY_TURNS; x++)
		{
			cNarrow.Set(x, y, mcSheet.Get(x, y));
		}
	}
	mcSheet.Kill();
	mcSheet.Init(iWide * SWAY_TURNS, SWAY_SHEET);
	for (y = 0; y < SWAY_SHEET; y++)
	{
		for (x = 0; x < iNarrow * SWAY_TURNS; x++)
		{
			mcSheet.Set(x / iNarrow * iWide + x % iNarrow, y, cNarrow.Get(x, y));
		}
	}
	cNarrow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether none of the turn's layers is on the sheet where another is to go.
//
//////////////////////////////////////////////////////////////////////////
bool CPlantLayers::HasRoom(SSwayPlace* psPlace)
{
	SSwayPlace*	psOther;
	int32				i;

	for (i = 0; i < mcPainted.NumLayers(psPlace->iTurn); i++)
	{
		psOther = mcPainted.Get(psPlace->iTurn, i);
		if ((psPlace->sSheet.x < psOther->sSheet.x + psOther->sSize.x) && (psOther->sSheet.x < psPlace->sSheet.x + psPlace->sSize.x) &&
			(psPlace->sSheet.y < psOther->sSheet.y + psOther->sSize.y) && (psOther->sSheet.y < psPlace->sSheet.y + psPlace->sSize.y))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPlantLayers::Save(const char* szName)
{
	CChars	szText;
	CChars	szFile;
	bool	bResult;

	if (!mbAll)
	{
		printf("%s: no room on its layers' sheet for what it stands in\n", szName);
		return false;
	}
	szFile.Init(PICTURES_FOLDER "Layers/");
	szFile.Append(szName);
	szText.Init();
	mcPlaces.Write(&szText);
	szFile.Append(".txt");
	bResult = WriteChanged(szFile.Text(), &szText);
	szFile.RemoveFromEnd(4);
	szFile.Append(".png");
	bResult = mcSheet.SaveChanged(szFile.Text()) && bResult;
	szText.Kill();
	szFile.Kill();
	return bResult;
}
