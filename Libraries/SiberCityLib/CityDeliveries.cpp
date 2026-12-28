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
#define BROUGHT_ONCE_IN		(DAYS_IN_WEEK * MINUTES_IN_DAY)
#define TAKEN_BACK_FAR		60		//Game cells from where it belongs that a vehicle of their work's is taken back from,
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

	psDoing = mpSteps->Get(uiWho);
	return IsDriverTask(psDoing->sWant.uiTask) && (psDoing->uiStep > 1);
}


//////////////////////////////////////////////////////////////////////////
//
// What they drive for their work, while they're on a round with it or if it's been left far from where it belongs and they're near it: they
// take it home, or back again.  BEHAVIOUR_NONE otherwise.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetWorkVehicle(uint16 uiWho)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		sStands;
	uint16			uiPost;
	uint16			uiVehicle;

	uiPost = GetPerson(uiWho)->uiPost;
	uiVehicle = (uiPost != BEHAVIOUR_NONE) ? mcVehicles.GetOfPost(uiPost) : (uint16)BEHAVIOUR_NONE;
	if ((uiVehicle == BEHAVIOUR_NONE) || IsOnRound(uiWho))
	{
		return uiVehicle;
	}
	psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace);
	sStands.Init(psPlace->uiX, psPlace->uiY);
	if ((GetCellsApart(sStands, GetPlaceCell(GetPost(uiPost)->sPlace)) <= TAKEN_BACK_FAR) || (GetCellsApart(sStands, GetPlaceCell(GetPlace(uiWho))) > TAKEN_BACK_NEAR))
	{
		return BEHAVIOUR_NONE;
	}
	return uiVehicle;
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
		return (psArea->uiArea == HA_Shop) && !msParts.pcHomes->IsStall(uiArea) && (*mauiOpen.Get(uiArea) != 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a shop that sells what people own has little left.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsShortOfThings(uint16 uiArea)
{
	return (GetShelf(uiArea) != ITEM_NONE) && (CountHeld(GetShelf(uiArea), PIT_Valuable) <= STOP_FEW);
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
// Where they drive to next for their work.  They don't set out if they wouldn't be back in time, and go back from the first stop if it's got
// too late for another.  What a shop has sent for is taken to it.  Bins are emptied from one building to the next.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindStop(uint16 uiWho, SStepAt* psAt)
{
	SPost*	psPost;
	uint32	uiSpot;
	uint16	uiStop;
	uint8	uiHome;
	bool	bOut;

	psPost = GetPost(GetPerson(uiWho)->uiPost);
	if ((mcDrives.GetWays() == NULL) || (GetWorkVehicle(uiWho) == BEHAVIOUR_NONE))
	{
		return false;
	}
	uiHome = GetArea(psPost->uiWorkplace)->uiKind;
	bOut = GetCellsApart(GetPlaceCell(GetPlace(uiWho)), GetPlaceCell(psPost->sPlace)) > STOP_NEAR / 2;
	uiStop = (bOut && (psPost->uiTask == PTA_Collect) && IsDue(uiWho, BINS_MINUTES)) ? FindBinsNear(uiWho, psPost) : (uint16)BEHAVIOUR_NONE;
	if (bOut && (uiStop == BEHAVIOUR_NONE) && ((uiHome == HK_Shop) || !IsDue(uiWho, STOP_MINUTES * 2)))
	{
		psAt->sPlace = psPost->sPlace;
		return true;
	}
	uiStop = ((uiStop == BEHAVIOUR_NONE) && IsDue(uiWho, STOP_MINUTES * 2)) ? FindStopFor(uiWho, psPost) : uiStop;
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
// A shop's shelves are full again.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Deliver(uint16 uiWho)
{
	uint32	uiShelf;
	uint16	uiShop;

	CPersonWorld::Deliver(uiWho);
	uiShop = GetShopAt(GetPlace(uiWho));
	uiShelf = (uiShop != BEHAVIOUR_NONE) ? GetShelf(uiShop) : ITEM_NONE;
	if (uiShelf != ITEM_NONE)
	{
		FillShelf(uiShelf, GetSoldAt(uiShop));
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
	if (msParts.pcHomes->GetAreaAt(GetPlace(uiWho)) == GetPost(GetPerson(uiWho)->uiPost)->uiWorkplace)
	{
		GetPerson(uiWho)->uiAtPost = muiNow;
		return true;
	}
	return CPersonWorld::Collect(uiWho);
}
