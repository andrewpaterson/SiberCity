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
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/BuildingPatterns.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/LiftPictures.h"
#include "SiberCityLib/PeopleShown.h"
#include "SiberCityLib/PictureStore.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_GOODS_MOST		5			//Works that are looked at, one after the other,
#define TEST_GOODS_TICKS	1200		//for so long each.


//What was seen at them.
struct STestGoods
{
	int32	iRides;		//Of somebody with a crate, in a goods lift.
	int32	iByStair;	//With a crate from one storey to another by a stair.
	int32	iWrong;		//Crates of whoever isn't to move any.
};


//////////////////////////////////////////////////////////////////////////
//
// A lift where goods are made or kept is one, no other is, and it has one car however high it is.  Its doors are in a yellow frame.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestGoodsCores(CCity* pcCity, CIndoorWays* pcWays)
{
	SRoomCore*	psCore;
	bool		bGoods;
	size		uiCore;
	size		uiLot;
	int32		iGoods;
	int32		iWrong;
	int32		iFrames;
	int32		iFine;
	int32		iUp;

	iGoods = 0;
	iWrong = 0;
	for (uiCore = 0; uiCore < pcWays->GetDoors()->NumCores(); uiCore++)
	{
		psCore = pcWays->GetCore(uiCore);
		uiLot = pcCity->GetRooms()->GetLotAt(psCore->sStair.x, psCore->sStair.y);
		bGoods = psCore->bLift && IsGoodsUse(pcCity->GetLayout()->GetLots()->Get(uiLot)->eUse);
		iWrong += (psCore->bGoods == bGoods) ? 0 : 1;
		if (!bGoods)
		{
			continue;
		}
		iGoods++;
		iWrong += (GetNumLiftCars(psCore) == 1) ? 0 : 1;
		iFrames = 0;
		for (iUp = 0; iUp < 2 * PATTERN_SIZE; iUp++)
		{
			for (iFine = 0; iFine < PATTERN_SIZE * PATTERN_SIZE; iFine++)
			{
				iFrames += (pcCity->GetGrid()->GetPatternKind(psCore->sLift.x * PATTERN_SIZE + iFine % PATTERN_SIZE, psCore->sLift.y * PATTERN_SIZE + iFine / PATTERN_SIZE,
					pcCity->GetGrid()->GetStoreyHeight(psCore->sLift.x, psCore->sLift.y, 1) + iUp) == FK_GoodsLiftFrame) ? 1 : 0;
			}
		}
		iWrong += (iFrames > 0) ? 0 : 1;
	}
	AssertInt(0, iWrong);
	return iGoods;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever carries something goes by it even for one storey, and nobody else does while the stair isn't busy.
//
//////////////////////////////////////////////////////////////////////////
static void TestGoodsWays(CIndoorWays* pcWays)
{
	CArrayTemplate<SIndoorStep>	asWay;
	SRoomCore*					psCore;
	SPlace						sFrom;
	SPlace						sTo;
	size						uiCore;
	size						ui;
	int32						iWays;
	int32						iWithout;
	int32						iWith;

	asWay.Init();
	iWays = 0;
	iWithout = 0;
	iWith = 0;
	for (uiCore = 0; uiCore < pcWays->GetDoors()->NumCores(); uiCore++)
	{
		psCore = pcWays->GetCore(uiCore);
		sFrom = MakeCityPlace(GetBesideWall(psCore->sLift, psCore->eLiftSide, 2), 1);
		sTo = MakeCityPlace(GetPlaceFine(sFrom), 0);
		if (!psCore->bGoods || (pcWays->GetCoreOf(sFrom) != uiCore) || !pcWays->FindWay(&asWay, sFrom, sTo))
		{
			continue;
		}
		iWays++;
		for (ui = 0; ui < asWay.NumElements(); ui++)
		{
			iWithout += asWay.Get(ui)->bLift ? 1 : 0;
		}
		AssertTrue(pcWays->FindWay(&asWay, sFrom, sTo, true));
		for (ui = 0; ui < asWay.NumElements(); ui++)
		{
			iWith += asWay.Get(ui)->bLift ? 1 : 0;
		}
	}
	AssertTrue(iWays > 5);
	AssertInt(0, iWithout);
	AssertInt(iWays, iWith);
	asWay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the works with a goods lift has the most who move goods there, but for those that were looked at before.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindBusyWorks(CCityBehaviour* pcPeople, CIndoorWays* pcWays, CArrayTemplate<uint16>* pauiBefore)
{
	CArrayTemplate<uint16>	auiHands;
	SPost*					psPost;
	uint16					uiLot;
	uint16					uiNone;
	uint16					uiBest;
	size					ui;

	uiNone = 0;
	auiHands.Init();
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		psPost = pcPeople->GetWork()->Get((uint16)ui);
		uiLot = pcWays->GetLotOf(psPost->sPlace);
		if ((psPost->uiTask != PTA_Haul) || (psPost->uiWho == BEHAVIOUR_NONE) || (pcWays->GetCoreOf(psPost->sPlace) == CITY_NONE) || (uiLot == CITY_NONE) || (pauiBefore->Find(&uiLot) != ARRAY_ELEMENT_NOT_FOUND))
		{
			continue;
		}
		while (auiHands.NumElements() <= uiLot)
		{
			auiHands.Add(&uiNone);
		}
		(*auiHands.Get(uiLot))++;
	}
	uiBest = CITY_NONE;
	for (ui = 0; ui < auiHands.NumElements(); ui++)
	{
		uiBest = ((*auiHands.Get(ui) > 0) && ((uiBest == CITY_NONE) || (*auiHands.Get(ui) > *auiHands.Get(uiBest)))) ? (uint16)ui : uiBest;
	}
	auiHands.Kill();
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Crates go from one storey to another by the lift, never by the stair.
//
//////////////////////////////////////////////////////////////////////////
static void WatchWorks(CCity* pcCity, CCitySimulation* pcSimulation, uint16 uiLot, STestGoods* psGoods)
{
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	CArrayTemplate<uint8>	auiStoreys;	//Everybody's, a tick ago, or UINT8_MAX if they had no crate.
	SInt32Vec2				sDoor;
	uint16					uiWho;
	uint8					uiStorey;
	int32					iTick;
	bool					bCrate;

	pcPeople = pcSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	sDoor.Init(pcCity->GetRecords()->GetLot(uiLot)->uiDoorX, pcCity->GetRecords()->GetLot(uiLot)->uiDoorY);
	auiStoreys.Init();
	uiStorey = UINT8_MAX;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		auiStoreys.Add(&uiStorey);
	}
	for (iTick = 0; iTick < TEST_GOODS_TICKS; iTick++)
	{
		pcPeople->SetShown(sDoor, 24);
		pcSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			bCrate = (pcPeople->GetTaskOf(uiWho) == PTA_Haul) && (pcPeople->GetItems()->FindCarried(uiWho, PIT_Crate) != ITEM_NONE);
			if (!bCrate || !pcWalkers->IsWalking(uiWho) || (pcWalkers->Get(uiWho)->uiLeg != WK_Indoors))
			{
				*auiStoreys.Get(uiWho) = UINT8_MAX;
				continue;
			}
			uiStorey = (uint8)pcWalkers->Get(uiWho)->iStorey;
			if ((*auiStoreys.Get(uiWho) != UINT8_MAX) && (*auiStoreys.Get(uiWho) != uiStorey))
			{
				psGoods->iByStair += pcWalkers->Get(uiWho)->asIndoors.Get(pcWalkers->Get(uiWho)->uiStep)->bLift ? 0 : 1;
				psGoods->iRides++;
			}
			*auiStoreys.Get(uiWho) = uiStorey;
		}
	}
	auiStoreys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// They're only had by those who move goods or bring them, and are put down when work's over.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountStrayCrates(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	int32	iStray;

	iStray = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetItems()->FindCarried(uiWho, PIT_Crate) != ITEM_NONE)
		{
			iStray += ((pcPeople->GetTaskOf(uiWho) == PTA_Haul) || (pcPeople->GetTaskOf(uiWho) == PTA_Deliver)) ? 0 : 1;
		}
	}
	return iStray;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestGoodsMoved(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CArrayTemplate<uint16>	auiWorks;
	STestGoods				sGoods;
	uint16					uiLot;
	int32					iTick;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 10 * 60);
	AssertTrue(TestGoodsCores(pcCity, pSimulation->GetWays()) > 50);
	TestGoodsWays(pSimulation->GetWays());
	auiWorks.Init();
	memset(&sGoods, 0, sizeof(STestGoods));
	for (i = 0; i < TEST_GOODS_MOST; i++)
	{
		uiLot = FindBusyWorks(pSimulation->GetBehaviour(), pSimulation->GetWays(), &auiWorks);
		AssertTrue(uiLot != CITY_NONE);
		auiWorks.Add(&uiLot);
		WatchWorks(pcCity, &pSimulation, uiLot, &sGoods);
		sGoods.iWrong += CountStrayCrates(pSimulation->GetBehaviour());
	}
	for (iTick = 0; iTick < 14 * 60 * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		sGoods.iWrong += (iTick % (60 * TICKS_IN_MINUTE) == 0) ? CountStrayCrates(pSimulation->GetBehaviour()) : 0;
	}
	gcLogger.Info2("Crates went ", IntToString(sGoods.iRides), " times from one storey to another", NULL);
	AssertTrue(sGoods.iRides > 3);
	AssertInt(0, sGoods.iByStair);
	AssertInt(0, sGoods.iWrong);
	auiWorks.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The cars of ordinary lifts and of goods lifts are painted over just the pixels that they have, and a glass one isn't at all.
