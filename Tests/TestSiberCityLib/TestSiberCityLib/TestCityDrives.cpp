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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CitySides.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "SiberCityLib/PersonReport.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_DRIVES_PEOPLE	4000
#define TEST_DRIVES_OTHERS	20			//Vehicles that just drive about.
#define TEST_DRIVES_TICKS	(24 * 60 * TICKS_IN_MINUTE)
#define TEST_DRIVES_LOOKS	10			//Ticks between them.
#define TEST_DRIVES_FAR		1000000		//Ticks: whatever they'd drive, it's sooner than that.


//What was seen of a day of people's driving.
struct STestDrives
{
	int32	iTrips;
	int32	iThere;
	int32	iRiders;
	int32	iMost;			//At once.
	int32	iMayNot;		//Drivers who oughtn't to.
	int32	iPlacesWrong;	//Two on their way to one place, or one to where another stands.
	int32	iPeopleWrong;	//Whoever's in one is seen, or isn't one of those it has.
	int32	iSavedWrong;	//A city that was saved now would have something where it couldn't be.
	int32	iReported;
};


//////////////////////////////////////////////////////////////////////////
//
// Where in the streets somebody is, or comes out to.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetTestStreet(CCityBehaviour* pcPeople, uint16 uiWho) { return pcPeople->GetParts()->pcWays->GetStreetCell(pcPeople->GetPlace(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// Somebody of an age whose household has a vehicle that nobody has taken, and whose work has none for them, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindTestDriver(CCityBehaviour* pcPeople, bool bGrown)
{
	uint16	uiWho;
	uint16	uiVehicle;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiVehicle = pcPeople->GetVehicles()->GetOf(pcPeople->GetPerson(uiWho)->uiHousehold);
		if ((uiVehicle != BEHAVIOUR_NONE) && (pcPeople->GetWorkVehicle(uiWho) == BEHAVIOUR_NONE) && ((pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown) == bGrown) && (pcPeople->GetCreature(uiWho)->uiUnwell == 0) &&
			pcPeople->GetDrives()->GetWays()->IsReached(pcPeople->GetVehicles()->Get(uiVehicle)->uiPlace))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody grown can take their household's, and a place is kept for it where they're going until they think better of it.  Nobody else can
// take it meanwhile, a child never can and nor can whoever has none.
//
//////////////////////////////////////////////////////////////////////////
static void TestTaken(CCityMaker* pcMaker, CCityBehaviour* pcPeople)
{
	CCityDrives*	pcDrives;
	COwnedVehicles*	pcVehicles;
	SDriveChosen	sChosen;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;
	uint16			uiWho;
	uint16			uiChild;
	uint16			uiWithout;

	pcDrives = pcPeople->GetDrives();
	pcVehicles = pcPeople->GetVehicles();
	uiWho = FindTestDriver(pcPeople, true);
	AssertTrue(uiWho != BEHAVIOUR_NONE);
	sFrom = GetTestStreet(pcPeople, uiWho);
	sTo.x = pcMaker->mcLayout.GetWidth() / 8 * ((sFrom.x < pcMaker->mcLayout.GetWidth() / 2) ? 7 : 1);
	sTo.y = pcMaker->mcLayout.GetDepth() / 8 * ((sFrom.y < pcMaker->mcLayout.GetDepth() / 2) ? 7 : 1);
	AssertFalse(pcDrives->Choose(uiWho, sFrom, sTo, 100, &sChosen));		//They'd sooner walk.
	AssertInt(100, pcDrives->Reckon(uiWho, sFrom, sTo, 100));
	AssertTrue(pcDrives->Reckon(uiWho, sFrom, sTo, TEST_DRIVES_FAR) < TEST_DRIVES_FAR);
	AssertTrue(pcDrives->Choose(uiWho, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));
	AssertInt(pcVehicles->GetOf(pcPeople->GetPerson(uiWho)->uiHousehold), sChosen.uiVehicle);
	AssertInt(pcVehicles->Get(sChosen.uiVehicle)->uiPlace, sChosen.uiFrom);
	AssertTrue(sChosen.uiTo != sChosen.uiFrom);
	AssertTrue(pcDrives->IsRider(sChosen.uiVehicle, uiWho));
	AssertInt(uiWho, pcDrives->GetDriver(sChosen.uiVehicle));
	AssertFalse(pcDrives->IsUnderWay(sChosen.uiVehicle));
	AssertSize(1, pcDrives->NumTaken());
	AssertTrue(pcVehicles->FindPlace(sTo, 1000) != sChosen.uiTo);
	AssertInt(TEST_DRIVES_FAR, pcDrives->Reckon(uiWho, sFrom, sTo, TEST_DRIVES_FAR));

	pcDrives->Leave(sChosen.uiVehicle, uiWho);
	AssertFalse(pcDrives->IsRider(sChosen.uiVehicle, uiWho));
	AssertSize(0, pcDrives->NumTaken());
	AssertInt(sChosen.uiTo, pcVehicles->FindPlace(sTo, 1000));
	AssertInt(sChosen.uiFrom, pcVehicles->Get(sChosen.uiVehicle)->uiPlace);

	uiChild = FindTestDriver(pcPeople, false);
	AssertTrue(uiChild != BEHAVIOUR_NONE);
	AssertFalse(pcDrives->Choose(uiChild, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));
	uiWithout = 0;
	while (pcVehicles->GetOf(pcPeople->GetPerson(uiWithout)->uiHousehold) != BEHAVIOUR_NONE)
	{
		uiWithout++;
	}
	AssertFalse(pcDrives->Choose(uiWithout, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));
	AssertSize(0, pcDrives->NumTaken());

	//Whoever has been on their way for some time already has parked it there.
	AssertTrue(pcDrives->Choose(uiWho, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));
	AssertTrue(pcDrives->Skip(sChosen.uiVehicle) > 0);
	AssertInt(sChosen.uiTo, pcVehicles->Get(sChosen.uiVehicle)->uiPlace);
	AssertSize(0, pcDrives->NumTaken());
}


//////////////////////////////////////////////////////////////////////////
//
// A look at everything that's taken.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtDrives(CCityBehaviour* pcPeople, CArrayTemplate<uint8>* pauiStates, STestDrives* psSeen)
{
	CArrayTemplate<uint16>	auiHeld;
	COwnedVehicles*			pcVehicles;
	SCityDrive*				psDrive;
	CChars					szText;
	SInt32Vec2				sFoot;
	uint16					uiVehicle;
	uint16					uiWho;
	int32					iDriven;
	size					ui;

	pcVehicles = pcPeople->GetVehicles();
	InitFilled(&auiHeld, pcPeople->GetParts()->pcCity->mcGrid.GetParking()->NumElements(), (uint16)BEHAVIOUR_NONE);
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psSeen->iPlacesWrong += (*auiHeld.Get(pcVehicles->Get(ui)->uiPlace) != BEHAVIOUR_NONE) ? 1 : 0;
		*auiHeld.Get(pcVehicles->Get(ui)->uiPlace) = (uint16)ui;
	}
	iDriven = 0;
	for (ui = 0; ui < pcPeople->GetDrives()->NumTaken(); ui++)
	{
		psDrive = pcPeople->GetDrives()->GetTaken(ui);
		uiVehicle = pcPeople->GetDrives()->GetTakenVehicle(ui);
		if (psDrive->uiState == DR_Taken)
		{
			psSeen->iPlacesWrong += (*auiHeld.Get(psDrive->uiTo) != BEHAVIOUR_NONE) ? 1 : 0;
			*auiHeld.Get(psDrive->uiTo) = uiVehicle;
			psSeen->iMayNot += (pcPeople->GetCreature(psDrive->auiRiders[0])->uiAge < CAG_Grown) ? 1 : 0;
		}
		else
		{
			psSeen->iSavedWrong += (pcVehicles->Get(uiVehicle)->uiPlace != psDrive->uiTo) ? 1 : 0;
		}
		if ((psDrive->uiState == DR_Driving) && (*pauiStates->Get(uiVehicle) != DR_Driving))
		{
			psSeen->iTrips++;
			psSeen->iRiders += psDrive->uiRiders;
			szText.Init();
			AppendVehicleReport(&szText, pcPeople, pcVehicles->Get(uiVehicle));
			psSeen->iReported += (szText.Contains("driven by ") || szText.Contains("on its way to be parked")) ? 1 : 0;
			szText.Kill();
		}
		iDriven += (psDrive->uiState == DR_Driving) ? 1 : 0;
	}
	psSeen->iMost = Greater(psSeen->iMost, iDriven);
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psSeen->iThere += ((*pauiStates->Get(ui) == DR_Driving) && !pcPeople->GetDrives()->IsUnderWay((uint16)ui)) ? 1 : 0;
		psSeen->iThere += ((*pauiStates->Get(ui) == DR_Driving) && pcPeople->GetDrives()->IsThere((uint16)ui)) ? 1 : 0;
		*pauiStates->Get(ui) = pcPeople->GetDrives()->IsThere((uint16)ui) ? (uint8)DR_There : (pcPeople->GetDrives()->IsUnderWay((uint16)ui) ? (uint8)DR_Driving : (uint8)DR_None);
	}
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetWalkers()->IsInVehicle(uiWho))
		{
			uiVehicle = pcPeople->GetWalkers()->Get(uiWho)->GetLeg()->uiLine;
			psSeen->iPeopleWrong += (pcPeople->GetWalkers()->IsSeen(uiWho) || !pcPeople->GetDrives()->IsRider(uiVehicle, uiWho)) ? 1 : 0;
			sFoot = pcPeople->GetDrives()->GetWays()->GetFoot(pcVehicles->Get(uiVehicle)->uiPlace)->sCell;
			psSeen->iSavedWrong += (pcPeople->GetDrives()->IsUnderWay(uiVehicle) && !pcPeople->GetWalkers()->GetPlace(uiWho).Is(GetStreetPlace(sFoot))) ? 1 : 0;
		}
	}
	auiHeld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Through a day people drive where they're going and nearly all get there.  Everything has a place of its own to stand in at every moment,
