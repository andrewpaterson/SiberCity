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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "SiberCityLib/AreaChanges.h"
#include "SiberCityLib/BuildingFittings.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/GroundMaker.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/LineBuilder.h"
#include "SiberCityLib/LinePlanner.h"
#include "SiberCityLib/SlipRoads.h"
#include "SiberCityLib/TableRows.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_LINES_SEEDS		12
#define TEST_WATER_MOST		90		//Game cells.
#define TEST_MOTORWAY_TICKS		2400
#define TEST_TRAINS_TICKS		6000
#define TEST_CLEARANCE			14		//Fine cells: the highest vehicle is 12.


//////////////////////////////////////////////////////////////////////////
//
// The canal's water is as deep everywhere, the basin and what's under the bridges too, on concrete, and there's a wall all along it.
//
//////////////////////////////////////////////////////////////////////////
static void TestCanalDeep(CCity* pcCity)
{
	int32	iColumns;
	int32	iWalls;

	AssertInt(0, CountCanalFaults(pcCity->GetLayout(), pcCity->GetGrid(), 0, &iColumns, &iWalls));
	AssertTrue(iColumns > 1000 * PATTERN_SIZE * PATTERN_SIZE);
	AssertTrue(iWalls > 500);
}


//////////////////////////////////////////////////////////////////////////
//
// Each city has one of each, the railway and the motorway right across it,
// with nothing of the city's in its strip but the roads that cross it.
//
//////////////////////////////////////////////////////////////////////////
void TestLinesPlanned(void)
{
	CCityLayout		cLayout;
	SLayoutLine*	psLine;
	SLayoutCell*	psCell;
	SLayoutLot*		psLot;
	uint32			uiSeed;
	size			ui;
	int32			aiKinds[LK_Max];
	int32			iOther;
	int32			iRoads;
	int32			iSlips;
	int32			iDocks;
	int32			x;
	int32			y;

	for (uiSeed = 0; uiSeed < TEST_LINES_SEEDS; uiSeed++)
	{
		PlanTestCity(&cLayout, uiSeed);
		memset(aiKinds, 0, sizeof(aiKinds));
		iOther = 0;
		iRoads = 0;
		for (ui = 0; ui < cLayout.GetLines()->NumElements(); ui++)
		{
			psLine = cLayout.GetLines()->Get(ui);
			aiKinds[psLine->eKind]++;
			AssertInt(gasLineKinds[psLine->eKind].iWidth, psLine->bAlongX ? psLine->cRect.GetHeight() : psLine->cRect.GetWidth());
			if (psLine->eKind != LK_Canal)
			{
				AssertInt(CITY_CELLS_IN_KILOMETRE, psLine->bAlongX ? psLine->cRect.GetWidth() : psLine->cRect.GetHeight());
			}
			for (y = psLine->cRect.GetTop(); y < psLine->cRect.GetBottom(); y++)
			{
				for (x = psLine->cRect.GetLeft(); x < psLine->cRect.GetRight(); x++)
				{
					psCell = cLayout.GetCell(x, y);
					iRoads += (psCell->uiLot == CITY_NONE) ? 1 : 0;
					iOther += ((psCell->uiLot == CITY_NONE) || IsLineUse(cLayout.GetLots()->Get(psCell->uiLot)->eUse)) ? 0 : 1;
				}
			}
		}
		AssertInt(2, aiKinds[LK_Canal]);	//It turns a corner.
		AssertInt(1, aiKinds[LK_Railway]);
		AssertInt(1, aiKinds[LK_Motorway]);
		AssertInt(0, iOther);
		AssertTrue(iRoads > 0);
		AssertTrue((cLayout.GetStations()->NumElements() >= 3) && (cLayout.GetStations()->NumElements() <= STATIONS_MOST));

		iSlips = 0;
		iDocks = 0;
		for (ui = 0; ui < cLayout.GetLots()->NumElements(); ui++)
		{
			psLot = cLayout.GetLots()->Get(ui);
			iSlips += (psLot->eUse == LU_Slip) ? 1 : 0;
			iDocks += ((psLot->eUse == LU_Canal) && cLayout.GetBlocks()->Get(psLot->uiBlock)->bDocks) ? 1 : 0;
		}
		AssertInt(8, iSlips);
		AssertTrue(iDocks > 0);
		cLayout.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The canal's as wide on one side of what crosses it as it is under it and on the other: all the water beside a bridge goes on under it, and all
// that's under it comes out.
//
//////////////////////////////////////////////////////////////////////////
void TestCanalUnderBridges(void)
{
	CCityLayout		cLayout;
	SInt32Vec2		sStep;
	SInt32Vec2		sBeside;
	uint32			uiSeed;
	int32			iCrossings;		//Places where it goes under something,
	int32			iWider;			//where it only stops at the road,
	int32			iNarrower;		//and where what's under it doesn't come out.
	int32			iSide;
	int32			x;
	int32			y;
	bool			bWater;
	bool			bUnder;

	for (uiSeed = 0; uiSeed < TEST_LINES_SEEDS; uiSeed++)
	{
		PlanTestCity(&cLayout, uiSeed);
		iCrossings = 0;
		iWider = 0;
		iNarrower = 0;
		for (y = 1; y < cLayout.GetDepth() - 1; y++)
		{
			for (x = 1; x < cLayout.GetWidth() - 1; x++)
			{
				for (iSide = 0; iSide < CS_Max; iSide++)
				{
					sStep = GetSideStep((ECitySide)iSide);
					sBeside.Init(x + sStep.x, y + sStep.y);
					bWater = IsCanalWater(&cLayout, sBeside.x, sBeside.y);
					bUnder = (cLayout.GetCell(x, y)->uiMarks & LAYOUT_WATER) != 0;
					iCrossings += (bUnder && bWater) ? 1 : 0;
					iWider += (!bUnder && bWater && (cLayout.GetGround(x, y) <= CG_Street)) ? 1 : 0;
					iWider += (!bUnder && bWater && (cLayout.GetGround(x, y) == CG_Pavement)) ? 1 : 0;
					iNarrower += (bUnder && !bWater && (cLayout.GetGround(x, y) != CG_Alley) && (cLayout.GetGround(sBeside.x, sBeside.y) == CG_Alley)) ? 1 : 0;
				}
			}
		}
		AssertTrue(iCrossings > 0);
		AssertInt(0, iWider);
		AssertInt(0, iNarrower);
		cLayout.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody by a canal has far to go to a road or a footbridge over it.  Its basin is at its end, and the quay goes round that.
//
//////////////////////////////////////////////////////////////////////////
static void TestFootbridges(void)
{
	CCityLayout		cLayout;
	SLayoutLine*	psLine;
	SInt32Vec2		sMiddle;
	uint32			uiSeed;
	uint16			uiLot;
	size			ui;
	int32			iLongest;
	int32			iWater;
	int32			iLength;
	int32			i;

	iLongest = 0;
	for (uiSeed = 0; uiSeed < TEST_LINES_SEEDS; uiSeed++)
	{
		PlanTestCity(&cLayout, uiSeed);
		for (ui = 0; ui < cLayout.GetLines()->NumElements(); ui++)
		{
			psLine = cLayout.GetLines()->Get(ui);
			iLength = (psLine->eKind != LK_Canal) ? 0 : (psLine->bAlongX ? psLine->cRect.GetWidth() : psLine->cRect.GetHeight());
			iWater = 0;
			for (i = 0; i < iLength; i++)
			{
				sMiddle.x = psLine->bAlongX ? psLine->cRect.GetLeft() + i : (psLine->cRect.GetLeft() + psLine->cRect.GetRight()) / 2;
				sMiddle.y = psLine->bAlongX ? (psLine->cRect.GetTop() + psLine->cRect.GetBottom()) / 2 : psLine->cRect.GetTop() + i;
				uiLot = cLayout.GetCell(sMiddle.x, sMiddle.y)->uiLot;
				iWater = ((uiLot != CITY_NONE) && !cLayout.GetBlocks()->Get(cLayout.GetLots()->Get(uiLot)->uiBlock)->bDocks) ? iWater + 1 : 0;
				iLongest = Greater(iLongest, iWater);
			}
		}
		cLayout.Kill();
	}
	AssertTrue(iLongest > 0);
	AssertTrue(iLongest <= TEST_WATER_MOST);
	gcLogger.Info2("The longest canal without a way over it: ", IntToString(iLongest), " game cells", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The railway and the motorway have no gap in them, and what drives under
// either has room to.
//
//////////////////////////////////////////////////////////////////////////
void TestLinesBuilt(CCity* pcCity)
{
	SLayoutLine*	psLine;
	size			ui;
	int32			iEdge;
	int32			iGaps;
	int32			iLow;
	int32			iUnder;
	int32			iAcross;
	int32			iTop;
	int32			iGround;
	int32			x;
	int32			y;
	int32			z;

	iGaps = 0;
	iLow = 0;
	iUnder = 0;
	for (ui = 0; ui < pcCity->GetLayout()->GetLines()->NumElements(); ui++)
	{
		psLine = pcCity->GetLayout()->GetLines()->Get(ui);
		if (psLine->eKind == LK_Canal)
		{
			continue;
		}
		iEdge = LINE_LANE_WIDTH + ((psLine->eKind == LK_Motorway) ? SLIP_WIDTH : 0);
		iTop = GROUND_LOWEST + gasLineKinds[psLine->eKind].iHeight;
		for (y = psLine->cRect.GetTop(); y < psLine->cRect.GetBottom(); y++)
		{
			for (x = psLine->cRect.GetLeft(); x < psLine->cRect.GetRight(); x++)
			{
				iAcross = psLine->bAlongX ? y - psLine->cRect.GetTop() : x - psLine->cRect.GetLeft();
				if ((iAcross < iEdge) || (iAcross >= gasLineKinds[psLine->eKind].iWidth - iEdge))
				{
					continue;
				}
				iGaps += (pcCity->GetGrid()->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, iTop) != FK_Air) ? 0 : 1;
				if (pcCity->GetLayout()->GetGround(x, y) <= CG_Street)
				{
					iUnder++;
					iGround = pcCity->GetGrid()->GetGroundHeight(x, y) + 2;
					for (z = iGround; z < iGround + TEST_CLEARANCE; z++)
					{
						iLow += (pcCity->GetGrid()->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, z) == FK_Air) ? 0 : 1;
					}
				}
			}
		}
	}
	AssertInt(0, iGaps);
	AssertInt(0, iLow);
	AssertTrue(iUnder > 100);
}


//////////////////////////////////////////////////////////////////////////
//
// The railings along the canal go round its corners, and don't stop a fine cell short of each other.
//
//////////////////////////////////////////////////////////////////////////
static void TestQuayCorners(CCity* pcCity)
{
	CCityGrid*	pcGrid;
	int32		iRailings;
	int32		iGaps;
	int32		x;
	int32		y;
	int32		z;
	int32		i;
	bool		abRailing[4];

	pcGrid = pcCity->GetGrid();
	iRailings = 0;
	iGaps = 0;
	for (y = 1; y < pcCity->GetLayout()->GetDepth(); y++)
	{
		for (x = 1; x < pcCity->GetLayout()->GetWidth(); x++)
		{
			for (i = 0; i < 4; i++)
			{
				if (pcCity->GetLayout()->GetGround(x - (i & 1), y - i / 2) != CG_Lot)
				{
					break;
				}
			}
			if (i == 4)
			{
				continue;
			}
			z = pcGrid->GetGroundHeight(x - (i & 1), y - i / 2) + PAVEMENT_SURFACE_Z + 4;
			for (i = 0; i < 4; i++)
			{
				abRailing[i] = pcGrid->GetPatternKind(x * PATTERN_SIZE - (i & 1), y * PATTERN_SIZE - i / 2, z) == FK_Railing;
				iRailings += abRailing[i] ? 1 : 0;
			}
			iGaps += ((abRailing[0] == abRailing[3]) && (abRailing[1] == abRailing[2]) && (abRailing[0] != abRailing[1])) ? 1 : 0;
		}
	}
	AssertInt(0, iGaps);
	AssertTrue(iRailings > 200);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any corner of something that's driven, or the middle of its side, is in a barrier.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInBarrier(CCity* pcCity, SCityVehicle* psVehicle, ECitySide eSide)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sPlace;
	int32		iAlong;
	int32		iAside;
	int32		i;
	int32		j;

	sStep = GetSideStep(eSide);
	for (i = -1; i <= 1; i++)
	{
		for (j = -1; j <= 1; j += 2)
		{
			iAlong = i * (gasVehicleKinds[psVehicle->uiKind].iLength / 2 - 1);
			iAside = j * (gasVehicleKinds[psVehicle->uiKind].iWide * WALK_UNITS / 2 - 1);
			sPlace.Init(psVehicle->sPlace.x + sStep.x * iAlong - sStep.y * iAside, psVehicle->sPlace.y + sStep.y * iAlong + sStep.x * iAside);
			if (pcCity->GetGrid()->GetPatternKind(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS, psVehicle->sPlace.z / WALK_UNITS + 1) == FK_ConcreteBarrier)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Vehicles go onto the motorway and off it by its slip roads, all on it are
// at its height, and it keeps moving.
//
//////////////////////////////////////////////////////////////////////////
void TestMotorwayTraffic(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityTraffic*			pcTraffic;
	CArrayTemplate<uint16>	auiLanes;
	SCityVehicle*			psVehicle;
	size					ui;
	int32					aiLanes[TR_SlipDown + 1];
	int32					iTick;
	int32					iOn;
	int32					iOff;
	int32					iUp;
	int32					iDown;
	int32					iWrongHeight;
	int32					iThrough;		//The barriers,
	int32					iFloating;		//and off the slip roads or into them.
	int32					iOnSlips;
	int32					z;
	int32					iSeen;
	int32					iStanding;
	int32					iWas;
	int32					iIs;
	int64					iSpeed;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, 1, TRAFFIC_VEHICLES_MOST, 1, true);		//Nothing else goes from a street onto the motorway.
	pcTraffic = pSimulation->GetTraffic();
	memset(aiLanes, 0, sizeof(aiLanes));
	for (ui = 0; ui < pcTraffic->GetNetwork()->NumLanes(); ui++)
	{
		aiLanes[pcTraffic->GetNetwork()->GetLane(ui)->uiRoad]++;
	}
	AssertInt(4, aiLanes[TR_Motorway]);
	AssertInt(4, aiLanes[TR_SlipUp]);
	AssertInt(4, aiLanes[TR_SlipDown]);

	auiLanes.Init();
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		auiLanes.Add(&pcTraffic->GetVehicle(ui)->uiLane);
	}
	iOn = 0;
	iOff = 0;
	iUp = 0;
	iDown = 0;
	iWrongHeight = 0;
	iThrough = 0;
	iFloating = 0;
	iOnSlips = 0;
	iSeen = 0;
	iStanding = 0;
	iSpeed = 0;
	for (iTick = 0; iTick < TEST_MOTORWAY_TICKS; iTick++)
	{
		pSimulation->Tick();
		for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
		{
			psVehicle = pcTraffic->GetVehicle(ui);
			iWas = (*auiLanes.Get(ui) != CITY_NONE) ? pcTraffic->GetNetwork()->GetLane(*auiLanes.Get(ui))->uiRoad : -1;
			iIs = (psVehicle->uiLane != CITY_NONE) ? pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->uiRoad : -1;
			iUp += ((iWas == TR_Street) && (iIs == TR_SlipUp)) ? 1 : 0;
			iOn += ((iWas == TR_SlipUp) && (iIs == TR_Motorway)) ? 1 : 0;
			iOff += ((iWas == TR_Motorway) && (iIs == TR_SlipDown)) ? 1 : 0;
			iDown += ((iWas == TR_SlipDown) && (iIs == TR_Street)) ? 1 : 0;
			*auiLanes.Get(ui) = psVehicle->uiLane;
			if ((iIs == TR_Motorway) || (((iIs == TR_SlipUp) || (iIs == TR_SlipDown)) && !psVehicle->bCrossing))
			{
				iThrough += IsInBarrier(pcCity, psVehicle, (ECitySide)pcTraffic->GetNetwork()->GetLane(psVehicle->uiLane)->uiSide) ? 1 : 0;
			}
			if (((iIs == TR_SlipUp) || (iIs == TR_SlipDown)) && !psVehicle->bCrossing)
			{
				iOnSlips++;
				z = psVehicle->sPlace.z / WALK_UNITS;
				iFloating += (IsFineKindSolid(pcCity->GetGrid()->GetPatternKind(psVehicle->sPlace.x / WALK_UNITS, psVehicle->sPlace.y / WALK_UNITS, z - 1)) ||
					IsFineKindSolid(pcCity->GetGrid()->GetPatternKind(psVehicle->sPlace.x / WALK_UNITS, psVehicle->sPlace.y / WALK_UNITS, z))) ? 0 : 1;
				iFloating += (pcCity->GetGrid()->GetPatternKind(psVehicle->sPlace.x / WALK_UNITS, psVehicle->sPlace.y / WALK_UNITS, z + 1) == FK_Air) ? 0 : 1;
			}
			if (iIs == TR_Motorway)
			{
				iSeen++;
				iSpeed += psVehicle->iSpeed;
				iStanding += (psVehicle->iSpeed == 0) ? 1 : 0;
				iWrongHeight += (psVehicle->sPlace.z == (GROUND_LOWEST + gasLineKinds[LK_Motorway].iHeight + 1) * WALK_UNITS) ? 0 : 1;
			}
		}
	}
	gcLogger.Info2(IntToString(iUp), " go up the slip roads, ", IntToString(iOn), " onto the motorway, ", IntToString(iOff), " off it and ", IntToString(iDown), " down", NULL);
	AssertTrue(iUp > 5);
	AssertTrue(iOn > 10);
	AssertTrue(iOff > 10);
	AssertTrue(iDown > 10);
	AssertInt(0, iWrongHeight);
	AssertInt(0, iThrough);
	AssertInt(0, iFloating);
	AssertTrue(iOnSlips > 1000);
	AssertTrue(iSeen / TEST_MOTORWAY_TICKS > 60);
	AssertTrue(iSpeed / iSeen > 150);
	AssertTrue(iStanding * 20 < iSeen);
	auiLanes.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every train stops at every station and at nothing else, keeps to its left
// and to the rails, and never comes near the one ahead.
//
//////////////////////////////////////////////////////////////////////////
void TestTrains(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityRailway*	pcRailway;
	SCityTrain*		psTrain;
	SCityTrain*		psOther;
	SLayoutStation*	psStation;
	SInt32Vec3		sPlace;
	SInt32Vec2		sStep;
	uint8			uiHeading;
	size			uiStation;
	size			uiStations;
	size			ui;
	size			uj;
	int32			aiStops[2 * TRAINS_EACH_WAY];
	int32			aiAway[2 * TRAINS_EACH_WAY];
	bool			abStopped[2 * TRAINS_EACH_WAY];
	int32			iClose;
	int32			iOffRails;
	int32			iNotAtPlatform;
	int32			iAt;
	int32			iParts;
	int32			iTick;
	int32			iPart;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, 1, 0);
	pcRailway = pSimulation->GetRailway();
	uiStations = pcCity->GetLayout()->GetStations()->NumElements();
	AssertSize(2 * TRAINS_EACH_WAY, pcRailway->NumTrains());

	memset(aiStops, 0, sizeof(aiStops));
	memset(aiAway, 0, sizeof(aiAway));
	memset(abStopped, 0, sizeof(abStopped));
	iClose = 0;
	iOffRails = 0;
	iNotAtPlatform = 0;
	iParts = 0;
	for (iTick = 0; iTick < TEST_TRAINS_TICKS; iTick++)
	{
		pSimulation->Tick();
		for (ui = 0; ui < pcRailway->NumTrains(); ui++)
		{
			psTrain = pcRailway->GetTrain(ui);
			if (!psTrain->bRunning)
			{
				aiAway[ui]++;
				abStopped[ui] = false;
				continue;
			}
			for (uj = 0; uj < pcRailway->NumTrains(); uj++)
			{
				psOther = pcRailway->GetTrain(uj);
				iClose += ((uj != ui) && psOther->bRunning && (psOther->uiSide == psTrain->uiSide) && (Absolute(psOther->iAlong - psTrain->iAlong) < TRAIN_LENGTH)) ? 1 : 0;
			}

			//A rail is 4 fine cells to each side of its middle, and the other track's 12 and 20 to its right.
			sStep = GetSideStep((ECitySide)psTrain->uiSide);
			for (iPart = 0; iPart < TRAIN_PARTS; iPart++)
			{
				if (pcRailway->GetPart(ui, iPart, &sPlace, &uiHeading) && (sPlace.x >= 0) && (sPlace.y >= 0) && (sPlace.x < CITY_CELLS_IN_KILOMETRE * TRAFFIC_CELL) && (sPlace.y < CITY_CELLS_IN_KILOMETRE * TRAFFIC_CELL))
				{
					iParts++;
					iOffRails += (pcCity->GetGrid()->GetPatternKind(sPlace.x / WALK_UNITS - Absolute(sStep.y) * 4, sPlace.y / WALK_UNITS - Absolute(sStep.x) * 4, sPlace.z / WALK_UNITS - 1) == FK_TramRail) ? 0 : 1;
					iOffRails += (pcCity->GetGrid()->GetPatternKind(sPlace.x / WALK_UNITS - sStep.y * 16 - Absolute(sStep.y) * 4, sPlace.y / WALK_UNITS + sStep.x * 16 - Absolute(sStep.x) * 4, sPlace.z / WALK_UNITS - 1) == FK_TramRail) ? 0 : 1;
				}
			}
			if (pcRailway->IsStopped(ui) && !abStopped[ui])
			{
				aiStops[ui]++;
				pcRailway->GetPart(ui, TRAIN_PARTS / 2, &sPlace, &uiHeading);
				iAt = 0;
				for (uiStation = 0; uiStation < uiStations; uiStation++)
				{
					psStation = pcCity->GetLayout()->GetStations()->Get(uiStation);
					iAt += ((sPlace.x >= psStation->cRect.GetLeft() * TRAFFIC_CELL) && (sPlace.x <= psStation->cRect.GetRight() * TRAFFIC_CELL) && (sPlace.y >= psStation->cRect.GetTop() * TRAFFIC_CELL) && (sPlace.y <= psStation->cRect.GetBottom() * TRAFFIC_CELL)) ? 1 : 0;
				}
				iNotAtPlatform += (iAt == 1) ? 0 : 1;
			}
			abStopped[ui] = pcRailway->IsStopped(ui);
		}
	}
	AssertInt(0, iClose);
	AssertInt(0, iOffRails);
	AssertInt(0, iNotAtPlatform);
	AssertTrue(iParts > TEST_TRAINS_TICKS * TRAIN_PARTS);
	for (ui = 0; ui < pcRailway->NumTrains(); ui++)
	{
		AssertTrue(aiStops[ui] >= (int32)uiStations);
		AssertTrue(aiAway[ui] > 0);
	}
	pSimulation = NULL;
}


//One of a railway's signals, and how far past it the front of each train was.
struct STestSignal
{
	SInt32Vec2	sCell;
	uint8		uiTurn;
	bool		bClear;
	int32		aiPast[2 * TRAINS_EACH_WAY];
};


//////////////////////////////////////////////////////////////////////////
//
// Each has its back to the way that trains go by it.  It's red from when one has until that's well on, and none goes by a red one.
//
//////////////////////////////////////////////////////////////////////////
static void TestSignals(CCity* pcCity)
{
	Ptr<CCitySimulation>		pSimulation;
	CArrayTemplate<STestSignal>	asSignals;
	CCityRailway*				pcRailway;
	STestSignal					sSignal;
	STestSignal*				psSignal;
	SCityProp*					psProps;
	SInt32Vec3					sPlace;
	SInt32Vec2					sStep;
	size						uiProps;
	size						ui;
	size						uj;
	uint8						uiHeading;
	int32						iTick;
	int32						iPast;
	int32						iAside;
	int32						iPassed;
	int32						iAtRed;
	int32						iWrongWay;
	int32						iWrongClear;
	int32						iClear;
	int32						x;
	int32						y;

	memset(&sSignal, 0, sizeof(STestSignal));
	asSignals.Init();
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProps); uiProps > 0; uiProps--, psProps++)
			{
				if (psProps->uiProp == PR_RailSignal)
				{
					sSignal.sCell.Init(x, y);
					sSignal.uiTurn = (uint8)(psProps->uiPlace >> PROP_TURN_SHIFT);
					asSignals.Add(&sSignal);
				}
			}
		}
	}
	AssertTrue(asSignals.NumElements() > 10);

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, 1, 0);
	pcRailway = pSimulation->GetRailway();
	iPassed = 0;
	iAtRed = 0;
	iWrongWay = 0;
	iWrongClear = 0;
	iClear = 0;
	for (iTick = 0; iTick < TEST_TRAINS_TICKS; iTick++)
	{
		for (ui = 0; ui < asSignals.NumElements(); ui++)
		{
			asSignals.Get(ui)->bClear = pcRailway->IsClear(asSignals.Get(ui)->sCell);
			iClear += asSignals.Get(ui)->bClear ? 1 : 0;
		}
		pSimulation->Tick();
		for (uj = 0; uj < pcRailway->NumTrains(); uj++)
		{
			for (ui = 0; ui < asSignals.NumElements(); ui++)
			{
				psSignal = asSignals.Get(ui);
				if (!pcRailway->GetPart(uj, 0, &sPlace, &uiHeading))
				{
					psSignal->aiPast[uj] = 0;
					continue;
				}
				sStep = GetSideStep((ECitySide)pcRailway->GetTrain(uj)->uiSide);
				sPlace.x -= psSignal->sCell.x * TRAFFIC_CELL + TRAFFIC_CELL / 2;
				sPlace.y -= psSignal->sCell.y * TRAFFIC_CELL + TRAFFIC_CELL / 2;
				iAside = Absolute(sPlace.x * sStep.y) + Absolute(sPlace.y * sStep.x);
				iPast = sPlace.x * sStep.x + sPlace.y * sStep.y + TRAIN_PART / 2;
				if (iAside < 3 * TRAFFIC_CELL / 2)
				{
					if ((psSignal->aiPast[uj] < 0) && (iPast > 0))
					{
						iPassed++;
						iAtRed += psSignal->bClear ? 0 : 1;
						iWrongWay += (psSignal->uiTurn == pcRailway->GetTrain(uj)->uiSide) ? 0 : 1;
					}
					iWrongClear += ((iPast > 0) && (iPast < TRAIN_LENGTH) && pcRailway->IsClear(psSignal->sCell)) ? 1 : 0;
				}
				psSignal->aiPast[uj] = iPast;
			}
		}
	}
	AssertTrue(iPassed >= (int32)asSignals.NumElements());
	AssertInt(0, iAtRed);
	AssertInt(0, iWrongWay);
	AssertInt(0, iWrongClear);
	AssertTrue(iClear > TEST_TRAINS_TICKS * (int32)asSignals.NumElements() / 2);
	pSimulation = NULL;
	asSignals.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A slip road's on piers wherever somebody fits under it, and solid from there down to its foot.  Its road goes up evenly to
// the motorway, and on beside it with nothing between them.
//
//////////////////////////////////////////////////////////////////////////
void TestSlipRoadsBuilt(CCity* pcCity)
{
	CCityGrid*	pcGrid;
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;
	SInt32Vec2	sCell;
	size		ui;
	int32		iRise;
	int32		iUnder;		//How high the clear space is that's under it.
	int32		iSlips;
	int32		iWrong;
	int32		iTight;		//Where it isn't solid but nobody fits.
	int32		iWasted;	//Where it's solid but somebody would.
	int32		iSolid;
	int32		iPiers;
	int32		iGaps;
	int32		i;
	int32		j;
	int32		x;
	int32		y;
	int32		z;

	pcGrid = pcCity->GetGrid();
	iSlips = 0;
	iWrong = 0;
	iTight = 0;
	iWasted = 0;
	iSolid = 0;
	iPiers = 0;
	iGaps = 0;
	for (ui = 0; ui < pcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		psLot = pcCity->GetLayout()->GetLots()->Get(ui);
		if (psLot->eUse != LU_Slip)
		{
			continue;
		}
		iSlips++;
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				iRise = GetSlipRise(psLot, x, y);
				iWrong += ((pcGrid->GetSlope(x, y) == SLOPE_FLAT) && (pcGrid->GetGroundHeight(x, y) == GROUND_LOWEST)) ? 0 : 1;
				for (z = GROUND_LOWEST + iRise + TEST_CLEARANCE; pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, z) == FK_Air; z--)
				{
				}
				iWrong += (pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, z) == FK_Asphalt) ? 0 : 1;
				iWrong += ((z - GROUND_LOWEST == iRise) || ((z - GROUND_LOWEST == iRise + 1) && (GetSlipClimb(psLot, 2 * x + 1, 2 * y + 1, 2) > 0) && (iRise < gasLineKinds[LK_Motorway].iHeight))) ? 0 : 1;

				iUnder = 0;
				for (z = GROUND_LOWEST + 1; z < GROUND_LOWEST + iRise; z++)
				{
					iUnder += (pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, z) == FK_Air) ? 1 : 0;
				}
				iTight += ((iUnder > 0) && (iUnder < PERSON_HEIGHT)) ? 1 : 0;
				iWasted += ((iUnder == 0) && (iRise > PERSON_HEIGHT + 7)) ? 1 : 0;
				iSolid += ((iUnder == 0) && (iRise > 1)) ? 1 : 0;
				if (iUnder > 0)
				{
					i = 0;
					for (z = GROUND_LOWEST + 1; z < GROUND_LOWEST + iRise; z++)
					{
						i += (pcGrid->GetPatternKind(IsAlongX(psLot->eFront) ? x * PATTERN_SIZE + 4 : psLot->cRect.GetLeft() * PATTERN_SIZE + 6, IsAlongX(psLot->eFront) ? psLot->cRect.GetTop() * PATTERN_SIZE + 6 : y * PATTERN_SIZE + 4, z) == FK_Air) ? 1 : 0;
					}
					iPiers += (i == 0) ? 1 : 0;
				}
			}
		}

		//Past its top there's road all the way across, and then less and less of it.
		sStep = GetSideStep(GetOppositeSide(psLot->eFront));
		sCell.Init((sStep.x > 0) ? psLot->cRect.GetRight() : ((sStep.x < 0) ? psLot->cRect.GetLeft() - 1 : psLot->cRect.GetLeft()), (sStep.y > 0) ? psLot->cRect.GetBottom() : ((sStep.y < 0) ? psLot->cRect.GetTop() - 1 : psLot->cRect.GetTop()));
		for (i = 0; i < SLIP_MERGE + SLIP_TAPER; i++)
		{
			for (j = 0; j < SLIP_WIDTH; j++)
			{
				x = sCell.x + i * sStep.x + ((sStep.x == 0) ? j : 0);
				y = sCell.y + i * sStep.y + ((sStep.y == 0) ? j : 0);
				iUnder = (pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, GetLineHeight(LK_Motorway)) == FK_Asphalt) ? 1 : 0;
				iGaps += ((i < SLIP_MERGE) && (iUnder == 0)) ? 1 : 0;
				iUnder = Lesser(GetMergeWidth(pcCity->GetLayout(), SInt32Vec2(x, y), IsAlongX(psLot->eFront), 0), GetMergeWidth(pcCity->GetLayout(), SInt32Vec2(x, y), IsAlongX(psLot->eFront), PATTERN_SIZE - 1));
				iWrong += ((iUnder > 0) && ((iUnder == SLIP_WIDTH * PATTERN_SIZE) == (i < SLIP_MERGE))) ? 0 : 1;
			}
		}
	}
	AssertInt(8, iSlips);
	AssertInt(0, iWrong);
	AssertInt(0, iTight);
	AssertInt(0, iWasted);
	AssertInt(0, iGaps);
	AssertTrue(iSolid >= 8 * SLIP_WIDTH * PERSON_HEIGHT);
	AssertTrue(iPiers >= 8 * SLIP_WIDTH * 3);
}


