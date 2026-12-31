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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/ShopTables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_CHILDREN_PEOPLE	4000
#define TEST_CHILDREN_HOME		70			//Game cells from home that they'd keep one (CityCars.cpp).
#define TEST_CHILDREN_FROM		(6 * 60)
#define TEST_CHILDREN_DAYS		3
#define TEST_CHILDREN_MEALS		12			//Each of a parent and a child, from
#define TEST_CHILDREN_SUPPER	(17 * 60)	//on, for so many minutes.
#define TEST_CHILDREN_LONG		(3 * 60)
#define TEST_CHILDREN_HUNGRY	120
#define TEST_CHILDREN_MONEY		500


//Rides that a small child was on, by what its parent was doing.
struct STestChildren
{
	int32	iToSchool;
	int32	iFromSchool;
	int32	iToShop;
	int32	iFromShop;
	int32	iOut;		//To a park, to eat or to friends.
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
	else if ((uiTask == PTA_Stroll) || (uiTask == PTA_EatOut) || (uiTask == PTA_EatAtStall) || (uiTask == PTA_Visit))
	{
		psRides->iOut++;
	}
	else
	{
		psRides->iElse++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who sit with a parent who's eating out, a moment later: whether they've eaten there too.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountMeals(CCityBehaviour* pcPeople, CArrayTemplate<uint8>* pauiHunger)
{
	uint16	uiWho;
	uint8	uiFull;
	int32	iAte;

	iAte = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiFull = pcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger];
		iAte += ((pcPeople->GetTaskOf(uiWho) == PTA_SitAlong) && (uiFull > *pauiHunger->Get(uiWho))) ? 1 : 0;
		*pauiHunger->Get(uiWho) = uiFull;
	}
	return iAte;
}


//////////////////////////////////////////////////////////////////////////
//
// Over a few days small children are taken to school, to the shops and out, on a scooter among the rest.  Those who came along come home again.
//
//////////////////////////////////////////////////////////////////////////
static void TestDayOfRides(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CCityDrives*			pcDrives;
	CArrayTemplate<uint8>	abCounted;	//By vehicle, since it last set off.
	STestChildren			sRides;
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
		iAlone += (CCityBehaviour::IsAlongTask(pcPeople->GetTaskOf(uiWho)) && !CCityBehaviour::IsTaskWithChild(pcPeople->GetTaskOf(pcPeople->GetThem(uiWho))) && !pcPeople->GetWalkers()->IsWalking(uiWho) && !pcPeople->IsHome(uiWho)) ? 1 : 0;
	}
	gcLogger.Info2("Small children were driven to school ", IntToString(sRides.iToSchool), " times and home from it ", IntToString(sRides.iFromSchool), ", to a shop ", IntToString(sRides.iToShop), " and home from it ", IntToString(sRides.iFromShop), ", out for fun ", IntToString(sRides.iOut), ", and somewhere else ",
		IntToString(sRides.iElse), "; ", IntToString(sRides.iOnScooter), " of those on a scooter; ", IntToString(iAlone), " left behind", NULL);
	AssertInt(0, sRides.iWrong);
	AssertTrue(sRides.iToSchool + sRides.iFromSchool + sRides.iToShop + sRides.iFromShop + sRides.iOut > 3);		//From 6 to 21 in eight towns.
	AssertTrue(sRides.iToShop + sRides.iFromShop + sRides.iOut > 0);
	AssertTrue(sRides.iOnScooter > 0);
	AssertInt(0, iAlone);
	abCounted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parent and a small child of theirs are where there's something to eat, and begin a meal.  False if there's nowhere, or they can't.
