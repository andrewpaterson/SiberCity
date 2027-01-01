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
#include "CityOutdoors.h"
#include "Props.h"


#define OUT_FROM			(8 * 60)	//For the sake of it: nobody does earlier
#define OUT_UNTIL			(22 * 60)	//or later.
#define OUT_MINDED			30			//Minutes that somebody's minded to go out for, or isn't,
#define OUT_TO_DRESS		15			//and as many more, once they're dressed for it.
#define OUT_ONE_IN			3			//Of those times.
#define OUT_ONE_IN_DARK		6
#define OUT_STRENGTH		12			//More than sitting about at home, but nothing's left for it.
#define BENCH_FREE			60			//Minutes until they're due anywhere,
#define CHESS_FREE			90			//or for a game of chess,
#define GARDEN_FREE			75			//or to see to what grows near home,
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
#define GARDEN_ONE_IN		2			//How often whoever likes to garden does, as OUT_ONE_IN.
#define GARDEN_NEXT			4			//Game cells from one plant to the next that they see to.
#define PLAYTHING_FAR		16			//Game cells from their door to something to play on,
#define PLAYTHING_WAY		28			//and on foot.
#define PLAYTHING_FULL		6			//How much nearer, of those, one where others play already might as well be.
#define PLAYTHING_NEXT		5			//From one to another, once they're there.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityOutdoors::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone at home with nothing to do goes and sits on a bench nearby, plays chess or goes for a stroll or a jog, dressed to go out, and a child goes out to play, in a
// playground if there's one.  The
// timid don't once it's dark, and nobody does who's ill or is due somewhere soon.
//
//////////////////////////////////////////////////////////////////////////
void CCityOutdoors::FindWant(uint16 uiWho, SWant* psWant)
{
	SCreature*	psCreature;
	SStepAt		sAt;
	bool		bIdle;
	bool		bDark;

	psCreature = mpcPeople->GetCreature(uiWho);
	bIdle = IsTaskAtRest(psWant->uiTask) || ((psWant->uiTask == PTA_DressForHome) && (psCreature->uiAge != CAG_Child));
	if ((psCreature->uiAge == CAG_Baby) || (!bIdle && ((psCreature->uiAge != CAG_Child) || (psWant->uiTask != PTA_Television))) || (psCreature->uiUnwell != 0) || ((mpcPeople->GetMinuteOfDay() < OUT_FROM) && !mpcPeople->GetGaits()->IsMindedToJog(uiWho)) || (mpcPeople->GetMinuteOfDay() >= OUT_UNTIL) || mpcPeople->IsNight(uiWho) || !mpcPeople->IsHome(uiWho) || mpcPeople->GetFoodOrders()->IsWaitingIn(uiWho))
	{
		return;
	}
	if (psCreature->uiAge == CAG_Child)
	{
		if ((mpcPeople->GetYears(uiWho) >= PLAY_AGE) && (mpcPeople->GetMinuteOfDay() >= PLAY_FROM) && (mpcPeople->GetMinuteOfDay() < PLAY_UNTIL) && !mpcPeople->GetWork()->IsDue(uiWho, PLAY_FREE) && (mpcPeople->Random(1, PLAY_OUT_ONE_IN) == 1) && !FindPlayOn(uiWho, psWant) && FindYard(uiWho, &sAt))
		{
			psWant->Init(PTA_PlayOutside, (uint8)Greater(psWant->uiStrength, OUT_STRENGTH), ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
		}
		return;
	}
	if (mpcPeople->GetGaits()->IsMindedToJog(uiWho))
	{
		psWant->Init(PTA_Stroll, OUT_STRENGTH, ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
		mpcPeople->DressFirst(uiWho, psWant);
		return;
	}
	bDark = mpcPeople->IsDark();
	if ((psCreature->uiAge == CAG_Teen) && !bDark && !mpcPeople->GetWork()->IsDue(uiWho, BENCH_FREE) && IsMindedToGoOut(uiWho, OUT_ONE_IN) && FindPlayOn(uiWho, psWant))
	{
		mpcPeople->DressFirst(uiWho, psWant);
		return;
	}
	if (!bDark && mpcPeople->GetPicnics()->FindWant(uiWho, psWant))
	{
		mpcPeople->DressFirst(uiWho, psWant);
		return;
	}
	if (!bDark && mpcPeople->GetPastimes()->PlaysChess(uiWho) && !mpcPeople->GetWork()->IsDue(uiWho, CHESS_FREE) && mpcPeople->GetPastimes()->FindChess(uiWho, !IsMindedToGoOut(uiWho, OUT_ONE_IN), psWant))
	{
		mpcPeople->DressFirst(uiWho, psWant);
		return;
	}
	if (!bDark && mpcPeople->GetPastimes()->Gardens(uiWho) && !mpcPeople->GetWork()->IsDue(uiWho, GARDEN_FREE) && IsMindedToGoOut(uiWho, GARDEN_ONE_IN) && FindNear(uiWho, PTA_Garden, psWant))
	{
		mpcPeople->DressFirst(uiWho, psWant);
		return;
	}
	if ((bDark && (GetScaleSide(psCreature->uiScales, CSC_Bold) == SS_Second)) || mpcPeople->GetWork()->IsDue(uiWho, BENCH_FREE) || !IsMindedToGoOut(uiWho, bDark ? OUT_ONE_IN_DARK : OUT_ONE_IN))
	{
		return;
	}
	if ((mpcPeople->Random(1, 4) <= ((psCreature->uiAge == CAG_Old) ? BENCHES_OF : 4 - BENCHES_OF)) && FindBench(uiWho, psWant))
	{
		mpcPeople->DressFirst(uiWho, psWant);
		return;
	}
	if (!mpcPeople->GetWork()->IsDue(uiWho, STROLL_FREE))
	{
		psWant->Init(PTA_Stroll, OUT_STRENGTH, ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
		mpcPeople->DressFirst(uiWho, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Once in so many of the times that they might be, and for all of that time, or they'd dress for it and then think better of it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOutdoors::IsMindedToGoOut(uint16 uiWho, uint32 uiOneIn)
{
	uint32	uiHash;

	uiHash = HashMix32(mpcPeople->GetSeed() * 359 + uiWho);
	return (HashMix32(uiHash + mpcPeople->GetNow() / OUT_MINDED) % uiOneIn == 0) || (IsDressForOut(mpcPeople->GetPerson(uiWho)->uiDress) && (mpcPeople->GetNow() >= OUT_TO_DRESS) && (HashMix32(uiHash + (mpcPeople->GetNow() - OUT_TO_DRESS) / OUT_MINDED) % uiOneIn == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// At a table where somebody sits already, or else the nearest to their door that nobody has and that isn't a long way round.  False if there's
// none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOutdoors::FindBench(uint16 uiWho, SWant* psWant) { return mpcPeople->GetPicnics()->FindCompany(uiWho, psWant) || FindNear(uiWho, PTA_SitOutside, psWant); }
bool CCityOutdoors::FindNear(uint16 uiWho, uint16 uiTask, SWant* psWant)
{
	SRoomSpot*	psSpot;
	SInt32Vec2	sHome;
	uint32		uiSpot;
	int32		iPast;
	int32		i;

	sHome = mpcPeople->GetHomeCell(uiWho);
	iPast = -1;
	for (i = 0; i < BENCH_TRIES; i++)
	{
		uiSpot = FindSpot(uiWho, uiTask, sHome, iPast, BENCH_FAR);
		if (uiSpot == HOME_SPOTS_NONE)
		{
			return false;
		}
		psSpot = mpcPeople->GetSpot(uiSpot);
		if ((GetPlaceStorey(psSpot->sPlace) > 0) || mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sHome, GetPlaceCell(psSpot->sPlace), BENCH_FAR))
		{
			psWant->Init(uiTask, OUT_STRENGTH, psSpot->uiOffer, BL_Need, CN_Fun, BEHAVIOUR_NONE);
			return true;
		}
		iPast = GetCellsApart(sHome, GetPlaceCell(psSpot->sPlace));
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Something in a playground near their door that nobody's on: only a hoop, for a teen.  They'd sooner go where others play.  False if there's
// none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOutdoors::FindPlayOn(uint16 uiWho, SWant* psWant)
{
	SRoomSpot*	psSpot;
	SInt32Vec2	sHome;
	uint32		uiSpot;
	uint32		uiBest;
	uint16		uiArea;
	uint16		uiOther;
	int32		iBest;
	int32		iFar;

	uiArea = mpcPeople->GetParts()->pcHomes->GetOutdoors();
	sHome = mpcPeople->GetHomeCell(uiWho);
	uiOther = FindPlayingOut(uiWho);
	uiBest = HOME_SPOTS_NONE;
	iBest = PLAYTHING_FAR + 1;
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, PTA_PlayOn); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, PTA_PlayOn, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		iFar = GetCellsApart(GetPlaceCell(psSpot->sPlace), sHome);
		if ((iFar > PLAYTHING_FAR) || !MayUse(uiWho, psSpot))
		{
			continue;
		}
		iFar -= ((uiOther != BEHAVIOUR_NONE) && (GetCellsApart(GetPlaceCell(psSpot->sPlace), GetPlaceCell(mpcPeople->GetPlace(uiOther))) <= PLAYTHING_NEXT)) ? PLAYTHING_FULL : 0;
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = uiSpot;
		}
	}
	if ((uiBest == HOME_SPOTS_NONE) || !mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sHome, GetPlaceCell(mpcPeople->GetSpot(uiBest)->sPlace), PLAYTHING_WAY))
	{
		return false;
	}
	psWant->Init(PTA_PlayOn, (uint8)Greater(psWant->uiStrength, OUT_STRENGTH), mpcPeople->GetSpot(uiBest)->uiOffer, BL_Need, CN_Fun, BEHAVIOUR_NONE);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityOutdoors::MayUse(uint16 uiWho, SRoomSpot* psSpot)
{
	return ((psSpot->uiTask != PTA_PlayOn) || (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child) || (psSpot->uiProp == PR_BasketballHoop)) && MayGoUpTo(uiWho, psSpot) && mpcPeople->GetOffers()->CanTake(psSpot->uiOffer, uiWho, mpcPeople->GetNow()) && mpcPeople->MayTake(uiWho, psSpot->uiOffer);
}


//////////////////////////////////////////////////////////////////////////
//
// A garden on a roof is for those who live in the building, and nobody else goes up: nor does whoever keeps a park, while they're at that.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOutdoors::MayGoUpTo(uint16 uiWho, SRoomSpot* psSpot)
{
	CCityRooms*	pcRooms;
	SInt32Vec2	sCell;

	if (GetPlaceStorey(psSpot->sPlace) == 0)
	{
		return true;
	}
	if ((mpcPeople->GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE) || (mpcPeople->GetTaskOf(uiWho) == PTA_KeepPark))
	{
		return false;
	}
	pcRooms = mpcPeople->GetParts()->pcCity->GetRooms();
	sCell = GetPlaceCell(psSpot->sPlace);
	return pcRooms->GetRoom(pcRooms->GetHome(mpcPeople->GetHomeArea(uiWho)->uiHome)->uiFirstRoom)->uiLot == pcRooms->GetLotAt(sCell.x, sCell.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Something else for a task within iFar of sMiddle, any of those that nobody's at, or where they are again if there's none.
//
//////////////////////////////////////////////////////////////////////////
void CCityOutdoors::FindNextSpot(uint16 uiWho, uint16 uiTask, SInt32Vec2 sMiddle, int32 iFar, SStepAt* psAt)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint32		uiNow;
	uint16		uiArea;
	int32		iSeen;

	uiArea = mpcPeople->GetParts()->pcHomes->GetOutdoors();
	uiNow = mpcPeople->GetSpots()->FindOf(uiWho);
	psAt->sPlace = mpcPeople->GetPlace(uiWho);
	if ((uiNow != HOME_SPOTS_NONE) && (mpcPeople->GetSpot(uiNow)->uiTask == uiTask))
	{
		psAt->sPlace = mpcPeople->GetSpot(uiNow)->sPlace;
		psAt->uiOffer = mpcPeople->GetSpot(uiNow)->uiOffer;
	}
	iSeen = 0;
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, uiTask); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, uiTask, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		if ((uiSpot == uiNow) || (GetCellsApart(GetPlaceCell(psSpot->sPlace), sMiddle) > iFar) || !MayUse(uiWho, psSpot))
		{
			continue;
		}
		iSeen++;
		if (mpcPeople->Random(1, iSeen) == 1)
		{
			psAt->sPlace = psSpot->sPlace;
			psAt->uiOffer = psSpot->uiOffer;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another plaything by the one that they're at, or another plant: by their post, for whoever keeps a park and hasn't lost it meanwhile.
//
//////////////////////////////////////////////////////////////////////////
void CCityOutdoors::FindNextPlaything(uint16 uiWho, SStepAt* psAt) { FindNextSpot(uiWho, PTA_PlayOn, GetPlaceCell(mpcPeople->GetPlace(uiWho)), PLAYTHING_NEXT, psAt); }
void CCityOutdoors::FindNextPlant(uint16 uiWho, SStepAt* psAt)
{
	if ((mpcPeople->GetTaskOf(uiWho) == PTA_KeepPark) && (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE))
	{
		FindNextSpot(uiWho, PTA_Garden, GetPlaceCell(mpcPeople->GetWork()->GetOf(uiWho)->sPlace), KEEPER_ROUND, psAt);
	}
	else
	{
		FindNextSpot(uiWho, PTA_Garden, GetPlaceCell(mpcPeople->GetPlace(uiWho)), GARDEN_NEXT, psAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to sFrom of the city's outdoor spots for a task, further than iPast game cells and no further than iMost, that can be
// taken, and that has a table if bTable is true.  HOME_SPOTS_NONE if there's none.  None's past a jam that they turned back from, or at a table
// where others have a picnic.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityOutdoors::FindSpot(uint16 uiWho, uint16 uiTask, SInt32Vec2 sFrom, int32 iPast, int32 iMost, bool bTable)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint32		uiNearest;
	uint16		uiArea;
	int32		iNearest;
	int32		iFar;

	uiArea = mpcPeople->GetParts()->pcHomes->GetOutdoors();
	uiNearest = HOME_SPOTS_NONE;
	iNearest = iMost + 1;
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, uiTask); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, uiTask, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		iFar = GetCellsApart(GetPlaceCell(psSpot->sPlace), sFrom);
		if ((iFar > iPast) && (iFar < iNearest) && (!bTable || psSpot->bAtTable) && (!psSpot->bAtTable || (mpcPeople->GetPicnics()->FindPicnicAt(uiSpot) == BEHAVIOUR_NONE)) && MayGoUpTo(uiWho, psSpot) && mpcPeople->GetOffers()->IsOn(psSpot->uiOffer, mpcPeople->GetItems()) && mpcPeople->GetOffers()->CanTake(psSpot->uiOffer, uiWho, mpcPeople->GetNow()) && mpcPeople->MayTake(uiWho, psSpot->uiOffer))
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
SInt32Vec2 CCityOutdoors::GetAnyNear(SInt32Vec2 sCell, int32 iFar)
{
	SInt32Vec2	sNear;

	sNear.y = sCell.y + mpcPeople->Random(-iFar, iFar);		//One at a time, as which of a line's calls is made first isn't settled.
	sNear.x = sCell.x + mpcPeople->Random(-iFar, iFar);
	return sNear;
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever asked them along goes, or else anywhere that's a walk from home, a park or a yard if there's one.  False if that's
// a long way round.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOutdoors::FindStroll(uint16 uiWho, SStepAt* psAt)
{
	SInvite*	psInvite;
	SInt32Vec2	sHome;
	SInt32Vec2	sCell;
	SInt32Vec2	sBest;
	int32		i;
	bool		bFound;
	bool		bJogs;

	psInvite = mpcPeople->GetInvites()->Get(uiWho);
	mpcPeople->GetWalkers()->SetJogs(uiWho, false);
	if ((psInvite->uiTask == PTA_Stroll) && (psInvite->uiBy != BEHAVIOUR_NONE) && (mpcPeople->GetTaskOf(psInvite->uiBy) == PTA_Stroll))
	{
		return FindPlace(uiWho, GetPlaceCell(mpcPeople->GetSteps()->Get(psInvite->uiBy)->sPlace), psAt);
	}
	bJogs = mpcPeople->GetGaits()->IsMindedToJog(uiWho);
	if (!bJogs && mpcPeople->GetChildren()->FindFarPark(uiWho, psAt))
	{
		return true;
	}
	sHome = mpcPeople->GetHomeCell(uiWho);
	bFound = false;
	for (i = 0; (i < PLACE_TRIES) && (!bFound || !mpcPeople->GetParts()->pcPaths->IsYard(sBest.x, sBest.y)); i++)
	{
		sCell = GetAnyNear(sHome, STROLL_FAR);
		if ((GetCellsApart(sCell, sHome) >= STROLL_NEAR) && mpcPeople->GetParts()->pcPaths->IsWalkable(sCell.x, sCell.y) && (!bFound || mpcPeople->GetParts()->pcPaths->IsYard(sCell.x, sCell.y)))
		{
			sBest = sCell;
			bFound = true;
		}
	}
	if (!bFound || !mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sHome, sBest, STROLL_WAY) || !FindPlace(uiWho, sBest, psAt))
	{
		return false;
	}
	mpcPeople->GetWalkers()->SetJogs(uiWho, bJogs);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In the yard that they're in already, or else by other children who play near their door, or else in any yard that's near it.  False if
// there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityOutdoors::FindYard(uint16 uiWho, SStepAt* psAt)
{
	SInt32Vec2	sHome;
	SInt32Vec2	sBy;
	SInt32Vec2	sFrom;
	SInt32Vec2	sCell;
	uint16		uiOther;
	int32		iFar;
	int32		i;

	sHome = mpcPeople->GetHomeCell(uiWho);
	sBy = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	sFrom = sBy;
	iFar = PLAY_ABOUT;
	if (!mpcPeople->GetParts()->pcPaths->IsYard(sBy.x, sBy.y) || (mpcPeople->GetRoomAt(mpcPeople->GetPlace(uiWho)) != CITY_NONE))
	{
		uiOther = FindPlayingOut(uiWho);
		sBy = (uiOther != BEHAVIOUR_NONE) ? GetPlaceCell(mpcPeople->GetPlace(uiOther)) : sHome;
		sFrom = sHome;
		iFar = (uiOther != BEHAVIOUR_NONE) ? PLAY_ABOUT : PLAY_FAR;
	}
	for (i = 0; i < PLACE_TRIES; i++)
	{
		sCell = GetAnyNear(sBy, iFar);
		if (mpcPeople->GetParts()->pcPaths->IsYard(sCell.x, sCell.y) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sFrom, sCell, PLAY_WAY) && FindPlace(uiWho, sCell, psAt))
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
uint16 CCityOutdoors::FindPlayingOut(uint16 uiWho)
{
	SInt32Vec2	sHome;
	SInt32Vec2	sCell;
	uint16		uiNearest;
	uint16		uiOther;
	int32		iNearest;
	int32		iFar;

	sHome = mpcPeople->GetHomeCell(uiWho);
	uiNearest = BEHAVIOUR_NONE;
	iNearest = PLAY_FAR + 1;
	for (uiOther = 0; uiOther < mpcPeople->NumWhos(); uiOther++)
	{
		if ((uiOther == uiWho) || ((mpcPeople->GetTaskOf(uiOther) != PTA_PlayOutside) && (mpcPeople->GetTaskOf(uiOther) != PTA_PlayOn)) || (mpcPeople->GetSteps()->Get(uiOther)->uiStep == 0))
		{
			continue;
		}
		sCell = GetPlaceCell(mpcPeople->GetPlace(uiOther));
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
bool CCityOutdoors::FindPlace(uint16 uiWho, SInt32Vec2 sCell, SStepAt* psAt)
{
	SInt32Vec2	sFine;
	SPlace		sPlace;
	int32		i;

	for (i = 0; i < CELL_TRIES; i++)
	{
		sFine.y = sCell.y * PATTERN_SIZE + mpcPeople->Random(0, PATTERN_SIZE - 1);		//One at a time, as in GetAnyNear.
		sFine.x = sCell.x * PATTERN_SIZE + mpcPeople->Random(0, PATTERN_SIZE - 1);
		sPlace = MakeCityPlace(sFine, 0);
		if (mpcPeople->GetStanding()->IsFreeOfOthers(uiWho, sPlace) && mpcPeople->GetStanding()->IsOutOfTheWay(sPlace, CITY_NONE) && !mpcPeople->GetWaiting()->IsPastJam(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
			return true;
		}
	}
	return false;
}

