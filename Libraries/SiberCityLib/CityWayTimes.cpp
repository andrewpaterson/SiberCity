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
//////////////////////////////////////////////////////////////////////////
//
// How long it takes somebody from one place to another, reckoned from how far it is and not looked for.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityWayTimes.h"
#include "ServiceHours.h"


#define WAY_LONGEST				64
#define WAY_LEARNT_FROM			20		//Minutes.  Nothing's learnt from less of a walk.
#define WAY_ROUND(FAR)			((FAR) * 5 / 4)	//Straight there, and the ways round and waiting to cross.
#define WAY_ROUND_INDOORS(FAR)	((FAR) * 5 / 4)	//The ways round there, and the others who are about.
#define FAR_MOST				60000
#define WAY_WAITING(FAR)		((FAR) * 9 / 8)	//The way itself, and waiting to cross.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWayTimes::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	EndFromHome();
}


//////////////////////////////////////////////////////////////////////////
//
// How long the way to their post is, against what would be reckoned.
//
//////////////////////////////////////////////////////////////////////////
void CCityWayTimes::MeasureToWork(uint16 uiWho)
{
	SPlace	sHome;
	SPlace	sPost;
	int32	iReckoned;
	int32	iMeasured;

	sHome = mpcPeople->GetCreature(uiWho)->sHome;
	sPost = mpcPeople->GetWork()->GetOf(uiWho)->sPlace;
	mpcPeople->GetRecord(uiWho)->uiLonger = WAY_AS_RECKONED;
	SetRideMost(&mpcPeople->GetWork()->GetOf(uiWho)->sHours);
	iReckoned = GetDistance(uiWho, sHome, sPost);
	SetFromHome(uiWho);
	SetRideMost(&mpcPeople->GetWork()->GetOf(uiWho)->sHours);
	iMeasured = GetDistance(uiWho, sHome, sPost);
	EndFromHome();
	mpcPeople->GetRecord(uiWho)->uiLonger = (uint8)Lesser(Greater(iMeasured * WAY_AS_RECKONED / Greater(iReckoned, 1), WAY_AS_RECKONED / 2), WAY_LONGEST);
}


