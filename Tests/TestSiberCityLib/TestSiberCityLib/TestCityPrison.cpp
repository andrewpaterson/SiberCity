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
#define PRISON_LOOKS		200		//Places along a step that are looked at.
#define PRISON_TOWN			1500
#define PRISON_THREADS		4
#define PRISON_STARTS		(7 * 60 + 30)
#define PRISON_SHUT			(16 * 60 + 17)	//To visitors.
#define PRISON_HELD			14
#define PRISON_NEAR			240		//Minutes.
#define PRISON_SMALL_CELL	9		//Game cells that one with a single bunk has at most.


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


//What those who are held there do in a day, in minutes of all of them.
struct STestHeld
{
	int32	iMinutes;
	int32	iOutside;		//Not in its grounds.
	int32	iGoing;
	int32	iAsleep;		//In a bunk,
	int32	iAte;			//at a table,
	int32	iYard;			//by something in the yard,
	int32	iTalked;		//or at the glass with a visitor.
	int32	iLate;			//Visitors who are still at it when there are none to be.
};


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE if there's none, and it's wrong if there's more than one.
//
//////////////////////////////////////////////////////////////////////////
static size FindPrison(CCity* pcCity)
{
	size	ui;
	size	uiPrison;

	uiPrison = CITY_NONE;
	for (ui = 0; ui < pcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		if (pcCity->GetLayout()->GetLots()->Get(ui)->eUse == LU_Prison)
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
static void CountPrisonProps(CCity* pcCity, STestPrison* psDest)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		x;
	int32		y;

	memset(psDest, 0, sizeof(STestPrison));
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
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
static void TestPrisonWall(CCity* pcCity, size uiPrison, STestPrison* psPrison)
{
	CInt32Rect*	pcRect;

	pcRect = &pcCity->GetLayout()->GetLots()->Get(uiPrison)->cRect;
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
// How many of a prop, of any design, stand in a room.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountInRoom(CCity* pcCity, size uiRoom, uint16 uiProp)
{
	SCityRoom*	psRoom;
	SCityProp*	psProp;
	size		uiProps;
	int32		iCount;
	int32		x;
	int32		y;

	psRoom = pcCity->GetRooms()->GetRoom(uiRoom);
	iCount = 0;
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			for (uiProps = (pcCity->GetRooms()->GetCell(x, y, psRoom->uiStorey)->uiRoom == uiRoom) ? pcCity->GetGrid()->GetProps(x, y, &psProp) : 0; uiProps > 0; uiProps--, psProp++)
			{
				iCount += ((GetPlainProp(psProp->uiProp) == uiProp) && (psProp->uiLevel == pcCity->GetGrid()->GetGroundLevel(x, y) + psRoom->uiStorey * LEVELS_IN_STOREY)) ? 1 : 0;
			}
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// It has what a prison has to have.  Its cells are small, with a bunk each, but for those on the ground, which go as far back from the
// corridor as the rooms beside them: a cell that's big is shared, and has a bunk for every five game cells of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestPrisonRooms(CCity* pcCity, size uiPrison)
{
	SCityRoom*	psRoom;
	size		ui;
	int32		aiKinds[RK_Max];
	int32		iBunks;
	int32		iSmall;			//Cells with one bunk,
	int32		iShared;		//and with more.
	int32		iBare;			//With none.
	int32		iBigAlone;		//Big ones with one bunk.
	int32		iBigUpstairs;	//Over the ground, where every storey is all cells.

	memset(aiKinds, 0, sizeof(aiKinds));
	iSmall = 0;
	iShared = 0;
	iBare = 0;
	iBigAlone = 0;
	iBigUpstairs = 0;
	for (ui = 0; ui < pcCity->GetRooms()->NumRooms(); ui++)
	{
		psRoom = pcCity->GetRooms()->GetRoom(ui);
		aiKinds[psRoom->uiKind] += (psRoom->uiLot == uiPrison) ? 1 : 0;
		if ((psRoom->uiLot == uiPrison) && (psRoom->uiKind == RK_PrisonCell) && (psRoom->uiCells > 0))
		{
			iBunks = CountInRoom(pcCity, ui, PR_PrisonBunk);
			iBare += (iBunks == 0) ? 1 : 0;
			iSmall += (iBunks == 1) ? 1 : 0;
			iShared += (iBunks > 1) ? 1 : 0;
			iBigAlone += ((iBunks == 1) && (psRoom->uiCells > PRISON_SMALL_CELL)) ? 1 : 0;
			iBigUpstairs += ((psRoom->uiStorey > 0) && (psRoom->uiCells > PRISON_SMALL_CELL)) ? 1 : 0;
		}
	}
	gcLogger.Info2("Of the prison's cells ", IntToString(iSmall), " have one bunk and ", IntToString(iShared), " are shared; ", IntToString(iBigAlone), " big ones have only one, and ", IntToString(iBigUpstairs), " over the ground are big", NULL);
	AssertInt(0, iBare);
	AssertTrue(iShared > 0);
	AssertTrue(iSmall > iShared);
	AssertTrue(iBigAlone * 10 <= iShared);
	AssertTrue(iBigUpstairs * 10 <= iSmall);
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
			if (psCity->cWays.GetFloors()->CanStand(*psDest))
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
	sFrom = GetStreetPlace(SInt32Vec2(psCity->cCity.GetBuses()->GetStop(0)->uiX, psCity->cCity.GetBuses()->GetStop(0)->uiY));
	for (uiRoom = 0; uiRoom < psCity->cCity.GetRooms()->NumRooms(); uiRoom++)
	{
		psRoom = psCity->cCity.GetRooms()->GetRoom(uiRoom);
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
// Nobody lives there.  Warders work there by day and by night, and a cook.
//
//////////////////////////////////////////////////////////////////////////
static void TestPrisonStaff(CCity* pcCity, size uiPrison)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SLayoutLot*				psPrison;
	SInt32Vec2				sCell;
	uint16					ui;
	int32					iWarders;
	int32					iOthers;
	int32					iLive;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, PRISON_TOWN, 0);
	pcPeople = pSimulation->GetBehaviour();
	psPrison = pcCity->GetLayout()->GetLots()->Get(uiPrison);
	iWarders = 0;
	iOthers = 0;
	iLive = 0;
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		sCell = GetPlaceCell(pcPeople->GetWork()->Get(ui)->sPlace);
		if (pcCity->GetLayout()->GetLotAt(sCell.x, sCell.y) == psPrison)
		{
			iWarders += (pcPeople->GetWork()->Get(ui)->uiDress == PDR_Warder) ? 1 : 0;
			iOthers += (pcPeople->GetWork()->Get(ui)->uiDress != PDR_Warder) ? 1 : 0;
		}
	}
	for (ui = 0; ui < pcPeople->NumWhos(); ui++)
	{
		sCell = GetPlaceCell(pcPeople->GetCreature(ui)->sHome);
		iLive += (pcCity->GetLayout()->GetLotAt(sCell.x, sCell.y) == psPrison) ? 1 : 0;
	}
	AssertTrue(iWarders >= 4);
	AssertTrue(iWarders <= 12);
	AssertTrue(iOthers > 0);
	AssertInt(0, iLive);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of the grown are put in it, each with a bunk that nobody else has.  Returns how many.
//
//////////////////////////////////////////////////////////////////////////
static int32 PutInPrison(CCitySimulation* pcSimulation, uint16* puiWhos)
{
	CCityBehaviour*	pcPeople;
	SInt32Vec2		sFine;
	SCase	sCase;
	uint16	uiWho;
	int32	iIn;
	int32	i;

	pcPeople = pcSimulation->GetBehaviour();
	iIn = 0;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iIn < PRISON_HELD); uiWho++)
	{
		memset(&sCase, 0, sizeof(SCase));
		sCase.uiWho = uiWho;
		sCase.uiKind = CK_Burglary;
		sCase.uiDays = 5;
		if (pcPeople->IsGoing(uiWho) || ((pcPeople->GetSteps()->GetStep(uiWho) != NULL) && (pcPeople->GetSteps()->GetStep(uiWho)->uiAt != AT_Here)) || pcPeople->GetWalkers()->IsWalking(uiWho) || (pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (pcPeople->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || !pcPeople->GetPrison()->MayGo(uiWho) || !pcPeople->GetCases()->FindCell(uiWho, &sCase.sPlace, true) ||
			(pcPeople->GetDistance(uiWho, pcPeople->GetCreature(uiWho)->sHome, sCase.sPlace) > PRISON_NEAR))		//So that those they live with could come.  Whoever's on the toilet, in bed or in a seat would go on with that where they were.
		{
			continue;
		}
		for (i = 0; i < iIn; i++)
		{
			AssertFalse(pcPeople->GetPrison()->Find(puiWhos[i])->sBunk.Is(sCase.sPlace));
		}
		sFine = GetPlaceFine(sCase.sPlace);
		pcPeople->GetWalkers()->Stop(uiWho);
		pcPeople->GetWalkers()->StandAt(uiWho, GetFineMiddle(sFine, pcSimulation->GetWays()->GetFloorHeight(sFine, GetPlaceStorey(sCase.sPlace))), GetPlaceStorey(sCase.sPlace));
		pcPeople->GetStanding()->Leave(uiWho);
		pcPeople->SetPlace(uiWho, sCase.sPlace);
		pcPeople->GetPrison()->GoInside(&sCase);
		pcPeople->GetPrison()->Find(uiWho)->uiVisited = (uint16)(pcPeople->GetDay() - 5);	//So that somebody may come today.
		puiWhos[iIn] = uiWho;
		iIn++;
	}
	return iIn;
}


//////////////////////////////////////////////////////////////////////////
//
// A day of theirs, looked at each minute.
//
//////////////////////////////////////////////////////////////////////////
static void WatchPrisoners(CCitySimulation* pcSimulation, CCity* pcCity, SLayoutLot* psPrison, uint16* puiWhos, int32 iIn, STestHeld* psSeen)
{
	CCityBehaviour*	pcPeople;
	SInt32Vec2		sCell;
	SRoomSpot*		psSpot;
	uint32			uiSpot;
	uint16			uiTask;
	uint16			uiVisitor;
	uint16			uiWho;
	int32			iMinute;
	int32			i;

	pcPeople = pcSimulation->GetBehaviour();
	for (iMinute = 0; iMinute < MINUTES_IN_DAY; iMinute++)
	{
		TickMinutes(pcSimulation, 1);
		for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iMinute > PRISON_SHUT - PRISON_STARTS); uiWho++)
		{
			psSeen->iLate += (pcPeople->GetTaskOf(uiWho) == PTA_VisitPrison) ? 1 : 0;
		}
		for (i = 0; i < iIn; i++)
		{
			sCell = GetPlaceCell(pcPeople->GetPlace(puiWhos[i]));
			psSeen->iOutside += (pcCity->GetLayout()->GetLotAt(sCell.x, sCell.y) != psPrison) ? 1 : 0;
			uiTask = pcPeople->GetTaskOf(puiWhos[i]);
			uiSpot = pcPeople->IsGoing(puiWhos[i]) ? HOME_SPOTS_NONE : pcPeople->GetSpots()->FindOf(puiWhos[i]);
			psSpot = (uiSpot != HOME_SPOTS_NONE) ? pcPeople->GetSpot(uiSpot) : NULL;
			psSeen->iMinutes++;
			psSeen->iGoing += pcPeople->IsGoing(puiWhos[i]) ? 1 : 0;
			if (psSpot == NULL)
			{
				continue;
			}
			psSeen->iAsleep += ((uiTask == PTA_PrisonSleep) && (psSpot->uiProp == PR_PrisonBunk)) ? 1 : 0;
			psSeen->iAte += ((uiTask == PTA_PrisonEat) && ((psSpot->uiProp == PR_CanteenTable) || (psSpot->uiProp == PR_CanteenTable + 1))) ? 1 : 0;
			psSeen->iYard += ((uiTask == PTA_PrisonYard) && ((psSpot->uiProp == PR_WeightsBench) || (psSpot->uiProp == PR_HoldingBench))) ? 1 : 0;
			uiVisitor = pcPeople->GetPrison()->Find(puiWhos[i])->uiVisitor;	//Who may have gone a moment before they get up.
			psSeen->iTalked += ((uiTask == PTA_PrisonVisited) && (psSpot->uiProp == PR_VisitingBooth) && (psSpot->uiUse == SU_Behind) && (uiVisitor != BEHAVIOUR_NONE) && (pcPeople->GetTaskOf(uiVisitor) == PTA_VisitPrison)) ? 1 : 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They sleep in their bunks, eat at its tables, are out in its yard, and talk through the glass with whoever comes.  They never leave it.
//
//////////////////////////////////////////////////////////////////////////
static void TestLifeInPrison(CCity* pcCity, size uiPrison)
{
	Ptr<CCitySimulation>	pSimulation;
	STestHeld				sSeen;
	uint16					auiWhos[PRISON_HELD];
	int32					iIn;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, PRISON_STARTS, (size)PRISON_TOWN, (size)0, PRISON_THREADS);
	iIn = PutInPrison(&pSimulation, auiWhos);
	AssertInt(PRISON_HELD, iIn);
	memset(&sSeen, 0, sizeof(STestHeld));
	WatchPrisoners(&pSimulation, pcCity, pcCity->GetLayout()->GetLots()->Get(uiPrison), auiWhos, iIn, &sSeen);
	gcLogger.Info2("In a day each of ", IntToString(iIn), " in prison slept ", IntToString(sSeen.iAsleep / iIn), " minutes, ate ", IntToString(sSeen.iAte / iIn), ", was in the yard ", IntToString(sSeen.iYard / iIn), ", walked ", IntToString(sSeen.iGoing / iIn), ", and all of them had visitors for ", IntToString(sSeen.iTalked), NULL);
	AssertInt(iIn * MINUTES_IN_DAY, sSeen.iMinutes);
	AssertInt(0, sSeen.iOutside);
	AssertTrue(sSeen.iAsleep / iIn > 7 * 60);
	AssertTrue(sSeen.iAte / iIn > 40);
	AssertTrue(sSeen.iYard / iIn > 50);
	AssertTrue(sSeen.iTalked > 20);
	AssertInt(0, sSeen.iLate);
	AssertTrue(sSeen.iGoing / iIn < 360);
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
	AssertTrue(FindPrison(&sCity.cCity) == CITY_NONE);
	CountPrisonProps(&sCity.cCity, &sPrison);
	AssertInt(0, sPrison.iWall + sPrison.iTowers + sPrison.iGates + sPrison.iSigns);
	KillTestCity(&sCity);

	InitTestCity(&sCity, 1, 384, 384);
	uiPrison = FindPrison(&sCity.cCity);
	AssertTrue(uiPrison != CITY_NONE);
	CountPrisonProps(&sCity.cCity, &sPrison);
	TestPrisonWall(&sCity.cCity, uiPrison, &sPrison);
	TestPrisonRooms(&sCity.cCity, uiPrison);
	TestPrisonWayIn(&sCity, uiPrison, sPrison.sGate);
	TestPrisonStaff(&sCity.cCity, uiPrison);
	TestLifeInPrison(&sCity.cCity, uiPrison);
	KillTestCity(&sCity);

	ObjectsKill(false);
	TestStatistics();
}

