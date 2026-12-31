/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "SiberCityLib/CellLines.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/IndoorWays.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_LINES_CELLS	128
#define TEST_LINES_WIDTH	800
#define TEST_LINES_HEIGHT	600


//////////////////////////////////////////////////////////////////////////
//
// What the marks say of the ground that's on the area is so.
//
//////////////////////////////////////////////////////////////////////////
static void CheckGroundMarks(CCellLines* pcLines, CCityArea* pcArea, CCityGrid* pcGrid, CIndoorWays* pcWays)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sMiddle;
	int32		aiMarks[CLM_Max];
	int32		iWrong;
	int32		iHigh;
	uint8		uiMark;
	bool		bStand;

	memset(aiMarks, 0, sizeof(aiMarks));
	iWrong = 0;
	sMiddle = pcArea->GetMiddle();
	for (sFine.y = (sMiddle.y - 8) * PATTERN_SIZE; sFine.y < (sMiddle.y + 8) * PATTERN_SIZE; sFine.y++)
	{
		for (sFine.x = (sMiddle.x - 8) * PATTERN_SIZE; sFine.x < (sMiddle.x + 8) * PATTERN_SIZE; sFine.x++)
		{
			uiMark = pcLines->GetMark(sFine);
			if (uiMark == CLM_None)
			{
				continue;
			}
			aiMarks[uiMark]++;
			bStand = pcWays->GetPaths()->GetRoom()->CanStand(sFine) || pcWays->GetPaths()->GetRoom()->CanStandInRoad(sFine) || pcWays->GetFloors()->CanStand(MakeCityPlace(sFine, 0));
			iHigh = pcWays->GetFloorHeight(sFine, 0) / WALK_UNITS;
			switch (uiMark)
			{
			case CLM_Door:
				iWrong += (GetFineKind(pcGrid->GetKind(sFine.x, sFine.y, iHigh + 1))->eClass == FC_Door) ? 0 : 1;
				break;

			case CLM_Stand:
				iWrong += bStand ? 0 : 1;
				break;

			case CLM_Solid:
				iWrong += (!bStand && pcGrid->HasSolid(sFine.x, sFine.y, iHigh, 4)) ? 0 : 1;
				break;

			default:
				iWrong += (!bStand && !pcGrid->HasSolid(sFine.x, sFine.y, iHigh, 4)) ? 0 : 1;
				break;
			}
		}
	}
	gcLogger.Info2(IntToString(aiMarks[CLM_Stand]), " to stand at, ", IntToString(aiMarks[CLM_Solid]), " solid, ", IntToString(aiMarks[CLM_Tight]), " without room and ", IntToString(aiMarks[CLM_Door]), " in doors", NULL);
	AssertInt(0, iWrong);
	AssertTrue(aiMarks[CLM_Stand] > 1000);
	AssertTrue(aiMarks[CLM_Solid] > 100);
	AssertTrue(aiMarks[CLM_Tight] > 100);
	AssertTrue(aiMarks[CLM_Door] > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels they're drawn at where all that's seen is iDepth near.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountDrawnAt(CCellLines* pcLines, CCityArea* pcArea, int32 iDepth)
{
	CArrayTemplate<uint32>	auiColours;
	CArrayTemplate<int32>	aiDepths;
	SAreaRows				sRows;
	size					ui;
	int32					iDrawn;

	auiColours.Init();
	aiDepths.Init();
	auiColours.Resize((size)pcArea->GetWidth() * pcArea->GetHeight());
	aiDepths.Resize(auiColours.NumElements());
	auiColours.Zero();
	for (ui = 0; ui < aiDepths.NumElements(); ui++)
	{
		*aiDepths.Get(ui) = iDepth;
	}
	InitTestRows(&sRows, pcArea, auiColours.GetData(), aiDepths.GetData());
	pcLines->DrawRows(&sRows, pcArea->GetGlow());
	iDrawn = 0;
	for (ui = 0; ui < auiColours.NumElements(); ui++)
	{
		iDrawn += (*auiColours.Get(ui) != 0) ? 1 : 0;
	}
	aiDepths.Kill();
	auiColours.Kill();
	return iDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// The lines that go up are a wall's, and those that don't are a floor's or along a wall.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUpright(CCellLines* pcLines)
{
	size	ui;
	int32	iUpright;

	iUpright = 0;
	for (ui = 0; ui < pcLines->NumLines(); ui++)
	{
		iUpright += (pcLines->GetLine(ui)->iFromX == pcLines->GetLine(ui)->iToX) ? 1 : 0;
	}
	return iUpright;
}


//////////////////////////////////////////////////////////////////////////
//
// Over an area of a city: they're drawn on what's seen and not in front of it or behind it, the same by many threads as by one, are found again just when
// they've been forgotten, and leave nothing behind them.
//
//////////////////////////////////////////////////////////////////////////
static void TestLinesOverArea(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CCityThreads			cThreads;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pOne;
	Ptr<CCityArea>			pMany;
	CCellLines				cLines;
	CArrayTemplate<uint32>	auiPlain;
	CArrayTemplate<uint32>	auiLines;
	SInt32Vec2				sMiddle;
	size					uiLines;
	int32					iUpright;
	int32					iChanged;

	cCity.Init();
	MakeCity(&cCity, 4, TEST_LINES_CELLS, TEST_LINES_CELLS, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cThreads.Init(4);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 8 * 60, 600);
	pOne = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_LINES_WIDTH, TEST_LINES_HEIGHT);
	pMany = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_LINES_WIDTH, TEST_LINES_HEIGHT, &cThreads);
	sMiddle = pSimulation->GetWays()->GetDoors()->Get(0)->sOutside;
	pOne->Show(sMiddle, 1);
	pMany->Show(sMiddle, 1);
	KeepColours(pOne->GetImage(), &auiPlain);

	cLines.Init(cCity.GetGrid(), pSimulation->GetWays());
	cLines.Find(&pOne, NULL);
	CheckGroundMarks(&cLines, &pOne, cCity.GetGrid(), pSimulation->GetWays());
	uiLines = cLines.NumLines();
	iUpright = CountUpright(&cLines);
	AssertTrue(uiLines > 10000);
	AssertTrue(iUpright > 1000);
	AssertInt(0, CountDrawnAt(&cLines, &pOne, -1000));
	AssertInt(0, CountDrawnAt(&cLines, &pOne, 2 * TEST_LINES_CELLS * TRAFFIC_CELL + 1000));

	pOne->Draw(&cLines);
	KeepColours(pOne->GetImage(), &auiLines);
	iChanged = CountChangedColours(pOne->GetImage(), &auiPlain);
	AssertTrue(iChanged > TEST_LINES_WIDTH * TEST_LINES_HEIGHT / 10);
	AssertTrue(iChanged < TEST_LINES_WIDTH * TEST_LINES_HEIGHT * 3 / 4);
	pMany->Draw(&cLines);
	AssertInt(0, CountChangedColours(pMany->GetImage(), &auiLines));

	pOne->Show(sMiddle, 5);
	cLines.Find(&pOne, NULL);
	AssertInt((int32)uiLines, (int32)cLines.NumLines());
	cLines.Forget();
	cLines.Find(&pOne, NULL);
	AssertTrue(CountUpright(&cLines) > iUpright);

	pOne->Show(sMiddle, 1);
	AssertInt(0, CountChangedColours(pOne->GetImage(), &auiPlain));

	cLines.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pMany = NULL;
	pOne = NULL;
	pSimulation = NULL;
	auiLines.Kill();
	auiPlain.Kill();
	cThreads.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCellLines(void)
{
	BeginTests();

	ObjectsInit();
	TestLinesOverArea();
	ObjectsKill(false);

	TestStatistics();
}

