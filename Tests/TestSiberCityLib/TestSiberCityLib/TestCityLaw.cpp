#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define LAW_TEST_PEOPLE		2000
#define LAW_TEST_TIMES		400
#define LAW_TEST_KILLINGS	12


//////////////////////////////////////////////////////////////////////////
//
// Somebody grown who's up and about and isn't in a gang or the police.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindAnybody(CCityBehaviour* pcPeople, bool bInSlum, uint16 uiAfter)
{
	uint16	uiWho;

	for (uiWho = (uint16)(uiAfter + 1); uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->IsWell(uiWho) || (pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (pcPeople->GetGangs()->GetOf(uiWho) != GANG_NONE) || pcPeople->IsAsleep(uiWho) || pcPeople->GetFamilies()->IsBoughtOfficer(uiWho))
		{
			continue;
		}
		if (pcPeople->GetCases()->IsLawKept(pcPeople->GetPlace(uiWho), CK_Theft) != bInSlum)
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody comes to a slum for a wounding, but somebody does once it's a killing.
//
//////////////////////////////////////////////////////////////////////////
static void TestSlums(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*	pcPeople;
	uint16			uiWho;
	uint16			uiOther;
	int32			iMinute;

	pcPeople = pSimulation->GetBehaviour();
	uiWho = FindAnybody(pcPeople, true, (uint16)-1);
	uiOther = FindAnybody(pcPeople, true, uiWho);
	AssertTrue((uiWho != BEHAVIOUR_NONE) && (uiOther != BEHAVIOUR_NONE));
	if ((uiWho == BEHAVIOUR_NONE) || (uiOther == BEHAVIOUR_NONE))
	{
		return;
	}
	AssertTrue(pcPeople->GetCases()->IsLawKept(pcPeople->GetPlace(uiWho), CK_Killing));
	AssertFalse(pcPeople->GetCases()->IsLawKept(pcPeople->GetPlace(uiWho), CK_Wounding));

	pcPeople->GetCases()->AddTold(uiWho, uiOther, CK_Wounding);
	for (iMinute = 0; iMinute < 90; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		AssertTrue(pcPeople->GetCases()->FindOf(uiWho, CS_Sent) == NULL);
	}
	AssertTrue(pcPeople->GetCases()->FindOf(uiWho, CS_Told) != NULL);
	pcPeople->GetCases()->FindOf(uiWho, CS_Told)->uiKind = CK_Killing;
	for (iMinute = 0; (iMinute < 120) && (pcPeople->GetCases()->FindOf(uiWho, CS_Told) != NULL); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
	}
	AssertTrue(iMinute < 120);
}


//////////////////////////////////////////////////////////////////////////
//
// More of those who see somebody of a gang do something say nothing of it than of those who see anybody else.
//
//////////////////////////////////////////////////////////////////////////
static void TestFrightened(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	uint16	uiMember;
	uint16	uiTells;
	int32	iOfAnybody;
	int32	iOfGang;
	int32	i;

	uiWho = FindAnybody(pcPeople, false, (uint16)-1);
	uiMember = (pcPeople->GetGangs()->Num() > 0) ? pcPeople->GetGangs()->Get(0)->uiLeader : (uint16)BEHAVIOUR_NONE;
	AssertTrue((uiWho != BEHAVIOUR_NONE) && (uiMember != BEHAVIOUR_NONE));
	if ((uiWho == BEHAVIOUR_NONE) || (uiMember == BEHAVIOUR_NONE))
	{
		return;
	}
	uiTells = uiWho;
	iOfAnybody = 0;
	iOfGang = 0;
	for (i = 0; i < 100; i++)
	{
		uiTells = FindAnybody(pcPeople, false, uiTells);
		if (uiTells == BEHAVIOUR_NONE)
		{
			break;
		}
		if (pcPeople->GetCases()->AddReport(uiWho, BEHAVIOUR_NONE, CK_Fight, uiTells))
		{
			iOfAnybody++;
			pcPeople->GetCases()->Remove(pcPeople->GetCases()->FindOf(uiWho, CS_Seen));
		}
		if (pcPeople->GetCases()->AddReport(uiMember, BEHAVIOUR_NONE, CK_Fight, uiTells))
		{
			iOfGang++;
			pcPeople->GetCases()->Remove(pcPeople->GetCases()->FindOf(uiMember, CS_Seen));
		}
	}
	gcLogger.Info2("Of ", IntToString(i), " who saw something ", IntToString(iOfAnybody), " told of somebody and ", IntToString(iOfGang), " of one of a gang", NULL);
	AssertInt(100, i);
	AssertTrue(iOfGang > 0);
	AssertTrue(iOfGang * 4 < iOfAnybody * 3);
}


//////////////////////////////////////////////////////////////////////////
//
// They're asked about until somebody says, or it's too long ago.
//
//////////////////////////////////////////////////////////////////////////
static void TestInquiries(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*	pcPeople;
	uint16			uiMember;
	uint16			uiWitness;
	int32			iSent;
	int32			iMinute;
	size			ui;
	size			uiBefore;

	pcPeople = pSimulation->GetBehaviour();
	uiMember = (pcPeople->GetGangs()->Num() > 0) ? pcPeople->GetGangs()->Get(0)->uiLeader : (uint16)BEHAVIOUR_NONE;
	AssertTrue(uiMember != BEHAVIOUR_NONE);
	if (uiMember == BEHAVIOUR_NONE)
	{
		return;
	}
	uiWitness = FindAnybody(pcPeople, false, (uint16)-1);
	uiBefore = pcPeople->GetInquiries()->Num();
	for (ui = 0; ui < LAW_TEST_KILLINGS; ui++)
	{
		uiWitness = FindAnybody(pcPeople, false, (uint16)(uiWitness + 50));
		pcPeople->GetInquiries()->Add(uiMember, BEHAVIOUR_NONE, uiWitness);
	}
	AssertInt((int)uiBefore + LAW_TEST_KILLINGS, (int)pcPeople->GetInquiries()->Num());
	iSent = 0;
	for (iMinute = 0; iMinute < 5 * 60; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (ui = 0; ui < pcPeople->GetInquiries()->Num(); ui++)
		{
			if (pcPeople->GetInquiries()->Get(ui)->uiDetective != BEHAVIOUR_NONE)
			{
				AssertInt(PTA_AskRound, pcPeople->GetTaskOf(pcPeople->GetInquiries()->Get(ui)->uiDetective));
				iSent++;
			}
		}
	}
	gcLogger.Info2("Detectives were off asking for ", IntToString(iSent), " minutes, and ", IntToString((int)pcPeople->GetInquiries()->Num()), " killings are still asked about", NULL);
	AssertTrue(iSent > 0);
	for (ui = 0; ui < pcPeople->GetInquiries()->Num(); ui++)
	{
		AssertInt(pcPeople->GetDay(), pcPeople->GetInquiries()->Get(ui)->uiLast);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One who's paid lets the family's own people go and nobody else, and is wanted for it in the end.
//
//////////////////////////////////////////////////////////////////////////
static void TestLooksAway(CCityBehaviour* pcPeople)
{
	SFamily*	psFamily;
	uint16		uiOfficer;
	uint16		uiMember;
	int32		i;

	AssertTrue((pcPeople->GetGangs()->Num() > 1) && (pcPeople->GetFamilies()->NumFamilies() > 0));
	if ((pcPeople->GetGangs()->Num() < 2) || (pcPeople->GetFamilies()->NumFamilies() == 0))
	{
		return;
	}
	psFamily = pcPeople->GetFamilies()->GetFamily(0);
	uiOfficer = psFamily->auiOfficers[0];
	uiMember = pcPeople->GetGangs()->Get(psFamily->uiGang)->uiLeader;
	AssertTrue((uiOfficer != BEHAVIOUR_NONE) && (uiMember != BEHAVIOUR_NONE));
	if ((uiOfficer == BEHAVIOUR_NONE) || (uiMember == BEHAVIOUR_NONE))
	{
		return;
	}
	AssertTrue(pcPeople->GetFamilies()->IsBoughtOfficer(uiOfficer));
	AssertFalse(pcPeople->GetCases()->LooksAway(uiOfficer, FindAnybody(pcPeople, false, (uint16)-1)));
	AssertFalse(pcPeople->GetCases()->LooksAway(uiOfficer, pcPeople->GetGangs()->Get(1)->uiLeader));
	AssertTrue(pcPeople->GetCases()->FindOf(uiOfficer, CS_Told) == NULL);
	for (i = 0; (i < LAW_TEST_TIMES) && (pcPeople->GetCases()->FindOf(uiOfficer, CS_Told) == NULL); i++)
	{
		AssertTrue(pcPeople->GetCases()->LooksAway(uiOfficer, uiMember));
	}
	AssertTrue(i < LAW_TEST_TIMES);
	if (pcPeople->GetCases()->FindOf(uiOfficer, CS_Told) != NULL)
	{
		AssertInt(CK_Bribe, pcPeople->GetCases()->FindOf(uiOfficer, CS_Told)->uiKind);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLaw(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 8, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 9 * 60, LAW_TEST_PEOPLE);
	TickMinutes(&pSimulation, 30);
	TestFrightened(pSimulation->GetBehaviour());
	TestInquiries(pSimulation);
	TestSlums(pSimulation);
	TestLooksAway(pSimulation->GetBehaviour());
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
