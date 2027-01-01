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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/IntegerHelper.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/VehiclePictures.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"
#include "SiberCityLib/VehicleColours.h"


#define TEST_PASSING_TICKS		1500		//Longer than it takes to go by the motorway's whole length.
#define TEST_LIGHTS_ROUND		820		//Ticks that the lights take at most to go round,
#define TEST_LIGHTS_BOTH		480		//that one road or the other has green for,
#define TEST_LIGHTS_AMBER		36
#define TEST_LIGHTS_WALK		60		//that people may start to cross for,
#define TEST_LIGHTS_WALK_CLEAR	180		//and that they have at most to finish.
#define TEST_LIGHTS_WAYS		3		//Nobody wants to cross, somebody asks but doesn't go, and somebody's on the crossings all the time.
#define TEST_TURN_PLACES	64			//That are looked at on the way round a corner.
#define TEST_TRAFFIC_TICKS	3000
#define TEST_TRAFFIC_SETTLE	100		//The streets are filled wherever anyone's walking already.
#define TEST_TRAFFIC_PEOPLE	6000
#define TEST_TRAFFIC_LONGEST	(3 * 820)	//Ticks that a vehicle may stand still: three rounds of the lights, where the road's full.
#define TEST_TRAFFIC_PICTURES	"Output" _FS_ "Traffic"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsSlipLane(CCityTraffic* pcTraffic, uint16 uiLane)
{
	return (uiLane != CITY_NONE) && (pcTraffic->GetNetwork()->GetLane(uiLane)->uiRoad != TR_Street);
}


//////////////////////////////////////////////////////////////////////////
//
// Every lane is on the left of its road, on its carriageway and in line
// with where it goes, and every one can be left.
//
//////////////////////////////////////////////////////////////////////////
void TestCityTrafficLanes(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*		pcTraffic;
	STrafficLane*		psLane;
	STrafficJunction*	psJunction;
	SInt32Vec2			sStep;
	size				ui;
	int32				aiWays[3];
	int32				iOff;
	int32				iRight;
	int32				iStuck;
	int32				iLights;
	bool				bSlip;		//They go one way.
	int32				iSide;
	int32				i;
	int32				x;
	int32				y;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, 1);
	pcTraffic = pSimulation->GetTraffic();
	AssertTrue(pcTraffic->GetNetwork()->NumLanes() > 100);
	AssertTrue(pcTraffic->GetNetwork()->NumJunctions() > 30);

	memset(aiWays, 0, sizeof(aiWays));
	iOff = 0;
	iRight = 0;
	for (ui = 0; ui < pcTraffic->GetNetwork()->NumLanes(); ui++)
	{
		psLane = pcTraffic->GetNetwork()->GetLane(ui);
		if (psLane->uiRoad != TR_Street)
		{
			continue;
		}
		aiWays[(psLane->uiFrom == CITY_NONE) ? 0 : ((psLane->uiTo == CITY_NONE) ? 1 : 2)]++;
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		for (i = TRAFFIC_CELL / 2; i < psLane->iLength; i += TRAFFIC_CELL)
		{
			x = (psLane->sStart.x + sStep.x * i) / TRAFFIC_CELL;
			y = (psLane->sStart.y + sStep.y * i) / TRAFFIC_CELL;
			iOff += (pcCity->GetLayout()->GetGround(x, y) == psLane->uiKind) ? 0 : 1;
		}

		//To the left it's one cell to the kerb, or that and another lane.
		x = (psLane->sStart.x + sStep.x * TRAFFIC_CELL / 2 + sStep.y * TRAFFIC_CELL * (3 + 2 * psLane->uiLane) / 2) / TRAFFIC_CELL;
		y = (psLane->sStart.y + sStep.y * TRAFFIC_CELL / 2 - sStep.x * TRAFFIC_CELL * (3 + 2 * psLane->uiLane) / 2) / TRAFFIC_CELL;
		x += sStep.y * psLane->uiLane;
		y -= sStep.x * psLane->uiLane;
		iRight += (pcCity->GetLayout()->GetGround(x, y) == CG_Pavement) ? 0 : 1;
	}
	AssertInt(0, iOff);
	AssertInt(0, iRight);
	AssertInt(aiWays[0], aiWays[1]);
	AssertTrue(aiWays[0] > 20);
	AssertTrue(aiWays[2] > 100);

	iStuck = 0;
	iLights = 0;
	for (ui = 0; ui < pcTraffic->GetNetwork()->NumJunctions(); ui++)
	{
		psJunction = pcTraffic->GetNetwork()->GetJunction(ui);
		iLights += psJunction->bLights ? 1 : 0;
		x = 0;
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			bSlip = IsSlipLane(pcTraffic, psJunction->aauiIn[iSide][0]) || IsSlipLane(pcTraffic, psJunction->aauiOut[iSide][0]);
			x += ((psJunction->aauiIn[iSide][0] != CITY_NONE) || bSlip) ? 1 : 0;
			iStuck += (((psJunction->aauiIn[iSide][0] == CITY_NONE) == (psJunction->aauiOut[iSide][0] == CITY_NONE)) || bSlip) ? 0 : 1;
		}
		iStuck += (x >= 3) ? 0 : 1;
	}
	AssertInt(0, iStuck);
	AssertTrue(iLights > 10);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever turns left goes round the corner of the pavement, however wide that is, and not over it.
