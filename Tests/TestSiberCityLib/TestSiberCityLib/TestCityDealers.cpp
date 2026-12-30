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
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "SiberCityLib/ShopTables.h"
#include "SiberCityLib/WorkTables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_DEALERS_PEOPLE		1600
#define TEST_DEALERS_POOR		24			//Households with a car that are left with no money,
#define TEST_DEALERS_RICH		30			//and those without that are given enough for one.
#define TEST_DEALERS_GIVEN		6000
#define TEST_DEALERS_FAR		200			//Minutes from a dealer that those live at most.  Nobody goes to one that's much further.
#define TEST_DEALERS_DAYS		5			//Most go on a day off.
#define TEST_PARK_HOME			70			//Game cells from home that there has to be room for what they buy (CityCars.cpp).


//////////////////////////////////////////////////////////////////////////
//
// Every dealer has a building with a showroom and a car park beside it, with somebody's desk and with places in it that nobody else parks in.
//
//////////////////////////////////////////////////////////////////////////
static void TestDealersLots(CCityMaker* pcMaker, int32 iLeast)
{
	SLayoutLot*	psLot;
	SCityRoom*	psRoom;
	size		ui;
	int32		iBuildings;
	int32		iParks;
	int32		iShowrooms;
	int32		iPlaces;
	int32		iWrong;

	iBuildings = 0;
	iParks = 0;
	iWrong = 0;
	for (ui = 0; ui < pcMaker->mcLayout.GetLots()->NumElements(); ui++)
	{
		psLot = pcMaker->mcLayout.GetLots()->Get(ui);
		if (psLot->eDealer != DL_None)
		{
			iBuildings += (psLot->eUse == LU_Shops) ? 1 : 0;
			iParks += (psLot->eUse == LU_CarPark) ? 1 : 0;
			iWrong += ((psLot->eUse == LU_CarPark) || (psLot->eKind == BK_Showroom)) ? 0 : 1;
		}
		else
		{
			iWrong += ((psLot->eUse == LU_Shops) && (psLot->eKind == BK_Showroom)) ? 1 : 0;
		}
	}
	iShowrooms = 0;
	for (ui = 0; ui < pcMaker->mcRooms.NumRooms(); ui++)
	{
		psRoom = pcMaker->mcRooms.GetRoom(ui);
		iShowrooms += (psRoom->uiKind == RK_Showroom) ? 1 : 0;
	}
	iPlaces = 0;
	for (ui = 0; ui < pcMaker->mcGrid.GetParking()->NumElements(); ui++)
	{
		iPlaces += IsKeptForSale(pcMaker->mcGrid.GetParking()->Get(ui)->uiKeptFor) ? 1 : 0;
	}
	AssertTrue(iBuildings >= iLeast);
	AssertInt(iBuildings, iParks);
	AssertInt(iBuildings, iShowrooms);
	AssertTrue(iPlaces >= iBuildings * 8);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that's a dealer's is in one of their places, and nothing else that's in one is but what's being sold or has just been bought.  Returns how
// many there are.
//
//////////////////////////////////////////////////////////////////////////
static int32 LookAtSales(CCityBehaviour* pcPeople, int32* piWrong)
{
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	size			ui;
	int32			iForSale;

	pcVehicles = pcPeople->GetVehicles();
	iForSale = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		if (psVehicle->uiOwnerKind == VO_Dealer)
		{
			iForSale++;
			(*piWrong) += (pcVehicles->GetDealerAt(psVehicle->uiPlace) == psVehicle->uiOwner) ? 0 : 1;
			(*piWrong) += ((psVehicle->uiKind == VK_Car) || (psVehicle->uiKind == VK_Saloon) || (psVehicle->uiKind == VK_Scooter)) ? 0 : 1;
			(*piWrong) += (pcVehicles->IsTaxi(psVehicle) || pcVehicles->IsDriven(ui) || (pcVehicles->GetParked(psVehicle->uiPlace) != ui)) ? 1 : 0;
		}
		else
		{
			(*piWrong) += (IsKeptForSale(pcVehicles->GetPlace(psVehicle->uiPlace)->uiKeptFor) && (psVehicle->uiOwnerKind != VO_Household)) ? 1 : 0;
		}
	}
	return iForSale;
}


