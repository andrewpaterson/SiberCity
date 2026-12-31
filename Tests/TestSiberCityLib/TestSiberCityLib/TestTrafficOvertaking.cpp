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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySides.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/TrafficSpeeds.h"
#include "SiberCityLib/VehicleColours.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_OVERTAKING_SIZE	256			//Game cells each way.
#define TEST_OVERTAKING_TICKS	8000
#define TEST_OVERTAKING_SETTLE	100			//The streets are filled wherever anyone's walking already.
#define TEST_OVERTAKING_PEOPLE	6000
#define TEST_OVERTAKING_WALKERS	4000		//Ticks with people on foot.
#define TEST_OVERTAKING_DRIVERS	200


//////////////////////////////////////////////////////////////////////////
//
// A main road and a motorway have two lanes each way that are beside each other, and that by the middle is 15 to 20% faster.  A street has one.
//
//////////////////////////////////////////////////////////////////////////
static void TestLanesBeside(CCityTraffic* pcTraffic)
{
	CTrafficNetwork*	pcNetwork;
	STrafficLane*		psLane;
	STrafficLane*		psOther;
	size				ui;
	int32				iPairs;
	int32				iAlone;
	int32				iWrong;
	int32				iFaster;

	pcNetwork = pcTraffic->GetNetwork();
	iPairs = 0;
	iAlone = 0;
	iWrong = 0;
	for (ui = 0; ui < pcNetwork->NumLanes(); ui++)
	{
		psLane = pcNetwork->GetLane((uint16)ui);
		if (psLane->uiBeside == CITY_NONE)
		{
			iAlone += (((psLane->uiRoad == TR_Street) && (psLane->uiKind == CG_Arterial)) || (psLane->uiRoad == TR_Motorway)) ? 1 : 0;
			continue;
		}
		psOther = pcNetwork->GetLane(psLane->uiBeside);
		iWrong += ((psOther->uiBeside == ui) && (psOther->uiSide == psLane->uiSide) && (psOther->uiTo == psLane->uiTo) && (psOther->uiLane == 1 - psLane->uiLane)) ? 0 : 1;
		if (psLane->uiLane == 0)
		{
			iPairs++;
			iFaster = pcNetwork->GetLaneSpeed(psOther) * 100 / pcNetwork->GetLaneSpeed(psLane);
			iWrong += ((iFaster >= 115) && (iFaster <= 120)) ? 0 : 1;
		}
	}
	AssertTrue(iPairs > 10);
	AssertInt(0, iAlone);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Cars change to the lane by the middle to go past slower ones, and back again.  They slide over and never jump, are all in one lane by the
// junction, and nothing ever touches anything.
//
//////////////////////////////////////////////////////////////////////////
static void TestOvertaking(uint32 uiSeed)
{
	CCity					cCity;
	CFootPaths				cPaths;
	CCityTraffic			cTraffic;
	CArrayTemplate<uint16>	auiLane;
	CArrayTemplate<int32>	aiAcross;		//Where it was, across its road.
	SCityVehicle*			psVehicle;
	STrafficLane*			psLane;
	size					ui;
	int32					iTick;
	int32					iAcross;
	int32					iOut;
	int32					iBack;
	int32					iJumps;
	int32					iBetween;
	int32					iTouching;
	int32					aiTicks[2];		//By lane: how many were on it, and how far they went.
	int64					aiFar[2];

	cCity.Init();
	MakeCity(&cCity, uiSeed, TEST_OVERTAKING_SIZE, TEST_OVERTAKING_SIZE);
	InitTestPaths(&cPaths, &cCity);
	cTraffic.Init();
	cTraffic.Make(&cCity, &cPaths, TRAFFIC_VEHICLES_MOST);
	cTraffic.FillStreets(TRAFFIC_VEHICLES_MOST);
	TestLanesBeside(&cTraffic);
	InitFilled(&auiLane, cTraffic.NumVehicles(), (uint16)CITY_NONE);
	InitFilled(&aiAcross, cTraffic.NumVehicles(), (int32)0);
	iOut = 0;
	iBack = 0;
	iJumps = 0;
	iBetween = 0;
	iTouching = 0;
	memset(aiTicks, 0, sizeof(aiTicks));
	memset(aiFar, 0, sizeof(aiFar));
	for (iTick = 0; iTick < TEST_OVERTAKING_TICKS; iTick++)
	{
		cTraffic.Tick();
		iTouching += CountTouching(&cTraffic);
		for (ui = 0; ui < cTraffic.NumVehicles(); ui++)
		{
			psVehicle = cTraffic.GetVehicle(ui);
			if (psVehicle->uiLane == CITY_NONE)
			{
				*auiLane.Get(ui) = CITY_NONE;
				continue;
			}
			psLane = cTraffic.GetNetwork()->GetLane(psVehicle->uiLane);
			iAcross = IsAlongX((ECitySide)psLane->uiSide) ? psVehicle->sPlace.y : psVehicle->sPlace.x;
			if ((psLane->uiBeside != CITY_NONE) && (*auiLane.Get(ui) == psLane->uiBeside))
			{
				iOut += (psLane->uiLane == 1) ? 1 : 0;
				iBack += (psLane->uiLane == 0) ? 1 : 0;
			}
			if (psVehicle->bChangesLane && (*auiLane.Get(ui) != CITY_NONE))
			{
				iJumps += (Absolute(iAcross - *aiAcross.Get(ui)) > psVehicle->iSpeed) ? 1 : 0;
				iBetween += psVehicle->bCrossing ? 1 : 0;
			}
			if ((psLane->uiBeside != CITY_NONE) && (psVehicle->iSpeed > TRAFFIC_STREET_SPEED))
			{
				aiTicks[psLane->uiLane]++;
				aiFar[psLane->uiLane] += psVehicle->iSpeed;
			}
			*auiLane.Get(ui) = psVehicle->uiLane;
			*aiAcross.Get(ui) = iAcross;
		}
	}
	gcLogger.Info2(IntToString(iOut), " go out to the middle and ", IntToString(iBack), " back to the kerb.  Those that drive on go ", IntToString((int32)(aiFar[0] / Greater(aiTicks[0], 1))), " a tick by the kerb and ", IntToString((int32)(aiFar[1] / Greater(aiTicks[1], 1))), " by the middle", NULL);
	AssertTrue(iOut > 50);
	AssertTrue(iBack > 50);
	AssertInt(0, iJumps);
	AssertInt(0, iBetween);
	AssertInt(0, iTouching);
	AssertTrue(aiFar[1] / Greater(aiTicks[1], 1) * 100 > aiFar[0] / Greater(aiTicks[0], 1) * 108);

	aiAcross.Kill();
	auiLane.Kill();
	cTraffic.Kill();
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One that crawls by the kerb of a long main road doesn't hold up the one behind it, which is before it in the end, and by the kerb again.
//
//////////////////////////////////////////////////////////////////////////
static void TestPastSlow(void)
{
	CCity			cCity;
	CFootPaths		cPaths;
	CCityTraffic	cTraffic;
	SCityVehicle*	psSlow;
	SCityVehicle*	psFast;
	STrafficLane*	psLane;
	uint16			uiLane;
	uint16			ui;
	int32			iTick;
	bool			bMiddle;
	bool			bKerb;

	cCity.Init();
	MakeCity(&cCity, 1, TEST_OVERTAKING_SIZE, TEST_OVERTAKING_SIZE);
	InitTestPaths(&cPaths, &cCity);
	cTraffic.Init();
	cTraffic.Make(&cCity, &cPaths, TRAFFIC_VEHICLES_MOST);
	cTraffic.FillStreets(TRAFFIC_VEHICLES_MOST);
	psSlow = NULL;
	psFast = NULL;
	for (ui = 0; ui < cTraffic.NumVehicles(); ui++)
	{
		if (!cTraffic.IsBus(cTraffic.GetVehicle(ui)) && (cTraffic.GetVehicle(ui)->uiLane != CITY_NONE))
		{
			//Nobody else is about.
			cTraffic.RemoveVehicle(cTraffic.GetVehicle(ui));
			cTraffic.GetVehicle(ui)->uiLane = CITY_NONE;
			psFast = psSlow;
			psSlow = cTraffic.GetVehicle(ui);
		}
	}
	AssertNotNull(psFast);
	uiLane = CITY_NONE;
	for (ui = 0; ui < cTraffic.GetNetwork()->NumLanes(); ui++)
	{
		psLane = cTraffic.GetNetwork()->GetLane(ui);
		uiLane = ((psLane->uiRoad == TR_Street) && (psLane->uiLane == 0) && (psLane->uiBeside != CITY_NONE) && (psLane->uiFrom != CITY_NONE) && (psLane->uiTo != CITY_NONE) && (psLane->uiFirst == CITY_NONE) && (cTraffic.GetNetwork()->GetLane(psLane->uiBeside)->uiFirst == CITY_NONE) && ((uiLane == CITY_NONE) || (psLane->iLength > cTraffic.GetNetwork()->GetLane(uiLane)->iLength))) ? ui : uiLane;
	}
	psLane = cTraffic.GetNetwork()->GetLane(uiLane);
	AssertTrue(psLane->iLength > 40 * TRAFFIC_CELL);

	psSlow->uiKind = VK_Car;
	psFast->uiKind = VK_Car;
	psSlow->iPace = 20;
	psFast->iPace = 100;
	cTraffic.AddVehicle(psSlow, uiLane, 10 * TRAFFIC_CELL);
	cTraffic.AddVehicle(psFast, uiLane, 4 * TRAFFIC_CELL);
	AssertInt(cTraffic.GetIndex(psSlow), psFast->uiAhead);
	bMiddle = false;
	bKerb = false;
	for (iTick = 0; (iTick < 600) && ((psFast->uiLane == uiLane) || (psFast->uiLane == psLane->uiBeside)) && !psFast->bCrossing && !bKerb; iTick++)
	{
		cTraffic.Tick();
		bMiddle = bMiddle || (psFast->uiLane == psLane->uiBeside);
		bKerb = bMiddle && (psFast->uiLane == uiLane) && (psFast->iAside == 0);
	}
	AssertTrue(bMiddle);
	AssertTrue(psFast->iAlong > psSlow->iAlong + 2 * TRAFFIC_CELL);
	cTraffic.Kill();
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each driver has a pace of their own from 85 to 115% of what their car goes at, the same every time.  One with its lights on goes flat out.
//
//////////////////////////////////////////////////////////////////////////
static void TestPaces(void)
{
	CCity				cCity;
	CFootPaths			cPaths;
	CCityTraffic		cTraffic;
	CTrafficTrips*		pcTrips;
	uint16				uiFrom;
	uint16				uiTo;
	uint16				uiTrip;
	uint16				ui;
	int32				aiPaces[TEST_OVERTAKING_DRIVERS];
	int32				iSlowest;
	int32				iFastest;
	int32				iKind;
	int32				i;

	cCity.Init();
	MakeCity(&cCity, 1, TEST_OVERTAKING_SIZE, TEST_OVERTAKING_SIZE);
	InitTestPaths(&cPaths, &cCity);
	cTraffic.Init();
	cTraffic.Make(&cCity, &cPaths, 1);
	pcTrips = cTraffic.GetTrips();
	uiFrom = CITY_NONE;
	uiTo = CITY_NONE;
	uiTrip = CITY_NONE;
	for (ui = 0; (ui < cCity.GetGrid()->GetParking()->NumElements()) && (uiTrip == CITY_NONE); ui++)
	{
		if (!pcTrips->GetDriveWays()->IsReached(ui) || IsPlaceInRoad(&cCity, ui))
		{
			continue;
		}
		uiFrom = (uiFrom == CITY_NONE) ? ui : uiFrom;
		uiTo = ui;
		uiTrip = (uiTo != uiFrom) ? pcTrips->SetOff(VK_Car, 0, uiFrom, uiTo) : (uint16)CITY_NONE;
	}
	AssertTrue(uiTrip != CITY_NONE);
	iKind = cTraffic.GetVehicle(uiTrip)->iPace;
	pcTrips->End(uiTrip);

	iSlowest = INT32_MAX;
	iFastest = 0;
	for (i = 0; i < 2 * TEST_OVERTAKING_DRIVERS; i++)
	{
		uiTrip = pcTrips->SetOff(VK_Car, 0, uiFrom, uiTo, (uint16)(i % TEST_OVERTAKING_DRIVERS));
		if (i < TEST_OVERTAKING_DRIVERS)
		{
			aiPaces[i] = cTraffic.GetVehicle(uiTrip)->iPace;
			iSlowest = Lesser(iSlowest, aiPaces[i]);
			iFastest = Greater(iFastest, aiPaces[i]);
		}
		else
		{
			AssertInt(aiPaces[i - TEST_OVERTAKING_DRIVERS], cTraffic.GetVehicle(uiTrip)->iPace);
		}
		pcTrips->End(uiTrip);
	}
	AssertTrue((iSlowest >= iKind * 85 / 100) && (iSlowest < iKind * 90 / 100));
	AssertTrue((iFastest <= iKind * 115 / 100) && (iFastest > iKind * 110 / 100));

	uiTrip = pcTrips->SetOff(VK_Ambulance, BEACON_RED, uiFrom, uiTo, 1);
	iFastest = cTraffic.GetVehicle(uiTrip)->iPace;
	pcTrips->End(uiTrip);
	uiTrip = pcTrips->SetOff(VK_Ambulance, BEACON_RED, uiFrom, uiTo, 2);
	AssertInt(iFastest, cTraffic.GetVehicle(uiTrip)->iPace);
	pcTrips->End(uiTrip);
	cTraffic.Kill();
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With people about, nobody who crosses is driven into by one that changes lane.
//
//////////////////////////////////////////////////////////////////////////
static void TestChangePastPeople(void)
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
	int32					iChanging;
	int32					iNear;
	int32					iOnPeople;

	cCity.Init();
	MakeCity(&cCity, 1);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 7 * 60, (size)TEST_OVERTAKING_PEOPLE, (size)TRAFFIC_VEHICLES_MOST);
	pcTraffic = pSimulation->GetTraffic();
	pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
	iChanging = 0;
	iNear = 0;
	iOnPeople = 0;
	for (iTick = 0; iTick < TEST_OVERTAKING_WALKERS; iTick++)
	{
		pSimulation->Tick();
		for (ui = 0; (iTick >= TEST_OVERTAKING_SETTLE) && (ui < pcTraffic->NumVehicles()); ui++)
		{
			psVehicle = pcTraffic->GetVehicle(ui);
			if (!pcTraffic->IsAbout(psVehicle) || !psVehicle->bChangesLane)
			{
				continue;
			}
			iChanging++;
			for (uiWalker = 0; uiWalker < pcWalkers->NumWalking(); uiWalker++)
			{
				psWalker = pcWalkers->Get(pcWalkers->GetWalking(uiWalker));
				if ((psWalker->uiLeg != WK_Street) || (abs(psWalker->sPlace.z - psVehicle->sPlace.z) >= TEST_ANOTHER_ROAD) || (GetWalkFar(psWalker->sPlace, psVehicle->sPlace) >= 4 * TRAFFIC_CELL))
				{
					continue;
				}
				iNear++;
				iOnPeople += ((psVehicle->iSpeed != 0) && IsUnderVehicle(psVehicle, psWalker->sPlace.x, psWalker->sPlace.y)) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2("Cars change lane for ", IntToString(iChanging), " ticks, near somebody on foot ", IntToString(iNear), " times and on them ", IntToString(iOnPeople), NULL);
	AssertTrue(iChanging > 100);
	AssertInt(0, iOnPeople);
	pSimulation = NULL;
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestTrafficOvertaking(void)
{
	BeginTests();
	ObjectsInit();

	TestPaces();
	TestPastSlow();
	TestOvertaking(1);
	TestOvertaking(9);
	TestChangePastPeople();

	ObjectsKill(false);
	TestStatistics();
}

