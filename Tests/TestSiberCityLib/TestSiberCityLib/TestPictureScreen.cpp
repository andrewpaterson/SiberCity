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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/PictureScreen.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


#define TEST_SCREEN_PICTURES	"Output" _FS_ "PictureScreen"


//////////////////////////////////////////////////////////////////////////
//
// The screen is what the city's pictures come to at that place.
//
//////////////////////////////////////////////////////////////////////////
void TestPictureScreenDrawn(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	CPictureScreen	cScreen;
	CColourPicture	cExpected;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sCorner;
	int32			iWrong;
	int32			x;
	int32			y;
	int32			z;

	cCity.Init();
	MakeCity(&cCity, 4, 96, 96, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	sMiddle.Init(50, 40);
	cScreen.Init(cCity.GetGrid(), &cStore, sMiddle, 200, 160);
	AssertInt(200, cScreen.GetPicture()->GetWidth());
	AssertInt(160, cScreen.GetPicture()->GetHeight());
	AssertTrue(cScreen.NumCells() > 50);

	cExpected.Init(200, 160);
	cExpected.Fill(COLOUR_BLACK);
	sCorner = GetScreenPlace(50, 40, cCity.GetGrid()->GetGroundHeight(50, 40));
	sCorner.Init(100 - sCorner.x, 80 - CELL_HALF_HEIGHT - sCorner.y);
	for (y = 0; y < 96; y++)
	{
		for (x = 0; x < 96; x++)
		{
			for (z = 0; z < cCity.GetGrid()->GetLevels(x, y) + CITY_LEVELS_OVER; z++)		//A prop may hang over the top of its column.
			{
				if (z < cCity.GetGrid()->GetLevels(x, y))
				{
					cStore.DrawCell(&cExpected, sCorner.x, sCorner.y, x, y, z);
				}
				cStore.DrawProps(&cExpected, sCorner.x, sCorner.y, x, y, z);
			}
		}
	}
	iWrong = 0;
	for (y = 0; y < 160; y++)
	{
		for (x = 0; x < 200; x++)
		{
			iWrong += (cExpected.Get(x, y) != cScreen.GetPicture()->Get(x, y)) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);

	cExpected.Kill();
	cScreen.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A screen painted another colour all over and cut up: the store then has
// those pictures finished, and wherever a screen made with them differs
// from the first it's as it was painted.
//
//////////////////////////////////////////////////////////////////////////
void TestPictureScreenCut(void)
{
	char			szPictures[] = TEST_SCREEN_PICTURES;
	CCity			cCity;
	CPictureStore	cStore;
	CPictureStore	cPaintedStore;
	CPictureScreen	cScreen;
	CPictureScreen	cPaintedScreen;
	CColourPicture	cPainted;
	CColourPicture	cSmall;
	CFileUtil		cFileUtil;
	SInt32Vec2		sMiddle;
	size			uiCut;
	int32			iChanged;
	int32			iWrong;
	int32			x;
	int32			y;

	AssertTrue(cFileUtil.RemoveDir(TEST_SCREEN_PICTURES));
	AssertTrue(cFileUtil.TouchDir(TEST_SCREEN_PICTURES _FS_ "Finished"));
	cCity.Init();
	MakeCity(&cCity, 4, 96, 96, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), szPictures);
	AssertSize(0, cStore.GetPainting()->NumFinished());
	sMiddle.Init(50, 40);
	cScreen.Init(cCity.GetGrid(), &cStore, sMiddle, PAINTED_SCREEN_SIZE, PAINTED_SCREEN_SIZE);

	cPainted.Init(PAINTED_SCREEN_SIZE, PAINTED_SCREEN_SIZE);
	for (y = 0; y < PAINTED_SCREEN_SIZE; y++)
	{
		for (x = 0; x < PAINTED_SCREEN_SIZE; x++)
		{
			cPainted.Set(x, y, Set32BitColour((uint32)x, (uint32)y, (uint32)201, (uint32)255));
		}
	}
	cSmall.Init(100, PAINTED_SCREEN_SIZE);
	AssertSize(0, cScreen.CutAll(&cSmall));
	uiCut = cScreen.CutAll(&cPainted);
	AssertTrue(uiCut > 2);
	AssertSize(0, cScreen.CutAll(&cPainted));

	cPaintedStore.Init(cCity.GetGrid(), cCity.GetPictures(), szPictures);
	AssertSize(uiCut, cPaintedStore.GetPainting()->NumFinished());
	AssertString("", cPaintedStore.GetProblems());
	cPaintedScreen.Init(cCity.GetGrid(), &cPaintedStore, sMiddle, PAINTED_SCREEN_SIZE, PAINTED_SCREEN_SIZE);
	iChanged = 0;
	iWrong = 0;
	for (y = 0; y < PAINTED_SCREEN_SIZE; y++)
	{
		for (x = 0; x < PAINTED_SCREEN_SIZE; x++)
		{
			if (cPaintedScreen.GetPicture()->Get(x, y) != cScreen.GetPicture()->Get(x, y))
			{
				//Every painted colour has this blue.  What's of another cell of the same picture has that one's colours.
				iWrong += (((cPaintedScreen.GetPicture()->Get(x, y) >> 16) & 0xff) != 201) ? 1 : 0;
				iChanged += (cPaintedScreen.GetPicture()->Get(x, y) == cPainted.Get(x, y)) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iChanged >= (int32)uiCut * SCREEN_LEAST_SEEN);

	cPaintedScreen.Kill();
	cPaintedStore.Kill();
	cSmall.Kill();
	cPainted.Kill();
	cScreen.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPictureScreen(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestPictureScreenDrawn();
	TestPictureScreenCut();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

