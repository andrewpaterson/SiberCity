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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/CliffPatterns.h"
#include "SiberCityLib/FineKind.h"
#include "SiberCityLib/GroundLayers.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_SAMPLE_FINE	(GROUND_SAMPLE_SIZE * PATTERN_SIZE)
#define TEST_LAND_AT		200		//How high the land is in what's made up here.


static const SCityGroundLayer	gasTestLayers[] =
{
	{FK_Topsoil,	0,	GROUND_LAYER_SKIN},
	{FK_Clay,		0,	0},
	{FK_Gravel,		0,	0},
	{FK_Bedrock,	0,	0},
};


//////////////////////////////////////////////////////////////////////////
//
// The same all over: two fine cells of topsoil, ten of clay and five of gravel.
//
//////////////////////////////////////////////////////////////////////////
static void InitLayers(CGroundLayers* pcLayers)
{
	SCityGround*	psSample;
	size			ui;

	pcLayers->Init();
	pcLayers->Begin(16, 16, gasTestLayers, 4);
	for (ui = 0; ui < pcLayers->GetSamples()->NumElements(); ui++)
	{
		psSample = pcLayers->GetSamples()->Get(ui);
		psSample->uiLand = TEST_LAND_AT;
		psSample->uiWater = TEST_LAND_AT - 30;
		psSample->auiThick[0] = 2;
		psSample->auiThick[1] = 10;
		psSample->auiThick[2] = 5;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A letter for each fine cell down from a height.
//
//////////////////////////////////////////////////////////////////////////
static void AssertDown(const char* szExpected, CGroundLayers* pcLayers, int32 iFrom, int32 iSurface)
{
	CChars	szDown;
	int32	z;

	szDown.Init();
	for (z = iFrom; z > iFrom - (int32)strlen(szExpected); z--)
	{
		switch (pcLayers->GetKind(20, 30, z, iSurface))
		{
		case FK_Fill:		szDown.Append("f");	break;
		case FK_Topsoil:	szDown.Append("t");	break;
		case FK_Clay:		szDown.Append("c");	break;
		case FK_Gravel:		szDown.Append("g");	break;
		case FK_Bedrock:	szDown.Append("r");	break;
		default:			szDown.Append("?");	break;
		}
	}
	AssertString(szExpected, szDown.Text());
	szDown.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As the ground was, where it's been built up, where it's been dug away, and with each of those paved.
//
//////////////////////////////////////////////////////////////////////////
static void TestDown(void)
{
	CGroundLayers	cLayers;

	cLayers.Init();
	AssertFalse(cLayers.IsMade());
	AssertInt(FK_Earth, cLayers.GetKind(5, 5, 100, 101));
	AssertInt(FK_Earth, cLayers.GetKind(5, 5, 100, GROUND_PAVED));
	cLayers.Kill();

	InitLayers(&cLayers);
	AssertTrue(cLayers.IsMade());
	AssertInt(3, cLayers.GetSampleCounts().x);
	AssertInt(3, cLayers.GetSampleCounts().y);
	AssertDown("ttccccccccgggggrrr", &cLayers, TEST_LAND_AT - 1, TEST_LAND_AT);
	AssertDown("ccccccccccgggggrrr", &cLayers, TEST_LAND_AT - 1, GROUND_PAVED);
	AssertDown("ttffccccccccccgggggr", &cLayers, TEST_LAND_AT + 3, TEST_LAND_AT + 4);
	AssertDown("ffffccccccccccgggggr", &cLayers, TEST_LAND_AT + 3, GROUND_PAVED);
	AssertDown("ttcccggggg", &cLayers, TEST_LAND_AT - 6, TEST_LAND_AT - 5);
	AssertDown("ttrrr", &cLayers, TEST_LAND_AT - 21, TEST_LAND_AT - 20);
	AssertInt(FK_Bedrock, cLayers.GetKind(20, 30, 0, GROUND_PAVED));
	AssertInt(TEST_LAND_AT - 15, cLayers.GetLastTop(20, 30));
	AssertInt(TEST_LAND_AT - 30, cLayers.GetWater(20, 30));
	cLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From one sample to the next it goes straight, and there's no step in it where one's reached.  A layer that runs out is gone.
//
//////////////////////////////////////////////////////////////////////////
static void TestBetweenSamples(void)
{
	CGroundLayers	cLayers;
	int32			iSteps;
	int32			x;

	InitLayers(&cLayers);
	cLayers.GetSample(1, 0)->uiLand = TEST_LAND_AT + 32;
	cLayers.GetSample(1, 0)->uiWater = TEST_LAND_AT;
	cLayers.GetSample(1, 0)->auiThick[1] = 0;
	AssertInt(TEST_LAND_AT, cLayers.GetLand(0, 0));
	AssertInt(TEST_LAND_AT + 16, cLayers.GetLand(TEST_SAMPLE_FINE / 2, 0));
	AssertInt(TEST_LAND_AT + 32, cLayers.GetLand(TEST_SAMPLE_FINE, 0));
	AssertInt(TEST_LAND_AT + 8, cLayers.GetLand(TEST_SAMPLE_FINE / 2, TEST_SAMPLE_FINE / 2));
	AssertInt(TEST_LAND_AT - 15, cLayers.GetWater(TEST_SAMPLE_FINE / 2, 0));
	AssertInt(FK_Gravel, cLayers.GetKind(TEST_SAMPLE_FINE, 0, TEST_LAND_AT + 31, GROUND_PAVED));
	AssertInt(TEST_LAND_AT + 32 - 5, cLayers.GetLastTop(TEST_SAMPLE_FINE, 0));
	iSteps = 0;
	for (x = 1; x < 2 * TEST_SAMPLE_FINE; x++)
	{
		iSteps += (abs(cLayers.GetLand(x, 0) - cLayers.GetLand(x - 1, 0)) > 1) ? 1 : 0;
	}
	AssertInt(0, iSteps);
	cLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// It makes a layer thicker by no more than it says, by some of that from place to place, and the same whenever it's asked.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoughness(void)
{
	CGroundLayers	cLayers;
	int32			aiThick[5];
	int32			iThick;
	int32			iWrong;
	int32			x;
	int32			y;

	InitLayers(&cLayers);
	cLayers.GetTable()->Get(1)->uiRough = 4;
	memset(aiThick, 0, sizeof(aiThick));
	iWrong = 0;
	for (y = 0; y < 2 * TEST_SAMPLE_FINE; y++)
	{
		for (x = 0; x < 2 * TEST_SAMPLE_FINE; x++)
		{
			iThick = TEST_LAND_AT - 5 - cLayers.GetLastTop(x, y) - 10;
			iWrong += ((iThick < 0) || (iThick > 4) || (cLayers.GetLastTop(x, y) != TEST_LAND_AT - 15 - iThick)) ? 1 : 0;
			aiThick[Lesser(Greater(iThick, 0), 4)]++;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue((aiThick[1] > 1000) && (aiThick[2] > 1000) && (aiThick[3] > 1000));
	cLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells of a city have something wrong under them, from the bottom of the column to the bottom of the city: earth, which is
// what's there when there are no layers, topsoil under what's paved, or none under a lawn.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountGroundFaults(CCityGrid* pcGrid, int32* piOpen)
{
	int32	iWrong;
	int32	iBase;
	int32	iTopsoil;
	int32	iEarth;
	int32	x;
	int32	y;
	int32	z;
	bool	bOpen;

	iWrong = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			iBase = pcGrid->GetBase(x, y);
			iTopsoil = 0;
			iEarth = 0;
			for (z = 0; z < iBase; z++)
			{
				iTopsoil += (pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, z) == FK_Topsoil) ? 1 : 0;
				iEarth += (pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, z) == FK_Earth) ? 1 : 0;
			}
			bOpen = (pcGrid->GetGroundLevel(x, y) == 0) && (pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, iBase) == FK_Earth);
			iWrong += ((iEarth > 0) || (bOpen != (iTopsoil > 0)) || (iTopsoil > 3)) ? 1 : 0;
			(*piOpen) += bOpen ? 1 : 0;
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// What's made up for a city: silt and sand by the canal, clay away from it, the rock nearer the top where the land's high, and water in the
// ground that's as high as the canal's is by it and never over the land.
//
//////////////////////////////////////////////////////////////////////////
static void TestMadeGround(uint32 uiSeed, int32 iWidth, int32 iDepth)
{
	CCity			cCity;
	CGroundLayers*	pcLayers;
	SCityGround*	psSample;
	SLayoutLine*	psLine;
	int32			iOpen;
	int32			iOver;
	int32			aiRock[2];
	int32			aiNum[2];
	int32			iHigh;
	size			ui;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, uiSeed, iWidth, iDepth);
	pcLayers = cCity.GetGrid()->GetLayers();
	iOpen = 0;
	AssertInt(0, CountGroundFaults(cCity.GetGrid(), &iOpen));
	AssertTrue(iOpen > 100);

	iOver = 0;
	memset(aiRock, 0, sizeof(aiRock));
	memset(aiNum, 0, sizeof(aiNum));
	for (ui = 0; ui < pcLayers->GetSamples()->NumElements(); ui++)
	{
		psSample = pcLayers->GetSamples()->Get(ui);
		iOver += ((psSample->uiLand < GROUND_LOWEST) || (psSample->uiLand > GROUND_LOWEST + CITY_RELIEF) || (psSample->uiWater + 6 > psSample->uiLand)) ? 1 : 0;
		iHigh = (psSample->uiLand > GROUND_LOWEST + CITY_RELIEF / 3) ? 1 : 0;
		aiNum[iHigh]++;
		for (x = 1; x < GROUND_LAYERS_MOST; x++)
		{
			aiRock[iHigh] += psSample->auiThick[x];
		}
	}
	AssertInt(0, iOver);
	AssertTrue((aiNum[0] > 20) && (aiNum[1] > 20));
	AssertTrue(aiRock[1] * aiNum[0] < aiRock[0] * aiNum[1]);

	for (ui = 0; ui < cCity.GetLayout()->GetLines()->NumElements(); ui++)
	{
		psLine = cCity.GetLayout()->GetLines()->Get(ui);
		if (psLine->eKind == LK_Canal)
		{
			x = (psLine->cRect.GetLeft() + psLine->cRect.GetWidth() / 2) * PATTERN_SIZE;
			y = (psLine->cRect.GetTop() + psLine->cRect.GetHeight() / 2) * PATTERN_SIZE;
			psSample = pcLayers->GetSample(x / TEST_SAMPLE_FINE, y / TEST_SAMPLE_FINE);
			AssertInt(GetLineHeight(LK_Canal) + CANAL_SURFACE, pcLayers->GetWater(x, y));
			AssertTrue((psSample->auiThick[1] >= 5) && (psSample->auiThick[3] >= 7));
		}
	}
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroundLayers(void)
{
	BeginTests();
	ObjectsInit();

	TestDown();
	TestBetweenSamples();
	TestRoughness();
	TestMadeGround(1, 512, 512);

	ObjectsKill();
	TestStatistics();
}