//////////////////////////////////////////////////////////////////////////
//
// To begin with about half of each dealer's places have something in them, and somebody works there.
//
//////////////////////////////////////////////////////////////////////////
static void TestStock(CCityBehaviour* pcPeople)
{
	COwnedVehicles*		pcVehicles;
	const SWorkKind*	psKind;
	uint16				uiPost;
	uint16				uiDealer;
	size				ui;
	int32				iForSale;
	int32				iWrong;
	bool				bStaffed;

	pcVehicles = pcPeople->GetVehicles();
	iWrong = 0;
	iForSale = LookAtSales(pcPeople, &iWrong);
	AssertInt(0, iWrong);
	AssertTrue(pcVehicles->NumSales() > 8);
	gcLogger.Info2(IntToString(iForSale), " for sale in ", IntToString((int32)pcVehicles->NumSales()), " dealers' places", NULL);
	AssertTrue((iForSale * 6 > (int32)pcVehicles->NumSales()) && (iForSale * 4 < (int32)pcVehicles->NumSales() * 3));
	for (ui = 0; ui < pcVehicles->NumSales(); ui++)
	{
		uiDealer = pcVehicles->GetSale(ui)->uiDealer;
		iWrong += IsKeptForSale(pcVehicles->GetPlace(pcVehicles->GetSale(ui)->uiPlace)->uiKeptFor) ? 0 : 1;
		if ((ui > 0) && (uiDealer == pcVehicles->GetSale(ui - 1)->uiDealer))
		{
			continue;
		}
		bStaffed = false;
		for (uiPost = 0; uiPost < pcPeople->NumPosts(); uiPost++)
		{
			psKind = pcPeople->GetWorkOf(uiPost);
			bStaffed = bStaffed || ((psKind != NULL) && (psKind->uiOpens == SV_Cars) && (pcPeople->GetPost(uiPost)->uiWorkplace == uiDealer) && (pcPeople->GetPost(uiPost)->uiWho != BEHAVIOUR_NONE));
		}
		iWrong += bStaffed ? 0 : 1;
		iWrong += (pcVehicles->GetAsked(VK_Saloon, pcVehicles->GetSale(ui)->uiPlace) > pcVehicles->GetAsked(VK_Car, pcVehicles->GetSale(ui)->uiPlace)) ? 0 : 1;
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever can't pay for a car can have a scooter that's for sale, and it costs them less to keep.  Whoever can't pay for that has nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestScooterForSale(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	SOwnedVehicle	sBefore;
	SInt32Vec2		sHome;
	uint16			ui;
	uint16			uiHousehold;
	int32			iScooter;
	int32			iCar;

	pcVehicles = pcPeople->GetVehicles();
	for (ui = 0; (ui < pcVehicles->NumVehicles()) && (pcVehicles->Get(ui)->uiOwnerKind != VO_Dealer); ui++)
	{
	}
	AssertTrue(ui < pcVehicles->NumVehicles());
	psVehicle = pcVehicles->Get(ui);
	sBefore = *psVehicle;
	psVehicle->uiKind = VK_Scooter;
	iScooter = pcVehicles->GetAsked(VK_Scooter, psVehicle->uiPlace);
	iCar = pcVehicles->GetAsked(VK_Car, psVehicle->uiPlace);
	AssertTrue(iScooter * 3 < iCar);

	sHome.Init(0, 0);
	for (uiHousehold = 0; uiHousehold < pcPeople->GetHouseholds()->NumHouseholds(); uiHousehold++)
	{
		if ((pcPeople->GetHouseholds()->Get(uiHousehold)->uiPeople == 0) || (pcVehicles->GetOf(uiHousehold) != BEHAVIOUR_NONE) || (pcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling == BEHAVIOUR_NONE))
		{
			continue;
		}
		sHome = GetPlaceCell(pcPeople->GetCreature(pcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst)->sHome);
		if (pcVehicles->FindPlaceOfKind(VK_Scooter, sHome, TEST_PARK_HOME) != BEHAVIOUR_NONE)
		{
			break;		//They've somewhere to keep it.
		}
	}
	AssertTrue(uiHousehold < pcPeople->GetHouseholds()->NumHouseholds());
	AssertInt(BEHAVIOUR_NONE, pcPeople->FindCarAt(sBefore.uiOwner, uiHousehold, 0));
	AssertInt(VK_Scooter, pcVehicles->Get(pcPeople->FindCarAt(sBefore.uiOwner, uiHousehold, iScooter))->uiKind);

	AssertInt(0, pcPeople->GetCarCost(uiHousehold));
	pcVehicles->SetOwner(ui, VO_Household, uiHousehold);
	iScooter = pcPeople->GetCarCost(uiHousehold);
	pcVehicles->Get(ui)->uiKind = VK_Car;
	pcVehicles->Get(ui)->uiColour = (uint8)((sBefore.uiColour == TAXI_COLOUR) ? TAXI_COLOUR + 1 : sBefore.uiColour);		//A taxi costs them nothing.
	iCar = pcPeople->GetCarCost(uiHousehold);
	AssertTrue((iScooter > 0) && (iScooter * 3 < iCar));
	pcVehicles->Get(ui)->uiKind = sBefore.uiKind;
	pcVehicles->Get(ui)->uiColour = sBefore.uiColour;
	pcVehicles->SetOwner(ui, VO_Dealer, sBefore.uiOwner);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they live near enough to anybody who sells cars.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDealerInReach(CCityBehaviour* pcPeople, uint16 uiWho)
{
	CCityHomes*	pcHomes;
	uint32		uiSpot;
	uint16		ui;

	pcHomes = pcPeople->GetParts()->pcHomes;
	for (ui = (uint16)pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
	{
		uiSpot = pcHomes->FindTaskSpot(ui, PTA_BuyCar);
		if ((uiSpot != HOME_SPOTS_NONE) && (pcPeople->GetDistance(uiWho, pcPeople->GetCreature(uiWho)->sHome, pcHomes->GetSpot(uiSpot)->sPlace) < TEST_DEALERS_FAR))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Those with no money left take their cars there and go home with some, and those who have it and far to go to work go home in one.  There are as many
// as there were.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarsSold(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CHouseholds*			pcHouseholds;
	COwnedVehicles*			pcVehicles;
	SHousehold*				psHousehold;
	CArrayTemplate<uint16>	auiPoor;
	CArrayTemplate<uint16>	auiRich;
	uint16					ui;
	size					uiVehicles;
	size					uiAt;
	int32					iSold;
	int32					iBought;
	int32					iHome;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 7 * 60, (size)TEST_DEALERS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcHouseholds = pcPeople->GetHouseholds();
	pcVehicles = pcPeople->GetVehicles();
	TestStock(pcPeople);
	TestScooterForSale(pcPeople);

	auiPoor.Init();
	auiRich.Init();
	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		psHousehold = pcHouseholds->Get(ui);
		if ((psHousehold->uiPeople == 0) || (psHousehold->uiDwelling == BEHAVIOUR_NONE))
		{
			continue;
		}
		if ((pcPeople->GetCarCost(ui) != 0) && IsDealerInReach(pcPeople, psHousehold->uiFirst))
		{
			if (auiPoor.NumElements() < TEST_DEALERS_POOR)
			{
				psHousehold->uiWeeksOwed = 1;
				auiPoor.Add(&ui);
			}
		}
		else if ((pcVehicles->GetOf(ui) == BEHAVIOUR_NONE) && pcPeople->IsFarToWork(ui) && IsDealerInReach(pcPeople, psHousehold->uiFirst) && (auiRich.NumElements() < TEST_DEALERS_RICH))
		{
			psHousehold->iMoney += TEST_DEALERS_GIVEN;
			psHousehold->uiDebt = 0;
			psHousehold->uiWeeksOwed = 0;
			AssertTrue(pcPeople->IsTimeToBuyCar(ui));
			AssertFalse(pcPeople->IsCarToSell(ui));
			auiRich.Add(&ui);
		}
	}
	uiVehicles = pcVehicles->NumVehicles();
	TickMinutes(&pSimulation, TEST_DEALERS_DAYS * MINUTES_IN_DAY);

	iSold = 0;
	for (uiAt = 0; uiAt < auiPoor.NumElements(); uiAt++)
	{
		iSold += (pcVehicles->GetOf(*auiPoor.Get(uiAt)) == BEHAVIOUR_NONE) ? 1 : 0;
	}
	iBought = 0;
	iHome = 0;
	for (uiAt = 0; uiAt < auiRich.NumElements(); uiAt++)
	{
		ui = pcVehicles->GetOf(*auiRich.Get(uiAt));
		iBought += (ui != BEHAVIOUR_NONE) ? 1 : 0;
		iHome += ((ui != BEHAVIOUR_NONE) && !IsKeptForSale(pcVehicles->GetPlace(pcVehicles->Get(ui)->uiPlace)->uiKeptFor)) ? 1 : 0;
	}
	iWrong = 0;
	LookAtSales(pcPeople, &iWrong);
	gcLogger.Info2("In ", IntToString(TEST_DEALERS_DAYS), " days ", IntToString(iSold), " of ", IntToString((int32)auiPoor.NumElements()), " households who couldn't keep their car sold it.  Of ", IntToString((int32)auiRich.NumElements()), " with the money for one ",
		IntToString(iBought), " bought one, and ", IntToString(iHome), " have it at home", NULL);
	AssertInt(0, iWrong);
	AssertInt((int)uiVehicles, (int)pcVehicles->NumVehicles());
	AssertTrue(iSold * 8 >= (int32)auiPoor.NumElements());		//One in three, over eight cities, and few in this one.  Some have paid what they owed by then, and keep theirs.
	AssertTrue(iBought > 1);									//One in seven, over ten cities, as they go on a day when they're due nowhere and aren't weary.
	AssertTrue(iHome * 2 > iBought);			//The rest have only just bought theirs.
	auiRich.Kill();
	auiPoor.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityDealers(void)
{
	CCityMaker	cMaker;
	uint32		uiSeed;

	BeginTests();
	ObjectsInit();

	for (uiSeed = 7; uiSeed <= 9; uiSeed++)
	{
		cMaker.Init();
		cMaker.Make(uiSeed, 192, 192);
		TestDealersLots(&cMaker, 1);
		cMaker.Kill();
	}

	cMaker.Init();
	cMaker.Make(9, 256, 256);
	TestDealersLots(&cMaker, 1);
	TestCarsSold(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}
