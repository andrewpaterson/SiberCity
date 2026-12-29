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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/VehicleColours.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_CALLS_PEOPLE		4000
#define TEST_CALLS_OTHERS		60			//Vehicles that just drive about.
#define TEST_CALLS_AT_ONCE		4
#define TEST_CALLS_TRIPS		40
#define TEST_CALLS_TICKS		40000		//At most, for all of them.
#define TEST_CALLS_CHASE		(14 * 60 * TICKS_IN_MINUTE)
#define TEST_CALLS_FAR			100			//Game cells from the officer to whoever's wanted, at least.
#define TEST_CALLS_BY_CAR		40			//And that their car is from them.
#define TEST_CALLS_CHASES		10			//Until one's brought back by car.


//How long an officer drove with their lights on or off, in ticks.
struct STestChases
{
	int32	iThere;
	int32	iThereLit;
	int32	iBack;			//With whoever they caught.
	int32	iBackLit;
};


//////////////////////////////////////////////////////////////////////////
//
// Those that a junction still has though they're off the road by now.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountOffLane(CCityTraffic* pcTraffic)
{
	STrafficJunction*	psJunction;
	size				ui;
	int32				iOff;
	int32				i;

	iOff = 0;
	for (ui = 0; ui < pcTraffic->NumJunctions(); ui++)
	{
		psJunction = pcTraffic->GetJunction(ui);
		for (i = 0; i < psJunction->iVehicles; i++)
		{
			iOff += (pcTraffic->GetVehicle(psJunction->auiVehicles[i])->uiLane == CITY_NONE) ? 1 : 0;
		}
	}
	return iOff;
}


//////////////////////////////////////////////////////////////////////////
//
// So many trips a few at a time between the same places, with their lights on or not.  Returns how many ticks they take in all.
//
//////////////////////////////////////////////////////////////////////////
static int32 DriveTrips(CCityMaker* pcMaker, uint8 uiColour, int32* piTouching, int32* piMadeWay)
{
	Ptr<CCitySimulation>	pSimulation;
	CArrayTemplate<int32>	aiBegan;		//By vehicle: when it set off, or -1.
	CArrayTemplate<uint8>	auiTaken;		//By place.
	CCityTraffic*			pcTraffic;
	COwnedVehicles*			pcOwned;
	uint32					uiRandom;
	uint16					uiFrom;
	uint16					uiTo;
	uint16					uiTrip;
	size					uiPlaces;
	size					ui;
	int32					iBegun;
	int32					iThere;
	int32					iTick;
	int32					iTicks;
	int32					iOffLane;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 7 * 60, (size)TEST_CALLS_PEOPLE, (size)TEST_CALLS_OTHERS);
	StopDriving(&pSimulation);
	pcTraffic = pSimulation->GetTraffic();
	pcOwned = pSimulation->GetBehaviour()->GetVehicles();
	uiPlaces = pcMaker->mcGrid.GetParking()->NumElements();
	InitFilled(&aiBegan, pcTraffic->NumVehicles(), (int32)-1);
	InitFilled(&auiTaken, uiPlaces, (uint8)0);
	for (ui = 0; ui < pcOwned->NumVehicles(); ui++)
	{
		*auiTaken.Get(pcOwned->Get(ui)->uiPlace) = 1;
	}
	uiRandom = 4321;
	iBegun = 0;
	iThere = 0;
	iTicks = 0;
	iOffLane = 0;
	for (iTick = 0; (iTick < TEST_CALLS_TICKS) && (iThere < TEST_CALLS_TRIPS); iTick++)
	{
		if ((iBegun < TEST_CALLS_TRIPS) && (iBegun - iThere < TEST_CALLS_AT_ONCE))
		{
			uiRandom = uiRandom * 1103515245 + 12345;
			uiFrom = (uint16)((uiRandom >> 8) % uiPlaces);
			uiRandom = uiRandom * 1103515245 + 12345;
			uiTo = (uint16)((uiRandom >> 8) % uiPlaces);
			if ((uiFrom != uiTo) && (*auiTaken.Get(uiFrom) == 0) && (*auiTaken.Get(uiTo) == 0) && pcTraffic->GetDriveWays()->IsReached(uiFrom) && pcTraffic->GetDriveWays()->IsReached(uiTo))
			{
				uiTrip = pcTraffic->SetOff(VK_Ambulance, uiColour, uiFrom, uiTo);
				if (uiTrip != CITY_NONE)
				{
					*auiTaken.Get(uiFrom) = 1;
					*auiTaken.Get(uiTo) = 1;
					*aiBegan.Get(uiTrip) = iTick;
					iBegun++;
				}
			}
		}
		pSimulation->Tick();
		for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
		{
			*piMadeWay += (pcTraffic->GetVehicle(ui)->bMakesWay && !pcTraffic->IsUrgent(pcTraffic->GetVehicle(ui))) ? 1 : 0;
			if ((*aiBegan.Get(ui) >= 0) && pcTraffic->IsThere((uint16)ui))
			{
				iThere++;
				iTicks += iTick - *aiBegan.Get(ui);
				*aiBegan.Get(ui) = -1;
				pcTraffic->EndTrip((uint16)ui);
			}
		}
		*piTouching += ((iTick & 7) == 0) ? CountTouching(pcTraffic) : 0;
		iOffLane += CountOffLane(pcTraffic);
	}
	AssertInt(TEST_CALLS_TRIPS, iThere);
	AssertInt(0, iOffLane);
	auiTaken.Kill();
	aiBegan.Kill();
	pSimulation = NULL;
	return iTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// An ambulance is there much sooner with its lights on.  Others go to one side for it without anything touching, and nobody does for
