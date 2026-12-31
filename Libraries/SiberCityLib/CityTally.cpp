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
#include "LinePlanner.h"
#include "CityTally.h"
#include "CityUnits.h"


//////////////////////////////////////////////////////////////////////////
//
// Where they live, and where those who work do.
//
//////////////////////////////////////////////////////////////////////////
static void TallyPeople(CCity* pcCity, CCityBehaviour* pcPeople)
{
	CCityRecords*	pcRecords;
	SCityLot*		psLot;
	SInt32Vec2		sCell;
	uint16			uiWho;
	uint16			uiLot;

	pcRecords = pcCity->GetRecords();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->HasHome(uiWho))
		{
			continue;	//They've died or left and nobody has their number yet, or they're only visiting.
		}
		sCell = pcPeople->GetDwellingCell(pcPeople->GetHouseholdOf(uiWho)->uiDwelling);
		pcRecords->AddToLayer(CITY_LAYER_POPULATION, sCell.x, sCell.y, 1);
		uiLot = pcPeople->GetLotOfJob(uiWho);
		if (uiLot != CITY_NONE)
		{
			psLot = pcRecords->GetLot(uiLot);
			sCell.Init(psLot->uiX + psLot->uiWidth / 2, psLot->uiY + psLot->uiDepth / 2);
			pcRecords->AddToLayer(CITY_LAYER_JOBS, sCell.x, sCell.y, 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the two counts that a road or a line has what goes uiSide on it is in.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetTrafficWay(uint8 uiSide) { return IsSeenSide(uiSide) ? 0 : 1; }


//////////////////////////////////////////////////////////////////////////
//
// One more that goes uiSide on the city's line of that kind.
//
//////////////////////////////////////////////////////////////////////////
static void CountOnLine(CCity* pcCity, uint8 uiKind, uint8 uiSide)
{
	CArrayTemplate<SCityLine>*	pasLines;
	size						ui;

	pasLines = pcCity->GetRecords()->GetLines();
	for (ui = 0; ui < pasLines->NumElements(); ui++)
	{
		if (pasLines->Get(ui)->uiKind == uiKind)
		{
			pasLines->Get(ui)->auiTraffic[GetTrafficWay(uiSide)]++;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many vehicles and trains each length of road and each line has on it, each way.
//
//////////////////////////////////////////////////////////////////////////
static void TallyTraffic(CCity* pcCity, CCityBehaviour* pcPeople)
{
	CCityTraffic*	pcTraffic;
	CCityRides*		pcRides;
	CCityRailway*	pcRailway;
	SCityVehicle*	psVehicle;
	STrafficLane*	psLane;
	uint16			uiEdge;
	uint16			uiAlong;
	size			ui;

	for (ui = 0; ui < pcCity->GetRoads()->NumEdges(); ui++)
	{
		pcCity->GetRoads()->GetEdge(ui)->auiTraffic[0] = 0;
		pcCity->GetRoads()->GetEdge(ui)->auiTraffic[1] = 0;
	}
	for (ui = 0; ui < pcCity->GetRecords()->GetLines()->NumElements(); ui++)
	{
		pcCity->GetRecords()->GetLines()->Get(ui)->auiTraffic[0] = 0;
		pcCity->GetRecords()->GetLines()->Get(ui)->auiTraffic[1] = 0;
	}
	pcTraffic = pcPeople->GetParts()->pcTraffic;
	for (ui = 0; (pcTraffic != NULL) && (ui < pcTraffic->NumVehicles()); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if (psVehicle->uiLane == CITY_NONE)
		{
			continue;
		}
		psLane = pcTraffic->GetLane(psVehicle->uiLane);
		if (psLane->uiRoad == TR_Motorway)
		{
			CountOnLine(pcCity, LK_Motorway, psLane->uiSide);
		}
		else if (psLane->uiRoad == TR_Street)
		{
			uiEdge = pcCity->GetRoads()->FindEdge(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL, &uiAlong);
			if (uiEdge != CITY_NONE)
			{
				pcCity->GetRoads()->GetEdge(uiEdge)->auiTraffic[GetTrafficWay(psLane->uiSide)]++;
			}
		}
	}
	pcRides = (pcPeople->GetParts()->pcRoutes != NULL) ? pcPeople->GetParts()->pcRoutes->GetRides() : NULL;
	pcRailway = (pcRides != NULL) ? pcRides->GetRailway() : NULL;
	for (ui = 0; (pcRailway != NULL) && (ui < pcRailway->NumTrains()); ui++)
	{
		if (pcRailway->GetTrain(ui)->bRunning)
		{
			CountOnLine(pcCity, LK_Railway, pcRailway->GetTrain(ui)->uiSide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At each stop, and on each platform.
//
//////////////////////////////////////////////////////////////////////////
static void TallyWaiting(CCity* pcCity, CCityBehaviour* pcPeople)
{
	CCityRides*		pcRides;
	SRideStop*		psStop;
	SCityStation*	psStation;
	SCityWalker*	psWalker;
	SRouteLeg*		psLeg;
	uint16			uiWho;
	uint16			uiStop;
	size			ui;
	bool			bAlongX;

	for (ui = 0; ui < pcCity->GetBuses()->NumStops(); ui++)
	{
		pcCity->GetBuses()->GetStop(ui)->uiWaiting = 0;
	}
	for (ui = 0; ui < pcCity->GetRecords()->GetStations()->NumElements(); ui++)
	{
		psStation = pcCity->GetRecords()->GetStations()->Get(ui);
		psStation->auiWaiting[0] = 0;
		psStation->auiWaiting[1] = 0;
	}
	pcRides = (pcPeople->GetParts()->pcRoutes != NULL) ? pcPeople->GetParts()->pcRoutes->GetRides() : NULL;
	for (uiWho = 0; (pcRides != NULL) && (uiWho < pcPeople->NumWhos()); uiWho++)
	{
		psWalker = pcPeople->GetWalkers()->Get(uiWho);
		if ((psWalker->uiLeg != WK_AtStop) || psWalker->bOnDuty)
		{
			continue;
		}
		psLeg = psWalker->asRoute.Get(psWalker->uiRoute);
		uiStop = pcRides->FindStop(psLeg->uiLine, psLeg->uiCall);
		psStop = pcRides->GetStop(uiStop);
		if (psStop->uiPlatform == 0)
		{
			pcCity->GetBuses()->GetStop(uiStop)->uiWaiting++;
			continue;
		}
		psStation = pcCity->GetRecords()->GetStations()->Get(psStop->uiStation);
		bAlongX = pcCity->GetLayout()->GetLines()->Get(psStation->uiLine)->bAlongX;
		psStation->auiWaiting[(bAlongX == (psStop->uiPlatform == 1)) ? 0 : 1]++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the city's file has of how things are now: its layers, what's on each road and line, and who's waiting for a bus or a
// train.  CCityPeopleRecords has the rest.  It's put in the city's own records, over what was there.
//
//////////////////////////////////////////////////////////////////////////
void TallyCity(CCity* pcCity, CCityBehaviour* pcPeople)
{
	static const uint8	auiLayers[] = {CITY_LAYER_TRAFFIC, CITY_LAYER_POLLUTION, CITY_LAYER_CRIME, CITY_LAYER_LAND_VALUE};
	CCityRecords*		pcRecords;
	SInt32Vec2			sCell;
	size				ui;

	pcRecords = pcCity->GetRecords();
	for (sCell.y = 0; sCell.y < pcCity->GetLayout()->GetDepth(); sCell.y += LAYER_CELLS)
	{
		for (sCell.x = 0; sCell.x < pcCity->GetLayout()->GetWidth(); sCell.x += LAYER_CELLS)
		{
			for (ui = 0; ui < sizeof(auiLayers); ui++)
			{
				pcRecords->SetLayer(auiLayers[ui], sCell.x, sCell.y, pcPeople->GetLayers()->Get(auiLayers[ui], sCell));
			}
			pcRecords->SetLayer(CITY_LAYER_POPULATION, sCell.x, sCell.y, 0);
			pcRecords->SetLayer(CITY_LAYER_JOBS, sCell.x, sCell.y, 0);
		}
	}
	TallyPeople(pcCity, pcPeople);
	TallyTraffic(pcCity, pcPeople);
	TallyWaiting(pcCity, pcPeople);
}
