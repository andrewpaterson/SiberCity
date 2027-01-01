#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define FEUD_TEST_PEOPLE	2000
#define FEUD_TEST_WINS		40
#define FEUD_TEST_REVENGES	6
#define FEUD_TEST_WAIT		60		//Minutes that one takes at most.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountSquares(CCityBehaviour* pcPeople, uint8 uiGang)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	int32						iSquares;

	asSquares.Init();
	pcPeople->GetLayers()->FindSquaresOf(pcPeople->GetGangs()->Get(uiGang)->uiColour, &asSquares);
	iSquares = (int32)asSquares.NumElements();
	asSquares.Kill();
	return iSquares;
}


//////////////////////////////////////////////////////////////////////////
//
// Gangs of one family aren't rivals, and neither are those who run it.  Whoever pays a family has peace with its gangs.
//
//////////////////////////////////////////////////////////////////////////
static void TestRivals(CCityBehaviour* pcPeople)
{
	uint8	uiBefore;

	AssertTrue(pcPeople->GetFeuds()->IsRivals(0, 1));
	AssertTrue(pcPeople->GetFeuds()->IsRivals(1, 0));
	AssertFalse(pcPeople->GetFeuds()->IsRivals(0, 0));
	AssertFalse(pcPeople->GetFeuds()->IsRivals(1, 2));
	AssertFalse(pcPeople->GetFeuds()->IsRivals(1, GANG_NONE));
	uiBefore = pcPeople->GetFeuds()->GetHeat(0, 1);
	pcPeople->GetFeuds()->AddHeat(1, 0, 10);
	AssertInt(uiBefore + 10, pcPeople->GetFeuds()->GetHeat(0, 1));
	pcPeople->GetFeuds()->AddHeat(1, 0, 250);
	AssertInt(100, pcPeople->GetFeuds()->GetHeat(1, 0));
	pcPeople->GetGangs()->Get(1)->uiPays = 1;
	AssertFalse(pcPeople->GetFeuds()->IsRivals(0, 1));
	pcPeople->GetFeuds()->End(0, 1);
	AssertInt(0, pcPeople->GetFeuds()->GetHeat(0, 1));
	pcPeople->GetFeuds()->AddHeat(0, 1, 10);
	AssertInt(0, pcPeople->GetFeuds()->GetHeat(0, 1));
	pcPeople->GetGangs()->Get(1)->uiPays = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever wins has more streets in the end and whoever loses fewer, but not none.
//
//////////////////////////////////////////////////////////////////////////
static void TestStreetsWon(CCityBehaviour* pcPeople)
{
	int32	iWon;
	int32	iLost;
	int32	i;

	iWon = CountSquares(pcPeople, 0);
	iLost = CountSquares(pcPeople, 1);
	for (i = 0; i < FEUD_TEST_WINS; i++)
	{
		pcPeople->GetFeuds()->Won(0, 1);
	}
	gcLogger.Info2("One gang's squares went from ", IntToString(iWon), " to ", IntToString(CountSquares(pcPeople, 0)), " and the other's from ", IntToString(iLost), " to ", IntToString(CountSquares(pcPeople, 1)), NULL);
	AssertTrue(CountSquares(pcPeople, 0) > iWon);
	AssertTrue(CountSquares(pcPeople, 1) >= 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Two of them go for somebody of the other gang who's out, and for nobody else.
//
//////////////////////////////////////////////////////////////////////////
static bool PassOneRevenge(Ptr<CCitySimulation> pSimulation, uint8 uiGang)
{
	CCityBehaviour*	pcPeople;
	SOwed			sOwed;
	SCrime			sCrime;
	int32			iMinute;

	pcPeople = pSimulation->GetBehaviour();
	memset(&sOwed, 0, sizeof(SOwed));
	sOwed.uiGang = uiGang;
	sOwed.uiOf = (uint8)(1 - uiGang);
	sOwed.uiBy = pcPeople->GetGangs()->Get(sOwed.uiOf)->uiLeader;
	sOwed.uiState = OS_Killed;
	sCrime.Init(CRM_Revenge);
	if (!pcPeople->GetFeuds()->FindRevenge(&sOwed, &sCrime))
	{
		return false;
	}
	AssertInt(sOwed.uiGang, pcPeople->GetGangs()->GetOf(sCrime.uiWho));
	AssertInt(sOwed.uiOf, pcPeople->GetGangs()->GetOf(sCrime.uiAgainst));
	AssertTrue((sCrime.uiWith == BEHAVIOUR_NONE) || ((sCrime.uiWith != sCrime.uiWho) && (pcPeople->GetGangs()->GetOf(sCrime.uiWith) == sOwed.uiGang)));
	sCrime.uiWhat = 0;
	pcPeople->GetCrimes()->Begin(&sCrime);
	for (iMinute = 0; (iMinute < 2 * FEUD_TEST_WAIT) && (pcPeople->GetCrimes()->FindBy(sCrime.uiWho) != NULL); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
	}
	AssertTrue(iMinute < 2 * FEUD_TEST_WAIT);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody who isn't grown is ever hurt by any of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestRevenge(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*	pcPeople;
	SHurt*			psHurt;
	size			ui;
	int32			iBegun;
	int32			i;

	pcPeople = pSimulation->GetBehaviour();
	iBegun = 0;
	for (i = 0; (i < 4 * FEUD_TEST_WAIT) && (iBegun < FEUD_TEST_REVENGES); i++)
	{
		iBegun += PassOneRevenge(pSimulation, (uint8)(i & 1)) ? 1 : 0;
		TickMinutes(&pSimulation, 1);
	}
	gcLogger.Info2("They went after somebody ", IntToString(iBegun), " times, and ", IntToString((int)pcPeople->GetHurt()->Num()), " are hurt now", NULL);
	AssertTrue(iBegun > 0);
	for (ui = 0; ui < pcPeople->GetHurt()->Num(); ui++)
	{
		psHurt = pcPeople->GetHurt()->Get(ui);
		AssertTrue((psHurt->uiBy < HB_Beaten) || (pcPeople->GetCreature(psHurt->uiWho)->uiAge >= CAG_Grown));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever was in one that's driven out isn't in any, and another comes up in the slum with a colour and streets that are its own.
//
//////////////////////////////////////////////////////////////////////////
static void TestDrivenOut(CCityBehaviour* pcPeople)
{
	uint16	uiSlum;
	int32	iSquares;
	int32	iMoney;

	AssertInt(CITY_NONE, pcPeople->GetFeuds()->FindSlumForGang());
	uiSlum = pcPeople->GetGangs()->Get(1)->uiFrom;
	iSquares = CountSquares(pcPeople, 0) + CountSquares(pcPeople, 1);
	iMoney = pcPeople->GetGangs()->Get(0)->iMoney + pcPeople->GetGangs()->Get(1)->iMoney;
	pcPeople->GetFeuds()->DriveOut(1, 0);
	AssertFalse(pcPeople->GetFeuds()->IsGangLeft(1));
	AssertInt(0, pcPeople->GetGangs()->Count(1));
	AssertInt(iSquares, CountSquares(pcPeople, 0));
	AssertInt(iMoney, pcPeople->GetGangs()->Get(0)->iMoney);
	AssertInt(0, pcPeople->GetFeuds()->CountGangsOf(GK_Free, BEHAVIOUR_NONE));

	AssertInt(uiSlum, pcPeople->GetFeuds()->FindSlumForGang());
	pcPeople->GetFeuds()->RaiseGang(uiSlum);
	AssertInt(3, (int)pcPeople->GetGangs()->Num());
	AssertTrue(pcPeople->GetFeuds()->IsGangLeft(1));
	AssertInt(GK_Free, pcPeople->GetGangs()->Get(1)->uiKind);
	AssertTrue(pcPeople->GetGangs()->Get(1)->uiColour != pcPeople->GetGangs()->Get(0)->uiColour);
	AssertTrue(pcPeople->GetGangs()->Count(1) >= 5);
	AssertTrue(CountSquares(pcPeople, 1) >= 5);
	AssertTrue(pcPeople->GetGangs()->IsLeader(pcPeople->GetGangs()->Get(1)->uiLeader));
	AssertInt(CITY_NONE, pcPeople->GetFeuds()->FindSlumForGang());
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityFeuds(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 8, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 17 * 60, FEUD_TEST_PEOPLE);
	TestRivals(pSimulation->GetBehaviour());
	TickMinutes(&pSimulation, 30);
	TestRevenge(pSimulation);
	TestStreetsWon(pSimulation->GetBehaviour());
	TestDrivenOut(pSimulation->GetBehaviour());
	TickMinutes(&pSimulation, 60);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
