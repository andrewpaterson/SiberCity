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
#include <math.h>
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/WindArrows.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_ARROWS_CELLS	128
#define TEST_ARROWS_WIDTH	640
#define TEST_ARROWS_HEIGHT	400
#define TEST_ARROWS_REACH	10		//Game cells, for an area of that size.
#define TEST_ARROWS_TICKS	100
#define TEST_ARROWS_TICK	50		//Milliseconds.


//////////////////////////////////////////////////////////////////////////
//
// Those that are shown are in streets and near what's looked at, some of them stirred, and each goes the way that it points.
//
//////////////////////////////////////////////////////////////////////////
static void CheckArrowsMove(CWindArrows* pcArrows, CCityAir* pcAir, CCityArea* pcArea, CCitySimulation* pcSimulation)
{
	CArrayTemplate<SFloat32Vec2>	asWere;
	SWindArrow*						psArrow;
	SInt32Vec2						sMiddle;
	size							ui;
	uint32							uiStirred;
	float32							x;
	float32							y;
	int32							iShown;
	int32							iFar;
	int32							iStirred;
	int32							iAlong;
	int32							iAgainst;
	int32							i;

	sMiddle = pcArea->GetMiddle();
	uiStirred = GetOrderedColour(GetColour(0xffa030), false);
	iShown = 0;
	iFar = 0;
	iStirred = 0;
	iAlong = 0;
	iAgainst = 0;
	asWere.Init();
	for (i = 0; i < TEST_ARROWS_TICKS; i++)
	{
		asWere.Resize(pcArrows->NumArrows());
		for (ui = 0; ui < pcArrows->NumArrows(); ui++)
		{
			*asWere.Get(ui) = pcArrows->GetArrow(ui)->sPlace;
		}
		pcSimulation->Tick();
		pcAir->MoveTo(i * TEST_ARROWS_TICK, sMiddle, pcSimulation->GetTraffic());
		pcArrows->Find(pcArea, i * TEST_ARROWS_TICK, NULL);
		for (ui = 0; ui < pcArrows->NumArrows(); ui++)
		{
			psArrow = pcArrows->GetArrow(ui);
			if (!psArrow->bShown)
			{
				continue;
			}
			iShown++;
			iFar += ((fabsf(psArrow->sPlace.x - sMiddle.x) > TEST_ARROWS_REACH + 2) || (fabsf(psArrow->sPlace.y - sMiddle.y) > TEST_ARROWS_REACH + 2)) ? 1 : 0;
			iStirred += (psArrow->uiColour == uiStirred) ? 1 : 0;
			if (ui < asWere.NumElements())
			{
				x = psArrow->sPlace.x - asWere.Get(ui)->x;
				y = psArrow->sPlace.y - asWere.Get(ui)->y;
				if ((fabsf(x) < 1.0f) && (fabsf(y) < 1.0f) && (abs(psArrow->sTo.x - psArrow->sFrom.x) + abs(psArrow->sTo.y - psArrow->sFrom.y) > 5))
				{
					if ((x - y) * (psArrow->sTo.x - psArrow->sFrom.x) + (x + y) * (psArrow->sTo.y - psArrow->sFrom.y) > 0.0f)
					{
						iAlong++;
					}
					else
					{
						iAgainst++;
					}
				}
			}
		}
	}
	asWere.Kill();
	AssertInt(2 * TEST_ARROWS_REACH * TEST_ARROWS_REACH, (int32)pcArrows->NumArrows());
	AssertTrue(iShown > 50 * TEST_ARROWS_TICKS);
	AssertInt(0, iFar);
	AssertTrue(iStirred > 0);
	AssertTrue(iStirred < iShown);
	AssertTrue(iAlong > 1000);
	AssertTrue(iAgainst * 50 < iAlong);		//Those that went elsewhere, and happened to be put near where they were.
}


