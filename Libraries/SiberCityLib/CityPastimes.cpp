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
// Games of chess in the parks and squares.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityBehaviour.h"
#include "CityPastimes.h"


#define CHESS_FAR		30		//Game cells on foot from their door.
#define CHESS_WAITED	20		//How much further off, of those, a table is as good as one with nobody at it, if somebody waits there to play.
#define CHESS_ASKS		5		//Minutes between one time that somebody who waits at a table asks for a game and the next.
#define CHESS_WAITS		1		//The step of PTA_PlayChess that they wait at.
#define CHESS_STRENGTH	12		//As a bench.
#define GARDEN_ONE_IN	6		//Of those who are grown.
#define CHESS_ONE_IN	4		//Of those who aren't children.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPastimes::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// The same ones for good.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPastimes::PlaysChess(uint16 uiWho)
{
	return (mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Teen) && (HashMix32(mpcPeople->GetSeed() * 617 + uiWho) % CHESS_ONE_IN == 0);
}
bool CCityPastimes::Gardens(uint16 uiWho)
{
	return (mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown) && (HashMix32(mpcPeople->GetSeed() * 577 + uiWho) % GARDEN_ONE_IN == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The other seat at a chess table: the two were made one after the other.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityPastimes::GetSpotAcross(uint32 uiSpot)
{
	return (mpcPeople->GetSpot(uiSpot)->uiPlace == 0) ? uiSpot + 1 : uiSpot - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has a seat at a chess table, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityPastimes::GetPlayerAt(uint32 uiSpot)
{
	uint32	uiOffer;
	uint16	uiPlayer;

	uiOffer = mpcPeople->GetSpot(uiSpot)->uiOffer;
	uiPlayer = mpcPeople->GetOffers()->Get(uiOffer)->uiHeldBy;
	if ((uiPlayer == BEHAVIOUR_NONE) || !mpcPeople->GetOffers()->IsHeldBy(uiOffer, uiPlayer, mpcPeople->GetNow()) || (mpcPeople->GetTaskOf(uiPlayer) != PTA_PlayChess))
	{
		return BEHAVIOUR_NONE;
	}
	return uiPlayer;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest table that isn't a long way round, and sooner one where somebody whom they don't mind waits for a game: only one of those,
// if bWaited is true.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPastimes::FindChess(uint16 uiWho, bool bWaited, SWant* psWant)
{
	SRoomSpot*	psSpot;
	SInt32Vec2	sHome;
	uint32		uiSpot;
	uint32		uiBest;
	uint16		uiOutdoors;
	uint16		uiOther;
	int32		iBest;
	int32		iFar;

	uiOutdoors = mpcPeople->GetParts()->pcHomes->GetOutdoors();
	sHome = mpcPeople->GetHomeCell(uiWho);
	uiBest = HOME_SPOTS_NONE;
	iBest = CHESS_FAR + 1;
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayChess); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayChess, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		iFar = GetCellsApart(GetPlaceCell(psSpot->sPlace), sHome);
		if ((iFar > CHESS_FAR) || !mpcPeople->GetOffers()->CanTake(psSpot->uiOffer, uiWho, mpcPeople->GetNow()) || !mpcPeople->MayTake(uiWho, psSpot->uiOffer))
		{
			continue;
		}
		uiOther = GetPlayerAt(GetSpotAcross(uiSpot));
		if ((uiOther == BEHAVIOUR_NONE) ? bWaited : (mpcPeople->GetTies()->GetFeeling(uiWho, uiOther) < 0))
		{
			continue;
		}
		iFar -= (uiOther != BEHAVIOUR_NONE) ? CHESS_WAITED : 0;
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = uiSpot;
		}
	}
	if ((uiBest == HOME_SPOTS_NONE) || !mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sHome, GetPlaceCell(mpcPeople->GetSpot(uiBest)->sPlace), CHESS_FAR))
	{
		return false;
	}
	psWant->Init(PTA_PlayChess, CHESS_STRENGTH, mpcPeople->GetSpot(uiBest)->uiOffer, BL_Need, CN_Fun, BEHAVIOUR_NONE);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever waits at a table with nobody on their way to it asks again now and then, among those who live by it.
//
//////////////////////////////////////////////////////////////////////////
void CCityPastimes::Pass(void)
{
	uint32	uiSpot;
	uint16	uiOutdoors;
	uint16	uiWho;

	uiOutdoors = mpcPeople->GetParts()->pcHomes->GetOutdoors();
	if ((uiOutdoors == BEHAVIOUR_NONE) || (mpcPeople->GetNow() % CHESS_ASKS != 0) || mpcPeople->IsDark())
	{
		return;
	}
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayChess); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayChess, uiSpot))
	{
		uiWho = GetPlayerAt(uiSpot);
		if ((uiWho != BEHAVIOUR_NONE) && (mpcPeople->GetSteps()->Get(uiWho)->uiStep == CHESS_WAITS) && (GetPlayerAt(GetSpotAcross(uiSpot)) == BEHAVIOUR_NONE))
		{
			mpcPeople->GetInvites()->AskAnyPlayer(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The offer of the seat across from whoever plays, for whom they've asked to a game, or ITEM_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityPastimes::GetAcross(uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = mpcPeople->GetSteps()->Get(uiWho);
	if (mpcPeople->GetSteps()->IsFree(uiWho) || (psDoing->sWant.uiTask != PTA_PlayChess) || (psDoing->sWant.uiOffer == ITEM_NONE))
	{
		return ITEM_NONE;
	}
	return mpcPeople->GetSpot(GetSpotAcross(mpcPeople->GetParts()->pcHomes->GetSpotOfOffer(psDoing->sWant.uiOffer)))->uiOffer;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has the seat across from them, there or on their way, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityPastimes::GetOpponent(uint16 uiWho)
{
	uint32	uiOffer;

	uiOffer = GetAcross(uiWho);
	return (uiOffer != ITEM_NONE) ? GetPlayerAt(mpcPeople->GetParts()->pcHomes->GetSpotOfOffer(uiOffer)) : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityPastimes::IsOpponentHere(uint16 uiWho)
{
	uint16	uiOther;

	uiOther = GetOpponent(uiWho);
	return (uiOther != BEHAVIOUR_NONE) && (mpcPeople->GetSteps()->Get(uiOther)->uiStep > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever they played has got up.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPastimes::IsChessOver(uint16 uiWho) { return !IsOpponentHere(uiWho); }

