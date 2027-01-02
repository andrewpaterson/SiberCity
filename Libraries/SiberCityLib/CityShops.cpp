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
// What people do in the shops of a city: which are open, which of them they'd go to, and where in them each thing's done.
//
//////////////////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityShops.h"
#include "ShopTables.h"
#include "SavedItems.h"


#define LOCKERS_BY		61		//So that nobody has the same locker each time,
#define GOODS_BY		37u		//nor goes back to one shelf.
#define TROLLEY_TAKEN	2		//The steps of shopping for food (gasPersonShop) from which they have a trolley,
#define TROLLEY_PART_FULL	4	//it's part full,
#define TROLLEY_FULL	8		//it's full, and
#define TROLLEY_BACK	12		//they haven't it any more.
#define OPEN_STILL		150		//Minutes, that a bank has to be open for if anybody's to set out for it,
#define OPEN_STILL_CARS	330		//and a car dealer.
#define SHARED_FAR		30		//Game cells that anybody goes to a toilet or a tap in the street.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityShops::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	mauiOpen.Init();
	mauiOpenStill.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityShops::Kill(void)
{
	mauiOpenStill.Kill();
	mauiOpen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityShops::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItems(pcFile, &mauiOpen));
	return WriteItems(pcFile, &mauiOpenStill);
}
bool CCityShops::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadAllItems(pcFile, &mauiOpen));
	return ReadAllItems(pcFile, &mauiOpenStill);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's open until FindOpen has looked.
