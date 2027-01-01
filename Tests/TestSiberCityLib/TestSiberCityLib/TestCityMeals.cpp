/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define MEALS_PEOPLE		1000
#define MEALS_DAY			(24 * 60)
#define MEALS_MINUTES		(2 * MEALS_DAY)
#define MEALS_HUNGRY		30
#define MEALS_WORK_FAR		24			//Game cells that somebody's round takes them from their post, at most.
#define MEALS_STARVED		(5 * 60)	//Minutes in all that a baby has nothing left.


//////////////////////////////////////////////////////////////////////////
//
// Whoever's grown up has a tie to every baby of their family's, however big that is, or else they wouldn't see to it.
//
//////////////////////////////////////////////////////////////////////////
static void TestBabiesTied(CCityBehaviour* pcPeople)
{
	SHousehold*		psHousehold;
	SCreatureTie*	psTie;
	uint16			uiBaby;
	uint16			uiOther;
	int32			iBabies;
	int32			iUntied;

	iBabies = 0;
	iUntied = 0;
	for (uiBaby = 0; uiBaby < pcPeople->NumWhos(); uiBaby++)
	{
		if (pcPeople->GetCreature(uiBaby)->uiAge != CAG_Baby)
		{
			continue;
		}
		iBabies++;
		psHousehold = pcPeople->GetHouseholdOf(uiBaby);
		for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
		{
			if (pcPeople->GetCreature(uiOther)->uiAge > CAG_Teen)
			{
				psTie = pcPeople->GetTies()->Find(uiOther, uiBaby);
				iUntied += ((psTie != NULL) && (psTie->uiKind == CTI_Family)) ? 0 : 1;
			}
		}
	}
	gcLogger.Info2(IntToString(iBabies), " babies", NULL);
	AssertTrue(iBabies > 5);
	AssertInt(0, iUntied);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's turned back from a jam before a machine in the street doesn't go to that machine, until it's forgotten.
//
//////////////////////////////////////////////////////////////////////////
static void TestMachinesPastJams(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SCityJam				sBefore;
	SCityJam*				psJam;
	uint32					uiOffer;
	uint16					uiWho;
	int32					iFound;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, MEALS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	iFound = 0;
	iWrong = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiOffer = pcPeople->GetMeals()->FindStreetMachine(uiWho);
		if (uiOffer != ITEM_NONE)
		{
			iFound++;
			psJam = pcPeople->GetWaiting()->GetJam(uiWho);
			sBefore = *psJam;
			psJam->sTurned = pcPeople->GetPlace(uiWho);
			psJam->sBlocked = psJam->sTurned;
			psJam->sGoal = pcPeople->GetOffers()->Get(uiOffer)->sPlace;
			psJam->bAvoided = true;
			iWrong += (pcPeople->GetMeals()->FindStreetMachine(uiWho) == uiOffer) ? 1 : 0;
			*psJam = sBefore;
			iWrong += (pcPeople->GetMeals()->FindStreetMachine(uiWho) == uiOffer) ? 0 : 1;
		}
	}
	AssertTrue(iFound > 0);
	AssertInt(0, iWrong);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're eating at uiSeat, SEAT_... below, of a meal that they carried to it, or SEAT_NotEating.  Somebody at a table has a seat drawn up
// to it.  Whoever hasn't one could have if a seat at a table where they eat is free.
//
//////////////////////////////////////////////////////////////////////////
enum ETestSeat
{
	SEAT_NotEating,
	SEAT_AtTable,
	SEAT_Without,
	SEAT_Free,		//And there's one that they might have had.
};


static ETestSeat GetSeatOf(CCitySimulation* pcSimulation, uint16 uiWho)
{
	const STaskStep*	psStep;
	CCityBehaviour*		pcPeople;
	SDoing*				psDoing;
	uint32				uiSpot;
	uint16				uiArea;

	pcPeople = pcSimulation->GetBehaviour();
	psStep = pcPeople->GetSteps()->GetStep(uiWho);
	psDoing = pcPeople->GetSteps()->Get(uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Do) || (psStep->uiAt != AT_Found) || ((psStep->uiPose & CREATURE_LEGS) != CPO_Sitting) || (pcPeople->GetWorkArea(uiWho) != BEHAVIOUR_NONE) || (psDoing->sWant.uiOffer == ITEM_NONE) ||
		((psDoing->sWant.uiTask != PTA_EatAtHome) && (psDoing->sWant.uiTask != PTA_JoinMeal) && (psDoing->sWant.uiTask != PTA_EatOut)))
	{
		return SEAT_NotEating;
	}
	uiSpot = pcPeople->GetSpots()->FindOf(uiWho);
	if ((uiSpot != HOME_SPOTS_NONE) && pcSimulation->GetHomes()->GetSpot(uiSpot)->bAtTable)
	{
		return SEAT_AtTable;
	}
	uiArea = (psDoing->sWant.uiTask == PTA_EatOut) ? pcPeople->GetOffers()->Get(psDoing->sWant.uiOffer)->uiArea : pcPeople->GetCreature(uiWho)->uiHome;
	for (uiSpot = pcSimulation->GetHomes()->FindSpot(uiArea, PAT_Seat); uiSpot != HOME_SPOTS_NONE; uiSpot = pcSimulation->GetHomes()->FindSpot(uiArea, PAT_Seat, uiSpot))
	{
		if (pcSimulation->GetHomes()->GetSpot(uiSpot)->bAtTable && pcPeople->GetOffers()->CanTake(pcSimulation->GetHomes()->GetSpot(uiSpot)->uiOffer, uiWho, pcPeople->GetNow()))
		{
			return SEAT_Free;
		}
	}
	return SEAT_Without;
}


