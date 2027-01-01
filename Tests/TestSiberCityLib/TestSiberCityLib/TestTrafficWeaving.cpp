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
#include "BaseLib/HashOf.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySides.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/VehicleColours.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_WEAVING_SIZE		256			//Game cells each way.
#define TEST_WEAVING_TICKS		6000
#define TEST_WEAVING_FEW		20			//Scooters on their way at once, as in a town,
#define TEST_WEAVING_MANY		120			//and so many that they meet on the middle of the road.
#define TEST_WEAVING_URGENT		3
#define TEST_WEAVING_LONGEST	3000		//Ticks that anything may stand with few of them about: three or four rounds of the lights.
#define TEST_WEAVING_NEAR		(6 * TRAFFIC_CELL)	//One gives way to the other before they're by each other, mostly.
#define TEST_WEAVING_PEOPLE		6000
#define TEST_WEAVING_WALKERS	8000		//Ticks with people on foot: few of them have scooters, and in half as many none may go past anything.
#define TEST_WEAVING_SETTLE		100			//The streets are filled wherever anyone's walking already.


//How some traffic with scooters in it got on.
struct SWeavingRun
{
	int32	iTouching;
	int32	iThere;			//Scooters that got to where they were going.
	int32	iUrgentThere;
	int32	iPast;			//Ticks that one was beside a line.
	int32	iMeetings;		//The same, that two were near each other on the middle of the road.
	int32	iLongest;		//That anything but a bus stood, in ticks.
	uint32	uiHash;			//Of where everything was all along.
};


