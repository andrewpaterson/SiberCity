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
#include "CityBehaviour.h"
#include "CityTraffic.h"


#define STOP_FAR			260		//Game cells to the next stop, at most,
#define STOP_NEAR			30		//and at least.
#define STOP_TRIES			12
#define STOP_WALK			120		//Game cells to it on foot from where they park, at most,
#define BINS_WALK			60		//and with a sack back from there.
#define STOP_AGE			8		//Minutes since something was last sent to one that make up for a game cell further to it.
#define BINS_AGE			120		//The same for bins, which are emptied near by if there are any.
#define BINS_NEAR			50		//Game cells from one building to the next that they empty on foot, while what they drive stands there,
#define BINS_MINUTES		150		//how long that takes at most, with the way back to their depot,
#define BINS_FULL			(2 * MINUTES_IN_DAY)	//and how long nobody has been there.
#define STOP_WANTED			150		//Game cells further that they go to a shop that has as few things left as
#define STOP_FEW			6		//this.
#define STOP_MINUTES		170		//That one takes, with the way there.
#define COURIER_FAR			110		//Game cells to whoever has sent for something to eat, at most,
#define COURIER_NEAR		25		//and at least: they'd walk to anything nearer,
#define COURIER_TRIES		600
#define COURIER_LEAVE		180		//Minutes sooner than they're due anywhere that people may leave home.
#define COURIER_LATE		90		//Minutes that somebody stays up past when it should come, at least, if they're to have any.
#define COURIER_BESIDE		2		//Fine cells from whoever it's for, at least.
#define FAR_BEAT_FAR		160		//Game cells from their station that constables go by car,
#define FAR_BEAT_NEAR		40		//and how much nearer to it, or to where they are, nobody needs to,
#define FAR_BEAT_WALK		20		//and how far from where they might park.
#define FAR_BEAT_MINUTES	180		//That one takes, there and back.
#define FAR_BEAT_TRIES		200
#define FAR_BEAT_FOUND		5		//The best of so many.
#define FAR_BEAT_APART		80		//Game cells from any other officer that are as good as any more.
#define BROUGHT_ONCE_IN		(DAYS_IN_WEEK * MINUTES_IN_DAY)
#define TAKEN_BACK_FAR		60		//Game cells from where it belongs that a vehicle of their work's is taken back from, or from any that's in the road,
#define TAKEN_BACK_NEAR		60		//by its driver if they're as near to it as this.