//////////////////////////////////////////////////////////////////////////
//
// It's shown as high as the motorway is, and not all of it whatever's shown: its road up to there with nothing of its under
// side past that, but for what's solid and its piers, which are cut off level.  Its lines are paint, and no window's light.
//
//////////////////////////////////////////////////////////////////////////
void TestSlipRoadsCut(CCity* pcCity)
{
	static const int32	aiLevels[] = {1, 2, 3, 5, 6, 7, 40};
	CPictureStore		cStore;
	CAreaChanges		cChanges;
	Ptr<CCityArea>		pArea;
	SLayoutLot*			psLot;
	SAreaPicture*		psShown;
	int32				aaiHighest[SLIP_LENGTH][SLIP_LENGTH];
	int32				iRise;
	int32				iHighest;
	int32				iWrong;
	int32				iRoad;
	int32				iCut;
	int32				iLit;
	int32				x;
	int32				y;
	size				uiLot;
	size				ui;
	size				uiShown;

	for (uiLot = 0; (uiLot < pcCity->GetLayout()->GetLots()->NumElements()) && (pcCity->GetLayout()->GetLots()->Get(uiLot)->eUse != LU_Slip); uiLot++)
	{
	}
	AssertTrue(uiLot < pcCity->GetLayout()->GetLots()->NumElements());
	if (uiLot == pcCity->GetLayout()->GetLots()->NumElements())
	{
		return;
	}
	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cChanges.Init(pcCity->GetGrid(), &cStore, pcCity->GetRooms());
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 2600, 2000);
	psLot = pcCity->GetLayout()->GetLots()->Get(uiLot);
	for (ui = 0; ui < NUM_ROWS(aiLevels); ui++)
	{
		pArea->Show(SInt32Vec2((psLot->cRect.GetLeft() + psLot->cRect.GetRight()) / 2, (psLot->cRect.GetTop() + psLot->cRect.GetBottom()) / 2), aiLevels[ui]);
		memset(aaiHighest, 0xff, sizeof(aaiHighest));
		for (uiShown = 0; uiShown < pArea->NumShown(); uiShown++)
		{
			psShown = pArea->GetShown(uiShown);
			if ((pcCity->GetLayout()->GetLotAt(psShown->uiX, psShown->uiY) == psLot) && !cStore.IsProp(psShown->uiPicture))
			{
				x = psShown->uiX - psLot->cRect.GetLeft();
				y = psShown->uiY - psLot->cRect.GetTop();
				aaiHighest[y][x] = Greater(aaiHighest[y][x], psShown->uiLevel);
			}
		}

		iWrong = 0;
		iRoad = 0;
		iCut = 0;
		for (y = 0; y < psLot->cRect.GetHeight(); y++)
		{
			for (x = 0; x < psLot->cRect.GetWidth(); x++)
			{
				iRise = GetSlipRise(psLot, psLot->cRect.GetLeft() + x, psLot->cRect.GetTop() + y);
				iHighest = aaiHighest[y][x];
				if (iRise / PATTERN_SIZE < aiLevels[ui])
				{
					iRoad++;
					iWrong += ((iHighest >= iRise / PATTERN_SIZE) && (iHighest < aiLevels[ui])) ? 0 : 1;
				}
				else
				{
					iCut++;
					iWrong += (iHighest < aiLevels[ui]) ? 0 : 1;
					iWrong += ((iHighest <= 0) || (pcCity->GetPatterns()->GetLean(pcCity->GetGrid()->GetPattern(psLot->cRect.GetLeft() + x, psLot->cRect.GetTop() + y, iHighest).uiPattern) == SLOPE_FLAT)) ? 0 : 1;
				}
			}
		}
		AssertInt(0, iWrong);
		AssertInt(SLIP_LENGTH * SLIP_WIDTH, iRoad + iCut);
		AssertTrue(iRoad > 0);
		AssertBool(aiLevels[ui] * PATTERN_SIZE <= gasLineKinds[LK_Motorway].iHeight, iCut > 0);

		cChanges.Find(pArea);
		iLit = 0;
		for (uiShown = 0; uiShown < cChanges.NumChanges(); uiShown++)
		{
			uiLot = pcCity->GetLayout()->GetCell(cChanges.GetChange(uiShown)->uiX, cChanges.GetChange(uiShown)->uiY)->uiLot;
			iLit += ((uiLot != CITY_NONE) && ((pcCity->GetLayout()->GetLots()->Get(uiLot)->eUse == LU_Slip) || (pcCity->GetLayout()->GetLots()->Get(uiLot)->eUse == LU_Undercroft)) &&
				!cStore.IsProp(cChanges.GetChange(uiShown)->uiPicture)) ? 1 : 0;
		}
		AssertInt(0, iLit);
	}

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cChanges.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a lane narrows beside the motorway its line goes on into the motorway's without a gap, and each pattern that has its
// barrier, its line or the edge under it has a finished picture, as they go in steps.  Nothing's there where that's clear.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeEnds(CCity* pcCity)
{
	CPictureStore		cStore;
	CDepthPicture		cDepths;
	CCityGrid*			pcGrid;
	SLayoutLine*		psLine;
	SCityPicture*		psPicture;
	STurnedPattern		sPattern;
	SInt32Vec2			sBeside;
	SInt32Vec2			sCell;
	SInt32Vec2			sFine;
	SCityProp*			psProp;
	size				ui;
	size				uiProps;
	int32				iAlong;
	int32				iSide;
	int32				iOut;
	int32				iUnder;
	int32				iLines;
	int32				iEdges;
	int32				iEnds;
	int32				iBroken;
	int32				iUnfinished;
	int32				iWrong;
	int32				iTubes;
	int32				i;
	int32				j;
	int32				x;
	int32				y;
	int32				z;
	uint16				uiKind;

	for (ui = 0; (ui < pcCity->GetLayout()->GetLines()->NumElements()) && (pcCity->GetLayout()->GetLines()->Get(ui)->eKind != LK_Motorway); ui++)
	{
	}
	AssertTrue(ui < pcCity->GetLayout()->GetLines()->NumElements());
	if (ui == pcCity->GetLayout()->GetLines()->NumElements())
	{
		return;
	}
	pcGrid = pcCity->GetGrid();
	cStore.Init(pcGrid, pcCity->GetPictures(), ".." _FS_ ".." _FS_ ".." _FS_ "Pictures");
	psLine = pcCity->GetLayout()->GetLines()->Get(ui);
	iEnds = 0;
	iBroken = 0;
	iUnfinished = 0;
	iWrong = 0;
	iTubes = 0;
	for (iAlong = 0; iAlong < GetLength(&psLine->cRect, psLine->bAlongX); iAlong++)
	{
		for (i = 0; i < GetDeckWidth(LK_Motorway); i++)
		{
			sCell = GetCellAlong(&psLine->cRect, psLine->bAlongX, iAlong, gasLineKinds[LK_Motorway].iMargin + i);
			for (uiProps = pcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				iTubes += ((psProp->uiProp >= PR_NeonBowlPink + NE_Tube * NEON_COLOURS) && (psProp->uiProp < PR_NeonBowlPink + (NE_Tube + 1) * NEON_COLOURS) &&
					(GetPropTurn(psProp) % 2 == GetSideOver(psLine->bAlongX, false) % 2) && (pcGrid->GetPropPlace(sCell.x, sCell.y, psProp).z >= GetLineHeight(LK_Motorway) - PATTERN_SIZE)) ? 1 : 0;	//Those over a pavement are across it.
			}
		}
		for (iSide = 0; iSide < 2; iSide++)
		{
			sBeside = GetCellAlong(&psLine->cRect, psLine->bAlongX, iAlong, gasLineKinds[LK_Motorway].iMargin + ((iSide == 0) ? -1 : GetDeckWidth(LK_Motorway)));
			if (GetMergePast(pcCity->GetLayout(), sBeside, psLine->bAlongX, 0) == GetMergePast(pcCity->GetLayout(), sBeside, psLine->bAlongX, PATTERN_SIZE - 1))
			{
				continue;
			}
			iEnds++;
			for (j = 0; j < PATTERN_SIZE; j++)
			{
				iLines = 0;
				for (iOut = -PATTERN_SIZE; iOut < SLIP_WIDTH * PATTERN_SIZE; iOut++)
				{
					i = (iSide == 0) ? PATTERN_SIZE - 1 - iOut : iOut;
					sFine.Init(sBeside.x * PATTERN_SIZE + (psLine->bAlongX ? j : i), sBeside.y * PATTERN_SIZE + (psLine->bAlongX ? i : j));
					iLines += (pcGrid->GetPatternKind(sFine.x, sFine.y, GetLineHeight(LK_Motorway)) == FK_YellowRoadLine) ? 1 : 0;
				}
				iBroken += (iLines == 1) ? 0 : 1;
			}
			for (iOut = -1; iOut < SLIP_WIDTH; iOut++)
			{
				sCell = GetCellAlong(&psLine->cRect, psLine->bAlongX, iAlong, gasLineKinds[LK_Motorway].iMargin + ((iSide == 0) ? -1 - iOut : GetDeckWidth(LK_Motorway) + iOut));
				for (iUnder = (iOut < 0) ? 0 : 1; iUnder >= 0; iUnder--)
				{
					iEdges = 0;
					z = GetLineHeight(LK_Motorway) - iUnder * PATTERN_SIZE;
					for (i = 0; i < PATTERN_CELLS; i++)
					{
						uiKind = pcGrid->GetPatternKind(sCell.x * PATTERN_SIZE + i % PATTERN_SIZE, sCell.y * PATTERN_SIZE + i / PATTERN_SIZE % PATTERN_SIZE, z + i / (PATTERN_SIZE * PATTERN_SIZE));
						iEdges += ((uiKind == FK_YellowRoadLine) || (uiKind == FK_ConcreteBarrier) || (uiKind == FK_ConcreteColumn)) ? 1 : 0;
					}
					if (iEdges == 0)
					{
						continue;
					}
					sPattern = pcGrid->GetPattern(sCell.x, sCell.y, (z - pcGrid->GetBase(sCell.x, sCell.y)) / PATTERN_SIZE);
					psPicture = cStore.FindPicture(sPattern.uiPattern, sPattern.uiTurn, pcGrid->GetPictureSlope(sCell.x, sCell.y, sPattern));
					iUnfinished += cStore.IsFinished(cStore.GetIndex(psPicture)) ? 0 : 1;
					cDepths.Init();
					cStore.DrawDepths(&cDepths, cStore.GetIndex(psPicture));
					for (y = 0; y < cDepths.GetHeight(); y++)
					{
						for (x = 0; x < cDepths.GetWidth(); x++)
						{
							iWrong += ((cDepths.Get(x, y) != 0) && (cStore.GetColours(cStore.GetIndex(psPicture))->Get(x, y) == COLOUR_CLEAR)) ? 1 : 0;
						}
					}
					cDepths.Kill();
				}
			}
		}
	}
	AssertInt(8 * SLIP_TAPER, iEnds);
	AssertInt(0, iBroken);
	AssertInt(0, iUnfinished);
	AssertInt(0, iWrong);
	AssertInt(0, iTubes);
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// People walk straight through under the motorway, but not where vehicles are kept.
//
//////////////////////////////////////////////////////////////////////////
static void TestUnderMotorway(CCity* pcCity)
{
	CArrayTemplate<SInt32Vec2>	asWay;
	CFootPaths					cPaths;
	SLayoutLot*					psLot;
	SInt32Vec2					sFrom;
	SInt32Vec2					sTo;
	size						uiLot;
	int32						iKept;
	int32						iOpen;
	int32						iWrong;
	int32						iWays;
	int32						iLost;
	int32						iFar;
	int32						iStraight;
	int32						iAlong;
	int32						i;
	bool						bAlongX;
	bool						bKept;

	asWay.Init();
	cPaths.Init();
	cPaths.Make(pcCity->GetLayout(), pcCity->GetGrid());
	iKept = 0;
	iOpen = 0;
	iWrong = 0;
	iWays = 0;
	iLost = 0;
	iFar = 0;
	iStraight = 0;
	for (uiLot = 0; uiLot < pcCity->GetLayout()->GetLots()->NumElements(); uiLot++)
	{
		psLot = pcCity->GetLayout()->GetLots()->Get(uiLot);
		if (psLot->eUse != LU_Undercroft)
		{
			continue;
		}
		bAlongX = pcCity->GetLayout()->GetLines()->Get(pcCity->GetLayout()->GetBlockOf(psLot)->uiLine)->bAlongX;
		bKept = !cPaths.IsUnderMotorway(psLot->cRect.GetLeft(), psLot->cRect.GetTop());
		iKept += bKept ? 1 : 0;
		iOpen += bKept ? 0 : 1;
		for (i = 0; i < psLot->cRect.GetWidth() * psLot->cRect.GetHeight(); i++)
		{
			iWrong += (bKept && cPaths.IsWalkable(psLot->cRect.GetLeft() + i % psLot->cRect.GetWidth(), psLot->cRect.GetTop() + i / psLot->cRect.GetWidth())) ? 1 : 0;
		}
		for (iAlong = 0; !bKept && (iAlong < (bAlongX ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight())); iAlong++)
		{
			sFrom.Init(psLot->cRect.GetLeft() + (bAlongX ? iAlong : -1), psLot->cRect.GetTop() + (bAlongX ? -1 : iAlong));
			sTo.Init(bAlongX ? sFrom.x : psLot->cRect.GetRight(), bAlongX ? psLot->cRect.GetBottom() : sFrom.y);
			if (!cPaths.IsWalkable(sFrom.x, sFrom.y) || !cPaths.IsWalkable(sTo.x, sTo.y))
			{
				continue;
			}
			if (cPaths.FindWay(&asWay, sFrom, sTo))
			{
				iWays++;
				iFar += cPaths.GetFoundFar();
				iStraight += GetCellsApart(sFrom, sTo) * PATTERN_SIZE;
			}
			else
			{
				iLost++;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, iLost);
	AssertTrue(iKept > 0);
	AssertTrue(iOpen > 0);
	AssertTrue(iWays > 100);
	AssertTrue(iFar * 100 <= iStraight * 115);
	gcLogger.Info2("Under the motorway: ", IntToString(iWays), " ways through, ", IntToString((int32)((int64)iFar * 1000 / Greater(iStraight, 1))), " thousandths of straight across", NULL);
	cPaths.Kill();
	asWay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLines(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestLinesPlanned();
	TestFootbridges();
	TestCanalUnderBridges();

	cCity.Init();
	MakeCity(&cCity, 1);
	TestLinesBuilt(&cCity);
	TestCanalDeep(&cCity);
	TestQuayCorners(&cCity);
	TestSlipRoadsBuilt(&cCity);
	TestSlipRoadsCut(&cCity);
	TestMergeEnds(&cCity);
	TestMotorwayTraffic(&cCity);
	TestTrains(&cCity);
	TestSignals(&cCity);
	TestUnderMotorway(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
