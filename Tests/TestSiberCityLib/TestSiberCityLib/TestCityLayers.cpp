//////////////////////////////////////////////////////////////////////////
//
// ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **
// 
// Copyright (c) 2026 Andrew Paterson
// 
// This file is part of The Codaphela Project: Codaphela SiberCity
// 
// Codaphela SiberCity is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// Codaphela SiberCity is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.
// 
// ** ------------------------------------------------------------------------
//
//////////////////////////////////////////////////////////////////////////
#include <string.h>
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CityTally.h"
#include "SiberCityLib/HomeTables.h"
#include "SiberCityLib/Props.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 FindSquare(CCityLayers* pcLayers, CCityLayout* pcLayout, uint8 uiLayer, bool bMost)
{
	SInt32Vec2	sBest;
	SInt32Vec2	sCell;
	int32		iBest;
	int32		iValue;

	sBest.Init(0, 0);
	iBest = -1;
	for (sCell.y = 0; sCell.y < pcLayout->GetDepth(); sCell.y += LAYER_CELLS)
	{
		for (sCell.x = 0; sCell.x < pcLayout->GetWidth(); sCell.x += LAYER_CELLS)
		{
			iValue = pcLayers->Get(uiLayer, sCell);
			iValue = bMost ? iValue : 255 - iValue;
			if (iValue > iBest)
			{
				iBest = iValue;
				sBest = sCell;
			}
		}
	}
	return sBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsNearUse(CCityLayout* pcLayout, SInt32Vec2 sSquare, ELotUse eUse)
{
	SLayoutCell*	psCell;
	int32			x;
	int32			y;

	for (y = -LAYER_CELLS; y < 2 * LAYER_CELLS; y++)
	{
		for (x = -LAYER_CELLS; x < 2 * LAYER_CELLS; x++)
		{
			psCell = pcLayout->GetCell(sSquare.x + x, sSquare.y + y);
			if ((psCell != NULL) && (psCell->uiLot != CITY_NONE) && (pcLayout->GetLots()->Get(psCell->uiLot)->eUse == eUse))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The air's worst by the works or the motorway, and land's worth more by a station than where that is.
//
//////////////////////////////////////////////////////////////////////////
static void TestAirAndLand(CCity* pcCity)
{
	CCityLayers		cLayers;
	SLayoutStation*	psStation;
	SInt32Vec2		sFoul;
	SInt32Vec2		sStation;

	cLayers.Init();
	cLayers.Make(pcCity);
	sFoul = FindSquare(&cLayers, pcCity->GetLayout(), CITY_LAYER_POLLUTION, true);
	AssertTrue(cLayers.Get(CITY_LAYER_POLLUTION, sFoul) > 150);
	AssertTrue(IsNearUse(pcCity->GetLayout(), sFoul, LU_PowerStation) || IsNearUse(pcCity->GetLayout(), sFoul, LU_Factory) || IsNearUse(pcCity->GetLayout(), sFoul, LU_Undercroft));
	AssertTrue(cLayers.Get(CITY_LAYER_POLLUTION, FindSquare(&cLayers, pcCity->GetLayout(), CITY_LAYER_POLLUTION, false)) < 40);
	AssertTrue(cLayers.GetRentPart(sFoul) < RENT_AS_LISTED);

	AssertTrue(pcCity->GetLayout()->GetStations()->NumElements() > 0);
	psStation = pcCity->GetLayout()->GetStations()->Get(0);
	sStation.Init((psStation->cRect.GetLeft() + psStation->cRect.GetRight()) / 2, (psStation->cRect.GetTop() + psStation->cRect.GetBottom()) / 2);
	AssertTrue(cLayers.Get(CITY_LAYER_LAND_VALUE, sStation) > cLayers.Get(CITY_LAYER_LAND_VALUE, sFoul));
	AssertInt(0, cLayers.Get(CITY_LAYER_CRIME, sStation));

	//Outside the city it's as at its edge.
	AssertInt(cLayers.Get(CITY_LAYER_POLLUTION, SInt32Vec2(0, 0)), cLayers.Get(CITY_LAYER_POLLUTION, SInt32Vec2(-20, -1)));
	cLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's counted moves a square's traffic towards it, and the air follows.
//
//////////////////////////////////////////////////////////////////////////
static void TestCounting(CCity* pcCity)
{
	CCityLayers	cLayers;
	SInt32Vec2	sQuiet;
	int32		iHour;
	int32		iMinute;
	int32		iFoul;

	cLayers.Init();
	cLayers.Make(pcCity);
	sQuiet = FindSquare(&cLayers, pcCity->GetLayout(), CITY_LAYER_TRAFFIC, false);
	iFoul = cLayers.Get(CITY_LAYER_POLLUTION, sQuiet);
	AssertInt(0, cLayers.Get(CITY_LAYER_TRAFFIC, sQuiet));
	for (iHour = 0; iHour < 20; iHour++)
	{
		for (iMinute = 0; iMinute < 60; iMinute++)
		{
			cLayers.StartMinute();
			cLayers.AddVehicle(sQuiet);
			cLayers.AddPerson(sQuiet, false);
		}
		cLayers.PassHour();
	}
	AssertTrue(cLayers.Get(CITY_LAYER_TRAFFIC, sQuiet) > 230);
	AssertTrue(cLayers.Get(CITY_LAYER_POLLUTION, sQuiet) > iFoul);
	for (iHour = 0; iHour < 30; iHour++)
	{
		cLayers.PassHour();
	}
	AssertTrue(cLayers.Get(CITY_LAYER_TRAFFIC, sQuiet) < 4);
	cLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Trouble's known of where it was and beside it, brings what the land's worth down, and is forgotten.
//
//////////////////////////////////////////////////////////////////////////
static void TestCrime(CCity* pcCity)
{
	CCityLayers	cLayers;
	SInt32Vec2	sPlace;
	SInt32Vec2	sBeside;
	SInt32Vec2	sFar;
	uint32		uiCrime;
	uint32		uiTraffic;
	int32		iWorth;
	int32		i;

	cLayers.Init();
	cLayers.Make(pcCity);
	sPlace.Init(100, 100);
	sBeside.Init(100 + LAYER_CELLS, 100);
	sFar.Init(100 + 2 * LAYER_CELLS, 100);
	iWorth = cLayers.Get(CITY_LAYER_LAND_VALUE, sPlace);

	//The map of it is another one at once, and the others only when the hour passes.
	uiCrime = GetCityMapChanges(CMC_Crime, &cLayers);
	uiTraffic = GetCityMapChanges(CMC_Traffic, &cLayers);
	cLayers.AddCrime(sPlace, 90);
	AssertTrue(GetCityMapChanges(CMC_Crime, &cLayers) != uiCrime);
	AssertTrue(GetCityMapChanges(CMC_Traffic, &cLayers) == uiTraffic);
	AssertInt(0, GetCityMapChanges(CMC_District, &cLayers));
	AssertInt(90, cLayers.Get(CITY_LAYER_CRIME, sPlace));
	AssertInt(30, cLayers.Get(CITY_LAYER_CRIME, sBeside));
	AssertInt(0, cLayers.Get(CITY_LAYER_CRIME, sFar));
	for (i = 0; i < 5; i++)
	{
		cLayers.AddCrime(sPlace, 90);
	}
	AssertInt(255, cLayers.Get(CITY_LAYER_CRIME, sPlace));
	uiCrime = GetCityMapChanges(CMC_Crime, &cLayers);
	cLayers.PassHour();
	AssertTrue(GetCityMapChanges(CMC_Crime, &cLayers) != uiCrime);
	AssertTrue(GetCityMapChanges(CMC_LandValue, &cLayers) != uiTraffic);
	AssertInt(0, GetCityMapChanges(CMC_Use, &cLayers));
	AssertTrue(cLayers.Get(CITY_LAYER_LAND_VALUE, sPlace) < iWorth);
	for (i = 0; i < 48; i++)
	{
		cLayers.PassHour();
	}
	AssertTrue((cLayers.Get(CITY_LAYER_CRIME, sPlace) > 90) && (cLayers.Get(CITY_LAYER_CRIME, sPlace) < 140));
	for (i = 0; i < 24 * 30; i++)
	{
		cLayers.PassHour();
	}
	AssertInt(0, cLayers.Get(CITY_LAYER_CRIME, sPlace));

	//At a corner of the city it's the same square on three sides, and is only counted once.
	cLayers.AddCrime(SInt32Vec2(0, 0), 90);
	AssertInt(90, cLayers.Get(CITY_LAYER_CRIME, SInt32Vec2(0, 0)));
	AssertInt(30, cLayers.Get(CITY_LAYER_CRIME, SInt32Vec2(LAYER_CELLS, LAYER_CELLS)));
	cLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestSafety(CCity* pcCity)
{
	CCityLayers	cLayers;
	SCityProp*	psProp;
	SInt32Vec2	sCell;
	SInt32Vec2	sLamp;
	int32		iUnlit;
	int32		i;

	cLayers.Init();
	cLayers.Make(pcCity);
	sLamp.Init(-1, -1);
	for (sCell.y = 0; (sLamp.x < 0) && (sCell.y < pcCity->GetLayout()->GetDepth()); sCell.y++)
	{
		for (sCell.x = 0; (sLamp.x < 0) && (sCell.x < pcCity->GetLayout()->GetWidth()); sCell.x++)
		{
			for (i = (int32)pcCity->GetGrid()->GetProps(sCell.x, sCell.y, &psProp); i > 0; i--, psProp++)
			{
				sLamp = (psProp->uiProp == PR_LampPost) ? sCell : sLamp;
			}
		}
	}
	AssertTrue(sLamp.x >= 0);
	AssertInt(255, cLayers.GetSafety(sLamp, false));
	iUnlit = 255;
	for (sCell.y = 0; sCell.y < pcCity->GetLayout()->GetDepth(); sCell.y += LAYER_CELLS)
	{
		for (sCell.x = 0; sCell.x < pcCity->GetLayout()->GetWidth(); sCell.x += LAYER_CELLS)
		{
			iUnlit = Lesser(iUnlit, (int32)cLayers.GetSafety(sCell, true));
		}
	}
	AssertTrue(iUnlit < cLayers.GetSafety(sLamp, true));

	//Others about make it safer, trouble doesn't, and police more than either.
	i = cLayers.GetSafety(sLamp, true);
	cLayers.StartMinute();
	for (iUnlit = 0; iUnlit < 6; iUnlit++)
	{
		cLayers.AddPerson(sLamp, false);
	}
	AssertTrue(cLayers.GetSafety(sLamp, true) > i);
	cLayers.StartMinute();
	AssertInt(i, cLayers.GetSafety(sLamp, true));
	cLayers.AddCrime(sLamp, 200);
	AssertTrue(cLayers.GetSafety(sLamp, true) < i - 80);
	i = cLayers.GetSafety(sLamp, true);
	cLayers.AddPerson(SInt32Vec2(sLamp.x + ((sLamp.x > 100) ? -LAYER_CELLS : LAYER_CELLS), sLamp.y), true);
	AssertTrue(cLayers.GetSafety(sLamp, true) > i + 50);
	cLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With people in it: rents follow the land, and what goes in the city's file is what's there.
//
//////////////////////////////////////////////////////////////////////////
static void TestLivedIn(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityRecords*			pcRecords;
	SHomeArea*				psArea;
	Ptr<CImage>				pMap;
	SInt32Vec2				sCell;
	uint32					uiPeople;
	uint32					uiJobs;
	uint32					uiVehicles;
	uint16					uiLane;
	uint32					uiOnRoads;
	uint16					ui;
	uint16					uiWho;
	int32					iLeast;
	int32					iMost;
	int32					iPart;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60 + 30, 3000);
	pcPeople = pSimulation->GetBehaviour();
	iLeast = 1000;
	iMost = 0;
	for (ui = 0; ui < pSimulation->GetHomes()->NumDwellings(); ui++)
	{
		psArea = pSimulation->GetHomes()->GetArea(ui);
		if (gasHomeTerms[psArea->uiKind].uiRent == 0)
		{
			AssertInt(0, pcPeople->GetHouseholds()->GetDwelling(ui)->uiRent);
			continue;
		}
		iPart = (IsOwnedHome(psArea->uiKind) ? pcPeople->GetHouseholds()->GetDwelling(ui)->iPrice / HOME_PRICE : pcPeople->GetHouseholds()->GetDwelling(ui)->uiRent) * 100 / (gasHomeTerms[psArea->uiKind].uiRent * (gasHomeTerms[psArea->uiKind].bEachBed ? psArea->uiBeds : 1));
		iLeast = Lesser(iLeast, iPart);
		iMost = Greater(iMost, iPart);
	}
	AssertTrue((iLeast >= 68) && (iLeast < 98));
	AssertTrue((iMost <= 131) && (iMost > 102));

	TickMinutes(&pSimulation, 40);
	TallyCity(pcCity, pcPeople);
	pcRecords = pcCity->GetRecords();
	uiPeople = 0;
	uiJobs = 0;
	for (sCell.y = 0; sCell.y < pcCity->GetLayout()->GetDepth(); sCell.y += LAYER_CELLS)
	{
		for (sCell.x = 0; sCell.x < pcCity->GetLayout()->GetWidth(); sCell.x += LAYER_CELLS)
		{
			uiPeople += pcRecords->GetLayer(CITY_LAYER_POPULATION, sCell.x, sCell.y);
			uiJobs += pcRecords->GetLayer(CITY_LAYER_JOBS, sCell.x, sCell.y);
			AssertInt(pcPeople->GetLayers()->Get(CITY_LAYER_POLLUTION, sCell), pcRecords->GetLayer(CITY_LAYER_POLLUTION, sCell.x, sCell.y));
		}
	}
	AssertTrue((uiPeople > pcPeople->NumWhos() / 2u) && (uiPeople <= pcPeople->NumWhos()));
	AssertTrue((uiJobs > 100) && (uiJobs < uiPeople));

	uiVehicles = 0;
	for (i = 0; i < (int32)pSimulation->GetTraffic()->NumVehicles(); i++)
	{
		uiLane = pSimulation->GetTraffic()->GetVehicle(i)->uiLane;
		uiVehicles += ((uiLane != CITY_NONE) && (pSimulation->GetTraffic()->GetNetwork()->GetLane(uiLane)->uiRoad == TR_Street)) ? 1 : 0;
	}
	uiOnRoads = 0;
	for (i = 0; i < (int32)pcCity->GetRoads()->NumEdges(); i++)
	{
		uiOnRoads += pcCity->GetRoads()->GetEdge(i)->auiTraffic[0] + pcCity->GetRoads()->GetEdge(i)->auiTraffic[1];
	}
	AssertTrue((uiOnRoads > uiVehicles / 2) && (uiOnRoads <= uiVehicles));

	uiPeople = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiPeople += ((pcPeople->GetWalkers()->Get(uiWho)->uiLeg == WK_AtStop) && !pcPeople->GetWalkers()->GetRiding()->IsOnDuty(uiWho)) ? 1 : 0;
	}
	for (i = 0; i < (int32)pcCity->GetBuses()->NumStops(); i++)
	{
		uiPeople -= pcCity->GetBuses()->GetStop(i)->uiWaiting;
	}
	for (i = 0; i < (int32)pcRecords->GetStations()->NumElements(); i++)
	{
		uiPeople -= pcRecords->GetStations()->Get(i)->auiWaiting[0] + pcRecords->GetStations()->Get(i)->auiWaiting[1];
	}
	AssertInt(0, uiPeople);

	//Every building's served.
	for (i = 0; i < (int32)pcRecords->NumLots(); i++)
	{
		AssertTrue((pcRecords->GetLot(i)->uiServices != 0) == (pcRecords->GetLot(i)->uiStoreys != 0));
	}

	//Each of the map's colourings is another picture.
	for (i = CMC_Traffic; i < CMC_Max; i++)
	{
		pMap = DrawCityMap(pcCity->GetLayout(), (ECityMapColours)i, 1, LT_Transient, pcPeople->GetLayers());
		AssertTrue(memcmp(pMap->GetData(), DrawCityMap(pcCity->GetLayout(), CMC_Use, 1, LT_Transient)->GetData(), (size)pMap->GetWidth() * pMap->GetHeight() * sizeof(ARGB32)) != 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many homes' rooms with windows are lit.
//
//////////////////////////////////////////////////////////////////////////
static uint32 CountLitRooms(CCity* pcCity, int32 iMinute)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SRoomCell*				psCell;
	SInt32Vec2				sCell;
	uint32					uiLit;
	uint16					uiWho;
	size					ui;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, iMinute, 3000);
	pcPeople = pSimulation->GetBehaviour();
	iWrong = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if ((pcPeople->GetWalkers()->Get(uiWho)->uiLeg == WK_None) && !pcPeople->IsAsleep(uiWho))
		{
			sCell = GetPlaceCell(pcPeople->GetPlace(uiWho));
			psCell = pcCity->GetRooms()->GetCell(sCell.x, sCell.y, GetPlaceStorey(pcPeople->GetPlace(uiWho)));
			iWrong += ((psCell != NULL) && (psCell->uiRoom != CITY_NONE) && !pcPeople->GetRoomsNow()->IsLit(psCell->uiRoom)) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	uiLit = 0;
	for (ui = 0; ui < pcCity->GetRooms()->NumRooms(); ui++)
	{
		uiLit += ((pcCity->GetRooms()->GetRoom(ui)->uiKind >= RK_Hall) && (pcCity->GetRooms()->GetRoom(ui)->uiKind <= RK_SharedKitchen) && pcPeople->GetRoomsNow()->IsLit((uint16)ui)) ? 1 : 0;
	}
	return uiLit;
}


//////////////////////////////////////////////////////////////////////////
//
// Few are up in the small hours, and most of the windows are dark.
//
//////////////////////////////////////////////////////////////////////////
static void TestWindows(CCity* pcCity)
{
	uint32	uiNight;
	uint32	uiEvening;

	uiNight = CountLitRooms(pcCity, 3 * 60);
	uiEvening = CountLitRooms(pcCity, 21 * 60);
	AssertTrue(uiEvening > 100);
	AssertTrue(uiNight * 5 < uiEvening * 3);	//Some homes are empty, and whoever lives alone is often out in the evening: from a quarter to a half, by the city.
}


//////////////////////////////////////////////////////////////////////////
//
// How far a gang's streets are is as far as the nearest of all of its squares.
//
//////////////////////////////////////////////////////////////////////////
static void TestFarFromGang(CCity* pcCity)
{
	CCityLayers					cLayers;
	CArrayTemplate<SInt32Vec2>	asSquares;
	SInt32Vec2					sCell;
	int32						iNearest;
	int32						iWrong;
	size						ui;

	cLayers.Init();
	cLayers.Make(pcCity);
	AssertInt(INT32_MAX, cLayers.GetFarFrom(3, SInt32Vec2(10, 10)));
	cLayers.SetGang(SInt32Vec2(16, 40), 3);
	cLayers.SetGang(SInt32Vec2(200, 160), 3);
	cLayers.SetGang(SInt32Vec2(200, 168), 3);
	cLayers.SetGang(SInt32Vec2(64, 64), 4);
	AssertInt(0, cLayers.GetFarFrom(3, SInt32Vec2(16, 40)));
	AssertInt(3 + 5, cLayers.GetFarFrom(3, SInt32Vec2(13, 45)));
	asSquares.Init();
	cLayers.FindSquaresOf(3, &asSquares);
	AssertInt(3, (int32)asSquares.NumElements());
	iWrong = 0;
	for (sCell.y = 0; sCell.y < 320; sCell.y += 7)
	{
		for (sCell.x = 0; sCell.x < 320; sCell.x += 7)
		{
			iNearest = INT32_MAX;
			for (ui = 0; ui < asSquares.NumElements(); ui++)
			{
				iNearest = Lesser(iNearest, GetCellsApart(sCell, *asSquares.Get(ui)));
			}
			iWrong += (iNearest == cLayers.GetFarFrom(3, sCell)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	asSquares.Kill();
	cLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLayers(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 4, 320, 320);
	TestAirAndLand(&cCity);
	TestCounting(&cCity);
	TestCrime(&cCity);
	TestSafety(&cCity);
	TestFarFromGang(&cCity);
	TestLivedIn(&cCity);
	TestWindows(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

