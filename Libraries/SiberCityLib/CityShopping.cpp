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
#include "ShopTables.h"


#define LOCKERS_BY		61		//So that nobody has the same locker each time.
#define NOT_AT_IT		2		//Steps before someone's at what they came for.
#define OPEN_STILL		150		//Minutes, that a bank has to be open for if anybody's to set out for it,
#define OPEN_STILL_CARS	330		//and a car dealer.
#define SHARED_FAR		30		//Game cells that anybody goes to a toilet or a tap in the street.


//////////////////////////////////////////////////////////////////////////
//
// What each shop has somebody there for at this minute.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindOpen(void)
{
	const SWorkKind*	psKind;
	SPost*				psPost;
	uint16				uiPost;

	mauiOpen.Zero();
	mauiOpenStill.Zero();
	for (uiPost = 0; uiPost < GetWork()->Num(); uiPost++)
	{
		psPost = GetWork()->Get(uiPost);
		if ((psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWorkplace == POST_NO_WORKPLACE) || (GetArea(psPost->uiWorkplace)->uiArea != HA_Shop))
		{
			continue;
		}
		psKind = GetWorkOf(uiPost);
		if ((psKind == NULL) || (psKind->uiOpens == SV_None))
		{
			continue;
		}
		if (GetWork()->IsDue(psPost->uiWho, (uint16)((psKind->uiOpens == SV_Cars) ? OPEN_STILL_CARS : OPEN_STILL)))
		{
			*mauiOpenStill.Get(psPost->uiWorkplace) |= (uint32)1 << psKind->uiOpens;		//By whoever's there then.
		}
		if (GetWork()->IsDue(psPost->uiWho, 0) && IsAtShop(psPost->uiWho, psPost->uiWorkplace))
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
bool CCityBehaviour::IsAtShop(uint16 uiWho, uint16 uiShop)
{
	if (msParts.pcHomes->IsStall(uiShop))
	{
		return msParts.pcHomes->FindSpotAt(uiShop, GetPlace(uiWho)) != HOME_SPOTS_NONE;
	}
	return msParts.pcHomes->GetAreaAt(GetPlace(uiWho)) == uiShop;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what a shop's for is to be had there now.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOpen(uint16 uiShop, uint8 uiService)
{
	return (IsUnattended(uiService) && !IsShutDown(uiShop)) || (((size)uiShop < mauiOpen.NumElements()) && ((*mauiOpen.Get(uiShop) & ((uint32)1 << uiService)) != 0));
}
bool CCityBehaviour::IsAnythingOpen(uint16 uiShop) { return *mauiOpen.Get(uiShop) != 0; }


//////////////////////////////////////////////////////////////////////////
//
// Nothing at a shop that's shut, and whoever works there does nothing at it but eat.  Whoever has sent for something waits in for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayTake(uint16 uiWho, uint32 uiOffer)
{
	SOffer*	psOffer;
	uint8	uiService;

	if (!CPersonWorld::MayTake(uiWho, uiOffer))
	{
		return false;
	}
	psOffer = mpOffers->Get(uiOffer);
	if (mcFoodOrders.IsWaitingIn(uiWho) && (GetArea(psOffer->uiArea)->uiLot != GetHomeArea(uiWho)->uiLot))
	{
		return false;
	}
	if (IsPastJam(uiWho, psOffer->sPlace) || IsKeptFromMeeting(uiWho, uiOffer) || !GetBelongings()->HasForFun(psOffer, uiOffer))
	{
		return false;
	}
	uiService = GetServiceOf(psOffer->uiTask);
	if ((uiService == SV_None) || (GetArea(psOffer->uiArea)->uiArea != HA_Shop))
	{
		return true;
	}
	if (((uiService == SV_Bank) || (uiService == SV_Cars)) && (mpSteps->Get(uiWho)->sWant.uiOffer != uiOffer) && ((*mauiOpenStill.Get(psOffer->uiArea) & ((uint32)1 << uiService)) == 0))
	{
		return false;		//It'd be shut by the time that they were there.
	}
	return IsOpen(psOffer->uiArea, uiService) && ((uiService == SV_Eating) || (uiService == SV_Stall) || (GetWorkArea(uiWho) == BEHAVIOUR_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody takes money where there's nobody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	SOffer*	psOffer;

	if (HasLostRound(uiWho))
	{
		return false;
	}
	if (((psStep->uiAct == PAC_Pay) || (psStep->uiAct == PAC_Bank) || (psStep->uiAct == PAC_SellCar) || (psStep->uiAct == PAC_BuyCar)) && (uiOffer != ITEM_NONE))
	{
		psOffer = mpOffers->Get(uiOffer);
		if ((GetArea(psOffer->uiArea)->uiArea == HA_Shop) && (GetServiceOf(psOffer->uiTask) != SV_None) && !IsOpen(psOffer->uiArea, GetServiceOf(psOffer->uiTask)))
		{
			return false;
		}
	}
	if ((psStep->uiAct == PAC_BuyThing) && (mcVisitors.Find(uiWho) != NULL))
	{
		return BuyPresent(uiWho, mcVisitors.Find(uiWho));
	}
	return (psStep->uiAct == CAC_Air) ? mcRoomAir.SeeToAir(uiWho) : CPersonWorld::DoAct(uiWho, psStep, uiOffer);
}


//////////////////////////////////////////////////////////////////////////
//
// The first that's come to on squares around a game cell, each a cell further out.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindLotNear(SInt32Vec2 sCell)
{
	uint16	uiLot;
	int32	iFar;
	int32	x;
	int32	y;

	for (iFar = 0; iFar < msParts.pcCity->GetLayout()->GetWidth() + msParts.pcCity->GetLayout()->GetDepth(); iFar++)
	{
		for (y = -iFar; y <= iFar; y++)
		{
			for (x = -iFar; x <= iFar; x += (abs(y) == iFar) ? 1 : 2 * iFar)
			{
				uiLot = msParts.pcCity->GetLayout()->IsInside(sCell.x + x, sCell.y + y) ? msParts.pcCity->GetRooms()->GetLotAt(sCell.x + x, sCell.y + y) : (uint16)CITY_NONE;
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
uint16 CCityBehaviour::GetKnownLot(uint16 uiWho)
{
	uint16	uiWork;

	uiWork = GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		return GetArea(uiWork)->uiLot;
	}
	return (GetCreature(uiWho)->uiHome != BEHAVIOUR_NONE) ? GetHomeArea(uiWho)->uiLot : FindLotNear(GetPlaceCell(GetPlace(uiWho)));
}


//////////////////////////////////////////////////////////////////////////
//
// One of a shop's offers of a service, of uiTask unless that's BEHAVIOUR_NONE: what they've taken there already, or one
// that nobody has, or one with a queue that they can join.  ITEM_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindOfferIn(uint16 uiWho, uint16 uiShop, uint8 uiService, uint16 uiTask)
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

	pcOffers = &mpOffers;
	pcHomes = msParts.pcHomes;
	psArea = pcHomes->GetArea(uiShop);
	if (psArea->uiSpots == 0)
	{
		return ITEM_NONE;
	}
	uiUnderWay = mpSteps->Get(uiWho)->sWant.uiOffer;
	uiFound = ITEM_NONE;
	uiQueued = BEHAVIOUR_NONE;
	uiSpot = psArea->uiFirstSpot + HashMix32(uiWho + (uint32)muiDay * 7919) % psArea->uiSpots;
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
		if (!pcOffers->CanTake(psSpot->uiOffer, uiWho, muiNow))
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
uint16 CCityBehaviour::GetOpenShop(uint16 uiLot, uint8 uiService, int32 iWhich)
{
	uint16	uiShop;

	uiShop = msParts.pcHomes->GetNearShop(uiLot, uiService, iWhich);
	return ((uiShop != BEHAVIOUR_NONE) && IsOpen(uiShop, uiService)) ? uiShop : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The shop that a place is in, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetShopAt(SPlace sPlace)
{
	uint16	uiArea;

	uiArea = msParts.pcHomes->GetAreaAt(sPlace);
	return ((uiArea != BEHAVIOUR_NONE) && (GetArea(uiArea)->uiArea == HA_Shop)) ? uiArea : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// At each of the nearest that's open for something.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookInShops(uint16 uiWho, CChooser* pcChooser, uint8 uiService)
{
	uint32	uiOffer;
	uint16	uiShop;
	uint16	uiLot;
	int32	i;

	uiLot = GetKnownLot(uiWho);
	for (i = 0; i < SHOPS_NEAR; i++)
	{
		uiShop = GetOpenShop(uiLot, uiService, i);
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
void CCityBehaviour::LookAtTask(CChooser* pcChooser, uint16 uiArea, uint16 uiTask)
{
	uint32	uiSpot;

	for (uiSpot = msParts.pcHomes->FindTaskSpot(uiArea, uiTask); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindTaskSpot(uiArea, uiTask, uiSpot))
	{
		pcChooser->LookAt(GetSpot(uiSpot)->uiOffer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's shared in the street near where they are: the toilets, and a tap for whoever has nowhere to wash at home.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookAtShared(uint16 uiWho, CChooser* pcChooser)
{
	uint32	uiSpot;

	if (GetUrgency(uiWho, CN_Toilet) != 0)
	{
		uiSpot = FindOutdoorSpot(uiWho, PTA_Toilet, GetPlaceCell(GetPlace(uiWho)), -1, SHARED_FAR);
		if (uiSpot != HOME_SPOTS_NONE)
		{
			pcChooser->LookAt(GetSpot(uiSpot)->uiOffer);
		}
	}
	if ((GetUrgency(uiWho, CN_Dirt) != 0) && IsHome(uiWho) && (msParts.pcHomes->FindTaskSpot(GetCreature(uiWho)->uiHome, PTA_WashDressed) == HOME_SPOTS_NONE))
	{
		uiSpot = FindOutdoorSpot(uiWho, PTA_WashDressed, GetPlaceCell(GetPlace(uiWho)), -1, SHARED_FAR);
		if (uiSpot != HOME_SPOTS_NONE)
		{
			pcChooser->LookAt(GetSpot(uiSpot)->uiOffer);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What someone who's out can do where they are, and the shops for whatever they're in want of.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookAroundTown(uint16 uiWho, CChooser* pcChooser)
{
	SHomeArea*	psArea;
	uint16		uiArea;

	LookAtShared(uiWho, pcChooser);
	uiArea = msParts.pcHomes->GetAreaAt(GetPlace(uiWho));
	if ((uiArea != BEHAVIOUR_NONE) && (GetUrgency(uiWho, CN_Toilet) != 0))
	{
		psArea = GetArea(uiArea);
		if (psArea->uiLot != GetHomeArea(uiWho)->uiLot)
		{
			LookAtTask(pcChooser, uiArea, PTA_Toilet);
			if ((psArea->uiShared != BEHAVIOUR_NONE) && (psArea->uiShared != uiArea))
			{
				LookAtTask(pcChooser, psArea->uiShared, PTA_Toilet);
			}
		}
	}
	if (GetUrgency(uiWho, CN_Hunger) != 0)
	{
		LookForMeal(uiWho, pcChooser);
	}
	if ((GetCreature(uiWho)->uiAge < CAG_Teen) || IsDueSoon(uiWho))
	{
		return;
	}
	if (GetUrgency(uiWho, CN_Company) != 0)
	{
		LookInShops(uiWho, pcChooser, (uint8)((GetCreature(uiWho)->uiAge == CAG_Teen) ? SV_Street : SV_Bar));
	}
	if (GetUrgency(uiWho, CN_Fun) != 0)
	{
		LookInShops(uiWho, pcChooser, SV_Games);
		LookInShops(uiWho, pcChooser, SV_Club);
		LookInShops(uiWho, pcChooser, SV_Karaoke);
	}
	if (GetUrgency(uiWho, CN_Dirt) != 0)
	{
		LookInShops(uiWho, pcChooser, SV_Baths);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At whichever of the nearest open shops there's least to go and pay for it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindOffer(uint16 uiWho, uint16 uiTask)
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
		uiShop = GetOpenShop(uiLot, uiService, i);
		if (uiShop == BEHAVIOUR_NONE)
		{
			continue;
		}
		uiOffer = FindOfferIn(uiWho, uiShop, uiService, GetTaskOffered(uiTask));
		if ((uiOffer == ITEM_NONE) || !MayTake(uiWho, uiOffer) || (IsCarTask(uiTask) && !IsCarDealtWith(uiWho, uiTask, uiShop)) || ((uiTask == PTA_SellStolen) && !GetCrimes()->IsFence(uiShop)))
		{
			continue;
		}
		iWorth = GetDistance(uiWho, GetPlace(uiWho), mpOffers->Get(uiOffer)->sPlace) + GetPrice(uiOffer) - (IsTaskSocial(uiTask) ? GetSocialLiking(uiWho, uiOffer) : 0);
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
uint16 CCityBehaviour::FindShopFor(uint16 uiWho, uint8 uiService)
{
	uint16	uiShop;
	uint16	uiLot;
	int32	i;

	uiShop = GetShopAt(GetPlace(uiWho));
	if ((uiShop != BEHAVIOUR_NONE) && ((GetArea(uiShop)->uiServices & ((uint32)1 << uiService)) != 0))
	{
		return uiShop;
	}
	uiLot = (GetCreature(uiWho)->uiHome != BEHAVIOUR_NONE) ? GetHomeArea(uiWho)->uiLot : GetKnownLot(uiWho);
	for (i = 0; i < SHOPS_NEAR; i++)
	{
		uiShop = GetOpenShop(uiLot, uiService, i);
		if (uiShop != BEHAVIOUR_NONE)
		{
			return uiShop;
		}
	}
	return msParts.pcHomes->GetNearShop(uiLot, uiService, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Where in a shop something's done.  False if it needs a shop and there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindInShop(uint16 uiWho, uint8 uiAt, SStepAt* psAt)
{
	uint32	uiSpot;
	uint32	uiOffer;
	uint16	uiShop;

	uiOffer = mpSteps->Get(uiWho)->sWant.uiOffer;
	switch (uiAt)
	{
	case PAT_Washer:
		uiShop = FindShopFor(uiWho, SV_Laundry);
		break;
	case PAT_Till:
	case PAT_Locker:
		uiShop = (uiOffer != ITEM_NONE) ? mpOffers->Get(uiOffer)->uiArea : (uint16)BEHAVIOUR_NONE;
		break;
	default:
		uiShop = FindShopFor(uiWho, SV_Food);
		break;
	}
	if (uiShop == BEHAVIOUR_NONE)
	{
		return uiAt == PAT_Washer;
	}
	uiAt = (uiAt == PAT_Shop) ? (uint8)PAT_Till : uiAt;
	uiSpot = msParts.pcHomes->PickSpot(uiShop, uiAt, HashMix32(uiWho * LOCKERS_BY + (uint32)muiDay));
	if ((uiAt == PAT_Till) || (uiAt == PAT_Goods))
	{
		uiSpot = FindFreeSpot(uiWho, uiShop, uiAt, uiSpot);
	}
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psAt->sPlace = GetSpot(uiSpot)->sPlace;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's at the same in the same shop, by chance.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindCompanion(uint16 uiWho)
{
	SDoing*	psDoing;
	SDoing*	psOther;
	uint16	uiShop;
	uint16	uiOther;
	uint16	uiFound;
	int16	iSeen;

	psDoing = mpSteps->Get(uiWho);
	if (psDoing->sWant.uiOffer == ITEM_NONE)
	{
		return BEHAVIOUR_NONE;
	}
	uiOther = GetAppointment(uiWho)->uiWith;
	if ((uiOther != BEHAVIOUR_NONE) && HasMet(uiWho, uiOther) && HasMet(uiOther, uiWho))
	{
		return uiOther;
	}
	uiShop = mpOffers->Get(psDoing->sWant.uiOffer)->uiArea;
	uiFound = BEHAVIOUR_NONE;
	iSeen = 0;
	for (uiOther = 0; uiOther < NumWhos(); uiOther++)
	{
		psOther = mpSteps->Get(uiOther);
		if ((uiOther == uiWho) || (psOther->sWant.uiTask != psDoing->sWant.uiTask) || (psOther->sWant.uiOffer == ITEM_NONE) || (psOther->uiStep < NOT_AT_IT) || (mpOffers->Get(psOther->sWant.uiOffer)->uiArea != uiShop))
		{
			continue;
		}
		iSeen++;
		uiFound = (Random(1, iSeen) == 1) ? uiOther : uiFound;
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Only at a laundrette.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetWashPrice(uint16 uiWho) { return (uint16)((GetShopAt(GetPlace(uiWho)) != BEHAVIOUR_NONE) ? PRICE_OF_WASH : 0); }
