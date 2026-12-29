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
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/LiveFlames.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_FLAME_CELLS	192
#define TEST_FLAME_WIDTH	480
#define TEST_FLAME_HEIGHT	320
#define TEST_FLAME_DRUMS	6
#define TEST_FLAME_OWN		12345


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnlike(CColourPicture* pcFirst, CColourPicture* pcSecond)
{
	int32	iUnlike;
	int32	x;
	int32	y;

	iUnlike = 0;
	for (y = 0; y < pcFirst->GetHeight(); y++)
	{
		for (x = 0; x < pcFirst->GetWidth(); x++)
		{
			iUnlike += (pcFirst->Get(x, y) != pcSecond->Get(x, y)) ? 1 : 0;
		}
	}
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// It never goes out, nor gets hotter than what burns, however long it burns for, and it's hotter low down.
//
//////////////////////////////////////////////////////////////////////////
void TestFlameFieldBurns(void)
{
	CFlameField*	pcField;
	SFlameSpark*	psSpark;
	float32			fHeat;
	float32			fLow;
	float32			fHigh;
	int32			iBad;
	int32			iOut;
	int32			iSparks;
	int32			i;
	int32			x;
	int32			y;

	pcField = (CFlameField*)malloc(sizeof(CFlameField));
	pcField->Init(TEST_FLAME_OWN, 0.9f);
	fLow = 0.0f;
	fHigh = 0.0f;
	iBad = 0;
	iOut = 0;
	iSparks = 0;
	for (i = 0; i < 4000; i++)
	{
		pcField->Step();
		fHeat = 0.0f;
		for (y = 0; y < FLAME_FIELD_HEIGHT; y++)
		{
			for (x = 0; x < FLAME_FIELD_WIDTH; x++)
			{
				iBad += ((pcField->GetHeat(x, y) >= 0.0f) && (pcField->GetHeat(x, y) < 1.2f)) ? 0 : 1;		//Nor is it no number at all.
				fHeat += pcField->GetHeat(x, y);
				fLow += (y < 10) ? pcField->GetHeat(x, y) : 0.0f;
				fHigh += (y >= FLAME_FIELD_HEIGHT - 10) ? pcField->GetHeat(x, y) : 0.0f;
			}
		}
		iOut += (fHeat < 5.0f) ? 1 : 0;
		for (x = 0; x < FLAME_SPARKS; x++)
		{
			psSpark = pcField->GetSpark(x);
			iSparks += (psSpark->fLeft > 0.0f) ? 1 : 0;
			iBad += ((psSpark->fLeft > 0.0f) && ((psSpark->x < 0.0f) || (psSpark->x >= FLAME_FIELD_WIDTH) || (psSpark->y < 0.0f) || (psSpark->y >= FLAME_FIELD_HEIGHT))) ? 1 : 0;
		}
	}
	free(pcField);
	AssertInt(0, iBad);
	AssertInt(0, iOut);
	AssertTrue(iSparks > 100);
	AssertTrue(fLow > 10.0f * fHigh);
}


//////////////////////////////////////////////////////////////////////////
//
// It's the same however often it's asked for in a tick, and another in the next.  No two are alike, but one that begins again is as
// it was.
//
//////////////////////////////////////////////////////////////////////////
void TestLiveFlamesGoOn(void)
{
	CLiveFlames		cFlames;
	CLiveFlames		cAgain;
	CColourPicture	cBefore;
	CColourPicture*	pcPicture;
	int32			iThin;
	int32			iTick;
	int32			x;
	int32			y;

	cFlames.Init();
	cAgain.Init();
	cBefore.Init();
	iThin = 0;
	for (iTick = 0; iTick < 100; iTick++)
	{
		pcPicture = cFlames.Get(TEST_FLAME_OWN, iTick);
		if (iTick > 0)
		{
			AssertTrue(CountUnlike(pcPicture, &cBefore) > 10);
			cBefore.Kill();
			cBefore.Init();
		}
		cBefore.Copy(pcPicture);
		AssertTrue(cFlames.Get(TEST_FLAME_OWN, iTick) == pcPicture);
		AssertInt(0, CountUnlike(pcPicture, &cBefore));
		AssertInt(0, CountUnlike(pcPicture, cAgain.Get(TEST_FLAME_OWN, iTick)));
		AssertTrue(CountUnlike(pcPicture, cFlames.Get(TEST_FLAME_OWN + 1, iTick)) > 20);
		AssertTrue(pcPicture->NumDrawn() > 100);
		for (y = 0; y < pcPicture->GetHeight(); y++)
		{
			for (x = 0; x < pcPicture->GetWidth(); x++)
			{
				iThin += ((pcPicture->Get(x, y) != COLOUR_CLEAR) && (Get8BitAlphaColour(pcPicture->Get(x, y)) != 255)) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iThin);
	AssertInt(2, cFlames.NumFlames());

	//After a long time it's only gone on by a few ticks.
	cAgain.Get(TEST_FLAME_OWN, 100);
	cAgain.Get(TEST_FLAME_OWN, 101);
	AssertInt(0, CountUnlike(cAgain.Get(TEST_FLAME_OWN, 102), cFlames.Get(TEST_FLAME_OWN, 5000)));

	cBefore.Kill();
	cAgain.Kill();
	cFlames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those that aren't seen any more give their room to others, and there are never more than there can be.
//
//////////////////////////////////////////////////////////////////////////
void TestLiveFlamesRoom(void)
{
	CLiveFlames		cFlames;
	CColourPicture*	pcKept;
	uint32			ui;

	cFlames.Init();
	for (ui = 0; ui < LIVE_FLAMES_MOST; ui++)
	{
		cFlames.Get(ui, 0);
	}
	AssertInt(LIVE_FLAMES_MOST, cFlames.NumFlames());
	pcKept = cFlames.Get(7, 1);
	for (ui = 0; ui < LIVE_FLAMES_MOST - 1; ui++)
	{
		AssertTrue(cFlames.Get(1000 + ui, 1) != pcKept);
	}
	AssertTrue(cFlames.Get(7, 1) == pcKept);
	AssertTrue(cFlames.Get(2000, 1)->NumDrawn() > 100);		//It looks like one of the others.
	AssertInt(LIVE_FLAMES_MOST, cFlames.NumFlames());
	cFlames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels flames change in a box of the area.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountFlamePixels(Ptr<CCityArea> pArea, CAreaMovers* pcMovers, CCitySimulation* pcSimulation, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom)
{
	CArrayTemplate<uint32>	auiWithout;
	CArrayTemplate<uint32>	auiWith;
	size					uiPixel;
	int32					iPixels;
	int32					x;
	int32					y;

	pcMovers->SetFlames(false);
	DrawMovers(pArea, pcMovers, pcSimulation);
	KeepColours(pArea->GetImage(), &auiWithout);
	pcMovers->SetFlames(true);
	DrawMovers(pArea, pcMovers, pcSimulation);
	KeepColours(pArea->GetImage(), &auiWith);
	iPixels = 0;
	for (y = Greater(0, iTop); y < Lesser(iBottom, pArea->GetHeight()); y++)
	{
		for (x = Greater(0, iLeft); x < Lesser(iRight, pArea->GetWidth()); x++)
		{
			uiPixel = (size)y * pArea->GetWidth() + x;
			iPixels += (*auiWith.Get(uiPixel) != *auiWithout.Get(uiPixel)) ? 1 : 0;
		}
	}
	auiWith.Kill();
	auiWithout.Kill();
	return iPixels;
}


//////////////////////////////////////////////////////////////////////////
//
// Drums in the city burn, and a drum that's just gone off the bottom or the side of the picture still shows the flame that's over it.
//
//////////////////////////////////////////////////////////////////////////
void TestLiveFlamesInArea(void)
{
	CCityMaker				cMaker;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SCityProp*				psProps;
	SInt32Vec2				sPlace;
	SInt32Vec2				sSize;
	SInt32Vec2				sDrum;
	size					uiPicture;
	size					uiProps;
	size					ui;
	int32					iDrums;
	int32					x;
	int32					y;

	cMaker.Init();
	cMaker.Make(1, TEST_FLAME_CELLS, TEST_FLAME_CELLS, 40);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	cMovers.Init(&cMaker.mcGrid, &cStore, NULL);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 8 * 60, 0);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, TEST_FLAME_WIDTH, TEST_FLAME_HEIGHT);
	iDrums = 0;
	for (y = 0; y < TEST_FLAME_CELLS; y++)
	{
		for (x = 0; (x < TEST_FLAME_CELLS) && (iDrums < TEST_FLAME_DRUMS); x++)
		{
			uiProps = cMaker.mcGrid.GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				if ((psProps[ui].uiProp != PR_OilDrum) || (psProps[ui].uiLevel != cMaker.mcGrid.GetGroundLevel(x, y)))
				{
					continue;
				}
				cStore.FindProp(x, y, &psProps[ui], &uiPicture, &sPlace);
				sSize = cStore.GetSize(uiPicture);
				pArea->Show(SInt32Vec2(x, y), 1);
				sDrum = pArea->GetPlace(0, 0, 0);		//What its place is from.
				sDrum.Init(sDrum.x + sPlace.x, sDrum.y + sPlace.y);
				if (CountFlamePixels(pArea, &cMovers, &pSimulation, sDrum.x, sDrum.y - 20, sDrum.x + sSize.x, sDrum.y) < 100)
				{
					continue;		//It isn't lit, or something's in front of it.
				}
				iDrums++;
				pArea->Show(SInt32Vec2(x, y), 1, SInt32Vec2(0, sDrum.y - TEST_FLAME_HEIGHT - 2));
				AssertTrue(CountFlamePixels(pArea, &cMovers, &pSimulation, sDrum.x, TEST_FLAME_HEIGHT - 20, sDrum.x + sSize.x, TEST_FLAME_HEIGHT) > 50);
			}
		}
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	AssertTrue(iDrums > 2);
	pArea = NULL;
	pSimulation = NULL;
	cMovers.Kill();
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLiveFlames(void)
{
	BeginTests();

	ObjectsInit();
	TestFlameFieldBurns();
	TestLiveFlamesGoOn();
	TestLiveFlamesRoom();
	TestLiveFlamesInArea();
	ObjectsKill(false);

	TestStatistics();
}

