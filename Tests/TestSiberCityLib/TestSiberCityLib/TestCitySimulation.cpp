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
#include <stdlib.h>
#include <string.h>
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/PersonClothes.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_CITY_WIDTH		128
#define TEST_CITY_DEPTH		96
#define TEST_CITY_PEOPLE	600
#define TEST_PREVIEW_GROUND	GetColour(0x1e1f22)
#define TEST_BED_PIXELS	1700		//The least there is of somebody in the narrowest bed.


//////////////////////////////////////////////////////////////////////////
//
// How many steps every game cell is from one of them, looking at all of
// them again and again until nothing changes.  -1 where none lead there.
//
//////////////////////////////////////////////////////////////////////////
void CountStepsFrom(CFootPaths* pcPaths, SInt32Vec2 sFrom, CArrayTemplate<int32>* paiSteps)
{
	SInt32Vec2	sStep;
	int32*		piSteps;
	int32*		piNext;
	int32		x;
	int32		y;
	int32		iSide;
	bool		bChanged;

	paiSteps->Init();
	paiSteps->AddNum(TEST_CITY_WIDTH * TEST_CITY_DEPTH);
	for (x = 0; x < TEST_CITY_WIDTH * TEST_CITY_DEPTH; x++)
	{
		*paiSteps->Get(x) = -1;
	}
	*paiSteps->Get(sFrom.y * TEST_CITY_WIDTH + sFrom.x) = 0;
	do
	{
		bChanged = false;
		for (y = 0; y < TEST_CITY_DEPTH; y++)
		{
			for (x = 0; x < TEST_CITY_WIDTH; x++)
			{
				piSteps = paiSteps->Get(y * TEST_CITY_WIDTH + x);
				for (iSide = 0; (*piSteps >= 0) && (iSide < CS_Max); iSide++)
				{
					sStep = GetSideStep((ECitySide)iSide);
					if (pcPaths->IsWalkable(x + sStep.x, y + sStep.y) && pcPaths->CanStep(x, y, x + sStep.x, y + sStep.y))
					{
						piNext = paiSteps->Get((y + sStep.y) * TEST_CITY_WIDTH + x + sStep.x);
						if ((*piNext < 0) || (*piNext > *piSteps + 1))
						{
							*piNext = *piSteps + 1;
							bChanged = true;
						}
					}
				}
			}
		}
	}
	while (bChanged);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWalkable(CFootPaths* pcPaths)
{
	int32	iWalkable;
	int32	x;
	int32	y;

	iWalkable = 0;
	for (y = 0; y < TEST_CITY_DEPTH; y++)
	{
		for (x = 0; x < TEST_CITY_WIDTH; x++)
		{
			iWalkable += pcPaths->IsWalkable(x, y) ? 1 : 0;
		}
	}
	return iWalkable;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's said to be a way from a game cell to where it is itself only if it can be walked on.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWithinItself(CFootPaths* pcPaths, int32 iCell)
{
	SInt32Vec2	sCell;

	sCell.Init(iCell % TEST_CITY_WIDTH, iCell / TEST_CITY_WIDTH);
	return pcPaths->GetMeasures()->IsWithin(sCell, sCell, 0) == pcPaths->IsWalkable(sCell.x, sCell.y);
}


//////////////////////////////////////////////////////////////////////////
//
// What can't be walked to from the rest is dropped, and nothing else is: a
// second look finds no more.
//
//////////////////////////////////////////////////////////////////////////
static void TestPathsJoined(void)
{
	CCity		cCity;
	CFootPaths	cPaths;
	size		uiDropped;
	int32		iBefore;
	int32		iAfter;
	int32		iWrong;
	int32		i;

	cCity.Init();
	MakeCity(&cCity, 11, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	cPaths.Init();
	cPaths.Make(cCity.GetLayout(), cCity.GetGrid());
	iBefore = CountWalkable(&cPaths);
	iWrong = 0;
	for (i = 0; i < TEST_CITY_WIDTH * TEST_CITY_DEPTH; i++)
	{
		iWrong += IsWithinItself(&cPaths, i) ? 0 : 1;
	}
	uiDropped = cPaths.DropCutOff();
	iAfter = CountWalkable(&cPaths);
	for (i = 0; i < TEST_CITY_WIDTH * TEST_CITY_DEPTH; i++)
	{
		iWrong += IsWithinItself(&cPaths, i) ? 0 : 1;	//What was kept from before it is forgotten.
	}
	AssertInt(0, iWrong);
	AssertTrue(uiDropped > 0);
	AssertSize((size)(iBefore - iAfter), uiDropped);
	AssertTrue(iAfter > iBefore * 8 / 10);
	AssertSize(0, cPaths.DropCutOff());
	AssertSize(0, cPaths.Reach(SInt32Vec2(-1, 0)));
	for (i = 0; (i < TEST_CITY_WIDTH * TEST_CITY_DEPTH) && !cPaths.IsWalkable(i % TEST_CITY_WIDTH, i / TEST_CITY_WIDTH); i++)
	{
	}
	AssertSize((size)iAfter, cPaths.Reach(SInt32Vec2(i % TEST_CITY_WIDTH, i / TEST_CITY_WIDTH)));	//They're all one part now.
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a game cell's sides and corners can be gone by.
//
//////////////////////////////////////////////////////////////////////////
class CTestSteps : public CFootPaths
{
public:
	bool	CanGo(SInt32Vec2 sCell, int32 iSide) { return ((*mauiSteps.Get(GetIndex(sCell.x, sCell.y)) >> iSide) & 1) != 0; }
	bool	CanCut(SInt32Vec2 sFrom, SInt32Vec2 sTo);
};


//////////////////////////////////////////////////////////////////////////
//
// Whether two game cells are at each other's corners, and can be gone between straight.
//
//////////////////////////////////////////////////////////////////////////
bool CTestSteps::CanCut(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	int32		iCorner;

	for (iCorner = 0; iCorner < CS_Max; iCorner++)
	{
		sOne = GetSideStep((ECitySide)iCorner);
		sOther = GetSideStep((ECitySide)((iCorner + 1) % CS_Max));
		if ((sFrom.x + sOne.x + sOther.x == sTo.x) && (sFrom.y + sOne.y + sOther.y == sTo.y))
		{
			return CanGo(sFrom, CS_Max + iCorner);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How many sides and corners lead onto what can't be walked on, or off it.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountStepsOff(CTestSteps* pcPaths)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sNext;
	SInt32Vec2	sStep;
	int32		iCell;
	int32		iSide;
	int32		iOff;

	iOff = 0;
	for (iCell = 0; iCell < TEST_CITY_WIDTH * TEST_CITY_DEPTH; iCell++)
	{
		sCell.Init(iCell % TEST_CITY_WIDTH, iCell / TEST_CITY_WIDTH);
		for (iSide = 0; iSide < 2 * CS_Max; iSide++)
		{
			if (pcPaths->CanGo(sCell, iSide))
			{
				sStep = GetSideStep((ECitySide)(iSide % CS_Max));
				sNext.Init(sCell.x + sStep.x, sCell.y + sStep.y);
				if (iSide >= CS_Max)
				{
					sStep = GetSideStep((ECitySide)((iSide + 1) % CS_Max));
					sNext.Init(sNext.x + sStep.x, sNext.y + sStep.y);
				}
				iOff += (pcPaths->IsWalkable(sCell.x, sCell.y) && pcPaths->IsWalkable(sNext.x, sNext.y)) ? 0 : 1;
			}
		}
	}
	return iOff;
}


//////////////////////////////////////////////////////////////////////////
//
// How long the shortest way to every game cell is, or -1: each is gone over until none can be come to by less.
//
//////////////////////////////////////////////////////////////////////////
static void FindFarFrom(CTestSteps* pcPaths, SInt32Vec2 sFrom, CArrayTemplate<int32>* paiFar)
{
	CArrayTemplate<int32>	aiChanged;
	SInt32Vec2				sCell;
	SInt32Vec2				sNext;
	SInt32Vec2				sStep;
	size					ui;
	int32					iNext;
	int32					iFar;
	int32					iSide;

	paiFar->Init();
	paiFar->AddNum(TEST_CITY_WIDTH * TEST_CITY_DEPTH);
	for (ui = 0; ui < paiFar->NumElements(); ui++)
	{
		*paiFar->Get(ui) = -1;
	}
	aiChanged.Init();
	*aiChanged.Add() = sFrom.y * TEST_CITY_WIDTH + sFrom.x;
	*paiFar->Get(*aiChanged.Get(0)) = 0;
	for (ui = 0; ui < aiChanged.NumElements(); ui++)
	{
		sCell.Init(*aiChanged.Get(ui) % TEST_CITY_WIDTH, *aiChanged.Get(ui) / TEST_CITY_WIDTH);
		for (iSide = 0; iSide < 2 * CS_Max; iSide++)
		{
			if (pcPaths->CanGo(sCell, iSide))
			{
				sStep = GetSideStep((ECitySide)(iSide % CS_Max));
				sNext.Init(sCell.x + sStep.x, sCell.y + sStep.y);
				if (iSide >= CS_Max)
				{
					sStep = GetSideStep((ECitySide)((iSide + 1) % CS_Max));
					sNext.Init(sNext.x + sStep.x, sNext.y + sStep.y);
				}
				iNext = sNext.y * TEST_CITY_WIDTH + sNext.x;
				iFar = *paiFar->Get(*aiChanged.Get(ui)) + ((iSide < CS_Max) ? WAY_SIDE : WAY_CORNER);
				if ((*paiFar->Get(iNext) < 0) || (iFar < *paiFar->Get(iNext)))
				{
					*paiFar->Get(iNext) = iFar;
					*aiChanged.Add() = iNext;
				}
			}
		}
	}
	aiChanged.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How long a way is, going straight past as many of its game cells as it can.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetWayFar(CTestSteps* pcPaths, CArrayTemplate<SInt32Vec2>* pasWay)
{
	size	ui;
	int32	iBefore;	//To the one before the last,
	int32	iLast;		//and to that one.
	int32	iFar;

	iBefore = 0;
	iLast = 0;
	for (ui = 1; ui < pasWay->NumElements(); ui++)
	{
		iFar = iLast + WAY_SIDE;
		if ((ui > 1) && pcPaths->CanCut(*pasWay->Get(ui - 2), *pasWay->Get(ui)))
		{
			iFar = Lesser(iFar, iBefore + WAY_CORNER);
		}
		iBefore = iLast;
		iLast = iFar;
	}
	return iLast;
}


//////////////////////////////////////////////////////////////////////////
//
// Ways are as short as they can be, every step is to the game cell beside
// the last and can be walked on, and there's none where there's none.
// One's within as many steps as it takes and not within one fewer.
//
//////////////////////////////////////////////////////////////////////////
void TestFootPathsWays(void)
{
	static const int32			aaiFrom[][2] = {{0, 0}, {63, 40}, {127, 95}};
	CCity						cCity;
	CTestSteps					cPaths;
	CArrayTemplate<int32>		aiSteps;
	CArrayTemplate<int32>		aiFar;
	CArrayTemplate<SInt32Vec2>	asWay;
	SInt32Vec2					sFrom;
	SInt32Vec2					sTo;
	size						uiFrom;
	size						ui;
	int32						iSteps;
	int32						iWrong;
	int32						iWays;
	int32						iRound;
	int32						iCuts;
	int32						iCell;
	int32						i;

	cCity.Init();
	MakeCity(&cCity, 11, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	InitTestPaths(&cPaths, &cCity);
	AssertInt(0, CountStepsOff(&cPaths));
	cPaths.DropCutOff();
	AssertInt(0, CountStepsOff(&cPaths));
	asWay.Init();
	iWrong = 0;
	iWays = 0;
	iRound = 0;
	iCuts = 0;
	AssertFalse(cPaths.IsWalkable(-1, 0));
	AssertFalse(cPaths.IsWalkable(0, TEST_CITY_DEPTH));
	for (uiFrom = 0; uiFrom < sizeof(aaiFrom) / sizeof(aaiFrom[0]); uiFrom++)
	{
		//The first that can be walked on from there.
		iCell = aaiFrom[uiFrom][1] * TEST_CITY_WIDTH + aaiFrom[uiFrom][0];
		for (i = 0; (i < TEST_CITY_WIDTH * TEST_CITY_DEPTH) && !cPaths.IsWalkable(iCell % TEST_CITY_WIDTH, iCell / TEST_CITY_WIDTH); i++)
		{
			iCell = (iCell + 1) % (TEST_CITY_WIDTH * TEST_CITY_DEPTH);
		}
		AssertTrue(i < TEST_CITY_WIDTH * TEST_CITY_DEPTH);
		sFrom.Init(iCell % TEST_CITY_WIDTH, iCell / TEST_CITY_WIDTH);
		CountStepsFrom(&cPaths, sFrom, &aiSteps);
		FindFarFrom(&cPaths, sFrom, &aiFar);
		for (iCell = 0; iCell < TEST_CITY_WIDTH * TEST_CITY_DEPTH; iCell += 2)
		{
			sTo.Init(iCell % TEST_CITY_WIDTH, iCell / TEST_CITY_WIDTH);
			iSteps = *aiSteps.Get(iCell);
			iWrong += (cPaths.GetMeasures()->IsWithin(sFrom, sTo, (iSteps >= 0) ? iSteps : TEST_CITY_WIDTH * TEST_CITY_DEPTH) != (iSteps >= 0)) ? 1 : 0;
			iWrong += cPaths.GetMeasures()->IsWithin(sFrom, sTo, iSteps - 1) ? 1 : 0;
			//Again, from what's kept.
			iWrong += (cPaths.GetMeasures()->IsWithin(sFrom, sTo, (iSteps >= 0) ? iSteps : TEST_CITY_WIDTH * TEST_CITY_DEPTH) != (iSteps >= 0)) ? 1 : 0;
			iWrong += cPaths.GetMeasures()->IsWithin(sFrom, sTo, iSteps - 1) ? 1 : 0;
			iRound += (iSteps > GetCellsApart(sFrom, sTo)) ? 1 : 0;
			if (cPaths.FindWay(&asWay, sFrom, sTo) != (iSteps >= 0))
			{
				iWrong++;
				continue;
			}
			if (iSteps >= 0)
			{
				iWays++;
				iWrong += (GetWayFar(&cPaths, &asWay) != *aiFar.Get(iCell)) ? 1 : 0;
				iCuts += (*aiFar.Get(iCell) < iSteps * WAY_SIDE) ? 1 : 0;
				iWrong += ((asWay.Get(0)->x != sFrom.x) || (asWay.Get(0)->y != sFrom.y) || (asWay.Tail()->x != sTo.x) || (asWay.Tail()->y != sTo.y)) ? 1 : 0;
				for (ui = 1; ui < asWay.NumElements(); ui++)
				{
					iWrong += (abs(asWay.Get(ui)->x - asWay.Get(ui - 1)->x) + abs(asWay.Get(ui)->y - asWay.Get(ui - 1)->y) != 1) ? 1 : 0;
					iWrong += cPaths.IsWalkable(asWay.Get(ui)->x, asWay.Get(ui)->y) ? 0 : 1;
				}
			}
		}
		aiSteps.Kill();
		aiFar.Kill();
	}
	AssertInt(0, iWrong);
	AssertTrue(iWays > 500);
	AssertTrue(iRound > 20);
	AssertTrue(iCuts > 500);
	asWay.Kill();
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever someone keeps to, they step inside the game cell, on something
// and with nothing solid where they are.
//
//////////////////////////////////////////////////////////////////////////
void TestFootPathsSpots(void)
{
	CCity		cCity;
	CFootPaths	cPaths;
	SInt32Vec2	sCell;
	SInt32Vec2	sKeep;
	SInt32Vec3	sSpot;
	int32		iOutside;
	int32		iIn;
	int32		iFloating;
	int32		iMoved;
	int32		x;
	int32		y;
	int32		z;
	int32		iFeet;

	cCity.Init();
	MakeCity(&cCity, 11, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	InitTestPaths(&cPaths, &cCity);
	iOutside = 0;
	iIn = 0;
	iFloating = 0;
	iMoved = 0;
	for (sCell.y = 0; sCell.y < TEST_CITY_DEPTH; sCell.y++)
	{
		for (sCell.x = 0; sCell.x < TEST_CITY_WIDTH; sCell.x++)
		{
			if (!cPaths.IsWalkable(sCell.x, sCell.y))
			{
				continue;
			}
			sKeep.Init(2 + sCell.x % 4, 2 + sCell.y % 4);
			sSpot = cPaths.GetRoom()->GetSpot(sCell, sKeep);
			x = sSpot.x / WALK_UNITS;
			y = sSpot.y / WALK_UNITS;
			iOutside += ((x / PATTERN_SIZE != sCell.x) || (y / PATTERN_SIZE != sCell.y)) ? 1 : 0;
			iMoved += ((x % PATTERN_SIZE != sKeep.x) || (y % PATTERN_SIZE != sKeep.y)) ? 1 : 0;
			iFeet = (sSpot.z + WALK_UNITS / 2) / WALK_UNITS;
			for (z = 1; z < PERSON_HEIGHT; z++)
			{
				iIn += IsFineKindSolid(cCity.GetGrid()->GetKind(x, y, iFeet + z)) ? 1 : 0;
			}
			iFloating += (IsFineKindSolid(cCity.GetGrid()->GetKind(x, y, iFeet - 1)) || IsFineKindSolid(cCity.GetGrid()->GetKind(x, y, iFeet - 2))) ? 0 : 1;
		}
	}
	AssertInt(0, iOutside);
	AssertInt(0, iIn);
	AssertInt(0, iFloating);
	AssertTrue(iMoved > 0);
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a toilet where somebody lives, or in their building.  A shack has none.
//
//////////////////////////////////////////////////////////////////////////
static bool HasToilet(CCityBehaviour* pcPeople, uint16 uiWho)
{
	CCityHomes*	pcHomes;
	uint16		uiHome;
	uint16		uiShared;

	pcHomes = pcPeople->GetParts()->pcHomes;
	uiHome = pcPeople->GetCreature(uiWho)->uiHome;
	if (uiHome == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiShared = pcPeople->GetHomeArea(uiWho)->uiShared;
	return (pcHomes->FindTaskSpot(uiHome, PTA_Toilet) != HOME_SPOTS_NONE) || ((uiShared != BEHAVIOUR_NONE) && (pcHomes->FindTaskSpot(uiShared, PTA_Toilet) != HOME_SPOTS_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// Through a whole day: those on their way along the streets are on what can be walked on, going no faster than they can;
// everyone who's due somewhere has been there, and everyone has slept and eaten, or could have.
//
//////////////////////////////////////////////////////////////////////////
void TestSimulationDay(void)
{
	CCity						cCity;
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CCityWalkers*				pcWalkers;
	CArrayTemplate<SInt32Vec3>	asBefore;
	CArrayTemplate<uint8>		auiDone;
	SCityWalker*				psWalker;
	SInt32Vec3*					psBefore;
	uint16						uiWho;
	size						ui;
	int32						iTick;
	int32						iTooFast;
	int32						iPace;
	int32						iOffStreet;
	bool						bOnStreet;
	int32						iWalking;
	int32						iPosts;
	int32						iBeen;
	int32						iSlept;
	int32						iAte;
	int32						iWell;
	int32						iAges;

	cCity.Init();
	MakeCity(&cCity, 11, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 0, TEST_CITY_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	AssertTrue((pcPeople->NumWhos() > TEST_CITY_PEOPLE * 7 / 10) && (pcPeople->NumWhos() <= TEST_CITY_PEOPLE));
	AssertTrue(pcPeople->NumAsleep() > (size)pcPeople->NumWhos() * 4 / 10);		//About half are up yet at midnight, and a third an hour later.

	asBefore.Init();
	asBefore.AddNum(pcPeople->NumWhos());
	InitFilled(&auiDone, pcPeople->NumWhos(), (uint8)0);
	iTooFast = 0;
	iOffStreet = 0;
	iWalking = 0;
	for (iTick = 0; iTick < MINUTES_IN_DAY * TICKS_IN_MINUTE; iTick++)
	{
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			asBefore.Get(uiWho)->z = (pcWalkers->Get(uiWho)->uiLeg == WK_Street) ? (pcWalkers->GetRoadside()->IsRunning(uiWho) ? 2 : 1) : 0;
			asBefore.Get(uiWho)->x = pcWalkers->Get(uiWho)->sPlace.x;
			asBefore.Get(uiWho)->y = pcWalkers->Get(uiWho)->sPlace.y;
		}
		pSimulation->Tick();
		for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
		{
			uiWho = pcWalkers->GetWalking(ui);
			psWalker = pcWalkers->Get(uiWho);
			psBefore = asBefore.Get(uiWho);
			iPace = psWalker->uiPace * (pcWalkers->GetRoadside()->IsRunning(uiWho) ? 2 : psBefore->z);
			if ((psWalker->uiLeg == WK_Street) && (psBefore->z != 0) && (psWalker->uiWalked > (uint32)iPace))
			{
				iWalking++;
				bOnStreet = pSimulation->GetPaths()->IsWalkable(psWalker->sPlace.x / (PATTERN_SIZE * WALK_UNITS), psWalker->sPlace.y / (PATTERN_SIZE * WALK_UNITS));
				bOnStreet = bOnStreet || pSimulation->GetPaths()->GetRoom()->CanStand(SInt32Vec2(psWalker->sPlace.x / WALK_UNITS, psWalker->sPlace.y / WALK_UNITS));		//They've stepped aside.
				bOnStreet = bOnStreet || (pcWalkers->GetRoadside()->IsRunning(uiWho) && pSimulation->GetPaths()->GetRoom()->IsRoad(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL));		//Straight over a road.
				iOffStreet += bOnStreet ? 0 : 1;
				iTooFast += ((abs(psWalker->sPlace.x - psBefore->x) > iPace) || (abs(psWalker->sPlace.y - psBefore->y) > iPace)) ? 1 : 0;
			}
		}
		for (uiWho = 0; (iTick % TICKS_IN_MINUTE == 0) && (uiWho < pcPeople->NumWhos()); uiWho++)
		{
			*auiDone.Get(uiWho) |= pcPeople->GetWork()->IsAtPost(uiWho) ? 1 : 0;
			*auiDone.Get(uiWho) |= pcPeople->IsAsleep(uiWho) ? 2 : 0;
			*auiDone.Get(uiWho) |= (pcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] > 150) ? 4 : 0;
		}
	}
	AssertInt(0, iTooFast);
	AssertTrue(iOffStreet * 5000 < iWalking);		//Now and then somebody cuts a corner by a hair.
	AssertTrue(iWalking > TEST_CITY_PEOPLE * 100);
	AssertInt(2, pSimulation->GetDay());
	AssertInt(0, pSimulation->GetMinute());
	iPosts = 0;
	iBeen = 0;
	iSlept = 0;
	iAte = 0;
	iWell = 0;
	iAges = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iPosts += (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? 1 : 0;
		iBeen += ((*auiDone.Get(uiWho) & 1) != 0) ? 1 : 0;
		iSlept += ((*auiDone.Get(uiWho) & 2) != 0) ? 1 : 0;
		iAte += ((*auiDone.Get(uiWho) & 4) != 0) ? 1 : 0;
		iAges |= 1 << pcPeople->GetCreature(uiWho)->uiAge;
		iWell += ((pcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] > 20) && ((pcPeople->GetCreature(uiWho)->auiLevels[CN_Toilet] > 20) || !HasToilet(pcPeople, uiWho))) ? 1 : 0;
	}
	AssertInt((1 << CAG_Num) - 1, iAges);
	AssertTrue(iPosts > (int32)pcPeople->NumWhos() * 4 / 10);
	AssertTrue(iBeen > iPosts * 88 / 100);
	AssertTrue(iSlept > (int32)pcPeople->NumWhos() * 98 / 100);
	AssertTrue(iAte > (int32)pcPeople->NumWhos() * 98 / 100);
	gcLogger.Info2(IntToString(iWell), " of ", IntToString((int32)pcPeople->NumWhos()), " are neither hungry nor in need of a toilet that they have", NULL);
	AssertTrue(iWell > (int32)pcPeople->NumWhos() * 94 / 100);

	auiDone.Kill();
	asBefore.Kill();
	pSimulation = NULL;
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same city goes the same way, and one begun in the morning has people already on theirs.
//
//////////////////////////////////////////////////////////////////////////
void TestSimulationSame(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	apSimulations[2];
	CCityBehaviour*			pcFirst;
	CCityBehaviour*			pcSecond;
	SCityWalker*			psFirst;
	SCityWalker*			psSecond;
	uint16					uiWho;
	int32					i;
	int32					iDifferent;

	cCity.Init();
	MakeCity(&cCity, 11, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	for (i = 0; i < 2; i++)
	{
		apSimulations[i] = OPMalloc<CCitySimulation>(&cCity, 8 * 60 + 5, TEST_CITY_PEOPLE, TRAFFIC_VEHICLES_MOST, 1 + i * 3);
	}
	AssertInt(1, apSimulations[0]->GetDay());
	AssertInt(8 * 60 + 5, apSimulations[0]->GetMinute());
	pcFirst = apSimulations[0]->GetBehaviour();
	pcSecond = apSimulations[1]->GetBehaviour();
	AssertTrue(pcFirst->NumOut() > 10);
	AssertTrue(pcFirst->NumAtPosts() > 10);

	for (i = 0; i < 75 * TICKS_IN_MINUTE; i++)
	{
		apSimulations[0]->Tick();
		apSimulations[1]->Tick();
	}
	iDifferent = 0;
	AssertInt(pcFirst->NumWhos(), pcSecond->NumWhos());
	for (uiWho = 0; uiWho < pcFirst->NumWhos(); uiWho++)
	{
		psFirst = pcFirst->GetWalkers()->Get(uiWho);
		psSecond = pcSecond->GetWalkers()->Get(uiWho);
		iDifferent += ((psFirst->uiLeg != psSecond->uiLeg) || (psFirst->sPlace.x != psSecond->sPlace.x) || (psFirst->sPlace.y != psSecond->sPlace.y) || (psFirst->sPlace.z != psSecond->sPlace.z)) ? 1 : 0;
		iDifferent += (memcmp(pcFirst->GetCreature(uiWho), pcSecond->GetCreature(uiWho), sizeof(SCreature)) == 0) ? 0 : 1;
		iDifferent += pcFirst->GetPlace(uiWho).Is(pcSecond->GetPlace(uiWho)) ? 0 : 1;
	}
	AssertInt(0, iDifferent);
	AssertInt(9 * 60 + 20, apSimulations[0]->GetMinute());
	apSimulations[1] = NULL;
	apSimulations[0] = NULL;
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's drawn is found where they are and nowhere else, and is outlined once they're marked, though what they're
// behind hides the rest of them.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaWho(CAreaMovers* pcMovers, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CArrayTemplate<uint32>* pauiBefore)
{
	CArrayTemplate<uint32>	auiMarked;
	SCityWalker*			psPerson;
	SInt32Vec2				sPoint;
	int32					iFound;
	int32					iSeen;
	int32					iMarked;

	//The last place they were drawn at.
	psPerson = pcSimulation->GetBehaviour()->GetWalkers()->Get(0);
	KeepColours(pArea->GetImage(), pauiBefore);
	DrawMovers(pArea, pcMovers, pcSimulation);
	iSeen = CountChangedColours(pArea->GetImage(), pauiBefore);
	iFound = 0;
	for (sPoint.y = 0; sPoint.y < 160; sPoint.y++)
	{
		for (sPoint.x = 0; sPoint.x < 160; sPoint.x++)
		{
			iFound += (pcMovers->GetSeen()->FindWhoAt(pArea, sPoint) == 0) ? 1 : 0;
		}
	}
	AssertTrue(iFound >= iSeen);
	AssertTrue(iFound < 2500);
	AssertInt(BEHAVIOUR_NONE, pcMovers->GetSeen()->FindWhoAt(pArea, SInt32Vec2(-40, -40)));

	//Deep under the ground there's nothing to be seen of them but their outline.
	pArea->Draw();
	psPerson->sPlace.x -= 6 * PATTERN_SIZE * WALK_UNITS;
	psPerson->sPlace.y -= 6 * PATTERN_SIZE * WALK_UNITS;
	psPerson->sPlace.z -= 6 * PATTERN_SIZE * CELL_HALF_HEIGHT * 2 / (PATTERN_SIZE * FINE_HEIGHT) * WALK_UNITS;
	DrawMovers(pArea, pcMovers, pcSimulation);
	iSeen = CountChangedColours(pArea->GetImage(), pauiBefore);
	pcMovers->GetSeen()->SetMarked(0);
	DrawMovers(pArea, pcMovers, pcSimulation);
	iMarked = CountChangedColours(pArea->GetImage(), pauiBefore);
	AssertTrue(iMarked > iSeen + 50);
	AssertTrue(iMarked < 300);

	//Whoever's followed is outlined as well as they are, in another colour unless they're marked too.
	KeepColours(pArea->GetImage(), &auiMarked);
	pcMovers->GetSeen()->SetFollowed(0);
	DrawMovers(pArea, pcMovers, pcSimulation);
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiMarked));
	pcMovers->GetSeen()->SetMarked(BEHAVIOUR_NONE);
	DrawMovers(pArea, pcMovers, pcSimulation);
	AssertInt(iMarked, CountChangedColours(pArea->GetImage(), pauiBefore));
	AssertInt(iMarked, CountChangedColours(pArea->GetImage(), &auiMarked));

	//Neither is while nobody's to be.
	pcMovers->GetSeen()->SetOutlined(false);
	DrawMovers(pArea, pcMovers, pcSimulation);
	AssertInt(iSeen, CountChangedColours(pArea->GetImage(), pauiBefore));
	pcMovers->GetSeen()->SetMarked(0);
	DrawMovers(pArea, pcMovers, pcSimulation);
	AssertInt(iSeen, CountChangedColours(pArea->GetImage(), pauiBefore));
	pcMovers->GetSeen()->SetMarked(BEHAVIOUR_NONE);
	pcMovers->GetSeen()->SetOutlined(true);
	pcMovers->GetSeen()->SetFollowed(BEHAVIOUR_NONE);
	auiMarked.Kill();
	pArea->Draw();
	AssertInt(0, CountChangedColours(pArea->GetImage(), pauiBefore));
	pauiBefore->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of a preview aren't what it was drawn on.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountPreview(Ptr<CImage> pImage, ARGB32 sBackground)
{
	ARGB32*		psPixels;
	size		ui;
	int32		iDrawn;

	psPixels = (ARGB32*)pImage->GetData();
	iDrawn = 0;
	for (ui = 0; ui < PREVIEW_WIDTH * PREVIEW_HEIGHT; ui++)
	{
		iDrawn += (psPixels[ui] != sBackground) ? 1 : 0;
	}
	return iDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// The light under someone's round their feet, brightest nearest to them, and doesn't reach the picture's edges.
//
//////////////////////////////////////////////////////////////////////////
static void CheckPreviewLight(Ptr<CImage> pImage, ARGB32 sBackground)
{
	ARGB32*	psPixels;
	int32	x;
	int32	y;
	int32	iWas;
	int32	iIs;

	psPixels = (ARGB32*)pImage->GetData();
	for (y = 0; y < PREVIEW_HEIGHT; y++)
	{
		AssertTrue(psPixels[y * PREVIEW_WIDTH] == sBackground);
		AssertTrue(psPixels[(y + 1) * PREVIEW_WIDTH - 1] == sBackground);
	}
	for (x = 0; x < PREVIEW_WIDTH; x++)
	{
		AssertTrue(psPixels[x] == sBackground);
		AssertTrue(psPixels[(PREVIEW_HEIGHT - 1) * PREVIEW_WIDTH + x] == sBackground);
	}

	//Along the ground from the left, till whoever's standing there might be.
	iWas = Get8BitRedColour(sBackground);
	for (x = 0; x < PREVIEW_FEET_X - 16; x++)
	{
		iIs = Get8BitRedColour(psPixels[PREVIEW_FEET_Y * PREVIEW_WIDTH + x]);
		AssertTrue(iIs >= iWas);
		iWas = iIs;
	}
	AssertTrue(iWas > Get8BitRedColour(sBackground) + 10);
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of a preview are whoever's in it and what they're on, whatever it's drawn on.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountInPreview(CAreaMovers* pcMovers, Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, uint16 uiWho)
{
	CArrayTemplate<uint32>	auiBefore;
	int32					iDrawn;

	pcMovers->GetPeople()->DrawPreview(pImage, pArea, pcSimulation, uiWho, COLOUR_BLACK);
	KeepColours(pImage, &auiBefore);
	pcMovers->GetPeople()->DrawPreview(pImage, pArea, pcSimulation, uiWho, TEST_PREVIEW_GROUND);
	iDrawn = PREVIEW_WIDTH * PREVIEW_HEIGHT - CountChangedColours(pImage, &auiBefore);
	auiBefore.Kill();
	return iDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in a preview is all of the picture that's drawn of them in the city: turned as they are there, and with nothing on if
// they've nothing on.  How many of their pixels aren't the same.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountPreviewUnlike(Ptr<CImage> pImage, SPersonPicture* psPicture)
{
	ARGB32*	psPixels;
	ARGB32	sPixel;
	int32	iUnlike;
	int32	x;
	int32	y;

	psPixels = (ARGB32*)pImage->GetData();
	iUnlike = 0;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			sPixel = psPicture->cColours.Get(x, y);
			if (Get8BitAlphaColour(sPixel) == 255)
			{
				iUnlike += (psPixels[(y + PREVIEW_FEET_Y - PERSON_FEET_Y) * PREVIEW_WIDTH + x + PREVIEW_FEET_X - PERSON_FEET_X] != sPixel) ? 1 : 0;
			}
		}
	}
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// A preview's all of someone as they are, though they're somewhere they can't be seen.  Whoever it's of is the same on anything
// it's drawn on, and for nobody it's only that.
//
//////////////////////////////////////////////////////////////////////////
static void TestPreview(CAreaMovers* pcMovers, CPeoplePictures* pcPictures, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	Ptr<CImage>				pImage;
	SPersonShown			sShown;
	SPersonWear*			psWear;
	SPersonWear				sKept;
	uint16					uiWho;
	int32					iDrawn;
	int32					i;

	pcPeople = pcSimulation->GetBehaviour();
	pImage = MakePreviewImage(TEST_PREVIEW_GROUND);
	AssertInt(0, CountPreview(pImage, TEST_PREVIEW_GROUND));
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (GetAgeOfWear(pcPeople->GetCreature(uiWho)->uiAge) != AG_Grown); uiWho++)
	{
	}
	pcPeople->GetWalkers()->Stop(uiWho);
	iDrawn = CountInPreview(pcMovers, pImage, pArea, pcSimulation, uiWho);
	CheckPreviewLight(pImage, TEST_PREVIEW_GROUND);
	AssertTrue((iDrawn > 300) && (iDrawn < 2500));

	AssertFalse(pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown));
	psWear = sShown.psWear;
	sKept = *psWear;
	for (i = 0; i < 2; i++)
	{
		DressPerson(psWear, uiWho, AG_Grown, (i == 0) ? PDR_Home : PDR_Bare);
		AssertBool(i == 1, psWear->auiStyles[PS_Top] == WT_Bare);
		pcMovers->GetPeople()->DrawPreview(pImage, pArea, pcSimulation, uiWho, TEST_PREVIEW_GROUND);
		pcPictures->Restart();
		AssertInt(0, CountPreviewUnlike(pImage, pcPictures->Draw(psWear, (sShown.eCarried != TH_None) ? PO_StandingForward : PO_Standing, CS_East, 0, sShown.eCarried)));
	}
	*psWear = sKept;

	pcMovers->GetPeople()->DrawPreview(pImage, pArea, pcSimulation, BEHAVIOUR_NONE, TEST_PREVIEW_GROUND);
	AssertInt(0, CountPreview(pImage, TEST_PREVIEW_GROUND));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's out is turned in a preview as they're turned in the city, all twelve ways, and they're the same there pixel for pixel but where
// something's in front of them, in the light of a sign too.
//
//////////////////////////////////////////////////////////////////////////
static void TestPreviewTurned(CAreaMovers* pcMovers, CPeoplePictures* pcPictures, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, uint16 uiWho, CArrayTemplate<uint32>* pauiBefore)
{
	Ptr<CImage>		pImage;
	SPersonShown	sShown;
	SPersonPicture*	psPicture;
	SCityWalker*	psWalker;
	CArrayTemplate<uint32>	auiArea;
	CArrayTemplate<uint32>	auiPreview;
	SInt32Vec2		sFeet;
	SInt32Vec2		sAt;
	size			uiAt;
	uint8			uiTurned;
	uint8			auiSeen[VEHICLE_HEADINGS];
	int32			iSame;
	int32			iSeen;
	int32			i;
	int32			x;
	int32			y;

	pImage = MakePreviewImage(TEST_PREVIEW_GROUND);
	memset(auiSeen, 0, sizeof(auiSeen));
	psWalker = pcSimulation->GetBehaviour()->GetWalkers()->Get(uiWho);
	uiTurned = psWalker->uiTurned;
	for (i = 0; i < VEHICLE_HEADINGS; i++)
	{
		psWalker->uiTurned = (uint8)i;
		AssertTrue(pcSimulation->GetBehaviour()->GetPeopleShown()->GetShown(uiWho, &sShown));
		auiSeen[(sShown.uiFacing * VEHICLE_HEADINGS_A_SIDE + sShown.iTwist + VEHICLE_HEADINGS) % VEHICLE_HEADINGS] = 1;
		DrawMovers(pArea, pcMovers, pcSimulation);
		pcMovers->GetPeople()->DrawPreview(pImage, pArea, pcSimulation, uiWho, TEST_PREVIEW_GROUND);
		pcPictures->Restart();
		psPicture = pcPictures->Draw(sShown.psWear, sShown.ePose, sShown.uiFacing, sShown.uiWalked / GetFrameUnits(sShown.ePose), sShown.eCarried, sShown.iTwist);
		sFeet = GetMoverPlace(pArea, sShown.sPlace);
		KeepColours(pArea->GetImage(), &auiArea);
		KeepColours(pImage, &auiPreview);
		iSame = 0;
		iSeen = 0;
		for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
		{
			for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
			{
				sAt.Init(sFeet.x - PERSON_FEET_X + x, sFeet.y - PERSON_FEET_Y + y);
				if ((Get8BitAlphaColour(psPicture->cColours.Get(x, y)) == 255) && (sAt.x >= 0) && (sAt.y >= 0) && (sAt.x < pArea->GetWidth()) && (sAt.y < pArea->GetHeight()))
				{
					uiAt = (size)sAt.y * pArea->GetWidth() + sAt.x;
					if (*pauiBefore->Get(uiAt) != *auiArea.Get(uiAt))
					{
						iSeen++;
						iSame += (*auiArea.Get(uiAt) == *auiPreview.Get((size)(y + PREVIEW_FEET_Y - PERSON_FEET_Y) * PREVIEW_WIDTH + x + PREVIEW_FEET_X - PERSON_FEET_X)) ? 1 : 0;
					}
				}
			}
		}
		AssertTrue(iSeen > 200);
		AssertInt(iSeen, iSame);
		pArea->Draw();
		auiPreview.Kill();
		auiArea.Kill();
	}
	psWalker->uiTurned = uiTurned;
	for (i = 0; i < VEHICLE_HEADINGS; i++)
	{
		AssertInt(1, auiSeen[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's seen from behind on a swivel chair, which has its back in front of them then.  The other small chairs aren't
// tried, as nothing's painted here and their guides are blocks that hide nearly all of whoever's on them, who's seen through them.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBehindChairsBack(SPersonShown* psShown) { return (psShown->uiOn == PR_SwivelChair) && ((psShown->uiFacing == CS_North) || (psShown->uiFacing == CS_West)); }


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of all of somebody's picture are of what they wear, by how many aren't the same as they were in what they had
// on before.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWorn(CPeoplePictures* pcPictures, SPersonShown* psShown, SPersonWear* psBefore)
{
	CColourPicture	cBefore;
	SPersonPicture*	psPicture;
	int32			iWorn;
	int32			x;
	int32			y;

	pcPictures->Restart();
	cBefore.Init(PERSON_PICTURE_WIDTH, PERSON_PICTURE_HEIGHT);
	psPicture = pcPictures->Draw(psBefore, psShown->ePose, psShown->uiFacing, 0, psShown->eCarried);
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			cBefore.Set(x, y, psPicture->cColours.Get(x, y));
		}
	}
	psPicture = pcPictures->Draw(psShown->psWear, psShown->ePose, psShown->uiFacing, 0, psShown->eCarried);
	iWorn = 0;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			iWorn += (cBefore.Get(x, y) != psPicture->cColours.Get(x, y)) ? 1 : 0;
		}
	}
	cBefore.Kill();
	return iWorn;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's sitting or lying has what they're on in their preview with them, whichever of the city's it is.  How many of those
// are in a sleeping pod.  A swivel chair's back covers a good part of whoever's seen from behind
// on it.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestPreviewOn(CCity* pcCity, CPeoplePictures* pcPictures, CAreaMovers* pcMovers, Ptr<CCityArea> pArea, int32 iMinute)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	Ptr<CImage>				pImage;
	SPersonShown			sShown;
	SPersonPicture*			psPicture;
	uint16					uiWho;
	size					ui;
	int32					iOn;
	int32					iInside;
	int32					iAlone;
	int32					iUnseen;
	int32					iHalf;
	int32					iKinds;
	int32					iBehind;
	int32					iCovered;
	int32					iWorn;
	int32					iSeen;
	bool					abKinds[PR_Max];
	CArrayTemplate<uint32>	auiDressed;
	SPersonWear				sKept;

	pImage = MakePreviewImage(TEST_PREVIEW_GROUND);
	pSimulation = OPMalloc<CCitySimulation>(pcCity, iMinute, 1500, 0);
	iBehind = 0;
	iCovered = 0;
	pcPeople = pSimulation->GetBehaviour();
	ShowWholeCity(pcPeople, pcCity);
	memset(abKinds, 0, sizeof(abKinds));
	iOn = 0;
	iInside = 0;
	iAlone = 0;
	iUnseen = 0;
	iHalf = 0;
	iKinds = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) || (sShown.uiOn == PR_Max) || sShown.bBaby || (abKinds[sShown.uiOn] && (uiWho % 8 != 0)))
		{
			continue;
		}
		iKinds += abKinds[sShown.uiOn] ? 0 : 1;
		abKinds[sShown.uiOn] = true;
		pcPictures->Restart();
		psPicture = pcPictures->Draw(sShown.psWear, sShown.ePose, sShown.uiFacing, 0, sShown.eCarried);
		iOn++;
		iInside += sShown.bInside ? 1 : 0;
		if (CountInPreview(pcMovers, pImage, pArea, &pSimulation, uiWho) < (int32)psPicture->cColours.NumDrawn() + 60)
		{
			iAlone++;
			gcLogger.Info2("Alone on a ", pcCity->GetGrid()->GetPropTable()->Get(sShown.uiOn)->szName, NULL);
		}

		//All of a bed is there, in whichever game cells it is and however high the ground is under each.
		if ((sShown.ePose == PO_Lying) && !sShown.bInside)
		{
			iHalf += (CountInPreview(pcMovers, pImage, pArea, &pSimulation, uiWho) < TEST_BED_PIXELS) ? 1 : 0;
		}

		//They're seen, whatever they're on, if the colours of what they wear are.
		if ((sShown.ePose == PO_Lying) || (sShown.psWear->auiStyles[PS_Top] == WT_Bare))
		{
			continue;
		}
		KeepColours(pImage, &auiDressed);
		sKept = *sShown.psWear;
		for (ui = 0; ui < PS_Max; ui++)
		{
			sShown.psWear->auiCloths[ui] = (uint8)((sKept.auiCloths[ui] + 7) % PERSON_CLOTHS);
		}
		pcMovers->GetPeople()->DrawPreview(pImage, pArea, &pSimulation, uiWho, TEST_PREVIEW_GROUND);
		iWorn = CountWorn(pcPictures, &sShown, &sKept);
		*sShown.psWear = sKept;
		iSeen = CountChangedColours(pImage, &auiDressed);
		if (iSeen < 40)
		{
			iUnseen++;
			gcLogger.Info2("Unseen on a ", pcCity->GetGrid()->GetPropTable()->Get(sShown.uiOn)->szName, NULL);
		}
		if (IsBehindChairsBack(&sShown))
		{
			iBehind++;
			iCovered += (iSeen * 5 < iWorn * 4) ? 1 : 0;
		}
		auiDressed.Kill();
	}
	gcLogger.Info2("Previews of ", IntToString(iOn), " on ", IntToString(iKinds), " kinds of things, ", IntToString(iInside), " of them in a pod, ", IntToString(iBehind), " from behind on a swivel chair", NULL);
	AssertTrue(iOn > 20);
	AssertTrue(iKinds >= 4);
	AssertInt(0, iAlone);
	AssertInt(0, iUnseen);
	AssertInt(0, iHalf);
	AssertInt(iBehind, iCovered);
	pSimulation = NULL;
	return iInside;
}


//////////////////////////////////////////////////////////////////////////
//
// By night and by day, in a city that has pods.
//
//////////////////////////////////////////////////////////////////////////
static void TestPreviewsOn(void)
{
	CCity				cCity;
	CPictureStore		cStore;
	CPeoplePictures		cPictures;
	CAreaMovers			cMovers;
	Ptr<CCityArea>		pArea;

	cCity.Init();
	MakeCity(&cCity, 9, 160, 160);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cPictures.Init(NULL);
	cMovers.Init(cCity.GetGrid(), &cStore, NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 160, 160);
	pArea->Show(SInt32Vec2(80, 80), 40);
	AssertTrue(TestPreviewOn(&cCity, &cPictures, &cMovers, pArea, 2 * 60) > 0);
	TestPreviewOn(&cCity, &cPictures, &cMovers, pArea, 13 * 60);
	gcObjects.EnableValidation();
	pArea = NULL;
	cMovers.Kill();
	cPictures.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Someone on open ground is all drawn, someone in the middle of a
// building not at all as its walls are in front of them, and the area is
// afterwards as it was.  Someone inside somewhere isn't seen.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaMovers(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CPeoplePictures			cPictures;
	CAreaMovers				cMovers;
	CFootPaths				cPaths;
	CArrayTemplate<uint32>	auiBefore;
	Ptr<CCityArea>			pArea;
	SCityWalker*			psPerson;
	SPersonShown			sShown;
	SPlace					sNowhere;
	uint32					uiItem;
	uint16					uiWho;
	SInt32Vec2				sCell;
	SInt32Vec2				sKeep;
	SInt32Vec2				sFeet;
	SLayoutLot*				psLot;
	size					ui;
	int32					iDrawn;
	int32					iChanged;
	int32					iWhole;
	int32					iInside;
	int32					iTried;
	size					uiOthers;

	cCity.Init();
	MakeCity(&cCity, 11, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	InitTestPaths(&cPaths, &cCity);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 0, 40, 0);
	pcPeople = pSimulation->GetBehaviour();
	ClearParked(&cCity, pcPeople->GetVehicles());
	AssertTrue(pcPeople->NumWhos() > 0);
	sNowhere = GetInsideOf(cCity.GetRecords()->GetLot(0));
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		pcPeople->GetWalkers()->Stop(uiWho);
		pcPeople->SetPlace(uiWho, sNowhere);
	}
	for (uiItem = 0; uiItem < pcPeople->GetItems()->GetItemsEnd(); uiItem++)
	{
		if (pcPeople->GetItems()->IsItem(uiItem) && (pcPeople->GetItems()->GetWhere(uiItem) == IW_Lying))
		{
			pcPeople->GetItems()->Remove(uiItem);	//Nothing anybody dropped is seen with them.
		}
	}
	psPerson = pcPeople->GetWalkers()->Get(0);
	cPictures.Init(NULL);
	cMovers.Init(cCity.GetGrid(), &cStore, NULL);
	cMovers.GetProps()->SetFlames(false);
	//Every object is checked each time one is added in a debug build, which is too slow for an area's pictures, so they're
	//checked once at the end.
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 160, 160);
	sKeep.Init(4, 4);

	//Nobody's out.
	sCell.Init(64, 48);
	pArea->Show(sCell, 40);
	KeepColours(pArea->GetImage(), &auiBefore);
	psPerson->sPlace.Init(64 * PATTERN_SIZE * WALK_UNITS, 48 * PATTERN_SIZE * WALK_UNITS, 0);
	DrawMovers(pArea, &cMovers, &pSimulation);
	AssertSize(0, cMovers.GetSeen()->Num());
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
	auiBefore.Kill();

	//Along the pavements, never more of them than there is, and often all of them.
	pcPeople->GetWalkers()->Start(0, sNowhere, sNowhere);
	psPerson->uiLeg = WK_Street;
	psPerson->sNext.Init(0, 0, 0);
	AssertTrue(pcPeople->GetPeopleShown()->GetShown(0, &sShown));
	iDrawn = (int32)cPictures.Draw(sShown.psWear, sShown.ePose, sShown.uiFacing, 0)->cColours.NumDrawn();
	AssertTrue(iDrawn > 300);
	iWhole = 0;
	iTried = 0;
	for (sCell.y = 5; sCell.y < TEST_CITY_DEPTH - 5; sCell.y += 7)
	{
		for (sCell.x = 5; sCell.x < TEST_CITY_WIDTH - 5; sCell.x += 3)
		{
			if (cPaths.IsWalkable(sCell.x, sCell.y))
			{
				pArea->Show(sCell, 40);
				psPerson->uiLeg = WK_None;
				DrawMovers(pArea, &cMovers, &pSimulation);
				uiOthers = cMovers.GetSeen()->Num();
				pArea->Draw();
				psPerson->uiLeg = WK_Street;
				if (uiOthers != 0)
				{
					continue;		//There's a glass lift, which is always drawn.
				}
				KeepColours(pArea->GetImage(), &auiBefore);
				psPerson->sPlace = cPaths.GetRoom()->GetSpot(sCell, sKeep);
				sFeet = GetMoverPlace(pArea, psPerson->sPlace);
				AssertTrue((abs(sFeet.x - 80) <= CELL_HALF_WIDTH) && (abs(sFeet.y - 80) <= 2 * CELL_HALF_HEIGHT));
				DrawMovers(pArea, &cMovers, &pSimulation);
				AssertSize(1, cMovers.GetSeen()->Num());
				iChanged = CountChangedColours(pArea->GetImage(), &auiBefore);
				AssertTrue(iChanged <= iDrawn);
				iWhole += (iChanged > iDrawn * 9 / 10) ? 1 : 0;
				iTried++;
				pArea->Draw();
				AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
				if (iChanged > iDrawn * 9 / 10)
				{
					TestPreviewTurned(&cMovers, &cPictures, pArea, &pSimulation, 0, &auiBefore);
				}
				auiBefore.Kill();
			}
		}
	}
	AssertTrue(iTried > 20);
	AssertTrue(iWhole > iTried / 4);
	TestAreaWho(&cMovers, pArea, &pSimulation, &auiBefore);

	//In the middle of the buildings.
	iInside = 0;
	for (ui = 0; ui < cCity.GetLayout()->GetLots()->NumElements(); ui++)
	{
		psLot = cCity.GetLayout()->GetLots()->Get(ui);
		sCell.Init((psLot->cRect.msTopLeft.x + psLot->cRect.msBottomRight.x) / 2, (psLot->cRect.msTopLeft.y + psLot->cRect.msBottomRight.y) / 2);
		if (cCity.GetGrid()->GetLevels(sCell.x, sCell.y) > cCity.GetGrid()->GetGroundLevel(sCell.x, sCell.y) + 6)
		{
			pArea->Show(sCell, 40);
			KeepColours(pArea->GetImage(), &auiBefore);
			psPerson->sPlace.Init((sCell.x * PATTERN_SIZE + 4) * WALK_UNITS, (sCell.y * PATTERN_SIZE + 4) * WALK_UNITS, (cCity.GetGrid()->GetGroundHeight(sCell.x, sCell.y) + 2) * WALK_UNITS);
			DrawMovers(pArea, &cMovers, &pSimulation);
			AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
			auiBefore.Kill();
			iInside++;
		}
	}
	AssertTrue(iInside > 3);
	TestPreview(&cMovers, &cPictures, pArea, &pSimulation);

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cMovers.Kill();
	cPictures.Kill();
	pSimulation = NULL;
	cPaths.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCitySimulation(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestPathsJoined();
	TestFootPathsWays();
	TestFootPathsSpots();
	TestSimulationDay();
	TestSimulationSame();
	TestAreaMovers();
	TestPreviewsOn();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

