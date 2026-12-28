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
#include "SiberCityLib/ParkingPlaces.h"
#include "SiberCityLib/WorkTables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_ROUNDS_PEOPLE	4000
#define TEST_ROUNDS_OTHERS	20								//Vehicles that just drive about.
#define TEST_ROUNDS_TICKS	(21 * 60 * TICKS_IN_MINUTE)		//From six in the morning until three at night.
#define TEST_ROUNDS_LOOKS	10								//Ticks between them.
#define TEST_ROUNDS_AWAY	60								//Game cells from where it belongs.


//What was seen of a day of deliveries.
struct STestRounds
{
	int32	iStops;			//That something was brought to.
	int32	iToShops;
	int32	iFetched;		//Sacks of rubbish taken out of a building's bins.
	int32	iAtWork;		//Where whoever brought it works, and so there was no need.
	int32	iUnfilled;		//Shops' shelves that were empty after it.
	int32	iWithout;		//Brought by somebody whose vehicle isn't near.
	int32	iOwnTaken;		//Places of a vehicle's own that another has stood in.
};


//////////////////////////////////////////////////////////////////////////
//
// Each vehicle of a workplace has somebody whose work it is to drive it, there and nowhere else, at a spot that no other driver has.
//
//////////////////////////////////////////////////////////////////////////
static void TestDrivers(CCityBehaviour* pcPeople)
{
	COwnedVehicles*		pcVehicles;
	SOwnedVehicle*		psVehicle;
	SPost*				psPost;
	const SWorkKind*	psKind;
	uint16				uiPost;
	uint16				ui;
	uint16				uiOther;
	int32				iDrivers;
	int32				iHired;
	int32				iCollectors;
	int32				iWrong;

	pcVehicles = pcPeople->GetVehicles();
	AssertTrue(pcVehicles->HasDrivers());
	iDrivers = 0;
	iHired = 0;
	iCollectors = 0;
	iWrong = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		iWrong += ((psVehicle->uiOwnPlace == BEHAVIOUR_NONE) == (psVehicle->uiOwnerKind == VO_Household)) ? 0 : 1;
		uiPost = psVehicle->auiPosts[0];
		if (uiPost == BEHAVIOUR_NONE)
		{
			continue;
		}
		iDrivers++;
		psPost = pcPeople->GetPost(uiPost);
		psKind = pcPeople->GetWorkOf(uiPost);
		iHired += (psPost->uiWho != BEHAVIOUR_NONE) ? 1 : 0;
		iWrong += ((psVehicle->uiOwnerKind != VO_Household) && (psPost->uiWorkplace == psVehicle->uiOwner) && IsDriverTask(psPost->uiTask)) ? 0 : 1;
		iWrong += ((psVehicle->uiKind == VK_RubbishTruck) == (psPost->uiTask == PTA_Collect)) ? 0 : 1;
		iCollectors += (psPost->uiTask == PTA_Collect) ? 1 : 0;
		iWrong += (psKind == GetWorkKind(FindDriverKind(pcPeople->GetParts()->pcHomes->GetArea(psVehicle->uiOwner)->uiKind, psPost->uiTask))) ? 0 : 1;
		iWrong += (pcVehicles->GetOfPost(uiPost) == ui) ? 0 : 1;
		for (uiOther = 0; uiOther < ui; uiOther++)
		{
			if (pcVehicles->Get(uiOther)->auiPosts[0] != BEHAVIOUR_NONE)
			{
				iWrong += (pcPeople->GetPostSpot(pcVehicles->Get(uiOther)->auiPosts[0]) == pcPeople->GetPostSpot(uiPost)) ? 1 : 0;
			}
		}
	}
	AssertTrue(iDrivers > 50);
	AssertTrue(iCollectors > 0);
	AssertTrue(iHired * 10 > iDrivers * 7);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody who has just brought something did it with, and what's on the shelf of the shop that they're in now.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtStop(CCityBehaviour* pcPeople, uint16 uiWho, STestRounds* psSeen)
{
	COwnedVehicles*	pcVehicles;
	SParkingPlace*	psPlace;
	SInt32Vec2		sAt;
	uint16			uiPost;
	uint32			uiShelf;

	pcVehicles = pcPeople->GetVehicles();
	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	psPlace = pcVehicles->GetPlace(pcVehicles->Get(pcVehicles->GetOfPost(uiPost))->uiPlace);
	sAt = pcPeople->GetParts()->pcWays->GetStreetCell(pcPeople->GetPlace(uiWho));
	psSeen->iStops++;
	psSeen->iAtWork += pcPeople->GetPlace(uiWho).Is(pcPeople->GetPost(uiPost)->sPlace) ? 1 : 0;
	psSeen->iWithout += (GetCellsApart(sAt, SInt32Vec2(psPlace->uiX, psPlace->uiY)) > TEST_ROUNDS_AWAY) ? 1 : 0;
	uiShelf = pcPeople->FindShelf(pcPeople->GetPlace(uiWho));
	if (uiShelf != ITEM_NONE)
	{
		psSeen->iToShops++;
		psSeen->iUnfilled += (pcPeople->GetItems()->GetFirstHeld(uiShelf) == ITEM_NONE) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As if everything had been sold.
//
//////////////////////////////////////////////////////////////////////////
static void EmptyShelves(CCityBehaviour* pcPeople)
{
	uint32	uiShelf;
	uint32	uiItem;
	uint16	ui;

	for (ui = 0; ui < pcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		uiShelf = pcPeople->GetShelf(ui);
		for (uiItem = (uiShelf != ITEM_NONE) ? pcPeople->GetItems()->GetFirstHeld(uiShelf) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetFirstHeld(uiShelf))
		{
			pcPeople->GetItems()->Remove(uiItem);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many vehicles that somebody drives for their work stand far from where they belong.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountAway(CCityBehaviour* pcPeople, int32* piAll)
{
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	SParkingPlace*	psPlace;
	uint16			ui;
	int32			iAway;

	pcVehicles = pcPeople->GetVehicles();
	iAway = 0;
	*piAll = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		if (psVehicle->auiPosts[0] != BEHAVIOUR_NONE)
		{
			(*piAll)++;
			psPlace = pcVehicles->GetPlace(psVehicle->uiPlace);
			iAway += (GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(pcPeople->GetPost(psVehicle->auiPosts[0])->sPlace)) > TEST_ROUNDS_AWAY) ? 1 : 0;
		}
	}
	return iAway;
}


//////////////////////////////////////////////////////////////////////////
//
// Over a day things are brought to shops and works, sooner to those that have sold out, by those whose work it is, with what they drive for it, which are back where they
// belong in the night.  Nothing else stands in a place that's kept for one of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestDayOfRounds(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	COwnedVehicles*			pcVehicles;
	SOwnedVehicle*			psVehicle;
	CArrayTemplate<uint8>	auiSteps;	//By vehicle, that its driver was at.
	STestRounds				sSeen;
	uint16					uiWho;
	uint16					uiAt;
	uint16					uiTask;
	uint8					uiStep;
	uint16					ui;
	int32					iTick;
	int32					iAway;
	int32					iAll;

	pcPeople = pcSimulation->GetBehaviour();
	pcVehicles = pcPeople->GetVehicles();
	memset(&sSeen, 0, sizeof(STestRounds));
	InitFilled(&auiSteps, pcVehicles->NumVehicles(), (uint8)0);
	for (iTick = 0; iTick < TEST_ROUNDS_TICKS; iTick++)
	{
		pcSimulation->Tick();
		for (ui = 0; (iTick % TEST_ROUNDS_LOOKS == 0) && (ui < pcVehicles->NumVehicles()); ui++)
		{
			psVehicle = pcVehicles->Get(ui);
			uiAt = pcVehicles->GetOwnerOfPlace(psVehicle->uiPlace);
			sSeen.iOwnTaken += ((uiAt != BEHAVIOUR_NONE) && (uiAt != ui)) ? 1 : 0;
			uiWho = (psVehicle->auiPosts[0] != BEHAVIOUR_NONE) ? pcPeople->GetPost(psVehicle->auiPosts[0])->uiWho : (uint16)BEHAVIOUR_NONE;
			if (uiWho == BEHAVIOUR_NONE)
			{
				continue;
			}
			uiTask = pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask;
			uiStep = pcPeople->IsOnRound(uiWho) ? (uint8)pcPeople->GetSteps()->Get(uiWho)->uiStep : (uint8)0;
			if ((uiStep == *auiSteps.Get(ui) + 1) && (gasPersonTasks[uiTask - CTA_Own].asSteps[uiStep - 1].uiAct == PAC_Deliver))
			{
				LookAtStop(pcPeople, uiWho, &sSeen);
			}
			if ((uiStep == *auiSteps.Get(ui) + 1) && (gasPersonTasks[uiTask - CTA_Own].asSteps[uiStep - 1].uiAct == PAC_Collect))
			{
				sSeen.iFetched += (pcPeople->GetItems()->FindCarried(uiWho, PIT_Sack) != ITEM_NONE) ? 1 : 0;
			}
			*auiSteps.Get(ui) = uiStep;
		}
	}
	iAway = CountAway(pcPeople, &iAll);
	gcLogger.Info2("Something was brought to ", IntToString(sSeen.iStops), " places, ", IntToString(sSeen.iToShops), " of them shops with a shelf, ", IntToString(sSeen.iAtWork), " where whoever did works, ",
		IntToString(sSeen.iWithout), " far from their vehicle; rubbish was fetched ", IntToString(sSeen.iFetched), " times; ", IntToString(iAway), " vehicles of ", IntToString(iAll), " were away at night", NULL);
	AssertTrue(sSeen.iStops > 60);
	AssertTrue(sSeen.iToShops > 0);
	AssertTrue(sSeen.iFetched > 0);
	AssertInt(0, sSeen.iUnfilled);
	AssertInt(0, sSeen.iOwnTaken);
	AssertTrue(sSeen.iAtWork * 2 < sSeen.iStops);
	AssertTrue(sSeen.iWithout * 20 <= sSeen.iStops);
	AssertTrue(iAway * 10 < iAll);
	auiSteps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityDeliveries(void)
{
	CCityMaker				cMaker;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(3, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 6 * 60, (size)TEST_ROUNDS_PEOPLE, (size)TEST_ROUNDS_OTHERS);
	TestDrivers(pSimulation->GetBehaviour());
	EmptyShelves(pSimulation->GetBehaviour());
	TestDayOfRounds(&pSimulation);
	pSimulation = NULL;
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}
