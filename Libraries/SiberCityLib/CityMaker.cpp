/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BuildingCrossings.h"
#include "BuildingFittings.h"
#include "CityLayers.h"
#include "CityPlanner.h"
#include "DealerPlaces.h"
#include "GroundFittings.h"
#include "LineBuilder.h"
#include "LineFittings.h"
#include "OpenGround.h"
#include "ParkingPlaces.h"
#include "PrisonFittings.h"
#include "PropGroups.h"
#include "RoomFurnisher.h"
#include "ServiceParking.h"
#include "StreetBuilder.h"
#include "StreetFittings.h"
#include "CityMaker.h"


#define KINDS_ACROSS		4
#define KINDS_DOWN			4
#define KINDS_WIDTH			16
#define KINDS_LOT_DEPTH		14
#define KINDS_DEPTH			(KINDS_LOT_DEPTH * 2 + 8)	//With a street between two lots, and an alley.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMaker::Init(void)
{
	mcLayout.Init(0, 0);
	InitParts();
	muiSeed = 0;
	miRelief = 0;
	muiDoorsCutOff = 0;
	muiFurnishings = 0;
	muiServiceVehicles = 0;
	muiRoomsCutOff = 0;
	muiCrossingsBlocked = 0;
	mbRoadsGood = true;
}


