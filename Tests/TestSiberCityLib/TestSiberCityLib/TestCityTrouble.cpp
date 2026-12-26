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
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CitySights.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PersonReport.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


#define TROUBLE_THEFTS		40
#define TROUBLE_WAIT		(12 * 60)	//Minutes.
#define SIGHTS_MOST			500
#define TROUBLE_FAR			80			//Game cells: further than that and nobody tells the police of it.


/** The first police station's front door. **/
static SInt32Vec2 FindStation(CCityMaker* pcMaker)
{
	SCityLot*	psLot;
	size		ui;

	for (ui = 0; ui < pcMaker->mcRecords.NumLots(); ui++)
	{
		psLot = pcMaker->mcRecords.GetLot(ui);
		if (psLot->uiUse == LU_Police)
		{
			return SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY);
		}
	}
	return SInt32Vec2(-1, -1);
}


/** Somebody near the police station robs whom the city finds for them, and whoever sees it is near and is neither of them.  Returns how many
    tried. **/
static int32 RobSome(CCityBehaviour* pcPeople, SInt32Vec2 sStation)
{
	SWant		sWant;
	SInt32Vec2	sCell;
	SInt32Vec2	sOther;
	uint16		uiWho;
	uint16		uiFrom;
	uint16		uiWitness;
	int32		iThefts;
	int32		iWrong;

	iThefts = 0;
	iWrong = 0;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iThefts < TROUBLE_THEFTS); uiWho++)
	{
		if ((pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || pcPeople->IsHome(uiWho) || pcPeople->IsAsleep(uiWho) || pcPeople->IsWorking(uiWho))
		{
			continue;
		}
		sCell = GetPlaceCell(pcPeople->GetPlace(uiWho));
		if (abs(sCell.x - sStation.x) + abs(sCell.y - sStation.y) > TROUBLE_FAR)
		{
			continue;
		}
		uiFrom = pcPeople->FindVictim(uiWho);
		if (uiFrom == BEHAVIOUR_NONE)
		{
			continue;
		}
		uiWitness = pcPeople->FindWitness(uiWho, uiFrom);
		iWrong += ((uiWitness == uiWho) || (uiWitness == uiFrom)) ? 1 : 0;
		iWrong += ((uiFrom == uiWho) || (pcPeople->GetPerson(uiFrom)->uiHousehold == pcPeople->GetPerson(uiWho)->uiHousehold) || pcPeople->IsHome(uiFrom)) ? 1 : 0;
		sOther = GetPlaceCell(pcPeople->GetPlace(uiFrom));
		iWrong += ((abs(sCell.x - sOther.x) > 8) || (abs(sCell.y - sOther.y) > 8)) ? 1 : 0;
		sWant.Init(PTA_Steal, 200, ITEM_NONE, BL_Reaction, PDU_Chance, uiFrom);
		if (pcPeople->GetSteps()->BreakIn(pcPeople, uiWho, &sWant) && pcPeople->GetSteps()->Begin(pcPeople, uiWho, &sWant))
		{
			iThefts++;
		}
	}
	AssertInt(0, iWrong);
	return iThefts;
}


