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
#include "CityTraffic.h"
#include "TrafficUrgent.h"
#include "CityUnits.h"


#define MAKE_WAY_FAR		(12 * TRAFFIC_CELL)		//How far behind it something has its lights on when it makes way for that.
#define MAKE_WAY_STOP		(4 * TRAFFIC_CELL)		//Before a place that either is going to, that it doesn't.
#define MAKE_WAY_KERB		(2 * TRAFFIC_CELL)		//The room there has to be between two places to park, to stand by the kerb there.
#define MAKE_WAY_SPEED		60						//A tick, until it's by the kerb.
#define MAKE_WAY_SLIDE		5						//The same, sideways, by what stands behind others and has hardly any room.
#define MAKE_WAY_OUTER		264						//How far to the left it goes in a main road's lane by the kerb,
#define MAKE_WAY_INNER		259						//in the one by the middle of the road,
#define MAKE_WAY_STREET		484						//and on a street, where that's by the kerb too.
#define GET_BY_OUTER		(-250)					//And how far to the right the other goes in each of them.  There's just room then for one that makes way and
#define GET_BY_INNER		(-255)					//one that gets by in every lane at once, side by side, both ways.
#define GET_BY_STREET		(-31)
#define GET_BY_APART		513						//They're at least this far apart then, and none of them is wider than 512.
#define GET_BY_LEAVES		(TRAFFIC_CELL * 5 / 4)	//How far into a junction it stays to that side, until its back is past whoever stands before it.
#define GET_BY_FROM			(5 * TRAFFIC_CELL)		//How far behind one that stands in the road something begins to move over, to go round it.
#define GET_BY_BEHIND		(5 * TRAFFIC_CELL)		//How far behind it somebody may still be that it isn't past: a scooter may have come in between, and be behind that one itself.
#define GET_BY_TAIL			300						//How much farther back its own back or its front may still be, when it counts as the one in front.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficUrgent::Init(CCityTraffic* pcTraffic)
{
	mpcTraffic = pcTraffic;
	mpcNetwork = pcTraffic->GetNetwork();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it makes way if it's told to: it isn't in a junction or about to be, nor off the road, and it isn't nearly where it's going to
// itself.  On a street it only can where nothing's parked.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficUrgent::CanMakeWay(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;

	if (mpcTraffic->IsUrgent(psVehicle) || psVehicle->bCrossing || psVehicle->bLetIn || psVehicle->bOffRoad || (psVehicle->uiLeaving != CITY_NONE))
	{
		return false;
	}
	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	if (psLane->uiRoad != TR_Street)
	{
		return false;
	}
	if (psVehicle->bMakesWay)
	{
		return true;
	}
	if (mpcTraffic->GetTrips()->IsOnLastLane(psVehicle) && (mpcTraffic->GetTrips()->GetStop(psVehicle, mpcTraffic->GetTrips()->GetOf(psVehicle)) - psVehicle->iAlong < MAKE_WAY_STOP))
	{
		return false;
	}
	return (psLane->uiKind != CG_Street) || mpcTraffic->GetTrips()->GetDriveWays()->IsKerbFree(psVehicle->uiLane, psVehicle->iAlong - MAKE_WAY_KERB, psVehicle->iAlong + MAKE_WAY_KERB);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one with its lights on goes on past another, and doesn't stop before it.  If it turns left it'd be in front of whoever is first at
// the junction before it's past them.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficUrgent::GoesPast(SCityVehicle* psUrgent, SCityVehicle* psOther)
{
	if (!mpcTraffic->IsUrgent(psUrgent) || psUrgent->bOffRoad || psUrgent->bCrossing || (psOther->iAlong - psUrgent->iAlong > MAKE_WAY_FAR))
	{
		return false;
	}
	if (mpcTraffic->IsTurning(psUrgent) && (((mpcNetwork->GetLane(psUrgent->uiNext)->uiSide - mpcNetwork->GetLane(psUrgent->uiLane)->uiSide) & 3) == 3) &&
		(mpcNetwork->GetLane(psUrgent->uiLane)->iLength - psOther->iAlong < (gasVehicleKinds[psUrgent->uiKind].iLength + gasVehicleKinds[psOther->uiKind].iLength) / 2))
	{
		return false;
	}
	return !mpcTraffic->GetTrips()->IsOnLastLane(psUrgent) || (mpcTraffic->GetTrips()->GetStop(psUrgent, mpcTraffic->GetTrips()->GetOf(psUrgent)) - psOther->iAlong > (psOther->bMakesWay ? MAKE_WAY_STOP / 2 : MAKE_WAY_STOP));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it goes round one that stands in the road, as it isn't going to somewhere right there itself.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficUrgent::GoesRound(SCityVehicle* psVehicle, SCityVehicle* psOther)
{
	if (!mpcTraffic->GetTrips()->IsStanding(psOther) || psVehicle->bOffRoad || psVehicle->bCrossing)
	{
		return false;
	}
	return !mpcTraffic->GetTrips()->IsOnLastLane(psVehicle) || (mpcTraffic->GetTrips()->GetStop(psVehicle, mpcTraffic->GetTrips()->GetOf(psVehicle)) - psOther->iAlong > MAKE_WAY_STOP / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's beside one that stands in the road, or is about to be.  Whoever follows it round that close behind is between them in the line already.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficUrgent::IsByStanding(SCityVehicle* psVehicle)
{
	SCityVehicle*	psOther;
	uint16			uiOther;

	for (uiOther = psVehicle->uiBehind; !psVehicle->bCrossing && (uiOther != CITY_NONE) && (psVehicle->iAlong - mpcTraffic->GetVehicle(uiOther)->iAlong < GET_BY_BEHIND); uiOther = mpcTraffic->GetVehicle(uiOther)->uiBehind)
	{
		psOther = mpcTraffic->GetVehicle(uiOther);
		if (mpcTraffic->GetTrips()->IsStanding(psOther) && (psVehicle->iAlong - psOther->iAlong < (gasVehicleKinds[psVehicle->uiKind].iLength + gasVehicleKinds[psOther->uiKind].iLength) / 2))
		{
			return true;
		}
	}
	psOther = (psVehicle->uiAhead != CITY_NONE) ? mpcTraffic->GetVehicle(psVehicle->uiAhead) : NULL;
	return (psOther != NULL) && (psOther->iAlong - psVehicle->iAlong < GET_BY_FROM) && GoesRound(psVehicle, psOther);
}


//////////////////////////////////////////////////////////////////////////
//
// How far to its lane's left it goes to make way, and to get by somebody who does or who stands in the road.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficUrgent::GetAsideToMakeWay(STrafficLane* psLane) { return (psLane->uiKind == CG_Street) ? MAKE_WAY_STREET : ((psLane->uiLane == 0) ? MAKE_WAY_OUTER : MAKE_WAY_INNER); }
int32 CTrafficUrgent::GetAsideToGetBy(STrafficLane* psLane) { return (psLane->uiKind == CG_Street) ? GET_BY_STREET : ((psLane->uiLane == 0) ? GET_BY_OUTER : GET_BY_INNER); }


//////////////////////////////////////////////////////////////////////////
//
// How far to its lane's left it's to be while it's by one that stands in the road, or is about to be, and 0 if it isn't.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficUrgent::GetAsideByStanding(SCityVehicle* psVehicle) { return IsByStanding(psVehicle) ? GetAsideToGetBy(mpcNetwork->GetLane(psVehicle->uiLane)) : 0; }


//////////////////////////////////////////////////////////////////////////
//
// How far to its lane's left it's to be: by the kerb if something with its lights on comes behind it, or to the right for that one while it
// goes by, as it is for one that stands in the road.  0 for the rest, and for whoever has one between them that can't make way, as when it's
// going round one that stands in the road: it'd be no use, and they'd wait for each other.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficUrgent::FindWayMade(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;
	SCityVehicle*	psOther;
	uint16			uiOther;

	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	if (IsByStanding(psVehicle))
	{
		return GetAsideToGetBy(psLane);
	}
	if (mpcTraffic->IsUrgent(psVehicle))
	{
		if (psVehicle->bCrossing)
		{
			return (psVehicle->iAlong < GET_BY_LEAVES) ? psVehicle->iAside : 0;
		}
		for (uiOther = psVehicle->uiBehind; (uiOther != CITY_NONE) && (psVehicle->iAlong - mpcTraffic->GetVehicle(uiOther)->iAlong < GET_BY_BEHIND); uiOther = mpcTraffic->GetVehicle(uiOther)->uiBehind)
		{
			psOther = mpcTraffic->GetVehicle(uiOther);
			if (psOther->bMakesWay && (psVehicle->iAlong - psOther->iAlong < (gasVehicleKinds[psVehicle->uiKind].iLength + gasVehicleKinds[psOther->uiKind].iLength) / 2))
			{
				return GetAsideToGetBy(psLane);
			}
		}
		psOther = (psVehicle->uiAhead != CITY_NONE) ? mpcTraffic->GetVehicle(psVehicle->uiAhead) : NULL;
		return ((psOther != NULL) && psOther->bMakesWay && !psOther->bLetIn && GoesPast(psVehicle, psOther)) ? GetAsideToGetBy(psLane) : 0;
	}
	if (CanMakeWay(psVehicle))
	{
		for (uiOther = psVehicle->uiBehind; (uiOther != CITY_NONE) && (psVehicle->iAlong - mpcTraffic->GetVehicle(uiOther)->iAlong <= MAKE_WAY_FAR); uiOther = mpcTraffic->GetVehicle(uiOther)->uiBehind)
		{
			if (GoesPast(mpcTraffic->GetVehicle(uiOther), psVehicle))
			{
				return GetAsideToMakeWay(psLane);
			}
			if (!CanMakeWay(mpcTraffic->GetVehicle(uiOther)) || IsByStanding(mpcTraffic->GetVehicle(uiOther)))
			{
				return 0;
			}
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Nearer to where it's to be from side to side, for how far it has gone.  What only stands there still gets to the kerb, but doesn't come
// back from it until it goes on.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficUrgent::MoveAside(SCityVehicle* psVehicle, int32 iAside)
{
	int32	iStep;

	iStep = Greater(psVehicle->iSpeed * 2 / 3, (iAside != 0) ? MAKE_WAY_SLIDE : 0);
	psVehicle->iAside = (psVehicle->iAside > iAside) ? Greater(psVehicle->iAside - iStep, iAside) : Lesser(psVehicle->iAside + iStep, iAside);
	psVehicle->bMakesWay = (iAside != 0) || (psVehicle->iAside != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// It slows down to go to the kerb, and stops there.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficUrgent::GetSpeedMakingWay(SCityVehicle* psVehicle, int32 iAside)
{
	return Greater(psVehicle->iSpeed - TRAFFIC_BRAKE, (psVehicle->iAside >= iAside) ? 0 : MAKE_WAY_SPEED);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for it between one that stands by the kerb and what comes the other way.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficUrgent::CanGetBy(SCityVehicle* psVehicle, SCityVehicle* psOther)
{
	if (psVehicle->uiWeaves == PW_Back)
	{
		//Whoever makes way stands until the one that it's for is by, which may be behind this one.
		return psOther->bMakesWay && !mpcTraffic->IsUrgent(psOther) && !psOther->bLetIn && !psOther->bCrossing && !psVehicle->bCrossing && ((psOther->iAside - psVehicle->iAside) * 2 >= (gasVehicleKinds[psVehicle->uiKind].iWide + gasVehicleKinds[psOther->uiKind].iWide + 1) * WALK_UNITS);
	}
	return psOther->bMakesWay && !psOther->bLetIn && !psOther->bCrossing && (psOther->iAside - psVehicle->iAside >= GET_BY_APART) && (GoesPast(psVehicle, psOther) || GoesRound(psVehicle, psOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Who's in front of it in its lane, but for those that it goes by.  CITY_NONE for nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficUrgent::GetNextAhead(SCityVehicle* psVehicle)
{
	uint16	uiAhead;

	uiAhead = psVehicle->uiAhead;
	while ((uiAhead != CITY_NONE) && CanGetBy(psVehicle, mpcTraffic->GetVehicle(uiAhead)))
	{
		uiAhead = mpcTraffic->GetVehicle(uiAhead)->uiAhead;
	}
	return uiAhead;
}


//////////////////////////////////////////////////////////////////////////
//
// It's the one in front once it's about as far along as whoever it goes by, though it isn't past them yet.  The back of a car that's stopped at
// the line beside a scooter is far behind the scooter's, and neither would go if that was all that counted.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficUrgent::GetBy(SCityVehicle* psVehicle)
{
	SCityVehicle*	psOther;
	int32			iLonger;

	while (!psVehicle->bCrossing && (psVehicle->uiAhead != CITY_NONE))
	{
		psOther = mpcTraffic->GetVehicle(psVehicle->uiAhead);
		iLonger = Absolute(gasVehicleKinds[psVehicle->uiKind].iLength - gasVehicleKinds[psOther->uiKind].iLength) / 2;
		if (!CanGetBy(psVehicle, psOther) || (psOther->iAlong - psVehicle->iAlong - iLonger > GET_BY_TAIL))
		{
			return;
		}
		SwapWithAhead(psVehicle, psOther);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the line of their lane.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficUrgent::SwapWithAhead(SCityVehicle* psVehicle, SCityVehicle* psOther)
{
	STrafficLane*	psLane;
	uint16			uiVehicle;
	uint16			uiOther;

	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	uiVehicle = mpcTraffic->GetIndex(psVehicle);
	uiOther = mpcTraffic->GetIndex(psOther);
	*((psOther->uiAhead != CITY_NONE) ? &mpcTraffic->GetVehicle(psOther->uiAhead)->uiBehind : &psLane->uiFirst) = uiVehicle;
	*((psVehicle->uiBehind != CITY_NONE) ? &mpcTraffic->GetVehicle(psVehicle->uiBehind)->uiAhead : &psLane->uiLast) = uiOther;
	psVehicle->uiAhead = psOther->uiAhead;
	psOther->uiBehind = psVehicle->uiBehind;
	psVehicle->uiBehind = uiOther;
	psOther->uiAhead = uiVehicle;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one with its lights on is as near something as iFar.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficUrgent::IsNear(SCityVehicle* psVehicle, int32 iFar)
{
	SCityVehicle*	psOther;
	size			ui;

	for (ui = 0; ui < mpcTraffic->GetTrips()->Num(); ui++)
	{
		psOther = mpcTraffic->GetTrips()->GetDriven(ui);
		if (mpcTraffic->IsAbout(psOther) && mpcTraffic->IsUrgent(psOther) && (Absolute(psOther->sPlace.x - psVehicle->sPlace.x) < iFar) && (Absolute(psOther->sPlace.y - psVehicle->sPlace.y) < iFar))
		{
			return true;
		}
	}
	return false;
}

