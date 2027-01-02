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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/City.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CityWalkers.h"
#include "SiberCityLib/MoverOrder.h"
#include "SiberCityLib/PersonCard.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_WIDTH			128
#define TEST_DEPTH			96
#define PASSING_MOST		32
#define PASSING_TICKS		6000	//Enough for anybody to get there, with others in their way.
#define PASSING_THROUGH		48		//Two whose middles are nearer than this are in one place.
#define PASSING_BRUSH		2		//Ticks that two who squeeze past each other in a narrow way may be a little nearer than that.
#define STREET_LONG			14		//Game cells.
#define CORNER_TRIPS		6
#define MEETINGS_MINUTES	150		//Of an evening: until some have given up on a way.
#define JAMMED_MINUTES		30
#define QUARREL_OPEN		2		//Game cells to each side of two who have it out that the ground beside a pavement is open for.
#define QUARREL_STUCK		30		//Ticks that anybody's stuck for at most where there's a way round: one second, and until they've turned.
#define QUARREL_ROUND		180		//And how much longer it may take them to get there.
#define QUARREL_ASIDE		100		//WALK_UNITS that each of them is from the middle of the pavement.
#define STRAIGHT_TRIES		400
#define STRAIGHT_OFF		2		//WALK_UNITS: what's lost by working in whole ones.


struct STestPassing : public STestCity
{
	CCityWalkers	cWalkers;
};


//How some people got on who all walked at once.
struct SPassingRun
{
	int32	iThere;
	int32	iTicks;			//Until the last of them was.
	int32	iTurns;
	int32	iHeadOn;		//Ticks that two who go opposite ways were in one place, when neither pushed by nor was in a crowd.
	int32	iTooFast;
	int32	iNearest;		//That any two got who weren't setting off or there.
	int32	iSqueezes;
	int32	iJumps;			//Times that anybody was drawn turning by more than 30 degrees in a tick.
	uint32	uiWays;			//Those of VEHICLE_HEADINGS that they were drawn facing, a bit each.
};


//How somebody got by two who have it out.
struct SQuarrelRun
{
	int32	iTicks;
	int32	iStuck;			//The longest that they were at less than half their pace for.
	int32	iNearest;		//That they came to either.
	int32	iJumps;			//Ticks in which they went further than they can walk.
};


