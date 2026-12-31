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
#include <string.h>
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_CARS_TOWN		256
#define TEST_CARS_PEOPLE	3000
#define TEST_CARS_VEHICLES	60
#define TEST_CARS_THREADS	4
#define TEST_CARS			24
#define TEST_CARS_LEAST		9			//Of them that they get to go.
#define TEST_CARS_TRIES		300			//Minutes in which somebody's found for one,
#define TEST_CARS_WAIT		420			//and until it's been left.
#define TEST_CARS_FAR		60			//Game cells that it's gone at least.
#define TEST_CARS_BACK		(5 * MINUTES_IN_DAY)	//Until all of them are home, as those nobody fetches are towed.


//What came of them.
struct STestCars
{
	int32	iBegun;
	int32	iTaken;
	int32	iLeft;		//Where they were driven to,
	int32	iFar;		//and as far off as that.
	int32	iChased;	//With the police after them on the road,
	int32	iFled;		//and as fast as they can.
	uint16	auiTaken[TEST_CARS];
	int32	iWrong;		//Whoever oughtn't to do it, or a car that oughtn't to be taken or that its owner drives.
};


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever stole it is still at that.
//
//////////////////////////////////////////////////////////////////////////
static bool IsStealing(CCityBehaviour* pcPeople, uint16 uiWho) { return (pcPeople->GetCrimes()->FindBy(uiWho) != NULL) && (pcPeople->GetCrimes()->FindBy(uiWho)->uiKind == CRM_CarTheft); }


