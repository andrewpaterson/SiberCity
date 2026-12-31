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
#include "SiberCityLib/CardText.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CityPlanner.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_MAP_FOLDER		"Output" _FS_ "CityMap"


//////////////////////////////////////////////////////////////////////////
//
// The city from above, coloured both ways, saved to be looked at and read
// back.
//
//////////////////////////////////////////////////////////////////////////
void TestCityMapPictures(void)
{
	char			szDistricts[] = TEST_MAP_FOLDER _FS_ "Districts.png";
	char			szUses[] = TEST_MAP_FOLDER _FS_ "Uses.png";
	CCityLayout		cLayout;
	Ptr<CImage>		pImage;
	Ptr<CImage>		pRead;
	ARGB32*			psPixels;
	SLayoutRoad*	psRoad;
	int32			x;
	int32			y;

	PlanTestCity(&cLayout, 1);
	pImage = DrawCityMap(&cLayout, CMC_District, 2, LT_Transient);
	AssertInt(CITY_CELLS_IN_KILOMETRE * 2, pImage->GetWidth());
	AssertInt(CITY_CELLS_IN_KILOMETRE * 2, pImage->GetHeight());
	AssertTrue(SavePNG(pImage, szDistricts));

	//An arterial's carriageway is grey.
	psRoad = cLayout.GetRoads()->Get(0);
	x = 0;
	y = psRoad->cRect.GetTop() + gasRoadKinds[CG_Arterial].iPavement;
	psPixels = (ARGB32*)pImage->GetData();
	AssertIntHex(Set32BitColour((uint32)96, (uint32)96, (uint32)104, (uint32)255), psPixels[y * 2 * CITY_CELLS_IN_KILOMETRE * 2 + x]);
	AssertIntHex(GetCityMapColour(&cLayout, 40, 40, CMC_District), psPixels[80 * CITY_CELLS_IN_KILOMETRE * 2 + 80]);

	pImage = DrawCityMap(&cLayout, CMC_Use, 2, LT_Transient);
	AssertTrue(SavePNG(pImage, szUses));
	pRead = LoadPNG(LT_Transient, szUses);
	AssertTrue(pRead.IsNotNull());
	AssertInt(CITY_CELLS_IN_KILOMETRE * 2, pRead->GetWidth());
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every colour on the map is in its key, no two of its colours are the same, and each has a name.
//
//////////////////////////////////////////////////////////////////////////
void TestCityMapKeys(void)
{
	CArrayTemplate<SCityMapKey>	asKeys;
	CCityLayout					cLayout;
	ARGB32						sColour;
	int32						iColours;
	int32						iMissing;
	int32						iSame;
	int32						x;
	int32						y;
	size						ui;
	size						uiOther;

	PlanTestCity(&cLayout, 1);
	for (iColours = 0; iColours < CMC_Max; iColours++)
	{
		asKeys.Init();
		GetCityMapKey((ECityMapColours)iColours, &asKeys);
		AssertTrue(asKeys.NumElements() >= 4);
		iSame = 0;
		for (ui = 0; ui < asKeys.NumElements(); ui++)
		{
			AssertTrue(asKeys.Get(ui)->szName[0] != 0);
			for (uiOther = ui + 1; uiOther < asKeys.NumElements(); uiOther++)
			{
				iSame += (asKeys.Get(ui)->sColour == asKeys.Get(uiOther)->sColour) ? 1 : 0;
			}
		}
		AssertInt(0, iSame);
		AssertTrue(gaszMapColourNames[iColours][0] != 0);
		AssertTrue(GetCityMapNote((ECityMapColours)iColours)[0] != 0);
		if (iColours < CMC_Traffic)
		{
			iMissing = 0;
			for (y = 0; y < cLayout.GetDepth(); y++)
			{
				for (x = 0; x < cLayout.GetWidth(); x++)
				{
					sColour = GetCityMapKeyColour(&cLayout, x, y, (ECityMapColours)iColours);
					for (ui = 0; (ui < asKeys.NumElements()) && (asKeys.Get(ui)->sColour != sColour); ui++)
					{
					}
					iMissing += (ui == asKeys.NumElements()) ? 1 : 0;
				}
			}
			AssertInt(0, iMissing);
		}
		asKeys.Kill();
	}
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart two colours are, each channel's difference added up.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetColourDistance(ARGB32 sColour, ARGB32 sOther)
{
	int32	iFar;
	int32	i;

	iFar = 0;
	for (i = 0; i < 24; i += 8)
	{
		iFar += abs((int32)((sColour >> i) & 0xff) - (int32)((sOther >> i) & 0xff));
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Schools, clinics, police, power stations and train stations look the same among the districts as among the uses, and
// none of them could be taken for a district or for another of them.
//
//////////////////////////////////////////////////////////////////////////
void TestCityMapLandmarks(void)
{
	static const ELotUse		aeUses[] = {LU_School, LU_Clinic, LU_Police, LU_PowerStation};
	CArrayTemplate<SCityMapKey>	asKeys;
	CCityLayout					cLayout;
	SLayoutStation*				psStation;
	SLayoutLot*					psLot;
	ARGB32						asColours[5];
	int32						aiFound[4];
	int32						iWrong;
	int32						iNear;
	size						uiUse;
	size						ui;
	size						uiOther;
	uint16						uiLot;
	int32						x;
	int32						y;

	PlanTestCity(&cLayout, 1);
	memset(aiFound, 0, sizeof(aiFound));
	iWrong = 0;
	for (y = 0; y < cLayout.GetDepth(); y++)
	{
		for (x = 0; x < cLayout.GetWidth(); x++)
		{
			uiLot = cLayout.GetCell(x, y)->uiLot;
			if ((uiLot == CITY_NONE) || (cLayout.GetGround(x, y) != CG_Lot))
			{
				continue;
			}
			psLot = cLayout.GetLots()->Get(uiLot);
			for (uiUse = 0; uiUse < 4; uiUse++)
			{
				if (psLot->eUse == aeUses[uiUse])
				{
					asColours[uiUse] = GetCityMapKeyColour(&cLayout, x, y, CMC_District);
					aiFound[uiUse]++;
					iWrong += (GetCityMapColour(&cLayout, x, y, CMC_District) == GetCityMapColour(&cLayout, x, y, CMC_Use)) ? 0 : 1;
				}
			}
		}
	}
	AssertInt(0, iWrong);
	for (uiUse = 0; uiUse < 4; uiUse++)
	{
		AssertTrue(aiFound[uiUse] > 0);
	}
	AssertTrue(cLayout.GetStations()->NumElements() > 0);
	psStation = cLayout.GetStations()->Get(0);
	asColours[4] = GetCityMapColour(&cLayout, psStation->cRect.GetLeft(), psStation->cRect.GetTop(), CMC_District);
	AssertIntHex(asColours[4], GetCityMapColour(&cLayout, psStation->cRect.GetRight() - 1, psStation->cRect.GetBottom() - 1, CMC_Use));

	//The key begins with the districts.
	asKeys.Init();
	GetCityMapKey(CMC_District, &asKeys);
	iNear = 0;
	for (ui = 0; ui < 5; ui++)
	{
		for (uiOther = 0; uiOther < CD_Max; uiOther++)
		{
			iNear += (GetColourDistance(asColours[ui], asKeys.Get(uiOther)->sColour) < 120) ? 1 : 0;
		}
		for (uiOther = ui + 1; uiOther < 5; uiOther++)
		{
			iNear += (GetColourDistance(asColours[ui], asColours[uiOther]) < 100) ? 1 : 0;
		}
	}
	AssertInt(0, iNear);
	asKeys.Kill();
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
	char			szSheet[] = TEST_MAP_FOLDER _FS_ "Sheet.png";
	char			szReports[] = TEST_MAP_FOLDER _FS_ "Sheet.txt";
	CCityLayout		cLayout;
	Ptr<CImage>		pImage;
	ARGB32*			psPixels;
	CChars			szReport;
	CTextFile		cFile;
	int32			iSeed;
	int32			iSize;
	int32			x;
	int32			y;

	iSize = CITY_CELLS_IN_KILOMETRE;
	szReport.Init();
	pImage = OLMalloc<CImage>(LT_Transient, (uint32)(iSize * 4), (uint32)(iSize * 3), PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	psPixels = (ARGB32*)pImage->GetData();
	for (iSeed = 0; iSeed < 12; iSeed++)
	{
		PlanTestCity(&cLayout, (uint32)iSeed);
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
	cFile.Init(szReport.Text());
	AssertTrue(cFile.Write(szReports));
	cFile.Kill();
	szReport.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertMapTip(const char* szExpected, CCity* pcCity, CCityLayers* pcLayers, SInt32Vec2 sCell, ECityMapColours eColours)
{
	CChars	szTip;

	szTip.Init();
	AppendCityMapTip(&szTip, pcCity->GetLayout(), sCell, eColours, pcLayers);
	AssertString(szExpected, szTip.Text());
	szTip.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A lot says what it is, how high and in what, a street what it is, and a layer how much of it there is.  Everywhere in the city
// says something.
//
//////////////////////////////////////////////////////////////////////////
void TestCityMapTips(void)
{
	CCity			cCity;
	CCityLayers		cLayers;
	CCityLayout*	pcLayout;
	CChars			szTip;
	SLayoutLot*		psLot;
	SInt32Vec2		sCell;
	int32			iLots;
	int32			iSilent;
	bool			bStreet;
	bool			bPavement;
	bool			bLot;

	cCity.Init();
	MakeCity(&cCity, 2, 192, 160);
	cLayers.Init();
	cLayers.Make(&cCity);
	pcLayout = cCity.GetLayout();
	iLots = 0;
	iSilent = 0;
	bStreet = false;
	bPavement = false;
	for (sCell.y = 0; sCell.y < pcLayout->GetDepth(); sCell.y++)
	{
		for (sCell.x = 0; sCell.x < pcLayout->GetWidth(); sCell.x++)
		{
			szTip.Init();
			AppendCityMapTip(&szTip, pcLayout, sCell, CMC_District, &cLayers);
			iSilent += szTip.Empty() ? 1 : 0;
			bStreet = bStreet || szTip.Equals("Street");
			bPavement = bPavement || szTip.Equals("Pavement");
			bLot = szTip.StartsWith("Apartments, ");
			szTip.Kill();
			psLot = pcLayout->GetLotAt(sCell.x, sCell.y);
			if (!bLot || (psLot->uiDistrict == CITY_NONE))
			{
				continue;
			}
			iLots++;
			if (iLots == 1)
			{
				szTip.Init("Apartments, ");
				szTip.Append(psLot->iStoreys)->Append((psLot->iStoreys == 1) ? " storey\n" : " storeys\n");
				AppendCapital(&szTip, gaszDistrictNames[pcLayout->GetDistricts()->Get(psLot->uiDistrict)->eKind]);
				AssertMapTip(szTip.Text(), &cCity, &cLayers, sCell, CMC_District);
				AssertMapTip(szTip.Text(), &cCity, &cLayers, sCell, CMC_Use);

				cLayers.SetGang(sCell, 0);
				szTip.Append("\nStreets of the Copper Dogs");
				AssertMapTip(szTip.Text(), &cCity, &cLayers, sCell, CMC_Gangs);
				szTip.Kill();
			}
		}
	}
	AssertInt(0, iSilent);
	AssertTrue(iLots > 0);
	AssertTrue(bStreet);
	AssertTrue(bPavement);
	AssertMapTip("", &cCity, &cLayers, SInt32Vec2(-1, 5), CMC_District);
	AssertMapTip("", &cCity, &cLayers, SInt32Vec2(5, pcLayout->GetDepth()), CMC_Traffic);

	//Nothing's happened in it yet.
	sCell.Init(0, pcLayout->GetRoads()->Get(0)->cRect.GetTop() + gasRoadKinds[CG_Arterial].iPavement);
	szTip.Init();
	AppendCityMapTip(&szTip, pcLayout, sCell, CMC_Crime, &cLayers);
	AssertTrue(szTip.EndsWith("\nCrime: none"));
	szTip.Kill();
	cLayers.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityMap(void)
{
	CFileUtil	cFileUtil;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	AssertTrue(cFileUtil.RemoveDir(TEST_MAP_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_MAP_FOLDER));

	TestCityMapPictures();
	TestCityMapKeys();
	TestCityMapLandmarks();
	TestCityMapTips();
	TestCityMapSheet();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