//
//////////////////////////////////////////////////////////////////////////
void CCityShops::Make(void)
{
	mauiOpen.ReInit();
	mauiOpen.AddNum(mpcPeople->GetParts()->pcHomes->NumAreas());
	mauiOpen.Zero();
	mauiOpenStill.ReInit();
	mauiOpenStill.AddNum(mpcPeople->GetParts()->pcHomes->NumAreas());
	mauiOpenStill.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
// What each shop has somebody there for at this minute.
//
//////////////////////////////////////////////////////////////////////////
void CCityShops::FindOpen(void)
{
	const SWorkKind*	psKind;
	SPost*				psPost;
	uint16				uiPost;

	mauiOpen.Zero();
	mauiOpenStill.Zero();
	for (uiPost = 0; uiPost < mpcPeople->GetWork()->Num(); uiPost++)
	{
		psPost = mpcPeople->GetWork()->Get(uiPost);
		if ((psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWorkplace == POST_NO_WORKPLACE) || (mpcPeople->GetArea(psPost->uiWorkplace)->uiArea != HA_Shop))
		{
			continue;
		}
		psKind = mpcPeople->GetWorkOf(uiPost);
		if ((psKind == NULL) || (psKind->uiOpens == SV_None))
		{
			continue;
		}
		if (mpcPeople->GetWork()->IsDue(psPost->uiWho, (uint16)((psKind->uiOpens == SV_Cars) ? OPEN_STILL_CARS : OPEN_STILL)))
		{
			*mauiOpenStill.Get(psPost->uiWorkplace) |= (uint32)1 << psKind->uiOpens;		//By whoever's there then.
		}
		if (mpcPeople->GetWork()->IsDue(psPost->uiWho, 0) && IsAt(psPost->uiWho, psPost->uiWorkplace))
		{
			*mauiOpen.Get(psPost->uiWorkplace) |= ((uint32)1 << psKind->uiOpens) | ((psKind->uiOpens == SV_Pawn) ? (uint32)1 << SV_Goods : 0);	//What's pawned there is sold there.
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's in a shop, or behind a stall or at its counter.
//
//////////////////////////////////////////////////////////////////////////
bool CCityShops::IsAt(uint16 uiWho, uint16 uiShop)
{
	if (mpcPeople->GetParts()->pcHomes->IsStall(uiShop))
	{
		return mpcPeople->GetParts()->pcHomes->FindSpotAt(uiShop, mpcPeople->GetPlace(uiWho)) != HOME_SPOTS_NONE;
	}
	return mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiWho)) == uiShop;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what a shop's for is to be had there now.
//
//////////////////////////////////////////////////////////////////////////
bool CCityShops::IsOpen(uint16 uiShop, uint8 uiService)
{
	return (IsUnattended(uiService) && !mpcPeople->GetBusinesses()->IsShut(uiShop)) || (((size)uiShop < mauiOpen.NumElements()) && ((*mauiOpen.Get(uiShop) & ((uint32)1 << uiService)) != 0));
}
bool CCityShops::IsAnythingOpen(uint16 uiShop) { return *mauiOpen.Get(uiShop) != 0; }


//////////////////////////////////////////////////////////////////////////
//
// The first that's come to on squares around a game cell, each a cell further out.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityShops::FindLotNear(SInt32Vec2 sCell)
{
	uint16	uiLot;
	int32	iFar;
	int32	x;
	int32	y;

	for (iFar = 0; iFar < mpcPeople->GetParts()->pcCity->GetLayout()->GetWidth() + mpcPeople->GetParts()->pcCity->GetLayout()->GetDepth(); iFar++)
	{
		for (y = -iFar; y <= iFar; y++)
		{
			for (x = -iFar; x <= iFar; x += (abs(y) == iFar) ? 1 : 2 * iFar)
			{
				uiLot = mpcPeople->GetParts()->pcCity->GetLayout()->IsInside(sCell.x + x, sCell.y + y) ? mpcPeople->GetParts()->pcCity->GetRooms()->GetLotAt(sCell.x + x, sCell.y + y) : (uint16)CITY_NONE;
				if (uiLot != CITY_NONE)
				{
					return uiLot;
				}
			}
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The lot whose shops someone knows: that of where they work while they're there, and otherwise that of their home.  Whoever has none
// here sees those that are near where they are.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityShops::GetKnownLot(uint16 uiWho)
{
	uint16	uiWork;

	uiWork = mpcPeople->GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		return mpcPeople->GetArea(uiWork)->uiLot;
	}
	return (mpcPeople->GetCreature(uiWho)->uiHome != BEHAVIOUR_NONE) ? mpcPeople->GetHomeArea(uiWho)->uiLot : FindLotNear(GetPlaceCell(mpcPeople->GetPlace(uiWho)));
}


//////////////////////////////////////////////////////////////////////////
//
// One of a shop's offers of a service, of uiTask unless that's BEHAVIOUR_NONE: what they've taken there already, or one
// that nobody has, or one with a queue that they can join.  ITEM_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityShops::FindOfferIn(uint16 uiWho, uint16 uiShop, uint8 uiService, uint16 uiTask)
{
	COfferTable*	pcOffers;
	CCityHomes*		pcHomes;
	SHomeArea*		psArea;
	SRoomSpot*		psSpot;
	SOffer*			psOffer;
	uint32			uiUnderWay;
	uint32			uiFound;
	uint32			uiSpot;
	uint32			ui;
	uint16			uiQueued;

	pcOffers = mpcPeople->GetOffers();
	pcHomes = mpcPeople->GetParts()->pcHomes;
	psArea = pcHomes->GetArea(uiShop);
	if (psArea->uiSpots == 0)
	{
		return ITEM_NONE;
	}
	uiUnderWay = mpcPeople->GetSteps()->Get(uiWho)->sWant.uiOffer;
	uiFound = ITEM_NONE;
	uiQueued = BEHAVIOUR_NONE;
	uiSpot = psArea->uiFirstSpot + HashMix32(uiWho + (uint32)mpcPeople->GetDay() * 7919) % psArea->uiSpots;
	for (ui = 0; ui < psArea->uiSpots; ui++, uiSpot++)
	{
		if (uiSpot == psArea->uiFirstSpot + psArea->uiSpots)
		{
			uiSpot = psArea->uiFirstSpot;
		}
		if (pcHomes->GetService(uiSpot) != uiService)
		{
			continue;
		}
		psSpot = pcHomes->GetSpot(uiSpot);
		if ((psSpot->uiOffer == ITEM_NONE) || ((uiTask != BEHAVIOUR_NONE) && (psSpot->uiTask != uiTask)))
		{
			continue;
		}
		if (psSpot->uiOffer == uiUnderWay)
		{
			return uiUnderWay;
		}
		if (!pcOffers->CanTake(psSpot->uiOffer, uiWho, mpcPeople->GetNow()))
		{
			continue;
		}
		psOffer = pcOffers->Get(psSpot->uiOffer);
		if ((psOffer->uiHeldBy == BEHAVIOUR_NONE) && (uiQueued != 0))
		{
			uiFound = psSpot->uiOffer;
			uiQueued = 0;
		}
		else if ((uint16)(psOffer->uiQueued + 1) < uiQueued)
		{
			uiFound = psSpot->uiOffer;
			uiQueued = (uint16)(psOffer->uiQueued + 1);
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// One of those nearest to a lot, or BEHAVIOUR_NONE if there's none or it's shut.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityShops::GetOpen(uint16 uiLot, uint8 uiService, int32 iWhich)
{
	uint16	uiShop;

	uiShop = mpcPeople->GetParts()->pcHomes->GetNearShop(uiLot, uiService, iWhich);
	return ((uiShop != BEHAVIOUR_NONE) && IsOpen(uiShop, uiService)) ? uiShop : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The shop that a place is in, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityShops::GetAt(SPlace sPlace)
{
	uint16	uiArea;

	uiArea = mpcPeople->GetParts()->pcHomes->GetAreaAt(sPlace);
	return ((uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetArea(uiArea)->uiArea == HA_Shop)) ? uiArea : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// At each of the nearest that's open for something.
//
//////////////////////////////////////////////////////////////////////////
void CCityShops::LookIn(uint16 uiWho, CChooser* pcChooser, uint8 uiService)
{
	uint32	uiOffer;
	uint16	uiShop;
	uint16	uiLot;
	int32	i;

	uiLot = GetKnownLot(uiWho);
	for (i = 0; i < SHOPS_NEAR; i++)
	{
		uiShop = GetOpen(uiLot, uiService, i);
		if (uiShop == BEHAVIOUR_NONE)
		{
			continue;
		}
		uiOffer = FindOfferIn(uiWho, uiShop, uiService, BEHAVIOUR_NONE);
		if (uiOffer != ITEM_NONE)
		{
			pcChooser->LookAt(uiOffer);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those of an area's offers that are of one task.
//
//////////////////////////////////////////////////////////////////////////
void CCityShops::LookAtTask(CChooser* pcChooser, uint16 uiArea, uint16 uiTask)
{
	uint32	uiSpot;

	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, uiTask); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiArea, uiTask, uiSpot))
	{
		pcChooser->LookAt(mpcPeople->GetSpot(uiSpot)->uiOffer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's shared in the street near where they are: the toilets, and a tap for whoever has nowhere to wash at home.
//
//////////////////////////////////////////////////////////////////////////
void CCityShops::LookAtShared(uint16 uiWho, CChooser* pcChooser)
{
	uint32	uiSpot;

	if (mpcPeople->GetUrgency(uiWho, CN_Toilet) != 0)
	{
		uiSpot = mpcPeople->GetOutdoors()->FindSpot(uiWho, PTA_Toilet, GetPlaceCell(mpcPeople->GetPlace(uiWho)), -1, SHARED_FAR);
		if (uiSpot != HOME_SPOTS_NONE)
		{
			pcChooser->LookAt(mpcPeople->GetSpot(uiSpot)->uiOffer);
		}
	}
	if ((mpcPeople->GetUrgency(uiWho, CN_Dirt) != 0) && mpcPeople->IsHome(uiWho) && (mpcPeople->GetParts()->pcHomes->FindTaskSpot(mpcPeople->GetCreature(uiWho)->uiHome, PTA_WashDressed) == HOME_SPOTS_NONE))
	{
		uiSpot = mpcPeople->GetOutdoors()->FindSpot(uiWho, PTA_WashDressed, GetPlaceCell(mpcPeople->GetPlace(uiWho)), -1, SHARED_FAR);
		if (uiSpot != HOME_SPOTS_NONE)
		{
			pcChooser->LookAt(mpcPeople->GetSpot(uiSpot)->uiOffer);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What someone who's out can do where they are, and the shops for whatever they're in want of.
//
//////////////////////////////////////////////////////////////////////////
void CCityShops::LookAroundTown(uint16 uiWho, CChooser* pcChooser)
{
	SHomeArea*	psArea;
	uint16		uiArea;

	LookAtShared(uiWho, pcChooser);
	uiArea = mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiWho));
	if ((uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetUrgency(uiWho, CN_Toilet) != 0))
	{
		psArea = mpcPeople->GetArea(uiArea);
		if (psArea->uiLot != mpcPeople->GetHomeArea(uiWho)->uiLot)
		{
			LookAtTask(pcChooser, uiArea, PTA_Toilet);
			if ((psArea->uiShared != BEHAVIOUR_NONE) && (psArea->uiShared != uiArea))
			{
				LookAtTask(pcChooser, psArea->uiShared, PTA_Toilet);
			}
		}
	}
	if (mpcPeople->GetUrgency(uiWho, CN_Hunger) != 0)
	{
		mpcPeople->GetMeals()->LookFor(uiWho, pcChooser);
	}
	if ((mpcPeople->GetCreature(uiWho)->uiAge < CAG_Teen) || mpcPeople->IsDueSoon(uiWho))
	{
		return;
	}
	if (mpcPeople->GetUrgency(uiWho, CN_Company) != 0)
	{
		LookIn(uiWho, pcChooser, (uint8)((mpcPeople->GetCreature(uiWho)->uiAge == CAG_Teen) ? SV_Street : SV_Bar));
	}
	if (mpcPeople->GetUrgency(uiWho, CN_Fun) != 0)
	{
		LookIn(uiWho, pcChooser, SV_Games);
		LookIn(uiWho, pcChooser, SV_Club);
		LookIn(uiWho, pcChooser, SV_Karaoke);
	}
	if (mpcPeople->GetUrgency(uiWho, CN_Dirt) != 0)
	{
		LookIn(uiWho, pcChooser, SV_Baths);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At whichever of the nearest open shops there's least to go and pay for it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityShops::FindOffer(uint16 uiWho, uint16 uiTask)
{
	uint32	uiOffer;
	uint32	uiBest;
	uint16	uiShop;
	uint16	uiLot;
	uint8	uiService;
	int32	iWorth;
	int32	iBest;
	int32	i;

	uiService = GetServiceOf(uiTask);
	if (uiService == SV_None)
	{
		return ITEM_NONE;
	}
	uiBest = ITEM_NONE;
	iBest = INT32_MAX;
	uiLot = GetKnownLot(uiWho);
	for (i = 0; i < SHOPS_NEAR; i++)
	{
		uiShop = GetOpen(uiLot, uiService, i);
		if (uiShop == BEHAVIOUR_NONE)
		{
			continue;
		}
		uiOffer = FindOfferIn(uiWho, uiShop, uiService, GetTaskOffered(uiTask));
		if ((uiOffer == ITEM_NONE) || !mpcPeople->MayTake(uiWho, uiOffer) || (IsCarTask(uiTask) && !mpcPeople->GetCars()->IsDealtWith(uiWho, uiTask, uiShop)) || ((uiTask == PTA_SellStolen) && !mpcPeople->GetCrimes()->IsFence(uiShop)) ||
			((uiTask == PTA_BuyThing) && !mpcPeople->GetBelongings()->MayHaveFor(uiWho, uiShop)))
		{
			continue;
		}
		iWorth = mpcPeople->GetDistance(uiWho, mpcPeople->GetPlace(uiWho), mpcPeople->GetOffers()->Get(uiOffer)->sPlace) + mpcPeople->GetPrice(uiOffer) - (IsTaskSocial(uiTask) ? mpcPeople->GetSocialLiking(uiWho, uiOffer) : 0);
		if (iWorth < iBest)
		{
			iBest = iWorth;
			uiBest = uiOffer;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The one someone's in if it's for that, or the nearest that's open, or if none is the nearest there is.  BEHAVIOUR_NONE
// if the city has none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityShops::FindFor(uint16 uiWho, uint8 uiService)
{
	uint16	uiShop;
	uint16	uiLot;
	int32	i;

	uiShop = GetAt(mpcPeople->GetPlace(uiWho));
	if ((uiShop != BEHAVIOUR_NONE) && ((mpcPeople->GetArea(uiShop)->uiServices & ((uint32)1 << uiService)) != 0))
	{
		return uiShop;
	}
	uiLot = (mpcPeople->GetCreature(uiWho)->uiHome != BEHAVIOUR_NONE) ? mpcPeople->GetHomeArea(uiWho)->uiLot : GetKnownLot(uiWho);
	for (i = 0; i < SHOPS_NEAR; i++)
	{
		uiShop = GetOpen(uiLot, uiService, i);
		if (uiShop != BEHAVIOUR_NONE)
		{
			return uiShop;
		}
	}
	return mpcPeople->GetParts()->pcHomes->GetNearShop(uiLot, uiService, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Where in a shop something's done.  False if it needs a shop and there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityShops::FindIn(uint16 uiWho, uint8 uiAt, SStepAt* psAt)
{
	uint32	uiSpot;
	uint32	uiOffer;
	uint16	uiShop;

	uiOffer = mpcPeople->GetSteps()->Get(uiWho)->sWant.uiOffer;
	switch (uiAt)
	{
	case PAT_Washer:
		uiShop = FindFor(uiWho, SV_Laundry);
		break;
	case PAT_Till:
	case PAT_Locker:
	case PAT_Slip:
		uiShop = (uiOffer != ITEM_NONE) ? mpcPeople->GetOffers()->Get(uiOffer)->uiArea : (uint16)BEHAVIOUR_NONE;
		break;
	default:
		uiShop = FindFor(uiWho, SV_Food);
		break;
	}
	if (uiShop == BEHAVIOUR_NONE)
	{
		return uiAt == PAT_Washer;
	}
	if (uiAt == PAT_Washer)
	{
		mpcPeople->GetSpots()->UseMachine(uiWho, uiShop, uiAt, psAt);
		return true;
	}
	if ((uiAt == PAT_Trolley) && (mpcPeople->GetParts()->pcHomes->FindSpot(uiShop, PAT_Trolley) == HOME_SPOTS_NONE))
	{
		if (mpcPeople->GetItems()->FindCarried(uiWho, PIT_Bag) != ITEM_NONE)
		{
			psAt->sPlace = mpcPeople->GetPlace(uiWho);		//It's packed where it was paid for.
			return true;
		}
		uiAt = PAT_Goods;
	}
	uiAt = (uiAt == PAT_Shop) ? (uint8)PAT_Till : uiAt;
	uiSpot = mpcPeople->GetParts()->pcHomes->PickSpot(uiShop, uiAt, HashMix32(uiWho * LOCKERS_BY + (uint32)mpcPeople->GetDay() + ((uiAt == PAT_Goods) ? mpcPeople->GetSteps()->Get(uiWho)->uiStep * GOODS_BY : 0)));
	if ((uiAt == PAT_Till) || (uiAt == PAT_Goods) || (uiAt == PAT_Slip))
	{
		uiSpot = mpcPeople->GetSpots()->FindFree(uiWho, uiShop, uiAt, uiSpot);
	}
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psAt->sPlace = mpcPeople->GetSpot(uiSpot)->sPlace;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the washer or dryer that's used from there is going: it has washing in it, and whoever put it there is still waiting for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityShops::IsMachineOn(SPlace sPlace)
{
	CItemStore*	pcItems;
	uint32		uiWashing;

	pcItems = mpcPeople->GetItems();
	uiWashing = pcItems->FindLying(sPlace, PIT_Washing);
	return (uiWashing != ITEM_NONE) && (pcItems->GetOwner(uiWashing) != ITEM_NO_OWNER) && (mpcPeople->GetTaskOf(pcItems->GetOwner(uiWashing)) == PTA_Laundry);
}


//////////////////////////////////////////////////////////////////////////
//
// The trolley that somebody shops with, as full as they've filled it, or PR_Max: only a supermarket has them.  It's taken from where they
// stand and brought back there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityShops::GetTrolley(uint16 uiWho)
{
	uint16	uiShop;
	uint8	uiStep;

	if (mpcPeople->GetTaskOf(uiWho) != PTA_Shop)
	{
		return PR_Max;
	}
	uiStep = mpcPeople->GetSteps()->Get(uiWho)->uiStep;
	if ((uiStep < TROLLEY_TAKEN) || (uiStep >= TROLLEY_BACK))
	{
		return PR_Max;
	}
	uiShop = FindFor(uiWho, SV_Food);
	if ((uiShop == BEHAVIOUR_NONE) || (mpcPeople->GetParts()->pcHomes->FindSpot(uiShop, PAT_Trolley) == HOME_SPOTS_NONE))
	{
		return PR_Max;
	}
	return (uint16)((uiStep < TROLLEY_PART_FULL) ? PR_PushedTrolley : ((uiStep < TROLLEY_FULL) ? PR_PushedTrolleyPartFull : PR_PushedTrolleyFull));
}


//////////////////////////////////////////////////////////////////////////
//
// Only at a laundrette.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityShops::GetWashPrice(uint16 uiWho) { return (uint16)((GetAt(mpcPeople->GetPlace(uiWho)) != BEHAVIOUR_NONE) ? PRICE_OF_WASH : 0); }


//////////////////////////////////////////////////////////////////////////
//
// The nearest to where they live, which is where they'd have gone: a moneylender for SV_Cards.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityShops::FindNear(uint16 uiHousehold, uint8 uiService)
{
	SInt32Vec2	sHome;
	uint16		uiNearest;
	uint16		ui;
	int32		iFar;
	int32		iNearest;

	if ((uiHousehold == BEHAVIOUR_NONE) || (mpcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	sHome = mpcPeople->GetDwellingCell(mpcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling);
	uiNearest = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (ui = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		if ((mpcPeople->GetArea(ui)->uiArea != HA_Shop) || ((mpcPeople->GetArea(ui)->uiServices & ((uint32)1 << uiService)) == 0))
		{
			continue;
		}
		iFar = GetCellsApart(sHome, mpcPeople->GetAreaCell(ui));
		if (iFar < iNearest)
		{
			uiNearest = ui;
			iNearest = iFar;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it'll be open by the time that somebody who sets out now is there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityShops::IsOpenStill(uint16 uiShop, uint8 uiService) { return (*mauiOpenStill.Get(uiShop) & ((uint32)1 << uiService)) != 0; }

