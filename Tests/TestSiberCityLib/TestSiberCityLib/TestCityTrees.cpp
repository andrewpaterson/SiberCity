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
#include <string.h>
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
static bool IsPictureOf(uint16 uiProp, uint16 uiLush, int32 iPictures) { return IsTreeOf(uiProp, uiLush, TREE_PROPS * iPictures) && ((uiProp - uiLush) % (PH_Max * TREE_PROPS) == 0); }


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


//The kinds counted in Gauteng that have pictures.
enum EGautengTree
{
	GTR_Plane,
	GTR_Oak,
	GTR_Ginkgo,
	GTR_Cherry,
	GTR_Jacaranda,
	GTR_Stinkwood,
	GTR_HookThorn,
	GTR_CanaryPine,
	GTR_Viburnum,
	GTR_LillyPilly,
	GTR_Laurel,
	GTR_Hackberry,
	GTR_Karee,

	GTR_NumTrees,
};


//Each one's first large prop, how many pictures there are of it, and its pavement's prop.
struct SGautengTree
{
	uint16	uiProp;
	int32	iPictures;
	uint16	uiStreet;
};


static const SGautengTree	gasGautengTrees[GTR_NumTrees] =
{
	{PR_PlaneLush, 6, PR_StreetPlaneLush},
	{PR_OakLush, 6, PR_Max},
	{PR_GinkgoLush, 3, PR_StreetGinkgoLush},
	{PR_CherryLush, 3, PR_StreetCherryLush},
	{PR_JacarandaLush, 3, PR_StreetJacarandaLush},
	{PR_StinkwoodLush, 3, PR_StreetStinkwoodLush},
	{PR_HookThornLush, 3, PR_StreetHookThornLush},
	{PR_CanaryPineLush, 3, PR_Max},
	{PR_ViburnumLush, 3, PR_Max},
	{PR_LillyPillyLush, 3, PR_Max},
	{PR_LaurelLush, 3, PR_Max},
	{PR_HackberryLush, 3, PR_StreetHackberryLush},
	{PR_KareeLush, 3, PR_StreetKareeLush},
};


//////////////////////////////////////////////////////////////////////////
//
// Fails if any of what's picked for a kind of ground isn't one of Gauteng's.
//
//////////////////////////////////////////////////////////////////////////
static void CountGautengTrees(CCityTrees* pcTrees, EPlantGround eGround, int32* paiTrees)
{
	uint16	uiTree;
	uint32	ui;
	int32	iKnown;
	int32	i;

	memset(paiTrees, 0, sizeof(int32) * GTR_NumTrees);
	iKnown = 0;
	for (ui = 0; ui < TREES_CHANCES; ui++)
	{
		uiTree = (eGround == PGR_Street) ? pcTrees->PickStreet(PR_StreetCherryLush, ui) : pcTrees->Pick(eGround, ui, ui / 7);
		for (i = 0; i < GTR_NumTrees; i++)
		{
			if ((eGround == PGR_Street) ? (uiTree == gasGautengTrees[i].uiStreet) : IsPictureOf(uiTree, gasGautengTrees[i].uiProp, gasGautengTrees[i].iPictures))
			{
				paiTrees[i]++;
				iKnown++;
			}
		}
	}
	AssertInt(TREES_CHANCES, iKnown);
}


