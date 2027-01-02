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
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CitySides.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/DriveWays.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "SiberCityLib/SubjectCard.h"
#include "SiberCityLib/TableRows.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_DRIVES_PEOPLE	4000
#define TEST_DRIVES_OTHERS	20			//Vehicles that just drive about.
#define TEST_DRIVES_TICKS	(24 * 60 * TICKS_IN_MINUTE)
#define TEST_DRIVES_LOOKS	10			//Ticks between them.
#define TEST_DRIVES_WALK	200			//Game cells on foot, at most.
#define TEST_DRIVES_FAR		1000000		//Ticks: whatever they'd drive, it's sooner than that.
#define TEST_DRIVES_STEP	50			//Between one and the next that's tried.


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
	int32	iScooters;		//Trips by scooter,
	int32	iByTeens;		//those with a teenager driving,
	int32	iBehind;		//those with somebody behind them,
	int32	iYoungBehind;	//who's a child,
	int32	iCrowded;		//and those with more on it than it has room for.
	int32	iElsewhere;		//Times that one on the road went to another place than it set out for,
	int32	iNearer;		//and those that left its driver less to walk.
};


//////////////////////////////////////////////////////////////////////////
//
// Where in the streets somebody is, or comes out to.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetTestStreet(CCityBehaviour* pcPeople, uint16 uiWho) { return pcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(pcPeople->GetPlace(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// Somebody of an age, CAG_Grown being that or older, whose household has a car near by and no scooter or has neither, and whose work has none for
// them, or BEHAVIOUR_NONE.  TestTwoVehicles has those with both.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindTestDriver(CCityBehaviour* pcPeople, uint8 uiAge, bool bCar)
{
	uint16	uiWho;
	uint16	uiVehicle;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiVehicle = pcPeople->GetVehicles()->GetOf(pcPeople->GetPerson(uiWho)->uiHousehold);
		if (((uiVehicle != BEHAVIOUR_NONE) == bCar) && (pcPeople->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && (pcPeople->GetRounds()->GetVehicle(uiWho) == BEHAVIOUR_NONE) && (Lesser(pcPeople->GetCreature(uiWho)->uiAge, CAG_Grown) == uiAge) && (pcPeople->GetCreature(uiWho)->uiUnwell == 0) &&
			(!bCar || ((pcPeople->GetVehicles()->GetScooterOf(pcPeople->GetPerson(uiWho)->uiHousehold) == BEHAVIOUR_NONE) && pcPeople->GetDrives()->GetWays()->IsReached(pcPeople->GetVehicles()->Get(uiVehicle)->uiPlace) &&
				pcPeople->GetDrives()->GetWays()->GetFeet()->IsWalkShort(pcPeople->GetVehicles()->Get(uiVehicle)->uiPlace, GetTestStreet(pcPeople, uiWho)))))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Far from where somebody starts, across the city, by the free place nearest to there that their vehicle can be driven to.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 FindTestEnd(CCity* pcCity, CCityBehaviour* pcPeople, uint16 uiVehicle, SInt32Vec2 sFrom)
{
	COwnedVehicles*	pcVehicles;
	CDriveWays*		pcWays;
	SInt32Vec2		sFar;
	SInt32Vec2		sFound;
	uint16			uiPlace;
	int32			iNearest;
	int32			iFar;

	pcVehicles = pcPeople->GetVehicles();
	pcWays = pcPeople->GetDrives()->GetWays();
	sFar.x = pcCity->GetLayout()->GetWidth() / 8 * ((sFrom.x < pcCity->GetLayout()->GetWidth() / 2) ? 7 : 1);
	sFar.y = pcCity->GetLayout()->GetDepth() / 8 * ((sFrom.y < pcCity->GetLayout()->GetDepth() / 2) ? 7 : 1);
	sFound = sFar;
	iNearest = INT32_MAX;
	for (uiPlace = 0; uiPlace < pcVehicles->NumOffRoads(); uiPlace++)
	{
		iFar = GetCellsApart(pcWays->GetFeet()->Get(uiPlace)->sCell, sFar);
		if ((iFar < iNearest) && (pcVehicles->GetPlace(uiPlace)->uiKeptFor == PARKING_FOR_ANY) && pcVehicles->IsFree(uiPlace) && (pcWays->GetRoutes()->GetTicks(pcVehicles->Get(uiVehicle)->uiPlace, uiPlace) != INT32_MAX))
		{
			iNearest = iFar;
			sFound = pcWays->GetFeet()->Get(uiPlace)->sCell;
		}
	}
	return sFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody grown can take their household's, and a place is kept for it where they're going until they think better of it.  Nobody else can
// take it meanwhile, a child or a teenager never can and nor can whoever has none.
//
//////////////////////////////////////////////////////////////////////////
static void TestTaken(CCity* pcCity, CCityBehaviour* pcPeople)
{
	CCityDrives*	pcDrives;
	COwnedVehicles*	pcVehicles;
	SDriveChosen	sChosen;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;
	uint16			uiWho;
	uint16			uiChild;
	uint16			uiTeen;
	uint16			uiWithout;
	int32			iDrive;
	int32			iLeast;

	pcDrives = pcPeople->GetDrives();
	pcVehicles = pcPeople->GetVehicles();
	uiWho = FindTestDriver(pcPeople, CAG_Grown, true);
	AssertTrue(uiWho != BEHAVIOUR_NONE);
	sFrom = GetTestStreet(pcPeople, uiWho);
	sTo = FindTestEnd(pcCity, pcPeople, pcVehicles->GetOf(pcPeople->GetPerson(uiWho)->uiHousehold), sFrom);
	AssertFalse(pcDrives->Choose(uiWho, sFrom, sTo, 100, &sChosen));		//They'd sooner walk.
	AssertInt(100, pcDrives->Reckon(uiWho, sFrom, sTo, 100));
	AssertTrue(pcDrives->Reckon(uiWho, sFrom, sTo, TEST_DRIVES_FAR) < TEST_DRIVES_FAR);
	iDrive = pcDrives->Reckon(uiWho, sFrom, sTo, TEST_DRIVES_FAR);
	for (iLeast = TEST_DRIVES_STEP; (iLeast < iDrive) && (pcDrives->Reckon(uiWho, sFrom, sTo, iLeast) == iLeast); iLeast += TEST_DRIVES_STEP)
	{
	}
	AssertTrue(iLeast * 4 < iDrive * 3);										//They'd sooner drive even if it takes a third longer.
	AssertInt(iDrive, pcDrives->Reckon(uiWho, sFrom, sTo, iLeast));			//And set out early enough for it.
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

	uiChild = FindTestDriver(pcPeople, CAG_Child, true);
	uiTeen = FindTestDriver(pcPeople, CAG_Teen, true);
	AssertTrue((uiChild != BEHAVIOUR_NONE) && (uiTeen != BEHAVIOUR_NONE));
	AssertFalse(pcDrives->Choose(uiChild, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));
	AssertFalse(pcDrives->Choose(uiTeen, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));
	uiWithout = 0;
	while ((uiWithout < pcPeople->NumWhos()) && ((pcVehicles->GetOf(pcPeople->GetPerson(uiWithout)->uiHousehold) != BEHAVIOUR_NONE) || (pcPeople->GetRounds()->GetVehicle(uiWithout) != BEHAVIOUR_NONE)))
	{
		uiWithout++;
	}
	AssertTrue(uiWithout < pcPeople->NumWhos());
	if (uiWithout == pcPeople->NumWhos())
	{
		return;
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
// Whoever's grown and a teenager can take their household's scooter, and a child can't.  It stands in a place for scooters where there's one, and
// there's room for one behind.  One's lent to a household of each in turn.
//
//////////////////////////////////////////////////////////////////////////
static void TestScooterTaken(CCity* pcCity, CCityBehaviour* pcPeople)
{
	static const uint8	auiAges[] = {CAG_Child, CAG_Teen, CAG_Grown};
	CCityDrives*		pcDrives;
	COwnedVehicles*		pcVehicles;
	SDriveChosen		sChosen;
	SInt32Vec2			sFrom;
	SInt32Vec2			sTo;
	uint16				uiWho;
	uint16				uiNear;
	uint16				uiScooter;
	uint16				uiOwner;
	size				ui;

	pcDrives = pcPeople->GetDrives();
	pcVehicles = pcPeople->GetVehicles();
	for (uiScooter = 0; (uiScooter < pcVehicles->NumVehicles()) && ((pcVehicles->Get(uiScooter)->uiKind != VK_Scooter) || (pcVehicles->Get(uiScooter)->uiOwnerKind != VO_Household) || !pcDrives->GetWays()->IsReached(pcVehicles->Get(uiScooter)->uiPlace)); uiScooter++)
	{
	}
	AssertTrue(uiScooter < pcVehicles->NumVehicles());
	uiOwner = pcVehicles->Get(uiScooter)->uiOwner;
	for (ui = 0; ui < NUM_ROWS(auiAges); ui++)
	{
		pcVehicles->SetOwner(uiScooter, VO_Household, uiOwner);
		uiWho = FindTestDriver(pcPeople, auiAges[ui], false);
		AssertTrue(uiWho != BEHAVIOUR_NONE);
		pcVehicles->SetOwner(uiScooter, VO_Household, pcPeople->GetPerson(uiWho)->uiHousehold);
		sFrom = pcDrives->GetWays()->GetFeet()->Get(pcVehicles->Get(uiScooter)->uiPlace)->sCell;
		sTo = FindTestEnd(pcCity, pcPeople, uiScooter, sFrom);
		if (auiAges[ui] == CAG_Child)
		{
			AssertFalse(pcDrives->Choose(uiWho, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));
			continue;
		}
		AssertTrue(pcDrives->Choose(uiWho, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));
		AssertInt(uiWho, pcDrives->GetDriver(sChosen.uiVehicle));
		AssertInt(2, pcDrives->GetSeats(sChosen.uiVehicle));
		AssertFalse(pcDrives->HasDoors(sChosen.uiVehicle));
		pcDrives->Leave(sChosen.uiVehicle, uiWho);
		uiNear = pcVehicles->FindPlace(sTo, 40, VK_Scooter);
		AssertTrue((uiNear == BEHAVIOUR_NONE) || (uiNear == sChosen.uiTo));
		AssertSize(0, pcDrives->NumTaken());
	}
	pcVehicles->SetOwner(uiScooter, VO_Household, uiOwner);
}


//////////////////////////////////////////////////////////////////////////
//
// A small child sits behind whoever takes them where they're both going, and there's no room for another.
//
//////////////////////////////////////////////////////////////////////////
static void TestChildBehind(CCity* pcCity, CCityBehaviour* pcPeople)
{
	CCityDrives*	pcDrives;
	COwnedVehicles*	pcVehicles;
	CHouseholds*	pcHouseholds;
	SDriveChosen	sChosen;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;
	uint16			uiScooter;
	uint16			uiOwner;
	uint16			uiChild;
	uint16			uiWith;
	uint16			uiHousehold;

	pcDrives = pcPeople->GetDrives();
	pcVehicles = pcPeople->GetVehicles();
	pcHouseholds = pcPeople->GetHouseholds();
	for (uiScooter = 0; (uiScooter < pcVehicles->NumVehicles()) && ((pcVehicles->Get(uiScooter)->uiKind != VK_Scooter) || (pcVehicles->Get(uiScooter)->uiOwnerKind != VO_Household) || !pcDrives->GetWays()->IsReached(pcVehicles->Get(uiScooter)->uiPlace)); uiScooter++)
	{
	}
	AssertTrue(uiScooter < pcVehicles->NumVehicles());
	uiOwner = pcVehicles->Get(uiScooter)->uiOwner;
	sFrom = pcDrives->GetWays()->GetFeet()->Get(pcVehicles->Get(uiScooter)->uiPlace)->sCell;
	sTo = FindTestEnd(pcCity, pcPeople, uiScooter, sFrom);
	uiWith = BEHAVIOUR_NONE;
	for (uiChild = 0; uiChild < pcPeople->NumWhos(); uiChild++)
	{
		uiHousehold = pcPeople->GetPerson(uiChild)->uiHousehold;
		if ((pcPeople->GetCreature(uiChild)->uiAge != CAG_Child) || (uiHousehold == BEHAVIOUR_NONE) || ((uiHousehold != uiOwner) && (pcVehicles->GetOf(uiHousehold) != BEHAVIOUR_NONE)))
		{
			continue;
		}
		pcVehicles->SetOwner(uiScooter, VO_Household, uiHousehold);
		uiWith = pcHouseholds->Get(uiHousehold)->uiFirst;
		while ((uiWith != BEHAVIOUR_NONE) && ((pcPeople->GetCreature(uiWith)->uiAge != CAG_Grown) || !pcDrives->Choose(uiWith, sFrom, sTo, TEST_DRIVES_FAR, &sChosen)))
		{
			uiWith = pcHouseholds->GetNext(uiWith);
		}
		if (uiWith != BEHAVIOUR_NONE)
		{
			break;
		}
	}
	AssertTrue(uiWith != BEHAVIOUR_NONE);
	AssertInt(uiScooter, sChosen.uiVehicle);
	pcPeople->GetWalkers()->Get(uiChild)->sGoal = pcPeople->GetWalkers()->Get(uiWith)->sGoal;
	AssertTrue(pcDrives->Choose(uiChild, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));
	AssertTrue(pcDrives->IsRider(uiScooter, uiChild));
	AssertInt(uiWith, pcDrives->GetDriver(uiScooter));
	AssertFalse(pcDrives->Choose(uiChild, sFrom, sTo, TEST_DRIVES_FAR, &sChosen));		//Both places are taken.
	pcDrives->Leave(uiScooter, uiChild);
	pcDrives->Leave(uiScooter, uiWith);
	AssertSize(0, pcDrives->NumTaken());
	pcVehicles->SetOwner(uiScooter, VO_Household, uiOwner);
}


//////////////////////////////////////////////////////////////////////////
//
// A look at everything that's taken.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtDrives(CCityBehaviour* pcPeople, CArrayTemplate<uint8>* pauiStates, CArrayTemplate<uint16>* pauiTo, STestDrives* psSeen)
{
	CArrayTemplate<uint16>	auiHeld;
	COwnedVehicles*			pcVehicles;
	SCityDrive*				psDrive;
	CSubjectCard			cCard;
	SInt32Vec2				sFoot;
	SInt32Vec2				sGoal;
	uint16					uiVehicle;
	uint16					uiWho;
	uint16					uiBefore;
	int32					iDriven;
	size					ui;
	bool					bScooter;

	pcVehicles = pcPeople->GetVehicles();
	InitFilled(&auiHeld, pcPeople->GetParts()->pcCity->GetGrid()->GetParking()->NumElements(), (uint16)BEHAVIOUR_NONE);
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
		bScooter = pcVehicles->Get(uiVehicle)->uiKind == VK_Scooter;
		if (psDrive->uiState == DR_Taken)
		{
			psSeen->iPlacesWrong += (*auiHeld.Get(psDrive->uiTo) != BEHAVIOUR_NONE) ? 1 : 0;
			*auiHeld.Get(psDrive->uiTo) = uiVehicle;
			psSeen->iMayNot += (pcPeople->GetCreature(psDrive->auiRiders[0])->uiAge < (bScooter ? CAG_Teen : CAG_Grown)) ? 1 : 0;
			psSeen->iCrowded += (psDrive->uiRiders > GetVehicleSeats(pcVehicles->Get(uiVehicle)->uiKind)) ? 1 : 0;
		}
		else
		{
			psSeen->iSavedWrong += (pcVehicles->Get(uiVehicle)->uiPlace != psDrive->uiTo) ? 1 : 0;
		}
		uiBefore = *pauiTo->Get(uiVehicle);
		if ((psDrive->uiState == DR_Driving) && (*pauiStates->Get(uiVehicle) == DR_Driving) && (uiBefore != psDrive->uiTo) && (psDrive->uiDriver != BEHAVIOUR_NONE) && pcPeople->GetWalkers()->GetDriving()->GetGoal(psDrive->uiDriver, &sGoal))
		{
			psSeen->iElsewhere++;
			psSeen->iNearer += (pcPeople->GetDrives()->GetWays()->GetFeet()->GetWalk(psDrive->uiTo, sGoal, TEST_DRIVES_WALK) < pcPeople->GetDrives()->GetWays()->GetFeet()->GetWalk(uiBefore, sGoal, TEST_DRIVES_WALK)) ? 1 : 0;
		}
		*pauiTo->Get(uiVehicle) = psDrive->uiTo;
		if ((psDrive->uiState == DR_Driving) && (*pauiStates->Get(uiVehicle) != DR_Driving))
		{
			psSeen->iTrips++;
			psSeen->iRiders += psDrive->uiRiders;
			if (bScooter)
			{
				psSeen->iScooters++;
				psSeen->iByTeens += ((psDrive->uiRiders > 0) && (pcPeople->GetCreature(psDrive->auiRiders[0])->uiAge == CAG_Teen)) ? 1 : 0;
				psSeen->iBehind += (psDrive->uiRiders > 1) ? 1 : 0;
				psSeen->iYoungBehind += ((psDrive->uiRiders > 1) && (pcPeople->GetCreature(psDrive->auiRiders[1])->uiAge < CAG_Teen)) ? 1 : 0;
			}
			cCard.Init();
			cCard.MakeVehicle(pcPeople, uiVehicle);
			psSeen->iReported += (cCard.cDoing.szText.StartsWith("Driven by ") || cCard.cDoing.szText.Equals("On its way to be parked")) ? 1 : 0;
			cCard.Kill();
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
		if (pcPeople->GetWalkers()->GetDriving()->IsInVehicle(uiWho))
		{
			uiVehicle = pcPeople->GetWalkers()->Get(uiWho)->GetLeg()->uiLine;
			psSeen->iPeopleWrong += ((pcPeople->GetDrives()->GetState(uiVehicle) != DR_Taken) && (pcPeople->GetWalkers()->Get(uiWho)->GetLeg()->uiCallTo != pcVehicles->Get(uiVehicle)->uiPlace)) ? 1 : 0;
			psSeen->iPeopleWrong += (pcPeople->GetWalkers()->IsSeen(uiWho) || !pcPeople->GetDrives()->IsRider(uiVehicle, uiWho)) ? 1 : 0;
			sFoot = pcPeople->GetDrives()->GetWays()->GetFeet()->Get(pcVehicles->Get(uiVehicle)->uiPlace)->sCell;
			psSeen->iSavedWrong += (pcPeople->GetDrives()->IsUnderWay(uiVehicle) && !pcPeople->GetWalkers()->GetPlace(uiWho).Is(GetStreetPlace(sFoot))) ? 1 : 0;
		}
	}
	auiHeld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many scooters households have, how many of those stand in a place for scooters, and how many such places there are.
//
//////////////////////////////////////////////////////////////////////////
static void CountScooters(COwnedVehicles* pcVehicles, int32* piScooters, int32* piTheirs, int32* piPlaces)
{
	SOwnedVehicle*	psVehicle;
	size			ui;

	*piScooters = 0;
	*piTheirs = 0;
	*piPlaces = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		if ((psVehicle->uiKind == VK_Scooter) && (psVehicle->uiOwnerKind == VO_Household))
		{
			(*piScooters)++;
			*piTheirs += (pcVehicles->GetPlace(psVehicle->uiPlace)->uiKeptFor == VK_Scooter) ? 1 : 0;
		}
	}
	for (ui = 0; ui < pcVehicles->NumPlaces(); ui++)
	{
		*piPlaces += (pcVehicles->GetPlace(ui)->uiKeptFor == VK_Scooter) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Through a day people drive where they're going and nearly all get there.  Everything has a place of its own to stand in at every moment,
// and most of it's by home again at night.
//
//////////////////////////////////////////////////////////////////////////
static void TestDay(CCity* pcCity, CCitySimulation* pcSimulation)
{
	CArrayTemplate<uint8>	auiStates;
	CArrayTemplate<uint16>	auiTo;		//By vehicle, where it was last going.
	STestDrives				sSeen;
	int32					iTick;
	int32					iScooters;
	int32					iTheirs;
	int32					iPlaces;

	memset(&sSeen, 0, sizeof(STestDrives));
	InitFilled(&auiStates, pcSimulation->GetBehaviour()->GetVehicles()->NumVehicles(), (uint8)DR_None);
	InitFilled(&auiTo, pcSimulation->GetBehaviour()->GetVehicles()->NumVehicles(), (uint16)BEHAVIOUR_NONE);
	for (iTick = 0; iTick < TEST_DRIVES_TICKS; iTick++)
	{
		pcSimulation->Tick();
		if (iTick % TEST_DRIVES_LOOKS == 0)
		{
			LookAtDrives(pcSimulation->GetBehaviour(), &auiStates, &auiTo, &sSeen);
		}
	}
	gcLogger.Info2(IntToString(sSeen.iTrips), " trips in a day by ", IntToString(sSeen.iRiders), " people, ", IntToString(sSeen.iThere), " got there, ", IntToString(sSeen.iMost), " at once of ",
		IntToString((int32)pcSimulation->GetBehaviour()->GetVehicles()->NumVehicles()), " vehicles in ", IntToString((int32)pcCity->GetGrid()->GetParking()->NumElements()), " places", NULL);
	CountScooters(pcSimulation->GetBehaviour()->GetVehicles(), &iScooters, &iTheirs, &iPlaces);
	gcLogger.Info2(IntToString(sSeen.iScooters), " of them by scooter, ", IntToString(sSeen.iByTeens), " with a teenager driving and ", IntToString(sSeen.iBehind), " with somebody behind, ", IntToString(sSeen.iYoungBehind), " of those a child.  There are ",
		IntToString(iScooters), " scooters, ", IntToString(iTheirs), " of them in the ", IntToString(iPlaces), " places for them", NULL);
	gcLogger.Info2(IntToString(sSeen.iElsewhere), " times somebody parked elsewhere than where they had set out for, and ", IntToString(sSeen.iNearer), " of those had less to walk", NULL);
	AssertTrue(sSeen.iTrips > 30);
	AssertTrue(sSeen.iElsewhere > 2);
	AssertInt(sSeen.iElsewhere, sSeen.iNearer);
	AssertTrue(sSeen.iScooters > 5);
	AssertInt(0, sSeen.iCrowded);
	AssertTrue(iTheirs * 3 > iScooters * 2);		//Four in five over four towns, and from seven in ten.
	AssertTrue(sSeen.iThere + sSeen.iMost >= sSeen.iTrips);
	AssertTrue(sSeen.iRiders >= sSeen.iTrips * 9 / 10);
	AssertInt(sSeen.iTrips, sSeen.iReported);
	AssertInt(0, sSeen.iMayNot);
	AssertInt(0, sSeen.iPlacesWrong);
	AssertInt(0, sSeen.iPeopleWrong);
	AssertInt(0, sSeen.iSavedWrong);
	auiTo.Kill();
	auiStates.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityDrives(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 9, 256, 256);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 4 * 60, (size)TEST_DRIVES_PEOPLE, (size)TEST_DRIVES_OTHERS);
	StopDriving(&pSimulation);
	pSimulation->GetBehaviour()->GetDrives()->SetAllowed(true);
	TestTaken(&cCity, pSimulation->GetBehaviour());
	TestScooterTaken(&cCity, pSimulation->GetBehaviour());
	TestChildBehind(&cCity, pSimulation->GetBehaviour());
	TestDay(&cCity, &pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

