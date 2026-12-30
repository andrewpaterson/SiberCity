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
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_CHILDREN_PEOPLE	4000
#define TEST_CHILDREN_HOME		70			//Game cells from home that they'd keep one (CityCars.cpp).
#define TEST_CHILDREN_FROM		(6 * 60)
#define TEST_CHILDREN_DAYS		3


//Rides that a small child was on, by what its parent was doing.
struct STestChildren
{
	int32	iToSchool;
	int32	iFromSchool;
	int32	iToShop;
	int32	iFromShop;
	int32	iElse;
	int32	iOnScooter;
	int32	iWrong;		//Not with a grown-up at the front, or more than two on a scooter.
};


//////////////////////////////////////////////////////////////////////////
//
// Those with a small child and no car have a scooter more often than others without a car.
//
//////////////////////////////////////////////////////////////////////////
static bool HasSmallChild(CCityBehaviour* pcPeople, uint16 uiHousehold)
{
	uint16	uiWho;

	for (uiWho = pcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = pcPeople->GetHouseholds()->GetNext(uiWho))
	{
		if (pcPeople->GetCreature(uiWho)->uiAge == CAG_Child)
		{
			return true;
		}
	}
	return false;
}
static void TestFamiliesHaveScooters(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	uint16			ui;
	int32			aiAll[2];
	int32			aiHave[2];
	bool			bChild;

	pcVehicles = pcPeople->GetVehicles();
	memset(aiAll, 0, sizeof(aiAll));
	memset(aiHave, 0, sizeof(aiHave));
	for (ui = 0; ui < pcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		if ((pcPeople->GetHouseholds()->Get(ui)->uiPeople == 0) || (pcVehicles->GetCarOf(ui) != BEHAVIOUR_NONE))
		{
			continue;
		}
		bChild = HasSmallChild(pcPeople, ui);
		aiAll[bChild ? 1 : 0]++;
		aiHave[bChild ? 1 : 0] += (pcVehicles->NumOf(ui) > 0) ? 1 : 0;
	}
	gcLogger.Info2("Without a car, ", IntToString(aiHave[1]), " of ", IntToString(aiAll[1]), " households with a small child have a scooter, and ", IntToString(aiHave[0]), " of ", IntToString(aiAll[0]), " others", NULL);
	AssertTrue(aiHave[1] > 0);
	AssertTrue(aiHave[1] * aiAll[0] > aiHave[0] * aiAll[1]);
}


