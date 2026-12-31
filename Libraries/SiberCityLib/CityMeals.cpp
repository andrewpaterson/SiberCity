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
// Where somebody eats: at home, in a shop, or at a vending machine in the street, and what they have before bed.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityBehaviour.h"
#include "HomeTables.h"
#include "ShopTables.h"


#define MEAL_FAR			40		//Minutes that somebody walks to eat, if there's anything nearer.
#define MACHINE_FAR			30		//Game cells on foot to a vending machine in the street.
#define SUPPER_LEVEL		90		//Hunger: whoever's no fuller than this has something before they go to bed,
#define SUPPER_FAR			15		//if it's no more minutes away.
#define SUPPER_URGENCY		200
#define BREAKFAST_LEVEL		130		//Whoever's to go to work eats before they set off, if they're no fuller than this,
#define BREAKFAST_MINUTES	35		//which takes them so long.
#define STALL_FAR			40		//Game cells on foot to a stall,
#define SNACK_FAR			14		//or to one that somebody stops at on their way home, or on a walk.
#define SNACK_LEVEL			185		//Hunger: whoever's no fuller than this may,
#define SNACK_CHANCE		60		//in a hundred, the same all evening.
#define TOILET_LEVEL		200		//Whoever's to serve at a stall, or has a long way to work, goes before they set off, if they're below this,
#define TOILET_FAR			50		//as so many minutes is,
#define TOILET_MINUTES		10		//which takes them so long.


