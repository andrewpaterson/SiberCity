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
#include <string.h>
#include "BaseLib/FileBasic.h"
#include "BaseLib/MemoryFile.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityRailway.h"
#include "SiberCityLib/CityRides.h"
#include "SiberCityLib/CityRoutes.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/CityWalkers.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_SAVED_PEOPLE	2000
#define TEST_SAVED_BEFORE	1600	//Ticks until it's saved, and after.
#define TEST_SAVED_AFTER	1600
#define TEST_SET_OFF		12		//Who set off each tick, if they aren't on their way.
#define TEST_WATCHED_FAR	70		//Game cells.
#define TEST_ROOM_TRIES		1000	//Rooms that are looked at, until there isn't one that somebody can stand in.


//Everything that people walk through, in a city with nobody else in it.
struct STestWalked
{
	CFootPaths		cPaths;
	CIndoorWays		cWays;
	CCityTraffic	cTraffic;
	CCityRailway	cRailway;
	CCityRides		cRides;
	CCityRoutes		cRoutes;
	CCityWalkers	cWalkers;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void InitWalked(STestWalked* psWalked, CCity* pcCity)
{
	InitTestPaths(&psWalked->cPaths, pcCity);
	psWalked->cWays.Init();
	psWalked->cWays.Make(pcCity->GetGrid(), pcCity->GetRooms(), &psWalked->cPaths);
	psWalked->cTraffic.Init();
	psWalked->cTraffic.Make(pcCity, &psWalked->cPaths, TRAFFIC_VEHICLES_MOST);
	psWalked->cTraffic.FillStreets(TRAFFIC_VEHICLES_MOST);
	psWalked->cRailway.Init();
	psWalked->cRailway.Make(pcCity);
	psWalked->cRides.Init();
	psWalked->cRides.Make(pcCity, &psWalked->cPaths, &psWalked->cTraffic, &psWalked->cRailway);
	psWalked->cRoutes.Init();
	psWalked->cRoutes.Make(pcCity->GetGrid(), pcCity->GetRooms(), &psWalked->cPaths, &psWalked->cWays, &psWalked->cRides);
	psWalked->cWalkers.Init();
	psWalked->cWalkers.Make(&psWalked->cPaths, &psWalked->cWays, &psWalked->cRoutes, &psWalked->cTraffic, TEST_SAVED_PEOPLE, 1);
}


static void KillWalked(STestWalked* psWalked)
{
	psWalked->cWalkers.Kill();
	psWalked->cRoutes.Kill();
	psWalked->cRides.Kill();
	psWalked->cRailway.Kill();
	psWalked->cTraffic.Kill();
	psWalked->cWays.Kill();
	psWalked->cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of a room, or as near it as somebody can stand.  One of three is at a stop.
//
//////////////////////////////////////////////////////////////////////////
static SPlace PickPlace(STestWalked* psWalked, CCity* pcCity, CRandom* pcRandom)
{
	SCityRoom*	psRoom;
	SPlace		sPlace;
	int32		iTries;

	if (pcRandom->Next(0, 2) == 0)
	{
		return GetStreetPlace(psWalked->cRides.GetStops()->Get((size)pcRandom->Next(0, (int32)psWalked->cRides.GetStops()->NumStops() - 1))->asFeet[0]);
	}
	iTries = 0;
	do
	{
		psRoom = pcCity->GetRooms()->GetRoom((size)pcRandom->Next(0, (int32)pcCity->GetRooms()->NumRooms() - 1));
		sPlace = MakeCityPlace(SInt32Vec2((psRoom->uiX * 2 + psRoom->uiWidth) * PATTERN_SIZE / 2, (psRoom->uiY * 2 + psRoom->uiDepth) * PATTERN_SIZE / 2), psRoom->uiStorey);
		iTries++;
	}
	while (!psWalked->cWays.GetFloors()->CanStand(sPlace) && (iTries < TEST_ROOM_TRIES));
	AssertTrue(iTries < TEST_ROOM_TRIES);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// People keep setting off for somewhere else, some of them together.
//
//////////////////////////////////////////////////////////////////////////
static void WalkOn(STestWalked* psWalked, CCity* pcCity, CRandom* pcRandom, CArrayTemplate<SPlace>* pasPlaces, int32 iTicks)
{
	CArrayTemplate<uint16>	auiArrived;
	SPlace					sTo;
	uint16					uiWho;
	size					ui;
	int32					iTick;
	int32					i;

	auiArrived.Init();
	for (iTick = 0; iTick < iTicks; iTick++)
	{
		for (i = 0; i < TEST_SET_OFF; i++)
		{
			uiWho = (uint16)pcRandom->Next(0, TEST_SAVED_PEOPLE - 1);
			sTo = PickPlace(psWalked, pcCity, pcRandom);
			if (!psWalked->cWalkers.IsWalking(uiWho))
			{
				psWalked->cWalkers.Start(uiWho, *pasPlaces->Get(uiWho), sTo);
				psWalked->cWalkers.SetHaste(uiWho, (uint8)((uiWho % 5 == 0) ? HA_Late : HA_None));
				psWalked->cWalkers.GetRoadside()->SetCutsFrom(uiWho, (uint8)((uiWho % 3 == 0) ? 4 : 0));
				psWalked->cWalkers.GetRoadside()->SetRoadFrom(uiWho, (uint8)((uiWho % 2 == 0) ? 3 : 0));
				if ((uiWho % 4 == 1) && !psWalked->cWalkers.IsWalking((uint16)(uiWho - 1)))
				{
					psWalked->cWalkers.Start((uint16)(uiWho - 1), *pasPlaces->Get(uiWho), sTo);
				}
			}
		}
		for (uiWho = 1; uiWho < TEST_SAVED_PEOPLE; uiWho += 4)
		{
			if (psWalked->cWalkers.IsWalking(uiWho) && psWalked->cWalkers.IsWalking((uint16)(uiWho - 1)) && !psWalked->cWalkers.GetCompany()->IsBeside((uint16)(uiWho - 1)))
			{
				psWalked->cWalkers.GetCompany()->WalkBeside((uint16)(uiWho - 1), uiWho);
			}
		}
		psWalked->cTraffic.Tick();
		psWalked->cRailway.Tick();
		psWalked->cWalkers.Tick(&auiArrived);
		for (ui = 0; ui < auiArrived.NumElements(); ui++)
		{
			uiWho = *auiArrived.Get(ui);
			*pasPlaces->Get(uiWho) = psWalked->cWalkers.GetPlace(uiWho);
			if ((uiWho % 4 == 1) && psWalked->cWalkers.GetCompany()->IsBeside((uint16)(uiWho - 1)))
			{
				psWalked->cWalkers.Stop((uint16)(uiWho - 1));
				*pasPlaces->Get(uiWho - 1) = *pasPlaces->Get(uiWho);
			}
		}
	}
	auiArrived.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void WriteWalked(CMemoryFile* pcMemory, STestWalked* psWalked)
{
	CFileBasic	cFile;

	cFile.Init(pcMemory);
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(psWalked->cWalkers.Write(&cFile));
	AssertTrue(psWalked->cRides.Write(&cFile));
	AssertTrue(psWalked->cWays.Write(&cFile));
	AssertTrue(psWalked->cPaths.Write(&cFile));
	AssertTrue(psWalked->cTraffic.Write(&cFile));
	AssertTrue(psWalked->cRailway.Write(&cFile));
	AssertTrue(cFile.Close());
}


static void ReadWalked(CMemoryFile* pcMemory, STestWalked* psWalked)
{
	CFileBasic	cFile;

	cFile.Init(pcMemory);
	AssertTrue(cFile.Open(EFM_Read));
	AssertTrue(psWalked->cWalkers.Read(&cFile));
	AssertTrue(psWalked->cRides.Read(&cFile));
	AssertTrue(psWalked->cWays.Read(&cFile));
	AssertTrue(psWalked->cPaths.Read(&cFile));
	AssertTrue(psWalked->cTraffic.Read(&cFile));
	AssertTrue(psWalked->cRailway.Read(&cFile));
	AssertTrue(cFile.Close());
}


static void AssertSameFile(CMemoryFile* pcOne, CMemoryFile* pcOther)
{
	AssertTrue(pcOne->GetBufferSize() == pcOther->GetBufferSize());
	AssertTrue(memcmp(pcOne->GetBufferPointer(), pcOther->GetBufferPointer(), (size_t)pcOne->GetBufferSize()) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// So that it's known to be saved in the middle of each.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountLegs(CCityWalkers* pcWalkers, EWalkLeg eLeg)
{
	size	ui;
	int32	iWalkers;

	iWalkers = 0;
	for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
	{
		iWalkers += (pcWalkers->Get(pcWalkers->GetWalking(ui))->uiLeg == eLeg) ? 1 : 0;
	}
	return iWalkers;
}


//////////////////////////////////////////////////////////////////////////
//
// Read into the same city's, they go on just as those that were never saved do: after a while all that's written of both is the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestWalkersGoOn(CCity* pcCity)
{
	STestWalked				sWritten;
	STestWalked				sRead;
	CArrayTemplate<SPlace>	asPlaces;
	CArrayTemplate<SPlace>	asSame;
	CMemoryFile				cSaved;
	CMemoryFile				cWritten;
	CMemoryFile				cRead;
	CRandom					cRandom;
	CRandom					cSame;
	size					ui;

	cRandom.Init(5);
	InitWalked(&sWritten, pcCity);
	asPlaces.Init();
	asPlaces.AddNum(TEST_SAVED_PEOPLE);
	for (ui = 0; ui < TEST_SAVED_PEOPLE; ui++)
	{
		*asPlaces.Get(ui) = PickPlace(&sWritten, pcCity, &cRandom);
	}
	sWritten.cWalkers.SetShown(sWritten.cRides.GetStops()->Get(0)->asFeet[0], TEST_WATCHED_FAR);
	WalkOn(&sWritten, pcCity, &cRandom, &asPlaces, TEST_SAVED_BEFORE);
	AssertTrue(CountLegs(&sWritten.cWalkers, WK_Street) > 100);
	AssertTrue(CountLegs(&sWritten.cWalkers, WK_Indoors) > 10);
	AssertTrue(CountLegs(&sWritten.cWalkers, WK_Hidden) > 10);
	AssertTrue(CountLegs(&sWritten.cWalkers, WK_Beside) > 10);
	AssertTrue(CountLegs(&sWritten.cWalkers, WK_AtStop) > 10);
	AssertTrue(CountLegs(&sWritten.cWalkers, WK_Riding) > 10);
	AssertTrue(sWritten.cWalkers.GetLifts()->GetCars()->NumCars() > 0);
	cSaved.Init();
	WriteWalked(&cSaved, &sWritten);

	InitWalked(&sRead, pcCity);
	ReadWalked(&cSaved, &sRead);
	cRead.Init();
	WriteWalked(&cRead, &sRead);
	AssertSameFile(&cSaved, &cRead);
	cRead.Kill();

	asSame.Init();
	asSame.InsertArrayAfterEnd(&asPlaces);
	cSame = cRandom;
	WalkOn(&sWritten, pcCity, &cRandom, &asPlaces, TEST_SAVED_AFTER);
	WalkOn(&sRead, pcCity, &cSame, &asSame, TEST_SAVED_AFTER);
	cWritten.Init();
	cRead.Init();
	WriteWalked(&cWritten, &sWritten);
	WriteWalked(&cRead, &sRead);
	AssertSameFile(&cWritten, &cRead);

	cRead.Kill();
	cWritten.Kill();
	cSaved.Kill();
	asSame.Kill();
	asPlaces.Kill();
	KillWalked(&sRead);
	KillWalked(&sWritten);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestWalkersSaved(void)
{
	CCity	cCity;

	BeginTests();
	ImageChannelDescriptorInit();
	cCity.Init();
	MakeCity(&cCity, 15, 384, 384);		//In many smaller ones nobody's way is far enough for a bus.
	TestWalkersGoOn(&cCity);
	cCity.Kill();
	ImageChannelDescriptorKill();
	TestStatistics();
}

