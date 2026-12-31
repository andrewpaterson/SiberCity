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
#include "ProceduralLib/BehaviourStepper.h"
#include "BusShifts.h"
#include "CityHomes.h"
#include "CityNumbers.h"
#include "CityRides.h"
#include "CityTraffic.h"
#include "CityWalkers.h"
#include "HomeTables.h"
#include "CityUnits.h"


#define DRIVER_PEOPLE		28		//No more drivers than one for so many people, however far apart that leaves the buses.
#define DRIVERS_LEAST		4		//Of a line with one bus.
#define DEPOT_FAR			40		//Game cells from a depot to the stop that its drivers go to.
#define LINE_ENDS			2		//Calls at each end of a line that nobody takes over at.
#define SIGN_ON				10		//Minutes in the depot before they go to the stop.
#define DAYS_WORKED			5
#define BUS_SHIFTS			2		//In a day, of each bus.


//When whoever has one of a bus's shifts begins to drive and is done.
struct SShiftHours
{
	uint16	uiFrom;
	uint16	uiTo;
};


//Of every other bus, and of the ones between.
static const SShiftHours	gaasShiftHours[2][BUS_SHIFTS] =
{
	{{5 * 60, 13 * 60}, {13 * 60, 21 * 60}},
	{{5 * 60, 13 * 60}, {15 * 60 + 30, 23 * 60 + 30}},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusShifts::Init(void)
{
	memset(&msParts, 0, sizeof(SCityParts));
	masShifts.Init();
	masDepots.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusShifts::Kill(void)
{
	masDepots.Kill();
	masShifts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CBusShifts::NumShifts(void) const { return masShifts.NumElements(); }
SBusShift* CBusShifts::Get(size uiShift) { return masShifts.Get(uiShift); }


//////////////////////////////////////////////////////////////////////////
//
// Every line has a bus at least, and there are no shifts if the city has too few people for that.  Where each shift begins is for whoever finds somebody for it to choose.
//
//////////////////////////////////////////////////////////////////////////
void CBusShifts::Make(const SCityParts* psParts, size uiPeople)
{
	CBusRounds*	pcRounds;
	uint16		uiLine;
	int32		iCells;
	int32		iApart;

	msParts = *psParts;
	masShifts.ReInit();
	FindDepots();
	pcRounds = msParts.pcTraffic->GetBuses()->GetRounds();
	if (uiPeople < pcRounds->NumLines() / 2 * DRIVERS_LEAST * DRIVER_PEOPLE)
	{
		return;
	}
	iCells = 0;
	for (uiLine = 0; uiLine + 1u < pcRounds->NumLines(); uiLine = (uint16)(uiLine + 2))
	{
		iCells += GetLoop(uiLine) / TRAFFIC_CELL;
	}
	iApart = Greater(BUSES_APART, iCells * BUS_SHIFTS * DAYS_IN_WEEK / DAYS_WORKED * DRIVER_PEOPLE / Greater((int32)uiPeople, 1));
	for (uiLine = 0; uiLine + 1u < pcRounds->NumLines(); uiLine = (uint16)(uiLine + 2))
	{
		if ((pcRounds->NumCalls(uiLine) > 2 * LINE_ENDS) && (pcRounds->NumCalls((uint16)(uiLine + 1)) > 2 * LINE_ENDS))
		{
			AddLine(uiLine, Greater((GetLoop(uiLine) / TRAFFIC_CELL + iApart / 2) / iApart, 1));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusShifts::FindDepots(void)
{
	SHomeArea*	psArea;
	SBusDepot	sDepot;
	uint16		ui;

	masDepots.ReInit();
	for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		psArea = msParts.pcHomes->GetArea(ui);
		if ((psArea->uiKind == HK_Depot) && (psArea->uiSpots != 0))
		{
			sDepot.sPlace = msParts.pcHomes->GetSpot(psArea->uiFirstSpot)->sPlace;
			sDepot.sCell = msParts.pcWays->GetDoors()->GetStreetCell(sDepot.sPlace);
			masDepots.Add(&sDepot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There and back.
//
//////////////////////////////////////////////////////////////////////////
int32 CBusShifts::GetLoop(uint16 uiLine) { return msParts.pcTraffic->GetBuses()->GetLineLength(uiLine) + msParts.pcTraffic->GetBuses()->GetLineLength((uint16)(uiLine + 1)); }


//////////////////////////////////////////////////////////////////////////
//
// Of a line and its way back.  Seven drivers do for every five that have to be there each day.
//
//////////////////////////////////////////////////////////////////////////
void CBusShifts::AddLine(uint16 uiLine, int32 iBuses)
{
	int32	iOdd;
	int32	iOut;
	int32	iShift;
	int32	iDriver;

	for (iOdd = 0; iOdd < 2; iOdd++)
	{
		iOut = (iBuses + 1 - iOdd) / 2;
		for (iShift = 0; iShift < BUS_SHIFTS; iShift++)
		{
			for (iDriver = 0; iDriver < (iOut * DAYS_IN_WEEK + DAYS_WORKED - 1) / DAYS_WORKED; iDriver++)
			{
				AddDriver(uiLine, GetLoop(uiLine) / iBuses * (2 * (iDriver % iOut) + iOdd), iOdd * BUS_SHIFTS + iShift, iDriver);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each has the two days off after those of the driver before them.
//
//////////////////////////////////////////////////////////////////////////
void CBusShifts::AddDriver(uint16 uiLine, int32 iMiddle, int32 iShift, int32 iDriver)
{
	const SShiftHours*	psHours;
	SBusShift			sShift;
	int32				iOff;

	psHours = &gaasShiftHours[iShift / BUS_SHIFTS][iShift % BUS_SHIFTS];
	memset(&sShift, 0, sizeof(SBusShift));
	sShift.uiLine = uiLine;
	sShift.iMiddle = iMiddle;
	sShift.uiDrives = psHours->uiFrom;
	iOff = iDriver * (DAYS_IN_WEEK - DAYS_WORKED) % DAYS_IN_WEEK;
	sShift.sHours.uiFrom = psHours->uiFrom;
	sShift.sHours.uiTo = psHours->uiTo;
	sShift.sHours.uiDays = (uint8)(DAYS_ALL & ~((1 << iOff) | (1 << ((iOff + 1) % DAYS_IN_WEEK))));
	sShift.sHours.uiChance = TIMETABLE_CERTAIN;
	masShifts.Add(&sShift);
}


//////////////////////////////////////////////////////////////////////////
//
// Every stop of its line that it could begin at, the nearest to where it should first.  One that's near a depot comes twice: from there, and by itself.
//
//////////////////////////////////////////////////////////////////////////
void CBusShifts::FindChanges(size uiShift, CArrayTemplate<SBusChange>* pasDest)
{
	CBusRounds*	pcRounds;
	SBusShift*	psShift;
	SBusDepot*	psDepot;
	SBusChange	sChange;
	SBusChange	sDepot;
	SInt32Vec2	sStop;
	uint16		uiWay;
	int32		iCall;
	size		ui;

	pasDest->ReInit();
	pcRounds = msParts.pcTraffic->GetBuses()->GetRounds();
	psShift = Get(uiShift);
	for (uiWay = psShift->uiLine; uiWay < psShift->uiLine + 2; uiWay++)
	{
		for (iCall = LINE_ENDS; iCall < (int32)pcRounds->NumCalls(uiWay) - LINE_ENDS; iCall++)
		{
			sStop = msParts.pcRoutes->GetRides()->GetStops()->Get(pcRounds->GetCall(uiWay, (uint16)iCall)->uiStop)->asFeet[0];
			sChange.sPlace = GetStreetPlace(sStop);
			sChange.uiLine = uiWay;
			sChange.uiCall = (uint16)iCall;
			sChange.iFar = 0;
			for (ui = 0; (ui < pasDest->NumElements()) && (GetAway(psShift, pasDest->Get(ui)) <= GetAway(psShift, &sChange)); ui++)
			{
			}
			pasDest->InsertAt(&sChange, ui);
			psDepot = FindDepotNear(sStop);
			if (psDepot != NULL)
			{
				sDepot = sChange;
				sDepot.sPlace = psDepot->sPlace;
				sDepot.iFar = GetCellsApart(psDepot->sCell, sStop);
				pasDest->InsertAt(&sDepot, ui);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Round its line, whichever way's shorter.
//
//////////////////////////////////////////////////////////////////////////
int32 CBusShifts::GetAway(SBusShift* psShift, const SBusChange* psChange)
{
	int32	iAway;

	iAway = abs(msParts.pcTraffic->GetBuses()->GetFarAlong(psChange->uiLine, psChange->uiCall) + ((psChange->uiLine != psShift->uiLine) ? msParts.pcTraffic->GetBuses()->GetLineLength(psShift->uiLine) : 0) - psShift->iMiddle);
	return Lesser(iAway, GetLoop(psShift->uiLine) - iAway);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if they're all too far.
//
//////////////////////////////////////////////////////////////////////////
SBusDepot* CBusShifts::FindDepotNear(SInt32Vec2 sStop)
{
	SBusDepot*	psNearest;
	size		ui;

	psNearest = NULL;
	for (ui = 0; ui < masDepots.NumElements(); ui++)
	{
		if (GetCellsApart(masDepots.Get(ui)->sCell, sStop) <= ((psNearest != NULL) ? GetCellsApart(psNearest->sCell, sStop) : DEPOT_FAR))
		{
			psNearest = masDepots.Get(ui);
		}
	}
	return psNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// They sign on early enough to be at the stop when they begin to drive.
//
//////////////////////////////////////////////////////////////////////////
void CBusShifts::SetChange(size uiShift, const SBusChange* psChange)
{
	SBusShift*	psShift;

	psShift = Get(uiShift);
	psShift->sChange = *psChange;
	psShift->sHours.uiFrom = (uint16)(psShift->uiDrives - SIGN_ON - psChange->iFar * WALK_CELL_TICKS / TICKS_IN_MINUTE);
}

