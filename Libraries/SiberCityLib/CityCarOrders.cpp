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
// What a family has stolen for it: cars that are painted again and sold, vans for what's in them, and ornaments for its boss's home.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityPlaces.h"
#include "Valuables.h"
#include "VehicleColours.h"


#define WORKSHOP_FAR		80			//Game cells from their workshop that a car's left for it.
#define PAINTED_AFTER		(16 * 60)	//Minutes from when it's missed until it's another colour.
#define PAINTS				100			//What PickVehicleColour picks from.
#define VAN_LEAST			700			//What's in one, sold on.
#define VAN_MOST			2200
#define BROUGHT_PART		3			//One part in this of what an ornament's worth is paid to whoever brings it.


//////////////////////////////////////////////////////////////////////////
//
// Where one of a family's people takes a car that they've stolen: near the workshop that the family has.  BEHAVIOUR_NONE for anybody else.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindWorkshopPlace(uint16 uiWho, uint16 uiVehicle)
{
	SFamily*	psFamily;
	uint16		uiTo;

	psFamily = (GetGangs()->GetOf(uiWho) != GANG_NONE) ? mcFamilies.FindFamilyOf(uiWho) : NULL;
	if ((psFamily == NULL) || (psFamily->uiWorkshop == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	uiTo = mcVehicles.FindPlaceFor(uiVehicle, GetAreaCell(psFamily->uiWorkshop), WORKSHOP_FAR, false);
	return ((uiTo != BEHAVIOUR_NONE) && (mcDrives.GetWays()->GetRoutes()->GetTicks(mcVehicles.Get(uiVehicle)->uiPlace, uiTo) != INT32_MAX)) ? uiTo : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Who'd miss it: the first of a household, or whoever's work it is to drive it.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetWhoseCar(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiWho;
	int32			i;

	psVehicle = mcVehicles.Get(uiVehicle);
	if (psVehicle->uiOwnerKind == VO_Household)
	{
		return mpHouseholds->Get(psVehicle->uiOwner)->uiFirst;
	}
	uiWho = BEHAVIOUR_NONE;
	for (i = 0; (i < VEHICLE_SHIFTS) && (psVehicle->uiOwnerKind == VO_Work) && (uiWho == BEHAVIOUR_NONE); i++)
	{
		uiWho = (psVehicle->auiPosts[i] != BEHAVIOUR_NONE) ? GetWork()->Get(psVehicle->auiPosts[i])->uiWho : (uint16)BEHAVIOUR_NONE;
	}
	return uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// A firm's van that stands somewhere with nobody in it.  Only a family has any use for what's in one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsVanToSteal(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;

	psVehicle = mcVehicles.Get(uiVehicle);
	return (psVehicle->uiOwnerKind == VO_Work) && (psVehicle->uiKind == VK_Van) && (psVehicle->uiOwner != BEHAVIOUR_NONE) && (psVehicle->uiOwnPlace != BEHAVIOUR_NONE) && (GetWhoseCar(uiVehicle) != BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// What was in it goes to the gang of whoever took it, and whoever's it was has lost that.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::EmptyVan(SStolenCar* psCar)
{
	int32	iWorth;

	iWorth = Random(VAN_LEAST, VAN_MOST);
	GetGangs()->Get((uint8)psCar->uiGang)->iMoney += iWorth;
	mcMoney.PayPlace(this, mcVehicles.Get(psCar->uiVehicle)->uiOwner, -iWorth);
	mcVehicles.Get(psCar->uiVehicle)->uiCargo = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// One that's been at the workshop for long enough is another colour, and a dealer has it by the morning.  Whoever's it was doesn't see it again.
// False if there's no room for it yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::SellPainted(SStolenCar* psCar)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiDealer;
	uint16			uiPlace;
	int32			iPrice;
	size			ui;

	if ((uint16)(muiNow - psCar->uiSince) < PAINTED_AFTER)
	{
		return false;
	}
	psVehicle = mcVehicles.Get(psCar->uiVehicle);
	for (ui = 0; ui < mcVehicles.GetSales()->NumSales(); ui++)
	{
		uiDealer = mcVehicles.GetSales()->Get(ui)->uiDealer;
		uiPlace = mcVehicles.GetSales()->FindPlace(uiDealer, psVehicle->uiKind);
		if (uiPlace == BEHAVIOUR_NONE)
		{
			continue;
		}
		psVehicle->uiColour = PickVehicleColour(psVehicle->uiKind, (int32)(HashMix32(psCar->uiVehicle * 7919u + muiDay) % PAINTS));
		mcCars.Tow(psCar->uiVehicle, uiPlace);
		mcVehicles.SetOwner(psCar->uiVehicle, VO_Dealer, uiDealer);
		iPrice = mcVehicles.GetSales()->GetAsked(psVehicle->uiKind, uiPlace) >> 1;
		mcMoney.PayPlace(this, uiDealer, -iPrice);
		GetGangs()->Get((uint8)psCar->uiGang)->iMoney += iPrice;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// By night.  An ornament that one of a family's people has stolen and got home ends up at its boss's, who pays them something for it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::BringOrnaments(void)
{
	SStolenThing*	psStolen;
	SFamily*		psFamily;
	uint32			uiItem;
	uint16			uiBoss;
	uint16			uiHousehold;
	uint16			uiPaid;
	uint16			uiBy;
	size			ui;

	for (ui = GetStealing()->Num(); ui > 0; ui--)
	{
		psStolen = GetStealing()->Get(ui - 1);
		uiItem = psStolen->uiItem;
		uiBy = psStolen->uiBy;
		if ((uiBy == BEHAVIOUR_NONE) || !mpItems->IsItem(uiItem) || !IsOrnament(mpItems->GetState(uiItem)) || !GetStealing()->IsAtHomeOf(uiItem, uiBy))
		{
			continue;
		}
		psFamily = (GetGangs()->GetOf(uiBy) != GANG_NONE) ? mcFamilies.FindFamilyOf(uiBy) : NULL;
		uiBoss = (psFamily != NULL) ? GetGangs()->Get(psFamily->uiGang)->uiLeader : (uint16)BEHAVIOUR_NONE;
		uiHousehold = (uiBoss != BEHAVIOUR_NONE) ? GetPerson(uiBoss)->uiHousehold : (uint16)BEHAVIOUR_NONE;
		if ((uiHousehold == BEHAVIOUR_NONE) || (uiHousehold == GetPerson(uiBy)->uiHousehold) || (mpHouseholds->Get(uiHousehold)->uiThings == ITEM_NONE) || !mpItems->PutIn(uiItem, mpHouseholds->Get(uiHousehold)->uiThings))
		{
			continue;
		}
		mpItems->SetOwner(uiItem, uiBoss);
		GetStealing()->Drop(uiItem);
		uiPaid = (uint16)(GetBelongings()->GetWorth(uiItem) / BROUGHT_PART);
		EarnCash(uiBy, uiPaid, MW_Person);
		GetGangs()->Get(psFamily->uiGang)->iMoney -= uiPaid;
		GetBelongings()->Changed(uiHousehold);
		GetBelongings()->Changed(GetPerson(uiBy)->uiHousehold);
	}
}
