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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/AreaScene.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/GroundEdges.h"
#include "SiberCityLib/LineBuilder.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_WIDTH		640
#define TEST_HEIGHT		480


//////////////////////////////////////////////////////////////////////////
//
// The same area made by drawing each level that's against the natural ground over the last, every column of the city in turn.  Returns
// how many there are that are on it.
//
//////////////////////////////////////////////////////////////////////////
static int32 DrawExpectedGround(CCityGrid* pcGrid, CPictureStore* pcStore, Ptr<CCityArea> pArea, int32 iStorey, CColourPicture* pcDest)
{
	CGroundEdges	cEdges;
	SInt32Vec2		sNorth;
	SInt32Vec2		sPlace;
	size			uiPicture;
	int32			iShown;
	int32			iSunk;
	int32			x;
	int32			y;
	int32			z;

	pcDest->Init((int32)pArea->GetImage()->GetWidth(), (int32)pArea->GetImage()->GetHeight());
	pcDest->Fill(COLOUR_BLACK);
	sNorth = pArea->GetPlace(0, 0, 0);
	cEdges.Init(pcGrid);
	iShown = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			iSunk = cEdges.GetSunk(x, y);
			for (z = 0; (z < pcGrid->GetGroundLevel(x, y)) && (z < pcGrid->GetGroundLevel(x, y) + iSunk + (iStorey + 1) * LEVELS_IN_STOREY); z++)
			{
				if (!cEdges.IsShown(x, y, z) || !pcStore->FindShownCell(x, y, z, &uiPicture, &sPlace))
				{
					continue;
				}
				sPlace.Init(sPlace.x + sNorth.x, sPlace.y + sNorth.y);
				if ((sPlace.x < pArea->GetWidth()) && (sPlace.y < pArea->GetHeight()) && (sPlace.x > -PICTURE_WIDTH) && (sPlace.y > -PICTURE_HEIGHT))
				{
					pcStore->FindDryPart(&uiPicture, x, y);
					pcDest->Draw(pcStore->GetColours(uiPicture), sPlace.x, sPlace.y);
					iShown++;
				}
			}
		}
	}
	cEdges.Kill();
	return iShown;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere that's in the canal and far enough from the city's edges for an area, the iWhich of them, each some way from the last.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 FindWater(CCityLayout* pcLayout, int32 iWhich)
{
	SInt32Vec2	sLast;
	int32		x;
	int32		y;

	sLast.Init(-1000, -1000);
	for (y = 24; y < pcLayout->GetDepth() - 24; y++)
	{
		for (x = 24; x < pcLayout->GetWidth() - 24; x++)
		{
			if (IsCanalWater(pcLayout, x, y) && (abs(x - sLast.x) + abs(y - sLast.y) > 60))
			{
				sLast.Init(x, y);
				if (iWhich-- == 0)
				{
					return sLast;
				}
			}
		}
	}
	return sLast;
}


