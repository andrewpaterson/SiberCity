/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGReader.h"
#include "SupportLib/PNGWriter.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CityPlanner.h"
#include "TestLib/Assert.h"


void MakeTestCity(CCityLayout* pcLayout, uint32 uiSeed);


//////////////////////////////////////////////////////////////////////////
//
// The city from above, coloured both ways, saved to be looked at and read
// back.
//
//////////////////////////////////////////////////////////////////////////
void TestCityMapPictures(void)
{
	char			szDirectory[] = "Output" _FS_ "CityMap";
	char			szDistricts[] = "Output" _FS_ "CityMap" _FS_ "Districts.png";
	char			szUses[] = "Output" _FS_ "CityMap" _FS_ "Uses.png";
	CFileUtil		cFileUtil;
	CCityLayout		cLayout;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	MakeTestCity(&cLayout, 1);
	ObjectsInit();
	{
		Ptr<CImage>		pImage;
		Ptr<CImage>		pRead;
		ARGB32*			psPixels;
		SLayoutRoad*	psRoad;
		int32			x;
		int32			y;

		ImageChannelDescriptorInit();

		pImage = DrawCityMap(&cLayout, CMC_District, 2, LT_Transient);
		AssertInt(CITY_CELLS_IN_KILOMETRE * 2, pImage->GetWidth());
		AssertInt(CITY_CELLS_IN_KILOMETRE * 2, pImage->GetHeight());
		AssertTrue(SavePNG(pImage, szDistricts));

		//An arterial's carriageway is grey.
		psRoad = cLayout.GetRoads()->Get(0);
		x = 0;
		y = psRoad->cRect.GetTop() + 2;
		psPixels = (ARGB32*)pImage->GetData();
		AssertIntHex(Set32BitColour((uint32)96, (uint32)96, (uint32)104, (uint32)255), psPixels[y * 2 * CITY_CELLS_IN_KILOMETRE * 2 + x]);
		AssertIntHex(GetCityMapColour(&cLayout, 40, 40, CMC_District), psPixels[80 * CITY_CELLS_IN_KILOMETRE * 2 + 80]);

		pImage = DrawCityMap(&cLayout, CMC_Use, 2, LT_Transient);
		AssertTrue(SavePNG(pImage, szUses));
		pRead = LoadPNG(LT_Transient, szUses);
		AssertTrue(pRead.IsNotNull());
		AssertInt(CITY_CELLS_IN_KILOMETRE * 2, pRead->GetWidth());

		pRead = NULL;
		pImage = NULL;
		ImageChannelDescriptorKill();
	}
	ObjectsKill(false);
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityMap(void)
{
	BeginTests();

	TestCityMapPictures();

	TestStatistics();
}

