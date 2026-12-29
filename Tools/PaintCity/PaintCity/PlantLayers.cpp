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
#include "SiberCityLib/CityLayout.h"
#include "PlantLayers.h"
#include "PlantPictures.h"
#include "TextFiles.h"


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

	GetTreeLayersName(&szTree, szName);
	szFile.Init(PLANT_LAYERS_FOLDER);
	szFile.Append(&szTree)->Append(".txt");
	mcPainted.Init();
	mcPlaces.Init();
	mbAll = true;
	bResult = ReadText(&szText, szFile.Text());
	if (bResult)
	{
		bResult = mcPainted.Read(szText.Text());
		szText.Kill();
		if (!bResult)
		{
			printf("%s: doesn't say where the layers are\n", szFile.Text());
		}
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
// What's been taken from under the whole tree's roots goes from its layers too.
//
//////////////////////////////////////////////////////////////////////////
void CPlantLayers::LayTurn(int32 iTurn, SInt32Vec2 sCorner, CModelView* pcGround, CSheet* pcWhole, int32 iFrom)
{
	STreeLayerPlace	sPlace;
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
		iLeft = iTurn * TREE_LAYER_SHEET + sPlace.sSheet.x;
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
// It's behind all the others, and as low on the turn's part of the sheet as there's room, and then as far left.
//
//////////////////////////////////////////////////////////////////////////
void CPlantLayers::LayGround(int32 iTurn, SInt32Vec2 sCorner, CModelView* pcGround)
{
	STreeLayerPlace	sPlace;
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
	sPlace.iTurn = iTurn;
	sPlace.iLayer = TREE_LAYER_GROUND;
	sPlace.iDepth = mcPainted.Get(iTurn, 0)->iDepth;
	sPlace.sJoint.Init(0.0f, 0.0f);
	sPlace.sMiddle.Init(0.0f, 0.0f);
	sPlace.iWeight = 0;
	sPlace.sSize.Init(iRight - iLeft, iBottom - iTop);
	sPlace.sSheet.Init(0, TREE_LAYER_SHEET - sPlace.sSize.y);
	sPlace.sPlace.Init(iLeft - sCorner.x, iTop - sCorner.y);
	sPlace.sCorner = sCorner;
	while (!HasRoom(&sPlace) && (sPlace.sSheet.y > 0))
	{
		sPlace.sSheet.x++;
		if (sPlace.sSheet.x + sPlace.sSize.x > TREE_LAYER_SHEET)
		{
			sPlace.sSheet.x = 0;
			sPlace.sSheet.y--;
		}
	}
	mbAll = HasRoom(&sPlace) && mbAll;
	mcPlaces.Add(&sPlace);
	for (y = iTop; y < iBottom; y++)
	{
		for (x = iLeft; x < iRight; x++)
		{
			if (pcGround->IsSeen(x, y))
			{
				mcSheet.SetPaint(iTurn * TREE_LAYER_SHEET + sPlace.sSheet.x + x - iLeft, sPlace.sSheet.y + y - iTop, pcGround->Get(x, y)->sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether none of the turn's layers is on the sheet where another is to go.
//
//////////////////////////////////////////////////////////////////////////
bool CPlantLayers::HasRoom(STreeLayerPlace* psPlace)
{
	STreeLayerPlace*	psOther;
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
