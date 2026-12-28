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
#include "SiberCityLib/Props.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"


#define PRISON_CELLS_LEAST	20
#define PRISON_WALL_LEAST	50		//Game cells of it.
#define PRISON_PEOPLE		300
#define PRISON_LOOKS		200		//Places along a step that are looked at.


//How many of each thing that only a prison has there are.
struct STestPrison
{
	int32		iWall;
	int32		iTowers;
	int32		iCabins;
	int32		iGates;
	int32		iSigns;
	SInt32Vec2	sGate;		//Its way through.
};


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE if there's none, and it's wrong if there's more than one.
//
//////////////////////////////////////////////////////////////////////////
static size FindPrison(CCityMaker* pcMaker)
{
	size	ui;
	size	uiPrison;

	uiPrison = CITY_NONE;
	for (ui = 0; ui < pcMaker->mcLayout.GetLots()->NumElements(); ui++)
	{
		if (pcMaker->mcLayout.GetLots()->Get(ui)->eUse == LU_Prison)
		{
			AssertTrue(uiPrison == CITY_NONE);
			uiPrison = ui;
		}
	}
	return uiPrison;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void CountPrisonProps(CCityMaker* pcMaker, STestPrison* psDest)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		x;
	int32		y;

	memset(psDest, 0, sizeof(STestPrison));
	for (y = 0; y < pcMaker->mcGrid.GetDepth(); y++)
	{
		for (x = 0; x < pcMaker->mcGrid.GetWidth(); x++)
		{
			for (uiProps = pcMaker->mcGrid.GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				psDest->iWall += (psProp->uiProp == PR_PrisonWall) ? 1 : 0;
				psDest->iTowers += (psProp->uiProp == PR_PrisonTower) ? 1 : 0;
				psDest->iCabins += (psProp->uiProp == PR_PrisonCabin) ? 1 : 0;
				psDest->iSigns += (psProp->uiProp == PR_PrisonSign) ? 1 : 0;
				if (psProp->uiProp == PR_PrisonGate)
				{
					psDest->iGates++;
					psDest->sGate.Init(x, y);
				}
				psProp++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's a wall round it with a tower at each corner, and one gate, with a sign.
//
//////////////////////////////////////////////////////////////////////////
static void TestPrisonWall(CCityMaker* pcMaker, size uiPrison, STestPrison* psPrison)
{
	CInt32Rect*	pcRect;

	pcRect = &pcMaker->mcLayout.GetLots()->Get(uiPrison)->cRect;
	AssertTrue(psPrison->iWall > PRISON_WALL_LEAST);
	AssertInt(4, psPrison->iTowers);
	AssertInt(4, psPrison->iCabins);
	AssertInt(1, psPrison->iGates);
	AssertInt(1, psPrison->iSigns);
	AssertTrue((psPrison->sGate.x >= pcRect->GetLeft()) && (psPrison->sGate.x < pcRect->GetRight()));
	AssertTrue((psPrison->sGate.y >= pcRect->GetTop()) && (psPrison->sGate.y < pcRect->GetBottom()));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPrisonRooms(CCityMaker* pcMaker, size uiPrison)
{
	SCityRoom*	psRoom;
	size		ui;
	int32		aiKinds[RK_Max];

	memset(aiKinds, 0, sizeof(aiKinds));
	for (ui = 0; ui < pcMaker->mcRooms.NumRooms(); ui++)
	{
		psRoom = pcMaker->mcRooms.GetRoom(ui);
		aiKinds[psRoom->uiKind] += (psRoom->uiLot == uiPrison) ? 1 : 0;
	}
	AssertTrue(aiKinds[RK_PrisonCell] >= PRISON_CELLS_LEAST);
	AssertTrue(aiKinds[RK_Canteen] > 0);
	AssertTrue(aiKinds[RK_Workshop] > 0);
	AssertTrue(aiKinds[RK_Visiting] > 0);
	AssertTrue(aiKinds[RK_Toilets] > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to stand in a room, or false.
//
//////////////////////////////////////////////////////////////////////////
static bool FindFloor(STestCity* psCity, SCityRoom* psRoom, SPlace* psDest)
{
	SInt32Vec2	sStand;

	for (sStand.y = psRoom->uiY * PATTERN_SIZE; sStand.y < (psRoom->uiY + psRoom->uiDepth) * PATTERN_SIZE; sStand.y++)
	{
		for (sStand.x = psRoom->uiX * PATTERN_SIZE; sStand.x < (psRoom->uiX + psRoom->uiWidth) * PATTERN_SIZE; sStand.x++)
		{
			*psDest = MakeCityPlace(sStand, psRoom->uiStorey);
			if (psCity->cWays.CanStand(*psDest))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a way over a lot's ground storey goes over a game cell.  Its steps are straight and may be long.
//
//////////////////////////////////////////////////////////////////////////
static bool IsThroughCell(CArrayTemplate<SIndoorStep>* pasSteps, SPlace sFrom, SInt32Vec2 sCell)
{
	SInt32Vec2	sLast;
	SInt32Vec2	sNext;
	SInt32Vec2	sAt;
	size		ui;
	int32		i;

	sLast = GetPlaceFine(sFrom);
	for (ui = 0; (ui < pasSteps->NumElements()) && !pasSteps->Get(ui)->bLift && (pasSteps->Get(ui)->iStorey == 0); ui++)
	{
		sNext = pasSteps->Get(ui)->sPlace;
		for (i = 0; i <= PRISON_LOOKS; i++)
		{
			sAt.Init(sLast.x + (sNext.x - sLast.x) * i / PRISON_LOOKS, sLast.y + (sNext.y - sLast.y) * i / PRISON_LOOKS);
			if ((sAt.x / PATTERN_SIZE == sCell.x) && (sAt.y / PATTERN_SIZE == sCell.y))
			{
				return true;
			}
		}
		sLast = sNext;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of its cells can be come to from the street, and by the gate.
//
//////////////////////////////////////////////////////////////////////////
static void TestPrisonWayIn(STestCity* psCity, size uiPrison, SInt32Vec2 sGate)
{
	CArrayTemplate<SRouteLeg>		asRoute;
	CArrayTemplate<SIndoorStep>		asSteps;
	CArrayTemplate<SInt32Vec2>		asWay;
	SCityRoom*						psRoom;
	SRouteLeg*						psLeg;
	SPlace							sFrom;
	SPlace							sTo;
	size							uiRoom;
	size							uiLeg;
	int32							iTried;
	int32							iNoWay;
	int32							iByGate;
	bool							bGate;

	asRoute.Init();
	asSteps.Init();
	asWay.Init();
	iTried = 0;
	iNoWay = 0;
	iByGate = 0;
	sFrom = GetStreetPlace(SInt32Vec2(psCity->cMaker.mcBuses.GetStop(0)->uiX, psCity->cMaker.mcBuses.GetStop(0)->uiY));
	for (uiRoom = 0; uiRoom < psCity->cMaker.mcRooms.NumRooms(); uiRoom++)
	{
		psRoom = psCity->cMaker.mcRooms.GetRoom(uiRoom);
		if ((psRoom->uiLot != uiPrison) || (psRoom->uiKind != RK_PrisonCell) || !FindFloor(psCity, psRoom, &sTo))
		{
			continue;
		}
		iTried++;
		psCity->cRoutes.Plan(&asRoute, sFrom, sTo);
		iNoWay += asRoute.IsEmpty() ? 1 : 0;
		bGate = false;
		for (uiLeg = 0; uiLeg < asRoute.NumElements(); uiLeg++)
		{
			psLeg = asRoute.Get(uiLeg);
			if (psLeg->uiKind == RL_Indoors)
			{
				iNoWay += psCity->cWays.FindWay(&asSteps, psLeg->sFrom, psLeg->sTo) ? 0 : 1;
				bGate = bGate || IsThroughCell(&asSteps, psLeg->sFrom, sGate);
			}
			else if (psLeg->uiKind == RL_Street)
			{
				iNoWay += psCity->cPaths.FindWay(&asWay, GetPlaceCell(psLeg->sFrom), GetPlaceCell(psLeg->sTo)) ? 0 : 1;
			}
		}
		iByGate += bGate ? 1 : 0;
	}
	AssertTrue(iTried > PRISON_CELLS_LEAST / 2);
	AssertInt(0, iNoWay);
	AssertInt(iTried, iByGate);
	asWay.Kill();
	asSteps.Kill();
	asRoute.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody lives there or has work there.
//
//////////////////////////////////////////////////////////////////////////
static void TestPrisonEmpty(CCityMaker* pcMaker, size uiPrison)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SLayoutLot*				psPrison;
	SInt32Vec2				sCell;
	uint16					ui;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 12 * 60, PRISON_PEOPLE, 0);
	pcPeople = pSimulation->GetBehaviour();
	psPrison = pcMaker->mcLayout.GetLots()->Get(uiPrison);
	iWrong = 0;
	for (ui = 0; ui < pcPeople->NumPosts(); ui++)
	{
		sCell = GetPlaceCell(pcPeople->GetPost(ui)->sPlace);
		iWrong += (pcMaker->mcLayout.GetLotAt(sCell.x, sCell.y) == psPrison) ? 1 : 0;
	}
	for (ui = 0; ui < pcPeople->NumWhos(); ui++)
	{
		sCell = GetPlaceCell(pcPeople->GetCreature(ui)->sHome);
		iWrong += (pcMaker->mcLayout.GetLotAt(sCell.x, sCell.y) == psPrison) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Only a big city has one.
//
//////////////////////////////////////////////////////////////////////////
void TestCityPrison(void)
{
	STestCity	sCity;
	STestPrison	sPrison;
	size		uiPrison;

	BeginTests();
	ObjectsInit();

	InitTestCity(&sCity, 1, 192, 160);
	AssertTrue(FindPrison(&sCity.cMaker) == CITY_NONE);
	CountPrisonProps(&sCity.cMaker, &sPrison);
	AssertInt(0, sPrison.iWall + sPrison.iTowers + sPrison.iGates + sPrison.iSigns);
	KillTestCity(&sCity);

	InitTestCity(&sCity, 1, 384, 384);
	uiPrison = FindPrison(&sCity.cMaker);
	AssertTrue(uiPrison != CITY_NONE);
	CountPrisonProps(&sCity.cMaker, &sPrison);
	TestPrisonWall(&sCity.cMaker, uiPrison, &sPrison);
	TestPrisonRooms(&sCity.cMaker, uiPrison);
	TestPrisonWayIn(&sCity, uiPrison, sPrison.sGate);
	TestPrisonEmpty(&sCity.cMaker, uiPrison);
	KillTestCity(&sCity);

	ObjectsKill(false);
	TestStatistics();
}

