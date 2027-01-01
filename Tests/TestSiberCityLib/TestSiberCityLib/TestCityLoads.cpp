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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/Loads.h"
#include "SiberCityLib/Valuables.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define LOADS_SEED		3
#define LOADS_PEOPLE	4000
#define LOADS_FROM		(4 * 60)	//The minute of the day at which vans start to be watched,
#define LOADS_MINUTES	(12 * 60)	//for so long.


//What was seen of a day's loads.
struct STestLoads
{
	int32	iFull;			//Times a van or a truck was seen with as much in it as it holds, or one crate less.
	int32	iPart;			//And with some of it gone.
	int32	iSacks;			//The most that a rubbish truck had.
	int32	iOver;			//Loads that there's no room for.
	int32	iTooMuch;		//Times somebody carried more than their hands hold, that wasn't something big that was bought.
	int32	iTwoBags;
};


//////////////////////////////////////////////////////////////////////////
//
// Whatever people carry about fits in their hands, and whatever's sold in a car or a van.
//
//////////////////////////////////////////////////////////////////////////
static void TestLoadTable(void)
{
	uint8	uiThing;

	AssertTrue(GetBulk(PIT_Crate, 0) <= LOAD_HANDS);
	AssertTrue(GetBulk(PIT_Sack, 0) <= LOAD_HANDS);
	AssertTrue(GetBulk(PIT_Washing, 0) <= LOAD_HANDS);
	AssertInt(LOAD_HANDS, GetBulk(PIT_Bag, SHOPPING_MEALS) * 2);
	AssertTrue(LOAD_TROLLEY >= LOAD_HANDS);
	AssertTrue(GetRoomIn(VK_Scooter) >= LOAD_FOOD_BOX);
	AssertTrue(GetRoomIn(VK_Saloon) < GetRoomIn(VK_Car));
	AssertTrue(GetRoomIn(VK_Car) < GetRoomIn(VK_Van));
	AssertTrue(GetRoomIn(VK_Van) < GetRoomIn(VK_Truck));
	AssertTrue(GetRoomIn(VK_Bakkie) > GetRoomIn(VK_Car));
	AssertTrue(GetRoomIn(VK_Bakkie) < GetRoomIn(VK_Van));
	AssertTrue(IsForGoods(VK_Bakkie));
	AssertFalse(IsForGoods(VK_Saloon));
	AssertInt(0, GetRoomIn(VK_Bus));
	AssertInt(0, GetRoomIn(VK_TrainEnd));
	AssertInt(20, CountFitting(GetBulk(PIT_Crate, 0), GetRoomIn(VK_Van)));
	AssertInt(3, CountFitting(20, 79));
	AssertInt(0, CountFitting(20, 19));
	AssertInt(0, CountFitting(20, -5));
	for (uiThing = 0; uiThing < VA_Num; uiThing++)
	{
		AssertTrue(GetBulkOfThing(uiThing) > 0);
		AssertTrue((GetValuable(uiThing)->uiSold == 0) || (GetBulkOfThing(uiThing) <= GetRoomIn(VK_Car)));
	}
	AssertTrue(GetBulkOfThing(VA_BigTelevision) > LOAD_HANDS);
	AssertTrue(GetBulkOfThing(VA_BigTelevision) > GetRoomIn(VK_Saloon));
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody with a home, and with no car.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindWithoutCar(CCityBehaviour* pcPeople)
{
	uint16	uiWho;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->HasHome(uiWho) && (pcPeople->GetCreature(uiWho)->uiAge >= CAG_Teen) && (pcPeople->GetVehicles()->GetCarOf(pcPeople->GetPerson(uiWho)->uiHousehold) == BEHAVIOUR_NONE) && pcPeople->GetSent()->MayGetHome(uiWho, VA_FishTank) &&
			((pcPeople->GetBelongings()->Get(pcPeople->GetPerson(uiWho)->uiHousehold) & ((uint64)1 << VA_FishTank)) == 0))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who loads a van at the warehouse that has something waiting, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindDriverFor(CCityBehaviour* pcPeople, uint32 uiItem)
{
	uint16	uiArea;
	uint16	uiVehicle;
	uint16	uiPost;
	int32	iShift;

	uiArea = pcPeople->GetParts()->pcHomes->GetAreaAt(pcPeople->GetItems()->GetHolder(pcPeople->GetItems()->GetWhose(uiItem))->sPlace);
	for (uiVehicle = 0; uiVehicle < pcPeople->GetVehicles()->NumVehicles(); uiVehicle++)
	{
		for (iShift = 0; iShift < VEHICLE_SHIFTS; iShift++)
		{
			uiPost = pcPeople->GetVehicles()->Get(uiVehicle)->auiPosts[iShift];
			if ((pcPeople->GetVehicles()->Get(uiVehicle)->uiOwner == uiArea) && (uiPost != BEHAVIOUR_NONE) && (pcPeople->GetWork()->Get(uiPost)->uiWho != BEHAVIOUR_NONE))
			{
				return pcPeople->GetWork()->Get(uiPost)->uiWho;
			}
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What's too big to carry waits at a warehouse until a van brings it, and is then in the home of whoever bought it.  Nobody buys another of it
// meanwhile.  What nobody brings is there within a week all the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestBigThingsAreBrought(CCityBehaviour* pcPeople)
{
	uint32	uiItem;
	uint16	uiWho;
	uint16	uiHousehold;
	uint16	uiDriver;
	int32	iThings;

	uiWho = FindWithoutCar(pcPeople);
	AssertTrue(uiWho != BEHAVIOUR_NONE);
	uiHousehold = pcPeople->GetPerson(uiWho)->uiHousehold;
	iThings = pcPeople->CountHeld(pcPeople->GetHouseholds()->Get(uiHousehold)->uiThings, PIT_Valuable);
	AssertFalse(pcPeople->GetSent()->MayGetHome(uiWho, VA_Piano));
	AssertTrue(pcPeople->GetSent()->MayGetHome(uiWho, VA_Television));
	AssertInt(0, pcPeople->GetSent()->NumWaiting());

	uiItem = pcPeople->GetItems()->AddLying(PIT_Valuable, VA_FishTank, pcPeople->GetPlace(uiWho));
	AssertTrue(pcPeople->GetBelongings()->TakeHome(uiWho, uiItem));
	pcPeople->GetItems()->SetOwner(uiItem, uiWho);
	AssertInt(IW_Held, pcPeople->GetItems()->GetWhere(uiItem));
	AssertInt(1, pcPeople->GetSent()->NumWaiting());
	AssertTrue(pcPeople->GetSent()->IsSent(uiHousehold, VA_FishTank));
	AssertFalse(pcPeople->GetSent()->MayGetHome(uiWho, VA_FishTank));
	AssertInt(pcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling, pcPeople->GetSent()->GetDwellingFor(uiItem));

	uiDriver = FindDriverFor(pcPeople, uiItem);
	AssertTrue(uiDriver != BEHAVIOUR_NONE);
	AssertInt((int)ITEM_NONE, (int)pcPeople->GetSent()->FindInVan(uiDriver));
	AssertFalse(pcPeople->GetSent()->Bring(uiDriver));
	AssertTrue(pcPeople->GetItems()->PickUp(uiItem, uiDriver));
	AssertInt((int)uiItem, (int)pcPeople->GetSent()->FindInVan(uiDriver));
	AssertInt(0, pcPeople->GetSent()->NumWaiting());
	AssertTrue(pcPeople->GetSent()->Bring(uiDriver));
	AssertInt((int)ITEM_NONE, (int)pcPeople->GetSent()->FindInVan(uiDriver));
	AssertInt(iThings + 1, pcPeople->CountHeld(pcPeople->GetHouseholds()->Get(uiHousehold)->uiThings, PIT_Valuable));
	AssertInt(ITEM_NO_OWNER, pcPeople->GetItems()->GetOwner(uiItem));

	uiItem = pcPeople->GetItems()->AddLying(PIT_Valuable, VA_Safe, pcPeople->GetPlace(uiWho));
	AssertTrue(pcPeople->GetBelongings()->TakeHome(uiWho, uiItem));
	pcPeople->GetItems()->SetOwner(uiItem, uiWho);
	pcPeople->GetSent()->BringAll();
	AssertInt(0, pcPeople->GetSent()->NumWaiting());
	AssertInt(iThings + 2, pcPeople->CountHeld(pcPeople->GetHouseholds()->Get(uiHousehold)->uiThings, PIT_Valuable));

	//What was for somebody who's dead or has left is for no household, and whoever loads there throws it away.
	uiItem = pcPeople->GetItems()->AddLying(PIT_Valuable, VA_Safe, pcPeople->GetPlace(uiWho));
	AssertTrue(pcPeople->GetBelongings()->TakeHome(uiWho, uiItem));
	pcPeople->GetItems()->SetOwner(uiItem, ITEM_NO_OWNER);
	AssertFalse(pcPeople->GetSent()->IsSent(uiHousehold, VA_Safe));
	AssertInt(BEHAVIOUR_NONE, pcPeople->GetSent()->GetDwellingFor(uiItem));
	uiDriver = FindDriverFor(pcPeople, uiItem);
	AssertTrue(uiDriver != BEHAVIOUR_NONE);
	AssertInt((int)ITEM_NONE, (int)pcPeople->GetSent()->PutInVan(uiDriver, 0));
	AssertInt(0, pcPeople->GetSent()->NumWaiting());
}


//////////////////////////////////////////////////////////////////////////
//
// What everybody has in their arms, and vehicles in their backs.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtLoads(CCityBehaviour* pcPeople, STestLoads* psSeen)
{
	SOwnedVehicle*	psVehicle;
	uint32			uiItem;
	uint16			uiWho;
	size			ui;
	int32			iBulk;
	int32			iRoom;
	int32			iBags;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iBulk = 0;
		iBags = 0;
		for (uiItem = pcPeople->GetItems()->GetFirstCarried(uiWho); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetNext(uiItem))
		{
			iBulk += ((pcPeople->GetItems()->GetKind(uiItem) == PIT_Valuable) && (GetBulkOfThing(pcPeople->GetItems()->GetState(uiItem)) > LOAD_HANDS)) ? 0 : GetBulk(pcPeople->GetItems()->GetKind(uiItem), pcPeople->GetItems()->GetState(uiItem));
			iBags += (pcPeople->GetItems()->GetKind(uiItem) == PIT_Bag) ? 1 : 0;
		}
		psSeen->iTooMuch += (iBulk > LOAD_HANDS) ? 1 : 0;
		psSeen->iTwoBags += (iBags > 1) ? 1 : 0;
	}
	for (ui = 0; ui < pcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = pcPeople->GetVehicles()->Get(ui);
		iRoom = GetRoomIn(psVehicle->uiKind);
		if (psVehicle->uiKind == VK_RubbishTruck)
		{
			psSeen->iSacks = Greater(psSeen->iSacks, (int32)psVehicle->uiCargo);
			psSeen->iOver += (psVehicle->uiCargo > CountFitting(GetBulk(PIT_Sack, 0), iRoom)) ? 1 : 0;
			continue;
		}
		psSeen->iOver += (psVehicle->uiCargo > CountFitting(GetBulk(PIT_Crate, 0), iRoom)) ? 1 : 0;
		psSeen->iFull += ((psVehicle->uiCargo > 0) && (psVehicle->uiCargo >= CountFitting(GetBulk(PIT_Crate, 0), iRoom) - 1)) ? 1 : 0;
		psSeen->iPart += ((psVehicle->uiCargo > 0) && (psVehicle->uiCargo < CountFitting(GetBulk(PIT_Crate, 0), iRoom) - 1)) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Vans set out full and come back with less, rubbish trucks fill up, and nobody carries more than they can.
//
//////////////////////////////////////////////////////////////////////////
static void TestDayOfLoads(CCitySimulation* pcSimulation)
{
	STestLoads	sSeen;
	int32		iMinute;

	memset(&sSeen, 0, sizeof(STestLoads));
	for (iMinute = 0; iMinute < LOADS_MINUTES; iMinute++)
	{
		TickMinutes(pcSimulation, 1);
		LookAtLoads(pcSimulation->GetBehaviour(), &sSeen);
	}
	gcLogger.Info2("For ", IntToString(sSeen.iFull), " minutes a van was full, and for ", IntToString(sSeen.iPart), " part full.  A rubbish truck had ", IntToString(sSeen.iSacks), " sacks at most, and people carried two bags of shopping for ", IntToString(sSeen.iTwoBags), " minutes", NULL);
	AssertInt(0, sSeen.iOver);
	AssertInt(0, sSeen.iTooMuch);
	AssertTrue(sSeen.iFull > 100);
	AssertTrue(sSeen.iPart > 100);
	AssertTrue(sSeen.iSacks > 1);
	AssertTrue(sSeen.iTwoBags > 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLoads(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;

	BeginTests();
	ObjectsInit();

	TestLoadTable();
	cCity.Init();
	MakeCity(&cCity, LOADS_SEED, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, LOADS_FROM, LOADS_PEOPLE);

	TestBigThingsAreBrought(pSimulation->GetBehaviour());
	TestDayOfLoads(&pSimulation);

	pSimulation = NULL;
	cCity.Kill();
	ObjectsKill(false);
	TestStatistics();
}

