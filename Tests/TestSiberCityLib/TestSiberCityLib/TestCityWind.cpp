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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/CityWind.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_WIND_WIDTH		96
#define TEST_WIND_DEPTH		64
#define TEST_WIND_BUILDING	8			//Levels.
#define TEST_WIND_DECK		5			//The level it's at.
#define TEST_WIND_PILLAR	74			//The game cell it's in.
#define TEST_WIND_PILLAR_Y	20


//////////////////////////////////////////////////////////////////////////
//
// A city of bare ground with one building, with rooms and no way in, and something raised over all of the ground's depth, on a
// pillar.
//
//////////////////////////////////////////////////////////////////////////
static void InitWindGround(CPatternTable* pcTable, CCityGrid* pcGrid)
{
	STurnedPattern	asLevels[TEST_WIND_BUILDING];
	SFinePattern	sPattern;
	STurnedPattern	sWall;
	STurnedPattern	sAir;
	STurnedPattern	sPillar;
	int32			x;
	int32			y;
	int32			i;
	bool			bEdge;

	pcTable->Init();
	pcGrid->Init(TEST_WIND_WIDTH, TEST_WIND_DEPTH, pcTable);
	FillTestGround(pcGrid);
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 8, FK_Concrete);
	sWall = pcTable->Add(&sPattern);
	ClearPattern(&sPattern);
	sAir = pcTable->Add(&sPattern);
	FillPattern(&sPattern, 3, 3, 0, 5, 5, 8, FK_Concrete);
	sPillar = pcTable->Add(&sPattern);

	for (y = 24; y < 40; y++)
	{
		for (x = 32; x < 48; x++)
		{
			bEdge = (x == 32) || (x == 47) || (y == 24) || (y == 39);
			for (i = 0; i < TEST_WIND_BUILDING; i++)
			{
				asLevels[i] = ((i == 0) || (i == TEST_WIND_BUILDING - 1) || bEdge) ? sWall : sAir;
			}
			pcGrid->SetColumn(x, y, asLevels, TEST_WIND_BUILDING);
			pcGrid->SetGround(x, y, 10, SLOPE_FLAT);
		}
	}
	for (y = 0; y < TEST_WIND_DEPTH; y++)
	{
		for (x = 72; x < 76; x++)
		{
			for (i = 0; i <= TEST_WIND_DECK; i++)
			{
				asLevels[i] = ((i == 0) || (i == TEST_WIND_DECK)) ? sWall : sAir;
			}
			for (i = 1; (i < TEST_WIND_DECK) && (x == TEST_WIND_PILLAR) && (y == TEST_WIND_PILLAR_Y); i++)
			{
				asLevels[i] = sPillar;
			}
			pcGrid->SetColumn(x, y, asLevels, TEST_WIND_DECK + 1);
			pcGrid->SetGround(x, y, 10, SLOPE_FLAT);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of a game cell, so many fine cells over its street.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetWindSpeed(CCityWind* pcWind, CCityGrid* pcGrid, int32 x, int32 y, int32 iHigh, int64 iMilliseconds)
{
	SFloat32Vec2	sWind;

	sWind = pcWind->GetWind(SInt32Vec3(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, pcGrid->GetGroundHeight(x, y) + iHigh), iMilliseconds);
	return sqrtf(sWind.x * sWind.x + sWind.y * sWind.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Half a minute of it, as gusts come and go.
//
//////////////////////////////////////////////////////////////////////////
void TestCityWindPlaces(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	CCityWind		cWind;
	SFloat32Vec2	sOpen;
	float32			fBefore;
	float32			fBehind;
	float32			fBeside;
	float32			fDeck;
	int64			iTime;

	InitWindGround(&cTable, &cGrid);
	cWind.Init(&cGrid);
	AssertTrue(cWind.IsStreet(10, 32));
	AssertTrue(cWind.IsStreet(73, 32));
	AssertTrue(cWind.IsStreet(TEST_WIND_PILLAR, TEST_WIND_PILLAR_Y));
	AssertFalse(cWind.IsStreet(32, 24));
	AssertFalse(cWind.IsStreet(40, 32));
	AssertTrue(cWind.IsStreet(-1, 32));

	fBefore = 0.0f;
	fBehind = 0.0f;
	fBeside = 0.0f;
	fDeck = 0.0f;
	for (iTime = 0; iTime < 30000; iTime += 500)
	{
		cWind.MoveTo(iTime);
		fBefore += GetWindSpeed(&cWind, &cGrid, 12, 32, 8, iTime);
		fBehind += GetWindSpeed(&cWind, &cGrid, 50, 32, 8, iTime);
		fBeside += GetWindSpeed(&cWind, &cGrid, 40, 20, 8, iTime);
		fDeck += GetWindSpeed(&cWind, &cGrid, 74, 32, 8, iTime);
		AssertFloat(0.0f, GetWindSpeed(&cWind, &cGrid, 40, 32, 12, iTime), 6);

		sOpen = GetOpenWind((40 * PATTERN_SIZE + 4) * FINE_CELL_METRES, (32 * PATTERN_SIZE + 4) * FINE_CELL_METRES, iTime);
		AssertFloat(sqrtf(sOpen.x * sOpen.x + sOpen.y * sOpen.y), GetWindSpeed(&cWind, &cGrid, 40, 32, TEST_WIND_BUILDING * PATTERN_SIZE, iTime), 4);
		sOpen = GetOpenWind((12 * PATTERN_SIZE + 4) * FINE_CELL_METRES, (32 * PATTERN_SIZE + 4) * FINE_CELL_METRES, iTime);
		AssertFloat(sqrtf(sOpen.x * sOpen.x + sOpen.y * sOpen.y), GetWindSpeed(&cWind, &cGrid, 12, 32, 200, iTime), 4);
	}
	AssertTrue(fBeside > fBefore);
	AssertTrue(fBehind < fBefore * 0.5f);
	AssertTrue(fDeck > fBefore * 0.5f);
	cWind.Kill();
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Gusts blow in the open street too, and not only over the roofs.
//
//////////////////////////////////////////////////////////////////////////
void TestCityWindGusts(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	CCityWind		cWind;
	SFloat32Vec2	sWind;
	SFloat32Vec2	sOpen;
	float32			fSpeed;
	float32			fLeast;
	float32			fMost;
	int64			iTime;

	cTable.Init();
	cGrid.Init(TEST_WIND_WIDTH, TEST_WIND_DEPTH, &cTable);
	FillTestGround(&cGrid);
	cWind.Init(&cGrid);
	fLeast = 100.0f;
	fMost = 0.0f;
	for (iTime = 0; iTime < 60000; iTime += 250)
	{
		cWind.MoveTo(iTime);
		sWind = cWind.GetStreetWind(48.0f, 32.0f, iTime);
		sOpen = GetOpenWind(48.0f * CELL_METRES, 32.0f * CELL_METRES, iTime);
		AssertTrue(fabsf(sWind.x - sOpen.x) < 1.5f);
		AssertTrue(fabsf(sWind.y - sOpen.y) < 1.5f);
		fSpeed = sqrtf(sWind.x * sWind.x + sWind.y * sWind.y);
		fLeast = fminf(fLeast, fSpeed);
		fMost = fmaxf(fMost, fSpeed);
	}
	AssertTrue(fLeast < 3.0f);
	AssertTrue(fMost > 7.0f);
	cWind.Kill();
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// It's the same however often it's moved on, and what it was a few seconds ago is still what it was then.
//
//////////////////////////////////////////////////////////////////////////
void TestCityWindTimes(void)
{
	CPatternTable			cTable;
	CCityGrid				cGrid;
	CCityWind				cOften;
	CCityWind				cSeldom;
	CArrayTemplate<float32>	afThen;
	float32					fSpeed;
	int64					iTime;

	InitWindGround(&cTable, &cGrid);
	cOften.Init(&cGrid);
	cSeldom.Init(&cGrid);
	afThen.Init();
	for (iTime = 0; iTime <= 8000; iTime += 50)
	{
		cOften.MoveTo(iTime);
		if (iTime % 1000 == 0)
		{
			cSeldom.MoveTo(iTime);
		}
		fSpeed = GetWindSpeed(&cOften, &cGrid, 52, 28, 8, iTime);
		afThen.Add(&fSpeed);
	}
	for (iTime = 0; iTime <= 8000; iTime += 50)
	{
		AssertFloat(*afThen.Get((size)(iTime / 50)), GetWindSpeed(&cOften, &cGrid, 52, 28, 8, iTime), 6);
		AssertFloat(*afThen.Get((size)(iTime / 50)), GetWindSpeed(&cSeldom, &cGrid, 52, 28, 8, iTime), 6);
	}
	AssertTrue(GetWindSpeed(&cOften, &cGrid, 12, 32, 8, -1500) > 0.0f);
	afThen.Kill();
	cSeldom.Kill();
	cOften.Kill();
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// After an hour that nobody asked about it goes on from where it was.
//
//////////////////////////////////////////////////////////////////////////
void TestCityWindLate(void)
{
	CPatternTable	cTable;
	CCityGrid		cGrid;
	CCityWind		cWind;

	InitWindGround(&cTable, &cGrid);
	cWind.Init(&cGrid);
	cWind.MoveTo(1000);
	AssertInt(0, cWind.GetDue(1000));
	AssertInt(1, cWind.GetDue(1200));
	AssertInt(10, cWind.GetDue(3601000));
	cWind.MoveTo(3601000);
	AssertInt(0, cWind.GetDue(3601000));
	AssertInt(2, cWind.GetDue(3601400));
	AssertTrue(GetWindSpeed(&cWind, &cGrid, 12, 32, 8, 3601000) > 0.0f);
	cWind.Kill();
	cGrid.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// None of a city's rooms are street, and somebody can stand in the wind in most of it.
//
//////////////////////////////////////////////////////////////////////////
void TestCityWindRooms(void)
{
	CCity		cCity;
	CCityWind	cWind;
	int32		x;
	int32		y;
	int32		iRooms;
	int32		iIn;
	int32		iStreets;

	cCity.Init();
	MakeCity(&cCity, 4, 128, 128);
	cWind.Init(cCity.GetGrid());
	iRooms = 0;
	iIn = 0;
	iStreets = 0;
	for (y = 0; y < 128; y++)
	{
		for (x = 0; x < 128; x++)
		{
			iStreets += cWind.IsStreet(x, y) ? 1 : 0;
			if (cCity.GetRooms()->GetKind(x, y, 0) != RK_None)
			{
				iRooms++;
				iIn += cWind.IsStreet(x, y) ? 1 : 0;
			}
		}
	}
	AssertTrue(iRooms > 1000);
	AssertInt(0, iIn);
	AssertTrue(iStreets > 128 * 128 / 3);
	cWind.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityWind(void)
{
	BeginTests();

	ObjectsInit();
	TestCityWindPlaces();
	TestCityWindGusts();
	TestCityWindTimes();
	TestCityWindLate();
	TestCityWindRooms();
	ObjectsKill(false);

	TestStatistics();
}

