/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "BaseLib/IntegerHelper.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CliffPatterns.h"
#include "SiberCityLib/GroundEdges.h"
#include "SiberCityLib/LineBuilder.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_DEEP		4		//Levels under the ground that the trough goes down.
#define TEST_FROM		5		//The game cells its walls are in, each way,
#define TEST_TO			12		//the last of them too.


//////////////////////////////////////////////////////////////////////////
//
// A level that's all of one kind.
//
//////////////////////////////////////////////////////////////////////////
static STurnedPattern AddSolid(CPatternTable* pcTable, uint16 uiKind)
{
	SFinePattern	sPattern;

	FillPattern(&sPattern, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, uiKind);
	return pcTable->Add(&sPattern);
}


//////////////////////////////////////////////////////////////////////////
//
// Flat grass all over, as high as a city's lowest ground.
//
//////////////////////////////////////////////////////////////////////////
static void InitGrass(CCityGrid* pcGrid, CPatternTable* pcTable)
{
	SFinePattern	sPattern;
	STurnedPattern	sGrass;
	int32			i;

	pcTable->Init();
	pcGrid->Init(32, 32, pcTable);
	FillPattern(&sPattern, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_Air);
	FillPattern(&sPattern, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, 1, FK_Earth);
	FillPattern(&sPattern, 0, 0, 1, PATTERN_SIZE, PATTERN_SIZE, 2, FK_Grass);
	sGrass = pcTable->Add(&sPattern);
	for (i = 0; i < 32 * 32; i++)
	{
		pcGrid->SetColumn(i % 32, i / 32, &sGrass, 1);
		pcGrid->SetGround(i % 32, i / 32, GROUND_LOWEST, SLOPE_FLAT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A trough with its walls a game cell thick: its far walls and its floor are there and its near walls aren't, and where two meet
// it's only its south east corner that isn't.  Its water isn't anything by itself.
//
//////////////////////////////////////////////////////////////////////////
static void TestTrough(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	CGroundEdges	cEdges;
	STurnedPattern	asWall[TEST_DEEP];
	STurnedPattern	asInside[TEST_DEEP];
	EGroundEdge		eExpected;
	bool			bWall;
	int32			iWrong;
	int32			x;
	int32			y;
	int32			i;

	InitGrass(&cGrid, &cTable);
	for (i = 0; i < TEST_DEEP; i++)
	{
		asWall[i] = AddSolid(&cTable, FK_Concrete);
		asInside[i] = (i == 0) ? asWall[i] : AddSolid(&cTable, FK_Water);
	}
	for (y = TEST_FROM; y <= TEST_TO; y++)
	{
		for (x = TEST_FROM; x <= TEST_TO; x++)
		{
			bWall = (x == TEST_FROM) || (x == TEST_TO) || (y == TEST_FROM) || (y == TEST_TO);
			cGrid.SetFoundation(x, y, TEST_DEEP, bWall ? asWall : asInside);
		}
	}

	cEdges.Init(&cGrid);
	iWrong = 0;
	for (y = 0; y < 32; y++)
	{
		for (x = 0; x < 32; x++)
		{
			for (i = 0; i < TEST_DEEP; i++)
			{
				eExpected = GE_None;
				if ((x >= TEST_FROM) && (x <= TEST_TO) && (y >= TEST_FROM) && (y <= TEST_TO))
				{
					eExpected = (i == 0) ? GE_Floor : GE_None;
					eExpected = ((x == TEST_TO) || (y == TEST_TO)) ? GE_NearWall : eExpected;
					eExpected = ((x == TEST_FROM) || (y == TEST_FROM)) ? GE_FarWall : eExpected;
				}
				iWrong += ((cGrid.GetGroundLevel(x, y) > 0) && (cEdges.Find(x, y, i) != eExpected)) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertBool(true, cEdges.IsShown(TEST_FROM, TEST_FROM + 2, 1));
	AssertBool(true, cEdges.IsShown(TEST_FROM + 2, TEST_FROM, 1));
	AssertBool(true, cEdges.IsShown(TEST_FROM + 2, TEST_FROM + 2, 0));
	AssertBool(false, cEdges.IsShown(TEST_FROM + 2, TEST_FROM + 2, 1));
	AssertBool(false, cEdges.IsShown(TEST_TO, TEST_FROM + 2, 1));
	AssertBool(false, cEdges.IsShown(TEST_FROM + 2, TEST_TO, 0));
	cEdges.Kill();
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Something in the middle of a floor with ground past one of its corners alone, which is where the walls of an L turn.
//
//////////////////////////////////////////////////////////////////////////
static void TestCorners(void)
{
	static const int32	aaiCorners[][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
	CPatternTable		cTable;
	CCityGrid			cGrid;
	CGroundEdges		cEdges;
	STurnedPattern		asWall[2];
	int32				x;
	int32				y;
	int32				i;

	for (i = 0; i < 4; i++)
	{
		InitGrass(&cGrid, &cTable);
		asWall[0] = AddSolid(&cTable, FK_Concrete);
		asWall[1] = asWall[0];
		for (y = -1; y <= 1; y++)
		{
			for (x = -1; x <= 1; x++)
			{
				if ((x != aaiCorners[i][0]) || (y != aaiCorners[i][1]))
				{
					cGrid.SetFoundation(8 + x, 8 + y, 2, asWall);
				}
			}
		}
		cEdges.Init(&cGrid);
		AssertInt((i == 3) ? GE_NearCorner : GE_FarCorner, cEdges.Find(8, 8, 1));
		AssertBool(i != 3, cEdges.IsShown(8, 8, 1));
		AssertInt(GE_Floor, cEdges.Find(8, 8, 0));
		cEdges.Kill();
		cGrid.Kill();
		cTable.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rock in the soil isn't there, whether it's alone or beside something that is.
//
//////////////////////////////////////////////////////////////////////////
static void TestRockInSoil(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	CGroundEdges	cEdges;
	STurnedPattern	asRock[2];
	STurnedPattern	asWall[2];

	InitGrass(&cGrid, &cTable);
	asRock[0] = AddSolid(&cTable, FK_RockFace);
	asRock[1] = asRock[0];
	asWall[0] = AddSolid(&cTable, FK_Concrete);
	asWall[1] = asWall[0];
	cGrid.SetFoundation(8, 8, 2, asRock);
	cGrid.SetFoundation(20, 20, 2, asWall);
	cGrid.SetFoundation(20, 19, 2, asRock);
	cEdges.Init(&cGrid);
	AssertInt(GE_None, cEdges.Find(8, 8, 0));
	AssertInt(GE_None, cEdges.Find(8, 8, 1));
	AssertInt(GE_FarWall, cEdges.Find(20, 20, 1));
	AssertInt(GE_None, cEdges.Find(20, 19, 1));
	AssertBool(false, cEdges.IsNatural(-1, 8, GROUND_LOWEST - 4));
	cEdges.Kill();
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A cave that's a box has its far walls and its floor in what they're of, and not its near walls, its roof or any of the ground past them.  The
// grass over it isn't a cave, nor is a cellar with a wall round it.
//
//////////////////////////////////////////////////////////////////////////
static void TestCave(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	CGroundEdges	cEdges;
	EGroundEdge		eExpected;
	bool			bInX;
	bool			bInY;
	int32			iWrong;
	int32			iShown;
	int32			iLevel;
	int32			x;
	int32			y;

	//Six game cells each way and two levels high, with a level of ground over it, and one under it.
	InitGrass(&cGrid, &cTable);
	DigCave(&cGrid, SInt32Vec3(11 * PATTERN_SIZE, 11 * PATTERN_SIZE, GROUND_LOWEST - 2 * PATTERN_SIZE), SInt32Vec3(3 * PATTERN_SIZE, 3 * PATTERN_SIZE, PATTERN_SIZE), true);
	cEdges.Init(&cGrid);
	AssertInt(4, cGrid.GetGroundLevel(11, 11));
	AssertTrue(cEdges.IsHollow(11 * PATTERN_SIZE, 11 * PATTERN_SIZE, GROUND_LOWEST - 2 * PATTERN_SIZE));
	AssertFalse(cEdges.IsHollow(11 * PATTERN_SIZE, 11 * PATTERN_SIZE, GROUND_LOWEST - 1));
	AssertFalse(cEdges.IsHollow(11 * PATTERN_SIZE, 11 * PATTERN_SIZE, GROUND_LOWEST + PATTERN_SIZE));
	iWrong = 0;
	iShown = 0;
	for (y = 7; y <= 14; y++)
	{
		for (x = 7; x <= 14; x++)
		{
			for (iLevel = 0; iLevel < 4; iLevel++)
			{
				bInX = (x >= 8) && (x < 14);
				bInY = (y >= 8) && (y < 14);
				eExpected = GE_None;
				if ((iLevel == 1) || (iLevel == 2))
				{
					eExpected = (bInY && (x == 7)) || (bInX && (y == 7)) ? GE_FarWall : GE_None;
					eExpected = (bInY && (x == 14)) || (bInX && (y == 14)) ? GE_NearWall : eExpected;
					eExpected = (!bInX && !bInY) ? (((x == 14) && (y == 14)) ? GE_NearCorner : GE_FarCorner) : eExpected;
				}
				else if (bInX && bInY)
				{
					eExpected = (iLevel == 0) ? GE_Floor : GE_Roof;
				}
				iWrong += (cEdges.Find(x, y, iLevel) == eExpected) ? 0 : 1;
				iShown += cEdges.IsShown(x, y, iLevel) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertInt(6 * 6 + 2 * (6 + 6 + 3), iShown);
	cEdges.Kill();
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A whole city's canal: all of its bed, its west and north walls, and of its east and south ones none but where they turn.  Its
// water's top is a storey under its banks, which nothing else is.
//
//////////////////////////////////////////////////////////////////////////
static void TestCanalEdges(uint32 uiSeed, int32 iWidth, int32 iDepth)
{
	CCity			cCity;
	CCityLayout*	pcLayout;
	CCityGrid*		pcGrid;
	CGroundEdges	cEdges;
	SInt32Vec2		sStep;
	SInt32Vec2		sNext;
	bool			bWater;
	bool			bFar;
	bool			bNear;
	int32			iBed;
	int32			iBedShown;
	int32			iFar;
	int32			iFarShown;
	int32			iNear;
	int32			iNearShown;
	int32			iSunk;
	int32			iLevel;
	int32			iSide;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, uiSeed, iWidth, iDepth);
	pcLayout = cCity.GetLayout();
	pcGrid = cCity.GetGrid();
	cEdges.Init(pcGrid);
	iBed = 0;
	iBedShown = 0;
	iFar = 0;
	iFarShown = 0;
	iNear = 0;
	iNearShown = 0;
	iSunk = 0;
	for (y = 0; y < pcLayout->GetDepth(); y++)
	{
		for (x = 0; x < pcLayout->GetWidth(); x++)
		{
			bWater = IsCanalWater(pcLayout, x, y);
			iSunk += (cEdges.GetSunk(x, y) == (bWater ? LEVELS_IN_STOREY : 0)) ? 0 : 1;
			if (bWater || ((pcLayout->GetCell(x, y)->uiMarks & LAYOUT_WATER) != 0))
			{
				iBed++;
				iBedShown += cEdges.IsShown(x, y, 0) ? 1 : 0;
				continue;
			}
			bFar = false;
			bNear = false;
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				sNext.Init(x + sStep.x, y + sStep.y);
				bWater = pcLayout->IsInside(sNext.x, sNext.y) && (IsCanalWater(pcLayout, sNext.x, sNext.y) || ((pcLayout->GetCell(sNext.x, sNext.y)->uiMarks & LAYOUT_WATER) != 0));
				bFar = bFar || (bWater && IsSeenSide(iSide));
				bNear = bNear || (bWater && !IsSeenSide(iSide));
			}
			for (iLevel = 0; (bFar != bNear) && (iLevel < CANAL_UNDER); iLevel++)
			{
				iFar += bFar ? 1 : 0;
				iNear += bNear ? 1 : 0;
				iFarShown += (bFar && cEdges.IsShown(x, y, iLevel)) ? 1 : 0;
				iNearShown += (bNear && cEdges.IsShown(x, y, iLevel)) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iSunk);
	AssertTrue(iBed > 100);
	AssertInt(iBed, iBedShown);
	AssertTrue((iFar > 50) && (iNear > 50));
	AssertInt(iFar, iFarShown);
	AssertTrue(iNearShown * 100 < iNear);
	cEdges.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroundEdges(void)
{
	BeginTests();
	ObjectsInit();

	TestTrough();
	TestCorners();
	TestRockInSoil();
	TestCave();
	TestCanalEdges(1, 512, 512);

	ObjectsKill();
	TestStatistics();
}
