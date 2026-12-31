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
// Who's near enough to be robbed or to see it, and where the police hold whom they've caught.
//
//////////////////////////////////////////////////////////////////////////
#include "CityBehaviour.h"
#include "CityUnits.h"


#define FIGHT_BEGINS_FAR	3		//Game cells that one runs up to the other from.


//////////////////////////////////////////////////////////////////////////
//
// Whoever rides is near those who ride with them and nobody else: they're known to be where they were a minute ago, and the bus has gone on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsNearby(uint16 uiWho, uint16 uiOther)
{
	if (mcWalkers.GetRiding()->IsRiding(uiWho) || mcWalkers.GetRiding()->IsRiding(uiOther))
	{
		return mcWalkers.GetRiding()->IsRidingWith(uiWho, uiOther) && IsWell(uiOther);
	}
	return CPersonWorld::IsNearby(uiWho, uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's on the same storey as another, or out of doors as they are, and no further off than that.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWithin(uint16 uiWho, uint16 uiOther, int32 iFar)
{
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	SPlace		sPlace;
	SPlace		sTheirs;

	sPlace = GetPlace(uiWho);
	sTheirs = GetPlace(uiOther);
	if ((GetPlaceStorey(sPlace) != GetPlaceStorey(sTheirs)) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
	{
		return false;
	}
	sOne = GetPlaceCell(sPlace);
	sOther = GetPlaceCell(sTheirs);
	return (abs(sOne.x - sOther.x) <= iFar) && (abs(sOne.y - sOther.y) <= iFar) && (msParts.pcWays->GetDoors()->GetDoorOf(sPlace) == msParts.pcWays->GetDoors()->GetDoorOf(sTheirs));
}


//////////////////////////////////////////////////////////////////////////
//
// Not somebody with a child or a baby, nor on a stair, on a crossing, on a ride or on the way over to another building.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayFight(uint16 uiWho)
{
	SCityWalker*	psWalker;

	if (!CPersonWorld::MayFight(uiWho) || IsShutIn(uiWho))
	{
		return false;
	}
	psWalker = mcWalkers.Get(uiWho);
	if (mcWalkers.IsWalking(uiWho) && (((psWalker->uiLeg != WK_Hidden) && !mcWalkers.IsOnFoot(psWalker)) || (psWalker->uiLeg == WK_Over) || mcWalkers.IsCrossing(uiWho) || mcWalkers.GetRoadside()->IsInRoad(uiWho) || mcWalkers.GetMeetings()->IsOnStair(uiWho)))
	{
		return false;
	}
	return !mcChildren.HasAlong(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Has whoever's fighting where it's watched go at each other, from where they are now.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::WatchFight(SFight* psFight)
{
	SInt32Vec3	sFeet;
	SInt32Vec3	sOther;
	SPlace		asPlaces[2];
	uint16		auiWhos[2];
	int32		i;

	if ((mcFights.FindOf(psFight->uiWho) != NULL) || IsGoing(psFight->uiWho) || (mcSteps.Get(psFight->uiOther)->sWant.uiTask != PTA_FightBack))
	{
		return;
	}
	auiWhos[0] = psFight->uiWho;
	auiWhos[1] = psFight->uiOther;
	for (i = 0; i < 2; i++)
	{
		asPlaces[i] = mcWalkers.IsWalking(auiWhos[i]) ? mcWalkers.GetPlace(auiWhos[i]) : GetPlace(auiWhos[i]);
		if ((GetPlaceStorey(asPlaces[i]) == CITY_PLACE_INSIDE) || !mcWalkers.IsShown(asPlaces[i]))
		{
			return;
		}
	}
	if (!IsWithin(psFight->uiWho, psFight->uiOther, FIGHT_BEGINS_FAR) || (msParts.pcWays->GetRoomAt(asPlaces[0]) != msParts.pcWays->GetRoomAt(asPlaces[1])))	//Not through a wall.
	{
		return;
	}
	sFeet = GetFeet(psFight->uiWho);
	sOther = GetFeet(psFight->uiOther);
	for (i = 0; i < 2; i++)
	{
		mcWalkers.Stop(auiWhos[i]);
		mcStanding.Leave(auiWhos[i]);
		mcSteps.SetSeen(auiWhos[i], true);
	}
	mcFights.Add(psFight->uiWho, psFight->uiOther, psFight->uiBegan, asPlaces[0], sFeet, sOther);
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of the fights that are watched.  Those that are over, or that nobody watches any more, are left.  Whoever's in the road for a
// moment is taken to be where they last were on the pavement.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassFightsSeen(void)
{
	SCityFight*		psSeen;
	SCityFighter*	psFighter;
	SFight*			psFight;
	SInt32Vec2		sFine;
	size			ui;
	int32			i;

	for (ui = mcFights.Num(); ui > 0; ui--)
	{
		psSeen = mcFights.Get(ui - 1);
		psFight = GetFights()->FindOf(psSeen->asWho[0].uiWho);
		if ((psFight == NULL) || (psFight->uiOther != psSeen->asWho[1].uiWho) || (psFight->uiBegan != psSeen->uiBegan) || !mcWalkers.IsShown(psSeen->sPlace))
		{
			mcFights.Remove(ui - 1);
			continue;
		}
		psSeen->bHeld = GetFights()->IsParted(psFight);
	}
	for (ui = 0; ui < GetFights()->Num(); ui++)
	{
		WatchFight(GetFights()->Get(ui));
	}
	mcFights.Tick();
	for (ui = 0; ui < mcFights.Num(); ui++)
	{
		psSeen = mcFights.Get(ui);
		for (i = 0; i < 2; i++)
		{
			psFighter = &psSeen->asWho[i];
			if (mcFights.IsInRoad(psFighter->sFeet))
			{
				mcWalkers.AddInRoad(psFighter->sFeet);
				continue;
			}
			sFine.Init(psFighter->sFeet.x / WALK_UNITS, psFighter->sFeet.y / WALK_UNITS);
			SetPlace(psFighter->uiWho, MakeCityPlace(sFine, psSeen->iStorey));
		}
	}
}