//////////////////////////////////////////////////////////////////////////
//
// One, from when the city finds the car and who until it's left.  False if there's none.  If it's seen an officer's told at once.
//
//////////////////////////////////////////////////////////////////////////
static bool PassCarTheft(Ptr<CCitySimulation> pSimulation, bool bSeen, STestCars* psSeen)
{
	CCityBehaviour*	pcPeople;
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	SCrime			sCrime;
	SInt32Vec2		sFrom;
	uint16			uiTraffic;
	int32			iMinute;
	bool			bTold;
	bool			bChased;
	bool			bFled;

	pcPeople = pSimulation->GetBehaviour();
	pcVehicles = pcPeople->GetVehicles();
	sCrime.Init(CRM_CarTheft);
	for (iMinute = 0; (iMinute < TEST_CARS_TRIES) && !pcPeople->GetCrimes()->Find(&sCrime); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
	}
	if (sCrime.uiWho == BEHAVIOUR_NONE)
	{
		return false;
	}
	psVehicle = pcVehicles->Get(sCrime.uiWhat);
	psSeen->iWrong += ((pcPeople->GetCrimes()->GetProneness(sCrime.uiWho) > 0) && (pcPeople->GetCreature(sCrime.uiWho)->uiAge == CAG_Grown)) ? 0 : 1;
	if (psVehicle->uiOwnerKind == VO_Household)
	{
		psSeen->iWrong += ((psVehicle->uiOwner != pcPeople->GetPerson(sCrime.uiWho)->uiHousehold) && !pcVehicles->IsTaxi(psVehicle)) ? 0 : 1;
	}
	else
	{
		psSeen->iWrong += (pcPeople->IsVanToSteal(sCrime.uiWhat) && (pcPeople->GetFamilies()->FindFamilyOf(sCrime.uiWho) != NULL)) ? 0 : 1;
	}
	sFrom.Init(pcVehicles->GetPlace(psVehicle->uiPlace)->uiX, pcVehicles->GetPlace(psVehicle->uiPlace)->uiY);
	pcPeople->GetCrimes()->Begin(&sCrime);
	psSeen->iBegun++;
	bTold = false;
	bChased = false;
	bFled = false;
	for (iMinute = 0; (iMinute < TEST_CARS_WAIT) && IsStealing(pcPeople, sCrime.uiWho); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		if (pcPeople->GetStolenCars()->FindCar(sCrime.uiWhat) == NULL)
		{
			continue;
		}
		if (bSeen && !bTold)
		{
			pcPeople->GetCases()->AddReport(sCrime.uiWho, sCrime.uiAgainst, CK_CarTheft, sCrime.uiAgainst);
			bTold = true;
		}
		uiTraffic = pcPeople->GetDrives()->GetTraffic(sCrime.uiWhat);
		if (uiTraffic == CITY_NONE)
		{
			continue;
		}
		psSeen->iWrong += (pcPeople->GetDrives()->GetDriver(sCrime.uiWhat) == sCrime.uiWho) ? 0 : 1;
		psSeen->iWrong += (pcPeople->GetCases()->FindOf(sCrime.uiWho, CS_Caught) == NULL) ? 0 : 1;		//Not while it goes.
		bChased = bChased || pcPeople->GetStolenCars()->IsDrivingAway(sCrime.uiWho);
		bFled = bFled || pSimulation->GetTraffic()->GetVehicle(uiTraffic)->bFlees;
	}
	psSeen->iChased += bChased ? 1 : 0;
	psSeen->iFled += bFled ? 1 : 0;
	if (pcPeople->GetStolenCars()->FindCar(sCrime.uiWhat) == NULL)
	{
		return true;
	}
	psSeen->auiTaken[psSeen->iTaken] = sCrime.uiWhat;
	psSeen->iTaken++;
	if (pcPeople->GetDrives()->GetState(sCrime.uiWhat) == DR_None)
	{
		psSeen->iLeft++;
		psSeen->iFar += (GetCellsApart(sFrom, SInt32Vec2(pcVehicles->GetPlace(psVehicle->uiPlace)->uiX, pcVehicles->GetPlace(psVehicle->uiPlace)->uiY)) >= TEST_CARS_FAR) ? 1 : 0;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Most are driven far off and left.  The police go after some, who don't stop for them.  Everybody has theirs back within some days, and the
// household that a car belongs to doesn't change.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarThefts(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	STestCars				sSeen;
	int32					i;
	int32					iCar;
	int32					iAway;
	int32					iFetched;		//Minutes of somebody's fetching one.
	uint16					uiWho;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 19 * 60, (size)TEST_CARS_PEOPLE, (size)TEST_CARS_VEHICLES, TEST_CARS_THREADS);
	pcPeople = pSimulation->GetBehaviour();
	memset(&sSeen, 0, sizeof(STestCars));
	for (i = 0; (i < TEST_CARS) && PassCarTheft(pSimulation, (i & 1) != 0, &sSeen); i++)
	{
	}
	iFetched = 0;
	iAway = sSeen.iTaken;
	for (i = 0; (i < TEST_CARS_BACK) && (iAway > 0); i++)
	{
		TickMinutes(&pSimulation, 1);
		for (iCar = 0; iCar < sSeen.iTaken; iCar++)
		{
			if ((sSeen.auiTaken[iCar] != BEHAVIOUR_NONE) && (pcPeople->GetStolenCars()->FindCar(sSeen.auiTaken[iCar]) == NULL))
			{
				sSeen.auiTaken[iCar] = BEHAVIOUR_NONE;
				iAway--;
			}
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			iFetched += (pcPeople->GetTaskOf(uiWho) == PTA_FetchCar) ? 1 : 0;
		}
	}
	gcLogger.Info2("Of ", IntToString(sSeen.iBegun), " cars ", IntToString(sSeen.iTaken), " were taken, ", IntToString(sSeen.iLeft), " were left somewhere, ", IntToString(sSeen.iFar), " of them far off, ", IntToString(sSeen.iChased), " were chased, ", IntToString(iAway), " weren't back after ", IntToString(i), " minutes, and fetching them took ", IntToString(iFetched), NULL);
	AssertInt(TEST_CARS, sSeen.iBegun);
	AssertInt(0, sSeen.iWrong);
	AssertTrue(sSeen.iTaken >= TEST_CARS_LEAST);
	AssertTrue(sSeen.iLeft * 4 >= sSeen.iTaken * 3);
	AssertTrue(sSeen.iFar * 4 >= sSeen.iLeft * 3);
	AssertInt(sSeen.iChased, sSeen.iFled);
	AssertTrue(sSeen.iChased > 0);
	AssertInt(0, iAway);
	AssertTrue(iFetched > 0);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityCarThefts(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 3, TEST_CARS_TOWN, TEST_CARS_TOWN);		//One where the police go after 11.  In eight towns it's from none to that.
	TestCarThefts(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