//////////////////////////////////////////////////////////////////////////
//
// The town's scooters go to families with a small child and nothing to go in, for as many as there are, and stand near their homes.
//
//////////////////////////////////////////////////////////////////////////
static int32 GiveScooters(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	uint16			uiFamily;
	uint16			uiPlace;
	uint16			ui;
	int32			iGiven;

	pcVehicles = pcPeople->GetVehicles();
	uiFamily = 0;
	iGiven = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		if ((psVehicle->uiOwnerKind != VO_Household) || (psVehicle->uiKind != VK_Scooter) || HasSmallChild(pcPeople, psVehicle->uiOwner))
		{
			continue;
		}
		for (; uiFamily < pcPeople->GetHouseholds()->NumHouseholds(); uiFamily++)
		{
			if ((pcPeople->GetHouseholds()->Get(uiFamily)->uiPeople == 0) || (pcVehicles->NumOf(uiFamily) != 0) || !HasSmallChild(pcPeople, uiFamily))
			{
				continue;
			}
			uiPlace = pcVehicles->FindPlaceOfKind(VK_Scooter, GetPlaceCell(pcPeople->GetCreature(pcPeople->GetHouseholds()->Get(uiFamily)->uiFirst)->sHome), TEST_CHILDREN_HOME);
			if (uiPlace != BEHAVIOUR_NONE)
			{
				pcVehicles->MoveTo(ui, uiPlace);
				pcVehicles->SetOwner(ui, VO_Household, uiFamily);
				iGiven++;
				break;
			}
		}
	}
	return iGiven;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void LookAtRide(CCityBehaviour* pcPeople, uint16 uiVehicle, SCityDrive* psDrive, STestChildren* psRides)
{
	uint16	uiDriver;
	uint16	uiTask;
	bool	bScooter;
	bool	bHome;

	uiDriver = psDrive->auiRiders[0];
	uiTask = pcPeople->GetTaskOf(uiDriver);
	bScooter = pcPeople->GetVehicles()->Get(uiVehicle)->uiKind == VK_Scooter;
	bHome = (pcPeople->GetSteps()->GetStep(pcPeople, uiDriver) != NULL) && (pcPeople->GetSteps()->GetStep(pcPeople, uiDriver)->uiAt == PAT_Larder);
	psRides->iOnScooter += bScooter ? 1 : 0;
	psRides->iWrong += ((pcPeople->GetCreature(uiDriver)->uiAge < CAG_Grown) || (bScooter && (psDrive->uiRiders > 2))) ? 1 : 0;
	if (uiTask == PTA_Escort)
	{
		psRides->iToSchool++;
	}
	else if (uiTask == PTA_Shop)
	{
		psRides->iToShop += bHome ? 0 : 1;
		psRides->iFromShop += bHome ? 1 : 0;
	}
	else if (uiTask == PTA_Fetch)
	{
		psRides->iFromSchool++;
	}
	else
	{
		psRides->iElse++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over a few days small children are taken to school and to the shops, on a scooter among the rest.  Those who came along to a shop come home again.
//
//////////////////////////////////////////////////////////////////////////
static void TestDayOfRides(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CCityDrives*			pcDrives;
	CArrayTemplate<uint8>	abCounted;	//By vehicle, since it last set off.
	STestChildren				sRides;
	SCityDrive*				psDrive;
	uint16					uiVehicle;
	uint16					uiWho;
	size					ui;
	int32					iTick;
	int32					iAlone;
	uint8					uiRider;

	pcPeople = pcSimulation->GetBehaviour();
	pcDrives = pcPeople->GetDrives();
	memset(&sRides, 0, sizeof(STestChildren));
	InitFilled(&abCounted, pcPeople->GetVehicles()->NumVehicles(), (uint8)0);
	for (iTick = 0; iTick < TEST_CHILDREN_DAYS * MINUTES_IN_DAY * TICKS_IN_MINUTE; iTick++)
	{
		pcSimulation->Tick();
		for (ui = 0; (iTick % TICKS_IN_MINUTE == 0) && (ui < pcDrives->NumTaken()); ui++)
		{
			uiVehicle = pcDrives->GetTakenVehicle(ui);
			psDrive = pcDrives->GetTaken(ui);
			if (pcDrives->GetState(uiVehicle) != DR_Driving)
			{
				*abCounted.Get(uiVehicle) = 0;
				continue;
			}
			for (uiRider = 1; (uiRider < psDrive->uiRiders) && (*abCounted.Get(uiVehicle) == 0); uiRider++)
			{
				if (pcPeople->GetCreature(psDrive->auiRiders[uiRider])->uiAge == CAG_Child)
				{
					LookAtRide(pcPeople, uiVehicle, psDrive, &sRides);
					*abCounted.Get(uiVehicle) = 1;
				}
			}
		}
	}
	iAlone = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iAlone += ((pcPeople->GetTaskOf(uiWho) == PTA_GoAlong) && (pcPeople->GetTaskOf(pcPeople->GetThem(uiWho)) != PTA_Shop) && !pcPeople->GetWalkers()->IsWalking(uiWho)) ? 1 : 0;
	}
	gcLogger.Info2("Small children were driven to school ", IntToString(sRides.iToSchool), " times and home from it ", IntToString(sRides.iFromSchool), ", to a shop ", IntToString(sRides.iToShop), " and home from it ", IntToString(sRides.iFromShop), ", and somewhere else ",
		IntToString(sRides.iElse), "; ", IntToString(sRides.iOnScooter), " of those on a scooter; ", IntToString(iAlone), " left behind", NULL);
	AssertInt(0, sRides.iWrong);
	AssertTrue(sRides.iToSchool + sRides.iFromSchool > 0);
	AssertTrue(sRides.iToShop + sRides.iFromShop > 0);
	AssertTrue(sRides.iOnScooter > 0);
	AssertInt(0, iAlone);
	abCounted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityChildren(void)
{
	CCityMaker				cMaker;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(3, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, TEST_CHILDREN_FROM, (size)TEST_CHILDREN_PEOPLE);
	TestFamiliesHaveScooters(pSimulation->GetBehaviour());
	gcLogger.Info2("Given a scooter: ", IntToString(GiveScooters(pSimulation->GetBehaviour())), " families", NULL);
	TestDayOfRides(&pSimulation);
	pSimulation = NULL;
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}


