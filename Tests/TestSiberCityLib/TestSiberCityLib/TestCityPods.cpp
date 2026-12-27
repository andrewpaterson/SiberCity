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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/RoomFloor.h"
#include "TestLib/Assert.h"


#define PODS_PEOPLE			2000
#define PODS_MINUTES		90
#define PODS_LOOKS			5		//Minutes between one look at them all and the next.
#define PODS_SIDE			256		//Game cells the city whose pods are looked at one by one is.


//////////////////////////////////////////////////////////////////////////
//
// In the evening those who sleep in pods and have nothing to do are in them, out of sight, and not in a heap in the aisles, and whoever
// dresses or gets in has the floor there to themselves.  They come out when there's something that they want.
//
//////////////////////////////////////////////////////////////////////////
static void TestPodsInTheEvening(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CArrayTemplate<SInt32Vec3>	asStood;
	CArrayTemplate<bool>		abBusy;
	bool						bBusy;
	CArrayTemplate<bool>		abRested;
	SPersonShown				sShown;
	SPersonShown				sOther;
	bool						bNo;
	uint16						uiWho;
	uint16						uiRoom;
	size						ui;
	int32						iMinute;
	int32						iTick;
	int32						iLooks;
	int32						iResting;
	int32						iInside;
	int32						iShared;
	int32						iAtThings;
	int32						iCameOut;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 20 * 60 + 30, PODS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcPeople->SetShown(SInt32Vec2(pcMaker->mcLayout.GetWidth() / 2, pcMaker->mcLayout.GetDepth() / 2), pcMaker->mcLayout.GetWidth());
	asStood.Init();
	abBusy.Init();
	abRested.Init();
	bNo = false;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		abRested.Add(&bNo);
	}
	iLooks = 0;
	iResting = 0;
	iInside = 0;
	iShared = 0;
	iAtThings = 0;
	iCameOut = 0;
	for (iMinute = 0; iMinute < PODS_MINUTES; iMinute++)
	{
		for (iTick = 0; iTick < SIMULATION_TICKS_IN_MINUTE; iTick++)
		{
			pSimulation->Tick();
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			iCameOut += (*abRested.Get(uiWho) && (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask != PTA_RestInBed)) ? 1 : 0;
			*abRested.Get(uiWho) = (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_RestInBed) && (pcPeople->GetSteps()->Get(uiWho)->uiStep == 1);
		}
		if (iMinute % PODS_LOOKS != 0)
		{
			continue;
		}
		iLooks++;
		asStood.ReInit();
		abBusy.ReInit();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (*abRested.Get(uiWho))
			{
				iResting++;
				iInside += (pcPeople->GetShown(uiWho, &sShown) && sShown.bInside) ? 1 : 0;
			}
			else if (pcPeople->GetShown(uiWho, &sOther) && !sOther.bInside && !pcPeople->GetWalkers()->IsWalking(uiWho))
			{
				uiRoom = pSimulation->GetWays()->GetRoomAt(pcPeople->GetPlace(uiWho));
				if ((uiRoom != CITY_NONE) && (pcMaker->mcRooms.GetRoom(uiRoom)->uiKind == RK_Pods))
				{
					bBusy = (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_GoToBed) || (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_DressForHome) || (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_DressForStreet);
					for (ui = 0; ui < asStood.NumElements(); ui++)
					{
						if ((asStood.Get(ui)->x == sOther.sPlace.x) && (asStood.Get(ui)->y == sOther.sPlace.y) && (asStood.Get(ui)->z == sOther.sPlace.z))
						{
							iShared++;
							iAtThings += (bBusy && *abBusy.Get(ui)) ? 1 : 0;
						}
					}
					asStood.Add(&sOther.sPlace);
					abBusy.Add(&bBusy);
				}
			}
		}
	}
	gcLogger.Info2("Resting in their pods: ", IntToString(iResting / iLooks), " at a time, and ", IntToString(iShared), " times in ", IntToString(iLooks), " looks two were in one place in the aisles, ", IntToString(iAtThings), " times both at their things.  They came out ", IntToString(iCameOut), " times", NULL);
	AssertTrue(iResting > iLooks * 50);
	AssertInt(iResting, iInside);
	AssertTrue(iShared < iLooks * 5);
	AssertTrue(iAtThings <= 2);
	AssertTrue(iCameOut > 100);
	abRested.Kill();
	abBusy.Kill();
	asStood.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's come in at the room's door can stand anywhere along a pod's front, right up against it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsFrontClear(CCityMaker* pcMaker, CRoomFloor* pcFloor, SInt32Vec3 sCorner, uint8 uiTurn)
{
	SInt32Vec2	sSize;
	SInt32Vec2	sFront;
	int32		i;

	sSize = pcMaker->mcGrid.GetPropTable()->Get(PR_SleepingPods)->asSizes[uiTurn];
	for (i = 1; i < (((uiTurn & 1) == 0) ? sSize.x : sSize.y) - 1; i++)
	{
		switch (uiTurn)
		{
		case CS_North:	sFront.Init(sCorner.x + i, sCorner.y + sSize.y + 1);	break;
		case CS_East:	sFront.Init(sCorner.x - 2, sCorner.y + i);				break;
		case CS_South:	sFront.Init(sCorner.x + i, sCorner.y - 2);				break;
		default:		sFront.Init(sCorner.x + sSize.x + 1, sCorner.y + i);	break;
		}
		if (!pcFloor->IsReached(sFront))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every pod's front is clear from end to end and is got to from the room's door, there's nothing else to sleep on, and none stands by
// itself.  Those who sleep there have somewhere to sit and to wash.
//
//////////////////////////////////////////////////////////////////////////
static void TestPodRooms(CCityMaker* pcMaker)
{
	CRoomFloor	cFloor;
	SCityRoom*	psRoom;
	SCityProp*	psProps;
	uint16		uiKind;
	size		uiRoom;
	size		uiProps;
	size		ui;
	int32		iLevel;
	int32		iPods;
	int32		iHere;
	int32		iBlocked;
	int32		iOtherBeds;
	int32		iAlone;
	int32		iRooms;
	int32		iLockers;
	int32		iSeats;
	int32		iToilets;
	int32		iBunks;
	int32		x;
	int32		y;

	cFloor.Init(&pcMaker->mcGrid, &pcMaker->mcRooms);
	iPods = 0;
	iBlocked = 0;
	iOtherBeds = 0;
	iAlone = 0;
	iRooms = 0;
	iLockers = 0;
	iSeats = 0;
	iToilets = 0;
	iBunks = 0;
	for (uiRoom = 0; uiRoom < pcMaker->mcRooms.NumRooms(); uiRoom++)
	{
		psRoom = pcMaker->mcRooms.GetRoom(uiRoom);
		if ((psRoom->uiKind != RK_Pods) && (psRoom->uiKind != RK_Bunks) && (psRoom->uiKind != RK_Common) && (psRoom->uiKind != RK_Washroom))
		{
			continue;
		}
		if (psRoom->uiKind == RK_Pods)
		{
			iRooms++;
			cFloor.Load(uiRoom);
			AssertTrue(cFloor.NumDoors() > 0);
			cFloor.Reach(cFloor.GetDoor(0));
		}
		iHere = 0;
		for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
		{
			for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
			{
				iLevel = pcMaker->mcGrid.GetGroundLevel(x, y) + psRoom->uiStorey * LEVELS_IN_STOREY;
				uiProps = (pcMaker->mcRooms.GetCell(x, y, psRoom->uiStorey)->uiRoom == uiRoom) ? pcMaker->mcGrid.GetProps(x, y, &psProps) : 0;
				for (ui = 0; ui < uiProps; ui++)
				{
					uiKind = GetPlainProp(psProps[ui].uiProp);
					if (psProps[ui].uiLevel != iLevel)
					{
						continue;
					}
					iSeats += ((psRoom->uiKind == RK_Common) && (uiKind == PR_WaitingBench)) ? 3 : 0;
					iSeats += ((psRoom->uiKind == RK_Common) && (uiKind == PR_Sofa)) ? 2 : 0;
					iSeats += ((psRoom->uiKind == RK_Common) && ((uiKind == PR_KitchenStool) || (uiKind == PR_SwivelChair))) ? 1 : 0;
					iToilets += ((psRoom->uiKind == RK_Washroom) && (uiKind == PR_Toilet)) ? 1 : 0;
					iBunks += ((psRoom->uiKind == RK_Bunks) && (uiKind == PR_BunkBed)) ? 1 : 0;
					if (psRoom->uiKind == RK_Pods)
					{
						iOtherBeds += ((uiKind == PR_BunkBed) || (uiKind == PR_SingleBed) || (uiKind == PR_DoubleBed) || (uiKind == PR_Mattress)) ? 1 : 0;
						iLockers += (uiKind == PR_Lockers) ? 1 : 0;
						if (uiKind == PR_SleepingPods)
						{
							iHere++;
							iBlocked += IsFrontClear(pcMaker, &cFloor, pcMaker->mcGrid.GetPropPlace(x, y, &psProps[ui]), (uint8)(psProps[ui].uiPlace >> PROP_TURN_SHIFT)) ? 0 : 1;
						}
					}
				}
			}
		}
		iPods += iHere;
		iAlone += (iHere == 1) ? 1 : 0;
	}
	gcLogger.Info2("Pods: ", IntToString(iPods), " in ", IntToString(iRooms), " rooms, ", IntToString(iLockers), " of them with lockers, and ", IntToString(iBunks), " bunks, with ", IntToString(iSeats), " seats and ", IntToString(iToilets), " toilets", NULL);
	AssertTrue(iPods > 200);
	AssertInt(0, iBlocked);
	AssertInt(0, iOtherBeds);
	AssertInt(0, iAlone);
	AssertTrue(iLockers * 2 > iRooms);
	AssertTrue((iPods + iBunks) * 2 <= iSeats * 9);
	AssertTrue((iPods + iBunks) * 2 <= iToilets * 25);
	cFloor.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityPods(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(2, 160, 160);
	TestPodsInTheEvening(&cMaker);
	cMaker.Kill();

	cMaker.Init();
	cMaker.Make(2, PODS_SIDE, PODS_SIDE);
	TestPodRooms(&cMaker);
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}