//////////////////////////////////////////////////////////////////////////
//
// None are drawn behind what's nearer, whatever that is, and all of them are where nothing is.
//
//////////////////////////////////////////////////////////////////////////
static void CheckArrowsHidden(CWindArrows* pcArrows, CCityArea* pcArea)
{
	CArrayTemplate<uint32>	auiColours;
	CArrayTemplate<int32>	aiDepths;
	SAreaRows				sRows;
	size					ui;
	int32					iNear;
	int32					iDrawn;

	auiColours.Init();
	aiDepths.Init();
	auiColours.Resize((size)pcArea->GetWidth() * pcArea->GetHeight());
	aiDepths.Resize(auiColours.NumElements());
	for (iNear = 0; iNear < 2; iNear++)
	{
		for (ui = 0; ui < auiColours.NumElements(); ui++)
		{
			*auiColours.Get(ui) = 0;
			*aiDepths.Get(ui) = (iNear == 1) ? 2 * TEST_ARROWS_CELLS * TRAFFIC_CELL : -1;
		}
		sRows.puiColours = auiColours.GetData();
		sRows.piDepths = aiDepths.GetData();
		sRows.piMoved = NULL;
		sRows.iWidth = pcArea->GetWidth();
		sRows.iTop = 0;
		sRows.iEnd = pcArea->GetHeight();
		sRows.bBlueFirst = false;
		pcArrows->DrawRows(&sRows, pcArea->GetGlow());
		iDrawn = 0;
		for (ui = 0; ui < auiColours.NumElements(); ui++)
		{
			iDrawn += (*auiColours.Get(ui) != 0) ? 1 : 0;
		}
		if (iNear == 1)
		{
			AssertInt(0, iDrawn);
		}
		else
		{
			AssertTrue(iDrawn > 500);
		}
	}
	aiDepths.Kill();
	auiColours.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Over an area of a city with traffic: they're the same drawn by many threads as by one, stay where they are while no time goes
// by, and leave nothing behind them.
//
//////////////////////////////////////////////////////////////////////////
void TestWindArrowsOverArea(void)
{
	CCityMaker				cMaker;
	CPictureStore			cStore;
	CCityThreads			cThreads;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pOne;
	Ptr<CCityArea>			pMany;
	CCityAir				cAir;
	CWindArrows				cArrows;
	CArrayTemplate<uint32>	auiPlain;
	CArrayTemplate<uint32>	auiArrows;
	SInt32Vec2				sMiddle;
	int32					i;

	cMaker.Init();
	cMaker.Make(4, TEST_ARROWS_CELLS, TEST_ARROWS_CELLS, 40);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	cThreads.Init(4);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 8 * 60, 600);
	for (i = 0; i < TEST_ARROWS_TICKS; i++)
	{
		pSimulation->Tick();		//Until the traffic's going.
	}
	pOne = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, TEST_ARROWS_WIDTH, TEST_ARROWS_HEIGHT);
	pMany = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, TEST_ARROWS_WIDTH, TEST_ARROWS_HEIGHT, &cThreads);
	sMiddle = FindBusyPlace(pSimulation->GetTraffic());
	pOne->Show(sMiddle, 1);
	pMany->Show(sMiddle, 1);
	KeepColours(pOne->GetImage(), &auiPlain);

	cAir.Init(&cMaker.mcGrid);
	cArrows.Init(&cMaker.mcGrid, &cAir);
	CheckArrowsMove(&cArrows, &cAir, &pOne, &pSimulation);
	CheckArrowsHidden(&cArrows, &pOne);

	pOne->Draw(&cArrows);
	pMany->Draw(&cArrows);
	KeepColours(pOne->GetImage(), &auiArrows);
	AssertInt(0, CountChangedColours(pMany->GetImage(), &auiArrows));
	AssertTrue(CountChangedColours(pOne->GetImage(), &auiPlain) > 200);
	auiArrows.Kill();

	for (i = 0; i < 2; i++)
	{
		cArrows.Find(&pOne, (TEST_ARROWS_TICKS - 1) * TEST_ARROWS_TICK, NULL);
		pOne->Draw(&cArrows);
		if (i == 0)
		{
			KeepColours(pOne->GetImage(), &auiArrows);
		}
	}
	AssertInt(0, CountChangedColours(pOne->GetImage(), &auiArrows));
	auiArrows.Kill();

	pOne->Draw();
	AssertInt(0, CountChangedColours(pOne->GetImage(), &auiPlain));

	cArrows.Kill();
	cAir.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pMany = NULL;
	pOne = NULL;
	pSimulation = NULL;
	auiPlain.Kill();
	cThreads.Kill();
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWindArrows(void)
{
	BeginTests();

	ObjectsInit();
	TestWindArrowsOverArea();
	ObjectsKill(false);

	TestStatistics();
}

