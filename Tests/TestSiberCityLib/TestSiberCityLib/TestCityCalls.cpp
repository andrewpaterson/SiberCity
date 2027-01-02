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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/TrafficLights.h"
#include "SiberCityLib/VehicleColours.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_STANDING			8		//Ambulances that stand in the road,
#define TEST_STANDS				600		//for so many ticks each time,
#define TEST_STANDING_TICKS		24000
#define TEST_STANDING_OTHERS	200		//with so many others about.
#define TEST_CALLS_SEED			3
#define TEST_HURT_HOURS		12			//An ambulance that's wanted for somebody is waited for so long.
#define TEST_CALLS_PEOPLE		4000
#define TEST_CALLS_OTHERS		60			//Vehicles that just drive about.
#define TEST_CALLS_AT_ONCE		4
#define TEST_CALLS_TRIPS		40
#define TEST_CALLS_TICKS		40000		//At most, for all of them.
#define TEST_CALLS_CHASE		(14 * 60 * TICKS_IN_MINUTE)
#define TEST_CALLS_FAR			100			//Game cells from the officer to whoever's wanted, at least.
#define TEST_CALLS_BY_CAR		40			//And that their car is from them.
#define TEST_CALLS_STRETCHER	240			//Game cells that a stretcher is pushed at most,
#define TEST_CALLS_HURT_EVERY	20			//for one person in so many,
#define TEST_CALLS_NEARLY		10			//and how much farther than the nearest place an ambulance may stop, for the sake of one at the kerb.
#define TEST_CALLS_CHASES		4			//In one town, as those who are caught fill its cells,
#define TEST_CALLS_TOWNS		4			//and at most in so many, until one's brought back by car.
#define TEST_CALLS_BACK			100			//Ticks of that.
#define TEST_CALLS_BESIDE		48			//Scooters that wait at a junction as something comes up behind them that has its lights on,
#define TEST_CALLS_BESIDE_TICKS	8000		//At most, until both are there.
#define TEST_CALLS_BY_IT		8			//Quarters of a game cell from the one that stands, that something's going round it already,
#define TEST_CALLS_ROUND		515			//and so far beside it, from the middle of one to the middle of the other.
#define TEST_CALLS_TRIES		20			//Times as many places as there are that are looked at, until there isn't one that would do.
#define TEST_CALLS_CHANGES		24			//Times that something's changing into the lane of one that stands in the road, close behind it.
#define TEST_CALLS_CHANGE_SPEED	60
#define TEST_CALLS_BETWEEN		24			//Times that something goes round one that stands in the road, with another before it and an ambulance behind it.


//Traffic that something can be put into anywhere.
class CTestTraffic : public CCityTraffic
{
public:
	void	PutInLane(uint16 uiVehicle, int32 iAlong, int32 iSpeed);
	void	TakeOff(uint16 uiVehicle);
};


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
	for (ui = 0; ui < pcTraffic->GetNetwork()->NumJunctions(); ui++)
	{
		psJunction = pcTraffic->GetNetwork()->GetJunction(ui);
		for (i = 0; i < psJunction->iVehicles; i++)
		{
			iOff += (pcTraffic->GetVehicle(psJunction->auiVehicles[i])->uiLane == CITY_NONE) ? 1 : 0;
		}
	}
	return iOff;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's been let into a junction, or is in it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLetIn(SCityVehicle* psVehicle) { return (psVehicle->uiLane != CITY_NONE) && (psVehicle->bLetIn || psVehicle->bCrossing); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the lights before it, or that it has just gone by, are red.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAtRed(CCityTraffic* pcTraffic, SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;

	psLane = pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane);
	return (psLane->uiTo != CITY_NONE) && (pcTraffic->GetLights()->Get(pcTraffic->GetNetwork()->GetJunction(psLane->uiTo), (ECitySide)psLane->uiSide) == TL_Red);
}


//////////////////////////////////////////////////////////////////////////
//
// So many trips a few at a time between the same places, with their lights on or not.  Returns how many ticks they take in all.
//
//////////////////////////////////////////////////////////////////////////
static int32 DriveTrips(CCity* pcCity, uint8 uiColour, int32* piTouching, int32* piMadeWay, int32* piOnRed)
{
	Ptr<CCitySimulation>	pSimulation;
	CArrayTemplate<int32>	aiBegan;		//By vehicle: when it set off, or -1.
	CArrayTemplate<uint8>	auiTaken;		//By place.
	CArrayTemplate<uint8>	auiLetIn;		//By vehicle.
	CCityTraffic*			pcTraffic;
	SCityVehicle*			psVehicle;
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

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, (size)TEST_CALLS_PEOPLE, (size)TEST_CALLS_OTHERS);
	StopDriving(&pSimulation);
	pcTraffic = pSimulation->GetTraffic();
	pcOwned = pSimulation->GetBehaviour()->GetVehicles();
	uiPlaces = pcCity->GetGrid()->GetParking()->NumElements();
	InitFilled(&aiBegan, pcTraffic->NumVehicles(), (int32)-1);
	InitFilled(&auiTaken, uiPlaces, (uint8)0);
	InitFilled(&auiLetIn, pcTraffic->NumVehicles(), (uint8)0);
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
			if ((uiFrom != uiTo) && !IsPlaceInRoad(pcCity, uiFrom) && !IsPlaceInRoad(pcCity, uiTo) && (*auiTaken.Get(uiFrom) == 0) && (*auiTaken.Get(uiTo) == 0) && pcTraffic->GetTrips()->GetDriveWays()->IsReached(uiFrom) && pcTraffic->GetTrips()->GetDriveWays()->IsReached(uiTo))
			{
				uiTrip = pcTraffic->GetTrips()->SetOff(VK_Ambulance, uiColour, uiFrom, uiTo);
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
			//A bus goes to the side for its stop too, and an ambulance to stand in the road, for nobody.
			psVehicle = pcTraffic->GetVehicle(ui);
			*piMadeWay += (psVehicle->bMakesWay && (psVehicle->uiLane != CITY_NONE) && !pcTraffic->IsUrgent(psVehicle) && !pcTraffic->GetTrips()->IsStanding(psVehicle) && (pcTraffic->GetUrgent()->FindWayMade(psVehicle) > 0)) ? 1 : 0;
			*piOnRed += ((*aiBegan.Get(ui) >= 0) && (*auiLetIn.Get(ui) == 0) && IsLetIn(psVehicle) && IsAtRed(pcTraffic, psVehicle)) ? 1 : 0;
			*auiLetIn.Get(ui) = IsLetIn(psVehicle) ? 1 : 0;
			if ((*aiBegan.Get(ui) >= 0) && pcTraffic->GetTrips()->IsThere((uint16)ui))
			{
				iThere++;
				iTicks += iTick - *aiBegan.Get(ui);
				*aiBegan.Get(ui) = -1;
				pcTraffic->GetTrips()->End((uint16)ui);
			}
		}
		*piTouching += ((iTick & 7) == 0) ? CountTouching(pcTraffic) : 0;
		iOffLane += CountOffLane(pcTraffic);
	}
	AssertInt(TEST_CALLS_TRIPS, iThere);
	AssertInt(0, iOffLane);
	auiLetIn.Kill();
	auiTaken.Kill();
	aiBegan.Kill();
	pSimulation = NULL;
	return iTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// An ambulance is there much sooner with its lights on.  Others go to one side for it without anything touching, and nobody does for
