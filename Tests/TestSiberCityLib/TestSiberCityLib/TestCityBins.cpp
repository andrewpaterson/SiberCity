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
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityBins.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/Props.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define BINS_SEED		3
#define BINS_PEOPLE		4000
#define BINS_FROM		(4 * 60)	//The minute of the day at which bins start to be watched,
#define BINS_MINUTES	(16 * 60)	//for so long.


//////////////////////////////////////////////////////////////////////////
//
// Those in the streets and in the buildings are where whoever's at one stands, and none has more in it than it holds.
//
//////////////////////////////////////////////////////////////////////////
static void TestAllBins(CCityBehaviour* pcPeople)
{
	CCityBins*	pcBins;
	SCityBin*	psBin;
	size		ui;
	int32		iOutside;
	int32		iFull;

	pcBins = pcPeople->GetBins();
	iOutside = 0;
	iFull = 0;
	for (ui = 0; ui < pcBins->NumBins(); ui++)
	{
		psBin = pcBins->Get(ui);
		AssertTrue(psBin->psProp != NULL);
		AssertTrue(GetFullProp(psBin->psProp->uiProp) != psBin->psProp->uiProp);
		AssertTrue(pcBins->CountIn(ui) <= pcBins->GetRoom(ui));
		AssertBool(pcBins->GetPercent(ui) >= 75, (psBin->psProp->uiState & PROP_BROKEN) != 0);
		AssertInt((int)ui, (int)pcBins->FindAt(pcPeople->GetSpot(psBin->uiSpot)->sPlace));
		iOutside += psBin->bOutside ? 1 : 0;
		iFull += (pcBins->GetPercent(ui) >= 75) ? 1 : 0;
	}
	AssertTrue(iOutside > 50);
	AssertTrue((int32)pcBins->NumBins() - iOutside > 20);
	AssertTrue(iFull > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody at a bin throws away what they ate out of and a sack, and it's full in the end and looks it.  Whoever empties it takes it all in a
// few goes, and it looks as it did.  Away from a bin it's only gone.
//
//////////////////////////////////////////////////////////////////////////
static void TestThrowAndEmpty(CCityBehaviour* pcPeople)
{
	CCityBins*	pcBins;
	SCityBin*	psBin;
	SPlace		sWas;
	size		ui;
	uint16		uiWho;
	int32		iBefore;
	int32		iSacks;
	int32		i;

	pcBins = pcPeople->GetBins();
	for (ui = 0; (ui < pcBins->NumBins()) && (pcBins->GetRoom(ui) == pcBins->GetRoom(0)) && (pcBins->GetPercent(ui) > 40); ui++)
	{
	}
	psBin = pcBins->Get(ui);
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (pcPeople->IsGoing(uiWho) || (pcPeople->GetItems()->GetFirstCarried(uiWho) != ITEM_NONE)); uiWho++)
	{
	}
	sWas = pcPeople->GetPlace(uiWho);
	pcPeople->SetPlace(uiWho, pcPeople->GetSpot(psBin->uiSpot)->sPlace);

	iBefore = pcBins->CountIn(ui);
	pcPeople->GetItems()->AddCarried(PIT_Rubbish, 0, uiWho);
	pcPeople->Throw(uiWho);
	AssertInt(iBefore + 1, pcBins->CountIn(ui));
	AssertInt((int)ITEM_NONE, (int)pcPeople->GetItems()->GetFirstCarried(uiWho));

	for (i = 0; i < pcBins->GetRoom(ui) / BIN_SACK + 2; i++)
	{
		pcPeople->GetItems()->AddCarried(PIT_Sack, 1, uiWho);
		pcPeople->Throw(uiWho);
		AssertInt((int)ITEM_NONE, (int)pcPeople->GetItems()->GetFirstCarried(uiWho));
	}
	AssertTrue(pcBins->CountIn(ui) <= pcBins->GetRoom(ui));
	AssertTrue(pcBins->CountIn(ui) > pcBins->GetRoom(ui) - BIN_SACK);
	AssertTrue((psBin->psProp->uiState & PROP_BROKEN) != 0);

	iBefore = pcBins->CountIn(ui);
	iSacks = 0;
	for (i = 0; (i < 10) && (pcBins->CountIn(ui) > 0); i++)
	{
		iSacks += pcBins->Empty(uiWho);
	}
	AssertTrue(i > 1);
	AssertTrue(iSacks >= iBefore / BIN_SACK);
	AssertInt(0, pcBins->CountIn(ui));
	AssertInt(0, pcBins->Empty(uiWho));
	AssertTrue((psBin->psProp->uiState & PROP_BROKEN) == 0);
	pcPeople->SetPlace(uiWho, sWas);
}


//////////////////////////////////////////////////////////////////////////
//
// Two who look for one to empty aren't sent to the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestAskedOnce(CCityBehaviour* pcPeople)
{
	size	uiFirst;
	size	uiSecond;

	uiFirst = pcPeople->GetBins()->FindToEmpty(0, 1000);
	uiSecond = pcPeople->GetBins()->FindToEmpty(0, 1000);
	AssertTrue(uiFirst != BIN_NONE);
	AssertTrue(uiSecond != BIN_NONE);
	AssertTrue(uiFirst != uiSecond);
	AssertInt((int)BIN_NONE, (int)pcPeople->GetBins()->FindToEmpty(0, -1));
	pcPeople->GetBins()->Get(uiFirst)->uiAsked = 0;
	pcPeople->GetBins()->Get(uiSecond)->uiAsked = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Through a day people put things in them, trucks stand in the road by them, and collectors empty them, several on one round.  Most of the time there are two
// on a truck, and the second one never drives it.
//
//////////////////////////////////////////////////////////////////////////
static void TestDayOfBins(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CCityBins*				pcBins;
	COwnedVehicles*			pcVehicles;
	CArrayTemplate<int32>	aiWas;
	CArrayTemplate<int32>	aiStops;
	size					ui;
	int32					iIn;
	int32					iThrown;
	int32					iEmptied;
	int32					iMost;
	int32					iInRoad;
	int32					iDriven;
	int32					iWith;
	int32					iMinute;
	uint16					uiVehicle;
	uint16					uiSecond;
	uint8					uiCargo;

	pcPeople = pcSimulation->GetBehaviour();
	pcBins = pcPeople->GetBins();
	pcVehicles = pcPeople->GetVehicles();
	aiWas.Init();
	aiStops.Init();
	for (ui = 0; ui < pcBins->NumBins(); ui++)
	{
		*aiWas.Add() = pcBins->CountIn(ui);
	}
	for (ui = 0; ui < pcVehicles->NumVehicles() * 2; ui++)
	{
		*aiStops.Add() = 0;		//What each has in it, and then how many times it was more.
	}
	iThrown = 0;
	iEmptied = 0;
	iInRoad = 0;
	iDriven = 0;
	iWith = 0;
	iMost = 0;
	for (iMinute = 0; iMinute < BINS_MINUTES; iMinute++)
	{
		TickMinutes(pcSimulation, 1);
		for (ui = 0; ui < pcBins->NumBins(); ui++)
		{
			iIn = pcBins->CountIn(ui);
			iThrown += (iIn > *aiWas.Get(ui)) ? 1 : 0;
			iEmptied += (iIn < *aiWas.Get(ui)) ? 1 : 0;
			*aiWas.Get(ui) = iIn;
		}
		for (uiVehicle = 0; uiVehicle < pcVehicles->NumVehicles(); uiVehicle++)
		{
			if (pcVehicles->Get(uiVehicle)->uiKind != VK_RubbishTruck)
			{
				continue;
			}
			uiCargo = pcVehicles->Get(uiVehicle)->uiCargo;
			*aiStops.Get((size)uiVehicle * 2 + 1) += (uiCargo > *aiStops.Get((size)uiVehicle * 2)) ? 1 : 0;
			*aiStops.Get((size)uiVehicle * 2) = uiCargo;
			iMost = Greater(iMost, *aiStops.Get((size)uiVehicle * 2 + 1));
			iInRoad += (pcVehicles->GetPlace(pcVehicles->Get(uiVehicle)->uiPlace)->uiKeptFor == PARKING_IN_ROAD) ? 1 : 0;
			uiSecond = pcPeople->GetCrewOf(uiVehicle, 1);
			if (pcPeople->GetDrives()->HasRiders(uiVehicle) && (uiSecond != BEHAVIOUR_NONE))
			{
				AssertTrue(pcPeople->GetDrives()->GetDriver(uiVehicle) != uiSecond);
				iDriven += pcPeople->GetDrives()->IsUnderWay(uiVehicle) ? 1 : 0;
				iWith += (pcPeople->GetDrives()->IsUnderWay(uiVehicle) && pcPeople->GetDrives()->IsRider(uiVehicle, uiSecond)) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2("Something was put in a bin ", IntToString(iThrown), " times and one emptied ", IntToString(iEmptied), " times, as many as ", IntToString(iMost), " by one truck, and trucks stood in the road for ", IntToString(iInRoad), " minutes", NULL);
	AssertTrue(iThrown > 40);
	AssertTrue(iEmptied > 40);
	AssertTrue(iMost >= 4);
	AssertTrue(iInRoad > 200);
	AssertTrue(iDriven > 100);
	AssertTrue(iWith * 2 > iDriven);
	aiStops.Kill();
	aiWas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityBins(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, BINS_SEED, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, BINS_FROM, BINS_PEOPLE);

	TestAllBins(pSimulation->GetBehaviour());
	TestAskedOnce(pSimulation->GetBehaviour());
	TestDayOfBins(&pSimulation);
	TestAllBins(pSimulation->GetBehaviour());
	TestThrowAndEmpty(pSimulation->GetBehaviour());

	pSimulation = NULL;
	cCity.Kill();
	ObjectsKill(false);
	TestStatistics();
}

