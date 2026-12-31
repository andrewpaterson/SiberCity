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
// What somebody with nothing to do goes out for: a bench, a stroll, or a yard to play in.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityBehaviour.h"


#define OUT_FROM			(8 * 60)	//For the sake of it: nobody does earlier
#define OUT_UNTIL			(22 * 60)	//or later.
#define OUT_MINDED			30			//Minutes that somebody's minded to go out for, or isn't,
#define OUT_TO_DRESS		15			//and as many more, once they're dressed for it.
#define OUT_ONE_IN			3			//Of those times.
#define OUT_ONE_IN_DARK		6
#define OUT_STRENGTH		12			//More than sitting about at home, but nothing's left for it.
#define BENCH_FREE			60			//Minutes until they're due anywhere,
#define STROLL_FREE			150			//which a stroll wants more of.
#define BENCH_FAR			18			//Game cells on foot from their door.
#define BENCH_TRIES			3			//How many of the nearest they think of.
#define BENCHES_OF			3			//How many times in four that whoever's old sits down rather than strolls.
#define STROLL_NEAR			10			//Game cells that they go at least, one way and the other,
#define STROLL_FAR			20			//at most each way,
#define STROLL_WAY			45			//and at most on foot.
#define PLACE_TRIES			24
#define CELL_TRIES			8
#define PLAY_FROM			(9 * 60)	//Children, by themselves.
#define PLAY_UNTIL			(18 * 60 + 30)
#define PLAY_FREE			60
#define PLAY_AGE			6			//Years.
#define PLAY_FAR			10			//Game cells from their door.
#define PLAY_ABOUT			3			//The same from where they are, once they're there.
#define PLAY_WAY			20			//The most that either is on foot.
#define PLAY_OUT_ONE_IN		2


