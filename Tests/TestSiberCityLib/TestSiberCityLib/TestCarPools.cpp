/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CarPools.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PersonCard.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define POOLS_SEED		1
#define POOLS_PEOPLE	9000
#define POOLS_FROM		(3 * 60)	//The minute of the day that they're watched from, as those who begin early get up,
#define POOLS_MINUTES	(8 * 60)	//for so long.


//////////////////////////////////////////////////////////////////////////
//
// Those who go together work in the same building and have about the same hours.  Whoever drives has a car and is driven by nobody, and nobody they
// drive has anything to drive.
//
//////////////////////////////////////////////////////////////////////////
static void TestAllPools(CCityBehaviour* pcPeople)
{
	CCarPools*	pcPools;
	SPost*		psPost;
	SPost*		psOther;
	uint16		uiDriver;
	uint16		uiWho;
	uint16		uiWith;
	int32		iDrivers;
	int32		iWith;

	pcPools = pcPeople->GetPools();
	iDrivers = 0;
	for (uiDriver = 0; uiDriver < pcPeople->NumWhos(); uiDriver++)
	{
		iWith = 0;
		for (uiWho = pcPools->GetFirstWith(uiDriver); uiWho != BEHAVIOUR_NONE; uiWho = pcPools->GetNextWith(uiWho))
		{
			AssertInt(uiDriver, pcPools->GetDriverOf(uiWho));
			AssertInt(0, pcPools->NumWith(uiWho));
			AssertTrue(pcPeople->GetPerson(uiWho)->uiHousehold != pcPeople->GetPerson(uiDriver)->uiHousehold);
			AssertInt(0, pcPeople->GetVehicles()->NumOf(pcPeople->GetPerson(uiWho)->uiHousehold));
			AssertInt(pcPeople->GetLotOfJob(uiDriver), pcPeople->GetLotOfJob(uiWho));
			psPost = pcPeople->GetWork()->GetOf(uiWho);
			psOther = pcPeople->GetWork()->GetOf(uiDriver);
			AssertTrue(abs((int32)psPost->sHours.uiFrom - psOther->sHours.uiFrom) <= 30);
			AssertTrue(abs((int32)psPost->sHours.uiTo - psOther->sHours.uiTo) <= 30);
			iWith++;
		}
		AssertInt(iWith, pcPools->NumWith(uiDriver));
		AssertTrue(iWith <= POOL_MOST);
		if (iWith > 0)
		{
			AssertTrue(pcPeople->GetVehicles()->GetCarOf(pcPeople->GetPerson(uiDriver)->uiHousehold) != BEHAVIOUR_NONE);
			AssertInt(BEHAVIOUR_NONE, pcPools->GetDriverOf(uiDriver));
			iDrivers++;
		}
		for (uiWith = pcPools->GetFirstWith(uiDriver); uiWith != BEHAVIOUR_NONE; uiWith = pcPools->GetNextWith(uiWith))
		{
			AssertTrue(uiWith != uiDriver);
		}
	}
	AssertTrue(iDrivers > 10);
}


//////////////////////////////////////////////////////////////////////////
//
// Both of them say so on their cards.
//
//////////////////////////////////////////////////////////////////////////
static void TestPoolOnCard(CCityBehaviour* pcPeople)
{
	CCarPools*	pcPools;
	CCardText	cText;
	uint16		uiDriver;

	pcPools = pcPeople->GetPools();
	for (uiDriver = 0; (uiDriver < pcPeople->NumWhos()) && (pcPools->NumWith(uiDriver) == 0); uiDriver++)
	{
	}
	cText.Init();
	AddPool(&cText, pcPeople, uiDriver);
	AssertTrue(cText.szText.StartsWith("\nDrives "));
	AssertTrue(cText.szText.EndsWith(" there"));
	cText.Kill();
	cText.Init();
	AddPool(&cText, pcPeople, pcPools->GetFirstWith(uiDriver));
	AssertTrue(cText.szText.StartsWith("\nGoes there with "));
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a morning some ride with whoever drives them, in that one's car, and most are at work after that.
//
//////////////////////////////////////////////////////////////////////////
static void TestMorning(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CCityDrives*			pcDrives;
	CArrayTemplate<uint8>	auiRode;		//By who they are: 1 for somebody who has, and 2 once they're at work.
	uint16					uiVehicle;
	uint16					uiDriver;
	uint16					uiWho;
	int32					iTick;
	int32					iRode;
	int32					iThere;
	size					ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcDrives = pcPeople->GetDrives();
	auiRode.Init();
	auiRode.AddNum(pcPeople->NumWhos());
	auiRode.Zero();
	for (iTick = 0; iTick < POOLS_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pcSimulation->Tick();
		for (ui = 0; (iTick % 5 == 0) && (ui < pcDrives->NumTaken()); ui++)
		{
			uiVehicle = pcDrives->GetTakenVehicle(ui);
			uiDriver = pcDrives->GetDriver(uiVehicle);
			if ((uiDriver == BEHAVIOUR_NONE) || (pcPeople->GetPools()->NumWith(uiDriver) == 0) || (uiVehicle != pcPeople->GetVehicles()->GetCarOf(pcPeople->GetPerson(uiDriver)->uiHousehold)))
			{
				continue;
			}
			for (uiWho = pcPeople->GetPools()->GetFirstWith(uiDriver); uiWho != BEHAVIOUR_NONE; uiWho = pcPeople->GetPools()->GetNextWith(uiWho))
			{
				*auiRode.Get(uiWho) = (pcDrives->IsUnderWay(uiVehicle) && pcDrives->IsRider(uiVehicle, uiWho) && (*auiRode.Get(uiWho) == 0)) ? (uint8)1 : *auiRode.Get(uiWho);
			}
		}
		for (uiWho = 0; (iTick % TICKS_IN_MINUTE == 0) && (uiWho < auiRode.NumElements()); uiWho++)
		{
			*auiRode.Get(uiWho) = ((*auiRode.Get(uiWho) == 1) && pcPeople->GetWork()->IsAtPost(uiWho)) ? (uint8)2 : *auiRode.Get(uiWho);
		}
	}
	iRode = 0;
	iThere = 0;
	for (uiWho = 0; uiWho < auiRode.NumElements(); uiWho++)
	{
		iRode += (*auiRode.Get(uiWho) != 0) ? 1 : 0;
		iThere += (*auiRode.Get(uiWho) == 2) ? 1 : 0;
	}
	AssertTrue(iRode >= 8);
	AssertTrue(iThere * 4 >= iRode * 3);
	auiRode.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCarPools(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, POOLS_SEED, 448, 448);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, POOLS_FROM, POOLS_PEOPLE);
	pSimulation->Tick();

	TestAllPools(pSimulation->GetBehaviour());
	TestPoolOnCard(pSimulation->GetBehaviour());
	TestMorning(&pSimulation);

	pSimulation = NULL;
	cCity.Kill();
	ObjectsKill(false);
	TestStatistics();
}
