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
#include "BaseLib/FileBasic.h"
#include "BaseLib/MemoryFile.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/BehaviourStepper.h"
#include "SiberCityLib/BusShifts.h"
#include "SiberCityLib/CityBehaviour.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/ServiceHours.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define CREWS_PEOPLE		3000
#define CREWS_FROM			(11 * 60 + 30)	//Before the first drivers of the day are done,
#define CREWS_MINUTES		180				//until after they are.
#define CREWS_LATE			(22 * 60 + 30)
#define CREWS_CLEAR			30				//Minutes after midnight by when the last bus is in.


//////////////////////////////////////////////////////////////////////////
//
// The buses that are out between two shifts' beginning and end are the same on every day of the week, and nobody drives on more than five of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestShifts(CCitySimulation* pcSimulation)
{
	CArrayTemplate<SBusChange>	asChanges;
	CBusShifts					cShifts;
	CBusRounds*					pcRounds;
	SBusShift*					psShift;
	uint16						uiLine;
	int32						aiDriving[DAYS_IN_WEEK];
	int32						iWrong;
	int32						iLine;
	int32						iDay;
	int32						iDays;
	size						ui;
	size						uiChange;

	pcRounds = pcSimulation->GetTraffic()->GetBuses()->GetRounds();
	cShifts.Init();
	cShifts.Make(pcSimulation->GetBehaviour()->GetParts(), CREWS_PEOPLE);
	asChanges.Init();
	AssertTrue(cShifts.NumShifts() > 0);
	AssertTrue(cShifts.NumShifts() * 20 < CREWS_PEOPLE);
	iWrong = 0;
	memset(aiDriving, 0, sizeof(aiDriving));
	for (ui = 0; ui < cShifts.NumShifts(); ui++)
	{
		psShift = cShifts.Get(ui);
		iDays = 0;
		for (iDay = 0; iDay < DAYS_IN_WEEK; iDay++)
		{
			iDays += ((psShift->sHours.uiDays & (1 << iDay)) != 0) ? 1 : 0;
			aiDriving[iDay] += (((psShift->sHours.uiDays & (1 << iDay)) != 0) && (psShift->uiDrives == SERVICE_FROM)) ? 1 : 0;
		}
		iWrong += (iDays == 5) ? 0 : 1;
		iWrong += (psShift->uiDrives >= SERVICE_FROM) ? 0 : 1;
		iWrong += (psShift->sHours.uiTo == psShift->uiDrives + 8 * 60) ? 0 : 1;
		iWrong += (psShift->sHours.uiTo < MINUTES_IN_DAY) ? 0 : 1;

		cShifts.FindChanges(ui, &asChanges);
		iWrong += asChanges.IsEmpty() ? 1 : 0;
		for (uiChange = 0; uiChange < asChanges.NumElements(); uiChange++)
		{
			iWrong += (asChanges.Get(uiChange)->uiLine / 2 == psShift->uiLine / 2) ? 0 : 1;
			iWrong += (asChanges.Get(uiChange)->uiCall < pcRounds->NumCalls(asChanges.Get(uiChange)->uiLine)) ? 0 : 1;
			cShifts.SetChange(ui, asChanges.Get(uiChange));
			iWrong += (psShift->sHours.uiFrom + asChanges.Get(uiChange)->iFar < psShift->uiDrives) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);

	//Every line has some, on every day.
	for (uiLine = 0; uiLine < pcRounds->NumLines(); uiLine = (uint16)(uiLine + 2))
	{
		iLine = 0;
		for (ui = 0; ui < cShifts.NumShifts(); ui++)
		{
			iLine += (cShifts.Get(ui)->uiLine == uiLine) ? 1 : 0;
		}
		AssertTrue(iLine >= 2);
	}
	for (iDay = 0; iDay < DAYS_IN_WEEK; iDay++)
	{
		AssertTrue(aiDriving[iDay] > 0);
		AssertTrue(abs(aiDriving[iDay] - aiDriving[0]) <= (int32)pcRounds->NumLines());
	}
	asChanges.Kill();
	cShifts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives a bus is somebody with that post, on duty but for its last run, and drives no other.  One that's in has nobody in it.  Says how many are out.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountBuses(CCitySimulation* pcSimulation, int32* piWrong)
{
	CCityBehaviour*	pcPeople;
	CBusCrews*		pcCrews;
	SCityVehicle*	psBus;
	uint16			uiDriver;
	int32			iOut;
	size			ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcCrews = pcPeople->GetCrews();
	iOut = 0;
	for (ui = 0; ui < pcCrews->NumCrews(); ui++)
	{
		psBus = pcSimulation->GetTraffic()->GetVehicle(ui);
		if (psBus->uiLine == CITY_NONE)
		{
			continue;
		}
		uiDriver = pcCrews->GetCrew(ui)->uiDriver;
		if (psBus->uiService == SV_In)
		{
			*piWrong += (uiDriver == BEHAVIOUR_NONE) ? 0 : 1;
			*piWrong += (pcSimulation->GetRides()->GetVehicles()->NumAboard((uint16)ui) == 0) ? 0 : 1;
			continue;
		}
		iOut++;
		if (uiDriver == BEHAVIOUR_NONE)
		{
			*piWrong += (psBus->uiService == SV_Empty) ? 0 : 1;		//It's on its way to them.
			continue;
		}
		*piWrong += (pcPeople->GetWalkers()->GetRiding()->GetWheel(uiDriver) == ui) ? 0 : 1;
		*piWrong += pcPeople->GetWalkers()->IsAboard(uiDriver) ? 0 : 1;
		*piWrong += (pcCrews->FindDutyOf(uiDriver) != NULL) ? 0 : 1;
		*piWrong += (!pcPeople->GetWork()->IsDue(uiDriver, 0) || (psBus->uiService == SV_Running)) ? 0 : 1;
	}
	return iOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KeepDrivers(CBusCrews* pcCrews, CArrayTemplate<uint16>* pauiDest)
{
	size	ui;

	pauiDest->ReInit();
	for (ui = 0; ui < pcCrews->NumCrews(); ui++)
	{
		pauiDest->Add(&pcCrews->GetCrew(ui)->uiDriver);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From one shift into the next.  Some buses are taken over on the road, others go in, and nobody has to drive much longer than they should.
//
//////////////////////////////////////////////////////////////////////////
static void TestChangeOver(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CArrayTemplate<uint16>	auiBefore;
	CCityBehaviour*			pcPeople;
	CBusCrews*				pcCrews;
	uint16					uiPost;
	uint16					uiDriver;
	int32					iMinute;
	int32					iWrong;
	int32					iHired;
	int32					iTakenOver;
	int32					iDriving;
	int32					iOut;
	int32					iOutAfter;
	size					ui;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, CREWS_FROM, (size)CREWS_PEOPLE);
	TestShifts(&pSimulation);
	pcPeople = pSimulation->GetBehaviour();
	pcCrews = pcPeople->GetCrews();
	iWrong = 0;
	iHired = 0;
	for (ui = 0; ui < pcCrews->NumDuties(); ui++)
	{
		uiPost = pcCrews->GetDuty(ui)->uiPost;
		iWrong += (pcPeople->GetWork()->Get(uiPost)->uiTask == PTA_DriveBus) ? 0 : 1;
		iWrong += (pcPeople->GetWork()->Get(uiPost)->uiWage > 0) ? 0 : 1;
		iWrong += (pcPeople->GetWorkOf(uiPost) == GetWorkKind(FindDriverKind(HK_Depot, VK_Bus))) ? 0 : 1;
		iHired += (pcPeople->GetWork()->Get(uiPost)->uiWho != BEHAVIOUR_NONE) ? 1 : 0;
	}
	AssertTrue(iHired * 10 > (int32)pcCrews->NumDuties() * 7);
	iOut = CountBuses(&pSimulation, &iWrong);
	AssertTrue(iOut > 5);
	AssertInt(0, iWrong);

	auiBefore.Init();
	iTakenOver = 0;
	for (iMinute = 0; iMinute < CREWS_MINUTES; iMinute++)
	{
		KeepDrivers(pcCrews, &auiBefore);
		TickMinutes(&pSimulation, 1);
		CountBuses(&pSimulation, &iWrong);
		for (ui = 0; ui < pcCrews->NumCrews(); ui++)
		{
			iTakenOver += ((*auiBefore.Get(ui) != BEHAVIOUR_NONE) && (pcCrews->GetCrew(ui)->uiDriver != BEHAVIOUR_NONE) && (pcCrews->GetCrew(ui)->uiDriver != *auiBefore.Get(ui))) ? 1 : 0;
		}
	}
	auiBefore.Kill();
	AssertInt(0, iWrong);
	AssertTrue(iTakenOver > 0);
	iDriving = 0;
	for (ui = 0; ui < pcCrews->NumCrews(); ui++)
	{
		uiDriver = pcCrews->GetCrew(ui)->uiDriver;
		if ((uiDriver != BEHAVIOUR_NONE) && (pcPeople->GetTaskOf(uiDriver) == PTA_DriveBus))
		{
			iDriving++;
			iWrong += pcPeople->IsHoldingOn(uiDriver) ? 0 : 1;		//There's no toilet on a bus.
		}
	}
	AssertTrue(iDriving > 0);
	AssertInt(0, iWrong);
	iOutAfter = CountBuses(&pSimulation, &iWrong);
	AssertTrue(iOutAfter > 0);
	AssertTrue(iOutAfter < iOut);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// All of them are in soon after midnight with nobody left aboard, and the first are out again from five.
//
//////////////////////////////////////////////////////////////////////////
static void TestBusesAtNight(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityWalkers*			pcWalkers;
	uint16					uiWho;
	int32					iWrong;
	int32					iRiding;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, CREWS_LATE, (size)CREWS_PEOPLE);
	iWrong = 0;
	AssertTrue(CountBuses(&pSimulation, &iWrong) > 0);
	TickMinutes(&pSimulation, MINUTES_IN_DAY + CREWS_CLEAR - CREWS_LATE);
	AssertInt(0, CountBuses(&pSimulation, &iWrong));
	pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
	iRiding = 0;
	for (uiWho = 0; uiWho < pSimulation->GetBehaviour()->NumWhos(); uiWho++)
	{
		iRiding += (pcWalkers->GetRiding()->GetWheel(uiWho) != CITY_NONE) ? 1 : 0;
		iRiding += ((pcWalkers->Get(uiWho)->uiLeg == WK_Riding) && (pcWalkers->Get(uiWho)->uiRide < pSimulation->GetTraffic()->NumVehicles())) ? 1 : 0;
	}
	AssertInt(0, iRiding);
	pSimulation = NULL;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, SERVICE_FROM - 45, (size)CREWS_PEOPLE);
	AssertInt(0, CountBuses(&pSimulation, &iWrong));
	TickMinutes(&pSimulation, 90);
	AssertTrue(CountBuses(&pSimulation, &iWrong) > 5);
	AssertInt(0, iWrong);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What each of them drives for is kept with the city.
//
//////////////////////////////////////////////////////////////////////////
static void TestDutiesKept(void)
{
	CBusCrews	cCrews;
	CBusCrews	cRead;
	CFileBasic	cFile;
	size		ui;

	cCrews.Init();
	for (ui = 0; ui < 5; ui++)
	{
		cCrews.AddDuty((uint16)(ui * 7), (uint16)ui, (uint16)(ui * 3));
	}
	cFile.Init(MemoryFile());
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(cCrews.Write(&cFile));
	AssertTrue(cFile.Close());

	cRead.Init();
	AssertTrue(cFile.Open(EFM_Read));
	AssertTrue(cRead.Read(&cFile));
	AssertTrue(cFile.Close());
	cFile.Kill();
	AssertSize(5, cRead.NumDuties());
	for (ui = 0; ui < 5; ui++)
	{
		AssertInt((int32)(ui * 7), cRead.GetDuty(ui)->uiPost);
		AssertInt((int32)ui, cRead.GetDuty(ui)->uiLine);
		AssertInt((int32)(ui * 3), cRead.GetDuty(ui)->uiCall);
	}
	cRead.Kill();
	cCrews.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The city pays them.
//
//////////////////////////////////////////////////////////////////////////
static void TestDriversPaid(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	uint16					uiWho;
	int32					iBefore;
	size					ui;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 10 * 60, (size)CREWS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	uiWho = BEHAVIOUR_NONE;
	for (ui = 0; (uiWho == BEHAVIOUR_NONE) && (ui < pcPeople->GetCrews()->NumDuties()); ui++)
	{
		uiWho = pcPeople->GetWork()->Get(pcPeople->GetCrews()->GetDuty(ui)->uiPost)->uiWho;
	}
	AssertTrue(uiWho != BEHAVIOUR_NONE);
	iBefore = pcPeople->GetMoney()->GetCity()->iMoney;
	pcPeople->MoneyMoved(pcPeople->GetPerson(uiWho)->uiHousehold, uiWho, 90, MW_Employer);
	AssertInt(iBefore - 90, pcPeople->GetMoney()->GetCity()->iMoney);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBusCrews(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	TestDutiesKept();
	cCity.Init();
	MakeCity(&cCity, 8, 320, 320);
	TestChangeOver(&cCity);
	TestBusesAtNight(&cCity);
	TestDriversPaid(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

