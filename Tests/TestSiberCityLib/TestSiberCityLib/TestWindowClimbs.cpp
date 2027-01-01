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
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/WindowOpening.h"


#define CLIMB_TOWN			256
#define CLIMB_PEOPLE		3000
#define CLIMB_THREADS		4
#define CLIMB_TRIES			400		//Minutes in which somebody's found who'd get in at a window.
#define CLIMB_BURGLARIES	8
#define CLIMB_WAIT			240		//Minutes until it's over.
#define CLIMB_SEEN			12		//Game cells around that are watched.


//////////////////////////////////////////////////////////////////////////
//
// Each starts on the ground in the street and ends where somebody can stand in the window's room, and never goes down on the way to its sill.
//
//////////////////////////////////////////////////////////////////////////
static void TestClimbLines(CCity* pcCity, CCitySimulation* pcSimulation)
{
	SWindowClimb	sClimb;
	SCityWindow*	psWindow;
	SInt32Vec3*		psPlace;
	SInt32Vec3*		psBefore;
	size			ui;
	size			uiAt;
	int32			iLow;
	int32			iEscape;
	int32			iBarred;
	int32			iWrong;

	sClimb.Init();
	iLow = 0;
	iEscape = 0;
	iBarred = 0;
	iWrong = 0;
	for (ui = 0; ui < pcCity->GetWindows()->NumWindows(); ui++)
	{
		psWindow = pcCity->GetWindows()->Get(ui);
		if (!FindWindowClimb(pcCity, pcSimulation->GetWays(), pcSimulation->GetPaths(), pcSimulation->GetBehaviour()->GetWalkers()->GetRoutes()->GetEscapes(), psWindow, &sClimb))
		{
			continue;
		}
		iLow += ((psWindow->uiFlags & WINDOW_LOW) != 0) ? 1 : 0;
		iEscape += ((psWindow->uiFlags & WINDOW_LOW) == 0) ? 1 : 0;
		iBarred += ((psWindow->uiFlags & WINDOW_BARRED) != 0) ? 1 : 0;
		iWrong += pcSimulation->GetPaths()->IsWalkable(sClimb.sStreet.x, sClimb.sStreet.y) ? 0 : 1;
		psPlace = sClimb.asLine.Get(0);
		iWrong += ((GetWalkCell(*psPlace).x != sClimb.sStreet.x) || (GetWalkCell(*psPlace).y != sClimb.sStreet.y)) ? 1 : 0;
		psPlace = sClimb.asLine.Tail();
		iWrong += (pcSimulation->GetWays()->GetFloors()->CanStand(sClimb.sInside) && (pcSimulation->GetWays()->GetRoomAt(sClimb.sInside) == psWindow->uiRoom) && MakeCityPlace(GetWalkFine(*psPlace), psWindow->uiStorey).Is(sClimb.sInside)) ? 0 : 1;
		for (uiAt = 1; uiAt < sClimb.asLine.NumElements() - 1; uiAt++)
		{
			psBefore = sClimb.asLine.Get(uiAt - 1);
			psPlace = sClimb.asLine.Get(uiAt);
			iWrong += (psPlace->z < psBefore->z - 2 * WALK_UNITS) ? 1 : 0;		//The ground of a yard may have a step.
			iWrong += ((abs(psPlace->z - psBefore->z) > 2 * WALK_UNITS) && (Greater(abs(psPlace->x - psBefore->x), abs(psPlace->y - psBefore->y)) > PATTERN_SIZE * WALK_UNITS)) ? 1 : 0;
		}
	}
	sClimb.Kill();
	gcLogger.Info2(IntToString(iLow), " windows can be got in at from the street, and ", IntToString(iEscape), " from a fire escape", NULL);
	AssertInt(0, iWrong);
	AssertInt(0, iBarred);
	AssertTrue(iLow > 50);
	AssertTrue(iEscape > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever finds a home with a window left open climbs in at it, seen all the way, and doesn't go by the door.  Whoever lives there finds out, shuts it, and mostly has
// bars put on.
//
//////////////////////////////////////////////////////////////////////////
static void TestClimbIn(CCity* pcCity, bool bWatched)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	SCrime					sCrime;
	SCrime*					psCrime;
	CArrayTemplate<bool>	abUp;
	SInt32Vec2				sFine;
	SInt32Vec3				sWas;
	SInt32Vec3				sNow;
	uint32					uiWindow;
	uint16					uiUnit;
	uint16					uiWho;
	size					ui;
	int32					iTry;
	int32					iMinute;
	int32					iTick;
	int32					iClimbed;
	int32					iJumps;
	int32					iStoppable;
	bool					bIn;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 9 * 60 + 30, (size)CLIMB_PEOPLE, (size)0, CLIMB_THREADS);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	abUp.Init();
	abUp.Resize(pcCity->GetRooms()->NumHomes());
	abUp.Zero();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiUnit = pcPeople->GetDoors()->GetUnitAt(pcPeople->GetPlace(uiWho));
		if (uiUnit != CITY_NONE)
		{
			*abUp.Get(uiUnit) = true;
		}
	}
	for (ui = 0; ui < pcCity->GetWindows()->NumWindows(); ui++)
	{
		uiUnit = pcCity->GetRooms()->GetRoom(pcCity->GetWindows()->Get(ui)->uiRoom)->uiHome;
		if ((pcCity->GetWindows()->Get(ui)->uiOpens != WN_Shut) && (uiUnit != CITY_NONE) && !*abUp.Get(uiUnit))		//Those who are in would shut theirs as they went out.
		{
			pcPeople->GetWindows()->Open((uint32)ui, true, 0);
		}
	}
	abUp.Kill();

	iClimbed = 0;
	iJumps = 0;
	bIn = false;
	for (iTry = 0; (iTry < CLIMB_BURGLARIES) && !bIn; iTry++)		//Those who live there may come home first.
	{
		uiWindow = CITY_WINDOW_NONE;
		uiUnit = CITY_NONE;
		for (iMinute = 0; (iMinute < CLIMB_TRIES) && (uiWindow == CITY_WINDOW_NONE); iMinute++)
		{
			sCrime.Init(CRM_Burglary);
			if (pcPeople->GetCrimes()->Find(&sCrime) && (sCrime.uiAgainst != BEHAVIOUR_NONE))
			{
				uiUnit = pSimulation->GetHomes()->GetArea(sCrime.uiWhat)->uiHome;
				uiWindow = pcPeople->GetBurglaries()->FindWindowInto(uiUnit, NULL);
			}
			if (uiWindow == CITY_WINDOW_NONE)
			{
				TickMinutes(&pSimulation, 1);
			}
		}
		if (uiWindow == CITY_WINDOW_NONE)
		{
			break;
		}

		pcPeople->GetCrimes()->Begin(&sCrime);
		iClimbed = 0;
		iJumps = 0;
		iStoppable = 0;
		for (iTick = 0; (iTick < CLIMB_WAIT * TICKS_IN_MINUTE) && (pcPeople->GetCrimes()->FindBy(sCrime.uiWho) != NULL) && !bIn; iTick++)
		{
			if (iTick % TICKS_IN_MINUTE == 0)
			{
				pcPeople->SetShown(bWatched ? GetPlaceCell(pcWalkers->IsWalking(sCrime.uiWho) ? pcWalkers->GetPlace(sCrime.uiWho) : pcPeople->GetPlace(sCrime.uiWho)) : SInt32Vec2(0, 0), bWatched ? CLIMB_SEEN : 0);
			}
			sWas = pcWalkers->Get(sCrime.uiWho)->sPlace;
			if (!pcWalkers->IsWalking(sCrime.uiWho))
			{
				//Whoever stands is where their place is.  Their last way may have ended out of sight, a little before it.
				sFine = GetPlaceFine(pcPeople->GetPlace(sCrime.uiWho));
				sWas.Init(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, sWas.z);
			}
			pSimulation->Tick();
			sNow = pcWalkers->Get(sCrime.uiWho)->sPlace;
			if (pcWalkers->IsClimbing(sCrime.uiWho))
			{
				iClimbed++;
				iStoppable += pcWalkers->IsBetween(sCrime.uiWho) ? 0 : 1;
				iJumps += (Greater(Greater(abs(sNow.x - sWas.x), abs(sNow.y - sWas.y)), abs(sNow.z - sWas.z)) > WALK_UNITS) ? 1 : 0;
			}
			psCrime = pcPeople->GetCrimes()->FindBy(sCrime.uiWho);
			bIn = (psCrime != NULL) && (psCrime->uiState == CRS_At) && (pcPeople->GetDoors()->GetUnitAt(pcPeople->GetPlace(sCrime.uiWho)) == uiUnit);
		}
	}
	AssertTrue(bIn);
	AssertInt(0, iJumps);
	AssertInt(0, iStoppable);
	AssertBool(bWatched, iClimbed > 20);

	for (iMinute = 0; (iMinute < 24 * 60) && (pcPeople->GetWindows()->IsOpen(uiWindow) || (pcPeople->GetBurglaries()->FindWindowInto(uiUnit, NULL) != CITY_WINDOW_NONE)); iMinute++)		//It may only have got too cold for one of them.
	{
		TickMinutes(&pSimulation, 1);
	}
	AssertBool(false, pcPeople->GetWindows()->IsOpen(uiWindow));
	AssertInt(CITY_WINDOW_NONE, pcPeople->GetBurglaries()->FindWindowInto(uiUnit, NULL));
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWindowClimbs(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 15, CLIMB_TOWN, CLIMB_TOWN);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 12 * 60, (size)100, (size)0, CLIMB_THREADS);
	TestClimbLines(&cCity, &pSimulation);
	pSimulation = NULL;
	TestClimbIn(&cCity, true);
	TestClimbIn(&cCity, false);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

