/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "BaseLib/FNVHash.h"
#include "BaseLib/MemoryFile.h"
#include "SiberCityLib/CityPeopleRecords.h"
#include "TestLib/Assert.h"
#include "TestCityParts.h"


static const char* const	gaszCityParts[CP_Max] = {"clock", "people", "steps", "things", "props", "air", "chance", "money", "vehicles", "walkers", "traffic", "trains", "now"};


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
void FindParted(SCityParted* psDest, CCity* pcCity, CCitySimulation* pcSimulation)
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
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetCityPartName(int32 iPart) { return gaszCityParts[iPart]; }