//////////////////////////////////////////////////////////////////////////
//
// On the second day, when nobody has what they set out with any more, few are hungry.  Some have eaten from a machine in the street, and
// hardly a baby's gone without.  A meal's eaten at a table where there's one free, but for those whom it's come free for since.  Those with nowhere to eat near their work eat there what they brought, which cost more without a kitchen.
//
//////////////////////////////////////////////////////////////////////////
static void TestFed(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CStepQueue*				pcSteps;
	const STaskStep*		psStep;
	SDoing*					psDoing;
	SHomeArea*				psOutdoors;
	CArrayTemplate<int32>	aiStarved;	//Minutes, by person.
	uint32					uiSpot;
	uint16					uiWho;
	uint16					uiPostTask;
	int32					iMinute;
	int32					iStreet;
	int32					iPeople;
	int32					iHungry;	//Hungry minutes in a thousand.
	int32					iUnfed;
	int32					iLunches;	//Minutes,
	int32					iAway;		//and those of them that were far from their post, but for whoever's on their beat or was sent for.
	int32					iBought;	//People with no kitchen.
	int32					iWrong;
	int32					aiSeats[SEAT_Free + 1];		//Minutes.
	bool					bKitchen;
	SInt32Vec2				sFrom;
	SInt32Vec2				sPost;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 6 * 60, MEALS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcSteps = pcPeople->GetSteps();
	TestBabiesTied(pcPeople);
	psOutdoors = pSimulation->GetHomes()->GetArea(pSimulation->GetHomes()->GetOutdoors());
	iPeople = (int32)pcPeople->NumWhos();
	InitFilled(&aiStarved, iPeople, 0);
	iStreet = 0;
	iHungry = 0;
	iLunches = 0;
	iAway = 0;
	memset(aiSeats, 0, sizeof(aiSeats));
	for (iMinute = 0; iMinute < MEALS_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < iPeople; uiWho++)
		{
			iHungry += ((iMinute >= MEALS_DAY) && (pcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] < MEALS_HUNGRY)) ? 1 : 0;
			*aiStarved.Get(uiWho) += (pcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] == 0) ? 1 : 0;
			aiSeats[GetSeatOf(&pSimulation, uiWho)]++;
			psDoing = pcSteps->Get(uiWho);
			iLunches += (psDoing->sWant.uiTask == PTA_EatLunch) ? 1 : 0;
			uiPostTask = (psDoing->sWant.uiTask == PTA_EatLunch) ? pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->uiTask : (uint16)PTA_Patrol;
			if ((uiPostTask != PTA_Patrol) && (uiPostTask != PTA_StandReady) && (uiPostTask != PTA_KeepPark))
			{
				sFrom = GetPlaceCell(pcPeople->GetPlace(uiWho));
				sPost = GetPlaceCell(pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->sPlace);
				iAway += ((abs(sFrom.x - sPost.x) > MEALS_WORK_FAR) || (abs(sFrom.y - sPost.y) > MEALS_WORK_FAR)) ? 1 : 0;
			}
			psStep = pcSteps->GetStep(uiWho);
			if ((psStep != NULL) && (psStep->uiAct == TA_Do) && (psDoing->sWant.uiTask == PTA_EatFromMachine) && (psDoing->sWant.uiOffer != ITEM_NONE))
			{
				uiSpot = pSimulation->GetHomes()->GetSpotOfOffer(psDoing->sWant.uiOffer);
				iStreet += ((uiSpot >= psOutdoors->uiFirstSpot) && (uiSpot < psOutdoors->uiFirstSpot + psOutdoors->uiSpots)) ? 1 : 0;
			}
		}
	}
	iHungry = (int32)((int64)iHungry * 1000 / ((int64)iPeople * (MEALS_MINUTES - MEALS_DAY)));
	iUnfed = 0;
	iBought = 0;
	iWrong = 0;
	for (uiWho = 0; uiWho < iPeople; uiWho++)
	{
		bKitchen = (pcPeople->GetCreature(uiWho)->uiHome != BEHAVIOUR_NONE) && (pSimulation->GetHomes()->FindTaskSpot(pcPeople->GetCreature(uiWho)->uiHome, PTA_EatAtHome) != HOME_SPOTS_NONE);
		iBought += bKitchen ? 0 : 1;
		iWrong += ((pcPeople->GetWork()->GetLunchPrice(uiWho) > PRICE_OF_MEAL) != bKitchen) ? 0 : 1;
		iUnfed += ((pcPeople->GetCreature(uiWho)->uiAge == CAG_Baby) && (*aiStarved.Get(uiWho) > MEALS_STARVED)) ? 1 : 0;
	}
	gcLogger.Info2("Hungry on the second day: ", IntToString(iHungry), " in a thousand.  ", IntToString(iStreet), " minutes at machines in the street.  ", IntToString(iUnfed), " babies went without for long.  ", IntToString(iLunches), " minutes of lunch at work, ", IntToString(iAway), " of them far from it; ", IntToString(iBought), " have no kitchen", NULL);
	gcLogger.Info2("Meals: ", IntToString(aiSeats[SEAT_AtTable]), " minutes at a table, ", IntToString(aiSeats[SEAT_Without]), " where there's none to be had and ", IntToString(aiSeats[SEAT_Free]), " with one free", NULL);
	AssertTrue(aiSeats[SEAT_AtTable] > 2 * aiSeats[SEAT_Without]);
	AssertTrue(aiSeats[SEAT_Free] * 30 < aiSeats[SEAT_AtTable]);
	AssertTrue(iHungry < 120);
	AssertTrue(iStreet > 50);
	AssertTrue(iUnfed <= 4);		//Of 25: those whose only parent works, with no free cot near.  It varies by one or two.
	AssertTrue(iLunches > 300);
	AssertInt(0, iAway);
	AssertTrue(iBought > 0);
	AssertInt(0, iWrong);
	aiStarved.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityMeals(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 13, 192, 160);
	TestFed(&cCity);
	TestMachinesPastJams(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

