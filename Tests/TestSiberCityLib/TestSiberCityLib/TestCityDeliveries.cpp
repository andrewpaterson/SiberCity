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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "SiberCityLib/WorkTables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"
#include "SiberCityLib/VehicleColours.h"


#define TEST_ROUNDS_PEOPLE	4000
#define TEST_BEAT_FAR		60								//Game cells from an officer to their car, at most.
#define TEST_LEFT_NEAR		80								//Game cells from its station that a car's been left, at least,
#define TEST_LEFT_FAR		110								//and at most.
#define TEST_LEFT_DUE		(6 * 60)						//Minutes until noon, when whoever shares it by day has to be at work: nobody fetches it on a day that they're off.
#define TEST_ROUNDS_OTHERS	20								//Vehicles that just drive about.
#define TEST_ROUNDS_TICKS	(21 * 60 * TICKS_IN_MINUTE)		//From six in the morning until three at night.
#define TEST_PATROLS_MOST	(3 * MINUTES_IN_DAY * TICKS_IN_MINUTE)	//Until an officer has been to two places by car.
#define TEST_LOST_FROM		(8 * 60)						//When they begin to lose their posts,
#define TEST_LOST_MINUTES	360								//for so long,
#define TEST_LOST_END		360								//and how much longer it takes them at most to be off the road: some wait for a bus.
#define TEST_LOST_LEAST		5
#define TEST_ROUNDS_DAYS	3								//At most, until something has been brought to a shop with a shelf.
#define TEST_ROUNDS_LOOKS	10								//Ticks between them.
#define TEST_PATROLS_PEOPLE	1500							//So few that officers are seldom called to anything.
#define TEST_LEFT_FROM		(5 * 60 + 5)					//What nobody drives is taken out of the road on the hour.
#define TEST_LEFT_IN_ROAD	5								//Vans and trucks.
#define TEST_LEFT_TICKS		600								//Until the traffic knows of them all, at most: something may be just there.
#define TEST_ROUNDS_AWAY	60								//Game cells from where it belongs.


//What was seen of a day of deliveries.
struct STestRounds
{
	int32	iStops;			//That something was brought to.
	int32	iToShops;
	int32	iFetched;		//Sacks of rubbish taken out of a building's bins.
	int32	iPatrolled;		//Places that an officer came to by car,
	int32	iOnFoot;		//or without it.
	int32	iAtWork;		//Where whoever brought it works, and so there was no need.
	int32	iUnfilled;		//Shops' shelves that were empty after it.
	int32	iWithout;		//Brought by somebody whose vehicle isn't near.
	int32	iInRoad;		//Brought from a van or a truck that stands in the road.
	int32	iTowed;			//Of those that did, which were gone without having been driven while whoever drives them was still about.
	int32	iOwnTaken;		//Places of a vehicle's own that another has stood in.
	int32	iCouriers;		//What couriers brought,
	int32	iToHomes;		//that of it to somebody at home,
	int32	iToNobody;		//and to where there's nobody else.
	int32	iWaiting;		//Times that somebody was seen to wait in for a courier,
	int32	iLetOut;		//and what they could have gone out to meanwhile.
	int32	iRiding;		//Times that a courier was on a scooter,
	int32	iShared;		//and that both who have it were to go by it.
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
	int32				iPolice;
	int32				iCouriers;
	int32				iWrong;

