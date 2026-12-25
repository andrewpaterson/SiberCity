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
#include <string.h>
#include "SiberCityLib/BuildingBuilder.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/GroundMaker.h"
#include "SiberCityLib/LinePlanner.h"
#include "TestLib/Assert.h"


void MakeTestCity(CCityLayout* pcLayout, uint32 uiSeed);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroundFoundation(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	SFinePattern	sPattern;
	STurnedPattern	sGround;
	STurnedPattern	asWall[2];

	cTable.Init();
	cGrid.Init(16, 16, &cTable);
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 2, FK_PavingSlab);
	sGround = cTable.Add(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 8, FK_RetainingWall);
	asWall[1] = cTable.Add(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 8, FK_RockFace);
	asWall[0] = cTable.Add(&sPattern);

	cGrid.SetColumn(3, 3, &sGround, 1);
	cGrid.SetGround(3, 3, 20, SLOPE_NORTH_WEST | SLOPE_NORTH_EAST);
	cGrid.SetFoundation(3, 3, 2, asWall);
	AssertInt(3, cGrid.GetLevels(3, 3));
	AssertInt(2, cGrid.GetGroundLevel(3, 3));
	AssertInt(4, cGrid.GetBase(3, 3));
	AssertInt(20, cGrid.GetGroundHeight(3, 3));
	AssertInt(SLOPE_NORTH_WEST | SLOPE_NORTH_EAST, cGrid.GetSlope(3, 3));
	AssertInt(21, GetCornerHeight(cGrid.GetColumn(3, 3), 0));
	AssertInt(20, GetCornerHeight(cGrid.GetColumn(3, 3), 2));

	//At its south, where the ground is lowest.
	AssertInt(FK_Air, cGrid.GetKind(28, 31, 22));
	AssertInt(FK_PavingSlab, cGrid.GetKind(28, 31, 21));
	AssertInt(FK_PavingSlab, cGrid.GetKind(28, 31, 20));
	AssertInt(FK_RetainingWall, cGrid.GetKind(28, 31, 19));
	AssertInt(FK_RetainingWall, cGrid.GetKind(28, 31, 12));
	AssertInt(FK_RockFace, cGrid.GetKind(28, 31, 11));
	AssertInt(FK_RockFace, cGrid.GetKind(28, 31, 4));
	AssertInt(FK_Earth, cGrid.GetKind(28, 31, 3));

	//Its neighbour with no foundation is at another level of the column.
	cGrid.SetColumn(4, 3, &sGround, 1);
	AssertInt(sGround.uiPattern, cGrid.GetNeighbour(3, 3, 2, CS_East).uiPattern);
	AssertInt(sGround.uiPattern, cGrid.GetNeighbour(4, 3, 0, CS_West).uiPattern);

	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroundOfCity(uint32 uiSeed)
{
	CCityLayout			cLayout;
	CCityGrid			cGrid;
	CPatternTable		cTable;
	CStreetBuilder		cStreets;
	CGroundMaker		cGround;
	SLayoutCell*		psCell;
	SStreetFeatures		sFeatures;
	size				ui;
	int32				aiSlopes[SLOPES];
	int32				iLowest;
	int32				iHighest;
	int32				iOtherSlopes;
	int32				iNotPlain;
	int32				iOnSlips;
	int32				iHoles;
	int32				iFoundations;
	int32				iDrop;
	int32				i;
	int32				x;
	int32				y;

	MakeTestCity(&cLayout, uiSeed);
	cTable.Init();
	cGrid.Init(cLayout.GetWidth(), cLayout.GetDepth(), &cTable);
	cStreets.Init(&cLayout, &cGrid);
	cStreets.Build();
	cGround.Init(&cLayout, &cStreets, &cGrid, uiSeed, CITY_RELIEF);

	AssertBool(true, cGround.Plan());
	AssertInt(CITY_RELIEF, cGround.GetRelief());
	AssertSize(0, cGround.NumMismatches());
	cGround.Make();

	memset(aiSlopes, 0, sizeof(aiSlopes));
	iLowest = 255;
	iHighest = 0;
	iNotPlain = 0;
	iOnSlips = 0;
	iHoles = 0;
	iFoundations = 0;
	for (y = 0; y < cLayout.GetDepth(); y++)
	{
		for (x = 0; x < cLayout.GetWidth(); x++)
		{
			psCell = cLayout.GetCell(x, y);
			iLowest = Lesser(iLowest, cGrid.GetGroundHeight(x, y));
			iHighest = Greater(iHighest, cGrid.GetGroundHeight(x, y));
			iFoundations += (cGrid.GetGroundLevel(x, y) > 0) ? 1 : 0;
			aiSlopes[cGrid.GetSlope(x, y)]++;
			if ((psCell->uiLot != CITY_NONE) && (cLayout.GetLots()->Get(psCell->uiLot)->eUse == LU_Slip))
			{
				iOnSlips += (cGrid.GetSlope(x, y) != SLOPE_FLAT) ? 1 : 0;
			}
			else if (cGrid.GetSlope(x, y) != SLOPE_FLAT)
			{
				cStreets.GetFeatures(x, y, &sFeatures);
				iNotPlain += ((psCell->uiLot != CITY_NONE) || (sFeatures.uiThing != ST_None) || (sFeatures.uiLine == SL_Crossing)) ? 1 : 0;
			}

			//What a column has goes down at least to the next one's surface.
			iDrop = (x + 1 < cLayout.GetWidth()) ? cGrid.GetBase(x, y) - cGrid.GetGroundHeight(x + 1, y) : 0;
			iHoles += (iDrop > 1) ? 1 : 0;
			iDrop = (y + 1 < cLayout.GetDepth()) ? cGrid.GetBase(x, y) - cGrid.GetGroundHeight(x, y + 1) : 0;
			iHoles += (iDrop > 1) ? 1 : 0;
		}
	}
	AssertInt(GROUND_LOWEST + gasLineKinds[LK_Canal].iHeight, iLowest);
	AssertBool(true, iHighest <= GROUND_LOWEST + CITY_RELIEF);
	AssertBool(true, iHighest - iLowest >= CITY_RELIEF / 2);
	AssertInt(0, iNotPlain);
	AssertInt(8 * SLIP_WIDTH * gasLineKinds[LK_Motorway].iHeight, iOnSlips);
	AssertInt(0, iHoles);
	AssertBool(true, iFoundations > 0);

	//Only up towards a side.
	iOtherSlopes = 0;
	for (i = 1; i < SLOPES; i++)
	{
		iOtherSlopes += ((i == 3) || (i == 6) || (i == 12) || (i == 9)) ? 0 : aiSlopes[i];
	}
	AssertInt(0, iOtherSlopes);
	AssertBool(true, (aiSlopes[3] > 0) && (aiSlopes[6] > 0) && (aiSlopes[12] > 0) && (aiSlopes[9] > 0));

	//The motorway's slip roads are the only lots that slope, and every other's door is within a step of the pavement before it.
	for (ui = 0; ui < cLayout.GetLots()->NumElements(); ui++)
	{
		SLayoutLot*	psLot = cLayout.GetLots()->Get(ui);
		SInt32Vec2	sStep = GetSideStep(psLot->eFront);

		x = psLot->cRect.GetLeft() + ((sStep.x == 0) ? psLot->cRect.GetWidth() / 2 : ((sStep.x > 0) ? psLot->cRect.GetWidth() : -1));
		y = psLot->cRect.GetTop() + ((sStep.y == 0) ? psLot->cRect.GetHeight() / 2 : ((sStep.y > 0) ? psLot->cRect.GetHeight() : -1));
		if (cLayout.IsInside(x, y) && (psLot->eFrontRoad != CG_Max) && (!IsLineUse(psLot->eUse) || (psLot->eUse == LU_Arch)))
		{
			iDrop = cGround.GetLotHeight(ui) - cGrid.GetGroundHeight(x, y);
			iHoles += ((iDrop < 0) || (iDrop > 1)) ? 1 : 0;
		}
	}
	AssertInt(0, iHoles);

	cGround.Kill();
	cStreets.Kill();
	cGrid.Kill();
	cTable.Kill();
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroundFlat(void)
{
	CCityMaker	cMaker;
	int32		iWrong;
	int32		x;
	int32		y;

	cMaker.Init();
	cMaker.Make(5, 192, 192, 0);
	iWrong = 0;
	for (y = 0; y < 192; y++)
	{
		for (x = 0; x < 192; x++)
		{
			iWrong += ((cMaker.mcGrid.GetBase(x, y) == GROUND_LOWEST) && (cMaker.mcGrid.GetSlope(x, y) == SLOPE_FLAT) && (cMaker.mcGrid.GetGroundLevel(x, y) == 0)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, cMaker.miRelief);
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroundMaker(void)
{
	BeginTests();

	TestGroundFoundation();
	TestGroundOfCity(1);
	TestGroundOfCity(2);
	TestGroundOfCity(3);
	TestGroundFlat();

	TestStatistics();
}

