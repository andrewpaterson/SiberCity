/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/LiftCars.h"
#include "SiberCityLib/PeopleShown.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_LIFT_CORE		7
#define TEST_LIFT_STOREYS	12
#define TEST_LIFT_RIDERS	60
#define TEST_LIFT_PEOPLE	6000
#define TEST_LIFT_TICKS		3600
#define TEST_LIFT_WAIT		3000		//Ticks that nobody waits longer than.  In twelve cities the longest was from 237 to 2713, at the top of a tall tower in the morning.


//Somebody who'd go from one storey to another.
struct STestRider
{
	int32	iFrom;
	int32	iTo;
	uint16	uiCar;
	uint8	uiPlace;	//LIFT_PLACE_NONE while they wait.
	bool	bThere;
	int32	iWaited;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCore(SRoomCore* psCore, int32 iStoreys)
{
	psCore->sStair.Init(4, 4);
	psCore->eStairSide = CS_West;
	psCore->bLift = true;
	psCore->sLift.Init(4, 5);
	psCore->eLiftSide = CS_South;
	psCore->iStoreys = iStoreys;
	psCore->bGlass = false;
	psCore->bGoods = false;
	psCore->bShared = false;
	psCore->uiLift = 0;
	psCore->uiLifts = 1;
	psCore->uiNext = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of everybody's.  They get in and out at once.
//
//////////////////////////////////////////////////////////////////////////
static int32 PassRiders(CLiftCars* pcLifts, SRoomCore* psCore, STestRider* asRiders, int32 iRiders, int32 iTick)
{
	STestRider*	psRider;
	int32		iThere;
	int32		i;

	iThere = 0;
	for (i = 0; i < iRiders; i++)
	{
		psRider = &asRiders[i];
		iThere += psRider->bThere ? 1 : 0;
		if (psRider->bThere)
		{
			continue;
		}
		if (psRider->uiPlace != LIFT_PLACE_NONE)
		{
			psRider->bThere = pcLifts->CanGetOut(psRider->uiCar, psRider->iTo);
			if (!psRider->bThere)
			{
				pcLifts->Hold(psRider->uiCar, psRider->uiPlace, psRider->iTo, LR_In);
			}
			continue;
		}
		psRider->iWaited++;
		psRider->uiCar = pcLifts->FindOpen(TEST_LIFT_CORE, psRider->iFrom, psRider->iTo, 1);
		if (psRider->uiCar == LIFT_CAR_NONE)
		{
			pcLifts->Call(TEST_LIFT_CORE, psCore, psRider->iFrom, psRider->iTo, iTick);
			continue;
		}
		psRider->uiPlace = pcLifts->TakePlace(psRider->uiCar, psRider->iTo);
	}
	pcLifts->Tick(iTick);
	return iThere;
}


//////////////////////////////////////////////////////////////////////////
//
// One person calls it, gets in and is taken there, with the doors open only where it stands.  Once nobody wants it any more, it has no cars.
//
//////////////////////////////////////////////////////////////////////////
static void TestOneRide(void)
{
	CLiftCars	cLifts;
	SRoomCore	sCore;
	STestRider	sRider;
	SLiftCar*	psCar;
	int32		iTick;
	int32		iWrong;

	MakeCore(&sCore, 4);
	AssertInt(1, GetNumLiftCars(&sCore));
	cLifts.Init();
	sRider = {2, 0, LIFT_CAR_NONE, LIFT_PLACE_NONE, false, 0};
	iWrong = 0;
	for (iTick = 1; !sRider.bThere && (iTick < 400); iTick++)
	{
		PassRiders(&cLifts, &sCore, &sRider, 1, iTick);
		psCar = cLifts.GetCar(0);
		iWrong += ((psCar->uiState != LC_Shut) && ((psCar->iGone != 0) || ((psCar->iStorey != 2) && (psCar->iStorey != 0)))) ? 1 : 0;
	}
	AssertTrue(sRider.bThere);
	AssertInt(0, iWrong);
	AssertTrue(sRider.iWaited >= 2 * LIFT_STOREY_TICKS);
	AssertTrue(iTick > 4 * LIFT_STOREY_TICKS + LIFT_OPEN_TICKS + LIFT_SHUT_TICKS);
	AssertTrue(iTick < 100);
	AssertSize(1, cLifts.NumCars());
	for (; (cLifts.GetCar(0)->uiCore != CITY_NONE) && (iTick < 2 * LIFT_IDLE_MOST); iTick++)
	{
		cLifts.Tick(iTick);
	}
	AssertTrue((iTick > LIFT_IDLE_MOST) && (iTick < 2 * LIFT_IDLE_MOST));
	cLifts.Call(TEST_LIFT_CORE + 1, &sCore, 1, 2, iTick);
	AssertSize(1, cLifts.NumCars());		//It's another lift's now.
	AssertInt(TEST_LIFT_CORE + 1, cLifts.GetCar(0)->uiCore);
	cLifts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Once it's been left somewhere for a while it goes back to where it waits, without opening its doors, and is only forgotten there.
//
//////////////////////////////////////////////////////////////////////////
static void TestGoesHome(void)
{
	CLiftCars	cLifts;
	SRoomCore	sCore;
	STestRider	sRider;
	SLiftCar*	psCar;
	int32		iTick;
	int32		iLeft;		//The tick that whoever rode in it was there.
	int32		iHome;		//And that it was back.
	int32		iWrong;

	MakeCore(&sCore, 4);
	AssertInt(0, GetLiftHome(&sCore, 0));
	cLifts.Init();
	sRider = {0, 3, LIFT_CAR_NONE, LIFT_PLACE_NONE, false, 0};
	for (iTick = 1; !sRider.bThere && (iTick < 400); iTick++)
	{
		PassRiders(&cLifts, &sCore, &sRider, 1, iTick);
	}
	AssertTrue(sRider.bThere);
	iLeft = iTick;
	iHome = 0;
	iWrong = 0;
	for (psCar = cLifts.GetCar(0); (psCar->uiCore != CITY_NONE) && (iTick < iLeft + 2 * LIFT_IDLE_MOST); iTick++)
	{
		iWrong += ((psCar->iStorey != 3) && (psCar->uiState != LC_Shut)) ? 1 : 0;
		iWrong += ((iTick < iLeft + LIFT_HOME_AFTER - 1) && (psCar->iStorey != 3)) ? 1 : 0;
		iHome = ((iHome == 0) && (psCar->iStorey == 0)) ? iTick : iHome;
		cLifts.Tick(iTick);
	}
	AssertInt(CITY_NONE, psCar->uiCore);
	AssertInt(0, iWrong);
	AssertInt(0, psCar->iStorey);
	AssertTrue((iHome > iLeft + LIFT_HOME_AFTER) && (iHome < iLeft + LIFT_HOME_AFTER + 5 * LIFT_STOREY_TICKS));
	cLifts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A glass one has a single car however high it is, which takes longer by each storey, goes up evenly and is still there when nobody has wanted it for long.
//
//////////////////////////////////////////////////////////////////////////
static void TestGlassRide(void)
{
	CLiftCars	cLifts;
	SRoomCore	sCore;
	STestRider	sRider;
	SLiftCar*	psCar;
	int32		iTick;
	int32		iLast;
	int32		iMost;
	int32		iRode;

	MakeCore(&sCore, 20);
	sCore.bGlass = true;
	AssertInt(1, GetNumLiftCars(&sCore));
	cLifts.Init();
	sRider = {0, 10, LIFT_CAR_NONE, LIFT_PLACE_NONE, false, 0};
	iLast = 0;
	iMost = 0;
	iRode = 0;
	for (iTick = 1; !sRider.bThere && (iTick < 1000); iTick++)
	{
		PassRiders(&cLifts, &sCore, &sRider, 1, iTick);
		psCar = cLifts.FindCar(TEST_LIFT_CORE);
		iMost = Greater(iMost, abs(psCar->GetHeight() - iLast));
		iRode += (psCar->GetHeight() != iLast) ? 1 : 0;
		iLast = psCar->GetHeight();
	}
	AssertTrue(sRider.bThere);
	AssertInt(10 * LIFT_STOREY_HIGH, iLast);
	AssertInt(10 * LIFT_GLASS_TICKS, iRode);
	AssertTrue(iMost <= LIFT_STOREY_HIGH / LIFT_GLASS_TICKS + 1);
	for (; iTick < 3 * LIFT_IDLE_MOST; iTick++)
	{
		cLifts.Tick(iTick);
	}
	AssertInt(10, cLifts.FindCar(TEST_LIFT_CORE)->iStorey);
	AssertNull(cLifts.FindCar(TEST_LIFT_CORE + 1));
	cLifts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Many go up and down a high one at once.  They all get there, no two have the same place, no more are in a car than there's room for, and there's
// never more than one car at a storey's doors.
//
//////////////////////////////////////////////////////////////////////////
static void TestManyRides(void)
{
	CLiftCars	cLifts;
	SRoomCore	sCore;
	STestRider	asRiders[TEST_LIFT_RIDERS];
	uint16		auiTaken[TEST_LIFT_STOREYS];
	int32		iTick;
	int32		iThere;
	int32		iShared;
	int32		iBoth;
	int32		iFull;
	int32		i;
	size		ui;

	MakeCore(&sCore, TEST_LIFT_STOREYS);
	AssertTrue(GetNumLiftCars(&sCore) > 1);
	cLifts.Init();
	for (i = 0; i < TEST_LIFT_RIDERS; i++)
	{
		asRiders[i] = {(i % 3 == 0) ? 0 : (i * 5) % TEST_LIFT_STOREYS, (i * 7 + 1) % TEST_LIFT_STOREYS, LIFT_CAR_NONE, LIFT_PLACE_NONE, false, 0};
		asRiders[i].iTo = (asRiders[i].iTo == asRiders[i].iFrom) ? (asRiders[i].iFrom + 3) % TEST_LIFT_STOREYS : asRiders[i].iTo;
	}
	iThere = 0;
	iShared = 0;
	iBoth = 0;
	iFull = 0;
	for (iTick = 1; (iThere < TEST_LIFT_RIDERS) && (iTick < 4000); iTick++)
	{
		iThere = PassRiders(&cLifts, &sCore, asRiders, TEST_LIFT_RIDERS, iTick);
		memset(auiTaken, 0, sizeof(auiTaken));
		for (i = 0; i < TEST_LIFT_RIDERS; i++)
		{
			if ((asRiders[i].uiPlace != LIFT_PLACE_NONE) && !asRiders[i].bThere)
			{
				iShared += ((auiTaken[asRiders[i].uiCar] & (1 << asRiders[i].uiPlace)) != 0) ? 1 : 0;
				auiTaken[asRiders[i].uiCar] |= (uint16)(1 << asRiders[i].uiPlace);
			}
		}
		memset(auiTaken, 0, sizeof(auiTaken));
		for (ui = 0; ui < cLifts.NumCars(); ui++)
		{
			iFull += (cLifts.GetCar(ui)->uiPlaces == (1 << LIFT_CAR_HOLDS) - 1) ? 1 : 0;
			if (cLifts.GetCar(ui)->uiState != LC_Shut)
			{
				iBoth += auiTaken[cLifts.GetCar(ui)->iStorey];
				auiTaken[cLifts.GetCar(ui)->iStorey] = 1;
			}
		}
	}
	AssertInt(TEST_LIFT_RIDERS, iThere);
	AssertTrue(iFull > 0);
	AssertInt(0, iShared);
	AssertInt(0, iBoth);
	cLifts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a city that's being watched whoever's seen in a car is in one that stands at that storey with its doors open, or a glass one, and is in the lift's own game
// cell.  Everybody who gets in gets out where they were going, and nobody waits for ever.  A lift that isn't watched has no cars.
//
//////////////////////////////////////////////////////////////////////////
static void TestLiftsWatched(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	CArrayTemplate<int16>	aiTo;			//The storey that each of those in one goes to, or -1.
	CArrayTemplate<int32>	aiWaited;
	SCityWalker*			psWalker;
	SPersonShown			sShown;
	SLiftWalk				sWalk;
	SLiftCar*				psCar;
	SInt32Vec2				sLift;
	uint16					uiWho;
	int32					iTick;
	int32					iSeen;
	int32					iStood;
	int32					iWrong;
	int32					iRode;
	int32					iElsewhere;
	int32					iWaited;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, (size)TEST_LIFT_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	InitFilled(&aiTo, pcPeople->NumWhos(), (int16)-1);
	InitFilled(&aiWaited, pcPeople->NumWhos(), (int32)0);
	iSeen = 0;
	iStood = 0;
	iWrong = 0;
	iRode = 0;
	iElsewhere = 0;
	iWaited = 0;
	pcPeople->SetShown(SInt32Vec2(0, 0), -1);
	for (iTick = 0; iTick < TEST_LIFT_TICKS / 6; iTick++)
	{
		pSimulation->Tick();
	}
	AssertSize(0, pcWalkers->GetLifts()->GetCars()->NumCars());
	pcPeople->SetShown(SInt32Vec2(pcCity->GetGrid()->GetWidth() / 2, pcCity->GetGrid()->GetDepth() / 2), pcCity->GetGrid()->GetWidth());
	for (iTick = 0; iTick < TEST_LIFT_TICKS; iTick++)
	{
		pSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psWalker = pcWalkers->Get(uiWho);
			if (!pcWalkers->GetLifts()->IsInCar(uiWho))
			{
				if ((*aiTo.Get(uiWho) >= 0) && (psWalker->uiLeg == WK_Indoors) && pcWalkers->IsSeen(uiWho))
				{
					iRode++;
					iElsewhere += (psWalker->iStorey != *aiTo.Get(uiWho)) ? 1 : 0;
				}
				*aiTo.Get(uiWho) = -1;
				*aiWaited.Get(uiWho) = (pcWalkers->IsWalking(uiWho) && pcWalkers->GetLifts()->IsBy(uiWho)) ? *aiWaited.Get(uiWho) + 1 : 0;
				iWaited = Greater(iWaited, *aiWaited.Get(uiWho));
				continue;
			}
			*aiWaited.Get(uiWho) = 0;
			*aiTo.Get(uiWho) = psWalker->asIndoors.Get(psWalker->uiStep)->iStorey;
			psCar = pcWalkers->GetLifts()->GetCars()->GetCar(psWalker->sLift.uiCar);
			iWrong += ((psCar->uiPlaces & (1 << psWalker->sLift.uiPlace)) != 0) ? 0 : 1;
			iWrong += (psCar->uiCore == psWalker->asIndoors.Get(psWalker->uiStep)->uiCore) ? 0 : 1;
			if (pcWalkers->GetLifts()->FindIn(uiWho, 0, &sWalk))
			{
				iSeen++;
				iWrong += ((sWalk.uiCar == psWalker->sLift.uiCar) && (psCar->iStorey == sWalk.iStorey) && pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) && (sShown.iStorey == sWalk.iStorey) && (sShown.uiLiftCar == sWalk.uiCar)) ? 0 : 1;
				sLift = pSimulation->GetWays()->GetCore(sWalk.uiCore)->sLift;
				iStood += sWalk.bStands ? 1 : 0;
				iWrong += (sWalk.bStands && ((sWalk.sPlace.x / TRAFFIC_CELL != sLift.x) || (sWalk.sPlace.y / TRAFFIC_CELL != sLift.y))) ? 1 : 0;
			}
			else
			{
				iWrong++;
			}
		}
	}
	gcLogger.Info2(IntToString(iRode), " rode in a lift, were seen in it for ", IntToString(iSeen), " ticks and stood there for ", IntToString(iStood), " of them; the longest wait was ", IntToString(iWaited), NULL);
	AssertTrue(iRode > 30);
	AssertTrue(iStood > 300);
	AssertInt(0, iElsewhere);
	AssertInt(0, iWrong);
	AssertTrue(iWaited < TEST_LIFT_WAIT);

	//Nobody looks any more: those who are in one are out of it as soon as they'd have been.
	pcPeople->SetShown(SInt32Vec2(0, 0), -1);
	pSimulation->Tick();
	iWrong = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iWrong += pcWalkers->GetLifts()->IsInCar(uiWho) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	aiWaited.Kill();
	aiTo.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestLiftCars(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	TestOneRide();
	TestGoesHome();
	TestGlassRide();
	TestManyRides();
	cCity.Init();
	MakeCity(&cCity, 1, 256, 256);
	TestLiftsWatched(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

