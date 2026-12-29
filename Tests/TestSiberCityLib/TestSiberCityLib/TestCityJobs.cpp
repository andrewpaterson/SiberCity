#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define JOB_TEST_PEOPLE	2000
#define JOB_TEST_JOBS	8
#define JOB_TEST_TRIES	(3 * 24 * 60)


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
			AssertInt(psJob->uiGang, pcPeople->GetGangOf(uiWho));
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
		psNow = pcPeople->FindJobOf(uiLeads);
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
		AssertInt(pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown, pcPeople->SleepsBadly(uiWho));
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
		if ((i % 10 == 0) && pcPeople->FindHomeRobbery(&sJob))
		{
			AssertCrew(pcPeople, &sJob);
			AssertTrue(pcPeople->GetHeldHome(&sJob) != BEHAVIOUR_NONE);
			pcPeople->BeginJob(&sJob);
			for (ui = 0; ui < JOB_HANDS; ui++)
			{
				uiWho = sJob.asHands[ui].uiWho;
				AssertTrue((uiWho == BEHAVIOUR_NONE) || (pcPeople->FindJobOf(uiWho) == pcPeople->GetCrewJob(pcPeople->NumCrewJobs() - 1)));
			}
			iBegun++;
			iDone += PassHomeRobbery(pSimulation, &sJob, &iHeld) ? 1 : 0;
		}
		TickMinutes(&pSimulation, 1);
	}
	gcLogger.Info2("Homes were robbed ", IntToString(iDone), " times of ", IntToString(iBegun), ", and people held up for ", IntToString(iHeld), " minutes", NULL);
	AssertTrue(iDone >= JOB_TEST_JOBS / 3);
	AssertTrue(iHeld > 0);
	for (ui = 0; ui < pcPeople->NumHurts(); ui++)
	{
		AssertTrue((pcPeople->GetHurt(ui)->uiBy < HB_Beaten) || (pcPeople->GetCreature(pcPeople->GetHurt(ui)->uiWho)->uiAge >= CAG_Grown));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityJobs(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityMaker				cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(5, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 17 * 60, JOB_TEST_PEOPLE);
	TickMinutes(&pSimulation, 30);
	TestHomeRobberies(pSimulation);
	pSimulation = NULL;
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}
