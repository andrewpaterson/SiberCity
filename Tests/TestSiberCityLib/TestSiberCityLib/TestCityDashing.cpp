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
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "TestLib/Assert.h"


#define DASHING_PEOPLE			6000
#define DASHING_TICKS			2400
#define DASHING_LONGEST			100		//Ticks that someone who's running stands at a kerb: as long as something slow, which may speed up, takes to come by.
#define DASHING_ANOTHER_ROAD	(12 * WALK_UNITS)	//As far over a road is another, on a bridge.


bool	IsUnderVehicle(SCityVehicle* psVehicle, int32 x, int32 y, int32 iWider);
bool	DoVehiclesTouch(SCityVehicle* psFirst, SCityVehicle* psSecond);


//////////////////////////////////////////////////////////////////////////
//
// One in six runs, on their way to work, and minds no light: none of them is
// ever under a vehicle, they hardly stop at a kerb, and no vehicle runs into
// another for having stopped for them.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityDashingWork(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*			pcTraffic;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	SCityVehicle*			psVehicle;
	SCityVehicle*			psOther;
	CArrayTemplate<int32>	aiAtKerb;
	int32*					piAtKerb;
	size					ui;
	size					uj;
	uint16					uiWho;
	int32					iTick;
	int32					iOnPeople;
	int32					iTouching;
	int32					iInRoad;
	int32					iKerbs;
	int32					iWaited;
	int32					iLongest;
	int32					iStoodInRoad;
	int32					iStill;
	bool					bOnRoad;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 8 * 60, DASHING_PEOPLE);
	pcTraffic = pSimulation->GetTraffic();
	pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
	iStill = 0;
	aiAtKerb.Init();
	for (ui = 0; ui < pSimulation->GetBehaviour()->NumWhos(); ui++)
	{
		aiAtKerb.Add(&iStill);
	}
	iOnPeople = 0;
	iTouching = 0;
	iInRoad = 0;
	iKerbs = 0;
	iWaited = 0;
	iLongest = 0;
	iStoodInRoad = 0;
	for (iTick = 0; iTick < DASHING_TICKS; iTick++)
	{
		for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
		{
			uiWho = pcWalkers->GetWalking(ui);
			pcWalkers->SetRunning(uiWho, uiWho % 6 == 0);
		}
		pSimulation->Tick();
		for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
		{
			uiWho = pcWalkers->GetWalking(ui);
			psWalker = pcWalkers->Get(uiWho);
			if ((uiWho % 6 != 0) || (psWalker->uiLeg != WK_Street))
			{
				continue;
			}
			piAtKerb = aiAtKerb.Get(uiWho);
			bOnRoad = pcTraffic->IsOnCrossing(SInt32Vec2(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL));
			if (bOnRoad)
			{
				iInRoad++;
				iStoodInRoad += (psWalker->uiStood > 0) ? 1 : 0;
				*piAtKerb = 0;
				for (uj = 0; uj < pcTraffic->NumVehicles(); uj++)
				{
					psVehicle = pcTraffic->GetVehicle(uj);
					iOnPeople += ((psVehicle->uiLane != CITY_NONE) && (Absolute(psVehicle->sPlace.z - psWalker->sPlace.z) < DASHING_ANOTHER_ROAD) && IsUnderVehicle(psVehicle, psWalker->sPlace.x, psWalker->sPlace.y, 0)) ? 1 : 0;
				}
			}
			else if (((size)psWalker->uiStep + 1 < psWalker->asWay.NumElements()) && pcTraffic->IsOnCrossing(*psWalker->asWay.Get((size)psWalker->uiStep + 1)) &&
				(pcWalkers->GetLine(psWalker).x == psWalker->sNext.x) && (pcWalkers->GetLine(psWalker).y == psWalker->sNext.y))
			{
				iKerbs += (*piAtKerb == 0) ? 1 : 0;
				(*piAtKerb)++;
				iWaited++;
				iLongest = Greater(iLongest, *piAtKerb);
			}
			else
			{
				*piAtKerb = 0;
			}
		}
		for (ui = 0; ((iTick & 7) == 0) && (ui < pcTraffic->NumVehicles()); ui++)
		{
			psVehicle = pcTraffic->GetVehicle(ui);
			for (uj = ui + 1; (psVehicle->uiLane != CITY_NONE) && (uj < pcTraffic->NumVehicles()); uj++)
			{
				psOther = pcTraffic->GetVehicle(uj);
				if ((psOther->uiLane != CITY_NONE) && (Absolute(psOther->sPlace.z - psVehicle->sPlace.z) < DASHING_ANOTHER_ROAD) && (Absolute(psOther->sPlace.x - psVehicle->sPlace.x) < 3 * TRAFFIC_CELL) && (Absolute(psOther->sPlace.y - psVehicle->sPlace.y) < 3 * TRAFFIC_CELL))
				{
					iTouching += (DoVehiclesTouch(psVehicle, psOther) || DoVehiclesTouch(psOther, psVehicle)) ? 1 : 0;
				}
			}
		}
	}
	gcLogger.Info2("Those who ran were in the road for ", IntToString(iInRoad), " ticks, and stopped at a kerb ", IntToString(iKerbs), " times for ", IntToString(iWaited), ", at most ", IntToString(iLongest), NULL);
	AssertInt(0, iOnPeople);
	AssertInt(0, iTouching);
	AssertTrue(iInRoad > 5000);
	AssertTrue(iLongest <= DASHING_LONGEST);
	AssertTrue(iWaited * 12 < iInRoad);
	AssertTrue(iStoodInRoad * 50 < iInRoad);
	aiAtKerb.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityDashing(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(1, 256, 256);
	TestCityDashingWork(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}