//////////////////////////////////////////////////////////////////////////
//
// The canal's what the edges of it come to, with nothing that's over the ground, whether or not anything's going about up there.
//
//////////////////////////////////////////////////////////////////////////
static void TestCanalArea(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CAreaScene				cScene;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CColourPicture			cExpected;
	SInt32Vec2				sMiddle;
	SAreaPicture*			psShown;
	size					ui;
	int32					iOver;
	int32					iShown;
	int32					iStorey;
	int32					i;

	cCity.Init();
	MakeCity(&cCity, 1, 512, 512);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 10 * 60);
	cScene.Init(&cCity, pSimulation->GetBehaviour(), &cStore, NULL, false);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_WIDTH, TEST_HEIGHT);
	TickMinutes(&pSimulation, 2);
	for (i = 0; i < 3; i++)
	{
		sMiddle = FindWater(cCity.GetLayout(), i);
		for (iStorey = -1; iStorey >= -3; iStorey--)
		{
			pArea->Show(sMiddle, iStorey * LEVELS_IN_STOREY + 1);
			AssertBool(true, pArea->IsUnderGround());
			AssertInt(iStorey * LEVELS_IN_STOREY + 1, pArea->GetLevels());
			iShown = DrawExpectedGround(cCity.GetGrid(), &cStore, pArea, iStorey, &cExpected);
			AssertBool(iStorey >= -2, iShown > 20);
			AssertInt(0, CountDifferentPixels(pArea, &cExpected));
			iOver = 0;
			for (ui = 0; ui < pArea->NumShown(); ui++)
			{
				psShown = pArea->GetShown(ui);
				iOver += cStore.IsProp(psShown->uiPicture) ? 1 : 0;
			}
			AssertInt(0, iOver);

			//Nobody, no vehicle, no boat, no litter and no light.
			cScene.Find(pArea, &cCity, NULL);
			cScene.FindMovers(pArea, &pSimulation, pSimulation->GetTicks() * 100);
			AssertSize(0, cScene.GetMovers()->GetSeen()->Num());
			cScene.Draw(pArea, &pSimulation, pSimulation->GetTicks() * 100, 1.0f, true, false, false);
			AssertInt(0, CountDifferentPixels(pArea, &cExpected));
			cExpected.Kill();
		}
	}

	//Always a storey, and none under the lowest.
	pArea->Show(sMiddle, 0);
	AssertInt(-1, pArea->GetLevels());
	pArea->Show(sMiddle, -2);
	AssertInt(-3, pArea->GetLevels());
	pArea->Show(sMiddle, -100);
	AssertInt(CITY_AREA_DEEPEST, pArea->GetLevels());
	AssertInt(1 - DEEPEST_STOREYS * LEVELS_IN_STOREY, pArea->GetLevels());
	pArea->Show(sMiddle, 1);
	AssertBool(false, pArea->IsUnderGround());

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cScene.Kill();
	pSimulation = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing but the ground under so many game cells each way.
//
//////////////////////////////////////////////////////////////////////////
static bool IsUndug(CCityGrid* pcGrid, int32 x, int32 y, int32 iCells)
{
	int32	i;

	for (i = 0; i < iCells * iCells; i++)
	{
		if ((pcGrid->GetGroundLevel(x + i % iCells, y + i / iCells) != 0) || (pcGrid->GetSlope(x + i % iCells, y + i / iCells) != SLOPE_FLAT))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A cave under a city is what's against it of the ground that it's in, each part in its own colours, and nothing else is there.
//
//////////////////////////////////////////////////////////////////////////
static void TestCaveArea(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	CColourPicture	cExpected;
	SAreaPicture*	psShown;
	SSeenCell		sSeen;
	SInt32Vec2		sMiddle;
	int32			iGround;
	int32			iShown;
	int32			iKinds;
	size			ui;
	int32			i;
	bool			abKinds[FK_Max];

	cCity.Init();
	MakeCity(&cCity, 1, 256, 256);
	for (i = 24 * 256 + 24; (i < 256 * 256) && !IsUndug(cCity.GetGrid(), i % 256, i / 256, 16); i++)
	{
	}
	AssertTrue(i < 256 * 256);
	if (i == 256 * 256)
	{
		cCity.Kill();
		return;
	}
	sMiddle.Init(i % 256 + 8, i / 256 + 8);
	iGround = cCity.GetGrid()->GetGroundHeight(sMiddle.x, sMiddle.y);
	DigCave(cCity.GetGrid(), SInt32Vec3(sMiddle.x * PATTERN_SIZE, sMiddle.y * PATTERN_SIZE, iGround - 36), SInt32Vec3(50, 38, 26), false);
	cCity.GetPictures()->Gather(cCity.GetGrid());
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_WIDTH, TEST_HEIGHT);
	pArea->Show(sMiddle, 1 - LEVELS_IN_STOREY);
	iShown = DrawExpectedGround(cCity.GetGrid(), &cStore, pArea, -1, &cExpected);
	AssertTrue(iShown > 60);
	AssertInt(0, CountDifferentPixels(pArea, &cExpected));
	AssertTrue(cExpected.Save("Output" _FS_ "Cave.png"));
	cExpected.Kill();

	memset(abKinds, 0, sizeof(abKinds));
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		if (cStore.FindSeenCell(&sSeen, psShown->uiPicture, SInt32Vec2(PICTURE_WIDTH / 2, PICTURE_HEIGHT / 2)))
		{
			abKinds[sSeen.uiKind] = IsNaturalKind(sSeen.uiKind);
		}
	}
	iKinds = 0;
	for (i = 0; i < FK_Max; i++)
	{
		iKinds += abKinds[i] ? 1 : 0;
	}
	AssertTrue(iKinds >= 3);
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAreaUnderGround(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestCanalArea();
	TestCaveArea();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