//////////////////////////////////////////////////////////////////////////
//
// All but the layout, which says how large they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityMaker::InitParts(void)
{
	mcPatterns.Init();
	mcGrid.Init(mcLayout.GetWidth(), mcLayout.GetDepth(), &mcPatterns);
	mcPictures.Init();
	mcRoads.Init();
	mcBuses.Init();
	mcRooms.Init(&mcLayout);
	mcWindows.Init();
	mcFans.Init();
	mcRecords.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMaker::Kill(void)
{
	mcRecords.Kill();
	mcFans.Kill();
	mcWindows.Kill();
	mcRooms.Kill();
	mcBuses.Kill();
	mcRoads.Kill();
	mcPictures.Kill();
	mcGrid.Kill();
	mcPatterns.Kill();
	mcLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In place of any city made before.  iWidth and iDepth are in game cells,
// and iRelief is as high as the ground may rise, in fine cells.  It's the
// same city however many threads make it.  iPlace is one of PlantPlaces.h,
// whose trees it has.
//
//////////////////////////////////////////////////////////////////////////
void CCityMaker::Make(uint32 uiSeed, int32 iWidth, int32 iDepth, int32 iRelief, int32 iThreads, int32 iPlace)
{
	CCityPlanner	cPlanner;

	Kill();
	mcLayout.Init(iWidth, iDepth);
	cPlanner.Init(&mcLayout, uiSeed);
	cPlanner.Plan();
	cPlanner.Kill();
	Build(uiSeed, iRelief, iThreads, iPlace, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Every kind of building there is, on lots of one size, each twice: across
// a street from itself, so that it's seen facing both ways.
//
//////////////////////////////////////////////////////////////////////////
void CCityMaker::MakeKinds(uint32 uiSeed)
{
	SLayoutBlock	sBlock;
	SLayoutDistrict	sDistrict;
	SLayoutLot*		psLot;
	CInt32Rect		cRect;
	int32			iKind;
	int32			iUse;
	int32			iBest;
	int32			iSide;
	int32			iTop;
	int32			i;

	Kill();
	mcLayout.Init(KINDS_ACROSS * KINDS_WIDTH, KINDS_DOWN * KINDS_DEPTH);
	for (i = 0; i < KINDS_DOWN; i++)
	{
		cRect.Init(0, i * KINDS_DEPTH + KINDS_LOT_DEPTH, KINDS_ACROSS * KINDS_WIDTH, i * KINDS_DEPTH + KINDS_LOT_DEPTH + gasRoadKinds[CG_Street].iWidth);
		mcLayout.AddRoad(CG_Street, true, &cRect);
		cRect.Init(0, (i + 1) * KINDS_DEPTH - gasRoadKinds[CG_Alley].iWidth, KINDS_ACROSS * KINDS_WIDTH, (i + 1) * KINDS_DEPTH);
		mcLayout.AddRoad(CG_Alley, true, &cRect);
	}
	memset(&sBlock, 0, sizeof(SLayoutBlock));
	sBlock.cRect.Init(0, 0, mcLayout.GetWidth(), mcLayout.GetDepth());
	sBlock.eDistrict = CD_DenseCommerce;
	mcLayout.GetBlocks()->Add(&sBlock);
	memset(&sDistrict, 0, sizeof(SLayoutDistrict));
	sDistrict.eKind = CD_DenseCommerce;
	mcLayout.GetDistricts()->Add(&sDistrict);

	//Those left over at the end are parks.
	static_assert(BK_Max - BK_Any - 1 <= KINDS_ACROSS * KINDS_DOWN, "There are more kinds of building than places for them.");
	for (iKind = BK_Any + 1; iKind <= KINDS_ACROSS * KINDS_DOWN; iKind++)
	{
		iBest = 0;
		for (iUse = 0; (iUse < LU_Max) && (iKind < BK_Max); iUse++)
		{
			iBest = (gasBuildingKinds[iKind].aiWeights[iUse] > gasBuildingKinds[iKind].aiWeights[iBest]) ? iUse : iBest;
		}
		i = iKind - BK_Any - 1;
		for (iSide = 0; iSide < 2; iSide++)
		{
			iTop = i / KINDS_ACROSS * KINDS_DEPTH + iSide * (KINDS_LOT_DEPTH + gasRoadKinds[CG_Street].iWidth);
			cRect.Init(i % KINDS_ACROSS * KINDS_WIDTH, iTop, (i % KINDS_ACROSS + 1) * KINDS_WIDTH, iTop + KINDS_LOT_DEPTH);
			psLot = mcLayout.GetLots()->Get(mcLayout.AddLot(&cRect, 0));
			psLot->eUse = (iKind < BK_Max) ? (ELotUse)iBest : LU_Park;
			psLot->eKind = (iKind < BK_Max) ? (EBuildingKind)iKind : BK_Any;
			psLot->iStoreys = (iKind < BK_Max) ? 3 : 0;
			psLot->eFront = (iSide == 0) ? CS_South : CS_North;
		}
	}
	Build(uiSeed, 0, 1, CITY_NO_PLACE, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Everything on the layout.  Where the ground's level is known before the scooter shops are chosen, and those before what's put on the pavements.
//
//////////////////////////////////////////////////////////////////////////
void CCityMaker::Build(uint32 uiSeed, int32 iRelief, int32 iThreads, int32 iPlace, bool bScooterShops)
{
	CStreetBuilder		cStreets;
	CBuildingBuilder	cBuildings;
	CGroundMaker		cGround;
	CBuildingFittings	cFittings;
	CPrisonFittings		cPrisons;
	CPropGroups			cGroups;
	CStreetFittings		cStreetFittings;
	CLineBuilder		cLines;
	CLineFittings		cLineFittings;
	CRoomFurnisher		cFurnisher;
	CCityThreads		cThreads;
	CServiceParking		cParking;
	CCityLayers			cLayers;
	COpenGround			cOpen;
	CGroundFittings		cGroundFittings;
	CCityTrees			cTrees;
	CArrayTemplate<SParkingPlace>	asBays;

	InitParts();
	muiSeed = uiSeed;

	cStreets.Init(&mcLayout, &mcGrid);
	cGround.Init(&mcLayout, &cStreets, &mcGrid, uiSeed, iRelief);
	cGround.Plan();
	miRelief = cGround.GetRelief();
	if (bScooterShops)
	{
		PlaceScooterShops(&mcLayout, &cStreets, &cGround);
	}
	cStreets.Build();
	cBuildings.Init(&mcLayout, &mcGrid, &cGround, &mcRooms);
	muiRoomsCutOff = cBuildings.NumRoomsCutOff();
	cLayers.Init();
	cLayers.Make(this);
	cOpen.Init(&mcLayout, &cBuildings, &cGround, &cLayers);
	cOpen.Plan();
	cBuildings.SetOpenGround(&cOpen);
	cBuildings.Build();
	cFurnisher.Init(&mcGrid, &mcRooms);
	cThreads.Init(iThreads);
	cFurnisher.FurnishAll(&cThreads);
	cThreads.Kill();
	muiFurnishings = cFurnisher.NumThings();
	cFurnisher.Kill();
	cGround.Make();
	cLines.Init(&mcLayout, &mcGrid);
	cLines.Build();
	cLines.Kill();
	muiDoorsCutOff = cBuildings.PutSteps();
	muiCrossingsBlocked = PutCrossings(&mcGrid, &mcRooms, &cBuildings);
	cTrees.Init(iPlace);
	cGroundFittings.Init(&mcLayout, &cBuildings, &cOpen, &mcGrid, &cTrees);
	cGroundFittings.PutBanks();

	mbRoadsGood = mcRoads.Make(&mcLayout);
	mcBuses.Plan(&mcLayout, &mcRoads);
	cStreetFittings.Init(&mcLayout, &cStreets, &cBuildings, &mcBuses, &mcGrid, &cTrees);
	cStreetFittings.PutStops();
	mcBuses.Finish();
	cStreets.Park(&mcBuses);
	cParking.Init(&mcLayout, &cBuildings, &mcGrid, &mcRooms);
	muiServiceVehicles = cParking.ParkAll();
	cParking.Kill();
	cStreets.OpenKerbs();
	cLineFittings.Init(&mcLayout, &mcGrid);
	cLineFittings.FitAll();
	cLineFittings.Kill();
	cBuildings.HangSigns();
	cPrisons.Init(&mcLayout, &cBuildings, &mcGrid);
	cPrisons.FitAll();
	cPrisons.Kill();
	cFittings.Init(&mcLayout, &cBuildings, &mcGrid, &mcRooms);
	cFittings.HangAll();
	cFittings.PutGalleyFans(&mcRooms);
	cFittings.PutWorksFans(&mcRooms);
	cFittings.PutGalleyVents(&mcRooms);
	cFittings.FindWindows(&mcRooms, &mcWindows);
	cFittings.Kill();
	cStreetFittings.PutTicketBooths();
	cGroundFittings.PutThings();
	cGroups.Init(&mcLayout, &cBuildings, &mcGrid);
	cGroups.FitRoofs();
	cGroups.FitGrounds();
	cGroups.Kill();
	cGroundFittings.PutEdges();
	asBays.Init();
	cStreetFittings.FitAll(&cOpen, &asBays);
	cGroundFittings.PutLying();
	cGroundFittings.Kill();
	mcFans.Make(&mcGrid, &mcRooms, &cBuildings);
	cStreetFittings.Kill();
	cTrees.Kill();

	mcRecords.Make(&mcLayout, &cBuildings, &cGround, &mcRoads);
	cGround.Kill();
	cBuildings.Kill();
	cOpen.Kill();		//The buildings had it.
	cLayers.Kill();
	cStreets.Kill();

	FindParkingPlaces(&mcLayout, &mcGrid, &asBays);
	asBays.Kill();
	mcPictures.Gather(&mcGrid);
}

