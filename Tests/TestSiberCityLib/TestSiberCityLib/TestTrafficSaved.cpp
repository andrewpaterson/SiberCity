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
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/VehicleColours.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_SAVED_BEFORE	2600	//Ticks until it's saved, and after.
#define TEST_SAVED_AFTER	2400
#define TEST_TRIPS_SOUGHT	6		//Places that are tried for one each tick.


//The traffic and the trains of a city, with nobody in it.
struct STestDriven
{
	CCityTraffic	cTraffic;
	CCityRailway	cRailway;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void InitDriven(STestDriven* psDriven, CCity* pcCity, CFootPaths* pcPaths)
{
	psDriven->cTraffic.Init();
	psDriven->cTraffic.Make(pcCity, pcPaths, TRAFFIC_VEHICLES_MOST, 7 * 60);
	psDriven->cTraffic.FillStreets(TRAFFIC_VEHICLES_MOST);
	psDriven->cRailway.Init();
	psDriven->cRailway.Make(pcCity, 7 * 60);
}


static void KillDriven(STestDriven* psDriven)
{
	psDriven->cRailway.Kill();
	psDriven->cTraffic.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing else is on its way from it or to it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPlaceFree(CTrafficTrips* pcTrips, uint16 uiPlace)
{
	size	ui;

	for (ui = 0; ui < pcTrips->Num(); ui++)
	{
		if ((pcTrips->GetOf(pcTrips->GetDriven(ui))->uiState != TS_None) && ((pcTrips->GetOf(pcTrips->GetDriven(ui))->uiFrom == uiPlace) || (pcTrips->GetOf(pcTrips->GetDriven(ui))->uiTo == uiPlace)))
		{
			return false;
		}
	}
	return pcTrips->GetDriveWays()->IsReached(uiPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Vehicles set out from one place to park to another all the time, some of them with their lights on.
//
//////////////////////////////////////////////////////////////////////////
static void DriveOn(STestDriven* psDriven, CCity* pcCity, CRandom* pcRandom, int32 iTicks)
{
	CTrafficTrips*	pcTrips;
	uint16			uiFrom;
	uint16			uiTo;
	uint8			uiKind;
	size			ui;
	int32			iTick;
	int32			i;

	pcTrips = psDriven->cTraffic.GetTrips();
	for (iTick = 0; iTick < iTicks; iTick++)
	{
		for (i = 0; i < TEST_TRIPS_SOUGHT; i++)
		{
			uiFrom = (uint16)pcRandom->Next(0, (int32)pcCity->GetGrid()->GetParking()->NumElements() - 1);
			uiTo = (uint16)pcRandom->Next(0, (int32)pcCity->GetGrid()->GetParking()->NumElements() - 1);
			uiKind = (uint8)(((iTick & 31) == 0) ? VK_Ambulance : (((iTick & 3) == 0) ? VK_Scooter : VK_Car));
			if (IsPlaceFree(pcTrips, uiFrom) && IsPlaceFree(pcTrips, uiTo))
			{
				pcTrips->SetOff(uiKind, (uiKind == VK_Ambulance) ? (uint8)BEACON_RED : (uint8)0, uiFrom, uiTo);
			}
		}
		psDriven->cTraffic.Tick();
		psDriven->cRailway.Tick();
		for (ui = 0; ui < pcTrips->Num(); ui++)
		{
			if (pcTrips->IsStanding(pcTrips->GetDriven(ui)))
			{
				pcTrips->TakeAway(pcTrips->GetOf(pcTrips->GetDriven(ui))->uiTo);
			}
			else if (pcTrips->IsThere(psDriven->cTraffic.GetIndex(pcTrips->GetDriven(ui))))
			{
				pcTrips->End(psDriven->cTraffic.GetIndex(pcTrips->GetDriven(ui)));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void WriteDriven(CMemoryFile* pcMemory, STestDriven* psDriven)
{
	CFileBasic	cFile;

	cFile.Init(pcMemory);
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(psDriven->cTraffic.Write(&cFile));
	AssertTrue(psDriven->cRailway.Write(&cFile));
	AssertTrue(cFile.Close());
}


//////////////////////////////////////////////////////////////////////////
//
// Read into the same city's, they go on just as those that were never saved do: after a while all that's written of both is the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestDrivenGoOn(CCity* pcCity, CFootPaths* pcPaths)
{
	STestDriven	sWritten;
	STestDriven	sRead;
	CMemoryFile	cSaved;
	CMemoryFile	cWritten;
	CMemoryFile	cRead;
	CFileBasic	cFile;
	CRandom		cRandom;
	CRandom		cSame;
	int32		iTrips;
	int32		iRunning;
	size		ui;

	cRandom.Init(77);
	InitDriven(&sWritten, pcCity, pcPaths);
	DriveOn(&sWritten, pcCity, &cRandom, TEST_SAVED_BEFORE);
	iTrips = 0;
	for (ui = 0; ui < sWritten.cTraffic.GetTrips()->Num(); ui++)
	{
		iTrips += (sWritten.cTraffic.GetTrips()->GetOf(sWritten.cTraffic.GetTrips()->GetDriven(ui))->uiState != TS_None) ? 1 : 0;
	}
	iRunning = 0;
	for (ui = 0; ui < sWritten.cRailway.NumTrains(); ui++)
	{
		iRunning += sWritten.cRailway.GetTrain(ui)->bRunning ? 1 : 0;
	}
	AssertTrue(iTrips > 50);
	AssertTrue(iRunning > 0);
	cSaved.Init();
	WriteDriven(&cSaved, &sWritten);

	InitDriven(&sRead, pcCity, pcPaths);
	cFile.Init(&cSaved);
	AssertTrue(cFile.Open(EFM_Read));
	AssertTrue(sRead.cTraffic.Read(&cFile));
	AssertTrue(sRead.cRailway.Read(&cFile));
	AssertTrue(cFile.Close());

	cSame = cRandom;
	DriveOn(&sWritten, pcCity, &cRandom, TEST_SAVED_AFTER);
	DriveOn(&sRead, pcCity, &cSame, TEST_SAVED_AFTER);
	cWritten.Init();
	cRead.Init();
	WriteDriven(&cWritten, &sWritten);
	WriteDriven(&cRead, &sRead);
	AssertTrue(cWritten.GetBufferSize() == cRead.GetBufferSize());
	AssertTrue(memcmp(cWritten.GetBufferPointer(), cRead.GetBufferPointer(), (size_t)cWritten.GetBufferSize()) == 0);
	cRead.Kill();
	cWritten.Kill();
	cSaved.Kill();
	KillDriven(&sRead);
	KillDriven(&sWritten);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestTrafficSaved(void)
{
	CCity		cCity;
	CFootPaths	cPaths;

	BeginTests();
	ImageChannelDescriptorInit();
	cCity.Init();
	MakeCity(&cCity, 1);
	InitTestPaths(&cPaths, &cCity);
	TestDrivenGoOn(&cCity, &cPaths);
	cPaths.Kill();
	cCity.Kill();
	ImageChannelDescriptorKill();
	TestStatistics();
}

