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
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/Valuables.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_FORCE_TOWN			256
#define TEST_FORCE_PEOPLE		3000
#define TEST_FORCE_THREADS		4
#define TEST_FORCE_STANDS		24
#define TEST_FORCE_FIND			600		//Minutes until there's somebody out of doors, at most.
#define TEST_FORCE_MOST			900		//Minutes that it's watched for.
#define TEST_FORCE_WAIT			60		//Minutes from one to the next.
#define TEST_FORCE_NEAR			6		//Game cells.


//What came of those who had an automatic when the police came for them.
struct STestStands
{
	int32	iTold;
	int32	iHeldOut;
	int32	iCalled;		//How often an enforcer was.
	int32	iDriven;		//And came by van.
	int32	iMet;			//Enforcers who came to where they were.
	int32	iStopped;		//Caught, badly hurt or dead after that.
	int32	iAway;
	int32	iRan;			//Ticks that an enforcer ran.
	int32	iWrong;			//Children and medics who were shot.
	int32	iHurt;			//Enforcers.
};


//////////////////////////////////////////////////////////////////////////
//
// A city whose constables moved up to be enforcers is whole: every offer's holder is there, and so is whoever anybody knows.
//
//////////////////////////////////////////////////////////////////////////
static void TestMadeWhole(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SCreatureTie*			psTie;
	uint32					uiHolder;
	uint32					uiOffer;
	uint16					uiWho;
	uint8					ui;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, (size)TEST_FORCE_PEOPLE, (size)(TEST_FORCE_PEOPLE / 30), 1);
	pcPeople = pSimulation->GetBehaviour();
	iWrong = 0;
	for (uiOffer = 0; uiOffer < pcPeople->GetOffers()->NumOffers(); uiOffer++)
	{
		uiHolder = pcPeople->GetOffers()->Get(uiOffer)->uiHolder;
		iWrong += ((uiHolder != ITEM_NONE) && (uiHolder >= pcPeople->GetItems()->NumHolders())) ? 1 : 0;
	}
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		for (ui = 0; ui < TIES_EACH; ui++)
		{
			psTie = pcPeople->GetTies()->Get(uiWho, ui);
			iWrong += ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->uiWho >= pcPeople->NumWhos())) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// There's one for every so many officers, and each has a van's work at a station.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoIsAnEnforcer(CCityBehaviour* pcPeople)
{
	SPost*	psPost;
	uint16	uiPost;
	uint16	uiVehicle;
	int32	iOfficers;
	int32	iEnforcers;
	int32	iFilled;
	int32	iVans;

	iOfficers = 0;
	iEnforcers = 0;
	iFilled = 0;
	iVans = 0;
	for (uiPost = 0; uiPost < pcPeople->GetWork()->Num(); uiPost++)
	{
		psPost = pcPeople->GetWork()->Get(uiPost);
		iOfficers += (psPost->uiDress == PDR_Police) ? 1 : 0;
		if (psPost->uiDress != PDR_Enforcer)
		{
			continue;
		}
		iEnforcers++;
		iFilled += (psPost->uiWho != BEHAVIOUR_NONE) ? 1 : 0;
		uiVehicle = pcPeople->GetVehicles()->GetOfPost(uiPost);
		AssertTrue(uiVehicle != BEHAVIOUR_NONE);
		AssertInt(VK_ArmouredVan, pcPeople->GetVehicles()->Get(uiVehicle)->uiKind);
		AssertInt(HK_Police, pcPeople->GetParts()->pcHomes->GetArea(psPost->uiWorkplace)->uiKind);
		AssertString("an enforcer", pcPeople->GetWorkOf(uiPost)->szName);
	}
	for (uiVehicle = 0; uiVehicle < pcPeople->GetVehicles()->NumVehicles(); uiVehicle++)
	{
		iVans += (pcPeople->GetVehicles()->Get(uiVehicle)->uiKind == VK_ArmouredVan) ? 1 : 0;
	}
	gcLogger.Info2("With ", IntToString(iOfficers), " officers there are ", IntToString(iEnforcers), " enforcers' posts, ", IntToString(iFilled), " of them filled, and ", IntToString(iVans), " vans", NULL);
	AssertTrue(iVans > 0);
	AssertTrue((iEnforcers > iVans) && (iEnforcers <= iVans * VEHICLE_SHIFTS));
	AssertTrue(iFilled * 4 >= iEnforcers * 3);
	AssertTrue((iEnforcers * 16 >= iOfficers) && (iEnforcers * 4 <= iOfficers));
}


