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
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "ProceduralLib/PersonTasks.h"
#include "BusCrews.h"
#include "CityBehaviour.h"
#include "CityRides.h"
#include "CityTraffic.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define CREW_TICKS			5		//Between looks at them all.
#define RELIEVED_EARLY		15		//Minutes before a driver's done that somebody else may take over,
#define SHIFT_LEAST			30		//and that anybody still takes one.
#define CALLS_NEAR			3		//A bus that's as few calls away as this is waited for.
#define BUS_FROM_LEAST		10		//Game cells before their stop that one from the depot comes onto the line,
#define BUS_FROM_MOST		120
#define BUS_FROM_STEP		2
#define BUS_CELLS_MINUTE	3		//That a bus goes in a minute, with its stops.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::Init(void)
{
	mpcPeople = NULL;
	memset(&msParts, 0, sizeof(SCityParts));
	masDuties.Init();
	masCrews.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::Kill(void)
{
	masCrews.Kill();
	masDuties.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBusCrews::WriteNow(CFileWriter* pcFile) { return WriteItems(pcFile, &masCrews); }
bool CBusCrews::ReadNow(CFileReader* pcFile) { return ReadItems(pcFile, &masCrews, UINT16_MAX); }


//////////////////////////////////////////////////////////////////////////
//
// Which bus everybody drives isn't kept: they're found one again by how long they've been at it (Start).
//
//////////////////////////////////////////////////////////////////////////
bool CBusCrews::Write(CFileWriter* pcFile) { return masDuties.Write(pcFile); }
bool CBusCrews::Read(CFileReader* pcFile) { return masDuties.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// Nobody drives anything yet.
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::Make(CCityBehaviour* pcPeople, const SCityParts* psParts)
{
	mpcPeople = pcPeople;
	msParts = *psParts;
	masCrews.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::AddDuty(uint16 uiPost, uint16 uiLine, uint16 uiCall)
{
	SBusDuty*	psDuty;

	psDuty = masDuties.Add();
	psDuty->uiPost = uiPost;
	psDuty->uiLine = uiLine;
	psDuty->uiCall = uiCall;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CBusCrews::NumDuties(void) const { return masDuties.NumElements(); }
SBusDuty* CBusCrews::GetDuty(size uiDuty) { return masDuties.Get(uiDuty); }
size CBusCrews::NumCrews(void) const { return masCrews.NumElements(); }
SBusCrew* CBusCrews::GetCrew(size uiVehicle) { return masCrews.Get(uiVehicle); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in the middle of a shift is out on the road already, as far along as they'd have got.
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::Start(void)
{
	SBusCrew	sCrew;
	uint16		uiWho;
	size		ui;

	if ((msParts.pcTraffic == NULL) || masDuties.IsEmpty())
	{
		return;
	}
	sCrew.uiDriver = BEHAVIOUR_NONE;
	sCrew.uiFor = BEHAVIOUR_NONE;
	for (ui = 0; ui < msParts.pcTraffic->NumVehicles(); ui++)
	{
		masCrews.Add(&sCrew);
	}
	msParts.pcTraffic->GetBuses()->StoreAll();
	for (ui = 0; ui < masDuties.NumElements(); ui++)
	{
		uiWho = mpcPeople->GetWork()->Get(masDuties.Get(ui)->uiPost)->uiWho;
		if ((uiWho != BEHAVIOUR_NONE) && IsWaiting(uiWho))
		{
			StartUnderWay(masDuties.Get(ui), uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the line, round and round it, or as near after that as there's room.
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::StartUnderWay(SBusDuty* psDuty, uint16 uiWho)
{
	uint16	uiBus;
	int32	iFar;
	int32	iTried;

	uiBus = msParts.pcTraffic->GetBuses()->FindStored(psDuty->uiLine);
	if (uiBus == CITY_NONE)
	{
		return;
	}
	iFar = msParts.pcTraffic->GetBuses()->GetFarAlong(psDuty->uiLine, psDuty->uiCall) + mpcPeople->GetMinutesAt(uiWho) * BUS_CELLS_MINUTE * TRAFFIC_CELL;
	for (iTried = 0; iTried < BUS_FROM_MOST; iTried += BUS_FROM_STEP)
	{
		if (PutAt(uiBus, psDuty->uiLine, iFar + iTried * TRAFFIC_CELL, false))
		{
			TakeOver(psDuty, uiWho, uiBus);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// After the traffic has moved, and before whoever's at a stop looks for what stands there.
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::Tick(void)
{
	uint16	uiWho;
	size	ui;

	if (masCrews.IsEmpty() || (mpcPeople->GetTicks() % CREW_TICKS != 0))
	{
		return;
	}
	for (ui = 0; ui < masCrews.NumElements(); ui++)
	{
		if ((msParts.pcTraffic->GetVehicle(ui)->uiLine != CITY_NONE) && (msParts.pcTraffic->GetVehicle(ui)->uiService != SV_In))
		{
			PassBus((uint16)ui);
		}
	}
	for (ui = 0; ui < masDuties.NumElements(); ui++)
	{
		uiWho = mpcPeople->GetWork()->Get(masDuties.Get(ui)->uiPost)->uiWho;
		if ((uiWho != BEHAVIOUR_NONE) && IsWaiting(uiWho))
		{
			SeeToDriver(masDuties.Get(ui), uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that's out.  Whoever drives it when their time's up does so until it's empty and nobody's looking, unless somebody's about to take over.
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::PassBus(uint16 uiBus)
{
	CCityTraffic*	pcTraffic;
	SCityVehicle*	psBus;
	SBusCrew*		psCrew;

	pcTraffic = msParts.pcTraffic;
	psBus = pcTraffic->GetVehicle(uiBus);
	psCrew = masCrews.Get(uiBus);
	if ((psCrew->uiDriver != BEHAVIOUR_NONE) && (mpcPeople->mcWalkers.GetRiding()->GetWheel(psCrew->uiDriver) != uiBus))
	{
		psCrew->uiDriver = BEHAVIOUR_NONE;		//Something else has become of them.
	}
	if ((psCrew->uiFor != BEHAVIOUR_NONE) && !IsWaiting(psCrew->uiFor))
	{
		psCrew->uiFor = BEHAVIOUR_NONE;
		psBus->uiCallOnly = CITY_NONE;
	}
	if ((psCrew->uiDriver != BEHAVIOUR_NONE) && (psBus->uiLane != CITY_NONE) && (psBus->iStands > 0))
	{
		mpcPeople->mcWalkers.GetRiding()->PassStop(psCrew->uiDriver, GetStopPlace(psBus->uiLine, psBus->uiCall));
	}
	if ((psCrew->uiDriver != BEHAVIOUR_NONE) && IsOnShift(psCrew->uiDriver, 0))
	{
		return;
	}
	psBus->uiService = (psBus->uiService == SV_Running) ? (uint8)SV_LastRun : psBus->uiService;
	if (psCrew->uiFor != BEHAVIOUR_NONE)
	{
		return;
	}
	if ((psBus->uiService == SV_LastRun) && (psBus->iStands == 0) && (msParts.pcRoutes->GetRides()->GetVehicles()->NumAboard(uiBus) == 0))
	{
		psBus->uiService = SV_Empty;
	}
	if ((psBus->uiService == SV_Empty) && StoreUnseen(uiBus))
	{
		LeaveWheel(uiBus);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's at their stop for one.
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::SeeToDriver(SBusDuty* psDuty, uint16 uiWho)
{
	uint16	uiBus;

	uiBus = msParts.pcTraffic->GetBuses()->FindAt(psDuty->uiLine, psDuty->uiCall);
	if ((uiBus != CITY_NONE) && ((masCrews.Get(uiBus)->uiDriver == BEHAVIOUR_NONE) || !IsOnShift(masCrews.Get(uiBus)->uiDriver, RELIEVED_EARLY)))
	{
		TakeOver(psDuty, uiWho, uiBus);
		msParts.pcTraffic->GetBuses()->Hold(uiBus);
		return;
	}
	if (FindBusFor(uiWho) != CITY_NONE)
	{
		return;
	}
	uiBus = FindDoneNear(psDuty);
	if (uiBus != CITY_NONE)
	{
		masCrews.Get(uiBus)->uiFor = uiWho;
		return;
	}
	SendFor(psDuty, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drove it until then gets off there.  If it was coming for somebody else who's there too, they've to have another.
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::TakeOver(SBusDuty* psDuty, uint16 uiWho, uint16 uiBus)
{
	uint16	uiOther;

	uiOther = FindBusFor(uiWho);
	if (uiOther != CITY_NONE)
	{
		masCrews.Get(uiOther)->uiFor = BEHAVIOUR_NONE;
		msParts.pcTraffic->GetVehicle(uiOther)->uiCallOnly = CITY_NONE;
	}
	LeaveWheel(uiBus);
	masCrews.Get(uiBus)->uiFor = BEHAVIOUR_NONE;
	masCrews.Get(uiBus)->uiDriver = uiWho;
	msParts.pcTraffic->GetVehicle(uiBus)->uiService = SV_Running;
	msParts.pcTraffic->GetVehicle(uiBus)->uiCallOnly = CITY_NONE;
	mpcPeople->mcWalkers.GetRiding()->TakeWheel(uiWho, uiBus, GetStopPlace(psDuty->uiLine, psDuty->uiCall));
}


//////////////////////////////////////////////////////////////////////////
//
// They're by the last stop that it stood at.
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::LeaveWheel(uint16 uiBus)
{
	SPlace	sAt;
	uint16	uiWho;

	uiWho = masCrews.Get(uiBus)->uiDriver;
	masCrews.Get(uiBus)->uiDriver = BEHAVIOUR_NONE;
	if ((uiWho == BEHAVIOUR_NONE) || (mpcPeople->mcWalkers.GetRiding()->GetWheel(uiWho) != uiBus))
	{
		return;
	}
	sAt = mpcPeople->mcWalkers.GetPlace(uiWho);
	mpcPeople->mcWalkers.Stop(uiWho);
	mpcPeople->SetPlace(uiWho, sAt);
}


//////////////////////////////////////////////////////////////////////////
//
// False if it has to go on for now, as somebody might be looking or it's in the middle of something.
//
//////////////////////////////////////////////////////////////////////////
bool CBusCrews::StoreUnseen(uint16 uiBus)
{
	SCityVehicle*	psBus;

	psBus = msParts.pcTraffic->GetVehicle(uiBus);
	if (!msParts.pcTraffic->GetBuses()->CanStore(uiBus) || ((psBus->uiLane != CITY_NONE) && mpcPeople->mcWalkers.IsShown(GetStreetPlace(SInt32Vec2(psBus->sPlace.x / TRAFFIC_CELL, psBus->sPlace.y / TRAFFIC_CELL)))))
	{
		return false;
	}
	msParts.pcTraffic->GetBuses()->Store(uiBus);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's coming for somebody, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBusCrews::FindBusFor(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masCrews.NumElements(); ui++)
	{
		if (masCrews.Get(ui)->uiFor == uiWho)
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A bus that's nearly at their stop, whose driver will be done by then and that nobody else waits for.  CITY_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBusCrews::FindDoneNear(SBusDuty* psDuty)
{
	SCityVehicle*	psBus;
	SBusCrew*		psCrew;
	size			ui;

	for (ui = 0; ui < masCrews.NumElements(); ui++)
	{
		psBus = msParts.pcTraffic->GetVehicle(ui);
		psCrew = masCrews.Get(ui);
		if ((psCrew->uiDriver != BEHAVIOUR_NONE) && (psCrew->uiFor == BEHAVIOUR_NONE) && (psBus->uiLine == psDuty->uiLine) && (psBus->uiLane != CITY_NONE) && (psBus->uiService != SV_Empty) &&
			(psBus->uiCall <= psDuty->uiCall) && (psBus->uiCall + CALLS_NEAR >= psDuty->uiCall) && !IsOnShift(psCrew->uiDriver, RELIEVED_EARLY))
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// One from the depot comes onto the line some way before their stop, where nobody sees it, or if there's nowhere like that by the end of the line.
// They've to wait if there's none left.
//
//////////////////////////////////////////////////////////////////////////
void CBusCrews::SendFor(SBusDuty* psDuty, uint16 uiWho)
{
	uint16	uiBus;
	int32	iFar;
	int32	iBack;
	bool	bOut;

	uiBus = msParts.pcTraffic->GetBuses()->FindStored(psDuty->uiLine);
	if (uiBus == CITY_NONE)
	{
		return;
	}
	iFar = msParts.pcTraffic->GetBuses()->GetFarAlong(psDuty->uiLine, psDuty->uiCall);
	bOut = false;
	for (iBack = BUS_FROM_LEAST; !bOut && (iBack < BUS_FROM_MOST) && (iBack * TRAFFIC_CELL < iFar); iBack += BUS_FROM_STEP)
	{
		bOut = PutAt(uiBus, psDuty->uiLine, iFar - iBack * TRAFFIC_CELL, true);
	}
	if (!bOut)
	{
		msParts.pcTraffic->GetBuses()->BringIn(uiBus, psDuty->uiLine);
	}
	msParts.pcTraffic->GetVehicle(uiBus)->uiCallOnly = psDuty->uiCall;
	masCrews.Get(uiBus)->uiFor = uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// So far along a line, and then back along it, and so on.  False if there's no room for it there, or it'd be seen.
//
//////////////////////////////////////////////////////////////////////////
bool CBusCrews::PutAt(uint16 uiBus, uint16 uiLine, int32 iFar, bool bUnseen)
{
	CCityTraffic*	pcTraffic;
	CBusRounds*		pcRounds;
	uint16			uiLane;
	size			ui;

	pcTraffic = msParts.pcTraffic;
	pcRounds = pcTraffic->GetBuses()->GetRounds();
	ui = 0;
	uiLane = pcRounds->GetLane(uiLine, ui);
	while (iFar >= pcTraffic->GetNetwork()->GetLane(uiLane)->iLength)
	{
		iFar -= pcTraffic->GetNetwork()->GetLane(uiLane)->iLength;
		ui++;
		if (ui == pcRounds->NumLanes(uiLine))
		{
			ui = 0;
			uiLine ^= 1;
		}
		uiLane = pcRounds->GetLane(uiLine, ui);
	}
	if (bUnseen && mpcPeople->mcWalkers.IsShown(GetStreetPlace(pcTraffic->GetNetwork()->GetLaneCell(uiLane, iFar))))
	{
		return false;
	}
	return pcTraffic->GetBuses()->BringOut(uiBus, uiLine, uiLane, iFar);
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody drives for, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SBusDuty* CBusCrews::FindDutyOf(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masDuties.NumElements(); ui++)
	{
		if (masDuties.Get(ui)->uiPost == mpcPeople->GetPerson(uiWho)->uiPost)
		{
			return masDuties.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they wait for one.  False for whoever doesn't drive a bus.
//
//////////////////////////////////////////////////////////////////////////
bool CBusCrews::FindStop(uint16 uiWho, SPlace* psDest)
{
	SBusDuty*	psDuty;

	psDuty = FindDutyOf(uiWho);
	if ((psDuty == NULL) || (msParts.pcTraffic == NULL))
	{
		return false;
	}
	*psDest = GetStopPlace(psDuty->uiLine, psDuty->uiCall);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPlace CBusCrews::GetStopPlace(uint16 uiLine, uint16 uiCall)
{
	CCityRides*	pcRides;

	pcRides = msParts.pcRoutes->GetRides();
	return GetStreetPlace(pcRides->GetStops()->Get(pcRides->FindStop(uiLine, uiCall))->asFeet[0]);
}


//////////////////////////////////////////////////////////////////////////
//
// At their stop with nothing to drive, once it's their time and while there's enough of it left to be worth it.
//
//////////////////////////////////////////////////////////////////////////
bool CBusCrews::IsWaiting(uint16 uiWho)
{
	const STaskStep*	psStep;

	if ((mpcPeople->GetTaskOf(uiWho) != PTA_DriveBus) || mpcPeople->IsGoing(uiWho) || (mpcPeople->mcWalkers.GetRiding()->GetWheel(uiWho) != CITY_NONE) || !IsOnShift(uiWho, 0) || !IsOnShift(uiWho, SHIFT_LEAST))
	{
		return false;
	}
	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	return (psStep != NULL) && (psStep->uiAct == TA_Do);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's to drive a bus, so many minutes from now.
//
//////////////////////////////////////////////////////////////////////////
bool CBusCrews::IsOnShift(uint16 uiWho, uint16 uiMinutes)
{
	uint16	uiPost;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	return (uiPost != BEHAVIOUR_NONE) && (mpcPeople->GetWork()->Get(uiPost)->uiTask == PTA_DriveBus) && mpcPeople->GetWork()->IsDue(uiWho, uiMinutes);
}

