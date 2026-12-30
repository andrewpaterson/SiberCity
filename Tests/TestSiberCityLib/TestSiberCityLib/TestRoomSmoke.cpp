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
#include "BaseLib/IntegerHelper.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/CitySmoke.h"
#include "SiberCityLib/Props.h"
#include "TestCityHelpers.h"


#define SMOKY_TOWN		192
#define SMOKY_PEOPLE	500
#define SMOKY_WIDTH		640
#define SMOKY_HEIGHT	400
#define SMOKY_STEP		50
#define SMOKY_STEPS		80		//Longer than any of it's seen.


//////////////////////////////////////////////////////////////////////////
//
// The room of the first of what smokes in one that has a window that opens and no more than so many other things that smoke.
//
//////////////////////////////////////////////////////////////////////////
static size FindSmokySource(CCitySmoke* pcSmoke, CCityBehaviour* pcPeople, uint32* puiWindow)
{
	SSmokeSource*	psSource;
	CCityWindows*	pcWindows;
	size			ui;
	uint32			uiWindow;

	pcWindows = pcPeople->GetWindows()->GetWindows();
	for (ui = 0; ui < pcSmoke->NumSources(); ui++)
	{
		psSource = pcSmoke->GetSource(ui);
		if ((psSource->uiRoom == CITY_NONE) || (psSource->uiExit != RE_None) || (pcPeople->GetParts()->pcCity->mcRooms.GetRoom(psSource->uiRoom)->uiStorey > 2))
		{
			continue;
		}
		uiWindow = pcWindows->GetFirst(psSource->uiRoom);
		for (; uiWindow < pcWindows->GetFirst(psSource->uiRoom) + pcWindows->NumIn(psSource->uiRoom); uiWindow++)
		{
			if (pcWindows->Get(uiWindow)->uiOpens != WN_Shut)
			{
				*puiWindow = uiWindow;
				return ui;
			}
		}
	}
	return SIZE_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// The plume of such a source, or NULL.
//
//////////////////////////////////////////////////////////////////////////
static SSmokePlume* FindPlume(CCitySmoke* pcSmoke, size uiSource)
{
	size	ui;

	for (ui = 0; ui < pcSmoke->NumPlumes(); ui++)
	{
		if (pcSmoke->GetPlume(ui)->uiSource == uiSource)
		{
			return pcSmoke->GetPlume(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of its puffs are seen, how old the oldest of those is, and how many aren't in the room that it's in.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountPuffs(CCitySmoke* pcSmoke, CCityMaker* pcMaker, size uiSource, int32* piOldest, int32* piOut)
{
	SSmokeSource*	psSource;
	SSmokePuff*		psPuff;
	SCityRoom*		psRoom;
	SRoomCell*		psCell;
	float32			fFloor;
	int32			iSeen;
	int32			i;

	psSource = pcSmoke->GetSource(uiSource);
	psRoom = pcMaker->mcRooms.GetRoom(psSource->uiRoom);
	fFloor = (pcMaker->mcGrid.GetBase(psSource->uiX, psSource->uiY) + (pcMaker->mcGrid.GetGroundLevel(psSource->uiX, psSource->uiY) + psRoom->uiStorey * LEVELS_IN_STOREY) * PATTERN_SIZE) * FINE_CELL_METRES;
	iSeen = 0;
	*piOldest = 0;
	for (i = 0; (FindPlume(pcSmoke, uiSource) != NULL) && ((psPuff = pcSmoke->GetPuff(FindPlume(pcSmoke, uiSource), i)) != NULL); i++)
	{
		if (psPuff->fThick <= 0.0f)
		{
			continue;
		}
		iSeen++;
		*piOldest = Greater(*piOldest, psPuff->iAge);
		psCell = pcMaker->mcRooms.GetCell((int32)(psPuff->sPlace.x / CELL_METRES), (int32)(psPuff->sPlace.y / CELL_METRES), psRoom->uiStorey);
		*piOut += ((psCell == NULL) || (psCell->uiRoom != psSource->uiRoom) || (psPuff->sPlace.z < fFloor) || (psPuff->sPlace.z > fFloor + LEVELS_IN_STOREY * CELL_METRES)) ? 1 : 0;
	}
	return iSeen;
}


//////////////////////////////////////////////////////////////////////////
//
// How far its seen puffs are from a window in the mean, in metres.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetPuffsFar(CCitySmoke* pcSmoke, size uiSource, SCityWindow* psWindow)
{
	SSmokePuff*	psPuff;
	float32		fFar;
	int32		iSeen;
	int32		i;

	fFar = 0.0f;
	iSeen = 0;
	for (i = 0; (psPuff = pcSmoke->GetPuff(FindPlume(pcSmoke, uiSource), i)) != NULL; i++)
	{
		if ((psPuff->fThick > 0.0f) && (psPuff->iAge > 1000))
		{
			fFar += fabsf(psPuff->sPlace.x - (psWindow->uiX + 0.5f) * CELL_METRES) + fabsf(psPuff->sPlace.y - (psWindow->uiY + 0.5f) * CELL_METRES);
			iSeen++;
		}
	}
	return (iSeen > 0) ? fFar / iSeen : 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// The air's moved with it.
//
//////////////////////////////////////////////////////////////////////////
static void PassSmoke(CCitySmoke* pcSmoke, CCityAir* pcAir, CCityArea* pcArea, CCitySimulation* pcSimulation, int64* piTime, int32 iSteps)
{
	int32	i;

	for (i = 0; i < iSteps; i++)
	{
		*piTime += SMOKY_STEP;
		pcAir->MoveTo(*piTime, pcArea->GetMiddle(), pcSimulation->GetTraffic());
		pcSmoke->Find(pcArea, pcAir, *piTime, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's never outside its room.  What's lit while it's looked at begins with nothing, and what's put out leaves what it had smoked.
//
//////////////////////////////////////////////////////////////////////////
static void TestSmokeInRoom(CCityMaker* pcMaker, CCitySimulation* pcSimulation, CCityArea* pcArea)
{
	CCityBehaviour*		pcPeople;
	CCityAir			cAir;
	CCitySmoke			cSmoke;
	CCitySmoke			cNew;
	SSmokeSource*		psSource;
	SHeatSource*		psHeat;
	SCityWindow*		psWindow;
	size				uiSource;
	size				uiExit;
	uint32				uiWindow;
	uint32				uiCell;
	int64				iTime;
	int32				iOldest;
	int32				iMost;
	int32				iOut;
	int32				i;
	float32				fShut;
	float32				fOpen;

	pcPeople = pcSimulation->GetBehaviour();
	cAir.Init(&pcMaker->mcGrid);
	cSmoke.Init(&pcMaker->mcGrid);
	uiExit = cSmoke.NumSources();
	cSmoke.AddRooms(pcPeople);
	AssertTrue(cSmoke.NumSources() > uiExit);
	uiWindow = CITY_WINDOW_NONE;
	uiSource = FindSmokySource(&cSmoke, pcPeople, &uiWindow);
	AssertTrue(uiSource != SIZE_MAX);
	psSource = cSmoke.GetSource(uiSource);
	psHeat = pcPeople->GetHeats()->Get(psSource->uiWhich);
	psWindow = pcPeople->GetWindows()->GetWindows()->Get(uiWindow);
	for (i = 0; i < (int32)pcPeople->GetWindows()->GetWindows()->NumIn(psSource->uiRoom); i++)
	{
		pcPeople->OpenWindow(pcPeople->GetWindows()->GetWindows()->GetFirst(psSource->uiRoom) + i, false);
	}
	for (i = 0; i < (int32)pcPeople->GetFans()->GetFans()->NumIn(psSource->uiRoom); i++)
	{
		pcPeople->SwitchFan(pcPeople->GetFans()->GetFans()->GetIn(psSource->uiRoom, i), false);
	}
	pcArea->Choose(SInt32Vec2(psSource->uiX, psSource->uiY), CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);

	iOut = 0;
	iTime = 10000;
	psHeat->bOn = false;
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 5);
	AssertNull(FindPlume(&cSmoke, uiSource));

	psHeat->bOn = true;
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 10);
	AssertTrue(CountPuffs(&cSmoke, pcMaker, uiSource, &iOldest, &iOut) > 0);
	AssertTrue(iOldest <= 10 * SMOKY_STEP);
	iMost = 0;
	for (i = 0; i < SMOKY_STEPS; i++)
	{
		PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 1);
		iMost = Greater(iMost, CountPuffs(&cSmoke, pcMaker, uiSource, &iOldest, &iOut));
	}
	AssertInt(0, iOut);
	AssertTrue(iMost > 15);
	fShut = GetPuffsFar(&cSmoke, uiSource, psWindow);

	cNew.Init(&pcMaker->mcGrid);		//One that hasn't been looked at has all that it would have had.
	cNew.AddRooms(pcPeople);
	cNew.Find(pcArea, &cAir, iTime, NULL);
	AssertInt(CountPuffs(&cSmoke, pcMaker, uiSource, &iOldest, &iOut), CountPuffs(&cNew, pcMaker, uiSource, &iOldest, &iOut));
	cNew.Kill();

	for (uiExit = 0; (uiExit < cSmoke.NumSources()) && ((cSmoke.GetSource(uiExit)->uiExit != RE_Window) || (cSmoke.GetSource(uiExit)->uiWhich != uiWindow)); uiExit++)
	{
	}
	AssertTrue(uiExit < cSmoke.NumSources());
	uiCell = pcPeople->GetAir()->Find(psSource->uiRoom, psWindow->uiX, psWindow->uiY);
	pcPeople->GetAir()->SetSmoke(uiCell, 1.0f);
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 1);
	AssertNull(FindPlume(&cSmoke, uiExit));
	pcPeople->OpenWindow(uiWindow, true);
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, SMOKY_STEPS);
	AssertNotNull(FindPlume(&cSmoke, uiExit));
	fOpen = GetPuffsFar(&cSmoke, uiSource, psWindow);
	AssertTrue(fOpen < fShut);
	CountPuffs(&cSmoke, pcMaker, uiSource, &iOldest, &iOut);
	AssertInt(0, iOut);
	pcPeople->GetAir()->SetSmoke(uiCell, 0.0f);
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, SMOKY_STEPS);
	AssertNull(FindPlume(&cSmoke, uiExit));

	psHeat->bOn = false;
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 10);
	i = CountPuffs(&cSmoke, pcMaker, uiSource, &iOldest, &iOut);
	AssertTrue((i > 0) && (i < iMost));
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, SMOKY_STEPS);
	AssertNull(FindPlume(&cSmoke, uiSource));
	pcPeople->OpenWindow(uiWindow, false);
	cSmoke.Kill();
	cAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How much smoke there is of a kind, in all its puffs: about a quarter as much of a fire's in a room.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetSmokeOf(ESmokeKind eKind)
{
	const SSmokeKind*	psKind;
	float32				fWide;
	float32				fAll;
	int32				iAge;

	psKind = GetSmokeKind((uint8)eKind);
	fAll = 0.0f;
	for (iAge = 0; iAge < psKind->iLife; iAge += psKind->iEvery)
	{
		fWide = psKind->fNarrow + psKind->fWidens * iAge * 0.001f;
		fAll += psKind->fThick * powf(psKind->fNarrow / fWide, psKind->fThins) * fminf(1.0f, (psKind->iLife - iAge) / (psKind->iLife * 0.5f)) * fWide * fWide;
	}
	return fAll;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestRoomSmoke(void)
{
	CCityMaker				cMaker;
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;

	BeginTests();

	ObjectsInit();
	ImageChannelDescriptorInit();
	gcObjects.DisableValidation();
	AssertTrue(GetSmokeOf(SO_Wisp) < GetSmokeOf(SO_Wood) * 0.3f);
	AssertTrue(GetSmokeKind(SO_Wisp)->iLife * 2 < GetSmokeKind(SO_Wood)->iLife);
	cMaker.Init();
	cMaker.Make(1, SMOKY_TOWN, SMOKY_TOWN);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 12 * 60, (size)SMOKY_PEOPLE);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, SMOKY_WIDTH, SMOKY_HEIGHT);
	TestSmokeInRoom(&cMaker, &pSimulation, &pArea);
	gcObjects.EnableValidation();
	pArea = NULL;
	pSimulation = NULL;
	cStore.Kill();
	cMaker.Kill();
	ImageChannelDescriptorKill();
	ObjectsKill(false);

	TestStatistics();
}

