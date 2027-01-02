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
#include "SiberCityLib/BelongingsCard.h"
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CitySides.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "SiberCityLib/PersonReport.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_TWO_PEOPLE		4000
#define TEST_TWO_FAR		1000000		//Ticks: whatever they'd drive, it's sooner than that.
#define TEST_TWO_MONEY		20000
#define TEST_TWO_HOME		70			//Game cells from home that they'd keep one (CityCars.cpp).
#define TEST_TWO_PARKS		20			//Game cells from where they go.


//////////////////////////////////////////////////////////////////////////
//
// Some households with a car have a scooter besides, though most don't, and nobody begins with two of a kind.
//
//////////////////////////////////////////////////////////////////////////
static void TestFounded(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	uint16			ui;
	int32			iCars;
	int32			iBoth;
	int32			iWrong;

	pcVehicles = pcPeople->GetVehicles();
	iCars = 0;
	iBoth = 0;
	iWrong = 0;
	for (ui = 0; ui < pcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		iCars += (pcVehicles->GetCarOf(ui) != BEHAVIOUR_NONE) ? 1 : 0;
		iBoth += (pcVehicles->NumOf(ui) == HOUSEHOLD_VEHICLES) ? 1 : 0;
		iWrong += (pcVehicles->HasMoreOf(ui, false) || pcVehicles->HasMoreOf(ui, true)) ? 1 : 0;
		iWrong += (pcVehicles->NumOwnedBy(VO_Household, ui) != pcVehicles->NumOf(ui)) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(iCars), " households have a car, and ", IntToString(iBoth), " of them a scooter as well", NULL);
	AssertInt(0, iWrong);
	AssertTrue(iBoth > 0);
	AssertTrue(iBoth * 3 < iCars);
}