//
//////////////////////////////////////////////////////////////////////////
static void TestLeftTurns(CCity* pcCity)
{
	CFootPaths			cPaths;
	CCityTraffic		cTraffic;
	STrafficJunction*	psJunction;
	SInt32Vec2			sPlace;
	SInt32Vec2			sLast;
	SInt32Vec2			sHeading;
	uint16				uiFrom;
	uint16				uiTo;
	size				ui;
	int32				iTurns;
	int32				iOver;
	int32				iFar;
	int32				iSide;
	int32				i;

	cPaths.Init();
	cPaths.Make(pcCity->GetLayout(), pcCity->GetGrid());
	cTraffic.Init();
	cTraffic.Make(pcCity, &cPaths, 1);
	iTurns = 0;
	iOver = 0;
	iFar = 0;
	for (ui = 0; ui < cTraffic.GetNetwork()->NumJunctions(); ui++)
	{
		psJunction = cTraffic.GetNetwork()->GetJunction(ui);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			uiFrom = psJunction->aauiIn[iSide][0];
			uiTo = psJunction->aauiOut[GetSideBefore(iSide)][0];
			if ((uiFrom == CITY_NONE) || (uiTo == CITY_NONE) || IsSlipLane(&cTraffic, uiFrom) || IsSlipLane(&cTraffic, uiTo))
			{
				continue;
			}
			iTurns++;
			sLast = cTraffic.GetNetwork()->GetWayPlace(uiFrom, uiTo, 0, TEST_TURN_PLACES, &sHeading);
			for (i = 0; i <= TEST_TURN_PLACES; i++)
			{
				sPlace = cTraffic.GetNetwork()->GetWayPlace(uiFrom, uiTo, i, TEST_TURN_PLACES, &sHeading);
				iOver += (pcCity->GetLayout()->GetGround(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL) > CG_Street) ? 1 : 0;
				iFar = Greater(iFar, abs(sPlace.x - sLast.x) + abs(sPlace.y - sLast.y));
				sLast = sPlace;
			}
			AssertInt(cTraffic.GetNetwork()->GetLane(uiTo)->sStart.x, sLast.x);
			AssertInt(cTraffic.GetNetwork()->GetLane(uiTo)->sStart.y, sLast.y);
		}
	}
	AssertTrue(iTurns > 50);
	AssertInt(0, iOver);
	AssertTrue(iFar < TRAFFIC_CELL / 2);		//It never jumps.
	cTraffic.Kill();
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Who's come to a stand on a road, as on a crossing, and isn't on their way anywhere.  Whoever's on a stretcher goes where that's pushed.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountInRoad(CCity* pcCity, CCityBehaviour* pcPeople)
{
	SPlace		sPlace;
	SInt32Vec2	sCell;
	uint16		uiWho;
	int32		iInRoad;

	iInRoad = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		sPlace = pcPeople->GetPlace(uiWho);
		sCell = GetPlaceCell(sPlace);
		iInRoad += ((GetPlaceStorey(sPlace) == 0) && !pcPeople->GetWalkers()->IsWalking(uiWho) && (pcPeople->GetTaskOf(uiWho) != PTA_BeCarried) && (pcCity->GetLayout()->GetGround(sCell.x, sCell.y) <= CG_Street)) ? 1 : 0;
	}
	return iInRoad;
}


