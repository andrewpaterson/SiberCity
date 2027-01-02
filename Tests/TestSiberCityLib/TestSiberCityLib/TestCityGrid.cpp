/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/StdRandom.h"
#include "SiberCityLib/CityGrid.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Three patterns: a floor, a wall along the north, and a block of brick.
//
//////////////////////////////////////////////////////////////////////////
void MakeTestPatterns(CPatternTable* pcTable, STurnedPattern* psFloor, STurnedPattern* psWall, STurnedPattern* psBlock)
{
	SFinePattern	sPattern;

	pcTable->Init();
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 1, FK_FloorSlab);
	*psFloor = pcTable->Add(&sPattern);
	FillPattern(&sPattern, 0, 0, 1, 8, 1, 8, FK_Brick);
	*psWall = pcTable->Add(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 8, FK_Brick);
	*psBlock = pcTable->Add(&sPattern);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityGridColumns(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	STurnedPattern	sFloor;
	STurnedPattern	sWall;
	STurnedPattern	sBlock;
	STurnedPattern	asLevels[6];

	AssertSize(4, sizeof(SCityRun));
	AssertSize(6, sizeof(SCityColumn));
	AssertSize(1542, sizeof(SCityRegionColumns));

	MakeTestPatterns(&cTable, &sFloor, &sWall, &sBlock);
	cGrid.Init(40, 20, &cTable);
	AssertInt(48, cGrid.GetWidth());
	AssertInt(32, cGrid.GetDepth());
	AssertSize(6, cGrid.NumRegions());
	AssertInt(0, cGrid.GetLevels(39, 19));
	AssertInt(PATTERN_AIR, cGrid.GetPattern(39, 19, 0).uiPattern);

	asLevels[0] = sFloor;
	asLevels[1] = sWall;
	asLevels[2] = sWall;
	asLevels[3] = sWall;
	asLevels[4] = cTable.Add(cTable.Get(PATTERN_AIR));
	asLevels[5] = asLevels[4];
	cGrid.SetColumn(20, 3, asLevels, 6);
	AssertInt(4, cGrid.GetLevels(20, 3));
	AssertSize(2, cGrid.NumRuns());
	AssertInt(sFloor.uiPattern, cGrid.GetPattern(20, 3, 0).uiPattern);
	AssertInt(sWall.uiPattern, cGrid.GetPattern(20, 3, 3).uiPattern);
	AssertInt(PATTERN_AIR, cGrid.GetPattern(20, 3, 4).uiPattern);
	AssertInt(0, cGrid.GetLevels(21, 3));
	AssertInt(0, cGrid.GetLevels(19, 3));

	//One level in the middle splits a run in three.
	cGrid.SetPattern(20, 3, 2, sBlock);
	AssertSize(4, cGrid.NumRuns());
	AssertInt(sWall.uiPattern, cGrid.GetPattern(20, 3, 1).uiPattern);
	AssertInt(sBlock.uiPattern, cGrid.GetPattern(20, 3, 2).uiPattern);
	AssertInt(sWall.uiPattern, cGrid.GetPattern(20, 3, 3).uiPattern);
	cGrid.SetPattern(20, 3, 2, sWall);
	AssertSize(2, cGrid.NumRuns());

	//One above the top has air under it.
	cGrid.SetPattern(20, 3, 6, sBlock);
	AssertInt(7, cGrid.GetLevels(20, 3));
	AssertInt(PATTERN_AIR, cGrid.GetPattern(20, 3, 5).uiPattern);

	AssertInt(sWall.uiPattern, cGrid.GetNeighbour(19, 3, 1, CS_East).uiPattern);
	AssertInt(sWall.uiPattern, cGrid.GetNeighbour(20, 4, 1, CS_North).uiPattern);
	AssertInt(PATTERN_AIR, cGrid.GetNeighbour(0, 0, 0, CS_West).uiPattern);

	cGrid.SetColumn(20, 3, asLevels, 0);
	AssertSize(0, cGrid.NumRuns());
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Levels set anywhere in any order, against an array of them all.
//
//////////////////////////////////////////////////////////////////////////
void TestCityGridAgainstArray(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	CRandom			cRandom;
	STurnedPattern	asPatterns[4];
	STurnedPattern	sPattern;
	int32			aiExpected[32][16][6];
	int32			iWrong;
	int32			i;
	int32			x;
	int32			y;
	int32			z;

	MakeTestPatterns(&cTable, &asPatterns[1], &asPatterns[2], &asPatterns[3]);
	asPatterns[0] = cTable.Add(cTable.Get(PATTERN_AIR));
	cGrid.Init(32, 16, &cTable);
	cRandom.Init(11);
	for (i = 0; i < 32 * 16 * 6; i++)
	{
		aiExpected[i / 96][(i / 6) % 16][i % 6] = 0;
	}

	for (i = 0; i < 6000; i++)
	{
		x = cRandom.Next(0, 31);
		y = cRandom.Next(0, 15);
		z = cRandom.Next(0, 5);
		sPattern = asPatterns[cRandom.Next(0, 3)];
		sPattern.uiTurn = (sPattern.uiPattern == asPatterns[2].uiPattern) ? (uint8)cRandom.Next(0, 3) : 0;
		cGrid.SetPattern(x, y, z, sPattern);
		aiExpected[x][y][z] = sPattern.uiPattern * 4 + sPattern.uiTurn;
	}

	iWrong = 0;
	for (i = 0; i < 32 * 16 * 6; i++)
	{
		sPattern = cGrid.GetPattern(i / 96, (i / 6) % 16, i % 6);
		iWrong += (sPattern.uiPattern * 4 + sPattern.uiTurn != aiExpected[i / 96][(i / 6) % 16][i % 6]) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	cRandom.Kill();
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityGridKinds(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	STurnedPattern	sFloor;
	STurnedPattern	sWall;
	STurnedPattern	sBlock;

	MakeTestPatterns(&cTable, &sFloor, &sWall, &sBlock);
	cGrid.Init(16, 16, &cTable);
	sWall.uiTurn = 1;
	cGrid.SetPattern(3, 4, 0, sWall);
	cGrid.SetPattern(3, 4, 1, sWall);

	//The wall is on the east.
	AssertInt(FK_Brick, cGrid.GetKind(3 * 8 + 7, 4 * 8 + 3, 5));
	AssertInt(FK_Air, cGrid.GetKind(3 * 8 + 6, 4 * 8 + 3, 5));
	AssertInt(FK_FloorSlab, cGrid.GetKind(3 * 8 + 6, 4 * 8 + 3, 8));
	AssertInt(FK_Air, cGrid.GetKind(3 * 8 + 7, 4 * 8 + 3, 16));
	AssertInt(FK_Earth, cGrid.GetKind(3 * 8 + 7, 4 * 8 + 3, -1));
	AssertInt(FK_Air, cGrid.GetKind(-1, 0, 0));

	//On ground two steps up, sloping up to the east.
	cGrid.SetGround(3, 4, 2, SLOPE_NORTH_EAST | SLOPE_SOUTH_EAST);
	AssertInt(2, cGrid.GetBase(3, 4));
	AssertInt(FK_Earth, cGrid.GetKind(3 * 8, 4 * 8, 1));
	AssertInt(FK_FloorSlab, cGrid.GetKind(3 * 8, 4 * 8, 2));
	AssertInt(FK_Air, cGrid.GetKind(3 * 8, 4 * 8, 3));
	AssertInt(FK_Earth, cGrid.GetKind(3 * 8 + 6, 4 * 8, 2));
	AssertInt(FK_FloorSlab, cGrid.GetKind(3 * 8 + 6, 4 * 8, 3));

	//And as much higher as a byte can't say.
	cGrid.SetGround(3, 4, 2002, SLOPE_NORTH_EAST | SLOPE_SOUTH_EAST);
	AssertInt(2002, cGrid.GetBase(3, 4));
	AssertInt(2002, cGrid.GetGroundHeight(3, 4));
	AssertInt(2003, GetCornerHeight(cGrid.GetColumn(3, 4), 1));
	AssertInt(FK_Earth, cGrid.GetKind(3 * 8, 4 * 8, 2001));
	AssertInt(FK_FloorSlab, cGrid.GetKind(3 * 8, 4 * 8, 2002));
	AssertInt(FK_Air, cGrid.GetKind(3 * 8, 4 * 8, 2003));
	AssertInt(FK_FloorSlab, cGrid.GetKind(3 * 8 + 6, 4 * 8, 2003));
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroundRise(void)
{
	SCityColumn		sColumn;
	uint8			uiSlope;
	uint8			uiCorner;
	int32			i;

	//At the corners it's what the corners are.
	for (uiSlope = 0; uiSlope < SLOPES; uiSlope++)
	{
		sColumn.uiBase = 5;
		sColumn.uiSlope = uiSlope;
		sColumn.uiUnder = 0;
		for (uiCorner = 0; uiCorner < 4; uiCorner++)
		{
			i = ((uiCorner == 1) || (uiCorner == 2)) ? 16 : 0;
			AssertInt(((uiSlope >> uiCorner) & 1) * 16, GetGroundRise(uiSlope, (uint8)i, (uiCorner >= 2) ? 16 : 0));
			AssertInt(5 + ((uiSlope >> uiCorner) & 1), GetCornerHeight(&sColumn, uiCorner));
		}
	}

	//An even slope up to the south.
	for (i = 0; i <= 16; i++)
	{
		AssertInt(i, GetGroundRise(SLOPE_SOUTH_EAST | SLOPE_SOUTH_WEST, 3, (uint8)i));
	}

	//One corner raised: the other half stays flat.
	AssertInt(0, GetGroundRise(SLOPE_NORTH_EAST, 4, 12));
	AssertInt(8, GetGroundRise(SLOPE_NORTH_EAST, 12, 4));
	AssertInt(0, GetGroundRise(SLOPE_NORTH_WEST, 12, 12));
	AssertInt(8, GetGroundRise(SLOPE_NORTH_WEST, 4, 4));
	AssertInt(16, GetGroundRise(SLOPES - 1, 7, 9));
	AssertInt(0, GetWholeRise(7));
	AssertInt(1, GetWholeRise(8));
	AssertInt(1, GetWholeRise(GROUND_RISE_PARTS));
}


//////////////////////////////////////////////////////////////////////////
//
// Someone on the pavement behind a block, and in front of it.
//
//////////////////////////////////////////////////////////////////////////
void TestCityGridInFront(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	STurnedPattern	sFloor;
	STurnedPattern	sWall;
	STurnedPattern	sBlock;
	SInt32Vec3		sPlace;
	SInt32Vec3		sFound;
	int32			x;
	int32			y;

	MakeTestPatterns(&cTable, &sFloor, &sWall, &sBlock);
	cGrid.Init(16, 16, &cTable);
	for (y = 0; y < 16; y++)
	{
		for (x = 0; x < 16; x++)
		{
			cGrid.SetPattern(x, y, 0, sFloor);
		}
	}
	cGrid.SetPattern(6, 6, 0, sBlock);
	cGrid.SetPattern(6, 6, 1, sBlock);

	//Just behind it, up to nearly its height.
	sPlace.Init(5 * 8 + 6, 5 * 8 + 6, 1);
	AssertTrue(cGrid.GetInFront(sPlace, &sFound));
	AssertInt(6 * 8, sFound.x);
	AssertInt(6 * 8, sFound.y);
	AssertTrue((sFound.z >= 1) && (sFound.z < 16));
	sPlace.z = 13;
	AssertTrue(cGrid.GetInFront(sPlace, &sFound));
	sPlace.z = 16;
	AssertFalse(cGrid.GetInFront(sPlace, &sFound));

	//Too far behind it to be hidden at that height, in front of it, and beside it.
	sPlace.Init(2 * 8, 2 * 8, 1);
	AssertFalse(cGrid.GetInFront(sPlace, &sFound));
	sPlace.Init(7 * 8, 7 * 8, 1);
	AssertFalse(cGrid.GetInFront(sPlace, &sFound));
	sPlace.Init(3 * 8, 6 * 8, 1);
	AssertFalse(cGrid.GetInFront(sPlace, &sFound));
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityGrid(void)
{
	BeginTests();

	TestCityGridColumns();
	TestCityGridAgainstArray();
	TestGroundRise();
	TestCityGridKinds();
	TestCityGridInFront();

	TestStatistics();
}

