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
// The rest of CCityBehaviour is in CityBehaviour.cpp.
//
//////////////////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "HomeTables.h"


#define LOCKERS_BY		61		//So that nobody has the same locker each time.
#define NOT_AT_IT		2		//Steps before someone's at what they came for.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::NextMinute(void)
{
	if ((muiDay % DAYS_IN_WEEK == DAYS_IN_WEEK - 1) && (muiMinute == MINUTES_IN_DAY - 1))
	{
		SetRents();		//They're paid the day after.
	}
	CPersonWorld::NextMinute();
	if (!mbRunningUp)
	{
		CountPassing();
		CountInRooms();
		if (muiMinute % 60 == 0)
		{
			mcLayers.PassHour();
			TellPaths();
		}
	}
	FindOpen();
}


//////////////////////////////////////////////////////////////////////////
//
// What each shop has somebody there for at this minute.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindOpen(void)
{
	const SWorkKind*	psKind;
	SPost*				psPost;
	uint32				uiNone;
	uint16				uiPost;
	size				ui;

	uiNone = 0;
	while (mauiOpen.NumElements() < msParts.pcHomes->NumAreas())
	{
		mauiOpen.Add(&uiNone);
	}
	for (ui = 0; ui < mauiOpen.NumElements(); ui++)
	{
		*mauiOpen.Get(ui) = 0;
	}
	for (uiPost = 0; uiPost < NumPosts(); uiPost++)
	{
		psPost = GetPost(uiPost);
		if ((psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWorkplace == POST_NO_WORKPLACE) || (msParts.pcHomes->GetArea(psPost->uiWorkplace)->uiArea != HA_Shop))
		{
			continue;
		}
		psKind = GetWorkOf(uiPost);
		if ((psKind != NULL) && (psKind->uiOpens != SV_None) && IsDue(psPost->uiWho, 0) && IsAtShop(psPost->uiWho, psPost->uiWorkplace))
		{
			*mauiOpen.Get(psPost->uiWorkplace) |= (uint32)1 << psKind->uiOpens;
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
	return IsUnattended(uiService) || (((size)uiShop < mauiOpen.NumElements()) && ((*mauiOpen.Get(uiShop) & ((uint32)1 << uiService)) != 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing at a shop that's shut, and whoever works there does nothing at it but eat.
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
	if (IsPastJam(uiWho, psOffer->sPlace))
	{
		return false;
	}
	uiService = GetServiceOf(psOffer->uiTask);
	if ((uiService == SV_None) || (msParts.pcHomes->GetArea(psOffer->uiArea)->uiArea != HA_Shop))
	{
		return true;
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

	if ((psStep->uiAct == PAC_Pay) && (uiOffer != ITEM_NONE))
	{
		psOffer = mpOffers->Get(uiOffer);
		if ((msParts.pcHomes->GetArea(psOffer->uiArea)->uiArea == HA_Shop) && (GetServiceOf(psOffer->uiTask) != SV_None) && !IsOpen(psOffer->uiArea, GetServiceOf(psOffer->uiTask)))
		{
			return false;
		}
	}
	return CPersonWorld::DoAct(uiWho, psStep, uiOffer);
}


//////////////////////////////////////////////////////////////////////////
//
// The lot whose shops someone knows: that of where they work while they're there, and otherwise that of their home.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetKnownLot(uint16 uiWho)
{
	uint16	uiWork;

	uiWork = GetWorkArea(uiWho);
	return msParts.pcHomes->GetArea((uiWork != BEHAVIOUR_NONE) ? uiWork : GetCreature(uiWho)->uiHome)->uiLot;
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
		uiShop = msParts.pcHomes->GetNearShop(uiLot, uiService, i);
		if ((uiShop == BEHAVIOUR_NONE) || !IsOpen(uiShop, uiService))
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
	SHomeArea*	psArea;
	uint32		uiSpot;

	psArea = msParts.pcHomes->GetArea(uiArea);
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		if (msParts.pcHomes->GetSpot(uiSpot)->uiTask == uiTask)
		{
			pcChooser->LookAt(msParts.pcHomes->GetSpot(uiSpot)->uiOffer);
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

	uiArea = msParts.pcHomes->GetAreaAt(GetPlace(uiWho));
	if ((uiArea != BEHAVIOUR_NONE) && (GetUrgency(uiWho, CN_Toilet) != 0))
	{
		psArea = msParts.pcHomes->GetArea(uiArea);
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
	if ((GetCreature(uiWho)->uiAge < CAG_Teen) || IsDue(uiWho, OUTING_MINUTES) || IsDue(uiWho, OUTING_MINUTES / 2))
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
		uiShop = msParts.pcHomes->GetNearShop(uiLot, uiService, i);
		if ((uiShop == BEHAVIOUR_NONE) || !IsOpen(uiShop, uiService))
		{
			continue;
		}
		uiOffer = FindOfferIn(uiWho, uiShop, uiService, uiTask);
		if ((uiOffer == ITEM_NONE) || !MayTake(uiWho, uiOffer))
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
	SHomeArea*	psArea;
	uint16		uiShop;
	uint16		uiLot;
	int32		i;

	uiShop = msParts.pcHomes->GetAreaAt(GetPlace(uiWho));
	if (uiShop != BEHAVIOUR_NONE)
	{
		psArea = msParts.pcHomes->GetArea(uiShop);
		if ((psArea->uiArea == HA_Shop) && ((psArea->uiServices & ((uint32)1 << uiService)) != 0))
		{
			return uiShop;
		}
	}
	uiLot = GetHomeArea(uiWho)->uiLot;
	for (i = 0; i < SHOPS_NEAR; i++)
	{
		uiShop = msParts.pcHomes->GetNearShop(uiLot, uiService, i);
		if ((uiShop != BEHAVIOUR_NONE) && IsOpen(uiShop, uiService))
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
	uiSpot = msParts.pcHomes->PickSpot(uiShop, (uint8)((uiAt == PAT_Shop) ? PAT_Till : uiAt), HashMix32(uiWho * LOCKERS_BY + (uint32)muiDay));
	if ((uiAt == PAT_Shop) || (uiAt == PAT_Till) || (uiAt == PAT_Goods))
	{
		uiSpot = FindFreeSpot(uiWho, uiShop, (uint8)((uiAt == PAT_Goods) ? PAT_Goods : PAT_Till), uiSpot);
	}
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psAt->sPlace = msParts.pcHomes->GetSpot(uiSpot)->sPlace;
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
uint16 CCityBehaviour::GetWashPrice(uint16 uiWho)
{
	uint16	uiArea;

	uiArea = msParts.pcHomes->GetAreaAt(GetPlace(uiWho));
	return (uint16)(((uiArea != BEHAVIOUR_NONE) && (msParts.pcHomes->GetArea(uiArea)->uiArea == HA_Shop)) ? PRICE_OF_WASH : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A shop that nobody was found for among those who live near has whoever's nearest and has no work.  The police come first,
// as there are fewer of those than there are shops, and the stalls in the street last.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FillShops(CArrayTemplate<SCityWork>* pasWork)
{
	CArrayTemplate<SInt32Vec2>	asCells;
	CArrayTemplate<uint16>		auiFree;
	SCityWork*					psWork;
	SInt32Vec2					sCell;
	uint16						uiWho;
	size						ui;

	asCells.Init();
	auiFree.Init();
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if ((GetCreature(uiWho)->uiAge == CAG_Grown) && (GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE))
		{
			sCell = GetHomeCell(uiWho);
			asCells.Add(&sCell);
			auiFree.Add(&uiWho);
		}
	}
	for (ui = 0; ui < pasWork->NumElements() * 3; ui++)
	{
		psWork = pasWork->Get(ui % pasWork->NumElements());
		if (ui / pasWork->NumElements() == (IsPoliceWork(psWork) ? 0u : (IsStallWork(psWork) ? 2u : 1u)))
		{
			FillShop(psWork, &auiFree, &asCells);
		}
	}
	auiFree.Kill();
	asCells.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's what a constable or whoever's at the charge desk does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsPoliceWork(SCityWork* psWork)
{
	return (psWork->uiKind != WORK_KIND_NONE) && (GetWorkKind(psWork->uiKind)->uiDress == PDR_Police);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsStallWork(SCityWork* psWork) { return (psWork->uiArea != BEHAVIOUR_NONE) && msParts.pcHomes->IsStall(psWork->uiArea); }


//////////////////////////////////////////////////////////////////////////
//
// Those who get a place there are taken out of the two arrays.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FillShop(SCityWork* psWork, CArrayTemplate<uint16>* pauiFree, CArrayTemplate<SInt32Vec2>* pasCells)
{
	const SWorkKind*	psKind;
	SCityLot*			psLot;
	size				uiBest;
	size				ui;
	int32				iFar;
	int32				iBest;

	while (IsShortOfStaff(psWork) && !pauiFree->IsEmpty())
	{
		psLot = msParts.pcCity->mcRecords.GetLot(psWork->uiLot);
		iBest = INT32_MAX;
		uiBest = 0;
		for (ui = 0; ui < pauiFree->NumElements(); ui++)
		{
			iFar = abs(pasCells->Get(ui)->x - psLot->uiDoorX) + abs(pasCells->Get(ui)->y - psLot->uiDoorY);
			iFar = GetFarByAny(*pauiFree->Get(ui), SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY), *pasCells->Get(ui), iFar * PATTERN_SIZE) / PATTERN_SIZE;
			if (iFar < iBest)
			{
				iBest = iFar;
				uiBest = ui;
			}
		}
		if (iBest > WAY_TO_POST_MOST)
		{
			return;
		}
		psKind = GetWorkKind(psWork->uiKind);
		GivePost(*pauiFree->Get(uiBest), AddPostIn(psWork, (uint16)Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost)));
		pauiFree->RemoveAt(uiBest);
		pasCells->RemoveAt(uiBest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a shop's, and there's an hour that nobody's there who should be.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsShortOfStaff(SCityWork* psWork)
{
	return (psWork->uiPlaces > 0) && (psWork->uiArea != BEHAVIOUR_NONE) && (msParts.pcHomes->GetArea(psWork->uiArea)->uiArea == HA_Shop) && (psWork->uiFilled < NumWorkShifts(GetWorkKind(psWork->uiKind)->uiShifts));
}