// and most of it's by home again at night.
//
//////////////////////////////////////////////////////////////////////////
static void TestDay(CCityMaker* pcMaker, CCitySimulation* pcSimulation)
{
	CArrayTemplate<uint8>	auiStates;
	STestDrives				sSeen;
	int32					iTick;

	memset(&sSeen, 0, sizeof(STestDrives));
	InitFilled(&auiStates, pcSimulation->GetBehaviour()->GetVehicles()->NumVehicles(), (uint8)DR_None);
	for (iTick = 0; iTick < TEST_DRIVES_TICKS; iTick++)
	{
		pcSimulation->Tick();
		if (iTick % TEST_DRIVES_LOOKS == 0)
		{
			LookAtDrives(pcSimulation->GetBehaviour(), &auiStates, &sSeen);
		}
	}
	gcLogger.Info2(IntToString(sSeen.iTrips), " trips in a day by ", IntToString(sSeen.iRiders), " people, ", IntToString(sSeen.iThere), " got there, ", IntToString(sSeen.iMost), " at once of ",
		IntToString((int32)pcSimulation->GetBehaviour()->GetVehicles()->NumVehicles()), " vehicles in ", IntToString((int32)pcMaker->mcGrid.GetParking()->NumElements()), " places", NULL);
	AssertTrue(sSeen.iTrips > 30);
	AssertTrue(sSeen.iThere + sSeen.iMost >= sSeen.iTrips);
	AssertTrue(sSeen.iRiders >= sSeen.iTrips * 9 / 10);
	AssertInt(sSeen.iTrips, sSeen.iReported);
	AssertInt(0, sSeen.iMayNot);
	AssertInt(0, sSeen.iPlacesWrong);
	AssertInt(0, sSeen.iPeopleWrong);
	AssertInt(0, sSeen.iSavedWrong);
	auiStates.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityDrives(void)
{
	CCityMaker				cMaker;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(3, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 4 * 60, (size)TEST_DRIVES_PEOPLE, (size)TEST_DRIVES_OTHERS);
	StopDriving(&pSimulation);
	pSimulation->GetBehaviour()->GetDrives()->SetAllowed(true);
	TestTaken(&cMaker, pSimulation->GetBehaviour());
	TestDay(&cMaker, &pSimulation);
	pSimulation = NULL;
	cMaker.Kill();

	ObjectsKill(false);
	TestStatistics();
}

