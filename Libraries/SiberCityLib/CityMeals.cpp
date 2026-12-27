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
#include "ShopTables.h"


#define MEAL_FAR			40		//Minutes that somebody walks to eat, if there's anything nearer.
#define MACHINE_FAR			30		//Game cells on foot to a vending machine in the street.
#define SUPPER_LEVEL		90		//Hunger: whoever's no fuller than this has something before they go to bed,
#define SUPPER_FAR			15		//if it's no more minutes away.
#define SUPPER_URGENCY		200


//////////////////////////////////////////////////////////////////////////
//
// Shops that serve food and a vending machine in the street, those that aren't far.  One that is far only if there's nothing nearer and
// nothing at home: whoever's walked for two hours for a meal has had to give up on it, more often than not.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookForMeal(uint16 uiWho, CChooser* pcChooser)
{
	uint32	uiNearest;
	uint16	uiShop;
	uint16	uiLot;
	uint16	uiLeast;
	int32	i;

	uiLot = GetKnownLot(uiWho);
	uiNearest = ITEM_NONE;
	uiLeast = UINT16_MAX;
	for (i = 0; i < SHOPS_NEAR; i++)
	{
		uiShop = GetOpenShop(uiLot, SV_Eating, i);
		if (uiShop != BEHAVIOUR_NONE)
		{
			LookAtMeal(uiWho, pcChooser, FindOfferIn(uiWho, uiShop, SV_Eating, BEHAVIOUR_NONE), &uiNearest, &uiLeast);
		}
	}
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
	if (psSpot->uiOffer == mpSteps->Get(uiWho)->sWant.uiOffer)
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

	if (GetWorkArea(uiWho) != BEHAVIOUR_NONE)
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
	SWant	sWant;
	uint8	auiUrgencies[CN_Num];
	uint8	uiStrength;

	if ((psWant->uiTask != PTA_GoToBed) || (GetCreature(uiWho)->uiAge == CAG_Baby) || (GetCreature(uiWho)->auiLevels[CN_Hunger] > SUPPER_LEVEL) || IsAsleep(uiWho) || !IsHome(uiWho))
	{
		return;
	}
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