/** What's done is seen and told of, an officer goes after somebody, and they lie on a cell's bunk until they're let go. **/
static void TestCityThefts(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityHomes*				pcHomes;
	SPersonShown			sShown;
	CChars					szText;
	SInt32Vec2				sStation;
	SPlace					sPlace;
	SPlace					sCell;
	uint32					uiSpot;
	uint16					uiHeld;
	uint16					uiWho;
	uint8					uiMost;
	size					ui;
	int32					iMinute;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 14 * 60, 20000, 0);
	pcPeople = pSimulation->GetBehaviour();
	pcHomes = pSimulation->GetHomes();
	sStation = FindStation(pcMaker);
	AssertTrue(sStation.x >= 0);
	AssertTrue(RobSome(pcPeople, sStation) > 5);

	uiMost = 0;
	uiHeld = BEHAVIOUR_NONE;
	for (iMinute = 0; (iMinute < TROUBLE_WAIT) && (uiHeld == BEHAVIOUR_NONE); iMinute++)
	{
		if ((iMinute % 60 == 0) && (iMinute > 0))
		{
			RobSome(pcPeople, sStation);
		}
		for (i = 0; i < TICKS_IN_MINUTE; i++)
		{
			pSimulation->Tick();
		}
		uiMost = (pcPeople->NumCases() > uiMost) ? pcPeople->NumCases() : uiMost;
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			uiHeld = pcPeople->IsLockedUp(uiWho) ? uiWho : uiHeld;
		}
	}
	AssertTrue(uiMost > 0);
	AssertTrue(uiHeld != BEHAVIOUR_NONE);
	if (uiHeld != BEHAVIOUR_NONE)
	{
		sPlace = pcPeople->GetPlace(uiHeld);
		uiSpot = HOME_SPOTS_NONE;
		for (ui = 0; ui < pcHomes->NumSpots(); ui++)
		{
			uiSpot = ((pcHomes->GetSpot((uint32)ui)->uiAt == PAT_Cell) && pcHomes->GetSpot((uint32)ui)->sPlace.Is(sPlace)) ? (uint32)ui : uiSpot;
		}
		AssertTrue(uiSpot != HOME_SPOTS_NONE);
		AssertTrue(pcPeople->FindCell(uiHeld, &sCell));
		AssertFalse(sCell.Is(sPlace));
		AssertTrue(pcPeople->IsServed(uiHeld));
		AssertTrue(pcPeople->GetShown(uiHeld, &sShown));
		AssertInt(PO_Lying, sShown.ePose);
		AssertInt(pcHomes->GetSpot(uiSpot)->sBody.x, sShown.sPlace.x);
		szText.Init();
		pcPeople->Describe(&szText, uiHeld);
		AssertTrue(szText.Contains("held by the police"));
		AssertTrue(szText.Contains(", for robbing ") || szText.Contains(", for hitting "));
		szText.Kill();
	}
	pSimulation = NULL;
}


/** Of an evening there's something to see: whoever's there is there and doing it, trouble that's happening comes first, and nothing's gone to
    twice until all of it's been seen. **/
