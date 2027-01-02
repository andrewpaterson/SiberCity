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
#include "VehicleColours.h"
#include "CityTraffic.h"
#include "TrafficBuses.h"
#include "SavedItems.h"
#include "CityUnits.h"


#define BUS_ENDS				3		//Of a lane that a bus isn't put within.
#define BUS_STANDS				50		//Ticks at a stop.
#define BUS_STANDS_LONGER		90		//More, if the one before it has only just left.
#define BUS_JUST_LEFT			250
#define BUS_HELD_MOST			240		//The longest it stands while people get on.
#define BUS_HELD				8		//How long it waits for the next to.
#define BUS_TO_KERB				(TRAFFIC_CELL * 3 / 2)	//How far before a stop it begins to go to the kerb.
#define BUS_OUT_ENDS			6		//Game cells of a lane's ends that none's brought out within, so that whoever has leave to come into it has room.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::Init(CCityTraffic* pcTraffic)
{
	mpcTraffic = pcTraffic;
	mpcNetwork = pcTraffic->GetNetwork();
	mcRounds.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::Kill(void)
{
	mcRounds.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficBuses::Write(CFileWriter* pcFile) { return mcRounds.Write(pcFile); }
bool CTrafficBuses::Read(CFileReader* pcFile) { return mcRounds.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CBusRounds* CTrafficBuses::GetRounds(void) { return &mcRounds; }


//////////////////////////////////////////////////////////////////////////
//
// As far apart as each other along each line, both ways.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::Make(size uiMost)
{
	SCityVehicle*	psBus;
	uint16			uiLine;
	uint16			uiLane;
	size			ui;
	int32			iNext;		//How far it is to where the next one's to be, from the start of the lane.
	int32			iAlong;

	mcRounds.Make(mpcTraffic->GetCity(), mpcTraffic);
	for (uiLine = 0; uiLine < mcRounds.NumLines(); uiLine++)
	{
		iNext = mpcTraffic->GetRandom()->Next(0, BUSES_APART - 1) * TRAFFIC_CELL;
		for (ui = 0; ui < mcRounds.NumLanes(uiLine); ui++)
		{
			uiLane = mcRounds.GetLane(uiLine, ui);
			while (iNext < mpcNetwork->GetLane(uiLane)->iLength)
			{
				iAlong = Greater(BUS_ENDS * TRAFFIC_CELL, Lesser(iNext, mpcNetwork->GetLane(uiLane)->iLength - BUS_ENDS * TRAFFIC_CELL));
				if ((mpcTraffic->NumVehicles() < uiMost) && (mpcNetwork->GetLane(uiLane)->iLength > 2 * BUS_ENDS * TRAFFIC_CELL) && mpcTraffic->IsClearAt(uiLane, iAlong, VK_Bus))
				{
					psBus = mpcTraffic->NewVehicle();
					if (psBus == NULL)
					{
						return;
					}
					psBus->uiKind = VK_Bus;
					psBus->uiTrip = CITY_NONE;
					psBus->uiColour = PickVehicleColour(VK_Bus, uiLine / 2 * 37 % 100);
					psBus->iPace = gasVehicleKinds[VK_Bus].iPace;
					psBus->uiLine = uiLine;
					psBus->uiCallOnly = CITY_NONE;
					psBus->uiCall = mcRounds.FindCallAfter(uiLine, uiLane, iAlong);
					mpcTraffic->AddVehicle(psBus, uiLane, iAlong);
					psBus->iSpeed = 0;
					mpcTraffic->SetPlace(psBus);
				}
				iNext += BUSES_APART * TRAFFIC_CELL;
			}
			iNext -= mpcNetwork->GetLane(uiLane)->iLength;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bus that left the city by the end of its line, along it the other way.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::ComeBack(SCityVehicle* psBus)
{
	uint16	uiLane;

	if (psBus->uiService == SV_In)
	{
		return;
	}
	if (psBus->iStands > 0)
	{
		psBus->iStands--;
		return;
	}
	uiLane = mcRounds.GetLane(psBus->uiLine, 0);
	if (mpcTraffic->HasRoom(uiLane, gasVehicleKinds[VK_Bus].iLength))
	{
		psBus->uiCall = 0;
		mpcTraffic->AddVehicle(psBus, uiLane, -gasVehicleKinds[VK_Bus].iLength / 2);
		psBus->iSpeed = TRAFFIC_STREET_SPEED / 2;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The stop that's ahead of it on the lane it's on, NULL if there isn't one or it's going by it.
//
//////////////////////////////////////////////////////////////////////////
SBusCall* CTrafficBuses::GetNextCall(SCityVehicle* psVehicle)
{
	SBusCall*	psCall;

	if ((psVehicle->uiLine == CITY_NONE) || psVehicle->bCrossing || (psVehicle->uiCall == mcRounds.NumCalls(psVehicle->uiLine)) || IsPassedBy(psVehicle))
	{
		return NULL;
	}
	psCall = mcRounds.GetCall(psVehicle->uiLine, psVehicle->uiCall);
	return (psCall->uiLane == psVehicle->uiLane) ? psCall : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the call that it comes to next.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficBuses::IsPassedBy(SCityVehicle* psBus) { return (psBus->uiService == SV_Empty) && (psBus->uiCall != psBus->uiCallOnly); }


//////////////////////////////////////////////////////////////////////////
//
// One that's empty doesn't stand at those it has gone by.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::PassCalls(SCityVehicle* psBus)
{
	SBusCall*	psCall;

	while (!psBus->bCrossing && (psBus->uiCall < mcRounds.NumCalls(psBus->uiLine)) && IsPassedBy(psBus))
	{
		psCall = mcRounds.GetCall(psBus->uiLine, psBus->uiCall);
		if ((psCall->uiLane != psBus->uiLane) || (psBus->iAlong < psCall->iAlong))
		{
			return;
		}
		psBus->uiCall++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before anybody's in one.  From then on there are only those that are brought out.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::StoreAll(void)
{
	size	ui;

	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		if (mpcTraffic->IsBus(mpcTraffic->GetVehicle(ui)))
		{
			Store((uint16)ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that's in and has the colours of a line, whichever way along it.  CITY_NONE if they're all out.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficBuses::FindStored(uint16 uiLine)
{
	SCityVehicle*	psBus;
	size			ui;

	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psBus = mpcTraffic->GetVehicle(ui);
		if (mpcTraffic->IsBus(psBus) && (psBus->uiService == SV_In) && (psBus->uiLine / 2 == uiLine / 2))
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Onto one of its line's lanes, empty.  False if there's no room for it there.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficBuses::BringOut(uint16 uiBus, uint16 uiLine, uint16 uiLane, int32 iAlong)
{
	SCityVehicle*	psBus;

	psBus = mpcTraffic->GetVehicle(uiBus);
	psBus->iSpeed = 0;
	if ((iAlong < BUS_OUT_ENDS * TRAFFIC_CELL) || (iAlong > mpcNetwork->GetLane(uiLane)->iLength - BUS_OUT_ENDS * TRAFFIC_CELL) || !mpcTraffic->CanMoveOver(psBus, uiLane, iAlong))
	{
		return false;
	}
	psBus->uiLine = uiLine;
	psBus->uiCall = mcRounds.FindCallAfter(uiLine, uiLane, iAlong);
	psBus->uiService = SV_Empty;
	psBus->uiCallOnly = CITY_NONE;
	mpcTraffic->AddVehicle(psBus, uiLane, iAlong);
	mpcTraffic->SetPlace(psBus);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By the end of its line, from outside the city, empty.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::BringIn(uint16 uiBus, uint16 uiLine)
{
	SCityVehicle*	psBus;

	psBus = mpcTraffic->GetVehicle(uiBus);
	psBus->uiLine = uiLine;
	psBus->uiCall = 0;
	psBus->iStands = 0;
	psBus->uiService = SV_Empty;
	psBus->uiCallOnly = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's out of the city by the end of its line, or it could go from where it is with nothing left waiting for it.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficBuses::CanStore(uint16 uiBus)
{
	SCityVehicle*	psBus;

	psBus = mpcTraffic->GetVehicle(uiBus);
	return (psBus->uiLane == CITY_NONE) || (!psBus->bCrossing && !psBus->bLetIn && (psBus->uiLeaving == CITY_NONE) && (psBus->iStands == 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::Store(uint16 uiBus)
{
	SCityVehicle*	psBus;

	psBus = mpcTraffic->GetVehicle(uiBus);
	if (psBus->uiLane != CITY_NONE)
	{
		mpcTraffic->RemoveVehicle(psBus);
		psBus->uiLane = CITY_NONE;
	}
	psBus->iSpeed = 0;
	psBus->iStands = 0;
	psBus->uiService = SV_In;
	psBus->uiCallOnly = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// From where a line begins to one of its calls.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficBuses::GetFarAlong(uint16 uiLine, uint16 uiCall)
{
	SBusCall*	psCall;
	size		ui;
	int32		iFar;

	psCall = mcRounds.GetCall(uiLine, uiCall);
	iFar = psCall->iAlong;
	for (ui = 0; mcRounds.GetLane(uiLine, ui) != psCall->uiLane; ui++)
	{
		iFar += mpcNetwork->GetLane(mcRounds.GetLane(uiLine, ui))->iLength;
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// One way.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficBuses::GetLineLength(uint16 uiLine)
{
	size	ui;
	int32	iFar;

	iFar = 0;
	for (ui = 0; ui < mcRounds.NumLanes(uiLine); ui++)
	{
		iFar += mpcNetwork->GetLane(mcRounds.GetLane(uiLine, ui))->iLength;
	}
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// The bus that stands at one of a line's stops with its doors open, CITY_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficBuses::FindAt(uint16 uiLine, uint16 uiCall) { return mcRounds.GetCall(uiLine, uiCall)->uiBus; }


//////////////////////////////////////////////////////////////////////////
//
// Someone's still getting on or off.  It doesn't wait for ever.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::Hold(uint16 uiBus)
{
	SCityVehicle*	psBus;

	psBus = mpcTraffic->GetVehicle(uiBus);
	if ((psBus->iStands > 0) && (psBus->iStood < BUS_HELD_MOST))
	{
		psBus->iStands = Greater(psBus->iStands, BUS_HELD);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far to its lane's left it's to be as it comes to a stop: a little at first, and right at the kerb when it's there.  0 until then.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficBuses::GetAsideToCall(SCityVehicle* psBus, SBusCall* psCall)
{
	int32	iLeft;

	iLeft = Greater(psCall->iAlong - psBus->iAlong, 0);
	return (iLeft < BUS_TO_KERB) ? mpcTraffic->GetUrgent()->GetAsideToMakeWay(mpcNetwork->GetLane(psBus->uiLane)) * (BUS_TO_KERB - iLeft) / BUS_TO_KERB : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// No farther to the side than it goes along, as with anything else that moves over.  If it made way it's known to until it has gone on again,
// as whoever that was for may still be beside it.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::ComeToKerb(SCityVehicle* psBus, int32 iAside) { psBus->iAside = Lesser(Greater(psBus->iAside, iAside), psBus->iAside + psBus->iSpeed * 2 / 3); }


//////////////////////////////////////////////////////////////////////////
//
// One that comes soon after another waits, so that they don't go about in twos.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::ArriveAtStop(SCityVehicle* psBus)
{
	SBusCall*	psCall;

	psCall = mcRounds.GetCall(psBus->uiLine, psBus->uiCall);
	psCall->uiBus = mpcTraffic->GetIndex(psBus);
	psBus->iSpeed = 0;
	psBus->iStood = 0;
	psBus->iStands = BUS_STANDS + ((mpcTraffic->GetTick() - psCall->iLeft < BUS_JUST_LEFT) ? BUS_STANDS_LONGER : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficBuses::StandAtStop(SCityVehicle* psBus)
{
	SBusCall*	psCall;

	psBus->iSpeed = 0;
	psBus->iStood++;
	psBus->iStands--;
	if (psBus->iStands == 0)
	{
		psCall = mcRounds.GetCall(psBus->uiLine, psBus->uiCall);
		psCall->uiBus = CITY_NONE;
		psCall->iLeft = mpcTraffic->GetTick();
		psBus->uiCall++;
	}
}

