/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityMoney.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_MONEY_PEOPLE	1600
#define TEST_MONEY_DAYS		8		//The books are closed on the seventh night.
#define TEST_MONEY_SPENT	5000
#define TEST_MONEY_OWNERS	500			//What a shop's owner has.


//////////////////////////////////////////////////////////////////////////
//
// The first place of work of that kind of owner's that somebody works in, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindPlaceOf(CCityBehaviour* pcPeople, EOwner eOwner)
{
	SPost*	psPost;
	uint16	ui;

	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		if ((psPost->uiWho != BEHAVIOUR_NONE) && (psPost->uiWage != 0) && (psPost->uiWorkplace != BEHAVIOUR_NONE) && (pcPeople->GetOwning()->GetOfArea(psPost->uiWorkplace).uiKind == eOwner))
		{
			return psPost->uiWorkplace;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody pays or is paid is somebody else's, whoever it's with.
//
//////////////////////////////////////////////////////////////////////////
static void TestMoneyMoved(CCityBehaviour* pcPeople)
{
	CCityMoney*	pcMoney;
	SOwner		sOwner;
	uint16		uiArea;
	int64		iAll;
	int32		iBefore;
	int32		iTakings;
	int32		iCosts;

	pcMoney = pcPeople->GetMoney();
	iAll = CountMoney(pcPeople);

	uiArea = FindPlaceOf(pcPeople, OW_Person);
	sOwner = pcPeople->GetOwning()->GetOfArea(uiArea);
	iBefore = pcMoney->GetPlace(uiArea)->iTill;
	iTakings = pcMoney->GetPlace(uiArea)->iTakings;
	iCosts = pcMoney->GetPlace(uiArea)->iCosts;
	pcMoney->PayPlace(pcPeople, uiArea, 70);
	pcMoney->PayPlace(pcPeople, uiArea, -30);
	AssertInt(iBefore + 40, pcMoney->GetPlace(uiArea)->iTill);
	AssertInt(iTakings + 70, pcMoney->GetPlace(uiArea)->iTakings);
	AssertInt(iCosts + 30, pcMoney->GetPlace(uiArea)->iCosts);
	AssertInt((int)(iAll + 40), (int)CountMoney(pcPeople));
	pcMoney->PayPlace(pcPeople, uiArea, -40);

	uiArea = FindPlaceOf(pcPeople, OW_Corporation);
	sOwner = pcPeople->GetOwning()->GetOfArea(uiArea);
	iBefore = pcMoney->GetCorporation(sOwner.uiWhich)->iMoney;
	iTakings = pcMoney->GetPlace(uiArea)->iTakings;
	pcMoney->PayPlace(pcPeople, uiArea, 100);
	AssertInt(iBefore + 100, pcMoney->GetCorporation(sOwner.uiWhich)->iMoney);
	AssertInt(iTakings + 100, pcMoney->GetPlace(uiArea)->iTakings);
	AssertInt(0, pcMoney->GetPlace(uiArea)->iTill);
	pcMoney->PayPlace(pcPeople, uiArea, -100);

	iBefore = pcMoney->GetCity()->iMoney;
	pcPeople->MoneyMoved(0, 0, -25, MW_City);
	AssertInt(iBefore + 25, pcMoney->GetCity()->iMoney);
	pcPeople->MoneyMoved(0, 0, 25, MW_City);
	pcPeople->MoneyMoved(0, 0, -25, MW_Person);
	iBefore = pcMoney->GetCity()->aiPools[MP_Shops];
	pcPeople->MoneyMoved(0, 0, -25, MW_Shops);
	AssertInt(iBefore + 25, pcMoney->GetCity()->aiPools[MP_Shops]);
	pcPeople->MoneyMoved(0, 0, 25, MW_Shops);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever can't pay takes nobody on, and whoever's place it is can't be put out of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestMoneyHiring(CCityBehaviour* pcPeople)
{
	SPost*	psPost;
	uint16	uiWho;
	uint16	ui;
	int32	iMoney;
	int32	iMay;
	int32	iMayPoor;
	int32	iKeep;

	iMay = 0;
	iMayPoor = 0;
	uiWho = pcPeople->GetWork()->Get(0)->uiWho;
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		if ((psPost->uiWorkplace == BEHAVIOUR_NONE) || (psPost->uiWage == 0) || (pcPeople->GetOwning()->GetOfArea(psPost->uiWorkplace).uiKind != OW_City))
		{
			continue;
		}
		uiWho = (uiWho == BEHAVIOUR_NONE) ? psPost->uiWho : uiWho;
		if (uiWho == BEHAVIOUR_NONE)
		{
			continue;
		}
		iMoney = pcPeople->GetMoney()->GetCity()->iMoney;
		iMay += pcPeople->GetWork()->MayTake(uiWho, ui) ? 1 : 0;
		pcPeople->GetMoney()->GetCity()->iMoney = -1;
		iMayPoor += pcPeople->GetWork()->MayTake(uiWho, ui) ? 1 : 0;
		pcPeople->GetMoney()->GetCity()->iMoney = iMoney;
	}
	AssertTrue(iMay > 10);
	AssertInt(0, iMayPoor);

	iKeep = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetWork()->Keeps(uiWho))
		{
			iKeep++;
			AssertTrue(IsSameOwner(pcPeople->GetOwning()->GetOfArea(pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->uiWorkplace), MakeOwner(OW_Person, uiWho)));
		}
	}
	AssertTrue(iKeep > 20);
}


