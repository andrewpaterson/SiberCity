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
#include <string.h>
#include "BaseLib/Logger.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PeopleShown.h"
#include "SiberCityLib/WorkMovements.h"
#include "SiberCityLib/WorkTables.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define WORKING_PEOPLE	1200
#define WORKING_FROM	(6 * 60)
#define WORKING_LOOKS	12
#define WORKING_KINDS	6		//Movements that are seen, at least.


//////////////////////////////////////////////////////////////////////////
//
// In which poses those who eat sitting down and those who play on the ground are seen, while nobody talks to them.
//
//////////////////////////////////////////////////////////////////////////
static void CountAtLeisure(CCityBehaviour* pcPeople, uint16 uiWho, int32* aiEating, int32* aiPlaying)
{
	const STaskStep*	psStep;
	SPersonShown		sShown;
	uint16				uiTask;

	uiTask = pcPeople->GetTaskOf(uiWho);
	psStep = pcPeople->GetSteps()->GetStep(uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Do) || (pcPeople->GetTalks()->Get(uiWho)->uiWith != BEHAVIOUR_NONE) || !pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown))
	{
		return;
	}
	if (sShown.bOn && ((uiTask == PTA_EatAtHome) || (uiTask == PTA_EatOut) || (uiTask == PTA_EatAtStall) || (uiTask == PTA_EatLunch)))
	{
		aiEating[sShown.ePose]++;
	}
	if ((uiTask == PTA_PlayOnFloor) || (uiTask == PTA_PlayOutside))
	{
		aiPlaying[sShown.ePose]++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At so many times in a morning those who work are seen at it with their hands, and whoever's talking or has nobody to serve isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestCityWorking(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	const SWorkKind*		psKind;
	SPersonShown			sShown;
	SWorkMoment				sMoment;
	int32					aiSeen[WV_Max];
	int32					aiEating[PO_Max];
	int32					aiPlaying[PO_Max];
	uint16					uiWho;
	int32					iLook;
	int32					iKinds;
	int32					iWorking;
	int32					iWrong;
	int32					iIdle;
	int32					i;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 6, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, WORKING_FROM, WORKING_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	for (i = 0; i < WV_Max; i++)
	{
		aiSeen[i] = 0;
	}
	memset(aiEating, 0, sizeof(aiEating));
	memset(aiPlaying, 0, sizeof(aiPlaying));
	iWorking = 0;
	iWrong = 0;
	iIdle = 0;
	TickMinutes(&pSimulation, 3 * 60);
	for (iLook = 0; iLook < WORKING_LOOKS; iLook++)
	{
		TickMinutes(&pSimulation, 15);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			CountAtLeisure(pcPeople, uiWho, aiEating, aiPlaying);
			psKind = pcPeople->GetWorkAtHand(uiWho);
			if ((psKind == NULL) || (psKind->uiMovement == WV_None) || !pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown))
			{
				continue;
			}
			sMoment = GetWorkMoment((EWorkMovement)psKind->uiMovement, uiWho, pcPeople->GetTicks());
			if (pcPeople->IsWithoutCustomers(uiWho))
			{
				iWrong += ((sShown.ePose == sMoment.ePose) && (sMoment.eThing != TH_None)) ? 1 : 0;
				continue;
			}
			if ((sShown.ePose != sMoment.ePose) || (sShown.eCarried != sMoment.eThing))
			{
				iIdle++;
				continue;
			}
			aiSeen[psKind->uiMovement]++;
			iWorking++;
			iWrong += ((sMoment.eThing != TH_None) && (pcPeople->GetTalks()->Get(uiWho)->uiWith != BEHAVIOUR_NONE)) ? 1 : 0;
			iWrong += (IsWorkSitting((EWorkMovement)psKind->uiMovement) && !sShown.bOn) ? 1 : 0;
		}
	}
	iKinds = 0;
	for (i = 0; i < WV_Max; i++)
	{
		iKinds += (aiSeen[i] > 0) ? 1 : 0;
		gcLogger.Info2(GetWorkMovementName((EWorkMovement)i), " ", IntToString(aiSeen[i]), NULL);
	}
	gcLogger.Info2(IntToString(iWorking), " seen at their work, ", IntToString(iIdle), " not at it just then", NULL);
	gcLogger.Info2("Eating ", IntToString(aiEating[PO_SittingForward]), " looked at it, ", IntToString(aiEating[PO_SittingReaching]), " took some and ", IntToString(aiEating[PO_SittingToHead]), " had it in their mouths", NULL);
	gcLogger.Info2("Playing ", IntToString(aiPlaying[PO_CrouchingForward] + aiPlaying[PO_CrouchingReaching]), " were down on the ground and ", IntToString(aiPlaying[PO_StandingHandsUp] + aiPlaying[PO_StandingReaching]), " were up", NULL);
	AssertTrue((aiEating[PO_SittingForward] > aiEating[PO_SittingToHead]) && (aiEating[PO_SittingToHead] > 0) && (aiEating[PO_SittingReaching] > 0));
	AssertTrue((aiPlaying[PO_CrouchingForward] > 0) && (aiPlaying[PO_CrouchingReaching] > 0) && (aiPlaying[PO_StandingHandsUp] + aiPlaying[PO_StandingReaching] > 0));
	AssertInt(0, aiSeen[WV_Eating] + aiSeen[WV_Playing]);
	AssertInt(0, iWrong);
	AssertTrue(iKinds >= WORKING_KINDS);
	AssertTrue(iWorking > iIdle * 3);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}