//////////////////////////////////////////////////////////////////////////
//
// As if something had been sent to each at some time in the last week.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ForgetBrought(void)
{
	uint32	uiAt;
	uint32	ui;

	mauiBrought.ReInit();
	mauiEmptied.ReInit();
	for (ui = 0; ui < msParts.pcHomes->NumAreas(); ui++)
	{
		uiAt = GetMinuteOfAll() - HashMix32(muiSeed * 173 + ui) % BROUGHT_ONCE_IN;
		mauiBrought.Add(&uiAt);
		uiAt = GetMinuteOfAll() - HashMix32(muiSeed * 179 + ui) % BROUGHT_ONCE_IN;
		mauiEmptied.Add(&uiAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::GetMinuteOfAll(void) { return (uint32)muiDay * MINUTES_IN_DAY + muiMinute; }
SInt32Vec2 CCityBehaviour::GetAreaCell(uint16 uiArea) { return GetPlaceCell(GetSpot(GetArea(uiArea)->uiFirstSpot)->sPlace); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're out with what they drive for their work, or getting it ready to go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOnRound(uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = mcSteps.Get(uiWho);
	return IsDriverTask(psDoing->sWant.uiTask) && (psDoing->uiStep > 1);
}


//////////////////////////////////////////////////////////////////////////
//
// What they drive for their work, while they're on a round with it or if it's been left far from where it belongs and they're near it: they
// take it home, or back again.  A taxi's driver keeps it at home, and has it from when they start.  Officers share theirs, so they've only one that's near them.
// BEHAVIOUR_NONE otherwise.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetWorkVehicle(uint16 uiWho)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sStands;
	SInt32Vec2		sBelongs;
	uint16			uiPost;
	uint16			uiVehicle;
	bool			bOnRound;

	uiPost = GetPerson(uiWho)->uiPost;
	uiVehicle = (uiPost != BEHAVIOUR_NONE) ? mcVehicles.GetOfPost(uiPost) : (uint16)BEHAVIOUR_NONE;
	if ((uiVehicle != BEHAVIOUR_NONE) && IsOutWithOther(uiWho, uiVehicle))
	{
		return BEHAVIOUR_NONE;
	}
	bOnRound = IsOnRound(uiWho) || GetCases()->IsSent(uiWho);
	if ((uiVehicle != BEHAVIOUR_NONE) && (mcStolenCars.FindCar(uiVehicle) != NULL))
	{
		return BEHAVIOUR_NONE;
	}
	if ((uiVehicle == BEHAVIOUR_NONE) || (GetTaskOf(uiWho) == PTA_DriveTaxi) || (bOnRound && (GetTaskOf(uiWho) != PTA_PatrolFar) && !GetCases()->IsSent(uiWho)))
	{
		return uiVehicle;
	}
	psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace);
	sStands.Init(psPlace->uiX, psPlace->uiY);
	if (GetCellsApart(sStands, GetPlaceCell(GetPlace(uiWho))) > TAKEN_BACK_NEAR)
	{
		return BEHAVIOUR_NONE;
	}
	sBelongs = (mcVehicles.Get(uiVehicle)->uiOwnerKind == VO_Household) ? GetHomeCell(uiWho) : GetPlaceCell(GetWork()->Get(uiPost)->sPlace);
	return (bOnRound || (GetCellsApart(sStands, sBelongs) > TAKEN_BACK_FAR) || (psPlace->uiKeptFor == PARKING_IN_ROAD)) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're loading or unloading a van or a truck at the building that a game cell's in: that's where they are, or where they've just
// come from or are going.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsLoadingAt(uint16 uiWho, SInt32Vec2 sCell)
{
	const STaskStep*	psStep;
	CCityLayout*		pcLayout;
	SCityWalker*		psWalker;
	SLayoutLot*			psLot;
	SInt32Vec2			sFrom;
	SInt32Vec2			sTo;

	if ((GetTaskOf(uiWho) != PTA_Deliver) || !IsOnRound(uiWho))
	{
		return false;
	}
	psStep = mcSteps.GetStep(uiWho);
	if ((psStep == NULL) || ((psStep->uiFlags & TS_LAST) != 0))
	{
		return false;
	}
	sFrom = GetPlaceCell(GetPlace(uiWho));
	sTo = sFrom;
	psWalker = mcWalkers.Get(uiWho);
	if (mcWalkers.IsWalking(uiWho) && (psWalker->asRoute.NumElements() > 0))
	{
		sFrom = GetPlaceCell(psWalker->asRoute.Get(0)->sFrom);
		sTo = GetPlaceCell(psWalker->asRoute.Get(psWalker->asRoute.NumElements() - 1)->sTo);
	}
	pcLayout = msParts.pcCity->GetLayout();
	psLot = pcLayout->GetLotAt(sCell.x, sCell.y);
	return (psLot != NULL) && ((pcLayout->GetLotAt(sFrom.x, sFrom.y) == psLot) || (pcLayout->GetLotAt(sTo.x, sTo.y) == psLot));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what one kind of workplace sends out, or sends for, is for there: a factory's goes to warehouses, a garage's parts to factories, and
// a warehouse's to shops that are open.  A shop sends to warehouses for what it wants.  Rubbish is fetched from wherever there are bins.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsStopFor(SPost* psPost, uint16 uiArea)
{
	SHomeArea*	psArea;

	psArea = GetArea(uiArea);
	if (psArea->uiSpots == 0)
	{
		return false;
	}
	if (psPost->uiTask == PTA_Collect)
	{
		return (uiArea != psPost->uiWorkplace) && (msParts.pcHomes->FindSpot(uiArea, PAT_Bins) != HOME_SPOTS_NONE);
	}
	switch (GetArea(psPost->uiWorkplace)->uiKind)
	{
	case HK_Factory:
	case HK_Shop:
		return (psArea->uiArea == HA_Firm) && (psArea->uiKind == HK_Warehouse);
	case HK_Depot:
		return (psArea->uiArea == HA_Firm) && (psArea->uiKind == HK_Factory);
	default:
		return (psArea->uiArea == HA_Shop) && !msParts.pcHomes->IsStall(uiArea) && mcShops.IsAnythingOpen(uiArea);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a shop that sells what people own has little left.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsShortOfThings(uint16 uiArea)
{
	return (GetBelongings()->FindShelfOf(uiArea) != ITEM_NONE) && (CountHeld(GetBelongings()->FindShelfOf(uiArea), PIT_Valuable) <= STOP_FEW);
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's gone longest without anything of those that aren't far and have room to park near their door, and sooner a shop that's nearly
// sold out.  BEHAVIOUR_NONE if there's none.  Nobody else is sent there until it's the longest again.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindStopFor(uint16 uiWho, SPost* psPost)
{
	CArrayTemplate<uint32>*	pauiSent;	//By area, the last that somebody was.
	SInt32Vec2	sFrom;
	uint16		uiBest;
	uint16		ui;
	int32		iTries;
	int32		iFar;
	int32		iGood;
	int32		iBest;

	pauiSent = (psPost->uiTask == PTA_Collect) ? &mauiEmptied : &mauiBrought;
	sFrom = GetPlaceCell(GetPlace(uiWho));
	for (iTries = 0; iTries < STOP_TRIES; iTries++)
	{
		uiBest = BEHAVIOUR_NONE;
		iBest = INT32_MIN;
		for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
		{
			iFar = (GetArea(ui)->uiSpots != 0) ? GetCellsApart(sFrom, GetAreaCell(ui)) : INT32_MAX;
			if ((iFar < STOP_NEAR) || (iFar > STOP_FAR) || !IsStopFor(psPost, ui))
			{
				continue;
			}
			iGood = (int32)(GetMinuteOfAll() - *pauiSent->Get(ui)) / ((psPost->uiTask == PTA_Collect) ? BINS_AGE : STOP_AGE) - iFar;
			iGood += ((psPost->uiTask == PTA_Deliver) && IsShortOfThings(ui)) ? STOP_WANTED : 0;
			if (iGood > iBest)
			{
				iBest = iGood;
				uiBest = ui;
			}
		}
		if (uiBest == BEHAVIOUR_NONE)
		{
			return BEHAVIOUR_NONE;
		}
		*pauiSent->Get(uiBest) = GetMinuteOfAll();
		if (mcDrives.CanBeDrivenTo(GetWorkVehicle(uiWho), msParts.pcWays->GetStreetCell(GetSpot(GetArea(uiBest)->uiFirstSpot)->sPlace), (psPost->uiTask == PTA_Collect) ? BINS_WALK : STOP_WALK))
		{
			return uiBest;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest building whose bins nobody has emptied lately, as near as they'd walk to from the last.  BEHAVIOUR_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindBinsNear(uint16 uiWho, SPost* psPost)
{
	SInt32Vec2	sFrom;
	uint16		uiBest;
	uint16		ui;
	int32		iFar;
	int32		iBest;

	sFrom = GetPlaceCell(GetPlace(uiWho));
	uiBest = BEHAVIOUR_NONE;
	iBest = BINS_NEAR + 1;
	for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		iFar = (GetArea(ui)->uiSpots != 0) ? GetCellsApart(sFrom, GetAreaCell(ui)) : INT32_MAX;
		if ((iFar < iBest) && (GetMinuteOfAll() - *mauiEmptied.Get(ui) > BINS_FULL) && IsStopFor(psPost, ui) &&
			msParts.pcPaths->IsWithin(sFrom, msParts.pcWays->GetStreetCell(GetSpot(GetArea(ui)->uiFirstSpot)->sPlace), BINS_NEAR))
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	if (uiBest != BEHAVIOUR_NONE)
	{
		*mauiEmptied.Get(uiBest) = GetMinuteOfAll();
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the other of two couriers who share a scooter has taken it already, or is out with it, even if they're seeing to something of their own
// there.  Whoever's on it is still where they got on, so where it stands or is going counts too.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOutWithOther(uint16 uiWho, uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;
	SParkingPlace*	psPlace;
	uint16			uiPost;
	uint16			uiOther;
	bool			bAway;

	psVehicle = mcVehicles.Get(uiVehicle);
	if ((psVehicle->uiKind != VK_Scooter) || (psVehicle->uiOwnerKind != VO_Work))
	{
		return false;
	}
	if (mcDrives.GetState(uiVehicle) != DR_None)
	{
		return !mcDrives.IsRider(uiVehicle, uiWho);
	}
	uiPost = (psVehicle->auiPosts[0] == GetPerson(uiWho)->uiPost) ? psVehicle->auiPosts[1] : psVehicle->auiPosts[0];
	uiOther = (uiPost != BEHAVIOUR_NONE) ? GetWork()->Get(uiPost)->uiWho : (uint16)BEHAVIOUR_NONE;
	if (uiOther == BEHAVIOUR_NONE)
	{
		return false;
	}
	psPlace = mcVehicles.GetPlace(psVehicle->uiPlace);
	bAway = IsAwayFromPost(uiOther) || (GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(GetWork()->Get(uiPost)->sPlace)) > TAKEN_BACK_FAR);
	return bAway && (IsOnRound(uiOther) || GetWork()->IsDue(uiOther, 0)) && !(IsOnRound(uiWho) && IsAwayFromPost(uiWho));
}


bool CCityBehaviour::HasLostRound(uint16 uiWho) { return IsDriverTask(GetTaskOf(uiWho)) && (GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE); }		//A gang took them on, or their work's place shut, while they were out.
bool CCityBehaviour::IsAwayFromPost(uint16 uiWho) { return GetCellsApart(GetPlaceCell(GetPlace(uiWho)), GetPlaceCell(GetWork()->GetOf(uiWho)->sPlace)) > STOP_NEAR / 2; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they take what a stall or a shop sells to whoever wants it, by scooter.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCourier(uint16 uiWho)
{
	uint16	uiPost;
	uint16	uiVehicle;

	uiPost = GetPerson(uiWho)->uiPost;
	uiVehicle = ((uiPost != BEHAVIOUR_NONE) && (GetWork()->Get(uiPost)->uiTask == PTA_Deliver)) ? mcVehicles.GetOfPost(uiPost) : (uint16)BEHAVIOUR_NONE;
	return (uiVehicle != BEHAVIOUR_NONE) && (mcVehicles.Get(uiVehicle)->uiKind == VK_Scooter);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'll most likely still be where they are in so many minutes: at home, not due anywhere nor ready for bed, or at work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::WillStay(uint16 uiWho, bool bHome, uint16 uiMinutes)
{
	if (!bHome)
	{
		return GetWork()->IsDue(uiWho, uiMinutes);
	}
	return !GetWork()->IsDue(uiWho, uiMinutes) && !GetWork()->IsDue(uiWho, uiMinutes / 2) && !GetWork()->IsDue(uiWho, uiMinutes + COURIER_LEAVE) && !IsCreaturesNight(GetCreature(uiWho)->uiAge, GetCreature(uiWho)->iHours, (uint16)((muiMinute + uiMinutes + COURIER_LATE) % MINUTES_IN_DAY));
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's awake in their own dwelling, or at work in a firm, for a courier to give something to, and who'll be there for so many minutes
// if it's any: whoever's walking about in there is there now, but isn't picked.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindInArea(uint16 uiWho, uint16 uiArea, uint16 uiMinutes)
{
	uint16	uiShop;
	uint16	uiThem;
	uint16	ui;

	uiShop = GetWork()->GetOf(uiWho)->uiWorkplace;
	if (uiArea < msParts.pcHomes->NumDwellings())
	{
		ui = mpHouseholds->GetDwelling(uiArea)->uiHousehold;
		for (uiThem = (ui != BEHAVIOUR_NONE) ? mpHouseholds->Get(ui)->uiFirst : (uint16)BEHAVIOUR_NONE; uiThem != BEHAVIOUR_NONE; uiThem = mpHouseholds->GetNext(uiThem))
		{
			if ((GetCreature(uiThem)->uiAge >= CAG_Teen) && !IsAsleep(uiThem) && (msParts.pcHomes->GetAreaAt(GetPlace(uiThem)) == uiArea) && ((uiMinutes == 0) || (!IsGoing(uiThem) && WillStay(uiThem, true, uiMinutes) && mcFoodOrders.MayOrder(uiThem, uiShop))))
			{
				return uiThem;
			}
		}
		return BEHAVIOUR_NONE;
	}
	for (ui = 0; ui < GetWork()->Num(); ui++)
	{
		uiThem = GetWork()->Get(ui)->uiWho;
		if ((GetWork()->Get(ui)->uiWorkplace == uiArea) && (uiThem != BEHAVIOUR_NONE) && (uiThem != uiWho) && GetWork()->IsWorking(uiThem) && (msParts.pcHomes->GetAreaAt(GetPlace(uiThem)) == uiArea) && ((uiMinutes == 0) || (!IsGoing(uiThem) && WillStay(uiThem, false, uiMinutes) && mcFoodOrders.MayOrder(uiThem, uiShop))))
		{
			return uiThem;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever a courier brings something to: who has sent for it, or else anybody who could eat and isn't far, at home or at work in a firm.
// BEHAVIOUR_NONE if nobody could.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindCourierStop(uint16 uiWho)
{
	SHomeArea*	psArea;
	SInt32Vec2	sFrom;
	uint32		uiChance;
	uint16		uiThem;
	uint16		uiArea;
	int32		iTries;
	int32		iFar;

	uiThem = mcFoodOrders.TakeOrder(uiWho);
	if (uiThem != BEHAVIOUR_NONE)
	{
		return uiThem;
	}
	sFrom = GetPlaceCell(GetPlace(uiWho));
	uiChance = HashMix32(GetMinuteOfAll() * 0x10000 + uiWho);
	for (iTries = 0; iTries < COURIER_TRIES; iTries++)
	{
		uiChance = HashMix32(uiChance);
		uiArea = (uint16)(uiChance % msParts.pcHomes->NumAreas());
		psArea = GetArea(uiArea);
		if ((psArea->uiSpots == 0) || ((uiArea >= msParts.pcHomes->NumDwellings()) && ((psArea->uiArea != HA_Firm) || (psArea->uiKind == HK_Prison))))
		{
			continue;
		}
		iFar = GetCellsApart(sFrom, GetAreaCell(uiArea));
		uiThem = ((iFar >= COURIER_NEAR) && (iFar <= COURIER_FAR)) ? FindInArea(uiWho, uiArea, COURIER_COMES) : (uint16)BEHAVIOUR_NONE;
		if ((uiThem != BEHAVIOUR_NONE) && (mcDrives.GetMinutesTo(GetWorkVehicle(uiWho), msParts.pcWays->GetStreetCell(GetPlace(uiThem)), COURIER_WALK) <= COURIER_RIDE))
		{
			mcFoodOrders.AddOrder(uiThem, GetWork()->GetOf(uiWho)->uiWorkplace, uiWho, uiArea < msParts.pcHomes->NumDwellings());
			return uiThem;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they drive to next for their work.  They don't set out if they wouldn't be back in time, and go back from the first stop if it's got
// too late for another.  What a shop has sent for is taken to it, and a courier goes back for more once everything they had has been brought.  Bins are emptied from one
// building to the next.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindStop(uint16 uiWho, SStepAt* psAt)
{
	SPost*	psPost;
	uint32	uiSpot;
	uint16	uiStop;
	uint8	uiHome;
	SPlace	sBeside;
	uint16	uiThem;
	bool	bOut;

	psPost = GetWork()->GetOf(uiWho);
	if ((mcDrives.GetWays() == NULL) || (GetWorkVehicle(uiWho) == BEHAVIOUR_NONE))
	{
		return false;
	}
	uiHome = GetArea(psPost->uiWorkplace)->uiKind;
	bOut = IsAwayFromPost(uiWho);
	if (IsCourier(uiWho) && (!bOut || (mcFoodOrders.FindFoodWith(uiWho) != NULL)))
	{
		uiThem = (bOut || GetWork()->IsDue(uiWho, COURIER_MINUTES)) ? FindCourierStop(uiWho) : (uint16)BEHAVIOUR_NONE;
		if (uiThem == BEHAVIOUR_NONE)
		{
			return false;
		}
		psAt->sPlace = (mcStanding.FindFree(uiWho, mcFoodOrders.GetFoodPlace(uiThem), &sBeside, COURIER_BESIDE) && mcStanding.Take(uiWho, sBeside)) ? sBeside : mcFoodOrders.GetFoodPlace(uiThem);
		return true;
	}
	uiStop = (bOut && (psPost->uiTask == PTA_Collect) && GetWork()->IsDue(uiWho, BINS_MINUTES)) ? FindBinsNear(uiWho, psPost) : (uint16)BEHAVIOUR_NONE;
	if (bOut && (uiStop == BEHAVIOUR_NONE) && ((uiHome == HK_Shop) || IsCourier(uiWho) || !GetWork()->IsDue(uiWho, STOP_MINUTES * 2)))
	{
		psAt->sPlace = psPost->sPlace;
		return true;
	}
	uiStop = ((uiStop == BEHAVIOUR_NONE) && GetWork()->IsDue(uiWho, STOP_MINUTES * 2)) ? FindStopFor(uiWho, psPost) : uiStop;
	if (uiStop == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiSpot = msParts.pcHomes->FindSpot(uiStop, (uint8)((psPost->uiTask == PTA_Collect) ? PAT_Bins : PAT_Goods));
	uiSpot = (uiSpot != HOME_SPOTS_NONE) ? uiSpot : msParts.pcHomes->FindSpot(uiStop, PAT_Round);
	uiSpot = (uiSpot != HOME_SPOTS_NONE) ? uiSpot : GetArea(uiStop)->uiFirstSpot;
	psAt->sPlace = GetSpot(FindFreeSpot(uiWho, uiStop, GetSpot(uiSpot)->uiAt, uiSpot))->sPlace;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever sent for something has it, and a shop's shelves are full again.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Deliver(uint16 uiWho)
{
	uint32	uiShelf;
	uint16	uiShop;

	CPersonWorld::Deliver(uiWho);
	mcFoodOrders.BringFood(uiWho);
	uiShop = mcShops.GetAt(GetPlace(uiWho));
	uiShelf = (uiShop != BEHAVIOUR_NONE) ? GetBelongings()->FindShelfOf(uiShop) : ITEM_NONE;
	if (uiShelf != ITEM_NONE)
	{
		GetBelongings()->FillShelf(uiShelf, GetBelongings()->GetSoldAt(uiShop));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pavement by it, or for whoever drives none or has nothing to put in it, where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindByVehicle(uint16 uiWho, SStepAt* psAt)
{
	uint16	uiVehicle;

	uiVehicle = GetWorkVehicle(uiWho);
	psAt->sPlace = GetPlace(uiWho);
	if ((uiVehicle != BEHAVIOUR_NONE) && (mcDrives.GetWays() != NULL) && (mpItems->FindCarried(uiWho, PIT_Sack) != ITEM_NONE))
	{
		psAt->sPlace = GetStreetPlace(mcDrives.GetWays()->GetFoot(mcVehicles.Get(uiVehicle)->uiPlace)->sCell);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's nothing to fetch where they work, if they came back there and not to one more stop.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::Collect(uint16 uiWho)
{
	if (msParts.pcHomes->GetAreaAt(GetPlace(uiWho)) == GetWork()->GetOf(uiWho)->uiWorkplace)
	{
		GetPerson(uiWho)->uiAtPost = muiNow;
		return true;
	}
	return CPersonWorld::Collect(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Game cells to the nearest officer who's at work, but for one.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetFarFromPolice(uint16 uiWho, SInt32Vec2 sCell)
{
	uint16	uiOther;
	uint16	ui;
	int32	iNearest;

	iNearest = INT32_MAX;
	for (ui = 0; ui < GetWork()->Num(); ui++)
	{
		uiOther = GetWork()->Get(ui)->uiWho;
		if ((GetWork()->Get(ui)->uiDress == PDR_Police) && (uiOther != BEHAVIOUR_NONE) && (uiOther != uiWho) && GetWork()->IsWorking(uiOther))
		{
			iNearest = Lesser(iNearest, GetCellsApart(sCell, GetPlaceCell(GetPlace(uiOther))));
		}
	}
	return iNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// The car that whoever has a post shares, if it stands somewhere far from their station and nobody's driving it: whoever left it there was
// called away.  BEHAVIOUR_NONE otherwise.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindLeftVehicle(uint16 uiPost)
{
	SParkingPlace*	psPlace;
	uint16			uiVehicle;

	uiVehicle = mcVehicles.GetOfPost(uiPost);
	if ((uiVehicle == BEHAVIOUR_NONE) || (mcDrives.HasRiders(uiVehicle)) || (mcStolenCars.FindCar(uiVehicle) != NULL))
	{
		return BEHAVIOUR_NONE;
	}
	psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace);
	return (GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(GetWork()->Get(uiPost)->sPlace)) > TAKEN_BACK_FAR) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere in the streets that they can park near, not too far, that's far from any other officer.  It's near their station as for anyone on foot, if
// somebody else has the car, it's too late to go far or there's nowhere to go with it.  A car that was left somewhere is fetched first.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindFarBeat(uint16 uiWho, SStepAt* psAt)
{
	SDriveFoot*		psFoot;
	SInt32Vec2		sStation;
	SInt32Vec2		sHere;
	SInt32Vec2		sCell;
	uint16			uiVehicle;
	int32			iFound;
	int32			iFar;
	int32			iGood;
	int32			iBest;
	int32			i;

	FindBeat(uiWho, psAt);
	if ((mcDrives.GetWays() == NULL) || !GetWork()->IsDue(uiWho, FAR_BEAT_MINUTES))
	{
		return;
	}
	uiVehicle = GetWorkVehicle(uiWho);
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		uiVehicle = FindLeftVehicle(GetPerson(uiWho)->uiPost);
		if (uiVehicle != BEHAVIOUR_NONE)
		{
			psAt->sPlace = GetStreetPlace(mcDrives.GetWays()->GetFoot(mcVehicles.Get(uiVehicle)->uiPlace)->sCell);
		}
		return;
	}
	if (mcDrives.HasRiders(uiVehicle))
	{
		return;
	}
	sStation = GetPlaceCell(GetWork()->GetOf(uiWho)->sPlace);
	sHere = GetPlaceCell(GetPlace(uiWho));
	iFound = 0;
	iBest = INT32_MIN;
	for (i = 0; (i < FAR_BEAT_TRIES) && (iFound < FAR_BEAT_FOUND); i++)
	{
		//A little way from where they'd park if they can walk there, or right beside it.
		psFoot = mcDrives.GetWays()->GetFoot(Random(0, (int32)mcVehicles.NumOffRoads() - 1));
		sCell.x = psFoot->sCell.x + Random(-FAR_BEAT_WALK, FAR_BEAT_WALK);
		sCell.y = psFoot->sCell.y + Random(-FAR_BEAT_WALK, FAR_BEAT_WALK);
		sCell = msParts.pcPaths->IsWithin(psFoot->sCell, sCell, FAR_BEAT_WALK * 2) ? sCell : psFoot->sCell;
		iFar = GetCellsApart(sStation, sCell);
		if ((iFar < FAR_BEAT_NEAR) || (iFar > FAR_BEAT_FAR) || (GetCellsApart(sHere, sCell) < FAR_BEAT_NEAR) || !msParts.pcPaths->IsWalkable(sCell.x, sCell.y) ||
			!mcDrives.CanBeDrivenTo(uiVehicle, sCell, FAR_BEAT_WALK * 3))
		{
			continue;
		}
		iFound++;
		iGood = Lesser(GetFarFromPolice(uiWho, sCell), FAR_BEAT_APART) * 2 - GetCellsApart(sHere, sCell);
		if (iGood > iBest)
		{
			iBest = iGood;
			psAt->sPlace = MakeCellPlace(sCell);
		}
	}
}