// one that has them off.  It goes on when they're red, if nothing's in its way, and that one waits for green.
//
//////////////////////////////////////////////////////////////////////////
static void TestLightsOn(CCity* pcCity)
{
	CCity		cOther;
	uint32		uiSeed;
	int32		iLit;
	int32		iOut;
	int32		iTouchingLit;
	int32		iTouching;
	int32		iMadeWay;
	int32		iNone;
	int32		iTouchingOther;
	int32		iOnRedLit;
	int32		iOnRed;
	int32		iOnRedOther;

	iOnRedOther = 0;
	iOnRedLit = 0;
	iOnRed = 0;
	iTouchingOther = 0;
	iTouchingLit = 0;
	iTouching = 0;
	iMadeWay = 0;
	iNone = 0;
	iLit = DriveTrips(pcCity, BEACON_RED, &iTouchingLit, &iMadeWay, &iOnRedLit);
	iOut = DriveTrips(pcCity, BEACON_OUT, &iTouching, &iNone, &iOnRed);
	gcLogger.Info2(IntToString(TEST_CALLS_TRIPS), " trips took ", IntToString(iLit / TEST_CALLS_TRIPS), " ticks each with lights on and ", IntToString(iOut / TEST_CALLS_TRIPS), " without; others made way for ", IntToString(iMadeWay),
		" ticks; touching: ", IntToString(iTouchingLit), " and ", IntToString(iTouching), "; let into a junction on red: ", IntToString(iOnRedLit), " and ", IntToString(iOnRed), NULL);
	AssertTrue(iLit * 5 < iOut * 4);
	AssertTrue(iOnRedLit > 0);
	AssertInt(0, iOnRed);
	for (uiSeed = TEST_CALLS_SEED + 1; (iMadeWay == 0) && (uiSeed < TEST_CALLS_SEED + TEST_CALLS_TOWNS); uiSeed++)
	{
		cOther.Init();		//Nobody happens to be before it in one town in three.
		MakeCity(&cOther, uiSeed, 256, 256);
		DriveTrips(&cOther, BEACON_RED, &iTouchingOther, &iMadeWay, &iOnRedOther);
		cOther.Kill();
	}
	AssertTrue(iMadeWay > 0);
	AssertInt(0, iNone);
	AssertTrue(iTouchingLit <= iTouching + TEST_CALLS_TRIPS / 5);		//It's 0 to 6, over ten cities.
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to park, in another lane than two others and not one that's taken, that it can be driven to from both.  BEHAVIOUR_NONE if none's
// found.
//
//////////////////////////////////////////////////////////////////////////
static uint16 PickFarPlace(CCity* pcCity, CDriveWays* pcWays, uint16 uiFrom, uint16 uiOther, uint16 uiTaken, uint32* puiRandom)
{
	uint16	uiTo;
	size	ui;

	for (ui = 0; ui < pcCity->GetGrid()->GetParking()->NumElements() * TEST_CALLS_TRIES; ui++)
	{
		*puiRandom = *puiRandom * 1103515245 + 12345;
		uiTo = (uint16)((*puiRandom >> 8) % pcCity->GetGrid()->GetParking()->NumElements());
		if ((uiTo != uiTaken) && pcWays->IsReached(uiTo) && !IsPlaceInRoad(pcCity, uiTo) && (pcWays->GetEnd(uiTo)->uiLane != pcWays->GetEnd(uiFrom)->uiLane) && (pcWays->GetRoutes()->GetTicks(uiFrom, uiTo) != INT32_MAX) && (pcWays->GetRoutes()->GetTicks(uiOther, uiTo) != INT32_MAX))
		{
			return uiTo;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Something that has just been told to go from a kerb is in the lane already, somewhere along it.
//
//////////////////////////////////////////////////////////////////////////
void CTestTraffic::PutInLane(uint16 uiVehicle, int32 iAlong, int32 iSpeed)
{
	SCityVehicle*	psVehicle;
	SCityTrip*		psTrip;

	psVehicle = GetVehicle(uiVehicle);
	psTrip = GetTrips()->Get(uiVehicle);
	InsertVehicle(psVehicle, GetTrips()->GetDriveWays()->GetEnd(psTrip->uiFrom)->uiLane, iAlong);
	psVehicle->bOffRoad = false;
	psVehicle->iSpeed = iSpeed;
	psTrip->uiState = TS_OnRoad;
}
void CTestTraffic::TakeOff(uint16 uiVehicle) { RemoveVehicle(GetVehicle(uiVehicle)); }		//The road.


//////////////////////////////////////////////////////////////////////////
//
// A scooter comes to a junction as an ambulance comes up behind it, with its lights on.  Both get to where they're going, wherever the scooter
// is by then: neither waits for the other beside it at the line.
//
//////////////////////////////////////////////////////////////////////////
static void TestBesideScooters(CCity* pcCity)
{
	CFootPaths		cPaths;
	CTestTraffic	cTraffic;
	CDriveWays*		pcWays;
	SDriveEnd*		psEnd;
	SCityVehicle*	psScooter;
	uint32			uiRandom;
	uint16			uiPlaces;
	uint16			uiFrom;
	uint16			uiOther;
	uint16			uiTo;
	uint16			uiAlso;
	uint16			uiScooter;
	uint16			uiAmbulance;
	int32			iEnd;
	int32			iPairs;
	int32			iStuck;
	int32			iBeside;
	int32			iTick;

	InitTestPaths(&cPaths, pcCity);
	cTraffic.Init();
	cTraffic.Make(pcCity, &cPaths, 1);
	pcWays = cTraffic.GetTrips()->GetDriveWays();
	uiPlaces = (uint16)pcCity->GetGrid()->GetParking()->NumElements();
	uiRandom = 99;
	iPairs = 0;
	iStuck = 0;
	iBeside = 0;
	for (uiFrom = 0; (uiFrom < uiPlaces) && (iPairs < TEST_CALLS_BESIDE) && (iStuck == 0); uiFrom++)
	{
		psEnd = pcWays->GetEnd(uiFrom);
		if (!pcWays->IsReached(uiFrom) || !psEnd->bKerb || psEnd->bInRoad || (cTraffic.GetNetwork()->GetLane(psEnd->uiLane)->uiTo == CITY_NONE))
		{
			continue;
		}
		for (uiOther = (uint16)(uiFrom + 1); (uiOther < uiPlaces) && (!pcWays->IsReached(uiOther) || !pcWays->GetEnd(uiOther)->bKerb || pcWays->GetEnd(uiOther)->bInRoad || (pcWays->GetEnd(uiOther)->uiLane != psEnd->uiLane)); uiOther++)
		{
		}
		if (uiOther == uiPlaces)
		{
			continue;
		}
		uiTo = PickFarPlace(pcCity, pcWays, uiFrom, uiOther, BEHAVIOUR_NONE, &uiRandom);
		uiAlso = PickFarPlace(pcCity, pcWays, uiFrom, uiOther, uiTo, &uiRandom);
		if ((uiTo == BEHAVIOUR_NONE) || (uiAlso == BEHAVIOUR_NONE))
		{
			continue;
		}
		uiScooter = cTraffic.GetTrips()->SetOff(VK_Scooter, 0, uiFrom, uiTo);
		uiAmbulance = cTraffic.GetTrips()->SetOff(VK_Ambulance, BEACON_RED, uiOther, uiAlso);
		AssertTrue((uiScooter != CITY_NONE) && (uiAmbulance != CITY_NONE));
		psScooter = cTraffic.GetVehicle(uiScooter);
		iEnd = cTraffic.GetNetwork()->GetLane(psEnd->uiLane)->iLength;
		cTraffic.PutInLane(uiScooter, iEnd - TRAFFIC_CELL - (iPairs % 8) * 100, 40);
		cTraffic.PutInLane(uiAmbulance, iEnd - TRAFFIC_CELL * 5 - (iPairs % 8) * 100, 40);
		for (iTick = 0; (iTick < TEST_CALLS_BESIDE_TICKS) && (!cTraffic.GetTrips()->IsThere(uiScooter) || !cTraffic.GetTrips()->IsThere(uiAmbulance)); iTick++)
		{
			cTraffic.Tick();
			iBeside += (psScooter->bMakesWay && (psScooter->uiLane == psEnd->uiLane) && (iEnd - psScooter->iAlong < TRAFFIC_CELL)) ? 1 : 0;
		}
		iPairs++;
		iStuck += (iTick == TEST_CALLS_BESIDE_TICKS) ? 1 : 0;
		cTraffic.GetTrips()->End(uiScooter);
		cTraffic.GetTrips()->End(uiAmbulance);
	}
	gcLogger.Info2(IntToString(iPairs), " scooters came to a junction before an ambulance, and made way at the line for ", IntToString(iBeside), " ticks", NULL);
	AssertInt(0, iStuck);
	AssertInt(TEST_CALLS_BESIDE, iPairs);
	AssertTrue(iBeside > 0);
	cTraffic.Kill();
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Another place that it can go to from where it is, with nothing in it: in the road, or not.  BEHAVIOUR_NONE if none's found.
//
//////////////////////////////////////////////////////////////////////////
static uint16 PickPlace(CCity* pcCity, CCitySimulation* pcSimulation, uint32* puiRandom, bool bInRoad, uint16 uiFrom)
{
	CDriveWays*	pcWays;
	uint16		uiPlace;
	size		ui;

	pcWays = pcSimulation->GetTraffic()->GetTrips()->GetDriveWays();
	for (ui = 0; ui < pcCity->GetGrid()->GetParking()->NumElements() * TEST_CALLS_TRIES; ui++)
	{
		*puiRandom = *puiRandom * 1103515245 + 12345;
		uiPlace = (uint16)((*puiRandom >> 8) % pcCity->GetGrid()->GetParking()->NumElements());
		if ((IsPlaceInRoad(pcCity, uiPlace) == bInRoad) && pcWays->IsReached(uiPlace) && (pcSimulation->GetBehaviour()->GetVehicles()->GetParked(uiPlace) == BEHAVIOUR_NONE) &&
			((uiFrom == BEHAVIOUR_NONE) || ((uiFrom != uiPlace) && (pcWays->GetRoutes()->GetTicks(uiFrom, uiPlace) != INT32_MAX))))
		{
			return uiPlace;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// It's sent on, with its lights on.  Returns where to, or BEHAVIOUR_NONE if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
static uint16 SetOffTo(CCity* pcCity, CCitySimulation* pcSimulation, uint32* puiRandom, bool bInRoad, uint16 uiFrom, uint16* puiTrip)
{
	uint16	uiTo;
	uint16	uiTrip;

	uiTo = PickPlace(pcCity, pcSimulation, puiRandom, bInRoad, uiFrom);
	AssertTrue(uiTo != BEHAVIOUR_NONE);
	if (uiTo == BEHAVIOUR_NONE)
	{
		return BEHAVIOUR_NONE;
	}
	uiTrip = pcSimulation->GetTraffic()->GetTrips()->SetOff(VK_Ambulance, BEACON_RED, uiFrom, uiTo);
	AssertTrue(uiTrip != CITY_NONE);
	AssertTrue((*puiTrip == CITY_NONE) || (*puiTrip == uiTrip));		//It's the same one that goes on.
	*puiTrip = uiTrip;
	return uiTo;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the others go by one that stands in the road in this tick, to the right of it.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountGoingRound(CCityTraffic* pcTraffic, SCityVehicle* psStands)
{
	SCityVehicle*	psOther;
	size			ui;
	int32			iPast;
	int32			iRound;

	iRound = 0;
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psOther = pcTraffic->GetVehicle(ui);
		iPast = psOther->iAlong - psStands->iAlong;
		iRound += ((psOther != psStands) && (psOther->uiLane == psStands->uiLane) && !psOther->bCrossing && !psOther->bOffRoad && (psOther->iAside < 0) && (iPast > 0) && (iPast <= psOther->iSpeed)) ? 1 : 0;
	}
	return iRound;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the others have stopped behind it, in its lane.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountHeldUp(CCityTraffic* pcTraffic, SCityVehicle* psStands)
{
	SCityVehicle*	psOther;
	size			ui;
	int32			iBehind;
	int32			iHeld;

	iHeld = 0;
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psOther = pcTraffic->GetVehicle(ui);
		iBehind = psStands->iAlong - psOther->iAlong;
		iHeld += ((psOther != psStands) && (psOther->uiLane == psStands->uiLane) && !psOther->bCrossing && !psOther->bOffRoad && (psOther->iSpeed == 0) && (iBehind > 0) && (iBehind < 4 * TRAFFIC_CELL)) ? 1 : 0;
	}
	return iHeld;
}


//////////////////////////////////////////////////////////////////////////
//
// Ambulances drive to somewhere in the road and stand there.  The others go round them without touching them, and then they go on to a place to
// park.
//
//////////////////////////////////////////////////////////////////////////
static void TestStandingInRoad(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*			pcTraffic;
	SCityVehicle*			psVehicle;
	uint32					uiRandom;
	uint16					auiPlace[TEST_STANDING];
	uint16					auiTrip[TEST_STANDING];
	int32					aiStood[TEST_STANDING];
	int32					iTick;
	int32					iStood;
	int32					iParked;
	int32					iRound;
	int32					iHeld;
	int32					iTouching;
	int32					iWrong;
	int32					i;
	bool					bFound;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, (size)TEST_CALLS_PEOPLE, (size)TEST_STANDING_OTHERS);
	StopDriving(&pSimulation);
	pcTraffic = pSimulation->GetTraffic();
	uiRandom = 77;
	bFound = true;
	for (i = 0; i < TEST_STANDING; i++)
	{
		auiPlace[i] = PickPlace(pcCity, &pSimulation, &uiRandom, false, BEHAVIOUR_NONE);
		bFound = bFound && (auiPlace[i] != BEHAVIOUR_NONE);
		auiTrip[i] = CITY_NONE;
		aiStood[i] = 0;
	}
	AssertTrue(bFound);
	iStood = 0;
	iParked = 0;
	iRound = 0;
	iHeld = 0;
	iTouching = 0;
	iWrong = 0;
	for (iTick = 0; (iTick < TEST_STANDING_TICKS) && bFound; iTick++)
	{
		for (i = 0; (i < TEST_STANDING) && bFound; i++)
		{
			if ((auiTrip[i] == CITY_NONE) && (iTick < TEST_STANDING_TICKS / 2))
			{
				auiPlace[i] = SetOffTo(pcCity, &pSimulation, &uiRandom, true, auiPlace[i], &auiTrip[i]);
				bFound = auiPlace[i] != BEHAVIOUR_NONE;
			}
			if ((auiTrip[i] == CITY_NONE) || !pcTraffic->GetTrips()->IsThere(auiTrip[i]))
			{
				continue;
			}
			psVehicle = pcTraffic->GetVehicle(auiTrip[i]);
			if (!pcTraffic->GetTrips()->IsStanding(psVehicle))
			{
				pcTraffic->GetTrips()->End(auiTrip[i]);
				auiTrip[i] = CITY_NONE;
				iParked++;
				continue;
			}
			iWrong += (pcTraffic->GetTrips()->IsStandingIn(auiPlace[i]) && !pcTraffic->IsUrgent(psVehicle)) ? 0 : 1;
			iRound += CountGoingRound(pcTraffic, psVehicle);
			iHeld += CountHeldUp(pcTraffic, psVehicle);
			iStood += (aiStood[i] == 0) ? 1 : 0;
			aiStood[i]++;
			if (aiStood[i] > TEST_STANDS)
			{
				aiStood[i] = 0;
				auiPlace[i] = SetOffTo(pcCity, &pSimulation, &uiRandom, false, auiPlace[i], &auiTrip[i]);
				bFound = auiPlace[i] != BEHAVIOUR_NONE;
			}
		}
		pSimulation->Tick();
		iTouching += ((iTick & 7) == 0) ? CountTouching(pcTraffic) : 0;
	}
	for (i = 0; i < TEST_STANDING; i++)
	{
		iWrong += (auiTrip[i] != CITY_NONE) ? 1 : 0;
	}
	gcLogger.Info2("Stood in the road ", IntToString(iStood), " times and parked ", IntToString(iParked), " times after that; ", IntToString(iRound), " others went round them, held up for ", IntToString(iHeld), " ticks, and two touched ", IntToString(iTouching), " times", NULL);
	AssertInt(0, iWrong);
	AssertInt(iStood, iParked);
	AssertTrue(iStood >= TEST_STANDING * 2);
	AssertTrue(iRound > TEST_STANDING / 2);
	AssertTrue(iHeld * 20 < iStood * TEST_STANDS);		//Few have to wait, and not for long.
	AssertTrue(iTouching <= iStood / 2);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The next place to park by a lane's kerb from uiFrom on, or as many as there are.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindByKerb(CDriveWays* pcWays, uint16 uiFrom, uint16 uiPlaces, uint16 uiLane)
{
	SDriveEnd*	psEnd;
	uint16		ui;

	for (ui = uiFrom; ui < uiPlaces; ui++)
	{
		psEnd = pcWays->GetEnd(ui);
		if (pcWays->IsReached(ui) && psEnd->bKerb && !psEnd->bInRoad && (psEnd->uiLane == uiLane))
		{
			return ui;
		}
	}
	return uiPlaces;
}


//////////////////////////////////////////////////////////////////////////
//
// A scooter is before a car that goes round an ambulance that stands in the road, and another ambulance comes up behind the car with its
// lights on.  The scooter doesn't wait for that one to go by, as it can't until the car has gone on, and that can't until the scooter has.
// Nor does a truck come back to the middle of its lane too soon when a scooter's close behind it, which is in front of the one that stands sooner.
//
//////////////////////////////////////////////////////////////////////////
static void TestBetween(CCity* pcCity, const uint8* pauiKind, const int32* paiBefore)
{
	CFootPaths		cPaths;
	CTestTraffic	cTraffic;
	CDriveWays*		pcWays;
	SCityVehicle*	psStands;
	uint32			uiRandom;
	uint16			uiPlaces;
	uint16			uiRoad;
	uint16			uiFrom;
	uint16			uiLane;
	uint16			uiStands;
	uint16			auiFrom[3];
	uint16			auiTo[3];
	uint16			auiTrip[3];
	int32			iTimes;
	int32			iStuck;
	int32			iThere;
	int32			iTouching;
	int32			iTick;
	int32			iTries;
	int32			i;

	InitTestPaths(&cPaths, pcCity);
	cTraffic.Init();
	cTraffic.Make(pcCity, &cPaths, 1);
	pcWays = cTraffic.GetTrips()->GetDriveWays();
	uiPlaces = (uint16)pcCity->GetGrid()->GetParking()->NumElements();
	uiRandom = 5;
	iTimes = 0;
	iStuck = 0;
	iTouching = 0;
	for (uiRoad = 0; (uiRoad < uiPlaces) && (iTimes < TEST_CALLS_BETWEEN); uiRoad++)
	{
		if (!pcWays->IsReached(uiRoad) || !pcWays->GetEnd(uiRoad)->bInRoad)
		{
			continue;
		}
		uiLane = pcWays->GetEnd(uiRoad)->uiLane;
		auiFrom[0] = FindByKerb(pcWays, 0, uiPlaces, uiLane);
		auiFrom[1] = FindByKerb(pcWays, (uint16)(auiFrom[0] + 1), uiPlaces, uiLane);
		auiFrom[2] = FindByKerb(pcWays, (uint16)(auiFrom[1] + 1), uiPlaces, uiLane);
		if ((auiFrom[2] >= uiPlaces) || (cTraffic.GetNetwork()->GetLane(uiLane)->uiTo == CITY_NONE))
		{
			continue;
		}
		iTries = 0;
		do
		{
			uiFrom = PickFarPlace(pcCity, pcWays, auiFrom[0], auiFrom[1], BEHAVIOUR_NONE, &uiRandom);
			iTries++;
		}
		while ((uiFrom != BEHAVIOUR_NONE) && (pcWays->GetRoutes()->GetTicks(uiFrom, uiRoad) == INT32_MAX) && (iTries < uiPlaces));
		if ((uiFrom == BEHAVIOUR_NONE) || (pcWays->GetRoutes()->GetTicks(uiFrom, uiRoad) == INT32_MAX))
		{
			continue;
		}
		uiStands = cTraffic.GetTrips()->SetOff(VK_Ambulance, BEACON_RED, uiFrom, uiRoad);
		AssertTrue(uiStands != CITY_NONE);
		for (iTick = 0; (iTick < TEST_CALLS_BESIDE_TICKS) && !cTraffic.GetTrips()->IsThere(uiStands); iTick++)
		{
			cTraffic.Tick();
		}
		psStands = cTraffic.GetVehicle(uiStands);
		AssertTrue(cTraffic.GetTrips()->IsStanding(psStands));
		if ((psStands->iAlong < TRAFFIC_CELL * 10) || (cTraffic.GetNetwork()->GetLane(uiLane)->iLength - psStands->iAlong < TRAFFIC_CELL * 5))
		{
			cTraffic.GetTrips()->TakeAway(uiRoad);
			continue;
		}
		for (iTick = 0; (iTick < TEST_CALLS_BESIDE_TICKS) && (cTraffic.NumInLane(uiLane) > 1); iTick++)
		{
			cTraffic.Tick();		//Or they'd be put on top of a bus.
		}
		for (i = 0; i < 3; i++)
		{
			auiTo[i] = PickFarPlace(pcCity, pcWays, auiFrom[0], auiFrom[1], (i > 0) ? auiTo[i - 1] : (uint16)BEHAVIOUR_NONE, &uiRandom);
		}
		if ((auiTo[0] == BEHAVIOUR_NONE) || (auiTo[1] == BEHAVIOUR_NONE) || (auiTo[2] == BEHAVIOUR_NONE))
		{
			cTraffic.GetTrips()->TakeAway(uiRoad);
			continue;
		}
		for (i = 0; i < 3; i++)
		{
			auiTrip[i] = cTraffic.GetTrips()->SetOff(pauiKind[i], HasBeacons(pauiKind[i]) ? (uint8)BEACON_RED : (uint8)0, auiFrom[i], auiTo[i]);
			AssertTrue(auiTrip[i] != CITY_NONE);
			cTraffic.PutInLane(auiTrip[i], psStands->iAlong + paiBefore[i] * TRAFFIC_CELL / 4, 0);
			if (abs(paiBefore[i]) < TEST_CALLS_BY_IT)
			{
				cTraffic.GetVehicle(auiTrip[i])->iAside = psStands->iAside - TEST_CALLS_ROUND;
				cTraffic.GetVehicle(auiTrip[i])->bMakesWay = true;
			}
		}
		iThere = 0;
		for (iTick = 0; (iTick < TEST_CALLS_BESIDE_TICKS) && (iThere < 3); iTick++)
		{
			cTraffic.Tick();
			iTouching += CountTouching(&cTraffic);
			for (i = 0, iThere = 0; i < 3; i++)
			{
				iThere += cTraffic.GetTrips()->IsThere(auiTrip[i]) ? 1 : 0;
			}
		}
		iStuck += (iThere < 3) ? 1 : 0;
		iTimes++;
		for (i = 0; i < 3; i++)
		{
			if (!cTraffic.GetTrips()->IsThere(auiTrip[i]))
			{
				cTraffic.TakeOff(auiTrip[i]);
			}
			cTraffic.GetTrips()->End(auiTrip[i]);
		}
		cTraffic.GetTrips()->TakeAway(uiRoad);
	}
	gcLogger.Info2(IntToString(iTimes), " times three went round one in the road, ", IntToString(iStuck), " times they didn't all get on, and ", IntToString(iTouching), " times two touched", NULL);
	AssertInt(TEST_CALLS_BETWEEN, iTimes);
	AssertInt(0, iStuck);
	AssertInt(0, iTouching);
	cTraffic.Kill();
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Something's half way into the lane by the kerb, close behind an ambulance that stands in the road there.  It goes round that and on to where
// it's going.  They used to wait for each other: it was too far over to go by, and couldn't go back as it only came over as it went on.
//
//////////////////////////////////////////////////////////////////////////
static void TestChangeBehind(CCity* pcCity)
{
	static const uint8	auiKind[3] = { VK_Car, VK_Truck, VK_Ambulance };
	static const int32	aiBefore[3] = { 12, 14, 20 };					//Quarters of a game cell.
	static const int32	aiAside[4] = { -900, -500, -240, -60 };
	CFootPaths			cPaths;
	CTestTraffic		cTraffic;
	CDriveWays*			pcWays;
	STrafficLane*		psLane;
	SCityVehicle*		psChanges;
	uint32				uiRandom;
	uint16				uiPlaces;
	uint16				uiRoad;
	uint16				uiFrom;
	uint16				uiTo;
	uint16				uiChanges;
	int32				iTimes;
	int32				iStuck;
	int32				iTouching;
	int32				iTick;

	InitTestPaths(&cPaths, pcCity);
	cTraffic.Init();
	cTraffic.Make(pcCity, &cPaths, 1);
	pcWays = cTraffic.GetTrips()->GetDriveWays();
	uiPlaces = (uint16)pcCity->GetGrid()->GetParking()->NumElements();
	uiRandom = 7;
	iTimes = 0;
	iStuck = 0;
	iTouching = 0;
	for (uiRoad = 0; (uiRoad < uiPlaces) && (iTimes < TEST_CALLS_CHANGES); uiRoad++)
	{
		if (!pcWays->IsReached(uiRoad) || !pcWays->GetEnd(uiRoad)->bInRoad)
		{
			continue;
		}
		psLane = cTraffic.GetNetwork()->GetLane(pcWays->GetEnd(uiRoad)->uiLane);
		uiFrom = FindByKerb(pcWays, 0, uiPlaces, pcWays->GetEnd(uiRoad)->uiLane);
		if ((uiFrom >= uiPlaces) || (psLane->uiBeside == CITY_NONE) || (psLane->uiLane != 0) || (psLane->uiTo == CITY_NONE) || (pcWays->GetEnd(uiRoad)->iAlong < TRAFFIC_CELL * 10) ||
			(psLane->iLength - pcWays->GetEnd(uiRoad)->iAlong < TRAFFIC_CELL * 5) || (cTraffic.NumInLane(pcWays->GetEnd(uiRoad)->uiLane) > 0) || !cTraffic.GetTrips()->StandInRoad(VK_Ambulance, BEACON_RED, uiRoad))
		{
			continue;
		}
		uiTo = PickFarPlace(pcCity, pcWays, uiFrom, uiFrom, BEHAVIOUR_NONE, &uiRandom);
		if (uiTo == BEHAVIOUR_NONE)
		{
			cTraffic.GetTrips()->TakeAway(uiRoad);
			continue;
		}
		uiChanges = cTraffic.GetTrips()->SetOff(auiKind[iTimes % 3], (uint8)BEACON_OUT, uiFrom, uiTo);
		AssertTrue(uiChanges != CITY_NONE);
		cTraffic.PutInLane(uiChanges, pcWays->GetEnd(uiRoad)->iAlong - aiBefore[iTimes / 3 % 3] * TRAFFIC_CELL / 4, TEST_CALLS_CHANGE_SPEED);
		psChanges = cTraffic.GetVehicle(uiChanges);
		psChanges->iAside = aiAside[iTimes % 4];
		psChanges->bChangesLane = true;
		for (iTick = 0; (iTick < TEST_CALLS_BESIDE_TICKS) && !cTraffic.GetTrips()->IsThere(uiChanges); iTick++)
		{
			cTraffic.Tick();
			iTouching += CountTouching(&cTraffic);
		}
		if (!cTraffic.GetTrips()->IsThere(uiChanges))
		{
			iStuck++;
			cTraffic.TakeOff(uiChanges);
		}
		cTraffic.GetTrips()->End(uiChanges);
		cTraffic.GetTrips()->TakeAway(uiRoad);
		iTimes++;
	}
	gcLogger.Info2(IntToString(iTimes), " changed lane close behind one in the road, ", IntToString(iStuck), " of them didn't get on, and ", IntToString(iTouching), " times two touched", NULL);
	AssertInt(TEST_CALLS_CHANGES, iTimes);
	AssertInt(0, iStuck);
	AssertInt(0, iTouching);
	cTraffic.Kill();
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An ambulance that's left standing in the road is at its own place within the hour, but not while somebody would see it go, or while it's
// wanted for somebody who's hurt.
//
//////////////////////////////////////////////////////////////////////////
static void TestLeftInRoad(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	COwnedVehicles*			pcVehicles;
	SParkingPlace*			psPlace;
	uint32					uiRandom;
	uint16					uiVehicle;
	uint16					uiRoad;
	uint16					uiOwn;
	int32					iHours;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60 + 5, (size)TEST_CALLS_PEOPLE, (size)TEST_STANDING_OTHERS);
	StopDriving(&pSimulation);
	pcPeople = pSimulation->GetBehaviour();
	pcVehicles = pcPeople->GetVehicles();
	for (uiVehicle = 0; (uiVehicle < pcVehicles->NumVehicles()) && ((pcVehicles->Get(uiVehicle)->uiKind != VK_Ambulance) || (pcVehicles->Get(uiVehicle)->uiOwnPlace != pcVehicles->Get(uiVehicle)->uiPlace)); uiVehicle++)
	{
	}
	AssertTrue(uiVehicle < pcVehicles->NumVehicles());
	if (uiVehicle == pcVehicles->NumVehicles())
	{
		return;
	}
	uiOwn = pcVehicles->Get(uiVehicle)->uiOwnPlace;
	uiRandom = 7;
	uiRoad = PickPlace(pcCity, &pSimulation, &uiRandom, true, uiOwn);
	AssertTrue(uiRoad != BEHAVIOUR_NONE);
	if (uiRoad == BEHAVIOUR_NONE)
	{
		return;
	}
	pcVehicles->MoveTo(uiVehicle, uiRoad);
	psPlace = pcVehicles->GetPlace(uiRoad);
	pcPeople->SetShown(SInt32Vec2(psPlace->uiX, psPlace->uiY), 20);
	TickMinutes(&pSimulation, 60);
	AssertInt(uiRoad, pcVehicles->Get(uiVehicle)->uiPlace);
	pcPeople->SetShown(SInt32Vec2(0, 0), 0);
	for (iHours = 0; (iHours < TEST_HURT_HOURS) && pcPeople->GetHurt()->IsForHurt(uiVehicle); iHours++)
	{
		TickMinutes(&pSimulation, 60);
	}
	TickMinutes(&pSimulation, 60);
	AssertInt(uiOwn, pcVehicles->Get(uiVehicle)->uiPlace);
	pSimulation = NULL;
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
	for (uiOther = 0; (uiOther < pcVehicles->NumVehicles()) && HasBeacons(pcVehicles->Get(uiOther)->uiKind); uiOther++)
	{
	}
	AssertTrue(uiOther < pcVehicles->NumVehicles());
	if (uiOther == pcVehicles->NumVehicles())
	{
		return;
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
// How far it is to walk from the nearest place that an ambulance can get to and back from, in the road too.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLeastWalk(CCityBehaviour* pcPeople, uint16 uiAmbulance, SInt32Vec2 sTo)
{
	COwnedVehicles*	pcVehicles;
	CDriveWays*		pcWays;
	SOwnedVehicle*	psAmbulance;
	uint16			ui;
	int32			iWalk;
	int32			iLeast;

	pcVehicles = pcPeople->GetVehicles();
	pcWays = pcPeople->GetDrives()->GetWays();
	psAmbulance = pcVehicles->Get(uiAmbulance);
	iLeast = TEST_CALLS_STRETCHER + 1;
	for (ui = 0; ui < pcVehicles->NumPlaces(); ui++)
	{
		if (!pcWays->IsReached(ui) || (!pcVehicles->IsFreeForKind(ui, VK_Ambulance) && !pcVehicles->IsFree(ui, PARKING_IN_ROAD)))
		{
			continue;
		}
		iWalk = pcWays->GetFeet()->GetWalk(ui, sTo, iLeast - 1);
		if ((iWalk < iLeast) && (pcWays->GetRoutes()->GetTicks(psAmbulance->uiPlace, ui) != INT32_MAX) && (pcWays->GetRoutes()->GetTicks(ui, psAmbulance->uiOwnPlace) != INT32_MAX))
		{
			iLeast = iWalk;
		}
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// An ambulance stops about as near as it can to somebody who's hurt, wherever they live: in the road if the places to park are farther off.
//
//////////////////////////////////////////////////////////////////////////
static void TestNearHurt(CCityBehaviour* pcPeople)
{
	COwnedVehicles*	pcVehicles;
	CDriveWays*		pcWays;
	SInt32Vec2		sTo;
	uint16			uiAmbulance;
	uint16			uiPlace;
	uint16			uiWho;
	int32			iLeast;
	int32			iAsked;
	int32			iInRoad;
	int32			iFarther;

	pcVehicles = pcPeople->GetVehicles();
	pcWays = pcPeople->GetDrives()->GetWays();
	for (uiAmbulance = 0; (uiAmbulance < pcVehicles->NumVehicles()) && ((pcVehicles->Get(uiAmbulance)->uiKind != VK_Ambulance) || (pcVehicles->Get(uiAmbulance)->uiOwnPlace == BEHAVIOUR_NONE)); uiAmbulance++)
	{
	}
	AssertTrue(uiAmbulance < pcVehicles->NumVehicles());
	iAsked = 0;
	iInRoad = 0;
	iFarther = 0;
	for (uiWho = 0; (uiAmbulance < pcVehicles->NumVehicles()) && (uiWho < pcPeople->NumWhos()); uiWho += TEST_CALLS_HURT_EVERY)
	{
		if (!pcPeople->HasHome(uiWho))
		{
			continue;
		}
		sTo = pcPeople->GetHomeCell(uiWho);
		iLeast = GetLeastWalk(pcPeople, uiAmbulance, sTo);
		uiPlace = pcPeople->GetDrives()->FindPlaceForHurt(uiAmbulance, sTo, TEST_CALLS_STRETCHER);
		if ((iLeast > TEST_CALLS_STRETCHER) || (uiPlace == BEHAVIOUR_NONE))
		{
			continue;
		}
		iAsked++;
		iInRoad += IsPlaceInRoad(pcPeople->GetParts()->pcCity, uiPlace) ? 1 : 0;
		iFarther += (pcWays->GetFeet()->GetWalk(uiPlace, sTo, TEST_CALLS_STRETCHER) > iLeast + TEST_CALLS_NEARLY) ? 1 : 0;
	}
	AssertTrue(iAsked > 20);
	AssertTrue(iInRoad > 0);
	AssertTrue(iFarther * 10 <= iAsked);		//Now and then the nearest can't be got to, or back from.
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
	for (uiPost = 0; uiPost < pcPeople->GetWork()->Num(); uiPost++)
	{
		uiVehicle = pcVehicles->GetOfPost(uiPost);
		uiWho = pcPeople->GetWork()->Get(uiPost)->uiWho;
		if ((pcPeople->GetWork()->Get(uiPost)->uiDress != PDR_Police) || (uiVehicle == BEHAVIOUR_NONE) || (uiWho == BEHAVIOUR_NONE) || !pcPeople->GetRounds()->IsOn(uiWho) || (pcPeople->GetDrives()->GetDriver(uiVehicle) != BEHAVIOUR_NONE) || pcPeople->GetWalkers()->IsWalking(uiWho))
		{
			continue;
		}
		psPlace = pcVehicles->GetPlace(pcVehicles->Get(uiVehicle)->uiPlace);
		if ((GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(pcPeople->GetPlace(uiWho))) <= TEST_CALLS_BY_CAR) &&
			pcPeople->GetDrives()->GetWays()->GetFeet()->IsWalkShort(pcVehicles->Get(uiVehicle)->uiPlace, pcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(pcPeople->GetPlace(uiWho))))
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
	sFrom = pcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(pcPeople->GetPlace(uiOfficer));
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		sTo = pcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(pcPeople->GetPlace(uiWho));
		iFar = GetCellsApart(sFrom, sTo);
		if ((iFar < TEST_CALLS_FAR) || (pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (pcPeople->GetTaskOf(uiWho) != PTA_Work) || pcPeople->GetWalkers()->IsWalking(uiWho))
		{
			continue;
		}
		uiPlace = pcVehicles->FindPlaceFor(uiVehicle, sTo, TEST_CALLS_BY_CAR, false);
		if ((uiPlace != BEHAVIOUR_NONE) && (pcPeople->GetDrives()->GetWays()->GetFeet()->GetTrouble(pcVehicles->Get(uiVehicle)->uiPlace, uiPlace, sFrom, sTo) < iFar * WALK_CELL_TICKS / RUN_FASTER))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the police's bunks is kept for somebody else that they've caught.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCellKept(CCityBehaviour* pcPeople, SPlace sCell, uint16 uiWho)
{
	uint8	ui;

	for (ui = 0; ui < pcPeople->GetCases()->Num(); ui++)
	{
		if ((pcPeople->GetCases()->Get(ui)->uiWho != uiWho) && (pcPeople->GetCases()->Get(ui)->uiState == CS_Caught) && pcPeople->GetCases()->Get(ui)->sPlace.Is(sCell))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is on foot from a game cell to the nearest of the police's bunks that somebody could be put in.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetNearestCell(CCityBehaviour* pcPeople, uint16 uiWho, SInt32Vec2 sFrom)
{
	CCityHomes*	pcHomes;
	SPlace		sCell;
	uint32		uiSpot;
	size		ui;
	int32		iNearest;

	pcHomes = pcPeople->GetParts()->pcHomes;
	iNearest = INT32_MAX;
	pcPeople->GetParts()->pcPaths->GetMeasures()->Measure(sFrom);
	for (ui = pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
	{
		for (uiSpot = pcHomes->FindSpot((uint16)ui, PAT_Cell); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindSpot((uint16)ui, PAT_Cell, uiSpot))
		{
			sCell = pcHomes->GetSpot(uiSpot)->sPlace;
			if (!IsCellKept(pcPeople, sCell, uiWho))
			{
				iNearest = Lesser(iNearest, (int32)pcPeople->GetParts()->pcPaths->GetMeasures()->GetMeasured(pcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(sCell)));
			}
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

	for (ui = 0; ui < pcPeople->GetCases()->Num(); ui++)
	{
		if (pcPeople->GetCases()->Get(ui)->uiWho == uiWho)
		{
			return pcPeople->GetCases()->Get(ui);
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
		uiOfficer = ((iTick % TICKS_IN_MINUTE == 0) && (pcPeople->GetCases()->Num() > 0)) ? FindOfficerWithCar(pcPeople) : (uint16)BEHAVIOUR_NONE;
		uiWanted = (uiOfficer != BEHAVIOUR_NONE) ? FindFarAway(pcPeople, uiOfficer) : (uint16)BEHAVIOUR_NONE;
	}
	if (uiWanted == BEHAVIOUR_NONE)
	{
		return false;
	}
	psCase = pcPeople->GetCases()->Get(0);		//Somebody else's until now.
	psCase->uiWho = uiWanted;
	psCase->uiKind = CK_Fight;			//The first theft's only a fine.
	psCase->uiUnseen = 0;
	psCase->uiOfficer = uiOfficer;
	psCase->uiState = CS_Sent;
	psCase->uiUntil = (uint16)(pcPeople->GetNow() + 10 * 60);
	uiVehicle = pcPeople->GetVehicles()->GetOfPost(pcPeople->GetPerson(uiOfficer)->uiPost);
	iCaught = 0;
	iCar = 0;
	bCaught = false;
	for (iTick = 0; (iTick < TEST_CALLS_CHASE) && !pcPeople->GetCases()->IsLockedUp(uiWanted); iTick++)
	{
		pSimulation->Tick();
		psCase = FindCaseAbout(pcPeople, uiWanted);
		if (!bCaught && (psCase != NULL) && (psCase->uiState == CS_Caught))
		{
			bCaught = true;
			iCaught = iTick;
			sCaught = pcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(pcPeople->GetPlace(uiWanted));
			psPlace = pcPeople->GetVehicles()->GetPlace(pcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
			iCar = GetCellsApart(sCaught, SInt32Vec2(psPlace->uiX, psPlace->uiY));
			iNearest = GetNearestCell(pcPeople, uiWanted, sCaught);		//First, as the other's measured from there too.
			AssertTrue(pcPeople->GetParts()->pcPaths->GetMeasures()->GetMeasured(pcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(psCase->sPlace)) <= iNearest + 1);		//They may have gone on a cell since it was chosen.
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
				psSeen->iBackLit += (bCaught && bLit && pcDrives->IsRider(uiVehicle, uiWanted)) ? 1 : 0;		//Without them it may be on its way to somebody else.
			}
		}
	}
	gcLogger.Info2("They were caught after ", IntToString(iCaught / TICKS_IN_MINUTE), " minutes with the car ", IntToString(iCar), " game cells away, and in a cell after ", IntToString(iTick / TICKS_IN_MINUTE), ".  Driven for ",
		IntToString(psSeen->iThere), " ticks to whoever's wanted and ", IntToString(psSeen->iBack), " back with them so far", NULL);
	AssertTrue(pcPeople->GetCases()->IsLockedUp(uiWanted));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An officer who's told of somebody far away drives there with their lights on.  Whoever's caught is brought to the nearest cell in that
// car, with its lights off, unless they were chased too far from it.
//
//////////////////////////////////////////////////////////////////////////
static void TestPoliceCar(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	STestChases				sSeen;
	int32					iTown;
	int32					i;

	memset(&sSeen, 0, sizeof(STestChases));
	for (iTown = 0; (iTown < TEST_CALLS_TOWNS) && (sSeen.iBack <= TEST_CALLS_BACK); iTown++)
	{
		pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)((6 + iTown * 2) * 60), (size)TEST_CALLS_PEOPLE, (size)TEST_CALLS_OTHERS);
		TestKeptKerbs(pSimulation->GetBehaviour());
		TestNearHurt(pSimulation->GetBehaviour());
		for (i = 0; (i < TEST_CALLS_CHASES) && (sSeen.iBack <= TEST_CALLS_BACK); i++)
		{
			if (!ChaseByCar(pSimulation, &sSeen))
			{
				break;
			}
		}
		pSimulation = NULL;
	}
	AssertTrue(sSeen.iThere > 100);
	AssertInt(sSeen.iThere, sSeen.iThereLit);
	AssertTrue(sSeen.iBack > TEST_CALLS_BACK);
	AssertInt(0, sSeen.iBackLit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityCalls(void)
{
	static const uint8	auiCall[3] = { VK_Scooter, VK_Car, VK_Ambulance };
	static const int32	aiBeforeCall[3] = { 12, -16, -32 };		//Quarters of a game cell from the one that stands.
	static const uint8	auiTruck[3] = { VK_Truck, VK_Scooter, VK_Truck };
	static const int32	aiBeforeTruck[3] = { 4, -5, -16 };		//It had to stop beside that one.
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, TEST_CALLS_SEED, 256, 256);
	TestLightsOn(&cCity);
	TestBesideScooters(&cCity);
	TestStandingInRoad(&cCity);
	TestBetween(&cCity, auiCall, aiBeforeCall);
	TestBetween(&cCity, auiTruck, aiBeforeTruck);
	TestChangeBehind(&cCity);
	cCity.Kill();

	cCity.Init();
	MakeCity(&cCity, TEST_CALLS_SEED + 1, 256, 256);		//It has a hospital.
	TestLeftInRoad(&cCity);
	TestPoliceCar(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}
