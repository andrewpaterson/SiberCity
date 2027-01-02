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
#include "CityRounds.h"
#include "CityTraffic.h"
#include "Loads.h"
#include "SavedItems.h"


#define STOP_FAR			260		//Game cells to the next stop, at most,
#define STOP_NEAR			30		//and at least.
#define STOP_TRIES			12
#define STOP_WALK			120		//Game cells to it on foot from where they park, at most,
#define STOP_AGE			8		//Minutes since something was last sent to one that make up for a game cell further to it.
#define BINS_MINUTES		150		//That one more lot of bins takes at most, with the way back to their depot.
#define STOP_WANTED			150		//Game cells further that they go to a shop that has as few things left as
#define STOP_FEW			6		//this.
#define STOP_MINUTES		170		//That one takes, with the way there.
#define STOP_CRATES			5		//That a shop takes, at most.  A warehouse takes all there are.
#define BACK_NEAR			12		//Game cells to the back of what they drive, from beside it.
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
#define MATE_DEPOT			80			//Game cells to the truck from whoever goes along with it, at most, in the yard of their depot,
#define MATE_LOST			40			//and anywhere else, where they've been left behind if it's any more,
#define MATE_NEAR			10			//and from the bins that its driver empties to any that they see to meanwhile.
#define BROUGHT_ONCE_IN		(DAYS_IN_WEEK * MINUTES_IN_DAY)
#define TAKEN_BACK_FAR		60		//Game cells from where it belongs that a vehicle of their work's is taken back from, or from any that's in the road,
#define TAKEN_BACK_NEAR		60		//by its driver if they're as near to it as this.
#define TAKE_BACK_STRENGTH	150		//Of wanting to, once their hours are over: as of being at work.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRounds::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	mauiBrought.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRounds::Kill(void)
{
	mauiBrought.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &mauiBrought); }
bool CCityRounds::Read(CFileReader* pcFile)
{
	mauiBrought.Resize(mpcPeople->GetParts()->pcHomes->NumAreas());
	return ReadAllItems(pcFile, &mauiBrought);
}