//////////////////////////////////////////////////////////////////////////
//
// Whether how near someone is to others is their own doing: not where they set off or where they're to be.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnTheWay(CCityWalkers* pcWalkers, uint16 uiWho)
{
	SCityWalker*	psWalker;
	SInt32Vec2		sFrom;
	SInt32Vec2		sGoal;

	psWalker = pcWalkers->Get(uiWho);
	sFrom = GetPlaceFine(psWalker->sFrom);
	sGoal = GetPlaceFine(psWalker->sGoal);
	return pcWalkers->IsWalking(uiWho) && pcWalkers->IsSeen(uiWho) &&
		(Greater(abs(psWalker->sPlace.x - sFrom.x * WALK_UNITS), abs(psWalker->sPlace.y - sFrom.y * WALK_UNITS)) > 4 * WALK_UNITS) &&
		(Greater(abs(psWalker->sPlace.x - sGoal.x * WALK_UNITS), abs(psWalker->sPlace.y - sGoal.y * WALK_UNITS)) > 4 * WALK_UNITS);
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody sets off in the same tick.
//
//////////////////////////////////////////////////////////////////////////
static void RunPassing(STestPassing* psCity, SPlace* asFrom, SPlace* asTo, uint16 uiNum, SPassingRun* psRun)
{
	CArrayTemplate<uint16>	auiArrived;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	SCityWalker*			psOther;
	SInt32Vec3				asBefore[PASSING_MOST];
	uint8					auiFacing[PASSING_MOST];
	uint8					auiHeading[PASSING_MOST];
	uint8					uiHeading;
	uint8					uiRound;
	uint16					ui;
	uint16					uiOther;
	int32					iFar;

	memset(psRun, 0, sizeof(SPassingRun));
	psRun->iNearest = INT32_MAX;
	pcWalkers = &psCity->cWalkers;
	pcWalkers->Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, uiNum, 3);
	pcWalkers->SetShown(GetPlaceCell(asFrom[0]), 60);
	auiArrived.Init();
	for (ui = 0; ui < uiNum; ui++)
	{
		pcWalkers->Start(ui, asFrom[ui], asTo[ui]);
		auiFacing[ui] = 0xff;
	}
	for (; (psRun->iTicks < PASSING_TICKS) && (psRun->iThere < uiNum); psRun->iTicks++)
	{
		for (ui = 0; ui < uiNum; ui++)
		{
			asBefore[ui] = pcWalkers->Get(ui)->sPlace;
		}
		pcWalkers->Tick(&auiArrived);
		psRun->iThere += (int32)auiArrived.NumElements();
		for (ui = 0; ui < uiNum; ui++)
		{
			psWalker = pcWalkers->Get(ui);
			if (!IsOnTheWay(pcWalkers, ui))
			{
				continue;
			}
			psRun->iTurns += ((auiFacing[ui] != 0xff) && (auiFacing[ui] != psWalker->uiFacing)) ? 1 : 0;
			uiHeading = pcWalkers->GetHeadingShown(ui);
			uiRound = (uint8)((auiFacing[ui] != 0xff) ? (uiHeading + VEHICLE_HEADINGS - auiHeading[ui]) % VEHICLE_HEADINGS : 0);
			psRun->iJumps += ((uiRound > 1) && (uiRound < VEHICLE_HEADINGS - 1)) ? 1 : 0;
			psRun->uiWays |= 1u << uiHeading;
			auiHeading[ui] = uiHeading;
			auiFacing[ui] = psWalker->uiFacing;
			iFar = GetWalkFar(psWalker->sPlace, asBefore[ui]);
			psRun->iTooFast += ((iFar > psWalker->uiPace) && (iFar < 2 * TRAFFIC_CELL)) ? 1 : 0;
			for (uiOther = (uint16)(ui + 1); uiOther < uiNum; uiOther++)
			{
				psOther = pcWalkers->Get(uiOther);
				if (!IsOnTheWay(pcWalkers, uiOther) || (abs(psOther->sPlace.z - psWalker->sPlace.z) > 2 * WALK_UNITS))
				{
					continue;
				}
				iFar = GetPassFar(psWalker->sPlace, psOther->sPlace);
				psRun->iNearest = Lesser(psRun->iNearest, iFar);
				psRun->iHeadOn += ((iFar < PASSING_THROUGH) && ((psWalker->uiFacing ^ psOther->uiFacing) == 2) && (psWalker->sPassing.uiSqueeze == 0) && (psOther->sPassing.uiSqueeze == 0) &&
					!psWalker->sPassing.bCrowd && !psOther->sPassing.bCrowd) ? 1 : 0;
			}
		}
	}
	psRun->iSqueezes = (int32)pcWalkers->GetPassing()->NumSqueezes();
	auiArrived.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a place is, how far it is to another and what's to the left on the way there.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlaceSums(void)
{
	SInt32Vec3	sPlace;
	SInt32Vec3	sBeside;
	SInt32Vec2	sLeft;

	sPlace.Init(3 * TRAFFIC_CELL + 5 * WALK_UNITS + 7, 2 * TRAFFIC_CELL + WALK_UNITS - 1, 900);
	AssertInt(3, GetWalkCell(sPlace).x);
	AssertInt(2, GetWalkCell(sPlace).y);
	AssertInt(3 * PATTERN_SIZE + 5, GetWalkFine(sPlace).x);
	AssertInt(2 * PATTERN_SIZE, GetWalkFine(sPlace).y);
	AssertInt(sPlace.x, GetFlat(sPlace).x);
	AssertInt(sPlace.y, GetFlat(sPlace).y);
	AssertInt(9, GetLongerWay(SInt32Vec2(4, 20), SInt32Vec2(7, 11)));
	AssertInt(9, GetLongerWay(SInt32Vec2(20, 7), SInt32Vec2(11, 4)));
	AssertInt(9, GetWalkFar(SInt32Vec3(4, 20, 0), SInt32Vec3(7, 11, 5000)));

	//What's left of north is west, and of east north.
	sLeft = GetPassLeft(SInt32Vec3(100, 900, 0), SInt32Vec3(100, 300, 0));
	AssertInt(-256, sLeft.x);
	AssertInt(0, sLeft.y);
	sLeft = GetPassLeft(SInt32Vec3(100, 900, 0), SInt32Vec3(700, 900, 4000));
	AssertInt(0, sLeft.x);
	AssertInt(-256, sLeft.y);
	AssertInt(-96, GetPassOffset(sLeft, 96).y);
	AssertInt(96, GetPassOffset(sLeft, -96).y);
	sBeside = GetPassBeside(sPlace, sLeft, -96);
	AssertInt(sPlace.x, sBeside.x);
	AssertInt(sPlace.y + 96, sBeside.y);
	AssertInt(sPlace.z, sBeside.z);
	sLeft = GetPassLeft(sPlace, sPlace);
	AssertInt(0, sLeft.x);
	AssertInt(0, sLeft.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The next stretch of pavement, from a cell on, that goes straight and is two wide.  Its first cell is left in psFrom.
//
//////////////////////////////////////////////////////////////////////////
static bool FindStreet(STestPassing* psCity, SInt32Vec2* psFrom)
{
	SInt32Vec2	sSize;
	int32		i;
	bool		bClear;

	sSize.Init(TEST_WIDTH, TEST_DEPTH);
	for (;;)
	{
		psFrom->x++;
		if (psFrom->x + STREET_LONG >= sSize.x)
		{
			psFrom->x = 0;
			psFrom->y++;
		}
		if (psFrom->y + 1 >= sSize.y)
		{
			return false;
		}
		bClear = true;
		for (i = 0; bClear && (i <= STREET_LONG); i++)
		{
			bClear = psCity->cPaths.IsWalkable(psFrom->x + i, psFrom->y) && psCity->cPaths.IsWalkable(psFrom->x + i, psFrom->y + 1) &&
				(psCity->cCity.GetLayout()->GetGround(psFrom->x + i, psFrom->y) == psCity->cCity.GetLayout()->GetGround(psFrom->x, psFrom->y));
		}
		if (bClear)
		{
			return true;
		}
	}
}


/** Somebody by themselves keeps to the straight line to each place that they walk to, however long it is. **/
static void TestStraightLines(STestPassing* psCity)
{
	CArrayTemplate<uint16>	auiArrived;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	SInt32Vec3				sFrom;
	SInt32Vec3				sTo;
	SInt32Vec3				sLine;
	SInt32Vec2				sCell;
	SInt32Vec2				sOther;
	int32					iTrips;
	int32					iTick;
	int32					iWhole;
	int32					iLeft;
	int32					iMostOff;
	int32					iLongest;
	int32					i;

	pcWalkers = &psCity->cWalkers;
	auiArrived.Init();
	iTrips = 0;
	iMostOff = 0;
	iLongest = 0;
	for (i = 0; i < STRAIGHT_TRIES; i++)
	{
		sCell.Init(i * 37 % TEST_WIDTH, i * 53 % TEST_DEPTH);
		sOther.Init(i * 71 % TEST_WIDTH, (i * 29 + 40) % TEST_DEPTH);
		if (!psCity->cPaths.IsWalkable(sCell.x, sCell.y) || !psCity->cPaths.IsWalkable(sOther.x, sOther.y))
		{
			continue;
		}
		iTrips++;
		pcWalkers->Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, 1, 3);
		pcWalkers->SetShown(sCell, TEST_WIDTH);
		pcWalkers->Start(0, GetStreetPlace(sCell), GetStreetPlace(sOther));
		psWalker = pcWalkers->Get(0);
		sTo.Init(0, 0, 0);
		sFrom.Init(0, 0, 0);
		for (iTick = 0; (iTick < PASSING_TICKS) && pcWalkers->IsWalking(0); iTick++)
		{
			sLine = psWalker->GetLine();
			if ((psWalker->uiLeg != WK_Street) || (sTo.x != psWalker->sNext.x) || (sTo.y != psWalker->sNext.y))
			{
				sFrom = sLine;
				sTo = psWalker->sNext;
			}
			iWhole = Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y));
			iLeft = Greater(abs(sTo.x - sLine.x), abs(sTo.y - sLine.y));
			if ((psWalker->uiLeg == WK_Street) && (iWhole > 0))
			{
				iLongest = Greater(iLongest, iWhole);
				iMostOff = Greater(iMostOff, abs(sTo.x - (sTo.x - sFrom.x) * iLeft / iWhole - sLine.x));
				iMostOff = Greater(iMostOff, abs(sTo.y - (sTo.y - sFrom.y) * iLeft / iWhole - sLine.y));
			}
			pcWalkers->Tick(&auiArrived);
		}
	}
	gcLogger.Info2("On ", IntToString(iTrips), " walks nobody was further than ", IntToString(iMostOff), " from their line, the longest of ", IntToString(iLongest), NULL);
	AssertTrue(iTrips > 5);
	AssertTrue(iLongest > 8 * TRAFFIC_CELL);
	AssertTrue(iMostOff <= STRAIGHT_OFF);
	auiArrived.Kill();
}


