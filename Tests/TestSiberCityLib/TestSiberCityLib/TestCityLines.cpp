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
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/GroundMaker.h"
#include "SiberCityLib/LinePlanner.h"
#include "SiberCityLib/TableRows.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_LINES_SEEDS		12
#define TEST_MOTORWAY_TICKS		2400
#define TEST_TRAINS_TICKS		6000
#define TEST_CLEARANCE			14		//Fine cells: the highest vehicle is 12.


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
// The railway and the motorway have no gap in them, and what drives under
// either has room to.
//
//////////////////////////////////////////////////////////////////////////
void TestLinesBuilt(CCityMaker* pcMaker)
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
	for (ui = 0; ui < pcMaker->mcLayout.GetLines()->NumElements(); ui++)
	{
		psLine = pcMaker->mcLayout.GetLines()->Get(ui);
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
				iGaps += (pcMaker->mcGrid.GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, iTop) != FK_Air) ? 0 : 1;
				if (pcMaker->mcLayout.GetGround(x, y) <= CG_Street)
				{
					iUnder++;
					iGround = pcMaker->mcGrid.GetGroundHeight(x, y) + 2;
					for (z = iGround; z < iGround + TEST_CLEARANCE; z++)
					{
						iLow += (pcMaker->mcGrid.GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, z) == FK_Air) ? 0 : 1;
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
// Vehicles go onto the motorway and off it by its slip roads, all on it are
// at its height, and it keeps moving.
//
//////////////////////////////////////////////////////////////////////////
void TestMotorwayTraffic(CCityMaker* pcMaker)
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
	int32					iSeen;
	int32					iStanding;
	int32					iWas;
	int32					iIs;
	int64					iSpeed;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 8 * 60, 1);
	pcTraffic = pSimulation->GetTraffic();
	pcTraffic->FillStreets(TRAFFIC_VEHICLES_MOST);		//Nothing else goes from a street onto the motorway.
	memset(aiLanes, 0, sizeof(aiLanes));
	for (ui = 0; ui < pcTraffic->NumLanes(); ui++)
	{
		aiLanes[pcTraffic->GetLane(ui)->uiRoad]++;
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
	iSeen = 0;
	iStanding = 0;
	iSpeed = 0;
	for (iTick = 0; iTick < TEST_MOTORWAY_TICKS; iTick++)
	{
		pSimulation->Tick();
		for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
		{
			psVehicle = pcTraffic->GetVehicle(ui);
			iWas = (*auiLanes.Get(ui) != CITY_NONE) ? pcTraffic->GetLane(*auiLanes.Get(ui))->uiRoad : -1;
			iIs = (psVehicle->uiLane != CITY_NONE) ? pcTraffic->GetLane(psVehicle->uiLane)->uiRoad : -1;
			iUp += ((iWas == TR_Street) && (iIs == TR_SlipUp)) ? 1 : 0;
			iOn += ((iWas == TR_SlipUp) && (iIs == TR_Motorway)) ? 1 : 0;
			iOff += ((iWas == TR_Motorway) && (iIs == TR_SlipDown)) ? 1 : 0;
			iDown += ((iWas == TR_SlipDown) && (iIs == TR_Street)) ? 1 : 0;
			*auiLanes.Get(ui) = psVehicle->uiLane;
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
void TestTrains(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityRailway*	pcRailway;
	SCityTrain*		psTrain;
	SCityTrain*		psOther;
	SLayoutStation*	psStation;
	SInt32Vec3		sPlace;
	SInt32Vec2		sStep;
	uint8			uiKind;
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

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 8 * 60, 1, 0);
	pcRailway = pSimulation->GetRailway();
	uiStations = pcMaker->mcLayout.GetStations()->NumElements();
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
				if (pcRailway->GetPart(ui, iPart, &sPlace, &uiKind, &uiHeading) && (sPlace.x >= 0) && (sPlace.y >= 0) && (sPlace.x < CITY_CELLS_IN_KILOMETRE * TRAFFIC_CELL) && (sPlace.y < CITY_CELLS_IN_KILOMETRE * TRAFFIC_CELL))
				{
					iParts++;
					iOffRails += (pcMaker->mcGrid.GetPatternKind(sPlace.x / WALK_UNITS - Absolute(sStep.y) * 4, sPlace.y / WALK_UNITS - Absolute(sStep.x) * 4, sPlace.z / WALK_UNITS - 1) == FK_TramRail) ? 0 : 1;
					iOffRails += (pcMaker->mcGrid.GetPatternKind(sPlace.x / WALK_UNITS - sStep.y * 16 - Absolute(sStep.y) * 4, sPlace.y / WALK_UNITS + sStep.x * 16 - Absolute(sStep.x) * 4, sPlace.z / WALK_UNITS - 1) == FK_TramRail) ? 0 : 1;
				}
			}
			if (pcRailway->IsStopped(ui) && !abStopped[ui])
			{
				aiStops[ui]++;
				pcRailway->GetPart(ui, TRAIN_PARTS / 2, &sPlace, &uiKind, &uiHeading);
				iAt = 0;
				for (uiStation = 0; uiStation < uiStations; uiStation++)
				{
					psStation = pcMaker->mcLayout.GetStations()->Get(uiStation);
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


//////////////////////////////////////////////////////////////////////////
//
// A slip road is shown as high as the motorway it goes to is, and not all of it whatever's shown: its road up to there, and
// from there on its wall, cut off level.
//
//////////////////////////////////////////////////////////////////////////
void TestSlipRoadsCut(CCityMaker* pcMaker)
{
	static const int32	aiLevels[] = {1, 2, 5, 6, 7, 40};
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	SLayoutLot*		psLot;
	SAreaPicture*	psShown;
	SInt32Vec2		sPlace;
	int32			aaiHighest[SLIP_LENGTH][SLIP_LENGTH];
	int32			iTop;
	int32			iGround;
	int32			iWrongTops;
	int32			iWrong;
	int32			iRoad;
	int32			iCut;
	int32			x;
	int32			y;
	size			uiLot;
	size			uiShown;
	size			ui;

	cStore.Init(&pcMaker->mcGrid, &pcMaker->mcPictures, NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(&pcMaker->mcGrid, &cStore, 2600, 2000);
	for (uiLot = 0; uiLot < pcMaker->mcLayout.GetLots()->NumElements(); uiLot++)
	{
		if (pcMaker->mcLayout.GetLots()->Get(uiLot)->eUse == LU_Slip)
		{
			break;
		}
	}
	psLot = pcMaker->mcLayout.GetLots()->Get(uiLot);
	for (ui = 0; ui < NUM_ROWS(aiLevels); ui++)
	{
		pArea->Show(SInt32Vec2((psLot->cRect.GetLeft() + psLot->cRect.GetRight()) / 2, (psLot->cRect.GetTop() + psLot->cRect.GetBottom()) / 2), aiLevels[ui]);
		for (y = 0; y < SLIP_LENGTH; y++)
		{
			for (x = 0; x < SLIP_LENGTH; x++)
			{
				aaiHighest[y][x] = pArea->GetHeight();
			}
		}
		for (uiShown = 0; uiShown < pArea->NumShown(); uiShown++)
		{
			psShown = pArea->GetShown(uiShown);
			if ((pcMaker->mcLayout.GetLotAt(psShown->uiX, psShown->uiY) == psLot) && !cStore.IsProp(psShown->uiPicture))
			{
				x = psShown->uiX - psLot->cRect.GetLeft();
				y = psShown->uiY - psLot->cRect.GetTop();
				aaiHighest[y][x] = Lesser(aaiHighest[y][x], psShown->sPlace.y);
			}
		}

		iTop = GROUND_LOWEST + aiLevels[ui] * PATTERN_SIZE;
		iWrongTops = 0;
		iWrong = 0;
		iRoad = 0;
		iCut = 0;
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				iGround = pcMaker->mcGrid.GetGroundHeight(x, y);
				iWrongTops += ((iGround >= GROUND_LOWEST + 2) && (pArea->GetTop(x, y) != iTop)) ? 1 : 0;
				sPlace = pArea->GetPlace(x, y, (iGround < iTop) ? iGround : iTop - PATTERN_SIZE);
				sPlace.y += 2 * CELL_HALF_HEIGHT - GetPictureHeight(pcMaker->mcGrid.GetSlope(x, y));
				if ((sPlace.x >= 0) && (sPlace.x < pArea->GetWidth() - PICTURE_WIDTH) && (sPlace.y >= 0) && (sPlace.y < pArea->GetHeight() - PICTURE_WIDTH))
				{
					iWrong += (aaiHighest[y - psLot->cRect.GetTop()][x - psLot->cRect.GetLeft()] == sPlace.y) ? 0 : 1;
					iRoad += (iGround < iTop) ? 1 : 0;
					iCut += (iGround < iTop) ? 0 : 1;
				}
			}
		}
		AssertInt(0, iWrongTops);
		AssertInt(0, iWrong);
		AssertTrue(iRoad + iCut == SLIP_LENGTH * SLIP_WIDTH);
		AssertBool(aiLevels[ui] * PATTERN_SIZE <= gasLineKinds[LK_Motorway].iHeight, iCut > 0);
	}

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLines(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestLinesPlanned();

	cMaker.Init();
	cMaker.Make(1);
	TestLinesBuilt(&cMaker);
	TestSlipRoadsCut(&cMaker);
	TestMotorwayTraffic(&cMaker);
	TestTrains(&cMaker);
	cMaker.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
