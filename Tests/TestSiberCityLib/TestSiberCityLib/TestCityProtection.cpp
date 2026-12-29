#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define PROTECTION_TEST_PEOPLE	2000
#define PROTECTION_TEST_SHOPS	4		//That are asked in a day, at least.


//////////////////////////////////////////////////////////////////////////
//
// One of them, for whom somebody serves and who has it themselves.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindOwnedShop(CCityBehaviour* pcPeople, SCrime* psCrime)
{
	uint16	uiShop;
	bool	bGuard;

	for (uiShop = (uint16)pcPeople->GetParts()->pcHomes->NumDwellings(); uiShop < pcPeople->GetParts()->pcHomes->NumAreas(); uiShop++)
	{
		psCrime->uiWhat = uiShop;
		if ((pcPeople->GetParts()->pcHomes->GetArea(uiShop)->uiArea == HA_Shop) && (pcPeople->GetOwnerOfArea(uiShop).uiKind == OW_Person) && !pcPeople->IsShutDown(uiShop) && (pcPeople->FindKeeper(psCrime, &bGuard) != BEHAVIOUR_NONE))
		{
			return uiShop;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// How many cases there are of a shop that was made to pay.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountShopCases(CCityBehaviour* pcPeople)
{
	uint8	ui;
	int32	iCases;

	iCases = 0;
	for (ui = 0; ui < pcPeople->NumCases(); ui++)
	{
		iCases += (pcPeople->GetCase(ui)->uiKind == CK_Protection) ? 1 : 0;
	}
	return iCases;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's honest and has nerve is told, then has something broken, and pays in the end.  Whoever isn't pays at once.
//
//////////////////////////////////////////////////////////////////////////
static void TestRefuses(CCityBehaviour* pcPeople)
{
	SCrime		sCrime;
	SProtected*	psShop;
	SCreature*	psOwner;
	SPerson*	psPerson;
	uint16		uiShop;
	uint16		uiOwner;
	int64		iAll;
	int32		iGang;

	sCrime.Init(CRM_Protection);
	uiShop = FindOwnedShop(pcPeople, &sCrime);
	AssertTrue(uiShop != BEHAVIOUR_NONE);
	sCrime.uiWhat = uiShop;
	sCrime.uiWho = pcPeople->GetGang(0)->uiLeader;
	uiOwner = pcPeople->GetOwnerOfArea(uiShop).uiWhich;
	psOwner = pcPeople->GetCreature(uiOwner);
	psPerson = pcPeople->GetPerson(uiOwner);
	psOwner->uiScales = SetScaleSide(psOwner->uiScales, CSC_Bold, SS_First);
	psPerson->uiScales = SetScaleSide(psPerson->uiScales, PSC_Honest, SS_First);
	pcPeople->GetMoney()->GetPlace(uiShop)->iTill = 1000;
	psShop = pcPeople->FindProtected(uiShop);
	if (psShop != NULL)
	{
		psShop->Init(uiShop);
	}
	AssertTrue(pcPeople->WontPayGang(uiShop));
	iGang = pcPeople->GetGang(0)->iMoney;

	AssertTrue(pcPeople->AskProtection(&sCrime));
	psShop = pcPeople->FindProtected(uiShop);
	AssertInt(1, psShop->uiRefused);
	AssertFalse(pcPeople->IsSmashedLately(psShop));
	AssertInt(1000, pcPeople->GetMoney()->GetPlace(uiShop)->iTill);
	AssertInt(0, CountShopCases(pcPeople));

	AssertTrue(pcPeople->AskProtection(&sCrime));
	AssertTrue(pcPeople->IsSmashedLately(psShop));
	AssertTrue(pcPeople->GetMoney()->GetPlace(uiShop)->iTill < 1000);
	AssertInt(1, CountShopCases(pcPeople));
	AssertInt(iGang, pcPeople->GetGang(0)->iMoney);

	psShop->uiPays = 0;
	AssertTrue(pcPeople->AskProtection(&sCrime));
	AssertFalse(pcPeople->WontPayGang(uiShop));
	AssertInt(0, psShop->uiPaid);

	pcPeople->GetMoney()->GetPlace(uiShop)->iTill = 500;
	iAll = CountMoney(pcPeople);
	sCrime.uiWho = pcPeople->GetGang(0)->uiLeader;
	psPerson->uiScales = SetScaleSide(psPerson->uiScales, PSC_Honest, SS_Second);
	if (pcPeople->AskProtection(&sCrime))		//The keeper may have run.
	{
		AssertInt(1, psShop->uiPaid);
		AssertTrue(pcPeople->GetGang(0)->iMoney > iGang);
		AssertTrue(pcPeople->GetMoney()->GetPlace(uiShop)->iTill < 500);
		AssertInt((int)iAll, (int)CountMoney(pcPeople));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They go round by themselves, only to shops on their own streets, and no child's ever along.
//
//////////////////////////////////////////////////////////////////////////
static void TestRounds(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SCrime*					psCrime;
	SProtected*				psShop;
	uint16					uiShop;
	size					ui;
	int32					iMinute;
	int32					iShops;
	int32					iPaid;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 10 * 60, PROTECTION_TEST_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	iWrong = 0;
	for (iMinute = 0; iMinute < 9 * 60; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (ui = 0; ui < pcPeople->NumCrimes(); ui++)
		{
			psCrime = pcPeople->GetCrime(ui);
			if (psCrime->uiKind == CRM_Protection)
			{
				iWrong += (pcPeople->GetGangOf(psCrime->uiWho) == pcPeople->GetGangAt(pcPeople->GetParts()->pcHomes->GetShopDoor(psCrime->uiWhat))) ? 0 : 1;
				iWrong += ((psCrime->uiWith == BEHAVIOUR_NONE) || (pcPeople->GetGangOf(psCrime->uiWith) == pcPeople->GetGangOf(psCrime->uiWho))) ? 0 : 1;
				iWrong += (pcPeople->GetCreature(psCrime->uiWho)->uiAge == CAG_Grown) ? 0 : 1;
			}
		}
	}
	iShops = 0;
	iPaid = 0;
	for (uiShop = (uint16)pcPeople->GetParts()->pcHomes->NumDwellings(); uiShop < pcPeople->GetParts()->pcHomes->NumAreas(); uiShop++)
	{
		psShop = pcPeople->FindProtected(uiShop);
		iShops += (psShop != NULL) ? 1 : 0;
		iPaid += (psShop != NULL) ? psShop->uiPaid : 0;
	}
	gcLogger.Info2("In a day ", IntToString(iShops), " shops were asked for money, and ", IntToString(iPaid), " paid", NULL);
	AssertInt(0, iWrong);
	AssertTrue(iShops >= PROTECTION_TEST_SHOPS);
	AssertTrue(iPaid * 2 > iShops);
	pSimulation = NULL;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 13 * 60, PROTECTION_TEST_PEOPLE);
	TickMinutes(&pSimulation, 30);
	TestRefuses(pSimulation->GetBehaviour());
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityProtection(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(5, 192, 192);
	TestRounds(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}
