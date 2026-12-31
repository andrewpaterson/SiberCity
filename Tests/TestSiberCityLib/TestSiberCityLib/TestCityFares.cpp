/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMoney.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_FARE_MINUTES	50
#define TEST_FARE_TOWN		256		//So small that no bus goes through it.


//Who got on in a morning.
struct STestFares
{
	int32	iFares;		//What they ought to have paid,
	int32	iPaying;	//how many of them,
	int32	iFree;		//and how many ride free.
	int32	iTrains;
	int32	iPoor;		//They'd been told to walk.
	int32	iWithout;	//They ought to have paid and didn't,
	int32	iCaught;	//and were seen.
};


//////////////////////////////////////////////////////////////////////////
//
// Those who are young or old ride free, and nobody else does unless they can pay.
//
//////////////////////////////////////////////////////////////////////////
static void TestFaresAsked(CCityBehaviour* pcPeople)
{
	SHousehold*	psHousehold;
	uint16		uiWho;
	uint8		uiAge;
	int32		iMoney;
	int32		iWrong;
	int32		aiAges[CAG_Num];

	memset(aiAges, 0, sizeof(aiAges));
	iWrong = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiAge = pcPeople->GetCreature(uiWho)->uiAge;
		if (pcPeople->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE)
		{
			continue;
		}
		aiAges[uiAge]++;
		psHousehold = pcPeople->GetHouseholdOf(uiWho);
		iMoney = psHousehold->iMoney;
		psHousehold->iMoney = 0;
		if ((uiAge == CAG_Teen) || (uiAge == CAG_Grown))
		{
			iWrong += ((pcPeople->GetFare(uiWho, false) == 2) && (pcPeople->GetFare(uiWho, true) == 4)) ? 0 : 1;
			iWrong += (pcPeople->CanPayToRide(uiWho) == pcPeople->IsDodger(uiWho)) ? 0 : 1;
			psHousehold->iMoney = 12;
		}
		else
		{
			iWrong += ((pcPeople->GetFare(uiWho, false) == 0) && (pcPeople->GetFare(uiWho, true) == 0)) ? 0 : 1;
		}
		iWrong += pcPeople->CanPayToRide(uiWho) ? 0 : 1;
		psHousehold->iMoney = iMoney;
	}
	AssertInt(0, iWrong);
	AssertTrue((aiAges[CAG_Child] > 0) && (aiAges[CAG_Teen] > 0) && (aiAges[CAG_Grown] > 0) && (aiAges[CAG_Old] > 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Some minutes of the morning, with who gets on.
//
//////////////////////////////////////////////////////////////////////////
static STestFares WatchFares(CCitySimulation* pcSimulation)
{
	CArrayTemplate<SRideTaken>*	pasTaken;
	CCityBehaviour*				pcPeople;
	STestFares					sFares;
	uint16						uiFare;
	int32						iTicks;
	size						ui;

	memset(&sFares, 0, sizeof(STestFares));
	pcPeople = pcSimulation->GetBehaviour();
	for (iTicks = 0; iTicks < TEST_FARE_MINUTES * TICKS_IN_MINUTE; iTicks++)
	{
		pcSimulation->Tick();
		pasTaken = pcPeople->GetWalkers()->GetRiding()->GetTaken();
		for (ui = 0; ui < pasTaken->NumElements(); ui++)
		{
			uiFare = pcPeople->GetFare(pasTaken->Get(ui)->uiWho, pasTaken->Get(ui)->bTrain);
			if ((uiFare > 0) && pcPeople->IsDodger(pasTaken->Get(ui)->uiWho))
			{
				sFares.iWithout++;
				sFares.iCaught += (pcPeople->GetWalkers()->Get(pasTaken->Get(ui)->uiWho)->uiTicket == TKT_Caught) ? 1 : 0;
				continue;
			}
			AssertInt(TKT_Paid, pcPeople->GetWalkers()->Get(pasTaken->Get(ui)->uiWho)->uiTicket);
			sFares.iFares += uiFare;
			sFares.iPaying += (uiFare > 0) ? 1 : 0;
			sFares.iFree += (uiFare == 0) ? 1 : 0;
			sFares.iTrains += pasTaken->Get(ui)->bTrain ? 1 : 0;
			sFares.iPoor += pcPeople->GetWalkers()->Get(pasTaken->Get(ui)->uiWith)->bNoRides ? 1 : 0;
		}
	}
	return sFares;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody who gets on pays the city, but for a few who are crooked.  Some of those are fined, 15 if they have it.  There's as much money as before.
//
//////////////////////////////////////////////////////////////////////////
static void TestFaresPaid(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	STestFares				sFares;
	int64					iAll;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60);
	pcPeople = pSimulation->GetBehaviour();
	TestFaresAsked(pcPeople);
	iAll = CountMoney(pcPeople);
	sFares = WatchFares(&pSimulation);
	gcLogger.Info2("In ", IntToString(TEST_FARE_MINUTES), " minutes ", IntToString(sFares.iPaying), " paid for a ride, ", IntToString(sFares.iTrains), " of all by train, and ", IntToString(sFares.iFree), " rode free", NULL);
	AssertTrue(sFares.iPaying > 30);
	AssertInt(0, sFares.iPoor);
	AssertTrue((sFares.iWithout > 0) && (sFares.iWithout * 8 < sFares.iPaying));
	AssertTrue(sFares.iCaught < sFares.iWithout);
	AssertTrue(pcPeople->GetMoney()->GetCity()->iFares >= sFares.iFares + sFares.iCaught);
	AssertTrue(pcPeople->GetMoney()->GetCity()->iFares <= sFares.iFares + sFares.iCaught * 15);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Hardly anybody has any money, so those who'd pay walk.
//
//////////////////////////////////////////////////////////////////////////
static void TestFaresPoor(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	STestFares				sFares;
	uint16					ui;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60);
	pcPeople = pSimulation->GetBehaviour();
	for (ui = 0; ui < pcPeople->NumWhos(); ui++)
	{
		pcPeople->GetWalkers()->Stop(ui);		//Those who were on their way already.
	}
	for (ui = 0; ui < pcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		pcPeople->GetHouseholds()->Get(ui)->iMoney = 0;
	}
	sFares = WatchFares(&pSimulation);
	AssertInt(0, sFares.iPoor);
	AssertTrue(sFares.iPaying < 10);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A town with neither buses nor a railway pays nobody to drive trains, and what's parked there is numbered as anywhere else.
//
//////////////////////////////////////////////////////////////////////////
static void TestNothingToRide(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityRides*				pcRides;

	cCity.Init();
	MakeCity(&cCity, 8, TEST_FARE_TOWN, TEST_FARE_TOWN);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 12 * 60, (size)200, (size)0);
	pcPeople = pSimulation->GetBehaviour();
	pcRides = pcPeople->GetParts()->pcRoutes->GetRides();
	AssertNull(pcRides->GetRailway());
	AssertSize(0, pcRides->NumTrains());
	AssertInt(3 + (int32)pSimulation->GetTraffic()->NumVehicles(), GetOwnedNumber(pcPeople, 3));
	pcPeople->GetMoney()->PassWeek(pcPeople);
	TickMinutes(&pSimulation, 5);
	pSimulation = NULL;
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityFares(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 1);
	TestFaresPaid(&cCity);
	TestFaresPoor(&cCity);
	cCity.Kill();
	TestNothingToRide();

	ObjectsKill(false);
	TestStatistics();
}