//////////////////////////////////////////////////////////////////////////
//
// Two and a half minutes of it, with everyone on their way to work: no
// vehicle is ever on another, on a pavement or on anybody, nobody stands
// in the road, none goes against a light, none is stuck, and as many are
// about at the end.
//
//////////////////////////////////////////////////////////////////////////
void TestCityTrafficDrive(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*			pcTraffic;
	CArrayTemplate<int32>	aiStill;
	SCityVehicle*			psVehicle;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	STrafficJunction*		psJunction;
	SLayoutCell*			psCell;
	ETrafficLight			eLight;
	size					ui;
	size					uiNum;
	int32*					piStill;
	int32					iTick;
	int32					iTouching;
	int32					iOffRoad;
	int32					iOnPeople;
	int32					iInRoad;
	int32					iThrough;
	int32					iAgainst;
	int32					iCrossed;
	int32					iLongest;
	int32					iAbout;
	int32					iIn;
	int32					iPeople;
	int32					iTurned;
	int32					iNose;
	int32					iBetween;
	int32					iLeast;
	int32					iPairs;
	int32					iClose;
	int64					iFar;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, TEST_TRAFFIC_PEOPLE, TRAFFIC_VEHICLES_MOST, 1, true);
	StopDriving(&pSimulation);		//Those that turn off the roads are looked at by TestDriveWays.
	pcTraffic = pSimulation->GetTraffic();
	uiNum = pcTraffic->NumVehicles() - pcTraffic->GetTrips()->Num();		//Nobody's told any to go anywhere.
	AssertTrue((uiNum > 200) && (uiNum < TRAFFIC_VEHICLES_MOST));

	InitFilled(&aiStill, pcTraffic->NumVehicles(), 0);
	iTouching = 0;
	iOffRoad = 0;
	iOnPeople = 0;
	iInRoad = 0;
	iThrough = 0;
	iAgainst = 0;
	iCrossed = 0;
	iLongest = 0;
	iPeople = 0;
	iTurned = 0;
	iLeast = INT32_MAX;
	iPairs = 0;
	iClose = 0;
	iFar = 0;
	for (iTick = 0; iTick < TEST_TRAFFIC_TICKS; iTick++)
	{
		pSimulation->Tick();
		for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
		{
			psVehicle = pcTraffic->GetVehicle(ui);
			if (psVehicle->uiLane == CITY_NONE)
			{
				continue;
			}
			piStill = aiStill.Get(ui);
			*piStill = ((psVehicle->iSpeed == 0) && !pcTraffic->GetTrips()->IsStanding(psVehicle)) ? *piStill + 1 : 0;		//An ambulance may stand in the road.
			iLongest = Greater(iLongest, *piStill);
			iFar += psVehicle->iSpeed;
			psCell = pcCity->GetLayout()->GetCell(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL);
			iOffRoad += ((psCell == NULL) || (psCell->uiGround <= CG_Street) || IsSlipLane(pcTraffic, psVehicle->uiLane) || IsSlipLane(pcTraffic, psVehicle->uiNext)) ? 0 : 1;
			iTurned += (psVehicle->uiHeading % 3 != 0) ? 1 : 0;

			iNose = psVehicle->iAlong + gasVehicleKinds[psVehicle->uiKind].iLength / 2 - pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->iLength;
			if (psVehicle->bLetIn && !psVehicle->bCrossing && (iNose >= 0) && (iNose < psVehicle->iSpeed))
			{
				iCrossed++;
				psJunction = pcTraffic->GetNetwork()->GetJunction(pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->uiTo);
				eLight = pcTraffic->GetLights()->Get(psJunction, (ECitySide)pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->uiSide);
				iAgainst += (eLight == TL_Red) ? 1 : 0;
			}

			//Between two that stand behind each other there's room for somebody, and mostly no more than that.
			if ((*piStill > 40) && (psVehicle->uiAhead != CITY_NONE) && (*aiStill.Get(psVehicle->uiAhead) > 40) && !psVehicle->bCrossing && (pcTraffic->GetVehicle(psVehicle->uiAhead)->iStands == 0))
			{
				iBetween = pcTraffic->GetVehicle(psVehicle->uiAhead)->iAlong - psVehicle->iAlong - (gasVehicleKinds[psVehicle->uiKind].iLength + gasVehicleKinds[pcTraffic->GetVehicle(psVehicle->uiAhead)->uiKind].iLength) / 2;
				iLeast = Lesser(iLeast, iBetween);
				iPairs++;
				iClose += (iBetween <= 466) ? 1 : 0;
			}
		}
		iTouching += ((iTick & 3) == 0) ? CountTouching(pcTraffic) : 0;

		iInRoad += ((iTick & 15) == 0) ? CountInRoad(pcCity, pSimulation->GetBehaviour()) : 0;
		pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
		for (ui = 0; (iTick >= TEST_TRAFFIC_SETTLE) && ((iTick & 15) == 0) && (ui < pcWalkers->NumWalking()); ui++)
		{
			psWalker = pcWalkers->Get(pcWalkers->GetWalking(ui));
			if ((psWalker->uiLeg != WK_Street) || (pcCity->GetLayout()->GetGround(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL) > CG_Street))
			{
				continue;
			}
			iPeople++;
			iOnPeople += IsUnderAny(pcTraffic, psWalker->sPlace, true) ? 1 : 0;
			iThrough += IsUnderAny(pcTraffic, psWalker->sPlace) ? 1 : 0;
		}
	}

	gcLogger.Info2(IntToString(iClose), " of ", IntToString(iPairs), " times that two stand behind each other they're from ", IntToString(iLeast), " to 466 units apart", NULL);
	AssertTrue(iLeast >= 378);
	AssertTrue(iClose * 4 > iPairs * 3);
	AssertInt(0, iTouching);
	AssertInt(0, iOffRoad);
	AssertInt(0, iOnPeople);
	AssertInt(0, iInRoad);
	AssertTrue(iThrough * 100 < iPeople);		//Whoever has waited long for a queue that stands goes through it.
	AssertInt(0, iAgainst);
	AssertTrue(iCrossed > 500);
	AssertTrue(iPeople > 100);
	AssertTrue(iTurned > 100);
	AssertTrue(iLongest < TEST_TRAFFIC_LONGEST);

	iAbout = 0;
	iIn = 0;
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		iAbout += (pcTraffic->GetVehicle(ui)->uiLane != CITY_NONE) ? 1 : 0;
		iIn += ((pcTraffic->GetVehicle(ui)->uiKind == VK_Bus) && (pcTraffic->GetVehicle(ui)->uiService == SV_In)) ? 1 : 0;	//Nobody drives it.
	}
	AssertTrue(iAbout > ((int32)uiNum - iIn) * 8 / 10);
	AssertTrue(iFar / (int64)uiNum / TEST_TRAFFIC_TICKS > 30);
	aiStill.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// With only one bus about every junction's lights go round alike: the larger road's green, the other's, and then a while for