//////////////////////////////////////////////////////////////////////////
//
// How many places somebody's household has, all of which it's paid for.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountPlacesOf(CCityBehaviour* pcPeople, uint16 uiWho)
{
	SOwner	sOwner;
	uint16	ui;
	int32	iPlaces;

	iPlaces = 0;
	for (ui = 0; ui < pcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		sOwner = pcPeople->GetOwning()->GetOfArea(ui);
		iPlaces += ((sOwner.uiKind == OW_Person) && (pcPeople->GetPerson(sOwner.uiWhich)->uiHousehold == pcPeople->GetPerson(uiWho)->uiHousehold)) ? 1 : 0;
	}
	return iPlaces;
}


//////////////////////////////////////////////////////////////////////////
//
// How much a household has before any of it's plenty.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLivedOn(CCityBehaviour* pcPeople, uint16 uiHousehold) { return pcPeople->GetHouseholds()->Get(uiHousehold)->iMoney - pcPeople->GetHomes()->GetPlenty(uiHousehold); }


//////////////////////////////////////////////////////////////////////////
//
// The owner of a shop that's short puts in what they have, and what's more than it needs is half theirs.
//
//////////////////////////////////////////////////////////////////////////
static void TestMoneyOwners(CCityBehaviour* pcPeople)
{
	CCityMoney*	pcMoney;
	SPost*		psPost;
	SHousehold*	psHousehold;
	uint16		uiArea;
	uint16		uiOwner;
	uint16		ui;
	int64		iAll;
	int32		iBefore;

	pcMoney = pcPeople->GetMoney();
	uiArea = BEHAVIOUR_NONE;
	for (ui = 0; (ui < pcPeople->GetWork()->Num()) && (uiArea == BEHAVIOUR_NONE); ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		if ((psPost->uiWho != BEHAVIOUR_NONE) && (psPost->uiWage != 0) && (psPost->uiWorkplace != BEHAVIOUR_NONE) && (pcPeople->GetOwning()->GetOfArea(psPost->uiWorkplace).uiKind == OW_Person) &&
			(pcPeople->GetParts()->pcHomes->GetArea(psPost->uiWorkplace)->uiArea == HA_Shop) && (CountPlacesOf(pcPeople, pcPeople->GetOwning()->GetOfArea(psPost->uiWorkplace).uiWhich) == 1) &&
			(GetLivedOn(pcPeople, pcPeople->GetPerson(pcPeople->GetOwning()->GetOfArea(psPost->uiWorkplace).uiWhich)->uiHousehold) >= TEST_MONEY_OWNERS * 2))		//So there's no tax on what they have out of it.
		{
			uiArea = psPost->uiWorkplace;		//A works would sell to whoever's outside.
		}
	}
	AssertTrue(uiArea != BEHAVIOUR_NONE);
	if (uiArea == BEHAVIOUR_NONE)
	{
		return;
	}
	uiOwner = pcPeople->GetOwning()->GetOfArea(uiArea).uiWhich;
	psHousehold = pcPeople->GetHouseholdOf(uiOwner);
	psHousehold->iMoney = TEST_MONEY_OWNERS;
	pcMoney->GetCity()->aiPools[MP_Shops] = 0;		//Or some of that would be this shop's,
	pcMoney->GetPlace(uiArea)->iTakings = 0;		//and there'd be tax on this.
	pcMoney->PayPlace(pcPeople, uiArea, -pcMoney->GetPlace(uiArea)->iTill - 300);
	iAll = CountMoney(pcPeople);
	iBefore = psHousehold->iMoney;
	pcMoney->PassWeek(pcPeople);
	AssertInt(0, pcMoney->GetPlace(uiArea)->iTill);
	AssertInt(iBefore - 300, psHousehold->iMoney);
	AssertInt(0, pcMoney->GetPlace(uiArea)->iCosts);
	AssertTrue(pcMoney->GetPlace(uiArea)->iLast < 0);

	pcMoney->GetPlace(uiArea)->iTill += 1000;
	iAll += 1000;
	iBefore = psHousehold->iMoney;
	pcMoney->PassWeek(pcPeople);
	AssertInt(500, pcMoney->GetPlace(uiArea)->iTill);
	AssertInt(iBefore + 500, psHousehold->iMoney);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has plenty pays tax on what they have out of their shop, and whoever has little doesn't.  It's the city's then.
//
//////////////////////////////////////////////////////////////////////////
static void TestMoneyTaxed(CCityBehaviour* pcPeople)
{
	CCityMoney*	pcMoney;
	SHousehold*	psHousehold;
	SPlaceBook*	psBook;
	uint16		uiArea;
	int64		iAll;
	int32		iBefore;
	int32		iTax;

	pcMoney = pcPeople->GetMoney();
	for (uiArea = (uint16)pcPeople->GetParts()->pcHomes->NumDwellings(); (uiArea < pcPeople->GetParts()->pcHomes->NumAreas()) && ((pcPeople->GetOwning()->GetOfArea(uiArea).uiKind != OW_Person) || (CountPlacesOf(pcPeople, pcPeople->GetOwning()->GetOfArea(uiArea).uiWhich) != 1)); uiArea++)
	{
	}
	AssertTrue(uiArea < pcPeople->GetParts()->pcHomes->NumAreas());
	if (uiArea == pcPeople->GetParts()->pcHomes->NumAreas())
	{
		return;
	}
	psHousehold = pcPeople->GetHouseholdOf(pcPeople->GetOwning()->GetOfArea(uiArea).uiWhich);
	psBook = pcMoney->GetPlace(uiArea);
	iTax = pcMoney->GetCity()->uiTax;
	psBook->iTakings = 0;
	psBook->iCosts = 0;
	psBook->iTill = 2000;
	psHousehold->iMoney = TEST_MONEY_SPENT;
	iAll = CountMoney(pcPeople);
	iBefore = psHousehold->iMoney;
	pcMoney->PassWeek(pcPeople);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	AssertInt(iBefore + 2000 - psBook->iTill - (2000 - psBook->iTill) * iTax / 100, psHousehold->iMoney);

	psBook->iTill = 2000;
	psHousehold->iMoney = -TEST_MONEY_SPENT;
	iBefore = psHousehold->iMoney;
	iAll = CountMoney(pcPeople);
	pcMoney->PassWeek(pcPeople);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	AssertInt(iBefore + 2000 - psBook->iTill, psHousehold->iMoney);
	psHousehold->iMoney = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How the tax goes in a week when the city has iMoney, takes iTakings and pays iCosts.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetTaxAfter(CCityBehaviour* pcPeople, uint16 uiTax, int32 iMoney, int32 iTakings, int32 iCosts)
{
	SCityPurse	sWas;
	SCityPurse*	psCity;
	int32		iTax;

	psCity = pcPeople->GetMoney()->GetCity();
	sWas = *psCity;
	psCity->uiTax = uiTax;
	psCity->iMoney = iMoney;
	psCity->iTakings = iTakings;
	psCity->iCosts = iCosts;
	pcPeople->GetMoney()->SetTax();
	iTax = psCity->uiTax;
	*psCity = sWas;
	return iTax;
}


//////////////////////////////////////////////////////////////////////////
//
// It goes up when the city's poor and loses money, by more when that's a lot, and down when it has far too much.
//
//////////////////////////////////////////////////////////////////////////
static void TestMoneyTaxSet(CCityBehaviour* pcPeople)
{
	AssertInt(18, GetTaxAfter(pcPeople, 15, 100000, 50000, 100000));
	AssertInt(16, GetTaxAfter(pcPeople, 15, 100000, 98000, 100000));
	AssertInt(15, GetTaxAfter(pcPeople, 15, 100000, 102000, 100000));	//It pays its way again.
	AssertInt(15, GetTaxAfter(pcPeople, 15, 500000, 50000, 100000));	//It can live on what it has.
	AssertInt(25, GetTaxAfter(pcPeople, 24, -100000, 50000, 100000));
	AssertInt(12, GetTaxAfter(pcPeople, 15, 2000000, 200000, 100000));
	AssertInt(8, GetTaxAfter(pcPeople, 9, 2000000, 200000, 100000));
}


//////////////////////////////////////////////////////////////////////////
//
// A week goes by and none of it's lost or made.  The city has tax to live on, and works and offices are paid from inside the city and
// outside it.
//
//////////////////////////////////////////////////////////////////////////
static void TestMoneyWeek(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SCityPurse*				psCity;
	int64					iAll;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, (size)TEST_MONEY_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	psCity = pcPeople->GetMoney()->GetCity();
	AssertFalse(pcPeople->GetMoney()->HasWeekPassed());
	iAll = CountMoney(pcPeople);
	TickMinutes(&pSimulation, TEST_MONEY_DAYS * MINUTES_IN_DAY);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	AssertTrue(pcPeople->GetMoney()->HasWeekPassed());
	AssertTrue((psCity->iLastTakings > 0) && (psCity->iLastCosts > 0));
	AssertTrue((psCity->iLastLocal > 0) && (psCity->iLastAway > 0));
	AssertTrue((psCity->uiTax >= 8) && (psCity->uiTax <= 25));
	gcLogger.Info2("In a week the city took in ", IntToString(psCity->iLastTakings), " and paid out ", IntToString(psCity->iLastCosts), ".  Works and offices were paid ", IntToString(psCity->iLastLocal), " from inside it and ", IntToString(psCity->iLastAway), " from outside", NULL);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Those with plenty spend some of it each week, unless they're saving for a better home, and the rest none.
//
//////////////////////////////////////////////////////////////////////////
static void TestMoneyPlenty(CCityBehaviour* pcPeople)
{
	SHousehold*	psHousehold;
	SPerson*	psPerson;
	uint16		uiHousehold;
	int64		iAll;
	int32		iPool;

	for (uiHousehold = 0; (uiHousehold < pcPeople->GetHouseholds()->NumHouseholds()) && (pcPeople->GetCars()->IsFarToWork(uiHousehold) || (pcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling == BEHAVIOUR_NONE)); uiHousehold++)
	{
	}
	AssertTrue(uiHousehold < pcPeople->GetHouseholds()->NumHouseholds());
	if (uiHousehold == pcPeople->GetHouseholds()->NumHouseholds())
	{
		return;
	}
	psHousehold = pcPeople->GetHouseholds()->Get(uiHousehold);		//Who don't want a car.
	psPerson = pcPeople->GetPerson(psHousehold->uiFirst);
	psHousehold->iMoney = TEST_MONEY_SPENT;
	psPerson->uiScales = SetScaleSide(psPerson->uiScales, PSC_Thrifty, SS_First);
	if (pcPeople->GetHouseholds()->FindOnLadder(uiHousehold, true) != BEHAVIOUR_NONE)
	{
		AssertTrue(pcPeople->GetHomes()->IsSavingFor(uiHousehold));
		pcPeople->GetHomes()->LiveWell(uiHousehold);
		AssertInt(TEST_MONEY_SPENT, psHousehold->iMoney);
	}
	psPerson->uiScales = SetScaleSide(psPerson->uiScales, PSC_Thrifty, SS_Second);
	AssertFalse(pcPeople->GetHomes()->IsSavingFor(uiHousehold));
	psHousehold->iMoney = 0;
	iPool = pcPeople->GetMoney()->GetCity()->aiPools[MP_Shops];
	pcPeople->GetHomes()->LiveWell(uiHousehold);
	AssertInt(0, psHousehold->iMoney);
	psHousehold->iMoney = TEST_MONEY_SPENT;
	iAll = CountMoney(pcPeople);
	pcPeople->GetHomes()->LiveWell(uiHousehold);
	AssertTrue((psHousehold->iMoney < TEST_MONEY_SPENT) && (psHousehold->iMoney > TEST_MONEY_SPENT / 2));
	AssertInt(iPool + TEST_MONEY_SPENT - psHousehold->iMoney, pcPeople->GetMoney()->GetCity()->aiPools[MP_Shops]);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody with enough for the deposit buys a home that's empty, and the bank lends them the rest.  They pay some of it back, and it's
// theirs until they sell it.  All of that's somebody else's money.
//
//////////////////////////////////////////////////////////////////////////
static void TestMoneyHomes(CCityBehaviour* pcPeople)
{
	CHouseholds*	pcHouseholds;
	SHousehold*		psHousehold;
	uint16			uiHousehold;
	uint16			uiHome;
	int64			iAll;
	int32			iPrice;
	int32			iLoan;
	int32			iBefore;
	int32			iOnLoan;
	int32			iOwned;

	pcHouseholds = pcPeople->GetHouseholds();
	iOwned = 0;
	iOnLoan = 0;
	for (uiHousehold = 0; uiHousehold < pcHouseholds->NumHouseholds(); uiHousehold++)
	{
		psHousehold = pcHouseholds->Get(uiHousehold);
		if ((psHousehold->uiDwelling != BEHAVIOUR_NONE) && (pcHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice > 0))
		{
			iPrice = pcHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice;
			AssertTrue((psHousehold->iLoan >= 0) && (psHousehold->iLoan < iPrice));
			AssertInt(OW_Household, pcPeople->GetOwning()->GetOfArea(psHousehold->uiDwelling).uiKind);
			iOwned++;
			iOnLoan += (psHousehold->iLoan > 0) ? 1 : 0;
		}
		else
		{
			AssertInt(0, psHousehold->iLoan);
		}
	}
	gcLogger.Info2("Of ", IntToString(pcHouseholds->NumHouseholds()), " households ", IntToString(iOwned), " own their home, and ", IntToString(iOnLoan), " of them still pay for it", NULL);
	AssertTrue((iOnLoan > 0) && (iOnLoan < iOwned));

	for (uiHome = 0; (uiHome < pcHouseholds->NumDwellings()) && ((pcHouseholds->GetDwelling(uiHome)->iPrice == 0) || (pcHouseholds->GetDwelling(uiHome)->uiHousehold != BEHAVIOUR_NONE)); uiHome++)
	{
	}
	AssertTrue(uiHome < pcHouseholds->NumDwellings());
	if (uiHome == pcHouseholds->NumDwellings())
	{
		return;
	}
	for (uiHousehold = 0; (uiHousehold < pcHouseholds->NumHouseholds()) && ((pcHouseholds->Get(uiHousehold)->uiDwelling == BEHAVIOUR_NONE) || (pcHouseholds->GetDwelling(pcHouseholds->Get(uiHousehold)->uiDwelling)->iPrice != 0)); uiHousehold++)
	{
	}
	AssertTrue(uiHousehold < pcHouseholds->NumHouseholds());
	if (uiHousehold == pcHouseholds->NumHouseholds())
	{
		return;
	}
	psHousehold = pcHouseholds->Get(uiHousehold);
	iPrice = pcHouseholds->GetDwelling(uiHome)->iPrice;
	AssertInt(OW_Corporation, pcPeople->GetOwning()->GetOfArea(uiHome).uiKind);
	psHousehold->iMoney = pcHouseholds->GetDeposit(uiHome) / 2;
	AssertFalse(pcPeople->GetHomes()->Buy(uiHousehold, uiHome));
	AssertInt(pcHouseholds->GetDeposit(uiHome) / 2, psHousehold->iMoney);

	psHousehold->iMoney = pcHouseholds->GetDeposit(uiHome) + (int32)pcHouseholds->GetDwelling(uiHome)->uiRent * 4;
	iAll = CountMoney(pcPeople);
	AssertTrue(pcPeople->GetHomes()->Buy(uiHousehold, uiHome));
	pcHouseholds->Move(uiHousehold, uiHome);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	AssertTrue((psHousehold->iMoney >= 0) && (psHousehold->iMoney < iPrice / 4));
	iLoan = psHousehold->iLoan;
	AssertTrue((iLoan > iPrice / 2) && (iLoan < iPrice));
	AssertTrue(IsSameOwner(pcPeople->GetOwning()->GetOfArea(uiHome), MakeOwner(OW_Household, uiHousehold)));
	AssertInt(pcHouseholds->GetDwelling(uiHome)->uiRent + psHousehold->uiLoanWeek, pcHouseholds->GetWeeksCost(uiHousehold));

	psHousehold->iMoney = psHousehold->uiLoanWeek * 2;
	iAll = CountMoney(pcPeople);
	iBefore = psHousehold->iMoney;
	AssertTrue(pcHouseholds->PayLoan(uiHousehold));
	pcPeople->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, psHousehold->iMoney - iBefore, MW_Bank);
	AssertInt(iLoan - psHousehold->uiLoanWeek, psHousehold->iLoan);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	iLoan = psHousehold->iLoan;

	psHousehold->iMoney = 0;
	iAll = CountMoney(pcPeople);
	AssertTrue(pcHouseholds->PayLoan(uiHousehold));
	AssertTrue(pcHouseholds->PayLoan(uiHousehold));
	AssertTrue(pcHouseholds->PayLoan(uiHousehold));
	AssertFalse(pcHouseholds->PayLoan(uiHousehold));
	pcPeople->GetHomes()->Sell(uiHousehold);
	AssertInt(iPrice - iLoan, psHousehold->iMoney);
	AssertInt(0, psHousehold->iLoan);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityMoney(void)
{
	Ptr<CCitySimulation>	pSimulation;
	STestCity				sCity;

	BeginTests();
	ObjectsInit();
	InitTestCity(&sCity, 8, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&sCity.cCity, 8 * 60, (size)TEST_MONEY_PEOPLE);

	TestMoneyMoved(pSimulation->GetBehaviour());
	TestMoneyHiring(pSimulation->GetBehaviour());
	TestMoneyPlenty(pSimulation->GetBehaviour());
	TestMoneyOwners(pSimulation->GetBehaviour());
	TestMoneyHomes(pSimulation->GetBehaviour());
	TestMoneyTaxed(pSimulation->GetBehaviour());
	TestMoneyTaxSet(pSimulation->GetBehaviour());
	pSimulation = NULL;
	TestMoneyWeek(&sCity.cCity);

	KillTestCity(&sCity);
	ObjectsKill(false);
	TestStatistics();
}
