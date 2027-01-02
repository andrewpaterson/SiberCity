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
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/SmokeSources.h"
#include "TestCityHelpers.h"
#include "SiberCityLib/WindowOpening.h"


#define AIRING_COOL			20.0f	//Degrees.
#define AIRING_TOWN			192
#define AIRING_PEOPLE		1500
#define AIRING_MINUTES		45		//More than somebody takes to do anything about a room.
#define AIRING_ROOMS		12		//Tried at once.


//////////////////////////////////////////////////////////////////////////
//
// All of a room as hot and as smoky as that.
//
//////////////////////////////////////////////////////////////////////////
static void SetAir(CCityBehaviour* pcPeople, uint16 uiRoom, float32 fDegrees, float32 fSmoke)
{
	uint32	ui;

	for (ui = 0; ui < pcPeople->GetAir()->NumIn(uiRoom); ui++)
	{
		pcPeople->GetAir()->SetDegrees(pcPeople->GetAir()->GetFirst(uiRoom) + ui, fDegrees);
		pcPeople->GetAir()->SetSmoke(pcPeople->GetAir()->GetFirst(uiRoom) + ui, fSmoke);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a room's windows are open and its hand switched fans on.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUsed(CCityBehaviour* pcPeople, uint16 uiRoom)
{
	CCityFans*	pcFans;
	uint32		ui;
	int32		iUsed;

	iUsed = pcPeople->GetWindows()->NumOpenIn(uiRoom);
	pcFans = pcPeople->GetFans()->GetFans();
	for (ui = 0; ui < pcFans->NumIn(uiRoom); ui++)
	{
		iUsed += ((pcFans->Get(pcFans->GetIn(uiRoom, ui))->uiSwitch == FS_Hand) && pcPeople->GetFans()->IsOn(pcFans->GetIn(uiRoom, ui))) ? 1 : 0;
	}
	return iUsed;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody opens something in half of the rooms that are hot or more, and somebody shuts it in most of those once they're cool.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomsAired(CCity* pcCity, CCitySimulation* pcSimulation, float32 fDegrees, float32 fSmoke)
{
	CCityBehaviour*			pcPeople;
	CCityWindows*			pcWindows;
	CArrayTemplate<uint16>	auiRooms;
	SCreature*				psWho;
	uint32					uiWindow;
	uint16					uiRoom;
	uint16					uiWho;
	size					ui;
	int32					iMinute;
	int32					iUsed;
	int32					iLeft;
	int32					iSent;
	bool					bOpens;

	pcPeople = pcSimulation->GetBehaviour();
	pcWindows = pcPeople->GetWindows()->GetWindows();
	auiRooms.Init();
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (auiRooms.NumElements() < AIRING_ROOMS); uiWho++)
	{
		uiRoom = pcPeople->GetRoomAt(pcPeople->GetPlace(uiWho));
		psWho = pcPeople->GetCreature(uiWho);
		if ((uiRoom == CITY_NONE) || !pcPeople->IsHome(uiWho) || pcPeople->IsAsleep(uiWho) || pcPeople->IsGoing(uiWho) || (psWho->uiAge < CAG_Grown) || (auiRooms.Find(&uiRoom) != ARRAY_ELEMENT_NOT_FOUND))
		{
			continue;
		}
		bOpens = false;
		for (uiWindow = pcWindows->GetFirst(uiRoom); uiWindow < pcWindows->GetFirst(uiRoom) + pcWindows->NumIn(uiRoom); uiWindow++)
		{
			bOpens |= (pcWindows->Get(uiWindow)->uiOpens != WN_Shut) && !pcPeople->GetWindows()->IsOpen(uiWindow);
		}
		if (bOpens && (CountUsed(pcPeople, uiRoom) == 0))
		{
			auiRooms.Add(&uiRoom);
		}
	}
	AssertInt(AIRING_ROOMS, (int32)auiRooms.NumElements());

	iSent = 0;
	for (iMinute = 0; iMinute < AIRING_MINUTES; iMinute++)
	{
		for (ui = 0; ui < auiRooms.NumElements(); ui++)
		{
			SetAir(pcPeople, *auiRooms.Get(ui), fDegrees, fSmoke);
		}
		TickMinutes(pcSimulation, 1);
		iSent += (int32)pcPeople->GetRoomAir()->NumErrands();
	}
	iUsed = 0;
	for (ui = 0; ui < auiRooms.NumElements(); ui++)
	{
		iUsed += (CountUsed(pcPeople, *auiRooms.Get(ui)) > 0) ? 1 : 0;
	}
	AssertTrue(iSent > 0);
	AssertTrue(iUsed >= AIRING_ROOMS / 2);		//From 5 to 10 of them, by the town.

	for (iMinute = 0; iMinute < 2 * AIRING_MINUTES; iMinute++)
	{
		for (ui = 0; ui < auiRooms.NumElements(); ui++)
		{
			SetAir(pcPeople, *auiRooms.Get(ui), AIRING_COOL, 0.0f);
		}
		TickMinutes(pcSimulation, 1);
	}
	iLeft = 0;
	for (ui = 0; ui < auiRooms.NumElements(); ui++)
	{
		iLeft += (CountUsed(pcPeople, *auiRooms.Get(ui)) > 0) ? 1 : 0;
	}
	AssertTrue(iLeft < iUsed);
	auiRooms.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody opens a window against the heat while it's hotter outside.
//
//////////////////////////////////////////////////////////////////////////
static void TestNoneOpened(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	uint32			ui;
	int32			iMinute;
	int32			iOpen;
	int32			iBefore;

	pcPeople = pcSimulation->GetBehaviour();
	iBefore = 0;
	iOpen = 0;
	for (iMinute = 0; iMinute <= 2 * AIRING_MINUTES; iMinute++)
	{
		iOpen = 0;
		for (ui = 0; ui < pcPeople->GetWindows()->GetWindows()->NumWindows(); ui++)
		{
			iOpen += pcPeople->GetWindows()->IsOpen(ui) ? 1 : 0;
		}
		iBefore = (iMinute == 0) ? iOpen : iBefore;
		pcPeople->GetAir()->SetAllDegrees(pcPeople->GetAir()->GetOutside() - 0.3f);
		for (ui = 0; ui < pcPeople->GetAir()->NumCells(); ui++)
		{
			pcPeople->GetAir()->SetSmoke(ui, 0.0f);
		}
		TickMinutes(pcSimulation, 1);
	}
	AssertTrue(pcPeople->GetAir()->GetOutside() > 27.5f);
	AssertTrue(iOpen <= iBefore);
}


//////////////////////////////////////////////////////////////////////////
//
// Their card says so while they're at it, and it's a task like any other to all that asks after one.
//
//////////////////////////////////////////////////////////////////////////
static void TestAirTask(CCityBehaviour* pcPeople)
{
	AssertInt(2, pcPeople->GetTask(CTK_Air)->uiSteps);
	AssertInt(CPA_Airing, pcPeople->GetTask(CTK_Air)->asSteps[0].uiAt);
	AssertInt(CAC_Air, pcPeople->GetTask(CTK_Air)->asSteps[1].uiAct);
	AssertTrue(pcPeople->GetTask(PTA_Mend) != pcPeople->GetTask(CTK_Air));
	AssertTrue((uint16)CTK_Air >= (uint16)PTA_End);
}


//////////////////////////////////////////////////////////////////////////
//
// Those outside shops without any rooms are all on before seven in the evening.
//
//////////////////////////////////////////////////////////////////////////
static void TestStreetFansOn(CCitySimulation* pcSimulation)
{
	CFansNow*	pcFans;
	uint32		ui;
	int32		iOff;

	pcFans = pcSimulation->GetBehaviour()->GetFans();
	TickMinutes(pcSimulation, 1);
	iOff = 0;
	for (ui = 0; ui < pcFans->GetFans()->NumFans(); ui++)
	{
		iOff += ((pcFans->GetFans()->Get(ui)->uiKind == FN_Street) && (pcFans->GetFans()->Get(ui)->uiRoom == CITY_NONE) && !pcFans->IsOn(ui)) ? 1 : 0;
	}
	AssertInt(0, iOff);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody switches on the extractor of a galley that's full of smoke, that comes out of its vent on the roof, and it clears the room.  All the
// town's galleys that have one are filled, as it isn't settled which of them somebody comes to.
//
//////////////////////////////////////////////////////////////////////////
static void TestExtractor(CCity* pcCity, CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	CSmokeSources	cSources;
	SSmokeSource*	psSource;
	SCityFan*		psFan;
	uint32			uiFan;
	size			ui;
	int32			iMinute;
	int32			iVents;
	float32			afSmoke[2];
	int32			i;

	pcPeople = pcSimulation->GetBehaviour();
	uiFan = CITY_NONE;
	for (iMinute = 0; (iMinute < 4 * AIRING_MINUTES) && (uiFan == CITY_NONE); iMinute++)
	{
		for (ui = 0; ui < pcCity->GetFans()->NumFans(); ui++)
		{
			if (pcCity->GetFans()->Get((uint32)ui)->uiKind == FN_Duct)
			{
				AssertInt(FS_Hand, pcCity->GetFans()->Get((uint32)ui)->uiSwitch);
				SetAir(pcPeople, pcCity->GetFans()->Get((uint32)ui)->uiRoom, 30.0f, 0.8f);
			}
		}
		TickMinutes(pcSimulation, 1);
		for (ui = 0; (ui < pcCity->GetFans()->NumFans()) && (uiFan == CITY_NONE); ui++)
		{
			if ((pcCity->GetFans()->Get((uint32)ui)->uiKind == FN_Duct) && pcPeople->GetFans()->IsOn((uint32)ui))
			{
				uiFan = (uint32)ui;
			}
		}
	}
	AssertTrue(uiFan != CITY_NONE);
	if (uiFan == CITY_NONE)
	{
		return;
	}
	psFan = pcCity->GetFans()->Get(uiFan);

	cSources.Init(pcCity->GetGrid());
	cSources.AddRooms(pcPeople);
	iVents = 0;
	for (ui = 0; ui < cSources.NumSources(); ui++)
	{
		psSource = cSources.GetSource(ui);
		if ((psSource->uiExit == RE_Fan) && (psSource->uiWhich == uiFan))
		{
			iVents++;
			AssertInt(psFan->uiVentX, psSource->uiX);
			AssertInt(psFan->uiVentY, psSource->uiY);
			AssertTrue(psSource->uiLevel > pcCity->GetGrid()->GetGroundLevel(psFan->uiX, psFan->uiY) + psFan->uiLevel);
		}
	}
	AssertInt(1, iVents);
	cSources.Kill();

	for (i = 0; i < 2; i++)
	{
		pcPeople->GetRoomAir()->SwitchFan(uiFan, i == 1);
		SetAir(pcPeople, psFan->uiRoom, 30.0f, 0.8f);
		TickMinutes(pcSimulation, 2);
		afSmoke[i] = pcPeople->GetAir()->GetRoomSmoke(psFan->uiRoom);
	}
	AssertTrue(afSmoke[1] < afSmoke[0]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityAiring(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();

	ObjectsInit();
	gcObjects.DisableValidation();
	cCity.Init();
	MakeCity(&cCity, 1, AIRING_TOWN, AIRING_TOWN);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 18 * 60 + 30, (size)AIRING_PEOPLE);
	TestAirTask(pSimulation->GetBehaviour());
	TestStreetFansOn(&pSimulation);
	TickMinutes(&pSimulation, 31);		//What's just been shut stays so for a while.
	TestRoomsAired(&cCity, &pSimulation, 34.0f, 0.0f);
	pSimulation = NULL;
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 17 * 60 + 30, (size)AIRING_PEOPLE);
	TickMinutes(&pSimulation, 31);
	TestRoomsAired(&cCity, &pSimulation, 24.0f, 0.6f);
	pSimulation = NULL;
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 14 * 60 + 30, (size)AIRING_PEOPLE);
	TestNoneOpened(&pSimulation);
	gcObjects.EnableValidation();
	pSimulation = NULL;
	cCity.Kill();

	gcObjects.DisableValidation();
	cCity.Init();
	MakeCity(&cCity, TOWN_OF_EXTRACTORS, AIRING_TOWN, AIRING_TOWN);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 17 * 60 + 30, (size)AIRING_PEOPLE);
	TestExtractor(&cCity, &pSimulation);
	gcObjects.EnableValidation();
	pSimulation = NULL;
	cCity.Kill();
	ObjectsKill(false);

	TestStatistics();
}