// whoever's on foot, if they've asked, until they're over.  No two are ever on at once.
//
//////////////////////////////////////////////////////////////////////////
static void TestLightsRound(CCity* pcCity, int32 iWay)
{
	CArrayTemplate<int32>	aiTicks;	//By junction: that each road has had green, and amber.
	CArrayTemplate<SInt32Vec2>	asWalks;	//The cells of the crossings that are stepped onto from the pavement to their west,
	CArrayTemplate<int32>	aiWalks;	//and by them: that they can be.
	CFootPaths				cPaths;
	CCityTraffic			cTraffic;
	STrafficJunction*		psJunction;
	ETrafficLight			aeLights[2];
	SInt32Vec2				sCell;
	size					ui;
	int32					iTick;
	int32					iBoth;
	int32					iWrong;
	int32					iLit;
	int32					iLitWalks;
	int32					iRound;
	int32					iWalk;
	int32					i;

	cPaths.Init();
	cPaths.Make(pcCity->GetLayout(), pcCity->GetGrid());
	cTraffic.Init();
	cTraffic.Make(pcCity, &cPaths, 1);
	cTraffic.GetBuses()->StoreAll();		//It's a bus, and they have the lights changed for them.
	AssertSize(1, cTraffic.NumVehicles() - cTraffic.GetTrips()->Num());
	InitFilled(&aiTicks, cTraffic.GetNetwork()->NumJunctions() * 4, 0);
	asWalks.Init();
	for (sCell.y = 0; sCell.y < pcCity->GetLayout()->GetDepth(); sCell.y++)
	{
		for (sCell.x = 1; sCell.x < pcCity->GetLayout()->GetWidth(); sCell.x++)
		{
			if (cTraffic.GetNetwork()->IsOnCrossing(sCell) && !cTraffic.GetNetwork()->IsOnCrossing(SInt32Vec2(sCell.x - 1, sCell.y)))
			{
				asWalks.Add(&sCell);
			}
		}
	}
	InitFilled(&aiWalks, asWalks.NumElements(), 0);

	iWalk = (iWay == 0) ? 0 : TEST_LIGHTS_WALK;
	iRound = (iWay == 2) ? TEST_LIGHTS_ROUND : ((iWay == 1) ? TEST_LIGHTS_ROUND - TEST_LIGHTS_WALK_CLEAR + 1 : TEST_LIGHTS_ROUND - TEST_LIGHTS_WALK_CLEAR - TEST_LIGHTS_WALK);
	iBoth = 0;
	for (iTick = -TEST_LIGHTS_ROUND; iTick < iRound; iTick++)
	{
		cTraffic.GetPeople()->Clear();
		for (ui = 0; (iWay > 0) && (ui < asWalks.NumElements()); ui++)
		{
			sCell = *asWalks.Get(ui);
			cTraffic.GetLights()->AskToWalk(sCell);
			if (iWay == 2)
			{
				cTraffic.GetPeople()->Add(sCell, SInt32Vec2(sCell.x + 1, sCell.y));
			}
		}
		cTraffic.Tick();
		if (iTick < 0)
		{
			continue;		//Some of them began in the middle of it.
		}
		for (ui = 0; ui < cTraffic.GetNetwork()->NumJunctions(); ui++)
		{
			psJunction = cTraffic.GetNetwork()->GetJunction(ui);
			aeLights[0] = cTraffic.GetLights()->Get(psJunction, psJunction->bMainAlongX ? CS_East : CS_South);
			aeLights[1] = cTraffic.GetLights()->Get(psJunction, psJunction->bMainAlongX ? CS_South : CS_East);
			iBoth += (psJunction->bLights && (aeLights[0] != TL_Red) && (aeLights[1] != TL_Red)) ? 1 : 0;
			for (i = 0; i < 2; i++)
			{
				(*aiTicks.Get(ui * 4 + i)) += (aeLights[i] == TL_Green) ? 1 : 0;
				(*aiTicks.Get(ui * 4 + 2 + i)) += (aeLights[i] == TL_Amber) ? 1 : 0;
			}
		}
		for (ui = 0; ui < asWalks.NumElements(); ui++)
		{
			sCell = *asWalks.Get(ui);
			(*aiWalks.Get(ui)) += cTraffic.GetPeople()->CanCross(SInt32Vec2(sCell.x - 1, sCell.y), sCell) ? 1 : 0;
		}
	}
	AssertInt(0, iBoth);

	iWrong = 0;
	iLit = 0;
	for (ui = 0; ui < cTraffic.GetNetwork()->NumJunctions(); ui++)
	{
		psJunction = cTraffic.GetNetwork()->GetJunction(ui);
		if (psJunction->bLights)
		{
			iLit++;
			iWrong += ((*aiTicks.Get(ui * 4) == psJunction->iMain) && (*aiTicks.Get(ui * 4 + 1) == TEST_LIGHTS_BOTH - psJunction->iMain)) ? 0 : 1;
			iWrong += ((*aiTicks.Get(ui * 4 + 2) == TEST_LIGHTS_AMBER) && (*aiTicks.Get(ui * 4 + 3) == TEST_LIGHTS_AMBER)) ? 0 : 1;
		}
		else
		{
			iWrong += ((*aiTicks.Get(ui * 4) == iRound) && (*aiTicks.Get(ui * 4 + 1) == iRound)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iLit > 10);

	iWrong = 0;
	iLitWalks = 0;
	for (ui = 0; ui < aiWalks.NumElements(); ui++)
	{
		iLitWalks += (*aiWalks.Get(ui) == iWalk) ? 1 : 0;
		iWrong += ((*aiWalks.Get(ui) == iWalk) || (*aiWalks.Get(ui) == iRound)) ? 0 : 1;
	}
	AssertInt(0, iWrong);
	AssertTrue(iLitWalks > 20);

	aiWalks.Kill();
	asWalks.Kill();
	aiTicks.Kill();
	cTraffic.Kill();
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody drives about for no reason but by the motorway, from one end of it to the other, and fewer do at night.
//
//////////////////////////////////////////////////////////////////////////
void TestCityTrafficPassing(void)
{
	static const int32		aiFrom[] = {8 * 60, 0};
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*			pcTraffic;
	SCityVehicle*			psVehicle;
	size					ui;
	int32					aiPassing[2];
	int32					iOff;
	int32					iTick;
	int32					i;

	cCity.Init();
	MakeCity(&cCity, 1, 512, 512);
	iOff = 0;
	for (i = 0; i < 2; i++)
	{
		pSimulation = OPMalloc<CCitySimulation>(&cCity, aiFrom[i], 1);
		pcTraffic = pSimulation->GetTraffic();
		for (iTick = 0; iTick < TEST_PASSING_TICKS; iTick++)
		{
			pSimulation->Tick();
		}
		aiPassing[i] = 0;
		for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
		{
			psVehicle = pcTraffic->GetVehicle(ui);
			if ((psVehicle->uiLine == CITY_NONE) && (psVehicle->uiTrip == CITY_NONE) && (psVehicle->uiLane != CITY_NONE))
			{
				aiPassing[i]++;
				iOff += (pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->uiRoad == TR_Motorway) ? 0 : 1;
			}
		}
		pSimulation = NULL;
	}
	gcLogger.Info2(IntToString(aiPassing[0]), " pass by in the morning and ", IntToString(aiPassing[1]), " at midnight", NULL);
	AssertInt(0, iOff);
	AssertTrue(aiPassing[1] > 0);
	AssertTrue(aiPassing[0] > aiPassing[1] * 3);
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same city's is the same.
//
//////////////////////////////////////////////////////////////////////////
void TestCityTrafficSame(CCity* pcCity)
{
	Ptr<CCitySimulation>	pFirst;
	Ptr<CCitySimulation>	pSecond;
	size					ui;
	int32					iTick;
	int32					iUnlike;

	pFirst = OPMalloc<CCitySimulation>(pcCity, 3 * 60, 1);
	pSecond = OPMalloc<CCitySimulation>(pcCity, 3 * 60, 1);
	for (iTick = 0; iTick < 1000; iTick++)
	{
		pFirst->Tick();
		pSecond->Tick();
	}
	iUnlike = 0;
	AssertSize(pFirst->GetTraffic()->NumVehicles(), pSecond->GetTraffic()->NumVehicles());
	for (ui = 0; ui < pFirst->GetTraffic()->NumVehicles(); ui++)
	{
		iUnlike += (memcmp(pFirst->GetTraffic()->GetVehicle(ui), pSecond->GetTraffic()->GetVehicle(ui), sizeof(SCityVehicle)) == 0) ? 0 : 1;
	}
	AssertInt(0, iUnlike);
	pSecond = NULL;
	pFirst = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVehicleHeadings(void)
{
	AssertInt(0, GetNearestHeading(0, -10));
	AssertInt(3, GetNearestHeading(10, 0));
	AssertInt(6, GetNearestHeading(0, 10));
	AssertInt(9, GetNearestHeading(-10, 0));
	AssertInt(1, GetNearestHeading(50, -87));
	AssertInt(4, GetNearestHeading(87, 50));
	AssertInt(3, GetNearestHeading(100, 20));
	AssertInt(8, GetNearestHeading(-87, 50));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two of a kind touch, one so far behind the other or beside it.
//
//////////////////////////////////////////////////////////////////////////
static bool DoTwoTouch(uint8 uiKind, int32 iBehind, int32 iBeside)
{
	SCityVehicle	sFirst;
	SCityVehicle	sSecond;

	memset(&sFirst, 0, sizeof(SCityVehicle));
	sFirst.uiKind = uiKind;
	sFirst.sPlace.Init(100 * TRAFFIC_CELL, 100 * TRAFFIC_CELL, 0);
	sSecond = sFirst;
	sSecond.sPlace.x += iBeside;
	sSecond.sPlace.y += iBehind;
	return DoVehiclesTouch(&sFirst, &sSecond) && DoVehiclesTouch(&sSecond, &sFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// The other tests count those that touch by how big each kind is: scooters stand nearer to each other than cars do, and buses don't.
//
//////////////////////////////////////////////////////////////////////////
static void TestVehiclesTouching(void)
{
	AssertTrue(DoTwoTouch(VK_Scooter, TRAFFIC_CELL * 3 / 4, 0));
	AssertFalse(DoTwoTouch(VK_Scooter, TRAFFIC_CELL * 5 / 4, 0));
	AssertTrue(DoTwoTouch(VK_Scooter, 0, TRAFFIC_CELL / 4));
	AssertFalse(DoTwoTouch(VK_Scooter, 0, TRAFFIC_CELL / 2));
	AssertTrue(DoTwoTouch(VK_Car, TRAFFIC_CELL * 3 / 2, 0));
	AssertFalse(DoTwoTouch(VK_Car, TRAFFIC_CELL * 2, 0));
	AssertTrue(DoTwoTouch(VK_Bus, TRAFFIC_CELL * 5 / 2, 0));
	AssertFalse(DoTwoTouch(VK_Bus, TRAFFIC_CELL * 3, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// A sheet of a vehicle's turns: each way is cut out of its own box with its
// middle where it was, an empty box stays the nearest way there is, and a
// sheet of the wrong size isn't read.
//
//////////////////////////////////////////////////////////////////////////
void TestVehicleTurns(CCity* pcCity)
{
	static const uint8	auiHeadings[] = {1, 2, 4, 5, 7, 8, 10, 11};
	CFileUtil			cFileUtil;
	CPictureStore		cStore;
	CVehiclePictures	cPictures;
	CColourPicture		cSheet;
	SVehiclePicture*	psPicture;
	int32				i;
	int32				x;
	int32				y;

	cFileUtil.RemoveDir(TEST_TRAFFIC_PICTURES);
	cFileUtil.TouchDir(TEST_TRAFFIC_PICTURES _FS_ "Vehicles");
	cSheet.Init(VEHICLE_SHEET_ACROSS * VEHICLE_BOX_WIDTH, VEHICLE_SHEET_DOWN * VEHICLE_BOX_HEIGHT);
	for (i = 0; i < 7; i++)
	{
		for (y = 30; y < 100; y++)
		{
			for (x = 20 + i; x < 120; x++)
			{
				cSheet.Set(i % VEHICLE_SHEET_ACROSS * VEHICLE_BOX_WIDTH + x, i / VEHICLE_SHEET_ACROSS * VEHICLE_BOX_HEIGHT + y, Set32BitColour((uint32)(i + 1), (uint32)x, (uint32)y, (uint32)255));
			}
		}
	}
	AssertTrue(cSheet.Save(TEST_TRAFFIC_PICTURES _FS_ "Vehicles" _FS_ "van.png"));
	cSheet.Kill();
	cSheet.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
	cSheet.Fill(COLOUR_WHITE);
	AssertTrue(cSheet.Save(TEST_TRAFFIC_PICTURES _FS_ "Vehicles" _FS_ "truck.png"));
	cSheet.Kill();

	//One that never parks has every way on its sheet, all but the first here.
	cSheet.Init(VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
	for (i = 1; i < VEHICLE_HEADINGS; i++)
	{
		for (y = 50; y < 130; y++)
		{
			for (x = 40; x < 100 + i; x++)
			{
				cSheet.Set(i % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + x, i / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX + y, Set32BitColour((uint32)224, (uint32)74, (uint32)60, (uint32)255));
			}
		}
	}
	AssertTrue(cSheet.Save(TEST_TRAFFIC_PICTURES _FS_ "Vehicles" _FS_ "police car.png"));
	cSheet.Kill();

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(pcCity->GetGrid()->GetPropTable(), cStore.GetPropPictures(), TEST_TRAFFIC_PICTURES);
	for (i = 1; i < VEHICLE_HEADINGS; i++)
	{
		psPicture = cPictures.Get(VK_Police, 0, (uint8)i);
		AssertInt(60 + i, psPicture->cColours.GetWidth());
		AssertInt(80, psPicture->cColours.GetHeight());
		AssertInt(40 - VEHICLE_WHOLE_BOX_X, psPicture->sCorner.x);
		AssertInt(50 - VEHICLE_WHOLE_BOX_Y, psPicture->sCorner.y);
		AssertTrue(psPicture->cColours.Get(5, 5) != cPictures.Get(VK_Police, BEACON_RED, (uint8)i)->cColours.Get(5, 5));
		AssertTrue(psPicture->cColours.Get(5, 5) != cPictures.Get(VK_Police, BEACON_OUT, (uint8)i)->cColours.Get(5, 5));
	}
	AssertInt(CELL_HALF_WIDTH * 3, (cPictures.Get(VK_Police, 0, 0)->cColours.GetWidth() + 5) / 10 * 10);
	for (i = 0; i < 7; i++)
	{
		psPicture = cPictures.Get(VK_Van, 0, auiHeadings[i]);
		AssertInt(100 - i, psPicture->cColours.GetWidth());
		AssertInt(70, psPicture->cColours.GetHeight());
		AssertInt(20 + i - VEHICLE_BOX_X, psPicture->sCorner.x);
		AssertInt(30 - VEHICLE_BOX_Y, psPicture->sCorner.y);
		AssertIntHex(Set32BitColour((uint32)(i + 1), (uint32)(20 + i + 5), (uint32)(30 + 9), (uint32)255), psPicture->cColours.Get(5, 9));
		AssertTrue(psPicture->cDepths.Get(5, 9) != 0);
		AssertTrue(cPictures.Get(VK_Truck, 0, auiHeadings[i]) == cPictures.Get(VK_Truck, 0, (uint8)((auiHeadings[i] + 1) / 3 * 3 % VEHICLE_HEADINGS)));
	}
	AssertTrue(cPictures.Get(VK_Van, 0, 11) == cPictures.Get(VK_Van, 0, 0));
	AssertTrue(cPictures.Get(VK_Van, 0, 1) != cPictures.Get(VK_Van, 0, 0));
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A whole vehicle for each way along the roads, longer than the props it's
// put together from and near at the end that's nearer; and one that drives
// through an area is drawn there, mostly all of it, and taken away again.
//
//////////////////////////////////////////////////////////////////////////
void TestVehiclePictures(CCity* pcCity)
{
	CPictureStore			cStore;
	CVehiclePictures		cPictures;
	Ptr<CCitySimulation>	pSimulation;
	CAreaMovers				cMovers;
	CArrayTemplate<uint32>	auiBefore;
	Ptr<CCityArea>			pArea;
	SVehiclePicture*		psPicture;
	SVehiclePicture*		psBox;
	SCityVehicle*			psVehicle;
	SInt32Vec2				sCell;
	int32					iKind;
	int32					iHeading;
	int32					iUnlike;
	int32					iFar;
	int32					iTick;
	int32					iTried;
	int32					iWhole;
	int32					iChanged;
	int32					x;
	int32					y;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(pcCity->GetGrid()->GetPropTable(), cStore.GetPropPictures(), NULL);
	for (iKind = 0; iKind < VK_Max; iKind++)
	{
		for (iHeading = 0; iHeading < VEHICLE_HEADINGS; iHeading++)
		{
			psPicture = cPictures.Get((uint8)iKind, (uint8)(iHeading % VEHICLE_COLOURS), (uint8)iHeading);
			AssertTrue((psPicture->cColours.GetWidth() > ((iKind == VK_Scooter) ? CELL_HALF_WIDTH / 2 : CELL_HALF_WIDTH * 2)) && (psPicture->cColours.GetWidth() <= CELL_HALF_WIDTH * ((iKind == VK_Bus) ? 5 : 4)));
			AssertTrue((psPicture->sCorner.x < 0) && (psPicture->sCorner.x + psPicture->cColours.GetWidth() > 0));
			AssertTrue((psPicture->sCorner.y < 0) && (psPicture->sCorner.y + psPicture->cColours.GetHeight() > 0));
			iUnlike = 0;
			iFar = 0;
			for (y = 0; y < psPicture->cColours.GetHeight(); y++)
			{
				for (x = 0; x < psPicture->cColours.GetWidth(); x++)
				{
					if (psPicture->cColours.Get(x, y) != COLOUR_CLEAR)
					{
						iUnlike += (Absolute(psPicture->cDepths.Get(x, y) - MOVER_DEPTH_MIDDLE) <= ((iKind == VK_Bus) ? 3 : 2) * PATTERN_SIZE * DEPTH_UNITS) ? 0 : 1;
						iFar += (psPicture->cDepths.Get(x, y) != MOVER_DEPTH_MIDDLE) ? 1 : 0;
					}
				}
			}
			AssertInt(0, iUnlike);
			AssertTrue(iFar > (int32)psPicture->cColours.NumDrawn() / 2);

			//A plain box is the same in every colour.
			psBox = cPictures.Get((uint8)iKind, 0, (uint8)iHeading);
			if ((iKind >= VEHICLE_KINDS) && (iKind != VK_Scooter) && (iKind != VK_Bakkie))
			{
				AssertInt(psBox->cColours.GetWidth(), psPicture->cColours.GetWidth());
				AssertInt(psBox->cColours.GetHeight(), psPicture->cColours.GetHeight());
				AssertInt(psBox->sCorner.x, psPicture->sCorner.x);
				AssertInt(psBox->sCorner.y, psPicture->sCorner.y);
				AssertInt(0, memcmp(psBox->cColours.GetRow(0), psPicture->cColours.GetRow(0), psBox->cColours.GetWidth() * psBox->cColours.GetHeight() * sizeof(ARGB32)));
			}
		}
	}

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 3 * 60, 1, 1);
	ClearParked(pcCity, pSimulation->GetBehaviour()->GetVehicles());
	cMovers.Init(pcCity->GetGrid(), &cStore, NULL);
	cMovers.GetProps()->SetFlames(false);
	//Every object is checked each time one is added in a debug build, which is too slow for an area's pictures, so they're
	//checked once at the end.
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 240, 200);
	AssertSize(1, pSimulation->GetTraffic()->NumVehicles() - pSimulation->GetTraffic()->GetTrips()->Num());
	psVehicle = pSimulation->GetTraffic()->GetVehicle(0);
	iTried = 0;
	iWhole = 0;
	for (iTick = 0; (iTick < 2000) || ((iWhole <= iTried / 8) && (iTick < 8000)); iTick++)		//It's a bus, that much of what it goes by is in front of.
	{
		pSimulation->Tick();
		sCell.Init(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL);
		if ((iTick % 100 != 0) || (psVehicle->uiLane == CITY_NONE) || !pcCity->GetLayout()->IsInside(sCell.x, sCell.y))
		{
			continue;
		}
		pArea->Show(sCell, CITY_LEVELS_MAX);
		KeepColours(pArea->GetImage(), &auiBefore);
		DrawMovers(pArea, &cMovers, &pSimulation);
		AssertTrue(cMovers.GetSeen()->Num() >= 1);		//A window cleaner's cradle may hang on what it goes by.
		iChanged = CountChangedColours(pArea->GetImage(), &auiBefore);
		iWhole += (iChanged > (int32)cPictures.Get(psVehicle->uiKind, psVehicle->uiColour, psVehicle->uiHeading)->cColours.NumDrawn() * 8 / 10) ? 1 : 0;
		iTried++;
		pArea->Draw();
		AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
		auiBefore.Kill();
	}
	AssertTrue(iTried > 10);
	AssertTrue(iWhole > iTried / 8);
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cMovers.Kill();
	pSimulation = NULL;
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's parked is drawn in its place, and somebody's who clicks on the middle of it, but for a few that something stands before.
//
//////////////////////////////////////////////////////////////////////////
static void TestParkedDrawn(CCity* pcCity)
{
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	CAreaMovers				cMovers;
	CArrayTemplate<uint32>	auiBefore;
	Ptr<CCityArea>			pArea;
	COwnedVehicles*			pcVehicles;
	SParkingPlace*			psPlace;
	SInt32Vec3				sMiddle;
	SInt32Vec2				sPoint;
	size					ui;
	int32					iTried;
	int32					iFound;
	int32					iChanged;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 3 * 60, 1, 1);
	pcVehicles = pSimulation->GetBehaviour()->GetVehicles();
	cMovers.Init(pcCity->GetGrid(), &cStore, NULL);
	cMovers.GetProps()->SetFlames(false);
	AssertTrue(pcVehicles->NumVehicles() > 20);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 240, 200);
	iTried = 0;
	iFound = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui += 1 + pcVehicles->NumVehicles() / 20)
	{
		psPlace = pcVehicles->GetPlace(pcVehicles->Get(ui)->uiPlace);
		pArea->Show(SInt32Vec2(psPlace->uiX, psPlace->uiY), 1);
		KeepColours(pArea->GetImage(), &auiBefore);
		DrawMovers(pArea, &cMovers, &pSimulation);
		iChanged = CountChangedColours(pArea->GetImage(), &auiBefore);
		sMiddle = pcVehicles->GetMiddle(pcVehicles->Get(ui));
		sMiddle.z += 3 * WALK_UNITS;
		sPoint = GetMoverPlace(pArea, sMiddle);
		iTried++;
		iFound += ((iChanged > 100) && (cMovers.GetSeen()->FindVehicleAt(pArea, sPoint) == ui)) ? 1 : 0;
		pArea->Draw();
		AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
		auiBefore.Kill();
	}
	gcLogger.Info2(IntToString(iFound), " of ", IntToString(iTried), " parked vehicles are seen and found", NULL);
	AssertTrue(iTried > 10);
	AssertTrue(iFound * 3 > iTried * 2);
	AssertInt(BEHAVIOUR_NONE, cMovers.GetSeen()->FindVehicleAt(pArea, SInt32Vec2(-5, -5)));
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cMovers.Kill();
	pSimulation = NULL;
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityTraffic(void)
{
	CCity		cCity;
	int32		iWay;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 1);
	TestVehicleHeadings();
	TestVehiclesTouching();
	TestCityTrafficLanes(&cCity);
	TestLeftTurns(&cCity);
	for (iWay = 0; iWay < TEST_LIGHTS_WAYS; iWay++)
	{
		TestLightsRound(&cCity, iWay);
	}
	TestCityTrafficSame(&cCity);
	TestCityTrafficPassing();
	TestVehiclePictures(&cCity);
	TestParkedDrawn(&cCity);
	TestVehicleTurns(&cCity);
	TestCityTrafficDrive(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