	pcVehicles = pcPeople->GetVehicles();
	AssertTrue(pcVehicles->HasDrivers());
	iDrivers = 0;
	iHired = 0;
	iCollectors = 0;
	iPolice = 0;
	iCouriers = 0;
	iWrong = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		iWrong += ((psVehicle->uiOwnPlace == BEHAVIOUR_NONE) == ((psVehicle->uiOwnerKind == VO_Household) || (psVehicle->uiOwnerKind == VO_Dealer))) ? 0 : 1;
		uiPost = psVehicle->auiPosts[0];
		if ((uiPost == BEHAVIOUR_NONE) || pcVehicles->IsTaxi(psVehicle))
		{
			continue;		//TestCityLifts has those.
		}
		iDrivers++;
		psPost = pcPeople->GetWork()->Get(uiPost);
		psKind = pcPeople->GetWorkOf(uiPost);
		iHired += (psPost->uiWho != BEHAVIOUR_NONE) ? 1 : 0;
		iWrong += ((psVehicle->uiOwnerKind != VO_Household) && (psPost->uiWorkplace == psVehicle->uiOwner) && (IsDriverTask(psPost->uiTask) || (psPost->uiDress == PDR_Enforcer))) ? 0 : 1;
		iWrong += ((psVehicle->uiKind == VK_ArmouredVan) == (psPost->uiDress == PDR_Enforcer)) ? 0 : 1;
		iWrong += ((psVehicle->uiKind == VK_RubbishTruck) == (psPost->uiTask == PTA_Collect)) ? 0 : 1;
		iWrong += ((psVehicle->uiKind == VK_Police) == (psPost->uiTask == PTA_PatrolFar)) ? 0 : 1;
		iWrong += ((psVehicle->uiKind == VK_Ambulance) == (psPost->uiTask == PTA_DriveAmbulance)) ? 0 : 1;
		iWrong += ((HasBeacons(psVehicle->uiKind) || (psVehicle->uiKind == VK_Scooter) || (psVehicle->uiKind == VK_RubbishTruck)) == (psVehicle->auiPosts[1] != BEHAVIOUR_NONE)) ? 0 : 1;	//By day and by night, until late, or two at once.
		iWrong += ((psVehicle->uiKind == VK_RubbishTruck) && ((psVehicle->auiPosts[1] == BEHAVIOUR_NONE) || (pcPeople->GetWork()->Get(psVehicle->auiPosts[1])->uiTask != PTA_CollectWith))) ? 1 : 0;
		iCouriers += (psVehicle->uiKind == VK_Scooter) ? 1 : 0;
		iWrong += ((psVehicle->uiKind == VK_Scooter) && ((pcPeople->GetParts()->pcHomes->GetArea(psVehicle->uiOwner)->uiArea != HA_Shop) || !IsForScooters(pcVehicles->GetPlace(psVehicle->uiOwnPlace)->uiKeptFor))) ? 1 : 0;
		iWrong += ((psPost->uiWho != BEHAVIOUR_NONE) && (pcPeople->GetRounds()->IsCourier(psPost->uiWho) != (psVehicle->uiKind == VK_Scooter))) ? 1 : 0;
		iPolice += (psPost->uiTask == PTA_PatrolFar) ? 1 : 0;
		iCollectors += (psPost->uiTask == PTA_Collect) ? 1 : 0;
		iWrong += (psKind == GetWorkKind(FindDriverKind(pcPeople->GetParts()->pcHomes->GetArea(psVehicle->uiOwner)->uiKind, psVehicle->uiKind))) ? 0 : 1;
		iWrong += (pcVehicles->GetOfPost(uiPost) == ui) ? 0 : 1;
		for (uiOther = 0; uiOther < ui; uiOther++)
		{
			if (pcVehicles->Get(uiOther)->auiPosts[0] != BEHAVIOUR_NONE)
			{
				iWrong += (pcPeople->GetWork()->GetSpotOf(pcVehicles->Get(uiOther)->auiPosts[0]) == pcPeople->GetWork()->GetSpotOf(uiPost)) ? 1 : 0;
			}
		}
	}
	AssertTrue(iDrivers > 50);
	AssertTrue(iCollectors > 0);
	AssertTrue(iPolice > 0);
	AssertTrue(iCouriers > 2);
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
	sAt = pcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(pcPeople->GetPlace(uiWho));
	psSeen->iStops++;
	psSeen->iAtWork += pcPeople->GetPlace(uiWho).Is(pcPeople->GetWork()->Get(uiPost)->sPlace) ? 1 : 0;
	psSeen->iInRoad += (psPlace->uiKeptFor == PARKING_IN_ROAD) ? 1 : 0;
	psSeen->iWithout += (GetCellsApart(sAt, SInt32Vec2(psPlace->uiX, psPlace->uiY)) > TEST_ROUNDS_AWAY) ? 1 : 0;
	uiShelf = pcPeople->GetBelongings()->FindShelf(pcPeople->GetPlace(uiWho));
	if (uiShelf != ITEM_NONE)
	{
		psSeen->iToShops++;
		psSeen->iUnfilled += (pcPeople->GetItems()->GetFirstHeld(uiShelf) == ITEM_NONE) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A courier who has just come to where they were sent, which isn't their work: whether it's somebody's home, and whether there's anybody.  At
// their work again it's the second step of the same kind, with nothing to bring.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtCourier(CCityBehaviour* pcPeople, uint16 uiWho, STestRounds* psSeen)
{
	uint16	uiArea;

	uiArea = pcPeople->GetParts()->pcHomes->GetAreaAt(pcPeople->GetPlace(uiWho));
	if (GetCellsApart(GetPlaceCell(pcPeople->GetPlace(uiWho)), GetPlaceCell(pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->sPlace)) < 15)
	{
		return;
	}
	psSeen->iCouriers++;
	psSeen->iToHomes += (uiArea < pcPeople->GetParts()->pcHomes->NumDwellings()) ? 1 : 0;
	psSeen->iToNobody += (pcPeople->GetRounds()->FindInArea(uiWho, uiArea, 0) == BEHAVIOUR_NONE) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever a courier's on the way to at home does nothing in another building until then.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtWaiting(CCityBehaviour* pcPeople, STestRounds* psSeen)
{
	COfferTable*	pcOffers;
	uint32			uiOffer;
	uint16			uiWho;

	pcOffers = pcPeople->GetOffers();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->GetFoodOrders()->IsWaitingIn(uiWho))
		{
			continue;
		}
		psSeen->iWaiting++;
		for (uiOffer = 0; uiOffer < pcOffers->NumOffers(); uiOffer++)
		{
			psSeen->iLetOut += ((pcPeople->GetParts()->pcHomes->GetArea(pcOffers->Get(uiOffer)->uiArea)->uiLot != pcPeople->GetHomeArea(uiWho)->uiLot) && pcPeople->MayTake(uiWho, uiOffer)) ? 1 : 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The courier who's due later doesn't have the scooter while the other's out with it.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtRiding(CCityBehaviour* pcPeople, STestRounds* psSeen)
{
	SCityDrive*	psDrive;
	size		ui;

	for (ui = 0; ui < pcPeople->GetDrives()->NumTaken(); ui++)
	{
		psDrive = pcPeople->GetDrives()->GetTaken(ui);
		if (pcPeople->GetRounds()->IsCourier(psDrive->auiRiders[0]))
		{
			psSeen->iRiding += (psDrive->uiState == DR_Driving) ? 1 : 0;
			psSeen->iShared += ((psDrive->uiRiders > 1) && pcPeople->GetRounds()->IsCourier(psDrive->auiRiders[1])) ? 1 : 0;
		}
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
		uiShelf = pcPeople->GetBelongings()->FindShelfOf(ui);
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
			iAway += (GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(pcPeople->GetWork()->Get(psVehicle->auiPosts[0])->sPlace)) > TEST_ROUNDS_AWAY) ? 1 : 0;
		}
	}
	return iAway;
}


//////////////////////////////////////////////////////////////////////////
//
// An officer who has got to somewhere on their round: with their car near by.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtBeat(CCityBehaviour* pcPeople, uint16 uiWho, SOwnedVehicle* psVehicle, STestRounds* psSeen)
{
	SParkingPlace*	psPlace;

	psPlace = pcPeople->GetVehicles()->GetPlace(psVehicle->uiPlace);
	if (GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(pcPeople->GetPlace(uiWho))) <= TEST_BEAT_FAR)
	{
		psSeen->iPatrolled++;
	}
	else
	{
		psSeen->iOnFoot++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives it on one shift, if they've just done something with it.  uiBefore is the step that they were at.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtDriver(CCityBehaviour* pcPeople, SOwnedVehicle* psVehicle, int32 iShift, uint8* puiBefore, STestRounds* psSeen)
{
	const STaskStep*	psStep;
	uint16				uiWho;
	uint8				uiStep;

	uiWho = (psVehicle->auiPosts[iShift] != BEHAVIOUR_NONE) ? pcPeople->GetWork()->Get(psVehicle->auiPosts[iShift])->uiWho : (uint16)BEHAVIOUR_NONE;
	if (uiWho == BEHAVIOUR_NONE)
	{
		return;
	}
	uiStep = pcPeople->GetRounds()->IsOn(uiWho) ? (uint8)pcPeople->GetSteps()->Get(uiWho)->uiStep : (uint8)0;
	if (uiStep == *puiBefore + 1)
	{
		psStep = &gasPersonTasks[pcPeople->GetTaskOf(uiWho) - CTA_Own].asSteps[uiStep - 1];
		if ((psStep->uiAct == PAC_Deliver) && (psVehicle->uiKind == VK_Scooter))
		{
			LookAtCourier(pcPeople, uiWho, psSeen);
		}
		else if (psStep->uiAct == PAC_Deliver)
		{
			LookAtStop(pcPeople, uiWho, psSeen);
		}
		if (psStep->uiAct == PAC_Collect)
		{
			psSeen->iFetched += (pcPeople->GetItems()->FindCarried(uiWho, PIT_Sack) != ITEM_NONE) ? 1 : 0;
		}
		if (psStep->uiAt == PAT_FarBeat)
		{
			LookAtBeat(pcPeople, uiWho, psVehicle, psSeen);
		}
	}
	*puiBefore = uiStep;
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever a driver has left in the road is there until they drive it on.  puiStood is the place in the road that it stood at the last time, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtStanding(CCityBehaviour* pcPeople, uint16 uiVehicle, uint16* puiStood, STestRounds* psSeen)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiWho;
	bool			bStands;

	psVehicle = pcPeople->GetVehicles()->Get(uiVehicle);
	bStands = pcPeople->GetDrives()->GetState(uiVehicle) == DR_None;
	uiWho = (psVehicle->auiPosts[0] != BEHAVIOUR_NONE) ? pcPeople->GetWork()->Get(psVehicle->auiPosts[0])->uiWho : (uint16)BEHAVIOUR_NONE;
	if (bStands && (*puiStood != BEHAVIOUR_NONE) && (*puiStood != psVehicle->uiPlace) && (uiWho != BEHAVIOUR_NONE) && pcPeople->GetRounds()->IsOn(uiWho) && pcPeople->GetRounds()->IsAway(uiWho))
	{
		psSeen->iTowed++;
	}
	*puiStood = (bStands && ((psVehicle->uiKind == VK_Van) || (psVehicle->uiKind == VK_Truck)) && (pcPeople->GetVehicles()->GetPlace(psVehicle->uiPlace)->uiKeptFor == PARKING_IN_ROAD)) ? psVehicle->uiPlace : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// How many vans and trucks stand in the road, and nobody's driving them off.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountInRoad(CCityBehaviour* pcPeople)
{
	SOwnedVehicle*	psVehicle;
	size			ui;
	int32			iInRoad;

	iInRoad = 0;
	for (ui = 0; ui < pcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = pcPeople->GetVehicles()->Get(ui);
		iInRoad += ((pcPeople->GetDrives()->GetState((uint16)ui) == DR_None) && ((psVehicle->uiKind == VK_Van) || (psVehicle->uiKind == VK_Truck)) && (pcPeople->GetVehicles()->GetPlace(psVehicle->uiPlace)->uiKeptFor == PARKING_IN_ROAD)) ? 1 : 0;
	}
	return iInRoad;
}


//////////////////////////////////////////////////////////////////////////
//
// As if whoever drove one of the police's cars had been called away from it, on a day that somebody's there to fetch it.  The car.
//
//////////////////////////////////////////////////////////////////////////
static uint16 LeaveCar(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	SParkingPlace*	psPlace;
	uint16			uiPlace;
	uint16			uiWho;
	uint16			ui;
	int32			iFar;

	pcVehicles = pcPeople->GetVehicles();
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		if ((pcVehicles->Get(ui)->uiKind != VK_Police) || (pcVehicles->Get(ui)->auiPosts[0] == BEHAVIOUR_NONE))
		{
			continue;
		}
		uiWho = pcPeople->GetWork()->Get(pcVehicles->Get(ui)->auiPosts[0])->uiWho;
		if ((uiWho == BEHAVIOUR_NONE) || !pcPeople->GetWork()->IsDue(uiWho, TEST_LEFT_DUE))
		{
			continue;
		}
		for (uiPlace = 0; uiPlace < pcVehicles->NumPlaces(); uiPlace++)
		{
			psPlace = pcVehicles->GetPlace(uiPlace);
			iFar = GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(pcPeople->GetWork()->Get(pcVehicles->Get(ui)->auiPosts[0])->sPlace));
			if ((iFar >= TEST_LEFT_NEAR) && (iFar <= TEST_LEFT_FAR) && (psPlace->uiKeptFor == PARKING_FOR_ANY) && (pcVehicles->GetParked(uiPlace) == BEHAVIOUR_NONE) &&
				(pcPeople->GetDrives()->GetWays()->GetRoutes()->GetTicks(uiPlace, pcVehicles->Get(ui)->uiPlace) != INT32_MAX))
			{
				pcVehicles->MoveTo(ui, uiPlace);
				return ui;
			}
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Over a day things are brought to shops and works, sooner to those that have sold out, by those whose work it is, with what they drive for
// it, which are back where they belong in the night.  Many stop in the road for it, and none's left there.  It's more than a day if no shop had anything in the first.  Nothing else stands in a place that's kept for one of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestDayOfRounds(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	COwnedVehicles*			pcVehicles;
	SOwnedVehicle*			psVehicle;
	CArrayTemplate<uint8>	auiSteps;	//By vehicle and shift, that its driver was at.
	CArrayTemplate<uint16>	auiStood;	//By vehicle, the place in the road that it was left at, or BEHAVIOUR_NONE.
	STestRounds				sSeen;
	uint16					uiAt;
	uint16					ui;
	int32					iTick;
	int32					iShift;
	int32					iAway;
	int32					iAll;

	pcPeople = pcSimulation->GetBehaviour();
	pcVehicles = pcPeople->GetVehicles();
	memset(&sSeen, 0, sizeof(STestRounds));
	InitFilled(&auiSteps, pcVehicles->NumVehicles() * VEHICLE_SHIFTS, (uint8)0);
	InitFilled(&auiStood, pcVehicles->NumVehicles(), (uint16)BEHAVIOUR_NONE);
	for (iTick = 0; (iTick < TEST_ROUNDS_TICKS) || ((sSeen.iToShops == 0) && (iTick < TEST_ROUNDS_TICKS + (TEST_ROUNDS_DAYS - 1) * MINUTES_IN_DAY * TICKS_IN_MINUTE)) || ((iTick - TEST_ROUNDS_TICKS) % (MINUTES_IN_DAY * TICKS_IN_MINUTE) != 0); iTick++)
	{
		pcSimulation->Tick();
		for (ui = 0; (iTick % TEST_ROUNDS_LOOKS == 0) && (ui < pcVehicles->NumVehicles()); ui++)
		{
			psVehicle = pcVehicles->Get(ui);
			uiAt = pcVehicles->GetOwnerOfPlace(psVehicle->uiPlace);
			sSeen.iOwnTaken += ((uiAt != BEHAVIOUR_NONE) && (uiAt != ui)) ? 1 : 0;
			LookAtStanding(pcPeople, ui, auiStood.Get(ui), &sSeen);
			for (iShift = 0; iShift < VEHICLE_SHIFTS; iShift++)
			{
				LookAtDriver(pcPeople, psVehicle, iShift, auiSteps.Get(ui * VEHICLE_SHIFTS + iShift), &sSeen);
			}
		}
		if (iTick % TICKS_IN_MINUTE == 0)
		{
			LookAtRiding(pcPeople, &sSeen);
		}
		if (iTick % (30 * TICKS_IN_MINUTE) == 0)
		{
			LookAtWaiting(pcPeople, &sSeen);
		}
	}
	iAway = CountAway(pcPeople, &iAll);
	gcLogger.Info2("Something was brought to ", IntToString(sSeen.iStops), " places, ", IntToString(sSeen.iToShops), " of them shops with a shelf, ", IntToString(sSeen.iAtWork), " where whoever did works, ",
		IntToString(sSeen.iWithout), " far from their vehicle and ", IntToString(sSeen.iInRoad), " from one in the road; rubbish was fetched ", IntToString(sSeen.iFetched), " times; ", IntToString(iAway), " vehicles of ", IntToString(iAll), " were away at night.  Couriers brought something ", IntToString(sSeen.iCouriers), " times, ", IntToString(sSeen.iToHomes), " of them to homes, and ", IntToString(sSeen.iToNobody), " to where nobody was any more; they rode for ", IntToString(sSeen.iRiding), " minutes in all", NULL);
	AssertTrue(sSeen.iCouriers > 2);		//From 2 to 17 in eleven cities.
	AssertTrue(sSeen.iToHomes > 0);
	AssertTrue(sSeen.iToNobody * 2 < sSeen.iCouriers);		//One in four in eight cities, mostly where a shift had ended meanwhile.
	AssertTrue(sSeen.iWaiting > 0);
	AssertInt(0, sSeen.iLetOut);
	AssertTrue(sSeen.iRiding > 100);
	AssertInt(0, sSeen.iShared);
	AssertTrue(sSeen.iStops > 10);		//From 28 to 100 in sixteen cities.
	AssertTrue(sSeen.iToShops > 0);
	AssertTrue(sSeen.iFetched > 0);
	AssertInt(0, sSeen.iUnfilled);
	AssertInt(0, sSeen.iOwnTaken);
	AssertTrue(sSeen.iAtWork * 2 < sSeen.iStops);
	AssertTrue(sSeen.iWithout * 4 <= sSeen.iStops);		//18 of 245 in nine cities, and 9 of 51 in the worst.
	AssertTrue(sSeen.iInRoad > 0);
	AssertInt(0, sSeen.iTowed);
	AssertInt(0, CountInRoad(pcPeople));
	AssertTrue(iAway * 8 < iAll);
	auiStood.Kill();
	auiSteps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Officers go by car to places far from their station, and one that somebody left is fetched.
//
//////////////////////////////////////////////////////////////////////////
static void TestPatrols(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	COwnedVehicles*			pcVehicles;
	CArrayTemplate<uint8>	auiSteps;	//By vehicle and shift, that its driver was at.
	STestRounds				sSeen;
	uint16					uiLeft;
	uint16					uiLeftAt;
	uint16					ui;
	int32					iTick;
	int32					iShift;
	bool					bFetched;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 6 * 60, (size)TEST_PATROLS_PEOPLE, (size)TEST_ROUNDS_OTHERS);
	pcPeople = pSimulation->GetBehaviour();
	pcVehicles = pcPeople->GetVehicles();
	memset(&sSeen, 0, sizeof(STestRounds));
	uiLeft = LeaveCar(pcPeople);
	AssertTrue(uiLeft != BEHAVIOUR_NONE);
	uiLeftAt = pcVehicles->Get(uiLeft)->uiPlace;
	bFetched = false;
	InitFilled(&auiSteps, pcVehicles->NumVehicles() * VEHICLE_SHIFTS, (uint8)0);
	for (iTick = 0; (iTick < TEST_ROUNDS_TICKS) || ((sSeen.iPatrolled <= 1) && (iTick < TEST_PATROLS_MOST)); iTick++)
	{
		pSimulation->Tick();
		bFetched = bFetched || (pcVehicles->Get(uiLeft)->uiPlace != uiLeftAt);		//They may park there again on a later round.
		for (ui = 0; (iTick % TEST_ROUNDS_LOOKS == 0) && (ui < pcVehicles->NumVehicles()); ui++)
		{
			for (iShift = 0; (pcVehicles->Get(ui)->uiKind == VK_Police) && (iShift < VEHICLE_SHIFTS); iShift++)
			{
				LookAtDriver(pcPeople, pcVehicles->Get(ui), iShift, auiSteps.Get(ui * VEHICLE_SHIFTS + iShift), &sSeen);
			}
		}
	}
	gcLogger.Info2("Officers came to ", IntToString(sSeen.iPatrolled), " places by car and ", IntToString(sSeen.iOnFoot), " on foot", NULL);
	AssertTrue(sSeen.iPatrolled > 1);				//From 3 to 18 in three cities at eight times.
	AssertTrue(sSeen.iPatrolled >= sSeen.iOnFoot);
	AssertTrue(bFetched);
	auiSteps.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A van that's in the road without having come there by driving, as in a city that has just been loaded, stands in the way of the traffic's vehicles like
// one that has.  Nothing touches it, and it isn't there any more once it's gone.
//
//////////////////////////////////////////////////////////////////////////
static void TestLeftInRoad(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	COwnedVehicles*			pcVehicles;
	CTrafficTrips*			pcTrips;
	uint16					auiPlaces[TEST_LEFT_IN_ROAD];
	uint16					auiVans[TEST_LEFT_IN_ROAD];
	uint16					ui;
	uint16					uiPlace;
	int32					iVans;
	int32					iStanding;
	int32					iTouching;
	int32					iTick;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, TEST_LEFT_FROM, (size)TEST_PATROLS_PEOPLE, (size)TEST_ROUNDS_OTHERS);
	pcVehicles = pSimulation->GetBehaviour()->GetVehicles();
	pcTrips = pSimulation->GetTraffic()->GetTrips();
	iVans = 0;
	uiPlace = (uint16)pcVehicles->NumOffRoads();
	for (ui = 0; (ui < pcVehicles->NumVehicles()) && (iVans < TEST_LEFT_IN_ROAD); ui++)
	{
		if (((pcVehicles->Get(ui)->uiKind != VK_Van) && (pcVehicles->Get(ui)->uiKind != VK_Truck)) || (pSimulation->GetBehaviour()->GetDrives()->GetState(ui) != DR_None))
		{
			continue;
		}
		for (; (uiPlace < pcVehicles->NumPlaces()) && ((pcVehicles->GetParked(uiPlace) != BEHAVIOUR_NONE) || !pcTrips->GetDriveWays()->IsReached(uiPlace) || pcVehicles->IsAnyInRoadBy(uiPlace)); uiPlace++)
		{
		}
		if (uiPlace < pcVehicles->NumPlaces())
		{
			pcVehicles->MoveTo(ui, uiPlace);
			auiPlaces[iVans] = uiPlace;
			auiVans[iVans] = ui;
			iVans++;
		}
	}
	AssertInt(TEST_LEFT_IN_ROAD, iVans);
	iStanding = 0;
	iTouching = 0;
	for (iTick = 0; (iTick < TEST_LEFT_TICKS) && (iStanding < iVans); iTick++)
	{
		pSimulation->Tick();
		iStanding = 0;
		for (i = 0; i < iVans; i++)
		{
			iStanding += pcTrips->IsStandingIn(auiPlaces[i]) ? 1 : 0;
		}
	}
	AssertInt(iVans, iStanding);
	for (iTick = 0; iTick < TEST_LEFT_TICKS; iTick++)
	{
		pSimulation->Tick();
		iTouching += CountTouching(pSimulation->GetTraffic());
	}
	AssertInt(0, iTouching);
	for (i = 0; i < iVans; i++)
	{
		if (pcVehicles->Get(auiVans[i])->uiPlace == auiPlaces[i])
		{
			pcTrips->TakeAway(auiPlaces[i]);
			pcVehicles->MoveTo(auiVans[i], pcVehicles->Get(auiVans[i])->uiOwnPlace);
		}
	}
	TickMinutes(&pSimulation, 1);
	for (i = 0; i < iVans; i++)
	{
		AssertFalse(pcTrips->IsStandingIn(auiPlaces[i]));
	}
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has no post any more while they're out on their round is done with it when they get to where they were going.
//
//////////////////////////////////////////////////////////////////////////
static void TestLostOnRound(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CPersonWorld*			pcWorld;
	CArrayTemplate<uint16>	auiLost;
	uint16					uiWho;
	int32					iStill;
	int32					iMinute;
	size					ui;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, TEST_LOST_FROM, (size)TEST_ROUNDS_PEOPLE, (size)TEST_ROUNDS_OTHERS);
	pcPeople = pSimulation->GetBehaviour();
	pcWorld = pcPeople;
	auiLost.Init();
	iStill = 0;
	for (iMinute = 0; (iMinute < TEST_LOST_MINUTES) || ((iMinute < TEST_LOST_MINUTES + TEST_LOST_END) && (iStill > 0)); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iMinute < TEST_LOST_MINUTES) && (iMinute % 10 == 0); uiWho++)
		{
			if (pcPeople->GetRounds()->IsOn(uiWho) && (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && pcPeople->GetRounds()->IsAway(uiWho))
			{
				pcWorld->GetWork()->Give(uiWho, BEHAVIOUR_NONE);
				auiLost.Add(&uiWho);
				break;
			}
		}
		iStill = 0;
		for (ui = 0; ui < auiLost.NumElements(); ui++)
		{
			iStill += (IsDriverTask(pcPeople->GetTaskOf(*auiLost.Get(ui))) && (pcPeople->GetPerson(*auiLost.Get(ui))->uiPost == BEHAVIOUR_NONE)) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString((int32)auiLost.NumElements()), " lost their post while they were out, and ", IntToString(iStill), " are still at it", NULL);
	AssertTrue(auiLost.NumElements() >= TEST_LOST_LEAST);
	AssertInt(0, iStill);
	auiLost.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityDeliveries(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 9, 256, 256);		//One with vans' parking near some of its shops that have a shelf.  In others there's none.
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 6 * 60, (size)TEST_ROUNDS_PEOPLE, (size)TEST_ROUNDS_OTHERS);
	TestDrivers(pSimulation->GetBehaviour());
	EmptyShelves(pSimulation->GetBehaviour());
	TestDayOfRounds(&pSimulation);
	pSimulation = NULL;
	TestPatrols(&cCity);
	TestLeftInRoad(&cCity);
	TestLostOnRound(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
