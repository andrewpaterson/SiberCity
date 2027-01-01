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
#include "BaseLib/GlobalMemory.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CityTour.h"
#include "SiberCityLib/CityUnits.h"
#include "SiberCityLib/SightBlobs.h"
#include "TestLib/Assert.h"


#define TOUR_GOES	2000


static SInt32Vec3 GetCellMiddle(int32 x, int32 y) { return SInt32Vec3(x * TRAFFIC_CELL + TRAFFIC_CELL / 2, y * TRAFFIC_CELL + TRAFFIC_CELL / 2, 0); }


/** The most that are together come first, wherever the blocks' edges are, each is counted once, and those on their own aren't at all. **/
static void TestSightBlobs(void)
{
	CSightBlobs		cBlobs;
	SSightBlob		sBlob;
	int32			i;

	cBlobs.Init(SInt32Vec2(64, 48), 4);
	AssertFalse(cBlobs.TakeMost(0, &sBlob));
	for (i = 0; i < 5; i++)
	{
		cBlobs.Add(GetCellMiddle(13 + i, 20), (uint16)i);  //Over the edge between two blocks.
	}
	for (i = 0; i < 3; i++)
	{
		cBlobs.Add(GetCellMiddle(62, 45 + i), (uint16)(10 + i));
	}
	cBlobs.Add(GetCellMiddle(40, 20), 20);
	cBlobs.Add(SInt32Vec3(-TRAFFIC_CELL, TRAFFIC_CELL, 0), 21);  //On its way in.

	AssertTrue(cBlobs.TakeMost(2, &sBlob));
	AssertInt(5, sBlob.iMany);
	AssertInt(2, cBlobs.GetPoint(sBlob.uiPoint)->uiWho);
	AssertTrue(cBlobs.TakeMost(2, &sBlob));
	AssertInt(3, sBlob.iMany);
	AssertInt(11, cBlobs.GetPoint(sBlob.uiPoint)->uiWho);
	AssertFalse(cBlobs.TakeMost(2, &sBlob));
	AssertTrue(cBlobs.TakeMost(1, &sBlob));
	AssertTrue(cBlobs.TakeMost(1, &sBlob));
	AssertInt(1, sBlob.iMany);
	AssertFalse(cBlobs.TakeMost(1, &sBlob));
	cBlobs.Kill();
}


/** It goes at once, and then once a minute for as long as it's on. **/
static void TestCityTourTimes(void)
{
	CCityTour	cTour;

	cTour.Init(1);
	AssertFalse(cTour.IsOn());
	AssertFalse(cTour.TakeDue(5000));
	cTour.Start(5000);
	AssertTrue(cTour.IsOn());
	AssertInt(0, cTour.GetWait(5000));
	AssertTrue(cTour.TakeDue(5000));
	AssertFalse(cTour.TakeDue(5000));
	AssertInt(60000, cTour.GetWait(5000));
	AssertFalse(cTour.TakeDue(64999));
	AssertInt(1, cTour.GetWait(64999));
	AssertTrue(cTour.TakeDue(65020));
	AssertInt(60000, cTour.GetWait(65020));
	cTour.Stop();
	AssertFalse(cTour.TakeDue(1000000));
	cTour.Start(1000000);
	AssertTrue(cTour.TakeDue(1000000));
	cTour.Kill();
}


/** Seven goes of ten are to something that's going on.  The rest are all over the city, upstairs too, and never where there's no storey. **/
static void TestCityTourPlaces(void)
{
	CCity			cCity;
	CCityTour		cTour;
	SLayoutCell*	psCell;
	SPlace			sPlace;
	SInt32Vec2		sCell;
	int32			iSights;
	int32			iWrong;
	int32			iUpstairs;
	int32			iQuarters;
	int32			iStoreys;
	int32			i;

	cCity.Init();
	MakeCity(&cCity, 2, 192, 160);
	cTour.Init(3);
	iSights = 0;
	iWrong = 0;
	iUpstairs = 0;
	iQuarters = 0;
	for (i = 0; i < TOUR_GOES; i++)
	{
		iSights += cTour.PickSight() ? 1 : 0;
		sPlace = cTour.PickPlace(&cCity);
		sCell = GetPlaceCell(sPlace);
		psCell = cCity.GetLayout()->GetCell(sCell.x, sCell.y);
		iStoreys = ((psCell != NULL) && (psCell->uiLot != CITY_NONE)) ? cCity.GetLayout()->GetLots()->Get(psCell->uiLot)->iStoreys : 0;
		iWrong += ((sCell.x < CITY_TOUR_EDGE) || (sCell.y < CITY_TOUR_EDGE) || (sCell.x >= 192 - CITY_TOUR_EDGE) || (sCell.y >= 160 - CITY_TOUR_EDGE)) ? 1 : 0;
		iWrong += ((GetPlaceStorey(sPlace) > 0) && (GetPlaceStorey(sPlace) >= iStoreys)) ? 1 : 0;
		iUpstairs += (GetPlaceStorey(sPlace) > 0) ? 1 : 0;
		iQuarters |= 1 << ((sCell.x / 96) + (sCell.y / 80) * 2);
	}
	AssertTrue((iSights > TOUR_GOES * 66 / 100) && (iSights < TOUR_GOES * 74 / 100));
	AssertInt(0, iWrong);
	AssertTrue(iUpstairs > TOUR_GOES / 20);
	AssertInt(15, iQuarters);
	cTour.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityTour(void)
{
	BeginTests();

	TestSightBlobs();
	TestCityTourTimes();
	TestCityTourPlaces();

	TestStatistics();
}

