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
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlanner.h"
#include "SiberCityLib/CityReport.h"
#include "SiberCityLib/StreetBuilder.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


//////////////////////////////////////////////////////////////////////////
//
// An arterial with a street and an alley meeting it from the south.
//
//////////////////////////////////////////////////////////////////////////
void MakeTestJunction(CCityLayout* pcLayout)
{
	CInt32Rect	cRect;

	pcLayout->Init(64, 64);
	cRect.Init(0, 16, 64, 30);
	pcLayout->AddRoad(CG_Arterial, true, &cRect);
	cRect.Init(20, 30, 26, 64);
	pcLayout->AddRoad(CG_Street, false, &cRect);
	cRect.Init(40, 30, 42, 64);
	pcLayout->AddRoad(CG_Alley, false, &cRect);
	pcLayout->MarkCrossings();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStreetFeatures(void)
{
	STestGround			sGround;
	SStreetFeatures		sFeatures;
	uint16				uiProp;
	uint8				uiTurn;

	MakeTestJunction(&sGround.cLayout);
	InitTestGround(&sGround);

	//Across the arterial: pavements, a gutter, a lane line, the middle.
	sGround.cStreets.GetFeatures(5, 16, &sFeatures);
	AssertInt(CG_Pavement, sFeatures.uiGround);
	AssertInt(0, sFeatures.uiKerbs);
	sGround.cStreets.GetFeatures(5, 18, &sFeatures);
	AssertInt(1 << CS_South, sFeatures.uiKerbs);
	AssertInt(0, sFeatures.uiDropped);
	sGround.cStreets.GetFeatures(5, 19, &sFeatures);
	AssertInt(CG_Arterial, sFeatures.uiGround);
	AssertInt(1 << CS_North, sFeatures.uiKerbs);
	AssertInt(SL_None, sFeatures.uiLine);
	sGround.cStreets.GetFeatures(5, 20, &sFeatures);
	AssertInt(SL_Dashes, sFeatures.uiLine);
	AssertInt(CS_South, sFeatures.uiLineSide);
	sGround.cStreets.GetFeatures(5, 22, &sFeatures);
	AssertInt(SL_Centre, sFeatures.uiLine);
	AssertInt(CS_South, sFeatures.uiLineSide);
	sGround.cStreets.GetFeatures(5, 23, &sFeatures);
	AssertInt(SL_Centre, sFeatures.uiLine);
	AssertInt(CS_North, sFeatures.uiLineSide);
	sGround.cStreets.GetFeatures(5, 25, &sFeatures);
	AssertInt(SL_Dashes, sFeatures.uiLine);
	AssertInt(CS_North, sFeatures.uiLineSide);

	//The street's crossing, and the corner of its pavement: dropped both ways, with the lights.
	sGround.cStreets.GetFeatures(22, 27, &sFeatures);
	AssertInt(SL_Crossing, sFeatures.uiLine);
	AssertInt(CS_East, sFeatures.uiLineSide);
	sGround.cStreets.GetFeatures(20, 27, &sFeatures);
	AssertInt((1 << CS_North) | (1 << CS_East), sFeatures.uiKerbs);
	AssertInt((1 << CS_North) | (1 << CS_East), sFeatures.uiDropped);
	AssertInt(ST_TrafficLight, sFeatures.uiThing);
	AssertInt(CS_East, sFeatures.uiThingSide);
	AssertTrue(GetStreetProp(&sFeatures, &uiProp, &uiTurn));
	AssertInt(PR_TrafficLight, uiProp);
	AssertInt(CS_East, uiTurn);

	//Where the alley comes out, the kerb is dropped but there's no crossing.
	sGround.cStreets.GetFeatures(40, 27, &sFeatures);
	AssertInt(1 << CS_North, sFeatures.uiDropped);
	AssertInt(0, sFeatures.uiCrossings);
	sGround.cStreets.GetFeatures(40, 30, &sFeatures);
	AssertInt(CG_Alley, sFeatures.uiGround);
	AssertInt(CS_East, sFeatures.uiLineSide);

	//In an alley it's against the wall, and a drain is part of the ground.
	sFeatures.uiThing = ST_SteamVent;
	AssertTrue(GetStreetProp(&sFeatures, &uiProp, &uiTurn));
	AssertInt(PR_SteamVent, uiProp);
	AssertInt(CS_West, uiTurn);
	sFeatures.uiThing = ST_Drain;
	AssertFalse(GetStreetProp(&sFeatures, &uiProp, &uiTurn));

	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
// A kerb is one cell above the road beside it, all along it.
//
//////////////////////////////////////////////////////////////////////////
void TestStreetCells(void)
{
	STestGround			sGround;
	STurnedPattern		sNorth;
	STurnedPattern		sSouth;
	int32				y;
	int32				x;

	MakeTestJunction(&sGround.cLayout);
	InitTestGround(&sGround);
	sGround.cStreets.Build();

	x = 6 * 8 + 6;
	y = 19 * 8;	//The carriageway's first fine cell.
	AssertInt(FK_ConcreteKerb, sGround.cGrid.GetKind(x, y - 1, PAVEMENT_SURFACE_Z));
	AssertInt(FK_PavingSlab, sGround.cGrid.GetKind(x, y - 2, PAVEMENT_SURFACE_Z));
	AssertInt(FK_Air, sGround.cGrid.GetKind(x, y - 1, PAVEMENT_SURFACE_Z + 1));
	AssertInt(FK_Gutter, sGround.cGrid.GetKind(x, y, ROAD_SURFACE_Z));
	AssertInt(FK_Air, sGround.cGrid.GetKind(x, y, PAVEMENT_SURFACE_Z));
	AssertInt(FK_Asphalt, sGround.cGrid.GetKind(x, y + 1, ROAD_SURFACE_Z));
	AssertInt(FK_YellowRoadLine, sGround.cGrid.GetKind(x, 23 * 8 - 1, ROAD_SURFACE_Z));
	AssertInt(FK_YellowRoadLine, sGround.cGrid.GetKind(x, 23 * 8, ROAD_SURFACE_Z));
	AssertInt(FK_Asphalt, sGround.cGrid.GetKind(x, 23 * 8 + 1, ROAD_SURFACE_Z));
	AssertInt(FK_Earth, sGround.cGrid.GetKind(4, 4, PAVEMENT_SURFACE_Z));
	AssertInt(FK_Cobble, sGround.cGrid.GetKind(40 * 8 + 1, 60 * 8, PAVEMENT_SURFACE_Z));
	AssertInt(FK_AlleyGutter, sGround.cGrid.GetKind(41 * 8, 60 * 8, PAVEMENT_SURFACE_Z));
	AssertInt(FK_DroppedKerb, sGround.cGrid.GetKind(40 * 8 + 1, 27 * 8, PAVEMENT_SURFACE_Z));

	//There's no gutter where the kerb's dropped, for the alley or a crossing.
	AssertInt(FK_Asphalt, sGround.cGrid.GetKind(40 * 8 + 1, 27 * 8 - 1, ROAD_SURFACE_Z));
	AssertInt(FK_Gutter, sGround.cGrid.GetKind(44 * 8 + 1, 27 * 8 - 1, ROAD_SURFACE_Z));
	AssertInt(FK_Asphalt, sGround.cGrid.GetKind(20 * 8 + 1, 27 * 8 - 1, ROAD_SURFACE_Z));

	//The lights at the corner stand on the pavement and aren't in its pattern.
	AssertInt(1, sGround.cGrid.GetLevels(20, 27));
	AssertInt(FK_Pole, sGround.cGrid.GetKind(20 * 8 + 6, 27 * 8 + 1, PAVEMENT_SURFACE_Z + 1));
	AssertInt(FK_Air, sGround.cGrid.GetPatternKind(20 * 8 + 6, 27 * 8 + 1, PAVEMENT_SURFACE_Z + 1));

	//The two halves of the arterial are one pattern, turned half round.
	sNorth = sGround.cGrid.GetPattern(6, 22, 0);
	sSouth = sGround.cGrid.GetPattern(6, 23, 0);
	AssertInt(sNorth.uiPattern, sSouth.uiPattern);
	AssertInt(2, (sSouth.uiTurn - sNorth.uiTurn) & 3);

	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClassBlocks(void)
{
	SFinePattern	sPattern;
	SClassBlock		sBlock;

	ClearPattern(&sPattern);
	AssertInt(FC_Air, GetOnlyClass(&sPattern));
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 8, FK_Brick);
	sPattern.auiKinds[7] = FK_Concrete;
	AssertInt(FC_Wall, GetOnlyClass(&sPattern));
	sPattern.auiKinds[GetFineIndex(3, 5, 6)] = FK_GlassPane;
	AssertInt(FC_Max, GetOnlyClass(&sPattern));
	MakeClassBlock(&sPattern, &sBlock);
	AssertInt(FC_Glass, GetBlockClass(&sBlock, 3, 5, 6));
	AssertInt(FC_Wall, GetBlockClass(&sBlock, 2, 5, 6));
	AssertInt(FC_Wall, GetBlockClass(&sBlock, 7, 7, 7));
	AssertSize(256, sizeof(SClassBlock));
}


//////////////////////////////////////////////////////////////////////////
//
// The streets of whole cities: how many patterns and pictures they need.
// Another seed's streets need hardly any more.
//
//////////////////////////////////////////////////////////////////////////
void TestStreetSizes(void)
{
	char				szDirectory[] = "Output" _FS_ "Streets";
	CFileUtil			cFileUtil;
	CTextFile			cFile;
	CCityLayout			cLayout;
	CCityGrid			cGrid;
	CPatternTable		cTable;
	CStreetBuilder		cBuilder;
	CPictureList		cPictures;
	SCitySizes			sSizes;
	CChars				szReport;
	uint32				uiSeed;
	size				ui;
	size				uiUses;
	size				uiFirst;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));
	szReport.Init();
	cTable.Init();
	uiFirst = 0;
	for (uiSeed = 1; uiSeed <= 3; uiSeed++)
	{
		PlanTestCity(&cLayout, uiSeed);
		cGrid.Init(cLayout.GetWidth(), cLayout.GetDepth(), &cTable);
		cBuilder.Init(&cLayout, &cGrid);
		cBuilder.Build();
		cPictures.Init();
		cPictures.Gather(&cGrid);
		GetCitySizes(&cGrid, &cPictures, &sSizes);
		ReportCity(&cGrid, &cPictures, &szReport);

		AssertTrue(sSizes.uiPatterns < 80);
		AssertTrue(sSizes.uiPictures < 200);
		uiFirst = (uiSeed == 1) ? sSizes.uiPatterns : uiFirst;
		AssertTrue(sSizes.uiPatterns <= uiFirst + 8);
		uiUses = 0;
		for (ui = 0; ui < cPictures.NumPictures(); ui++)
		{
			uiUses += cPictures.Get(ui)->uiUses;
			AssertTrue((ui == 0) || (cPictures.Get(ui)->uiUses <= cPictures.Get(ui - 1)->uiUses));
			AssertTrue(cPictures.Find(cPictures.Get(ui)->uiHash) == cPictures.Get(ui));
			AssertTrue(cPictures.Find(cPictures.Get(ui)->uiPattern, cPictures.Get(ui)->uiTurn, cPictures.Get(ui)->uiSlope) == cPictures.Get(ui));
		}
		AssertSize(sSizes.uiCells, uiUses);

		cPictures.Kill();
		cBuilder.Kill();
		cGrid.Kill();
		cLayout.Kill();
	}
	cTable.Kill();

	cFile.Init(szReport.Text());
	AssertTrue(cFile.Write("Output" _FS_ "Streets" _FS_ "Sizes.txt"));
	cFile.Kill();
	szReport.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// By the kerb on its left, both halves on the level and neither on a
// crossing.
//
//////////////////////////////////////////////////////////////////////////
void TestStreetParking(void)
{
	CCity			cCity;
	CCityLayout*	pcLayout;
	CCityGrid*		pcGrid;
	SCityProp*		psProp;
	SCityProp*		psTail;
	SInt32Vec2		sLeft;
	SInt32Vec2		sBehind;
	uint8			uiTurn;
	size			uiProps;
	int32			iParked;
	int32			iWrong;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, 3, 256, 192);
	pcLayout = cCity.GetLayout();
	pcGrid = cCity.GetGrid();
	iParked = 0;
	iWrong = 0;
	for (y = 0; y < pcLayout->GetDepth(); y++)
	{
		for (x = 0; x < pcLayout->GetWidth(); x++)
		{
			uiProps = pcGrid->GetProps(x, y, &psProp);
			if ((pcLayout->GetGround(x, y) > CG_Street) || (uiProps == 0) || !IsVehicle(psProp->uiProp))
			{
				continue;
			}
			iWrong += ((uiProps == 1) && (pcLayout->GetGround(x, y) == CG_Street) && ((pcLayout->GetCell(x, y)->uiMarks & LAYOUT_CROSSING) == 0)) ? 0 : 1;
			iWrong += (pcGrid->GetSlope(x, y) == SLOPE_FLAT) ? 0 : 1;
			if (IsTail(psProp->uiProp))
			{
				continue;
			}

			iParked++;
			uiTurn = psProp->uiPlace >> PROP_TURN_SHIFT;
			sLeft = GetSideStep((ECitySide)((uiTurn + 3) & 3));
			sBehind = GetSideStep((ECitySide)((uiTurn + 2) & 3));
			iWrong += (pcLayout->GetGround(x + sLeft.x, y + sLeft.y) == CG_Pavement) ? 0 : 1;
			iWrong += (pcLayout->GetGround(x + sLeft.x + sBehind.x, y + sLeft.y + sBehind.y) == CG_Pavement) ? 0 : 1;
			iWrong += ((pcGrid->GetProps(x + sBehind.x, y + sBehind.y, &psTail) == 1) && (psTail->uiProp == GetOtherHalf(psProp->uiProp)) && (psTail->uiLevel == psProp->uiLevel)) ? 0 : 1;
			iWrong += (pcGrid->GetGroundHeight(x, y) == pcGrid->GetGroundHeight(x + sBehind.x, y + sBehind.y)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iParked > 20);
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStreetBuilder(void)
{
	BeginTests();

	TestClassBlocks();
	TestStreetFeatures();
	TestStreetCells();
	TestStreetSizes();
	TestStreetParking();

	TestStatistics();
}

