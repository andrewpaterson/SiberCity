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
#include "CitySides.h"
#include "CityTraffic.h"
#include "DriveWays.h"
#include "DriveRoutes.h"
#include "CityUnits.h"


#define DRIVE_TICKS_JUNCTION	90				//At each junction, usually.
#define DRIVE_TICKS_ODD		1500				//More, to turn from the lane that's not for it, across those beside it: only if there's hardly another way.
#define DRIVE_TICKS_CHANGE	120					//The same, if there's so much of the lane that it's in the right one by then,
#define DRIVE_CHANGE_FAR	(30 * TRAFFIC_CELL)	//as it nearly always is.
#define DRIVE_TICKS_QUEUE	30					//For each vehicle in a lane.
#define DRIVE_TICKS_AWAY	300					//Out of the city and back,
#define DRIVE_AWAY_SHUNNED	2700				//and how much longer the way inside has to be than that for it to be gone out by.
#define DRIVE_ROAD_WIDE		(9 * TRAFFIC_CELL)	//Farther than from any lane of a road to another.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveRoutes::Init(CDriveWays* pcWays)
{
	mpcWays = pcWays;
	maiTicks.Init();
	mauiBefore.Init();
	mauiDone.Init();
	mauiAway.Init();
	muiFromLane = CITY_NONE;
	miFromAlong = 0;
	miFromTicks = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveRoutes::Kill(void)
{
	mauiAway.Kill();
	mauiDone.Kill();
	mauiBefore.Kill();
	maiTicks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// About how long it takes along so much of a lane.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveRoutes::GetLaneTicks(uint16 uiLane, int32 iFar) { return Greater(iFar, 0) / mpcWays->GetTraffic()->GetNetwork()->GetLaneSpeed(mpcWays->GetTraffic()->GetNetwork()->GetLane(uiLane)); }


//////////////////////////////////////////////////////////////////////////
//
// To the end of a lane from the one before it, by going out of the city if bAway, if that's the best way there yet.  Whoever's in it already has to get
// out of it first.
//
//////////////////////////////////////////////////////////////////////////
void CDriveRoutes::TryLane(uint16 uiBefore, uint16 uiLane, int32 iTicks, bool bAway)
{
	iTicks += GetLaneTicks(uiLane, mpcWays->GetTraffic()->GetNetwork()->GetLane(uiLane)->iLength) + mpcWays->GetTraffic()->NumInLane(uiLane) * DRIVE_TICKS_QUEUE;
	if (iTicks < *maiTicks.Get(uiLane))
	{
		*maiTicks.Get(uiLane) = iTicks;
		*mauiBefore.Get(uiLane) = uiBefore;
		*mauiAway.Get(uiLane) = (uint8)(*mauiAway.Get(uiBefore) + (bAway ? 1 : 0));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over the junction that it goes to, any way but back, once it's been iFar along it.  Whoever goes straight on over it stays in the lane that it's
// in.  Whoever turns from the other can change to that on the way.
//
//////////////////////////////////////////////////////////////////////////
void CDriveRoutes::TryLanesAfter(uint16 uiLane, int32 iFar, int32 iTicks)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	uint16				uiNext;
	int32				iTurn;		//1 is right, 3 left.
	int32				iSide;
	int32				iOdd;
	int32				i;

	psLane = mpcWays->GetTraffic()->GetNetwork()->GetLane(uiLane);
	psJunction = mpcWays->GetTraffic()->GetNetwork()->GetJunction(psLane->uiTo);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iTurn = (iSide - psLane->uiSide + CS_Max) & (CS_Max - 1);
		iOdd = ((iTurn != 0) && (psJunction->aauiIn[GetOppositeSide(psLane->uiSide)][1] != CITY_NONE) && (psLane->uiLane != ((iTurn == 1) ? 1 : 0))) ? DRIVE_TICKS_ODD : 0;
		iOdd = ((iOdd != 0) && (psLane->uiBeside != CITY_NONE) && (iFar >= DRIVE_CHANGE_FAR)) ? DRIVE_TICKS_CHANGE : iOdd;
		for (i = 0; (i < TRAFFIC_LANES) && (iTurn != 2); i++)
		{
			uiNext = psJunction->aauiOut[iSide][i];
			if ((uiNext != CITY_NONE) && (mpcWays->GetTraffic()->GetNetwork()->GetLane(uiNext)->uiRoad == TR_Street) && ((iTurn != 0) || (i == psLane->uiLane) || (psJunction->aauiOut[iSide][1] == CITY_NONE)))
			{
				TryLane(uiLane, uiNext, iTicks + DRIVE_TICKS_JUNCTION + iOdd, false);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Out of the city by its end, and back in by the other side of the same road.
//
//////////////////////////////////////////////////////////////////////////
void CDriveRoutes::TryLanesBack(uint16 uiLane, int32 iTicks)
{
	STrafficLane*	psLane;
	STrafficLane*	psBack;
	SInt32Vec2		sStep;
	uint16			ui;

	psLane = mpcWays->GetTraffic()->GetNetwork()->GetLane(uiLane);
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	for (ui = 0; ui < mpcWays->GetTraffic()->GetNetwork()->NumLanes(); ui++)
	{
		psBack = mpcWays->GetTraffic()->GetNetwork()->GetLane(ui);
		if ((psBack->uiRoad == TR_Street) && (psBack->uiFrom == CITY_NONE) && (psBack->uiSide == GetOppositeSide(psLane->uiSide)) &&
			(abs(psBack->sStart.x - psLane->sStart.x - sStep.x * psLane->iLength) + abs(psBack->sStart.y - psLane->sStart.y - sStep.y * psLane->iLength) < DRIVE_ROAD_WIDE))
		{
			TryLane(uiLane, ui, iTicks + DRIVE_TICKS_AWAY + DRIVE_AWAY_SHUNNED, true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How long it is to the end of each lane from somewhere on one, until that of uiUntil's known, or all of them if that's CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CDriveRoutes::Reach(uint16 uiLane, int32 iAlong, uint16 uiUntil)
{
	uint16	ui;
	uint16	uiBest;
	int32	iTicks;
	int32	iLeft;

	//It may have to come round again to the one that it's on.
	maiTicks.ReInit();
	maiTicks.AddNum(mpcWays->GetTraffic()->GetNetwork()->NumLanes());
	mauiBefore.ReInit();
	mauiBefore.AddNum(mpcWays->GetTraffic()->GetNetwork()->NumLanes());
	for (ui = 0; ui < maiTicks.NumElements(); ui++)
	{
		*maiTicks.Get(ui) = INT32_MAX;
		*mauiBefore.Get(ui) = CITY_NONE;
	}
	mauiDone.ReInit();
	mauiDone.AddNum(maiTicks.NumElements());
	mauiDone.Zero();
	mauiAway.ReInit();
	mauiAway.AddNum(maiTicks.NumElements());
	mauiAway.Zero();
	uiBest = uiLane;
	iLeft = mpcWays->GetTraffic()->GetNetwork()->GetLane(uiLane)->iLength - iAlong;
	iTicks = GetLaneTicks(uiLane, iLeft);
	while (uiBest != CITY_NONE)
	{
		if (mpcWays->GetTraffic()->GetNetwork()->GetLane(uiBest)->uiTo != CITY_NONE)
		{
			TryLanesAfter(uiBest, (*mauiDone.Get(uiBest) == 0) ? iLeft : mpcWays->GetTraffic()->GetNetwork()->GetLane(uiBest)->iLength, iTicks);
		}
		else
		{
			TryLanesBack(uiBest, iTicks);
		}

		uiBest = CITY_NONE;
		iTicks = INT32_MAX;
		for (ui = 0; ui < maiTicks.NumElements(); ui++)
		{
			if ((*mauiDone.Get(ui) == 0) && (*maiTicks.Get(ui) < iTicks))
			{
				uiBest = ui;
				iTicks = *maiTicks.Get(ui);
			}
		}
		if (uiBest == uiUntil)
		{
			break;
		}
		if (uiBest != CITY_NONE)
		{
			*mauiDone.Get(uiBest) = 1;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the lanes from somewhere on one to a place's, by the way that takes the least.  pauiLanes has room for DRIVE_LANES_MOST, and is
// the lanes in order, with CITY_NONE after the last.  Returns about how many ticks that is, or INT32_MAX if there's no way.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveRoutes::Find(uint16 uiLane, int32 iAlong, uint16 uiTo, uint16* pauiLanes)
{
	SDriveEnd*			psEnd;
	uint16				ui;
	uint16				uiBest;
	int32				iTicks;
	int32				iLanes;
	int32				i;

	psEnd = mpcWays->GetEnd(uiTo);
	pauiLanes[0] = uiLane;
	for (i = 1; i < DRIVE_LANES_MOST; i++)
	{
		pauiLanes[i] = CITY_NONE;		//All of them are saved.
	}
	if ((uiLane == psEnd->uiLane) && (iAlong <= psEnd->iAlong - DRIVE_LEAVES))
	{
		return GetLaneTicks(uiLane, psEnd->iAlong - iAlong);
	}

	Reach(uiLane, iAlong, psEnd->uiLane);
	uiBest = psEnd->uiLane;
	iTicks = *maiTicks.Get(uiBest);
	if (iTicks == INT32_MAX)
	{
		return INT32_MAX;
	}

	//Back from there, and then the other way round.
	iLanes = 1;
	for (ui = *mauiBefore.Get(uiBest); (ui != uiLane) && (iLanes < DRIVE_LANES_MOST); ui = *mauiBefore.Get(ui))
	{
		iLanes++;
	}
	if (iLanes + 2 > DRIVE_LANES_MOST)
	{
		return INT32_MAX;
	}
	ui = uiBest;
	for (i = iLanes; i > 0; i--)
	{
		pauiLanes[i] = ui;
		ui = *mauiBefore.Get(ui);
	}
	return GetTicksAlong(psEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// From one place to another, with what it takes to come out and go in.  INT32_MAX if there's no way.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveRoutes::GetTicks(uint16 uiFrom, uint16 uiTo)
{
	uint16	auiLanes[DRIVE_LANES_MOST];
	int32	iTicks;

	if (!mpcWays->IsReached(uiFrom) || !mpcWays->IsReached(uiTo))
	{
		return INT32_MAX;
	}
	iTicks = Find(mpcWays->GetEnd(uiFrom)->uiFromLane, mpcWays->GetEnd(uiFrom)->iFromAlong, uiTo, auiLanes);
	return (iTicks == INT32_MAX) ? INT32_MAX : iTicks + mpcWays->GetEnd(uiFrom)->iTicks + mpcWays->GetEnd(uiTo)->iTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// How long it is to a place on a lane whose end is known: without what going out of the city was only shunned by.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveRoutes::GetTicksAlong(SDriveEnd* psEnd) { return *maiTicks.Get(psEnd->uiLane) - *mauiAway.Get(psEnd->uiLane) * DRIVE_AWAY_SHUNNED - GetLaneTicks(psEnd->uiLane, mpcWays->GetTraffic()->GetNetwork()->GetLane(psEnd->uiLane)->iLength - psEnd->iAlong); }


//////////////////////////////////////////////////////////////////////////
//
// Looks for the way from one place to all others at once, for whoever has to choose from many: GetTicksReached is the same as GetTicks from it
// then, until another way's looked for.
//
//////////////////////////////////////////////////////////////////////////
void CDriveRoutes::ReachFrom(uint16 uiFrom)
{
	muiFromLane = CITY_NONE;
	if (mpcWays->IsReached(uiFrom))
	{
		ReachFromLane(mpcWays->GetEnd(uiFrom)->uiFromLane, mpcWays->GetEnd(uiFrom)->iFromAlong);
		miFromTicks = mpcWays->GetEnd(uiFrom)->iTicks;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same for what's on the road already, and so far along a lane.
//
//////////////////////////////////////////////////////////////////////////
void CDriveRoutes::ReachFromLane(uint16 uiLane, int32 iAlong)
{
	muiFromLane = uiLane;
	miFromAlong = iAlong;
	miFromTicks = 0;
	Reach(uiLane, iAlong, CITY_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveRoutes::GetTicksReached(uint16 uiTo)
{
	SDriveEnd*	psEnd;
	int32		iTicks;

	if ((muiFromLane == CITY_NONE) || !mpcWays->IsReached(uiTo))
	{
		return INT32_MAX;
	}
	psEnd = mpcWays->GetEnd(uiTo);
	if ((muiFromLane == psEnd->uiLane) && (miFromAlong <= psEnd->iAlong - DRIVE_LEAVES))
	{
		iTicks = GetLaneTicks(muiFromLane, psEnd->iAlong - miFromAlong);
	}
	else if (*maiTicks.Get(psEnd->uiLane) == INT32_MAX)
	{
		return INT32_MAX;
	}
	else
	{
		iTicks = GetTicksAlong(psEnd);
	}
	return iTicks + miFromTicks + psEnd->iTicks;
}

