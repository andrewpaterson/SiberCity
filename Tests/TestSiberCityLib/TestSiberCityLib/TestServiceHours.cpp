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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityRailway.h"
#include "SiberCityLib/CitySimulation.h"
#include "ProceduralLib/BehaviourStepper.h"
#include "SiberCityLib/ServiceHours.h"
#include "TestLib/Assert.h"


#define TEST_LAST_TRAINS	(22 * 60 + 30)
#define TEST_WAY_FAR		(4 * 60)	//Minutes.


//////////////////////////////////////////////////////////////////////////
//
// A ride's longer for the wait until five, and there's none that would end after midnight.
//
//////////////////////////////////////////////////////////////////////////
static void TestTicks(void)
{
	AssertFalse(IsServiceOn(0));
	AssertFalse(IsServiceOn(SERVICE_FROM - 1));
	AssertTrue(IsServiceOn(SERVICE_FROM));
	AssertTrue(IsServiceOn(MINUTES_IN_DAY - 1));

	AssertInt(1000, GetServiceTicks(1000, 12 * 60));
	AssertInt(1000, GetServiceTicks(1000, SERVICE_FROM));
	AssertInt(1000 + 30 * TICKS_IN_MINUTE, GetServiceTicks(1000, SERVICE_FROM - 30));
	AssertInt(INT32_MAX, GetServiceTicks(1000, 2 * 60));
	AssertInt(INT32_MAX, GetServiceTicks(1000, 0));
	AssertInt(INT32_MAX, GetServiceTicks(INT32_MAX, 12 * 60));

	AssertInt(60 * TICKS_IN_MINUTE, GetServiceTicks(60 * TICKS_IN_MINUTE, 23 * 60));
	AssertInt(INT32_MAX, GetServiceTicks(61 * TICKS_IN_MINUTE, 23 * 60));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's work begins or ends at night can't live a ride away from it.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetRideMostFor(uint16 uiFrom, uint16 uiTo)
{
	STimetableEntry	sHours;

	memset(&sHours, 0, sizeof(STimetableEntry));
	sHours.uiFrom = uiFrom;
	sHours.uiTo = uiTo;
	return GetRideMost(&sHours);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestRideMost(void)
{
	AssertInt(4 * 60, GetRideMostFor(9 * 60, 17 * 60));
	AssertInt(60, GetRideMostFor(6 * 60, 14 * 60));
	AssertInt(0, GetRideMostFor(4 * 60, 12 * 60));
	AssertInt(2 * 60, GetRideMostFor(14 * 60, 22 * 60));
	AssertInt(0, GetRideMostFor(16 * 60, 0));
	AssertInt(0, GetRideMostFor(18 * 60, 2 * 60));
	AssertInt(17 * 60, GetRideMostFor(22 * 60, 6 * 60));
}


//////////////////////////////////////////////////////////////////////////
//
// Every train is out of the city by midnight, none comes in until five, and more do by day and in the evening than before six.
//
//////////////////////////////////////////////////////////////////////////
static void TestTrainsAtNight(void)
{
	CCityMaker		cMaker;
	CCityRailway	cRailway;
	int32			iMinute;
	int32			iTick;
	int32			iRunning;
	int32			iAtNight;
	int32			iMorning;
	int32			iByDay;
	size			ui;

	cMaker.Init();
	cMaker.Make(4, 320, 320);
	cRailway.Init();
	cRailway.Make(&cMaker, 2 * 60);
	AssertSize(2 * TRAINS_EACH_WAY, cRailway.NumTrains());
	for (ui = 0; ui < cRailway.NumTrains(); ui++)
	{
		AssertFalse(cRailway.GetTrain(ui)->bRunning);
	}
	cRailway.Kill();

	cRailway.Init();
	cRailway.Make(&cMaker, TEST_LAST_TRAINS);
	iAtNight = 0;
	iMorning = 0;
	iByDay = 0;
	for (iMinute = TEST_LAST_TRAINS; iMinute < MINUTES_IN_DAY + 9 * 60; iMinute++)
	{
		cRailway.SetMinute(iMinute % MINUTES_IN_DAY);
		for (iTick = 0; iTick < TICKS_IN_MINUTE; iTick++)
		{
			cRailway.Tick();
			iRunning = 0;
			for (ui = 0; ui < cRailway.NumTrains(); ui++)
			{
				iRunning += cRailway.GetTrain(ui)->bRunning ? 1 : 0;
			}
			iAtNight += ((iMinute >= MINUTES_IN_DAY) && (iMinute < MINUTES_IN_DAY + SERVICE_FROM)) ? iRunning : 0;
			iMorning = ((iMinute >= MINUTES_IN_DAY + SERVICE_FROM) && (iMinute < MINUTES_IN_DAY + 6 * 60)) ? Greater(iMorning, iRunning) : iMorning;
			iByDay = Greater(iByDay, iRunning);
		}
	}
	AssertInt(0, iAtNight);
	AssertTrue(iMorning > 0);
	AssertTrue(iMorning <= 2);
	AssertTrue(iByDay > 2);
	cRailway.Kill();
	cMaker.Kill();

	AssertInt(0, GetTrainsWanted(SERVICE_FROM - 1));
	AssertInt(1, GetTrainsWanted(SERVICE_FROM));
	AssertInt(TRAINS_EACH_WAY, GetTrainsWanted(12 * 60));
	AssertInt(TRAINS_EACH_WAY, GetTrainsWanted(21 * 60));
	AssertInt(0, GetTrainsWanted(23 * 60));
}


//////////////////////////////////////////////////////////////////////////
//
// There's no ride to work that begins or ends at night, but those who live near it do it, and what others wanted by day is theirs.  If they didn't, 84 of
// 100 would have work here in place of 85, and 1,068 of them by night in place of 1,134.
//
//////////////////////////////////////////////////////////////////////////
static void TestNightWork(void)
{
	CCityMaker				cMaker;
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SPost*					psPost;
	uint16					uiPost;
	uint16					uiWho;
	int32					iGrown;
	int32					iInWork;
	int32					iByNight;
	int32					iFar;

	cMaker.Init();
	cMaker.Make(1);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 8 * 60);
	pcPeople = pSimulation->GetBehaviour();
	iGrown = 0;
	iInWork = 0;
	iByNight = 0;
	iFar = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if ((pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || !pcPeople->HasHome(uiWho))
		{
			continue;
		}
		iGrown++;
		uiPost = pcPeople->GetPerson(uiWho)->uiPost;
		if (uiPost == BEHAVIOUR_NONE)
		{
			continue;
		}
		iInWork++;
		psPost = pcPeople->GetPost(uiPost);
		if (GetRideMost(&psPost->sHours) == 0)
		{
			iByNight++;
			iFar += (pcPeople->GetDistance(uiWho, pcPeople->GetCreature(uiWho)->sHome, psPost->sPlace) > TEST_WAY_FAR) ? 1 : 0;
		}
	}
	gcLogger.Info2("Of ", IntToString(iGrown), " who are grown ", IntToString(iInWork), " have work, ", IntToString(iByNight), " of them by night, and ", IntToString(iFar), " of those live far from it", NULL);
	AssertTrue(iInWork * 100 > iGrown * 60);		//It's from 65 to 88 of 100 by the city.
	AssertTrue(iByNight > 1100);
	AssertTrue(iFar * 25 < iByNight);		//From one in a hundred to three.
	pSimulation = NULL;
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestServiceHours(void)
{
	BeginTests();
	ObjectsInit();

	TestTicks();
	TestRideMost();
	TestTrainsAtNight();
	TestNightWork();

	ObjectsKill(false);
	TestStatistics();
}

