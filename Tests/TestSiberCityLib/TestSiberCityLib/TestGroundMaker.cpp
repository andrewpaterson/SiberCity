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
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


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
	STurnedPattern	asDeep[GROUND_LEVELS_MOST];
	int32			i;

	cTable.Init();
	cGrid.Init(16, 16, &cTable);
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 2, FK_PavingSlab);
	sGround = cTable.Add(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 8, FK_RetainingWall);
	asWall[1] = cTable.Add(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 8, FK_RockFace);
	asWall[0] = cTable.Add(&sPattern);

	//As deep as it goes: eight storeys, and a storey under them, on the lowest ground.
	AssertInt(9 * LEVELS_IN_STOREY, GROUND_LEVELS_MOST);
	for (i = 0; i < GROUND_LEVELS_MOST; i++)
	{
		asDeep[i] = asWall[(i == 0) ? 0 : 1];
	}
	cGrid.SetColumn(5, 5, &sGround, 1);
	cGrid.SetGround(5, 5, GROUND_LOWEST, SLOPE_NORTH_WEST);
	cGrid.SetFoundation(5, 5, GROUND_LEVELS_MOST, asDeep);
	AssertInt(GROUND_LEVELS_MOST, cGrid.GetGroundLevel(5, 5));
	AssertInt(0, cGrid.GetBase(5, 5));
	AssertInt(GROUND_LOWEST, cGrid.GetGroundHeight(5, 5));
	AssertInt(SLOPE_NORTH_WEST, cGrid.GetSlope(5, 5));
	AssertInt(FK_RockFace, cGrid.GetKind(47, 47, 0));
	AssertInt(FK_RetainingWall, cGrid.GetKind(47, 47, GROUND_LOWEST - 1));
	AssertInt(FK_PavingSlab, cGrid.GetKind(47, 47, GROUND_LOWEST));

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

	//Only the levels that are all under the height that nothing's seen below are hidden.
	AssertInt(0, cGrid.GetHiddenLevels(3, 3));
	cGrid.SetHidden(11);
	AssertInt(0, cGrid.GetHiddenLevels(3, 3));
	cGrid.SetHidden(12);
	AssertInt(1, cGrid.GetHiddenLevels(3, 3));
	cGrid.SetHidden(20);
	AssertInt(2, cGrid.GetHiddenLevels(3, 3));
	cGrid.SetHidden(0);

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
	STestGround			sGround;
	CGroundMaker		cGround;
	SLayoutCell*		psCell;
	SLayoutLot*			psYard;
	SLayoutLot*			psNext;
	SStreetFeatures		sFeatures;
	size				ui;
	int32				aiSlopes[SLOPES];
	int32				iLowest;
	int32				iHighest;
	int32				iOtherSlopes;
	int32				iNotPlain;
	int32				iHoles;
	int32				iFoundations;
	int32				iHidden;
	int32				iDrop;
	int32				iSteps;
	int32				iBeside;
	int32				iColumns;
	int32				iWalls;
	int32				i;
	int32				x;
	int32				y;
	bool				bLevel;

	PlanTestCity(&sGround.cLayout, uiSeed);
	InitTestGround(&sGround);
	sGround.cStreets.Build();
	cGround.Init(&sGround.cLayout, &sGround.cStreets, &sGround.cGrid, uiSeed, CITY_RELIEF);

	cGround.Plan();
	AssertInt(CITY_RELIEF, cGround.GetGround()->GetRelief());
	AssertSize(0, cGround.NumMismatches());
	cGround.Make();

	memset(aiSlopes, 0, sizeof(aiSlopes));
	iLowest = 255;
	iHighest = 0;
	iNotPlain = 0;
	iHoles = 0;
	iFoundations = 0;
	iHidden = 0;
	for (y = 0; y < sGround.cLayout.GetDepth(); y++)
	{
		for (x = 0; x < sGround.cLayout.GetWidth(); x++)
		{
			psCell = sGround.cLayout.GetCell(x, y);
			iLowest = Lesser(iLowest, sGround.cGrid.GetGroundHeight(x, y));
			iHighest = Greater(iHighest, sGround.cGrid.GetGroundHeight(x, y));
			iFoundations += (sGround.cGrid.GetGroundLevel(x, y) > 0) ? 1 : 0;
			iHidden += (sGround.cGrid.GetHiddenLevels(x, y) <= sGround.cGrid.GetGroundLevel(x, y)) ? 0 : 1;	//Never the ground itself.
			aiSlopes[sGround.cGrid.GetSlope(x, y)]++;
			if (sGround.cGrid.GetSlope(x, y) != SLOPE_FLAT)
			{
				sGround.cStreets.GetFeatures(x, y, &sFeatures);
				iNotPlain += ((psCell->uiLot != CITY_NONE) || (sFeatures.uiThing != ST_None) || (sFeatures.uiLine == SL_Crossing)) ? 1 : 0;
			}

			//What a column has goes down at least to the next one's surface.
			iDrop = (x + 1 < sGround.cLayout.GetWidth()) ? sGround.cGrid.GetBase(x, y) - sGround.cGrid.GetGroundHeight(x + 1, y) : 0;
			iHoles += (iDrop > 1) ? 1 : 0;
			iDrop = (y + 1 < sGround.cLayout.GetDepth()) ? sGround.cGrid.GetBase(x, y) - sGround.cGrid.GetGroundHeight(x, y + 1) : 0;
			iHoles += (iDrop > 1) ? 1 : 0;
		}
	}
	AssertInt(GROUND_LOWEST + gasLineKinds[LK_Canal].iHeight, iLowest);
	AssertBool(true, iHighest <= GROUND_LOWEST + CITY_RELIEF);
	AssertBool(true, iHighest - iLowest >= CITY_RELIEF / 2);
	AssertInt(0, iNotPlain);
	AssertInt(0, iHoles);
	AssertBool(true, iFoundations > 0);
	AssertInt(0, iHidden);

	//The canal under its top, which is its lots' own and not the ground's.
	AssertInt(0, CountCanalFaults(&sGround.cLayout, &sGround.cGrid, CANAL_SURFACE, &iColumns, &iWalls));
	AssertBool(true, iColumns > 1000 * PATTERN_SIZE * PATTERN_SIZE);
	AssertBool(true, iWalls > 500);

	//Only up towards a side.
	iOtherSlopes = 0;
	for (i = 1; i < SLOPES; i++)
	{
		iOtherSlopes += ((i == 3) || (i == 6) || (i == 12) || (i == 9)) ? 0 : aiSlopes[i];
	}
	AssertInt(0, iOtherSlopes);
	AssertBool(true, (aiSlopes[3] > 0) && (aiSlopes[6] > 0) && (aiSlopes[12] > 0) && (aiSlopes[9] > 0));

	//No lot slopes, and every one's door is within a step of the pavement before it.
	for (ui = 0; ui < sGround.cLayout.GetLots()->NumElements(); ui++)
	{
		SLayoutLot*	psLot = sGround.cLayout.GetLots()->Get(ui);
		SInt32Vec2	sStep = GetSideStep(psLot->eFront);

		x = psLot->cRect.GetLeft() + ((sStep.x == 0) ? psLot->cRect.GetWidth() / 2 : ((sStep.x > 0) ? psLot->cRect.GetWidth() : -1));
		y = psLot->cRect.GetTop() + ((sStep.y == 0) ? psLot->cRect.GetHeight() / 2 : ((sStep.y > 0) ? psLot->cRect.GetHeight() : -1));
		if (sGround.cLayout.IsInside(x, y) && (psLot->eFrontRoad != CG_Max) && (!IsLineUse(psLot->eUse) || (psLot->eUse == LU_Arch)))
		{
			iDrop = cGround.GetLotHeight(ui) - sGround.cGrid.GetGroundHeight(x, y);
			iHoles += ((iDrop < 0) || (iDrop > 1)) ? 1 : 0;
		}
	}
	AssertInt(0, iHoles);

	//A yard with no road is at the height of one with a road that it shares a side with.
	iSteps = 0;
	for (ui = 0; ui < sGround.cLayout.GetLots()->NumElements(); ui++)
	{
		psYard = sGround.cLayout.GetLots()->Get(ui);
		iBeside = 0;
		bLevel = false;
		for (i = 0; (psYard->eFrontRoad == CG_Max) && (i < 2 * (psYard->cRect.GetWidth() + psYard->cRect.GetHeight())); i++)
		{
			if (i < 2 * psYard->cRect.GetWidth())
			{
				x = psYard->cRect.GetLeft() + i / 2;
				y = ((i & 1) == 0) ? psYard->cRect.GetTop() - 1 : psYard->cRect.GetBottom();
			}
			else
			{
				x = ((i & 1) == 0) ? psYard->cRect.GetLeft() - 1 : psYard->cRect.GetRight();
				y = psYard->cRect.GetTop() + (i - 2 * psYard->cRect.GetWidth()) / 2;
			}
			psNext = sGround.cLayout.GetLotAt(x, y);
			if ((psNext != NULL) && (psNext->eUse == LU_Yard) && (psNext->eFrontRoad != CG_Max))
			{
				iBeside++;
				bLevel = bLevel || (cGround.GetLotHeight(ui) == cGround.GetLotHeight(sGround.cLayout.GetCell(x, y)->uiLot));
			}
		}
		iSteps += ((iBeside > 0) && !bLevel) ? 1 : 0;
	}
	AssertInt(0, iSteps);

	cGround.Kill();
	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroundFlat(void)
{
	CCity		cCity;
	int32		iWrong;
	int32		x;
	int32		y;

	cCity.Init();
	MakeCity(&cCity, 5, 192, 192, 0);
	iWrong = 0;
	for (y = 0; y < 192; y++)
	{
		for (x = 0; x < 192; x++)
		{
			iWrong += ((cCity.GetGrid()->GetBase(x, y) == GROUND_LOWEST) && (cCity.GetGrid()->GetSlope(x, y) == SLOPE_FLAT) && (cCity.GetGrid()->GetGroundLevel(x, y) == 0)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, cCity.GetRelief());
	cCity.Kill();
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

