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
#include "SiberCityLib/AreaDoors.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/PeopleShown.h"
#include "SiberCityLib/RoomFloor.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_GLASS_LEAST	16			//Storeys of a tower that has one.
#define TEST_GLASS_STEPS	4			//As many storeys lower as its corner may be.
#define TEST_GLASS_TICKS	2400
#define TEST_GLASS_OVER		4			//Storeys up, over what stands before it on the street.
#define TEST_GLASS_HIDDEN	4			//Storeys that whatever's against its corner may have at most.
#define TEST_GLASS_YARD		3			//Game cells from the edge of its lot that the corner is, at most.
#define TEST_SHAFTS			12
#define TEST_SHAFT_AROUND	5			//Pixels each way from the middle of its top.
#define TEST_SHAFT_LEAST	30


//////////////////////////////////////////////////////////////////////////
//
// Whether a high building on another lot is against the corner of a tower's lot that's seen.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBuiltAgainst(CCityLayout* pcLayout, SInt32Vec2 sCell)
{
	SLayoutLot*	psLot;
	SLayoutLot*	apsBeside[2];
	int32		i;
	int32		iSide;

	psLot = pcLayout->GetLotAt(sCell.x, sCell.y);
	for (i = 1; i <= TEST_GLASS_YARD; i++)
	{
		apsBeside[0] = pcLayout->GetLotAt(psLot->cRect.GetRight(), psLot->cRect.GetBottom() - i);
		apsBeside[1] = pcLayout->GetLotAt(psLot->cRect.GetRight() - i, psLot->cRect.GetBottom());
		for (iSide = 0; iSide < 2; iSide++)
		{
			if ((apsBeside[iSide] != NULL) && (apsBeside[iSide]->iStoreys > TEST_GLASS_HIDDEN))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Every tower that's high enough, and has nothing high against it there, has one at the corner that's seen, from the ground to the top there.
// Its two sides that are seen are glass wherever nothing
// is built against them, nothing hangs on them, and it's got to from the stair on every storey that has rooms there.
//
//////////////////////////////////////////////////////////////////////////
static size TestShafts(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CRoomFloor				cFloor;
	CIndoorWays*			pcWays;
	SRoomCore*				psCore;
	SRoomCore*				psMain;
	SCityProp*				psProp;
	SInt32Vec2				sLanding;
	SInt32Vec2				sBeside;
	size					uiGlass;
	size					uiCore;
	size					uiProps;
	int32					iStorey;
	int32					iFine;
	int32					iSide;
	int32					iUnreached;
	int32					iUndivided;
	int32					iWrong;
	int32					iHigh;
	int32					iHung;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60);
	pcWays = pSimulation->GetWays();
	cFloor.Init(pcCity->GetGrid(), pcCity->GetRooms());
	uiGlass = 0;
	iHigh = 0;
	iUnreached = 0;
	iUndivided = 0;
	iWrong = 0;
	iHung = 0;
	for (uiCore = 0; uiCore < pcWays->GetDoors()->NumCores(); uiCore++)
	{
		psCore = pcWays->GetCore(uiCore);
		if (!psCore->bGlass)
		{
			iHigh += ((psCore->iStoreys >= TEST_GLASS_LEAST) && (pcCity->GetRooms()->FindGlass((uint16)uiCore) == CITY_NONE) && !IsBuiltAgainst(pcCity->GetLayout(), psCore->sLift)) ? 1 : 0;
			continue;
		}
		uiGlass++;
		psMain = pcWays->GetCore(psCore->uiNext);		//It's the last, and after that's the first.
		AssertInt((int32)uiCore, pcCity->GetRooms()->FindGlass(psCore->uiNext));
		AssertBool(false, psMain->bShared);
		AssertTrue(psMain->iStoreys >= TEST_GLASS_LEAST);
		AssertTrue((psCore->iStoreys <= psMain->iStoreys) && (psCore->iStoreys >= psMain->iStoreys - TEST_GLASS_STEPS));
		AssertTrue((psCore->eLiftSide == CS_North) || (psCore->eLiftSide == CS_West));
		sLanding = GetBesideWall(psCore->sLift, psCore->eLiftSide, 2);
		for (iStorey = 0; iStorey < psCore->iStoreys; iStorey++)
		{
			if (pcCity->GetRooms()->GetKind(sLanding.x / PATTERN_SIZE, sLanding.y / PATTERN_SIZE, iStorey) == RK_None)
			{
				iUndivided++;
			}
			else
			{
				cFloor.LoadStorey(pcCity->GetRooms()->GetLotAt(psCore->sLift.x, psCore->sLift.y), iStorey);
				cFloor.Reach(GetStairFoot(psMain), true);
				iUnreached += cFloor.IsReached(sLanding) ? 0 : 1;
			}
			for (iSide = CS_East; iSide <= CS_South; iSide++)
			{
				sBeside = GetBeside(psCore->sLift.x, psCore->sLift.y, (ECitySide)iSide);
				for (iFine = 1; (iFine < PATTERN_SIZE - 1) && (iStorey > 3); iFine++)		//Over whatever stands beside it.
				{
					iWrong += (pcCity->GetGrid()->GetPatternKind(psCore->sLift.x * PATTERN_SIZE + ((iSide == CS_East) ? PATTERN_SIZE - 1 : iFine), psCore->sLift.y * PATTERN_SIZE + ((iSide == CS_East) ? iFine : PATTERN_SIZE - 1),
						pcCity->GetGrid()->GetStoreyHeight(psCore->sLift.x, psCore->sLift.y, iStorey) + PATTERN_SIZE) == FK_LiftGlass) ? 0 : 1;
				}
				for (uiProps = pcCity->GetGrid()->GetProps(sBeside.x, sBeside.y, &psProp); (iStorey == 0) && (uiProps > 0); uiProps--)
				{
					iHung += (psProp->uiLevel > TEST_GLASS_HIDDEN * LEVELS_IN_STOREY) ? 1 : 0;
					psProp++;
				}
			}
		}
	}
	gcLogger.Info2(IntToString((int32)uiGlass), " glass lifts, with ", IntToString(iUndivided), " storeys that have no rooms by them", NULL);
	AssertInt(0, iHigh);
	AssertInt(0, iUnreached);
	AssertInt(0, iWrong);
	AssertInt(0, iHung);
	AssertInt(0, iUndivided);
	cFloor.Kill();
	pSimulation = NULL;
	return uiGlass;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static ELotUse GetCoreUse(CCity* pcCity, SRoomCore* psCore) { return pcCity->GetLayout()->GetLots()->Get(pcCity->GetRooms()->GetLotAt(psCore->sLift.x, psCore->sLift.y))->eUse; }


//////////////////////////////////////////////////////////////////////////
//
// People ride in one that's watched, are found where they're drawn in it between storeys too, and once they aren't drawn any more the area's as it was.
//
//////////////////////////////////////////////////////////////////////////
static void TestGlassSeen(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	CArrayTemplate<uint32>	auiBefore;
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	SPersonShown			sShown;
	SLiftWalk				sWalk;
	SRoomCore*				psCore;
	SLiftCar*				psCar;
	SInt32Vec2				sMiddle;
	SInt32Vec2				sAt;
	uint16					uiCore;
	uint16					uiWho;
	int32					iTick;
	int32					iInCar;
	int32					iMoving;
	int32					iFound;
	int32					iLooked;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	uiCore = 0;
	while ((uiCore < pSimulation->GetWays()->GetDoors()->NumCores()) && (!pSimulation->GetWays()->GetCore(uiCore)->bGlass || (GetCoreUse(pcCity, pSimulation->GetWays()->GetCore(uiCore)) != LU_Apartments)))
	{
		uiCore++;		//So early an office's is hardly used.
	}
	AssertTrue(uiCore < pSimulation->GetWays()->GetDoors()->NumCores());
	if (uiCore == pSimulation->GetWays()->GetDoors()->NumCores())
	{
		return;
	}
	psCore = pSimulation->GetWays()->GetCore(uiCore);
	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cMovers.Init(pcCity->GetGrid(), &cStore, NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 400, 1400);
	sMiddle.Init(psCore->sLift.x - psCore->iStoreys, psCore->sLift.y - psCore->iStoreys);		//Half as high as it is.
	pArea->Show(sMiddle, CITY_LEVELS_MAX);
	KeepColours(pArea->GetImage(), &auiBefore);
	iInCar = 0;
	iMoving = 0;
	iFound = 0;
	iLooked = 0;
	iWrong = 0;
	for (iTick = 0; iTick < TEST_GLASS_TICKS; iTick++)
	{
		pcPeople->SetShown(sMiddle, pArea->GetReach());
		pSimulation->Tick();
		if (iTick % 20 == 0)
		{
			DrawMovers(pArea, &cMovers, &pSimulation);
			iWrong += (int32)cMovers.NumWrong();
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (!pcWalkers->GetLifts()->IsInCar(uiWho) || !pcWalkers->GetLifts()->FindIn(uiWho, 0, &sWalk) || (sWalk.uiCore != uiCore))
			{
				continue;
			}
			iInCar++;
			psCar = pcWalkers->GetLifts()->GetCars()->FindCar(uiCore);
			AssertTrue(pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown));
			AssertTrue(sShown.uiLiftCar != LIFT_CAR_NONE);
			AssertInt(uiCore, pcWalkers->GetLifts()->GetCars()->GetCar(sShown.uiLiftCar)->uiCore);
			AssertInt(pSimulation->GetWays()->GetFloorHeight(SInt32Vec2(psCore->sLift.x * PATTERN_SIZE, psCore->sLift.y * PATTERN_SIZE), 0) + psCar->GetHeight(), sShown.sPlace.z);
			iMoving += (psCar->iGone != 0) ? 1 : 0;
			if ((iTick % 20 == 0) && (psCar->iStorey >= TEST_GLASS_OVER))
			{
				sAt = GetMoverPlace(pArea, SInt32Vec3(sShown.sPlace.x, sShown.sPlace.y, sShown.sPlace.z + 5 * WALK_UNITS));
				if ((sAt.x < 0) || (sAt.y < 0) || (sAt.x >= pArea->GetWidth()) || (sAt.y >= pArea->GetHeight()))
				{
					continue;
				}
				iLooked++;
				iFound += (cMovers.GetSeen()->FindWhoAt(pArea, sAt) != BEHAVIOUR_NONE) ? 1 : 0;		//Themselves or whoever's in front of them.
			}
		}
		if (iTick % 20 == 0)
		{
			pArea->Draw();
			iWrong += CountChangedColours(pArea->GetImage(), &auiBefore);
		}
	}
	gcLogger.Info2("People were in it for ", IntToString(iInCar), " ticks, ", IntToString(iMoving), " of them between storeys; ", IntToString(iFound), " of ", IntToString(iLooked), " were found there", NULL);
	AssertTrue(iInCar > 500);
	AssertTrue(iMoving > 200);
	AssertTrue(iFound * 10 >= iLooked * 9);
	AssertInt(0, iWrong);

	auiBefore.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cMovers.Kill();
	cStore.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the colours in the middle of a lift's shaft, as it's seen from over it, movers have changed.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountInShaft(Ptr<CCityArea> pArea, CArrayTemplate<uint32>* pauiBefore, SRoomCore* psCore, int32 iTop)
{
	CArrayTemplate<uint32>	auiNow;
	SInt32Vec2				sAt;
	size					uiAt;
	int32					iChanged;
	int32					x;
	int32					y;

	sAt = GetMoverPlace(pArea, SInt32Vec3(psCore->sLift.x * TRAFFIC_CELL + TRAFFIC_CELL / 2, psCore->sLift.y * TRAFFIC_CELL + TRAFFIC_CELL / 2, iTop));
	KeepColours(pArea->GetImage(), &auiNow);
	iChanged = 0;
	for (y = sAt.y - TEST_SHAFT_AROUND; y <= sAt.y + TEST_SHAFT_AROUND; y++)
	{
		for (x = sAt.x - TEST_SHAFT_AROUND; x <= sAt.x + TEST_SHAFT_AROUND; x++)
		{
			uiAt = (size)y * pArea->GetWidth() + x;
			iChanged += (*auiNow.Get(uiAt) != *pauiBefore->Get(uiAt)) ? 1 : 0;
		}
	}
	auiNow.Kill();
	return iChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// The car of a lift in a shaft is there when the storey that it waits at is looked into, and isn't when another is.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarsInShafts(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	CArrayTemplate<uint32>	auiBefore;
	SRoomCore*				psCore;
	uint16					uiCore;
	int32					iStorey;
	int32					iShafts;
	int32					iThere;
	int32					iNotThere;
	int32					iChanged;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 3 * 60, (size)0);		//With nobody to call one.
	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cMovers.Init(pcCity->GetGrid(), &cStore, NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 300, 800);		//High enough for the top of the second storey.
	iShafts = 0;
	iThere = 0;
	iNotThere = 0;
	for (uiCore = 0; (uiCore < pSimulation->GetWays()->GetDoors()->NumCores()) && (iShafts < TEST_SHAFTS); uiCore++)
	{
		psCore = pSimulation->GetWays()->GetCore(uiCore);
		if (!psCore->bLift || psCore->bGlass || (GetNumLiftCars(psCore) != 1) || (GetLiftHome(psCore, 0) != 0) || (psCore->iStoreys < 3))
		{
			continue;
		}
		iShafts++;
		for (iStorey = 0; iStorey < 2; iStorey++)
		{
			pArea->Show(psCore->sLift, (iStorey + 1) * LEVELS_IN_STOREY);
			KeepColours(pArea->GetImage(), &auiBefore);
			DrawMovers(pArea, &cMovers, &pSimulation);
			iChanged = CountInShaft(pArea, &auiBefore, psCore, (pcCity->GetGrid()->GetStoreyHeight(psCore->sLift.x, psCore->sLift.y, iStorey) + LEVELS_IN_STOREY * PATTERN_SIZE) * WALK_UNITS);
			iThere += ((iStorey == 0) && (iChanged > TEST_SHAFT_LEAST)) ? 1 : 0;
			iNotThere += ((iStorey == 1) && (iChanged == 0)) ? 1 : 0;
			pArea->Draw();
			auiBefore.Kill();
		}
	}
	gcLogger.Info2("Cars are seen in ", IntToString(iThere), " of ", IntToString(iShafts), " shafts", NULL);
	AssertInt(TEST_SHAFTS, iShafts);
	AssertInt(iShafts, iThere);
	AssertInt(iShafts, iNotThere);

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cMovers.Kill();
	cStore.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestGlassLifts(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2);
	AssertTrue(TestShafts(&cCity) >= 2);
	MakeCity(&cCity, 1);
	AssertTrue(TestShafts(&cCity) >= 2);
	TestGlassSeen(&cCity);
	TestCarsInShafts(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

