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
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/WayLines.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_LINES_CELLS	128
#define TEST_LINES_WIDTH	640
#define TEST_LINES_HEIGHT	400
#define TEST_LINES_PEOPLE	600
#define TEST_LINES_TICKS	1000
#define TEST_LINES_FAR		12		//The least steps left for somebody to have a way worth seeing.


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's walking down a street, and has more to go of it, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindWalker(CCityWalkers* pcWalkers)
{
	size	ui;

	for (ui = 0; ui < pcWalkers->NumPeople(); ui++)
	{
		if (pcWalkers->IsWalking((uint16)ui) && (pcWalkers->Get((uint16)ui)->uiLeg == WK_Street) && (pcWalkers->Get((uint16)ui)->asWay.NumElements() > pcWalkers->Get((uint16)ui)->uiStep + 2U) &&
			(abs(pcWalkers->Get((uint16)ui)->sPlace.x - GetPlaceFine(pcWalkers->Get((uint16)ui)->sGoal).x * WALK_UNITS) > TEST_LINES_FAR * TRAFFIC_CELL))
		{
			return (uint16)ui;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where everything's nearer there are only dots and the marks, and fewer pixels of them than where nothing is.
//
//////////////////////////////////////////////////////////////////////////
static void CheckLinesHidden(CWayLines* pcLines, CCityArea* pcArea)
{
	CArrayTemplate<uint32>	auiColours;
	CArrayTemplate<int32>	aiDepths;
	SAreaRows				sRows;
	size					ui;
	int32					iNear;
	int32					aiDrawn[2];

	auiColours.Init();
	aiDepths.Init();
	auiColours.Resize((size)pcArea->GetWidth() * pcArea->GetHeight());
	aiDepths.Resize(auiColours.NumElements());
	for (iNear = 0; iNear < 2; iNear++)
	{
		for (ui = 0; ui < auiColours.NumElements(); ui++)
		{
			*auiColours.Get(ui) = 0;
			*aiDepths.Get(ui) = (iNear == 1) ? 2 * TEST_LINES_CELLS * TRAFFIC_CELL + WALK_UNITS : -1;
		}
		InitTestRows(&sRows, pcArea, auiColours.GetData(), aiDepths.GetData());
		pcLines->DrawRows(&sRows, pcArea->GetGlow());
		aiDrawn[iNear] = 0;
		for (ui = 0; ui < auiColours.NumElements(); ui++)
		{
			aiDrawn[iNear] += (*auiColours.Get(ui) != 0) ? 1 : 0;
		}
	}
	AssertTrue(aiDrawn[0] > 400);
	AssertTrue(aiDrawn[1] > 50);
	AssertTrue(aiDrawn[1] * 2 < aiDrawn[0]);
	aiDepths.Kill();
	auiColours.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The way of somebody in a street of a city: it's the same drawn by many threads as by one, is where they are, and leaves nothing behind it.  Nobody's has
// nothing to draw, and there's nothing of one under the ground.
//
//////////////////////////////////////////////////////////////////////////
static void TestWayLinesOverArea(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CCityThreads			cThreads;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pOne;
	Ptr<CCityArea>			pMany;
	CWayLines				cLines;
	CArrayTemplate<uint32>	auiPlain;
	CArrayTemplate<uint32>	auiLines;
	SCityWalker*			psWalker;
	SInt32Vec2				sFeet;
	SInt32Vec2				sMiddle;
	uint16					uiWho;
	int32					i;

	cCity.Init();
	MakeCity(&cCity, 4, TEST_LINES_CELLS, TEST_LINES_CELLS, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cThreads.Init(4);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 8 * 60, TEST_LINES_PEOPLE);
	ShowWholeCity(pSimulation->GetBehaviour(), &cCity);
	uiWho = BEHAVIOUR_NONE;
	for (i = 0; (i < TEST_LINES_TICKS) && (uiWho == BEHAVIOUR_NONE); i++)
	{
		pSimulation->Tick();
		uiWho = FindWalker(pSimulation->GetBehaviour()->GetWalkers());
	}
	AssertTrue(uiWho != BEHAVIOUR_NONE);

	psWalker = pSimulation->GetBehaviour()->GetWalkers()->Get(uiWho);
	sMiddle = GetWalkCell(psWalker->sPlace);
	pOne = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_LINES_WIDTH, TEST_LINES_HEIGHT);
	pMany = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_LINES_WIDTH, TEST_LINES_HEIGHT, &cThreads);
	pOne->Show(sMiddle, 1);
	pMany->Show(sMiddle, 1);
	KeepColours(pOne->GetImage(), &auiPlain);

	cLines.Init(&pSimulation);
	cLines.Find(&pOne, NULL);
	AssertInt(0, (int32)cLines.NumLines());
	pOne->Draw(&cLines);
	AssertInt(0, CountChangedColours(pOne->GetImage(), &auiPlain));

	cLines.SetWhose(uiWho, BEHAVIOUR_NONE, BEHAVIOUR_NONE);
	cLines.Find(&pOne, NULL);
	AssertTrue(cLines.NumLines() > 0);
	sFeet = GetMoverPlace(pOne, psWalker->sPlace);
	AssertInt(sFeet.x, cLines.GetLine(0)->sFrom.x);
	AssertInt(sFeet.y, cLines.GetLine(0)->sFrom.y);
	AssertFalse(cLines.GetLine(0)->bHidden);		//They're on the ground, and a level's shown over that.
	CheckLinesHidden(&cLines, &pOne);
	pOne->Draw(&cLines);
	pMany->Draw(&cLines);
	KeepColours(pOne->GetImage(), &auiLines);
	AssertInt(0, CountChangedColours(pMany->GetImage(), &auiLines));
	AssertTrue(CountChangedColours(pOne->GetImage(), &auiPlain) > 200);
	auiLines.Kill();
	pOne->Draw();
	AssertInt(0, CountChangedColours(pOne->GetImage(), &auiPlain));

	pOne->Show(sMiddle, -1);
	cLines.Find(&pOne, NULL);
	AssertInt(0, (int32)cLines.NumLines());

	cLines.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pMany = NULL;
	pOne = NULL;
	pSimulation = NULL;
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
void TestWayLines(void)
{
	BeginTests();

	ObjectsInit();
	TestWayLinesOverArea();
	ObjectsKill(false);

	TestStatistics();
}

