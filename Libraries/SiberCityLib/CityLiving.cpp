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
#include "CityBehaviour.h"
#include "CityMaker.h"
#include "HomeTables.h"
#include "LinePlanner.h"


#define COWED_FEAR			30		//What it takes off how safe someone feels that they've just been intimidated.
#define DARK_FROM			(19 * 60)
#define DARK_UNTIL			(6 * 60)
#define DAYS_WELL_MOST		120		//They're ill on one day in this where the air's clean,
#define DAYS_WELL_LEAST		30		//and in this where it couldn't be worse.
#define CRIME_THEFT			60		//Of 255, what a square's known for after one.
#define CRIME_FIGHT			85


//////////////////////////////////////////////////////////////////////////
//
// Where someone's home is, by its first room.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityBehaviour::GetDwellingCell(uint16 uiDwelling)
{
	SCityRoom*	psRoom;

	psRoom = msParts.pcCity->mcRooms.GetRoom(msParts.pcCity->mcRooms.GetHome(msParts.pcHomes->GetArea(uiDwelling)->uiHome)->uiFirstRoom);
	return SInt32Vec2(psRoom->uiX, psRoom->uiY);
}


//////////////////////////////////////////////////////////////////////////
//
// Each home's, a week, by its kind and by what the land it's on is worth.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SetRents(void)
{
	const SHomeTerms*	psTerms;
	SHomeArea*			psArea;
	uint16				ui;
	int32				iRent;

	for (ui = 0; ui < msParts.pcHomes->NumDwellings(); ui++)
	{
		psArea = msParts.pcHomes->GetArea(ui);
		psTerms = &gasHomeTerms[psArea->uiKind];
		iRent = psTerms->uiRent * (psTerms->bEachBed ? psArea->uiBeds : 1);
		mpHouseholds->GetDwelling(ui)->uiRent = (uint16)((iRent * mcLayers.GetRentPart(GetDwellingCell(ui)) + RENT_AS_LISTED / 2) / RENT_AS_LISTED);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Walking along it, or waiting for a bus.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsInStreet(uint16 uiWho)
{
	uint8	uiLeg;

	uiLeg = mcWalkers.Get(uiWho)->uiLeg;
	return (uiLeg == WK_Street) || (uiLeg == WK_AtStop);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the police, in the hours they work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOnBeat(uint16 uiWho) { return IsJob(uiWho) && (GetPost(GetPerson(uiWho)->uiPost)->uiDress == PDR_Police) && IsDue(uiWho, 0); }


//////////////////////////////////////////////////////////////////////////
//
// Everyone and everything that's in the streets at this minute.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::CountPassing(void)
{
	SCityVehicle*	psVehicle;
	SCityWalker*	psWalker;
	uint16			uiWho;
	size			ui;

	mcLayers.StartMinute();
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (IsInStreet(uiWho))
		{
			psWalker = mcWalkers.Get(uiWho);
			mcLayers.AddPerson(SInt32Vec2(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL), IsOnBeat(uiWho));
		}
	}
	for (ui = 0; (msParts.pcTraffic != NULL) && (ui < msParts.pcTraffic->NumVehicles()); ui++)
	{
		psVehicle = msParts.pcTraffic->GetVehicle(ui);
		if (psVehicle->uiLane != CITY_NONE)
		{
			mcLayers.AddVehicle(SInt32Vec2(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's awake, by the room they're in.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::CountInRooms(void)
{
	SRoomCell*	psCell;
	SInt32Vec2	sCell;
	uint16		uiWho;
	uint8		uiLeg;
	uint8*		puiUp;

	mauiUp.Zero();
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		uiLeg = mcWalkers.Get(uiWho)->uiLeg;
		if (((uiLeg != WK_None) && (uiLeg != WK_Waiting) && (uiLeg != WK_Indoors)) || IsAsleep(uiWho))
		{
			continue;
		}
		sCell = GetPlaceCell(GetPlace(uiWho));
		psCell = msParts.pcCity->mcRooms.GetCell(sCell.x, sCell.y, GetPlaceStorey(GetPlace(uiWho)));
		if ((psCell != NULL) && (psCell->uiRoom != CITY_NONE))
		{
			puiUp = mauiUp.Get(psCell->uiRoom);
			*puiUp = (uint8)Lesser(*puiUp + 1, 255);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// While somebody's up in it.  The lights are always on in what's everybody's to walk through, and where there are only
// machines that take coins.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsRoomLit(uint16 uiRoom)
{
	uint8	uiKind;

	uiKind = msParts.pcCity->mcRooms.GetRoom(uiRoom)->uiKind;
	switch (uiKind)
	{
	case RK_Corridor:
	case RK_Lobby:
	case RK_Core:
	case RK_Passage:
	case RK_Reception:
	case RK_Laundrette:
	case RK_Games:
		return true;

	default:
		return *mauiUp.Get(uiRoom) != 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Indoors there's a door between them and the street, and the police don't go home for fear of it.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetPlaceSafety(uint16 uiWho)
{
	SCityWalker*	psWalker;
	uint8			uiFear;

	uiFear = (GetMood(uiWho)->uiFearUntil > muiTicks) ? COWED_FEAR : (uint8)0;
	if (!IsInStreet(uiWho) || IsOnBeat(uiWho))
	{
		return (uint8)(NEED_MET - uiFear);
	}
	psWalker = mcWalkers.Get(uiWho);
	return LowerNeed(mcLayers.GetSafety(SInt32Vec2(psWalker->sPlace.x / TRAFFIC_CELL, psWalker->sPlace.y / TRAFFIC_CELL), IsDark()), uiFear);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsDark(void) { return (muiMinute >= DARK_FROM) || (muiMinute < DARK_UNTIL); }


//////////////////////////////////////////////////////////////////////////
//
// The fouler the air is where they live, the fewer.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetDaysWell(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint8		uiFoul;

	if (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE)
	{
		return DAYS_WELL_MOST;
	}
	psHousehold = mpHouseholds->Get(GetPerson(uiWho)->uiHousehold);
	uiFoul = mcLayers.Get(CITY_LAYER_POLLUTION, GetDwellingCell(psHousehold->uiDwelling));
	return (uint8)(DAYS_WELL_MOST - uiFoul * (DAYS_WELL_MOST - DAYS_WELL_LEAST) / 255);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TroubleAt(SPlace sPlace, uint8 uiKind)
{
	mcLayers.AddCrime(GetPlaceCell(sPlace), (uiKind == CK_Theft) ? CRIME_THEFT : CRIME_FIGHT);
	TellPaths();
}


//////////////////////////////////////////////////////////////////////////
//
// What the city's file has of how things are now: its layers, what's on each road and line, and who's waiting for a bus or a
// train.  CCityPeopleRecords has the rest.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PutInRecords(void)
{
	static const uint8	auiLayers[] = {CITY_LAYER_TRAFFIC, CITY_LAYER_POLLUTION, CITY_LAYER_CRIME, CITY_LAYER_LAND_VALUE};
	CCityRecords*		pcRecords;
	SInt32Vec2			sCell;
	size				ui;

	pcRecords = &msParts.pcCity->mcRecords;
	for (sCell.y = 0; sCell.y < msParts.pcCity->mcLayout.GetDepth(); sCell.y += LAYER_CELLS)
	{
		for (sCell.x = 0; sCell.x < msParts.pcCity->mcLayout.GetWidth(); sCell.x += LAYER_CELLS)
		{
			for (ui = 0; ui < sizeof(auiLayers); ui++)
			{
				pcRecords->SetLayer(auiLayers[ui], sCell.x, sCell.y, mcLayers.Get(auiLayers[ui], sCell));
			}
			pcRecords->SetLayer(CITY_LAYER_POPULATION, sCell.x, sCell.y, 0);
			pcRecords->SetLayer(CITY_LAYER_JOBS, sCell.x, sCell.y, 0);
		}
	}
	PutPeopleInRecords();
	PutTrafficInRecords();
	PutWaitingInRecords();
}


//////////////////////////////////////////////////////////////////////////
//
// Where they live, and where those who work do.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PutPeopleInRecords(void)
{
	CCityRecords*	pcRecords;
	SCityLot*		psLot;
	SInt32Vec2		sCell;
	uint16			uiWho;
	uint16			uiPost;

	pcRecords = &msParts.pcCity->mcRecords;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE)
		{
			sCell = GetDwellingCell(mpHouseholds->Get(GetPerson(uiWho)->uiHousehold)->uiDwelling);
			pcRecords->SetLayer(CITY_LAYER_POPULATION, sCell.x, sCell.y, (uint8)Lesser(pcRecords->GetLayer(CITY_LAYER_POPULATION, sCell.x, sCell.y) + 1, 255));
		}
		uiPost = GetPerson(uiWho)->uiPost;
		if (IsJob(uiWho) && (GetLotOfPost(uiPost) != CITY_NONE))
		{
			psLot = pcRecords->GetLot(GetLotOfPost(uiPost));
			sCell.Init(psLot->uiX + psLot->uiWidth / 2, psLot->uiY + psLot->uiDepth / 2);
			pcRecords->SetLayer(CITY_LAYER_JOBS, sCell.x, sCell.y, (uint8)Lesser(pcRecords->GetLayer(CITY_LAYER_JOBS, sCell.x, sCell.y) + 1, 255));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many vehicles and trains each length of road and each line has on it, each way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PutTrafficInRecords(void)
{
	CCityMaker*		pcCity;
	CCityRailway*	pcRailway;
	SCityVehicle*	psVehicle;
	STrafficLane*	psLane;
	uint16			uiEdge;
	uint16			uiAlong;
	size			ui;

	pcCity = msParts.pcCity;
	for (ui = 0; ui < pcCity->mcRoads.NumEdges(); ui++)
	{
		pcCity->mcRoads.GetEdge(ui)->auiTraffic[0] = 0;
		pcCity->mcRoads.GetEdge(ui)->auiTraffic[1] = 0;
	}
	for (ui = 0; ui < pcCity->mcRecords.GetLines()->NumElements(); ui++)
	{
		pcCity->mcRecords.GetLines()->Get(ui)->auiTraffic[0] = 0;
		pcCity->mcRecords.GetLines()->Get(ui)->auiTraffic[1] = 0;
	}
	for (ui = 0; (msParts.pcTraffic != NULL) && (ui < msParts.pcTraffic->NumVehicles()); ui++)
	{
		psVehicle = msParts.pcTraffic->GetVehicle(ui);
		if (psVehicle->uiLane == CITY_NONE)
		{
			continue;
		}
		psLane = msParts.pcTraffic->GetLane(psVehicle->uiLane);
		if (psLane->uiRoad == TR_Motorway)
		{
			CountOnLine(LK_Motorway, psLane->uiSide);
		}
		else if (psLane->uiRoad == TR_Street)
		{
			uiEdge = pcCity->mcRoads.FindEdge(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL, &uiAlong);
			if (uiEdge != CITY_NONE)
			{
				pcCity->mcRoads.GetEdge(uiEdge)->auiTraffic[((psLane->uiSide == CS_East) || (psLane->uiSide == CS_South)) ? 0 : 1]++;
			}
		}
	}
	pcRailway = (msParts.pcRoutes->GetRides() != NULL) ? msParts.pcRoutes->GetRides()->GetRailway() : NULL;
	for (ui = 0; (pcRailway != NULL) && (ui < pcRailway->NumTrains()); ui++)
	{
		if (pcRailway->GetTrain(ui)->bRunning)
		{
			CountOnLine(LK_Railway, pcRailway->GetTrain(ui)->uiSide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One more that goes uiSide on the city's line of that kind.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::CountOnLine(uint8 uiKind, uint8 uiSide)
{
	CArrayTemplate<SCityLine>*	pasLines;
	size						ui;

	pasLines = msParts.pcCity->mcRecords.GetLines();
	for (ui = 0; ui < pasLines->NumElements(); ui++)
	{
		if (pasLines->Get(ui)->uiKind == uiKind)
		{
			pasLines->Get(ui)->auiTraffic[((uiSide == CS_East) || (uiSide == CS_South)) ? 0 : 1]++;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At each stop, and on each platform.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PutWaitingInRecords(void)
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

	for (ui = 0; ui < msParts.pcCity->mcBuses.NumStops(); ui++)
	{
		msParts.pcCity->mcBuses.GetStop(ui)->uiWaiting = 0;
	}
	for (ui = 0; ui < msParts.pcCity->mcRecords.GetStations()->NumElements(); ui++)
	{
		psStation = msParts.pcCity->mcRecords.GetStations()->Get(ui);
		psStation->auiWaiting[0] = 0;
		psStation->auiWaiting[1] = 0;
	}
	pcRides = msParts.pcRoutes->GetRides();
	for (uiWho = 0; (pcRides != NULL) && (uiWho < NumWhos()); uiWho++)
	{
		psWalker = mcWalkers.Get(uiWho);
		if (psWalker->uiLeg != WK_AtStop)
		{
			continue;
		}
		psLeg = psWalker->asRoute.Get(psWalker->uiRoute);
		uiStop = pcRides->FindStop(psLeg->uiLine, psLeg->uiCall);
		psStop = pcRides->GetStop(uiStop);
		if (psStop->uiPlatform == 0)
		{
			msParts.pcCity->mcBuses.GetStop(uiStop)->uiWaiting++;
			continue;
		}
		psStation = msParts.pcCity->mcRecords.GetStations()->Get(psStop->uiStation);
		bAlongX = msParts.pcCity->mcLayout.GetLines()->Get(psStation->uiLine)->bAlongX;
		psStation->auiWaiting[(bAlongX == (psStop->uiPlatform == 1)) ? 0 : 1]++;
	}
}

