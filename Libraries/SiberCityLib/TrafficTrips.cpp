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
#include "City.h"
#include "CitySides.h"
#include "CityTraffic.h"
#include "ParkingPlaces.h"
#include "TrafficSpeeds.h"
#include "VehicleColours.h"
#include "CityUnits.h"


#define TRIP_TURNS_WIDE			(TRAFFIC_CELL * 3 / 4)	//Past the middle of its way off the road that it needs, to turn in.
#define TRIP_LET_IN				500			//Ticks that it waits at the side of a road, and then whoever comes along lets it in.
#define TRIP_SPEED			64		//Off the road, a tick,
#define TRIP_BACK_SPEED		36		//and backwards.
#define TRIP_QUICKEN		2
#define TRIP_BRAKE			4
#define TRIP_BACKS_NEAR		(8 * TRAFFIC_CELL)	//From where it stops to back in, for whoever's behind to know of it.
#define TRIP_ASK_EARLY		600		//How far from where it turns in a vehicle has its way in kept for it.
#define TRIP_HOLDS			(5 * TRAFFIC_CELL)	//How far before its way in it waits for that, so that whoever's coming out has room.
#define TRIP_ASKED			3		//Ticks until it knows who's on that.
#define TRIP_IN_TURN		200		//Ticks longer that another has stood for the same way out, for it to go first,
#define TRIP_IN_TURN_LONG	1200	//and for it to go before one that's coming in.
#define TRIP_WAITS_MOST		400		//Ticks that it stands in the road for that before it drives round again.
#define TRIP_AWAY			200		//Ticks that it's out of the city, to come back by the road's other side.
#define TRIP_MARK_EVERY		(TRAFFIC_CELL / 2)
#define TRIP_MARK_WIDE		200		//From its middle to each side,
#define TRIP_MARK_LONG		400		//and to its nose and its tail.
#define TRIP_SPOT_CELLS		4		//Game cells looked at around a place.
#define TRIP_MARKED_MOST	(3 * TRIP_SPOT_CELLS)
#define TRIP_BEHIND			(TRAFFIC_CELL * 5 / 4)	//What it's so far past isn't kept for it.
#define TRIP_PEOPLE_NEAR	(TRAFFIC_CELL * 3 / 4)

#define DRIVEN_KEPT			0x7f	//How many of a vehicle's marks are on a game cell,
#define DRIVEN_HELD			0x80	//and whether anybody may step into it.