//////////////////////////////////////////////////////////////////////////
//
// Their case while they're not caught, or NULL.
//
//////////////////////////////////////////////////////////////////////////
static SCase* FindOpenCase(CCityBehaviour* pcPeople, uint16 uiWho)
{
	uint8	ui;

	for (ui = 0; ui < pcPeople->GetCases()->Num(); ui++)
	{
		if ((pcPeople->GetCases()->Get(ui)->uiWho == uiWho) && (pcPeople->GetCases()->Get(ui)->uiState < CS_Caught))
		{
			return pcPeople->GetCases()->Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody out of doors who has nothing to do with the police yet, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindGunman(CCityBehaviour* pcPeople, uint16 uiFrom)
{
	uint16	uiWho;
	uint16	ui;

	for (ui = 0; ui < pcPeople->NumWhos(); ui++)
	{
		uiWho = (uint16)((uiFrom + ui) % pcPeople->NumWhos());
		if (pcPeople->IsInStreet(uiWho) && pcPeople->HasHome(uiWho) && pcPeople->GetWeapons()->MayBeAttacked(uiWho) && !pcPeople->GetWeapons()->IsOnDuty(uiWho) && !pcPeople->GetCases()->IsLockedUp(uiWho) &&
			(FindOpenCase(pcPeople, uiWho) == NULL) && (pcPeople->GetCases()->FindOf(uiWho, CS_Caught) == NULL) && (pcPeople->GetWeapons()->Get(uiWho) == WE_None))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody grown who tells of them, as they've never met.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindTeller(CCityBehaviour* pcPeople, uint16 uiWho)
{
	uint16	ui;

	for (ui = 0; ui < pcPeople->NumWhos(); ui++)
	{
		if ((ui != uiWho) && (pcPeople->GetCreature(ui)->uiAge == CAG_Grown) && (GetScaleSide(pcPeople->GetPerson(ui)->uiScales, PSC_Honest) != SS_Second) && (pcPeople->GetTies()->Find(ui, uiWho) == NULL))
		{
			return ui;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// From when the police have been told of somebody until there's an end to it.
//
//////////////////////////////////////////////////////////////////////////
static void WatchGunman(CCitySimulation* pcSimulation, uint16 uiWho, STestStands* psStands)
{
	CCityBehaviour*	pcPeople;
	SCase*			psCase;
	uint16			uiEnforcer;
	uint16			uiMinute;
	uint16			ui;
	bool			bHeldOut;
	bool			bDriven;
	bool			bMet;
	bool			bStopped;
	bool			bGaveUp;		//Some are fined after that, or let go by an officer who's paid for it.

	pcPeople = pcSimulation->GetBehaviour();
	uiEnforcer = BEHAVIOUR_NONE;
	bHeldOut = false;
	bDriven = false;
	bMet = false;
	bGaveUp = false;
	for (uiMinute = 0; uiMinute < TEST_FORCE_MOST; uiMinute++)
	{
		psCase = FindOpenCase(pcPeople, uiWho);
		if ((psCase == NULL) || (pcPeople->GetCreature(uiWho)->uiLife != CLF_Well))
		{
			break;
		}
		bHeldOut = bHeldOut || (psCase->uiStand == SO_HoldsOut);
		bGaveUp = bGaveUp || (psCase->uiStand == SO_GivesUp);
		uiEnforcer = (psCase->uiEnforcer != BEHAVIOUR_NONE) ? psCase->uiEnforcer : uiEnforcer;
		for (ui = 0; ui < TICKS_IN_MINUTE; ui++)
		{
			pcSimulation->Tick();
			if ((uiEnforcer == BEHAVIOUR_NONE) || (pcPeople->GetTaskOf(uiEnforcer) != PTA_Enforce))
			{
				continue;
			}
			bDriven = bDriven || pcPeople->GetWalkers()->IsInVehicle(uiEnforcer);
			bMet = bMet || (pcPeople->GetWeapons()->GetShotFar(uiEnforcer, uiWho) <= TEST_FORCE_NEAR);
			psStands->iRan += (pcPeople->GetWalkers()->IsWalking(uiEnforcer) && pcPeople->GetWalkers()->Get(uiEnforcer)->bRunning) ? 1 : 0;
		}
	}
	bStopped = (pcPeople->GetCreature(uiWho)->uiLife != CLF_Well) || (pcPeople->GetCases()->FindOf(uiWho, CS_Caught) != NULL);
	psStands->iHeldOut += bHeldOut ? 1 : 0;
	psStands->iCalled += (uiEnforcer != BEHAVIOUR_NONE) ? 1 : 0;
	psStands->iDriven += bDriven ? 1 : 0;
	psStands->iMet += bMet ? 1 : 0;
	psStands->iStopped += (bMet && (bStopped || bGaveUp)) ? 1 : 0;
	psStands->iAway += bStopped ? 0 : 1;
	psStands->iHurt += ((uiEnforcer != BEHAVIOUR_NONE) && (pcPeople->GetCreature(uiEnforcer)->uiLife != CLF_Well)) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How many who're badly hurt or dead were shot and never should be.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWronglyShot(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	size	ui;
	int32	iWrong;

	iWrong = 0;
	for (ui = 0; ui < pcPeople->GetHurt()->Num(); ui++)
	{
		uiWho = pcPeople->GetHurt()->Get(ui)->uiWho;
		iWrong += ((pcPeople->GetHurt()->Get(ui)->uiBy == HB_Shot) && ((pcPeople->GetCreature(uiWho)->uiAge < CAG_Grown) || (pcPeople->GetPerson(uiWho)->uiDress == PDR_Medical) || (pcPeople->GetPerson(uiWho)->uiDress == PDR_StreetMedic))) ? 1 : 0;
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of those who have an automatic when the police come for them hold out, and then an enforcer comes by van, walks up to them and there's an end
// to it.
//
//////////////////////////////////////////////////////////////////////////
static void TestStandsInStreets(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	STestStands		sStands;
	SCase*			psCase;
	uint16			uiWho;
	uint16			uiMinute;
	int32			i;

	pcPeople = pcSimulation->GetBehaviour();
	memset(&sStands, 0, sizeof(STestStands));
	for (i = 0; i < TEST_FORCE_STANDS; i++)
	{
		uiWho = FindGunman(pcPeople, (uint16)(i * 131));
		for (uiMinute = 0; (uiMinute < TEST_FORCE_FIND) && (uiWho == BEHAVIOUR_NONE); uiMinute++)
		{
			TickMinutes(pcSimulation, 1);
			uiWho = FindGunman(pcPeople, (uint16)(i * 131));
		}
		AssertTrue(uiWho != BEHAVIOUR_NONE);
		AssertTrue(pcPeople->GetBelongings()->Add(pcPeople->GetPerson(uiWho)->uiHousehold, VA_Automatic, uiWho));
		pcPeople->GetCases()->AddReport(uiWho, FindTeller(pcPeople, uiWho), CK_Killing, FindTeller(pcPeople, uiWho));
		psCase = FindOpenCase(pcPeople, uiWho);
		AssertTrue(psCase != NULL);
		psCase->uiState = CS_Told;
		psCase->uiUntil = (uint16)(pcPeople->GetNow() + MINUTES_IN_DAY);
		sStands.iTold++;
		WatchGunman(pcSimulation, uiWho, &sStands);
		sStands.iWrong += CountWronglyShot(pcPeople);
		TickMinutes(pcSimulation, TEST_FORCE_WAIT);
	}
	gcLogger.Info2("Of ", IntToString(sStands.iTold), " with an automatic whom the police came for ", IntToString(sStands.iHeldOut), " held out, an enforcer was called to ", IntToString(sStands.iCalled), ", came by van to ", IntToString(sStands.iDriven), " and met ", IntToString(sStands.iMet), ", ", IntToString(sStands.iStopped), " of those were stopped, and ", IntToString(sStands.iAway), " got away in all", NULL);
	AssertInt(0, sStands.iWrong);
	AssertInt(0, sStands.iRan);
	AssertInt(0, sStands.iHurt);
	AssertTrue(sStands.iHeldOut > 0);
	AssertTrue(sStands.iDriven > 0);
	AssertTrue(sStands.iMet > 0);
	AssertInt(sStands.iMet, sStands.iStopped);
	AssertTrue(sStands.iAway * 2 < sStands.iTold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityEnforcers(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 14, TEST_FORCE_TOWN, TEST_FORCE_TOWN);
	TestMadeWhole(&cCity);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 9 * 60, (size)TEST_FORCE_PEOPLE, (size)(TEST_FORCE_PEOPLE / 30), TEST_FORCE_THREADS);
	TestWhoIsAnEnforcer(pSimulation->GetBehaviour());
	TestStandsInStreets(&pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
