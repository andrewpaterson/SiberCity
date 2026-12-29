#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "SiberCityLib/CityBehaviour.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define GANGS_TEST_PEOPLE	2000
#define GANGS_TEST_LEAST	14		//That any has.
#define GANGS_TEST_DAYS		2


//////////////////////////////////////////////////////////////////////////
//
// Everybody in one is grown, without a child at home, and has no other work.  Those of the free one live in the slum, and the others
// don't.  How many are wrong.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrong(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	uint16	uiOther;
	uint8	uiGang;
	int32	iWrong;

	iWrong = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiGang = pcPeople->GetGangOf(uiWho);
		if (uiGang == GANG_NONE)
		{
			continue;
		}
		iWrong += ((pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)) ? 1 : 0;
		iWrong += ((pcPeople->GetSlumOf(uiWho) != CITY_NONE) != (pcPeople->GetGang(uiGang)->uiKind == GK_Free)) ? 1 : 0;
		for (uiOther = pcPeople->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
		{
			iWrong += (pcPeople->GetCreature(uiOther)->uiAge < CAG_Grown) ? 1 : 0;
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// A small city has one of each kind, and each still has its people and its leader some days later.
//
//////////////////////////////////////////////////////////////////////////
static void TestSmallCity(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CChars					szName;
	int32					aiIn[2];
	uint8					uiGang;
	int32					iTick;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 7 * 60, GANGS_TEST_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	AssertInt(2, (int)pcPeople->NumGangs());
	AssertInt(GK_Owned, pcPeople->GetGang(0)->uiKind);
	AssertInt(GK_Free, pcPeople->GetGang(1)->uiKind);
	AssertInt(0, CountWrong(pcPeople));
	for (uiGang = 0; uiGang < 2; uiGang++)
	{
		aiIn[uiGang] = pcPeople->CountGang(uiGang);
		AssertTrue(aiIn[uiGang] >= GANGS_TEST_LEAST);
		AssertTrue(pcPeople->IsGangLeader(pcPeople->GetGang(uiGang)->uiLeader));
		szName.Init();
		pcPeople->AppendGangName(&szName, uiGang);
		gcLogger.Info2("The ", szName.Text(), " have ", IntToString(aiIn[uiGang]), " of ", IntToString(pcPeople->GetGang(uiGang)->uiMost), NULL);
		szName.Kill();
	}
	for (iTick = 0; iTick < GANGS_TEST_DAYS * MINUTES_IN_DAY * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
	}
	AssertInt(0, CountWrong(pcPeople));
	for (uiGang = 0; uiGang < 2; uiGang++)
	{
		gcLogger.Info2("After some days there are ", IntToString(pcPeople->CountGang(uiGang)), NULL);
		AssertTrue(pcPeople->CountGang(uiGang) >= aiIn[uiGang] - 2);
		AssertTrue(pcPeople->IsGangLeader(pcPeople->GetGang(uiGang)->uiLeader));
	}
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityGangs(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(5, 192, 192);
	TestSmallCity(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}
