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
#include "SiberCityLib/CityRegulars.h"
#include "SiberCityLib/CityRides.h"
#include "SiberCityLib/PersonCard.h"
#include "SiberCityLib/StationBuskers.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_SLEEPERS		12
#define TEST_HOME_MINUTES	400		//By when they've all got where they wanted to go.


//Somebody who has been put to sleep on a bus or a train.
struct STestSleeper
{
	uint16	uiWho;
	uint16	uiCallTo;	//Where they'd have got off.
	uint16	uiLine;
	SPlace	sGoal;
	bool	bPast;		//They were taken past it.
	bool	bThere;
};


//////////////////////////////////////////////////////////////////////////
//
// Three days on the same bus, and two know each other.  After some days without they've to begin again.
//
//////////////////////////////////////////////////////////////////////////
static void TestRegularsMeet(void)
{
	CCityRegulars	cRegulars;

	cRegulars.Init();
	AssertFalse(cRegulars.Meet(7, 3, 20));
	AssertFalse(cRegulars.Meet(3, 7, 20));		//The same day.
	AssertSize(1, cRegulars.NumPairs());
	AssertFalse(cRegulars.Meet(3, 8, 21));
	AssertFalse(cRegulars.Meet(3, 7, 21));
	AssertSize(2, cRegulars.NumPairs());
	AssertTrue(cRegulars.Meet(7, 3, 24));
	AssertSize(1, cRegulars.NumPairs());

	AssertFalse(cRegulars.Meet(3, 8, 22));
	AssertFalse(cRegulars.Meet(1, 2, 33));		//They've been forgotten.
	AssertSize(1, cRegulars.NumPairs());
	AssertFalse(cRegulars.Meet(3, 8, 34));
	cRegulars.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two who've no tie to each other have one once they've ridden together often enough, and say why.
//
//////////////////////////////////////////////////////////////////////////
static void TestRegularsKnow(CCityBehaviour* pcPeople)
{
	SCreatureTie*	psTie;
	uint16			uiWho;
	uint16			uiOther;
	uint16			uiDay;
	uint16			uiBefore;

	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && ((pcPeople->GetTies()->Find(uiWho, BEHAVIOUR_NONE) == NULL) || (pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown)); uiWho++)
	{
	}
	AssertTrue(uiWho < pcPeople->NumWhos());
	if (uiWho == pcPeople->NumWhos())
	{
		return;
	}
	for (uiOther = (uint16)(uiWho + 500); (uiOther < pcPeople->NumWhos()) && ((pcPeople->GetTies()->Find(uiOther, BEHAVIOUR_NONE) == NULL) || (pcPeople->GetCreature(uiOther)->uiAge != CAG_Grown) || (pcPeople->GetTies()->Find(uiOther, uiWho) != NULL) || (pcPeople->GetTies()->Find(uiWho, uiOther) != NULL) || !pcPeople->WouldTakeTo(uiWho, uiOther)); uiOther++)
	{
	}
	AssertTrue(uiOther < pcPeople->NumWhos());
	if (uiOther >= pcPeople->NumWhos())
	{
		return;
	}
	uiDay = pcPeople->GetDay();
	for (uiBefore = REGULAR_DAYS - 1; uiBefore > 0; uiBefore--)
	{
		AssertFalse(pcPeople->GetRegulars()->Meet(uiWho, uiOther, (uint16)(uiDay - uiBefore)));
	}
	AssertPointer(NULL, pcPeople->GetTies()->Find(uiWho, uiOther));
	pcPeople->RideTogether(uiWho, uiOther);
	psTie = pcPeople->GetTies()->Find(uiWho, uiOther);
	AssertNotNull(psTie);
	if (psTie == NULL)
	{
		return;
	}
	AssertInt(PTI_Friend, psTie->uiKind);
	AssertInt(PTR_SameWay, psTie->uiReason);
	AssertTrue(psTie->iFeeling > 0);
	AssertNotNull(pcPeople->GetTies()->Find(uiOther, uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's put to sleep as their stop's the next one stays on past their stop and gets off at the next, and then finds their way to where they were going.
//
//////////////////////////////////////////////////////////////////////////
static void TestDozers(CCitySimulation* pcSimulation)
{
	CArrayTemplate<STestSleeper>	asSleepers;
	CCityBehaviour*					pcPeople;
	CCityWalkers*					pcWalkers;
	CCityRides*						pcRides;
	SCityWalker*					psWalker;
	STestSleeper					sSleeper;
	STestSleeper*					psSleeper;
	CPersonCard						cCard;
	uint16							uiWho;
	int32							iMinute;
	int32							iPast;
	int32							iThere;
	int32							iWoken;
	size							ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	pcRides = pcPeople->GetParts()->pcRoutes->GetRides();
	asSleepers.Init();
	for (iMinute = 0; (iMinute < 120) && (asSleepers.NumElements() < TEST_SLEEPERS); iMinute++)
	{
		TickMinutes(pcSimulation, 1);
		for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (asSleepers.NumElements() < TEST_SLEEPERS); uiWho++)
		{
			psWalker = pcWalkers->Get(uiWho);
			if (pcWalkers->GetRiding()->IsRiding(uiWho) && !psWalker->bDozes && (pcRides->GetVehicles()->GetCallNow(psWalker->uiRide) == psWalker->GetLeg()->uiCallTo) && pcWalkers->GetRiding()->Doze(uiWho))
			{
				sSleeper.uiWho = uiWho;
				sSleeper.uiCallTo = psWalker->GetLeg()->uiCallTo;
				sSleeper.uiLine = psWalker->GetLeg()->uiLine;
				sSleeper.sGoal = psWalker->sGoal;
				sSleeper.bPast = false;
				sSleeper.bThere = false;
				asSleepers.Add(&sSleeper);
			}
		}
	}
	AssertSize(TEST_SLEEPERS, asSleepers.NumElements());
	cCard.Init();
	cCard.Make(pcPeople, asSleepers.Get(TEST_SLEEPERS - 1)->uiWho);
	AssertNotNull(strstr(cCard.cReason.szText.Text(), "sleep in their seat"));
	cCard.Kill();

	iWoken = 0;
	for (iMinute = 0; iMinute < TEST_HOME_MINUTES * TICKS_IN_MINUTE; iMinute++)
	{
		pcSimulation->Tick();
		for (ui = 0; ui < asSleepers.NumElements(); ui++)
		{
			psSleeper = asSleepers.Get(ui);
			psWalker = pcWalkers->Get(psSleeper->uiWho);
			if (!psSleeper->bPast && pcWalkers->GetRiding()->IsRiding(psSleeper->uiWho) && !psWalker->bDozes && (psWalker->GetLeg()->uiLine == psSleeper->uiLine) && (psWalker->GetLeg()->uiCallTo == psSleeper->uiCallTo))
			{
				iWoken += pcWalkers->GetRiding()->Doze(psSleeper->uiWho) ? 1 : 0;		//They woke by themselves, and would have got off in time.
			}
			if (!psSleeper->bPast && pcWalkers->GetRiding()->IsRiding(psSleeper->uiWho) && !psWalker->bDozes && (psWalker->GetLeg()->uiLine == psSleeper->uiLine) && (psWalker->GetLeg()->uiCallTo > psSleeper->uiCallTo))
			{
				psSleeper->bPast = true;
				AssertTrue(psWalker->sGoal.Is(psSleeper->sGoal));
				AssertTrue(psWalker->asRoute.NumElements() > (size)psWalker->uiRoute + 1);
			}
			psSleeper->bThere |= !pcWalkers->IsWalking(psSleeper->uiWho) || !psWalker->sGoal.Is(psSleeper->sGoal);
		}
	}
	iPast = 0;
	iThere = 0;
	for (ui = 0; ui < asSleepers.NumElements(); ui++)
	{
		iPast += asSleepers.Get(ui)->bPast ? 1 : 0;
		iThere += asSleepers.Get(ui)->bThere ? 1 : 0;
	}
	gcLogger.Info2("Of ", IntToString(TEST_SLEEPERS), " who fell asleep ", IntToString(iPast), " slept past their stop, and woke ", IntToString(iWoken), " times before it", NULL);
	AssertTrue(iPast > TEST_SLEEPERS * 3 / 4);		//One may wake just as they're there.
	AssertInt(TEST_SLEEPERS, iThere);
	asSleepers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who has no work and little money sings where there's room for it, one at each place, and is given something by those who go by.
//
//////////////////////////////////////////////////////////////////////////
static void TestBuskers(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CStationBuskers*		pcBuskers;
	SBuskersPitch*			psPitch;
	CPersonCard				cCard;
	int64					iAll;
	uint16					uiWho;
	int32					iMinute;
	int32					iSung;
	int32					iWrong;
	int32					iGiven;
	int32					iHad;
	size					ui;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 9 * 60);
	pcPeople = pSimulation->GetBehaviour();
	pcBuskers = pcPeople->GetBuskers();
	AssertTrue(pcBuskers->NumPitches() > 1);
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->CanSing(uiWho) && pcPeople->HasHome(uiWho) && (pcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE))
		{
			pcPeople->GetHouseholdOf(uiWho)->iMoney = 50;
			pcPeople->GetHouseholdOf(uiWho)->uiAtHome = 0;
			pcPeople->GetHouseholds()->FitCash(pcPeople->GetPerson(uiWho)->uiHousehold);
		}
	}
	iAll = CountMoney(pcPeople);
	iSung = 0;
	iWrong = 0;
	iGiven = 0;
	for (iMinute = 0; iMinute < 5 * 60; iMinute++)
	{
		for (ui = 0; ui < pcBuskers->NumPitches(); ui++)
		{
			psPitch = pcBuskers->GetPitch(ui);
			uiWho = psPitch->uiWho;
			if ((uiWho == BEHAVIOUR_NONE) || pcPeople->IsGoing(uiWho) || !pcPeople->GetPlace(uiWho).Is(psPitch->sPlace))
			{
				continue;
			}
			iWrong += ((pcPeople->GetTaskOf(uiWho) == PTA_Busk) && pcPeople->CanSing(uiWho) && (pcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) && IsDressForOut(pcPeople->GetPerson(uiWho)->uiDress)) ? 0 : 1;
			if (iSung == 0)
			{
				cCard.Init();
				cCard.Make(pcPeople, uiWho);
				AssertString("Singing for coins", cCard.cDoing.szText.Text());
				cCard.Kill();
			}
			iSung++;
		}
		iHad = 0;
		for (ui = 0; ui < pcBuskers->NumPitches(); ui++)
		{
			uiWho = pcBuskers->GetPitch(ui)->uiWho;
			iHad -= (uiWho != BEHAVIOUR_NONE) ? pcPeople->GetHouseholdOf(uiWho)->iMoney : 0;
		}
		pcBuskers->Tick();		//Only when it's a minute's first tick.
		for (ui = 0; ui < pcBuskers->NumPitches(); ui++)
		{
			uiWho = pcBuskers->GetPitch(ui)->uiWho;
			iHad += (uiWho != BEHAVIOUR_NONE) ? pcPeople->GetHouseholdOf(uiWho)->iMoney : 0;
		}
		iGiven += Greater(iHad, 0);
		TickMinutes(&pSimulation, 1);
	}
	gcLogger.Info2("Singers were at it for ", IntToString(iSung), " minutes and were given ", IntToString(iGiven), " in one look a minute", NULL);
	AssertTrue(iSung > 60);
	AssertInt(0, iWrong);
	AssertTrue(iGiven > 0);
	AssertInt((int)iAll, (int)CountMoney(pcPeople));

	pcPeople->GetHouseholdOf(0)->iMoney = 1000;
	AssertTrue(pcBuskers->CanGive(0));
	pcPeople->GetPerson(0)->uiHousehold = BEHAVIOUR_NONE;		//As whoever leaves for good is on their way to a station.
	AssertFalse(pcBuskers->CanGive(0));
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestLifeOnBoard(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	TestRegularsMeet();
	cCity.Init();
	MakeCity(&cCity, 1);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 7 * 60);
	TestRegularsKnow(pSimulation->GetBehaviour());
	TestDozers(&pSimulation);
	pSimulation = NULL;
	TestBuskers(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

