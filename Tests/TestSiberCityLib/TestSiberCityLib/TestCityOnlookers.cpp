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
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define ONLOOKERS_PEOPLE	2000
#define ONLOOKERS_MINUTES	120
#define ONLOOKERS_REST		60					//Minutes that whoever's stopped has to go on in,
#define ONLOOKERS_ON		(4 * TRAFFIC_CELL)	//as far as this at least, or to wherever they were going.
#define ONLOOKERS_NEAREST	TRAFFIC_CELL		//Nobody watching is nearer than this,
#define ONLOOKERS_MOST		12					//and no more than so many watch one.
#define ONLOOKERS_LINGER	90					//Ticks until the last of them's gone on, once it's over.
#define WAYS_TRIED			2000
#define WAYS_BESIDE			(2 * WAY_SIDE - WAY_CORNER)	//More that a corner costs beside a game cell that's kept off, as it's gone round by the sides.
#define WAYS_KNOWN_FOR		200


//////////////////////////////////////////////////////////////////////////
//
// How long a way is as whoever finds it reckons, and not in game cells: one round a corner has two, and it's shorter than two to a side.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetWayLong(CArrayTemplate<SInt32Vec2>* pasWay)
{
	size	ui;
	int32	iLong;
	bool	bCorner;

	iLong = 0;
	for (ui = 1; ui < pasWay->NumElements(); ui++)
	{
		bCorner = (ui + 1 < pasWay->NumElements()) && (pasWay->Get(ui - 1)->x != pasWay->Get(ui + 1)->x) && (pasWay->Get(ui - 1)->y != pasWay->Get(ui + 1)->y);
		iLong += bCorner ? WAY_CORNER : WAY_SIDE;
		ui += bCorner ? 1 : 0;
	}
	return iLong;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever shuns trouble goes round what's marked, or round a street that's known for it, where that's not much further.  Whoever
// doesn't goes the shortest way as before, and so does everybody once it's over.
//
//////////////////////////////////////////////////////////////////////////
static void TestWaysRound(CCity* pcCity)
{
	Ptr<CCitySimulation>		pSimulation;
	CFootPaths*					pcPaths;
	CArrayTemplate<SInt32Vec2>	asShort;
	CArrayTemplate<SInt32Vec2>	asRound;
	CRandom						cRandom;
	SInt32Vec2					sFrom;
	SInt32Vec2					sTo;
	SInt32Vec2					sMiddle;
	size						ui;
	int32						iTry;
	int32						iWays;
	int32						iRound;
	int32						iKnown;
	int32						iIn;
	int32						iStillIn;
	int32						iFarther;
	int32						iMost;
	int32						iWrong;
	bool						bMarked;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, 200);
	pcPaths = pSimulation->GetPaths();
	asShort.Init();
	asRound.Init();
	cRandom.Init(5);
	for (sMiddle.y = 0; sMiddle.y < pcCity->GetLayout()->GetDepth(); sMiddle.y++)
	{
		for (sMiddle.x = 0; sMiddle.x < pcCity->GetLayout()->GetWidth(); sMiddle.x++)
		{
			pcPaths->SetTrouble(sMiddle.x, sMiddle.y, 0);		//There's been a fight or a theft or two already.
		}
	}
	iWays = 0;
	iRound = 0;
	iKnown = 0;
	iFarther = 0;
	iWrong = 0;
	for (iTry = 0; iTry < WAYS_TRIED; iTry++)
	{
		sFrom.Init(cRandom.Next(0, pcCity->GetLayout()->GetWidth() - 1), cRandom.Next(0, pcCity->GetLayout()->GetDepth() - 1));
		sTo.Init(cRandom.Next(0, pcCity->GetLayout()->GetWidth() - 1), cRandom.Next(0, pcCity->GetLayout()->GetDepth() - 1));
		if (!pcPaths->FindWay(&asShort, sFrom, sTo) || (asShort.NumElements() < 24))
		{
			continue;
		}
		iWays++;
		sMiddle = *asShort.Get(asShort.NumElements() / 2);
		pcPaths->MarkTrouble(sMiddle, true);
		iWrong += (pcPaths->IsMarked(sMiddle) && pcPaths->FindWay(&asRound, sFrom, sTo) && (asRound.NumElements() == asShort.NumElements())) ? 0 : 1;
		iWrong += pcPaths->FindWay(&asRound, sFrom, sTo, 255) ? 0 : 1;
		iIn = 0;
		for (ui = 0; ui < asShort.NumElements(); ui++)
		{
			iIn += pcPaths->IsMarked(*asShort.Get(ui)) ? 1 : 0;
		}
		iStillIn = 0;
		for (ui = 0; ui < asRound.NumElements(); ui++)
		{
			iStillIn += pcPaths->IsMarked(*asRound.Get(ui)) ? 1 : 0;
		}
		iRound += (iStillIn == 0) ? 1 : 0;
		iMost = GetWayLong(&asShort) + iIn * WAY_SHUNNED + (iIn + 2) * WAYS_BESIDE;
		iWrong += (GetWayLong(&asRound) + iStillIn * WAY_SHUNNED > iMost) ? 1 : 0;
		iFarther += (GetWayLong(&asRound) > iMost) ? 1 : 0;
		pcPaths->MarkTrouble(sMiddle, false);
		iWrong += pcPaths->IsMarked(sMiddle) ? 1 : 0;
		pcPaths->MarkTrouble(sMiddle, true);
		pcPaths->UnmarkTroubles();
		iWrong += (!pcPaths->IsMarked(sMiddle) && pcPaths->FindWay(&asRound, sFrom, sTo, 255) && (asRound.NumElements() == asShort.NumElements())) ? 0 : 1;

		pcPaths->SetTrouble(sMiddle.x, sMiddle.y, WAYS_KNOWN_FOR);
		iWrong += (pcPaths->FindWay(&asRound, sFrom, sTo, WAYS_KNOWN_FOR + 1) && (asRound.NumElements() == asShort.NumElements())) ? 0 : 1;
		bMarked = false;
		iWrong += pcPaths->FindWay(&asRound, sFrom, sTo, WAYS_KNOWN_FOR) ? 0 : 1;
		for (ui = 0; ui < asRound.NumElements(); ui++)
		{
			bMarked = bMarked || ((asRound.Get(ui)->x == sMiddle.x) && (asRound.Get(ui)->y == sMiddle.y));
		}
		iKnown += bMarked ? 0 : 1;
		pcPaths->SetTrouble(sMiddle.x, sMiddle.y, 0);
	}
	gcLogger.Info2("Of ", IntToString(iWays), " ways past trouble ", IntToString(iRound), " go round it, and ", IntToString(iKnown), " round a place that's known for it; ", IntToString(iFarther), " are too long and ",
		IntToString(iWrong), " are wrong", NULL);
	AssertTrue(iWays > WAYS_TRIED / 20);
	AssertTrue(iRound * 5 > iWays);
	AssertTrue(iKnown * 3 > iWays);
	AssertInt(0, iFarther);
	AssertInt(0, iWrong);
	cRandom.Kill();
	asRound.Kill();
	asShort.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// In the evening some of those who come by an argument stop to look: from a few steps off, out of the way, a dozen at most, and not
// the timid or anybody who's at work.  Those on an errand or on their way to work stop only for a fight.  They go on when it's over.
//
//////////////////////////////////////////////////////////////////////////
static void TestStopping(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	SCityTrouble*			psTrouble;
	SOnlooker*				psLook;
	CArrayTemplate<uint32>	auiOver;	//By person, the ticks that they've stood for since it was over.
	CArrayTemplate<uint8>	auiStood;	//The same: 1 if they stood a tick ago, 2 if they did with ONLOOKERS_REST to go, and 4 once they've gone on since.
	CArrayTemplate<SInt32Vec3>	asStood;	//The same: where that was.
	uint16					uiWho;
	int32					iTick;
	int32					iWatched;
	int32					iKeptOff;
	int32					iRound;
	int32					iTimid;
	int32					iNear;
	int32					iInWay;
	int32					iBusy;
	int32					iLate;
	int32					iMost;
	int32					iWatching;
	int32					iTurned;
	int32					iStill;
	size					ui;
	bool					bStill;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 19 * 60, ONLOOKERS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	ShowWholeCity(pcPeople, pcCity);
	InitFilled(&auiOver, pcPeople->NumWhos(), (uint32)0);
	InitFilled(&auiStood, pcPeople->NumWhos(), (uint8)0);
	InitFilled(&asStood, pcPeople->NumWhos(), SInt32Vec3(0, 0, 0));
	iWatched = 0;
	iKeptOff = 0;
	iRound = 0;
	iTimid = 0;
	iNear = 0;
	iInWay = 0;
	iBusy = 0;
	iLate = 0;
	iMost = 0;
	iTurned = 0;
	for (iTick = 0; iTick < ONLOOKERS_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psLook = pcPeople->GetOnlookers()->Get(uiWho);
			bStill = pcWalkers->IsStill(uiWho) && !pcPeople->GetTalks()->IsTalking(uiWho);
			iRound += ((psLook->uiDoes == OL_GoesRound) && (*auiOver.Get(uiWho) == 0)) ? 1 : 0;
			psTrouble = pcPeople->GetTroubles()->GetByNumber(psLook->uiNumber);
			*auiOver.Get(uiWho) = (bStill && (psTrouble == NULL)) ? *auiOver.Get(uiWho) + 1 : ((psLook->uiDoes == OL_GoesRound) ? 1 : 0);
			iLate += (bStill && (*auiOver.Get(uiWho) > ONLOOKERS_LINGER)) ? 1 : 0;
			if (bStill && ((*auiStood.Get(uiWho) & 1) == 0))
			{
				iWatched += (psLook->uiDoes == OL_Watches) ? 1 : 0;
				iKeptOff += (psLook->uiDoes == OL_KeepsOff) ? 1 : 0;
				iTimid += ((psLook->uiDoes == OL_Watches) && (GetScaleSide(pcPeople->GetCreature(uiWho)->uiScales, CSC_Bold) == SS_Second)) ? 1 : 0;
				iBusy += (pcPeople->GetWork()->IsWorking(uiWho) || ((pcPeople->GetSteps()->Get(uiWho)->sWant.sReason.uiLevel == BL_Duty) && (psTrouble != NULL) && (psTrouble->uiKind != CTR_Brawl))) ? 1 : 0;
				iNear += ((psTrouble != NULL) && (GetPassFar(psTrouble->sMiddle, pcWalkers->Get(uiWho)->sPlace) < ONLOOKERS_NEAREST)) ? 1 : 0;
				iInWay += ((pSimulation->GetWays()->GetDoors()->GetDoorOf(pcWalkers->GetPlace(uiWho)) == CITY_NONE) && pSimulation->GetTraffic()->GetNetwork()->IsOnCrossing(GetPlaceCell(pcWalkers->GetPlace(uiWho)))) ? 1 : 0;
			}
			*auiStood.Get(uiWho) = (uint8)((*auiStood.Get(uiWho) & 6) | (bStill ? 1 : 0) | ((bStill && (iTick < (ONLOOKERS_MINUTES - ONLOOKERS_REST) * TICKS_IN_MINUTE)) ? 2 : 0));
			if (bStill)
			{
				*asStood.Get(uiWho) = pcWalkers->Get(uiWho)->sPlace;
			}
			*auiStood.Get(uiWho) |= (((*auiStood.Get(uiWho) & 2) != 0) && (!pcWalkers->IsWalking(uiWho) || (GetPassFar(*asStood.Get(uiWho), pcWalkers->Get(uiWho)->sPlace) > ONLOOKERS_ON))) ? 4 : 0;
		}
		for (ui = 0; ui < pcPeople->GetTroubles()->Num(); ui++)
		{
			iWatching = 0;
			for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
			{
				psLook = pcPeople->GetOnlookers()->Get(uiWho);
				iWatching += ((psLook->uiNumber == pcPeople->GetTroubles()->Get(ui)->uiNumber) && (psLook->uiDoes == OL_Watches) && pcWalkers->IsStill(uiWho)) ? 1 : 0;
			}
			iMost = Greater(iMost, iWatching);
		}
	}
	iStill = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iTurned += ((*auiStood.Get(uiWho) & 4) != 0) ? 1 : 0;
		iStill += ((*auiStood.Get(uiWho) & 2) != 0) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(iWatched), " stopped to watch, at most ", IntToString(iMost), " at once, ", IntToString(iKeptOff), " to keep off and ", IntToString(iRound), " went round; ", IntToString(iTimid), " of them timid, ",
		IntToString(iNear), " too near, ", IntToString(iInWay), " on a crossing, ", IntToString(iBusy), " who had no time to, ", IntToString(iLate), " ticks after it was over.  ", IntToString(iTurned), " of ", NULL);
	gcLogger.Info2(IntToString(iStill), " who stopped with an hour to go have gone on", NULL);
	AssertTrue(iWatched > 10);
	AssertTrue(iKeptOff > 0);
	AssertTrue(iRound > 0);
	AssertInt(0, iTimid);
	AssertInt(0, iNear);
	AssertInt(0, iInWay);
	AssertInt(0, iBusy);
	AssertInt(0, iLate);
	AssertTrue(iMost <= ONLOOKERS_MOST);
	AssertTrue(iMost > 1);			//3 as a rule, over ten cities.
	AssertTrue(iTurned * 4 > iStill * 3);
	asStood.Kill();
	auiStood.Kill();
	auiOver.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityOnlookers(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 5, 192, 160);
	TestWaysRound(&cCity);
	TestStopping(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

