#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMoney.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define JOB_TEST_PEOPLE	2000
#define JOB_TEST_JOBS	8
#define JOB_TEST_TRIES	(3 * 24 * 60)
#define BANK_TEST_DAYS	10
#define BANK_TEST_LOOT	4000	//What they get at least.


//////////////////////////////////////////////////////////////////////////
//
// Two or more grown people of one gang, one of whom leads.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCrew(CCityBehaviour* pcPeople, SJob* psJob)
{
	uint16	uiWho;
	size	ui;

	AssertTrue(psJob->NumHands() >= 2);
	AssertTrue(psJob->GetHand(JP_Leads) != BEHAVIOUR_NONE);
	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		uiWho = psJob->asHands[ui].uiWho;
		if (uiWho != BEHAVIOUR_NONE)
		{
			AssertInt(psJob->uiGang, pcPeople->GetGangs()->GetOf(uiWho));
			AssertInt(CAG_Grown, pcPeople->GetCreature(uiWho)->uiAge);
			AssertTrue(psJob->Find(uiWho) == &psJob->asHands[ui]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many are held up now.  None of them is young.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountHeld(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	int32	iHeld;

	iHeld = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetTaskOf(uiWho) == PTA_HeldUp)
		{
			AssertTrue(pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown);
			iHeld++;
		}
	}
	return iHeld;
}


//////////////////////////////////////////////////////////////////////////
//
// They meet by the door, go in together and are away again.  Everybody grown who lives there sleeps badly from then on.
//
//////////////////////////////////////////////////////////////////////////
static bool PassHomeRobbery(Ptr<CCitySimulation> pSimulation, SJob* psJob, int32* piHeld)
{
	CCityBehaviour*	pcPeople;
	SJob*			psNow;
	uint16			uiHousehold;
	uint16			uiWho;
	uint16			uiLeads;
	uint8			uiState;
	int32			iHeld;
	int32			iMinute;

	pcPeople = pSimulation->GetBehaviour();
	uiLeads = psJob->GetHand(JP_Leads);
	uiHousehold = pcPeople->GetPerson(psJob->uiAgainst)->uiHousehold;
	uiState = JS_Gathers;
	iHeld = 0;
	for (iMinute = 0; (iMinute < 240) && (uiState != JS_Away); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		psNow = pcPeople->GetJobs()->FindOf(uiLeads);
		if (psNow == NULL)
		{
			return false;		//They thought better of it, or somebody stopped them.
		}
		AssertTrue(psNow->uiState >= uiState);
		uiState = psNow->uiState;
		iHeld += CountHeld(pcPeople);
	}
	AssertInt(JS_Away, uiState);
	AssertInt(0, CountHeld(pcPeople));
	*piHeld += iHeld;
	for (uiWho = pcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = pcPeople->GetHouseholds()->GetNext(uiWho))
	{
		AssertInt(pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown, pcPeople->GetJobs()->SleepsBadly(uiWho));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestHomeRobberies(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*	pcPeople;
	SJob			sJob;
	uint16			uiWho;
	int32			iBegun;
	int32			iDone;
	int32			iHeld;
	int32			i;
	size			ui;

	pcPeople = pSimulation->GetBehaviour();
	iBegun = 0;
	iDone = 0;
	iHeld = 0;
	for (i = 0; (i < JOB_TEST_TRIES) && (iBegun < JOB_TEST_JOBS); i++)
	{
		sJob.Init(CRM_HomeRobbery);
		if ((i % 10 == 0) && pcPeople->GetJobs()->FindHomeRobbery(&sJob))
		{
			AssertCrew(pcPeople, &sJob);
			AssertTrue(pcPeople->GetJobs()->GetHeldHome(&sJob) != BEHAVIOUR_NONE);
			pcPeople->GetJobs()->Begin(&sJob);
			for (ui = 0; ui < JOB_HANDS; ui++)
			{
				uiWho = sJob.asHands[ui].uiWho;
				AssertTrue((uiWho == BEHAVIOUR_NONE) || (pcPeople->GetJobs()->FindOf(uiWho) == pcPeople->GetJobs()->Get(pcPeople->GetJobs()->Num() - 1)));
			}
			iBegun++;
			iDone += PassHomeRobbery(pSimulation, &sJob, &iHeld) ? 1 : 0;
		}
		TickMinutes(&pSimulation, 1);
	}
	gcLogger.Info2("Homes were robbed ", IntToString(iDone), " times of ", IntToString(iBegun), ", and people held up for ", IntToString(iHeld), " minutes", NULL);
	AssertTrue(iDone >= JOB_TEST_JOBS / 3);
	AssertTrue(iHeld > 0);
	for (ui = 0; ui < pcPeople->GetHurt()->Num(); ui++)
	{
		AssertTrue((pcPeople->GetHurt()->Get(ui)->uiBy < HB_Beaten) || (pcPeople->GetCreature(pcPeople->GetHurt()->Get(ui)->uiWho)->uiAge >= CAG_Grown));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever's found to get away in has room for all who go in it, whoever drives, though there are scooters nearer.
//
//////////////////////////////////////////////////////////////////////////
static void TestGetaways(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	uint16			uiWho;
	uint16			uiCar;
	uint16			ui;
	int32			iScooters;
	int32			iFound;

	pcVehicles = pcPeople->GetVehicles();
	iScooters = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		iScooters += ((pcVehicles->Get(ui)->uiKind == VK_Scooter) && pcPeople->GetStolenCars()->IsCarToSteal(ui)) ? 1 : 0;
	}
	iFound = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho += 7)
	{
		uiCar = pcPeople->GetJobs()->FindJobCar(uiWho, pcPeople->GetPlace(uiWho));
		iFound += (uiCar != BEHAVIOUR_NONE) ? 1 : 0;
		AssertTrue((uiCar == BEHAVIOUR_NONE) || (pcPeople->GetDrives()->GetSeats(uiCar) > JOB_CAR_HOLDS));
	}
	gcLogger.Info2(IntToString(iFound), " found a car to get away in, with ", IntToString(iScooters), " scooters about that could be stolen", NULL);
	AssertTrue(iFound > 10);
	AssertTrue(iScooters > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// One of a family's gang looks on for some days, then four or more go in together.  The police know of it at once.  What's taken is the bank's.
//
//////////////////////////////////////////////////////////////////////////
static void TestBankRobbery(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*	pcPeople;
	SJob			sJob;
	SJob*			psJob;
	uint16			uiLeads;
	int32			iCosts;
	int32			iGang;
	int32			iHeld;
	int32			iGone;
	int32			iMinute;
	int32			iTold;
	size			ui;
	bool			bIn;

	pcPeople = pSimulation->GetBehaviour();
	iHeld = 0;
	iGone = 0;
	iTold = 0;
	bIn = false;
	iCosts = 0;
	iGang = 0;
	psJob = NULL;
	for (iMinute = 0; (iMinute < BANK_TEST_DAYS * 24 * 60) && (iGone == 0); iMinute++)
	{
		sJob.Init(CRM_BankRobbery);
		psJob = NULL;
		for (ui = 0; ui < pcPeople->GetJobs()->Num(); ui++)
		{
			psJob = (pcPeople->GetJobs()->Get(ui)->uiKind == CRM_BankRobbery) ? pcPeople->GetJobs()->Get(ui) : psJob;
		}
		if ((psJob == NULL) && (iMinute % 10 == 0) && pcPeople->GetJobs()->FindBankJob(&sJob))
		{
			AssertInt(JS_Watched, sJob.uiState);
			AssertInt(1, sJob.NumHands());
			AssertInt(GK_Owned, pcPeople->GetGangs()->Get(sJob.uiGang)->uiKind);
			pcPeople->GetJobs()->Begin(&sJob);
		}
		if ((psJob != NULL) && (psJob->uiState == JS_Gathers))
		{
			AssertCrew(pcPeople, psJob);
		}
		uiLeads = (psJob != NULL) ? psJob->GetHand(JP_Leads) : (uint16)BEHAVIOUR_NONE;
		if ((psJob != NULL) && (psJob->uiState == JS_GoesIn) && !bIn)
		{
			//Only as they go in: one who's caught later is fined and has no case any more, if there's no cell for them.
			AssertTrue((uiLeads == BEHAVIOUR_NONE) || (pcPeople->GetCases()->FindOf(uiLeads, CS_Told) != NULL) || (pcPeople->GetCases()->FindOf(uiLeads, CS_Sent) != NULL));
			iTold++;
		}
		bIn = (psJob != NULL) && (psJob->uiState >= JS_GoesIn);
		if ((psJob != NULL) && (psJob->uiState == JS_At))
		{
			iCosts = pcPeople->GetMoney()->GetPlace(psJob->uiWhat)->iCosts;
			iGang = pcPeople->GetGangs()->Get(psJob->uiGang)->iMoney;
		}
		TickMinutes(&pSimulation, 1);
		iHeld += CountHeld(pcPeople);
		for (ui = 0; ui < pcPeople->GetJobs()->Num(); ui++)
		{
			psJob = pcPeople->GetJobs()->Get(ui);
			if ((psJob->uiKind == CRM_BankRobbery) && (psJob->uiState == JS_Away) && (iGone == 0))
			{
				iGone = pcPeople->GetMoney()->GetPlace(psJob->uiWhat)->iCosts - iCosts;
				AssertTrue(iGone >= BANK_TEST_LOOT);
				AssertTrue(pcPeople->GetGangs()->Get(psJob->uiGang)->iMoney - iGang >= BANK_TEST_LOOT / 2);
			}
		}
	}
	gcLogger.Info2("A bank lost ", IntToString(iGone), " after ", IntToString(iMinute / (24 * 60)), " days, and people were held up for ", IntToString(iHeld), " minutes", NULL);
	AssertTrue(iGone > 0);
	AssertTrue(iTold > 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityJobs(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 7, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 17 * 60, JOB_TEST_PEOPLE);
	TickMinutes(&pSimulation, 30);
	TestGetaways(pSimulation->GetBehaviour());
	TestHomeRobberies(pSimulation);
	TestBankRobbery(pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
