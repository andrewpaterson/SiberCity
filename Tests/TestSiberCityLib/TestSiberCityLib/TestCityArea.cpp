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
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageChannel.h"
#include "SupportLib/PNGWriter.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The same area made by drawing the store's pictures one on another,
// every column of the city in turn.
//
//////////////////////////////////////////////////////////////////////////
void DrawExpectedArea(CCityGrid* pcGrid, CPictureStore* pcStore, Ptr<CCityArea> pArea, CBoardPicture* pcDest, uint16 uiBehind)
{
	SInt32Vec2	sNorth;
	int32		x;
	int32		y;
	int32		z;

	pcDest->Init((int32)pArea->GetImage()->GetWidth(), (int32)pArea->GetImage()->GetHeight());
	pcDest->Fill(uiBehind);
	sNorth = pArea->GetPlace(0, 0, 0);
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (z = 0; z < pcGrid->GetGroundLevel(x, y) + pArea->GetLevels(); z++)
			{
				if (z < pcGrid->GetLevels(x, y))
				{
					pcStore->DrawCell(pcDest, sNorth.x, sNorth.y, x, y, z);
				}
				pcStore->DrawProps(pcDest, sNorth.x, sNorth.y, x, y, z);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CountDifferentPixels(Ptr<CImage> pImage, CBoardPicture* pcExpected)
{
	CImageAccessor*	pcColour;
	uint8*			puiColour;
	ARGB32			sColour;
	int32			iWrong;
	int32			x;
	int32			y;

	iWrong = 0;
	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	for (y = 0; y < pcExpected->GetHeight(); y++)
	{
		for (x = 0; x < pcExpected->GetWidth(); x++)
		{
			puiColour = (uint8*)pcColour->Get(x, y);
			sColour = GetBoardColour((uint8)pcExpected->Get(x, y));
			iWrong += ((puiColour[0] != (sColour & 0xff)) || (puiColour[1] != ((sColour >> 8) & 0xff)) || (puiColour[2] != ((sColour >> 16) & 0xff))) ? 1 : 0;
		}
	}
	pcColour->Kill();
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// What the sprite map draws is what the whole city's pictures come to,
// in the middle, at a corner of the city, and with its tops cut off.
//
//////////////////////////////////////////////////////////////////////////
void TestCityAreaDrawn(void)
{
	static const int32	aaiPlaces[][3] = {{64, 48, 40}, {64, 48, 1}, {0, 0, 40}, {127, 95, 40}, {90, 20, 3}};
	CCityMaker			cMaker;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	CBoardPicture		cExpected;
	SInt32Vec2			sMiddle;
	SInt32Vec2			sPlace;
	size				ui;

	cMaker.Init();
	cMaker.Make(4, 128, 96, 40);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, 320, 240);
	for (ui = 0; ui < sizeof(aaiPlaces) / sizeof(aaiPlaces[0]); ui++)
	{
		sMiddle.Init(aaiPlaces[ui][0], aaiPlaces[ui][1]);
		AssertTrue(pArea->Show(sMiddle, aaiPlaces[ui][2]));
		sPlace = pArea->GetPlace(sMiddle.x, sMiddle.y, cMaker.mcGrid.GetGroundHeight(sMiddle.x, sMiddle.y));
		AssertInt(160, sPlace.x);
		AssertInt(100, sPlace.y);
		AssertTrue(pArea->NumSprites() > 10);
		DrawExpectedArea(&cMaker.mcGrid, &cStore, pArea, &cExpected, 0);
		AssertInt(0, CountDifferentPixels(pArea->GetImage(), &cExpected));
		cExpected.Kill();
	}
	pArea = NULL;
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The highest drop there is in open ground of a hilly city, with all that
// stands on it cut away: the wall under it and the ground below leave
// nothing to be seen between them.
//
//////////////////////////////////////////////////////////////////////////
void TestCityAreaDrop(void)
{
	CCityMaker			cMaker;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	CBoardPicture		cExpected;
	CFileUtil			cFileUtil;
	char				szDirectory[] = "Output" _FS_ "CityArea";
	char				szDrop[] = "Output" _FS_ "CityArea" _FS_ "Drop.png";
	SInt32Vec2			sMiddle;
	int32				iHighest;
	int32				iDrop;
	int32				iHoles;
	int32				x;
	int32				y;

	cMaker.Init();
	cMaker.Make(6, 192, 192, 60);
	iHighest = 0;
	sMiddle.Init(0, 0);
	for (y = 24; y < 168; y++)
	{
		for (x = 24; x < 168; x++)
		{
			iDrop = cMaker.mcGrid.GetGroundHeight(x, y) - cMaker.mcGrid.GetGroundHeight(x, y + 1);
			if (iDrop > iHighest)
			{
				iHighest = iDrop;
				sMiddle.Init(x, y + 1);
			}
		}
	}
	AssertTrue(iHighest > PATTERN_SIZE);

	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, 640, 480);
	AssertTrue(pArea->Show(sMiddle, 1));
	DrawExpectedArea(&cMaker.mcGrid, &cStore, pArea, &cExpected, 0x1000);
	iHoles = 0;
	for (y = 0; y < cExpected.GetHeight(); y++)
	{
		for (x = 0; x < cExpected.GetWidth(); x++)
		{
			iHoles += (cExpected.Get(x, y) == 0x1000) ? 1 : 0;
		}
	}
	AssertInt(0, iHoles);
	cExpected.Kill();
	cFileUtil.TouchDir(szDirectory);
	AssertTrue(SavePNG(pArea->GetImage(), szDrop));

	pArea = NULL;
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityArea(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestCityAreaDrawn();
	TestCityAreaDrop();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

