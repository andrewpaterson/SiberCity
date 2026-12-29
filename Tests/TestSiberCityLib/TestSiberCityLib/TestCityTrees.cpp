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
#include "ProceduralLib/TreeSpecies.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityTrees.h"
#include "SiberCityLib/OpenGround.h"
#include "SiberCityLib/Props.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TREES_CHANCES	1000


//Whether a prop is a tree of one kind, of any health.  It's 2 by 2 game cells, a part each, or a pavement's of one.
static bool IsTreeOf(uint16 uiProp, uint16 uiLush, int32 iParts) { return (uiProp >= uiLush) && (uiProp < uiLush + PH_Max * iParts); }


//////////////////////////////////////////////////////////////////////////
//
// Vacant ground is a reserve's, and a building's is a garden.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesGround(void)
{
	AssertInt(PGR_Park, GetTreeGround(LU_Park));
	AssertInt(PGR_Reserve, GetTreeGround(LU_Vacant));
	AssertInt(PGR_Garden, GetTreeGround(LU_Apartments));
	AssertInt(PGR_Garden, GetTreeGround(LU_School));
}


//////////////////////////////////////////////////////////////////////////
//
// With no place there's nothing to pick from, and a pavement's trees are as
// they were.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesNone(void)
{
	CCityTrees	cTrees;

	cTrees.Init(CITY_NO_PLACE);
	AssertFalse(cTrees.HasPlace());
	AssertInt(PR_StreetCherryLush, cTrees.PickStreet(PR_StreetCherryLush, 5));
	AssertInt(PR_Bin, cTrees.PickStreet(PR_Bin, 5));
	cTrees.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Gauteng's trees are those counted there, and never a birch.  Its parks have
// enough with pictures to have their own: oaks and jacarandas, and a plane now
// and then.  Its gardens and reserves haven't, so they have the whole place's,
// most of which are jacarandas and then planes, with a cherry seldom.  Most of
// its streets' are jacarandas too, and the rest planes.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesGauteng(void)
{
	CCityTrees	cTrees;
	int32		iPlanes;
	int32		iOaks;
	int32		iCherries;
	int32		iJacarandas;
	int32		iGround;
	uint16		uiTree;
	uint32		ui;

	cTrees.Init(FindPlantPlace("Gauteng"));
	AssertTrue(cTrees.HasPlace());
	for (iGround = 0; iGround < PGR_NumGrounds; iGround++)
	{
		iPlanes = 0;
		iOaks = 0;
		iCherries = 0;
		iJacarandas = 0;
		for (ui = 0; (ui < TREES_CHANCES) && (iGround != PGR_Street); ui++)
		{
			uiTree = cTrees.Pick((EPlantGround)iGround, ui, ui / 7);
			iPlanes += ((uiTree == PR_PlaneLush) || (uiTree == PR_PlaneLush2)) ? 1 : 0;
			iOaks += ((uiTree == PR_OakLush) || (uiTree == PR_OakLush2)) ? 1 : 0;
			iCherries += (uiTree == PR_CherryLush) ? 1 : 0;
			iJacarandas += (uiTree == PR_JacarandaLush) ? 1 : 0;
			AssertTrue((uiTree != PR_BirchLush) && (uiTree != PR_BirchLush2) && (uiTree != PR_WillowLush) && (uiTree != PR_PineLush) && (uiTree != PR_PoplarLush));
		}
		if (iGround == PGR_Park)
		{
			AssertTrue(iOaks > iJacarandas);
			AssertTrue(iJacarandas > iPlanes);
			AssertTrue(iPlanes > 0);
			AssertInt(0, iCherries);
		}
		else if (iGround != PGR_Street)
		{
			AssertTrue(iJacarandas > iPlanes);
			AssertTrue(iPlanes > iOaks);
			AssertTrue(iOaks > iCherries * 3);
			AssertTrue(iCherries > 0);
		}
	}

	iPlanes = 0;
	iJacarandas = 0;
	for (ui = 0; ui < TREES_CHANCES; ui++)
	{
		uiTree = cTrees.PickStreet(PR_StreetCherryLush, ui);
		iPlanes += (uiTree == PR_StreetPlaneLush) ? 1 : 0;
		iJacarandas += (uiTree == PR_StreetJacarandaLush) ? 1 : 0;
	}
	AssertInt(TREES_CHANCES, iPlanes + iJacarandas);
	AssertTrue(iJacarandas > iPlanes);
	AssertTrue(iPlanes > 0);
	AssertInt(PR_Bin, cTrees.PickStreet(PR_Bin, 5));
	AssertInt(PR_Max, cTrees.PickStreet(PR_Max, 5));
	cTrees.Kill();
}


//How many of a city's trees are of a kind.
static int32 CountTreesOf(CCityMaker* pcMaker, uint16 uiLush, int32 iParts = 4)
{
	SCityProp*	psProp;
	size		uiNum;
	int32		iTrees;
	int32		x;
	int32		y;

	iTrees = 0;
	for (y = 0; y < pcMaker->mcLayout.GetDepth(); y++)
	{
		for (x = 0; x < pcMaker->mcLayout.GetWidth(); x++)
		{
			for (uiNum = pcMaker->mcGrid.GetProps(x, y, &psProp); uiNum > 0; uiNum--, psProp++)
			{
				iTrees += IsTreeOf(psProp->uiProp, uiLush, iParts) ? 1 : 0;
			}
		}
	}
	return iTrees;
}


//////////////////////////////////////////////////////////////////////////
//
// A whole city in Gauteng has none of the kinds that aren't there, has
// jacarandas, which one with no place hasn't, and is otherwise the city it
// would be anywhere.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesCity(void)
{
	CCityMaker	cAnywhere;
	CCityMaker	cGauteng;

	cAnywhere.Init();
	cAnywhere.Make(3, 192, 160);
	cGauteng.Init();
	cGauteng.Make(3, 192, 160, CITY_RELIEF, 1, FindPlantPlace("Gauteng"));
	AssertTrue(CountTreesOf(&cAnywhere, PR_BirchLush) + CountTreesOf(&cAnywhere, PR_BirchLush2) + CountTreesOf(&cAnywhere, PR_WillowLush) > 0);
	AssertInt(0, CountTreesOf(&cGauteng, PR_BirchLush) + CountTreesOf(&cGauteng, PR_BirchLush2) + CountTreesOf(&cGauteng, PR_WillowLush));
	AssertTrue(CountTreesOf(&cGauteng, PR_PlaneLush) + CountTreesOf(&cGauteng, PR_PlaneLush2) > 0);
	AssertInt(0, CountTreesOf(&cAnywhere, PR_JacarandaLush) + CountTreesOf(&cAnywhere, PR_StreetJacarandaLush, 1));
	AssertTrue(CountTreesOf(&cGauteng, PR_JacarandaLush) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_StreetJacarandaLush, 1) > 0);
	AssertSize(cAnywhere.mcLayout.GetLots()->NumElements(), cGauteng.mcLayout.GetLots()->NumElements());
	AssertSize(cAnywhere.muiFurnishings, cGauteng.muiFurnishings);
	cGauteng.Kill();
	cAnywhere.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many fine cells up what a pavement's tree stands in goes.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPlanterHeight(uint16 uiProp)
{
	SFinePattern	asLevels[PROP_LEVELS];
	int32			iHeight;

	MakePropCells(uiProp, asLevels);
	iHeight = 0;
	while (GetLevelsKind(asLevels, 1, 1, PROP_FOOT + iHeight) == FK_PlanterBox)
	{
		iHeight++;
	}
	return iHeight;
}


//////////////////////////////////////////////////////////////////////////
//
// A plane's and a jacaranda's roots would break a planter, so they're in the
// ground.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesPlanters(void)
{
	int32	i;

	for (i = 0; i <= PR_StreetJacarandaDead - PR_StreetJacarandaLush; i++)
	{
		AssertInt(3, GetPlanterHeight((uint16)(PR_StreetGinkgoLush + i)));
		AssertInt(3, GetPlanterHeight((uint16)(PR_StreetCherryLush + i)));
		AssertInt(1, GetPlanterHeight((uint16)(PR_StreetPlaneLush + i)));
		AssertInt(1, GetPlanterHeight((uint16)(PR_StreetJacarandaLush + i)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityTrees(void)
{
	BeginTests();

	TestCityTreesGround();
	TestCityTreesNone();
	TestCityTreesPlanters();
	TestCityTreesGauteng();
	TestCityTreesCity();

	TestStatistics();
}

