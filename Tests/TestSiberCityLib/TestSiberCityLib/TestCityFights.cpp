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
#include "ProceduralLib/PersonTasks.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define FIGHTS_PEOPLE		2000
#define FIGHTS_DAYS			2
#define FIGHTS_LEAST		3					//A day,
#define FIGHTS_MOST			12					//for as many as FIGHTS_PEOPLE.  It's about 7 over eight cities, and of the 50 or so in four of them chance alone makes 7 more or fewer.
#define FIGHTS_WATCHED		90					//Minutes that a whole city's watched for,
#define FIGHTS_STARTED		2					//and between those that are begun in its streets.
#define FIGHTS_WATCHED_MOST	(2 * FIGHTS_WATCHED)	//It's watched on for up to so many until enough have got into the road: from 1 to 13 did in 90 in each of eight towns.
#define FIGHTS_IN_ROAD		2					//That many.
#define FIGHT_TICKS_LEAST	(8 * SIMULATION_TICKS_IN_SECOND)			//As long as a fight's watched for, which begins once they've both stopped for it, up to four seconds late but for the odd one,
#define FIGHT_TICKS_MOST	(15 * SIMULATION_TICKS_IN_SECOND)
#define FIGHT_ROAD_LONGEST	(5 * SIMULATION_TICKS_IN_SECOND)			//and as anybody's in the road for in one.
#define FIGHT_NEAREST		(WALK_UNITS / 2)	//Two who fight aren't in each other.
#define FIGHT_FURTHEST		(TRAFFIC_CELL)		//They're no further apart than this once they've come together.
#define FIGHT_JUMP			48					//As far as either gets in a tick.


//What's known of a fight that was watched.
struct SFightSeen
{
	uint32		uiNumber;	//SCityFight's.
	SInt32Vec2	asWas[2];
	uint16		auiWhos[2];
	uint16		uiBegan;	//Its minute.
	int32		iTicks;
	int32		iInRoad;
	uint16		uiWatching;
	bool		bStreet;
	bool		bArmed;		//One of them has a weapon.
	bool		bSeen;		//This tick.
};


//////////////////////////////////////////////////////////////////////////
//
// Whether either of them has something to show or use, which can end a fight as soon as it's begun.
//
//////////////////////////////////////////////////////////////////////////
static bool IsArmedFight(CCityBehaviour* pcPeople, uint16 uiWho, uint16 uiOther) { return (pcPeople->GetWeapons()->Get(uiWho) != WE_None) || (pcPeople->GetWeapons()->Get(uiOther) != WE_None); }


