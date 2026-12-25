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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/PropBoxes.h"
#include "SiberCityLib/RoomFurnisher.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// How many can sleep in a home, by the beds that are there.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountBeds(CCityMaker* pcMaker, SCityHome* psHome)
{
	SCityRoom*	psRoom;
	SCityProp*	psProp;
	size		uiRoom;
	size		uiProps;
	int32		iBeds;
	int32		x;
	int32		y;

	iBeds = 0;
	for (uiRoom = psHome->uiFirstRoom; uiRoom < (size)psHome->uiFirstRoom + psHome->uiRooms; uiRoom++)
	{
		psRoom = pcMaker->mcRooms.GetRoom(uiRoom);
		for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
		{
			for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
			{
				if (pcMaker->mcRooms.GetCell(x, y, psRoom->uiStorey)->uiRoom != uiRoom)
				{
					continue;
				}
				for (uiProps = pcMaker->mcGrid.GetProps(x, y, &psProp); uiProps > 0; uiProps--)
				{
					iBeds += (psProp->uiLevel == pcMaker->mcGrid.GetGroundLevel(x, y) + psRoom->uiStorey * LEVELS_IN_STOREY) ? GetBedPlaces(psProp->uiProp) : 0;
					psProp++;
				}
			}
		}
	}
	return iBeds;
}


//////////////////////////////////////////////////////////////////////////
//
// Every home has somewhere to sleep for all who live there.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFurnisherBeds(void)
{
	CCityMaker	cMaker;
	SCityHome*	psHome;
	size		ui;
	int32		iShort;
	int32		iNone;

	cMaker.Init();
	cMaker.Make(3, 192, 160);
	AssertTrue(cMaker.mcRooms.NumHomes() > 50);
	AssertTrue(cMaker.muiFurnishings > cMaker.mcRooms.NumRooms() * 2);
	iShort = 0;
	iNone = 0;
	for (ui = 0; ui < cMaker.mcRooms.NumHomes(); ui++)
	{
		psHome = cMaker.mcRooms.GetHome(ui);
		iShort += (CountBeds(&cMaker, psHome) < psHome->uiBeds) ? 1 : 0;
		iNone += (IsHomeKind(psHome->uiKind) && (psHome->uiBeds == 0)) ? 1 : 0;
	}
	AssertInt(0, iShort);
	AssertInt(0, iNone);
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Once it's all there, every door of a room can still be walked to from the
// others, past everything in it.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFurnisherWays(void)
{
	CCityMaker	cMaker;
	CRoomFloor	cFloor;
	SCityRoom*	psRoom;
	size		uiRoom;
	size		ui;
	int32		iShut;
	int32		iDoorless;

	cMaker.Init();
	cMaker.Make(2, 192, 160);
	cFloor.Init(&cMaker.mcGrid, &cMaker.mcRooms);
	iShut = 0;
	iDoorless = 0;
	for (uiRoom = 0; uiRoom < cMaker.mcRooms.NumRooms(); uiRoom++)
	{
		psRoom = cMaker.mcRooms.GetRoom(uiRoom);
		if ((psRoom->uiKind == RK_Core) || (psRoom->uiKind == RK_None) || (psRoom->uiCells == 0))
		{
			continue;
		}
		cFloor.Load(uiRoom);
		if (cFloor.NumDoors() == 0)
		{
			iDoorless += (psRoom->uiKind == RK_Store) ? 0 : 1;	//One may be shut up.
			continue;
		}
		cFloor.Reach(cFloor.GetDoor(0));
		for (ui = 0; ui < cFloor.NumDoors(); ui++)
		{
			iShut += cFloor.IsReached(cFloor.GetDoor(ui)) ? 0 : 1;
		}
	}
	AssertInt(0, iShut);
	AssertInt(0, iDoorless);
	cFloor.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's put on a room's floor is in the way there and nowhere else, until
// it's taken away.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomFloorPut(void)
{
	CCityMaker	cMaker;
	CRoomFloor	cFloor;
	SInt32Vec2	sPlace;
	SInt32Vec2	sNext;
	size		uiRoom;
	bool		bFound;

	cMaker.Init();
	cMaker.Make(2, 128, 96);
	cFloor.Init(&cMaker.mcGrid, &cMaker.mcRooms);
	bFound = false;
	for (uiRoom = 0; !bFound && (uiRoom < cMaker.mcRooms.NumRooms()); uiRoom++)
	{
		if (cMaker.mcRooms.GetRoom(uiRoom)->uiKind == RK_Corridor)
		{
			cFloor.Load(uiRoom);
			bFound = cFloor.NumDoors() > 1;
		}
	}
	AssertTrue(bFound);

	sPlace = cFloor.GetDoor(0);
	AssertTrue(cFloor.CanStand(sPlace));
	AssertTrue(cFloor.CanPut(PR_KitchenStool, 0, sPlace));
	cFloor.Put(PR_KitchenStool, 0, sPlace);
	AssertBool(false, cFloor.CanStand(sPlace));
	AssertBool(false, cFloor.IsFree(sPlace));
	AssertBool(false, cFloor.CanPut(PR_KitchenStool, 0, sPlace));
	AssertTrue(cFloor.FindStand(sPlace, &sNext));
	AssertTrue(cFloor.CanStand(sNext));
	AssertTrue((abs(sNext.x - sPlace.x) >= 2) || (abs(sNext.y - sPlace.y) >= 2));
	cFloor.Reach(sPlace);
	AssertBool(false, cFloor.IsReached(cFloor.GetDoor(1)));	//Nobody's there to start from.
	cFloor.Put(PR_KitchenStool, 0, sPlace, false);
	cFloor.Reach(sPlace);
	AssertTrue(cFloor.IsReached(cFloor.GetDoor(1)));
	sPlace.Init(-1, -1);
	AssertBool(false, cFloor.IsFree(sPlace));
	AssertBool(false, cFloor.IsReached(sPlace));
	cFloor.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestBedPlaces(void)
{
	AssertInt(1, GetBedPlaces(PR_Mattress));
	AssertInt(2, GetBedPlaces(PR_BunkBed));
	AssertInt(0, GetBedPlaces(PR_Sofa));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRoomFurnisher(void)
{
	BeginTests();

	TestBedPlaces();
	TestRoomFloorPut();
	TestRoomFurnisherBeds();
	TestRoomFurnisherWays();

	TestStatistics();
}

