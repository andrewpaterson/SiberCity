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
#include <stdlib.h>
#include "BaseLib/StdRandom.h"
#include "SiberCityLib/CityLayout.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLayoutEmpty(void)
{
	CCityLayout		cLayout;

	cLayout.Init(20, 10);
	AssertInt(20, cLayout.GetWidth());
	AssertInt(10, cLayout.GetDepth());
	AssertTrue(cLayout.IsInside(19, 9));
	AssertFalse(cLayout.IsInside(20, 9));
	AssertFalse(cLayout.IsInside(0, -1));
	AssertInt(CG_Lot, cLayout.GetGround(19, 9));
	AssertInt(CG_Max, cLayout.GetGround(-1, 0));
	AssertNull(cLayout.GetCell(0, 10));
	AssertInt(CITY_NONE, cLayout.GetCell(3, 3)->uiRoad);
	AssertInt(CITY_NONE, cLayout.GetCell(3, 3)->uiLot);
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's at a game cell, on a road and on a lot, and where there's neither.
//
//////////////////////////////////////////////////////////////////////////
void TestCityLayoutWhatsAt(void)
{
	CCityLayout			cLayout;
	CInt32Rect			cRect;
	SLayoutBlock*		psBlock;
	SLayoutDistrict*	psDistrict;
	uint16				uiLot;

	cLayout.Init(40, 40);
	cRect.Init(0, 10, 40, 16);
	cLayout.AddRoad(CG_Street, true, &cRect);
	cRect.Init(0, 16, 40, 40);
	psBlock = cLayout.AddBlock(&cRect, LK_None, CITY_NONE);
	AssertTrue(psBlock->bEdge);
	AssertFalse(psBlock->bArterial);
	AssertFalse(psBlock->bDocks);
	AssertInt(CD_Max, psBlock->eDistrict);
	AssertInt(CITY_NONE, psBlock->uiDistrict);
	AssertInt(24, psBlock->cRect.GetHeight());
	psBlock->eDistrict = CD_Industry;
	psBlock->uiDistrict = 0;
	psDistrict = cLayout.GetDistricts()->Add();
	psDistrict->eKind = CD_Industry;
	cRect.Init(4, 16, 12, 24);
	uiLot = cLayout.AddLot(&cRect, 0);
	cLayout.SetDistricts();

	AssertPointer(cLayout.GetLots()->Get(uiLot), cLayout.GetLotAt(4, 16));
	AssertPointer(cLayout.GetLots()->Get(uiLot), cLayout.GetLotAt(11, 23));
	AssertNull(cLayout.GetLotAt(12, 23));
	AssertNull(cLayout.GetLotAt(4, 15));
	AssertNull(cLayout.GetLotAt(4, 40));
	AssertPointer(cLayout.GetRoads()->Get(0), cLayout.GetRoadAt(4, 15));
	AssertNull(cLayout.GetRoadAt(4, 16));
	AssertNull(cLayout.GetRoadAt(-1, 15));
	AssertInt(CD_Industry, cLayout.GetDistrictAt(30, 30, CD_LightHousing));
	AssertInt(CD_LightHousing, cLayout.GetDistrictAt(4, 12, CD_LightHousing));
	AssertInt(CD_LightHousing, cLayout.GetDistrictAt(40, 30, CD_LightHousing));
	AssertInt(CD_Industry, cLayout.GetDistrictOf(cLayout.GetLotAt(4, 16)));

	cRect.Init(10, 20, 20, 30);
	AssertFalse(cLayout.AddBlock(&cRect, LK_Canal, 1)->bEdge);
	AssertInt(1, cLayout.GetBlocks()->Get(1)->uiLine);
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An arterial along x with a street meeting it from the south.
//
//////////////////////////////////////////////////////////////////////////
void TestCityLayoutTJunction(void)
{
	CCityLayout		cLayout;
	CInt32Rect		cRect;
	int32			x;

	cLayout.Init(40, 40);
	cRect.Init(0, 10, 40, 24);
	AssertInt(0, cLayout.AddRoad(CG_Arterial, true, &cRect));
	cRect.Init(15, 24, 21, 40);
	AssertInt(1, cLayout.AddRoad(CG_Street, false, &cRect));
	cLayout.MarkCrossings();

	//Across the arterial, away from the street.
	AssertInt(CG_Lot, cLayout.GetGround(3, 9));
	AssertInt(CG_Pavement, cLayout.GetGround(3, 10));
	AssertInt(CG_Pavement, cLayout.GetGround(3, 12));
	AssertInt(CG_Arterial, cLayout.GetGround(3, 13));
	AssertInt(CG_Arterial, cLayout.GetGround(3, 20));
	AssertInt(CG_Pavement, cLayout.GetGround(3, 21));
	AssertInt(CG_Pavement, cLayout.GetGround(3, 23));
	AssertInt(CG_Lot, cLayout.GetGround(3, 24));
	AssertInt(LAYOUT_ALONG_X, cLayout.GetCell(3, 13)->uiMarks);

	//The street's carriageway goes through the arterial's pavement, and people cross there.
	AssertInt(CG_Pavement, cLayout.GetGround(15, 23));
	AssertInt(CG_Street, cLayout.GetGround(16, 23));
	AssertInt(CG_Street, cLayout.GetGround(19, 21));
	AssertInt(CG_Pavement, cLayout.GetGround(20, 21));
	AssertInt(LAYOUT_ALONG_Y | LAYOUT_CROSSING, cLayout.GetCell(16, 21)->uiMarks);
	AssertInt(LAYOUT_ALONG_Y | LAYOUT_CROSSING, cLayout.GetCell(19, 23)->uiMarks);
	AssertInt(LAYOUT_ALONG_Y, cLayout.GetCell(16, 24)->uiMarks);

	//And they cross the arterial in line with each of the street's pavements.
	for (x = 0; x < 40; x++)
	{
		AssertBool((x == 15) || (x == 20), (cLayout.GetCell(x, 15)->uiMarks & LAYOUT_CROSSING) != 0);
	}
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLayoutCrossroads(void)
{
	CCityLayout		cLayout;
	CInt32Rect		cRect;

	cLayout.Init(40, 40);
	cRect.Init(0, 10, 40, 24);
	cLayout.AddRoad(CG_Arterial, true, &cRect);
	cRect.Init(14, 0, 28, 40);
	cLayout.AddRoad(CG_Arterial, false, &cRect);
	cLayout.MarkCrossings();

	AssertInt(LAYOUT_ALONG_X | LAYOUT_ALONG_Y, cLayout.GetCell(17, 13)->uiMarks);
	AssertInt(LAYOUT_ALONG_X | LAYOUT_ALONG_Y, cLayout.GetCell(24, 20)->uiMarks);
	AssertInt(LAYOUT_ALONG_X | LAYOUT_CROSSING, cLayout.GetCell(16, 13)->uiMarks);
	AssertInt(LAYOUT_ALONG_Y | LAYOUT_CROSSING, cLayout.GetCell(17, 12)->uiMarks);
	AssertInt(CG_Pavement, cLayout.GetGround(16, 12));
	AssertInt(CG_Pavement, cLayout.GetGround(14, 10));
	AssertInt(CG_Lot, cLayout.GetGround(13, 9));
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An alley stops at the pavement.
//
//////////////////////////////////////////////////////////////////////////
void TestCityLayoutAlley(void)
{
	CCityLayout		cLayout;
	CInt32Rect		cRect;

	cLayout.Init(40, 40);
	cRect.Init(0, 10, 40, 16);
	cLayout.AddRoad(CG_Street, true, &cRect);
	cRect.Init(20, 16, 22, 40);
	cLayout.AddRoad(CG_Alley, false, &cRect);
	cLayout.MarkCrossings();

	AssertInt(CG_Alley, cLayout.GetGround(20, 16));
	AssertInt(CG_Alley, cLayout.GetGround(21, 39));
	AssertInt(CG_Pavement, cLayout.GetGround(20, 15));
	AssertInt(CG_Lot, cLayout.GetGround(22, 16));
	AssertInt(LAYOUT_ALONG_X, cLayout.GetCell(20, 14)->uiMarks);
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLayoutLotFront(void)
{
	CCityLayout		cLayout;
	CInt32Rect		cRect;
	SLayoutBlock*	psBlock;
	SLayoutLot*		psLot;

	cLayout.Init(60, 60);
	cRect.Init(0, 0, 60, 6);
	cLayout.AddRoad(CG_Street, true, &cRect);
	cRect.Init(0, 6, 14, 60);
	cLayout.AddRoad(CG_Arterial, false, &cRect);
	psBlock = cLayout.GetBlocks()->Add();
	psBlock->cRect.Init(14, 6, 60, 60);
	psBlock->uiDistrict = CITY_NONE;

	cRect.Init(14, 6, 40, 20);
	AssertInt(0, cLayout.AddLot(&cRect, 0));
	cRect.Init(40, 6, 60, 20);
	AssertInt(1, cLayout.AddLot(&cRect, 0));
	cRect.Init(40, 20, 60, 60);
	AssertInt(2, cLayout.AddLot(&cRect, 0));

	psLot = cLayout.GetLots()->Get(0);
	AssertInt(CS_West, psLot->eFront);
	AssertInt(CG_Arterial, psLot->eFrontRoad);
	psLot = cLayout.GetLots()->Get(1);
	AssertInt(CS_North, psLot->eFront);
	AssertInt(CG_Street, psLot->eFrontRoad);
	psLot = cLayout.GetLots()->Get(2);
	AssertInt(CG_Max, psLot->eFrontRoad);
	AssertInt(1, cLayout.GetCell(59, 19)->uiLot);
	AssertInt(2, cLayout.GetCell(59, 20)->uiLot);
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLayoutRandomCut(void)
{
	CRandom		cRandom;
	int32		iTry;
	int32		iFirst;
	int32		iSecond;
	int32		iThird;

	cRandom.Init(7);
	for (iTry = 0; iTry < 200; iTry++)
	{
		iFirst = GetRandomCut(&cRandom, 124, 3, 6, 30, 45);
		iSecond = GetRandomCut(&cRandom, 124 - iFirst - 6, 2, 6, 30, 45);
		iThird = 124 - iFirst - iSecond - 12;
		AssertTrue((iFirst >= 30) && (iFirst <= 45));
		AssertTrue((iSecond >= 30) && (iSecond <= 45));
		AssertTrue((iThird >= 30) && (iThird <= 45));
	}
	AssertInt(50, GetRandomCut(&cRandom, 50, 1, 6, 30, 45));
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The sides in turn, and what goes along x or along y by one set of sums.
//
//////////////////////////////////////////////////////////////////////////
static void TestCitySides(void)
{
	CInt32Rect	cRect;
	CInt32Rect	cMade;
	SInt32Vec2	sCell;
	int32		iSide;
	int32		i;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		AssertInt(iSide, GetOppositeSide(GetOppositeSide(iSide)));
		AssertInt(iSide, GetSideBefore(GetSideAfter(iSide)));
		AssertInt(GetOppositeSide(iSide), GetSideAfter(GetSideAfter(iSide)));
		sCell = GetBeside(10, 20, (ECitySide)iSide);
		AssertInt(iSide, GetSideTo(SInt32Vec2(10, 20), sCell));
		AssertInt(1, abs(sCell.x - 10) + abs(sCell.y - 20));
		sCell = GetSideAlong(iSide);
		AssertInt(0, sCell.x * GetSideStep((ECitySide)iSide).x + sCell.y * GetSideStep((ECitySide)iSide).y);
		AssertBool((iSide == CS_East) || (iSide == CS_South), IsSeenSide(iSide));
	}
	AssertInt(CS_North, GetSideOver(true, false));
	AssertInt(CS_South, GetSideOver(true, true));
	AssertInt(CS_West, GetSideOver(false, false));
	AssertInt(CS_East, GetSideOver(false, true));
	AssertInt(CS_East, GetSideOn(true, false));
	AssertInt(CS_North, GetSideOn(false, true));

	//A road of 30 by 4 either way round: each sum is the same along it, and there and back.
	for (i = 0; i < 2; i++)
	{
		InitAlong(&cRect, i == 0, 5, 35, 8, 12);
		AssertInt((i == 0) ? 30 : 4, cRect.GetWidth());
		AssertInt((i == 0) ? 4 : 30, cRect.GetHeight());
		AssertInt(30, GetLength(&cRect, i == 0));
		AssertInt(4, GetBreadth(&cRect, i == 0));
		AssertInt(5, GetStart(&cRect, i == 0));
		AssertInt(35, GetEnd(&cRect, i == 0));
		AssertInt(8, GetStart(&cRect, i != 0));
		AssertInt(12, GetEnd(&cRect, i != 0));
		sCell = GetCellAlong(&cRect, i == 0, 7, 3);
		AssertInt(12, GetAlongOf(sCell, i == 0));
		AssertInt(11, GetAlongOf(sCell, i != 0));
		AssertInt(7, GetAlong(&cRect, i == 0, sCell.x, sCell.y));
		AssertInt(3, GetAcross(&cRect, i == 0, sCell.x, sCell.y));
		InitAlong(&cMade, i == 0, GetStart(&cRect, i == 0), GetEnd(&cRect, i == 0), GetStart(&cRect, i != 0), GetEnd(&cRect, i != 0));
		AssertTrue((cMade.GetLeft() == cRect.GetLeft()) && (cMade.GetTop() == cRect.GetTop()) && (cMade.GetRight() == cRect.GetRight()) && (cMade.GetBottom() == cRect.GetBottom()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A cell of a lot by how far along its front and how far back from it, whichever
// side that's on, and the same back again.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityLotPlaces(void)
{
	SLayoutLot	sLot;
	SInt32Vec2	sCell;
	int32		iSide;
	int32		iAlong;
	int32		iBack;

	memset(&sLot, 0, sizeof(SLayoutLot));
	sLot.cRect.Init(10, 20, 17, 32);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sLot.eFront = (ECitySide)iSide;
		AssertInt(IsAlongX(iSide) ? 12 : 7, GetLotLength(&sLot));
		AssertInt(IsAlongX(iSide) ? 7 : 12, GetLotDepth(&sLot));

		//Straight out from the front is out of the lot, and straight back from it isn't.
		sCell = GetLotPlace(&sLot, 3, 0);
		AssertTrue(sLot.cRect.ContainsPoint(sCell.x, sCell.y));
		AssertInt(0, GetInFrom(&sLot.cRect, (ECitySide)iSide, sCell.x, sCell.y));
		sCell = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
		AssertFalse(sLot.cRect.ContainsPoint(sCell.x, sCell.y));
		AssertInt(-1, GetInFrom(&sLot.cRect, (ECitySide)iSide, sCell.x, sCell.y));

		sCell = GetLotPlace(&sLot, 3, 5);
		AssertInt(3, IsAlongX(iSide) ? sCell.y - 20 : sCell.x - 10);
		GetPlaceInLot(&sLot, sCell.x, sCell.y, &iAlong, &iBack);
		AssertInt(3, iAlong);
		AssertInt(5, iBack);
		AssertInt(GetLotDepth(&sLot) - 1 - 5, GetInFrom(&sLot.cRect, GetOppositeSide(iSide), sCell.x, sCell.y));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLayout(void)
{
	BeginTests();

	TestCitySides();
	TestCityLotPlaces();
	TestCityLayoutEmpty();
	TestCityLayoutWhatsAt();
	TestCityLayoutTJunction();
	TestCityLayoutCrossroads();
	TestCityLayoutAlley();
	TestCityLayoutLotFront();
	TestCityLayoutRandomCut();

	TestStatistics();
}

