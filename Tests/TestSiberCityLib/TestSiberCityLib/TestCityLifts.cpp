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
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/PeopleShown.h"
#include "SiberCityLib/WorkTables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_LIFTS_LEFT		5			//Minutes that somebody nobody's coming for may still wait.
#define TEST_LIFTS_PEOPLE	9000
#define TEST_LIFTS_TICKS	(11 * 60 * TICKS_IN_MINUTE)		//From four in the afternoon until three at night.
#define TEST_LIFTS_ILL		160								//Who are made too ill to walk far.
#define TEST_LIFTS_ILL_AT	(4 * 60 * TICKS_IN_MINUTE)		//Once those who drive by night have come to work.
#define TEST_LIFTS_UNWELL	9								//Days.

#define TEST_LIFTS_CALLED	1		//They've called for somebody to drive them,
#define TEST_LIFTS_MET		2		//they've been met,
#define TEST_LIFTS_DRIVEN	4		//and they've been driven.
#define TEST_LIFTS_WARD		8		//It's an ambulance that they wait for or are in,
#define TEST_LIFTS_RUNG		16		//and somebody has gone to a telephone for it.


//What was seen of those who are driven.
struct STestLifts
{
	int32	iTaxis;			//Those that somebody was seen to go in,
	int32	iWards;			//and the same of ambulances.
	int32	iCalled;
	int32	iWrong;
	int32	iNotBehind;	//Who aren't in the back of the taxi that they're driven in.
	int32	iMet;		//Who are very ill and have been met by whoever drives an ambulance.
	int32	iRung;
	int32	iInBed;		//Who were brought to a ward,
	int32	iGaveUp;	//and who weren't.
};


