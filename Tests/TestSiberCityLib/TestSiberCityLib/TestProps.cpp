/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "SiberCityLib/CityGrid.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


//////////////////////////////////////////////////////////////////////////
//
// Every prop is within a game cell in each of its turns, and its cells are
// those of its home turned with the game cell, moved to its corner.
//
//////////////////////////////////////////////////////////////////////////
void TestPropShapes(void)
{
	CPropTable			cProps;
	const SPropShape*	psShape;
	SFinePattern		asLevels[PROP_LEVELS];
	uint16				uiProp;
	uint16				uiFound;
	uint8				uiTurn;
	int32				iWrong;
	int32				iCells;
	int32				x;
	int32				y;
	int32				z;
	uint16				uiKind;

	cProps.Init();
	AssertSize(PR_Max, cProps.NumProps());
	iWrong = 0;
	for (uiProp = 0; uiProp < PR_Max; uiProp++)
	{
		psShape = cProps.Get(uiProp);
		AssertTrue(cProps.Find(psShape->szName, &uiFound));
		AssertInt(uiProp, uiFound);
		MakePropCells(uiProp, asLevels);
		iCells = 0;
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			iWrong += ((psShape->asHomes[uiTurn].x < 0) || (psShape->asHomes[uiTurn].y < 0)) ? 1 : 0;
			iWrong += ((psShape->asHomes[uiTurn].x + psShape->asSizes[uiTurn].x > PATTERN_SIZE) || (psShape->asHomes[uiTurn].y + psShape->asSizes[uiTurn].y > PATTERN_SIZE)) ? 1 : 0;
			for (z = 0; z < PROP_LEVELS * PATTERN_SIZE; z++)
			{
				for (y = 0; y < PATTERN_SIZE; y++)
				{
					for (x = 0; x < PATTERN_SIZE; x++)
					{
						uiKind = GetTurnedKind(&asLevels[z / PATTERN_SIZE], uiTurn, x, y, z % PATTERN_SIZE);
						iCells += (uiKind != FK_Air) ? 1 : 0;
						iWrong += (cProps.GetKind(uiProp, uiTurn, x - psShape->asHomes[uiTurn].x, y - psShape->asHomes[uiTurn].y, z - psShape->iHomeHeight) != uiKind) ? 1 : 0;
					}
				}
			}
		}
		AssertTrue((iCells > 0) == (uiProp != PR_Mug));
	}
	AssertInt(0, iWrong);
	AssertInt(3, cProps.Get(PR_LampPost)->iLevels);
	AssertInt(FK_Air, cProps.GetKind(PR_Mug, 0, 0, 0, 0));
	AssertFalse(cProps.Find("teapot", &uiFound));
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// They're kept by column, level and from the back to the front, however
// they were put there.
//
//////////////////////////////////////////////////////////////////////////
void TestPropLists(void)
{
	CPatternTable	cPatterns;
	CCityGrid		cGrid;
	SCityProp*		psProps;
	SCityRegion*	psRegion;
	SInt32Vec3		sPlace;
	size			ui;

	AssertSize(8, sizeof(SCityProp));
	cPatterns.Init();
	cGrid.Init(32, 32, &cPatterns);
	FillTestGround(&cGrid);
	AssertSize(0, cGrid.GetProps(3, 3, &psProps));
	AssertNull(psProps);
	AssertSize(0, cGrid.GetProps(-1, 3, &psProps));

	//The mug is on the desk, and the chair in front of both.
	sPlace.Init(2, 3, 5);
	cGrid.PutProp(5, 9, 0, PR_SwivelChair, 0);
	cGrid.AddProp(5, 9, 0, sPlace, PR_Mug, 0);
	cGrid.PutProp(5, 9, 2, PR_Desk, 0);
	cGrid.PutProp(5, 9, 0, PR_Desk, 0);
	cGrid.PutProp(4, 9, 0, PR_Bin, 1);
	cGrid.PutProp(6, 9, 0, PR_Bin, 2);
	cGrid.PutProp(20, 9, 0, PR_Bin, 3);
	AssertSize(7, cGrid.NumProps());
	AssertSize(4, cGrid.GetProps(5, 9, &psProps));
	AssertInt(PR_Desk, psProps[0].uiProp);
	AssertInt(PR_Mug, psProps[1].uiProp);
	AssertInt(PR_SwivelChair, psProps[2].uiProp);
	AssertInt(PR_Desk, psProps[3].uiProp);
	AssertInt(2, psProps[3].uiLevel);
	psRegion = cGrid.GetRegion(0);
	AssertSize(6, psRegion->asProps.NumElements());
	for (ui = 1; ui < psRegion->asProps.NumElements(); ui++)
	{
		AssertTrue(psRegion->asProps.Get(ui - 1)->uiColumn <= psRegion->asProps.Get(ui)->uiColumn);
	}

	//Turned half round the chair is behind its desk.
	cGrid.PutProp(7, 12, 0, PR_Desk, 2);
	cGrid.PutProp(7, 12, 0, PR_SwivelChair, 2);
	AssertSize(2, cGrid.GetProps(7, 12, &psProps));
	AssertInt(PR_SwivelChair, psProps[0].uiProp);
	AssertInt(2, psProps[0].uiPlace >> PROP_TURN_SHIFT);

	cGrid.PutProp(8, 12, 0, PR_CarNose, 1);
	cGrid.LinkProp(8, 12, CS_West);
	AssertSize(1, cGrid.GetProps(8, 12, &psProps));
	AssertInt(PROP_HEIGHT_LINKED | (CS_West << PROP_LINK_SHIFT) | 2, psProps[0].uiHeight);
	AssertInt(1, psProps[0].uiPlace >> PROP_TURN_SHIFT);
	cGrid.Kill();
	cPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's at a place counts them, in the air only, at the height of the
// ground under them; and they go up with a foundation.
//
//////////////////////////////////////////////////////////////////////////
void TestPropPlaces(void)
{
	STurnedPattern	sWall;
	CPatternTable	cPatterns;
	CCityGrid		cGrid;
	SCityProp*		psProp;
	SInt32Vec3		sPlace;
	SInt32Vec3		sInFront;

	cPatterns.Init();
	cGrid.Init(16, 16, &cPatterns);
	FillTestGround(&cGrid);

	cGrid.PutProp(3, 4, 0, PR_Bin, 0);
	AssertSize(1, cGrid.GetProps(3, 4, &psProp));
	sPlace = cGrid.GetPropPlace(3, 4, psProp);
	AssertInt(3 * 8 + 3, sPlace.x);
	AssertInt(4 * 8 + 2, sPlace.y);
	AssertInt(12, sPlace.z);
	AssertInt(FK_Bin, cGrid.GetKind(sPlace.x, sPlace.y, 12));
	AssertInt(FK_Bin, cGrid.GetKind(sPlace.x + 1, sPlace.y + 1, 15));
	AssertInt(FK_Air, cGrid.GetKind(sPlace.x, sPlace.y, 16));
	AssertInt(FK_Air, cGrid.GetKind(sPlace.x - 1, sPlace.y, 12));
	AssertInt(FK_Concrete, cGrid.GetKind(sPlace.x, sPlace.y, 11));
	AssertInt(FK_Air, cGrid.GetPropKind(sPlace.x, sPlace.y, 11));

	//It hides what's just behind it.
	sPlace.Init(sPlace.x - 1, sPlace.y - 1, 12);
	AssertTrue(cGrid.GetInFront(sPlace, &sInFront));
	AssertInt(FK_Bin, cGrid.GetKind(sInFront.x, sInFront.y, sInFront.z));

	//A lamp post goes up through three levels of a column that has only one.
	cGrid.PutProp(9, 4, 0, PR_LampPost, 0);
	AssertInt(FK_LampPost, cGrid.GetKind(9 * 8 + 3, 4 * 8 + 3, 10 + 20));
	AssertInt(FK_StreetLamp, cGrid.GetKind(9 * 8 + 3, 4 * 8, 10 + 20));

	//On a slope all of it is at one height.
	cGrid.PutProp(6, 6, 0, PR_Shelf, 0);
	cGrid.SetGround(6, 6, 10, SLOPE_NORTH_EAST | SLOPE_SOUTH_EAST);
	AssertInt(FK_Shelf, cGrid.GetKind(6 * 8, 6 * 8 + 3, 13));
	AssertInt(FK_Shelf, cGrid.GetKind(6 * 8 + 7, 6 * 8 + 3, 13));
	AssertInt(FK_Shelf, cGrid.GetKind(6 * 8, 6 * 8 + 3, 17));
	AssertInt(FK_Shelf, cGrid.GetKind(6 * 8 + 7, 6 * 8 + 3, 17));
	AssertInt(FK_Air, cGrid.GetKind(6 * 8 + 7, 6 * 8 + 3, 18));

	AssertInt(FK_Bin, cGrid.GetKind(3 * 8 + 3, 4 * 8 + 2, 12));
	cGrid.SetGround(3, 4, 18, SLOPE_FLAT);
	sWall = cGrid.GetPattern(0, 0, 0);
	cGrid.SetFoundation(3, 4, 1, &sWall);
	AssertInt(FK_Air, cGrid.GetPropKind(3 * 8 + 3, 4 * 8 + 2, 12));
	AssertInt(FK_Bin, cGrid.GetKind(3 * 8 + 3, 4 * 8 + 2, 20));
	cGrid.Kill();
	cPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds four props to a game cell in each order that there is, and counts those in which they aren't as they're given: the first's
// to be drawn first, and so on.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrongOrders(CCityGrid* pcGrid, const uint16* auiProps, const SInt32Vec3* asPlaces)
{
	SCityProp*	psProps;
	int32		aiOrder[4];
	int32		iOrder;
	int32		iWrong;
	int32		i;

	iWrong = 0;
	for (iOrder = 0; iOrder < 4 * 4 * 4 * 4; iOrder++)
	{
		for (i = 0; i < 4; i++)
		{
			aiOrder[i] = (iOrder >> (i * 2)) & 3;
		}
		if (((1 << aiOrder[0]) | (1 << aiOrder[1]) | (1 << aiOrder[2]) | (1 << aiOrder[3])) != 0xf)
		{
			continue;
		}
		pcGrid->GetRegion(0)->asProps.ReInit();
		for (i = 0; i < 4; i++)
		{
			pcGrid->AddProp(5, 9, 0, asPlaces[aiOrder[i]], auiProps[aiOrder[i]], 0);
		}
		AssertSize(4, pcGrid->GetProps(5, 9, &psProps));
		for (i = 0; i < 4; i++)
		{
			iWrong += (psProps[i].uiProp == auiProps[i]) ? 0 : 1;
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever order they're put in, what's behind is drawn before what's in front of it: a table after the chair that's behind it and
// before those in front, though two of the chairs could be either way round, and a radiator before the plant whose pot is at
// the end of it, though each is in the other's box.
//
//////////////////////////////////////////////////////////////////////////
void TestPropOrder(void)
{
	CPatternTable	cPatterns;
	CCityGrid		cGrid;
	SCityProp*		psProps;
	uint16			auiTable[] = {PR_KitchenChair, PR_KitchenTable2, PR_KitchenChair2, PR_Bin};
	SInt32Vec3		asTable[] = {SInt32Vec3(3, 0, 2), SInt32Vec3(2, 2, 2), SInt32Vec3(1, 6, 2), SInt32Vec3(6, 6, 2)};
	uint16			auiPlant[] = {PR_RugStripes, PR_Radiator, PR_BigPlant, PR_KitchenChair};
	SInt32Vec3		asPlant[] = {SInt32Vec3(0, 0, 2), SInt32Vec3(0, 1, 3), SInt32Vec3(5, 1, 2), SInt32Vec3(6, 6, 2)};

	cPatterns.Init();
	cGrid.Init(16, 16, &cPatterns);
	FillTestGround(&cGrid);
	AssertInt(0, CountWrongOrders(&cGrid, auiTable, asTable));
	AssertInt(0, CountWrongOrders(&cGrid, auiPlant, asPlant));

	//What's on another level stays with it.
	cGrid.AddProp(5, 9, 2, SInt32Vec3(5, 1, 2), PR_BigPlant, 0);
	cGrid.AddProp(5, 9, 1, SInt32Vec3(5, 1, 2), PR_BigPlant, 0);
	cGrid.AddProp(5, 9, 2, SInt32Vec3(0, 1, 3), PR_Radiator, 0);
	AssertSize(7, cGrid.GetProps(5, 9, &psProps));
	AssertInt(1, psProps[4].uiLevel);
	AssertInt(PR_Radiator, psProps[5].uiProp);
	AssertInt(2, psProps[5].uiLevel);
	AssertInt(PR_BigPlant, psProps[6].uiProp);
	cGrid.Kill();
	cPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The second game cell of something in several designs is found as its first is.
//
//////////////////////////////////////////////////////////////////////////
void TestDesignsCells(void)
{
	AssertInt(PR_Sofa, GetPropDesign(PR_Sofa, 0));
	AssertInt(PR_Sofa3, GetPropDesign(PR_Sofa, 2));
	AssertInt(PR_Sofa, GetPropDesign(PR_Sofa, 3));
	AssertInt(PR_Sofa, GetPlainProp(PR_Sofa3));
	AssertInt(PR_BigPlant, GetPropDesign(PR_BigPlant, 1));
	AssertInt(PR_BigPlant, GetPlainProp(PR_BigPlant));

	AssertInt(PR_FoodStall2, GetPropDesign(PR_FoodStall, 1));
	AssertInt(PR_FoodStall, GetPlainProp(PR_FoodStall2));
	AssertInt(PR_FoodStall + 1, GetPlainProp(PR_FoodStall2 + 1));
	AssertInt(PR_BusShelter + 1, GetPlainProp(PR_BusShelter2 + 1));
	AssertInt(PR_VendingMachine, GetPlainProp(PR_VendingMachine2));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProps(void)
{
	BeginTests();

	TestPropShapes();
	TestPropLists();
	TestPropPlaces();
	TestPropOrder();
	TestDesignsCells();

	TestStatistics();
}

