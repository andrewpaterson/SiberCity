#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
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
		if ((pcPeople->GetParts()->pcHomes->GetArea(uiShop)->uiArea == HA_Shop) && (pcPeople->GetOwning()->GetOfArea(uiShop).uiKind == OW_Person) && !pcPeople->GetBusinesses()->IsShut(uiShop) && (pcPeople->FindKeeper(psCrime, &bGuard) != BEHAVIOUR_NONE))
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
	for (ui = 0; ui < pcPeople->GetCases()->Num(); ui++)
	{
		iCases += (pcPeople->GetCases()->Get(ui)->uiKind == CK_Protection) ? 1 : 0;
	}
	return iCases;
}


//////////////////////////////////////////////////////////////////////////
//
// That shop's counters and rooms look smashed if it is, and no other's do.
//
//////////////////////////////////////////////////////////////////////////
static void CheckSmashed(CCityBehaviour* pcPeople, uint16 uiShop, bool bSmashed)
{
	CHomeThings*	pcThings;
	CCityRooms*		pcRooms;
	uint16			uiHome;
	uint16			uiRoom;
	size			ui;
	int32			iWrong;
	int32			iRooms;

	AssertTrue(pcPeople->GetProtection()->IsShopSmashed(uiShop) == bSmashed);
	pcThings = pcPeople->GetHomeThings();
	pcRooms = pcPeople->GetParts()->pcCity->GetRooms();
	iWrong = 0;
	for (ui = 0; ui < pcThings->NumCounters(); ui++)
	{
		iWrong += (((pcThings->GetCounter(ui)->psProp->uiState & PROP_BROKEN) != 0) != pcPeople->GetProtection()->IsShopSmashed(pcThings->GetCounterArea(ui))) ? 1 : 0;
	}
	AssertTrue(pcThings->NumCounters() > 0);
	iRooms = 0;
	for (uiRoom = 0; uiRoom < pcRooms->NumRooms(); uiRoom++)
	{
		uiHome = pcRooms->GetRoom(uiRoom)->uiHome;
		if ((uiHome != CITY_NONE) && (pcPeople->GetParts()->pcHomes->GetAreaOf(uiHome) == uiShop))
		{
			iRooms++;
			iWrong += (pcPeople->GetProtection()->IsRoomSmashed(uiRoom) != bSmashed) ? 1 : 0;
		}
	}
	AssertTrue(iRooms > 0);
	AssertInt(0, iWrong);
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
	uint16		uiKeeper;
	int64		iAll;
	int32		iGang;
	bool		bGuard;

	sCrime.Init(CRM_Protection);
	uiShop = FindOwnedShop(pcPeople, &sCrime);
	sCrime.uiWho = (pcPeople->GetGangs()->Num() > 0) ? pcPeople->GetGangs()->Get(0)->uiLeader : (uint16)BEHAVIOUR_NONE;
	AssertTrue((uiShop != BEHAVIOUR_NONE) && (sCrime.uiWho != BEHAVIOUR_NONE));
	if ((uiShop == BEHAVIOUR_NONE) || (sCrime.uiWho == BEHAVIOUR_NONE))
	{
		return;
	}
	sCrime.uiWhat = uiShop;
	uiOwner = pcPeople->GetOwning()->GetOfArea(uiShop).uiWhich;
	psOwner = pcPeople->GetCreature(uiOwner);
	psPerson = pcPeople->GetPerson(uiOwner);
	psOwner->uiScales = SetScaleSide(psOwner->uiScales, CSC_Bold, SS_First);
	psPerson->uiScales = SetScaleSide(psPerson->uiScales, PSC_Honest, SS_First);
	uiKeeper = pcPeople->FindKeeper(&sCrime, &bGuard);		//Not always the owner, and only an honest one tells the police.
	pcPeople->GetPerson(uiKeeper)->uiScales = SetScaleSide(pcPeople->GetPerson(uiKeeper)->uiScales, PSC_Honest, SS_First);
	pcPeople->GetMoney()->GetPlace(uiShop)->iTill = 1000;
	psShop = pcPeople->GetProtection()->FindProtected(uiShop);
	if (psShop != NULL)
	{
		psShop->Init(uiShop);
	}
	AssertTrue(pcPeople->GetProtection()->WontPayGang(uiShop));
	iGang = pcPeople->GetGangs()->Get(0)->iMoney;

	AssertTrue(pcPeople->GetCrimes()->AskProtection(&sCrime));
	psShop = pcPeople->GetProtection()->FindProtected(uiShop);
	AssertInt(1, psShop->uiRefused);
	AssertFalse(pcPeople->GetProtection()->IsSmashedLately(psShop));
	CheckSmashed(pcPeople, uiShop, false);
	AssertInt(1000, pcPeople->GetMoney()->GetPlace(uiShop)->iTill);
	AssertInt(0, CountShopCases(pcPeople));

	AssertTrue(pcPeople->GetCrimes()->AskProtection(&sCrime));
	AssertTrue(pcPeople->GetProtection()->IsSmashedLately(psShop));
	CheckSmashed(pcPeople, uiShop, true);
	psShop->uiSmashed = (uint16)(psShop->uiSmashed - 7);
	pcPeople->GetProtection()->ShowSmashed();
	CheckSmashed(pcPeople, uiShop, false);		//It's been put right.
	psShop->uiSmashed = (uint16)(psShop->uiSmashed + 7);
	pcPeople->GetProtection()->ShowSmashed();
	CheckSmashed(pcPeople, uiShop, true);
	AssertTrue(pcPeople->GetMoney()->GetPlace(uiShop)->iTill < 1000);
	AssertInt(1, CountShopCases(pcPeople));
	AssertInt(iGang, pcPeople->GetGangs()->Get(0)->iMoney);

	psShop->uiPays = 0;
	AssertTrue(pcPeople->GetCrimes()->AskProtection(&sCrime));
	AssertFalse(pcPeople->GetProtection()->WontPayGang(uiShop));
	AssertInt(0, psShop->uiPaid);

	pcPeople->GetMoney()->GetPlace(uiShop)->iTill = 500;
	iAll = CountMoney(pcPeople);
	sCrime.uiWho = pcPeople->GetGangs()->Get(0)->uiLeader;
	psPerson->uiScales = SetScaleSide(psPerson->uiScales, PSC_Honest, SS_Second);
	if (pcPeople->GetCrimes()->AskProtection(&sCrime))		//The keeper may have run.
	{
		AssertInt(1, psShop->uiPaid);
		AssertTrue(pcPeople->GetGangs()->Get(0)->iMoney > iGang);
		AssertTrue(pcPeople->GetMoney()->GetPlace(uiShop)->iTill < 500);
		AssertInt((int)iAll, (int)CountMoney(pcPeople));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They go round by themselves, only to shops on their own streets, and no child's ever along.
//
//////////////////////////////////////////////////////////////////////////
static void TestRounds(CCity* pcCity)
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

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 10 * 60, PROTECTION_TEST_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	iWrong = 0;
	for (iMinute = 0; iMinute < 9 * 60; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (ui = 0; ui < pcPeople->GetCrimes()->Num(); ui++)
		{
			psCrime = pcPeople->GetCrimes()->Get(ui);
			if (psCrime->uiKind == CRM_Protection)
			{
				iWrong += (pcPeople->GetGangs()->GetOf(psCrime->uiWho) == pcPeople->GetGangs()->GetAt(pcPeople->GetParts()->pcHomes->GetShopDoor(psCrime->uiWhat))) ? 0 : 1;
				iWrong += ((psCrime->uiWith == BEHAVIOUR_NONE) || (pcPeople->GetGangs()->GetOf(psCrime->uiWith) == pcPeople->GetGangs()->GetOf(psCrime->uiWho))) ? 0 : 1;
				iWrong += (pcPeople->GetCreature(psCrime->uiWho)->uiAge == CAG_Grown) ? 0 : 1;
			}
		}
	}
	iShops = 0;
	iPaid = 0;
	for (uiShop = (uint16)pcPeople->GetParts()->pcHomes->NumDwellings(); uiShop < pcPeople->GetParts()->pcHomes->NumAreas(); uiShop++)
	{
		psShop = pcPeople->GetProtection()->FindProtected(uiShop);
		iShops += (psShop != NULL) ? 1 : 0;
		iPaid += (psShop != NULL) ? psShop->uiPaid : 0;
	}
	gcLogger.Info2("In a day ", IntToString(iShops), " shops were asked for money, and ", IntToString(iPaid), " paid", NULL);
	AssertInt(0, iWrong);
	AssertTrue(iShops >= PROTECTION_TEST_SHOPS);
	AssertTrue(iPaid * 2 > iShops);
	pSimulation = NULL;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 13 * 60, PROTECTION_TEST_PEOPLE);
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
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 5, 192, 192);
	TestRounds(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
