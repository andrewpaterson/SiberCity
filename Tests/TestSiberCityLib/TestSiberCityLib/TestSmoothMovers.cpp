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
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CityView.h"
#include "SiberCityLib/MoverPlaces.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_SMOOTH_WIDTH	480
#define TEST_SMOOTH_HEIGHT	320
#define TEST_SMOOTH_TICKS	60
#define TEST_SMOOTH_PARTS	4		//Looked at between two ticks.
#define TEST_SMOOTH_FOLLOWS	40		//Ticks that somebody's followed for.
#define TEST_SMOOTH_SOMEBODY	2000	//and that it's waited for somebody to go by.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestSmoothMoversPlaces(void)
{
	CMoverPlaces	cPlaces;
	SInt32Vec3		sBack;
	uint32			uiPerson;
	uint32			uiVehicle;

	uiPerson = MakeMover(MVS_Person, 7);
	uiVehicle = MakeMover(MVS_Vehicle, 7);
	AssertTrue(uiPerson != uiVehicle);
	AssertTrue(uiPerson != MOVER_NOBODY);
	cPlaces.Init();
	cPlaces.Begin(10);
	sBack = cPlaces.GetBack(uiPerson, SInt32Vec3(100, 200, 0));
	AssertInt(0, sBack.x);
	cPlaces.Keep(uiVehicle, SInt32Vec3(1000, 2000, 0));
	cPlaces.Keep(uiPerson, SInt32Vec3(100, 200, 0));

	cPlaces.Begin(11);
	sBack = cPlaces.GetBack(uiPerson, SInt32Vec3(105, 197, 1));
	AssertInt(-5, sBack.x);
	AssertInt(3, sBack.y);
	AssertInt(-1, sBack.z);
	cPlaces.Keep(uiPerson, SInt32Vec3(105, 197, 1));
	sBack = cPlaces.GetBack(uiVehicle, SInt32Vec3(1160, 2000, 0));
	AssertInt(-160, sBack.x);
	AssertInt(0, sBack.y);
	cPlaces.Keep(uiVehicle, SInt32Vec3(1160, 2000, 0));

	//Found again at the same moment.
	cPlaces.Begin(11);
	sBack = cPlaces.GetBack(uiPerson, SInt32Vec3(105, 197, 1));
	AssertInt(-5, sBack.x);
	cPlaces.Keep(uiPerson, SInt32Vec3(105, 197, 1));
	cPlaces.Keep(uiVehicle, SInt32Vec3(1160, 2000, 0));

	//Whoever's put somewhere else is there at once, however many ticks there were.
	cPlaces.Begin(12);
	sBack = cPlaces.GetBack(uiPerson, SInt32Vec3(1105, 197, 1));
	AssertInt(0, sBack.x);
	sBack = cPlaces.GetBack(uiVehicle, SInt32Vec3(2760, 2000, 0));
	AssertInt(0, sBack.x);
	cPlaces.Keep(uiVehicle, SInt32Vec3(1320, 2000, 0));
	cPlaces.Begin(22);
	sBack = cPlaces.GetBack(uiVehicle, SInt32Vec3(2920, 2000, 0));
	AssertInt(-1600, sBack.x);
	sBack = cPlaces.GetBack(uiPerson, SInt32Vec3(105, 197, 1));	//They weren't about.
	AssertInt(0, sBack.x);
	cPlaces.Keep(uiVehicle, SInt32Vec3(2920, 2000, 0));

	//And so is everything after a long time, or in another city.
	cPlaces.Begin(1022);
	sBack = cPlaces.GetBack(uiVehicle, SInt32Vec3(2900, 2000, 0));
	AssertInt(0, sBack.x);
	cPlaces.Keep(uiVehicle, SInt32Vec3(2900, 2000, 0));
	cPlaces.Begin(3);
	sBack = cPlaces.GetBack(uiVehicle, SInt32Vec3(2890, 2000, 0));
	AssertInt(0, sBack.x);
	cPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone's drawn from where they were a tick ago to where they are, and what that looks like at the tick is what it was before there was anything between.
//
//////////////////////////////////////////////////////////////////////////
static void TestSmoothMoversTicks(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CCityGrid* pcGrid, CPictureStore* pcStore)
{
	CAreaMovers					cMovers;
	CArrayTemplate<uint32>		auiFound;
	CArrayTemplate<SInt32Vec3>	asBefore;
	SInt32Vec3					sPlace;
	SInt32Vec3					sPart;
	SInt32Vec3*					psBefore;
	int32						iTick;
	int32						iPart;
	int32						iMoved;
	int32						iPut;
	int32						iWrong;
	int32						iChanged;
	int32						iBetween;
	size						uiOrder;
	uint16						uiWho;
	size						uiWhos;

	uiWhos = pcSimulation->GetBehaviour()->NumWhos();
	cMovers.Init(pcGrid, pcStore, TEST_PICTURES);
	cMovers.GetProps()->SetFlames(false);
	asBefore.Init();
	asBefore.AddNum(uiWhos);
	for (uiWho = 0; uiWho < uiWhos; uiWho++)
	{
		asBefore.Get(uiWho)->Init(-1, -1, -1);
	}
	iMoved = 0;
	iPut = 0;
	iWrong = 0;
	iChanged = 0;
	iBetween = 0;
	uiOrder = 0;
	for (iTick = 0; iTick < TEST_SMOOTH_TICKS; iTick++)
	{
		cMovers.Find(pArea, pcSimulation, pcSimulation->GetTicks());
		for (uiWho = 0; uiWho < uiWhos; uiWho++)
		{
			psBefore = asBefore.Get(uiWho);
			if (!cMovers.GetBlended(uiWho, 1.0f, &sPlace))
			{
				psBefore->Init(-1, -1, -1);
				continue;
			}
			if (psBefore->x >= 0)
			{
				cMovers.GetBlended(uiWho, 0.0f, &sPart);
				if ((sPart.x == sPlace.x) && (sPart.y == sPlace.y) && (sPart.z == sPlace.z))
				{
					iPut += ((abs(psBefore->x - sPlace.x) > WALK_UNITS) || (abs(psBefore->y - sPlace.y) > WALK_UNITS)) ? 1 : 0;
				}
				else
				{
					iMoved++;
					//Whoever's in something goes with that, and may walk about in it.
					iWrong += ((abs(sPart.x - psBefore->x) <= WALK_UNITS * 2) && (abs(sPart.y - psBefore->y) <= WALK_UNITS * 2)) ? 0 : 1;
					cMovers.GetBlended(uiWho, 0.5f, psBefore);
					iWrong += ((abs(psBefore->x * 2 - sPart.x - sPlace.x) <= 1) && (abs(psBefore->y * 2 - sPart.y - sPlace.y) <= 1) && (abs(psBefore->z * 2 - sPart.z - sPlace.z) <= 1)) ? 0 : 1;
				}
			}
			*psBefore = sPlace;
		}
		if (iTick % 10 == 9)
		{
			pArea->Draw(&cMovers);
			KeepColours(pArea->GetImage(), &auiFound);
			for (iPart = 0; iPart < TEST_SMOOTH_PARTS; iPart++)
			{
				cMovers.Blend(pArea, (float32)iPart / (float32)TEST_SMOOTH_PARTS);
				uiOrder += cMovers.NumWrong();
				pArea->Draw(&cMovers);
				iBetween += (CountChangedColours(pArea->GetImage(), &auiFound) > 0) ? 1 : 0;
			}
			cMovers.Blend(pArea, 1.0f);
			pArea->Draw(&cMovers);
			iChanged += CountChangedColours(pArea->GetImage(), &auiFound);
			cMovers.Find(pArea, pcSimulation, pcSimulation->GetTicks());	//Again, at the same tick.
			cMovers.Blend(pArea, 0.5f);
			cMovers.Blend(pArea, 1.0f);
			pArea->Draw(&cMovers);
			iChanged += CountChangedColours(pArea->GetImage(), &auiFound);
			auiFound.Kill();
		}
		pcSimulation->Tick();
	}
	gcLogger.Info2("People drawn between two places: ", IntToString(iMoved), ", put somewhere else: ", IntToString(iPut), NULL);
	AssertTrue(iMoved > 100);
	AssertTrue(iPut * 20 < iMoved);
	AssertInt(0, iWrong);
	AssertInt(0, iChanged);
	AssertTrue(iBetween > TEST_SMOOTH_TICKS / 10 * TEST_SMOOTH_PARTS / 2);		//Somebody slow may be at the same pixel.
	AssertSize(0, uiOrder);
	asBefore.Kill();
	cMovers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An area that's moved by a few pixels shows what was found before as if it was found again.
//
//////////////////////////////////////////////////////////////////////////
static void TestSmoothMoversMovedArea(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CCityGrid* pcGrid, CPictureStore* pcStore)
{
	CAreaMovers				cMovers;
	CArrayTemplate<uint32>	auiMoved;
	SInt32Vec2				sMiddle;
	SInt32Vec2				asOffsets[] = {SInt32Vec2(13, 7), SInt32Vec2(-20, 11), SInt32Vec2(30, -17), SInt32Vec2(0, -40)};
	size					ui;

	cMovers.Init(pcGrid, pcStore, TEST_PICTURES);
	cMovers.GetProps()->SetFlames(false);
	sMiddle = pArea->GetMiddle();
	pArea->Choose(sMiddle, CITY_VIEW_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	AssertFalse(cMovers.IsFoundFor(pArea));
	cMovers.Find(pArea, pcSimulation, 0);
	AssertTrue(cMovers.IsFoundFor(pArea));
	for (ui = 0; ui < sizeof(asOffsets) / sizeof(asOffsets[0]); ui++)
	{
		pArea->Choose(sMiddle, CITY_VIEW_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
		cMovers.Find(pArea, pcSimulation, 0);
		pArea->Choose(sMiddle, CITY_VIEW_ALL_LEVELS, asOffsets[ui], CITY_AREA_OWN_GROUND);
		AssertTrue(cMovers.IsFoundFor(pArea));
		cMovers.Blend(pArea, 1.0f);
		pArea->Draw(&cMovers);
		KeepColours(pArea->GetImage(), &auiMoved);
		cMovers.Find(pArea, pcSimulation, 0);
		pArea->Draw(&cMovers);
		AssertInt(0, CountChangedColours(pArea->GetImage(), &auiMoved));
		auiMoved.Kill();
	}
	pArea->Choose(sMiddle, 1, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	AssertFalse(cMovers.IsFoundFor(pArea));
	pArea->Choose(SInt32Vec2(sMiddle.x + 4, sMiddle.y), CITY_VIEW_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	AssertFalse(cMovers.IsFoundFor(pArea));
	pArea->Choose(sMiddle, CITY_VIEW_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	cMovers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody in the area who's further on than they were a tick ago, and isn't waiting for anybody to pass, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindSomebodyGoing(CAreaMovers* pcMovers, CCitySimulation* pcSimulation, SInt32Vec3* psPlace)
{
	SInt32Vec3	sWas;
	uint16		uiWho;

	for (uiWho = 0; uiWho < pcSimulation->GetBehaviour()->NumWhos(); uiWho++)
	{
		if (pcSimulation->GetBehaviour()->GetWalkers()->IsWalking(uiWho) && pcMovers->GetBlended(uiWho, 0.0f, &sWas) && pcMovers->GetBlended(uiWho, 1.0f, psPlace) && ((psPlace->x != sWas.x) || (psPlace->y != sWas.y)))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's followed is always in the middle, and the city goes by them evenly.
//
//////////////////////////////////////////////////////////////////////////
static void TestSmoothMoversFollowed(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CCityGrid* pcGrid, CPictureStore* pcStore)
{
	CAreaMovers	cMovers;
	CCityView	cView;
	SInt32Vec3	sPlace;
	SInt32Vec3	sLast;
	SInt32Vec2	sMiddle;
	uint16		uiWho;
	int32		iTick;
	int32		iPart;
	int32		iAgain;
	int32		iOff;
	int32		iJumps;
	int32		iFar;

	cMovers.Init(pcGrid, pcStore, TEST_PICTURES);
	cMovers.GetProps()->SetFlames(false);
	uiWho = 0;
	for (iTick = 0; iTick < TEST_SMOOTH_SOMEBODY; iTick++)
	{
		cMovers.Find(pArea, pcSimulation, 0);
		uiWho = FindSomebodyGoing(&cMovers, pcSimulation, &sPlace);
		if (uiWho != BEHAVIOUR_NONE)
		{
			break;
		}
		pcSimulation->Tick();
	}
	AssertTrue(uiWho != BEHAVIOUR_NONE);
	cView.Init(pArea->GetMiddle(), CITY_VIEW_ALL_LEVELS);
	sLast = sPlace;
	iAgain = 0;
	iOff = 0;
	iJumps = 0;
	iFar = 0;
	for (iTick = 0; iTick < TEST_SMOOTH_FOLLOWS; iTick++)
	{
		cMovers.Find(pArea, pcSimulation, 0);
		for (iPart = 0; iPart < TEST_SMOOTH_PARTS; iPart++)
		{
			if (!cMovers.GetBlended(uiWho, (float32)iPart / (float32)TEST_SMOOTH_PARTS, &sPlace))
			{
				continue;	//They've gone in somewhere.
			}
			cView.GoToPoint(pArea, sPlace);
			pArea->Choose(cView.GetMiddle(), cView.GetLevels(), cView.GetOffset(), cView.GetGround());
			if (!cMovers.IsFoundFor(pArea))
			{
				cMovers.Find(pArea, pcSimulation, 0);
				iAgain++;
			}
			sMiddle = GetMoverPlace(pArea, sPlace);
			iOff += ((sMiddle.x == TEST_SMOOTH_WIDTH / 2) && (sMiddle.y == TEST_SMOOTH_HEIGHT / 2)) ? 0 : 1;
			iJumps += ((iTick > 0) && ((abs(sPlace.x - sLast.x) > WALK_UNITS / 2) || (abs(sPlace.y - sLast.y) > WALK_UNITS / 2))) ? 1 : 0;
			iFar += ((sPlace.x != sLast.x) || (sPlace.y != sLast.y)) ? 1 : 0;
			sLast = sPlace;
		}
		pcSimulation->Tick();
	}
	AssertTrue(iFar > TEST_SMOOTH_FOLLOWS);
	AssertInt(1, iAgain);		//Only for going to them to begin with.
	AssertInt(0, iOff);
	AssertInt(0, iJumps);
	cMovers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestSmoothMoversCity(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SCityVehicle*			psVehicle;
	SInt32Vec2				sMiddle;
	int32					iTick;
	size					ui;

	cCity.Init();
	MakeCity(&cCity, 5, 192, 160);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 13 * 60);
	gcObjects.DisableValidation();
	for (iTick = 0; iTick < 200; iTick++)
	{
		pSimulation->Tick();
	}
	sMiddle.Init(cCity.GetGrid()->GetWidth() / 2, cCity.GetGrid()->GetDepth() / 2);
	for (ui = 0; ui < pSimulation->GetTraffic()->NumVehicles(); ui++)
	{
		psVehicle = pSimulation->GetTraffic()->GetVehicle((uint16)ui);
		if ((psVehicle->uiLane != CITY_NONE) && (abs(psVehicle->sPlace.x / TRAFFIC_CELL - cCity.GetGrid()->GetWidth() / 2) < 40) && (abs(psVehicle->sPlace.y / TRAFFIC_CELL - cCity.GetGrid()->GetDepth() / 2) < 40))
		{
			sMiddle.Init(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL);
			break;
		}
	}
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_SMOOTH_WIDTH, TEST_SMOOTH_HEIGHT);
	pArea->Choose(sMiddle, LEVELS_IN_STOREY, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);		//No roofs, which might hide everybody.
	TestSmoothMoversTicks(pArea, &pSimulation, cCity.GetGrid(), &cStore);
	TestSmoothMoversMovedArea(pArea, &pSimulation, cCity.GetGrid(), &cStore);
	TestSmoothMoversFollowed(pArea, &pSimulation, cCity.GetGrid(), &cStore);
	pArea = NULL;
	pSimulation = NULL;
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSmoothMovers(void)
{
	BeginTests();
	ObjectsInit();

	TestSmoothMoversPlaces();
	TestSmoothMoversCity();

	ObjectsKill(false);
	TestStatistics();
}