// one that has them off.
//
//////////////////////////////////////////////////////////////////////////
static void TestLightsOn(CCityMaker* pcMaker)
{
	int32	iLit;
	int32	iOut;
	int32	iTouchingLit;
	int32	iTouching;
	int32	iMadeWay;
	int32	iNone;

	iTouchingLit = 0;
	iTouching = 0;
	iMadeWay = 0;
	iNone = 0;
	iLit = DriveTrips(pcMaker, BEACON_RED, &iTouchingLit, &iMadeWay);
	iOut = DriveTrips(pcMaker, BEACON_OUT, &iTouching, &iNone);
	gcLogger.Info2(IntToString(TEST_CALLS_TRIPS), " trips took ", IntToString(iLit / TEST_CALLS_TRIPS), " ticks each with lights on and ", IntToString(iOut / TEST_CALLS_TRIPS), " without; others made way for ", IntToString(iMadeWay),
		" ticks; touching: ", IntToString(iTouchingLit), " and ", IntToString(iTouching), NULL);
	AssertTrue(iLit * 5 < iOut * 4);
	AssertTrue(iMadeWay > 100);
	AssertInt(0, iNone);
	AssertTrue(iTouchingLit <= iTouching + TEST_CALLS_TRIPS / 5);		//It's 0 to 6, over ten cities.
}


