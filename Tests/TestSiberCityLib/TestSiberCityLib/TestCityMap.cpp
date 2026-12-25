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
#include "BaseLib/TextFile.h"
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
// A dozen cities side by side, to see what chance makes of the districts,
// and what each has as text.
//
//////////////////////////////////////////////////////////////////////////
void TestCityMapSheet(void)
{
	char			szSheet[] = "Output" _FS_ "CityMap" _FS_ "Sheet.png";
	char			szReports[] = "Output" _FS_ "CityMap" _FS_ "Sheet.txt";
	CCityLayout		cLayout;
	CChars			szReport;
	CTextFile		cFile;
	int32			iSeed;
	int32			iSize;
	int32			x;
	int32			y;

	iSize = CITY_CELLS_IN_KILOMETRE;
	szReport.Init();
	ObjectsInit();
	{
		Ptr<CImage>		pImage;
		ARGB32*			psPixels;

		ImageChannelDescriptorInit();
		pImage = OLMalloc<CImage>(LT_Transient, (uint32)(iSize * 4), (uint32)(iSize * 3), PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
		psPixels = (ARGB32*)pImage->GetData();
		for (iSeed = 0; iSeed < 12; iSeed++)
		{
			MakeTestCity(&cLayout, (uint32)iSeed);
			for (y = 0; y < iSize; y++)
			{
				for (x = 0; x < iSize; x++)
				{
					psPixels[(size)(iSeed / 4 * iSize + y) * iSize * 4 + iSeed % 4 * iSize + x] = GetCityMapColour(&cLayout, x, y, CMC_District);
				}
			}
			szReport.Append("Seed ")->Append(iSeed)->Append(": ");
			cLayout.Report(&szReport);
			cLayout.Kill();
		}
		pImage->Changed();
		AssertTrue(SavePNG(pImage, szSheet));
		pImage = NULL;
		ImageChannelDescriptorKill();
	}
	ObjectsKill(false);
	cFile.Init(szReport.Text());
	AssertTrue(cFile.Write(szReports));
	cFile.Kill();
	szReport.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityMap(void)
{
	BeginTests();

	TestCityMapPictures();
	TestCityMapSheet();

	TestStatistics();
}