//////////////////////////////////////////////////////////////////////////
//
// Someone at home with nothing to do goes and sits on a bench nearby or for a stroll or a jog, dressed to go out, and a child goes out to play.  The
// timid don't once it's dark, and nobody does who's ill or is due somewhere soon.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindOutdoors(uint16 uiWho, SWant* psWant)
{
	SCreature*	psCreature;
	SStepAt		sAt;
	bool		bIdle;
	bool		bDark;

	psCreature = GetCreature(uiWho);
	bIdle = IsTaskAtRest(psWant->uiTask) || ((psWant->uiTask == PTA_DressForHome) && (psCreature->uiAge != CAG_Child));
	if ((psCreature->uiAge == CAG_Baby) || (!bIdle && ((psCreature->uiAge != CAG_Child) || (psWant->uiTask != PTA_Television))) || (psCreature->uiUnwell != 0) || ((muiMinute < OUT_FROM) && !mcGaits.IsMindedToJog(uiWho)) || (muiMinute >= OUT_UNTIL) || IsNight(uiWho) || !IsHome(uiWho) || mcFoodOrders.IsWaitingIn(uiWho))
	{
		return;
	}
	if (psCreature->uiAge == CAG_Child)
	{
		if ((GetYears(uiWho) >= PLAY_AGE) && (muiMinute >= PLAY_FROM) && (muiMinute < PLAY_UNTIL) && !GetWork()->IsDue(uiWho, PLAY_FREE) && (Random(1, PLAY_OUT_ONE_IN) == 1) && FindYard(uiWho, &sAt))
		{
			psWant->Init(PTA_PlayOutside, (uint8)Greater(psWant->uiStrength, OUT_STRENGTH), ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
		}
		return;
	}
	if (mcGaits.IsMindedToJog(uiWho))
	{
		psWant->Init(PTA_Stroll, OUT_STRENGTH, ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
		DressFirst(uiWho, psWant);
		return;
	}
	bDark = IsDark();
	if ((bDark && (GetScaleSide(psCreature->uiScales, CSC_Bold) == SS_Second)) || GetWork()->IsDue(uiWho, BENCH_FREE) || !IsMindedToGoOut(uiWho, bDark ? OUT_ONE_IN_DARK : OUT_ONE_IN))
	{
		return;
	}
	if ((Random(1, 4) <= ((psCreature->uiAge == CAG_Old) ? BENCHES_OF : 4 - BENCHES_OF)) && FindBench(uiWho, psWant))
	{
		DressFirst(uiWho, psWant);
		return;
	}
	if (!GetWork()->IsDue(uiWho, STROLL_FREE))
	{
		psWant->Init(PTA_Stroll, OUT_STRENGTH, ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
		DressFirst(uiWho, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Once in so many of the times that they might be, and for all of that time, or they'd dress for it and then think better of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsMindedToGoOut(uint16 uiWho, uint32 uiOneIn)
{
	uint32	uiHash;

	uiHash = HashMix32(muiSeed * 359 + uiWho);
	return (HashMix32(uiHash + muiNow / OUT_MINDED) % uiOneIn == 0) || (IsDressForOut(GetPerson(uiWho)->uiDress) && (muiNow >= OUT_TO_DRESS) && (HashMix32(uiHash + (muiNow - OUT_TO_DRESS) / OUT_MINDED) % uiOneIn == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to their door that nobody has and that isn't a long way round.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindBench(uint16 uiWho, SWant* psWant)
{
	SRoomSpot*	psSpot;
	SInt32Vec2	sHome;
	uint32		uiSpot;
	int32		iPast;
	int32		i;

	sHome = GetHomeCell(uiWho);
	iPast = -1;
	for (i = 0; i < BENCH_TRIES; i++)
	{
		uiSpot = FindOutdoorSpot(uiWho, PTA_SitOutside, sHome, iPast, BENCH_FAR);
		if (uiSpot == HOME_SPOTS_NONE)
		{
			return false;
		}
		psSpot = GetSpot(uiSpot);
		if (msParts.pcPaths->IsWithin(sHome, GetPlaceCell(psSpot->sPlace), BENCH_FAR))
		{
			psWant->Init(PTA_SitOutside, OUT_STRENGTH, psSpot->uiOffer, BL_Need, CN_Fun, BEHAVIOUR_NONE);
			return true;
		}
		iPast = GetCellsApart(sHome, GetPlaceCell(psSpot->sPlace));
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to sFrom of the city's outdoor spots for a task, further than iPast game cells and no further than iMost, that can be
// taken.  HOME_SPOTS_NONE if there's none.  None's past a jam that they turned back from.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindOutdoorSpot(uint16 uiWho, uint16 uiTask, SInt32Vec2 sFrom, int32 iPast, int32 iMost)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint32		uiNearest;
	uint16		uiArea;
	int32		iNearest;
	int32		iFar;

	uiArea = msParts.pcHomes->GetOutdoors();
	uiNearest = HOME_SPOTS_NONE;
	iNearest = iMost + 1;
	for (uiSpot = msParts.pcHomes->FindTaskSpot(uiArea, uiTask); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindTaskSpot(uiArea, uiTask, uiSpot))
	{
		psSpot = GetSpot(uiSpot);
		iFar = GetCellsApart(GetPlaceCell(psSpot->sPlace), sFrom);
		if ((iFar > iPast) && (iFar < iNearest) && mpOffers->CanTake(psSpot->uiOffer, uiWho, muiNow) && MayTake(uiWho, psSpot->uiOffer))
		{
			iNearest = iFar;
			uiNearest = uiSpot;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Any game cell that's no further from another than that each way, in the city or not.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityBehaviour::GetAnyNear(SInt32Vec2 sCell, int32 iFar)
{
	SInt32Vec2	sNear;

	sNear.y = sCell.y + Random(-iFar, iFar);		//One at a time, as which of a line's calls is made first isn't settled.
	sNear.x = sCell.x + Random(-iFar, iFar);
	return sNear;
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever asked them along goes, or else anywhere that's a walk from home, a park or a yard if there's one.  False if that's
// a long way round.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindStroll(uint16 uiWho, SStepAt* psAt)
{
	SInvite*	psInvite;
	SInt32Vec2	sHome;
	SInt32Vec2	sCell;
	SInt32Vec2	sBest;
	int32		i;
	bool		bFound;
	bool		bJogs;

	psInvite = mcInvites.Get(uiWho);
	mcWalkers.SetJogs(uiWho, false);
	if ((psInvite->uiTask == PTA_Stroll) && (psInvite->uiBy != BEHAVIOUR_NONE) && (GetTaskOf(psInvite->uiBy) == PTA_Stroll))
	{
		return FindOutdoorPlace(uiWho, GetPlaceCell(mcSteps.Get(psInvite->uiBy)->sPlace), psAt);
	}
	bJogs = mcGaits.IsMindedToJog(uiWho);
	if (!bJogs && FindFarPark(uiWho, psAt))
	{
		return true;
	}
	sHome = GetHomeCell(uiWho);
	bFound = false;
	for (i = 0; (i < PLACE_TRIES) && (!bFound || !msParts.pcPaths->IsYard(sBest.x, sBest.y)); i++)
	{
		sCell = GetAnyNear(sHome, STROLL_FAR);
		if ((GetCellsApart(sCell, sHome) >= STROLL_NEAR) && msParts.pcPaths->IsWalkable(sCell.x, sCell.y) && (!bFound || msParts.pcPaths->IsYard(sCell.x, sCell.y)))
		{
			sBest = sCell;
			bFound = true;
		}
	}
	if (!bFound || !msParts.pcPaths->IsWithin(sHome, sBest, STROLL_WAY) || !FindOutdoorPlace(uiWho, sBest, psAt))
	{
		return false;
	}
	mcWalkers.SetJogs(uiWho, bJogs);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In the yard that they're in already, or else by other children who play near their door, or else in any yard that's near it.  False if
// there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindYard(uint16 uiWho, SStepAt* psAt)
{
	SInt32Vec2	sHome;
	SInt32Vec2	sBy;
	SInt32Vec2	sFrom;
	SInt32Vec2	sCell;
	uint16		uiOther;
	int32		iFar;
	int32		i;

	sHome = GetHomeCell(uiWho);
	sBy = GetPlaceCell(GetPlace(uiWho));
	sFrom = sBy;
	iFar = PLAY_ABOUT;
	if (!msParts.pcPaths->IsYard(sBy.x, sBy.y) || (GetRoomAt(GetPlace(uiWho)) != CITY_NONE))
	{
		uiOther = FindPlayingOut(uiWho);
		sBy = (uiOther != BEHAVIOUR_NONE) ? GetPlaceCell(GetPlace(uiOther)) : sHome;
		sFrom = sHome;
		iFar = (uiOther != BEHAVIOUR_NONE) ? PLAY_ABOUT : PLAY_FAR;
	}
	for (i = 0; i < PLACE_TRIES; i++)
	{
		sCell = GetAnyNear(sBy, iFar);
		if (msParts.pcPaths->IsYard(sCell.x, sCell.y) && msParts.pcPaths->IsWithin(sFrom, sCell, PLAY_WAY) && FindOutdoorPlace(uiWho, sCell, psAt))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to their door of the children who play outside and aren't on their way there, BEHAVIOUR_NONE if there's none that's near.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindPlayingOut(uint16 uiWho)
{
	SInt32Vec2	sHome;
	SInt32Vec2	sCell;
	uint16		uiNearest;
	uint16		uiOther;
	int32		iNearest;
	int32		iFar;

	sHome = GetHomeCell(uiWho);
	uiNearest = BEHAVIOUR_NONE;
	iNearest = PLAY_FAR + 1;
	for (uiOther = 0; uiOther < NumWhos(); uiOther++)
	{
		if ((uiOther == uiWho) || (GetTaskOf(uiOther) != PTA_PlayOutside) || (mcSteps.Get(uiOther)->uiStep == 0))
		{
			continue;
		}
		sCell = GetPlaceCell(GetPlace(uiOther));
		iFar = GetCellsApart(sCell, sHome);
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiNearest = uiOther;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere in a game cell that nobody else has, and that isn't the other side of a jam they've turned back from.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindOutdoorPlace(uint16 uiWho, SInt32Vec2 sCell, SStepAt* psAt)
{
	SInt32Vec2	sFine;
	SPlace		sPlace;
	int32		i;

	for (i = 0; i < CELL_TRIES; i++)
	{
		sFine.y = sCell.y * PATTERN_SIZE + Random(0, PATTERN_SIZE - 1);		//One at a time, as in GetAnyNear.
		sFine.x = sCell.x * PATTERN_SIZE + Random(0, PATTERN_SIZE - 1);
		sPlace = MakeCityPlace(sFine, 0);
		if (mcStanding.IsFreeOfOthers(uiWho, sPlace) && mcStanding.IsOutOfTheWay(sPlace, CITY_NONE) && !mcWaiting.IsPastJam(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
			return true;
		}
	}
	return false;
}

