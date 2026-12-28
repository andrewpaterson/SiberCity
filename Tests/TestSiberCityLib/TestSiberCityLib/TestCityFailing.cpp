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
#include "SiberCityLib/ShopTables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_FAILING_PEOPLE	1600
#define TEST_FAILING_OWED	5000
#define TEST_FAILING_WEEKS	6


//////////////////////////////////////////////////////////////////////////
//
// All that everybody and every business has, but for what's come from outside the city.
//
//////////////////////////////////////////////////////////////////////////
static int64 CountMoney(CCityBehaviour* pcPeople)
{
	SCityPurse*	psCity;
	uint16		ui;
	int64		iMoney;

	psCity = pcPeople->GetMoney()->GetCity();
	iMoney = (int64)pcPeople->GetMoney()->GetInBusiness() + psCity->iToAway - psCity->iFromAway;
	for (ui = 0; ui < pcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		iMoney += pcPeople->GetHouseholds()->Get(ui)->iMoney;
	}
	return iMoney;
}


//////////////////////////////////////////////////////////////////////////
//
// A shop that isn't a stall, that's one person's and has somebody at work.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindSmallShop(CCityBehaviour* pcPeople)
{
	CCityHomes*	pcHomes;
	SPost*		psPost;
	uint16		ui;

	pcHomes = pcPeople->GetParts()->pcHomes;
	for (ui = 0; ui < pcPeople->NumPosts(); ui++)
	{
		psPost = pcPeople->GetPost(ui);
		if ((psPost->uiWho != BEHAVIOUR_NONE) && (psPost->uiWage != 0) && (psPost->uiWorkplace != BEHAVIOUR_NONE) && (pcHomes->GetArea(psPost->uiWorkplace)->uiArea == HA_Shop) &&
			!pcHomes->IsStall(psPost->uiWorkplace) && (pcPeople->GetOwnerOfArea(psPost->uiWorkplace).uiKind == OW_Person))
		{
			return psPost->uiWorkplace;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static size CountStaff(CCityBehaviour* pcPeople, uint16 uiArea)
{
	uint16	ui;
	size	uiStaff;

	uiStaff = 0;
	for (ui = 0; ui < pcPeople->NumPosts(); ui++)
	{
		uiStaff += ((pcPeople->GetPost(ui)->uiWorkplace == uiArea) && (pcPeople->GetPost(ui)->uiWho != BEHAVIOUR_NONE)) ? 1 : 0;
	}
	return uiStaff;
}


//////////////////////////////////////////////////////////////////////////
//
// There are some, each is shown by a corporation, and what they pay is somebody's in the city.
//
//////////////////////////////////////////////////////////////////////////
static void TestAdvertising(CCityBehaviour* pcPeople)
{
	SInt32Vec2	sCell;
	int64		iAll;
	uint16		uiCorporation;

	AssertTrue(pcPeople->NumBoards() > 0);
	sCell.Init(20, 30);
	uiCorporation = pcPeople->GetAdvertiser(sCell);
	AssertTrue(uiCorporation < pcPeople->GetMoney()->NumCorporations());
	AssertInt(uiCorporation, pcPeople->GetAdvertiser(sCell));
	AssertInt(0, pcPeople->GetBoardPrice(PR_AirConditioner));
	AssertTrue(pcPeople->GetBoardPrice(PR_BigScreen) > pcPeople->GetBoardPrice(PR_Billboard));
	AssertInt(0, pcPeople->GetBoardPrice(PR_BigScreen + 1));

	iAll = CountMoney(pcPeople);
	pcPeople->PassAdvertising();
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
}


//////////////////////////////////////////////////////////////////////////
//
// It goes on for two weeks, and in the third it shuts and nobody has work there, nor can they get any.  A good week in between
// begins the count again.
//
//////////////////////////////////////////////////////////////////////////
static uint16 TestShopFails(CCityBehaviour* pcPeople)
{
	SPlaceBook*	psBook;
	uint16		uiArea;
	uint16		uiOwner;
	uint16		uiPost;
	int64		iAll;
	size		uiWeek;

	uiArea = FindSmallShop(pcPeople);
	AssertTrue(uiArea != BEHAVIOUR_NONE);
	psBook = pcPeople->GetMoney()->GetPlace(uiArea);
	uiOwner = pcPeople->GetOwnerOfArea(uiArea).uiWhich;
	psBook->iTill = -TEST_FAILING_OWED;
	pcPeople->PassBusinesses();
	AssertInt(1, psBook->uiShort);
	psBook->iTill = 0;
	pcPeople->PassBusinesses();
	AssertInt(0, psBook->uiShort);

	psBook->iTill = -TEST_FAILING_OWED;
	iAll = CountMoney(pcPeople);
	for (uiWeek = 0; uiWeek < 2; uiWeek++)
	{
		pcPeople->PassBusinesses();
		AssertFalse(pcPeople->IsShutDown(uiArea));
		AssertTrue(CountStaff(pcPeople, uiArea) > 0);
	}
	pcPeople->PassBusinesses();
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	AssertTrue(pcPeople->IsShutDown(uiArea));
	AssertInt(0, (int)CountStaff(pcPeople, uiArea));
	AssertInt(BEHAVIOUR_NONE, pcPeople->GetPerson(uiOwner)->uiPost);
	AssertFalse(IsSameOwner(pcPeople->GetOwnerOfArea(uiArea), MakeOwner(OW_Person, uiOwner)));
	AssertInt(0, psBook->iTill);
	for (uiPost = 0; uiPost < pcPeople->NumPosts(); uiPost++)
	{
		if (pcPeople->GetPost(uiPost)->uiWorkplace == uiArea)
		{
			AssertFalse(pcPeople->MayTakePost(uiOwner, uiPost));
		}
	}
	return uiArea;
}


//////////////////////////////////////////////////////////////////////////
//
// With no money about nobody does.  Somebody with some takes it over with a loan and works there, and has paid it back in the end.
//
//////////////////////////////////////////////////////////////////////////
static void TestShopTaken(CCityBehaviour* pcPeople, uint16 uiArea)
{
	CHouseholds*			pcHouseholds;
	SPlaceBook*				psBook;
	SOwner					sOwner;
	CArrayTemplate<int32>	aiMoney;
	uint16					ui;
	int64					iAll;
	int32					iLoan;

	pcHouseholds = pcPeople->GetHouseholds();
	psBook = pcPeople->GetMoney()->GetPlace(uiArea);
	aiMoney.Init();
	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		aiMoney.Add(&pcHouseholds->Get(ui)->iMoney);
		pcHouseholds->Get(ui)->iMoney = 0;
	}
	AssertFalse(pcPeople->FindTaker(uiArea));
	AssertTrue(pcPeople->IsShutDown(uiArea));

	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		pcHouseholds->Get(ui)->iMoney = pcPeople->GetPlacePrice(uiArea) / 2 + ((pcHouseholds->Get(ui)->uiDwelling != BEHAVIOUR_NONE) ? 4 * pcHouseholds->GetWeeksCost(ui) : 0);
	}
	iAll = CountMoney(pcPeople);
	AssertTrue(pcPeople->FindTaker(uiArea));
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	AssertFalse(pcPeople->IsShutDown(uiArea));
	sOwner = pcPeople->GetOwnerOfArea(uiArea);
	AssertInt(OW_Person, sOwner.uiKind);
	AssertInt(uiArea, pcPeople->GetPost(pcPeople->GetPerson(sOwner.uiWhich)->uiPost)->uiWorkplace);
	AssertInt(1, (int)CountStaff(pcPeople, uiArea));
	AssertTrue(psBook->iTill > 0);
	AssertTrue(psBook->iLoan > pcPeople->GetPlacePrice(uiArea) / 3);

	iLoan = psBook->iLoan;
	pcPeople->PassBusinesses();
	AssertInt(iLoan - psBook->uiLoanWeek, psBook->iLoan);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	psBook->iLoan = 10;
	pcPeople->PassBusinesses();
	AssertInt(0, psBook->iLoan);

	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		pcHouseholds->Get(ui)->iMoney = *aiMoney.Get(ui);
	}
	aiMoney.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// After four weeks of owing, all that it has is another's, with everybody who works there.  It isn't picked for anything again, and the
// last that's left is never sold.
//
//////////////////////////////////////////////////////////////////////////
static void TestCorporationFails(CCityBehaviour* pcPeople)
{
	CCityOwners*	pcOwners;
	CCityMoney*		pcMoney;
	SOwner			sOwner;
	uint16			uiArea;
	uint16			uiFailed;
	uint16			uiWho;
	uint16			ui;
	size			uiStaff;
	size			uiLeft;
	int64			iAll;

	pcOwners = pcPeople->GetOwners();
	pcMoney = pcPeople->GetMoney();
	uiFailed = 0;
	uiWho = pcOwners->GetCorporation(uiFailed)->uiOwner;
	uiArea = (uint16)pcPeople->GetParts()->pcHomes->NumDwellings();
	while (!IsSameOwner(pcPeople->GetOwnerOfArea(uiArea), MakeOwner(OW_Corporation, uiFailed)) || (CountStaff(pcPeople, uiArea) == 0))
	{
		uiArea++;
	}
	uiStaff = CountStaff(pcPeople, uiArea);
	pcMoney->GetCorporation(uiFailed)->iMoney = -TEST_FAILING_OWED;
	iAll = CountMoney(pcPeople);
	for (ui = 0; ui < 3; ui++)
	{
		pcPeople->PassBusinesses();
		AssertInt(0, pcOwners->GetCorporation(uiFailed)->uiFailed);
	}
	pcPeople->PassBusinesses();
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	AssertInt(1, pcOwners->GetCorporation(uiFailed)->uiFailed);
	AssertInt(0, pcMoney->GetCorporation(uiFailed)->iMoney);
	sOwner = pcPeople->GetOwnerOfArea(uiArea);
	AssertInt(OW_Corporation, sOwner.uiKind);
	AssertTrue(sOwner.uiWhich != uiFailed);
	AssertInt((int)uiStaff, (int)CountStaff(pcPeople, uiArea));
	AssertTrue(pcOwners->FindCorporationOf(uiWho) != uiFailed);
	for (ui = 0; ui < pcOwners->NumLots(); ui++)
	{
		AssertFalse(IsSameOwner(pcOwners->GetOfLot(ui), MakeOwner(OW_Corporation, uiFailed)));
		AssertTrue(pcOwners->PickCorporation(ui * 7919) != uiFailed);
	}

	for (ui = 0; ui < pcMoney->NumCorporations(); ui++)
	{
		pcMoney->GetCorporation(ui)->iMoney = -TEST_FAILING_OWED;
	}
	for (ui = 0; ui < TEST_FAILING_WEEKS; ui++)
	{
		pcPeople->PassBusinesses();
	}
	uiLeft = 0;
	for (ui = 0; ui < pcMoney->NumCorporations(); ui++)
	{
		uiLeft += (pcOwners->GetCorporation(ui)->uiFailed == 0) ? 1 : 0;
	}
	AssertInt(1, (int)uiLeft);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityFailing(void)
{
	Ptr<CCitySimulation>	pSimulation;
	STestCity				sCity;
	uint16					uiArea;

	BeginTests();
	ObjectsInit();
	InitTestCity(&sCity, 4, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&sCity.cMaker, 8 * 60, (size)TEST_FAILING_PEOPLE);

	TestAdvertising(pSimulation->GetBehaviour());
	uiArea = TestShopFails(pSimulation->GetBehaviour());
	TestShopTaken(pSimulation->GetBehaviour(), uiArea);
	TestCorporationFails(pSimulation->GetBehaviour());
	pSimulation = NULL;

	KillTestCity(&sCity);
	ObjectsKill(false);
	TestStatistics();
}
