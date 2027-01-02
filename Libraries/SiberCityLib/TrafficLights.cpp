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
#include "BaseLib/IntegerHelper.h"
#include "CityTraffic.h"
#include "TrafficLights.h"
#include "SavedItems.h"
#include "TrafficSpeeds.h"
#include "CityUnits.h"


#define LIGHTS_AMBER			36		//The first of the clear: as long as one that's let in as the green ends can take to reach the line, slowing down for a turn.
#define LIGHTS_NEAR				(25 * TRAFFIC_CELL)	//How far off a vehicle is when its lights know of it.
#define URGENT_NEAR				(10 * TRAFFIC_CELL)	//How far off one with its lights on is when nobody else goes into the junction before it.
#define LIGHTS_HURRY		3		//How much faster the other road's green goes by for it.
#define LIGHTS_BUS_HELD			160		//How much longer a bus's own can last.


//What a junction's lights are at, in the order that they go round.
enum ELightPhase
{
	LP_Main,		//The larger road goes,
	LP_MainClear,
	LP_Other,		//then the other,
	LP_OtherClear,
	LP_Walk,		//and then everybody on foot.
	LP_WalkClear,
	LP_Max,
};


//////////////////////////////////////////////////////////////////////////
//
// And how many ticks are left of it, with this one.
//
//////////////////////////////////////////////////////////////////////////
static ELightPhase GetPhase(STrafficJunction* psJunction, int32 iTick, int32* piLeft)
{
	const int32	aiLong[LP_Max] = {psJunction->iMain, LIGHTS_CLEAR, LIGHTS_BOTH - psJunction->iMain, LIGHTS_CLEAR, LIGHTS_WALK, LIGHTS_WALK_CLEAR};
	int32		iPhase;

	*piLeft = aiLong[0] - (iTick + psJunction->iLightsAt) % LIGHTS_ROUND;
	for (iPhase = 0; *piLeft <= 0; iPhase++)
	{
		*piLeft += aiLong[iPhase + 1];
	}
	return (ELightPhase)iPhase;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody's on one of its crossings.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWalkedOver(STrafficJunction* psJunction)
{
	int32	iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psJunction->aaiPeople[iSide][0] > 0) || (psJunction->aaiPeople[iSide][1] > 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The time when all vehicles stand for whoever's on foot is left out if nobody has asked for it, and is over once everybody has crossed.
// It's left out a tick before it would begin, so that nobody steps out on its first.
//
//////////////////////////////////////////////////////////////////////////
static void PassWalk(STrafficJunction* psJunction, ELightPhase ePhase, int32 iLeft)
{
	if ((ePhase == LP_OtherClear) && (iLeft == 1) && !psJunction->bAsked)
	{
		psJunction->iLightsAt = (psJunction->iLightsAt + LIGHTS_WALK + LIGHTS_WALK_CLEAR) % LIGHTS_ROUND;
	}
	else if (ePhase == LP_WalkClear)
	{
		psJunction->bAsked = false;
		if (!IsWalkedOver(psJunction))
		{
			psJunction->iLightsAt = (psJunction->iLightsAt + iLeft - 1) % LIGHTS_ROUND;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTrafficLights::Init(CCityTraffic* pcTraffic)
{
	mpcTraffic = pcTraffic;
	mpcNetwork = pcTraffic->GetNetwork();
	mbUrgent = false;
}


//////////////////////////////////////////////////////////////////////////
//
// How long each light has been as it is goes with its junction (CTrafficNetwork).
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficLights::Write(CFileWriter* pcFile) { return pcFile->WriteBool(mbUrgent); }
bool CTrafficLights::Read(CFileReader* pcFile) { return pcFile->ReadBool(&mbUrgent); }


//////////////////////////////////////////////////////////////////////////
//
// The lights of a junction's road that goes that way.
//
//////////////////////////////////////////////////////////////////////////
ETrafficLight CTrafficLights::Get(STrafficJunction* psJunction, ECitySide eSide)
{
	ELightPhase	ePhase;
	ELightPhase	eGreen;
	int32		iLeft;

	if (!psJunction->bLights)
	{
		return TL_Green;
	}
	ePhase = GetPhase(psJunction, mpcTraffic->GetTick(), &iLeft);
	eGreen = (IsAlongX((uint8)eSide) == psJunction->bMainAlongX) ? LP_Main : LP_Other;
	if (ePhase == eGreen)
	{
		return TL_Green;
	}
	return ((ePhase == eGreen + 1) && (iLeft > LIGHTS_CLEAR - LIGHTS_AMBER)) ? TL_Amber : TL_Red;
}


//////////////////////////////////////////////////////////////////////////
//
// The light for the road along eSide at the junction whose ground a game
// cell is part of.  False if it isn't at a junction with lights.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficLights::Find(int32 x, int32 y, ECitySide eSide, ETrafficLight* peLight)
{
	STrafficJunction*	psJunction;
	size				ui;

	x = x * TRAFFIC_CELL + TRAFFIC_CELL / 2;
	y = y * TRAFFIC_CELL + TRAFFIC_CELL / 2;
	for (ui = 0; ui < mpcNetwork->NumJunctions(); ui++)
	{
		psJunction = mpcNetwork->GetJunction(ui);
		if (psJunction->bLights && (Absolute(x - psJunction->sMiddle.x) < psJunction->sHalf.x) && (Absolute(y - psJunction->sMiddle.y) < psJunction->sHalf.y))
		{
			*peLight = Get(psJunction, eSide);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone waits to step onto a game cell.  If it's a crossing's, its lights stop all vehicles when they come round to it.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficLights::AskToWalk(SInt32Vec2 sCell)
{
	uint16	uiCrossing;

	uiCrossing = mpcNetwork->GetCrossing(sCell);
	if (uiCrossing != CITY_NONE)
	{
		mpcNetwork->GetJunction(uiCrossing / CS_Max)->bAsked = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one with its lights on is about to come into a junction by its other road, so that nobody goes in from this one.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficLights::IsHeldUp(STrafficJunction* psJunction, STrafficLane* psLane) { return (psJunction->uiUrgentNear != 0) && ((psJunction->uiUrgentNear & mpcNetwork->GetRoadBit(psJunction, psLane)) == 0); }


//////////////////////////////////////////////////////////////////////////
//
// The lights are quicker to change for a bus and slower to change against it, and quicker for anything that comes when nothing does by the
// road that's green.  Only what's green is longer or shorter for them, and never the time that people have to cross.
//
//////////////////////////////////////////////////////////////////////////
void CTrafficLights::NoticeWhoComes(void)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	SCityVehicle*		psVehicle;
	size				ui;
	ELightPhase			ePhase;
	int32				iLeft;
	uint8				uiGreen;
	uint8				uiRoad;
	bool				bHurry;

	for (ui = 0; ui < mpcNetwork->NumJunctions(); ui++)
	{
		mpcNetwork->GetJunction(ui)->uiBuses = 0;
		mpcNetwork->GetJunction(ui)->uiComing = 0;
		mpcNetwork->GetJunction(ui)->uiUrgent = 0;
		mpcNetwork->GetJunction(ui)->uiUrgentNear = 0;
	}
	mbUrgent = false;
	for (ui = 0; ui < mpcTraffic->NumVehicles(); ui++)
	{
		psVehicle = mpcTraffic->GetVehicle(ui);
		mbUrgent = mbUrgent || ((psVehicle->uiLane != CITY_NONE) && (mpcTraffic->IsUrgent(psVehicle) || psVehicle->bMakesWay));
		if ((psVehicle->uiLane == CITY_NONE) || psVehicle->bCrossing || mpcTraffic->GetTrips()->IsStanding(psVehicle))
		{
			continue;
		}
		psLane = mpcNetwork->GetLane(psVehicle->uiLane);
		if ((psLane->uiTo != CITY_NONE) && (psLane->iLength - psVehicle->iAlong < LIGHTS_NEAR) && (mpcTraffic->GetBuses()->GetNextCall(psVehicle) == NULL))
		{
			psJunction = mpcNetwork->GetJunction(psLane->uiTo);
			uiRoad = mpcNetwork->GetRoadBit(psJunction, psLane);
			psJunction->uiComing |= uiRoad;
			psJunction->uiBuses |= mpcTraffic->IsBus(psVehicle) ? uiRoad : (uint8)0;
			if (mpcTraffic->IsUrgent(psVehicle))
			{
				psJunction->uiUrgent |= uiRoad;
				psJunction->uiUrgentNear |= (psLane->iLength - psVehicle->iAlong < URGENT_NEAR) ? uiRoad : (uint8)0;
			}
		}
	}
	for (ui = 0; ui < mpcNetwork->NumJunctions(); ui++)
	{
		psJunction = mpcNetwork->GetJunction(ui);
		if (!psJunction->bLights)
		{
			continue;
		}
		psJunction->uiBuses = (psJunction->uiUrgent != 0) ? psJunction->uiUrgent : psJunction->uiBuses;
		ePhase = GetPhase(psJunction, mpcTraffic->GetTick(), &iLeft);
		uiGreen = (ePhase == LP_Main) ? 1 : ((ePhase == LP_Other) ? 2 : 0);
		if (uiGreen == 0)
		{
			psJunction->iHeld = 0;
			PassWalk(psJunction, ePhase, iLeft);
			continue;
		}
		bHurry = (psJunction->uiBuses != 0) ? ((psJunction->uiBuses & uiGreen) == 0) : ((psJunction->uiComing != 0) && ((psJunction->uiComing & uiGreen) == 0));
		if (bHurry)
		{
			psJunction->iLightsAt = (psJunction->iLightsAt + Lesser(iLeft, LIGHTS_HURRY) - 1) % LIGHTS_ROUND;
		}
		else if ((psJunction->uiBuses == uiGreen) && (iLeft == 1) && (psJunction->iHeld < LIGHTS_BUS_HELD))
		{
			psJunction->iLightsAt = (psJunction->iLightsAt + LIGHTS_ROUND - 1) % LIGHTS_ROUND;
			psJunction->iHeld++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the lights let everybody on foot start across now.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficLights::CanWalk(STrafficJunction* psJunction)
{
	int32	iLeft;

	return GetPhase(psJunction, mpcTraffic->GetTick(), &iLeft) == LP_Walk;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something has its lights on, or isn't back from making way for that yet.
//
//////////////////////////////////////////////////////////////////////////
bool CTrafficLights::IsAnyUrgent(void) { return mbUrgent; }

