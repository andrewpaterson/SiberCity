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
#include <stdlib.h>
#include "BuildingCrossings.h"
#include "CityRoutes.h"
#include "CityUnits.h"


#define ROUTE_WORTH		40		//Fine cells shorter that a way has to be for a crossing to be gone over, or a fire escape down.
#define ROUTE_SEEN		24		//Game cells of the way from a wide door that are looked at, for where to go straight to.
#define ROUTE_LOST		0x20000000
#define ROUTE_RIDE_WORTH	200	//Ticks sooner that they have to be there for a bus to be waited for.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Init(void)
{
	mpcGrid = NULL;
	mpcPaths = NULL;
	mpcWays = NULL;
	mpcRides = NULL;
	masCrossings.Init();
	mauiSides.Init();
	masWay.Init();
	masOut.Init();
	masIn.Init();
	masFrom.Init();
	masTo.Init();
	mcEscapes.Init();
	mcDetours.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Kill(void)
{
	mcDetours.Kill();
	mcEscapes.Kill();
	masTo.Kill();
	masFrom.Kill();
	masIn.Kill();
	masOut.Kill();
	masWay.Kill();
	mauiSides.Kill();
	masCrossings.Kill();
	mpcWays = NULL;
	mpcRides = NULL;
	mpcPaths = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// All of them outlive it.  Without pcRides nobody goes by bus.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRides* pcRides)
{
	SRouteCrossing	sCrossing;
	ECitySide		eSide;
	size			ui;
	int32			iEnd;
	bool			bOpen;

	Kill();
	Init();
	mpcGrid = pcGrid;
	mpcPaths = pcPaths;
	mpcWays = pcWays;
	mpcRides = pcRides;
	mcEscapes.Make(pcGrid, pcWays, pcPaths);
	mcDetours.Make(pcWays);
	for (ui = 0; ui < pcRooms->NumCrossings(); ui++)
	{
		sCrossing.sCrossing = *pcRooms->GetCrossing(ui);
		bOpen = true;
		for (iEnd = 0; iEnd < 2; iEnd++)
		{
			eSide = (iEnd == 0) ? (ECitySide)sCrossing.sCrossing.uiSide : GetOppositeSide((ECitySide)sCrossing.sCrossing.uiSide);
			sCrossing.asPlaces[iEnd] = MakeCityPlace(GetBesideWall(sCrossing.sCrossing.asEnds[iEnd], eSide, -2), sCrossing.sCrossing.uiStorey);
			sCrossing.auiLots[iEnd] = pcWays->GetLotOf(sCrossing.asPlaces[iEnd]);
			bOpen = bOpen && (sCrossing.auiLots[iEnd] != CITY_NONE) && (pcWays->GetDoors()->GetDoorOf(sCrossing.asPlaces[iEnd]) != CITY_NONE) && pcWays->GetFloors()->CanStand(sCrossing.asPlaces[iEnd]);
		}
		if (bOpen)
		{
			FindThrough(pcRooms, &sCrossing);
			masCrossings.Add(&sCrossing);
		}
	}
	mauiSides.AddNum(masCrossings.NumElements() * pcPaths->GetSize()->x * pcPaths->GetSize()->y);
	mauiSides.Zero();
	for (ui = 0; ui < masCrossings.NumElements(); ui++)
	{
		FindSides(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCityRides* CCityRoutes::GetRides(void) { return mpcRides; }
size CCityRoutes::NumCrossings(void) const { return masCrossings.NumElements(); }
SRouteCrossing* CCityRoutes::GetCrossing(size uiCrossing) { return masCrossings.Get(uiCrossing); }


//////////////////////////////////////////////////////////////////////////
//
// The middle of one of a crossing's game cells, counted from its first end which is 0, on its floor in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityRoutes::GetSpotOver(size uiCrossing, int32 iAcross)
{
	SRoomCrossing*	psCrossing;
	SInt32Vec2		sStep;
	SInt32Vec3		sSpot;

	psCrossing = &masCrossings.Get(uiCrossing)->sCrossing;
	sStep = GetSideStep((ECitySide)psCrossing->uiSide);
	sSpot.x = ((psCrossing->asEnds[0].x + sStep.x * iAcross) * PATTERN_SIZE + PATTERN_SIZE / 2) * WALK_UNITS;
	sSpot.y = ((psCrossing->asEnds[0].y + sStep.y * iAcross) * PATTERN_SIZE + PATTERN_SIZE / 2) * WALK_UNITS;
	sSpot.z = GetCrossingFloor(mpcGrid, psCrossing, iAcross) * WALK_UNITS;
	return sSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of a game cell of a street.
//
//////////////////////////////////////////////////////////////////////////
SPlace GetStreetPlace(SInt32Vec2 sCell)
{
	return MakeCellPlace(sCell);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SRouteLeg* CCityRoutes::AddLeg(CArrayTemplate<SRouteLeg>* pasDest, ERouteLeg eKind, SPlace sFrom, SPlace sTo)
{
	SRouteLeg*	psLeg;

	psLeg = pasDest->Add();
	psLeg->uiKind = (uint8)eKind;
	psLeg->bBack = false;
	psLeg->uiCrossing = CITY_NONE;
	psLeg->uiLine = CITY_NONE;
	psLeg->uiCall = 0;
	psLeg->uiCallTo = 0;
	psLeg->sFrom = sFrom;
	psLeg->sTo = sTo;
	return psLeg;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddOver(CArrayTemplate<SRouteLeg>* pasDest, uint16 uiCrossing, bool bBack)
{
	SRouteCrossing*	psCrossing;

	psCrossing = masCrossings.Get(uiCrossing);
	AddLeg(pasDest, RL_Over, psCrossing->asPlaces[bBack ? 1 : 0], psCrossing->asPlaces[bBack ? 0 : 1]);
	pasDest->Tail()->bBack = bBack;
	pasDest->Tail()->uiCrossing = uiCrossing;
}
void CCityRoutes::AddClimb(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo) { AddLeg(pasDest, RL_Climb, sFrom, sTo); }
CFireEscapes* CCityRoutes::GetEscapes(void) { return &mcEscapes; }


//////////////////////////////////////////////////////////////////////////
//
// Along their storey to its door, and down it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddEscape(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, uint16 uiEscape)
{
	SPlace	sInside;

	sInside = mcEscapes.GetInside(uiEscape, GetPlaceStorey(sFrom));
	AddLeg(pasDest, RL_Indoors, sFrom, sInside);
	AddLeg(pasDest, RL_Escape, sInside, GetStreetPlace(mcEscapes.Get(uiEscape)->sStreet));
	pasDest->Tail()->uiCrossing = uiEscape;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's on their way out by the door, but can't get on, goes from there by a fire escape after all.  False if there's none for them, or they aren't
// on their way out.  They're to begin that leg again.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoutes::LeaveByEscape(CArrayTemplate<SRouteLeg>* pasLegs, size uiLeg, SPlace sFrom)
{
	CArrayTemplate<SRouteLeg>	asOut;
	uint16						uiEscape;

	if ((uiLeg + 1 >= pasLegs->NumElements()) || (pasLegs->Get(uiLeg)->uiKind != RL_Indoors) || (pasLegs->Get(uiLeg + 1)->uiKind != RL_Street))
	{
		return false;
	}
	uiEscape = mcEscapes.FindNearest(sFrom);
	if (uiEscape == CITY_NONE)
	{
		return false;
	}
	asOut.Init();
	AddEscape(&asOut, sFrom, uiEscape);
	pasLegs->Get(uiLeg + 1)->sFrom = GetStreetPlace(mcEscapes.Get(uiEscape)->sStreet);
	*pasLegs->Get(uiLeg) = *asOut.Get(0);
	pasLegs->InsertAt(asOut.Get(1), uiLeg + 1);
	asOut.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The stops to go from and to by bus or train where that's sooner than walking all of a way that takes so many ticks.  False if it isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoutes::FindRide(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalked, uint16* puiStop, uint16* puiStopTo)
{
	int32	iTicks;

	if ((mpcRides == NULL) || (GetCellsApart(sFrom, sTo) < ROUTE_RIDE_FAR))
	{
		return false;
	}
	iTicks = mpcRides->GetTicksNow(mpcRides->GetWays()->FindStops(sFrom, sTo, puiStop, puiStopTo));
	return (iTicks != INT32_MAX) && (*puiStop != *puiStopTo) && (iTicks < iWalked - ROUTE_RIDE_WORTH);
}


//////////////////////////////////////////////////////////////////////////
//
// To a stop, by bus or train and on from another.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddRides(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, uint16 uiStop, uint16 uiStopTo, bool bEscapes)
{
	SRideWay*	psWay;
	SRouteLeg*	psLeg;
	SPlace		sAt;
	SPlace		sNext;

	sAt = sFrom;
	while (uiStop != uiStopTo)
	{
		psWay = mpcRides->GetWays()->Get(uiStop, uiStopTo);
		if (psWay->uiLine != RIDE_ON_FOOT)
		{
			sNext = GetStreetPlace(mpcRides->GetStops()->GetFoot(uiStop));
			AddTrip(pasDest, sAt, sNext, true, bEscapes);
			sAt = sNext;
			sNext = GetStreetPlace(mpcRides->GetStops()->GetFoot(psWay->uiNext));
			psLeg = AddLeg(pasDest, RL_Ride, sAt, sNext);
			psLeg->uiLine = psWay->uiLine;
			psLeg->uiCall = mpcRides->FindCall(psWay->uiLine, uiStop);
			psLeg->uiCallTo = mpcRides->FindCall(psWay->uiLine, psWay->uiNext);
			sAt = sNext;
		}
		uiStop = psWay->uiNext;
	}
	AddTrip(pasDest, sAt, sTo, true, bEscapes);
}


//////////////////////////////////////////////////////////////////////////
//
// The parts of another trip after those that there are.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddTrip(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, bool bOnFoot, bool bEscapes)
{
	CArrayTemplate<SRouteLeg>	asLegs;

	asLegs.Init();
	Plan(&asLegs, sFrom, sTo, bOnFoot, WALK_CELL_TICKS, bEscapes);
	pasDest->InsertArrayAfterEnd(&asLegs);
	asLegs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// On foot to where they get in, and on foot again from where they get out.  What they drive, and from where to where, is left to be filled in, in the leg that
// it returns.
//
//////////////////////////////////////////////////////////////////////////
size CCityRoutes::PlanDrive(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, SInt32Vec2 sGetIn, SInt32Vec2 sGetOut, bool bEscapes)
{
	size	uiDrive;

	pasDest->ReInit();
	AddTrip(pasDest, sFrom, GetStreetPlace(sGetIn), true, bEscapes);
	uiDrive = pasDest->NumElements();
	AddLeg(pasDest, RL_Drive, GetStreetPlace(sGetIn), GetStreetPlace(sGetOut));
	AddTrip(pasDest, GetStreetPlace(sGetOut), sTo, true, false);
	return uiDrive;
}


//////////////////////////////////////////////////////////////////////////
//
// What's after a leg is a new trip from where it ends, as that's somewhere else than it was to be.  The legs may be moved to make room.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::PlanRest(CArrayTemplate<SRouteLeg>* pasLegs, size uiLeg, SPlace sTo, bool bOnFoot)
{
	pasLegs->RemoveRange(uiLeg + 1, pasLegs->NumElements());
	AddTrip(pasLegs, pasLegs->Tail()->sTo, sTo, bOnFoot, false);
}


//////////////////////////////////////////////////////////////////////////
//
// From a place in the building it goes from to just inside the one it goes to, by the way that's walked.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetFarOver(uint16 uiCrossing, bool bBack, SPlace sFrom)
{
	SRouteCrossing*	psCrossing;
	int32			iFar;

	psCrossing = masCrossings.Get(uiCrossing);
	iFar = mcDetours.GetWalked(sFrom, psCrossing->asPlaces[bBack ? 1 : 0]);
	return (iFar != DETOUR_NO_WAY) ? iFar + GetCrossingWidth(&psCrossing->sCrossing) * PATTERN_SIZE : DETOUR_NO_WAY;
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone is who has just come in by a door.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityRoutes::GetInside(uint16 uiDoor) { return MakeCityPlace(mpcWays->GetDoors()->Get(uiDoor)->sInside, 0); }


//////////////////////////////////////////////////////////////////////////
//
// How someone who's somewhere can be out on a street: as they are if they're out already, or else by the doors of that part of their building, and over its
// crossings by those of another.  Going in is the same the other way about.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::FindEnds(CArrayTemplate<SRouteEnd>* pasEnds, SPlace sPlace, bool bEscapes)
{
	SRouteCrossing*	psCrossing;
	SRouteEnd*		psEnd;
	size			ui;
	uint16			uiLot;
	uint16			uiEscape;
	SPlace			sNear;
	int32			iFrom;

	pasEnds->ReInit();
	if (mpcWays->GetDoors()->GetDoorOf(sPlace) == CITY_NONE)
	{
		AddEnd(pasEnds, CITY_NONE, false, 0, true)->sStreet = GetPlaceCell(sPlace);
		return;
	}
	AddDoors(pasEnds, sPlace, 0, CITY_NONE, false);
	uiLot = mpcWays->GetLotOf(sPlace);
	for (ui = 0; ui < masCrossings.NumElements(); ui++)
	{
		psCrossing = masCrossings.Get(ui);
		for (iFrom = 0; iFrom < 2; iFrom++)
		{
			if (psCrossing->auiLots[iFrom] == uiLot)
			{
				sNear = psCrossing->asPlaces[iFrom];
				AddDoors(pasEnds, psCrossing->asPlaces[1 - iFrom], mcDetours.GetLeast(sPlace, sNear) + GetCrossingWidth(&psCrossing->sCrossing) * PATTERN_SIZE + ROUTE_WORTH, (uint16)ui, iFrom == 1);
			}
		}
	}
	uiEscape = bEscapes ? mcEscapes.FindNearest(sPlace) : (uint16)CITY_NONE;
	if (uiEscape != CITY_NONE)
	{
		psEnd = AddEnd(pasEnds, CITY_NONE, false, mcEscapes.GetFar(uiEscape, sPlace) + ROUTE_WORTH, true);
		psEnd->uiEscape = uiEscape;
		psEnd->sInside = mcEscapes.GetInside(uiEscape, GetPlaceStorey(sPlace));
		psEnd->sStreet = mcEscapes.Get(uiEscape)->sStreet;
	}
	if (IsOneDoor(pasEnds))
	{
		for (ui = 0; ui < pasEnds->NumElements(); ui++)
		{
			pasEnds->Get(ui)->bWalked = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is indoors doesn't matter then, as it's as much longer to anywhere along it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoutes::IsOneDoor(CArrayTemplate<SRouteEnd>* pasEnds)
{
	size	ui;

	for (ui = 0; ui < pasEnds->NumElements(); ui++)
	{
		if ((pasEnds->Get(ui)->uiDoor != pasEnds->Get(0)->uiDoor) || (pasEnds->Get(ui)->uiCrossing != CITY_NONE) || (pasEnds->Get(ui)->uiEscape != CITY_NONE))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By each door of the part of a building that a place is in, and each place along it, if it's iBefore further than from there.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddDoors(CArrayTemplate<SRouteEnd>* pasEnds, SPlace sPlace, int32 iBefore, uint16 uiCrossing, bool bBack)
{
	SStreetDoor*	psDoor;
	uint16			uiPart;
	size			ui;
	int32			iAlong;

	uiPart = mpcWays->GetDoors()->Get(mpcWays->GetDoors()->GetDoorOf(sPlace))->uiPart;
	for (ui = uiPart; (ui < mpcWays->GetDoors()->NumDoors()) && mpcWays->IsSameLot(GetInside((uint16)ui), sPlace); ui++)
	{
		psDoor = mpcWays->GetDoors()->Get(ui);
		for (iAlong = -(int32)psDoor->uiBefore; (psDoor->uiPart == uiPart) && (iAlong <= (int32)psDoor->uiAfter); iAlong++)
		{
			SetDoor(AddEnd(pasEnds, uiCrossing, bBack, iBefore + mcDetours.GetLeastTo(sPlace, (uint16)ui, iAlong), false), (uint16)ui, iAlong);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SRouteEnd* CCityRoutes::AddEnd(CArrayTemplate<SRouteEnd>* pasEnds, uint16 uiCrossing, bool bBack, int32 iFar, bool bWalked)
{
	SRouteEnd*	psEnd;

	psEnd = pasEnds->Add();
	psEnd->uiDoor = CITY_NONE;
	psEnd->uiCrossing = uiCrossing;
	psEnd->bBack = bBack;
	psEnd->uiEscape = CITY_NONE;
	psEnd->iFar = iFar;
	psEnd->bWalked = bWalked;
	return psEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// Through a door so far along it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::SetDoor(SRouteEnd* psEnd, uint16 uiDoor, int32 iAlong)
{
	SStreetDoor*	psDoor;

	psDoor = mpcWays->GetDoors()->Get(uiDoor);
	psEnd->uiDoor = uiDoor;
	psEnd->sInside = MakeCityPlace(psDoor->GetInside(iAlong), 0);
	psEnd->sStreet = psDoor->GetOutside(iAlong);
}


//////////////////////////////////////////////////////////////////////////
//
// By the way that's walked indoors, for an end and every other that's along the same door and come to the same way.  False if it was already.  Those that there's
// no way to are taken out, and if that's all of them it's by the door that their room's got to by.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoutes::Measure(CArrayTemplate<SRouteEnd>* pasEnds, size uiEnd, SPlace sPlace)
{
	SRouteCrossing*	psCrossing;
	SRouteEnd*		psEnd;
	SRouteEnd		sEnd;
	SPlace			sNear;
	size			ui;
	int32			iLonger;
	int32			iOver;

	sEnd = *pasEnds->Get(uiEnd);
	if (sEnd.bWalked)
	{
		return false;
	}
	iOver = 0;
	sNear = sPlace;
	if (sEnd.uiCrossing != CITY_NONE)
	{
		psCrossing = masCrossings.Get(sEnd.uiCrossing);
		sNear = psCrossing->asPlaces[sEnd.bBack ? 0 : 1];
		iOver = GetFarOver(sEnd.uiCrossing, sEnd.bBack, sPlace);
		iOver -= (iOver != DETOUR_NO_WAY) ? mcDetours.GetLeast(sPlace, psCrossing->asPlaces[sEnd.bBack ? 1 : 0]) + GetCrossingWidth(&psCrossing->sCrossing) * PATTERN_SIZE : 0;
	}
	iLonger = (iOver != DETOUR_NO_WAY) ? mcDetours.GetLonger(sNear, sEnd.uiDoor) : DETOUR_NO_WAY;
	for (ui = pasEnds->NumElements(); ui > 0; ui--)
	{
		psEnd = pasEnds->Get(ui - 1);
		if ((psEnd->uiDoor != sEnd.uiDoor) || (psEnd->uiCrossing != sEnd.uiCrossing) || (psEnd->bBack != sEnd.bBack))
		{
			continue;
		}
		if (iLonger == DETOUR_NO_WAY)
		{
			pasEnds->RemoveAt(ui - 1);
			continue;
		}
		psEnd->iFar += iOver + iLonger;
		psEnd->bWalked = true;
	}
	if (pasEnds->IsEmpty())
	{
		SetDoor(AddEnd(pasEnds, CITY_NONE, false, mpcWays->GetFarByStair(sPlace, GetInside(mpcWays->GetDoors()->GetDoorOf(sPlace))), true), mpcWays->GetDoors()->GetDoorOf(sPlace), 0);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Which way out of masOut and which way in of masIn are the least far together, with the way along the streets between them left in masWay.  Returns how far that is,
// or ROUTE_LOST with the first of each if there's no way.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindShortest(SPlace sFrom, SPlace sTo, SRouteEnd** ppsOut, SRouteEnd** ppsIn)
{
	size	uiOut;
	size	uiIn;
	bool	bFound;
	bool	bMeasured;

	do
	{
		uiOut = 0;
		uiIn = 0;
		FindStreets(&masOut, &masFrom);
		FindStreets(&masIn, &masTo);
		bFound = mpcPaths->FindWayBetween(&masWay, &masFrom, &masTo, &uiOut, &uiIn);
		bMeasured = Measure(&masOut, uiOut, sFrom);
		bMeasured = Measure(&masIn, uiIn, sTo) || bMeasured;
	}
	while (bMeasured);
	*ppsOut = masOut.Get(uiOut);
	*ppsIn = masIn.Get(uiIn);
	if (!bFound)
	{
		masWay.ReInit();
		return ROUTE_LOST;
	}
	return mpcPaths->GetFoundFar();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::FindStreets(CArrayTemplate<SRouteEnd>* pasEnds, CArrayTemplate<SWayEnd>* pasDest)
{
	SWayEnd*	psDest;
	size		ui;

	pasDest->ReInit();
	for (ui = 0; ui < pasEnds->NumElements(); ui++)
	{
		psDest = pasDest->Add();
		psDest->sCell = pasEnds->Get(ui)->sStreet;
		psDest->iFar = pasEnds->Get(ui)->iFar;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A crossing between the buildings that two places are in, that gets there by the least.  How far that is, or ROUTE_LOST if there's none.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindOver(SPlace sFrom, SPlace sTo, uint16* puiCrossing, bool* pbBack)
{
	SRouteCrossing*	psCrossing;
	size			ui;
	uint16			uiFrom;
	uint16			uiTo;
	int32			iLeast;
	int32			iFar;
	int32			iEnd;

	uiFrom = mpcWays->GetLotOf(sFrom);
	uiTo = mpcWays->GetLotOf(sTo);
	iLeast = ROUTE_LOST;
	for (ui = 0; (ui < masCrossings.NumElements()) && (uiFrom != CITY_NONE) && (uiTo != CITY_NONE); ui++)
	{
		psCrossing = masCrossings.Get(ui);
		for (iEnd = 0; iEnd < 2; iEnd++)
		{
			if ((psCrossing->auiLots[iEnd] == uiFrom) && (psCrossing->auiLots[1 - iEnd] == uiTo))
			{
				iFar = GetFarOver((uint16)ui, iEnd == 1, sFrom) + mcDetours.GetWalked(psCrossing->asPlaces[1 - iEnd], sTo);
				if (iFar < iLeast)
				{
					iLeast = iFar;
					*puiCrossing = (uint16)ui;
					*pbBack = iEnd == 1;
				}
			}
		}
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// Indoors to a crossing and then over it.  Returns where that ends.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityRoutes::AddWayOver(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, uint16 uiCrossing, bool bBack)
{
	AddLeg(pasDest, RL_Indoors, sFrom, masCrossings.Get(uiCrossing)->asPlaces[bBack ? 1 : 0]);
	AddOver(pasDest, uiCrossing, bBack);
	return pasDest->Tail()->sTo;
}


//////////////////////////////////////////////////////////////////////////
//
// The parts of a trip that are before the street and after it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddWayOut(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SRouteEnd* psOut)
{
	if (psOut->uiCrossing != CITY_NONE)
	{
		sFrom = AddWayOver(pasDest, sFrom, psOut->uiCrossing, psOut->bBack);
	}
	if (psOut->uiEscape != CITY_NONE)
	{
		AddEscape(pasDest, sFrom, psOut->uiEscape);
	}
	else if (psOut->uiDoor != CITY_NONE)
	{
		AddLeg(pasDest, RL_Indoors, sFrom, psOut->sInside);
	}
}
void CCityRoutes::AddWayIn(CArrayTemplate<SRouteLeg>* pasDest, SRouteEnd* psIn, SPlace sTo)
{
	SPlace	sAt;

	sAt = psIn->sInside;
	if (psIn->uiCrossing != CITY_NONE)
	{
		sAt = AddWayOver(pasDest, sAt, psIn->uiCrossing, !psIn->bBack);		//It was found from the place to the street, and is gone over the other way.
	}
	if (psIn->uiDoor != CITY_NONE)
	{
		AddLeg(pasDest, RL_Indoors, sAt, sTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Goes through a wide door where the line from inside to the way along the street crosses it, instead of straight out to the pavement and then along that.  The way
// is masWay, and sPlace is where they are inside or the end of the crossing that they go over.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::GoStraight(SRouteEnd* psEnd, SPlace sPlace, bool bOut)
{
	SStreetDoor*	psDoor;

	psDoor = (psEnd->uiDoor != CITY_NONE) ? mpcWays->GetDoors()->Get(psEnd->uiDoor) : NULL;
	if ((psDoor == NULL) || (psDoor->uiBefore + psDoor->uiAfter == 0) || masWay.IsEmpty())
	{
		return;
	}
	if (psEnd->uiCrossing != CITY_NONE)
	{
		sPlace = masCrossings.Get(psEnd->uiCrossing)->asPlaces[psEnd->bBack ? 0 : 1];
	}
	SetDoor(psEnd, psEnd->uiDoor, FindOnLine(psDoor, mpcWays->GetGroundFine(sPlace), FindSeen(psEnd, bOut)));
}


//////////////////////////////////////////////////////////////////////////
//
// The farthest of the way that can be seen from just outside a wide door.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityRoutes::FindSeen(SRouteEnd* psEnd, bool bOut)
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sFrom;
	SInt32Vec2	sSeen;
	SInt32Vec2	sOut;
	size		ui;
	bool		bBeside;		//It's still along the edge that the door's in, where what's on the pavement is walked round.

	sMiddle.Init(PATTERN_SIZE / 2, PATTERN_SIZE / 2);
	sFrom = GetWalkFine(mpcPaths->GetRoom()->GetSpot(psEnd->sStreet, sMiddle));
	sSeen = sFrom;
	for (ui = 1; (ui < masWay.NumElements()) && (ui <= ROUTE_SEEN); ui++)
	{
		sOut = *masWay.Get(bOut ? ui : masWay.NumElements() - 1 - ui);
		if (mpcPaths->GetRoom()->IsRoad(sOut.x, sOut.y))
		{
			break;
		}
		bBeside = abs(IsAlongX(mpcWays->GetDoors()->Get(psEnd->uiDoor)->uiSide) ? sOut.x - psEnd->sStreet.x : sOut.y - psEnd->sStreet.y) <= 1;
		sOut = GetWalkFine(mpcPaths->GetRoom()->GetSpot(sOut, sMiddle));
		if (!bBeside && !mpcPaths->GetRoom()->IsStraight(sFrom, sOut))
		{
			break;
		}
		sSeen = sOut;
	}
	return sSeen;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the line crosses it between two fine cells, one on each side, or as near to that as it's wide.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindOnLine(SStreetDoor* psDoor, SInt32Vec2 sFine, SInt32Vec2 sSeen)
{
	SInt32Vec2	sIn;
	int32		iAlong;
	int32		iBest;
	int32		iFar;
	int32		iLeast;

	iBest = 0;
	iLeast = INT32_MAX;
	for (iAlong = -(int32)psDoor->uiBefore; iAlong <= (int32)psDoor->uiAfter; iAlong++)
	{
		sIn = psDoor->GetInside(iAlong);
		iFar = GetLineFar(sFine, sIn) + GetLineFar(sIn, sSeen);
		if (iFar < iLeast)
		{
			iLeast = iFar;
			iBest = iAlong;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Which doors somebody who only wants to be over the road goes in and out by for a crossing, and what it spares them.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::FindThrough(CCityRooms* pcRooms, SRouteCrossing* psCrossing)
{
	int32	iFar;
	int32	iEnd;

	psCrossing->iThrough = GetCrossingWidth(&psCrossing->sCrossing) * PATTERN_SIZE;
	psCrossing->iSaved = 0;
	for (iEnd = 0; iEnd < 2; iEnd++)
	{
		iFar = FindPublicDoor(pcRooms, psCrossing->asPlaces[iEnd], &psCrossing->auiDoors[iEnd]);
		psCrossing->iThrough += iFar;
		if (iFar == ROUTE_LOST)
		{
			psCrossing->auiDoors[0] = CITY_NONE;
			psCrossing->auiDoors[1] = CITY_NONE;
			return;
		}
	}
	iFar = GetWayFar(mpcWays->GetDoors()->Get(psCrossing->auiDoors[0])->sOutside, mpcWays->GetDoors()->Get(psCrossing->auiDoors[1])->sOutside);
	psCrossing->iSaved = (iFar != ROUTE_LOST) ? iFar - psCrossing->iThrough : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest door to the street that there's a way to from there which is everybody's, and how far that is.  ROUTE_LOST if there's none, as in a school or
// a police station.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindPublicDoor(CCityRooms* pcRooms, SPlace sPlace, uint16* puiDoor)
{
	uint16	uiPart;
	size	ui;
	int32	iFar;
	int32	iLeast;

	*puiDoor = CITY_NONE;
	iLeast = ROUTE_LOST;
	if (!IsPassedThrough(mpcPaths->GetLayout()->GetLots()->Get(mpcWays->GetLotOf(sPlace))->eUse))
	{
		return ROUTE_LOST;
	}
	uiPart = mpcWays->GetDoors()->Get(mpcWays->GetDoors()->GetDoorOf(sPlace))->uiPart;
	for (ui = uiPart; (ui < mpcWays->GetDoors()->NumDoors()) && mpcWays->IsSameLot(GetInside((uint16)ui), sPlace); ui++)
	{
		iFar = (mpcWays->GetDoors()->Get(ui)->uiPart == uiPart) ? GetPublicFar(pcRooms, GetInside((uint16)ui), sPlace) : ROUTE_LOST;
		if (iFar < iLeast)
		{
			iLeast = iFar;
			*puiDoor = (uint16)ui;
		}
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsForPassing(uint8 uiRoomKind)
{
	switch (uiRoomKind)
	{
	case RK_None:
	case RK_Core:
	case RK_Corridor:
	case RK_Lobby:
	case RK_Reception:
	case RK_Passage:
	case RK_Market:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is from one place in a building to another by the way that's gone, in fine cells, with the stairs or the lift.  ROUTE_LOST if it's through any
// room that isn't there to be walked through.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetPublicFar(CCityRooms* pcRooms, SPlace sFrom, SPlace sTo)
{
	CArrayTemplate<SIndoorStep>	asSteps;
	SIndoorStep*				psStep;
	SInt32Vec2					sAt;
	size						ui;
	int32						iFar;
	int32						iAway;
	int32						i;

	asSteps.Init();
	iFar = mpcWays->FindWay(&asSteps, sFrom, sTo) ? mpcWays->GetFarByStair(sFrom, sTo) - GetCellsApart(GetPlaceFine(sFrom), GetPlaceFine(sTo)) : ROUTE_LOST;
	sAt = GetPlaceFine(sFrom);
	for (ui = 0; (ui < asSteps.NumElements()) && (iFar != ROUTE_LOST); ui++)
	{
		psStep = asSteps.Get(ui);
		iAway = Greater(GetCellsApart(sAt, psStep->sPlace), 1);
		for (i = 1; (i <= iAway) && (iFar != ROUTE_LOST); i++)
		{
			if (!IsForPassing(pcRooms->GetKind((sAt.x + (psStep->sPlace.x - sAt.x) * i / iAway) >> PATTERN_SHIFT, (sAt.y + (psStep->sPlace.y - sAt.y) * i / iAway) >> PATTERN_SHIFT, psStep->iStorey)))
			{
				iFar = ROUTE_LOST;
			}
		}
		iFar += (iFar != ROUTE_LOST) ? GetCellsApart(sAt, psStep->sPlace) : 0;
		sAt = psStep->sPlace;
	}
	asSteps.Kill();
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Along the streets, in fine cells.  ROUTE_LOST if there's no way.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetWayFar(SInt32Vec2 sFrom, SInt32Vec2 sTo) { return mpcPaths->FindWay(&masWay, sFrom, sTo) ? mpcPaths->GetFoundFar() : ROUTE_LOST; }


//////////////////////////////////////////////////////////////////////////
//
// What going from one game cell of the streets to another over a crossing can't be shorter than, without looking for the way.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetLeastThrough(SRouteCrossing* psCrossing, bool bBack, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	return (GetLineFar(sFrom, mpcWays->GetDoors()->Get(psCrossing->auiDoors[bBack ? 1 : 0])->sOutside) + GetLineFar(mpcWays->GetDoors()->Get(psCrossing->auiDoors[bBack ? 0 : 1])->sOutside, sTo)) * PATTERN_SIZE / LINE_PARTS + psCrossing->iThrough + ROUTE_WORTH;
}


//////////////////////////////////////////////////////////////////////////
//
// Marks which of the streets' game cells are on which side of a crossing: on a side are those that are nearer to its door through there from the door on the
// other side than along the streets.  Nobody's spared anything by it but between one of the one side and one of the other.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::FindSides(size uiCrossing)
{
	CArrayTemplate<uint16>	auiFar;
	SRouteCrossing*			psCrossing;
	SInt32Vec2				sCell;
	size					uiCell;
	size					uiCells;
	int32					iThrough;
	int32					iOne;
	int32					iOther;
	int32					iSide;

	psCrossing = masCrossings.Get(uiCrossing);
	if (psCrossing->iSaved <= ROUTE_WORTH)
	{
		return;
	}
	uiCells = (size)mpcPaths->GetSize()->x * mpcPaths->GetSize()->y;
	iThrough = psCrossing->iThrough / PATTERN_SIZE;
	auiFar.Init();
	auiFar.AddNum(uiCells);
	for (iSide = 0; iSide < 2; iSide++)
	{
		mpcPaths->GetMeasures()->Measure(mpcWays->GetDoors()->Get(psCrossing->auiDoors[iSide])->sOutside);
		for (uiCell = 0; uiCell < uiCells; uiCell++)
		{
			sCell.Init((int32)(uiCell % mpcPaths->GetSize()->x), (int32)(uiCell / mpcPaths->GetSize()->x));
			iOne = *auiFar.Get(uiCell);
			iOther = mpcPaths->GetMeasures()->GetMeasured(sCell);
			if (iSide == 0)
			{
				*auiFar.Get(uiCell) = (uint16)iOther;
			}
			else if ((iOne != FOOT_FAR_NONE) && (iOther != FOOT_FAR_NONE) && (abs(iOne - iOther) > iThrough))
			{
				*mauiSides.Get(uiCrossing * uiCells + uiCell) = (uint8)((iOne < iOther) ? 1 : 2);
			}
		}
	}
	auiFar.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a crossing's sides a game cell is on, 1 or 2, or 0 if it's on neither.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetSideOf(size uiCrossing, SInt32Vec2 sCell) { return *mauiSides.Get(uiCrossing * mpcPaths->GetSize()->x * mpcPaths->GetSize()->y + mpcPaths->GetIndex(sCell.x, sCell.y)); }


//////////////////////////////////////////////////////////////////////////
//
// Goes through two buildings and over what's between them instead of along the street that's the last part of a trip, if that's shorter.  The ways are
// only looked for where it could be.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoutes::GoThrough(CArrayTemplate<SRouteLeg>* pasDest)
{
	SRouteCrossing*	psCrossing;
	SStreetDoor*	psIn;
	SStreetDoor*	psOut;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;
	SPlace			sAt;
	size			uiBest;
	size			ui;
	bool			bBest;
	int32			iSide;
	int32			iFar;
	int32			iLeast;

	sFrom = GetPlaceCell(pasDest->Tail()->sFrom);
	sTo = GetPlaceCell(pasDest->Tail()->sTo);
	uiBest = 0;
	bBest = false;
	iLeast = ROUTE_LOST;
	for (ui = 0; ui < masCrossings.NumElements(); ui++)
	{
		iSide = GetSideOf(ui, sFrom);
		if ((iSide == 0) || (GetSideOf(ui, sTo) != 3 - iSide))
		{
			continue;
		}
		iFar = GetLeastThrough(masCrossings.Get(ui), iSide == 2, sFrom, sTo);
		if (iFar < iLeast)
		{
			iLeast = iFar;
			uiBest = ui;
			bBest = iSide == 2;
		}
	}
	iFar = (iLeast != ROUTE_LOST) ? GetWayFar(sFrom, sTo) : ROUTE_LOST;
	if ((iFar == ROUTE_LOST) || (iLeast >= iFar))
	{
		return false;
	}
	psCrossing = masCrossings.Get(uiBest);
	psIn = mpcWays->GetDoors()->Get(psCrossing->auiDoors[bBest ? 1 : 0]);
	psOut = mpcWays->GetDoors()->Get(psCrossing->auiDoors[bBest ? 0 : 1]);
	if (GetWayFar(sFrom, psIn->sOutside) + psCrossing->iThrough + ROUTE_WORTH + GetWayFar(psOut->sOutside, sTo) >= iFar)
	{
		return false;
	}
	pasDest->RemoveAt(pasDest->NumElements() - 1);
	AddLeg(pasDest, RL_Street, GetStreetPlace(sFrom), GetStreetPlace(psIn->sOutside));
	sAt = AddWayOver(pasDest, MakeCityPlace(psIn->sInside, 0), (uint16)uiBest, bBest);
	AddLeg(pasDest, RL_Indoors, sAt, MakeCityPlace(psOut->sInside, 0));
	AddLeg(pasDest, RL_Street, GetStreetPlace(psOut->sOutside), GetStreetPlace(sTo));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The parts of a trip, in order, for somebody who's so long over each game cell.  Without any bus or train if it's to be on foot.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Plan(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, bool bOnFoot, int32 iCellTicks, bool bEscapes)
{
	SRouteEnd*	psOut;
	SRouteEnd*	psIn;
	SPlace		sAt;
	uint16		uiCrossing;
	uint16		uiStop;
	uint16		uiStopTo;
	bool		bBack;
	int32		iOver;
	int32		iFar;

	pasDest->ReInit();
	if (mpcWays->IsSamePart(sFrom, sTo))
	{
		AddLeg(pasDest, RL_Indoors, sFrom, sTo);
		return;
	}
	FindEnds(&masOut, sFrom, bEscapes);
	FindEnds(&masIn, sTo, false);
	iOver = ((masOut.Get(0)->uiDoor != CITY_NONE) && (masIn.Get(0)->uiDoor != CITY_NONE)) ? FindOver(sFrom, sTo, &uiCrossing, &bBack) : ROUTE_LOST;
	iFar = FindShortest(sFrom, sTo, &psOut, &psIn);
	if ((iOver != ROUTE_LOST) && (iOver <= iFar))
	{
		sAt = AddWayOver(pasDest, sFrom, uiCrossing, bBack);
		AddLeg(pasDest, RL_Indoors, sAt, sTo);
		return;
	}
	if (!bOnFoot && FindRide(psOut->sStreet, psIn->sStreet, (iFar != ROUTE_LOST) ? (int32)masWay.NumElements() * iCellTicks : INT32_MAX, &uiStop, &uiStopTo))
	{
		AddRides(pasDest, sFrom, sTo, uiStop, uiStopTo, bEscapes);
		return;
	}

	GoStraight(psOut, sFrom, true);
	GoStraight(psIn, sTo, false);
	AddWayOut(pasDest, sFrom, psOut);
	AddLeg(pasDest, RL_Street, GetStreetPlace(psOut->sStreet), GetStreetPlace(psIn->sStreet));
	GoThrough(pasDest);
	AddWayIn(pasDest, psIn, sTo);
}