//////////////////////////////////////////////////////////////////////////
//
// Counts those of so many days in a city, and how many end before or after they should.
//
//////////////////////////////////////////////////////////////////////////
static void CountFights(int32 iSeed, int32* piFights, int32* piPeople, int32* piShort, int32* piLong)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SFight*					psFight;
	CArrayTemplate<uint16>	auiBegan;	//By person who began one, the ticks since.
	CArrayTemplate<uint8>	auiArmed;	//Whether it was with a weapon.
	uint16					uiNone;
	uint16					uiWho;
	int32					iTick;
	size					ui;

	uiNone = 0;
	cCity.Init();
	MakeCity(&cCity, iSeed, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 8 * 60, FIGHTS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	*piPeople += pcPeople->NumWhos();
	auiBegan.Init();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		auiBegan.Add(&uiNone);
	}
	InitFilled(&auiArmed, pcPeople->NumWhos(), (uint8)0);
	for (iTick = 0; iTick < FIGHTS_DAYS * 24 * 60 * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		if (iTick % TICKS_IN_MINUTE != 0)
		{
			continue;
		}
		for (ui = 0; ui < pcPeople->GetFights()->Num(); ui++)
		{
			psFight = pcPeople->GetFights()->Get(ui);
			uiWho = psFight->uiWho;
			*piFights += (*auiBegan.Get(uiWho) == 0) ? 1 : 0;
			*auiArmed.Get(uiWho) = (uint8)(((*auiBegan.Get(uiWho) == 0) ? 0 : *auiArmed.Get(uiWho)) | (IsArmedFight(pcPeople, uiWho, psFight->uiOther) ? 1 : 0));
			(*auiBegan.Get(uiWho))++;
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if ((*auiBegan.Get(uiWho) != 0) && !pcPeople->GetFights()->IsFighting(uiWho))
			{
				*piShort += ((*auiBegan.Get(uiWho) < FIGHT_LEAST - 1) && (*auiArmed.Get(uiWho) == 0)) ? 1 : 0;
				*piLong += (*auiBegan.Get(uiWho) > FIGHT_MOST) ? 1 : 0;
				*auiBegan.Get(uiWho) = 0;
			}
		}
	}
	auiArmed.Kill();
	auiBegan.Kill();
	pSimulation = NULL;
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// There are 3 to 7 a day for each 2,000 people, and some more in a city's first days, of 7 to 10 minutes each.  Hardly any go on
// when somebody's got away, and only one with a weapon is over sooner.  One city may have four times as many as another, so it's four together.
//
//////////////////////////////////////////////////////////////////////////
static void TestFightsEachDay(void)
{
	static const int32	aiSeeds[] = {2, 3, 5, 8};
	int32				iFights;
	int32				iPeople;
	int32				iShort;
	int32				iLong;
	size				ui;

	iFights = 0;
	iPeople = 0;
	iShort = 0;
	iLong = 0;
	for (ui = 0; ui < sizeof(aiSeeds) / sizeof(aiSeeds[0]); ui++)
	{
		CountFights(aiSeeds[ui], &iFights, &iPeople, &iShort, &iLong);
	}
	gcLogger.Info2(IntToString(iFights), " fights in ", IntToString(FIGHTS_DAYS), " days among ", IntToString(iPeople), " people, ", IntToString(iShort), " cut short", NULL);
	AssertTrue(iFights * FIGHTS_PEOPLE >= FIGHTS_LEAST * FIGHTS_DAYS * iPeople);
	AssertTrue(iFights * FIGHTS_PEOPLE <= FIGHTS_MOST * FIGHTS_DAYS * iPeople);
	AssertTrue(iShort * 20 <= iFights);
	AssertInt(0, iLong);
}


