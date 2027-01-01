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
// The very spot that somebody does what they're at in: a seat, a place in the queue, where they stand, their rounds, or beside somebody.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CitySpots.h"


#define QUEUE_APART				2		//Fine cells between one in a queue and the next.
#define SIT_TO_WAIT				5		//Minutes that somebody would have to wait for their turn, at least, to sit down till then,
#define SEAT_KEPT				150		//and how long the seat's kept for them, which is as long as anybody waits.
#define AID_FAR					2		//Fine cells from somebody who lies there that whoever sees to them is,
#define STAND_BY_FAR				4		//and whoever only stands by them.
#define ROUND_NEAR				40		//Fine cells from their desk that those who work at one go to see to something.
#define BEAT_FAR				28		//Game cells from their station, each way, that constables go.
#define BEAT_TRIES				24
#define SEAT_NO_TABLE		400		//Fine cells further that somebody goes for a table to eat at, in the place that they've their meal from,
#define TABLE_FAR			48		//and with a meal from a machine or from home at work, how far to one,
#define SEAT_FAR			16		//and to a seat with none.
#define TABLE_FAR_OUT		10		//Game cells, the same in the street,
#define BENCH_FAR_OUT		4
#define BESIDE_FAR			3		//Fine cells: how far apart two stand who are together.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySpots::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody else has what they've come for, and they're behind them in the queue for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySpots::IsQueuing(uint16 uiWho)
{
	const STaskStep*	psStep;
	uint32				uiOffer;

	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	uiOffer = mpcPeople->GetSteps()->Get(uiWho)->sWant.uiOffer;
	return (psStep != NULL) && (psStep->uiAt == AT_Offer) && ((psStep->uiAct == TA_Go) || (psStep->uiAct == TA_Wait)) && (uiOffer != ITEM_NONE) && (mpcPeople->GetOffers()->GetPlaceInQueue(uiOffer, uiWho) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Their place in the line behind whoever's there: straight back from it, or near by where there's no room for a line.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCitySpots::FindInQueue(uint16 uiWho)
{
	SRoomSpot*	psSpot;
	SInt32Vec2	sFine;
	SInt32Vec2	sBack;
	SPlace		sOffer;
	SPlace		sLine;
	SPlace		sMine;
	uint32		uiOffer;
	uint32		uiSpot;
	int32		iBack;

	uiSpot = FindWaitingSeat(uiWho);
	if (uiSpot != HOME_SPOTS_NONE)
	{
		mpcPeople->GetStanding()->Take(uiWho, mpcPeople->GetSpot(uiSpot)->sPlace);
		return mpcPeople->GetSpot(uiSpot)->sPlace;
	}
	uiOffer = mpcPeople->GetSteps()->Get(uiWho)->sWant.uiOffer;
	sOffer = mpcPeople->GetOffers()->Get(uiOffer)->sPlace;
	uiSpot = mpcPeople->GetParts()->pcHomes->GetSpotOfOffer(uiOffer);
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		iBack = mpcPeople->GetOffers()->GetPlaceInQueue(uiOffer, uiWho) * QUEUE_APART;
		sBack = GetSideStep(GetOppositeSide((ECitySide)psSpot->uiFacing));
		sFine = GetPlaceFine(sOffer);
		sFine.Init(sFine.x + sBack.x * iBack, sFine.y + sBack.y * iBack);
		if ((sFine.x >= 0) && (sFine.y >= 0))
		{
			sLine = MakeCityPlace(sFine, GetPlaceStorey(sOffer));
			if ((mpcPeople->GetRoomAt(sLine) == mpcPeople->GetRoomAt(sOffer)) && mpcPeople->GetStanding()->CanStand(sLine) && mpcPeople->GetStanding()->IsFreeOfOthers(uiWho, sLine) && mpcPeople->GetStanding()->Take(uiWho, sLine))
			{
				return sLine;
			}
		}
	}
	if (mpcPeople->GetStanding()->GetMine(uiWho, &sMine) && (mpcPeople->GetRoomAt(sMine) == mpcPeople->GetRoomAt(sOffer)) && !sMine.Is(sOffer))
	{
		return sMine;			//Whoever was before them hasn't moved up yet, or there's no line.
	}
	return (mpcPeople->GetStanding()->FindFree(uiWho, sOffer, &sMine) && mpcPeople->GetStanding()->Take(uiWho, sMine)) ? sMine : sOffer;
}


//////////////////////////////////////////////////////////////////////////
//
// The seat that they wait for their turn in, which is theirs till then: the nearest free one in the room that they're in that isn't at a table
// or where whoever's served stands, if it'll take a while.  That's the waiting room, on the way to what's in a room behind it.  HOME_SPOTS_NONE if
// they stand in the line.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCitySpots::FindWaitingSeat(uint16 uiWho)
{
	SDoing*		psDoing;
	SOffer*		psOffer;
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint32		uiBest;
	uint16		uiRoom;
	int32		iFar;
	int32		iBest;

	psDoing = mpcPeople->GetSteps()->Get(uiWho);
	uiSpot = GetWaitingSeat(uiWho);
	if (uiSpot != HOME_SPOTS_NONE)
	{
		return uiSpot;
	}
	psOffer = mpcPeople->GetOffers()->Get(psDoing->sWant.uiOffer);
	uiRoom = mpcPeople->GetRoomAt(mpcPeople->GetPlace(uiWho));
	if ((psDoing->uiFound != ITEM_NONE) || (psOffer->uiArea == BEHAVIOUR_NONE) || (uiRoom == CITY_NONE) || (GetWaitInQueue(uiWho) < SIT_TO_WAIT) || (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Baby))
	{
		return HOME_SPOTS_NONE;
	}
	uiBest = HOME_SPOTS_NONE;
	iBest = INT32_MAX;
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(psOffer->uiArea, PAT_Seat); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(psOffer->uiArea, PAT_Seat, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		iFar = mpcPeople->GetParts()->pcWays->GetFar(mpcPeople->GetPlace(uiWho), psSpot->sPlace);
		if ((iFar < iBest) && !psSpot->bAtTable && !psSpot->sPlace.Is(psOffer->sPlace) && (mpcPeople->GetRoomAt(psSpot->sPlace) == uiRoom) && !IsAnothers(uiWho, psSpot->sPlace) && mpcPeople->GetOffers()->CanTake(psSpot->uiOffer, uiWho, mpcPeople->GetNow()))
		{
			iBest = iFar;
			uiBest = uiSpot;
		}
	}
	if ((uiBest == HOME_SPOTS_NONE) || !mpcPeople->GetOffers()->Take(mpcPeople->GetSpot(uiBest)->uiOffer, uiWho, mpcPeople->GetNow(), SEAT_KEPT))
	{
		return HOME_SPOTS_NONE;
	}
	psDoing->uiFound = mpcPeople->GetSpot(uiBest)->uiOffer;
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The seat that they've taken to wait in already, or HOME_SPOTS_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCitySpots::GetWaitingSeat(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint32				uiSpot;

	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	psDoing = mpcPeople->GetSteps()->Get(uiWho);
	if ((psStep == NULL) || (psStep->uiAt != AT_Offer) || (psDoing->uiFound == ITEM_NONE))
	{
		return HOME_SPOTS_NONE;
	}
	uiSpot = mpcPeople->GetParts()->pcHomes->GetSpotOfOffer(psDoing->uiFound);
	return ((uiSpot != HOME_SPOTS_NONE) && (mpcPeople->GetSpot(uiSpot)->uiAt == PAT_Seat)) ? uiSpot : HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Their turn's come, so the seat's anybody's.
//
//////////////////////////////////////////////////////////////////////////
void CCitySpots::LeaveWaitingSeat(uint16 uiWho)
{
	SDoing*	psDoing;

	if (GetWaitingSeat(uiWho) != HOME_SPOTS_NONE)
	{
		psDoing = mpcPeople->GetSteps()->Get(uiWho);
		mpcPeople->GetOffers()->Leave(psDoing->uiFound, uiWho, mpcPeople->GetNow());
		psDoing->uiFound = ITEM_NONE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they sit there till their turn comes.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySpots::IsWaitingSeated(uint16 uiWho)
{
	uint32	uiSpot;

	uiSpot = IsQueuing(uiWho) ? GetWaitingSeat(uiWho) : HOME_SPOTS_NONE;
	return (uiSpot != HOME_SPOTS_NONE) && mpcPeople->GetSpot(uiSpot)->sPlace.Is(mpcPeople->GetPlace(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// How many minutes those before them will take, if each is as long as they'll be themselves.
//
//////////////////////////////////////////////////////////////////////////
int32 CCitySpots::GetWaitInQueue(uint16 uiWho)
{
	const STaskKind*	psTask;
	SDoing*				psDoing;
	int32				iServed;
	uint8				ui;

	psDoing = mpcPeople->GetSteps()->Get(uiWho);
	psTask = mpcPeople->GetTask(psDoing->sWant.uiTask);
	iServed = 0;
	for (ui = 0; ui < psTask->uiSteps; ui++)
	{
		iServed += ((psTask->asSteps[ui].uiAt == AT_Offer) && (psTask->asSteps[ui].uiAct != TA_Wait)) ? psTask->asSteps[ui].uiMinutes : 0;
	}
	return iServed * mpcPeople->GetOffers()->GetPlaceInQueue(psDoing->sWant.uiOffer, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they stand while they're at what they do.  Mostly that's where it's done.  Somebody who only stands about or is with
// another has a place of their own, not where another is and not in front of what others use, and some of them go over to a wall that's near.
// Where more come to one thing than there's room for at it, as at the cooker of a bunkhouse or where taxis wait, the rest are round about it.
// Nobody stays on a crossing.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCitySpots::FindStanding(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	SInt32Vec2			sFine;
	SInt32Vec2			sStep;
	SPlace				sPlace;
	SPlace				sMine;
	uint32				uiSpot;
	int32				iFar;
	int32				iApart;
	uint8				uiSide;
	bool				bIdle;
	bool				bCompany;
	bool				bAnywhere;	//What they do needn't be done just there.
	bool				bRoom;
	bool				bMine;

	sPlace = mpcPeople->GetPlace(uiWho);
	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	psDoing = mpcPeople->GetSteps()->Get(uiWho);
	if ((GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE) || (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Baby))
	{
		mpcPeople->GetStanding()->Leave(uiWho);
		return sPlace;
	}
	if ((psStep != NULL) && (psStep->uiAt == AT_Offer) && (psDoing->sWant.uiOffer != ITEM_NONE))
	{
		if (IsQueuing(uiWho))
		{
			sPlace = FindInQueue(uiWho);
		}
		else
		{
			LeaveWaitingSeat(uiWho);
			sPlace = mpcPeople->GetOffers()->Get(psDoing->sWant.uiOffer)->sPlace;
		}
		if ((psStep->uiAct == TA_Take) && IsAnothers(uiWho, sPlace))
		{
			//They reach past whoever was there first.
			if (mpcPeople->GetStanding()->IsSettled(uiWho, STAND_PACKED) && mpcPeople->GetStanding()->GetMine(uiWho, &sMine))
			{
				return sMine;
			}
			if (mpcPeople->GetStanding()->FindFree(uiWho, sPlace, &sMine, 1) && mpcPeople->GetStanding()->Take(uiWho, sMine))
			{
				mpcPeople->GetStanding()->Settle(uiWho, STAND_PACKED);
				return sMine;
			}
		}
		mpcPeople->GetStanding()->Take(uiWho, sPlace);
		return sPlace;
	}
	uiSpot = ((psStep != NULL) && (psStep->uiAt == AT_Found)) ? mpcPeople->GetParts()->pcHomes->GetSpotOfOffer(psDoing->uiFound) : HOME_SPOTS_NONE;
	if ((uiSpot != HOME_SPOTS_NONE) && (mpcPeople->GetSpot(uiSpot)->uiUse == SU_Sit))
	{
		//Two seats at a table may be got on to from the one place.
		mpcPeople->GetStanding()->Take(uiWho, mpcPeople->GetSpot(uiSpot)->sPlace);
		return mpcPeople->GetSpot(uiSpot)->sPlace;
	}
	bIdle = (psStep != NULL) && (IsTaskIdle(psDoing->sWant.uiTask) || (psDoing->sWant.uiTask == PTA_Smoke));
	bIdle = bIdle && (FindBalcony(uiWho, sPlace) == HOME_SPOTS_NONE);		//Nobody else has any business at its door.
	bIdle = bIdle && ((psStep->uiAt != AT_Found) || (psDoing->uiFound == ITEM_NONE)) && !mpcPeople->GetWork()->IsAtPost(uiWho);
	bMine = mpcPeople->GetStanding()->GetMine(uiWho, &sMine);
	if ((psStep != NULL) && ((psDoing->sWant.uiTask == PTA_GiveAid) || (psDoing->sWant.uiTask == PTA_StandBy)))
	{
		return FindBeside(uiWho, mpcPeople->GetPlace(mpcPeople->GetThem(uiWho)), ((psDoing->sWant.uiTask == PTA_StandBy) && (psStep->uiAct == TA_Do)) ? STAND_BY_FAR : AID_FAR);
	}
	if ((psStep != NULL) && (psStep->uiAct != TA_Go) && mpcPeople->GetGrief()->FindGrievingPlace(uiWho, &sPlace))
	{
		return sPlace;
	}
	if (bMine && bIdle && mpcPeople->GetPeopleShown()->IsLeaner(uiWho) && mpcPeople->GetStanding()->FindWall(uiWho, sMine, &uiSide, &iFar) && (iFar != 0))
	{
		sStep = GetSideStep((ECitySide)uiSide);
		sFine = GetPlaceFine(sMine);
		sFine.Init(sFine.x + sStep.x * iFar, sFine.y + sStep.y * iFar);
		sMine = MakeCityPlace(sFine, GetPlaceStorey(sMine));
		bMine = mpcPeople->GetStanding()->Take(uiWho, sMine);
	}
	bCompany = (psStep != NULL) && (mpcPeople->IsVisitTask(psDoing->sWant.uiTask) || (psDoing->sWant.uiTask == PTA_PlayWith) || (psDoing->sWant.uiTask == PTA_SeeToBed)) && ((psStep->uiAt != AT_Found) || (psDoing->uiFound == ITEM_NONE));
	bAnywhere = (psStep != NULL) && ((psStep->uiAt == AT_Found) || (psStep->uiAt == AT_Here)) && (!mpcPeople->GetWork()->IsAtPost(uiWho) || (psDoing->sWant.uiTask == PTA_DriveTaxi) || IsRoundsTask(psDoing->sWant.uiTask)) && !mpcPeople->GetCases()->IsLockedUp(uiWho);
	iApart = 1;
	if (bIdle || bCompany || (bAnywhere && (psStep->uiAt == AT_Found) && (psDoing->uiFound == ITEM_NONE)))
	{
		iApart = STAND_APART;
	}
	else if (bAnywhere && (psStep->uiAt == AT_Here))
	{
		iApart = STAND_PACKED;
	}
	sPlace = bMine ? sMine : sPlace;
	bRoom = bMine && mpcPeople->GetStanding()->IsSettled(uiWho, iApart);
	bRoom = !mpcPeople->GetStanding()->IsOnCrossing(sPlace) && (bRoom || (mpcPeople->GetStanding()->IsFreeOfOthers(uiWho, sPlace, iApart) && mpcPeople->GetStanding()->Take(uiWho, sPlace)));
	if ((!bRoom || (bIdle && mpcPeople->GetStanding()->IsFront(sPlace))) && (bIdle || bCompany || bAnywhere || mpcPeople->GetStanding()->IsOnCrossing(sPlace)) && mpcPeople->GetStanding()->FindFree(uiWho, sPlace, &sMine) && mpcPeople->GetStanding()->Take(uiWho, sMine))
	{
		sPlace = sMine;
	}
	if (bRoom || mpcPeople->GetStanding()->Take(uiWho, sPlace))
	{
		mpcPeople->GetStanding()->Settle(uiWho, iApart);
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The balcony of their home that they're at the door of to smoke on it, or HOME_SPOTS_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCitySpots::FindBalcony(uint16 uiWho, SPlace sPlace)
{
	uint32	uiSpot;
	uint16	uiHome;

	uiHome = mpcPeople->GetCreature(uiWho)->uiHome;
	if ((uiHome == BEHAVIOUR_NONE) || (mpcPeople->GetTaskOf(uiWho) != PTA_Smoke))
	{
		return HOME_SPOTS_NONE;
	}
	uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiHome, CPA_Balcony);
	while ((uiSpot != HOME_SPOTS_NONE) && !mpcPeople->GetSpot(uiSpot)->sPlace.Is(sPlace))
	{
		uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiHome, CPA_Balcony, uiSpot);
	}
	return uiSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// Out in the street by their own door, or by that of where they work if they're there.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCitySpots::GetOutside(uint16 uiWho)
{
	SCityLot*	psLot;
	SInt32Vec2	sCell;
	uint16		uiWork;

	sCell = mpcPeople->GetHomeCell(uiWho);
	uiWork = mpcPeople->GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		psLot = mpcPeople->GetLot(mpcPeople->GetArea(uiWork)->uiLot);
		sCell.Init(psLot->uiDoorX, psLot->uiDoorY);
	}
	return MakeCellPlace(sCell);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody else is there, or is on their way to it.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySpots::IsAnothers(uint16 uiWho, SPlace sPlace)
{
	uint16	uiOther;

	uiOther = mpcPeople->GetStanding()->GetWho(sPlace);
	return (uiOther != STANDING_NOBODY) && (uiOther != uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Another of an area's spots that are for the same if somebody has that one.  The same one if they're all taken: then they wait
// for it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCitySpots::FindFree(uint16 uiWho, uint16 uiArea, uint8 uiAt, uint32 uiSpot)
{
	uint32	uiOther;

	if ((uiSpot == HOME_SPOTS_NONE) || !IsAnothers(uiWho, mpcPeople->GetSpot(uiSpot)->sPlace))
	{
		return uiSpot;
	}
	for (uiOther = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, uiAt); uiOther != HOME_SPOTS_NONE; uiOther = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, uiAt, uiOther))
	{
		if (!IsAnothers(uiWho, mpcPeople->GetSpot(uiOther)->sPlace))
		{
			return uiOther;
		}
	}
	return uiSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// At the washer or the dryer of an area that their washing's in.  One with nobody's in it if theirs isn't in any, and if there's none of those
// one that nobody's at: whatever was left there is taken out.  False if it has no such machine.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySpots::UseMachine(uint16 uiWho, uint16 uiArea, uint8 uiAt, SStepAt* psAt)
{
	CItemStore*	pcItems;
	SPlace		sPlace;
	uint32		uiSpot;
	uint32		uiFree;
	uint32		uiWashing;

	uiSpot = (uiArea != BEHAVIOUR_NONE) ? mpcPeople->GetParts()->pcHomes->PickSpot(uiArea, uiAt, HashMix32(uiWho * 31 + (uint32)mpcPeople->GetDay())) : HOME_SPOTS_NONE;
	if (uiSpot == HOME_SPOTS_NONE)
	{
		return false;
	}
	pcItems = mpcPeople->GetItems();
	uiFree = HOME_SPOTS_NONE;
	psAt->sPlace = mpcPeople->GetSpot(FindFree(uiWho, uiArea, uiAt, uiSpot))->sPlace;
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, uiAt); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, uiAt, uiSpot))
	{
		sPlace = mpcPeople->GetSpot(uiSpot)->sPlace;
		uiWashing = pcItems->FindLying(sPlace, PIT_Washing);
		if ((uiWashing != ITEM_NONE) && (pcItems->GetOwner(uiWashing) == uiWho))
		{
			psAt->sPlace = sPlace;
			return true;
		}
		uiFree = ((uiFree == HOME_SPOTS_NONE) && (uiWashing == ITEM_NONE) && !IsAnothers(uiWho, sPlace)) ? uiSpot : uiFree;
	}
	if (uiFree != HOME_SPOTS_NONE)
	{
		psAt->sPlace = mpcPeople->GetSpot(uiFree)->sPlace;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// At the first of an area's spots that are for it and that's free, if it has one: otherwise what's there is left.
//
//////////////////////////////////////////////////////////////////////////
void CCitySpots::UseSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, SStepAt* psAt)
{
	uint32	uiSpot;

	uiSpot = (uiArea != BEHAVIOUR_NONE) ? FindFree(uiWho, uiArea, uiAt, mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, uiAt)) : HOME_SPOTS_NONE;
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psAt->sPlace = mpcPeople->GetSpot(uiSpot)->sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An area's nearest that's free, if it's nearer than *piNearest.  One with no table before it is as good as iNoTable further off.  None that's past a way that they gave up on.
//
//////////////////////////////////////////////////////////////////////////
void CCitySpots::FindSeatIn(uint16 uiWho, uint16 uiArea, int32 iNoTable, int32* piNearest, SStepAt* psAt)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	int32		iFar;

	uiSpot = (uiArea != BEHAVIOUR_NONE) ? mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, PAT_Seat) : HOME_SPOTS_NONE;
	for (; uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, PAT_Seat, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		iFar = mpcPeople->GetParts()->pcWays->GetFar(mpcPeople->GetInvites()->GetSeatSide(uiWho), psSpot->sPlace) + (int32)((HashMix32(uiWho * 7 + uiSpot + mpcPeople->GetNow() / 90) & 7) * 3) + (psSpot->bAtTable ? 0 : iNoTable);
		if ((iFar < *piNearest) && mpcPeople->GetOffers()->CanTake(psSpot->uiOffer, uiWho, mpcPeople->GetNow()) && !mpcPeople->GetWaiting()->IsPastJam(uiWho, psSpot->sPlace))
		{
			*piNearest = iFar;
			psAt->sPlace = psSpot->sPlace;
			psAt->uiOffer = psSpot->uiOffer;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something to see to where they work, near them unless they're on their rounds, or where they are if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCitySpots::FindRound(uint16 uiWho, SStepAt* psAt)
{
	uint32	uiSpot;
	uint32	uiFound;
	uint32	uiChance;
	uint16	uiArea;
	uint16	uiSeen;
	bool	bRounds;

	uiArea = mpcPeople->GetWorkArea(uiWho);
	if (uiArea == BEHAVIOUR_NONE)
	{
		return;
	}
	if ((mpcPeople->GetTaskOf(uiWho) == PTA_Haul) && (mpcPeople->GetItems()->FindCarried(uiWho, PIT_Crate) != ITEM_NONE) && FindStorage(uiWho, uiArea, psAt))
	{
		return;
	}
	bRounds = IsRoundsTask(mpcPeople->GetTaskOf(uiWho)) || (mpcPeople->GetTaskOf(uiWho) == PTA_Haul);
	uiFound = HOME_SPOTS_NONE;
	uiSeen = 0;
	uiChance = HashMix32(mpcPeople->GetSeed() + uiWho * 157u + ((uint32)mpcPeople->GetNow() << 16));
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, PAT_Round); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, PAT_Round, uiSpot))
	{
		if ((bRounds || (mpcPeople->GetParts()->pcWays->GetFar(mpcPeople->GetPlace(uiWho), mpcPeople->GetSpot(uiSpot)->sPlace) <= ROUND_NEAR)) && !IsAnothers(uiWho, mpcPeople->GetSpot(uiSpot)->sPlace))
		{
			uiSeen++;
			uiFound = (HashMix32(uiChance + uiSpot) % uiSeen == 0) ? uiSpot : uiFound;
		}
	}
	if (uiFound != HOME_SPOTS_NONE)
	{
		psAt->sPlace = mpcPeople->GetSpot(uiFound)->sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where they work, as near as there's room to somebody who serves at a counter, or to something in the vault.  They stay where they are if
// there's nobody and nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCitySpots::FindCash(uint16 uiWho, uint8 uiAt, SStepAt* psAt)
{
	SRoomSpot*	psSpot;
	SPlace		sPlace;
	uint32		uiSpot;
	uint32		uiChance;
	uint16		uiArea;
	uint16		uiSeen;
	uint8		uiFor;
	bool		bIs;

	psAt->sPlace = mpcPeople->GetPlace(uiWho);
	uiArea = mpcPeople->GetWorkArea(uiWho);
	if (uiArea == BEHAVIOUR_NONE)
	{
		return;
	}
	uiFor = (uint8)((uiAt == PAT_Counter) ? PAT_Post : PAT_Round);
	uiChance = HashMix32(mpcPeople->GetSeed() + uiWho * 173u + ((uint32)mpcPeople->GetNow() << 16));
	uiSeen = 0;
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, uiFor); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiArea, uiFor, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		bIs = (uiAt == PAT_Counter) ? (psSpot->uiUse == SU_Behind) : (psSpot->uiProp == PR_DepositBoxes);
		if (bIs && (HashMix32(uiChance + uiSpot) % ++uiSeen == 0))
		{
			psAt->sPlace = psSpot->sPlace;
		}
	}
	if (!mpcPeople->GetStanding()->Take(uiWho, psAt->sPlace) && mpcPeople->GetStanding()->FindFree(uiWho, psAt->sPlace, &sPlace) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a crate's taken: to what holds goods on another storey of the building that they work in.  False if there's none, or if there's
// no goods lift to it, as nobody carries one up a stair.  All of a lot's areas of work are together.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySpots::FindStorage(uint16 uiWho, uint16 uiArea, SStepAt* psAt)
{
	CCityHomes*	pcHomes;
	SPlace		sPlace;
	uint32		uiSpot;
	uint32		uiChance;
	uint16		uiCore;
	uint16		uiSeen;
	size		uiFirst;
	size		ui;

	pcHomes = mpcPeople->GetParts()->pcHomes;
	uiChance = HashMix32(mpcPeople->GetSeed() + uiWho * 163u + ((uint32)mpcPeople->GetNow() << 16));
	uiSeen = 0;
	for (uiFirst = uiArea; (uiFirst > pcHomes->NumDwellings()) && (pcHomes->GetArea(uiFirst - 1)->uiLot == pcHomes->GetArea(uiArea)->uiLot); uiFirst--)
	{
	}
	for (ui = uiFirst; (ui < pcHomes->NumAreas()) && (pcHomes->GetArea(ui)->uiLot == pcHomes->GetArea(uiArea)->uiLot); ui++)
	{
		for (uiSpot = pcHomes->FindSpot((uint16)ui, PAT_Round); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindSpot((uint16)ui, PAT_Round, uiSpot))
		{
			sPlace = mpcPeople->GetSpot(uiSpot)->sPlace;
			if ((GetPlaceStorey(sPlace) == GetPlaceStorey(mpcPeople->GetPlace(uiWho))) || !HoldsGoods(mpcPeople->GetSpot(uiSpot)->uiProp) || IsAnothers(uiWho, sPlace))
			{
				continue;
			}
			uiCore = mpcPeople->GetParts()->pcWays->GetCoreOf((GetPlaceStorey(sPlace) > 0) ? sPlace : mpcPeople->GetPlace(uiWho));
			if ((uiCore != CITY_NONE) && mpcPeople->GetParts()->pcWays->GetCore(uiCore)->bGoods)
			{
				uiSeen++;
				psAt->sPlace = (HashMix32(uiChance + uiSpot) % uiSeen == 0) ? sPlace : psAt->sPlace;
			}
		}
	}
	return uiSeen != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere in the streets near where they work, that takes them down another each time.
//
//////////////////////////////////////////////////////////////////////////
void CCitySpots::FindBeat(uint16 uiWho, SStepAt* psAt)
{
	SCityLot*	psLot;
	SInt32Vec2	sCell;
	uint16		uiPost;
	int32		i;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	psLot = ((uiPost != BEHAVIOUR_NONE) && (mpcPeople->GetLotOfPost(uiPost) != CITY_NONE)) ? mpcPeople->GetLot(mpcPeople->GetLotOfPost(uiPost)) : NULL;
	for (i = 0; (psLot != NULL) && (i < BEAT_TRIES); i++)
	{
		sCell.x = psLot->uiDoorX + mpcPeople->Random(-BEAT_FAR, BEAT_FAR);
		sCell.y = psLot->uiDoorY + mpcPeople->Random(-BEAT_FAR, BEAT_FAR);
		if (mpcPeople->GetStanding()->CanStand(MakeCellPlace(sCell)))		//Not on a crossing.
		{
			psAt->sPlace = MakeCellPlace(sCell);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a meal that's carried to a seat.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMealFetched(uint16 uiTask) { return (uiTask == PTA_EatAtHome) || (uiTask == PTA_JoinMeal) || (uiTask == PTA_EatOut); }


//////////////////////////////////////////////////////////////////////////
//
// One that nobody has, and nobody will before they've done with it: where they eat or drink out or wait for their washing,
// or at work, or at home.  A meal's taken to one at a table if there is one.  Someone who finds none stands.
//
//////////////////////////////////////////////////////////////////////////
void CCitySpots::FindSeat(uint16 uiWho, SStepAt* psAt)
{
	SWant*	psWant;
	uint16	uiShop;
	uint16	uiWork;
	int32	iNearest;
	int32	iNoTable;

	iNearest = INT32_MAX;
	psWant = &mpcPeople->GetSteps()->Get(uiWho)->sWant;
	iNoTable = IsMealFetched(psWant->uiTask) ? SEAT_NO_TABLE : 0;
	if (((psWant->uiTask == PTA_EatOut) || (psWant->uiTask == PTA_Drink)) && (psWant->uiOffer != ITEM_NONE))
	{
		FindSeatIn(uiWho, mpcPeople->GetOffers()->Get(psWant->uiOffer)->uiArea, iNoTable, &iNearest, psAt);
		return;
	}
	if (psWant->uiTask == PTA_Laundry)
	{
		uiShop = mpcPeople->GetShops()->GetAt(mpcPeople->GetPlace(uiWho));
		if (uiShop != BEHAVIOUR_NONE)
		{
			FindSeatIn(uiWho, uiShop, iNoTable, &iNearest, psAt);
			return;
		}
	}
	uiWork = mpcPeople->GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		FindSeatIn(uiWho, uiWork, iNoTable, &iNearest, psAt);
		FindSeatIn(uiWho, mpcPeople->GetArea(uiWork)->uiStaff, iNoTable, &iNearest, psAt);
		return;
	}
	if (mpcPeople->GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE)
	{
		return;
	}
	FindSeatIn(uiWho, mpcPeople->GetCreature(uiWho)->uiHome, iNoTable, &iNearest, psAt);
	if ((iNearest == INT32_MAX) || ((iNoTable != 0) && (iNearest >= iNoTable)))
	{
		FindSeatIn(uiWho, mpcPeople->GetHomeArea(uiWho)->uiShared, iNoTable, &iNearest, psAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever eats in the street sits at a table near by, or on a bench that's nearer.  False if there's neither.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySpots::FindTableOutside(uint16 uiWho, SStepAt* psAt)
{
	SInt32Vec2	sCell;
	uint32		uiSpot;
	int32		iFar;

	sCell = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	iFar = TABLE_FAR_OUT;
	uiSpot = mpcPeople->GetOutdoors()->FindSpot(uiWho, PTA_SitOutside, sCell, -1, iFar, true);
	if (uiSpot == HOME_SPOTS_NONE)
	{
		iFar = BENCH_FAR_OUT;
		uiSpot = mpcPeople->GetOutdoors()->FindSpot(uiWho, PTA_SitOutside, sCell, -1, iFar);
	}
	if ((uiSpot == HOME_SPOTS_NONE) || !mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sCell, GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace), iFar * 2))
	{
		return false;
	}
	psAt->sPlace = mpcPeople->GetSpot(uiSpot)->sPlace;
	psAt->uiOffer = mpcPeople->GetSpot(uiSpot)->uiOffer;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has something to eat and no seat takes it to a table that's near by, or to a seat that's nearer, and what they had it from is
// the next one's then.  With neither they stay where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCitySpots::FindTable(uint16 uiWho, SStepAt* psAt)
{
	SWant*	psWant;
	uint32	uiSpot;
	uint16	uiArea;
	int32	iNearest;

	psWant = &mpcPeople->GetSteps()->Get(uiWho)->sWant;
	uiSpot = FindOf(uiWho);
	uiArea = (psWant->uiOffer != ITEM_NONE) ? mpcPeople->GetOffers()->Get(psWant->uiOffer)->uiArea : mpcPeople->GetWorkArea(uiWho);
	if (((uiSpot != HOME_SPOTS_NONE) && (mpcPeople->GetSpot(uiSpot)->uiUse == SU_Sit)) || (uiArea == BEHAVIOUR_NONE))
	{
		return;
	}
	if ((uiArea == mpcPeople->GetParts()->pcHomes->GetOutdoors()) || mpcPeople->GetParts()->pcHomes->IsStall(uiArea))
	{
		FindTableOutside(uiWho, psAt);
	}
	else
	{
		iNearest = TABLE_FAR + SEAT_FAR;
		FindSeatIn(uiWho, uiArea, TABLE_FAR, &iNearest, psAt);
		if (mpcPeople->GetWorkArea(uiWho) != BEHAVIOUR_NONE)
		{
			FindSeatIn(uiWho, mpcPeople->GetArea(mpcPeople->GetWorkArea(uiWho))->uiStaff, TABLE_FAR, &iNearest, psAt);
		}
		else
		{
			iNearest = ((psAt->uiOffer == ITEM_NONE) && mpcPeople->IsHome(uiWho)) ? SEAT_NO_TABLE : iNearest;		//From a machine that their building has.
			FindSeatIn(uiWho, mpcPeople->GetCreature(uiWho)->uiHome, TABLE_FAR, &iNearest, psAt);
		}
	}
	if ((psAt->uiOffer != ITEM_NONE) && (psWant->uiOffer != ITEM_NONE))
	{
		mpcPeople->GetOffers()->Leave(psWant->uiOffer, uiWho, mpcPeople->GetNow());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCitySpots::FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	SHomeArea*	psArea;
	SPlace		sPlace;
	uint16		uiHome;
	uint32		uiSpot;

	if (mpcPeople->GetRounds()->HasLost(uiWho))
	{
		return false;
	}
	uiHome = mpcPeople->GetCreature(uiWho)->uiHome;
	psArea = mpcPeople->GetHomeArea(uiWho);
	switch (uiAt)
	{
	case PAT_Wardrobe:
		if ((mpcPeople->GetPerson(uiWho)->uiWardrobe != ITEM_NONE) && (mpcPeople->GetVisitors()->Find(uiWho) == NULL))		//Visitors have a bag with them.
		{
			psAt->sPlace = mpcPeople->GetItems()->GetHolder(mpcPeople->GetPerson(uiWho)->uiWardrobe)->sPlace;
		}
		return true;
	case PAT_Cooker:
		UseSpot(uiWho, psArea->uiShared, PAT_Cooker, psAt);
		UseSpot(uiWho, uiHome, PAT_Cooker, psAt);
		return true;
	case PAT_Bin:
		UseSpot(uiWho, uiHome, PAT_Cooker, psAt);		//For whoever has none.
		UseSpot(uiWho, psArea->uiShared, PAT_Bin, psAt);
		UseSpot(uiWho, uiHome, PAT_Bin, psAt);
		return true;
	case PAT_Larder:
		UseSpot(uiWho, uiHome, PAT_Cooker, psAt);
		if ((uiHome != BEHAVIOUR_NONE) && (mpcPeople->GetHolders(uiHome)->uiLarder != ITEM_NONE))		//Visitors have none.
		{
			psAt->sPlace = mpcPeople->GetItems()->GetHolder(mpcPeople->GetHolders(uiHome)->uiLarder)->sPlace;
		}
		return true;
	case CAT_Them:
		return FindBesideThem(uiWho, psAt);
	case PAT_Seat:
		FindSeat(uiWho, psAt);
		return true;
	case PAT_Table:
		FindTable(uiWho, psAt);
		return true;
	case PAT_SeatByThem:
		mpcPeople->GetTalks()->FindSeatByThem(uiWho, psAt);
		return true;
	case PAT_Round:
		FindRound(uiWho, psAt);
		return true;
	case PAT_Beat:
		FindBeat(uiWho, psAt);
		return true;
	case PAT_Plaything:
		mpcPeople->GetOutdoors()->FindNextPlaything(uiWho, psAt);
		return true;
	case PAT_NextPlant:
		mpcPeople->GetOutdoors()->FindNextPlant(uiWho, psAt);
		return true;
	case PAT_NearPost:
		mpcPeople->GetOnCall()->FindNear(uiWho, psAt);
		return true;
	case PAT_SeatNear:
		mpcPeople->GetOnCall()->FindSeatNear(uiWho, psAt);
		return true;
	case PAT_FarBeat:
		mpcPeople->GetRounds()->FindFarBeat(uiWho, psAt);
		return true;
	case PAT_Stop:
		return mpcPeople->GetRounds()->FindStop(uiWho, psAt);
	case PAT_Vehicle:
		mpcPeople->GetRounds()->FindByVehicle(uiWho, psAt);
		return true;
	case PAT_Lift:
		return mpcPeople->GetGivenLifts()->FindLiftPlace(uiWho, psAt);
	case PAT_Station:
		return mpcPeople->GetEstate()->FindStation(uiWho, &psAt->sPlace);
	case PAT_Spot:
	case PAT_Rest:
		return mpcPeople->GetGrief()->FindGrieving(uiWho, uiAt, psStep, psAt);
	case PAT_Fare:
		return mpcPeople->GetGivenLifts()->FindFare(uiWho, psAt);
	case PAT_FareTo:
		return mpcPeople->GetGivenLifts()->FindFareTo(uiWho, psAt);
	case PAT_Stroll:
		return mpcPeople->GetOutdoors()->FindStroll(uiWho, psAt);
	case PAT_Yard:
		return mpcPeople->GetOutdoors()->FindYard(uiWho, psAt);
	case PAT_Meeting:
		return mpcPeople->GetAppointments()->FindMeeting(uiWho, psAt);
	case PAT_Police:
		return mpcPeople->GetLosing()->FindAtPolice(uiWho, psAt);
	case PAT_PrisonSeat:
	case PAT_PrisonYard:
	case PAT_Booth:
	case PAT_BoothInside:
		return mpcPeople->GetPrison()->FindPlace(uiWho, uiAt, psAt);
	case PAT_ByJob:
	case PAT_InJob:
	case PAT_JobCar:
		return mpcPeople->GetJobs()->FindForJob(uiWho, uiAt, psAt);
	case PAT_GetAway:
		return mpcPeople->GetJobs()->FindForGetaway(uiWho, uiAt, psAt);
	case PAT_Back:
	case PAT_Crime:
	case PAT_ByDoor:
		ReturnOnFalse(mpcPeople->CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt));
		psAt->sPlace = (uiAt == PAT_ByDoor) ? mpcPeople->GetBurglaries()->GetOutsideFor(mpcPeople->GetCrimes()->FindBy(uiWho)) : ((uiAt == PAT_Back) ? mpcPeople->GetWeapons()->GetBackFrom(uiWho, mpcPeople->GetThem(uiWho)) : psAt->sPlace);
		if (!mpcPeople->GetStanding()->Take(uiWho, psAt->sPlace) && mpcPeople->GetStanding()->FindFree(uiWho, psAt->sPlace, &sPlace) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
		}
		return true;
	case PAT_Broken:
		return mpcPeople->GetBrokenThings()->FindByBroken(uiWho, psAt);
	case CPA_Airing:
		return mpcPeople->GetRoomAir()->FindByAir(uiWho, psAt);
	case PAT_JoyRide:
	case PAT_OwnCar:
		return mpcPeople->GetStolenCars()->FindStolenAt(uiWho, uiAt, psAt);
	case PAT_Phone:
		mpcPeople->FindPhone(uiWho, psAt);
		return true;
	case PAT_BusStop:
		return mpcPeople->GetCrews()->FindStop(uiWho, &psAt->sPlace);
	case PAT_Pitch:
		return mpcPeople->FindPitch(uiWho, &psAt->sPlace);
	case PAT_Corner:
		return mpcPeople->GetGangs()->FindCorner(uiWho, &psAt->sPlace);
	case CAT_Home:
		if (uiHome == BEHAVIOUR_NONE)
		{
			psAt->sPlace = mpcPeople->GetPlace(uiWho);		//They've nowhere to go back to, and go on from there.
			return true;
		}
		return mpcPeople->CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt);
	case PAT_LitterBin:
		psAt->sPlace = mpcPeople->GetPlace(uiWho);
		mpcPeople->GetBins()->FindBinPlace(uiWho, psAt);
		return true;
	case PAT_Bins:
		psAt->sPlace = GetOutside(uiWho);
		mpcPeople->GetBins()->FindBinPlace(uiWho, psAt);
		UseSpot(uiWho, psArea->uiShared, PAT_Bins, psAt);
		return true;
	case PAT_Washer:
		if ((mpcPeople->GetParts()->pcHomes->FindSpot(uiHome, PAT_Washer) == HOME_SPOTS_NONE) && ((psArea->uiShared == BEHAVIOUR_NONE) || (mpcPeople->GetParts()->pcHomes->FindSpot(psArea->uiShared, PAT_Washer) == HOME_SPOTS_NONE)))
		{
			return mpcPeople->GetShops()->FindIn(uiWho, uiAt, psAt);
		}
		UseMachine(uiWho, psArea->uiShared, PAT_Washer, psAt);
		UseMachine(uiWho, uiHome, PAT_Washer, psAt);
		return true;
	case PAT_Dryer:
		return UseMachine(uiWho, mpcPeople->GetShops()->GetAt(mpcPeople->GetPlace(uiWho)), PAT_Dryer, psAt);
	case PAT_Counter:
	case PAT_Vault:
		FindCash(uiWho, uiAt, psAt);
		return true;
	case PAT_Goods:
	case PAT_Trolley:
	case PAT_Shop:
	case PAT_Till:
	case PAT_Locker:
	case PAT_Slip:
		return mpcPeople->GetShops()->FindIn(uiWho, uiAt, psAt);
	case PAT_Outside:
		uiSpot = ((uiHome != BEHAVIOUR_NONE) && (mpcPeople->GetTaskOf(uiWho) == PTA_Smoke)) ? mpcPeople->GetParts()->pcHomes->FindSpot(uiHome, CPA_Balcony) : HOME_SPOTS_NONE;
		for (; uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiHome, CPA_Balcony, uiSpot))
		{
			if (!IsAnothers(uiWho, mpcPeople->GetSpot(uiSpot)->sPlace))
			{
				psAt->sPlace = mpcPeople->GetSpot(uiSpot)->sPlace;
				return true;
			}
		}
		psAt->sPlace = GetOutside(uiWho);
		if (mpcPeople->GetStanding()->FindFree(uiWho, psAt->sPlace, &sPlace) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
		}
		return true;
	default:
		return mpcPeople->CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Their own pod, if they sleep in one: nobody else sees into it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCitySpots::FindBedToRest(uint16 uiWho)
{
	SRoomSpot*	psBed;

	if (!mpcPeople->IsHome(uiWho) || (mpcPeople->GetBed(uiWho) == HOME_SPOTS_NONE) || (mpcPeople->GetTended(uiWho) != BEHAVIOUR_NONE))
	{
		return ITEM_NONE;
	}
	psBed = mpcPeople->GetSpot(mpcPeople->GetBed(uiWho));
	return ((psBed->uiProp == PR_SleepingPods) && mpcPeople->GetOffers()->CanTake(psBed->uiOffer, uiWho, mpcPeople->GetNow()) && !mpcPeople->GetWaiting()->IsPastJam(uiWho, psBed->sPlace)) ? psBed->uiOffer : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The spot someone's at, HOME_SPOTS_NONE for none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCitySpots::FindOf(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint32				uiSpot;
	uint16				uiWork;
	uint16				uiShop;
	SPlace				sPlace;

	sPlace = mpcPeople->GetPlace(uiWho);
	psDoing = mpcPeople->GetSteps()->Get(uiWho);
	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	if (psStep != NULL)
	{
		uiSpot = mpcPeople->GetParts()->pcHomes->GetSpotOfOffer((psStep->uiAt == AT_Offer) ? psDoing->sWant.uiOffer : psDoing->uiFound);
		if ((uiSpot != HOME_SPOTS_NONE) && mpcPeople->GetSpot(uiSpot)->sPlace.Is(sPlace))
		{
			return uiSpot;
		}
		if (IsWaitingSeated(uiWho))
		{
			return GetWaitingSeat(uiWho);
		}
	}
	uiSpot = mpcPeople->GetWork()->IsAtPost(uiWho) ? mpcPeople->GetWork()->GetSpotOf(mpcPeople->GetPerson(uiWho)->uiPost) : HOME_SPOTS_NONE;
	if (uiSpot != HOME_SPOTS_NONE)
	{
		return uiSpot;
	}
	uiSpot = FindBalcony(uiWho, sPlace);
	if (uiSpot != HOME_SPOTS_NONE)
	{
		return uiSpot;
	}
	uiSpot = mpcPeople->GetPrison()->FindSpotAt(uiWho, sPlace);
	if (uiSpot != HOME_SPOTS_NONE)
	{
		return uiSpot;
	}
	uiWork = mpcPeople->GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		return mpcPeople->GetParts()->pcHomes->FindSpotAt(uiWork, sPlace);
	}
	uiShop = mpcPeople->GetShops()->GetAt(sPlace);
	if (uiShop != BEHAVIOUR_NONE)
	{
		return mpcPeople->GetParts()->pcHomes->FindSpotAt(uiShop, sPlace);
	}
	if (mpcPeople->GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE)
	{
		return HOME_SPOTS_NONE;
	}
	uiSpot = mpcPeople->GetParts()->pcHomes->FindSpotAt(mpcPeople->GetCreature(uiWho)->uiHome, sPlace);
	if ((uiSpot == HOME_SPOTS_NONE) && (mpcPeople->GetHomeArea(uiWho)->uiShared != BEHAVIOUR_NONE))
	{
		uiSpot = mpcPeople->GetParts()->pcHomes->FindSpotAt(mpcPeople->GetHomeArea(uiWho)->uiShared, sPlace);
	}
	return uiSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// A place of their own as near to whoever they see to as they can have, or that one's.  They keep the one they've got if it's far enough away.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCitySpots::FindBeside(uint16 uiWho, SPlace sThem, int32 iBeside)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	SPlace		sMine;

	sFrom = GetPlaceFine(sThem);
	if (mpcPeople->GetStanding()->GetMine(uiWho, &sMine))
	{
		sTo = GetPlaceFine(sMine);
		if (Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)) >= iBeside)
		{
			return sMine;
		}
	}
	return (mpcPeople->GetStanding()->FindFree(uiWho, sThem, &sMine, iBeside) && mpcPeople->GetStanding()->Take(uiWho, sMine)) ? sMine : mpcPeople->GetPlace(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Next to whom their task's about and not on top of them, where that can be seen and there's room.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySpots::FindBesideThem(uint16 uiWho, SStepAt* psAt)
{
	uint16	uiThem;

	uiThem = mpcPeople->GetThem(uiWho);
	if (uiThem == BEHAVIOUR_NONE)
	{
		return false;
	}
	psAt->sPlace = mpcPeople->GetPlace(uiThem);
	if (mpcPeople->GetChildren()->IsAlongTask(mpcPeople->GetTaskOf(uiWho)) && mpcPeople->GetWalkers()->IsWalking(uiThem))
	{
		psAt->sPlace = mpcPeople->GetWalkers()->Get(uiThem)->sGoal;
	}
	if (IsArrestTask(mpcPeople->GetTaskOf(uiWho)) && mpcPeople->GetStolenCars()->IsDrivingAway(uiThem) && (mpcPeople->GetDrives()->GetWays() != NULL))
	{
		psAt->sPlace = GetStreetPlace(mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(mpcPeople->GetStolenCars()->FindCar(mpcPeople->GetStolenCars()->GetCarTakenBy(uiThem))->uiTo)->sCell);		//They'll have to stop there.
	}
	if (mpcPeople->GetWalkers()->IsShown(psAt->sPlace) && (GetPlaceStorey(psAt->sPlace) != CITY_PLACE_INSIDE))
	{
		FindNextTo(uiWho, psAt->sPlace, mpcPeople->GetGrief()->GetBesideFar(uiWho, BESIDE_FAR), &psAt->sPlace);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A place iBeside fine cells straight to one side of another in the same room, or in the same street: a free one if there is any.  False if
// there's no room on any side.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySpots::FindNextTo(uint16 uiWho, SPlace sThem, int32 iBeside, SPlace* psDest)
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
		if ((i < CS_Max) && !mpcPeople->GetStanding()->IsFreeOfOthers(uiWho, sPlace))
		{
			continue;		//Only if there's nowhere else.
		}
		if ((mpcPeople->GetRoomAt(sPlace) == mpcPeople->GetRoomAt(sThem)) && (mpcPeople->GetParts()->pcWays->GetFloors()->CanStand(sPlace) || mpcPeople->GetParts()->pcPaths->IsWalkable(sBeside.x / PATTERN_SIZE, sBeside.y / PATTERN_SIZE)))
		{
			*psDest = sPlace;
			return true;
		}
	}
	return false;
}

