/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "SiberCityLib/AreaChanges.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/MachineDrums.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define DRUMS_MINUTES	(20 * 60)	//That a day's washing is watched for.
#define DRUMS_EACH		5			//Minutes from one look to the next.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnlike(CColourPicture* pcOne, CColourPicture* pcOther)
{
	int32	x;
	int32	y;
	int32	iUnlike;

	iUnlike = 0;
	for (y = 0; y < DRUM_SIZE; y++)
	{
		for (x = 0; x < DRUM_SIZE; x++)
		{
			iUnlike += (pcOne->Get(x, y) != pcOther->Get(x, y)) ? 1 : 0;
		}
	}
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// What's in one goes round: no two pictures of it are alike, and the one of one that's still isn't like any of them.  It's only drawn on its
// round glass.
//
//////////////////////////////////////////////////////////////////////////
static void TestDrumTurns(void)
{
	CColourPicture	cOne;
	CColourPicture	cOther;
	int32			iWater;
	int32			iTurn;
	int32			iOther;

	cOne.Init(DRUM_SIZE, DRUM_SIZE);
	cOther.Init(DRUM_SIZE, DRUM_SIZE);
	for (iWater = 0; iWater < 2; iWater++)
	{
		for (iTurn = 0; iTurn <= DRUM_STILL; iTurn++)
		{
			DrawDrum(&cOne, iWater == 1, iTurn);
			AssertTrue(cOne.Get(0, 0) == COLOUR_CLEAR);
			AssertTrue(cOne.Get(DRUM_SIZE - 1, DRUM_SIZE - 1) == COLOUR_CLEAR);
			AssertTrue(cOne.Get(DRUM_SIZE / 2, 0) != COLOUR_CLEAR);
			AssertTrue(cOne.Get(DRUM_SIZE / 2, DRUM_SIZE / 2) != COLOUR_CLEAR);
			for (iOther = 0; iOther < iTurn; iOther++)
			{
				DrawDrum(&cOther, iWater == 1, iOther);
				AssertTrue(CountUnlike(&cOne, &cOther) > 20);
			}
		}
	}
	cOther.Kill();
	cOne.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each that go together have their own, and all of them fit.
//
//////////////////////////////////////////////////////////////////////////
static void TestDrumFrames(void)
{
	int32	iGoing;
	int32	iTurn;
	int32	iLast;

	AssertInt(1, GetDrumFrame(0, 0));
	AssertInt(1, GetDrumFrame(0, 3));
	iLast = 1;
	for (iGoing = 1; iGoing < (1 << DRUMS_MOST); iGoing++)
	{
		for (iTurn = 0; iTurn < DRUM_TURNS; iTurn++)
		{
			iLast++;
			AssertInt(iLast, GetDrumFrame(iGoing, iTurn));
		}
	}
	AssertInt(DRUM_FRAMES - 1, iLast);
	AssertTrue(GetDrumKind(PR_Bin) == NULL);
	AssertInt(1, GetDrumKind(PR_WashingMachine)->iDrums);
	AssertFalse(GetDrumKind(PR_CoinDryers)->bWater);
}


//////////////////////////////////////////////////////////////////////////
//
// How many machines of one that's used from a spot are drawn as they are.  The drum that goes is the one that somebody stood before.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountDrawn(CCity* pcCity, CPictureStore* pcStore, CCitySimulation* pcSimulation, SRoomSpot* psSpot)
{
	const SDrumKind*	psKind;
	CAreaChanges		cChanges;
	Ptr<CCityArea>		pArea;
	SAreaChange*		psChange;
	SInt32Vec2			sCell;
	SInt32Vec2			sStand;
	SFloat32Vec3		sDrum;
	size				ui;
	uint8				uiTurn;
	int32				iDrum;
	int32				iFar;
	int32				iNearest;
	int32				iNear;
	int32				iRight;

	psKind = GetDrumKind(psSpot->uiProp);
	sCell = GetPlaceCell(psSpot->sPlace);
	sStand = GetPlaceFine(psSpot->sPlace);
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, 856, 480);
	cChanges.Init(pcCity->GetGrid(), pcStore, pcCity->GetRooms());
	pArea->Show(sCell, (GetPlaceStorey(psSpot->sPlace) + 1) * LEVELS_IN_STOREY);
	cChanges.Find(pArea);
	cChanges.Choose(pArea, pcSimulation, 100);
	iRight = 0;
	for (ui = 0; ui < cChanges.NumChanges(); ui++)
	{
		psChange = cChanges.GetChange(ui);
		if ((psChange->uiProp != psSpot->uiProp) || (psChange->uiSpot == HOME_SPOTS_NONE) || (pcSimulation->GetHomes()->GetSpot(psChange->uiSpot)->uiRoom != psSpot->uiRoom))
		{
			continue;
		}
		AssertInt(PC_Drum, cChanges.GetPicture(psChange)->eChange);
		AssertInt(DRUM_FRAMES, cChanges.GetPicture(psChange)->iFrames);
		uiTurn = pcStore->GetProp(pArea->GetShown(psChange->uiShown)->uiPicture)->uiTurn;
		iNear = 0;
		iNearest = PATTERN_SIZE * 2;
		for (iDrum = 0; iDrum < psKind->iDrums; iDrum++)
		{
			sDrum = GetTurnedPlace(SFloat32Vec3(psKind->afAlong[iDrum], psKind->fFront, psKind->fHigh), pcCity->GetGrid()->GetPropTable()->Get(psSpot->uiProp), uiTurn);
			iFar = abs((int32)((float32)psChange->sFine.x + sDrum.x) - sStand.x) + abs((int32)((float32)psChange->sFine.y + sDrum.y) - sStand.y);
			if (iFar < iNearest)
			{
				iNearest = iFar;
				iNear = iDrum;
			}
		}
		if (iNearest <= 4)
		{
			iRight += ((psChange->iFrame >= 2) && ((((psChange->iFrame - 2) / DRUM_TURNS + 1) & (1 << iNear)) != 0)) ? 1 : 0;
		}
	}
	cChanges.Kill();
	pArea = NULL;
	return iRight;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's washing is in the machine that they put it in while they wait, and in a dryer after that if there's one.  No two have theirs in
// one, and nobody else sees it lie there.
//
//////////////////////////////////////////////////////////////////////////
static void TestWashingInCity(CCity* pcCity)
{
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CItemStore*				pcItems;
	SRoomSpot*				psSpot;
	const STaskStep*		psStep;
	uint32					uiSpot;
	uint32					uiItem;
	uint16					uiWho;
	int32					aiGoing[3];		//At home, and in a laundrette's washers and its dryers,
	int32					aiDrawn[3];		//and whether one's been looked at.
	int32					iShared;
	int32					iCarried;		//Those who wait for a machine with a wash in it and another in their arms.
	int32					iMinute;
	int32					iKind;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60);
	pcPeople = pSimulation->GetBehaviour();
	pcItems = pcPeople->GetItems();
	memset(aiGoing, 0, sizeof(aiGoing));
	memset(aiDrawn, 0, sizeof(aiDrawn));
	iShared = 0;
	iCarried = 0;
	for (iMinute = 0; iMinute < DRUMS_MINUTES; iMinute += DRUMS_EACH)
	{
		TickMinutes(&pSimulation, DRUMS_EACH);
		for (uiSpot = 0; uiSpot < pSimulation->GetHomes()->NumSpots(); uiSpot++)
		{
			psSpot = pSimulation->GetHomes()->GetSpot(uiSpot);
			if (((psSpot->uiAt != PAT_Washer) && (psSpot->uiAt != PAT_Dryer)) || !pcPeople->GetShops()->IsMachineOn(psSpot->sPlace))
			{
				continue;
			}
			uiItem = pcItems->FindLying(psSpot->sPlace, PIT_Washing);
			uiWho = pcItems->GetOwner(uiItem);
			psStep = pcPeople->GetSteps()->GetStep(uiWho);
			iCarried += ((pcPeople->GetTaskOf(uiWho) == PTA_Laundry) && (psStep != NULL) && (psStep->uiAct == TA_Do) && (pcItems->FindCarried(uiWho, PIT_Washing) != ITEM_NONE)) ? 1 : 0;
			uiItem = pcItems->GetNext(uiItem);
			iShared += ((uiItem != ITEM_NONE) && (pcItems->GetKind(uiItem) == PIT_Washing) && pcItems->GetPlace(uiItem).Is(psSpot->sPlace)) ? 1 : 0;
			iKind = (psSpot->uiAt == PAT_Dryer) ? 2 : ((psSpot->uiProp == PR_CoinWashers) ? 1 : 0);
			aiGoing[iKind]++;
			if ((aiDrawn[iKind] == 0) && (psSpot->uiPlace == ((iKind == 1) ? 1 : 0)))
			{
				aiDrawn[iKind] = CountDrawn(pcCity, &cStore, &pSimulation, psSpot);
			}
		}
	}
	gcLogger.Info2("Machines were seen going ", IntToString(aiGoing[0]), " times at home, and ", IntToString(aiGoing[1]), " washers and ", IntToString(aiGoing[2]), " dryers in laundrettes", NULL);
	AssertInt(0, iShared);
	AssertInt(0, iCarried);
	for (iKind = 0; iKind < 3; iKind++)
	{
		AssertTrue(aiGoing[iKind] > 0);
		AssertTrue(aiDrawn[iKind] > 0);
	}
	pSimulation = NULL;
	gcObjects.EnableValidation();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A toilet in an alley that somebody's on their way to, whose door is seen.  HOME_SPOTS_NONE if nobody goes to one all day.
//
//////////////////////////////////////////////////////////////////////////
static uint32 FindGoneTo(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SRoomSpot*		psSpot;
	uint32			uiSpot;
	uint16			uiWho;
	int32			iMinute;

	pcPeople = pcSimulation->GetBehaviour();
	for (iMinute = 0; iMinute < DRUMS_MINUTES; iMinute++)
	{
		TickMinutes(pcSimulation, 1);
		for (uiSpot = 0; uiSpot < pcSimulation->GetHomes()->NumSpots(); uiSpot++)
		{
			psSpot = pcSimulation->GetHomes()->GetSpot(uiSpot);
			if ((psSpot->uiProp != PR_AlleyToilet) || ((psSpot->uiFacing != CS_North) && (psSpot->uiFacing != CS_West)))
			{
				continue;
			}
			for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
			{
				if ((pcPeople->GetTaskOf(uiWho) == PTA_Toilet) && pcPeople->GetSteps()->Get(uiWho)->sPlace.Is(psSpot->sPlace) && (pcPeople->GetWhoIsAt(uiSpot) == STANDING_NOBODY))
				{
					return uiSpot;
				}
			}
		}
	}
	return HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Its door opens for whoever goes in, is shut and engaged while they're in there, and opens again to let them out.
//
//////////////////////////////////////////////////////////////////////////
static void TestBoothDoor(CCity* pcCity)
{
	CPictureStore			cStore;
	CAreaChanges			cChanges;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CCityBehaviour*			pcPeople;
	SAreaChange*			psChange;
	SPersonShown			sShown;
	SInt32Vec2				sCell;
	uint32					uiSpot;
	size					ui;
	uint16					uiWho;
	int32					iTick;
	int32					iFrame;
	int32					iLast;
	int32					iWrong;
	int32					iVisits;
	int32					iJumps;		//From free to engaged or back, with the door not seen open.

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 6 * 60);
	pcPeople = pSimulation->GetBehaviour();
	uiSpot = FindGoneTo(&pSimulation);
	AssertTrue(uiSpot != HOME_SPOTS_NONE);
	sCell = GetPlaceCell(pcPeople->GetSpot(uiSpot)->sPlace);
	pcPeople->SetShown(sCell, 24);
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 640, 480);
	cChanges.Init(pcCity->GetGrid(), &cStore, pcCity->GetRooms());
	pArea->Show(sCell, LEVELS_IN_STOREY);
	cChanges.Find(pArea);
	iLast = BD_Free;
	iWrong = 0;
	iVisits = 0;
	iJumps = 0;
	for (iTick = 0; (iTick < 6000) && ((iVisits < 2) || (iLast != BD_Free)); iTick++)
	{
		pSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (pcPeople->GetWalkers()->IsShown(pcPeople->GetPlace(uiWho)))
			{
				pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown);
			}
		}
		cChanges.Choose(pArea, &pSimulation, iTick);
		for (ui = 0; ui < cChanges.NumChanges(); ui++)
		{
			psChange = cChanges.GetChange(ui);
			if ((psChange->uiProp != PR_AlleyToilet) || (psChange->uiSpot != uiSpot))
			{
				continue;
			}
			iFrame = psChange->iFrame;
			iWrong += ((iFrame == BD_Engaged) && (pcPeople->GetWhoIsAt(uiSpot) == STANDING_NOBODY)) ? 1 : 0;
			iJumps += (((iFrame == BD_Engaged) && (iLast == BD_Free)) || ((iFrame == BD_Free) && (iLast == BD_Engaged))) ? 1 : 0;
			iVisits += ((iFrame == BD_Engaged) && (iLast != BD_Engaged)) ? 1 : 0;
			iLast = iFrame;
		}
	}
	AssertInt(2, iVisits);
	AssertInt(0, iWrong);
	AssertInt(0, iJumps);
	cChanges.Kill();
	pArea = NULL;
	pSimulation = NULL;
	gcObjects.EnableValidation();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestThingsInUse(void)
{
	CCity	cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestDrumTurns();
	TestDrumFrames();
	cCity.Init();
	MakeCity(&cCity, 4, 192, 192);
	TestWashingInCity(&cCity);
	TestBoothDoor(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
