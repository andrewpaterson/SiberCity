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
#include <math.h>
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityRailway.h"
#include "CityRides.h"
#include "CitySimulation.h"
#include "CityTraffic.h"
#include "ParkingPlaces.h"
#include "WayPoints.h"


#define WAY_SEED			1
#define WAY_LANE_EVERY		(2 * TRAFFIC_CELL)		//How far apart the points along a lane are,
#define WAY_ROLL_EVERY		(TRAFFIC_CELL / 2)		//and off the road.
#define WAY_ACROSS_POINTS	8						//Over a junction.


//////////////////////////////////////////////////////////////////////////
//
// Whoever's goal is somewhere that can't be gone into yet stops at its door, on the ground.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetWayStorey(SPlace sPlace) { return (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE) ? 0 : GetPlaceStorey(sPlace); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::Init(CCitySimulation* pcSimulation)
{
	mpcSimulation = pcSimulation;
	mpcWalkers = pcSimulation->GetBehaviour()->GetWalkers();
	mpcTraffic = pcSimulation->GetTraffic();
	mcRandom.Init(WAY_SEED);
	msLater.Init(&mcRandom);
	masPoints.Init();
	masParts.Init();
	masRoute.Init();
	masLater.Init();
	masLaterParts.Init();
	muiWho = BEHAVIOUR_NONE;
	muiRoute = 0;
	miFound = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::Kill(void)
{
	masLaterParts.Kill();
	masLater.Kill();
	masRoute.Kill();
	masParts.Kill();
	masPoints.Kill();
	msLater.Kill();
	mcRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's way.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::Clear(void)
{
	masPoints.ReInit();
	masParts.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// What's found is as it is now, and is found again for the next moment.  Whoever's at somebody's side goes where those do.  There are no points for
// whoever isn't going anywhere.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::FindPerson(uint16 uiWho)
{
	SCityWalker*	psWalker;
	SInt32Vec3		sFrom;
	int32			iStorey;

	Clear();
	if (!mpcWalkers->IsWalking(uiWho))
	{
		return;
	}
	sFrom = mpcWalkers->Get(uiWho)->sPlace;
	iStorey = mpcWalkers->Get(uiWho)->iStorey;
	uiWho = (mpcWalkers->Get(uiWho)->uiLeg == WK_Beside) ? mpcWalkers->Get(uiWho)->uiBeside : uiWho;
	if (!mpcWalkers->IsWalking(uiWho))
	{
		return;
	}
	psWalker = mpcWalkers->Get(uiWho);
	if ((psWalker->uiLeg == WK_None) || (psWalker->uiLeg == WK_Beside) || ((psWalker->uiLeg != WK_Waiting) && mpcWalkers->IsThere(psWalker)))
	{
		return;
	}

	if ((psWalker->uiLeg != WK_Riding) && (psWalker->uiLeg != WK_Driving))
	{
		Add(sFrom, iStorey, WY_Street);
	}
	else if (!AddAboard(psWalker))
	{
		return;
	}
	if (psWalker->uiLeg == WK_Waiting)
	{
		AddStraight(WY_Unknown, psWalker->sGoal);
		return;
	}
	AddNow(psWalker, uiWho);
	if (!psWalker->bLeaves && !psWalker->bOnDuty && !psWalker->bDrives)
	{
		AddAllLater(psWalker, uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of the COwnedVehicles, while it's driven, and one of the traffic's.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::FindOwned(uint16 uiVehicle)
{
	uint16	uiTraffic;

	Clear();
	uiTraffic = mpcSimulation->GetBehaviour()->GetDrives()->GetTraffic(uiVehicle);
	if (uiTraffic != CITY_NONE)
	{
		FindVehicle(uiTraffic);
	}
}
void CWayPoints::FindVehicle(uint16 uiTraffic)
{
	SCityVehicle*	psVehicle;

	Clear();
	psVehicle = mpcTraffic->GetVehicle(uiTraffic);
	if ((psVehicle->uiLane == CITY_NONE) && !psVehicle->bOffRoad)
	{
		return;
	}
	Add(psVehicle->sPlace, 0, WY_Drive);
	BeginPart(WY_Drive);
	AddTraffic(psVehicle, (psVehicle->uiLine != CITY_NONE) ? psVehicle->uiCall : (uint16)CITY_NONE);
	EndPart();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CWayPoints::NumPoints(void) const { return masPoints.NumElements(); }
SWayPoint* CWayPoints::GetPoint(size uiPoint) { return masPoints.Get(uiPoint); }
size CWayPoints::NumParts(void) const { return masParts.NumElements(); }
SWayPart* CWayPoints::GetPart(size uiPart) { return masParts.Get(uiPart); }
int32 CWayPoints::NumFound(void) const { return miFound; }
int32 CWayPoints::GetLength(void)
{
	size	ui;
	int32	iLength;

	iLength = 0;
	for (ui = 0; ui < masParts.NumElements(); ui++)
	{
		iLength += masParts.Get(ui)->iLength;
	}
	return iLength;
}


//////////////////////////////////////////////////////////////////////////
//
// The next point.  One that's where the last was adds nothing.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::Add(SInt32Vec3 sPlace, int32 iStorey, EWayKind eKind, bool bAway)
{
	SWayPoint*	psPoint;

	if (!masPoints.IsEmpty() && (masPoints.Tail()->sPlace.x == sPlace.x) && (masPoints.Tail()->sPlace.y == sPlace.y) && (masPoints.Tail()->sPlace.z == sPlace.z))
	{
		return;
	}
	psPoint = masPoints.Add();
	psPoint->sPlace = sPlace;
	psPoint->iStorey = (int16)iStorey;
	psPoint->uiKind = (uint8)eKind;
	psPoint->bAway = bAway;
}


//////////////////////////////////////////////////////////////////////////
//
// From the last point that there is, until EndPart.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::BeginPart(EWayKind eKind)
{
	SWayPart*	psPart;

	psPart = masParts.Add();
	psPart->uiKind = (uint8)eKind;
	psPart->bStraight = false;
	psPart->uiFrom = masPoints.NumElements() - 1;
	psPart->uiTo = psPart->uiFrom;
	psPart->iLength = 0;
}
void CWayPoints::EndPart(void)
{
	SWayPart*	psPart;
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	size		ui;
	double		dLength;

	psPart = masParts.Tail();
	psPart->uiTo = masPoints.NumElements() - 1;
	dLength = 0.0;
	for (ui = psPart->uiFrom + 1; ui <= psPart->uiTo; ui++)
	{
		sFrom = masPoints.Get(ui - 1)->sPlace;
		sTo = masPoints.Get(ui)->sPlace;
		dLength += masPoints.Get(ui)->bAway ? 0.0 : sqrt(((double)sTo.x - sFrom.x) * ((double)sTo.x - sFrom.x) + ((double)sTo.y - sFrom.y) * ((double)sTo.y - sFrom.y) + ((double)sTo.z - sFrom.z) * ((double)sTo.z - sFrom.z));
	}
	psPart->iLength = (int32)dLength;
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground there, where they keep to in a street's game cell, and on the floor of a place wherever it is.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CWayPoints::GetOnGround(SInt32Vec2 sPlace) { return SInt32Vec3(sPlace.x, sPlace.y, mpcTraffic->GetPaths()->GetRoom()->GetSurface(sPlace.x / WALK_UNITS, sPlace.y / WALK_UNITS)); }
SInt32Vec3 CWayPoints::GetSpot(SCityWalker* psWalker, SPlace sPlace) { return mpcWalkers->GetPaths()->GetRoom()->GetSpot(GetPlaceCell(sPlace), psWalker->sKeep); }
SInt32Vec3 CWayPoints::GetPlaceSpot(SPlace sPlace)
{
	SInt32Vec2	sFine;

	sFine = GetPlaceFine(sPlace);
	return GetFineMiddle(sFine, mpcWalkers->GetWays()->GetFloorHeight(sFine, GetWayStorey(sPlace)));
}


//////////////////////////////////////////////////////////////////////////
//
// Where the vehicle that they're in is, as they're still where they got in themselves.  False if that isn't in the city.
//
//////////////////////////////////////////////////////////////////////////
bool CWayPoints::AddAboard(SCityWalker* psWalker)
{
	SInt32Vec3	sPlace;
	uint16		uiTraffic;
	uint8		uiHeading;
	size		uiTrain;
	int32		i;

	if (psWalker->uiLeg == WK_Driving)
	{
		uiTraffic = mpcWalkers->GetDrives()->GetTraffic(psWalker->GetLeg()->uiLine);
		if (uiTraffic != CITY_NONE)
		{
			Add(mpcTraffic->GetVehicle(uiTraffic)->sPlace, 0, WY_Drive);
			return true;
		}
		uiTraffic = mpcWalkers->GetDrives()->IsThere(psWalker->GetLeg()->uiLine) ? psWalker->GetLeg()->uiCallTo : psWalker->GetLeg()->uiCall;
		if (mpcWalkers->GetDrives()->GetWays()->GetEnd(uiTraffic)->bOutside)
		{
			return false;
		}
		AddParked(uiTraffic);
		return true;
	}

	if (psWalker->uiRide < mpcTraffic->NumVehicles())
	{
		Add(mpcTraffic->GetVehicle(psWalker->uiRide)->sPlace, 0, WY_Ride);
		return mpcTraffic->GetVehicle(psWalker->uiRide)->uiLane != CITY_NONE;
	}
	uiTrain = psWalker->uiRide - mpcTraffic->NumVehicles();
	for (i = 0; i < TRAIN_PARTS; i++)
	{
		if (GetRides()->GetRailway()->GetPart(uiTrain, (TRAIN_PARTS / 2 + i) % TRAIN_PARTS, &sPlace, &uiHeading))
		{
			Add(sPlace, 0, WY_Ride);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What's left of the leg that they're on, by the steps that they hold.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddNow(SCityWalker* psWalker, uint16 uiWho)
{
	SRouteLeg*	psLeg;

	psLeg = psWalker->GetLeg();
	if (psWalker->uiLeg == WK_Hidden)
	{
		AddLater(psWalker, uiWho, psLeg);
		return;
	}
	BeginPart(GetLegKind(psLeg->uiKind));
	switch (psWalker->uiLeg)
	{
	case WK_Street:
		Add(psWalker->sNext, 0, WY_Street);
		AddSteps(psWalker, psWalker->uiStep + 1);
		break;
	case WK_Indoors:
	case WK_Over:
		Add(psWalker->sNext, psWalker->iStorey, WY_Indoors);
		AddSteps(psWalker, psWalker->uiStep + 1);
		break;
	case WK_Climbing:
		Add(psWalker->sNext, psWalker->iStorey, WY_Climb);
		AddClimb(&psWalker->asClimb, psWalker->uiStep + 1, psWalker->iStorey);
		break;
	case WK_AtStop:
		Add(psWalker->sNext, 0, WY_Street);
		AddUpToRide(psWalker, uiWho, psWalker->uiStep + 1);
		AddRide(psWalker, uiWho);
		break;
	case WK_GettingOn:
		Add(psWalker->sNext, 0, WY_Street);
		AddRide(psWalker, uiWho);
		break;
	case WK_Riding:
		AddRestOfRide(psWalker, uiWho);
		break;
	case WK_GettingOff:
		Add(psWalker->sNext, 0, WY_Street);
		AddDownFromRide(psWalker, uiWho, psWalker->uiStep - 1);
		break;
	case WK_ToVehicle:
		Add(psWalker->sNext, 0, WY_Street);
		AddToVehicle(psLeg->uiCall, psWalker->uiStep + 1);
		AddDrive(psWalker);
		break;
	case WK_GettingIn:
		AddDrive(psWalker);
		break;
	case WK_Driving:
		if (mpcWalkers->GetDrives()->GetTraffic(psLeg->uiLine) != CITY_NONE)
		{
			AddTraffic(mpcTraffic->GetVehicle(mpcWalkers->GetDrives()->GetTraffic(psLeg->uiLine)), CITY_NONE);
			AddFromVehicle(psWalker, psLeg->uiCallTo, mpcWalkers->GetDrives()->GetWays()->GetFeet()->Get(psLeg->uiCallTo)->iTurns - 1);
		}
		else if (mpcWalkers->GetDrives()->IsThere(psLeg->uiLine))
		{
			AddFromVehicle(psWalker, psLeg->uiCallTo, mpcWalkers->GetDrives()->GetWays()->GetFeet()->Get(psLeg->uiCallTo)->iTurns - 1);
		}
		else
		{
			AddDrive(psWalker);
		}
		break;
	case WK_FromVehicle:
		Add(psWalker->sNext, 0, WY_Street);
		AddFromVehicle(psWalker, psLeg->uiCallTo, psWalker->uiStep - 1);
		break;
	default:
		break;
	}
	EndPart();
}


//////////////////////////////////////////////////////////////////////////
//
// The legs after the one that they're on.  They're as they were found the last time if it's still the same trip.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddAllLater(SCityWalker* psWalker, uint16 uiWho)
{
	SWayPart*	psPart;
	size		uiPoints;
	size		uiParts;
	size		ui;

	uiPoints = masPoints.NumElements() - 1;
	uiParts = masParts.NumElements();
	if (IsLaterKept(psWalker, uiWho))
	{
		for (ui = 0; ui < masLater.NumElements(); ui++)
		{
			masPoints.Add(masLater.Get(ui));
		}
		for (ui = 0; ui < masLaterParts.NumElements(); ui++)
		{
			psPart = masParts.Add(masLaterParts.Get(ui));
			psPart->uiFrom += uiPoints;
			psPart->uiTo += uiPoints;
		}
		return;
	}

	miFound++;
	for (ui = psWalker->uiRoute + 1; ui < psWalker->asRoute.NumElements(); ui++)
	{
		AddLater(psWalker, uiWho, psWalker->asRoute.Get(ui));
	}
	muiWho = uiWho;
	muiRoute = psWalker->uiRoute;
	masRoute.ReInit();
	for (ui = 0; ui < psWalker->asRoute.NumElements(); ui++)
	{
		masRoute.Add(psWalker->asRoute.Get(ui));
	}
	masLater.ReInit();
	for (ui = uiPoints + 1; ui < masPoints.NumElements(); ui++)
	{
		masLater.Add(masPoints.Get(ui));
	}
	masLaterParts.ReInit();
	for (ui = uiParts; ui < masParts.NumElements(); ui++)
	{
		psPart = masLaterParts.Add(masParts.Get(ui));
		psPart->uiFrom -= uiPoints;
		psPart->uiTo -= uiPoints;
	}
}
bool CWayPoints::IsLaterKept(SCityWalker* psWalker, uint16 uiWho)
{
	size	ui;

	if ((muiWho != uiWho) || (muiRoute != psWalker->uiRoute) || (masRoute.NumElements() != psWalker->asRoute.NumElements()))
	{
		return false;
	}
	for (ui = 0; (ui < masRoute.NumElements()) && (memcmp(masRoute.Get(ui), psWalker->asRoute.Get(ui), sizeof(SRouteLeg)) == 0); ui++)
	{
	}
	return ui == masRoute.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// A leg that they aren't on yet, or that nobody sees them on, from its beginning.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddLater(SCityWalker* psWalker, uint16 uiWho, SRouteLeg* psLeg)
{
	bool	bFound;

	msLater.sKeep = psWalker->sKeep;
	msLater.uiShuns = psWalker->uiShuns;
	msLater.uiCutsFrom = psWalker->uiCutsFrom;
	msLater.bGoods = psWalker->bGoods;
	msLater.bLeaves = psWalker->bLeaves;
	msLater.uiRoute = 0;
	msLater.asRoute.ReInit();
	msLater.asRoute.Add(psLeg);
	if (psLeg->uiKind == RL_Climb)
	{
		if (!psWalker->bClimbs || psWalker->asClimb.IsEmpty())
		{
			AddStraight(WY_Climb, psLeg->sTo);
			return;
		}
		BeginPart(WY_Climb);
		AddClimb(&psWalker->asClimb, 0, GetWayStorey(psLeg->sFrom));
		EndPart();
		return;
	}

	BeginPart(GetLegKind(psLeg->uiKind));
	bFound = true;
	switch (psLeg->uiKind)
	{
	case RL_Street:
		msLater.uiLeg = WK_Street;
		bFound = mpcWalkers->GetPaths()->FindWay(&msLater.asWay, GetPlaceCell(psLeg->sFrom), GetPlaceCell(psLeg->sTo), msLater.uiShuns);
		if (bFound)
		{
			mpcWalkers->GetRoadside()->CutAcross(&msLater);
			mpcWalkers->GetWayRooms()->Straighten(&msLater);
			AddSteps(&msLater, 0);
		}
		break;
	case RL_Indoors:
		msLater.uiLeg = WK_Indoors;
		Add(GetPlaceSpot(psLeg->sFrom), GetWayStorey(psLeg->sFrom), WY_Indoors);
		bFound = mpcWalkers->GetWays()->FindWay(&msLater.asIndoors, psLeg->sFrom, psLeg->sTo, msLater.bGoods);
		if (bFound)
		{
			AddSteps(&msLater, 0);
		}
		break;
	case RL_Over:
		msLater.uiLeg = WK_Over;
		AddSteps(&msLater, 0);
		break;
	case RL_Escape:
		mpcWalkers->GetRoutes()->GetEscapes()->GetWayDown(&msLater.asClimb, psLeg->uiCrossing, GetWayStorey(psLeg->sFrom));
		AddClimb(&msLater.asClimb, 0, GetWayStorey(psLeg->sFrom));
		break;
	case RL_Ride:
		AddUpToRide(&msLater, uiWho, 0);
		AddRide(&msLater, uiWho);
		break;
	case RL_Drive:
		AddToVehicle(psLeg->uiCall, 0);
		AddDrive(&msLater);
		break;
	default:
		break;
	}
	if (!bFound)
	{
		Add(GetPlaceSpot(psLeg->sTo), GetWayStorey(psLeg->sTo), WY_Unknown);
		masParts.Tail()->bStraight = true;
	}
	EndPart();
}


//////////////////////////////////////////////////////////////////////////
//
// A part that's only to where it ends.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddStraight(EWayKind eKind, SPlace sTo)
{
	BeginPart(eKind);
	masParts.Tail()->bStraight = true;
	Add(GetPlaceSpot(sTo), GetWayStorey(sTo), eKind);
	EndPart();
}


//////////////////////////////////////////////////////////////////////////
//
// From one of the steps that they've still to take of a street, of a building or over a walkway.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddSteps(SCityWalker* psWalker, size uiFrom)
{
	EWayKind	eKind;
	int32		iStorey;
	size		ui;

	eKind = (psWalker->uiLeg == WK_Street) ? WY_Street : WY_Indoors;
	iStorey = (psWalker->uiLeg == WK_Over) ? GetWayStorey(psWalker->GetLeg()->sFrom) : 0;
	for (ui = uiFrom; ui < mpcWalkers->GetWayRooms()->NumSteps(psWalker); ui++)
	{
		iStorey = (psWalker->uiLeg == WK_Indoors) ? psWalker->asIndoors.Get(ui)->iStorey : iStorey;
		Add(mpcWalkers->GetWayRooms()->GetStepSpot(psWalker, ui), iStorey, eKind);
	}
}
void CWayPoints::AddClimb(CArrayTemplate<SInt32Vec3>* pasClimb, size uiFrom, int32 iStorey)
{
	size	ui;

	for (ui = uiFrom; ui < pasClimb->NumElements(); ui++)
	{
		Add(*pasClimb->Get(ui), iStorey, WY_Climb);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CCityRides* CWayPoints::GetRides(void) { return mpcWalkers->GetRoutes()->GetRides(); }


//////////////////////////////////////////////////////////////////////////
//
// By the turns from one of them on to where they wait for it, and back from one of them to the pavement.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddUpToRide(SCityWalker* psWalker, uint16 uiWho, int32 iFrom)
{
	SRouteLeg*	psLeg;
	uint16		uiStop;
	int32		i;

	psLeg = psWalker->GetLeg();
	uiStop = GetRides()->FindStop(psLeg->uiLine, psLeg->uiCall);
	for (i = iFrom; i < GetRides()->GetStops()->NumTurns(uiStop); i++)
	{
		Add(GetRides()->GetStops()->GetTurn(uiStop, GetPlaceCell(psLeg->sFrom), i, uiWho, psWalker->sKeep), 0, WY_Street);
	}
}
void CWayPoints::AddDownFromRide(SCityWalker* psWalker, uint16 uiWho, int32 iFrom)
{
	SRouteLeg*	psLeg;
	uint16		uiStop;
	int32		i;

	psLeg = psWalker->GetLeg();
	uiStop = GetRides()->FindStop(psLeg->uiLine, psLeg->uiCallTo);
	for (i = iFrom; i >= 0; i--)
	{
		Add(GetRides()->GetStops()->GetTurn(uiStop, GetPlaceCell(psLeg->sTo), i, uiWho, psWalker->sKeep), 0, WY_Street);
	}
	Add(GetSpot(psWalker, psLeg->sTo), 0, WY_Street);
}


//////////////////////////////////////////////////////////////////////////
//
// From where they wait for it until they're off it again.  A platform's as long as its train, and along straight rails from the next, so a train's way
// is from the door at the one to the door at the other.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddRide(SCityWalker* psWalker, uint16 uiWho)
{
	SRouteLeg*	psLeg;
	SBusCall*	psCall;
	uint16		uiStop;

	if (psWalker->bOnDuty)
	{
		return;		//They only go up there.
	}
	psLeg = psWalker->GetLeg();
	if (!GetRides()->IsTrain(psLeg->uiLine))
	{
		psCall = mpcTraffic->GetBuses()->GetRounds()->GetCall(psLeg->uiLine, psLeg->uiCall);
		AddBusLanes(psLeg->uiLine, psCall->uiLane, psCall->iAlong, psLeg->uiCallTo, WY_Ride);
		AddDownFromRide(psWalker, uiWho, -1);
		return;
	}
	uiStop = GetRides()->FindStop(psLeg->uiLine, psLeg->uiCall);
	Add(GetRides()->GetStops()->GetDoors(uiStop, GetPlaceCell(psLeg->sFrom), uiWho, psWalker->sKeep), 0, WY_Street);
	AddByTrain(psWalker, uiWho);
}
void CWayPoints::AddRestOfRide(SCityWalker* psWalker, uint16 uiWho)
{
	SCityVehicle*	psBus;

	if (psWalker->uiRide >= mpcTraffic->NumVehicles())
	{
		AddByTrain(psWalker, uiWho);
		return;
	}
	psBus = mpcTraffic->GetVehicle(psWalker->uiRide);
	if (psWalker->bDrives || psWalker->bLeaves)
	{
		AddTraffic(psBus, psWalker->bDrives ? psBus->uiCall : mpcTraffic->GetBuses()->GetRounds()->NumCalls(psBus->uiLine));
		return;
	}
	AddTraffic(psBus, psWalker->GetLeg()->uiCallTo);
	AddDownFromRide(psWalker, uiWho, -1);
}


//////////////////////////////////////////////////////////////////////////
//
// From the last point.  Whoever leaves the city by it goes to the end of the line.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddByTrain(SCityWalker* psWalker, uint16 uiWho)
{
	SRouteLeg*			psLeg;
	SRideStop*			psStop;
	SInt32Vec3			sTo;
	SInt32Vec3			sEnd;
	uint16				uiStop;
	bool				bAlongX;

	psLeg = psWalker->GetLeg();
	uiStop = GetRides()->FindStop(psLeg->uiLine, psLeg->uiCallTo);
	if (!psWalker->bLeaves)
	{
		sTo = GetRides()->GetStops()->GetDoors(uiStop, GetPlaceCell(psLeg->sTo), uiWho, psWalker->sKeep);
		Add(sTo, 0, WY_Ride);
		AddDownFromRide(psWalker, uiWho, GetRides()->GetStops()->NumTurns(uiStop) - 1);
		return;
	}
	psStop = GetRides()->GetStops()->Get(uiStop);
	bAlongX = GetRides()->GetLayout()->GetLines()->Get(GetRides()->GetLayout()->GetStations()->Get(psStop->uiStation)->uiLine)->bAlongX;
	sEnd.Init(0, 0, 0);
	if (psStop->uiPlatform == 1)
	{
		sEnd.Init(GetRides()->GetLayout()->GetWidth() * TRAFFIC_CELL - 1, GetRides()->GetLayout()->GetDepth() * TRAFFIC_CELL - 1, 0);
	}
	sTo = masPoints.Tail()->sPlace;
	sTo.x = bAlongX ? sEnd.x : sTo.x;
	sTo.y = bAlongX ? sTo.y : sEnd.y;
	Add(sTo, 0, WY_Ride);
}


//////////////////////////////////////////////////////////////////////////
//
// Along the lanes that a line's buses take, as far as one of its calls.  As many as there are is out of the city.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddBusLanes(uint16 uiLine, uint16 uiLane, int32 iAlong, uint16 uiCallTo, EWayKind eKind)
{
	CBusRounds*	pcRounds;
	SBusCall*	psCall;
	uint16		uiNext;
	size		ui;

	pcRounds = mpcTraffic->GetBuses()->GetRounds();
	psCall = (uiCallTo < pcRounds->NumCalls(uiLine)) ? pcRounds->GetCall(uiLine, uiCallTo) : NULL;
	for (ui = 0; ui < pcRounds->NumLanes(uiLine); ui++)
	{
		if ((psCall != NULL) && (psCall->uiLane == uiLane))
		{
			AddLane(uiLane, iAlong, psCall->iAlong, eKind);
			return;
		}
		AddLane(uiLane, iAlong, mpcTraffic->GetNetwork()->GetLane(uiLane)->iLength, eKind);
		uiNext = pcRounds->GetLaneAfter(uiLine, uiLane);
		if (uiNext == CITY_NONE)
		{
			return;
		}
		AddAcross(uiLane, uiNext, 0, eKind);
		uiLane = uiNext;
		iAlong = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By the turns from one of them on to where it's parked, and back from one of them to the pavement.  Nobody walks to one that's out of the city.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddToVehicle(uint16 uiPlace, int32 iFrom)
{
	CDriveWays*	pcWays;
	int32		i;

	pcWays = mpcTraffic->GetTrips()->GetDriveWays();
	for (i = iFrom; !pcWays->GetEnd(uiPlace)->bOutside && (i < pcWays->GetFeet()->Get(uiPlace)->iTurns); i++)
	{
		Add(pcWays->GetFeet()->GetTurn(uiPlace, i), 0, WY_Street);
	}
}
void CWayPoints::AddFromVehicle(SCityWalker* psWalker, uint16 uiPlace, int32 iFrom)
{
	CDriveWays*	pcWays;
	int32		i;

	pcWays = mpcTraffic->GetTrips()->GetDriveWays();
	if (pcWays->GetEnd(uiPlace)->bOutside)
	{
		return;
	}
	for (i = iFrom; i >= 0; i--)
	{
		Add(pcWays->GetFeet()->GetTurn(uiPlace, i), 0, WY_Street);
	}
	Add(GetSpot(psWalker, psWalker->GetLeg()->sTo), 0, WY_Street);
}


//////////////////////////////////////////////////////////////////////////
//
// All of a drive that hasn't begun, and from where it's parked then.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddDrive(SCityWalker* psWalker)
{
	CDriveWays*	pcWays;
	SRouteLeg*	psLeg;
	SDriveEnd*	psEnd;
	SDriveWay	sWay;
	uint16		auiLanes[DRIVE_LANES_MOST];
	int32		iAlong;

	pcWays = mpcTraffic->GetTrips()->GetDriveWays();
	psLeg = psWalker->GetLeg();
	if (psLeg->uiCall != psLeg->uiCallTo)
	{
		psEnd = pcWays->GetEnd(psLeg->uiCall);
		if (!pcWays->IsReached(psLeg->uiCall) || !pcWays->IsReached(psLeg->uiCallTo) || (pcWays->GetRoutes()->Find(psEnd->uiFromLane, psEnd->iFromAlong, psLeg->uiCallTo, auiLanes) == INT32_MAX))
		{
			Add(GetPlaceSpot(psLeg->sTo), GetWayStorey(psLeg->sTo), WY_Unknown);
			masParts.Tail()->bStraight = true;
			return;
		}
		iAlong = psEnd->iFromAlong;
		if (!psEnd->bOutside)
		{
			AddParked(psLeg->uiCall);
		}
		if (!psEnd->bOutside && !psEnd->bKerb && pcWays->FindWayOut(psLeg->uiCall, &sWay))
		{
			AddOffRoad(&sWay, 0);
			iAlong = psEnd->iAlong + DRIVE_JOINS;
		}
		AddTripLanes(auiLanes, 0, auiLanes[0], iAlong, psLeg->uiCallTo);
	}
	AddFromVehicle(psWalker, psLeg->uiCallTo, pcWays->GetFeet()->Get(psLeg->uiCallTo)->iTurns - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of what's parked in a place.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddParked(uint16 uiPlace) { Add(mpcTraffic->GetTrips()->GetDriveWays()->GetFeet()->GetVehicleAt(uiPlace), 0, WY_Drive); }


//////////////////////////////////////////////////////////////////////////
//
// From so far along a way off the road.  The points between its ends are always at the same places.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddOffRoad(SDriveWay* psWay, int32 iFrom)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sHeading;
	int32		iAt;

	for (iAt = (iFrom / WAY_ROLL_EVERY + 1) * WAY_ROLL_EVERY; iAt < psWay->iLength; iAt += WAY_ROLL_EVERY)
	{
		mpcTraffic->GetTrips()->GetDriveWays()->GetSpot(psWay, iAt, &sPlace, &sHeading);
		Add(GetOnGround(sPlace), 0, WY_Drive);
	}
	mpcTraffic->GetTrips()->GetDriveWays()->GetSpot(psWay, psWay->iLength, &sPlace, &sHeading);
	Add(GetOnGround(sPlace), 0, WY_Drive);
}


//////////////////////////////////////////////////////////////////////////
//
// From somewhere along the one of them that iAt is, which may be the lane beside that, to a place to park.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddTripLanes(const uint16* puiLanes, int32 iAt, uint16 uiLane, int32 iAlong, uint16 uiTo)
{
	SDriveEnd*	psEnd;
	SDriveWay	sWay;

	for (; (iAt + 1 < DRIVE_LANES_MOST) && (puiLanes[iAt + 1] != CITY_NONE); iAt++)
	{
		AddLane(uiLane, iAlong, mpcTraffic->GetNetwork()->GetLane(uiLane)->iLength, WY_Drive);
		AddAcross(uiLane, puiLanes[iAt + 1], 0, WY_Drive);
		uiLane = puiLanes[iAt + 1];
		iAlong = 0;
	}

	psEnd = mpcTraffic->GetTrips()->GetDriveWays()->GetEnd(uiTo);
	if (psEnd->bOutside)
	{
		AddLane(uiLane, iAlong, mpcTraffic->GetNetwork()->GetLane(uiLane)->iLength, WY_Drive);
	}
	else if (psEnd->bKerb)
	{
		AddLane(uiLane, iAlong, psEnd->iAlong - WAY_LANE_EVERY, WY_Drive);		//It goes over to the kerb on the way there.
		AddParked(uiTo);
	}
	else if (mpcTraffic->GetTrips()->GetDriveWays()->FindWayIn(uiTo, &sWay))
	{
		AddLane(uiLane, iAlong, psEnd->iAlong + (psEnd->bBacked ? DRIVE_LEAVES : -DRIVE_LEAVES), WY_Drive);
		AddOffRoad(&sWay, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From where it is.  uiCallTo's what a bus is followed to, and CITY_NONE for anything else.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddTraffic(SCityVehicle* psVehicle, uint16 uiCallTo)
{
	CBusRounds*	pcRounds;
	EWayKind	eKind;
	uint16		uiLane;
	int32		iAlong;
	size		ui;

	if (psVehicle->uiTrip != CITY_NONE)
	{
		AddTrip(psVehicle, mpcTraffic->GetTrips()->GetOf(psVehicle));
		return;
	}
	if (psVehicle->uiLane == CITY_NONE)
	{
		return;
	}
	if (uiCallTo == CITY_NONE)
	{
		AddAbout(psVehicle);
		return;
	}

	eKind = (EWayKind)masParts.Tail()->uiKind;
	uiLane = psVehicle->uiLane;
	iAlong = psVehicle->iAlong;
	pcRounds = mpcTraffic->GetBuses()->GetRounds();
	for (ui = 0; (ui < pcRounds->NumLanes(psVehicle->uiLine)) && (pcRounds->GetLane(psVehicle->uiLine, ui) != uiLane); ui++)
	{
	}
	if (psVehicle->bCrossing || ((ui == pcRounds->NumLanes(psVehicle->uiLine)) && (psVehicle->uiNext != CITY_NONE)))
	{
		if (!psVehicle->bCrossing)
		{
			AddLane(uiLane, iAlong, mpcTraffic->GetNetwork()->GetLane(uiLane)->iLength, eKind);		//It's gone over to the other lane, round something.
		}
		AddAcross(uiLane, psVehicle->uiNext, psVehicle->bCrossing ? iAlong : 0, eKind);
		uiLane = psVehicle->uiNext;
		iAlong = 0;
	}
	AddBusLanes(psVehicle->uiLine, uiLane, iAlong, uiCallTo, eKind);
}


//////////////////////////////////////////////////////////////////////////
//
// What's left of a trip from one place to park to another.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddTrip(SCityVehicle* psVehicle, SCityTrip* psTrip)
{
	SDriveEnd*	psEnd;
	int32		iAt;

	switch (psTrip->uiState)
	{
	case TS_ComingOut:
		psEnd = mpcTraffic->GetTrips()->GetDriveWays()->GetEnd(psTrip->uiFrom);
		if (!psEnd->bKerb)
		{
			AddOffRoad(&psTrip->sWay, psTrip->iGone);
		}
		AddTripLanes(psTrip->auiLanes, 0, psTrip->auiLanes[0], psEnd->iAlong + (psEnd->bKerb ? 0 : DRIVE_JOINS), psTrip->uiTo);
		return;
	case TS_OnRoad:
	case TS_SettingOff:
		iAt = psTrip->uiAt;
		if ((psVehicle->uiLane != CITY_NONE) && !psVehicle->bCrossing)
		{
			AddTripLanes(psTrip->auiLanes, iAt, psVehicle->uiLane, psVehicle->iAlong, psTrip->uiTo);
			return;
		}
		if (psVehicle->uiNext == CITY_NONE)
		{
			return;
		}
		if (psVehicle->uiLane != CITY_NONE)
		{
			AddAcross(psVehicle->uiLane, psVehicle->uiNext, psVehicle->iAlong, WY_Drive);
		}
		else
		{
			Add(GetOnLane(psVehicle->uiNext, 0), 0, WY_Drive, true);
		}
		iAt += ((psTrip->auiLanes[iAt] != psVehicle->uiNext) && (iAt + 1 < DRIVE_LANES_MOST) && (psTrip->auiLanes[iAt + 1] != CITY_NONE)) ? 1 : 0;
		AddTripLanes(psTrip->auiLanes, iAt, psVehicle->uiNext, 0, psTrip->uiTo);
		return;
	case TS_GoingIn:
		AddOffRoad(&psTrip->sWay, psTrip->iGone);
		return;
	default:
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What only drives about: to the end of its lane, and along the next if it has chosen that.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddAbout(SCityVehicle* psVehicle)
{
	STrafficLane*	psLane;

	psLane = mpcTraffic->GetNetwork()->GetLane(psVehicle->uiLane);
	if (!psVehicle->bCrossing)
	{
		AddLane(psVehicle->uiLane, psVehicle->iAlong, psLane->iLength, WY_Drive);
	}
	if ((psVehicle->uiNext != CITY_NONE) && (psLane->uiTo != CITY_NONE))
	{
		AddAcross(psVehicle->uiLane, psVehicle->uiNext, psVehicle->bCrossing ? psVehicle->iAlong : 0, WY_Drive);
		AddLane(psVehicle->uiNext, 0, mpcTraffic->GetNetwork()->GetLane(psVehicle->uiNext)->iLength, WY_Drive);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere along a lane, as high as what's driven there.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CWayPoints::GetOnLane(uint16 uiLane, int32 iAlong)
{
	SInt32Vec2	sPlace;

	sPlace = mpcTraffic->GetNetwork()->GetLanePlace(uiLane, iAlong);
	return SInt32Vec3(sPlace.x, sPlace.y, mpcTraffic->GetLaneHeight(uiLane, iAlong));
}


//////////////////////////////////////////////////////////////////////////
//
// The points between its ends are always at the same places.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddLane(uint16 uiLane, int32 iFrom, int32 iTo, EWayKind eKind)
{
	int32	iAt;

	if (iTo <= iFrom)
	{
		return;
	}
	for (iAt = (iFrom / WAY_LANE_EVERY + 1) * WAY_LANE_EVERY; iAt < iTo; iAt += WAY_LANE_EVERY)
	{
		Add(GetOnLane(uiLane, iAt), 0, eKind);
	}
	Add(GetOnLane(uiLane, iTo), 0, eKind);
}


//////////////////////////////////////////////////////////////////////////
//
// Over the junction at the end of one lane and onto another, or out of the city by the one and back by the other.
//
//////////////////////////////////////////////////////////////////////////
void CWayPoints::AddAcross(uint16 uiLane, uint16 uiNext, int32 iFrom, EWayKind eKind)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sHeading;
	int32		iLength;
	int32		i;

	if (mpcTraffic->GetNetwork()->GetLane(uiLane)->uiTo == CITY_NONE)
	{
		Add(GetOnLane(uiNext, 0), 0, eKind, true);
		return;
	}
	iLength = mpcTraffic->GetNetwork()->GetWayLength(uiLane, uiNext);
	for (i = iFrom * WAY_ACROSS_POINTS / iLength + 1; i < WAY_ACROSS_POINTS; i++)
	{
		sPlace = mpcTraffic->GetNetwork()->GetWayPlace(uiLane, uiNext, i * iLength / WAY_ACROSS_POINTS, iLength, &sHeading);
		Add(GetOnGround(sPlace), 0, eKind);
	}
	Add(GetOnLane(uiNext, 0), 0, eKind);
}


//////////////////////////////////////////////////////////////////////////
//
// What a leg of a trip is for the most part.
//
//////////////////////////////////////////////////////////////////////////
EWayKind GetLegKind(uint8 uiLeg)
{
	switch (uiLeg)
	{
	case RL_Indoors:
	case RL_Over:	return WY_Indoors;
	case RL_Climb:
	case RL_Escape:	return WY_Climb;
	case RL_Ride:	return WY_Ride;
	case RL_Drive:	return WY_Drive;
	default:		return WY_Street;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetWayKindName(uint8 uiKind)
{
	switch (uiKind)
	{
	case WY_Street:		return "on foot";
	case WY_Indoors:	return "indoors";
	case WY_Climb:		return "climbing";
	case WY_Ride:		return "riding";
	case WY_Drive:		return "driving";
	default:			return "not found yet";
	}
}