//////////////////////////////////////////////////////////////////////////
//
// Two who meet on the pavement go for each other, if there are any, looking from one of them on.
//
//////////////////////////////////////////////////////////////////////////
static void StartOneInStreet(CCityBehaviour* pcPeople, uint16 uiFrom)
{
	CCityWalkers*	pcWalkers;
	uint16			uiWho;
	uint16			uiOther;
	size			ui;
	size			uiNext;

	pcWalkers = pcPeople->GetWalkers();
	for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
	{
		uiWho = pcWalkers->GetWalking((ui + uiFrom) % pcWalkers->NumWalking());
		if (!pcWalkers->IsSeen(uiWho) || (pcWalkers->Get(uiWho)->uiLeg != WK_Street))
		{
			continue;
		}
		for (uiNext = 0; uiNext < pcWalkers->NumWalking(); uiNext++)
		{
			uiOther = pcWalkers->GetWalking(uiNext);
			if ((uiOther != uiWho) && pcWalkers->IsSeen(uiOther) && (pcWalkers->Get(uiOther)->uiLeg == WK_Street) && (GetPassFar(pcWalkers->Get(uiWho)->sPlace, pcWalkers->Get(uiOther)->sPlace) < 2 * TRAFFIC_CELL) && pcPeople->GetFights()->Start(uiWho, uiOther))
			{
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that are watched last 12 to 15 seconds from when they begin, but for the odd one where somebody's frightened enough to run sooner.  The two of
// them stay by each other and never jump, somebody stops to look at most of those in the street, and whoever's pushed into the road
// is out of it again within 5 seconds.
//
//////////////////////////////////////////////////////////////////////////
static void TestFightsWatched(void)
{
	CCity						cCity;
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CCityFights*				pcFights;
	CCityTroubles*				pcTroubles;
	CArrayTemplate<SFightSeen>	asSeen;
	SFightSeen*					psSeen;
	SFightSeen					sSeen;
	SCityFight*					psFight;
	SPersonShown				sShown;
	size						ui;
	size						uiSeen;
	int32						iTick;
	int32						iFar;
	int32						i;
	int32						iDone;
	int32						iStreet;
	int32						iWatched;
	int32						iRoad;
	int32						iWrongFar;
	int32						iJumps;
	int32						iWrongShown;
	int32						iWrongLong;
	int32						iRan;
	int32						iLate;
	int32						iArmed;
	int32						iMinutes;
	bool						bRan;
	int32						iLongInRoad;

	cCity.Init();
	MakeCity(&cCity, 6, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 17 * 60, FIGHTS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcPeople->SetShown(SInt32Vec2(cCity.GetLayout()->GetWidth() / 2, cCity.GetLayout()->GetDepth() / 2), cCity.GetLayout()->GetWidth());
	pcFights = pcPeople->GetFightsSeen();
	pcTroubles = pcPeople->GetTroubles();
	asSeen.Init();
	iDone = 0;
	iStreet = 0;
	iWatched = 0;
	iRoad = 0;
	iWrongFar = 0;
	iJumps = 0;
	iWrongShown = 0;
	iWrongLong = 0;
	iRan = 0;
	iArmed = 0;
	iLate = 0;
	iLongInRoad = 0;
	for (iTick = 0; (iTick < FIGHTS_WATCHED * TICKS_IN_MINUTE) || ((iRoad < FIGHTS_IN_ROAD) && (iTick < FIGHTS_WATCHED_MOST * TICKS_IN_MINUTE)); iTick++)
	{
		if (iTick % (FIGHTS_STARTED * TICKS_IN_MINUTE) == 0)
		{
			StartOneInStreet(pcPeople, (uint16)(iTick * 7));
		}
		pSimulation->Tick();
		for (ui = 0; ui < asSeen.NumElements(); ui++)
		{
			asSeen.Get(ui)->bSeen = false;
		}
		for (ui = 0; ui < pcFights->Num(); ui++)
		{
			psFight = pcFights->Get(ui);
			psSeen = NULL;
			for (uiSeen = 0; uiSeen < asSeen.NumElements(); uiSeen++)
			{
				psSeen = (asSeen.Get(uiSeen)->uiNumber == psFight->uiNumber) ? asSeen.Get(uiSeen) : psSeen;
			}
			if (psSeen == NULL)
			{
				sSeen.uiNumber = psFight->uiNumber;
				sSeen.asWas[0] = psFight->asWho[0].sFeet;
				sSeen.asWas[1] = psFight->asWho[1].sFeet;
				sSeen.auiWhos[0] = psFight->asWho[0].uiWho;
				sSeen.auiWhos[1] = psFight->asWho[1].uiWho;
				sSeen.uiBegan = psFight->uiBegan;
				sSeen.iTicks = 0;
				sSeen.iInRoad = 0;
				sSeen.uiWatching = 0;
				sSeen.bArmed = IsArmedFight(pcPeople, sSeen.auiWhos[0], sSeen.auiWhos[1]);
				sSeen.bStreet = (psFight->iStorey == 0) && (pcPeople->GetParts()->pcWays->GetRoomAt(psFight->sPlace) == CITY_NONE);
				psSeen = asSeen.Add(&sSeen);
			}
			psSeen->bSeen = true;
			psSeen->iTicks++;
			psSeen->iInRoad += (pcFights->IsInRoad(psFight->asWho[0].sFeet) || pcFights->IsInRoad(psFight->asWho[1].sFeet)) ? 1 : 0;
			iFar = Greater(abs(psFight->asWho[0].sFeet.x - psFight->asWho[1].sFeet.x), abs(psFight->asWho[0].sFeet.y - psFight->asWho[1].sFeet.y));
			iWrongFar += ((psFight->iTicks > 0) && ((iFar < FIGHT_NEAREST) || (iFar > FIGHT_FURTHEST))) ? 1 : 0;
			for (i = 0; i < 2; i++)
			{
				iFar = Greater(abs(psFight->asWho[i].sFeet.x - psSeen->asWas[i].x), abs(psFight->asWho[i].sFeet.y - psSeen->asWas[i].y));
				iJumps += (iFar > FIGHT_JUMP) ? 1 : 0;
				psSeen->asWas[i] = psFight->asWho[i].sFeet;
				iWrongShown += (!pcPeople->GetFights()->IsFighting(psFight->asWho[i].uiWho) || !pcPeople->GetPeopleShown()->GetShown(psFight->asWho[i].uiWho, &sShown) || (sShown.sPlace.x != psFight->asWho[i].sFeet.x) || (sShown.sPlace.y != psFight->asWho[i].sFeet.y)) ? 1 : 0;
			}
			for (uiSeen = 0; uiSeen < pcTroubles->Num(); uiSeen++)
			{
				psSeen->uiWatching = (pcTroubles->Get(uiSeen)->uiWho == psFight->asWho[0].uiWho) ? Greater(psSeen->uiWatching, pcTroubles->Get(uiSeen)->uiWatching) : psSeen->uiWatching;
			}
		}
		for (ui = asSeen.NumElements(); ui > 0; ui--)
		{
			psSeen = asSeen.Get(ui - 1);
			if (psSeen->bSeen)
			{
				continue;
			}
			iArmed += psSeen->bArmed ? 1 : 0;
			iDone++;
			bRan = (psSeen->iTicks < FIGHT_TICKS_LEAST) && ((pcPeople->GetTaskOf(psSeen->auiWhos[0]) == CTA_Leave) || (pcPeople->GetTaskOf(psSeen->auiWhos[1]) == CTA_Leave));
			iRan += (bRan && !psSeen->bArmed) ? 1 : 0;
			iMinutes = (uint16)(pcPeople->GetNow() - psSeen->uiBegan);
			iWrongLong += (!bRan && (((iMinutes < FIGHT_LEAST) && !psSeen->bArmed) || (psSeen->iTicks > FIGHT_TICKS_MOST))) ? 1 : 0;
			iLate += (!bRan && !psSeen->bArmed && (psSeen->iTicks < FIGHT_TICKS_LEAST)) ? 1 : 0;
			iLongInRoad += (psSeen->iInRoad > FIGHT_ROAD_LONGEST) ? 1 : 0;
			iStreet += psSeen->bStreet ? 1 : 0;
			iWatched += (psSeen->bStreet && (psSeen->uiWatching > 0)) ? 1 : 0;
			iRoad += (psSeen->iInRoad > 0) ? 1 : 0;
			asSeen.RemoveAt(ui - 1, false);
		}
	}
	gcLogger.Info2("Of ", IntToString(iDone), " fights watched ", IntToString(iStreet), " were in the street, ", IntToString(iWatched), " of them with people stopping to look and ", IntToString(iRoad), " getting into the road.  ", IntToString(iArmed), " were with a weapon, and of the others ", IntToString(iRan), " ran early", NULL);
	AssertTrue(iDone > 20);
	AssertTrue(iStreet > 15);
	AssertTrue(iRoad >= FIGHTS_IN_ROAD);	//Only those that begin near a kerb may.
	AssertTrue(iWatched * 10 >= iStreet * 3);		//Over half in eight towns together, and from 35 in 100 in one.
	AssertInt(0, iWrongFar);
	AssertInt(0, iJumps);
	AssertInt(0, iWrongShown);
	AssertInt(0, iWrongLong);
	AssertTrue(iRan * 20 <= iDone);
	AssertTrue(iLate * 20 <= iDone);
	AssertInt(0, iLongInRoad);
	asSeen.Kill();
	pSimulation = NULL;
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityFights(void)
{
	BeginTests();
	ObjectsInit();

	TestFightsEachDay();
	TestFightsWatched();

	ObjectsKill(false);
	TestStatistics();
}

