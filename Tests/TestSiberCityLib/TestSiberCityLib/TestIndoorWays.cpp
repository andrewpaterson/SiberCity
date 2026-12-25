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
#include <stdlib.h>
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/FineKind.h"
#include "SiberCityLib/IndoorWays.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestCityPlaces(void)
{
	SPlace	sPlace;

	sPlace = MakeCityPlace(SInt32Vec2(4607, 3001), 37);
	AssertInt(4607, GetPlaceFine(sPlace).x);
	AssertInt(3001, GetPlaceFine(sPlace).y);
	AssertInt(575, GetPlaceCell(sPlace).x);
	AssertInt(375, GetPlaceCell(sPlace).y);
	AssertInt(37, GetPlaceStorey(sPlace));
	AssertInt(CITY_PLACE_INSIDE, GetPlaceStorey(MakeCityPlace(SInt32Vec2(0, 0), CITY_PLACE_INSIDE)));
	AssertFalse(sPlace.Is(MakeCityPlace(SInt32Vec2(4607, 3001), 36)));
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to stand in a room, by its middle.
//
//////////////////////////////////////////////////////////////////////////
static bool FindInRoom(CCityMaker* pcMaker, CRoomFloor* pcFloor, size uiRoom, SPlace* psDest)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sPlace;

	psRoom = pcMaker->mcRooms.GetRoom(uiRoom);
	pcFloor->Load(uiRoom);
	sPlace.Init((psRoom->uiX * 2 + psRoom->uiWidth) * PATTERN_SIZE / 2, (psRoom->uiY * 2 + psRoom->uiDepth) * PATTERN_SIZE / 2);
	if ((pcFloor->NumDoors() > 0) && !pcFloor->IsReached(sPlace))
	{
		pcFloor->Reach(pcFloor->GetDoor(0));
	}
	if (!pcFloor->FindStand(sPlace, &sPlace, pcFloor->NumDoors() > 0))
	{
		return false;
	}
	*psDest = MakeCityPlace(sPlace, psRoom->uiStorey);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every room of every home can be walked to from the street and back again, in lines
// that go through nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestIndoorWaysHomes(void)
{
	CCityMaker					cMaker;
	CFootPaths					cPaths;
	CIndoorWays					cWays;
	CRoomFloor					cFloor;
	CArrayTemplate<SIndoorStep>	asWay;
	SStreetDoor*				psDoor;
	SPlace						sRoom;
	SPlace						sDoor;
	SPlace						sAt;
	size						uiRoom;
	size						ui;
	int32						iNone;
	int32						iBack;
	int32						iWays;
	int32						iWrong;
	int32						iLifts;
	int32						iStairs;
	int32						iUp;

	cMaker.Init();
	cMaker.Make(2, 192, 160);
	cPaths.Init();
	cPaths.Make(&cMaker.mcLayout, &cMaker.mcGrid);
	cWays.Init();
	cWays.Make(&cMaker.mcGrid, &cMaker.mcRooms, &cPaths);
	cFloor.Init(&cMaker.mcGrid, &cMaker.mcRooms);
	asWay.Init();
	AssertTrue(cWays.NumNoWay() <= 2);	//A shack on a roof that no stair comes out on.

	iNone = 0;
	iBack = 0;
	iWays = 0;
	iWrong = 0;
	iLifts = 0;
	iStairs = 0;
	for (uiRoom = 0; uiRoom < cMaker.mcRooms.NumRooms(); uiRoom++)
	{
		if ((cWays.GetRoomWay(uiRoom)->uiDoor == CITY_NONE) || !FindInRoom(&cMaker, &cFloor, uiRoom, &sRoom))
		{
			continue;
		}
		iWays++;
		psDoor = cWays.GetDoor(cWays.GetRoomWay(uiRoom)->uiDoor);
		AssertTrue(cPaths.IsWalkable(psDoor->sOutside.x, psDoor->sOutside.y));
		sDoor = MakeCityPlace(psDoor->sInside, 0);
		if (!cWays.FindWay(&asWay, sDoor, sRoom))
		{
			iNone++;
			continue;
		}
		sAt = sDoor;
		for (ui = 0; ui < asWay.NumElements(); ui++)
		{
			iUp = abs(asWay.Get(ui)->iStorey - GetPlaceStorey(sAt));
			iLifts += asWay.Get(ui)->bLift ? 1 : 0;
			iStairs += ((iUp == 1) && !asWay.Get(ui)->bLift) ? 1 : 0;
			iWrong += ((iUp > 1) && !asWay.Get(ui)->bLift) ? 1 : 0;
			sAt = MakeCityPlace(asWay.Get(ui)->sPlace, asWay.Get(ui)->iStorey);
		}
		iWrong += sAt.Is(sRoom) ? 0 : 1;
		iBack += cWays.FindWay(&asWay, sRoom, sDoor) ? 0 : 1;
	}
	AssertTrue(iWays > 500);
	AssertInt(0, iNone);
	AssertInt(0, iBack);
	AssertInt(0, iWrong);
	AssertTrue(iLifts > 20);
	AssertTrue(iStairs > 100);

	asWay.Kill();
	cFloor.Kill();
	cWays.Kill();
	cPaths.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndoorWays(void)
{
	BeginTests();

	TestCityPlaces();
	TestIndoorWaysHomes();

	TestStatistics();
}

