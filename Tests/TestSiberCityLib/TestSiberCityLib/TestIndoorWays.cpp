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
#include "SiberCityLib/CityThreads.h"
#include "SiberCityLib/FineKind.h"
#include "SiberCityLib/IndoorWays.h"
#include "SiberCityLib/TableRows.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"

#define TEST_LIFT_CROWD	20		//So many waiting for a lift that anybody would take another.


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

	sPlace = MakeCellPlace(SInt32Vec2(575, 375), 3);
	AssertInt(575 * PATTERN_SIZE + PATTERN_SIZE / 2, GetPlaceFine(sPlace).x);
	AssertInt(375 * PATTERN_SIZE + PATTERN_SIZE / 2, GetPlaceFine(sPlace).y);
	AssertInt(575, GetPlaceCell(sPlace).x);
	AssertInt(375, GetPlaceCell(sPlace).y);
	AssertInt(3, GetPlaceStorey(sPlace));
	AssertInt(0, GetPlaceStorey(MakeCellPlace(SInt32Vec2(575, 375))));

	AssertInt(0, GetCellsApart(SInt32Vec2(5, 9), SInt32Vec2(5, 9)));
	AssertInt(7, GetCellsApart(SInt32Vec2(5, 9), SInt32Vec2(2, 13)));
	AssertInt(7, GetCellsApart(SInt32Vec2(2, 13), SInt32Vec2(5, 9)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsAt(SInt32Vec2 sOne, SInt32Vec2 sOther) { return (sOne.x == sOther.x) && (sOne.y == sOther.y); }


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to stand in a room, by its middle.
//
//////////////////////////////////////////////////////////////////////////
static bool FindInRoom(CCity* pcCity, CRoomFloor* pcFloor, size uiRoom, SPlace* psDest)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sPlace;

	psRoom = pcCity->GetRooms()->GetRoom(uiRoom);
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
// How much of a line of a way is in homes, firms and shops that are neither end's, in fine cells, and in *piShop how much of that is in shops.
// An arcade's passage and a market are anybody's.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountOthers(STestCity* psCity, SPlace sFrom, const SIndoorStep* psStep, uint16 uiFromHome, uint16 uiToHome, int32* piShop)
{
	CCityRooms*	pcRooms;
	SInt32Vec2	sAt;
	uint16		uiRoom;
	uint16		uiHome;
	uint8		uiKind;
	int32		iSteps;
	int32		iOthers;
	int32		i;

	pcRooms = psCity->cCity.GetRooms();
	sAt = GetPlaceFine(sFrom);
	iSteps = Greater(Greater(abs(psStep->sPlace.x - sAt.x), abs(psStep->sPlace.y - sAt.y)), 1);
	iOthers = 0;
	for (i = 0; (i <= iSteps) && (psStep->iStorey == GetPlaceStorey(sFrom)); i++)
	{
		uiRoom = psCity->cWays.GetRoomAt(MakeCityPlace(SInt32Vec2(sAt.x + (psStep->sPlace.x - sAt.x) * i / iSteps, sAt.y + (psStep->sPlace.y - sAt.y) * i / iSteps), psStep->iStorey));
		uiHome = (uiRoom == CITY_NONE) ? CITY_NONE : pcRooms->GetRoom(uiRoom)->uiHome;
		if ((uiHome != CITY_NONE) && (uiHome != uiFromHome) && (uiHome != uiToHome))
		{
			uiKind = pcRooms->GetRoom(pcRooms->GetHome(uiHome)->uiFirstRoom)->uiKind;
			if ((uiKind != RK_Passage) && (uiKind != RK_Market))
			{
				iOthers++;
				*piShop += (pcRooms->GetHome(uiHome)->uiKind == HK_Shop) ? 1 : 0;
			}
		}
	}
	return iOthers;
}


//////////////////////////////////////////////////////////////////////////
//
// Every room that has a door can be walked to from the street and back again, and
// not through anybody else's rooms, but for what's over a shop that has the only stair.
//
//////////////////////////////////////////////////////////////////////////
static void TestIndoorWaysHomes(void)
{
	STestCity					sCity;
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
	int32						iStreet;	//Places whose street isn't the one by their door.
	int32						iLifts;
	int32						iStairs;
	int32						iUp;
	int32						iOthers;	//In the way to one room.
	int32						iThrough;	//Rooms that are got to through somebody else's.
	int32						iShop;
	int32						iNotShop;
	uint16						uiHome;

	InitTestCity(&sCity, 2, 192, 160);
	cFloor.Init(sCity.cCity.GetGrid(), sCity.cCity.GetRooms());
	asWay.Init();
	AssertTrue(sCity.cWays.GetDoors()->NumNoWay() * 500 < sCity.cCity.GetRooms()->NumRooms());	//Shacks, on a roof that can't be walked over.

	iNone = 0;
	iBack = 0;
	iWays = 0;
	iWrong = 0;
	iStreet = 0;
	iLifts = 0;
	iStairs = 0;
	iThrough = 0;
	iNotShop = 0;
	for (uiRoom = 0; uiRoom < sCity.cCity.GetRooms()->NumRooms(); uiRoom++)
	{
		if ((sCity.cWays.GetDoors()->GetRoomWay(uiRoom)->uiDoor == CITY_NONE) || !FindInRoom(&sCity.cCity, &cFloor, uiRoom, &sRoom))
		{
			continue;
		}
		iWays++;
		psDoor = sCity.cWays.GetDoors()->Get(sCity.cWays.GetDoors()->GetRoomWay(uiRoom)->uiDoor);
		AssertTrue(sCity.cPaths.IsWalkable(psDoor->sOutside.x, psDoor->sOutside.y));
		sDoor = MakeCityPlace(psDoor->sInside, 0);
		iStreet += IsAt(sCity.cWays.GetDoors()->GetStreetCell(sRoom), psDoor->sOutside) ? 0 : 1;
		iStreet += IsAt(sCity.cWays.GetDoors()->GetStreetCell(MakeCellPlace(psDoor->sOutside)), psDoor->sOutside) ? 0 : 1;
		if (!sCity.cWays.FindWay(&asWay, sDoor, sRoom))
		{
			iNone++;
			continue;
		}
		uiHome = sCity.cCity.GetRooms()->GetRoom(uiRoom)->uiHome;
		iOthers = 0;
		iShop = 0;
		sAt = sDoor;
		for (ui = 0; ui < asWay.NumElements(); ui++)
		{
			iUp = abs(asWay.Get(ui)->iStorey - GetPlaceStorey(sAt));
			iOthers += CountOthers(&sCity, sAt, asWay.Get(ui), uiHome, CITY_NONE, &iShop);
			iLifts += asWay.Get(ui)->bLift ? 1 : 0;
			iStairs += ((iUp == 1) && !asWay.Get(ui)->bLift) ? 1 : 0;
			iWrong += ((iUp > 1) && !asWay.Get(ui)->bLift) ? 1 : 0;
			sAt = MakeCityPlace(asWay.Get(ui)->sPlace, asWay.Get(ui)->iStorey);
		}
		iWrong += sAt.Is(sRoom) ? 0 : 1;
		iThrough += (iOthers > 0) ? 1 : 0;
		iNotShop += (iOthers > iShop) ? 1 : 0;
		iBack += sCity.cWays.FindWay(&asWay, sRoom, sDoor) ? 0 : 1;
	}
	AssertTrue(iWays > 500);
	AssertInt(0, iNone);
	AssertInt(0, iBack);
	AssertInt(0, iWrong);
	AssertInt(0, iStreet);
	AssertInt(0, iNotShop);
	AssertTrue(iThrough > 0);
	AssertTrue(iThrough * 5 < iWays);
	AssertTrue(iLifts > 20);
	AssertTrue(iStairs > 100);

	asWay.Kill();
	cFloor.Kill();
	KillTestCity(&sCity);
}


//////////////////////////////////////////////////////////////////////////
//
// How many people go by one of a building's cores in a way, by its stair or its lift.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetCoreGoneBy(CArrayTemplate<SIndoorStep>* pasWay, bool bLift)
{
	size	ui;

	for (ui = 0; ui < pasWay->NumElements(); ui++)
	{
		if ((pasWay->Get(ui)->uiCore != CITY_NONE) && (pasWay->Get(ui)->bLift == bLift))
		{
			return pasWay->Get(ui)->uiCore;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Every large building has two lifts or three, side by side, and many have two stairs.  Each of its cores leads to the next, and the last to
// the first.  Somebody takes another lift if too many wait for the nearest, and the other stair if one's busy.
//
//////////////////////////////////////////////////////////////////////////
static void TestIndoorWaysLifts(void)
{
	STestCity					sCity;
	CArrayTemplate<SIndoorStep>	asWay;
	CCityRooms*					pcRooms;
	SRoomCore*					psCore;
	SPlace						sFrom;
	SPlace						sTo;
	uint16						uiCore;
	uint16						uiNext;
	uint16						uiLift;
	uint16						uiStair;
	int32						iLifts;
	int32						iStairs;
	int32						iShared;	//Buildings with more than one lift,
	int32						iThree;		//with three,
	int32						iTwice;		//and with two stairs.
	int32						iWrong;
	int32						iSame;		//Times that nobody went by another.
	int32						i;

	InitTestCity(&sCity, 1, 256, 256);
	pcRooms = sCity.cCity.GetRooms();
	asWay.Init();
	iShared = 0;
	iThree = 0;
	iTwice = 0;
	iWrong = 0;
	iSame = 0;
	for (uiCore = 0; uiCore < pcRooms->NumCores(); uiCore++)
	{
		iLifts = 0;
		iStairs = 0;
		uiNext = uiCore;
		do
		{
			psCore = pcRooms->GetCore(uiNext);
			iLifts += (psCore->bLift && !psCore->bGlass) ? 1 : 0;
			iStairs += psCore->bShared ? 0 : 1;
			iWrong += (pcRooms->GetLotAt(psCore->sStair.x, psCore->sStair.y) == pcRooms->GetLotAt(pcRooms->GetCore(uiCore)->sStair.x, pcRooms->GetCore(uiCore)->sStair.y)) ? 0 : 1;
			uiNext = psCore->uiNext;
		}
		while (uiNext != uiCore);
		psCore = pcRooms->GetCore(uiCore);
		iWrong += (iLifts == psCore->uiLifts) ? 0 : 1;
		if (psCore->bShared || (iLifts < 2) || (psCore->uiNext < uiCore))
		{
			continue;		//It's been seen from its first.
		}
		iShared++;
		iThree += (iLifts == 3) ? 1 : 0;
		iTwice += (iStairs == 2) ? 1 : 0;

		sFrom = MakeCityPlace(GetStairFoot(psCore), 0);
		sTo = MakeCityPlace(GetStairFoot(psCore), psCore->iStoreys - 1);
		sCity.cWays.ClearStairs();
		if (!sCity.cWays.FindWay(&asWay, sFrom, sTo))
		{
			iWrong++;
			continue;
		}
		uiLift = GetCoreGoneBy(&asWay, true);
		for (i = 0; (i < TEST_LIFT_CROWD) && (uiLift != CITY_NONE); i++)
		{
			sCity.cWays.AddAtLift(uiLift);
		}
		iWrong += (uiLift != CITY_NONE) ? 0 : 1;
		iWrong += sCity.cWays.FindWay(&asWay, sFrom, sTo) ? 0 : 1;
		iSame += (GetCoreGoneBy(&asWay, true) == uiLift) ? 1 : 0;
		if (iStairs < 2)
		{
			continue;
		}

		//Up one storey, with so many at the lifts that it's by a stair.
		sTo = MakeCityPlace(GetStairFoot(psCore), 1);
		sCity.cWays.ClearStairs();
		iWrong += sCity.cWays.FindWay(&asWay, sFrom, sTo) ? 0 : 1;
		uiStair = GetCoreGoneBy(&asWay, false);
		if (uiStair == CITY_NONE)
		{
			iWrong++;
			continue;
		}
		iWrong += pcRooms->GetCore(uiStair)->bShared ? 1 : 0;
		for (i = 0; i < STAIR_BUSY; i++)
		{
			sCity.cWays.AddOnStair(uiStair);
		}
		iWrong += sCity.cWays.FindWay(&asWay, sFrom, sTo) ? 0 : 1;
		iSame += (GetCoreGoneBy(&asWay, false) == uiStair) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(iShared), " buildings have more lifts than one, ", IntToString(iThree), " of them three, and ", IntToString(iTwice), " have two stairs", NULL);
	AssertTrue(iShared > 10);
	AssertTrue(iThree > 0);
	AssertTrue(iTwice > 5);
	AssertInt(0, iWrong);
	AssertInt(0, iSame);
	asWay.Kill();
	KillTestCity(&sCity);
}


//////////////////////////////////////////////////////////////////////////
//
// The ground of a building's lot that's in none of its rooms, as the way in from the street to its stair, is got to by a door as they are.  A
// stair is by none, as nobody stops on it, nor is what's shut in.
//
//////////////////////////////////////////////////////////////////////////
static void TestIndoorWaysGround(void)
{
	STestCity					sCity;
	CArrayTemplate<SIndoorStep>	asWay;
	SStreetDoor*				psDoor;
	CInt32Rect*					pcRect;
	SInt32Vec2					sCell;
	SInt32Vec2					sFine;
	SPlace						sPlace;
	SPlace						sDoor;
	size						uiLot;
	uint16						uiRoom;
	uint16						uiDoor;
	int32						iGround;	//Game cells of it that somebody could stand on,
	int32						iDoors;		//and those of them that have a door.
	int32						iStairs;
	int32						iWrong;
	int32						i;

	InitTestCity(&sCity, 2, 192, 160);
	asWay.Init();
	iGround = 0;
	iDoors = 0;
	iStairs = 0;
	iWrong = 0;
	for (uiLot = 0; uiLot < sCity.cCity.GetRooms()->NumLots(); uiLot++)
	{
		if (!sCity.cCity.GetRooms()->IsDivided(uiLot))
		{
			continue;
		}
		pcRect = sCity.cCity.GetRooms()->GetRect(uiLot);
		for (i = 0; i < pcRect->GetWidth() * pcRect->GetHeight(); i++)
		{
			sCell.Init(pcRect->GetLeft() + i % pcRect->GetWidth(), pcRect->GetTop() + i / pcRect->GetWidth());
			sFine.Init(sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2, sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2);
			sPlace = MakeCityPlace(sFine, 0);
			uiRoom = sCity.cWays.GetRoomAt(sPlace);
			uiDoor = sCity.cWays.GetDoors()->GetDoorOf(sPlace);
			if (uiRoom != CITY_NONE)
			{
				if (sCity.cCity.GetRooms()->GetRoom(uiRoom)->uiKind == RK_Core)
				{
					iStairs++;
					iWrong += (uiDoor != CITY_NONE) ? 1 : 0;
				}
				continue;
			}
			if (sCity.cPaths.IsWalkable(sCell.x, sCell.y) || !sCity.cWays.GetFloors()->CanStand(sPlace))
			{
				continue;
			}
			iGround++;
			if (uiDoor == CITY_NONE)
			{
				continue;
			}
			iDoors++;
			psDoor = sCity.cWays.GetDoors()->Get(uiDoor);
			sDoor = MakeCityPlace(psDoor->sInside, 0);
			iWrong += (sCity.cWays.IsSameLot(sPlace, sDoor) && IsAt(sCity.cWays.GetDoors()->GetStreetCell(sPlace), psDoor->sOutside)) ? 0 : 1;
			iWrong += (sCity.cWays.FindWay(&asWay, sDoor, sPlace) && sCity.cWays.FindWay(&asWay, sPlace, sDoor)) ? 0 : 1;
		}
	}
	AssertTrue(iStairs > 100);
	AssertTrue(iDoors > 1000);
	AssertTrue(iDoors * 3 > iGround * 2);
	AssertInt(0, iWrong);
	asWay.Kill();
	KillTestCity(&sCity);
}


//////////////////////////////////////////////////////////////////////////
//
// Where there's room to stand on a storey is the same each time it's asked, whichever others were kept or dropped since.
//
//////////////////////////////////////////////////////////////////////////
static void TestIndoorWaysKept(void)
{
	STestCity	sCity;
	CRoomFloor	cFloor;
	SCityRoom*	psRoom;
	CInt32Rect*	pcRect;
	SInt32Vec2	sFine;
	size		uiRoom;
	size		uiLot;
	int32		iTimes;
	int32		iWrong;
	int32		iStand;
	int32		iAbove;
	int32		i;

	InitTestCity(&sCity, 2, 192, 160);
	cFloor.Init(sCity.cCity.GetGrid(), sCity.cCity.GetRooms());
	iWrong = 0;
	iStand = 0;
	iAbove = 0;
	for (iTimes = 0; iTimes < 2; iTimes++)
	{
		for (uiRoom = 0; uiRoom < sCity.cCity.GetRooms()->NumRooms(); uiRoom += 3)
		{
			psRoom = sCity.cCity.GetRooms()->GetRoom(uiRoom);
			if ((cFloor.GetLot() != psRoom->uiLot) || (cFloor.GetStorey() != psRoom->uiStorey))
			{
				cFloor.LoadStorey(psRoom->uiLot, psRoom->uiStorey);
			}
			pcRect = sCity.cCity.GetRooms()->GetRect(psRoom->uiLot);
			for (i = 0; i < pcRect->GetWidth() * pcRect->GetHeight() * PATTERN_SIZE; i++)
			{
				sFine.Init(pcRect->GetLeft() * PATTERN_SIZE + i * 5 % (pcRect->GetWidth() * PATTERN_SIZE), pcRect->GetTop() * PATTERN_SIZE + i * 3 % (pcRect->GetHeight() * PATTERN_SIZE));
				iWrong += (sCity.cWays.GetFloors()->CanStand(MakeCityPlace(sFine, psRoom->uiStorey)) != cFloor.CanStand(sFine)) ? 1 : 0;
				iStand += cFloor.CanStand(sFine) ? 1 : 0;
			}
		}

		//Far more storeys than are kept, most of them up in the air over a building, in place of all of those.
		for (uiLot = 0; uiLot < sCity.cCity.GetRooms()->NumLots(); uiLot++)
		{
			pcRect = sCity.cCity.GetRooms()->GetRect(uiLot);
			for (i = 1; i < CITY_PLACE_INSIDE; i++)
			{
				iAbove += sCity.cWays.GetFloors()->CanStand(MakeCityPlace(SInt32Vec2(pcRect->GetLeft() * PATTERN_SIZE + 4, pcRect->GetTop() * PATTERN_SIZE + 4), i)) ? 0 : 1;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iStand > 10000);
	AssertTrue(iAbove > INDOOR_ROWS * INDOOR_BESIDE * 2);

	cFloor.Kill();
	KillTestCity(&sCity);
}


//////////////////////////////////////////////////////////////////////////
//
// How many doors and rooms two makings of the same ways don't have alike, and game cells whose door isn't.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnlike(CIndoorWays* pcOne, CIndoorWays* pcOther, size uiRooms, int32 iWidth, int32 iDepth)
{
	SPlace			sGround;
	SStreetDoor*	psOne;
	SStreetDoor*	psOther;
	size			ui;
	int32			iUnlike;

	iUnlike = 0;
	for (ui = 0; ui < pcOne->GetDoors()->NumDoors(); ui++)
	{
		psOne = pcOne->GetDoors()->Get(ui);
		psOther = pcOther->GetDoors()->Get(ui);
		iUnlike += (IsAt(psOne->sInside, psOther->sInside) && IsAt(psOne->sOutside, psOther->sOutside) && (psOne->uiPart == psOther->uiPart)) ? 0 : 1;
	}
	for (ui = 0; ui < uiRooms; ui++)
	{
		iUnlike += ((pcOne->GetDoors()->GetRoomWay(ui)->uiDoor == pcOther->GetDoors()->GetRoomWay(ui)->uiDoor) && (pcOne->GetDoors()->GetRoomWay(ui)->uiCore == pcOther->GetDoors()->GetRoomWay(ui)->uiCore)) ? 0 : 1;
	}
	for (ui = 0; ui < (size)iWidth * iDepth; ui++)
	{
		sGround = MakeCellPlace(SInt32Vec2((int32)ui % iWidth, (int32)ui / iWidth));
		iUnlike += (pcOne->GetDoors()->GetDoorOf(sGround) == pcOther->GetDoors()->GetDoorOf(sGround)) ? 0 : 1;
	}
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// However many threads find them, the doors and the ways to every room are the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestIndoorWaysThreads(void)
{
	static const int32	aiThreads[] = {2, 8};
	CCity				cCity;
	CFootPaths			cPaths;
	CIndoorWays			cAlone;
	CIndoorWays			cShared;
	CCityThreads		cThreads;
	size				ui;

	cCity.Init();
	MakeCity(&cCity, 3, 192, 160);
	InitTestPaths(&cPaths, &cCity);
	cAlone.Init();
	cAlone.Make(cCity.GetGrid(), cCity.GetRooms(), &cPaths);
	AssertTrue(cAlone.GetDoors()->NumDoors() > 50);
	cShared.Init();
	for (ui = 0; ui < NUM_ROWS(aiThreads); ui++)
	{
		cThreads.Init(aiThreads[ui]);
		cShared.Make(cCity.GetGrid(), cCity.GetRooms(), &cPaths, &cThreads);
		cThreads.Kill();
		AssertSize(cAlone.GetDoors()->NumDoors(), cShared.GetDoors()->NumDoors());
		AssertSize(cAlone.GetDoors()->NumCores(), cShared.GetDoors()->NumCores());
		AssertSize(cAlone.GetDoors()->NumNoWay(), cShared.GetDoors()->NumNoWay());
		AssertInt(0, CountUnlike(&cAlone, &cShared, cCity.GetRooms()->NumRooms(), 192, 160));
	}
	cShared.Kill();
	cAlone.Kill();
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the place that's found to stand is the first of the nearest, going by every place in the room from its north west.
//
//////////////////////////////////////////////////////////////////////////
static bool IsNearestStand(CRoomFloor* pcFloor, SCityRoom* psRoom, SInt32Vec2 sNear, bool bReached)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sBest;
	SInt32Vec2	sFound;
	int32		iBest;
	int32		iFar;
	int32		x;
	int32		y;

	iBest = INT32_MAX;
	for (y = psRoom->uiY * PATTERN_SIZE; y < (psRoom->uiY + psRoom->uiDepth) * PATTERN_SIZE; y++)
	{
		for (x = psRoom->uiX * PATTERN_SIZE; x < (psRoom->uiX + psRoom->uiWidth) * PATTERN_SIZE; x++)
		{
			sPlace.Init(x, y);
			iFar = abs(x - sNear.x) + abs(y - sNear.y);
			if ((iFar < iBest) && (bReached ? pcFloor->IsReached(sPlace) : pcFloor->CanStand(sPlace)))
			{
				iBest = iFar;
				sBest = sPlace;
			}
		}
	}
	return pcFloor->FindStand(sNear, &sFound, bReached) ? ((iBest != INT32_MAX) && IsAt(sBest, sFound)) : (iBest == INT32_MAX);
}


//////////////////////////////////////////////////////////////////////////
//
// From places inside rooms and some way out of them on every side.
//
//////////////////////////////////////////////////////////////////////////
static void TestFindStand(void)
{
	CCity		cCity;
	CRoomFloor	cFloor;
	SCityRoom*	psRoom;
	SInt32Vec2	sStart;
	SInt32Vec2	sNear;
	size		uiRoom;
	uint32		uiChance;
	int32		iWrong;
	int32		i;

	cCity.Init();
	MakeCity(&cCity, 3, 192, 160);
	cFloor.Init(cCity.GetGrid(), cCity.GetRooms());
	iWrong = 0;
	for (uiRoom = 0; uiRoom < cCity.GetRooms()->NumRooms(); uiRoom += 7)
	{
		psRoom = cCity.GetRooms()->GetRoom(uiRoom);
		cFloor.Load(uiRoom);
		if (cFloor.FindStart(&sStart, true))
		{
			cFloor.Reach(sStart);
		}
		for (i = 0; i < 12; i++)
		{
			uiChance = HashMix32((uint32)uiRoom * 12 + i);
			sNear.x = psRoom->uiX * PATTERN_SIZE - 10 + (int32)((uiChance & 0xffff) % (psRoom->uiWidth * PATTERN_SIZE + 20));
			sNear.y = psRoom->uiY * PATTERN_SIZE - 10 + (int32)((uiChance >> 16) % (psRoom->uiDepth * PATTERN_SIZE + 20));
			iWrong += IsNearestStand(&cFloor, psRoom, sNear, false) ? 0 : 1;
			iWrong += (!cFloor.CanStand(sStart) || IsNearestStand(&cFloor, psRoom, sNear, true)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	cFloor.Kill();
	cCity.Kill();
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
	TestIndoorWaysLifts();
	TestIndoorWaysGround();
	TestIndoorWaysKept();
	TestIndoorWaysThreads();
	TestFindStand();

	TestStatistics();
}