//////////////////////////////////////////////////////////////////////////
//
// Gauteng's trees are those counted there, on the ground they were counted
// on.  More than half its parks' are Canary Island pines and hackberries,
// with some of most others.  Most of its gardens' are viburnums, lilly
// pillies and laurels, then stinkwoods, hackberries and jacarandas, with a
// cherry or a ginkgo seldom.  Its reserves have the two that grow wild, about
// as many of each, and a few hackberries and karees.  Most of its streets'
// are jacarandas, then planes and karees, with a few of three others.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesGauteng(void)
{
	CCityTrees	cTrees;
	int32		aiTrees[GTR_NumTrees];

	cTrees.Init(FindPlantPlace("Gauteng"));
	AssertTrue(cTrees.HasPlace());

	CountGautengTrees(&cTrees, PGR_Park, aiTrees);
	AssertTrue(aiTrees[GTR_CanaryPine] + aiTrees[GTR_Hackberry] > TREES_CHANCES / 2);
	AssertTrue(aiTrees[GTR_CanaryPine] > aiTrees[GTR_Hackberry]);
	AssertTrue(aiTrees[GTR_Hackberry] > aiTrees[GTR_Karee]);
	AssertTrue(aiTrees[GTR_Karee] > aiTrees[GTR_Oak]);
	AssertTrue(aiTrees[GTR_Oak] > aiTrees[GTR_HookThorn]);
	AssertTrue(aiTrees[GTR_Viburnum] > aiTrees[GTR_HookThorn]);
	AssertTrue(aiTrees[GTR_Stinkwood] > aiTrees[GTR_HookThorn]);
	AssertTrue(aiTrees[GTR_Jacaranda] > aiTrees[GTR_HookThorn]);
	AssertTrue(aiTrees[GTR_HookThorn] > aiTrees[GTR_Plane]);
	AssertTrue(aiTrees[GTR_Plane] > 0);
	AssertInt(0, aiTrees[GTR_Cherry] + aiTrees[GTR_Ginkgo] + aiTrees[GTR_LillyPilly] + aiTrees[GTR_Laurel]);

	CountGautengTrees(&cTrees, PGR_Garden, aiTrees);
	AssertTrue(aiTrees[GTR_Viburnum] + aiTrees[GTR_LillyPilly] + aiTrees[GTR_Laurel] > TREES_CHANCES / 2);
	AssertTrue(aiTrees[GTR_Viburnum] > aiTrees[GTR_Stinkwood]);
	AssertTrue(aiTrees[GTR_LillyPilly] > aiTrees[GTR_Stinkwood]);
	AssertTrue(aiTrees[GTR_Laurel] > aiTrees[GTR_Stinkwood]);
	AssertTrue(aiTrees[GTR_Stinkwood] > aiTrees[GTR_Jacaranda]);
	AssertTrue(aiTrees[GTR_Hackberry] > aiTrees[GTR_Jacaranda]);
	AssertTrue(aiTrees[GTR_Karee] > 0);
	AssertTrue(aiTrees[GTR_Jacaranda] > aiTrees[GTR_Cherry] * 3);
	AssertTrue(aiTrees[GTR_Cherry] > 0);
	AssertTrue(aiTrees[GTR_Ginkgo] > 0);
	AssertInt(0, aiTrees[GTR_Plane] + aiTrees[GTR_Oak] + aiTrees[GTR_HookThorn] + aiTrees[GTR_CanaryPine]);

	CountGautengTrees(&cTrees, PGR_Reserve, aiTrees);
	AssertInt(TREES_CHANCES, aiTrees[GTR_Stinkwood] + aiTrees[GTR_HookThorn] + aiTrees[GTR_Hackberry] + aiTrees[GTR_Karee]);
	AssertTrue(aiTrees[GTR_Hackberry] > 0);
	AssertTrue(aiTrees[GTR_Karee] > aiTrees[GTR_Hackberry]);
	AssertTrue(aiTrees[GTR_Stinkwood] > TREES_CHANCES / 3);
	AssertTrue(aiTrees[GTR_HookThorn] > TREES_CHANCES / 3);

	CountGautengTrees(&cTrees, PGR_Street, aiTrees);
	AssertTrue(aiTrees[GTR_Jacaranda] > aiTrees[GTR_Plane]);
	AssertTrue(aiTrees[GTR_Plane] > aiTrees[GTR_Karee]);
	AssertTrue(aiTrees[GTR_Karee] > aiTrees[GTR_Hackberry]);
	AssertTrue(aiTrees[GTR_Hackberry] > 0);
	AssertTrue(aiTrees[GTR_Plane] > aiTrees[GTR_Stinkwood]);
	AssertTrue(aiTrees[GTR_Plane] > aiTrees[GTR_HookThorn]);
	AssertTrue(aiTrees[GTR_Stinkwood] > 0);
	AssertTrue(aiTrees[GTR_HookThorn] > 0);
	AssertInt(0, aiTrees[GTR_Cherry] + aiTrees[GTR_Ginkgo]);

	AssertInt(PR_Bin, cTrees.PickStreet(PR_Bin, 5));
	AssertInt(PR_Max, cTrees.PickStreet(PR_Max, 5));
	cTrees.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Only those with a small picture, at their best.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesStreet(void)
{
	int32	i;

	for (i = 0; i < GTR_NumTrees; i++)
	{
		AssertBool(gasGautengTrees[i].uiStreet != PR_Max, IsStreetTree(gasGautengTrees[i].uiStreet));
		AssertFalse(IsStreetTree(gasGautengTrees[i].uiProp));
		AssertFalse(IsStreetTree((uint16)(gasGautengTrees[i].uiProp + 1)));
	}
	AssertFalse(IsStreetTree(PR_StreetHookThornWell));
	AssertFalse(IsStreetTree(PR_Bin));
}


//How many of a city's trees are of a kind, in all its sizes.
static int32 CountTreesOf(CCity* pcCity, uint16 uiLush, int32 iParts = 3 * TREE_PROPS)
{
	SCityProp*	psProp;
	size		uiNum;
	int32		iTrees;
	int32		x;
	int32		y;

	iTrees = 0;
	for (y = 0; y < pcCity->GetLayout()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetLayout()->GetWidth(); x++)
		{
			for (uiNum = pcCity->GetGrid()->GetProps(x, y, &psProp); uiNum > 0; uiNum--, psProp++)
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
// those that one with no place hasn't, and is otherwise the city it would be
// anywhere.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesCity(void)
{
	CCity		cAnywhere;
	CCity		cGauteng;

	cAnywhere.Init();
	MakeCity(&cAnywhere, 10, 192, 160);
	cGauteng.Init();
	MakeCity(&cGauteng, 10, 192, 160, CITY_RELIEF, 1, FindPlantPlace("Gauteng"));
	AssertTrue(CountTreesOf(&cAnywhere, PR_BirchLush, 6 * TREE_PROPS) + CountTreesOf(&cAnywhere, PR_WillowLush) > 0);
	AssertInt(0, CountTreesOf(&cGauteng, PR_BirchLush, 6 * TREE_PROPS) + CountTreesOf(&cGauteng, PR_WillowLush));
	AssertTrue(CountTreesOf(&cGauteng, PR_OakLush, 6 * TREE_PROPS) > 0);
	AssertInt(0, CountTreesOf(&cAnywhere, PR_JacarandaLush) + CountTreesOf(&cAnywhere, PR_StreetJacarandaLush, 1));
	AssertInt(0, CountTreesOf(&cAnywhere, PR_StinkwoodLush) + CountTreesOf(&cAnywhere, PR_HookThornLush) + CountTreesOf(&cAnywhere, PR_CanaryPineLush) + CountTreesOf(&cAnywhere, PR_ViburnumLush));
	AssertTrue(CountTreesOf(&cGauteng, PR_JacarandaLush) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_StinkwoodLush) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_HookThornLush) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_CanaryPineLush) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_HackberryLush) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_KareeLush) > 0);
	AssertInt(0, CountTreesOf(&cAnywhere, PR_HackberryLush) + CountTreesOf(&cAnywhere, PR_KareeLush));
	AssertTrue(CountTreesOf(&cGauteng, PR_ViburnumLush) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_ViburnumLush, TREE_PROPS) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_ViburnumLush2, TREE_PROPS) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_ViburnumLush3, TREE_PROPS) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_LillyPillyLush) > 0);
	AssertTrue(CountTreesOf(&cGauteng, PR_StreetJacarandaLush, 1) > 0);
	AssertSize(cAnywhere.GetLayout()->GetLots()->NumElements(), cGauteng.GetLayout()->GetLots()->NumElements());
	AssertSize(cAnywhere.GetMade()->uiFurnishings, cGauteng.GetMade()->uiFurnishings);
	cGauteng.Kill();
	cAnywhere.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The larger ones come after the smallest, and stand on what it does.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesSizes(void)
{
	SFinePattern	asSmallest[PROP_LEVELS];
	SFinePattern	asLargest[PROP_LEVELS];
	int32			i;

	AssertInt(PR_JacarandaLush, GetTreePicture(PR_JacarandaLush, 0));
	AssertInt(PR_JacarandaLush2, GetTreePicture(PR_JacarandaLush, 1));
	AssertInt(PR_JacarandaLush3, GetTreePicture(PR_JacarandaLush, 2));
	AssertInt(PR_JacarandaLush, GetTreePicture(PR_JacarandaLush, 3));
	AssertInt(PR_OakLush2, GetTreePicture(PR_OakLush, 1));
	AssertInt(PR_OakLush6, GetTreePicture(PR_OakLush, 5));
	AssertInt(PR_Bin, GetTreePicture(PR_Bin, 1));
	for (i = 0; i < PH_Max * TREE_PROPS; i++)
	{
		MakePropCells((uint16)(PR_OakLush2 + i), asSmallest);
		MakePropCells((uint16)(PR_OakLush6 + i), asLargest);
		AssertInt(0, memcmp(asSmallest, asLargest, sizeof(asSmallest)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only a ginkgo and a cherry are for planters.  The others' roots would break one, so they're in a square of earth, whose
// middle has room for a trunk.  Both are things of their own, and no tree has fine cells of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityTreesPlanters(void)
{
	SFinePattern	asPit[PROP_LEVELS];
	SFinePattern	asLevels[PROP_LEVELS];
	uint16			uiProp;
	uint16			uiKind;
	int32			iInPit;
	int32			i;
	int32			x;
	int32			y;

	MakePropCells(PR_TreePit, asPit);
	AssertInt(FK_PlanterBox, GetLevelsKind(asPit, 1, 1, PROP_FOOT));
	AssertInt(FK_Air, GetLevelsKind(asPit, 1, 1, PROP_FOOT + 1));
	AssertInt(PR_Max, GetPlantHolder(PR_PlaneLush));
	AssertInt(PR_Max, GetPlantHolder(PR_TreePit));
	AssertInt(PR_Planter, GetPlantHolder(PR_BoxShrubLush));
	for (uiProp = PR_StreetPlaneLush; uiProp <= PR_StreetKareeDead; uiProp++)
	{
		AssertInt(((uiProp >= PR_StreetGinkgoLush) && (uiProp <= PR_StreetCherryDead)) ? PR_Planter : PR_TreePit, GetPlantHolder(uiProp));
		MakePropCells(uiProp, asLevels);
		iInPit = 0;
		for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
		{
			x = i % PATTERN_SIZE;
			y = i / PATTERN_SIZE;
			uiKind = GetLevelsKind(asLevels, x, y, PROP_FOOT);
			AssertTrue(uiKind != FK_PlanterBox);
			iInPit += ((uiKind != FK_Air) && (GetLevelsKind(asPit, x, y, PROP_FOOT) != FK_Air)) ? 1 : 0;
		}
		AssertInt(0, iInPit);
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
	TestCityTreesStreet();
	TestCityTreesSizes();
	TestCityTreesCity();

	TestStatistics();
}

