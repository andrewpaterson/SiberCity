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
#include "CityMeals.h"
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
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMeals::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Shops and stalls that serve food and a vending machine in the street, those that aren't far.  One that is far only if there's nothing
// nearer and nothing at home: whoever's walked for two hours for a meal has had to give up on it, more often than not.
//
//////////////////////////////////////////////////////////////////////////
void CCityMeals::LookFor(uint16 uiWho, CChooser* pcChooser)
{
	uint32	uiNearest;
	uint16	uiShop;
	uint16	uiLot;
	uint16	uiLeast;
	int32	i;

	uiLot = mpcPeople->GetShops()->GetKnownLot(uiWho);
	uiNearest = ITEM_NONE;
	uiLeast = UINT16_MAX;
	for (i = 0; i < SHOPS_NEAR; i++)
	{
		uiShop = mpcPeople->GetShops()->GetOpen(uiLot, SV_Eating, i);
		if (uiShop != BEHAVIOUR_NONE)
		{
			LookAt(uiWho, pcChooser, mpcPeople->GetShops()->FindOfferIn(uiWho, uiShop, SV_Eating, BEHAVIOUR_NONE), &uiNearest, &uiLeast);
		}
	}
	LookAt(uiWho, pcChooser, FindStall(uiWho, STALL_FAR), &uiNearest, &uiLeast);
	LookAt(uiWho, pcChooser, FindStreetMachine(uiWho), &uiNearest, &uiLeast);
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
void CCityMeals::LookAt(uint16 uiWho, CChooser* pcChooser, uint32 uiOffer, uint32* puiNearest, uint16* puiLeast)
{
	uint16	uiFar;

	if (uiOffer == ITEM_NONE)
	{
		return;
	}
	uiFar = mpcPeople->GetDistance(uiWho, mpcPeople->GetPlace(uiWho), mpcPeople->GetOffers()->Get(uiOffer)->sPlace);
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
uint32 CCityMeals::FindStall(uint16 uiWho, int32 iFarMost)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sCell;
	uint32		uiOffer;
	uint32		uiNearest;
	uint16		uiDoor;
	uint16		uiStall;
	int32		iNearest;
	int32		iFar;

	uiDoor = mpcPeople->GetParts()->pcWays->GetDoors()->GetDoorOf(mpcPeople->GetPlace(uiWho));
	sFrom = (uiDoor != CITY_NONE) ? mpcPeople->GetParts()->pcWays->GetDoors()->Get(uiDoor)->sOutside : GetPlaceCell(mpcPeople->GetPlace(uiWho));
	uiNearest = ITEM_NONE;
	iNearest = iFarMost + 1;
	for (uiStall = mpcPeople->GetParts()->pcHomes->GetFirstStall(); uiStall < mpcPeople->GetParts()->pcHomes->GetOutdoors(); uiStall++)
	{
		if (!mpcPeople->GetShops()->IsOpen(uiStall, SV_Stall))
		{
			continue;
		}
		sCell = mpcPeople->GetParts()->pcHomes->GetShopDoor(uiStall);
		iFar = abs(sCell.x - sFrom.x) + abs(sCell.y - sFrom.y);
		uiOffer = (iFar < iNearest) ? mpcPeople->GetShops()->FindOfferIn(uiWho, uiStall, SV_Stall, BEHAVIOUR_NONE) : ITEM_NONE;
		if (uiOffer != ITEM_NONE)
		{
			iNearest = iFar;
			uiNearest = uiOffer;
		}
	}
	if ((uiNearest == ITEM_NONE) || (uiNearest == mpcPeople->GetSteps()->Get(uiWho)->sWant.uiOffer))
	{
		return uiNearest;
	}
	return mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sFrom, GetPlaceCell(mpcPeople->GetOffers()->Get(uiNearest)->sPlace), iFarMost) ? uiNearest : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's a little hungry and sets off home, or goes for a walk, may have something at a stall that's near first.
//
//////////////////////////////////////////////////////////////////////////
void CCityMeals::FindSnack(uint16 uiWho, SWant* psWant)
{
	uint32	uiOffer;

	if (((psWant->uiTask != CTA_GoHome) && (psWant->uiTask != PTA_Stroll)) || (mpcPeople->GetCreature(uiWho)->uiAge < CAG_Teen) || (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] > SNACK_LEVEL) || mpcPeople->GetGaits()->IsHurried(uiWho) ||
		(HashMix32(uiWho * 173u + mpcPeople->GetDay()) % 100 >= SNACK_CHANCE))
	{
		return;
	}
	uiOffer = FindStall(uiWho, SNACK_FAR);
	if ((uiOffer != ITEM_NONE) && mpcPeople->MayTake(uiWho, uiOffer))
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
void CCityMeals::LookByStall(uint16 uiWho, uint16 uiStall, CChooser* pcChooser)
{
	uint16	uiToilet;

	mpcPeople->GetShops()->LookAtTask(pcChooser, uiStall, PTA_EatAtPost);
	if (mpcPeople->GetUrgency(uiWho, CN_Toilet) == 0)
	{
		return;
	}
	uiToilet = mpcPeople->GetParts()->pcHomes->GetArea(uiStall)->uiToilet;
	if (uiToilet != BEHAVIOUR_NONE)
	{
		mpcPeople->GetShops()->LookAtTask(pcChooser, uiToilet, PTA_Toilet);
		return;
	}
	if (mpcPeople->GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE)
	{
		return;
	}
	mpcPeople->GetShops()->LookAtTask(pcChooser, mpcPeople->GetCreature(uiWho)->uiHome, PTA_Toilet);
	if (mpcPeople->GetHomeArea(uiWho)->uiShared != BEHAVIOUR_NONE)
	{
		mpcPeople->GetShops()->LookAtTask(pcChooser, mpcPeople->GetHomeArea(uiWho)->uiShared, PTA_Toilet);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to where they are that nobody's at.  ITEM_NONE if that's far, or a long way round.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityMeals::FindStreetMachine(uint16 uiWho)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;

	uiSpot = mpcPeople->GetOutdoors()->FindSpot(uiWho, PTA_EatFromMachine, GetPlaceCell(mpcPeople->GetPlace(uiWho)), -1, MACHINE_FAR);
	if (uiSpot == HOME_SPOTS_NONE)
	{
		return ITEM_NONE;
	}
	psSpot = mpcPeople->GetSpot(uiSpot);
	if (psSpot->uiOffer == mpcPeople->GetSteps()->Get(uiWho)->sWant.uiOffer)
	{
		return psSpot->uiOffer;
	}
	return mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiWho)), GetPlaceCell(psSpot->sPlace), MACHINE_FAR) ? psSpot->uiOffer : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// In their larder, or in a machine of the building's that isn't taken or sold out.  Not for somebody who's at work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityMeals::HasFoodAtHome(uint16 uiWho)
{
	uint32	uiSpot;
	uint16	uiShared;

	if ((mpcPeople->GetWorkArea(uiWho) != BEHAVIOUR_NONE) || (mpcPeople->GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE))
	{
		return false;
	}
	uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(mpcPeople->GetCreature(uiWho)->uiHome, PTA_EatAtHome);
	if ((uiSpot != HOME_SPOTS_NONE) && mpcPeople->GetOffers()->IsOn(mpcPeople->GetSpot(uiSpot)->uiOffer, mpcPeople->GetItems()) && mpcPeople->GetOffers()->CanTake(mpcPeople->GetSpot(uiSpot)->uiOffer, uiWho, mpcPeople->GetNow()))
	{
		return true;
	}
	uiShared = mpcPeople->GetHomeArea(uiWho)->uiShared;
	if (uiShared == BEHAVIOUR_NONE)
	{
		return false;
	}
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiShared, PTA_EatFromMachine); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiShared, PTA_EatFromMachine, uiSpot))
	{
		if (mpcPeople->GetOffers()->IsOn(mpcPeople->GetSpot(uiSpot)->uiOffer, mpcPeople->GetItems()) && mpcPeople->GetOffers()->CanTake(mpcPeople->GetSpot(uiSpot)->uiOffer, uiWho, mpcPeople->GetNow()))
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
void CCityMeals::FindSupper(uint16 uiWho, SWant* psWant)
{
	if ((psWant->uiTask == PTA_GoToBed) && (mpcPeople->GetCreature(uiWho)->uiAge != CAG_Baby) && (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] <= SUPPER_LEVEL) && !mpcPeople->GetFoodOrders()->IsWaitingIn(uiWho) && !mpcPeople->IsAsleep(uiWho) && mpcPeople->IsHome(uiWho))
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
void CCityMeals::FindBreakfast(uint16 uiWho, SWant* psWant)
{
	if ((psWant->sReason.uiLevel == BL_Duty) && (IsWorkTask(psWant->uiTask) || (psWant->uiTask == PTA_DressForPost)) && mpcPeople->IsHome(uiWho) && (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] <= BREAKFAST_LEVEL))
	{
		EatFirst(uiWho, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How long they take over breakfast and the toilet before they set off, for whoever will want them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityMeals::GetMinutesFirst(uint16 uiWho)
{
	bool	bBreakfast;

	bBreakfast = mpcPeople->IsHome(uiWho) && (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] <= BREAKFAST_LEVEL) && HasFoodAtHome(uiWho);
	return (uint16)((bBreakfast ? BREAKFAST_MINUTES : 0) + (GoesFirst(uiWho) ? TOILET_MINUTES : 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they go to the toilet at home before they set off for work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityMeals::GoesFirst(uint16 uiWho)
{
	uint16	uiPost;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	if ((uiPost == BEHAVIOUR_NONE) || (mpcPeople->GetWork()->Get(uiPost)->uiWorkplace == POST_NO_WORKPLACE) || (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Toilet] >= TOILET_LEVEL) || !mpcPeople->IsHome(uiWho))
	{
		return false;
	}
	return mpcPeople->GetParts()->pcHomes->IsStall(mpcPeople->GetWork()->Get(uiPost)->uiWorkplace) || (mpcPeople->GetWork()->CPersonWork::GetWayToPost(uiWho) >= TOILET_FAR);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever there is to eat near by, in place of psWant and as strong a want.
//
//////////////////////////////////////////////////////////////////////////
void CCityMeals::EatFirst(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint8	auiUrgencies[CN_Num];
	uint8	uiStrength;

	memset(auiUrgencies, 0, sizeof(auiUrgencies));
	auiUrgencies[CN_Hunger] = SUPPER_URGENCY;
	if (!mpcPeople->ChooseAround(uiWho, auiUrgencies, &sWant) || (sWant.uiOffer == ITEM_NONE) || (mpcPeople->GetDistance(uiWho, mpcPeople->GetPlace(uiWho), mpcPeople->GetOffers()->Get(sWant.uiOffer)->sPlace) > SUPPER_FAR))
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
void CCityMeals::FindToiletFirst(uint16 uiWho, SWant* psWant)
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
	if (!mpcPeople->ChooseAround(uiWho, auiUrgencies, &sWant) || (sWant.uiOffer == ITEM_NONE) || (mpcPeople->GetDistance(uiWho, mpcPeople->GetPlace(uiWho), mpcPeople->GetOffers()->Get(sWant.uiOffer)->sPlace) > SUPPER_FAR))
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
bool CCityMeals::IsAtStall(uint16 uiWho)
{
	uint16	uiPost;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	return (uiPost != BEHAVIOUR_NONE) && (mpcPeople->GetWork()->Get(uiPost)->uiWorkplace != POST_NO_WORKPLACE) && mpcPeople->GetParts()->pcHomes->IsStall(mpcPeople->GetWork()->Get(uiPost)->uiWorkplace) && mpcPeople->GetWork()->IsAtPost(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who work at a stall, wait by a taxi or an ambulance to drive somebody, or drive a bus.
//
//////////////////////////////////////////////////////////////////////////
bool CCityMeals::IsHoldingOn(uint16 uiWho) { return IsAtStall(uiWho) || IsFareTask(mpcPeople->GetTaskOf(uiWho)) || (mpcPeople->GetTaskOf(uiWho) == PTA_DriveBus) || IsStationTask(mpcPeople->GetTaskOf(uiWho)); }