//
//////////////////////////////////////////////////////////////////////////
static bool BeginMeal(CCityBehaviour* pcPeople, uint16 uiChild, uint16 uiTask, uint32* puiOffer)
{
	SOffer*	psOffer;
	SWant	sWant;
	uint32	uiFound;
	uint16	uiWho;
	uint8	uiService;

	uiService = (uint8)((uiTask == PTA_EatAtStall) ? SV_Stall : SV_Eating);
	for (uiWho = pcPeople->GetHouseholdOf(uiChild)->uiFirst; (uiWho != BEHAVIOUR_NONE) && (pcPeople->GetCreature(uiWho)->uiAge < CAG_Grown); uiWho = pcPeople->GetHouseholds()->GetNext(uiWho))
	{
	}
	if ((uiWho == BEHAVIOUR_NONE) || !pcPeople->IsHome(uiWho) || !pcPeople->IsHome(uiChild) || pcPeople->GetWalkers()->IsWalking(uiWho) || pcPeople->GetWalkers()->IsWalking(uiChild))
	{
		return false;
	}
	for (uiFound = *puiOffer; uiFound < pcPeople->GetOffers()->NumOffers(); uiFound++)		//Those that these two can't take, others may.
	{
		psOffer = pcPeople->GetOffers()->Get(uiFound);
		if ((psOffer->uiTask != uiTask) || !pcPeople->IsOpen(psOffer->uiArea, uiService) || !pcPeople->MayTake(uiWho, uiFound))
		{
			continue;
		}
		pcPeople->GetHouseholdOf(uiWho)->iMoney += TEST_CHILDREN_MONEY;
		pcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] = TEST_CHILDREN_HUNGRY;
		sWant.Init(uiTask, 200, uiFound, BL_Need, CN_Hunger, BEHAVIOUR_NONE);
		if (!pcPeople->GetSteps()->BreakIn(pcPeople, uiWho, &sWant) || !pcPeople->GetSteps()->BreakIn(pcPeople, uiChild, &sWant))
		{
			return false;
		}
		pcPeople->SetPlace(uiWho, psOffer->sPlace);
		pcPeople->SetPlace(uiChild, psOffer->sPlace);
		pcPeople->GetSteps()->Begin(pcPeople, uiWho, &sWant);
		pcPeople->GetInvite(uiChild)->uiBy = uiWho;
		pcPeople->GetInvite(uiChild)->uiTask = PTA_SitAlong;
		pcPeople->GetInvite(uiChild)->bBegun = true;
		sWant.Init(PTA_SitAlong, 200, ITEM_NONE, BL_Tie, CN_Company, uiWho);
		pcPeople->GetSteps()->Begin(pcPeople, uiChild, &sWant);
		*puiOffer = uiFound + 1;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Children who come along to a restaurant or a stall eat there too.
//
//////////////////////////////////////////////////////////////////////////
static void TestMealsOut(CCitySimulation* pcSimulation, uint16 uiTask)
{
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint8>	auiHunger;	//By who they are.
	uint32					uiOffer;
	uint16					uiWho;
	int32					iBegun;
	int32					iAte;
	int32					iTick;

	pcPeople = pcSimulation->GetBehaviour();
	InitFilled(&auiHunger, pcPeople->NumWhos(), (uint8)255);
	CountMeals(pcPeople, &auiHunger);		//As they sit down at once.
	uiOffer = 0;
	iBegun = 0;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iBegun < TEST_CHILDREN_MEALS); uiWho++)
	{
		if ((pcPeople->GetCreature(uiWho)->uiAge == CAG_Child) && (pcPeople->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && (pcPeople->GetCreature(uiWho)->uiLife == CLF_Well))
		{
			iBegun += BeginMeal(pcPeople, uiWho, uiTask, &uiOffer) ? 1 : 0;
		}
	}
	iAte = 0;
	for (iTick = 0; iTick < TEST_CHILDREN_LONG * TICKS_IN_MINUTE; iTick++)
	{
		pcSimulation->Tick();
		iAte += CountMeals(pcPeople, &auiHunger);
	}
	gcLogger.Info2("Of ", IntToString(iBegun), " small children who came along to ", (uiTask == PTA_EatAtStall) ? "a stall, " : "a restaurant, ", IntToString(iAte), " ate there", NULL);
	AssertTrue(iBegun > 0);
	AssertTrue(iAte * 3 >= iBegun * 2);
	auiHunger.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityChildren(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, TEST_CHILDREN_FROM, (size)TEST_CHILDREN_PEOPLE);
	TestFamiliesHaveScooters(pSimulation->GetBehaviour());
	gcLogger.Info2("Given a scooter: ", IntToString(GiveScooters(pSimulation->GetBehaviour())), " families", NULL);
	TestDayOfRides(&pSimulation);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, TEST_CHILDREN_SUPPER, (size)TEST_CHILDREN_PEOPLE);
	TestMealsOut(&pSimulation, PTA_EatOut);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, TEST_CHILDREN_SUPPER, (size)TEST_CHILDREN_PEOPLE);
	TestMealsOut(&pSimulation, PTA_EatAtStall);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}


