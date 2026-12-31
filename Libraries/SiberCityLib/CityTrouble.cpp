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
// Anybody who could be robbed (MayBeRobbed), isn't one of their own and isn't a friend.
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
		if ((uiOther == uiWho) || (GetPerson(uiOther)->uiHousehold == GetPerson(uiWho)->uiHousehold) || !IsWithin(uiWho, uiOther, ROB_FAR))
		{
			continue;
		}
		if (MayBeRobbed(uiOther) && (mpTies->GetFeeling(uiWho, uiOther) < TIE_LIKED))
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
		if ((uiOther == uiWho) || (uiOther == uiAgainst) || (GetCreature(uiOther)->uiAge < CAG_Teen) || (GetCreature(uiOther)->uiLife != CLF_Well) || !IsWithin(uiWho, uiOther, SEE_FAR) || IsAsleep(uiOther))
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
	SPlace		asPlaces[2];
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
		mpSteps->SetSeen(auiWhos[i], true);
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
// The nearest bunk on foot of the police's cells that nobody's held at, or any that's free in the prison.  What can't be walked to is the
// farthest.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindCell(uint16 uiWho, SPlace* psDest, bool bPrison)
{
	SPlace		sPlace;
	uint32		uiSpot;
	size		ui;
	int32		iFar;
	int32		iNearest;
	uint8		uiCase;
	bool		bTaken;

	if (bPrison)
	{
		return FindBunk(uiWho, psDest);
	}
	msParts.pcPaths->Measure(msParts.pcWays->GetStreetCell(GetPlace(uiWho)));
	iNearest = INT32_MAX;
	for (ui = msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		uiSpot = msParts.pcHomes->FindSpot((uint16)ui, PAT_Cell);
		for (; uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot((uint16)ui, PAT_Cell, uiSpot))
		{
			sPlace = GetSpot(uiSpot)->sPlace;
			bTaken = false;
			for (uiCase = 0; uiCase < NumCases(); uiCase++)
			{
				bTaken = bTaken || ((GetCase(uiCase)->uiState == CS_Caught) && GetCase(uiCase)->sPlace.Is(sPlace));
			}
			iFar = msParts.pcPaths->GetMeasured(msParts.pcWays->GetStreetCell(sPlace));
			if (!bTaken && (iFar < iNearest))
			{
				iNearest = iFar;
				*psDest = sPlace;
			}
		}
	}
	return iNearest != INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// Next to whom their task's about and not on top of them, where that can be seen and there's room.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindBesideThem(uint16 uiWho, SStepAt* psAt)
{
	uint16	uiThem;

	uiThem = GetThem(uiWho);
	if (uiThem == BEHAVIOUR_NONE)
	{
		return false;
	}
	psAt->sPlace = GetPlace(uiThem);
	if (IsAlongTask(GetTaskOf(uiWho)) && mcWalkers.IsWalking(uiThem))
	{
		psAt->sPlace = mcWalkers.Get(uiThem)->sGoal;
	}
	if (IsArrestTask(GetTaskOf(uiWho)) && mcStolenCars.IsDrivingAway(uiThem) && (mcDrives.GetWays() != NULL))
	{
		psAt->sPlace = GetStreetPlace(mcDrives.GetWays()->GetFoot(mcStolenCars.FindCar(mcStolenCars.GetCarTakenBy(uiThem))->uiTo)->sCell);		//They'll have to stop there.
	}
	if (mcWalkers.IsShown(psAt->sPlace) && (GetPlaceStorey(psAt->sPlace) != CITY_PLACE_INSIDE))
	{
		FindNextTo(uiWho, psAt->sPlace, GetBesideFar(uiWho, BESIDE_FAR), &psAt->sPlace);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A place iBeside fine cells straight to one side of another in the same room, or in the same street: a free one if there is any.  False if
// there's no room on any side.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindNextTo(uint16 uiWho, SPlace sThem, int32 iBeside, SPlace* psDest)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sStep;
	SInt32Vec2	sBeside;
	SPlace		sPlace;
	int32		i;

	sFine = GetPlaceFine(sThem);
	for (i = 0; i < CS_Max * 2; i++)
	{
		sStep = GetSideStep((ECitySide)((uiWho + i) & (CS_Max - 1)));
		sBeside.Init(sFine.x + sStep.x * iBeside, sFine.y + sStep.y * iBeside);
		if ((sBeside.x < 0) || (sBeside.y < 0))
		{
			continue;
		}
		sPlace = MakeCityPlace(sBeside, GetPlaceStorey(sThem));
		if ((i < CS_Max) && !mcStanding.IsFreeOfOthers(uiWho, sPlace))
		{
			continue;		//Only if there's nowhere else.
		}
		if ((GetRoomAt(sPlace) == GetRoomAt(sThem)) && (msParts.pcWays->CanStand(sPlace) || msParts.pcPaths->IsWalkable(sBeside.x / PATTERN_SIZE, sBeside.y / PATTERN_SIZE)))
		{
			*psDest = sPlace;
			return true;
		}
	}
	return false;
}
