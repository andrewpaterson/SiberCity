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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySmoke.h"
#include "SiberCityLib/Props.h"
#include "TestCityHelpers.h"
#include "SiberCityLib/WindowOpening.h"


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
static size FindSmokySource(CSmokeSources* pcSources, CCityBehaviour* pcPeople, uint32* puiWindow)
{
	SSmokeSource*	psSource;
	CCityWindows*	pcWindows;
	size			ui;
	uint32			uiWindow;

	pcWindows = pcPeople->GetWindows()->GetWindows();
	for (ui = 0; ui < pcSources->NumSources(); ui++)
	{
		psSource = pcSources->GetSource(ui);
		if ((psSource->uiRoom == CITY_NONE) || (psSource->uiExit != RE_None) || (pcPeople->GetParts()->pcCity->GetRooms()->GetRoom(psSource->uiRoom)->uiStorey > 2))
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

	for (ui = 0; ui < pcSmoke->GetPlumes()->NumPlumes(); ui++)
	{
		if (pcSmoke->GetPlumes()->GetPlume(ui)->uiSource == uiSource)
		{
			return pcSmoke->GetPlumes()->GetPlume(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of its puffs are seen, how old the oldest of those is, and how many aren't in the room that it's in.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountPuffs(CSmokeSources* pcSources, CCitySmoke* pcSmoke, CCity* pcCity, size uiSource, int32* piOldest, int32* piOut)
{
	SSmokeSource*	psSource;
	SSmokePuff*		psPuff;
	SCityRoom*		psRoom;
	SRoomCell*		psCell;
	float32			fFloor;
	int32			iSeen;
	int32			i;

	psSource = pcSources->GetSource(uiSource);
	psRoom = pcCity->GetRooms()->GetRoom(psSource->uiRoom);
	fFloor = (pcCity->GetGrid()->GetBase(psSource->uiX, psSource->uiY) + (pcCity->GetGrid()->GetGroundLevel(psSource->uiX, psSource->uiY) + psRoom->uiStorey * LEVELS_IN_STOREY) * PATTERN_SIZE) * FINE_CELL_METRES;
	iSeen = 0;
	*piOldest = 0;
	for (i = 0; (FindPlume(pcSmoke, uiSource) != NULL) && ((psPuff = pcSmoke->GetPlumes()->GetPuff(FindPlume(pcSmoke, uiSource), i)) != NULL); i++)
	{
		if (psPuff->fThick <= 0.0f)
		{
			continue;
		}
		iSeen++;
		*piOldest = Greater(*piOldest, psPuff->iAge);
		psCell = pcCity->GetRooms()->GetCell((int32)(psPuff->sPlace.x / CELL_METRES), (int32)(psPuff->sPlace.y / CELL_METRES), psRoom->uiStorey);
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
	for (i = 0; (psPuff = pcSmoke->GetPlumes()->GetPuff(FindPlume(pcSmoke, uiSource), i)) != NULL; i++)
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
static void TestSmokeInRoom(CCity* pcCity, CCitySimulation* pcSimulation, CCityArea* pcArea)
{
	CCityBehaviour*		pcPeople;
	CCityAir			cAir;
	CSmokeSources		cSources;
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
	cAir.Init(pcCity->GetGrid());
	cSources.Init(pcCity->GetGrid());
	uiExit = cSources.NumSources();
	cSources.AddRooms(pcPeople);
	cSmoke.Init(&cSources);
	AssertTrue(cSources.NumSources() > uiExit);
	uiWindow = CITY_WINDOW_NONE;
	uiSource = FindSmokySource(&cSources, pcPeople, &uiWindow);
	AssertTrue(uiSource != SIZE_MAX);
	psSource = cSources.GetSource(uiSource);
	psHeat = pcPeople->GetHeats()->Get(psSource->uiWhich);
	psWindow = pcPeople->GetWindows()->GetWindows()->Get(uiWindow);
	for (i = 0; i < (int32)pcPeople->GetWindows()->GetWindows()->NumIn(psSource->uiRoom); i++)
	{
		pcPeople->GetRoomAir()->OpenWindow(pcPeople->GetWindows()->GetWindows()->GetFirst(psSource->uiRoom) + i, false);
	}
	for (i = 0; i < (int32)pcPeople->GetFans()->GetFans()->NumIn(psSource->uiRoom); i++)
	{
		pcPeople->GetRoomAir()->SwitchFan(pcPeople->GetFans()->GetFans()->GetIn(psSource->uiRoom, i), false);
	}
	pcArea->Choose(SInt32Vec2(psSource->uiX, psSource->uiY), CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);

	iOut = 0;
	iTime = 10000;
	psHeat->bOn = false;
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 5);
	AssertNull(FindPlume(&cSmoke, uiSource));

	psHeat->bOn = true;
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 10);
	AssertTrue(CountPuffs(&cSources, &cSmoke, pcCity, uiSource, &iOldest, &iOut) > 0);
	AssertTrue(iOldest <= 10 * SMOKY_STEP);
	iMost = 0;
	for (i = 0; i < SMOKY_STEPS; i++)
	{
		PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 1);
		iMost = Greater(iMost, CountPuffs(&cSources, &cSmoke, pcCity, uiSource, &iOldest, &iOut));
	}
	AssertInt(0, iOut);
	AssertTrue(iMost > 15);
	fShut = GetPuffsFar(&cSmoke, uiSource, psWindow);

	cNew.Init(&cSources);		//One that hasn't been looked at has all that it would have had.
	cNew.Find(pcArea, &cAir, iTime, NULL);
	AssertInt(CountPuffs(&cSources, &cSmoke, pcCity, uiSource, &iOldest, &iOut), CountPuffs(&cSources, &cNew, pcCity, uiSource, &iOldest, &iOut));
	cNew.Kill();

	for (uiExit = 0; (uiExit < cSources.NumSources()) && ((cSources.GetSource(uiExit)->uiExit != RE_Window) || (cSources.GetSource(uiExit)->uiWhich != uiWindow)); uiExit++)
	{
	}
	AssertTrue(uiExit < cSources.NumSources());
	uiCell = pcPeople->GetAir()->Find(psSource->uiRoom, psWindow->uiX, psWindow->uiY);
	pcPeople->GetAir()->SetSmoke(uiCell, 1.0f);
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 1);
	AssertNull(FindPlume(&cSmoke, uiExit));
	pcPeople->GetRoomAir()->OpenWindow(uiWindow, true);
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, SMOKY_STEPS);
	AssertNotNull(FindPlume(&cSmoke, uiExit));
	fOpen = GetPuffsFar(&cSmoke, uiSource, psWindow);
	AssertTrue(fOpen < fShut);
	CountPuffs(&cSources, &cSmoke, pcCity, uiSource, &iOldest, &iOut);
	AssertInt(0, iOut);
	pcPeople->GetAir()->SetSmoke(uiCell, 0.0f);
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, SMOKY_STEPS);
	AssertNull(FindPlume(&cSmoke, uiExit));

	psHeat->bOn = false;
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, 10);
	i = CountPuffs(&cSources, &cSmoke, pcCity, uiSource, &iOldest, &iOut);
	AssertTrue((i > 0) && (i < iMost));
	PassSmoke(&cSmoke, &cAir, pcArea, pcSimulation, &iTime, SMOKY_STEPS);
	AssertNull(FindPlume(&cSmoke, uiSource));
	pcPeople->GetRoomAir()->OpenWindow(uiWindow, false);
	cSmoke.Kill();
	cSources.Kill();
	cAir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What comes out of a window or a fan leaves anywhere in the part of it that's open, and nowhere else.
//
//////////////////////////////////////////////////////////////////////////
static void TestSmokeOverOpenings(CCity* pcCity, CCitySimulation* pcSimulation)
{
	CSmokeSources	cSources;
	SSmokeSource*	psSource;
	SCityWindow*	psWindow;
	SCityFan*		psFan;
	SFloat32Vec3	sFrom;
	float32			fAlong;		//Of its storey's wall, in game cells from the left, seen from outside,
	float32			fDown;		//and in storeys from the top.
	float32			fFloor;
	float32			afLeast[2];
	float32			afMost[2];
	float32			fFarthest;
	bool			abSides[CS_Max];
	size			uiStreet;
	size			ui;
	int32			iWrong;
	int32			iNarrow;
	int32			iWindows;
	int32			iFans;
	int32			iSide;
	uint32			i;

	cSources.Init(pcCity->GetGrid());
	uiStreet = cSources.NumSources();
	for (ui = 0; ui < uiStreet; ui++)
	{
		sFrom = cSources.GetSource(ui)->sSpread.GetAt((uint32)ui);
		AssertTrue(((sFrom.x == 0.0f) && (sFrom.y == 0.0f) && (sFrom.z == 0.0f)) || (cSources.GetSource(ui)->uiKind == SO_White));		//Only chimneys are wide.
	}
	cSources.AddRooms(pcSimulation->GetBehaviour());
	memset(abSides, 0, sizeof(abSides));
	iWrong = 0;
	iNarrow = 0;
	iWindows = 0;
	iFans = 0;
	for (ui = uiStreet; ui < cSources.NumSources(); ui++)
	{
		psSource = cSources.GetSource(ui);
		if (psSource->uiExit == RE_None)
		{
			continue;
		}
		psWindow = (psSource->uiExit == RE_Window) ? pcCity->GetWindows()->Get(psSource->uiWhich) : NULL;
		psFan = (psSource->uiExit == RE_Fan) ? pcCity->GetFans()->Get(psSource->uiWhich) : NULL;
		if ((psFan != NULL) && (psFan->uiKind != FN_Wall))
		{
			continue;
		}
		iSide = (psWindow != NULL) ? psWindow->uiSide : psFan->uiSide;
		fFloor = (pcCity->GetGrid()->GetBase(psSource->uiX, psSource->uiY) + psSource->uiLevel * PATTERN_SIZE) * FINE_CELL_METRES;
		afLeast[0] = afLeast[1] = 1.0f;
		afMost[0] = afMost[1] = 0.0f;
		fFarthest = 0.0f;
		for (i = 0; i < 200; i++)
		{
			sFrom = psSource->sSpread.GetAt(i * 7919);
			fAlong = ((iSide == CS_East) || (iSide == CS_West)) ? ((psSource->sPlace.y + sFrom.y) / CELL_METRES - psSource->uiY) : ((psSource->sPlace.x + sFrom.x) / CELL_METRES - psSource->uiX);
			fAlong = ((iSide == CS_East) || (iSide == CS_North)) ? (1.0f - fAlong) : fAlong;
			fDown = 1.0f - (psSource->sPlace.z + sFrom.z - fFloor) / (STOREY_HEIGHT * FINE_CELL_METRES);
			afLeast[0] = fminf(afLeast[0], fAlong);
			afMost[0] = fmaxf(afMost[0], fAlong);
			afLeast[1] = fminf(afLeast[1], fDown);
			afMost[1] = fmaxf(afMost[1], fDown);
			fFarthest = fmaxf(fFarthest, sFrom.Magnitude());
		}
		if (psWindow != NULL)
		{
			iWrong += ((afLeast[0] * GLASS_WIDTH >= psWindow->sOpen.uiLeft) && (afMost[0] * GLASS_WIDTH <= psWindow->sOpen.uiRight)) ? 0 : 1;
			iWrong += ((afLeast[1] * GLASS_HEIGHT >= psWindow->sOpen.uiTop) && (afMost[1] * GLASS_HEIGHT <= psWindow->sOpen.uiEnd)) ? 0 : 1;
			iNarrow += ((afMost[0] - afLeast[0]) * GLASS_WIDTH < 0.75f * (psWindow->sOpen.uiRight - psWindow->sOpen.uiLeft)) ? 1 : 0;
			iNarrow += ((afMost[1] - afLeast[1]) * GLASS_HEIGHT < 0.75f * (psWindow->sOpen.uiEnd - psWindow->sOpen.uiTop)) ? 1 : 0;
			iWindows++;
		}
		else
		{
			iWrong += ((fFarthest < 2.0f * FINE_CELL_METRES) && (afLeast[0] >= 0.25f) && (afMost[0] <= 0.75f)) ? 0 : 1;
			iNarrow += ((fFarthest < 1.2f * FINE_CELL_METRES) || (afMost[0] - afLeast[0] < 0.3f) || (afMost[1] - afLeast[1] < 0.15f)) ? 1 : 0;
			iFans++;
		}
		abSides[iSide] = true;
	}
	AssertInt(0, iWrong);
	AssertInt(0, iNarrow);
	AssertTrue(iWindows > 100);
	AssertTrue(iFans > 20);
	AssertTrue(abSides[CS_North] && abSides[CS_East] && abSides[CS_South] && abSides[CS_West]);

	iWrong = 0;
	for (i = 0; i < pcCity->GetWindows()->NumWindows(); i++)
	{
		psWindow = pcCity->GetWindows()->Get(i);
		if (psWindow->uiOpens == WN_Shut)
		{
			iWrong += ((psWindow->sOpen.uiLeft == psWindow->sOpen.uiRight) && (psWindow->sOpen.uiTop == psWindow->sOpen.uiEnd)) ? 0 : 1;
			continue;
		}
		iWrong += ((psWindow->sOpen.uiLeft < psWindow->sOpen.uiRight) && (psWindow->sOpen.uiRight <= GLASS_WIDTH) && (psWindow->sOpen.uiTop < psWindow->sOpen.uiEnd) && (psWindow->sOpen.uiEnd <= GLASS_HEIGHT)) ? 0 : 1;
		iWrong += ((psWindow->uiOpens == WN_Slides) && (psWindow->sOpen.uiRight > (GLASS_WIDTH * 3) / 4)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	cSources.Kill();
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
	CCity					cCity;
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;

	BeginTests();

	ObjectsInit();
	ImageChannelDescriptorInit();
	gcObjects.DisableValidation();
	AssertTrue(GetSmokeOf(SO_Wisp) < GetSmokeOf(SO_Wood) * 0.3f);
	AssertTrue(GetSmokeKind(SO_Wisp)->iLife * 2 < GetSmokeKind(SO_Wood)->iLife);
	cCity.Init();
	MakeCity(&cCity, 1, SMOKY_TOWN, SMOKY_TOWN);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 12 * 60, (size)SMOKY_PEOPLE);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, SMOKY_WIDTH, SMOKY_HEIGHT);
	TestSmokeOverOpenings(&cCity, &pSimulation);
	TestSmokeInRoom(&cCity, &pSimulation, &pArea);
	gcObjects.EnableValidation();
	pArea = NULL;
	pSimulation = NULL;
	cStore.Kill();
	cCity.Kill();
	ImageChannelDescriptorKill();
	ObjectsKill(false);

	TestStatistics();
}