//
//////////////////////////////////////////////////////////////////////////
static void TestPaintedCars(CCity* pcCity)
{
	CPictureStore	cStore;
	CLiftPictures	cPlain;
	CLiftPictures	cPainted;
	CColourPicture*	pcPlain;
	CColourPicture*	pcPainted;
	int32			iLook;
	int32			i;
	int32			x;
	int32			y;
	int32			iPixels;
	int32			iPainted;
	int32			iOff;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), TEST_PICTURES);
	cPlain.Init(&cStore, false);
	cPainted.Init(&cStore);
	for (iLook = 0; iLook < LL_Max; iLook++)
	{
		iPixels = 0;
		iPainted = 0;
		iOff = 0;
		for (i = 0; i < CS_Max * LP_Max; i++)
		{
			pcPlain = &cPlain.Get((ELiftLook)iLook, (ECitySide)(i / LP_Max), (ELiftPicture)(i % LP_Max))->cColours;
			pcPainted = &cPainted.Get((ELiftLook)iLook, (ECitySide)(i / LP_Max), (ELiftPicture)(i % LP_Max))->cColours;
			for (y = 0; y < pcPlain->GetHeight(); y++)
			{
				for (x = 0; x < pcPlain->GetWidth(); x++)
				{
					iPixels += (pcPlain->Get(x, y) != COLOUR_CLEAR) ? 1 : 0;
					iPainted += (pcPlain->Get(x, y) != pcPainted->Get(x, y)) ? 1 : 0;
					iOff += ((pcPlain->Get(x, y) == COLOUR_CLEAR) != (pcPainted->Get(x, y) == COLOUR_CLEAR)) ? 1 : 0;
				}
			}
		}
		AssertInt(0, iOff);
		if (GetLiftSheet((ELiftLook)iLook) == NULL)
		{
			AssertInt(0, iPainted);
		}
		else
		{
			AssertTrue(iPainted > iPixels / 4);
		}
	}
	cPainted.Kill();
	cPlain.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestGoodsLifts(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 1);
	TestPaintedCars(&cCity);
	TestGoodsMoved(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