//////////////////////////////////////////////////////////////////////////
//
// One who's walked to work or to school knows better how long it takes.
//
//////////////////////////////////////////////////////////////////////////
void CCityWayTimes::Learn(uint16 uiWho)
{
	SDoing*	psDoing;
	uint8*	puiLonger;
	uint16	uiPost;
	int32	iReckoned;
	int32	iTook;
	int32	iLonger;

	psDoing = mpcPeople->GetSteps()->Get(uiWho);
	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	if ((uiPost == BEHAVIOUR_NONE) || !psDoing->sPlace.Is(mpcPeople->GetWork()->Get(uiPost)->sPlace))
	{
		return;
	}
	puiLonger = &mpcPeople->GetRecord(uiWho)->uiLonger;
	iReckoned = (int32)(uint16)(psDoing->uiEnds - psDoing->uiBegan);
	iTook = (int32)(uint16)(mpcPeople->GetNow() - psDoing->uiBegan);
	if (iReckoned < WAY_LEARNT_FROM)
	{
		return;
	}
	iLonger = Lesser(Greater(iTook * *puiLonger / iReckoned, WAY_AS_RECKONED / 2), WAY_LONGEST);
	*puiLonger = (uint8)((*puiLonger * 3 + iLonger + 2) / 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Along the streets as fine cells of walking, that it's iWalk of on foot: less if there's a bus that's sooner, for whoever sets out now.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWayTimes::GetFarByAny(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk) { return GetFarOrRide(uiWho, iWalk, GetServiceTicks(GetRideTicks(sFrom, sTo), mpcPeople->GetMinuteOfDay())); }


//////////////////////////////////////////////////////////////////////////
//
// How long it takes by bus or train while they run, or INT32_MAX if it can't be gone by any or is too near for it.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWayTimes::GetRideTicks(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	if ((mpcPeople->GetParts()->pcRoutes == NULL) || (mpcPeople->GetParts()->pcRoutes->GetRides() == NULL) || (GetCellsApart(sFrom, sTo) < ROUTE_RIDE_FAR))
	{
		return INT32_MAX;
	}
	return mpcPeople->GetParts()->pcRoutes->GetRides()->GetWays()->GetTicks(sFrom, sTo);
}


//////////////////////////////////////////////////////////////////////////
//
// What such a ride takes them on their way to somewhere, or INT32_MAX if none runs then.  They set out for work from home so as to be there when it begins, if it
// hasn't yet, and not now.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWayTimes::GetRideFor(uint16 uiWho, SPlace sGoal, SInt32Vec2 sFrom, int32 iRide)
{
	SPost*	psPost;
	int32	iUntil;

	if ((iRide == INT32_MAX) || (miRideMost >= 0))
	{
		return ((iRide != INT32_MAX) && (iRide <= miRideMost * TICKS_IN_MINUTE)) ? iRide : INT32_MAX;
	}
	if ((mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (GetCellsApart(sFrom, mpcPeople->GetHomeCell(uiWho)) == 0))
	{
		psPost = mpcPeople->GetWork()->GetOf(uiWho);
		iUntil = (psPost->sHours.uiFrom - mpcPeople->GetMinuteOfDay() + MINUTES_IN_DAY) % MINUTES_IN_DAY;
		if (psPost->sPlace.Is(sGoal) && (iUntil * TICKS_IN_MINUTE >= iRide) && (iUntil <= MINUTES_IN_DAY - (psPost->sHours.uiTo - psPost->sHours.uiFrom + MINUTES_IN_DAY) % MINUTES_IN_DAY))
		{
			return ((psPost->sHours.uiFrom - SERVICE_FROM) * TICKS_IN_MINUTE >= iRide) ? iRide : INT32_MAX;
		}
	}
	return GetServiceTicks(iRide, mpcPeople->GetMinuteOfDay());
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is on foot, or as good as if the ride is sooner for them and they can pay for it.  Whoever looks for work will have the money once
// they've been paid.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWayTimes::GetFarOrRide(uint16 uiWho, int32 iWalk, int32 iRide)
{
	return ((iRide != INT32_MAX) && (mbFromHome || mpcPeople->CanPayToRide(uiWho))) ? Lesser(iWalk, iRide * mpcPeople->GetWalkers()->Get(uiWho)->uiPace / WALK_UNITS) : iWalk;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, or by their own car if they can have that and would sooner.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWayTimes::GetFarForThem(uint16 uiWho, SPlace sGoal, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk) { return GetFarByCar(uiWho, sFrom, sTo, GetFarOrRide(uiWho, iWalk, GetRideFor(uiWho, sGoal, sFrom, GetRideTicks(sFrom, sTo)))); }
int32 CCityWayTimes::GetFarByCar(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iFar)
{
	int32	iTicks;
	int32	iByCar;

	iTicks = iFar * WALK_UNITS / mpcPeople->GetWalkers()->Get(uiWho)->uiPace;
	iByCar = mpcPeople->GetDrives()->Reckon(uiWho, sFrom, sTo, iTicks);
	return (iByCar != iTicks) ? iByCar * mpcPeople->GetWalkers()->Get(uiWho)->uiPace / WALK_UNITS : iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Until EndFromHome every way that's asked for is taken to begin there, by day unless SetRideMost says that they've less time for a ride.
//
//////////////////////////////////////////////////////////////////////////
void CCityWayTimes::SetFromHome(uint16 uiWho)
{
	mpcPeople->GetParts()->pcPaths->GetMeasures()->Measure(mpcPeople->GetHomeCell(uiWho));
	miRideMost = MINUTES_IN_DAY;
	mbFromHome = true;
}
void CCityWayTimes::EndFromHome(void)
{
	mbFromHome = false;
	miRideMost = -1;
}
void CCityWayTimes::SetRideMost(const STimetableEntry* psHours) { SetRideMost(GetRideMost(psHours)); }
void CCityWayTimes::SetRideMost(int32 iMinutes) { miRideMost = iMinutes; }
void CCityWayTimes::EndRideMost(void) { miRideMost = mbFromHome ? miRideMost : -1; }


//////////////////////////////////////////////////////////////////////////
//
// The same in game cells, from their home, which the paths have been measured from already.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWayTimes::GetFarFromHome(uint16 uiWho, SInt32Vec2 sTo)
{
	SInt32Vec2	sHome;

	sHome = mpcPeople->GetHomeCell(uiWho);
	return GetFarFromHome(uiWho, sHome, sTo, GetRideTicks(sHome, sTo));
}
int32 CCityWayTimes::GetFarFromHome(uint16 uiWho, SInt32Vec2 sHome, SInt32Vec2 sTo, int32 iRide)
{
	iRide = (iRide <= miRideMost * TICKS_IN_MINUTE) ? iRide : INT32_MAX;
	return GetFarByCar(uiWho, sHome, sTo, GetFarOrRide(uiWho, (int32)mpcPeople->GetParts()->pcPaths->GetMeasures()->GetMeasured(sTo) * PATTERN_SIZE, iRide)) / PATTERN_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Minutes at the pace they walk at, reckoned and not looked for.  How long it is to where they work they know by now.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWayTimes::GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	CIndoorWays*	pcWays;
	SInt32Vec2		sOne;
	SInt32Vec2		sOther;
	uint16			uiPost;
	int32			iFar;		//In fine cells.

	if (sFrom.Is(sTo))
	{
		return 0;
	}
	pcWays = mpcPeople->GetParts()->pcWays;
	if (pcWays->IsSameLot(sFrom, sTo))
	{
		iFar = WAY_ROUND_INDOORS(pcWays->GetFar(sFrom, sTo));
	}
	else
	{
		sOne = pcWays->GetDoors()->GetStreetCell(sFrom);
		sOther = pcWays->GetDoors()->GetStreetCell(sTo);
		iFar = WAY_ROUND_INDOORS(GetFarToDoor(sFrom) + GetFarToDoor(sTo));
		if (mbFromHome)
		{
			iFar += GetFarForThem(uiWho, sTo, sOne, sOther, WAY_WAITING(mpcPeople->GetParts()->pcPaths->GetMeasures()->GetMeasured(sOther) * PATTERN_SIZE));
		}
		else
		{
			uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
			iFar += GetFarForThem(uiWho, sTo, sOne, sOther, WAY_ROUND(GetCellsApart(sOne, sOther) * PATTERN_SIZE));
			if ((uiPost != BEHAVIOUR_NONE) && mpcPeople->GetWork()->Get(uiPost)->sPlace.Is(sTo))
			{
				iFar = iFar * mpcPeople->GetRecord(uiWho)->uiLonger / WAY_AS_RECKONED;
			}
		}
	}
	iFar = iFar * WALK_UNITS / (mpcPeople->GetWalkers()->Get(uiWho)->uiPace * TICKS_IN_MINUTE);
	return (uint16)Greater(Lesser(iFar, FAR_MOST), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Between somewhere indoors and the door to the street there, in fine cells.  0 outside.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWayTimes::GetFarToDoor(SPlace sPlace)
{
	uint16	uiDoor;

	uiDoor = mpcPeople->GetParts()->pcWays->GetDoors()->GetDoorOf(sPlace);
	return (uiDoor != CITY_NONE) ? mpcPeople->GetParts()->pcWays->GetFar(sPlace, MakeCityPlace(mpcPeople->GetParts()->pcWays->GetDoors()->Get(uiDoor)->sInside, 0)) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Minutes on foot along the streets to sPlace, from where the paths were last measured from (CFootPaths::Measure): somewhere at iFarThere fine
// cells from its door.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWayTimes::GetMeasured(uint16 uiWho, SPlace sPlace, int32 iFarThere)
{
	int32	iFar;

	iFar = WAY_ROUND_INDOORS(GetFarToDoor(sPlace) + iFarThere) + WAY_WAITING(mpcPeople->GetParts()->pcPaths->GetMeasures()->GetMeasured(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(sPlace)) * PATTERN_SIZE);
	iFar = iFar * WALK_UNITS / (mpcPeople->GetWalkers()->Get(uiWho)->uiPace * TICKS_IN_MINUTE);
	return (uint16)Greater(Lesser(iFar, FAR_MOST), 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWayTimes::MeasureHomes(uint16 uiWho, CArrayTemplate<uint16>* pauiLongest)
{
	SPlace	sPlace;
	SPlace	sPost;
	uint16	uiFar;
	uint16	ui;
	int32	iFarThere;

	sPost = mpcPeople->GetWork()->GetOf(uiWho)->sPlace;
	iFarThere = GetFarToDoor(sPost);
	mpcPeople->GetParts()->pcPaths->GetMeasures()->Measure(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(sPost));
	for (ui = 0; ui < pauiLongest->NumElements(); ui++)
	{
		if ((*pauiLongest->Get(ui) != BEHAVIOUR_NONE) && mpcPeople->FindDwellingPlace(ui, &sPlace))
		{
			uiFar = GetMeasured(uiWho, sPlace, iFarThere);
			*pauiLongest->Get(ui) = (uiFar > *pauiLongest->Get(ui)) ? uiFar : *pauiLongest->Get(ui);
		}
	}
}