/** Two who come towards each other along a pavement go by with room between them, hardly later than by themselves and without turning any more. **/
static void TestPassingInStreet(STestPassing* psCity)
{
	SPassingRun	sAlone;
	SPassingRun	sBoth;
	SInt32Vec2	sCell;
	SPlace		asFrom[2];
	SPlace		asTo[2];
	int32		iStreets;

	sCell.Init(0, 0);
	for (iStreets = 0; (iStreets < 12) && FindStreet(psCity, &sCell); iStreets++)
	{
		asFrom[0] = GetStreetPlace(sCell);
		asTo[0] = GetStreetPlace(SInt32Vec2(sCell.x + STREET_LONG, sCell.y));
		asFrom[1] = asTo[0];
		asTo[1] = asFrom[0];
		RunPassing(psCity, asFrom, asTo, 1, &sAlone);
		RunPassing(psCity, asFrom, asTo, 2, &sBoth);
		AssertInt(1, sAlone.iThere);
		AssertInt(2, sBoth.iThere);
		AssertInt(0, sBoth.iHeadOn);
		AssertInt(0, sBoth.iTooFast);
		AssertInt(0, sBoth.iSqueezes);
		AssertTrue(sBoth.iNearest >= PASS_NEAREST_CLOSE);
		AssertTrue(sBoth.iTurns <= 2 * sAlone.iTurns);
		sCell.x += STREET_LONG;
		sCell.y++;
	}
	AssertTrue(iStreets > 3);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a stretch of pavement goes straight and is one wide, with walls on both sides of it, or, if bOpen, the open ground of a park or a yard on
// one side of its middle.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPavement(CFootPaths* pcPaths, SInt32Vec2 sFrom, SInt32Vec2 sStep, bool bOpen)
{
	SInt32Vec2	sAt;
	SInt32Vec2	sBeside;
	int32		iOpen;
	int32		iSide;
	int32		i;

	iOpen = 0;
	for (i = 0; i <= STREET_LONG; i++)
	{
		sAt.Init(sFrom.x + sStep.x * i, sFrom.y + sStep.y * i);
		if (!pcPaths->IsWalkable(sAt.x, sAt.y) || pcPaths->IsYard(sAt.x, sAt.y))
		{
			return false;
		}
		for (iSide = -1; iSide <= 1; iSide += 2)
		{
			sBeside.Init(sAt.x + sStep.y * iSide, sAt.y + sStep.x * iSide);
			if (!pcPaths->IsWalkable(sBeside.x, sBeside.y) || (bOpen && (abs(i - STREET_LONG / 2) > QUARREL_OPEN)))
			{
				continue;
			}
			if (!bOpen || !pcPaths->IsYard(sBeside.x, sBeside.y))
			{
				return false;
			}
			iOpen += pcPaths->CanStep(sAt.x, sAt.y, sBeside.x, sBeside.y) ? 1 : 0;
		}
	}
	return !bOpen || (iOpen == 2 * QUARREL_OPEN + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The next of those from a cell on, either way.  Its first cell is left in psFrom, and the way it goes in psStep.
//
//////////////////////////////////////////////////////////////////////////
static bool FindPavement(STestPassing* psCity, bool bOpen, SInt32Vec2* psFrom, SInt32Vec2* psStep)
{
	for (;;)
	{
		psFrom->x++;
		if (psFrom->x >= TEST_WIDTH)
		{
			psFrom->x = 0;
			psFrom->y++;
		}
		if (psFrom->y >= TEST_DEPTH)
		{
			return false;
		}
		psStep->Init(1, 0);
		if (IsPavement(&psCity->cPaths, *psFrom, *psStep, bOpen))
		{
			return true;
		}
		psStep->Init(0, 1);
		if (IsPavement(&psCity->cPaths, *psFrom, *psStep, bOpen))
		{
			return true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody walks a stretch of pavement with two who have it out all across the middle of it, or with nobody there.
//
//////////////////////////////////////////////////////////////////////////
static void WalkPastQuarrel(STestPassing* psCity, SInt32Vec2 sCell, SInt32Vec2 sStep, bool bQuarrel, SQuarrelRun* psRun)
{
	CArrayTemplate<uint16>	auiArrived;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	SInt32Vec3				sMiddle;
	SInt32Vec3				sWas;
	SPlace					sTo;
	uint16					uiOther;
	int32					iStood;
	int32					iAside;

	pcWalkers = &psCity->cWalkers;
	pcWalkers->Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, 3, 3);
	pcWalkers->SetShown(sCell, 60);
	sTo = GetStreetPlace(SInt32Vec2(sCell.x + sStep.x * STREET_LONG, sCell.y + sStep.y * STREET_LONG));
	sMiddle = psCity->cPaths.GetRoom()->GetSpot(SInt32Vec2(sCell.x + sStep.x * STREET_LONG / 2, sCell.y + sStep.y * STREET_LONG / 2), SInt32Vec2(PATTERN_SIZE / 2, PATTERN_SIZE / 2));
	auiArrived.Init();
	pcWalkers->Start(0, GetStreetPlace(sCell), sTo);
	for (uiOther = 1; bQuarrel && (uiOther <= 2); uiOther++)
	{
		pcWalkers->Start(uiOther, GetStreetPlace(GetWalkCell(sMiddle)), sTo);
	}
	pcWalkers->Tick(&auiArrived);
	for (uiOther = 1; bQuarrel && (uiOther <= 2); uiOther++)
	{
		iAside = (uiOther == 1) ? QUARREL_ASIDE : -QUARREL_ASIDE;
		psWalker = pcWalkers->Get(uiOther);
		psWalker->sPlace.Init(sMiddle.x + sStep.y * iAside, sMiddle.y + sStep.x * iAside, sMiddle.z);
		psWalker->sPassing.uiState = PS_Blocked;
		psWalker->sPassing.uiFor = (uint16)(3 - uiOther);
	}
	pcWalkers->GetMeetings()->SetBlockedFor(1, 2, PASSING_TICKS);

	iStood = 0;
	psRun->iStuck = 0;
	psRun->iNearest = INT32_MAX;
	psRun->iJumps = 0;
	psWalker = pcWalkers->Get(0);
	for (psRun->iTicks = 1; (psRun->iTicks < PASSING_TICKS) && pcWalkers->IsWalking(0); psRun->iTicks++)
	{
		sWas = psWalker->sPlace;
		pcWalkers->Tick(&auiArrived);
		psRun->iJumps += (GetWalkFar(psWalker->sPlace, sWas) > psWalker->uiPace) ? 1 : 0;
		iStood = (GetWalkFar(psWalker->sPlace, sWas) * 2 < psWalker->uiPace) ? iStood + 1 : 0;
		psRun->iStuck = Greater(psRun->iStuck, iStood);
		for (uiOther = 1; bQuarrel && (uiOther <= 2); uiOther++)
		{
			psRun->iNearest = Lesser(psRun->iNearest, GetPassFar(psWalker->sPlace, pcWalkers->Get(uiOther)->sPlace));
		}
	}
	auiArrived.Kill();
}


/** Whoever comes up behind two who have it out all across a pavement beside a park goes round them by the park once they've been stuck for a second.  Between two walls there's no other way, and they wait until they push by. **/
static void TestPastQuarrel(STestPassing* psCity)
{
	SQuarrelRun	sAlone;
	SQuarrelRun	sPast;
	SInt32Vec2	sCell;
	SInt32Vec2	sStep;
	int32		iStreets;
	int32		iOpen;

	for (iOpen = 1; iOpen >= 0; iOpen--)
	{
		sCell.Init(-1, 0);
		for (iStreets = 0; (iStreets < 12) && FindPavement(psCity, iOpen == 1, &sCell, &sStep); iStreets++)
		{
			WalkPastQuarrel(psCity, sCell, sStep, false, &sAlone);
			WalkPastQuarrel(psCity, sCell, sStep, true, &sPast);
			gcLogger.Info2((iOpen == 1) ? "By a park at " : "Between walls at ", IntToString(sCell.x), ", ", IntToString(sCell.y), " by a quarrel in ", IntToString(sPast.iTicks), " ticks instead of ", IntToString(sAlone.iTicks), ", stuck for ",
				IntToString(sPast.iStuck), " and as near as ", IntToString(sPast.iNearest), NULL);
			AssertInt(0, sPast.iJumps);
			AssertTrue(sPast.iTicks < ((iOpen == 1) ? sAlone.iTicks + QUARREL_ROUND : PASSING_TICKS));
			AssertTrue((iOpen == 0) || (sPast.iStuck <= QUARREL_STUCK));
			AssertTrue((iOpen == 0) || (sPast.iNearest >= PASS_NEAREST_CLOSE));
		}
		AssertTrue(iStreets > 3);
	}
}


/** Whoever comes up behind somebody who stands in their way in a building goes round them, where there's a way to. **/
static void TestPastStander(STestPassing* psCity)
{
	CArrayTemplate<SIndoorStep>	asWay;
	CArrayTemplate<SIndoorStep>	asRound;
	CArrayTemplate<uint16>		auiArrived;
	CCityWalkers*				pcWalkers;
	SCityWalker*				psWalker;
	SStreetDoor*				psDoor;
	SInt32Vec3					sStander;
	SInt32Vec3					sWas;
	SInt32Vec2					sIn;
	SPlace						sFrom;
	SPlace						sTo;
	size						uiDoor;
	int32						iTick;
	int32						iStood;
	int32						iStuck;
	int32						iNearest;
	int32						iRound;
	int32						iThrough;
	int32						iLongest;

	pcWalkers = &psCity->cWalkers;
	asWay.Init();
	asRound.Init();
	auiArrived.Init();
	iRound = 0;
	iThrough = 0;
	iLongest = 0;
	for (uiDoor = 1; uiDoor < psCity->cWays.GetDoors()->NumDoors(); uiDoor++)
	{
		psDoor = psCity->cWays.GetDoors()->Get(uiDoor);
		sFrom = MakeCityPlace(psDoor->sInside, 0);
		sTo = MakeCityPlace(psCity->cWays.GetDoors()->Get(uiDoor - 1)->sInside, 0);
		if (!psCity->cWays.IsSameLot(sFrom, sTo) || !psCity->cWays.FindWay(&asWay, sFrom, sTo) || (asWay.NumElements() < 2))
		{
			continue;
		}
		sIn = asWay.Get(0)->sPlace;
		if ((GetLongerWay(sIn, psDoor->sInside) < 6) || !psCity->cWays.FindWayRound(&asRound, sFrom, sTo, MakeCityPlace(sIn, 0), false))
		{
			continue;
		}
		sStander = GetFineMiddle(sIn, psCity->cWays.GetFloorHeight(sIn, 0));
		pcWalkers->Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, 2, 3);
		pcWalkers->SetShown(GetPlaceCell(sFrom), 60);
		pcWalkers->Start(0, sFrom, sTo);
		psWalker = pcWalkers->Get(0);
		iStood = 0;
		iStuck = 0;
		iNearest = INT32_MAX;
		for (iTick = 0; (iTick < PASSING_TICKS) && pcWalkers->IsWalking(0); iTick++)
		{
			pcWalkers->GetMeetings()->ClearStanders();
			pcWalkers->GetMeetings()->AddStander(1, sStander);
			sWas = psWalker->sPlace;
			pcWalkers->Tick(&auiArrived);
			iStood = (GetWalkFar(psWalker->sPlace, sWas) * 2 < psWalker->uiPace) ? iStood + 1 : 0;
			iStuck = Greater(iStuck, iStood);
			iNearest = Lesser(iNearest, GetPassFar(psWalker->sPlace, sStander));
		}
		AssertFalse(pcWalkers->IsWalking(0));
		iRound++;
		iThrough += (iNearest < PASSING_THROUGH) ? 1 : 0;
		iLongest = Greater(iLongest, iStuck);
	}
	gcLogger.Info2("Of ", IntToString(iRound), " who came up behind somebody in a building ", IntToString(iThrough), " went through them, and the longest that any was stuck for is ", IntToString(iLongest), " ticks", NULL);
	AssertTrue(iRound > 0);
	AssertInt(0, iThrough);
	AssertTrue(iLongest <= QUARREL_STUCK);
	auiArrived.Kill();
	asRound.Kill();
	asWay.Kill();
}


/** Whoever goes from one street to another turns 30 degrees at a time on the way, and by the end of some of those has faced all twelve ways. **/
static void TestTurningCorners(STestPassing* psCity)
{
	SPassingRun	sRun;
	SInt32Vec2	sCell;
	SPlace		sFrom;
	SPlace		sTo;
	uint32		uiWays;
	int32		iTrips;

	uiWays = 0;
	iTrips = 0;
	sCell.Init(0, 0);
	AssertTrue(FindStreet(psCity, &sCell));
	sFrom = GetStreetPlace(sCell);
	for (sCell.y += 9; (iTrips < CORNER_TRIPS) && FindStreet(psCity, &sCell); sCell.y += 9)
	{
		sTo = GetStreetPlace(SInt32Vec2(sCell.x + (iTrips % 2) * STREET_LONG, sCell.y));
		RunPassing(psCity, &sFrom, &sTo, 1, &sRun);
		AssertInt(1, sRun.iThere);
		AssertInt(0, sRun.iJumps);
		uiWays |= sRun.uiWays;
		RunPassing(psCity, &sTo, &sFrom, 1, &sRun);
		AssertInt(1, sRun.iThere);
		AssertInt(0, sRun.iJumps);
		uiWays |= sRun.uiWays;
		sFrom = sTo;
		iTrips++;
	}
	AssertTrue(iTrips > 2);
	AssertInt((1 << VEHICLE_HEADINGS) - 1, (int32)uiWays);
}


/** Two dozen who cross each other's ways all get where they're going, and nobody walks through somebody who comes the other way. **/
static void TestPassingAtCrossroads(STestPassing* psCity)
{
	SPassingRun	sRun;
	SInt32Vec2	sCell;
	SPlace		asFrom[PASSING_MOST];
	SPlace		asTo[PASSING_MOST];
	uint16		ui;
	int32		iStreets;
	int32		i;

	sCell.Init(0, 0);
	for (iStreets = 0; (iStreets < 3) && FindStreet(psCity, &sCell); iStreets++)
	{
		//Everybody goes from one end of either side of it to the other end of either.
		for (ui = 0; ui < 24; ui++)
		{
			i = (ui < 12) ? ui % 6 : STREET_LONG - ui % 6;
			asFrom[ui] = GetStreetPlace(SInt32Vec2(sCell.x + i, sCell.y + (ui / 6) % 2));
			asTo[ui] = GetStreetPlace(SInt32Vec2(sCell.x + STREET_LONG - i, sCell.y + (ui * 7 / 3) % 2));
		}
		RunPassing(psCity, asFrom, asTo, 24, &sRun);
		AssertInt(24, sRun.iThere);
		AssertInt(0, sRun.iTooFast);
		AssertInt(0, sRun.iJumps);
		AssertTrue(sRun.iHeadOn <= 2);
		sCell.y += 5;
	}
	AssertTrue(iStreets > 0);
}


/** Through a building's doors and up its stairs, both ways at once, everybody gets there. **/
static void TestPassingAtDoors(STestPassing* psCity)
{
	SPassingRun		sRun;
	SPlace			asFrom[PASSING_MOST];
	SPlace			asTo[PASSING_MOST];
	SPlace			sIn;
	SPlace			sRoom;
	SCityRoom*		psRoom;
	SInt32Vec2		sFine;
	size			uiRoom;
	uint16			uiDoor;
	uint16			ui;
	int32			iBuildings;
	int32			iUp;
	bool			bFound;

	iBuildings = 0;
	iUp = 0;
	for (uiRoom = 0; (uiRoom < psCity->cCity.GetRooms()->NumRooms()) && (iBuildings < 6); uiRoom += 7)
	{
		psRoom = psCity->cCity.GetRooms()->GetRoom(uiRoom);
		uiDoor = psCity->cWays.GetDoors()->GetRoomWay(uiRoom)->uiDoor;
		if ((uiDoor == CITY_NONE) || (psRoom->uiStorey > 2))
		{
			continue;
		}
		bFound = false;
		for (ui = 0; !bFound && (ui < 64); ui++)
		{
			sFine.Init(psRoom->uiX * PATTERN_SIZE + (ui % 8) * 2, psRoom->uiY * PATTERN_SIZE + (ui / 8) * 2);
			sRoom = MakeCityPlace(sFine, psRoom->uiStorey);
			bFound = (psCity->cWays.GetRoomAt(sRoom) == uiRoom) && psCity->cWays.GetFloors()->CanStand(sRoom);
		}
		sIn = MakeCityPlace(psCity->cWays.GetDoors()->Get(uiDoor)->sInside, 0);
		if (!bFound || !psCity->cWays.IsSameLot(sIn, sRoom) || (psCity->cWays.GetFar(sIn, sRoom) < 30))
		{
			continue;
		}
		for (ui = 0; ui < 6; ui++)
		{
			asFrom[ui] = (ui % 2 == 0) ? sIn : sRoom;
			asTo[ui] = (ui % 2 == 0) ? sRoom : sIn;
		}
		RunPassing(psCity, asFrom, asTo, 6, &sRun);
		AssertInt(6, sRun.iThere);
		AssertInt(0, sRun.iTooFast);
		AssertTrue(sRun.iHeadOn <= PASSING_BRUSH);
		iBuildings++;
		iUp += (psRoom->uiStorey > 0) ? 1 : 0;
	}
	AssertTrue(iBuildings > 3);
	AssertTrue(iUp > 0);
}


/** A way round a place keeps clear of it, and there isn't one to the place itself. **/
static void TestPassingWayRound(STestPassing* psCity)
{
	CArrayTemplate<SIndoorStep>	asWay;
	CArrayTemplate<SIndoorStep>	asRound;
	SStreetDoor*				psDoor;
	SInt32Vec2					sAvoided;
	SInt32Vec2					sAt;
	SPlace						sFrom;
	SPlace						sTo;
	size						uiDoor;
	size						ui;
	int32						iRound;
	int32						iWrong;
	int32						i;

	asWay.Init();
	asRound.Init();
	iRound = 0;
	iWrong = 0;
	for (uiDoor = 1; uiDoor < psCity->cWays.GetDoors()->NumDoors(); uiDoor++)
	{
		psDoor = psCity->cWays.GetDoors()->Get(uiDoor);
		sFrom = MakeCityPlace(psDoor->sInside, 0);
		sTo = MakeCityPlace(psCity->cWays.GetDoors()->Get(uiDoor - 1)->sInside, 0);
		if (!psCity->cWays.IsSameLot(sFrom, sTo) || !psCity->cWays.FindWay(&asWay, sFrom, sTo) || (asWay.NumElements() < 2))
		{
			continue;
		}
		sAvoided = asWay.Get(0)->sPlace;
		if ((Greater(abs(sAvoided.x - psDoor->sInside.x), abs(sAvoided.y - psDoor->sInside.y)) < 6) || !psCity->cWays.FindWayRound(&asRound, sFrom, sTo, MakeCityPlace(sAvoided, 0), false))
		{
			continue;
		}
		iRound++;
		iWrong += ((asRound.Tail()->sPlace.x == GetPlaceFine(sTo).x) && (asRound.Tail()->sPlace.y == GetPlaceFine(sTo).y)) ? 0 : 1;
		sAt = psDoor->sInside;
		for (ui = 0; ui < asRound.NumElements(); ui++)
		{
			for (i = 0; i <= 32; i++)
			{
				iWrong += (Greater(abs(sAt.x + (asRound.Get(ui)->sPlace.x - sAt.x) * i / 32 - sAvoided.x), abs(sAt.y + (asRound.Get(ui)->sPlace.y - sAt.y) * i / 32 - sAvoided.y)) < 2) ? 1 : 0;
			}
			sAt = asRound.Get(ui)->sPlace;
		}
		iWrong += psCity->cWays.FindWayRound(&asRound, sFrom, MakeCityPlace(sAvoided, 0), MakeCityPlace(sAvoided, 0), false) ? 1 : 0;
	}
	AssertTrue(iRound > 0);
	AssertInt(0, iWrong);
	asRound.Kill();
	asWay.Kill();
}


/** Two who are blocked get angry or intimidated and one of them's soon through, and nobody who has given up on a way goes back to it but for a duty or when they run from somebody. **/
static void TestCityMeetings(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	CArrayTemplate<uint16>	auiBlocked;		//Ticks that each has been.
	SBlocked*				psBlocked;
	SCityJam*				psJam;
	CPersonCard				cCard;
	size					ui;
	uint8					uiLevel;		//EBehaviourLevel.
	uint16					uiWho;
	int32					iTick;
	int32					iBlocked;
	int32					iCalm;
	int32					iLongest;
	int32					iFedUp;
	int32					iBack;
	int32					iTold;
	int32					iRunning;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 18 * 60, 20000, 0);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	pcPeople->SetShown(SInt32Vec2(64, 48), 100);
	InitFilled(&auiBlocked, pcPeople->NumWhos(), (uint16)0);
	iBlocked = 0;
	iCalm = 0;
	iLongest = 0;
	iFedUp = 0;
	iBack = 0;
	iTold = 0;
	for (iTick = 0; iTick < MEETINGS_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		for (ui = 0; ui < pcWalkers->GetMeetings()->NumBlocked(); ui++)
		{
			psBlocked = pcWalkers->GetMeetings()->GetBlocked(ui);
			iBlocked++;
			iRunning = (pcWalkers->Get(psBlocked->uiWho)->bRunning != pcWalkers->Get(psBlocked->uiOther)->bRunning) ? 1 : 0;
			iCalm += ((iRunning == 0) && ((pcPeople->GetMoods()->Get(psBlocked->uiWho)->uiMood == CMO_None) || (pcPeople->GetMoods()->Get(psBlocked->uiOther)->uiMood == CMO_None) || (pcPeople->GetMoods()->Get(psBlocked->uiWho)->uiMood == CMO_FedUp))) ? 1 : 0;
			cCard.Init();
			cCard.Make(pcPeople, psBlocked->uiWho);
			iTold += (cCard.cMood.szText.StartsWith("Angry with ") || cCard.cMood.szText.StartsWith("Intimidated by ")) ? 1 : 0;
			cCard.Kill();
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psJam = pcPeople->GetWaiting()->GetJam(uiWho);
			uiLevel = pcPeople->GetSteps()->Get(uiWho)->sWant.sReason.uiLevel;
			*auiBlocked.Get(uiWho) = (pcWalkers->IsWalking(uiWho) && (pcWalkers->Get(uiWho)->sPassing.uiState == PS_Blocked)) ? (uint16)(*auiBlocked.Get(uiWho) + 1) : (uint16)0;
			iLongest = Greater(iLongest, *auiBlocked.Get(uiWho));
			iFedUp += psJam->bAvoided ? 1 : 0;
			iBack += (psJam->bAvoided && pcWalkers->IsWalking(uiWho) && pcWalkers->Get(uiWho)->sGoal.Is(psJam->sGoal) && (uiLevel != BL_Duty) && (uiLevel != BL_Reaction)) ? 1 : 0;
		}
	}
	AssertTrue(iBlocked > 0);
	AssertInt(0, iCalm);
	AssertTrue(iTold >= iBlocked * 8 / 10);
	AssertTrue(iLongest <= 300);
	AssertTrue(iFedUp > 0);
	AssertInt(0, iBack);
	auiBlocked.Kill();
	pSimulation = NULL;
}


/** How many set out for home in some minutes, of those who weren't going there. **/
static int32 CountGoingHome(CCitySimulation* pcSimulation, int32 iMinutes)
{
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint8>	auiGoing;
	uint16					uiWho;
	int32					iTick;
	int32					iHome;
	bool					bGoing;

	pcPeople = pcSimulation->GetBehaviour();
	InitFilled(&auiGoing, pcPeople->NumWhos(), (uint8)1);
	iHome = 0;
	for (iTick = 0; iTick <= iMinutes * TICKS_IN_MINUTE; iTick++)
	{
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			bGoing = !pcPeople->GetSteps()->IsFree(uiWho) && (pcPeople->GetTaskOf(uiWho) == CTA_GoHome);
			iHome += (bGoing && (*auiGoing.Get(uiWho) == 0)) ? 1 : 0;
			*auiGoing.Get(uiWho) = bGoing ? 1 : 0;
		}
		pcSimulation->Tick();
	}
	auiGoing.Kill();
	return iHome;
}


/** Nobody sets out for home by a way that they've given up on, until they've forgotten about it. **/
static void TestHomePastJam(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SCityJam*				psJam;
	uint16					uiWho;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 18 * 60, 4000, 0);
	pcPeople = pSimulation->GetBehaviour();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		psJam = pcPeople->GetWaiting()->GetJam(uiWho);
		psJam->sTurned = pcPeople->GetPlace(uiWho);
		psJam->sBlocked = psJam->sTurned;
		psJam->sGoal = pcPeople->GetCreature(uiWho)->sHome;
		psJam->uiUntil = (uint16)(pcPeople->GetNow() + 2 * JAMMED_MINUTES);
		psJam->bAvoided = true;
	}
	AssertInt(0, CountGoingHome(&pSimulation, JAMMED_MINUTES));
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		pcPeople->GetWaiting()->GetJam(uiWho)->bAvoided = false;
	}
	AssertTrue(CountGoingHome(&pSimulation, JAMMED_MINUTES) > 10);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody faces the nearest of the twelve ways to where they're going, and keeps to it until another is well nearer.