//////////////////////////////////////////////////////////////////////////
//
// The first of a kind that's a household's, isn't a taxi, and can be driven from where it stands.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindTestVehicle(CCityBehaviour* pcPeople, bool bScooter)
{
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	uint16			ui;

	pcVehicles = pcPeople->GetVehicles();
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		if ((psVehicle->uiOwnerKind == VO_Household) && ((psVehicle->uiKind == VK_Scooter) == bScooter) && !pcVehicles->IsTaxi(psVehicle) && pcPeople->GetDrives()->GetWays()->IsReached(psVehicle->uiPlace))
		{
			return ui;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// One of a household who's well and that old, but for uiNot, who isn't at work and whose work has nothing for them to drive.  BEHAVIOUR_NONE if there's
// none.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindTestRider(CCityBehaviour* pcPeople, uint16 uiHousehold, uint8 uiAge, uint16 uiNot)
{
	uint16	uiWho;

	for (uiWho = pcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = pcPeople->GetHouseholds()->GetNext(uiWho))
	{
		if ((uiWho != uiNot) && (Lesser(pcPeople->GetCreature(uiWho)->uiAge, CAG_Grown) == uiAge) && (pcPeople->GetCreature(uiWho)->uiUnwell == 0) && (pcPeople->GetRounds()->GetVehicle(uiWho) == BEHAVIOUR_NONE) && !IsWorkTask(pcPeople->GetTaskOf(uiWho)) && (pcPeople->GetTended(uiWho) == BEHAVIOUR_NONE))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A household with two grown-ups and a teenager who can all go out, and has nothing to go in, but somewhere to keep a scooter.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindTestFamily(CCityBehaviour* pcPeople)
{
	uint16	ui;
	uint16	uiWho;

	for (ui = 0; ui < pcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		uiWho = ((pcPeople->GetVehicles()->NumOf(ui) == 0) && (pcPeople->GetHouseholds()->Get(ui)->uiPeople != 0) && (pcPeople->GetVehicles()->FindPlaceOfKind(VK_Scooter, GetPlaceCell(pcPeople->GetCreature(pcPeople->GetHouseholds()->Get(ui)->uiFirst)->sHome), TEST_TWO_HOME) != BEHAVIOUR_NONE)) ? FindTestRider(pcPeople, ui, CAG_Grown, BEHAVIOUR_NONE) : (uint16)BEHAVIOUR_NONE;
		if ((uiWho != BEHAVIOUR_NONE) && (FindTestRider(pcPeople, ui, CAG_Grown, uiWho) != BEHAVIOUR_NONE) && (FindTestRider(pcPeople, ui, CAG_Teen, BEHAVIOUR_NONE) != BEHAVIOUR_NONE))
		{
			return ui;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere across the city that both of them can be driven to, each to a place of its own kind.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 FindTestFar(CCityBehaviour* pcPeople, uint16 uiCar, uint16 uiScooter, SInt32Vec2 sFrom)
{
	COwnedVehicles*	pcVehicles;
	CDriveWays*		pcWays;
	SInt32Vec2		sBest;
	uint16			ui;
	uint16			uiPlace;
	int32			iFar;
	int32			iBest;

	pcVehicles = pcPeople->GetVehicles();
	pcWays = pcPeople->GetDrives()->GetWays();
	sBest = sFrom;
	iBest = 0;
	for (ui = 0; ui < pcVehicles->NumOffRoads(); ui++)
	{
		if (!pcWays->IsReached(ui) || !pcVehicles->IsFree(ui) || (pcVehicles->GetPlace(ui)->uiKeptFor != PARKING_FOR_ANY) || (pcWays->GetRoutes()->GetTicks(pcVehicles->Get(uiCar)->uiPlace, ui) == INT32_MAX))
		{
			continue;
		}
		iFar = GetCellsApart(pcWays->GetFeet()->Get(ui)->sCell, sFrom);
		uiPlace = (iFar > iBest) ? pcVehicles->FindPlaceFor(uiScooter, pcWays->GetFeet()->Get(ui)->sCell, TEST_TWO_PARKS, false) : (uint16)BEHAVIOUR_NONE;
		if ((uiPlace != BEHAVIOUR_NONE) && (pcVehicles->GetPlace(uiPlace)->uiKeptFor == VK_Scooter) && (pcWays->GetRoutes()->GetTicks(pcVehicles->Get(uiScooter)->uiPlace, uiPlace) != INT32_MAX))
		{
			iBest = iFar;
			sBest = pcWays->GetFeet()->Get(ui)->sCell;
		}
	}
	return sBest;
}


//////////////////////////////////////////////////////////////////////////
//
// One of them takes the car.  Another who's going somewhere else takes the scooter and doesn't wait for it, and a teenager only ever goes by scooter.
// Whoever's buying one or selling the other goes without.
//
//////////////////////////////////////////////////////////////////////////
static void TestBothTaken(CCityBehaviour* pcPeople, uint16 uiFamily, uint16 uiCar, uint16 uiScooter)
{
	CCityDrives*	pcDrives;
	COwnedVehicles*	pcVehicles;
	SDriveChosen	sChosen;
	SInt32Vec2		sByCar;
	SInt32Vec2		sByScooter;
	SInt32Vec2		sTo;
	uint16			uiFirst;
	uint16			uiSecond;
	uint16			uiTeen;
	uint16			uiTask;

	pcDrives = pcPeople->GetDrives();
	pcVehicles = pcPeople->GetVehicles();
	sByCar = pcDrives->GetWays()->GetFeet()->Get(pcVehicles->Get(uiCar)->uiPlace)->sCell;
	sByScooter = pcDrives->GetWays()->GetFeet()->Get(pcVehicles->Get(uiScooter)->uiPlace)->sCell;
	sTo = FindTestFar(pcPeople, uiCar, uiScooter, sByCar);
	uiFirst = FindTestRider(pcPeople, uiFamily, CAG_Grown, BEHAVIOUR_NONE);
	uiSecond = FindTestRider(pcPeople, uiFamily, CAG_Grown, uiFirst);
	uiTeen = FindTestRider(pcPeople, uiFamily, CAG_Teen, BEHAVIOUR_NONE);

	AssertTrue(pcDrives->Choose(uiFirst, sByCar, sTo, TEST_TWO_FAR, &sChosen));
	AssertInt(uiCar, sChosen.uiVehicle);
	AssertInt(uiFirst, pcDrives->GetDriver(uiCar));
	pcPeople->GetWalkers()->Get(uiFirst)->sGoal = MakeCellPlace(sTo, 0);
	pcPeople->GetWalkers()->Get(uiSecond)->sGoal = MakeCellPlace(sByCar, 0);
	AssertTrue(pcDrives->Reckon(uiSecond, sByScooter, sTo, TEST_TWO_FAR) < TEST_TWO_FAR);
	AssertTrue(pcDrives->Choose(uiSecond, sByScooter, sTo, TEST_TWO_FAR, &sChosen));
	AssertInt(uiScooter, sChosen.uiVehicle);
	AssertInt(uiSecond, pcDrives->GetDriver(uiScooter));
	AssertSize(2, pcDrives->NumTaken());
	pcDrives->Leave(uiScooter, uiSecond);
	pcDrives->Leave(uiCar, uiFirst);

	AssertTrue(pcDrives->Choose(uiTeen, sByScooter, sTo, TEST_TWO_FAR, &sChosen));
	AssertInt(uiScooter, sChosen.uiVehicle);
	pcDrives->Leave(uiScooter, uiTeen);

	uiTask = pcPeople->GetSteps()->Get(uiFirst)->sWant.uiTask;
	pcPeople->GetSteps()->Get(uiFirst)->sWant.uiTask = PTA_BuyCar;
	AssertFalse(pcDrives->Choose(uiFirst, sByCar, sTo, TEST_TWO_FAR, &sChosen));
	AssertInt(TEST_TWO_FAR, pcDrives->Reckon(uiFirst, sByCar, sTo, TEST_TWO_FAR));
	pcPeople->GetSteps()->Get(uiFirst)->sWant.uiTask = PTA_SellCar;
	AssertFalse(pcDrives->Choose(uiFirst, sByCar, sTo, TEST_TWO_FAR, &sChosen));		//That's nowhere to sell it.
	pcPeople->GetSteps()->Get(uiFirst)->sWant.uiTask = uiTask;
	AssertSize(0, pcDrives->NumTaken());
}


//////////////////////////////////////////////////////////////////////////
//
// They pay for both.  They'd sell another of the same kind first, then the car, and the scooter last.  Those with a car would only buy a scooter
// and the other way round, and those with both buy nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestBothDealtWith(CCityBehaviour* pcPeople, uint16 uiFamily, uint16 uiCar, uint16 uiScooter)
{
	COwnedVehicles*	pcVehicles;
	SHousehold*		psHousehold;
	SHousehold		sBefore;
	uint16			uiOther;
	uint16			uiFound;
	uint16			uiCost;
	size			ui;
	int32			iFound;

	pcVehicles = pcPeople->GetVehicles();
	psHousehold = pcPeople->GetHouseholds()->Get(uiFamily);
	sBefore = *psHousehold;
	psHousehold->uiDebt = 0;
	psHousehold->uiWeeksOwed = 0;
	psHousehold->iMoney = TEST_TWO_MONEY;
	uiCost = pcPeople->GetCarCost(uiFamily);
	AssertInt(uiCar, pcPeople->GetCars()->GetToSell(uiFamily));
	AssertFalse(pcPeople->IsTimeToBuyCar(uiFamily));
	AssertFalse(pcPeople->IsCarToSell(uiFamily));
	psHousehold->uiWeeksOwed = 1;
	AssertTrue(pcPeople->IsCarToSell(uiFamily));
	psHousehold->uiWeeksOwed = 0;

	for (uiOther = 0; (uiOther < pcVehicles->NumVehicles()) && ((pcVehicles->Get(uiOther)->uiKind != VK_Scooter) || (pcVehicles->Get(uiOther)->uiOwnerKind != VO_Household) || (uiOther == uiScooter)); uiOther++)
	{
	}
	AssertTrue(uiOther < pcVehicles->NumVehicles());
	uiFound = pcVehicles->Get(uiOther)->uiOwner;
	pcVehicles->SetOwner(uiOther, VO_Household, uiFamily);
	AssertInt(2, pcVehicles->NumOf(uiFamily));
	AssertTrue(pcVehicles->HasMoreOf(uiFamily, true));
	AssertFalse(pcVehicles->HasMoreOf(uiFamily, false));
	AssertInt(VK_Scooter, pcVehicles->Get(pcPeople->GetCars()->GetToSell(uiFamily))->uiKind);
	pcVehicles->SetOwner(uiOther, VO_Household, uiFound);

	iFound = 0;
	pcVehicles->SetOwner(uiCar, VO_City, BEHAVIOUR_NONE);
	AssertInt(uiScooter, pcVehicles->GetOf(uiFamily));
	AssertInt(uiScooter, pcPeople->GetCars()->GetToSell(uiFamily));
	AssertTrue(pcPeople->GetCarCost(uiFamily) * 3 < uiCost);
	for (ui = 0; ui < pcVehicles->GetSales()->NumSales(); ui++)
	{
		uiFound = pcPeople->GetCars()->FindAt(pcVehicles->GetSales()->Get(ui)->uiDealer, uiFamily, TEST_TWO_MONEY);
		iFound += (uiFound != BEHAVIOUR_NONE) ? 1 : 0;
		AssertTrue((uiFound == BEHAVIOUR_NONE) || (pcVehicles->Get(uiFound)->uiKind != VK_Scooter));
	}
	pcVehicles->SetOwner(uiCar, VO_Household, uiFamily);
	pcVehicles->SetOwner(uiScooter, VO_City, BEHAVIOUR_NONE);
	AssertInt(uiCar, pcVehicles->GetOf(uiFamily));
	for (ui = 0; ui < pcVehicles->GetSales()->NumSales(); ui++)
	{
		uiFound = pcPeople->GetCars()->FindAt(pcVehicles->GetSales()->Get(ui)->uiDealer, uiFamily, TEST_TWO_MONEY);
		iFound += (uiFound != BEHAVIOUR_NONE) ? 1 : 0;
		AssertTrue((uiFound == BEHAVIOUR_NONE) || (pcVehicles->Get(uiFound)->uiKind == VK_Scooter));
	}
	AssertTrue(iFound > 0);
	pcVehicles->SetOwner(uiScooter, VO_Household, uiFamily);
	*psHousehold = sBefore;
}


//////////////////////////////////////////////////////////////////////////
//
// Lending one leaves them the other, and both are on their card and in the report.
//
//////////////////////////////////////////////////////////////////////////
static void TestBothShown(CCityBehaviour* pcPeople, uint16 uiFamily, uint16 uiCar, uint16 uiScooter)
{
	COwnedVehicles*	pcVehicles;
	CBelongingsCard	cCard;
	CCardText		cText;
	uint16			uiWho;
	uint16			uiOther;

	pcVehicles = pcPeople->GetVehicles();
	uiWho = pcPeople->GetHouseholds()->Get(uiFamily)->uiFirst;
	cCard.Init();
	cCard.Make(pcPeople, uiWho);
	AssertSize(2, cCard.auiVehicles.NumElements());
	AssertInt(uiCar, *cCard.auiVehicles.Get(0));
	AssertInt(uiScooter, *cCard.auiVehicles.Get(1));
	cCard.Kill();
	cText.Init();
	AppendPersonReport(&cText, pcPeople, uiWho);
	AssertTrue(cText.szText.Contains("cooter"));
	cText.Kill();

	for (uiOther = 0; (uiOther < pcPeople->GetHouseholds()->NumHouseholds()) && ((uiOther == uiFamily) || (pcVehicles->NumOf(uiOther) != 0) || (pcPeople->GetHouseholds()->Get(uiOther)->uiPeople == 0)); uiOther++)
	{
	}
	AssertTrue(uiOther < pcPeople->GetHouseholds()->NumHouseholds());
	if (uiOther == pcPeople->GetHouseholds()->NumHouseholds())
	{
		return;
	}
	pcVehicles->Lend(uiCar, uiOther, 3);
	AssertInt(uiScooter, pcVehicles->GetOf(uiFamily));
	AssertInt(uiCar, pcVehicles->GetOf(uiOther));
	AssertInt(uiScooter, pcPeople->GetCars()->GetToSell(uiFamily));
	AssertInt(BEHAVIOUR_NONE, pcPeople->GetCars()->GetToSell(uiOther));
	pcVehicles->Lend(uiCar, BEHAVIOUR_NONE, 0);
	AssertInt(uiCar, pcVehicles->GetOf(uiFamily));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestTwoVehicles(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	uint16					uiFamily;
	uint16					uiCar;
	uint16					uiScooter;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 3, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 4 * 60, (size)TEST_TWO_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	StopDriving(&pSimulation);
	pcPeople->GetDrives()->SetAllowed(true);
	TestFounded(pcPeople);
	uiFamily = FindTestFamily(pcPeople);
	uiCar = FindTestVehicle(pcPeople, false);
	uiScooter = FindTestVehicle(pcPeople, true);
	AssertTrue((uiFamily != BEHAVIOUR_NONE) && (uiCar != BEHAVIOUR_NONE) && (uiScooter != BEHAVIOUR_NONE));
	pcPeople->GetVehicles()->SetOwner(uiCar, VO_Household, uiFamily);
	pcPeople->GetVehicles()->SetOwner(uiScooter, VO_Household, uiFamily);
	AssertInt(2, pcPeople->GetVehicles()->NumOf(uiFamily));
	TestBothTaken(pcPeople, uiFamily, uiCar, uiScooter);
	TestBothDealtWith(pcPeople, uiFamily, uiCar, uiScooter);
	TestBothShown(pcPeople, uiFamily, uiCar, uiScooter);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