//////////////////////////////////////////////////////////////////////////
//
// Room for those that go from one place to another.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AddTrips(void)
{
	SCityVehicle*	psVehicle;
	SCityTrip*		psTrip;
	size			ui;

	mauiDriven.AddNum(mauiCrossings.NumElements());
	mauiDriven.Zero();
	if (mpcCity->GetGrid()->GetParking()->IsEmpty())
	{
		return;
	}
	muiFirstTrip = masVehicles.NumElements();
	for (ui = 0; ui < TRAFFIC_TRIPS_MOST; ui++)
	{
		psTrip = masTrips.Add();
		memset(psTrip, 0, sizeof(SCityTrip));
		psVehicle = masVehicles.Add();
		memset(psVehicle, 0, sizeof(SCityVehicle));
		psVehicle->uiLane = CITY_NONE;
		psVehicle->uiNext = CITY_NONE;
		psVehicle->uiAhead = CITY_NONE;
		psVehicle->uiBehind = CITY_NONE;
		psVehicle->uiLeaving = CITY_NONE;
		psVehicle->uiLine = CITY_NONE;
		psVehicle->uiTrip = (uint16)ui;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CDriveWays* CCityTraffic::GetDriveWays(void) { return &mcDriveWays; }
size CCityTraffic::NumTrips(void) const { return masTrips.NumElements(); }
SCityTrip* CCityTraffic::GetTrip(uint16 uiVehicle) { return masTrips.Get(masVehicles.Get(uiVehicle)->uiTrip); }
bool CCityTraffic::IsThere(uint16 uiVehicle) { return (GetTrip(uiVehicle)->uiState == TS_There) || (GetTrip(uiVehicle)->uiState == TS_Standing); }
bool CCityTraffic::IsStanding(const SCityVehicle* psVehicle) { return (psVehicle->uiTrip != CITY_NONE) && ((masTrips.Get(psVehicle->uiTrip)->uiState == TS_Standing) || (masTrips.Get(psVehicle->uiTrip)->uiState == TS_SettingOff)); }
bool CCityTraffic::IsStandingIn(uint16 uiPlace) { return mcDriveWays.GetEnd(uiPlace)->bInRoad && (FindStanding(uiPlace) != NULL); }
void CCityTraffic::EndTrip(uint16 uiVehicle) { GetTrip(uiVehicle)->uiState = TS_None; }
bool CCityTraffic::IsOnLastLane(SCityVehicle* psVehicle) { return (psVehicle->uiTrip != CITY_NONE) && (masTrips.Get(psVehicle->uiTrip)->auiLanes[masTrips.Get(psVehicle->uiTrip)->uiAt + 1] == CITY_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a vehicle's on its way through a game cell off the road, and if it's crossing the pavement there so that nobody steps out
// before it.  They're asked by those who walk, on many threads.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsDriven(SInt32Vec2 sCell) { return !mauiDriven.IsEmpty() && mpcCity->GetLayout()->IsInside(sCell.x, sCell.y) && (*mauiDriven.Get(mpcCity->GetLayout()->GetCellIndex(sCell.x, sCell.y)) != 0); }
bool CCityTraffic::IsHeld(SInt32Vec2 sCell) { return IsDriven(sCell) && ((*mauiDriven.Get(mpcCity->GetLayout()->GetCellIndex(sCell.x, sCell.y)) & DRIVEN_HELD) != 0); }


//////////////////////////////////////////////////////////////////////////
//
// Something that stands in one place to park is to be driven to another, that's free until it's there.  Returns the number of the
// vehicle that drives there, or CITY_NONE if there's no way or too many are on their way already.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTraffic::SetOff(uint8 uiKind, uint8 uiColour, uint16 uiFrom, uint16 uiTo)
{
	SParkingPlace*	psPlace;
	SCityVehicle*	psVehicle;
	SCityTrip*		psTrip;
	SDriveEnd*		psEnd;
	SInt32Vec3		sMiddle;
	SInt32Vec2		sStep;
	size			ui;

	if (IsStandingIn(uiFrom))
	{
		return SetOffInRoad(uiColour, uiFrom, uiTo);
	}
	for (ui = 0; (ui < masTrips.NumElements()) && (masTrips.Get(ui)->uiState != TS_None); ui++)
	{
	}
	if ((ui == masTrips.NumElements()) || (uiFrom == uiTo) || !mcDriveWays.IsReached(uiFrom) || !mcDriveWays.IsReached(uiTo))
	{
		return CITY_NONE;
	}
	psTrip = masTrips.Get(ui);
	psVehicle = masVehicles.Get(muiFirstTrip + ui);
	psEnd = mcDriveWays.GetEnd(uiFrom);
	memset(psTrip, 0, sizeof(SCityTrip));
	if (mcDriveWays.FindRoute(psEnd->uiLane, psEnd->iAlong, uiTo, psTrip->auiLanes) == INT32_MAX)
	{
		return CITY_NONE;
	}
	psTrip->uiFrom = uiFrom;
	psTrip->uiTo = uiTo;
	psTrip->uiState = TS_ComingOut;
	if (psEnd->bKerb)
	{
		//Its way's only where it stands, and the way it points.
		psPlace = mpcCity->GetGrid()->GetParking()->Get(uiFrom);
		sMiddle = GetParkedMiddle(mpcCity->GetGrid(), psPlace);
		sStep = GetSideStep((ECitySide)psPlace->uiFacing);
		psTrip->sWay.iPoints = 2;
		psTrip->sWay.asPoints[0].Init(sMiddle.x, sMiddle.y);
		psTrip->sWay.asPoints[1].Init(sMiddle.x + sStep.x, sMiddle.y + sStep.y);
	}
	else
	{
		mcDriveWays.FindWayOut(uiFrom, &psTrip->sWay);
	}

	psVehicle->uiKind = uiKind;
	SetPace(psVehicle, uiColour);
	psVehicle->iSpeed = 0;
	psVehicle->iWaited = 0;
	psVehicle->iAside = 0;
	psVehicle->bMakesWay = false;
	psVehicle->bCrossing = false;
	psVehicle->bLetIn = false;
	psVehicle->uiWeaves = PW_None;
	psVehicle->uiLetBefore = 0;
	psVehicle->uiLane = CITY_NONE;
	psVehicle->uiLeaving = CITY_NONE;
	psVehicle->bOffRoad = true;
	SetPlace(psVehicle);
	return GetIndex(psVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// One that stands in the road is to go to another place from there.  It's still in its lane, with the same number.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTraffic::SetOffInRoad(uint8 uiColour, uint16 uiFrom, uint16 uiTo)
{
	SCityVehicle*	psVehicle;
	SCityTrip*		psTrip;
	uint16			auiLanes[DRIVE_LANES_MOST];

	psVehicle = FindStanding(uiFrom);
	if ((psVehicle == NULL) || (uiFrom == uiTo) || !mcDriveWays.IsReached(uiTo) || (mcDriveWays.FindRoute(psVehicle->uiLane, psVehicle->iAlong, uiTo, auiLanes) == INT32_MAX))
	{
		return CITY_NONE;
	}
	psTrip = masTrips.Get(psVehicle->uiTrip);
	memcpy(psTrip->auiLanes, auiLanes, sizeof(auiLanes));
	psTrip->uiFrom = uiFrom;
	psTrip->uiTo = uiTo;
	psTrip->uiAt = 0;
	psTrip->iWaited = 0;
	psTrip->iGone = 0;
	psTrip->uiState = TS_SettingOff;
	SetPace(psVehicle, uiColour);
	return GetIndex(psVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// What stands in the road in a place, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCityVehicle* CCityTraffic::FindStanding(uint16 uiPlace)
{
	size	ui;

	for (ui = 0; ui < masTrips.NumElements(); ui++)
	{
		if ((masTrips.Get(ui)->uiState == TS_Standing) && (masTrips.Get(ui)->uiTo == uiPlace))
		{
			return masVehicles.Get(muiFirstTrip + ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// It isn't there any more, without having been seen to drive off.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::TakeAway(uint16 uiPlace)
{
	SCityVehicle*	psVehicle;

	psVehicle = FindStanding(uiPlace);
	if (psVehicle != NULL)
	{
		RemoveVehicle(psVehicle);
		StopThere(psVehicle, masTrips.Get(psVehicle->uiTrip));
		EndTrip(GetIndex(psVehicle));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As fast as others of its kind, or faster if it has its lights on.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::SetPace(SCityVehicle* psVehicle, uint8 uiColour)
{
	psVehicle->uiColour = uiColour;
	psVehicle->bFlees = false;
	psVehicle->iPace = gasVehicleKinds[psVehicle->uiKind].iPace;
	psVehicle->iPace = (HasBeacons(psVehicle->uiKind) && (uiColour != BEACON_OUT)) ? psVehicle->iPace * URGENT_PACE / 100 : psVehicle->iPace;
}


//////////////////////////////////////////////////////////////////////////
//
// It has the police after it, and stops for no light.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::DriveAway(uint16 uiVehicle)
{
	SCityVehicle*	psVehicle;

	psVehicle = GetVehicle(uiVehicle);
	if (!psVehicle->bFlees)
	{
		psVehicle->bFlees = true;
		psVehicle->iPace = psVehicle->iPace * URGENT_PACE / 100;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::DriveTrip(SCityVehicle* psVehicle)
{
	SCityTrip*	psTrip;

	psTrip = masTrips.Get(psVehicle->uiTrip);
	switch (psTrip->uiState)
	{
	case TS_ComingOut:
		ComeOut(psVehicle, psTrip);
		return;
	case TS_OnRoad:
		if (psVehicle->uiLane == CITY_NONE)
		{
			ComeBackIn(psVehicle, psTrip);
			return;
		}
		if (psVehicle->uiWeaves == PW_Past)
		{
			Weave(psVehicle);
			return;
		}
		Drive(psVehicle);
		if ((psVehicle->uiWeaves == PW_Back) && IsOnLastLane(psVehicle) && (psVehicle->iSpeed == 0) && !psVehicle->bCrossing && (GetTripStop(psVehicle, psTrip) - psVehicle->iAlong <= WEAVE_BACK_BY) && IsBesideLine(psVehicle))
		{
			psTrip->iWaited++;
			if (psTrip->iWaited > WEAVE_WAITS_MOST)
			{
				DriveRound(psVehicle, psTrip);		//The queue beside it leaves it no gap to come in by.
			}
		}
		if (IsOnLastLane(psVehicle))
		{
			AskToGoIn(psVehicle, psTrip);
		}
		if (psTrip->uiState == TS_OnRoad)
		{
			MoveOn(psVehicle);
			if (CanWeave(psVehicle))
			{
				StartWeaving(psVehicle);
			}
		}
		return;
	case TS_GoingIn:
		GoIn(psVehicle, psTrip);
		return;
	case TS_SettingOff:
		LeaveKerb(psVehicle, psTrip);
		return;
	default:
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It left the city by the end of a road, and comes back by the next lane of its route.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::ComeBackIn(SCityVehicle* psVehicle, SCityTrip* psTrip)
{
	psTrip->iWaited++;
	if ((psTrip->iWaited > TRIP_AWAY) && HasRoom(psVehicle->uiNext, gasVehicleKinds[psVehicle->uiKind].iLength))
	{
		psTrip->iWaited = 0;
		AddVehicle(psVehicle, psVehicle->uiNext, -gasVehicleKinds[psVehicle->uiKind].iLength / 2);
		psVehicle->iSpeed = TRAFFIC_STREET_SPEED / 2;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells that it drives through between two places of its way, from side to side.  Every one's visited as often as it's near to
// a place that's looked at, always the same.
//
//////////////////////////////////////////////////////////////////////////
static size GetMarked(SInt32Vec2 sPlace, SInt32Vec2* pasCells)
{
	int32	i;

	for (i = 0; i < TRIP_SPOT_CELLS; i++)
	{
		pasCells[i].Init((sPlace.x + (((i & 1) != 0) ? TRIP_MARK_WIDE : -TRIP_MARK_WIDE)) / TRAFFIC_CELL, (sPlace.y + (((i & 2) != 0) ? TRIP_MARK_WIDE : -TRIP_MARK_WIDE)) / TRAFFIC_CELL);
	}
	return TRIP_SPOT_CELLS;
}


//////////////////////////////////////////////////////////////////////////
//
// And those that its nose and its tail are over there, so that nothing else comes by as it swings round.
//
//////////////////////////////////////////////////////////////////////////
static size GetMarkedLong(SInt32Vec2 sPlace, SInt32Vec2 sHeading, SInt32Vec2* pasCells)
{
	SInt32Vec2	sEnd;
	size		uiCells;
	int32		iLong;

	uiCells = GetMarked(sPlace, pasCells);
	iLong = GetSquareRoot(sHeading.x * sHeading.x + sHeading.y * sHeading.y);
	if (iLong != 0)
	{
		sEnd.Init(sHeading.x * TRIP_MARK_LONG / iLong, sHeading.y * TRIP_MARK_LONG / iLong);
		uiCells += GetMarked(SInt32Vec2(sPlace.x + sEnd.x, sPlace.y + sEnd.y), &pasCells[uiCells]);
		uiCells += GetMarked(SInt32Vec2(sPlace.x - sEnd.x, sPlace.y - sEnd.y), &pasCells[uiCells]);
	}
	return uiCells;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::MarkWay(SDriveWay* psWay, int32 iFrom, int32 iTo, bool bKept)
{
	SInt32Vec2	asCells[TRIP_MARKED_MOST];
	SInt32Vec2	sPlace;
	SInt32Vec2	sHeading;
	size		ui;
	uint8*		puiDriven;
	int32		iAt;

	for (iAt = iFrom; iAt < iTo; iAt += TRIP_MARK_EVERY)
	{
		mcDriveWays.GetSpot(psWay, iAt, &sPlace, &sHeading);
		for (ui = GetMarkedLong(sPlace, sHeading, asCells); ui > 0; ui--)
		{
			if (mpcCity->GetLayout()->IsInside(asCells[ui - 1].x, asCells[ui - 1].y) && (mpcCity->GetLayout()->GetGround(asCells[ui - 1].x, asCells[ui - 1].y) > CG_Street))
			{
				puiDriven = mauiDriven.Get(mpcCity->GetLayout()->GetCellIndex(asCells[ui - 1].x, asCells[ui - 1].y));
				*puiDriven = (uint8)(*puiDriven + (bKept ? 1 : -1));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing else is on its way through any of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsWayFree(SDriveWay* psWay)
{
	SInt32Vec2	asCells[TRIP_MARKED_MOST];
	SInt32Vec2	sPlace;
	SInt32Vec2	sHeading;
	size		ui;
	int32		iAt;

	for (iAt = 0; iAt < psWay->iLength; iAt += TRIP_MARK_EVERY)
	{
		mcDriveWays.GetSpot(psWay, iAt, &sPlace, &sHeading);
		for (ui = GetMarkedLong(sPlace, sHeading, asCells); ui > 0; ui--)
		{
			if (IsDriven(asCells[ui - 1]))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody steps onto the pavement that it goes over, or everybody may again.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::HoldPeople(SDriveWay* psWay, bool bHeld)
{
	SInt32Vec2	asCells[TRIP_SPOT_CELLS];
	SInt32Vec2	sPlace;
	SInt32Vec2	sHeading;
	size		ui;
	uint8*		puiDriven;
	int32		iAt;

	for (iAt = 0; iAt < psWay->iLength; iAt += TRIP_MARK_EVERY)
	{
		mcDriveWays.GetSpot(psWay, iAt, &sPlace, &sHeading);
		for (ui = GetMarked(sPlace, asCells); ui > 0; ui--)
		{
			if (mpcCity->GetLayout()->IsInside(asCells[ui - 1].x, asCells[ui - 1].y) && (mpcCity->GetLayout()->GetGround(asCells[ui - 1].x, asCells[ui - 1].y) == CG_Pavement))
			{
				puiDriven = mauiDriven.Get(mpcCity->GetLayout()->GetCellIndex(asCells[ui - 1].x, asCells[ui - 1].y));
				*puiDriven = (uint8)(bHeld ? (*puiDriven | DRIVEN_HELD) : (*puiDriven & DRIVEN_KEPT));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's somebody on the pavement that it goes over, of those that the traffic's been told of.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsAnybodyOn(SDriveWay* psWay)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sHeading;
	size		ui;
	int32		iAt;

	for (iAt = 0; !masInRoad.IsEmpty() && (iAt < psWay->iLength); iAt += TRIP_MARK_EVERY)
	{
		mcDriveWays.GetSpot(psWay, iAt, &sPlace, &sHeading);
		if (mpcCity->GetLayout()->GetGround(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL) != CG_Pavement)
		{
			continue;
		}
		for (ui = 0; ui < masInRoad.NumElements(); ui++)
		{
			if ((abs(masInRoad.Get(ui)->x - sPlace.x) < TRIP_PEOPLE_NEAR) && (abs(masInRoad.Get(ui)->y - sPlace.y) < TRIP_PEOPLE_NEAR))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// So far along its way off the road as it gets in a tick, and no further than iStop.  Where it turns round to go backwards it stands
// first.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::Roll(SCityVehicle* psVehicle, SCityTrip* psTrip, int32 iStop)
{
	SDriveWay*	psWay;
	int32		iRoom;
	int32		iMost;
	int32		iSpeed;
	int32		iCleared;
	bool		bBack;

	psWay = &psTrip->sWay;
	bBack = (psWay->iBack < psWay->iBackEnd) && (psTrip->iGone >= psWay->iBack);
	iStop = (!bBack && (psWay->iBack < psWay->iBackEnd)) ? Lesser(iStop, psWay->iBack) : iStop;
	iRoom = Greater(iStop - psTrip->iGone, 0);
	iRoom = masInRoad.IsEmpty() ? iRoom : Lesser(iRoom, GetRoomToPeople(psVehicle));
	iMost = Lesser(bBack ? TRIP_BACK_SPEED : TRIP_SPEED, GetSquareRoot(2 * TRIP_BRAKE * Lesser(iRoom, TRAFFIC_CELL * 4)));
	iSpeed = Lesser(Lesser(psVehicle->iSpeed + TRIP_QUICKEN, Greater(iMost, 1)), iRoom);
	psVehicle->bSlows = iSpeed < psVehicle->iSpeed;
	psVehicle->iSpeed = iSpeed;
	psTrip->iGone += psVehicle->iSpeed;
	if (psTrip->bMarked)
	{
		iCleared = (psTrip->iGone - TRIP_BEHIND) / TRIP_MARK_EVERY * TRIP_MARK_EVERY;
		if (iCleared > psTrip->iCleared)
		{
			MarkWay(psWay, psTrip->iCleared, iCleared, false);
			psTrip->iCleared = iCleared;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever comes along the lane stops for one that has waited long, so that it isn't there until there's a gap by chance.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::WaitToComeOut(SCityTrip* psTrip)
{
	SDriveEnd*		psEnd;
	STrafficLane*	psLane;

	psTrip->iWaited++;
	if (psTrip->iWaited > TRIP_LET_IN)
	{
		psEnd = mcDriveWays.GetEnd(psTrip->uiFrom);
		psLane = masLanes.Get(psEnd->uiLane);
		psLane->iLetIn = Lesser(psLane->iLetIn, psEnd->iAlong);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another has stood for so much longer where it was parked, and comes out at the same place on the road.  Whoever happened to ask as
// the way was clear would always go first otherwise.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::HasWaitedLonger(SCityTrip* psTrip, uint16 uiPlace, int32 iMore)
{
	SCityTrip*	psOther;
	SDriveEnd*	psEnd;
	SDriveEnd*	psOut;
	size		ui;

	psEnd = mcDriveWays.GetEnd(uiPlace);
	for (ui = 0; ui < masTrips.NumElements(); ui++)
	{
		psOther = masTrips.Get(ui);
		if ((psOther->uiState != TS_ComingOut) || psOther->bMarked || (psOther->iWaited <= psTrip->iWaited + iMore))
		{
			continue;
		}
		psOut = mcDriveWays.GetEnd(psOther->uiFrom);
		if (!psOut->bKerb && (psOut->uiLane == psEnd->uiLane) && (abs(psOut->iAlong - psEnd->iAlong) < 2 * TRAFFIC_CELL))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// On from where it stood in the road, once nobody's going round it.  Whoever comes along the lane stops for it at once.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::LeaveKerb(SCityVehicle* psVehicle, SCityTrip* psTrip)
{
	if (!CanMoveOver(psVehicle, psVehicle->uiLane, psVehicle->iAlong))
	{
		psTrip->iWaited = TRIP_LET_IN;
		WaitToComeOut(psTrip);
		return;
	}
	masLanes.Get(psVehicle->uiLane)->iLetIn = INT32_MAX;
	psTrip->iWaited = 0;
	psTrip->uiState = TS_OnRoad;
	psVehicle->bMakesWay = false;
	PickNext(psVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// Out of where it stood: from a kerb into the lane as soon as there's room, and from anywhere else to the pavement, over that and into
// the lane when there's room and nobody's before it.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::ComeOut(SCityVehicle* psVehicle, SCityTrip* psTrip)
{
	SDriveEnd*	psEnd;
	int32		iJoins;

	psEnd = mcDriveWays.GetEnd(psTrip->uiFrom);
	if (psEnd->bKerb)
	{
		if (CanMoveOver(psVehicle, psEnd->uiLane, psEnd->iAlong))
		{
			InsertVehicle(psVehicle, psEnd->uiLane, psEnd->iAlong);
			psVehicle->iAside = psEnd->iAside;
			psVehicle->bOffRoad = false;
			psTrip->uiState = TS_OnRoad;
			masLanes.Get(psEnd->uiLane)->iLetIn = INT32_MAX;
			psTrip->iWaited = 0;
		}
		else
		{
			WaitToComeOut(psTrip);
		}
		return;
	}
	if (!psTrip->bMarked)
	{
		psTrip->iWaited++;
		if (!IsWayFree(&psTrip->sWay) || HasWaitedLonger(psTrip, psTrip->uiFrom, TRIP_IN_TURN))
		{
			return;
		}
		MarkWay(&psTrip->sWay, 0, psTrip->sWay.iLength, true);
		psTrip->bMarked = true;
		psTrip->iWaited = 0;
	}
	iJoins = psEnd->iAlong + DRIVE_JOINS;
	if (!psTrip->bOver && (psTrip->iGone >= psTrip->sWay.iKerb))
	{
		WaitToComeOut(psTrip);
	}
	if (!psTrip->bOver && (psTrip->iGone >= psTrip->sWay.iKerb) && CanMoveOver(psVehicle, psEnd->uiLane, iJoins) && CanMoveOver(psVehicle, psEnd->uiLane, psEnd->iAlong) && !IsAnybodyOn(&psTrip->sWay))
	{
		masLanes.Get(psEnd->uiLane)->iLetIn = INT32_MAX;
		psTrip->iWaited = 0;
		InsertVehicle(psVehicle, psEnd->uiLane, iJoins);		//Whoever comes along it stops for this one from now on.
		HoldPeople(&psTrip->sWay, true);
		psTrip->bOver = true;
	}
	Roll(psVehicle, psTrip, psTrip->bOver ? psTrip->sWay.iLength : psTrip->sWay.iKerb);
	if (psTrip->iGone >= psTrip->sWay.iLength)
	{
		HoldPeople(&psTrip->sWay, false);
		MarkWay(&psTrip->sWay, psTrip->iCleared, psTrip->sWay.iLength, false);
		psTrip->bMarked = false;
		psTrip->bOver = false;
		psVehicle->bOffRoad = false;
		psTrip->uiState = TS_OnRoad;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far along its last lane it stops, by the kerb or where it turns in.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetTripEnd(SCityTrip* psTrip)
{
	SDriveEnd*	psEnd;

	psEnd = mcDriveWays.GetEnd(psTrip->uiTo);
	return psEnd->iAlong + (psEnd->bKerb ? 0 : (psEnd->bBacked ? DRIVE_LEAVES : -DRIVE_LEAVES));
}


//////////////////////////////////////////////////////////////////////////
//
// The same, or short of it as long as its way in isn't kept for it.  Two that wait for each other would never go.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetTripStop(SCityVehicle* psVehicle, SCityTrip* psTrip)
{
	SDriveEnd*	psEnd;

	psEnd = mcDriveWays.GetEnd(psTrip->uiTo);
	if (!psEnd->bKerb && !psTrip->bMarked && (psVehicle->iAlong <= psEnd->iAlong - TRIP_HOLDS))
	{
		return psEnd->iAlong - TRIP_HOLDS;
	}
	return GetTripEnd(psTrip);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's near enough to where it stops by the kerb to go over to that already, so it only goes to the left.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::IsGoingToKerb(SCityVehicle* psVehicle)
{
	SCityTrip*	psTrip;
	SDriveEnd*	psEnd;

	if (!IsOnLastLane(psVehicle) || (psVehicle->iAside <= 0) || psVehicle->bCrossing)
	{
		return false;
	}
	psTrip = masTrips.Get(psVehicle->uiTrip);
	psEnd = mcDriveWays.GetEnd(psTrip->uiTo);
	return psEnd->bKerb && (psEnd->iAside > Greater(GetTripStop(psVehicle, psTrip) - psVehicle->iAlong, 0) * 2 / 3);
}


//////////////////////////////////////////////////////////////////////////
//
// How many vehicles are in a lane.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::NumInLane(uint16 uiLane)
{
	uint16	ui;
	int32	iVehicles;

	iVehicles = 0;
	for (ui = masLanes.Get(uiLane)->uiFirst; ui != CITY_NONE; ui = masVehicles.Get(ui)->uiBehind)
	{
		iVehicles++;
	}
	return iVehicles;
}


//////////////////////////////////////////////////////////////////////////
//
// How far along its lane whoever comes behind has to think that it is: something that comes out is across the lane behind where it'll
// be, and something that's to back in needs room for that.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTraffic::GetTail(SCityVehicle* psVehicle)
{
	SCityTrip*	psTrip;

	if (psVehicle->uiTrip == CITY_NONE)
	{
		return psVehicle->iAlong;
	}
	psTrip = masTrips.Get(psVehicle->uiTrip);
	if (psTrip->uiState == TS_ComingOut)
	{
		return psVehicle->iAlong - TRAFFIC_CELL;
	}
	if (((psTrip->uiState == TS_GoingIn) || (IsOnLastLane(psVehicle) && (GetTripEnd(psTrip) - psVehicle->iAlong < TRIP_BACKS_NEAR))) && mcDriveWays.GetEnd(psTrip->uiTo)->bBacked)
	{
		return psVehicle->iAlong - DRIVE_LEAVES - TRAFFIC_CELL / 2;
	}
	return psVehicle->iAlong;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the one that's ahead of it stands clear of its way off the road.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTraffic::HasRoomToTurnIn(SCityVehicle* psVehicle, SDriveEnd* psEnd)
{
	SCityVehicle*	psOther;

	if (psEnd->bBacked || (psVehicle->uiAhead == CITY_NONE))
	{
		return true;
	}
	psOther = masVehicles.Get(psVehicle->uiAhead);
	return GetTail(psOther) - gasVehicleKinds[psOther->uiKind].iLength / 2 >= psEnd->iAlong + TRIP_TURNS_WIDE;
}


//////////////////////////////////////////////////////////////////////////
//
// On the lane that the place it goes to is by: it comes to the kerb there, or has its way in kept for it and turns in when nobody's on
// the pavement.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::AskToGoIn(SCityVehicle* psVehicle, SCityTrip* psTrip)
{
	SDriveEnd*	psEnd;
	int32		iFar;

	psEnd = mcDriveWays.GetEnd(psTrip->uiTo);
	iFar = GetTripStop(psVehicle, psTrip) - psVehicle->iAlong;
	if (psEnd->bKerb)
	{
		if ((psVehicle->iAside < 0) && IsBesideLine(psVehicle))
		{
			if (iFar <= 0)
			{
				DriveRound(psVehicle, psTrip);		//Whoever made way for it stands between it and the kerb.
			}
			return;
		}
		psVehicle->iAside = Greater(psVehicle->iAside, psEnd->iAside - Greater(iFar, 0) * 2 / 3);
		if ((iFar <= 0) && psEnd->bInRoad)
		{
			psVehicle->iAside = Greater(psEnd->iAside, GetAsideToMakeWay(masLanes.Get(psVehicle->uiLane)));
			psVehicle->bMakesWay = true;
			psVehicle->iSpeed = 0;
			psTrip->uiState = TS_Standing;
		}
		else if (iFar <= 0)
		{
			RemoveVehicle(psVehicle);
			StopThere(psVehicle, psTrip);
		}
		return;
	}
	if (iFar > TRIP_ASK_EARLY)
	{
		return;
	}
	if (!psTrip->bMarked)
	{
		mcDriveWays.FindWayIn(psTrip->uiTo, &psTrip->sWay);
		if (IsWayFree(&psTrip->sWay) && !HasWaitedLonger(psTrip, psTrip->uiTo, TRIP_IN_TURN_LONG))
		{
			MarkWay(&psTrip->sWay, 0, psTrip->sWay.iLength, true);
			psTrip->bMarked = true;
			psTrip->iCleared = 0;
			psTrip->iWaited = 0;
			iFar = GetTripEnd(psTrip) - psVehicle->iAlong;
		}
	}
	psTrip->iWaited++;
	if ((iFar <= 0) && psTrip->bMarked && (psTrip->iWaited > TRIP_ASKED) && HasRoomToTurnIn(psVehicle, psEnd) && !IsAnybodyOn(&psTrip->sWay))
	{
		HoldPeople(&psTrip->sWay, true);
		psTrip->bOver = true;
		psTrip->iGone = 0;
		psTrip->uiState = TS_GoingIn;
		psVehicle->bOffRoad = true;
		psVehicle->iSpeed = 0;
	}
	else if ((iFar <= 0) && (psTrip->iWaited > TRIP_WAITS_MOST))
	{
		DriveRound(psVehicle, psTrip);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It has stood in the road for so long that it lets the others by, and comes back.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::DriveRound(SCityVehicle* psVehicle, SCityTrip* psTrip)
{
	uint16	auiLanes[DRIVE_LANES_MOST];

	psTrip->iWaited = 0;
	if (mcDriveWays.FindRoute(psVehicle->uiLane, Greater(psVehicle->iAlong, GetTripEnd(psTrip)) + 1, psTrip->uiTo, auiLanes) == INT32_MAX)
	{
		return;
	}
	if (auiLanes[1] == CITY_NONE)
	{
		return;		//It backs in from further along, and isn't past that.
	}
	if (psTrip->bMarked)
	{
		MarkWay(&psTrip->sWay, 0, psTrip->sWay.iLength, false);
		psTrip->bMarked = false;
	}
	memcpy(psTrip->auiLanes, auiLanes, sizeof(auiLanes));
	psTrip->uiAt = 0;
	PickNext(psVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// Off the road and into its place.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::GoIn(SCityVehicle* psVehicle, SCityTrip* psTrip)
{
	Roll(psVehicle, psTrip, psTrip->sWay.iLength);
	if ((psVehicle->uiLane != CITY_NONE) && (psTrip->iGone >= psTrip->sWay.iKerb))
	{
		RemoveVehicle(psVehicle);
		if (psVehicle->uiLeaving != CITY_NONE)
		{
			Leave(psVehicle);		//Its place is right after the junction, which would look for the lane it's in.
		}
		psVehicle->uiLane = CITY_NONE;
	}
	if (psTrip->bOver && (psTrip->iGone >= psTrip->sWay.iOver))
	{
		HoldPeople(&psTrip->sWay, false);
		psTrip->bOver = false;
	}
	if (psTrip->iGone >= psTrip->sWay.iLength)
	{
		if (psVehicle->uiLane != CITY_NONE)
		{
			RemoveVehicle(psVehicle);
		}
		if (psTrip->bOver)
		{
			HoldPeople(&psTrip->sWay, false);
			psTrip->bOver = false;
		}
		MarkWay(&psTrip->sWay, psTrip->iCleared, psTrip->sWay.iLength, false);
		psTrip->bMarked = false;
		StopThere(psVehicle, psTrip);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Right after a junction its back was still in that.
//
//////////////////////////////////////////////////////////////////////////
void CCityTraffic::StopThere(SCityVehicle* psVehicle, SCityTrip* psTrip)
{
	if (psVehicle->uiLeaving != CITY_NONE)
	{
		Leave(psVehicle);
	}
	psVehicle->uiLane = CITY_NONE;
	psVehicle->bOffRoad = false;
	psVehicle->iAside = 0;
	psVehicle->bMakesWay = false;
	psVehicle->iSpeed = 0;
	psTrip->bOver = false;
	psTrip->uiState = TS_There;
}