//
//////////////////////////////////////////////////////////////////////////
static void TestTwelveWays(STestPassing* psCity)
{
	SCityWalker*	psWalker;
	SInt32Vec3		sPlace;
	SInt32Vec2		sForward;
	uint8			uiHeading;

	psWalker = psCity->cWalkers.Get(0);
	sPlace = psWalker->sPlace;
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		sForward = GetMoverForward(uiHeading);
		psCity->cWalkers.FaceWhat(0, SInt32Vec3(sPlace.x + sForward.x * 9, sPlace.y + sForward.y * 9, 0));
		AssertInt(uiHeading, psWalker->uiHeading);
	}
	psCity->cWalkers.FaceWhat(0, SInt32Vec3(sPlace.x, sPlace.y - 500, 0));
	AssertInt(0, psWalker->uiHeading);
	psCity->cWalkers.FaceWhat(0, SInt32Vec3(sPlace.x + 171, sPlace.y - 470, 0));		//20 degrees round,
	AssertInt(0, psWalker->uiHeading);
	psCity->cWalkers.FaceWhat(0, SInt32Vec3(sPlace.x + 195, sPlace.y - 460, 0));		//23,
	AssertInt(1, psWalker->uiHeading);
	AssertInt(CS_North, psWalker->uiFacing);
	psCity->cWalkers.FaceWhat(0, SInt32Vec3(sPlace.x + 87, sPlace.y - 492, 0));			//10,
	AssertInt(1, psWalker->uiHeading);
	psCity->cWalkers.FaceWhat(0, SInt32Vec3(sPlace.x + 70, sPlace.y - 495, 0));			//and 8.
	AssertInt(0, psWalker->uiHeading);
	psCity->cWalkers.FaceWhat(0, sPlace);
	AssertInt(0, psWalker->uiHeading);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityPassing(void)
{
	STestPassing*	psCity;

	BeginTests();
	ObjectsInit();
	psCity = new STestPassing;
	InitTestCity(psCity, 7, TEST_WIDTH, TEST_DEPTH);
	psCity->cWalkers.Init();

	TestPlaceSums();
	TestStraightLines(psCity);
	TestPassingInStreet(psCity);
	TestPastQuarrel(psCity);
	TestPastStander(psCity);
	TestPassingAtCrossroads(psCity);
	TestTurningCorners(psCity);
	TestTwelveWays(psCity);
	TestPassingAtDoors(psCity);
	TestPassingWayRound(psCity);
	TestCityMeetings(&psCity->cCity);
	TestHomePastJam(&psCity->cCity);

	psCity->cWalkers.Kill();
	KillTestCity(psCity);
	delete psCity;
	ObjectsKill(false);
	TestStatistics();
}
