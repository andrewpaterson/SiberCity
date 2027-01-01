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
#include "SiberCityLib/PersonCard.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define RUNNING_PEOPLE		8000
#define BREATH_PEOPLE		600
#define RUNNING_FROM		(6 * 60)
#define RUNNING_MINUTES		(5 * 60)
#define RUNNING_MOST		100			//Seconds that anybody's breath lasts for, at the very most.


//What's been seen of everybody who runs when they could walk.
struct STestRunning
{
	int32	iLate;			//Ticks of it.
	int32	iJogging;
	int32	iJogs;			//How many were begun.
	int32	iRested;		//How often somebody ran again who'd had to walk.
	int32	iIndoors;		//Ticks of it anywhere but along a street,
	int32	iPuffed;		//with no breath,
	int32	iTooMuch;		//or with more than they can have.
	int32	iWithChild;
	int32	iLongest;		//Without a stop.
	int32	aiMost[CAG_Num];	//Of anybody's breath, by ECreatureAge.
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void LookAtRunner(CCityBehaviour* pcPeople, uint16 uiWho, STestRunning* psRunning, uint16* puiRun, uint8* puiSeen)
{
	SCityWalker*	psWalker;
	uint8			uiAge;

	psWalker = pcPeople->GetWalkers()->Get(uiWho);
	uiAge = pcPeople->GetCreature(uiWho)->uiAge;
	psRunning->aiMost[uiAge] = Greater(psRunning->aiMost[uiAge], (int32)psWalker->uiBreathMost);
	psRunning->iTooMuch += (psWalker->uiBreath <= psWalker->uiBreathMost) ? 0 : 1;
	if ((psWalker->uiHaste == HA_Jog) && !(*puiSeen & 1))
	{
		psRunning->iJogs++;
		*puiSeen |= 1;
	}
	*puiSeen = (uint8)(*puiSeen | (psWalker->bPuffed ? 2 : 0));
	if (!pcPeople->GetWalkers()->GetRoadside()->IsRunning(uiWho) || psWalker->bRunning || psWalker->sPassing.bRoadRuns)
	{
		*puiRun = 0;
		return;
	}

	*puiRun = (uint16)((psWalker->uiStood == 0) ? *puiRun + 1 : Greater((int32)*puiRun - 1, 0));		//Held up for a moment they get breath back.
	psRunning->iLongest = Greater(psRunning->iLongest, (int32)*puiRun);
	psRunning->iLate += (psWalker->uiHaste == HA_Late) ? 1 : 0;
	psRunning->iJogging += (psWalker->uiHaste == HA_Jog) ? 1 : 0;
	psRunning->iIndoors += (psWalker->uiLeg == WK_Street) ? 0 : 1;
	psRunning->iPuffed += psWalker->bPuffed ? 1 : 0;
	psRunning->iWithChild += (uiAge == CAG_Baby) ? 1 : 0;
	if (*puiSeen & 2)
	{
		psRunning->iRested++;
		*puiSeen = (uint8)(*puiSeen & ~2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are late and those out for a jog run along the streets for as long as they've breath, and then walk until they've some again.
//
//////////////////////////////////////////////////////////////////////////
static void TestRunning(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint16>	auiRun;
	CArrayTemplate<uint8>	auiSeen;
	STestRunning			sRunning;
	uint16					uiWho;
	size					ui;
	int32					iTicks;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, RUNNING_FROM, RUNNING_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	auiRun.Init();
	auiRun.Resize(pcPeople->NumWhos());
	auiRun.Zero();
	auiSeen.Init();
	auiSeen.Resize(pcPeople->NumWhos());
	auiSeen.Zero();
	memset(&sRunning, 0, sizeof(STestRunning));
	for (iTicks = 0; iTicks < RUNNING_MINUTES * TICKS_IN_MINUTE; iTicks++)
	{
		pSimulation->Tick();
		for (ui = 0; ui < pcPeople->NumWhos(); ui++)
		{
			*auiRun.Get(ui) = pcPeople->GetWalkers()->IsWalking((uint16)ui) ? *auiRun.Get(ui) : 0;		//Or the next run would count as more of the last.
		}
		for (ui = 0; ui < pcPeople->GetWalkers()->NumWalking(); ui++)
		{
			uiWho = pcPeople->GetWalkers()->GetWalking(ui);
			LookAtRunner(pcPeople, uiWho, &sRunning, auiRun.Get(uiWho), auiSeen.Get(uiWho));
		}
	}
	gcLogger.Info2("Somebody late ran for ", IntToString(sRunning.iLate / SIMULATION_TICKS_IN_SECOND), " seconds and somebody jogging for ", IntToString(sRunning.iJogging / SIMULATION_TICKS_IN_SECOND), ", on ", IntToString(sRunning.iJogs), " jogs.  The longest was ", IntToString(sRunning.iLongest / SIMULATION_TICKS_IN_SECOND), ", and ", IntToString(sRunning.iRested), " ran again after a rest", NULL);
	AssertTrue(sRunning.iLate > 1000);
	AssertTrue(sRunning.iJogging > 100);
	AssertTrue(sRunning.iJogs > 5);
	AssertTrue(sRunning.iRested > 4);		//Most have slept and eaten, and get there on the breath that they have.
	AssertTrue(sRunning.iLongest <= RUNNING_MOST * SIMULATION_TICKS_IN_SECOND);
	AssertInt(0, sRunning.iIndoors);
	AssertInt(0, sRunning.iPuffed);
	AssertInt(0, sRunning.iTooMuch);
	AssertInt(0, sRunning.iWithChild);

	//The old can run for the shortest, and children for less than any who jog.
	AssertInt(0, sRunning.aiMost[CAG_Baby]);
	AssertTrue(sRunning.aiMost[CAG_Old] > 0);
	AssertTrue(sRunning.aiMost[CAG_Child] > sRunning.aiMost[CAG_Old]);
	AssertTrue(sRunning.aiMost[CAG_Grown] > sRunning.aiMost[CAG_Child]);
	AssertTrue(sRunning.aiMost[CAG_Teen] > sRunning.aiMost[CAG_Child]);
	auiSeen.Kill();
	auiRun.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The tired and the hungry can't run for as long as those who've slept and eaten, and the ill can't at all.  Breath comes back while they aren't on their way.
//
//////////////////////////////////////////////////////////////////////////
static void TestBreath(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SCreature*				psCreature;
	CCityGaits*				pcGaits;
	CPersonCard				cCard;
	uint16					uiRested;
	uint16					uiWho;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, RUNNING_FROM, BREATH_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcGaits = pcPeople->GetGaits();
	for (uiWho = 0; (pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (pcGaits->GetBreathRested(uiWho) == 0) || pcPeople->GetWalkers()->IsWalking(uiWho); uiWho++);
	psCreature = pcPeople->GetCreature(uiWho);
	uiRested = pcGaits->GetBreathRested(uiWho);
	psCreature->auiLevels[CN_Tiredness] = NEED_MET;
	psCreature->auiLevels[CN_Hunger] = NEED_MET;
	AssertShort(uiRested, pcGaits->GetBreathMost(uiWho));
	psCreature->auiLevels[CN_Tiredness] = 20;
	AssertShort((uint16)(uiRested * 2 / 3), pcGaits->GetBreathMost(uiWho));
	psCreature->auiLevels[CN_Hunger] = 20;
	AssertShort((uint16)((uiRested * 2 / 3) * 2 / 3), pcGaits->GetBreathMost(uiWho));

	cCard.Init();
	pcPeople->GetWalkers()->Get(uiWho)->uiBreath = UINT16_MAX;
	cCard.Make(pcPeople, uiWho);
	AssertTrue(abs(cCard.auiMeters[CMT_Stamina] - NEED_MET * 4 / 9) <= 1);
	psCreature->auiLevels[CN_Tiredness] = NEED_MET;
	psCreature->auiLevels[CN_Hunger] = NEED_MET;
	psCreature->auiLevels[CN_Safety] = 77;
	cCard.Make(pcPeople, uiWho);
	AssertInt(NEED_MET, cCard.auiMeters[CMT_Stamina]);
	AssertInt(77, cCard.auiMeters[CMT_Safety]);
	AssertInt(NEED_MET, cCard.auiMeters[CMT_Health]);

	//Out of breath, until they've stood for long enough.
	pcPeople->GetWalkers()->Get(uiWho)->uiBreath = 0;
	pcPeople->GetWalkers()->Get(uiWho)->iBreathAt = pcPeople->GetWalkers()->GetTick();
	AssertInt(0, pcPeople->GetWalkers()->GetBreath(uiWho, uiRested));
	pcPeople->GetWalkers()->Get(uiWho)->iBreathAt -= uiRested / 4;
	AssertTrue(abs(pcPeople->GetWalkers()->GetBreath(uiWho, uiRested) - uiRested / 2) <= 2);
	pcPeople->GetWalkers()->Get(uiWho)->iBreathAt -= uiRested;
	AssertShort(uiRested, pcPeople->GetWalkers()->GetBreath(uiWho, uiRested));

	psCreature->uiUnwell = 2;
	cCard.Make(pcPeople, uiWho);
	AssertInt(0, cCard.auiMeters[CMT_Stamina]);
	AssertTrue((cCard.auiMeters[CMT_Health] > NEED_MET / 4) && (cCard.auiMeters[CMT_Health] < NEED_MET / 2));
	psCreature->uiUnwell = 0;
	AssertTrue(pcPeople->GetHurt()->GoDown(uiWho, HB_Illness));
	cCard.Make(pcPeople, uiWho);
	AssertTrue((cCard.auiMeters[CMT_Health] > 0) && (cCard.auiMeters[CMT_Health] < NEED_MET / 4));

	for (uiWho = 0; pcPeople->GetCreature(uiWho)->uiAge != CAG_Baby; uiWho++);
	cCard.Make(pcPeople, uiWho);
	AssertInt(NEED_MET, cCard.auiMeters[CMT_Stamina]);
	cCard.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityRunning(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2, 288, 288);
	TestBreath(&cCity);
	TestRunning(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