//////////////////////////////////////////////////////////////////////////
//
// As if something had been sent to each at some time in the last week.
//
//////////////////////////////////////////////////////////////////////////
void CCityRounds::ForgetBrought(void)
{
	uint32	uiAt;
	uint32	ui;

	mauiBrought.ReInit();
	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		uiAt = mpcPeople->GetMinuteOfAll() - HashMix32(mpcPeople->GetSeed() * 173 + ui) % BROUGHT_ONCE_IN;
		mauiBrought.Add(&uiAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're out with what they drive for their work, or getting it ready to go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsOn(uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = mpcPeople->GetSteps()->Get(uiWho);
	return IsDriverTask(psDoing->sWant.uiTask) && (psDoing->uiStep > 1);
}


//////////////////////////////////////////////////////////////////////////
//
// What they drive for their work, while they're on a round with it or if it's been left far from where it belongs and they're near it: they
// take it home, or back again.  A taxi's driver keeps it at home, and has it from when they start.  Officers share theirs, so they've only one that's near them.
// BEHAVIOUR_NONE otherwise.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRounds::GetVehicle(uint16 uiWho)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sStands;
	SInt32Vec2		sBelongs;
	uint16			uiPost;
	uint16			uiVehicle;
	bool			bOnRound;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	uiVehicle = (uiPost != BEHAVIOUR_NONE) ? mpcPeople->GetVehicles()->GetOfPost(uiPost) : (uint16)BEHAVIOUR_NONE;
	if ((uiVehicle != BEHAVIOUR_NONE) && IsOutWithOther(uiWho, uiVehicle))
	{
		return BEHAVIOUR_NONE;
	}
	bOnRound = IsOn(uiWho) || mpcPeople->GetCases()->IsSent(uiWho);
	if ((uiVehicle != BEHAVIOUR_NONE) && (mpcPeople->GetStolenCars()->FindCar(uiVehicle) != NULL))
	{
		return BEHAVIOUR_NONE;
	}
	if ((uiVehicle == BEHAVIOUR_NONE) || (mpcPeople->GetTaskOf(uiWho) == PTA_DriveTaxi) || (bOnRound && (mpcPeople->GetTaskOf(uiWho) != PTA_PatrolFar) && !mpcPeople->GetCases()->IsSent(uiWho)))
	{
		return uiVehicle;
	}
	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	sStands.Init(psPlace->uiX, psPlace->uiY);
	if (GetCellsApart(sStands, GetPlaceCell(mpcPeople->GetPlace(uiWho))) > TAKEN_BACK_NEAR)
	{
		return BEHAVIOUR_NONE;
	}
	sBelongs = (mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwnerKind == VO_Household) ? mpcPeople->GetHomeCell(uiWho) : GetPlaceCell(mpcPeople->GetWork()->Get(uiPost)->sPlace);
	return (bOnRound || (GetCellsApart(sStands, sBelongs) > TAKEN_BACK_FAR) || (psPlace->uiKeptFor == PARKING_IN_ROAD)) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're loading or unloading a van or a truck at the building that a game cell's in: that's where they are, or where they've just
// come from or are going.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsLoadingAt(uint16 uiWho, SInt32Vec2 sCell)
{
	const STaskStep*	psStep;
	CCityLayout*		pcLayout;
	SCityWalker*		psWalker;
	SLayoutLot*			psLot;
	SInt32Vec2			sFrom;
	SInt32Vec2			sTo;

	if ((mpcPeople->GetTaskOf(uiWho) != PTA_Deliver) || !IsOn(uiWho))
	{
		return false;
	}
	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	if ((psStep == NULL) || ((psStep->uiFlags & TS_LAST) != 0))
	{
		return false;
	}
	sFrom = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	sTo = sFrom;
	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	if (mpcPeople->GetWalkers()->IsWalking(uiWho) && (psWalker->asRoute.NumElements() > 0))
	{
		sFrom = GetPlaceCell(psWalker->asRoute.Get(0)->sFrom);
		sTo = GetPlaceCell(psWalker->asRoute.Get(psWalker->asRoute.NumElements() - 1)->sTo);
	}
	pcLayout = mpcPeople->GetParts()->pcCity->GetLayout();
	psLot = pcLayout->GetLotAt(sCell.x, sCell.y);
	return (psLot != NULL) && ((pcLayout->GetLotAt(sFrom.x, sFrom.y) == psLot) || (pcLayout->GetLotAt(sTo.x, sTo.y) == psLot));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what one kind of workplace sends out, or sends for, is for there: a factory's goes to warehouses, a garage's parts to factories, and
// a warehouse's to shops that are open.  A shop sends to warehouses for what it wants.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsStopFor(SPost* psPost, uint16 uiArea)
{
	SHomeArea*	psArea;

	psArea = mpcPeople->GetArea(uiArea);
	if (psArea->uiSpots == 0)
	{
		return false;
	}
	switch (mpcPeople->GetArea(psPost->uiWorkplace)->uiKind)
	{
	case HK_Factory:
	case HK_Shop:
		return (psArea->uiArea == HA_Firm) && (psArea->uiKind == HK_Warehouse);
	case HK_Depot:
		return (psArea->uiArea == HA_Firm) && (psArea->uiKind == HK_Factory);
	default:
		return (psArea->uiArea == HA_Shop) && !mpcPeople->GetParts()->pcHomes->IsStall(uiArea) && mpcPeople->GetShops()->IsAnythingOpen(uiArea);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a shop that sells what people own has little left.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsShortOfThings(uint16 uiArea)
{
	return (mpcPeople->GetBelongings()->FindShelfOf(uiArea) != ITEM_NONE) && (mpcPeople->CountHeld(mpcPeople->GetBelongings()->FindShelfOf(uiArea), PIT_Valuable) <= STOP_FEW);
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's gone longest without anything of those that aren't far and have room to park near their door, and sooner a shop that's nearly
// sold out.  BEHAVIOUR_NONE if there's none.  Nobody else is sent there until it's the longest again.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRounds::FindStopFor(uint16 uiWho, SPost* psPost)
{
	SInt32Vec2	sFrom;
	uint16		uiBest;
	uint16		ui;
	int32		iTries;
	int32		iFar;
	int32		iGood;
	int32		iBest;

	sFrom = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	for (iTries = 0; iTries < STOP_TRIES; iTries++)
	{
		uiBest = BEHAVIOUR_NONE;
		iBest = INT32_MIN;
		for (ui = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
		{
			iFar = (mpcPeople->GetArea(ui)->uiSpots != 0) ? GetCellsApart(sFrom, mpcPeople->GetAreaCell(ui)) : INT32_MAX;
			if ((iFar < STOP_NEAR) || (iFar > STOP_FAR) || !IsStopFor(psPost, ui))
			{
				continue;
			}
			iGood = (int32)(mpcPeople->GetMinuteOfAll() - *mauiBrought.Get(ui)) / STOP_AGE - iFar;
			iGood += IsShortOfThings(ui) ? STOP_WANTED : 0;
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
		*mauiBrought.Get(uiBest) = mpcPeople->GetMinuteOfAll();
		if (mpcPeople->GetDrives()->CanBeDrivenTo(GetVehicle(uiWho), mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetSpot(mpcPeople->GetArea(uiBest)->uiFirstSpot)->sPlace), STOP_WALK))
		{
			return uiBest;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The bins that they go to next: near ones that are fairly full, that their truck can stand by.  BIN_NONE if there are none.
//
//////////////////////////////////////////////////////////////////////////
size CCityRounds::FindBins(uint16 uiWho)
{
	SInt32Vec2	sBy;
	size		uiBin;
	int32		iTries;

	for (iTries = 0; iTries < STOP_TRIES; iTries++)
	{
		uiBin = mpcPeople->GetBins()->FindToEmpty(uiWho, STOP_FAR);
		if (uiBin == BIN_NONE)
		{
			return BIN_NONE;
		}
		sBy = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetSpot(mpcPeople->GetBins()->Get(uiBin)->uiSpot)->sPlace);
		if ((mpcPeople->GetDrives()->FindHalt(GetVehicle(uiWho), sBy) != BEHAVIOUR_NONE) || mpcPeople->GetDrives()->CanBeDrivenTo(GetVehicle(uiWho), sBy, STOP_WALK))
		{
			return uiBin;
		}
	}
	return BIN_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they go along with whoever drives a rubbish truck, and who that is.  BEHAVIOUR_NONE if nobody does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsMate(uint16 uiWho) { return (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (mpcPeople->GetWork()->GetOf(uiWho)->uiTask == PTA_CollectWith); }
uint16 CCityRounds::GetDriverFor(uint16 uiWho)
{
	uint16	uiVehicle;

	uiVehicle = IsMate(uiWho) ? mpcPeople->GetVehicles()->GetOfPost(mpcPeople->GetPerson(uiWho)->uiPost) : (uint16)BEHAVIOUR_NONE;
	return (uiVehicle != BEHAVIOUR_NONE) ? mpcPeople->GetCrewOf(uiVehicle, 0) : (uint16)BEHAVIOUR_NONE;
}
bool CCityRounds::IsWithMate(uint16 uiVehicle, uint16 uiWho, uint16 uiOther) { return (GetVehicle(uiWho) == uiVehicle) && (GetDriverFor(uiWho) == uiOther); }


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever drives it has taken it and hasn't gone yet, so that they're to come.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsLeaving(uint16 uiWho)
{
	uint16	uiDriver;
	uint16	uiVehicle;

	uiDriver = GetDriverFor(uiWho);
	if (uiDriver == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiVehicle = mpcPeople->GetVehicles()->GetOfPost(mpcPeople->GetPerson(uiWho)->uiPost);
	return (mpcPeople->GetDrives()->GetState(uiVehicle) == DR_Taken) && (mpcPeople->GetDrives()->GetDriver(uiVehicle) == uiDriver) && IsBy(uiWho, uiVehicle);
}
bool CCityRounds::IsBy(uint16 uiWho, uint16 uiVehicle)
{
	SParkingPlace*	psPlace;

	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	return GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiWho))) <= ((psPlace->uiKeptFor == VK_RubbishTruck) ? MATE_DEPOT : MATE_LOST);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've waited by it for long enough: it's about to go, they've been left behind or they're done for the day.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::HasWaitedWith(uint16 uiWho)
{
	uint16	uiVehicle;

	uiVehicle = mpcPeople->GetVehicles()->GetOfPost(mpcPeople->GetPerson(uiWho)->uiPost);
	return IsLeaving(uiWho) || !mpcPeople->GetWork()->IsDue(uiWho, 0) || (IsAway(uiWho) && (uiVehicle != BEHAVIOUR_NONE) && !mpcPeople->GetDrives()->IsRider(uiVehicle, uiWho) && !IsBy(uiWho, uiVehicle));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever goes along with it isn't in it yet, and its driver waits for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsMateComing(uint16 uiVehicle, uint16 uiDriver)
{
	uint16	uiWho;

	if ((mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind != VK_RubbishTruck) || (uiDriver == BEHAVIOUR_NONE) || (mpcPeople->GetTaskOf(uiDriver) != PTA_Collect))
	{
		return false;
	}
	uiWho = mpcPeople->GetCrewOf(uiVehicle, 1);
	return (uiWho != BEHAVIOUR_NONE) && (mpcPeople->GetTaskOf(uiWho) == PTA_CollectWith) && IsOn(uiWho) && !mpcPeople->GetDrives()->IsRider(uiVehicle, uiWho) && IsLeaving(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they go with whoever drives: to other bins near those that are to be emptied, or beside whoever does that, and back to their depot.
//
//////////////////////////////////////////////////////////////////////////
void CCityRounds::FindStopWith(uint16 uiWho, SStepAt* psAt)
{
	SPlace	sGoal;
	SPlace	sBeside;
	size	uiBin;

	psAt->sPlace = mpcPeople->GetWork()->GetOf(uiWho)->sPlace;
	if (!IsLeaving(uiWho))
	{
		return;
	}
	sGoal = mpcPeople->GetWalkers()->Get(GetDriverFor(uiWho))->sGoal;
	if (sGoal.Is(mpcPeople->GetWork()->GetOf(GetDriverFor(uiWho))->sPlace))
	{
		return;
	}
	uiBin = mpcPeople->GetBins()->FindToEmptyBy(GetPlaceCell(sGoal), MATE_NEAR);
	if (uiBin != BIN_NONE)
	{
		psAt->sPlace = mpcPeople->GetSpot(mpcPeople->GetBins()->Get(uiBin)->uiSpot)->sPlace;
		return;
	}
	psAt->sPlace = (mpcPeople->GetStanding()->FindFree(uiWho, sGoal, &sBeside, COURIER_BESIDE) && mpcPeople->GetStanding()->Take(uiWho, sBeside)) ? sBeside : sGoal;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the other of two couriers who share a scooter has taken it already, or is out with it, even if they're seeing to something of their own
// there.  Whoever's on it is still where they got on, so where it stands or is going counts too.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsOutWithOther(uint16 uiWho, uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;
	SParkingPlace*	psPlace;
	uint16			uiPost;
	uint16			uiOther;
	bool			bAway;

	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if ((psVehicle->uiKind != VK_Scooter) || (psVehicle->uiOwnerKind != VO_Work))
	{
		return false;
	}
	if (mpcPeople->GetDrives()->GetState(uiVehicle) != DR_None)
	{
		return !mpcPeople->GetDrives()->IsRider(uiVehicle, uiWho);
	}
	uiPost = (psVehicle->auiPosts[0] == mpcPeople->GetPerson(uiWho)->uiPost) ? psVehicle->auiPosts[1] : psVehicle->auiPosts[0];
	uiOther = (uiPost != BEHAVIOUR_NONE) ? mpcPeople->GetWork()->Get(uiPost)->uiWho : (uint16)BEHAVIOUR_NONE;
	if (uiOther == BEHAVIOUR_NONE)
	{
		return false;
	}
	psPlace = mpcPeople->GetVehicles()->GetPlace(psVehicle->uiPlace);
	bAway = IsAway(uiOther) || (GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(mpcPeople->GetWork()->Get(uiPost)->sPlace)) > TAKEN_BACK_FAR);
	return bAway && (IsOn(uiOther) || mpcPeople->GetWork()->IsDue(uiOther, 0)) && !(IsOn(uiWho) && IsAway(uiWho));
}
bool CCityRounds::HasLost(uint16 uiWho) { return IsDriverTask(mpcPeople->GetTaskOf(uiWho)) && (mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE); }		//A gang took them on, or their work's place shut, while they were out.
bool CCityRounds::IsAway(uint16 uiWho) { return GetCellsApart(GetPlaceCell(mpcPeople->GetPlace(uiWho)), GetPlaceCell(mpcPeople->GetWork()->GetOf(uiWho)->sPlace)) > STOP_NEAR / 2; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they take what a stall or a shop sells to whoever wants it, by scooter.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsCourier(uint16 uiWho)
{
	uint16	uiPost;
	uint16	uiVehicle;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	uiVehicle = ((uiPost != BEHAVIOUR_NONE) && (mpcPeople->GetWork()->Get(uiPost)->uiTask == PTA_Deliver)) ? mpcPeople->GetVehicles()->GetOfPost(uiPost) : (uint16)BEHAVIOUR_NONE;
	return (uiVehicle != BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind == VK_Scooter);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'll most likely still be where they are in so many minutes: at home, not due anywhere nor ready for bed, or at work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::WillStay(uint16 uiWho, bool bHome, uint16 uiMinutes)
{
	if (!bHome)
	{
		return mpcPeople->GetWork()->IsDue(uiWho, uiMinutes);
	}
	return !mpcPeople->GetWork()->IsDue(uiWho, uiMinutes) && !mpcPeople->GetWork()->IsDue(uiWho, uiMinutes / 2) && !mpcPeople->GetWork()->IsDue(uiWho, uiMinutes + COURIER_LEAVE) && !IsCreaturesNight(mpcPeople->GetCreature(uiWho)->uiAge, mpcPeople->GetCreature(uiWho)->iHours, (uint16)((mpcPeople->GetMinuteOfDay() + uiMinutes + COURIER_LATE) % MINUTES_IN_DAY));
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's awake in their own dwelling, or at work in a firm, for a courier to give something to, and who'll be there for so many minutes
// if it's any: whoever's walking about in there is there now, but isn't picked.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRounds::FindInArea(uint16 uiWho, uint16 uiArea, uint16 uiMinutes)
{
	uint16	uiShop;
	uint16	uiThem;
	uint16	ui;

	uiShop = mpcPeople->GetWork()->GetOf(uiWho)->uiWorkplace;
	if (uiArea < mpcPeople->GetParts()->pcHomes->NumDwellings())
	{
		ui = mpcPeople->GetHouseholds()->GetDwelling(uiArea)->uiHousehold;
		for (uiThem = (ui != BEHAVIOUR_NONE) ? mpcPeople->GetHouseholds()->Get(ui)->uiFirst : (uint16)BEHAVIOUR_NONE; uiThem != BEHAVIOUR_NONE; uiThem = mpcPeople->GetHouseholds()->GetNext(uiThem))
		{
			if ((mpcPeople->GetCreature(uiThem)->uiAge >= CAG_Teen) && !mpcPeople->IsAsleep(uiThem) && (mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiThem)) == uiArea) && ((uiMinutes == 0) || (!mpcPeople->IsGoing(uiThem) && WillStay(uiThem, true, uiMinutes) && mpcPeople->GetFoodOrders()->MayOrder(uiThem, uiShop))))
			{
				return uiThem;
			}
		}
		return BEHAVIOUR_NONE;
	}
	for (ui = 0; ui < mpcPeople->GetWork()->Num(); ui++)
	{
		uiThem = mpcPeople->GetWork()->Get(ui)->uiWho;
		if ((mpcPeople->GetWork()->Get(ui)->uiWorkplace == uiArea) && (uiThem != BEHAVIOUR_NONE) && (uiThem != uiWho) && mpcPeople->GetWork()->IsWorking(uiThem) && (mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiThem)) == uiArea) && ((uiMinutes == 0) || (!mpcPeople->IsGoing(uiThem) && WillStay(uiThem, false, uiMinutes) && mpcPeople->GetFoodOrders()->MayOrder(uiThem, uiShop))))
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
uint16 CCityRounds::FindCourierStop(uint16 uiWho)
{
	SHomeArea*	psArea;
	SInt32Vec2	sFrom;
	uint32		uiChance;
	uint16		uiThem;
	uint16		uiArea;
	int32		iTries;
	int32		iFar;

	uiThem = mpcPeople->GetFoodOrders()->TakeOrder(uiWho);
	if (uiThem != BEHAVIOUR_NONE)
	{
		return uiThem;
	}
	sFrom = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	uiChance = HashMix32(mpcPeople->GetMinuteOfAll() * 0x10000 + uiWho);
	for (iTries = 0; iTries < COURIER_TRIES; iTries++)
	{
		uiChance = HashMix32(uiChance);
		uiArea = (uint16)(uiChance % mpcPeople->GetParts()->pcHomes->NumAreas());
		psArea = mpcPeople->GetArea(uiArea);
		if ((psArea->uiSpots == 0) || ((uiArea >= mpcPeople->GetParts()->pcHomes->NumDwellings()) && ((psArea->uiArea != HA_Firm) || (psArea->uiKind == HK_Prison))))
		{
			continue;
		}
		iFar = GetCellsApart(sFrom, mpcPeople->GetAreaCell(uiArea));
		uiThem = ((iFar >= COURIER_NEAR) && (iFar <= COURIER_FAR)) ? FindInArea(uiWho, uiArea, COURIER_COMES) : (uint16)BEHAVIOUR_NONE;
		if ((uiThem != BEHAVIOUR_NONE) && (mpcPeople->GetDrives()->GetMinutesTo(GetVehicle(uiWho), mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiThem)), COURIER_WALK) <= COURIER_RIDE))
		{
			mpcPeople->GetFoodOrders()->AddOrder(uiThem, mpcPeople->GetWork()->GetOf(uiWho)->uiWorkplace, uiWho, uiArea < mpcPeople->GetParts()->pcHomes->NumDwellings());
			return uiThem;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they drive to next for their work.  They don't set out if they wouldn't be back in time, and go back from the first stop if it's got
// too late for another.  What somebody bought that's too big to carry is brought to them first.  What a shop has sent for is taken to it, and a courier goes back for more once everything they had has been brought.  Bins are emptied from one
// building to the next, and a vending machine that's nearly sold out is filled before a shop is brought more.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::FindStop(uint16 uiWho, SStepAt* psAt)
{
	SPost*	psPost;
	uint32	uiSpot;
	uint16	uiStop;
	uint8	uiHome;
	SPlace	sBeside;
	uint16	uiThem;
	size	uiBin;
	bool	bOut;

	psPost = mpcPeople->GetWork()->GetOf(uiWho);
	if ((mpcPeople->GetDrives()->GetWays() == NULL) || (GetVehicle(uiWho) == BEHAVIOUR_NONE))
	{
		return false;
	}
	if (IsMate(uiWho))
	{
		FindStopWith(uiWho, psAt);
		return true;
	}
	if (mpcPeople->GetSent()->FindInVan(uiWho) != ITEM_NONE)
	{
		psAt->sPlace = mpcPeople->GetCreature(mpcPeople->GetItems()->GetOwner(mpcPeople->GetSent()->FindInVan(uiWho)))->sHome;
		return true;
	}
	uiHome = mpcPeople->GetArea(psPost->uiWorkplace)->uiKind;
	bOut = IsAway(uiWho);
	if (IsCourier(uiWho) && (!bOut || (mpcPeople->GetFoodOrders()->FindFoodWith(uiWho) != NULL)))
	{
		uiThem = (bOut || mpcPeople->GetWork()->IsDue(uiWho, COURIER_MINUTES)) ? FindCourierStop(uiWho) : (uint16)BEHAVIOUR_NONE;
		if (uiThem == BEHAVIOUR_NONE)
		{
			return false;
		}
		psAt->sPlace = (mpcPeople->GetStanding()->FindFree(uiWho, mpcPeople->GetFoodOrders()->GetFoodPlace(uiThem), &sBeside, COURIER_BESIDE) && mpcPeople->GetStanding()->Take(uiWho, sBeside)) ? sBeside : mpcPeople->GetFoodOrders()->GetFoodPlace(uiThem);
		return true;
	}
	if (psPost->uiTask == PTA_Collect)
	{
		uiBin = mpcPeople->GetWork()->IsDue(uiWho, BINS_MINUTES) ? FindBins(uiWho) : BIN_NONE;
		psAt->sPlace = (uiBin != BIN_NONE) ? mpcPeople->GetSpot(mpcPeople->GetBins()->Get(uiBin)->uiSpot)->sPlace : psPost->sPlace;
		return bOut || (uiBin != BIN_NONE);
	}
	if (bOut && ((uiHome == HK_Shop) || IsCourier(uiWho) || !mpcPeople->GetWork()->IsDue(uiWho, STOP_MINUTES * 2)))
	{
		psAt->sPlace = psPost->sPlace;
		return true;
	}
	uiSpot = (IsForShops(uiWho) && mpcPeople->GetWork()->IsDue(uiWho, STOP_MINUTES * 2)) ? mpcPeople->GetMachines()->FindToFill(uiWho, GetVehicle(uiWho), STOP_NEAR, STOP_FAR, STOP_WALK) : HOME_SPOTS_NONE;
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psAt->sPlace = (mpcPeople->GetStanding()->FindFree(uiWho, mpcPeople->GetSpot(uiSpot)->sPlace, &sBeside, COURIER_BESIDE) && mpcPeople->GetStanding()->Take(uiWho, sBeside)) ? sBeside : mpcPeople->GetSpot(uiSpot)->sPlace;
		return true;
	}
	uiStop = mpcPeople->GetWork()->IsDue(uiWho, STOP_MINUTES * 2) ? FindStopFor(uiWho, psPost) : (uint16)BEHAVIOUR_NONE;
	if (uiStop == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(uiStop, PAT_Goods);
	uiSpot = (uiSpot != HOME_SPOTS_NONE) ? uiSpot : mpcPeople->GetParts()->pcHomes->FindSpot(uiStop, PAT_Round);
	uiSpot = (uiSpot != HOME_SPOTS_NONE) ? uiSpot : mpcPeople->GetArea(uiStop)->uiFirstSpot;
	psAt->sPlace = mpcPeople->GetSpot(mpcPeople->GetSpots()->FindFree(uiWho, uiStop, mpcPeople->GetSpot(uiSpot)->uiAt, uiSpot))->sPlace;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The pavement by it, or for whoever drives none or has nothing to put in it, where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCityRounds::FindByVehicle(uint16 uiWho, SStepAt* psAt)
{
	uint16	uiVehicle;

	uiVehicle = GetVehicle(uiWho);
	psAt->sPlace = mpcPeople->GetPlace(uiWho);
	if ((uiVehicle != BEHAVIOUR_NONE) && (mpcPeople->GetDrives()->GetWays() != NULL) && (mpcPeople->GetItems()->FindCarried(uiWho, PIT_Sack) != ITEM_NONE))
	{
		psAt->sPlace = GetStreetPlace(mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace)->sCell);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Game cells to the nearest officer who's at work, but for one.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRounds::GetFarFromPolice(uint16 uiWho, SInt32Vec2 sCell)
{
	uint16	uiOther;
	uint16	ui;
	int32	iNearest;

	iNearest = INT32_MAX;
	for (ui = 0; ui < mpcPeople->GetWork()->Num(); ui++)
	{
		uiOther = mpcPeople->GetWork()->GetAtWork(ui);
		if ((mpcPeople->GetWork()->Get(ui)->uiDress == PDR_Police) && (uiOther != BEHAVIOUR_NONE) && (uiOther != uiWho))
		{
			iNearest = Lesser(iNearest, GetCellsApart(sCell, GetPlaceCell(mpcPeople->GetPlace(uiOther))));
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
uint16 CCityRounds::FindLeftVehicle(uint16 uiPost)
{
	SParkingPlace*	psPlace;
	uint16			uiVehicle;

	uiVehicle = mpcPeople->GetVehicles()->GetOfPost(uiPost);
	if ((uiVehicle == BEHAVIOUR_NONE) || (mpcPeople->GetDrives()->HasRiders(uiVehicle)) || (mpcPeople->GetStolenCars()->FindCar(uiVehicle) != NULL))
	{
		return BEHAVIOUR_NONE;
	}
	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	return (GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(mpcPeople->GetWork()->Get(uiPost)->sPlace)) > TAKEN_BACK_FAR) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives a van or a truck takes it back though their hours are over, if it's far from where it belongs and they're still near it, unless
// somebody else drives it by now.
//
//////////////////////////////////////////////////////////////////////////
void CCityRounds::FindWant(uint16 uiWho, SWant* psWant)
{
	SParkingPlace*	psPlace;
	SWant			sWant;
	uint16			uiPost;
	uint16			uiVehicle;
	uint16			uiOther;
	int32			i;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	if ((uiPost == BEHAVIOUR_NONE) || ((mpcPeople->GetWork()->Get(uiPost)->uiTask != PTA_Collect) && (mpcPeople->GetWork()->Get(uiPost)->uiTask != PTA_Deliver)) || (mpcPeople->GetCreature(uiWho)->uiUnwell != 0) || mpcPeople->GetWork()->IsDue(uiWho, 0) || IsCourier(uiWho))
	{
		return;
	}
	uiVehicle = FindLeftVehicle(uiPost);
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		return;
	}
	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	if (GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(mpcPeople->GetPlace(uiWho))) > TAKEN_BACK_NEAR)
	{
		return;
	}
	for (i = 0; i < VEHICLE_SHIFTS; i++)
	{
		uiOther = mpcPeople->GetCrewOf(uiVehicle, i);
		if ((uiOther != uiWho) && (uiOther != BEHAVIOUR_NONE) && mpcPeople->GetWork()->IsDue(uiOther, 0))
		{
			return;
		}
	}
	sWant.Init(mpcPeople->GetWork()->Get(uiPost)->uiTask, TAKE_BACK_STRENGTH, ITEM_NONE, BL_Duty, PDU_Work, BEHAVIOUR_NONE);
	KeepStronger(psWant, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere in the streets that they can park near, not too far, that's far from any other officer.  It's near their station as for anyone on foot, if
// somebody else has the car, it's too late to go far or there's nowhere to go with it.  A car that was left somewhere is fetched first.
//
//////////////////////////////////////////////////////////////////////////
void CCityRounds::FindFarBeat(uint16 uiWho, SStepAt* psAt)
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

	mpcPeople->GetSpots()->FindBeat(uiWho, psAt);
	if ((mpcPeople->GetDrives()->GetWays() == NULL) || !mpcPeople->GetWork()->IsDue(uiWho, FAR_BEAT_MINUTES))
	{
		return;
	}
	uiVehicle = GetVehicle(uiWho);
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		uiVehicle = FindLeftVehicle(mpcPeople->GetPerson(uiWho)->uiPost);
		if (uiVehicle != BEHAVIOUR_NONE)
		{
			psAt->sPlace = GetStreetPlace(mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace)->sCell);
		}
		return;
	}
	if (mpcPeople->GetDrives()->HasRiders(uiVehicle))
	{
		return;
	}
	sStation = GetPlaceCell(mpcPeople->GetWork()->GetOf(uiWho)->sPlace);
	sHere = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	iFound = 0;
	iBest = INT32_MIN;
	for (i = 0; (i < FAR_BEAT_TRIES) && (iFound < FAR_BEAT_FOUND); i++)
	{
		//A little way from where they'd park if they can walk there, or right beside it.
		psFoot = mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(mpcPeople->Random(0, (int32)mpcPeople->GetVehicles()->NumOffRoads() - 1));
		sCell.x = psFoot->sCell.x + mpcPeople->Random(-FAR_BEAT_WALK, FAR_BEAT_WALK);
		sCell.y = psFoot->sCell.y + mpcPeople->Random(-FAR_BEAT_WALK, FAR_BEAT_WALK);
		sCell = mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(psFoot->sCell, sCell, FAR_BEAT_WALK * 2) ? sCell : psFoot->sCell;
		iFar = GetCellsApart(sStation, sCell);
		if ((iFar < FAR_BEAT_NEAR) || (iFar > FAR_BEAT_FAR) || (GetCellsApart(sHere, sCell) < FAR_BEAT_NEAR) || !mpcPeople->GetParts()->pcPaths->IsWalkable(sCell.x, sCell.y) ||
			!mpcPeople->GetDrives()->CanBeDrivenTo(uiVehicle, sCell, FAR_BEAT_WALK * 3))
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


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a shop's van that goes to a warehouse with empty crates and comes back with full ones.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsForShops(uint16 uiWho) { return mpcPeople->GetArea(mpcPeople->GetWork()->GetOf(uiWho)->uiWorkplace)->uiKind == HK_Warehouse; }
bool CCityRounds::IsFetching(uint16 uiWho) { return mpcPeople->GetArea(mpcPeople->GetWork()->GetOf(uiWho)->uiWorkplace)->uiKind == HK_Shop; }


//////////////////////////////////////////////////////////////////////////
//
// What they drive is filled with crates, and with what somebody has bought if there's any at their warehouse: that's what they've with them then,
// and otherwise one of the crates.  False if there's nothing to fill.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::Load(uint16 uiWho)
{
	SOwnedVehicle*	psVehicle;
	uint32			uiBought;
	uint16			uiVehicle;
	int32			iRoom;

	uiVehicle = GetVehicle(uiWho);
	if ((uiVehicle == BEHAVIOUR_NONE) || IsCourier(uiWho) || (mpcPeople->GetTaskOf(uiWho) != PTA_Deliver))
	{
		return false;
	}
	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if (IsFetching(uiWho))
	{
		psVehicle->uiCargo = 0;
		return false;
	}
	iRoom = GetRoomIn(psVehicle->uiKind);
	uiBought = mpcPeople->GetSent()->PutInVan(uiWho, uiVehicle);
	iRoom -= (uiBought != ITEM_NONE) ? GetBulk(PIT_Valuable, mpcPeople->GetItems()->GetState(uiBought)) : GetBulk(PIT_Crate, 0);
	psVehicle->uiCargo = (uint8)CountFitting(GetBulk(PIT_Crate, 0), iRoom);
	return uiBought != ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// At a stop: what they've brought is there, with some more of what's in the back.  A shop's van is filled at the warehouse, and a crate fills a
// vending machine.
//
//////////////////////////////////////////////////////////////////////////
void CCityRounds::Deliver(uint16 uiWho)
{
	SOwnedVehicle*		psVehicle;
	SVendingMachine*	psMachine;
	uint32				uiCrate;
	uint16				uiVehicle;
	uint16				uiArea;

	uiVehicle = GetVehicle(uiWho);
	if ((uiVehicle == BEHAVIOUR_NONE) || IsCourier(uiWho) || !IsAway(uiWho) || mpcPeople->GetSent()->Bring(uiWho))
	{
		return;
	}
	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if (IsFetching(uiWho))
	{
		psVehicle->uiCargo = (uint8)(CountFitting(GetBulk(PIT_Crate, 0), GetRoomIn(psVehicle->uiKind)) - 1);
		return;
	}
	uiCrate = mpcPeople->GetItems()->FindCarried(uiWho, PIT_Crate);
	if (uiCrate != ITEM_NONE)
	{
		mpcPeople->GetItems()->Remove(uiCrate);
	}
	psMachine = IsForShops(uiWho) ? mpcPeople->GetMachines()->FindBy(mpcPeople->GetPlace(uiWho)) : NULL;
	if ((psMachine != NULL) && mpcPeople->GetMachines()->IsShort(psMachine))
	{
		mpcPeople->GetMachines()->Fill(psMachine);
		psVehicle->uiCargo = (uint8)(psVehicle->uiCargo - Lesser((int32)psVehicle->uiCargo, 1));
		return;
	}
	uiArea = mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiWho));
	if ((uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetArea(uiArea)->uiArea == HA_Shop))
	{
		psVehicle->uiCargo = (uint8)(psVehicle->uiCargo - Lesser((int32)psVehicle->uiCargo, STOP_CRATES - 1));
		return;
	}
	psVehicle->uiCargo = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A sack goes in the back of the truck if that's where they are.  At their work nothing's left in it, and what a shop sent for is on its shelves.
//
//////////////////////////////////////////////////////////////////////////
void CCityRounds::Unload(uint16 uiWho)
{
	SOwnedVehicle*	psVehicle;
	SParkingPlace*	psPlace;
	uint32			uiShelf;
	uint32			uiSacks;
	uint16			uiVehicle;
	uint16			uiShop;

	mpcPeople->GetSent()->Bring(uiWho);
	uiVehicle = (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? GetVehicle(uiWho) : (uint16)BEHAVIOUR_NONE;
	if ((uiVehicle == BEHAVIOUR_NONE) || IsCourier(uiWho))
	{
		return;
	}
	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if (IsAway(uiWho))
	{
		psPlace = mpcPeople->GetVehicles()->GetPlace(psVehicle->uiPlace);
		uiSacks = mpcPeople->GetItems()->FindCarried(uiWho, PIT_Sack);
		if ((uiSacks != ITEM_NONE) && (GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(mpcPeople->GetPlace(uiWho))) <= BACK_NEAR))
		{
			psVehicle->uiCargo = (uint8)Lesser(psVehicle->uiCargo + mpcPeople->GetItems()->GetState(uiSacks), CountFitting(GetBulk(PIT_Sack, 0), GetRoomIn(psVehicle->uiKind)));
		}
		return;
	}
	uiShop = mpcPeople->GetWork()->GetOf(uiWho)->uiWorkplace;
	uiShelf = (IsFetching(uiWho) && (psVehicle->uiCargo > 0)) ? mpcPeople->GetBelongings()->FindShelfOf(uiShop) : ITEM_NONE;
	if (uiShelf != ITEM_NONE)
	{
		mpcPeople->GetBelongings()->FillShelf(uiShelf, mpcPeople->GetBelongings()->GetSoldAt(uiShop));
	}
	psVehicle->uiCargo = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they go on to another place: a courier for as long as they've something for somebody, and others while there's something in the back, or
// room in it for rubbish, and time for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::IsMore(uint16 uiWho)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiVehicle;

	if (IsCourier(uiWho))
	{
		return mpcPeople->GetFoodOrders()->FindFoodWith(uiWho) != NULL;
	}
	if (IsMate(uiWho))
	{
		return IsAway(uiWho) || mpcPeople->GetWork()->IsDue(uiWho, BINS_MINUTES);
	}
	uiVehicle = GetVehicle(uiWho);
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		return false;
	}
	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if (mpcPeople->GetTaskOf(uiWho) == PTA_Collect)
	{
		return (psVehicle->uiCargo < CountFitting(GetBulk(PIT_Sack, 0), GetRoomIn(psVehicle->uiKind))) && mpcPeople->GetWork()->IsDue(uiWho, BINS_MINUTES);
	}
	return !IsFetching(uiWho) && (psVehicle->uiCargo > 0) && mpcPeople->GetWork()->IsDue(uiWho, STOP_MINUTES * 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've something to take out of the back where they've just come to, and that's in their arms once they have.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRounds::HasMoreFor(uint16 uiWho, uint16 uiVehicle)
{
	return (mpcPeople->GetTaskOf(uiWho) == PTA_Deliver) && (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->Get(uiVehicle)->uiCargo > 0) && !IsFetching(uiWho) &&
		(mpcPeople->GetItems()->GetFirstCarried(uiWho) == ITEM_NONE) && !mpcPeople->GetSteps()->Get(uiWho)->sPlace.Is(mpcPeople->GetWork()->GetOf(uiWho)->sPlace);
}
void CCityRounds::TakeFromBack(uint16 uiWho, uint16 uiVehicle)
{
	if (HasMoreFor(uiWho, uiVehicle) && (mpcPeople->GetItems()->AddCarried(PIT_Crate, 0, uiWho) != ITEM_NONE))
	{
		mpcPeople->GetVehicles()->Get(uiVehicle)->uiCargo--;
	}
}

