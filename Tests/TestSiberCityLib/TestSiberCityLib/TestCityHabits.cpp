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
#include "SiberCityLib/StandingHabits.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define HABITS_PEOPLE		2000
#define HABITS_MINUTES		120
#define HABITS_STILL_MOST	500		//Ticks that nobody stands for without doing anything: 25 seconds.
#define HABITS_TURN_LEAST	160		//Between one look to the side and the next: 8 seconds.
#define HABITS_BESIDE		3		//Fine cells.
#define HABITS_LONG			(10 * 60 * TICKS_IN_MINUTE)


//Somebody as they were drawn a tick ago.
struct SWasShown
{
	bool			bIdle;
	SPersonShown	sShown;
	int32			iStill;
	uint8			uiAhead;	//The way that they looked before they looked aside, or CS_Max.
	int32			iTurned;	//The tick that they last did.
};


//////////////////////////////////////////////////////////////////////////
//
// One who stands for hours never stands still for longer than they should nor looks round too often, does everything that there is
// for them to do, and does it again just so if it's worked out again.
//
//////////////////////////////////////////////////////////////////////////
static void TestHabitsOfOne(uint16 uiWho, bool bChild, bool bStraight, bool bFedUp)
{
	SIdler		sIdler;
	SHabitNow	sHabit;
	SHabitNow	sAgain;
	int32		aiTimes[SH_Max];
	uint8		uiWas;
	int32		iTick;
	int32		iStill;
	int32		iMostStill;
	int32		iLooked;
	int32		iLeastBetween;
	uint8		ui;

	memset(aiTimes, 0, sizeof(aiTimes));
	sIdler.uiWho = uiWho;
	sIdler.uiScales = 0;
	sIdler.bChild = bChild;
	sIdler.bStraight = bStraight;
	sIdler.bLate = false;
	sIdler.bBuying = false;
	sIdler.bFedUp = bFedUp;
	uiWas = SH_None;
	iStill = 0;
	iMostStill = 0;
	iLooked = -HABITS_TURN_LEAST;
	iLeastBetween = INT32_MAX;
	for (iTick = 0; iTick < HABITS_LONG; iTick++)
	{
		sIdler.uiTick = (uint32)iTick;
		sIdler.uiStood = (uint32)iTick;
		AssertBool(FindStandingHabit(&sIdler, &sHabit), FindStandingHabit(&sIdler, &sAgain));
		AssertInt(sHabit.uiHabit, sAgain.uiHabit);
		AssertTrue((iTick >= HABIT_AFTER) || (sHabit.uiHabit == SH_None));
		iStill = (sHabit.uiHabit == SH_None) ? iStill + 1 : 0;
		iMostStill = Greater(iMostStill, iStill);
		if ((sHabit.uiHabit != uiWas) && (sHabit.uiHabit != SH_None))
		{
			aiTimes[sHabit.uiHabit]++;
			AssertInt(0, sHabit.iInto);
			AssertTrue((sHabit.iTicks >= 2 * SIMULATION_TICKS_IN_SECOND) && (sHabit.iTicks <= 6 * SIMULATION_TICKS_IN_SECOND));
		}
		if ((sHabit.uiHabit != uiWas) && (sHabit.uiHabit == SH_Look))
		{
			iLeastBetween = Lesser(iLeastBetween, iTick - iLooked);
			iLooked = iTick;
		}
		uiWas = sHabit.uiHabit;
	}
	AssertTrue(iMostStill < HABITS_STILL_MOST);
	AssertTrue(iLeastBetween >= HABITS_TURN_LEAST);
	for (ui = SH_None + 1; ui < SH_Max; ui++)
	{
		AssertBool((ui == SH_ShiftFeet) || (ui == SH_Look) || (!bStraight && ((ui == SH_Hands) || (ui == SH_Neck) || (bChild && ((ui == SH_Crouch) || (ui == SH_Step))))), aiTimes[ui] > 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether three in a row beside each other do the same thing at this moment, for whoever's in the middle.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOneOfThree(CArrayTemplate<SWasShown>* pasWas, uint16 uiWho)
{
	SWasShown*	psWas;
	SWasShown*	psOther;
	int32		iSame;
	uint16		uiOther;

	psWas = pasWas->Get(uiWho);
	iSame = 0;
	for (uiOther = 0; uiOther < pasWas->NumElements(); uiOther++)
	{
		psOther = pasWas->Get(uiOther);
		if ((uiOther != uiWho) && psOther->bIdle && (psOther->sShown.iStorey == psWas->sShown.iStorey) && (psOther->sShown.ePose == psWas->sShown.ePose) &&
			(abs(psOther->sShown.sPlace.x - psWas->sShown.sPlace.x) <= HABITS_BESIDE * WALK_UNITS) && (abs(psOther->sShown.sPlace.y - psWas->sShown.sPlace.y) <= HABITS_BESIDE * WALK_UNITS))
		{
			iSame++;
		}
	}
	return iSame >= 2;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they stand at a stop, or have nothing to do and nowhere to sit.  A crowd turns all at once to look at a thief who's caught, and that isn't a habit.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWaiting(CCityBehaviour* pcPeople, uint16 uiWho, SPersonShown* psShown)
{
	SPlace	sPlace;
	uint16	uiTask;

	if (pcPeople->GetTalks()->IsTalking(uiWho))
	{
		return false;
	}
	sPlace = pcPeople->GetWalkers()->IsWalking(uiWho) ? pcPeople->GetWalkers()->GetPlace(uiWho) : pcPeople->GetPlace(uiWho);
	if (pcPeople->GetTroubles()->FindInSight(uiWho, sPlace, pcPeople->GetFeet(uiWho)) != NULL)
	{
		return false;
	}
	if (pcPeople->GetWalkers()->IsWalking(uiWho))
	{
		return pcPeople->GetWalkers()->GetRiding()->IsAtStop(uiWho) && pcPeople->GetWalkers()->IsSeen(uiWho) && (pcPeople->GetWalkers()->Get(uiWho)->uiStood >= 2);
	}
	if (pcPeople->GetSteps()->IsFree(uiWho) || (pcPeople->GetThem(uiWho) != BEHAVIOUR_NONE) || psShown->bBaby || psShown->bOn || (psShown->ePose == PO_Walking))
	{
		return false;
	}
	uiTask = pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask;
	return (uiTask == CTA_Linger) || (uiTask == PTA_SitAbout);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who wait at a stop, at a lift or in a queue move now and then, look round only so often, and some of them lean or smoke.
// Where they really are doesn't change for it.
//
//////////////////////////////////////////////////////////////////////////
static void TestHabitsOfACity(CCity* pcCity)
{
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CCityWalkers*				pcWalkers;
	CArrayTemplate<SWasShown>	asWas;
	SWasShown					sWas;
	SWasShown*					psWas;
	SPersonShown				sShown;
	uint16						uiWho;
	int32						iTick;
	int32						iIdle;
	int32						iMoving;
	int32						iLooks;
	int32						iTooSoon;
	int32						iLeaning;
	int32						iSmoking;
	int32						iBadSmokers;
	int32						iTooStill;
	int32						iThree;
	int32						iHeld;
	int32						iBadHeld;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60 + 30, HABITS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	ShowWholeCity(pcPeople, pcCity);
	asWas.Init();
	memset(&sWas, 0, sizeof(SWasShown));
	sWas.uiAhead = CS_Max;
	sWas.iTurned = -HABITS_TURN_LEAST;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		asWas.Add(&sWas);
	}
	iIdle = 0;
	iMoving = 0;
	iLooks = 0;
	iTooSoon = 0;
	iLeaning = 0;
	iSmoking = 0;
	iBadSmokers = 0;
	iTooStill = 0;
	iThree = 0;
	iHeld = 0;
	iBadHeld = 0;
	for (iTick = 0; iTick < HABITS_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psWas = asWas.Get(uiWho);
			if (!pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown))
			{
				psWas->bIdle = false;
				continue;
			}
			iHeld += sShown.bHeld ? 1 : 0;
			iBadHeld += (sShown.bHeld && ((pcPeople->GetCreature(uiWho)->uiAge != CAG_Child) || !pcWalkers->GetCompany()->IsBeside(uiWho))) ? 1 : 0;
			iSmoking += (sShown.uiSmoke != SK_None) ? 1 : 0;
			iBadSmokers += ((sShown.uiSmoke != SK_None) && ((pcPeople->GetPerson(uiWho)->uiHabits & HABIT_SMOKES) == 0)) ? 1 : 0;
			iLeaning += ((sShown.ePose == PO_Leaning) || (sShown.ePose == PO_LeaningToHead) || (sShown.ePose == PO_LeaningInPockets)) ? 1 : 0;
			if (!IsWaiting(pcPeople, uiWho, &sShown))
			{
				psWas->bIdle = false;
				continue;
			}
			iIdle++;
			if (!psWas->bIdle)
			{
				psWas->iStill = 0;
				psWas->uiAhead = CS_Max;
				psWas->iTurned = iTick - HABITS_TURN_LEAST;
			}
			else
			{
				if (sShown.uiFacing != psWas->sShown.uiFacing)
				{
					if (sShown.uiFacing == psWas->uiAhead)
					{
						psWas->uiAhead = CS_Max;
					}
					else
					{
						iLooks++;
						iTooSoon += (iTick - psWas->iTurned < HABITS_TURN_LEAST) ? 1 : 0;
						psWas->uiAhead = psWas->sShown.uiFacing;
						psWas->iTurned = iTick;
					}
				}
				if ((sShown.ePose != psWas->sShown.ePose) || (sShown.uiFacing != psWas->sShown.uiFacing) || (sShown.sPlace.x != psWas->sShown.sPlace.x) || (sShown.sPlace.y != psWas->sShown.sPlace.y))
				{
					iMoving++;
					psWas->iStill = 0;
				}
				else
				{
					psWas->iStill++;
					iTooStill += (psWas->iStill == HABITS_STILL_MOST) ? 1 : 0;
				}
			}
			psWas->bIdle = true;
			psWas->sShown = sShown;
		}
		for (uiWho = 0; (iTick % TICKS_IN_MINUTE == 0) && (uiWho < pcPeople->NumWhos()); uiWho++)
		{
			psWas = asWas.Get(uiWho);
			iThree += (psWas->bIdle && (psWas->sShown.ePose != PO_Standing) && IsOneOfThree(&asWas, uiWho)) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iIdle / iTick), " waited at a time and changed ", IntToString(iMoving), " times, with ", IntToString(iLooks), " looks, ", IntToString(iTooSoon), " of them too soon; ", IntToString(iTooStill), " stood too still, ",
		IntToString(iThree), " times three did the same.  ", IntToString(iLeaning / iTick), " leaned and ", IntToString(iSmoking / iTick), " smoked at a time, and ", IntToString(iHeld / iTick), " hands were held", NULL);
	AssertTrue(iIdle > 2 * iTick);
	AssertTrue(iMoving > 100);
	AssertTrue(iLooks > 5);
	AssertTrue(iTooSoon * 20 <= iLooks);	//Whoever becomes fed up does something else than they were going to.
	AssertInt(0, iTooStill);
	AssertTrue(iThree * 20 <= iIdle / TICKS_IN_MINUTE);		//Of a crowd at a station a few do, by chance.
	AssertTrue(iLeaning > 2 * iTick);
	AssertTrue(iSmoking > iTick);
	AssertInt(0, iBadSmokers);
	AssertTrue(iHeld > iTick / 2);
	AssertInt(0, iBadHeld);
	asWas.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityHabits(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2, 192, 160);
	TestHabitsOfOne(7, false, false, false);
	TestHabitsOfOne(1234, true, false, true);
	TestHabitsOfOne(99, false, true, true);
	TestHabitsOfACity(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

