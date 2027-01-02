#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "ProceduralLib/BehaviourItems.h"
#include "ProceduralLib/PersonHouseholds.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/Valuables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define ORDER_TEST_PEOPLE	2000
#define ORDER_TEST_TRIES	40		//Of getting one to go.
#define ORDER_TEST_DAYS		4


//////////////////////////////////////////////////////////////////////////
//
// Somebody of a gang of that kind who isn't its leader, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindMember(CCityBehaviour* pcPeople, uint8 uiKind)
{
	uint16	uiWho;
	uint8	uiGang;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiGang = pcPeople->GetGangs()->GetOf(uiWho);
		if ((uiGang != GANG_NONE) && (pcPeople->GetGangs()->Get(uiGang)->uiKind == uiKind) && (pcPeople->GetGangs()->Get(uiGang)->uiLeader != uiWho) && (pcPeople->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// They get one to go that's a household's, or a firm's van.  NULL if none would.
//
//////////////////////////////////////////////////////////////////////////
static SStolenCar* StealOne(CCityBehaviour* pcPeople, uint16 uiWho, bool bVan)
{
	SCrime	sCrime;
	uint16	uiVehicle;
	int32	iTries;

	iTries = 0;
	for (uiVehicle = 0; (uiVehicle < pcPeople->GetVehicles()->NumVehicles()) && (iTries < ORDER_TEST_TRIES); uiVehicle++)
	{
		if (!pcPeople->GetStolenCars()->IsCarToSteal(uiVehicle) || (pcPeople->IsVanToSteal(uiVehicle) != bVan))
		{
			continue;
		}
		sCrime.Init(CRM_CarTheft);
		sCrime.uiWho = uiWho;
		sCrime.uiWhat = uiVehicle;
		sCrime.uiAgainst = pcPeople->GetWhoseCar(uiVehicle);
		iTries++;
		if (pcPeople->GetCrimes()->StartCar(&sCrime) != WI_None)
		{
			return pcPeople->GetStolenCars()->FindCar(uiVehicle);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Until nobody has it any more.  What the gang had more in the minute that it came to something.
//
//////////////////////////////////////////////////////////////////////////
static int32 PassStolen(Ptr<CCitySimulation> pSimulation, uint16 uiVehicle, uint8 uiGang)
{
	CCityBehaviour*	pcPeople;
	int32			iMinute;
	int32			iBefore;
	int32			iMost;

	pcPeople = pSimulation->GetBehaviour();
	iMost = 0;
	for (iMinute = 0; (iMinute < ORDER_TEST_DAYS * 24 * 60) && (pcPeople->GetStolenCars()->FindCar(uiVehicle) != NULL); iMinute++)
	{
		iBefore = pcPeople->GetGangs()->Get(uiGang)->iMoney;
		TickMinutes(&pSimulation, 1);
		iMost = Greater(iMost, pcPeople->GetGangs()->Get(uiGang)->iMoney - iBefore);
	}
	AssertTrue(pcPeople->GetStolenCars()->FindCar(uiVehicle) == NULL);
	return iMost;
}


//////////////////////////////////////////////////////////////////////////
//
// One of a free gang's takes a car for a ride.  One of a family's takes it to the workshop, and a dealer has it afterwards.  A van's only emptied.
//
//////////////////////////////////////////////////////////////////////////
static void TestStolenToOrder(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*	pcPeople;
	COwnedVehicles*	pcVehicles;
	SStolenCar*		psCar;
	uint16			uiWho;
	uint16			uiVehicle;
	uint16			uiHousehold;
	uint8			uiGang;
	int32			iPaid;

	pcPeople = pSimulation->GetBehaviour();
	pcVehicles = pcPeople->GetVehicles();
	uiWho = FindMember(pcPeople, GK_Free);
	AssertTrue(uiWho != BEHAVIOUR_NONE);
	if (uiWho == BEHAVIOUR_NONE)
	{
		return;
	}
	psCar = StealOne(pcPeople, uiWho, false);
	AssertNotNull(psCar);
	if (psCar == NULL)
	{
		return;
	}
	AssertInt(GANG_NONE, psCar->uiGang);

	uiWho = FindMember(pcPeople, GK_Owned);
	AssertTrue(uiWho != BEHAVIOUR_NONE);
	if (uiWho == BEHAVIOUR_NONE)
	{
		return;
	}
	uiGang = pcPeople->GetGangs()->GetOf(uiWho);
	psCar = StealOne(pcPeople, uiWho, false);
	AssertNotNull(psCar);
	if (psCar == NULL)
	{
		return;
	}
	AssertInt(uiGang, psCar->uiGang);
	uiVehicle = psCar->uiVehicle;
	uiHousehold = pcVehicles->Get(uiVehicle)->uiOwner;
	iPaid = PassStolen(pSimulation, uiVehicle, uiGang);
	AssertInt(VO_Dealer, pcVehicles->Get(uiVehicle)->uiOwnerKind);
	AssertInt(pcVehicles->Get(uiVehicle)->uiOwner, pcVehicles->GetSales()->GetDealerAt(pcVehicles->Get(uiVehicle)->uiPlace));
	AssertTrue(pcVehicles->GetOf(uiHousehold) != uiVehicle);
	AssertTrue(iPaid > 0);
	gcLogger.Info2("A stolen car brought ", IntToString(iPaid), NULL);

	psCar = StealOne(pcPeople, uiWho, true);
	AssertNotNull(psCar);
	if (psCar == NULL)
	{
		return;
	}
	AssertInt(uiGang, psCar->uiGang);
	uiVehicle = psCar->uiVehicle;
	iPaid = PassStolen(pSimulation, uiVehicle, uiGang);
	AssertInt(VO_Work, pcVehicles->Get(uiVehicle)->uiOwnerKind);
	AssertInt(pcVehicles->Get(uiVehicle)->uiOwnPlace, pcVehicles->Get(uiVehicle)->uiPlace);
	AssertTrue(iPaid > 0);
	gcLogger.Info2("A stolen van brought ", IntToString(iPaid), NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// One that somebody of a family's gang has at home is at the boss's in the morning.
//
//////////////////////////////////////////////////////////////////////////
static void TestOrnaments(CCityBehaviour* pcPeople)
{
	CItemStore*	pcItems;
	uint32		uiItem;
	uint32		uiThings;
	uint16		uiWho;
	uint16		uiBoss;

	pcItems = pcPeople->GetItems();
	uiWho = FindMember(pcPeople, GK_Owned);
	AssertTrue((uiWho != BEHAVIOUR_NONE) && (pcPeople->GetFamilies()->NumFamilies() > 0));
	if ((uiWho == BEHAVIOUR_NONE) || (pcPeople->GetFamilies()->NumFamilies() == 0))
	{
		return;
	}
	uiBoss = pcPeople->GetGangs()->Get(pcPeople->GetFamilies()->GetFamily(0)->uiGang)->uiLeader;
	uiThings = pcPeople->GetHouseholds()->Get(pcPeople->GetPerson(uiWho)->uiHousehold)->uiThings;
	for (uiItem = 0; uiItem < pcItems->GetItemsEnd(); uiItem++)
	{
		if (pcItems->IsItem(uiItem) && (pcItems->GetWhere(uiItem) == IW_Held) && IsOrnament(pcItems->GetState(uiItem)) && (pcItems->GetWhose(uiItem) != uiThings))
		{
			break;
		}
	}
	AssertTrue(uiItem < pcItems->GetItemsEnd());
	AssertTrue(pcItems->PutIn(uiItem, uiThings));
	pcPeople->GetStealing()->Add(uiItem, uiWho, pcItems->GetOwner(uiItem), BEHAVIOUR_NONE);
	pcPeople->BringOrnaments();
	AssertInt((int)pcPeople->GetHouseholds()->Get(pcPeople->GetPerson(uiBoss)->uiHousehold)->uiThings, (int)pcItems->GetWhose(uiItem));
	AssertInt(uiBoss, pcItems->GetOwner(uiItem));
	AssertNull(pcPeople->GetStealing()->Find(uiItem));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityOrders(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 7, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 19 * 60, ORDER_TEST_PEOPLE);
	TickMinutes(&pSimulation, 30);
	TestOrnaments(pSimulation->GetBehaviour());
	TestStolenToOrder(pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
