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
#include <math.h>
#include "SiberCityLib/CityAir.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_AIR_CELLS	128
#define TEST_AIR_TICKS	120


//////////////////////////////////////////////////////////////////////////
//
// How many of the street's squares two have different air in.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountDifferentAir(CCityAir* pcLeft, CCityAir* pcRight)
{
	SFloat32Vec2	sLeft;
	SFloat32Vec2	sRight;
	SInt32Vec2		sCorner;
	int32			iDifferent;
	int32			x;
	int32			y;

	sCorner = pcLeft->GetStreetAir()->GetCorner();
	iDifferent = 0;
	for (y = 0; y < STREET_AIR_SQUARES; y++)
	{
		for (x = 0; x < STREET_AIR_SQUARES; x++)
		{
			sLeft = pcLeft->GetStreetAir()->GetAir((float32)sCorner.x + (x + 0.5f) / STREET_AIR_PARTS, (float32)sCorner.y + (y + 0.5f) / STREET_AIR_PARTS);
			sRight = pcRight->GetStreetAir()->GetAir((float32)sCorner.x + (x + 0.5f) / STREET_AIR_PARTS, (float32)sCorner.y + (y + 0.5f) / STREET_AIR_PARTS);
			iDifferent += (sLeft == sRight) ? 0 : 1;
		}
	}
	return iDifferent;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell that the most vehicles are going along near.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 FindBusyPlace(CCityTraffic* pcTraffic)
{
	SCityVehicle*	psVehicle;
	SCityVehicle*	psOther;
	SInt32Vec2		sBusy;
	size			ui;
	size			uj;
	int32			iNear;
	int32			iMost;

	sBusy.Init(TEST_AIR_CELLS / 2, TEST_AIR_CELLS / 2);
	iMost = 0;
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		iNear = 0;
		for (uj = 0; pcTraffic->IsAbout(psVehicle) && (uj < pcTraffic->NumVehicles()); uj++)
		{
			psOther = pcTraffic->GetVehicle(uj);
			iNear += (pcTraffic->IsAbout(psOther) && (psOther->iSpeed > TRAFFIC_STREET_SPEED / 2) && (abs(psOther->sPlace.x - psVehicle->sPlace.x) < 10 * TRAFFIC_CELL) &&
				(abs(psOther->sPlace.y - psVehicle->sPlace.y) < 10 * TRAFFIC_CELL)) ? 1 : 0;
		}
		if (iNear > iMost)
		{
			iMost = iNear;
			sBusy.Init(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL);
		}
	}
	AssertTrue(iMost > 0);
	return sBusy;
}


//////////////////////////////////////////////////////////////////////////
//
// The thread makes no difference to what the air is at any moment, as whoever looks goes along the street.  The traffic does.
//
//////////////////////////////////////////////////////////////////////////
void TestCityAirThread(void)
{
	CCityMaker				cMaker;
	Ptr<CCitySimulation>	pSimulation;
	CCityAir				cAlone;
	CCityAir				cThreaded;
	CCityAir				cStill;		//With no traffic.
	SFloat32Vec2			sLeft;
	SFloat32Vec2			sRight;
	SInt32Vec2				sMiddle;
	SInt32Vec3				sPlace;
	int64					iTime;
	int32					iStirred;
	int32					i;

	cMaker.Init();
	cMaker.Make(4, TEST_AIR_CELLS, TEST_AIR_CELLS, 40);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 8 * 60, 600);
	for (i = 0; i < TEST_AIR_TICKS; i++)
	{
		pSimulation->Tick();		//Until the traffic's going.
	}
	cAlone.Init(&cMaker.mcGrid, false);
	cThreaded.Init(&cMaker.mcGrid);
	cStill.Init(&cMaker.mcGrid);
	sMiddle = FindBusyPlace(pSimulation->GetTraffic());
	iStirred = 0;
	for (i = 0; i < TEST_AIR_TICKS; i++)
	{
		pSimulation->Tick();
		sMiddle.x += (i % 10 == 9) ? 1 : 0;
		iTime = i * STREET_AIR_STEP + ((i > TEST_AIR_TICKS / 2) ? 7000 : 0);		//It isn't asked for a while in the middle.
		cAlone.MoveTo(iTime, sMiddle, pSimulation->GetTraffic());
		cThreaded.MoveTo(iTime, sMiddle, pSimulation->GetTraffic());
		cThreaded.MoveTo(iTime + 10, sMiddle, pSimulation->GetTraffic());
		cStill.MoveTo(iTime, sMiddle, NULL);
		if (i > 0)
		{
			AssertInt(0, CountDifferentAir(&cAlone, &cThreaded));
			iStirred += CountDifferentAir(&cAlone, &cStill);
		}
		sPlace.Init(sMiddle.x * PATTERN_SIZE, sMiddle.y * PATTERN_SIZE, cMaker.mcGrid.GetGroundHeight(sMiddle.x, sMiddle.y) + 40);
		sLeft = cAlone.GetAir(sPlace, iTime);
		sRight = cThreaded.GetWind(sPlace, iTime);
		AssertTrue(sLeft == sRight);		//As high up as that nothing's stirred.
	}
	AssertTrue(iStirred > 10000);
	cStill.Kill();
	cThreaded.Kill();
	cAlone.Kill();
	pSimulation = NULL;
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityAir(void)
{
	BeginTests();

	ObjectsInit();
	TestCityAirThread();
	ObjectsKill(false);

	TestStatistics();
}

