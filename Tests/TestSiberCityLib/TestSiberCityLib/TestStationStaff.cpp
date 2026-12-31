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
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMoney.h"
#include "SiberCityLib/CityRailway.h"
#include "SiberCityLib/CityRides.h"
#include "SiberCityLib/PeopleShown.h"
#include "SiberCityLib/PersonCard.h"
#include "SiberCityLib/WorkTables.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_STAFF_BEGINS	(21 * 60)
#define TEST_STAFF_ENDS		(23 * 60 + 30)
#define TEST_STAFF_DOWN		29				//Minutes by which they're off the platform and the stairs.


//Those who work at the stations, at one time.
struct STestStaff
{
	int32	iDue;		//How many ought to be there,
	int32	iSell;		//and do.
	int32	iInBooth;	//Of those who sell, how many are seen in a ticket booth.
	int32	iUp;		//Up on their platform.
	int32	iWrong;		//Up on another's, or in the air.
};


//////////////////////////////////////////////////////////////////////////
//
// Two of each kind of work for every platform that can be got to, in two shifts, five days a week, with somebody at each station every day.
//
//////////////////////////////////////////////////////////////////////////
static void TestStationPosts(CCityBehaviour* pcPeople)
{
	CCityRides*	pcRides;
	SPost*		psPost;
	int32		iPlatforms;
	int32		aiPosts[2];
	int32		iDay;
	int32		iDays;
	int32		iSame;
	uint32		uiSpot;
	uint8		uiAlways;
	uint16		ui;
	size		uiStop;
	size		uiOther;
	CArrayTemplate<uint32>	auiBooths;		//Each ticket seller's.

	pcRides = pcPeople->GetParts()->pcRoutes->GetRides();
	iPlatforms = 0;
	for (uiStop = 0; uiStop < pcRides->GetStops()->NumStops(); uiStop++)
	{
		iPlatforms += ((pcRides->GetStops()->Get(uiStop)->uiPlatform != 0) && (pcRides->GetStops()->Get(uiStop)->uiFeet > 0)) ? 1 : 0;
	}
	AssertTrue(iPlatforms > 0);
	auiBooths.Init();
	aiPosts[0] = 0;
	aiPosts[1] = 0;
	uiAlways = 0;
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		if (!IsStationTask(psPost->uiTask))
		{
			continue;
		}
		aiPosts[(psPost->uiTask == PTA_MindPlatform) ? 1 : 0]++;
		iDays = 0;
		for (iDay = 0; iDay < 7; iDay++)
		{
			iDays += ((psPost->sHours.uiDays >> iDay) & 1);
		}
		AssertInt(5, iDays);
		AssertInt(9 * 60 + 30, psPost->sHours.uiTo - psPost->sHours.uiFrom);
		AssertTrue(psPost->uiWage > 0);
		uiAlways |= psPost->sHours.uiDays;
		uiSpot = pcPeople->GetWork()->GetSpotOf(ui);
		AssertTrue((psPost->uiTask == PTA_SellTickets) == (uiSpot != HOME_SPOTS_NONE));		//Every platform of this city has a booth.
		if (uiSpot != HOME_SPOTS_NONE)
		{
			AssertInt(PR_TicketBooth, pcPeople->GetSpot(uiSpot)->uiProp);
			AssertTrue(pcPeople->GetSpot(uiSpot)->sPlace.Is(psPost->sPlace));
			AssertInt(CITY_NONE, pcPeople->GetLotOfPost(ui));
			auiBooths.Add(&uiSpot);
		}
		AssertString((psPost->uiTask == PTA_MindPlatform) ? "a platform attendant" : "a ticket seller", pcPeople->GetWorkOf(ui)->szName);
	}
	AssertInt(0x7f, uiAlways);
	AssertInt(2 * iPlatforms, aiPosts[0]);
	iSame = 0;
	for (uiStop = 0; uiStop < auiBooths.NumElements(); uiStop++)
	{
		for (uiOther = 0; uiOther < uiStop; uiOther++)
		{
			iSame += (*auiBooths.Get(uiStop) == *auiBooths.Get(uiOther)) ? 1 : 0;
		}
	}
	AssertInt(iPlatforms, iSame);		//Only a platform's two shifts share one.
	auiBooths.Kill();
	AssertInt(2 * iPlatforms, aiPosts[1]);
	AssertSize((size)aiPosts[1], pcPeople->GetStaff()->NumDuties());
}


