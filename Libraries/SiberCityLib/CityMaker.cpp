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
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "BuildingCrossings.h"
#include "BuildingFittings.h"
#include "BuildingPlanner.h"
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
// What's numbered in 16 bits, the last of which is for none.
//
//////////////////////////////////////////////////////////////////////////
static bool IsNumbered(size uiNum, const char* szWhat)
{
	if (uiNum <= CITY_NONE)
	{
		return true;
	}
	return gcLogger.Error2(__METHOD__, " There are ", SizeToString(uiNum), " ", szWhat, " in the city, more than their numbers hold.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// All of them are looked at, so that it's told of each.
//
//////////////////////////////////////////////////////////////////////////
static bool AreAllNumbered(CCity* pcCity)
{
	bool	bFit;

	bFit = IsNumbered(pcCity->GetLayout()->GetLots()->NumElements(), "lots");
	bFit = IsNumbered(pcCity->GetLayout()->GetRoads()->NumElements(), "roads") && bFit;
	bFit = IsNumbered(pcCity->GetRooms()->NumRooms(), "rooms") && bFit;
	bFit = IsNumbered(pcCity->GetRooms()->NumHomes(), "homes") && bFit;
	bFit = IsNumbered(pcCity->GetRooms()->NumCores(), "cores") && bFit;
	return IsNumbered(pcCity->GetPatterns()->NumPatterns(), "patterns") && bFit;
}


//////////////////////////////////////////////////////////////////////////
//
// Everything on the layout.  Where the ground's level is known before the scooter shops are chosen, and those before what's put on the pavements.
//
//////////////////////////////////////////////////////////////////////////
static void BuildCity(CCity* pcCity, uint32 uiSeed, int32 iRelief, int32 iThreads, int32 iPlace, bool bScooterShops)
{
	CStreetBuilder		cStreets;
	CBuildingPlan		cPlan;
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
	SCityMade*			psMade;

	pcCity->Begin(uiSeed);
	psMade = pcCity->GetMade();

	cStreets.Init(pcCity->GetLayout(), pcCity->GetGrid());
	cGround.Init(pcCity->GetLayout(), &cStreets, pcCity->GetGrid(), uiSeed, iRelief);
	cGround.Plan();
	pcCity->SetRelief(cGround.GetGround()->GetRelief());
	if (bScooterShops)
	{
		PlaceScooterShops(pcCity->GetLayout(), &cStreets, &cGround);
	}
	cStreets.Build();
	cPlan.Init(pcCity->GetLayout(), pcCity->GetGrid(), &cGround, pcCity->GetRooms());
	cPlan.Plan();
	psMade->uiRoomsCutOff = cPlan.NumRoomsCutOff();
	cBuildings.Init(&cPlan, pcCity->GetLayout(), pcCity->GetGrid());
	cLayers.Init();
	cLayers.Make(pcCity);
	cOpen.Init(pcCity->GetLayout(), &cBuildings, &cGround, &cLayers);
	cOpen.Plan();
	cBuildings.SetOpenGround(&cOpen);
	cBuildings.Build();
	cFurnisher.Init(pcCity->GetGrid(), pcCity->GetRooms());
	cThreads.Init(iThreads);
	cFurnisher.FurnishAll(&cThreads);
	cThreads.Kill();
	psMade->uiFurnishings = cFurnisher.NumThings();
	cFurnisher.Kill();
	cGround.Make();
	cLines.Init(pcCity->GetLayout(), pcCity->GetGrid());
	cLines.Build();
	cLines.Kill();
	psMade->uiDoorsCutOff = cBuildings.PutSteps();
	psMade->uiCrossingsBlocked = PutCrossings(pcCity->GetGrid(), pcCity->GetRooms(), &cBuildings);
	cTrees.Init(iPlace);
	cGroundFittings.Init(pcCity->GetLayout(), &cBuildings, &cOpen, pcCity->GetGrid(), &cTrees);
	cGroundFittings.PutBanks();

	psMade->bRoadsGood = pcCity->GetRoads()->Make(pcCity->GetLayout());
	pcCity->GetBuses()->Plan(pcCity->GetLayout(), pcCity->GetRoads());
	cStreetFittings.Init(pcCity->GetLayout(), &cStreets, &cBuildings, pcCity->GetBuses(), pcCity->GetGrid(), &cTrees);
	cStreetFittings.PutStops();
	pcCity->GetBuses()->Finish();
	cStreets.Park(pcCity->GetBuses());
	cParking.Init(pcCity->GetLayout(), &cPlan, pcCity->GetGrid(), pcCity->GetRooms());
	psMade->uiServiceVehicles = cParking.ParkAll();
	cParking.Kill();
	cStreets.OpenKerbs();
	cLineFittings.Init(pcCity->GetLayout(), pcCity->GetGrid());
	cLineFittings.FitAll();
	cLineFittings.Kill();
	cBuildings.HangSigns();
	cPrisons.Init(pcCity->GetLayout(), &cPlan, pcCity->GetGrid());
	cPrisons.FitAll();
	cPrisons.Kill();
	cFittings.Init(pcCity->GetLayout(), &cBuildings, pcCity->GetGrid(), pcCity->GetRooms());
	cFittings.HangAll();
	cFittings.GetFans()->PutGalleyFans(pcCity->GetRooms());
	cFittings.GetFans()->PutWorksFans(pcCity->GetRooms());
	cFittings.GetFans()->PutGalleyVents(pcCity->GetRooms());
	cFittings.FindWindows(pcCity->GetRooms(), pcCity->GetWindows());
	cFittings.Kill();
	cStreetFittings.PutTicketBooths();
	cGroundFittings.PutThings();
	cGroups.Init(pcCity->GetLayout(), &cBuildings, pcCity->GetGrid());
	cGroups.FitShacks();
	cGroups.FitRoofs();
	cGroups.FitGrounds();
	cGroups.Kill();
	psMade->uiYardGates = cGroundFittings.PutGates(&psMade->uiGateSteps);
	cGroundFittings.PutEdges();
	asBays.Init();
	cStreetFittings.FitAll(&cOpen, &asBays);
	cGroundFittings.PutStallSigns();
	cGroundFittings.PutLying();
	cGroundFittings.Kill();
	pcCity->GetFans()->Make(pcCity->GetGrid(), pcCity->GetRooms(), &cBuildings);
	cStreetFittings.Kill();
	cTrees.Kill();

	pcCity->GetRecords()->Make(pcCity->GetLayout(), &cPlan, &cGround, pcCity->GetRoads());
	cGround.Kill();
	cBuildings.Kill();
	cPlan.Kill();
	cOpen.Kill();		//The buildings had it.
	cLayers.Kill();
	cStreets.Kill();

	FindParkingPlaces(pcCity->GetLayout(), pcCity->GetGrid(), &asBays);
	asBays.Kill();
	pcCity->GetPictures()->Gather(pcCity->GetGrid());
	psMade->bNumbersFit = AreAllNumbered(pcCity);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void MakeCity(CCity* pcCity, uint32 uiSeed, int32 iWidth, int32 iDepth, int32 iRelief, int32 iThreads, int32 iPlace)
{
	SCityRecipe		sRecipe;

	sRecipe.uiSeed = uiSeed;
	sRecipe.iWidth = iWidth;
	sRecipe.iDepth = iDepth;
	sRecipe.iRelief = iRelief;
	sRecipe.iPlace = iPlace;
	RemakeCity(pcCity, &sRecipe, iThreads);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void RemakeCity(CCity* pcCity, const SCityRecipe* psRecipe, int32 iThreads)
{
	CCityPlanner	cPlanner;
	SCityRecipe		sRecipe;

	sRecipe = *psRecipe;	//It may be pcCity's own.
	pcCity->Clear(sRecipe.iWidth, sRecipe.iDepth);
	cPlanner.Init(pcCity->GetLayout(), sRecipe.uiSeed);
	cPlanner.Plan();
	cPlanner.Kill();
	BuildCity(pcCity, sRecipe.uiSeed, sRecipe.iRelief, iThreads, sRecipe.iPlace, true);
	pcCity->SetRecipe(&sRecipe);
}


//////////////////////////////////////////////////////////////////////////
//
// Every kind of building there is, on lots of one size, each twice: across
// a street from itself, so that it's seen facing both ways.
//
//////////////////////////////////////////////////////////////////////////
void MakeCityOfKinds(CCity* pcCity, uint32 uiSeed)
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

	pcCity->Clear(KINDS_ACROSS * KINDS_WIDTH, KINDS_DOWN * KINDS_DEPTH);
	for (i = 0; i < KINDS_DOWN; i++)
	{
		cRect.Init(0, i * KINDS_DEPTH + KINDS_LOT_DEPTH, KINDS_ACROSS * KINDS_WIDTH, i * KINDS_DEPTH + KINDS_LOT_DEPTH + gasRoadKinds[CG_Street].iWidth);
		pcCity->GetLayout()->AddRoad(CG_Street, true, &cRect);
		cRect.Init(0, (i + 1) * KINDS_DEPTH - gasRoadKinds[CG_Alley].iWidth, KINDS_ACROSS * KINDS_WIDTH, (i + 1) * KINDS_DEPTH);
		pcCity->GetLayout()->AddRoad(CG_Alley, true, &cRect);
	}
	memset(&sBlock, 0, sizeof(SLayoutBlock));
	sBlock.cRect.Init(0, 0, pcCity->GetLayout()->GetWidth(), pcCity->GetLayout()->GetDepth());
	sBlock.eDistrict = CD_DenseCommerce;
	pcCity->GetLayout()->GetBlocks()->Add(&sBlock);
	memset(&sDistrict, 0, sizeof(SLayoutDistrict));
	sDistrict.eKind = CD_DenseCommerce;
	pcCity->GetLayout()->GetDistricts()->Add(&sDistrict);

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
			psLot = pcCity->GetLayout()->GetLots()->Get(pcCity->GetLayout()->AddLot(&cRect, 0));
			psLot->eUse = (iKind < BK_Max) ? (ELotUse)iBest : LU_Park;
			psLot->eKind = (iKind < BK_Max) ? (EBuildingKind)iKind : BK_Any;
			psLot->iStoreys = (iKind < BK_Max) ? 3 : 0;
			psLot->eFront = (iSide == 0) ? CS_South : CS_North;
		}
	}
	BuildCity(pcCity, uiSeed, 0, 1, CITY_NO_PLACE, false);
}

