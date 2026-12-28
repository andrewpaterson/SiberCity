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
#include "SiberCityLib/ChangingPictures.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/TurningPictures.h"
#include "PropMoves.h"
#include "Sheet.h"


#define MOVE_WIDE		64		//Of a frame's box.
#define MOVE_HIGH		80
#define MOVE_EDGE		8
#define MOVES_ACROSS	16
#define RING_TICKS		6		//Between two of those shown.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawPicture(CSheet* pcSheet, CColourPicture* pcPicture, int32 iLeft, int32 iTop)
{
	int32	x;
	int32	y;

	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			if (pcPicture->Get(x, y) != COLOUR_CLEAR)
			{
				pcSheet->Set(iLeft + x, iTop + y, pcPicture->Get(x, y));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A row of a prop with what turns on it, as CAreaMovers puts it there.
//
//////////////////////////////////////////////////////////////////////////
static void DrawTurns(CSheet* pcSheet, CPropTable* pcProps, SPropPicture* psProp, uint8 uiTurn, CTurningPictures* pcTurning, int32 iTop)
{
	const SPropShape*	psShape;
	SInt32Vec3			sMiddle;
	SInt32Vec2			sPlace;
	int32				iLeft;
	int32				i;

	psShape = pcProps->Get(psProp->uiProp);
	sMiddle.Init(PATTERN_SIZE / 2 - psShape->asHomes[uiTurn].x, PATTERN_SIZE / 2 - psShape->asHomes[uiTurn].y, 0);
	sPlace = GetPlaceOn(psProp, sMiddle);
	for (i = 0; i < MOVES_ACROSS; i++)
	{
		iLeft = i * MOVE_WIDE + MOVE_EDGE;
		DrawPicture(pcSheet, &psProp->cColours, iLeft, iTop);
		DrawPicture(pcSheet, pcTurning->Get(psProp->uiProp, uiTurn, i * RING_TICKS), iLeft + sPlace.x - TURNING_MIDDLE_X, iTop + sPlace.y - TURNING_MIDDLE_Y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawChanges(CSheet* pcSheet, SPropPicture* psProp, SChangingPicture* psChanging, int32 iTop)
{
	SChangingPixel*	psPixel;
	size			uiPixels;
	size			ui;
	int32			iLeft;
	int32			i;

	uiPixels = psChanging->asPixels.NumElements();
	for (i = 0; i < psChanging->iFrames; i++)
	{
		iLeft = i * MOVE_WIDE + MOVE_EDGE;
		DrawPicture(pcSheet, &psProp->cColours, iLeft, iTop);
		for (ui = 0; ui < uiPixels; ui++)
		{
			psPixel = psChanging->asPixels.Get(ui);
			pcSheet->Set(iLeft + psPixel->uiX, iTop + psPixel->uiY, *psChanging->asColours.Get(i * uiPixels + ui));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LookAtMoves(int iArguments, char** aszArguments)
{
	CCityMaker			cMaker;
	CPictureStore		cStore;
	CChangingPictures	cChanging;
	CTurningPictures	cTurning;
	CPropPictures*		pcPictures;
	CSheet				cSheet;
	SChangingPicture*	psChanging;
	size				uiPicture;
	int32				i;
	bool				bResult;

	cMaker.Init();
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, "Pictures");
	cChanging.Init(&cStore, cMaker.mcGrid.GetPropTable());
	cTurning.Init("Pictures");
	pcPictures = cStore.GetPropPictures();
	cSheet.Init(MOVES_ACROSS * MOVE_WIDE, PATTERN_TURNS * 2 * MOVE_HIGH);
	bResult = cTurning.Get(PR_BrassRings, 0, 0) != NULL;
	for (i = 0; bResult && (i < PATTERN_TURNS); i++)
	{
		DrawTurns(&cSheet, cMaker.mcGrid.GetPropTable(), pcPictures->Get(pcPictures->Find(PR_BrassRings, (uint8)i)), (uint8)i, &cTurning, i * MOVE_HIGH + MOVE_EDGE);
		uiPicture = pcPictures->Find(PR_MossPicture, (uint8)i);
		psChanging = cChanging.Get(cStore.NumPatternPictures() + uiPicture);
		printf("the moss turned %d: %d pixels change\n", (int)i, (psChanging != NULL) ? (int)psChanging->asPixels.NumElements() : 0);
		if (psChanging != NULL)
		{
			DrawChanges(&cSheet, pcPictures->Get(uiPicture), psChanging, (PATTERN_TURNS + i) * MOVE_HIGH + MOVE_EDGE);
		}
	}
	bResult = bResult && cSheet.Save(aszArguments[0]);
	cSheet.Kill();
	cTurning.Kill();
	cChanging.Kill();
	cStore.Kill();
	cMaker.Kill();
	return bResult;
}