//////////////////////////////////////////////////////////////////////////
//
// Those of a kind that are on their way.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountBegun(CCityTraffic* pcTraffic, CArrayTemplate<int32>* paiTo, uint8 uiKind)
{
	size	ui;
	int32	iBegun;

	iBegun = 0;
	for (ui = 0; ui < paiTo->NumElements(); ui++)
	{
		iBegun += ((*paiTo->Get(ui) >= 0) && (pcTraffic->GetVehicle(ui)->uiKind == uiKind)) ? 1 : 0;
	}
	return iBegun;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a scooter's still over on the middle of the road, whether it goes past others there or is on its way back.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnMiddle(SCityVehicle* psVehicle) { return (psVehicle->uiWeaves != PW_None) && (psVehicle->uiLane != CITY_NONE) && !psVehicle->bCrossing && (psVehicle->iAside < -TRAFFIC_CELL / 2); }


//////////////////////////////////////////////////////////////////////////
//
// Scooters that go opposite ways on the middle of the same road, and are near each other.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountMeetings(CCityTraffic* pcTraffic)
{
	SCityVehicle*	psVehicle;
	SCityVehicle*	psOther;
	size			ui;
	size			uiOther;
	int32			iMeetings;

	iMeetings = 0;
	for (ui = pcTraffic->NumVehicles() - pcTraffic->GetTrips()->Num(); ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		for (uiOther = ui + 1; IsOnMiddle(psVehicle) && (uiOther < pcTraffic->NumVehicles()); uiOther++)
		{
			psOther = pcTraffic->GetVehicle(uiOther);
			iMeetings += (IsOnMiddle(psOther) && (pcTraffic->GetNetwork()->GetLane(psOther->uiLane)->uiSide == (uint8)GetOppositeSide(pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->uiSide)) && (GetWalkFar(psOther->sPlace, psVehicle->sPlace) < TEST_WEAVING_NEAR)) ? 1 : 0;
		}
	}
	return iMeetings;
}


//////////////////////////////////////////////////////////////////////////
//
// Full streets, with so many scooters and ambulances that go from one place to another.
//
//////////////////////////////////////////////////////////////////////////
static void RunStreets(uint32 uiSeed, int32 iScooters, int32 iUrgent, SWeavingRun* psRun)
{
	CCity					cCity;
	CFootPaths				cPaths;
	CCityTraffic			cTraffic;
	CArrayTemplate<int32>	aiFrom;			//By vehicle: the places, or -1.
	CArrayTemplate<int32>	aiTo;
	CArrayTemplate<int32>	aiStill;
	CArrayTemplate<uint8>	auiTaken;		//By place.
	CDriveWays*				pcWays;
	SCityVehicle*			psVehicle;
	uint32					uiRandom;
	uint16					uiFrom;
	uint16					uiTo;
	uint16					uiTrip;
	size					uiPlaces;
	size					ui;
	int32					iTick;
	int32					iTries;
	bool					bUrgent;

	memset(psRun, 0, sizeof(SWeavingRun));
	cCity.Init();
	MakeCity(&cCity, uiSeed, TEST_WEAVING_SIZE, TEST_WEAVING_SIZE);
	InitTestPaths(&cPaths, &cCity);
	cTraffic.Init();
	cTraffic.Make(&cCity, &cPaths, TRAFFIC_VEHICLES_MOST);
	cTraffic.FillStreets(TRAFFIC_VEHICLES_MOST);
	pcWays = cTraffic.GetTrips()->GetDriveWays();
	uiPlaces = cCity.GetGrid()->GetParking()->NumElements();
	InitFilled(&aiFrom, cTraffic.NumVehicles(), (int32)-1);
	InitFilled(&aiTo, cTraffic.NumVehicles(), (int32)-1);
	InitFilled(&aiStill, cTraffic.NumVehicles(), (int32)0);
	InitFilled(&auiTaken, uiPlaces, (uint8)0);

	uiRandom = 1234 + uiSeed;
	for (iTick = 0; iTick < TEST_WEAVING_TICKS; iTick++)
	{
		for (iTries = 0; iTries < 4; iTries++)
		{
			bUrgent = CountBegun(&cTraffic, &aiTo, VK_Ambulance) < iUrgent;
			if (!bUrgent && (CountBegun(&cTraffic, &aiTo, VK_Scooter) >= iScooters))
			{
				break;
			}
			uiRandom = uiRandom * 1103515245 + 12345;
			uiFrom = (uint16)((uiRandom >> 8) % uiPlaces);
			uiRandom = uiRandom * 1103515245 + 12345;
			uiTo = (uint16)((uiRandom >> 8) % uiPlaces);
			if ((uiFrom == uiTo) || (*auiTaken.Get(uiFrom) != 0) || (*auiTaken.Get(uiTo) != 0) || IsPlaceInRoad(&cCity, uiFrom) || (IsPlaceInRoad(&cCity, uiTo) && !bUrgent) ||
				!pcWays->IsReached(uiFrom) || !pcWays->IsReached(uiTo) || (pcWays->GetEnd(uiFrom)->uiLane == pcWays->GetEnd(uiTo)->uiLane))
			{
				continue;
			}
			uiTrip = cTraffic.GetTrips()->SetOff(bUrgent ? (uint8)VK_Ambulance : (uint8)VK_Scooter, bUrgent ? (uint8)BEACON_RED : (uint8)0, uiFrom, uiTo);
			if (uiTrip != CITY_NONE)
			{
				*auiTaken.Get(uiFrom) = 1;
				*auiTaken.Get(uiTo) = 1;
				*aiFrom.Get(uiTrip) = uiFrom;
				*aiTo.Get(uiTrip) = uiTo;
			}
		}

		cTraffic.Tick();
		for (ui = 0; ui < cTraffic.NumVehicles(); ui++)
		{
			psVehicle = cTraffic.GetVehicle(ui);
			if ((*aiTo.Get(ui) >= 0) && cTraffic.GetTrips()->IsThere((uint16)ui))
			{
				psRun->iThere += (psVehicle->uiKind == VK_Scooter) ? 1 : 0;
				psRun->iUrgentThere += (psVehicle->uiKind == VK_Ambulance) ? 1 : 0;
				if (cTraffic.GetTrips()->IsStandingIn((uint16)*aiTo.Get(ui)))
				{
					cTraffic.GetTrips()->TakeAway((uint16)*aiTo.Get(ui));
				}
				else
				{
					cTraffic.GetTrips()->End((uint16)ui);
				}
				*auiTaken.Get(*aiFrom.Get(ui)) = 0;
				*auiTaken.Get(*aiTo.Get(ui)) = 0;
				*aiTo.Get(ui) = -1;
			}
			psRun->iPast += (psVehicle->uiWeaves == PW_Past) ? 1 : 0;
			*aiStill.Get(ui) = ((psVehicle->uiLane != CITY_NONE) && !psVehicle->bOffRoad && (psVehicle->iSpeed == 0) && (psVehicle->uiKind != VK_Bus)) ? *aiStill.Get(ui) + 1 : 0;
			psRun->iLongest = Greater(psRun->iLongest, *aiStill.Get(ui));
			psRun->uiHash = HashMix32(psRun->uiHash ^ (uint32)(psVehicle->sPlace.x * 31 + psVehicle->sPlace.y));
		}
		psRun->iTouching += CountTouching(&cTraffic);
		psRun->iMeetings += CountMeetings(&cTraffic);
	}
	gcLogger.Info2("With ", IntToString(iScooters), " scooters and ", IntToString(iUrgent), " ambulances ", IntToString(psRun->iThere), " and ", IntToString(psRun->iUrgentThere), " are there, ",
		IntToString(psRun->iPast), " ticks past others, ", IntToString(psRun->iMeetings), " near each other, and the longest that one stands is ", IntToString(psRun->iLongest), NULL);

	auiTaken.Kill();
	aiStill.Kill();
	aiTo.Kill();
	aiFrom.Kill();
	cTraffic.Kill();
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Scooters go past what's slow or stands, nothing ever touches anything, nobody's stuck, and it's the same each time.
//
//////////////////////////////////////////////////////////////////////////
static void TestFewWeave(void)
{
	SWeavingRun	sRun;
	SWeavingRun	sAgain;

	RunStreets(1, TEST_WEAVING_FEW, 0, &sRun);
	RunStreets(1, TEST_WEAVING_FEW, 0, &sAgain);
	AssertInt(0, sRun.iTouching);
	AssertTrue(sRun.iPast > 100);
	AssertTrue(sRun.iThere > TEST_WEAVING_FEW);
	AssertTrue(sRun.iLongest < TEST_WEAVING_LONGEST);
	AssertTrue(memcmp(&sRun, &sAgain, sizeof(SWeavingRun)) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// With far more than a city has some come towards each other on the middle of the road, and get by each other and the ambulances that
// go round others there.  Returns how many times two meet, which in any one city may be never.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestManyWeave(uint32 uiSeed, int32 iUrgent)
{
	SWeavingRun	sRun;

	RunStreets(uiSeed, TEST_WEAVING_MANY, iUrgent, &sRun);
	AssertInt(0, sRun.iTouching);
	AssertTrue(sRun.iPast > 1000);
	AssertTrue(sRun.iThere > TEST_WEAVING_MANY / 2);
	AssertTrue(sRun.iUrgentThere >= iUrgent);
	return sRun.iMeetings;
}


//////////////////////////////////////////////////////////////////////////
//
// Cities where two once did touch, whether any scooters meet there or not.  So many scooters go before a car that waits at a light that
// everything behind it may stand for minutes, an ambulance as well.
//
//////////////////////////////////////////////////////////////////////////
static void TestNoneTouches(uint32 uiSeed, int32 iUrgent)
{
	SWeavingRun	sRun;

	RunStreets(uiSeed, TEST_WEAVING_MANY, iUrgent, &sRun);
	AssertInt(0, sRun.iTouching);
	AssertTrue(sRun.iPast > 1000);
	AssertTrue(sRun.iThere > TEST_WEAVING_MANY / 2);
	AssertTrue(sRun.iUrgentThere > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A city whose people go about by themselves: a scooter that goes past others never drives into anybody who's crossing.
//
//////////////////////////////////////////////////////////////////////////
static void TestWeavePastPeople(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*			pcTraffic;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	SCityVehicle*			psVehicle;
	size					ui;
	size					uiWalker;
	int32					iTick;
	int32					iPast;
	int32					iNear;
	int32					iOnPeople;

	cCity.Init();
	MakeCity(&cCity, 1);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 7 * 60, (size)TEST_WEAVING_PEOPLE, (size)TRAFFIC_VEHICLES_MOST);
	pcTraffic = pSimulation->GetTraffic();
	pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
	iPast = 0;
	iNear = 0;
	iOnPeople = 0;
	for (iTick = 0; iTick < TEST_WEAVING_WALKERS; iTick++)
	{
		pSimulation->Tick();
		for (ui = pcTraffic->NumVehicles() - pcTraffic->GetTrips()->Num(); (iTick >= TEST_WEAVING_SETTLE) && (ui < pcTraffic->NumVehicles()); ui++)
		{
			psVehicle = pcTraffic->GetVehicle(ui);
			if (!pcTraffic->IsAbout(psVehicle) || (psVehicle->uiWeaves == PW_None))
			{
				continue;
			}
			iPast++;
			for (uiWalker = 0; uiWalker < pcWalkers->NumWalking(); uiWalker++)
			{
				psWalker = pcWalkers->Get(pcWalkers->GetWalking(uiWalker));
				if ((psWalker->uiLeg != WK_Street) || (abs(psWalker->sPlace.z - psVehicle->sPlace.z) >= TEST_ANOTHER_ROAD) || (GetWalkFar(psWalker->sPlace, psVehicle->sPlace) >= 2 * TRAFFIC_CELL))
				{
					continue;
				}
				iNear++;
				iOnPeople += ((psVehicle->iSpeed != 0) && IsUnderVehicle(psVehicle, psWalker->sPlace.x, psWalker->sPlace.y)) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2("Scooters go past others for ", IntToString(iPast), " ticks, near somebody on foot ", IntToString(iNear), " times and on them ", IntToString(iOnPeople), NULL);
	AssertInt(0, iOnPeople);
	AssertTrue(iPast > 0);
	pSimulation = NULL;
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestTrafficWeaving(void)
{
	int32	iMeetings;

	BeginTests();
	ObjectsInit();

	TestFewWeave();
	iMeetings = TestManyWeave(15, 0);
	iMeetings += TestManyWeave(20, TEST_WEAVING_URGENT);
	AssertTrue(iMeetings > 0);
	TestNoneTouches(6, TEST_WEAVING_URGENT);		//A bus turns past an ambulance that stops right after the junction.
	TestNoneTouches(36, TEST_WEAVING_URGENT);		//A scooter turns off the road by a van that changes lane.
	TestWeavePastPeople();

	ObjectsKill(false);
	TestStatistics();
}

