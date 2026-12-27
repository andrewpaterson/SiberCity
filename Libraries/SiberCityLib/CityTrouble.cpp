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
// Who's near enough to be robbed or to see it, and where the police hold whom they've caught.  The rest of CCityBehaviour is
// in CityBehaviour.cpp, CitySchools.cpp and CityShopping.cpp.
//
//////////////////////////////////////////////////////////////////////////
#include "CityBehaviour.h"


#define ROB_FAR				8		//Game cells.
#define SEE_FAR				10
#define BESIDE_FAR			3		//Fine cells: how far apart two stand who are together.
#define FIGHT_BEGINS_FAR	3		//Game cells that one runs up to the other from.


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
	return (abs(sOne.x - sOther.x) <= iFar) && (abs(sOne.y - sOther.y) <= iFar) && (msParts.pcWays->GetDoorOf(sPlace) == msParts.pcWays->GetDoorOf(sTheirs));
}


//////////////////////////////////////////////////////////////////////////
//
// Anybody of those who are awake and not at home, isn't one of their own and isn't a friend.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindVictim(uint16 uiWho)
{
	uint16	uiFound;
	uint16	uiOther;
	int16	iSeen;

	uiFound = BEHAVIOUR_NONE;
	iSeen = 0;
	for (uiOther = 0; uiOther < NumWhos(); uiOther++)
	{
		if ((uiOther == uiWho) || (GetCreature(uiOther)->uiAge < CAG_Grown) || (GetPerson(uiOther)->uiHousehold == GetPerson(uiWho)->uiHousehold) || !IsWithin(uiWho, uiOther, ROB_FAR))
		{
			continue;
		}
		if (!IsAsleep(uiOther) && !IsHome(uiOther) && (mpTies->GetFeeling(uiWho, uiOther) < TIE_LIKED))
		{
			iSeen++;
			uiFound = (Random(1, iSeen) == 1) ? uiOther : uiFound;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest of those who aren't young and are awake.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindWitness(uint16 uiWho, uint16 uiAgainst)
{
	uint16	uiFound;
	uint16	uiOther;
	int32	iNearest;
	int32	iFar;

	uiFound = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (uiOther = 0; uiOther < NumWhos(); uiOther++)
	{
		if ((uiOther == uiWho) || (uiOther == uiAgainst) || (GetCreature(uiOther)->uiAge < CAG_Teen) || !IsWithin(uiWho, uiOther, SEE_FAR) || IsAsleep(uiOther))
		{
			continue;
		}
		iFar = msParts.pcWays->GetFar(GetPlace(uiWho), GetPlace(uiOther));
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiFound = uiOther;
		}
	}
	return uiFound;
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
	if (mcWalkers.IsWalking(uiWho) && (((psWalker->uiLeg != WK_Hidden) && !mcWalkers.IsOnFoot(psWalker)) || (psWalker->uiLeg == WK_Over) || mcWalkers.IsCrossing(uiWho) || mcWalkers.IsInRoad(uiWho) || mcWalkers.IsOnStair(uiWho)))
	{
		return false;
	}
	return !HasChildAlong(uiWho);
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
	SPlace		sPlace;
	uint16		auiWhos[2];
	int32		i;

	if ((mcFights.FindOf(psFight->uiWho) != NULL) || IsGoing(psFight->uiWho) || (mpSteps->Get(psFight->uiOther)->sWant.uiTask != PTA_FightBack))
	{
		return;
	}
	auiWhos[0] = psFight->uiWho;
	auiWhos[1] = psFight->uiOther;
	for (i = 0; i < 2; i++)
	{
		sPlace = mcWalkers.IsWalking(auiWhos[i]) ? mcWalkers.GetPlace(auiWhos[i]) : GetPlace(auiWhos[i]);
		if ((GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE) || !mcWalkers.IsShown(sPlace))
		{
			return;
		}
	}
	if (!IsWithin(psFight->uiWho, psFight->uiOther, FIGHT_BEGINS_FAR))
	{
		return;
	}
	sFeet = GetFeet(psFight->uiWho);
	sOther = GetFeet(psFight->uiOther);
	for (i = 0; i < 2; i++)
	{
		mcWalkers.Stop(auiWhos[i]);
		mcStanding.Leave(auiWhos[i]);
		mpSteps->SetSeen(auiWhos[i], true);
	}
	mcFights.Add(psFight->uiWho, psFight->uiOther, psFight->uiBegan, sPlace, sFeet, sOther);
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
		psFight = FindFightOf(psSeen->asWho[0].uiWho);
		if ((psFight == NULL) || (psFight->uiOther != psSeen->asWho[1].uiWho) || (psFight->uiBegan != psSeen->uiBegan) || !mcWalkers.IsShown(psSeen->sPlace))
		{
			mcFights.Remove(ui - 1);
			continue;
		}
		psSeen->bHeld = IsParted(psFight);
	}
	for (ui = 0; ui < NumFights(); ui++)
	{
		WatchFight(GetFight(ui));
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




//////////////////////////////////////////////////////////////////////////
//
// False if they aren't in a fight that's watched.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::ShowFighter(uint16 uiWho, SPersonShown* psDest)
{
	SCityFighter*	psFighter;
	SInt32Vec2		sFine;
	uint8			uiPose;

	psFighter = IsFighting(uiWho) ? mcFights.FindFighter(uiWho) : NULL;
	if (psFighter == NULL)
	{
		return false;
	}
	sFine.Init(psFighter->sFeet.x / WALK_UNITS, psFighter->sFeet.y / WALK_UNITS);
	uiPose = (psDest->eCarried == TH_None) ? psFighter->uiPose : (uint8)PERSON_POSE(psFighter->uiPose & CREATURE_LEGS, PAR_Forward);
	psDest->iStorey = mcFights.FindOf(uiWho)->iStorey;
	psDest->sPlace.Init(psFighter->sFeet.x, psFighter->sFeet.y, msParts.pcWays->GetFloorHeight(sFine, psDest->iStorey));
	psDest->uiFacing = psFighter->uiFacing;
	psDest->uiWalked = psFighter->uiWalked;
	psDest->ePose = GetPoseOf(uiPose);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The first bunk of the police's cells that nobody's held at.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindCell(uint16 uiWho, SPlace* psDest)
{
	SPlace	sPlace;
	uint32	uiSpot;
	size	ui;
	uint8	uiCase;
	bool	bTaken;

	for (ui = msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		uiSpot = msParts.pcHomes->FindSpot((uint16)ui, PAT_Cell);
		for (; uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot((uint16)ui, PAT_Cell, uiSpot))
		{
			sPlace = msParts.pcHomes->GetSpot(uiSpot)->sPlace;
			bTaken = false;
			for (uiCase = 0; uiCase < NumCases(); uiCase++)
			{
				bTaken = bTaken || ((GetCase(uiCase)->uiState == CS_Caught) && GetCase(uiCase)->sPlace.Is(sPlace));
			}
			if (!bTaken)
			{
				*psDest = sPlace;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Next to whom their task's about and not on top of them, where that can be seen and there's room.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindBesideThem(uint16 uiWho, SStepAt* psAt)
{
	static const int8	aaiBeside[CS_Max][2] = { {0, -1}, {1, 0}, {0, 1}, {-1, 0} };
	SInt32Vec2			sFine;
	SInt32Vec2			sBeside;
	SPlace				sPlace;
	uint16				uiThem;
	int32				iStorey;
	int32				i;

	uiThem = GetThem(uiWho);
	if (uiThem == BEHAVIOUR_NONE)
	{
		return false;
	}
	psAt->sPlace = GetPlace(uiThem);
	iStorey = GetPlaceStorey(psAt->sPlace);
	if (!mcWalkers.IsShown(psAt->sPlace) || (iStorey == CITY_PLACE_INSIDE))
	{
		return true;
	}
	sFine = GetPlaceFine(psAt->sPlace);
	for (i = 0; i < CS_Max * 2; i++)
	{
		sBeside.Init(sFine.x + aaiBeside[(uiWho + i) & 3][0] * BESIDE_FAR, sFine.y + aaiBeside[(uiWho + i) & 3][1] * BESIDE_FAR);
		if ((sBeside.x < 0) || (sBeside.y < 0))
		{
			continue;
		}
		sPlace = MakeCityPlace(sBeside, iStorey);
		if ((i < CS_Max) && !mcStanding.IsFreeOfOthers(uiWho, sPlace))
		{
			continue;		//Only if there's nowhere else.
		}
		if ((msParts.pcWays->GetRoomAt(sPlace) == msParts.pcWays->GetRoomAt(psAt->sPlace)) && (msParts.pcWays->CanStand(sPlace) || msParts.pcPaths->IsWalkable(sBeside.x / PATTERN_SIZE, sBeside.y / PATTERN_SIZE)))
		{
			psAt->sPlace = sPlace;
			return true;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Towards whom their task's about, if they're by them.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FaceThem(uint16 uiWho, uint8* puiFacing)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sTheirs;
	uint16		uiThem;

	uiThem = mpSteps->IsFree(uiWho) ? (uint16)BEHAVIOUR_NONE : GetThem(uiWho);
	if ((uiThem == BEHAVIOUR_NONE) || !IsWithin(uiWho, uiThem, 1))
	{
		return;
	}
	sFine = GetPlaceFine(GetPlace(uiWho));
	sTheirs = GetPlaceFine(GetPlace(uiThem));
	if (abs(sTheirs.x - sFine.x) > abs(sTheirs.y - sFine.y))
	{
		*puiFacing = (uint8)((sTheirs.x > sFine.x) ? CS_East : CS_West);
	}
	else if (sTheirs.y != sFine.y)
	{
		*puiFacing = (uint8)((sTheirs.y > sFine.y) ? CS_South : CS_North);
	}
}
