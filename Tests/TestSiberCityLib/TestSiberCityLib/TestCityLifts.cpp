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
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/WorkTables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_LIFTS_PEOPLE	9000
#define TEST_LIFTS_TICKS	(11 * 60 * TICKS_IN_MINUTE)		//From four in the afternoon until three at night.
#define TEST_LIFTS_ILL		160								//Who are made too ill to walk far.
#define TEST_LIFTS_ILL_AT	(4 * 60 * TICKS_IN_MINUTE)		//Once those who drive by night have come to work.
#define TEST_LIFTS_UNWELL	9								//Days.


//What was seen of those who are driven.
struct STestLifts
{
	int32	iTaxis;			//Those that somebody was seen to go in,
	int32	iWards;			//and the same of ambulances.
	int32	iCalled;
	int32	iWrong;
};


//////////////////////////////////////////////////////////////////////////
//
// Each taxi is somebody's who drives it for a living, it's kept by their home, and nobody else who lives there has that work.
//
//////////////////////////////////////////////////////////////////////////
static void TestTaxis(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	SPost*			psPost;
	uint16			uiPost;
	uint16			ui;
	int32			iTaxis;
	int32			iWrong;

	pcVehicles = pcPeople->GetVehicles();
	iTaxis = 0;
	iWrong = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		uiPost = psVehicle->auiPosts[0];
		if (!pcVehicles->IsTaxi(psVehicle))
		{
			iWrong += ((uiPost != BEHAVIOUR_NONE) && (pcPeople->GetPost(uiPost)->uiTask == PTA_DriveTaxi)) ? 1 : 0;
			continue;
		}
		iTaxis++;
		iWrong += ((psVehicle->uiOwnerKind == VO_Household) && (uiPost != BEHAVIOUR_NONE)) ? 0 : 1;
		if (uiPost != BEHAVIOUR_NONE)
		{
			psPost = pcPeople->GetPost(uiPost);
			iWrong += (psPost->uiTask == PTA_DriveTaxi) ? 0 : 1;
			iWrong += ((psPost->uiWho != BEHAVIOUR_NONE) && (pcPeople->GetPerson(psPost->uiWho)->uiHousehold == psVehicle->uiOwner)) ? 0 : 1;
			iWrong += (pcPeople->GetWorkOf(uiPost) == GetWorkKind(FindDriverKind(HK_None, VK_Car))) ? 0 : 1;
		}
	}
	AssertTrue(iTaxis > TEST_LIFTS_PEOPLE / 400);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's driven in a taxi or an ambulance called for it, and those in an ambulance are on their way to a ward.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtLifts(CCityBehaviour* pcPeople, CArrayTemplate<uint8>* pauiSeen, STestLifts* psSeen)
{
	CCityDrives*	pcDrives;
	COwnedVehicles*	pcVehicles;
	SLift*			psLift;
	SCityDrive*		psDrive;
	size			ui;
	uint16			uiVehicle;
	bool			bTaxi;

	pcDrives = pcPeople->GetDrives();
	pcVehicles = pcPeople->GetVehicles();
	for (ui = 0; ui < pcPeople->NumLifts(); ui++)
	{
		psLift = pcPeople->GetLift(ui);
		psSeen->iWrong += ((psLift->uiWho != psLift->uiDriver) && IsFareTask(pcPeople->GetPost(pcPeople->GetPerson(psLift->uiDriver)->uiPost)->uiTask)) ? 0 : 1;
		psSeen->iWrong += (!psLift->bGoing || psLift->bMet) ? 0 : 1;
		if (*pauiSeen->Get(psLift->uiWho) == 0)
		{
			*pauiSeen->Get(psLift->uiWho) = 1;
			psSeen->iCalled++;
		}
	}
	for (ui = 0; ui < pcDrives->NumTaken(); ui++)
	{
		uiVehicle = pcDrives->GetTakenVehicle(ui);
		psDrive = pcDrives->GetTaken(ui);
		bTaxi = pcVehicles->IsTaxi(pcVehicles->Get(uiVehicle));
		if ((!bTaxi && (pcVehicles->Get(uiVehicle)->uiKind != VK_Ambulance)) || !pcDrives->IsUnderWay(uiVehicle) || (psDrive->uiRiders < 2) || !IsFareTask(pcPeople->GetTaskOf(psDrive->auiRiders[0])))
		{
			continue;
		}
		if (*pauiSeen->Get(psDrive->auiRiders[1]) == 1)
		{
			*pauiSeen->Get(psDrive->auiRiders[1]) = 2;
			(bTaxi ? psSeen->iTaxis : psSeen->iWards)++;
			psSeen->iWrong += (!bTaxi && (pcPeople->GetTaskOf(psDrive->auiRiders[1]) != PTA_LieInWard)) ? 1 : 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeIll(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	int32	iIll;

	iIll = 0;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iIll < TEST_LIFTS_ILL); uiWho += 37)
	{
		if (pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown)
		{
			pcPeople->GetCreature(uiWho)->uiUnwell = TEST_LIFTS_UNWELL;
			iIll++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// People go home from the bars by taxi, and those who are very ill to a ward by ambulance.  Nobody waits for one that isn't coming.
//
//////////////////////////////////////////////////////////////////////////
static void TestLifts(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint8>	auiSeen;	//By person: 1 once they've called for one, 2 once they've been in it.
	STestLifts				sSeen;
	uint16					uiWho;
	int32					iTick;
	int32					iWaiting;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 16 * 60, (size)TEST_LIFTS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	TestTaxis(pcPeople);
	memset(&sSeen, 0, sizeof(STestLifts));
	InitFilled(&auiSeen, pcPeople->NumWhos(), (uint8)0);
	for (iTick = 0; iTick < TEST_LIFTS_TICKS; iTick++)
	{
		if (iTick == TEST_LIFTS_ILL_AT)
		{
			MakeIll(pcPeople);
		}
		pSimulation->Tick();
		LookAtLifts(pcPeople, &auiSeen, &sSeen);
	}
	iWaiting = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iWaiting += (pcPeople->GetTaskOf(uiWho) == PTA_AwaitLift) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(sSeen.iCalled), " called for somebody to drive them: ", IntToString(sSeen.iTaxis), " went by taxi and ", IntToString(sSeen.iWards), " by ambulance", NULL);
	AssertInt(0, sSeen.iWrong);
	AssertTrue(sSeen.iTaxis > 3);
	AssertTrue(sSeen.iWards > 0);
	AssertTrue((size)iWaiting <= pcPeople->NumLifts());
	auiSeen.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLifts(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(3, 512, 512);
	TestLifts(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}