//////////////////////////////////////////////////////////////////////////
//
// Shops and stalls that serve food and a vending machine in the street, those that aren't far.  One that is far only if there's nothing
// nearer and nothing at home: whoever's walked for two hours for a meal has had to give up on it, more often than not.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookForMeal(uint16 uiWho, CChooser* pcChooser)
{
	uint32	uiNearest;
	uint16	uiShop;
	uint16	uiLot;
	uint16	uiLeast;
	int32	i;

	uiLot = mcShops.GetKnownLot(uiWho);
	uiNearest = ITEM_NONE;
	uiLeast = UINT16_MAX;
	for (i = 0; i < SHOPS_NEAR; i++)
	{
		uiShop = mcShops.GetOpen(uiLot, SV_Eating, i);
		if (uiShop != BEHAVIOUR_NONE)
		{
			LookAtMeal(uiWho, pcChooser, mcShops.FindOfferIn(uiWho, uiShop, SV_Eating, BEHAVIOUR_NONE), &uiNearest, &uiLeast);
		}
	}
	LookAtMeal(uiWho, pcChooser, FindStall(uiWho, STALL_FAR), &uiNearest, &uiLeast);
	LookAtMeal(uiWho, pcChooser, FindStreetMachine(uiWho), &uiNearest, &uiLeast);
	if ((uiNearest != ITEM_NONE) && (uiLeast > MEAL_FAR) && !HasFoodAtHome(uiWho))
	{
		pcChooser->LookAt(uiNearest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Has it looked at if it isn't far, and be the nearest if none's been nearer.  uiOffer may be ITEM_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookAtMeal(uint16 uiWho, CChooser* pcChooser, uint32 uiOffer, uint32* puiNearest, uint16* puiLeast)
{
	uint16	uiFar;

	if (uiOffer == ITEM_NONE)
	{
		return;
	}
	uiFar = GetDistance(uiWho, GetPlace(uiWho), mpOffers->Get(uiOffer)->sPlace);
	if (uiFar <= MEAL_FAR)
	{
		pcChooser->LookAt(uiOffer);
	}
	if (uiFar < *puiLeast)
	{
		*puiLeast = uiFar;
		*puiNearest = uiOffer;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere at the nearest that's open to where they are, and has room.  ITEM_NONE if that's further than so many game cells on foot.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindStall(uint16 uiWho, int32 iFarMost)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sCell;
	uint32		uiOffer;
	uint32		uiNearest;
	uint16		uiDoor;
	uint16		uiStall;
	int32		iNearest;
	int32		iFar;

	uiDoor = msParts.pcWays->GetDoorOf(GetPlace(uiWho));
	sFrom = (uiDoor != CITY_NONE) ? msParts.pcWays->GetDoor(uiDoor)->sOutside : GetPlaceCell(GetPlace(uiWho));
	uiNearest = ITEM_NONE;
	iNearest = iFarMost + 1;
	for (uiStall = msParts.pcHomes->GetFirstStall(); uiStall < msParts.pcHomes->GetOutdoors(); uiStall++)
	{
		if (!mcShops.IsOpen(uiStall, SV_Stall))
		{
			continue;
		}
		sCell = msParts.pcHomes->GetShopDoor(uiStall);
		iFar = abs(sCell.x - sFrom.x) + abs(sCell.y - sFrom.y);
		uiOffer = (iFar < iNearest) ? mcShops.FindOfferIn(uiWho, uiStall, SV_Stall, BEHAVIOUR_NONE) : ITEM_NONE;
		if (uiOffer != ITEM_NONE)
		{
			iNearest = iFar;
			uiNearest = uiOffer;
		}
	}
	if ((uiNearest == ITEM_NONE) || (uiNearest == mcSteps.Get(uiWho)->sWant.uiOffer))
	{
		return uiNearest;
	}
	return msParts.pcPaths->IsWithin(sFrom, GetPlaceCell(mpOffers->Get(uiNearest)->sPlace), iFarMost) ? uiNearest : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's a little hungry and sets off home, or goes for a walk, may have something at a stall that's near first.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindSnack(uint16 uiWho, SWant* psWant)
{
	uint32	uiOffer;

	if (((psWant->uiTask != CTA_GoHome) && (psWant->uiTask != PTA_Stroll)) || (GetCreature(uiWho)->uiAge < CAG_Teen) || (GetCreature(uiWho)->auiLevels[CN_Hunger] > SNACK_LEVEL) || mcGaits.IsHurried(uiWho) ||
		(HashMix32(uiWho * 173u + muiDay) % 100 >= SNACK_CHANCE))
	{
		return;
	}
	uiOffer = FindStall(uiWho, SNACK_FAR);
	if ((uiOffer != ITEM_NONE) && MayTake(uiWho, uiOffer))
	{
		psWant->Init(PTA_EatAtStall, psWant->uiStrength, uiOffer, BL_Need, CN_Hunger, BEHAVIOUR_NONE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What whoever serves at one eats of their own, and where they can use a toilet: in a building that's near, or at home if
// none is.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookByStall(uint16 uiWho, uint16 uiStall, CChooser* pcChooser)
{
	uint16	uiToilet;

	mcShops.LookAtTask(pcChooser, uiStall, PTA_EatAtPost);
	if (GetUrgency(uiWho, CN_Toilet) == 0)
	{
		return;
	}
	uiToilet = msParts.pcHomes->GetArea(uiStall)->uiToilet;
	if (uiToilet != BEHAVIOUR_NONE)
	{
		mcShops.LookAtTask(pcChooser, uiToilet, PTA_Toilet);
		return;
	}
	if (GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE)
	{
		return;
	}
	mcShops.LookAtTask(pcChooser, GetCreature(uiWho)->uiHome, PTA_Toilet);
	if (GetHomeArea(uiWho)->uiShared != BEHAVIOUR_NONE)
	{
		mcShops.LookAtTask(pcChooser, GetHomeArea(uiWho)->uiShared, PTA_Toilet);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to where they are that nobody's at.  ITEM_NONE if that's far, or a long way round.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindStreetMachine(uint16 uiWho)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;

	uiSpot = FindOutdoorSpot(uiWho, PTA_EatFromMachine, GetPlaceCell(GetPlace(uiWho)), -1, MACHINE_FAR);
	if (uiSpot == HOME_SPOTS_NONE)
	{
		return ITEM_NONE;
	}
	psSpot = GetSpot(uiSpot);
	if (psSpot->uiOffer == mcSteps.Get(uiWho)->sWant.uiOffer)
	{
		return psSpot->uiOffer;
	}
	return msParts.pcPaths->IsWithin(msParts.pcWays->GetStreetCell(GetPlace(uiWho)), GetPlaceCell(psSpot->sPlace), MACHINE_FAR) ? psSpot->uiOffer : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// In their larder, or in a machine of the building's that isn't taken.  Not for somebody who's at work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasFoodAtHome(uint16 uiWho)
{
	uint32	uiSpot;
	uint16	uiShared;

	if ((GetWorkArea(uiWho) != BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE))
	{
		return false;
	}
	uiSpot = msParts.pcHomes->FindTaskSpot(GetCreature(uiWho)->uiHome, PTA_EatAtHome);
	if ((uiSpot != HOME_SPOTS_NONE) && mpOffers->IsOn(GetSpot(uiSpot)->uiOffer, &mpItems) && mpOffers->CanTake(GetSpot(uiSpot)->uiOffer, uiWho, muiNow))
	{
		return true;
	}
	uiShared = GetHomeArea(uiWho)->uiShared;
	if (uiShared == BEHAVIOUR_NONE)
	{
		return false;
	}
	for (uiSpot = msParts.pcHomes->FindTaskSpot(uiShared, PTA_EatFromMachine); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindTaskSpot(uiShared, PTA_EatFromMachine, uiSpot))
	{
		if (mpOffers->CanTake(GetSpot(uiSpot)->uiOffer, uiWho, muiNow))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody at home who's on their way to bed hungry has what there is to eat nearby first.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindSupper(uint16 uiWho, SWant* psWant)
{
	if ((psWant->uiTask == PTA_GoToBed) && (GetCreature(uiWho)->uiAge != CAG_Baby) && (GetCreature(uiWho)->auiLevels[CN_Hunger] <= SUPPER_LEVEL) && !mcFoodOrders.IsWaitingIn(uiWho) && !IsAsleep(uiWho) && IsHome(uiWho))
	{
		EatFirst(uiWho, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before they set off for work, of what there is at home or near by: there may be nothing by where they work, and whoever looks for it
// from there is away for hours.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindBreakfast(uint16 uiWho, SWant* psWant)
{
	if ((psWant->sReason.uiLevel == BL_Duty) && (IsWorkTask(psWant->uiTask) || (psWant->uiTask == PTA_DressForPost)) && IsHome(uiWho) && (GetCreature(uiWho)->auiLevels[CN_Hunger] <= BREAKFAST_LEVEL))
	{
		EatFirst(uiWho, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They get up sooner to have it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::GetToBeReady(uint16 uiWho)
{
	uint16	uiReady;

	uiReady = CPersonWork::GetToBeReady(uiWho);
	if (mpcPeople->IsHome(uiWho) && (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] <= BREAKFAST_LEVEL) && mpcPeople->HasFoodAtHome(uiWho))
	{
		uiReady = (uint16)(uiReady + BREAKFAST_MINUTES);
	}
	return (uint16)(uiReady + (mpcPeople->GoesFirst(uiWho) ? TOILET_MINUTES : 0));
}


//////////////////////////////////////////////////////////////////////////
//
// What they take to work with them.  Whoever has no kitchen bought it from a machine on the way.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::GetLunchPrice(uint16 uiWho)
{
	uint16	uiHome;

	uiHome = mpcPeople->GetCreature(uiWho)->uiHome;
	if ((uiHome == BEHAVIOUR_NONE) || (mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiHome, PTA_EatAtHome) == HOME_SPOTS_NONE))
	{
		return PRICE_OF_MACHINE;
	}
	return CPersonWork::GetLunchPrice(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they go to the toilet at home before they set off for work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::GoesFirst(uint16 uiWho)
{
	uint16	uiPost;

	uiPost = GetPerson(uiWho)->uiPost;
	if ((uiPost == BEHAVIOUR_NONE) || (GetWork()->Get(uiPost)->uiWorkplace == POST_NO_WORKPLACE) || (GetCreature(uiWho)->auiLevels[CN_Toilet] >= TOILET_LEVEL) || !IsHome(uiWho))
	{
		return false;
	}
	return msParts.pcHomes->IsStall(GetWork()->Get(uiPost)->uiWorkplace) || (GetWork()->CPersonWork::GetWayToPost(uiWho) >= TOILET_FAR);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever there is to eat near by, in place of psWant and as strong a want.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::EatFirst(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint8	auiUrgencies[CN_Num];
	uint8	uiStrength;

	memset(auiUrgencies, 0, sizeof(auiUrgencies));
	auiUrgencies[CN_Hunger] = SUPPER_URGENCY;
	if (!ChooseAround(uiWho, auiUrgencies, &sWant) || (sWant.uiOffer == ITEM_NONE) || (GetDistance(uiWho, GetPlace(uiWho), mpOffers->Get(sWant.uiOffer)->sPlace) > SUPPER_FAR))
	{
		return;
	}
	uiStrength = psWant->uiStrength;
	*psWant = sWant;
	psWant->uiStrength = uiStrength;
}


//////////////////////////////////////////////////////////////////////////
//
// At home, by whoever's about to go to a stall, as there's seldom a toilet near it, or a long way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindToiletFirst(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint8	auiUrgencies[CN_Num];
	uint8	uiStrength;

	if ((psWant->sReason.uiLevel != BL_Duty) || !IsWorkTask(psWant->uiTask) || !GoesFirst(uiWho))
	{
		return;
	}
	memset(auiUrgencies, 0, sizeof(auiUrgencies));
	auiUrgencies[CN_Toilet] = SUPPER_URGENCY;
	if (!ChooseAround(uiWho, auiUrgencies, &sWant) || (sWant.uiOffer == ITEM_NONE) || (GetDistance(uiWho, GetPlace(uiWho), mpOffers->Get(sWant.uiOffer)->sPlace) > SUPPER_FAR))
	{
		return;
	}
	uiStrength = psWant->uiStrength;
	*psWant = sWant;
	psWant->uiStrength = uiStrength;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're where they serve at a food stall.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsAtStall(uint16 uiWho)
{
	uint16	uiPost;

	uiPost = GetPerson(uiWho)->uiPost;
	return (uiPost != BEHAVIOUR_NONE) && (GetWork()->Get(uiPost)->uiWorkplace != POST_NO_WORKPLACE) && msParts.pcHomes->IsStall(GetWork()->Get(uiPost)->uiWorkplace) && GetWork()->IsAtPost(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who work at a stall, wait by a taxi or an ambulance to drive somebody, or drive a bus.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHoldingOn(uint16 uiWho) { return IsAtStall(uiWho) || IsFareTask(GetTaskOf(uiWho)) || (GetTaskOf(uiWho) == PTA_DriveBus) || IsStationTask(GetTaskOf(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// Nobody's bothered by being hungry while they wait for what they've sent for.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetUrgency(uint16 uiWho, uint8 uiNeed) { return ((uiNeed == CN_Hunger) && mcFoodOrders.HasSentFromHome(uiWho)) ? (uint8)0 : CPersonWorld::GetUrgency(uiWho, uiNeed); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::EatSent(uint16 uiWho)
{
	CPersonWorld::EatSent(uiWho);
	mcFoodOrders.HasEaten(uiWho);
}

