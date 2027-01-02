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
#include "CityTraffic.h"
#include "TrafficPeople.h"
#include "SavedItems.h"
#include "TrafficSpeeds.h"
#include "CityUnits.h"


#define PEOPLE_FORGET			5		//Ticks for each one of a wait that's lost again.
#define PEOPLE_GIVE_WAY			100		//How long a vehicle that could go waits before they let it by.
#define PEOPLE_CLEAR			100		//How far from the middle of somebody in the road a vehicle has to keep,
#define PEOPLE_BESIDE			50		//and one that drives by them.
#define PEOPLE_LOOK_FAR			(24 * TRAFFIC_CELL)		//Vehicles further off than this don't matter to them.
#define PEOPLE_LOOK_TICKS		4
#define PEOPLE_LOOK_STEP		384
#define PEOPLE_HIT_FAR			(12 * TRAFFIC_CELL)		//Only what's nearer can hit somebody who runs out,
#define PEOPLE_HIT_TICKS		60						//in as many ticks, as its driver doesn't see them,
#define PEOPLE_HIT_SPEED		50						//if it goes as fast.
#define PEOPLE_HIT_FRONT		(TRAFFIC_CELL / 2)		//How much of its length is its front.
#define PEOPLE_NEAR_LANE		200		//Whoever's nearer than this to what drives by would sooner be out of its way.
#define COVERING_FAR			(3 * TRAFFIC_CELL)	//Whoever's further from a vehicle's middle than this isn't under any of them.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficPeople::Init(CCityTraffic* pcTraffic)
{
	mpcTraffic = pcTraffic;
	mpcNetwork = pcTraffic->GetNetwork();
	masInRoad.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficPeople::Kill(void)
{
	masInRoad.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masInRoad); }
