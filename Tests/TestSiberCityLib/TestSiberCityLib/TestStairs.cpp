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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/PeopleShown.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_STAIR_PEOPLE	4000
#define TEST_STAIR_TICKS	2400
#define TEST_STAIR_SHOWN_TICKS	20		//Until another part of the city is shown,
#define TEST_STAIR_SHOWN_FAR	24		//as far as this from its middle, in game cells.
#define TEST_RAIL_LEAST		3		//Fine cells over a floor that a railing's at least as high as.


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a banister, a railing or a wall in a fine cell.
//
//////////////////////////////////////////////////////////////////////////
static bool IsRail(CCityGrid* pcGrid, int32 x, int32 y, int32 z)
{
	uint16	uiKind;

	uiKind = pcGrid->GetKind(x, y, z);
	return (uiKind == FK_Banister) || (uiKind == FK_NewelPost) || (uiKind == FK_LandingRailing) || ((GetFineKind(uiKind)->uiFlags & KIND_INSIDE) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there is one along a side of a flight for as high as somebody's knee, or a fine cell in from it, where the banister is beside a
// wall.  A storey can have a wall there that the one under it hasn't, so it's looked for at each height.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSideRailed(CCityGrid* pcGrid, SRoomCore* psCore, int32 iSide, int32 iAlong, int32 z)
{
	bool	bRail;
	int32	iHigh;
	int32	i;
	int32	x;
	int32	y;

	for (iHigh = 0; iHigh < TEST_RAIL_LEAST; iHigh++)
	{
		bRail = false;
		for (i = 0; i < 2; i++)
		{
			x = psCore->sStair.x * PATTERN_SIZE + ((psCore->eStairSide == CS_East) ? PATTERN_SIZE - 1 - iAlong : ((iSide == 0) ? i : PATTERN_SIZE - 1 - i));
			y = psCore->sStair.y * PATTERN_SIZE + ((psCore->eStairSide == CS_South) ? PATTERN_SIZE - 1 - iAlong : ((iSide == 0) ? i : PATTERN_SIZE - 1 - i));
			bRail |= IsRail(pcGrid, x, y, z + iHigh);
		}
		if (!bRail)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every flight goes up away from whoever's looking.  Both of its sides have a banister up them, or are along a wall, and so are those of
// the hole it comes up in, that has a railing at its far end too where no flight goes on up.
//
//////////////////////////////////////////////////////////////////////////
static void TestStairsRailed(CCity* pcCity)
{
	SRoomCore*	psCore;
	SInt32Vec2	sUp;
	size		ui;
	int32		iFlights;
	int32		iTowards;
	int32		iOpen;		//Places with nothing to hold on to.
	int32		iFloor;
	int32		iStorey;
	int32		iSide;
	int32		i;
	int32		x;
	int32		y;

	iFlights = 0;
	iTowards = 0;
	iOpen = 0;
	for (ui = 0; ui < pcCity->GetRooms()->NumCores(); ui++)
	{
		psCore = pcCity->GetRooms()->GetCore(ui);
		sUp = GetSideStep(GetOppositeSide(psCore->eStairSide));
		iTowards += ((sUp.x > 0) || (sUp.y > 0)) ? 1 : 0;
		for (iStorey = 0; !psCore->bShared && (iStorey < psCore->iStoreys); iStorey++)
		{
			iFlights++;
			iFloor = pcCity->GetGrid()->GetStoreyHeight(psCore->sStair.x, psCore->sStair.y, iStorey) + PROP_FOOT;
			for (i = 0; i < 2 * PATTERN_SIZE; i++)
			{
				for (iSide = 0; iSide < 2; iSide++)
				{
					iOpen += ((iStorey < psCore->iStoreys - 1) && !IsSideRailed(pcCity->GetGrid(), psCore, iSide, i, iFloor + i)) ? 1 : 0;
					iOpen += ((iStorey == psCore->iStoreys - 1) && (iStorey > 0) && !IsSideRailed(pcCity->GetGrid(), psCore, iSide, i, iFloor)) ? 1 : 0;
				}
			}
			for (i = 0; (iStorey == psCore->iStoreys - 1) && (iStorey > 0) && (i < PATTERN_SIZE); i++)
			{
				x = psCore->sStair.x * PATTERN_SIZE + ((sUp.x != 0) ? PATTERN_SIZE - 1 : i);
				y = psCore->sStair.y * PATTERN_SIZE + ((sUp.y != 0) ? PATTERN_SIZE - 1 : i);
				iOpen += IsRail(pcCity->GetGrid(), x, y, iFloor) ? 0 : 1;
			}
		}
	}
	AssertTrue(iFlights > 100);
	AssertInt(0, iTowards);
	AssertInt(0, iOpen);
}


//////////////////////////////////////////////////////////////////////////
//
// The fine cell at a side of a flight that a kind is in, 0 or 1 in from it, or -1 if it's in neither.
//
//////////////////////////////////////////////////////////////////////////
static int32 FindAcross(CCityGrid* pcGrid, SRoomCore* psCore, int32 iSide, int32 iAlong, int32 z, uint16 uiKind)
{
	int32	i;
	int32	x;
	int32	y;

	for (i = 0; i < 2; i++)
	{
		x = psCore->sStair.x * PATTERN_SIZE + ((psCore->eStairSide == CS_East) ? PATTERN_SIZE - 1 - iAlong : ((iSide == 0) ? i : PATTERN_SIZE - 1 - i));
		y = psCore->sStair.y * PATTERN_SIZE + ((psCore->eStairSide == CS_South) ? PATTERN_SIZE - 1 - iAlong : ((iSide == 0) ? i : PATTERN_SIZE - 1 - i));
		if (pcGrid->GetKind(x, y, z) == uiKind)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A post is at the foot of every flight and at its head, on both sides, and the banisters and the railings that meet at it are in a line.
//
//////////////////////////////////////////////////////////////////////////
static void TestStairPosts(CCity* pcCity)
{
	CCityGrid*	pcGrid;
	SRoomCore*	psCore;
	size		ui;
	int32		iPosts;
	int32		iMissing;
	int32		iAside;		//From the line of the post.
	int32		iFloor;
	int32		iStorey;
	int32		iSide;
	int32		iFoot;
	int32		iHead;

	pcGrid = pcCity->GetGrid();
	iPosts = 0;
	iMissing = 0;
	iAside = 0;
	for (ui = 0; ui < pcCity->GetRooms()->NumCores(); ui++)
	{
		psCore = pcCity->GetRooms()->GetCore(ui);
		for (iStorey = 0; !psCore->bShared && (iStorey < psCore->iStoreys - 1); iStorey++)
		{
			iFloor = pcGrid->GetStoreyHeight(psCore->sStair.x, psCore->sStair.y, iStorey) + PROP_FOOT;
			for (iSide = 0; iSide < 2; iSide++)
			{
				iFoot = FindAcross(pcGrid, psCore, iSide, 0, iFloor, FK_NewelPost);
				iHead = FindAcross(pcGrid, psCore, iSide, 2 * PATTERN_SIZE - 1, iFloor + LEVELS_IN_STOREY * PATTERN_SIZE, FK_NewelPost);
				iPosts += 2;
				iMissing += ((iFoot == -1) ? 1 : 0) + ((iHead == -1) ? 1 : 0);
				iAside += (FindAcross(pcGrid, psCore, iSide, 1, iFloor + 3, FK_Banister) != iFoot) ? 1 : 0;
				iAside += ((iStorey == psCore->iStoreys - 2) && (FindAcross(pcGrid, psCore, iSide, PATTERN_SIZE, iFloor + LEVELS_IN_STOREY * PATTERN_SIZE, FK_LandingRailing) != iHead)) ? 1 : 0;
			}
		}
	}
	AssertTrue(iPosts > 400);
	AssertInt(0, iMissing);
	AssertInt(0, iAside);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's on a flight is seen on the storey that it goes up from, on every step of it whichever way they go, and changes to the next
// only when they're off it at the top.
//
//////////////////////////////////////////////////////////////////////////
static void TestStairsClimbed(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CArrayTemplate<int16>	aiStoreys;		//Each person's flight goes up from this one, or they're on none and it's -1.
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	SPersonShown			sShown;
	uint16					uiWho;
	int32					iFloor;
	int32					iTick;
	int32					iUp;			//Flights that were gone up to the top,
	int32					iDown;			//and down to the foot.
	int32					iUnseen;
	int32					iElsewhere;
	int32					iOff;			//Too high or too low to be on it.
	int32					iOn;			//Ticks that anybody was on one,
	int32					iStopped;		//and that they stood before somebody who came the other way,
	int32					iTurned;		//or turned to get by.

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, (size)TEST_STAIR_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	InitFilled(&aiStoreys, pcPeople->NumWhos(), (int16)-1);
	pcPeople->SetShown(SInt32Vec2(pcCity->GetGrid()->GetWidth() / 2, pcCity->GetGrid()->GetDepth() / 2), pcCity->GetGrid()->GetWidth());
	iUp = 0;
	iDown = 0;
	iUnseen = 0;
	iElsewhere = 0;
	iOff = 0;
	iOn = 0;
	iStopped = 0;
	iTurned = 0;
	for (iTick = 0; iTick < TEST_STAIR_TICKS; iTick++)
	{
		pSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (!pcWalkers->IsWalking(uiWho) || !pcWalkers->GetMeetings()->IsOnStair(uiWho))
			{
				if ((*aiStoreys.Get(uiWho) >= 0) && pcWalkers->IsWalking(uiWho) && (pcWalkers->Get(uiWho)->uiLeg == WK_Indoors))
				{
					iUp += (pcWalkers->GetMeetings()->GetStoreyShown(uiWho) > *aiStoreys.Get(uiWho)) ? 1 : 0;
					iDown += (pcWalkers->GetMeetings()->GetStoreyShown(uiWho) == *aiStoreys.Get(uiWho)) ? 1 : 0;
				}
				*aiStoreys.Get(uiWho) = -1;
				continue;
			}
			iOn++;
			iStopped += (pcWalkers->Get(uiWho)->sPassing.uiState != PS_None) ? 1 : 0;
			iTurned += (pcWalkers->Get(uiWho)->sPassing.uiShoulder > 0) ? 1 : 0;
			if (!pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown))
			{
				iUnseen++;
				continue;
			}
			iElsewhere += ((*aiStoreys.Get(uiWho) >= 0) && (sShown.iStorey != *aiStoreys.Get(uiWho))) ? 1 : 0;
			*aiStoreys.Get(uiWho) = (int16)sShown.iStorey;
			iFloor = pcCity->GetGrid()->GetStoreyHeight(sShown.sPlace.x / TRAFFIC_CELL, sShown.sPlace.y / TRAFFIC_CELL, sShown.iStorey) + PROP_FOOT;
			iOff += ((sShown.sPlace.z < iFloor * WALK_UNITS) || (sShown.sPlace.z > (iFloor + LEVELS_IN_STOREY * PATTERN_SIZE) * WALK_UNITS)) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iUp), " flights were gone up and ", IntToString(iDown), " down: ", IntToString(iOn), " ticks, ", IntToString(iStopped), " of them stopped for somebody and ", IntToString(iTurned), " turned to get by", NULL);
	AssertTrue(iUp > 20);
	AssertTrue(iDown > 20);
	AssertInt(0, iUnseen);
	AssertInt(0, iElsewhere);
	AssertInt(0, iOff);
	AssertTrue(iTurned > 0);
	AssertTrue(iStopped * 50 < iOn);
	aiStoreys.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has got there by the time that another part of the city is shown is on the storey that they went to, and on no stair.
//
//////////////////////////////////////////////////////////////////////////
static void TestStairsArrived(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	uint16					uiWho;
	int32					iTick;
	int32					iThere;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, (size)TEST_STAIR_PEOPLE);
	pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
	iThere = 0;
	iWrong = 0;
	for (iTick = 0; iTick < TEST_STAIR_TICKS; iTick++)
	{
		pSimulation->Tick();
		if (iTick % TEST_STAIR_SHOWN_TICKS == 0)
		{
			pSimulation->GetBehaviour()->SetShown(SInt32Vec2(iTick * 7 % pcCity->GetGrid()->GetWidth(), iTick * 11 % pcCity->GetGrid()->GetDepth()), TEST_STAIR_SHOWN_FAR);
			for (uiWho = 0; uiWho < pSimulation->GetBehaviour()->NumWhos(); uiWho++)
			{
				psWalker = pcWalkers->Get(uiWho);
				if ((psWalker->uiLeg == WK_Indoors) && (psWalker->uiRoute >= psWalker->asRoute.NumElements()))
				{
					iThere++;
					iWrong += (pcWalkers->GetMeetings()->IsOnStair(uiWho) || (pcWalkers->GetMeetings()->GetStoreyShown(uiWho) != psWalker->iStorey)) ? 1 : 0;
				}
			}
		}
	}
	gcLogger.Info2(IntToString(iThere), " had got there when they were shown", NULL);
	AssertTrue(iThere > 10);
	AssertInt(0, iWrong);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A flight's of steel in a shop, a stack or a works, and of concrete in a home, a hotel or an office.
//
//////////////////////////////////////////////////////////////////////////
static void TestStairKinds(CCity* pcCity)
{
	SRoomCore*	psCore;
	ELotUse		eUse;
	size		ui;
	int32		iFloor;
	int32		iSteel;
	int32		iConcrete;
	int32		iWrong;
	int32		z;
	uint16		uiKind;
	uint16		uiTread;

	iSteel = 0;
	iConcrete = 0;
	iWrong = 0;
	for (ui = 0; ui < pcCity->GetRooms()->NumCores(); ui++)
	{
		psCore = pcCity->GetRooms()->GetCore(ui);
		eUse = pcCity->GetLayout()->GetLotAt(psCore->sStair.x, psCore->sStair.y)->eUse;
		if ((psCore->iStoreys < 2) || ((eUse != LU_Shops) && (eUse != LU_Stack) && (eUse != LU_Factory) && (eUse != LU_Apartments) && (eUse != LU_Hotel) && (eUse != LU_Offices)))
		{
			continue;
		}
		uiTread = ((eUse == LU_Shops) || (eUse == LU_Stack) || (eUse == LU_Factory)) ? FK_SteelTread : FK_ConcreteTread;
		iFloor = pcCity->GetGrid()->GetStoreyHeight(psCore->sStair.x, psCore->sStair.y, 0) + PROP_FOOT;
		for (z = iFloor; z < iFloor + PATTERN_SIZE; z++)
		{
			uiKind = pcCity->GetGrid()->GetKind(psCore->sStair.x * PATTERN_SIZE + PATTERN_SIZE / 2, psCore->sStair.y * PATTERN_SIZE + PATTERN_SIZE / 2, z);
			if (IsIndoorTread(uiKind))
			{
				iSteel += (uiKind == FK_SteelTread) ? 1 : 0;
				iConcrete += (uiKind == FK_ConcreteTread) ? 1 : 0;
				iWrong += (uiKind != uiTread) ? 1 : 0;
			}
		}
	}
	AssertTrue(iSteel > 10);
	AssertTrue(iConcrete > 10);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestStairs(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 1, 256, 256);
	TestStairKinds(&cCity);
	TestStairsRailed(&cCity);
	TestStairPosts(&cCity);
	TestStairsClimbed(&cCity);
	TestStairsArrived(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

