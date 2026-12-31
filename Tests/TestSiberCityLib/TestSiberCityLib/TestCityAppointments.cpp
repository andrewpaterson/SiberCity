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
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define APPOINTMENTS_PEOPLE	2000
#define APPOINTMENTS_FROM	(4 * 60)	//Before any's made for the day, until it's too late for any.
#define APPOINTMENTS_TIME	(19 * 60)
#define APPOINTMENTS_FIRST	(12 * 60)
#define APPOINTMENTS_LAST	(20 * 60)


//What's counted of a day's.
struct SAppointmentsSeen
{
	int32	iMade;
	int32	iWrong;		//With somebody that they shouldn't be, or at a wrong time.
	int32	iMet;
	int32	iTogether;	//Of those, long enough to do them good.
	int32	iIn;		//Of those, went in somewhere.
	int32	iApart;		//Minutes that two who'd gone in weren't in the same shop.
	int32	iLate;		//Minutes that somebody was with a friend who was due at work.
};


//////////////////////////////////////////////////////////////////////////
//
// Both have work, live apart, have each other's and are to be free then, and out of doors there's room to stand where it is, that isn't on a crossing.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAppointmentRight(CCityBehaviour* pcPeople, uint16 uiWho)
{
	SAppointment*	psAppointment;
	SAppointment*	psOther;
	uint16			uiOther;
	int32			iAt;

	psAppointment = pcPeople->GetAppointments()->Get(uiWho);
	uiOther = psAppointment->uiWith;
	psOther = pcPeople->GetAppointments()->Get(uiOther);
	iAt = pcPeople->GetMinuteOfDay() + (int16)(psAppointment->uiAt - pcPeople->GetNow());
	return (psOther->uiWith == uiWho) && (psOther->uiAt == psAppointment->uiAt) && (psOther->sCell.x == psAppointment->sCell.x) && (psOther->sCell.y == psAppointment->sCell.y) && (iAt >= APPOINTMENTS_FIRST) && (iAt <= APPOINTMENTS_LAST) &&
		(pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (pcPeople->GetPerson(uiOther)->uiPost != BEHAVIOUR_NONE) && (pcPeople->GetPerson(uiWho)->uiHousehold != pcPeople->GetPerson(uiOther)->uiHousehold) &&
		((psAppointment->uiShop != BEHAVIOUR_NONE) || pcPeople->GetStanding()->CanStand(GetStreetPlace(psAppointment->sCell)));
}


//////////////////////////////////////////////////////////////////////////
//
// What's become of somebody's since a minute ago.
//
//////////////////////////////////////////////////////////////////////////
static void SeeAppointment(CCityBehaviour* pcPeople, uint16 uiWho, SAppointment* psBefore, SAppointmentsSeen* psSeen)
{
	SAppointment*	psAppointment;
	SAppointment*	psOther;

	psAppointment = pcPeople->GetAppointments()->Get(uiWho);
	if ((psAppointment->uiWith != BEHAVIOUR_NONE) && (psBefore->uiWith == BEHAVIOUR_NONE))
	{
		psSeen->iMade++;
		psSeen->iWrong += IsAppointmentRight(pcPeople, uiWho) ? 0 : 1;
	}
	psSeen->iMet += (psAppointment->bMet && !psBefore->bMet) ? 1 : 0;
	psSeen->iTogether += (psAppointment->bCounted && !psBefore->bCounted) ? 1 : 0;
	psSeen->iIn += (psAppointment->bIn && !psBefore->bIn) ? 1 : 0;
	if (psAppointment->bMet && pcPeople->GetAppointments()->HasMet(uiWho, psAppointment->uiWith))
	{
		psOther = pcPeople->GetAppointments()->Get(psAppointment->uiWith);
		psSeen->iApart += (psAppointment->bIn && psOther->bIn && (psOther->uiShop != psAppointment->uiShop)) ? 1 : 0;
		psSeen->iLate += pcPeople->GetWork()->IsDue(uiWho, 0) ? 1 : 0;
	}
	*psBefore = *psAppointment;
}


//////////////////////////////////////////////////////////////////////////
//
// Over a day some friends who both have work settle to meet.  Most of them do, at an hour when neither's due at work, and it's for long
// enough to do them good.  Some go in somewhere together.
//
//////////////////////////////////////////////////////////////////////////
static void TestAppointmentsKept(CCity* pcCity)
{
	Ptr<CCitySimulation>			pSimulation;
	CCityBehaviour*					pcPeople;
	CArrayTemplate<SAppointment>	asBefore;	//By person, a minute ago.
	SAppointment					sNone;
	SAppointmentsSeen				sSeen;
	uint16							uiWho;
	int32							iMinute;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, APPOINTMENTS_FROM, APPOINTMENTS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	sNone.Init();
	InitFilled(&asBefore, pcPeople->NumWhos(), sNone);
	memset(&sSeen, 0, sizeof(sSeen));
	for (iMinute = 0; iMinute < APPOINTMENTS_TIME; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			SeeAppointment(pcPeople, uiWho, asBefore.Get(uiWho), &sSeen);
		}
	}
	gcLogger.Info2(IntToString(sSeen.iMade / 2), " meetings settled, ", IntToString(sSeen.iWrong), " of them wrong.  ", IntToString(sSeen.iMet / 2), " met, ", IntToString(sSeen.iTogether / 2), " for long enough and ", IntToString(sSeen.iIn / 2), " went in somewhere.  ", NULL);
	gcLogger.Info2(IntToString(sSeen.iApart), " minutes in different places and ", IntToString(sSeen.iLate), " when they were due at work", NULL);
	AssertTrue(sSeen.iMade > 60);
	AssertInt(0, sSeen.iWrong);
	AssertTrue(sSeen.iMet * 2 > sSeen.iMade);
	AssertTrue(sSeen.iTogether * 4 > sSeen.iMet * 3);
	AssertTrue(sSeen.iIn > 10);
	AssertInt(0, sSeen.iApart);
	AssertTrue(sSeen.iLate < sSeen.iMet);

	asBefore.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityAppointments(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 5, 256, 256);
	TestAppointmentsKept(&cCity);
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}