bool CTrafficPeople::Read(CFileReader* pcFile) { return ReadItems(pcFile, &masInRoad, UINT16_MAX); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficPeople::Clear(void)
{
	STrafficJunction*	psJunction;
	size				ui;

	for (ui = 0; ui < mpcNetwork->NumJunctions(); ui++)
	{
		psJunction = mpcNetwork->GetJunction(ui);
		memset(psJunction->aaiPeople, 0, sizeof(psJunction->aaiPeople));
	}
	masInRoad.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Someone is in the first game cell, on their way to the second.  On a
// crossing they're in the way of who comes in there and of who goes out,
// but no longer of those whose half of the road they've been over.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficPeople::Add(SInt32Vec2 sCell, SInt32Vec2 sGoing)
{
	STrafficJunction*	psJunction;
	SInt32Vec2			sStep;
	uint16				uiCrossing;
	bool				bIn;
	int32				iTowardsIn;
	int32				iFromMiddle;

	uiCrossing = mpcNetwork->GetCrossing(sCell);
	if (uiCrossing == CITY_NONE)
	{
		uiCrossing = mpcNetwork->GetCrossing(sGoing);
		if (uiCrossing != CITY_NONE)
		{
			psJunction = mpcNetwork->GetJunction(uiCrossing / CS_Max);
			psJunction->aaiPeople[uiCrossing % CS_Max][0]++;
			psJunction->aaiPeople[uiCrossing % CS_Max][1]++;
		}
		return;
	}

	//Who comes in is on the left, looking to the junction.
	psJunction = mpcNetwork->GetJunction(uiCrossing / CS_Max);
	sStep = GetSideStep((ECitySide)(uiCrossing % CS_Max));
	iTowardsIn = (sGoing.y - sCell.y) * sStep.x - (sGoing.x - sCell.x) * sStep.y;
	iFromMiddle = (2 * sCell.y + 1 - 2 * psJunction->sMiddle.y / TRAFFIC_CELL) * sStep.x - (2 * sCell.x + 1 - 2 * psJunction->sMiddle.x / TRAFFIC_CELL) * sStep.y;
	bIn = iFromMiddle > 0;
	psJunction->aaiPeople[uiCrossing % CS_Max][0] += (bIn || (iTowardsIn >= 0)) ? 1 : 0;
	psJunction->aaiPeople[uiCrossing % CS_Max][1] += (!bIn || (iTowardsIn <= 0)) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone may step from one game cell to the next: anywhere but
// from the pavement onto a crossing they may.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::CanCross(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	STrafficJunction*	psJunction;
	SCityVehicle*		psVehicle;
	STrafficLane*		psLane;
	uint16				uiCrossing;
	int32				iSide;
	int32				iLeft;
	int32				i;

	uiCrossing = mpcNetwork->GetCrossing(sTo);
	if ((uiCrossing == CITY_NONE) || (mpcNetwork->GetCrossing(sFrom) != CITY_NONE))
	{
		return true;
	}

	psJunction = mpcNetwork->GetJunction(uiCrossing / CS_Max);
	if (psJunction->uiUrgentNear != 0)
	{
		return false;
	}
	iSide = uiCrossing % CS_Max;
	for (i = 0; i < psJunction->iVehicles; i++)
	{
		psVehicle = mpcTraffic->GetVehicle(psJunction->auiVehicles[i]);
		if (psVehicle->uiLeaving == uiCrossing / CS_Max)
		{
			if (mpcNetwork->GetLane(psVehicle->uiLane)->uiSide == iSide)
			{
				return false;	//Its back is still on it.
			}
		}
		else if ((mpcTraffic->GetSideIn(psVehicle) == iSide) || (mpcTraffic->GetSideOut(psVehicle) == iSide))
		{
			return false;
		}
	}

	if (psJunction->bLights)
	{
		return mpcTraffic->GetLights()->CanWalk(psJunction);
	}

	if (psJunction->aiWaited[iSide] > PEOPLE_GIVE_WAY)
	{
		return false;
	}
	for (i = 0; i < TRAFFIC_LANES; i++)
	{
		if ((psJunction->aauiIn[iSide][i] != CITY_NONE) && (mpcNetwork->GetLane(psJunction->aauiIn[iSide][i])->uiFirst != CITY_NONE))
		{
			psLane = mpcNetwork->GetLane(psJunction->aauiIn[iSide][i]);
			psVehicle = mpcTraffic->GetVehicle(psLane->uiFirst);
			iLeft = psLane->iLength - TRAFFIC_STOP_GAP - psVehicle->iAlong - gasVehicleKinds[psVehicle->uiKind].iLength / 2;
			if ((psVehicle->iSpeed > 0) && (iLeft < GetBrakingFar(psVehicle->iSpeed) + psVehicle->iSpeed))
			{
				return false;	//It couldn't stop.
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone's in the road who hasn't asked, until ClearPeople.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficPeople::AddInRoad(SInt32Vec2 sPlace)
{
	masInRoad.Add(&sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a vehicle's middle will be when it has gone so much further, and the way it points there.  One that hasn't leave to cross
// goes no further than the end of its lane.  iWay is what GetWayAhead says.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CTrafficPeople::GetPlaceAhead(SCityVehicle* psVehicle, int32 iFar, int32 iWay, SInt32Vec2* psHeading)
{
	STrafficLane*	psLane;
	SCityTrip*		psTrip;
	SInt32Vec2		sPlace;

	if (psVehicle->bOffRoad)
	{
		psTrip = mpcTraffic->GetTrips()->GetOf(psVehicle);
		mpcTraffic->GetTrips()->GetDriveWays()->GetSpot(&psTrip->sWay, psTrip->iGone + iFar, &sPlace, psHeading);
		return sPlace;
	}
	psLane = mpcNetwork->GetLane(psVehicle->uiLane);
	iFar += psVehicle->iAlong;
	if (!psVehicle->bCrossing)
	{
		if ((iFar <= psLane->iLength) || !psVehicle->bLetIn)
		{
			iFar = (psLane->uiTo != CITY_NONE) ? Lesser(iFar, psLane->iLength) : iFar;
			*psHeading = GetSideStep((ECitySide)psLane->uiSide);
			return mpcNetwork->GetLanePlace(psVehicle->uiLane, iFar);
		}
		iFar -= psLane->iLength;
	}
	if (iFar <= iWay)
	{
		return mpcNetwork->GetWayPlace(psVehicle->uiLane, psVehicle->uiNext, iFar, iWay, psHeading);
	}
	*psHeading = GetSideStep((ECitySide)mpcNetwork->GetLane(psVehicle->uiNext)->uiSide);
	return mpcNetwork->GetLanePlace(psVehicle->uiNext, iFar - iWay);
}


//////////////////////////////////////////////////////////////////////////
//
// How long its way across the junction it's in or let into is, or 0.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficPeople::GetWayAhead(SCityVehicle* psVehicle) { return (psVehicle->bLetIn || psVehicle->bCrossing) ? psVehicle->iWay : 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it'll be over somebody, or nearer to them than iBeside, when it has gone so much further.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::IsCovering(SCityVehicle* psVehicle, int32 iFar, int32 iWay, SInt32Vec2 sPlace, int32 iBeside)
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sHeading;
	int32		iLong;
	int32		iForward;
	int32		iAside;

	sMiddle = GetPlaceAhead(psVehicle, iFar, iWay, &sHeading);
	sPlace.Init(sPlace.x - sMiddle.x, sPlace.y - sMiddle.y);
	if ((abs(sPlace.x) > COVERING_FAR) || (abs(sPlace.y) > COVERING_FAR))
	{
		return false;
	}
	iLong = Greater(GetSquareRoot(sHeading.x * sHeading.x + sHeading.y * sHeading.y), 1);
	iForward = (sPlace.x * sHeading.x + sPlace.y * sHeading.y) / iLong;
	iAside = (sPlace.x * sHeading.y - sPlace.y * sHeading.x) / iLong;
	iAside -= (psVehicle->bMakesWay || (psVehicle->uiWeaves != PW_None)) ? psVehicle->iAside : 0;
	iAside -= psVehicle->bChangesLane ? Greater(Lesser(iAside, Greater(psVehicle->iAside, 0)), Lesser(psVehicle->iAside, 0)) : 0;		//All that's between the lanes.
	return (abs(iForward) < gasVehicleKinds[psVehicle->uiKind].iLength / 2 + iBeside) && (abs(iAside) < gasVehicleKinds[psVehicle->uiKind].iWide * WALK_UNITS / 2 + iBeside);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who sets off in iAfter ticks from one place to another would be hit by a vehicle, however fast or slowly it goes on
// until they're in front of it.  From then on it stops as soon as it can.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::WouldHit(SCityVehicle* psVehicle, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace, int32 iAfter)
{
	SInt32Vec2	sPlace;
	int32		iWay;
	int32		iFar;
	int32		iGone;
	int32		iTicks;
	int32		iTick;
	int32		iTop;
	int32		iTurns;
	int32		iFastest;
	int32		iMost;
	int32		iLeast;
	int32		iStops;
	int32		iAt;
	int32		i;

	iWay = GetWayAhead(psVehicle);
	iTop = psVehicle->bOffRoad ? TRAFFIC_TURN_SPEED : mpcNetwork->GetLaneSpeed(mpcNetwork->GetLane(psVehicle->uiLane));
	iTop = ((iWay > 0) ? Greater(iTop, mpcNetwork->GetLaneSpeed(mpcNetwork->GetLane(psVehicle->uiNext))) : iTop) * psVehicle->iPace / 100;

	//How far it goes until it's at a corner, which it goes round slowly.
	iTurns = -1;
	if ((iWay > 0) && (mpcNetwork->GetLane(psVehicle->uiNext)->uiSide != mpcNetwork->GetLane(psVehicle->uiLane)->uiSide))
	{
		iTurns = psVehicle->bCrossing ? 0 : Greater(mpcNetwork->GetLane(psVehicle->uiLane)->iLength - psVehicle->iAlong, 0);
	}
	iFar = Greater(GetLongerWay(sTo, sFrom), 1);
	iTicks = iFar / Greater(iPace, 1) + PEOPLE_LOOK_TICKS;
	iStops = INT32_MAX;
	iMost = 0;
	iFastest = psVehicle->iSpeed;
	iTick = 0;
	for (i = 0; i <= iTicks; i += PEOPLE_LOOK_TICKS)
	{
		iGone = Lesser(i * iPace, iFar);
		sPlace.Init(sFrom.x + (sTo.x - sFrom.x) * iGone / iFar, sFrom.y + (sTo.y - sFrom.y) * iGone / iFar);
		for (; iTick < i + iAfter; iTick++)
		{
			iFastest = Lesser(iFastest + mpcTraffic->GetQuicken(psVehicle), iTop);
			iFastest = (iTurns >= 0) ? Lesser(iFastest, GetSpeedFor(mpcTraffic->GetTurnSpeed(psVehicle), iTurns - iMost)) : iFastest;
			iMost += iFastest;
		}
		iLeast = Lesser(psVehicle->iSpeed, TRAFFIC_TURN_SPEED) * iTick / 2;
		iLeast = psVehicle->bSlows ? Lesser(iLeast, GetBrakingFar(psVehicle->iSpeed)) : iLeast;		//It may be about to stand there.
		for (iAt = iLeast; iAt < Greater(iMost, iLeast) + PEOPLE_LOOK_FAR / 2; iAt += PEOPLE_LOOK_STEP)
		{
			if (IsCovering(psVehicle, iAt, iWay, sPlace, PEOPLE_CLEAR))
			{
				iStops = (iStops == INT32_MAX) ? iMost + GetBrakingFar(iFastest) : iStops;
				if (iAt < Lesser(iMost, iStops) + PEOPLE_LOOK_STEP)
				{
					return true;
				}
				break;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something that stands in the road is in the way of somebody who goes straight from one place to another.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::IsStandingBetween(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SCityVehicle*	psVehicle;
	SInt32Vec2		sPlace;
	size			ui;
	int32			iFar;
	int32			iAt;

	iFar = Greater(GetLongerWay(sTo, sFrom), 1);
	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psVehicle = mpcTraffic->GetVehicle(ui);
		if (!mpcTraffic->IsAbout(psVehicle) || (psVehicle->iSpeed != 0) || mpcTraffic->IsOnMotorway(psVehicle) || (abs(psVehicle->sPlace.x - sFrom.x) > iFar + COVERING_FAR) || (abs(psVehicle->sPlace.y - sFrom.y) > iFar + COVERING_FAR))
		{
			continue;
		}
		for (iAt = 0; iAt <= iFar; iAt += PEOPLE_CLEAR)
		{
			sPlace.Init(sFrom.x + (sTo.x - sFrom.x) * iAt / iFar, sFrom.y + (sTo.y - sFrom.y) * iAt / iFar);
			if (IsCovering(psVehicle, 0, GetWayAhead(psVehicle), sPlace, 0))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who sets off in iAfter ticks from one place to another isn't hit by anything that's on its way across a junction
// already, or if bAnywhere by anything at all.  With bStandingWait those that stand let them by, as they do whoever's before them.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::IsClear(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace, int32 iAfter, bool bAnywhere, bool bStandingWait)
{
	SCityVehicle*	psVehicle;
	size			ui;

	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psVehicle = mpcTraffic->GetVehicle(ui);
		if (!mpcTraffic->IsAbout(psVehicle) || mpcTraffic->IsOnMotorway(psVehicle) || (abs(psVehicle->sPlace.x - sFrom.x) > PEOPLE_LOOK_FAR) || (abs(psVehicle->sPlace.y - sFrom.y) > PEOPLE_LOOK_FAR) ||
			(!bAnywhere && !psVehicle->bOffRoad && !psVehicle->bLetIn && !psVehicle->bCrossing && (psVehicle->uiLeaving == CITY_NONE)))
		{
			continue;
		}
		if (bStandingWait && (psVehicle->iSpeed == 0) && !psVehicle->bOffRoad)
		{
			continue;
		}
		if (WouldHit(psVehicle, sFrom, sTo, iPace, iAfter))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a vehicle still goes along a lane until its front's by a place beside it, with iBefore until it's at the lane's start.
// Less than 0 if it doesn't come by there, or has.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficPeople::GetFarAhead(SCityVehicle* psVehicle, uint16 uiLane, int32 iBefore, SInt32Vec2 sPlace)
{
	STrafficLane*		psLane;
	const SVehicleKind*	psKind;
	SInt32Vec2			sStep;
	int32				iAlong;
	int32				iAside;
	int32				iFar;

	psLane = mpcNetwork->GetLane(uiLane);
	psKind = &gasVehicleKinds[psVehicle->uiKind];
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	iAlong = (sPlace.x - psLane->sStart.x) * sStep.x + (sPlace.y - psLane->sStart.y) * sStep.y;
	iAside = (sPlace.x - psLane->sStart.x) * sStep.y - (sPlace.y - psLane->sStart.y) * sStep.x;
	iFar = iBefore + iAlong;
	if ((iAlong < 0) || (iAlong > psLane->iLength) || (abs(iAside) >= psKind->iWide * WALK_UNITS / 2 + PEOPLE_NEAR_LANE) || (iFar < -psKind->iLength / 2))
	{
		return -1;
	}
	return Greater(iFar - psKind->iLength / 2, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something that stands in the road, for however long, is as near as that to a place.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::IsStandingBy(SInt32Vec2 sPlace, int32 iFar)
{
	SCityVehicle*	psVehicle;
	SInt32Vec2		sAlong;
	size			ui;

	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psVehicle = mpcTraffic->GetVehicle(ui);
		if (!mpcTraffic->IsAbout(psVehicle) || (psVehicle->iSpeed != 0) || (psVehicle->uiLane == CITY_NONE) || mpcTraffic->IsOnMotorway(psVehicle))
		{
			continue;
		}
		//It may stand aside of its lane.
		sAlong = GetSideStep((ECitySide)mpcNetwork->GetLane(psVehicle->uiLane)->uiSide);
		if ((abs((sPlace.x - psVehicle->sPlace.x) * sAlong.x + (sPlace.y - psVehicle->sPlace.y) * sAlong.y) < gasVehicleKinds[psVehicle->uiKind].iLength / 2 + iFar) &&
			(abs((sPlace.x - psVehicle->sPlace.x) * sAlong.y - (sPlace.y - psVehicle->sPlace.y) * sAlong.x) < gasVehicleKinds[psVehicle->uiKind].iWide * WALK_UNITS / 2 + TRAFFIC_CELL / 2))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Until the next vehicle's by somebody who's at the edge of the road, if it doesn't have to stop.  iMost if none is for as long as
// that.  puiKind is what it is.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficPeople::GetTicksUntilBy(SInt32Vec2 sPlace, int32 iMost, uint8* puiKind)
{
	SCityVehicle*	psVehicle;
	STrafficLane*	psLane;
	size			ui;
	int32			iFar;
	int32			iTicks;
	int32			iSoonest;

	iSoonest = iMost;
	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psVehicle = mpcTraffic->GetVehicle(ui);
		if ((psVehicle->uiLane == CITY_NONE) || psVehicle->bOffRoad || mpcTraffic->GetTrips()->IsStanding(psVehicle) || mpcTraffic->IsOnMotorway(psVehicle) || (abs(psVehicle->sPlace.x - sPlace.x) + abs(psVehicle->sPlace.y - sPlace.y) > iMost * TRAFFIC_MIDDLE_SPEED * 5 / 4 + 4 * TRAFFIC_CELL))
		{
			continue;
		}
		psLane = mpcNetwork->GetLane(psVehicle->uiLane);
		iFar = psVehicle->bCrossing ? -1 : GetFarAhead(psVehicle, psVehicle->uiLane, -psVehicle->iAlong, sPlace);
		if ((iFar < 0) && (psVehicle->uiNext != CITY_NONE) && (psLane->uiTo != CITY_NONE))
		{
			//Into the lane by a junction, which it may not have to stop at.
			iFar = psVehicle->iWay - psVehicle->iAlong + (psVehicle->bCrossing ? 0 : psLane->iLength);
			iFar = GetFarAhead(psVehicle, psVehicle->uiNext, iFar, sPlace);
		}
		if (iFar >= 0)
		{
			iTicks = iFar / Greater(Greater(psVehicle->iSpeed, mpcNetwork->GetLaneSpeed(psLane) * 2 / 3), 1);		//It may only have been held up.
			if (iTicks < iSoonest)
			{
				iSoonest = iTicks;
				*puiKind = psVehicle->uiKind;
			}
		}
	}
	return iSoonest;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it can go before it's in front of the first person in the road ahead of it.
//
//////////////////////////////////////////////////////////////////////////
int32 CTrafficPeople::GetRoomTo(SCityVehicle* psVehicle)
{
	SInt32Vec2*	psPlace;
	size		ui;
	int32		iRoom;
	int32		iFar;
	int32		iLook;
	int32		iWay;

	if (mpcTraffic->IsOnMotorway(psVehicle))
	{
		return INT32_MAX;
	}
	iWay = GetWayAhead(psVehicle);
	iRoom = INT32_MAX;
	iLook = GetBrakingFar(psVehicle->iSpeed) + 2 * TRAFFIC_CELL;
	for (ui = 0; ui < masInRoad.NumElements(); ui++)
	{
		psPlace = masInRoad.Get(ui);
		if ((abs(psVehicle->sPlace.x - psPlace->x) > PEOPLE_LOOK_FAR) || (abs(psVehicle->sPlace.y - psPlace->y) > PEOPLE_LOOK_FAR))
		{
			continue;
		}
		for (iFar = 0; iFar < Lesser(iRoom, iLook); iFar += PEOPLE_CLEAR)
		{
			if (IsCovering(psVehicle, iFar, iWay, *psPlace, PEOPLE_BESIDE))
			{
				iRoom = Greater(iFar - PEOPLE_CLEAR, 0);
				break;
			}
		}
	}
	return iRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's over somebody, and whether it'll have run into them with its front when it has gone so much further.  Whoever walks into its side
// isn't run over.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::IsOver(SCityVehicle* psVehicle, SInt32Vec2 sPlace) { return IsCovering(psVehicle, 0, GetWayAhead(psVehicle), sPlace, 0); }
bool CTrafficPeople::IsRunInto(SCityVehicle* psVehicle, int32 iFar, SInt32Vec2 sPlace) { return IsCovering(psVehicle, iFar, GetWayAhead(psVehicle), sPlace, 0) && !IsCovering(psVehicle, iFar - PEOPLE_HIT_FRONT, GetWayAhead(psVehicle), sPlace, 0); }


//////////////////////////////////////////////////////////////////////////
//
// What would hit someone who ran from one place to another now and wasn't seen, if it goes on as fast as it does.  Not a scooter,
// nor what has its lights on.  CITY_NONE if nothing would.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTrafficPeople::FindToHit(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iPace)
{
	SCityVehicle*	psVehicle;
	SInt32Vec2		sPlace;
	int32			iFar;
	int32			iGone;
	int32			iTick;
	size			ui;

	iFar = Greater(GetLongerWay(sTo, sFrom), 1);
	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psVehicle = mpcTraffic->GetVehicle(ui);
		if (!mpcTraffic->IsAbout(psVehicle) || (abs(psVehicle->sPlace.x - sFrom.x) > PEOPLE_HIT_FAR) || (abs(psVehicle->sPlace.y - sFrom.y) > PEOPLE_HIT_FAR) || (psVehicle->iSpeed < PEOPLE_HIT_SPEED) || psVehicle->bOffRoad ||
			psVehicle->bMakesWay || psVehicle->bFlees || (psVehicle->uiWeaves != PW_None) || (psVehicle->uiKind == VK_Scooter) || mpcTraffic->IsOnMotorway(psVehicle))
		{
			continue;
		}
		for (iTick = 1; iTick <= PEOPLE_HIT_TICKS; iTick++)
		{
			iGone = Lesser(iTick * iPace, iFar);
			sPlace.Init(sFrom.x + (sTo.x - sFrom.x) * iGone / iFar, sFrom.y + (sTo.y - sFrom.y) * iGone / iFar);
			if (IsCovering(psVehicle, iTick * psVehicle->iSpeed, GetWayAhead(psVehicle), sPlace, 0))
			{
				if (IsRunInto(psVehicle, iTick * psVehicle->iSpeed, sPlace))
				{
					return (uint16)ui;
				}
				break;
			}
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Something has waited a tick more for those on a crossing, up to as long as is minded.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficPeople::AddWaited(STrafficJunction* psJunction, ECitySide eSide) { psJunction->aiWaited[eSide] = Lesser(psJunction->aiWaited[eSide] + 1, 3 * PEOPLE_GIVE_WAY); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the traffic's been told of anybody in the road.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::IsAnybodyInRoad(void) { return !masInRoad.IsEmpty(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody that the traffic's been told of is within iFar of a place, along x and along y.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficPeople::IsAnybodyNear(SInt32Vec2 sPlace, int32 iFar)
{
	size	ui;

	for (ui = 0; ui < masInRoad.NumElements(); ui++)
	{
		if ((abs(masInRoad.Get(ui)->x - sPlace.x) < iFar) && (abs(masInRoad.Get(ui)->y - sPlace.y) < iFar))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How long vehicles have waited at each crossing is forgotten again, a little at a time.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficPeople::ForgetWaits(void)
{
	STrafficJunction*	psJunction;
	size				ui;
	int32				iSide;

	if (mpcTraffic->GetTick() % PEOPLE_FORGET == 0)
	{
		for (ui = 0; ui < mpcNetwork->NumJunctions(); ui++)
		{
			psJunction = mpcNetwork->GetJunction(ui);
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				psJunction->aiWaited[iSide] = Greater(psJunction->aiWaited[iSide] - 1, 0);
			}
		}
	}}