//////////////////////////////////////////////////////////////////////////
//
// Some of the kerb is kept for those who are called.  Nobody else is parked there or sent to it.
//
//////////////////////////////////////////////////////////////////////////
static void TestKeptKerbs(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	SParkingPlace*	psPlace;
	uint16			uiOther;
	uint16			uiFor;
	uint16			ui;
	int32			iKept;
	int32			iWrong;

	pcVehicles = pcPeople->GetVehicles();
	for (uiOther = 0; HasBeacons(pcVehicles->Get(uiOther)->uiKind); uiOther++)
	{
	}
	iKept = 0;
	iWrong = 0;
	for (ui = 0; ui < pcVehicles->NumPlaces(); ui++)
	{
		psPlace = pcVehicles->GetPlace(ui);
		if (psPlace->uiKeptFor == PARKING_FOR_HELP)
		{
			iKept++;
			uiFor = pcVehicles->FindPlaceFor(uiOther, SInt32Vec2(psPlace->uiX, psPlace->uiY), TEST_CALLS_BY_CAR, false);
			iWrong += ((pcVehicles->GetParked(ui) != BEHAVIOUR_NONE) && !HasBeacons(pcVehicles->Get(pcVehicles->GetParked(ui))->uiKind)) ? 1 : 0;
			iWrong += ((uiFor != BEHAVIOUR_NONE) && (pcVehicles->GetPlace(uiFor)->uiKeptFor == PARKING_FOR_HELP)) ? 1 : 0;
		}
	}
	AssertTrue(iKept > 10);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// An officer who's out on their round with their car near them, and isn't in it.  BEHAVIOUR_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindOfficerWithCar(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	SParkingPlace*	psPlace;
	uint16			uiPost;
	uint16			uiVehicle;
	uint16			uiWho;

	pcVehicles = pcPeople->GetVehicles();
	for (uiPost = 0; uiPost < pcPeople->NumPosts(); uiPost++)
	{
		uiVehicle = pcVehicles->GetOfPost(uiPost);
		uiWho = pcPeople->GetPost(uiPost)->uiWho;
		if ((pcPeople->GetPost(uiPost)->uiDress != PDR_Police) || (uiVehicle == BEHAVIOUR_NONE) || (uiWho == BEHAVIOUR_NONE) || !pcPeople->IsOnRound(uiWho) || (pcPeople->GetDrives()->GetDriver(uiVehicle) != BEHAVIOUR_NONE) || pcPeople->GetWalkers()->IsWalking(uiWho))
		{
			continue;
		}
		psPlace = pcVehicles->GetPlace(pcVehicles->Get(uiVehicle)->uiPlace);
		if ((GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(pcPeople->GetPlace(uiWho))) <= TEST_CALLS_BY_CAR) &&
			pcPeople->GetDrives()->GetWays()->IsWalkShort(pcVehicles->Get(uiVehicle)->uiPlace, pcPeople->GetParts()->pcWays->GetStreetCell(pcPeople->GetPlace(uiWho))))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody grown who's at work so far away that an officer's sooner there by their car than at a run.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindFarAway(CCityBehaviour* pcPeople, uint16 uiOfficer)
{
	COwnedVehicles*	pcVehicles;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;
	uint16			uiVehicle;
	uint16			uiPlace;
	uint16			uiWho;
	int32			iFar;

	pcVehicles = pcPeople->GetVehicles();
	uiVehicle = pcVehicles->GetOfPost(pcPeople->GetPerson(uiOfficer)->uiPost);
	sFrom = pcPeople->GetParts()->pcWays->GetStreetCell(pcPeople->GetPlace(uiOfficer));
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		sTo = pcPeople->GetParts()->pcWays->GetStreetCell(pcPeople->GetPlace(uiWho));
		iFar = GetCellsApart(sFrom, sTo);
		if ((iFar < TEST_CALLS_FAR) || (pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (pcPeople->GetTaskOf(uiWho) != PTA_Work) || pcPeople->GetWalkers()->IsWalking(uiWho))
		{
			continue;
		}
		uiPlace = pcVehicles->FindPlaceFor(uiVehicle, sTo, TEST_CALLS_BY_CAR, false);
		if ((uiPlace != BEHAVIOUR_NONE) && (pcPeople->GetDrives()->GetWays()->GetTrouble(pcVehicles->Get(uiVehicle)->uiPlace, uiPlace, sFrom, sTo) < iFar * WALK_CELL_TICKS / RUN_FASTER))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is on foot from a game cell to the nearest of the police's bunks.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetNearestCell(CCityBehaviour* pcPeople, SInt32Vec2 sFrom)
{
	CCityHomes*	pcHomes;
	uint32		uiSpot;
	size		ui;
	int32		iNearest;

	pcHomes = pcPeople->GetParts()->pcHomes;
	iNearest = INT32_MAX;
	pcPeople->GetParts()->pcPaths->Measure(sFrom);
	for (ui = pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
	{
		for (uiSpot = pcHomes->FindSpot((uint16)ui, PAT_Cell); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindSpot((uint16)ui, PAT_Cell, uiSpot))
		{
			iNearest = Lesser(iNearest, (int32)pcPeople->GetParts()->pcPaths->GetMeasured(pcPeople->GetParts()->pcWays->GetStreetCell(pcHomes->GetSpot(uiSpot)->sPlace)));
		}
	}
	return iNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the police's with somebody, NULL if there's none.
//
//////////////////////////////////////////////////////////////////////////
static SCase* FindCaseAbout(CCityBehaviour* pcPeople, uint16 uiWho)
{
	uint8	ui;

	for (ui = 0; ui < pcPeople->NumCases(); ui++)
	{
		if (pcPeople->GetCase(ui)->uiWho == uiWho)
		{
			return pcPeople->GetCase(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// One chase, from when they're told of somebody until that one's in a cell.  False if nobody can be found for it.
//
//////////////////////////////////////////////////////////////////////////
static bool ChaseByCar(Ptr<CCitySimulation> pSimulation, STestChases* psSeen)
{
	CCityBehaviour*	pcPeople;
	CCityDrives*	pcDrives;
	SCityDrive*		psDrive;
	SCase*			psCase;
	SParkingPlace*	psPlace;
	SInt32Vec2		sCaught;
	uint16			uiOfficer;
	uint16			uiWanted;
	uint16			uiVehicle;
	size			ui;
	int32			iTick;
	int32			iCaught;
	int32			iCar;
	int32			iNearest;
	bool			bCaught;
	bool			bLit;

	pcPeople = pSimulation->GetBehaviour();
	pcDrives = pcPeople->GetDrives();
	uiOfficer = BEHAVIOUR_NONE;
	uiWanted = BEHAVIOUR_NONE;
	for (iTick = 0; (iTick < TEST_CALLS_CHASE) && (uiWanted == BEHAVIOUR_NONE); iTick++)
	{
		pSimulation->Tick();
		uiOfficer = ((iTick % TICKS_IN_MINUTE == 0) && (pcPeople->NumCases() > 0)) ? FindOfficerWithCar(pcPeople) : (uint16)BEHAVIOUR_NONE;
		uiWanted = (uiOfficer != BEHAVIOUR_NONE) ? FindFarAway(pcPeople, uiOfficer) : (uint16)BEHAVIOUR_NONE;
	}
	if (uiWanted == BEHAVIOUR_NONE)
	{
		return false;
	}
	psCase = pcPeople->GetCase(0);		//Somebody else's until now.
	psCase->uiWho = uiWanted;
	psCase->uiOfficer = uiOfficer;
	psCase->uiState = CS_Sent;
	psCase->uiUntil = (uint16)(pcPeople->GetNow() + 10 * 60);
	uiVehicle = pcPeople->GetVehicles()->GetOfPost(pcPeople->GetPerson(uiOfficer)->uiPost);
	iCaught = 0;
	iCar = 0;
	bCaught = false;
	for (iTick = 0; (iTick < TEST_CALLS_CHASE) && !pcPeople->IsLockedUp(uiWanted); iTick++)
	{
		pSimulation->Tick();
		psCase = FindCaseAbout(pcPeople, uiWanted);
		if (!bCaught && (psCase != NULL) && (psCase->uiState == CS_Caught))
		{
			bCaught = true;
			iCaught = iTick;
			sCaught = pcPeople->GetParts()->pcWays->GetStreetCell(pcPeople->GetPlace(uiWanted));
			psPlace = pcPeople->GetVehicles()->GetPlace(pcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
			iCar = GetCellsApart(sCaught, SInt32Vec2(psPlace->uiX, psPlace->uiY));
			iNearest = GetNearestCell(pcPeople, sCaught);		//First, as the other's measured from there too.
			AssertTrue(pcPeople->GetParts()->pcPaths->GetMeasured(pcPeople->GetParts()->pcWays->GetStreetCell(psCase->sPlace)) <= iNearest + 1);		//They may have gone on a cell since it was chosen.
		}
		for (ui = 0; ui < pcDrives->NumTaken(); ui++)
		{
			psDrive = pcDrives->GetTaken(ui);
			if ((pcDrives->GetTakenVehicle(ui) == uiVehicle) && (psDrive->uiState == DR_Driving) && pcDrives->IsRider(uiVehicle, uiOfficer))
			{
				bLit = pSimulation->GetTraffic()->IsUrgent(pSimulation->GetTraffic()->GetVehicle(psDrive->uiTraffic));
				psSeen->iThere += !bCaught ? 1 : 0;
				psSeen->iThereLit += (!bCaught && bLit) ? 1 : 0;
				psSeen->iBack += (bCaught && pcDrives->IsRider(uiVehicle, uiWanted)) ? 1 : 0;
				psSeen->iBackLit += (bCaught && bLit) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2("They were caught after ", IntToString(iCaught / TICKS_IN_MINUTE), " minutes with the car ", IntToString(iCar), " game cells away, and in a cell after ", IntToString(iTick / TICKS_IN_MINUTE), ".  Driven for ",
		IntToString(psSeen->iThere), " ticks to whoever's wanted and ", IntToString(psSeen->iBack), " back with them so far", NULL);
	AssertTrue(pcPeople->IsLockedUp(uiWanted));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An officer who's told of somebody far away drives there with their lights on.  Whoever's caught is brought to the nearest cell in that
// car, with its lights off, unless they were chased too far from it.
//
//////////////////////////////////////////////////////////////////////////
static void TestPoliceCar(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	STestChases				sSeen;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 6 * 60, (size)TEST_CALLS_PEOPLE, (size)TEST_CALLS_OTHERS);
	TestKeptKerbs(pSimulation->GetBehaviour());
	memset(&sSeen, 0, sizeof(STestChases));
	for (i = 0; (i < TEST_CALLS_CHASES) && (sSeen.iBack == 0); i++)
	{
		if (!ChaseByCar(pSimulation, &sSeen))
		{
			break;
		}
	}
	AssertTrue(sSeen.iThere > 100);
	AssertInt(sSeen.iThere, sSeen.iThereLit);
	AssertTrue(sSeen.iBack > 100);
	AssertInt(0, sSeen.iBackLit);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityCalls(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(3, 256, 256);
	TestLightsOn(&cMaker);
	TestPoliceCar(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}
