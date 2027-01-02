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
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FNVHash.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "BaseLib/MemoryFile.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPeopleRecords.h"
#include "SiberCityLib/SavedCity.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_SAVED_FOLDER	"Output" _FS_ "SavedCity"
#define TEST_SAVED_SEED		15
#define TEST_SAVED_SIZE		384
#define TEST_SAVED_PEOPLE	900
#define TEST_SAVED_HOURS	3		//That it goes on for after it's loaded, and is compared in.


//What's compared of two cities, each by a number that comes from all of it.
enum ECityPart
{
	CP_Clock,
	CP_People,
	CP_Steps,
	CP_Things,
	CP_Props,
	CP_Air,
	CP_Chance,
	CP_Money,
	CP_Vehicles,
	CP_Walkers,
	CP_Traffic,
	CP_Trains,
	CP_Now,			//CCitySimulation::WriteNow, byte for byte.
	CP_Max
};


static const char* const	gaszCityParts[CP_Max] = {"clock", "people", "steps", "things", "props", "air", "chance", "money", "vehicles", "walkers", "traffic", "trains", "now"};


struct SCityParted
{
	uint32	auiHashes[CP_Max];
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
static void Mix(uint32* puiHash, M tValue) { *puiHash = FNVHash32(&tValue, sizeof(M), *puiHash); }


template<class M>
static void MixItems(uint32* puiHash, CArrayTemplate<M>* pasItems)
{
	Mix(puiHash, (uint32)pasItems->NumElements());
	*puiHash = FNVHash32(pasItems->GetData(), (lsize)pasItems->NumElements() * sizeof(M), *puiHash);
}


//////////////////////////////////////////////////////////////////////////
//
// What a random generator will give next, of which it's left as it was.
//
//////////////////////////////////////////////////////////////////////////
static int32 PeekRandom(CRandom* pcRandom)
{
	CRandom	cRandom;

	cRandom = *pcRandom;
	return cRandom.Next(0, INT32_MAX);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MixRecords(SCityParted* psDest, CCity* pcCity, CCityBehaviour* pcPeople)
{
	CCityPeopleRecords	cRecords;
	SHousehold*			psHousehold;
	size				ui;

	cRecords.Init();
	cRecords.Make(pcCity, pcPeople);
	MixItems(&psDest->auiHashes[CP_Clock], &cRecords.masTime);
	MixItems(&psDest->auiHashes[CP_People], &cRecords.masPeople);
	MixItems(&psDest->auiHashes[CP_People], &cRecords.masTies);
	for (ui = 0; ui < cRecords.masHouseholds.NumElements(); ui++)
	{
		psHousehold = &cRecords.masHouseholds.Get(ui)->sHousehold;
		Mix(&psDest->auiHashes[CP_Money], psHousehold->iMoney);
		psHousehold->iMoney = 0;
	}
	MixItems(&psDest->auiHashes[CP_People], &cRecords.masHouseholds);
	MixItems(&psDest->auiHashes[CP_People], &cRecords.masPosts);
	MixItems(&psDest->auiHashes[CP_People], &cRecords.masTold);
	MixItems(&psDest->auiHashes[CP_Things], &cRecords.masHolders);
	MixItems(&psDest->auiHashes[CP_Things], &cRecords.masItems);
	MixItems(&psDest->auiHashes[CP_Vehicles], &cRecords.masVehicles);
	MixItems(&psDest->auiHashes[CP_Money], &cRecords.mauiPockets);
	MixItems(&psDest->auiHashes[CP_Money], &cRecords.masPlaceBooks);
	MixItems(&psDest->auiHashes[CP_Money], &cRecords.masBooks);
	MixItems(&psDest->auiHashes[CP_Money], &cRecords.masPurse);
	cRecords.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MixWalkers(uint32* puiHash, CCityBehaviour* pcPeople)
{
	SCityWalker*	psWalker;
	uint16			uiWho;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		Mix(puiHash, pcPeople->GetWalkers()->IsWalking(uiWho) ? 1 : 0);
		if (pcPeople->GetWalkers()->IsWalking(uiWho))
		{
			psWalker = pcPeople->GetWalkers()->Get(uiWho);
			Mix(puiHash, psWalker->sPlace.x);
			Mix(puiHash, psWalker->sPlace.y);
			Mix(puiHash, psWalker->sPlace.z);
			Mix(puiHash, psWalker->uiWalked);
			Mix(puiHash, psWalker->iHidden);
			Mix(puiHash, psWalker->uiRoute);
			Mix(puiHash, psWalker->uiStep);
			Mix(puiHash, psWalker->uiRide);
			Mix(puiHash, psWalker->uiLeg);
			Mix(puiHash, psWalker->uiBreath);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MixNow(uint32* puiHash, CCitySimulation* pcSimulation)
{
	CMemoryFile	cMemoryFile;
	CFileBasic	cFile;

	cMemoryFile.Init();
	cFile.Init(&cMemoryFile);
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(pcSimulation->WriteNow(&cFile));
	*puiHash = FNVHash32(cMemoryFile.GetBufferPointer(), cMemoryFile.GetBufferSize(), *puiHash);
	cFile.Close();
	cFile.Kill();
	cMemoryFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MixTraffic(SCityParted* psDest, CCitySimulation* pcSimulation)
{
	SCityVehicle*	psVehicle;
	SCityTrain*		psTrain;
	uint32*			puiHash;
	size			ui;

	puiHash = &psDest->auiHashes[CP_Traffic];
	for (ui = 0; ui < pcSimulation->GetTraffic()->NumVehicles(); ui++)
	{
		psVehicle = pcSimulation->GetTraffic()->GetVehicle(ui);
		Mix(puiHash, psVehicle->uiKind);
		Mix(puiHash, psVehicle->uiLane);
		if (pcSimulation->GetTraffic()->IsAbout(psVehicle))
		{
			Mix(puiHash, psVehicle->iAlong);
			Mix(puiHash, psVehicle->iSpeed);
			Mix(puiHash, psVehicle->sPlace.x);
			Mix(puiHash, psVehicle->sPlace.y);
			Mix(puiHash, psVehicle->sPlace.z);
		}
	}
	puiHash = &psDest->auiHashes[CP_Trains];
	for (ui = 0; ui < pcSimulation->GetRailway()->NumTrains(); ui++)
	{
		psTrain = pcSimulation->GetRailway()->GetTrain(ui);
		Mix(puiHash, psTrain->bRunning);
		Mix(puiHash, psTrain->uiStation);
		Mix(puiHash, psTrain->iAlong);
		Mix(puiHash, psTrain->iSpeed);
		Mix(puiHash, psTrain->iWait);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void FindParted(SCityParted* psDest, CCity* pcCity, CCitySimulation* pcSimulation)
{
	CCityBehaviour*		pcPeople;
	SCityRegion*		psRegion;
	SVendingMachine*	psMachine;
	uint32				ui;
	size				uiProp;
	uint16				uiWho;

	for (ui = 0; ui < CP_Max; ui++)
	{
		psDest->auiHashes[ui] = FNV_HASH32_START;
	}
	pcPeople = pcSimulation->GetBehaviour();
	Mix(&psDest->auiHashes[CP_Clock], pcSimulation->GetDay());
	Mix(&psDest->auiHashes[CP_Clock], pcSimulation->GetMinute());
	Mix(&psDest->auiHashes[CP_Clock], pcSimulation->GetTicks());
	Mix(&psDest->auiHashes[CP_Clock], pcPeople->GetTicksInMinute());
	Mix(&psDest->auiHashes[CP_Clock], pcSimulation->GetTraffic()->GetTick());
	MixRecords(psDest, pcCity, pcPeople);
	for (ui = 0; ui < pcPeople->GetMachines()->NumMachines(); ui++)
	{
		psMachine = pcPeople->GetMachines()->Get((size)ui);
		Mix(&psDest->auiHashes[CP_Things], psMachine->uiComing);
		Mix(&psDest->auiHashes[CP_Things], psMachine->uiShort);
	}
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		Mix(&psDest->auiHashes[CP_Steps], pcPeople->GetTaskOf(uiWho));
		Mix(&psDest->auiHashes[CP_Steps], pcPeople->IsGoing(uiWho) ? 1 : 0);
	}
	for (ui = 0; ui < pcCity->GetGrid()->NumRegions(); ui++)
	{
		psRegion = pcCity->GetGrid()->GetRegion((size)ui);
		for (uiProp = 0; uiProp < psRegion->asProps.NumElements(); uiProp++)
		{
			Mix(&psDest->auiHashes[CP_Props], psRegion->asProps.Get(uiProp)->uiState);
		}
	}
	for (ui = 0; ui < pcPeople->GetAir()->NumCells(); ui++)
	{
		Mix(&psDest->auiHashes[CP_Air], pcPeople->GetAir()->GetDegrees(ui));
		Mix(&psDest->auiHashes[CP_Air], pcPeople->GetAir()->GetSmoke(ui));
	}
	for (ui = 0; ui < pcCity->GetWindows()->NumWindows(); ui++)
	{
		Mix(&psDest->auiHashes[CP_Air], pcPeople->GetWindows()->GetOpen(ui, pcPeople->GetTicks()));
	}
	Mix(&psDest->auiHashes[CP_Chance], PeekRandom(pcSimulation->GetTraffic()->GetRandom()));
	MixWalkers(&psDest->auiHashes[CP_Walkers], pcPeople);
	MixTraffic(psDest, pcSimulation);
	MixNow(&psDest->auiHashes[CP_Now], pcSimulation);
}


//////////////////////////////////////////////////////////////////////////
//
// The first part that differs is named.
//
//////////////////////////////////////////////////////////////////////////
static void AssertSameParts(const SCityParted* psExpected, const SCityParted* psActual)
{
	int32	i;

	for (i = 0; (i < CP_Max - 1) && (psExpected->auiHashes[i] == psActual->auiHashes[i]); i++)
	{
	}
	AssertString((psExpected->auiHashes[i] == psActual->auiHashes[i]) ? "" : gaszCityParts[i], "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TickTimes(CCitySimulation* pcSimulation, int32 iTicks)
{
	int32	i;

	for (i = 0; i < iTicks; i++)
	{
		pcSimulation->Tick();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same city goes the same way whether it's saved on the way or not, and however many threads it has.  Loaded, it's as it
// was when it was saved, and hours later it's still as it is if it never was.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityGoesOn(CSavedCity* pcSaved, CCity* pcCity, int32 iMinute, int32 iTicks, int32 iTicksInMinute)
{
	Ptr<CCitySimulation>	pSimulation;
	SCityParted				sExpected;
	SCityParted				asLater[TEST_SAVED_HOURS];
	SCityParted				sActual;
	size					uiRoots;
	int32					iDay;
	int32					iMinuteSaved;
	int32					i;

	AssertTrue(pcSaved->Open(TEST_SAVED_FOLDER, DS_No));
	AssertFalse(pcSaved->IsAny());
	pSimulation = OPMalloc<CCitySimulation>(pcCity, iMinute, (size)TEST_SAVED_PEOPLE);
	ShowWholeCity(pSimulation->GetBehaviour(), pcCity);
	TickTimes(&pSimulation, iTicks);
	FindParted(&sExpected, pcCity, &pSimulation);
	for (i = 0; i < TEST_SAVED_HOURS; i++)
	{
		TickTimes(&pSimulation, 60 * TICKS_IN_MINUTE);
		FindParted(&asLater[i], pcCity, &pSimulation);
	}
	pSimulation = NULL;

	pSimulation = OPNMalloc<CCitySimulation>(CITY_SAVED_NAME, pcCity, iMinute, (size)TEST_SAVED_PEOPLE, (size)TRAFFIC_VEHICLES_MOST, 3);
	ShowWholeCity(pSimulation->GetBehaviour(), pcCity);
	TickTimes(&pSimulation, iTicks / 3);
	AssertTrue(pcSaved->Save(pSimulation));
	uiRoots = ORoot()->NumObjects();
	TickTimes(&pSimulation, iTicks - iTicks / 3);
	FindParted(&sActual, pcCity, &pSimulation);
	AssertSameParts(&sExpected, &sActual);
	AssertTrue(pSimulation->GetBehaviour()->NumOut() > 20);
	AssertInt(iTicksInMinute, pSimulation->GetBehaviour()->GetTicksInMinute());

	AssertTrue(pcSaved->Save(pSimulation));
	AssertInt((int32)uiRoots, (int32)ORoot()->NumObjects());
	FindParted(&sActual, pcCity, &pSimulation);
	AssertSameParts(&sExpected, &sActual);
	iDay = pSimulation->GetDay();
	iMinuteSaved = pSimulation->GetMinute();
	TickTimes(&pSimulation, 40);
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());		//What happened after it was saved is lost.

	AssertTrue(pcSaved->Open(TEST_SAVED_FOLDER, DS_No));
	AssertTrue(pcSaved->IsAny());
	pSimulation = pcSaved->Load();
	AssertTrue(pSimulation.IsNotNull());
	RemakeCity(pcCity, pSimulation->GetRecipe());
	AssertTrue(pSimulation->GoOn(pcCity, 3));
	FindParted(&sActual, pcCity, &pSimulation);
	AssertSameParts(&sExpected, &sActual);
	AssertInt(iDay, pSimulation->GetDay());
	AssertInt(iMinuteSaved, pSimulation->GetMinute());
	for (i = 0; i < TEST_SAVED_HOURS; i++)
	{
		TickTimes(&pSimulation, 60 * TICKS_IN_MINUTE);
		FindParted(&sActual, pcCity, &pSimulation);
		AssertSameParts(&asLater[i], &sActual);
	}
	AssertInt((iMinuteSaved + 60 * TEST_SAVED_HOURS) % MINUTES_IN_DAY, pSimulation->GetMinute());
	AssertInt(iDay + (iMinuteSaved + 60 * TEST_SAVED_HOURS) / MINUTES_IN_DAY, pSimulation->GetDay());
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
}


//////////////////////////////////////////////////////////////////////////
//
// It doesn't go on in a city that isn't its own.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityRefused(CSavedCity* pcSaved)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	cCity.Init();
	AssertTrue(pcSaved->Open(TEST_SAVED_FOLDER, DS_No));
	pSimulation = pcSaved->Load();
	AssertTrue(pSimulation.IsNotNull());
	AssertInt(TEST_SAVED_SEED, (int32)pSimulation->GetRecipe()->uiSeed);
	AssertInt(TEST_SAVED_SIZE, pSimulation->GetRecipe()->iWidth);
	MakeCity(&cCity, TEST_SAVED_SEED + 1, TEST_SAVED_SIZE, TEST_SAVED_SIZE);
	gcLogger.SetBreakOnError(false);
	AssertFalse(pSimulation->GoOn(&cCity));
	gcLogger.SetBreakOnError(true);
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void EmptyFolder(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(TEST_SAVED_FOLDER);
	AssertTrue(cFileUtil.TouchDir(TEST_SAVED_FOLDER));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSavedCity(void)
{
	CFileUtil	cFileUtil;
	CSavedCity	cSaved;
	CCity		cCity;

	BeginTests();
	ImageChannelDescriptorInit();
	cCity.Init();
	MakeCity(&cCity, TEST_SAVED_SEED, TEST_SAVED_SIZE, TEST_SAVED_SIZE);
	gcLogger.Info2("The city's hash, which is to be the same on every build, is ", IntToString((int32)cCity.GetHash()), NULL);
	cSaved.Init();

	EmptyFolder();
	TestCityGoesOn(&cSaved, &cCity, 7 * 60 + 30, 47 * TICKS_IN_MINUTE + 11, 11);					//In the middle of a minute.
	EmptyFolder();
	TestCityGoesOn(&cSaved, &cCity, 23 * 60 + 15, 45 * TICKS_IN_MINUTE, TICKS_IN_MINUTE);	//At midnight.
	TestCityRefused(&cSaved);

	cSaved.Kill();
	cCity.Kill();
	cFileUtil.RemoveDir(TEST_SAVED_FOLDER);
	ImageChannelDescriptorKill();
	TestStatistics();
}