//////////////////////////////////////////////////////////////////////////
//
// What they're all at now.
//
//////////////////////////////////////////////////////////////////////////
static STestStaff CountStaff(CCityBehaviour* pcPeople)
{
	STestStaff		sStaff;
	CCityWalkers*	pcWalkers;
	SStationDuty*	psDuty;
	SPost*			psPost;
	SInt32Vec3		sPlace;
	SRideStop*		psStop;
	SRoomSpot*		psSpot;
	SPersonShown	sShown;
	uint16			ui;
	size			uiDuty;

	memset(&sStaff, 0, sizeof(STestStaff));
	pcWalkers = pcPeople->GetWalkers();
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		if (!IsStationTask(psPost->uiTask) || (psPost->uiWho == BEHAVIOUR_NONE))
		{
			continue;
		}
		sStaff.iDue += pcPeople->GetWork()->IsDue(psPost->uiWho, 0) ? 1 : 0;
		sStaff.iSell += ((psPost->uiTask == PTA_SellTickets) && (pcPeople->GetTaskOf(psPost->uiWho) == PTA_SellTickets) && !pcPeople->IsGoing(psPost->uiWho)) ? 1 : 0;
		if ((psPost->uiTask == PTA_SellTickets) && (pcPeople->GetTaskOf(psPost->uiWho) == PTA_SellTickets) && !pcPeople->IsGoing(psPost->uiWho) && pcPeople->GetPeopleShown()->GetShown(psPost->uiWho, &sShown))
		{
			psSpot = pcPeople->GetSpot(pcPeople->GetWork()->GetSpotOf(ui));
			sStaff.iInBooth += (sShown.bOn && (sShown.sPlace.x == psSpot->sBody.x) && (sShown.sPlace.y == psSpot->sBody.y) && (sShown.uiFacing == psSpot->uiBodyFacing)) ? 1 : 0;
		}
	}
	for (uiDuty = 0; uiDuty < pcPeople->GetStaff()->NumDuties(); uiDuty++)
	{
		psDuty = pcPeople->GetStaff()->GetDuty(uiDuty);
		if ((psDuty->uiUp == BEHAVIOUR_NONE) || !pcWalkers->GetRiding()->IsOnDuty(psDuty->uiUp))
		{
			continue;
		}
		sPlace = pcWalkers->Get(psDuty->uiUp)->sPlace;
		psStop = pcPeople->GetParts()->pcRoutes->GetRides()->GetStops()->Get(psDuty->uiStop);
		sStaff.iUp++;
		sStaff.iWrong += ((sPlace.z > 8 * WALK_UNITS) && (abs(sPlace.x / TRAFFIC_CELL - psStop->asFeet[0].x) + abs(sPlace.y / TRAFFIC_CELL - psStop->asFeet[0].y) < 40)) ? 0 : 1;
		sStaff.iWrong += pcWalkers->GetRiding()->IsAtStop(psDuty->uiUp) ? 1 : 0;		//They don't wait for a train.
	}
	return sStaff;
}


//////////////////////////////////////////////////////////////////////////
//
// In the evening they're all where they should be.  Once their shift's over they come down again, and go home.  The city pays them.
//
//////////////////////////////////////////////////////////////////////////
static void TestStationShift(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	CPersonCard				cCard;
	STestStaff				sStaff;
	CArrayTemplate<uint16>	auiUp;
	uint16					uiWho;
	size					ui;
	int32					iStill;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, TEST_STAFF_BEGINS);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	TestStationPosts(pcPeople);
	TickMinutes(&pSimulation, 100);
	sStaff = CountStaff(pcPeople);
	gcLogger.Info2("Of ", IntToString(sStaff.iDue), " who are due at the stations ", IntToString(sStaff.iSell), " sell tickets, ", IntToString(sStaff.iInBooth), " of them seen in a booth, and ", IntToString(sStaff.iUp), " mind a platform", NULL);
	AssertTrue(sStaff.iDue > 0);
	AssertTrue(sStaff.iSell + sStaff.iUp >= sStaff.iDue - 1);
	AssertTrue(sStaff.iUp > 0);
	AssertTrue(sStaff.iSell > 0);
	AssertInt(sStaff.iSell, sStaff.iInBooth);
	AssertInt(0, sStaff.iWrong);

	auiUp.Init();
	for (ui = 0; ui < pcPeople->GetStaff()->NumDuties(); ui++)
	{
		uiWho = pcPeople->GetStaff()->GetDuty(ui)->uiUp;
		if (uiWho != BEHAVIOUR_NONE)
		{
			auiUp.Add(&uiWho);
		}
	}
	cCard.Init();
	cCard.Make(pcPeople, *auiUp.Get(0));
	AssertString("Minding a platform", cCard.cDoing.szText.Text());
	cCard.Kill();

	TickMinutes(&pSimulation, TEST_STAFF_ENDS - TEST_STAFF_BEGINS - 100 + TEST_STAFF_DOWN);
	sStaff = CountStaff(pcPeople);
	AssertInt(0, sStaff.iDue);
	AssertInt(0, sStaff.iUp);
	iStill = 0;
	for (ui = 0; ui < auiUp.NumElements(); ui++)
	{
		uiWho = *auiUp.Get(ui);
		iStill += ((pcPeople->GetTaskOf(uiWho) == PTA_MindPlatform) || (pcWalkers->IsWalking(uiWho) && (pcWalkers->Get(uiWho)->sPlace.z > 24 * WALK_UNITS) && (pcWalkers->Get(uiWho)->uiLeg == WK_AtStop))) ? 1 : 0;
	}
	AssertInt(0, iStill);
	auiUp.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who drive the trains are paid each week, by the city and out of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestTrainPay(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SCityPurse*				psCity;
	int64					iAll;
	int32					iMoney;
	int32					iAway;
	int32					iPay;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, (size)400);
	pcPeople = pSimulation->GetBehaviour();
	psCity = pcPeople->GetMoney()->GetCity();
	iAll = CountMoney(pcPeople);
	iMoney = psCity->iMoney;
	iAway = psCity->iToAway;
	pcPeople->GetMoney()->PayTrains(pcPeople);
	iPay = iMoney - psCity->iMoney;
	AssertInt((int32)pcPeople->GetParts()->pcRoutes->GetRides()->GetRailway()->NumTrains() * 2 * 7 * 120, iPay);
	AssertTrue(iPay > 0);
	AssertInt(iAway + iPay, psCity->iToAway);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestStationStaff(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 1);
	TestStationShift(&cCity);
	TestTrainPay(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

