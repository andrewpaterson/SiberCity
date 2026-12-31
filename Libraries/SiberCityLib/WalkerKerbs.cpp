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
#include "CityWalkers.h"
#include "CityUnits.h"


#define KERB_NEAR	50					//Ticks from a kerb that someone who's running looks how to get across the road,
#define ROAD_WIDE	(7 * TRAFFIC_CELL)	//Wide enough to stand in the middle of, between those who go one way and the other.
#define MIDDLE_LONG		200					//Ticks that they stand there, and then only what moves is waited for.
#define MIDDLE_LONGEST		(3 * 820)			//Ticks, three rounds of the lights, until they squeeze between those that stand there as close as they can.
#define VEHICLE_NEAR	150			//How far before the game cells that something drives through on the pavement they stop.


//////////////////////////////////////////////////////////////////////////
//
// Whether they're at a kerb and can't cross the road yet.  Whoever's running doesn't mind the lights, but only what's coming.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::MustWait(SCityWalker* psWalker)
{
	if ((mpcTraffic == NULL) || (psWalker->uiLeg != WK_Street) || ((size)psWalker->uiStep + 1 >= psWalker->asWay.NumElements()))
	{
		return false;
	}
	return (psWalker->bRunning || IsAtCut(psWalker)) ? !CanDash(psWalker, 0) : !mpcTraffic->CanCross(*psWalker->asWay.Get(psWalker->uiStep), *psWalker->asWay.Get(psWalker->uiStep + 1));
}


//////////////////////////////////////////////////////////////////////////
//
// The same, and they ask the lights for their turn.  It's only for the tick, as MustWait may be asked from any of the city's threads.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::WaitAtKerb(SCityWalker* psWalker)
{
	if (!MustWait(psWalker))
	{
		return false;
	}
	mpcTraffic->AskToWalk(*psWalker->asWay.Get(psWalker->uiStep + 1));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the next step would take them out in front of something that's crossing the pavement.  Whoever's in the road already goes on, as
// it waits for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsBeforeVehicle(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;
	SInt32Vec2	sAhead;
	int32		iFar;

	if ((mpcTraffic == NULL) || (psWalker->uiLeg != WK_Street) || IsOffKerb(psWalker))
	{
		return false;
	}
	sLine = psWalker->GetLine();
	iFar = GetWalkFar(psWalker->sNext, sLine);
	if (iFar == 0)
	{
		return false;
	}
	sAhead.Init(sLine.x + (psWalker->sNext.x - sLine.x) * Lesser(iFar, VEHICLE_NEAR) / iFar, sLine.y + (psWalker->sNext.y - sLine.y) * Lesser(iFar, VEHICLE_NEAR) / iFar);
	return !mpcTraffic->IsDriven(GetWalkCell(sLine)) && mpcTraffic->IsHeld(SInt32Vec2(sAhead.x / TRAFFIC_CELL, sAhead.y / TRAFFIC_CELL));
}


//////////////////////////////////////////////////////////////////////////
//
// The places on both sides of the crossing that they're on, or that their way's next step is onto.
//
//////////////////////////////////////////////////////////////////////////
void CCityWalkers::FindKerbs(SCityWalker* psWalker, SInt32Vec2* psFrom, SInt32Vec2* psTo)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	size		uiFrom;
	size		uiTo;

	uiFrom = psWalker->uiStep;
	while ((uiFrom > 0) && mcWayRooms.IsInTraffic(*psWalker->asWay.Get(uiFrom)))
	{
		uiFrom--;
	}
	uiTo = uiFrom + 1;
	while ((uiTo + 1 < psWalker->asWay.NumElements()) && mcWayRooms.IsInTraffic(*psWalker->asWay.Get(uiTo)))
	{
		uiTo++;
	}
	sFrom = mcWayRooms.GetStreetSpot(psWalker, uiFrom);
	sTo = mcWayRooms.GetStreetSpot(psWalker, uiTo);
	psFrom->Init(sFrom.x + psWalker->sPassing.sAside.x, sFrom.y + psWalker->sPassing.sAside.y);
	psTo->Init(sTo.x + psWalker->sPassing.sAside.x, sTo.y + psWalker->sPassing.sAside.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's at a kerb in iAfter ticks can run across the road there, or as far as the middle of a wide one.  True if it isn't
// a kerb.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::CanDash(SCityWalker* psWalker, int32 iAfter)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		iPace;
	bool		bCut;

	if (GetKerb(psWalker) == WB_None)
	{
		return true;
	}
	FindKerbs(psWalker, &sFrom, &sTo);
	iPace = psWalker->uiPace * RUN_FASTER;
	bCut = IsAtCut(psWalker);
	return mpcTraffic->IsClear(sFrom, sTo, iPace, iAfter, bCut) || ((GetLongerWay(sTo, sFrom) >= ROAD_WIDE) &&
		mpcTraffic->IsClear(sFrom, SInt32Vec2((sFrom.x + sTo.x) / 2, (sFrom.y + sTo.y) / 2), iPace, iAfter, bCut));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's running would come to the middle of a wide road this tick, and has to let something by there.  Whoever has
// stood there for long goes on between those that stand in the road too, but not through one until that has been in their way for longer.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsHeldInMiddle(SCityWalker* psWalker, int32 iPace)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	SInt32Vec3	sPlace;
	int32		iWide;
	int32		iFar;

	if (!IsUrgent(psWalker) || (mpcTraffic == NULL) || (psWalker->uiLeg != WK_Street) || (psWalker->uiStep == 0) || !mcWayRooms.IsInTraffic(*psWalker->asWay.Get(psWalker->uiStep)))
	{
		return false;
	}
	FindKerbs(psWalker, &sFrom, &sTo);
	sPlace = psWalker->sPlace;
	iWide = GetLongerWay(sTo, sFrom);
	iFar = GetLongerWay(GetFlat(sPlace), sFrom);
	if ((iWide < ROAD_WIDE) || (iFar > iWide / 2) || (iFar + iPace <= iWide / 2))
	{
		return false;
	}
	return !mpcTraffic->IsClear(GetFlat(sPlace), sTo, iPace, 0, mpcPaths->IsRoad(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL), psWalker->uiStood > MIDDLE_LONG) ||
		((psWalker->uiStood <= MIDDLE_LONGEST) && mpcTraffic->IsStandingBetween(GetFlat(sPlace), sTo));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone who's running is about to cross a road.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWalkers::IsNearKerb(SCityWalker* psWalker)
{
	EWayKerb	eKerb;

	eKerb = (psWalker->uiLeg == WK_Street) ? GetKerb(psWalker) : WB_None;
	return ((eKerb == WB_Road) || ((eKerb == WB_Crossing) && psWalker->bRunning)) && (GetWalkFar(psWalker->sNext, psWalker->GetLine()) <= KERB_NEAR * GetPace(psWalker));
}