//////////////////////////////////////////////////////////////////////////
//
// Each taxi is somebody's who drives it for a living, it's kept by their home, and nobody else who lives there has that work.  One of them may have
// lost it in the city's first minute, by living too far from where it waits.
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
	int32			iIdle;
	int32			iWrong;

	pcVehicles = pcPeople->GetVehicles();
	iTaxis = 0;
	iIdle = 0;
	iWrong = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		uiPost = psVehicle->auiPosts[0];
		if (!pcVehicles->IsTaxi(psVehicle))
		{
			iWrong += ((uiPost != BEHAVIOUR_NONE) && (pcPeople->GetWork()->Get(uiPost)->uiTask == PTA_DriveTaxi)) ? 1 : 0;
			continue;
		}
		iTaxis++;
		iWrong += ((psVehicle->uiOwnerKind == VO_Household) && (uiPost != BEHAVIOUR_NONE)) ? 0 : 1;
		if (uiPost != BEHAVIOUR_NONE)
		{
			psPost = pcPeople->GetWork()->Get(uiPost);
			iWrong += (psPost->uiTask == PTA_DriveTaxi) ? 0 : 1;
			iIdle += (psPost->uiWho == BEHAVIOUR_NONE) ? 1 : 0;
			iWrong += ((psPost->uiWho == BEHAVIOUR_NONE) || (pcPeople->GetPerson(psPost->uiWho)->uiHousehold == psVehicle->uiOwner)) ? 0 : 1;
			iWrong += (pcPeople->GetWorkOf(uiPost) == GetWorkKind(FindDriverKind(HK_None, VK_Car))) ? 0 : 1;
		}
	}
	AssertTrue(iTaxis > TEST_LIFTS_PEOPLE / 400);
	AssertTrue(iIdle <= 1);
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
	SCarried*		psCarried;
	size			ui;
	uint16			uiVehicle;
	bool			bTaxi;

	pcDrives = pcPeople->GetDrives();
	pcVehicles = pcPeople->GetVehicles();
	for (ui = 0; ui < pcPeople->GetGivenLifts()->NumLifts(); ui++)
	{
		psLift = pcPeople->GetGivenLifts()->GetLift(ui);
		psSeen->iWrong += ((psLift->uiWho != psLift->uiDriver) && IsFareTask(pcPeople->GetWork()->Get(pcPeople->GetPerson(psLift->uiDriver)->uiPost)->uiTask)) ? 0 : 1;
		psSeen->iWrong += (!psLift->bGoing || psLift->bMet) ? 0 : 1;
		if (psLift->bWard)
		{
			*pauiSeen->Get(psLift->uiWho) |= TEST_LIFTS_WARD;
			psSeen->iWrong += ((psLift->uiCaller != BEHAVIOUR_NONE) && pcDrives->IsUnderWay(psLift->uiVehicle)) ? 1 : 0;		//Nobody has told them.
			psSeen->iWrong += ((pcPeople->GetTaskOf(psLift->uiWho) == PTA_BeCarried) && (pcPeople->GetGivenLifts()->GetCarrierOf(psLift->uiWho) != psLift->uiDriver)) ? 1 : 0;
		}
		if ((psLift->uiCaller != BEHAVIOUR_NONE) && ((*pauiSeen->Get(psLift->uiWho) & TEST_LIFTS_RUNG) == 0))
		{
			*pauiSeen->Get(psLift->uiWho) |= TEST_LIFTS_RUNG;
			psSeen->iRung++;
		}
		if (psLift->bMet && (psLift->sWant.uiTask == PTA_LieInWard) && ((*pauiSeen->Get(psLift->uiWho) & TEST_LIFTS_MET) == 0))
		{
			*pauiSeen->Get(psLift->uiWho) |= TEST_LIFTS_MET;
			psSeen->iMet++;
		}
		if ((*pauiSeen->Get(psLift->uiWho) & TEST_LIFTS_CALLED) == 0)
		{
			*pauiSeen->Get(psLift->uiWho) |= TEST_LIFTS_CALLED;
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
		if ((*pauiSeen->Get(psDrive->auiRiders[1]) & (TEST_LIFTS_CALLED | TEST_LIFTS_DRIVEN)) == TEST_LIFTS_CALLED)
		{
			*pauiSeen->Get(psDrive->auiRiders[1]) |= TEST_LIFTS_DRIVEN;
			(bTaxi ? psSeen->iTaxis : psSeen->iWards)++;
			psSeen->iWrong += (!bTaxi && (pcPeople->GetTaskOf(psDrive->auiRiders[1]) != PTA_LieInWard)) ? 1 : 0;
			pcPeople->GetPeopleShown()->FindCarried();
			psCarried = pcPeople->GetPeopleShown()->GetCarried()->Get(psDrive->auiRiders[1]);
			psSeen->iNotBehind += (bTaxi && ((psCarried->uiVehicle != GetOwnedNumber(pcPeople, uiVehicle)) || (GetCarrier(VK_Car)->asPlaces[psCarried->uiPlace].iAlong > 0))) ? 1 : 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those whom an ambulance was called for and isn't any more, who should be in a bed.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtBeds(CCityBehaviour* pcPeople, CArrayTemplate<uint8>* pauiSeen, STestLifts* psSeen)
{
	uint16	uiWho;
	size	ui;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if ((*pauiSeen->Get(uiWho) & TEST_LIFTS_WARD) == 0)
		{
			continue;
		}
		for (ui = 0; (ui < pcPeople->GetGivenLifts()->NumLifts()) && (pcPeople->GetGivenLifts()->GetLift(ui)->uiWho != uiWho); ui++)
		{
		}
		if (ui == pcPeople->GetGivenLifts()->NumLifts())
		{
			*pauiSeen->Get(uiWho) &= (uint8)~TEST_LIFTS_WARD;
			(((pcPeople->GetTaskOf(uiWho) == PTA_LieInWard) || (pcPeople->GetTaskOf(uiWho) == PTA_BeHealed)) ? psSeen->iInBed : psSeen->iGaveUp)++;		//The badly hurt have a healing tank.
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
// Somebody waiting to be driven by nobody.  They see that at their next turn.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLeftWaiting(CCityBehaviour* pcPeople, uint16 uiWho)
{
	size	ui;

	if (pcPeople->GetTaskOf(uiWho) != PTA_AwaitLift)
	{
		return false;
	}
	for (ui = 0; ui < pcPeople->GetGivenLifts()->NumLifts(); ui++)
	{
		if (pcPeople->GetGivenLifts()->GetLift(ui)->uiWho == uiWho)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// People go home from the bars by taxi, and those who are very ill to a ward by ambulance.  Nobody waits for one that isn't coming.
//
//////////////////////////////////////////////////////////////////////////
static void TestLifts(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint8>	auiSeen;	//TEST_LIFTS_..., by person.
	STestLifts				sSeen;
	uint16					uiWho;
	int32					iTick;
	int32					iWaiting;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 16 * 60, (size)TEST_LIFTS_PEOPLE);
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
		LookAtBeds(pcPeople, &auiSeen, &sSeen);
	}
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		*auiSeen.Get(uiWho) = (uint8)(IsLeftWaiting(pcPeople, uiWho) ? 1 : 0);
	}
	for (iTick = 0; iTick < TEST_LIFTS_LEFT * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
	}
	iWaiting = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iWaiting += ((*auiSeen.Get(uiWho) != 0) && IsLeftWaiting(pcPeople, uiWho)) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(sSeen.iCalled), " called for somebody to drive them: ", IntToString(sSeen.iTaxis), " went by taxi and ", IntToString(sSeen.iWards), " by ambulance, whose drivers met ", IntToString(sSeen.iMet), "; ", IntToString(sSeen.iRung), " were rung for, ", IntToString(sSeen.iInBed), " got to a bed and ", IntToString(sSeen.iGaveUp), " didn't", NULL);
	AssertInt(0, sSeen.iWrong);
	AssertInt(0, sSeen.iNotBehind);
	AssertTrue(sSeen.iTaxis > 1);		//From 3 to 15 of them, by the town.
	AssertTrue(sSeen.iMet > 0);
	AssertTrue(sSeen.iRung > 0);
	AssertTrue(sSeen.iInBed > 0);
	AssertTrue(sSeen.iGaveUp * 3 <= Greater(sSeen.iInBed, 3));		//One in nine does, over many cities, and one may however few they are.
	AssertInt(0, iWaiting);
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
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 5, 512, 512);
	TestLifts(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