static void TestCitySights(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CCitySights					cSights;
	CArrayTemplate<SCitySight>	asAll;
	SCitySight					sFirst;
	SCitySight					sSight;
	SCitySight*					psSight;
	CChars						szText;
	size						ui;
	int32						iBest;
	int32						iWrong;
	int32						iKinds;
	int32						iAgain;
	int32						i;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 19 * 60);
	pcPeople = pSimulation->GetBehaviour();
	for (i = 0; i < 90 * SIMULATION_TICKS_IN_MINUTE; i++)
	{
		pSimulation->Tick();
	}

	asAll.Init();
	FindCitySights(pcPeople, &asAll);
	AssertTrue(asAll.NumElements() > 5);
	iBest = 0;
	iWrong = 0;
	iKinds = 0;
	for (ui = 0; ui < asAll.NumElements(); ui++)
	{
		psSight = asAll.Get(ui);
		iBest = Greater(iBest, psSight->iWorth);
		iKinds |= 1 << psSight->uiKind;
		iWrong += (GetPlaceStorey(psSight->sPlace) == CITY_PLACE_INSIDE) ? 1 : 0;
		if (psSight->uiKind < SG_Gathering)
		{
			iWrong += ((psSight->uiMany != 1) || (psSight->bComing != pcPeople->GetWalkers()->IsWalking(psSight->uiWho))) ? 1 : 0;
			continue;
		}
		iWrong += (psSight->uiMany < SIGHT_PEOPLE_LEAST) ? 1 : 0;
		iWrong += ((psSight->uiKind == SG_Platform) != (psSight->iRaised > 0)) ? 1 : 0;
		if ((psSight->uiKind != SG_BusQueue) && (psSight->uiKind != SG_Platform))
		{
			iWrong += (pcPeople->GetParts()->pcWays->GetRoomAt(psSight->sPlace) != pcPeople->GetParts()->pcWays->GetRoomAt(pcPeople->GetPlace(psSight->uiWho))) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue((iKinds & (iKinds - 1)) != 0);

	cSights.Init();
	AssertTrue(cSights.Next(pcPeople, &sFirst));
	AssertInt(iBest, sFirst.iWorth);
	iAgain = 0;
	for (i = 1; (i < SIGHTS_MOST) && (iAgain == 0); i++)
	{
		AssertTrue(cSights.Next(pcPeople, &sSight));
		iAgain = ((sSight.uiWhere == sFirst.uiWhere) && (sSight.uiKind == sFirst.uiKind)) ? i : 0;
	}
	AssertInt((int32)asAll.NumElements(), iAgain);
	cSights.Forget();
	AssertTrue(cSights.Next(pcPeople, &sSight));
	AssertTrue((sSight.uiWhere == sFirst.uiWhere) && (sSight.uiKind == sFirst.uiKind));
	cSights.Kill();
	asAll.Kill();

	szText.Init();
	sSight.uiKind = SG_Dancing;
	sSight.uiMany = 9;
	sSight.bComing = false;
	AppendCitySight(&szText, &sSight);
	AssertString("dancing, 9 people", szText.Text());
	szText.Kill();
	szText.Init();
	sSight.uiKind = SG_Theft;
	sSight.bComing = true;
	AppendCitySight(&szText, &sSight);
	AssertString("someone out to steal", szText.Text());
	szText.Kill();
	pSimulation = NULL;
}


/** The same way at a run takes about half as long. **/
static void TestCityRunning(CCityMaker* pcMaker)
{
	CFootPaths		cPaths;
	CIndoorWays		cWays;
	CCityRoutes		cRoutes;
	CCityWalkers	cWalkers;
	SCityLot*		psLot;
	SPlace			sFrom;
	SPlace			sTo;
	size			ui;
	int32			aiTicks[2];
	int32			iFound;
	int32			i;

	cPaths.Init();
	cPaths.Make(&pcMaker->mcLayout, &pcMaker->mcGrid);
	cWays.Init();
	cWays.Make(&pcMaker->mcGrid, &pcMaker->mcRooms, &cPaths);
	cRoutes.Init();
	cRoutes.Make(&pcMaker->mcGrid, &pcMaker->mcRooms, &cPaths, &cWays);
	cWalkers.Init();
	cWalkers.Make(&cPaths, &cWays, &cRoutes, NULL, 1, 1);

	iFound = 0;
	for (ui = 0; (ui < pcMaker->mcRecords.NumLots()) && (iFound < 2); ui++)
	{
		psLot = pcMaker->mcRecords.GetLot(ui);
		if (cPaths.IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			sFrom = (iFound == 0) ? MakeCityPlace(SInt32Vec2(psLot->uiDoorX * PATTERN_SIZE + 4, psLot->uiDoorY * PATTERN_SIZE + 4), 0) : sFrom;
			sTo = MakeCityPlace(SInt32Vec2(psLot->uiDoorX * PATTERN_SIZE + 4, psLot->uiDoorY * PATTERN_SIZE + 4), 0);
			iFound++;
		}
	}
	AssertInt(2, iFound);
	for (i = 0; i < 2; i++)
	{
		aiTicks[i] = 0;
		cWalkers.SetRunning(0, i == 1);
		cWalkers.Start(0, sFrom, sTo);
		while ((aiTicks[i] < 100000) && !cWalkers.Advance(0, 1))
		{
			aiTicks[i]++;
		}
		AssertInt(GetPlaceCell(sTo).x, GetPlaceCell(cWalkers.GetPlace(0)).x);
		AssertInt(GetPlaceCell(sTo).y, GetPlaceCell(cWalkers.GetPlace(0)).y);
		cWalkers.Stop(0);
	}
	AssertTrue(aiTicks[0] > 20);
	AssertTrue((aiTicks[1] * 2 <= aiTicks[0] + 4) && (aiTicks[1] * 5 >= aiTicks[0] * 2));

	cWalkers.Kill();
	cRoutes.Kill();
	cWays.Kill();
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityTrouble(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(2, 192, 160);

	TestCityRunning(&cMaker);
	TestCityThefts(&cMaker);
	TestCitySights(&cMaker);

	cMaker.Kill();
	ObjectsKill(false);
	TestStatistics();
}
