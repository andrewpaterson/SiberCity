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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/IndoorWays.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_BAYS_SEEDS		4
#define TEST_BAYS_SIZE		384


struct STestBays
{
	int32	iScooters;	//Places for one,
	int32	iBays;		//of them on a pavement,
	int32	iMain;		//by a main street.
	int32	iWrong;		//Not by a kerb, or with the kerb on the wrong side.
	int32	iShut;		//Something else may park in the road right before it.
	int32	iFull;		//Something else is where it stands, or whoever's on it sits.
	int32	iRound;		//Whoever goes along the pavement has to go round by another way.
	int32	iDoors;		//A door's opened onto one.
	int32	iNoRoom;	//Nobody can stand beside it, or somebody could stand in it.
};


//////////////////////////////////////////////////////////////////////////
//
// Of the fine cells of a game cell, by their number: how many there are between it and the kerb.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFromKerb(int32 iFine, ECitySide eKerb)
{
	int32	iFar;

	iFar = IsAlongX(eKerb) ? iFine % PATTERN_SIZE : iFine / PATTERN_SIZE;
	return ((eKerb == CS_South) || (eKerb == CS_East)) ? PATTERN_SIZE - 1 - iFar : iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's something in it already, but not over their heads.
//
//////////////////////////////////////////////////////////////////////////
static bool IsFull(CCityGrid* pcGrid, const SParkingPlace* psPlace, ECitySide eKerb)
{
	int32	i;

	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		if ((GetFromKerb(i, eKerb) < SCOOTER_BAY_DEEP) && pcGrid->HasSolid(psPlace->uiX * PATTERN_SIZE + i % PATTERN_SIZE, psPlace->uiY * PATTERN_SIZE + i / PATTERN_SIZE, pcGrid->GetGroundHeight(psPlace->uiX, psPlace->uiY) + PROP_FOOT + 1, PERSON_HEIGHT - 1))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody can stand in some of the fine cells beside it, and in none of those that it takes.
//
//////////////////////////////////////////////////////////////////////////
static bool IsRoomBeside(CFootPaths* pcPaths, const SParkingPlace* psPlace, ECitySide eKerb)
{
	int32	iBeside;
	int32	iIn;
	int32	iStand;
	int32	i;

	iBeside = 0;
	iIn = 0;
	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		iStand = pcPaths->CanStand(SInt32Vec2(psPlace->uiX * PATTERN_SIZE + i % PATTERN_SIZE, psPlace->uiY * PATTERN_SIZE + i / PATTERN_SIZE)) ? 1 : 0;
		iIn += (GetFromKerb(i, eKerb) < SCOOTER_BAY_DEEP) ? iStand : 0;
		iBeside += (GetFromKerb(i, eKerb) >= SCOOTER_BAY_DEEP) ? iStand : 0;
	}
	return (iBeside > 0) && (iIn == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Each of those on a pavement stands along its kerb with the road to its right.  Nothing's in it and no car can be left before it, and people
// walk straight past.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtBays(CCityMaker* pcMaker, STestBays* psSeen)
{
	CArrayTemplate<SParkingPlace>*	pasPlaces;
	CArrayTemplate<uint8>			auiParked;	//By game cell: whether anything but a scooter on the pavement may stand there.
	CArrayTemplate<SInt32Vec2>		asWay;
	CArrayTemplate<uint8>			auiDoors;	//Whether one of a building's is opened onto it.
	CFootPaths						cPaths;
	CIndoorWays						cWays;
	SParkingPlace*					psPlace;
	SStreetDoor*					psDoor;
	SRoomCell*						psCell;
	ECitySide						eKerb;
	SInt32Vec2						sRoad;
	SInt32Vec2						sAlong;
	SInt32Vec2						sTail;
	size							ui;
	bool							bSale;

	cPaths.Init();
	cPaths.Make(&pcMaker->mcLayout, &pcMaker->mcGrid);
	cWays.Init();
	cWays.Make(&pcMaker->mcGrid, &pcMaker->mcRooms, &cPaths);
	asWay.Init();
	InitFilled(&auiDoors, (size)pcMaker->mcLayout.GetWidth() * pcMaker->mcLayout.GetDepth(), (uint8)0);
	for (ui = 0; ui < cWays.NumDoors(); ui++)
	{
		//Whoever goes into a yard has all of its open side to do it by.
		psDoor = cWays.GetDoor(ui);
		psCell = pcMaker->mcRooms.GetCell(psDoor->sInside.x / PATTERN_SIZE, psDoor->sInside.y / PATTERN_SIZE, 0);
		if ((psCell != NULL) && (psCell->uiRoom != CITY_NONE))
		{
			*auiDoors.Get(pcMaker->mcLayout.GetCellIndex(psDoor->sOutside.x, psDoor->sOutside.y)) = 1;
		}
	}
	InitFilled(&auiParked, (size)pcMaker->mcLayout.GetWidth() * pcMaker->mcLayout.GetDepth(), (uint8)0);
	pasPlaces = pcMaker->mcGrid.GetParking();
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		psPlace = pasPlaces->Get(ui);
		if ((psPlace->uiLevel == pcMaker->mcGrid.GetGroundLevel(psPlace->uiX, psPlace->uiY)) && !IsInScooterBay(&pcMaker->mcLayout, psPlace) && (psPlace->uiKeptFor != PARKING_IN_ROAD))		//Those only stop there for a while.
		{
			*auiParked.Get(pcMaker->mcLayout.GetCellIndex(psPlace->uiX, psPlace->uiY)) = 1;
			sTail = GetBeside(psPlace->uiX, psPlace->uiY, GetOppositeSide((ECitySide)psPlace->uiFacing));
			*auiParked.Get(pcMaker->mcLayout.GetCellIndex(sTail.x, sTail.y)) = 1;
		}
	}

	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		psPlace = pasPlaces->Get(ui);
		bSale = IsKeptForSale(psPlace->uiKeptFor);
		psSeen->iScooters += (IsForScooters(psPlace->uiKeptFor) && !bSale) ? 1 : 0;
		if (!IsInScooterBay(&pcMaker->mcLayout, psPlace))
		{
			continue;
		}
		psSeen->iBays += bSale ? 0 : 1;
		eKerb = GetSideAfter(psPlace->uiFacing);
		sAlong = GetSideStep((ECitySide)psPlace->uiFacing);
		sRoad = GetBeside(psPlace->uiX, psPlace->uiY, eKerb);
		psSeen->iMain += ((pcMaker->mcLayout.GetGround(sRoad.x, sRoad.y) == CG_Arterial) && !bSale) ? 1 : 0;
		psSeen->iWrong += (pcMaker->mcLayout.GetGround(sRoad.x, sRoad.y) <= CG_Street) ? 0 : 1;
		psSeen->iShut += *auiParked.Get(pcMaker->mcLayout.GetCellIndex(sRoad.x, sRoad.y));
		psSeen->iDoors += *auiDoors.Get(pcMaker->mcLayout.GetCellIndex(psPlace->uiX, psPlace->uiY));
		psSeen->iFull += IsFull(&pcMaker->mcGrid, psPlace, eKerb) ? 1 : 0;
		psSeen->iNoRoom += IsRoomBeside(&cPaths, psPlace, eKerb) ? 0 : 1;
		asWay.ReInit();
		cPaths.FindWay(&asWay, SInt32Vec2(psPlace->uiX - sAlong.x, psPlace->uiY - sAlong.y), SInt32Vec2(psPlace->uiX + sAlong.x, psPlace->uiY + sAlong.y));
		psSeen->iRound += (asWay.NumElements() == 3) ? 0 : 1;
	}
	auiParked.Kill();
	auiDoors.Kill();
	asWay.Kill();
	cWays.Kill();
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Seven in ten of the places for scooters are on the pavements (the user, 2026-12-30), and most of those by the main streets.
//
//////////////////////////////////////////////////////////////////////////
void TestScooterBays(void)
{
	CCityMaker	cMaker;
	STestBays	sSeen;
	uint32		uiSeed;

	BeginTests();

	memset(&sSeen, 0, sizeof(STestBays));
	for (uiSeed = 1; uiSeed <= TEST_BAYS_SEEDS; uiSeed++)
	{
		cMaker.Init();
		cMaker.Make(uiSeed, TEST_BAYS_SIZE, TEST_BAYS_SIZE);
		LookAtBays(&cMaker, &sSeen);
		cMaker.Kill();
	}
	gcLogger.Info2("Of ", IntToString(sSeen.iScooters), " places for a scooter ", IntToString(sSeen.iBays), " are on a pavement, ", IntToString(sSeen.iMain), " of them by a main street", NULL);
	AssertTrue(sSeen.iScooters > 100);
	AssertTrue(sSeen.iBays * 100 >= sSeen.iScooters * 60);
	AssertTrue(sSeen.iBays * 100 <= sSeen.iScooters * 80);
	AssertTrue(sSeen.iMain * 2 > sSeen.iBays);
	AssertInt(0, sSeen.iWrong);
	AssertInt(0, sSeen.iShut);
	AssertInt(0, sSeen.iDoors);
	AssertInt(0, sSeen.iFull);
	AssertInt(0, sSeen.iNoRoom);
	AssertInt(0, sSeen.iRound);

	TestStatistics();
}

