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
#include "PersonClothes.h"
#include "CityTraffic.h"


#define NAMES_A_CITY	0xfff0	//How many family names newcomers' are picked from, by number.
#define CAR_WANTED_FAR	200		//Game cells from a home that nobody lives in any more, that somebody has its car from.


//////////////////////////////////////////////////////////////////////////
//
// What only the city knows about them: whom they were to meet, who asked them along and whom they'd asked.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ForgetPlans(uint16 uiWho)
{
	uint16	uiOther;

	GetAppointment(uiWho)->Init();
	GetInvite(uiWho)->Init();
	for (uiOther = 0; uiOther < NumWhos(); uiOther++)
	{
		if (GetAppointment(uiOther)->uiWith == uiWho)
		{
			GetAppointment(uiOther)->Init();
		}
		if ((GetInvite(uiOther)->uiTask != BEHAVIOUR_NONE) && (GetInvite(uiOther)->uiBy == uiWho))
		{
			GetInvite(uiOther)->Init();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they owned by themselves is uiHeir's, or for BEHAVIOUR_NONE goes as it does when a business fails: a shop's shut until somebody takes
// it, and a building's the city's.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::HasLeft(uint16 uiWho, uint16 uiHeir)
{
	uint16	ui;

	ForgetPlans(uiWho);
	mcCodes.Forget(uiWho);
	LosePost(uiWho);		//So that whoever has their shop can stand behind its counter.
	for (ui = 0; ui < msParts.pcHomes->NumAreas(); ui++)
	{
		if (IsSameOwner(mcOwners.GetOfArea(ui), MakeOwner(OW_Person, uiWho)))
		{
			LeavePlace(ui, uiHeir);
		}
	}
	for (ui = 0; ui < mcOwners.NumLots(); ui++)
	{
		if (IsSameOwner(mcOwners.GetOfLot(ui), MakeOwner(OW_Person, uiWho)))
		{
			mcOwners.SetOfLot(ui, (uiHeir != BEHAVIOUR_NONE) ? MakeOwner(OW_Person, uiHeir) : MakeOwner(OW_City));
		}
	}
	for (ui = mcOwners.FindCorporationOf(uiWho); ui != CORPORATION_NONE; ui = mcOwners.FindCorporationOf(uiWho))
	{
		if (!LeaveCorporation(ui, uiWho, uiHeir))
		{
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A home, a firm or a shop.  Whoever has it now works there if they'd no work.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LeavePlace(uint16 uiArea, uint16 uiHeir)
{
	uint16	uiPost;

	if (uiHeir == BEHAVIOUR_NONE)
	{
		if (mcMoney.GetPlace(uiArea) != NULL)
		{
			ShutPlace(uiArea);
			return;
		}
		mcOwners.SetOfArea(uiArea, MakeOwner(OW_Lot));
		return;
	}
	mcOwners.SetOfArea(uiArea, MakeOwner(OW_Person, uiHeir));
	uiPost = BEHAVIOUR_NONE;
	if ((GetPerson(uiHeir)->uiPost == BEHAVIOUR_NONE) && (GetCreature(uiHeir)->uiAge == CAG_Grown) && (GetCreature(uiHeir)->uiLife == CLF_Well))
	{
		uiPost = FindPostOfOwner(uiArea);
	}
	if (uiPost != BEHAVIOUR_NONE)
	{
		GivePost(uiHeir, uiPost);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With nobody to have it it's sold to another, or if it's the last there is, somebody else with money has it.  False if there's nobody at all.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::LeaveCorporation(uint16 uiCorporation, uint16 uiWho, uint16 uiHeir)
{
	if (uiHeir == BEHAVIOUR_NONE)
	{
		SellCorporation(uiCorporation);
		if (mcOwners.GetCorporation(uiCorporation)->uiFailed != 0)
		{
			return true;
		}
		uiHeir = mcOwners.FindNextOwner(this, uiWho);
	}
	mcOwners.GetCorporation(uiCorporation)->uiOwner = uiHeir;
	return uiHeir != BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// uiInto has their car, or for BEHAVIOUR_NONE a dealer does who has room for it, or else somebody near who has none.  What was lent to them
// goes back.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::HouseholdEmptied(uint16 uiHousehold, uint16 uiInto)
{
	uint16	uiVehicle;

	for (uiVehicle = 0; (uiInto == BEHAVIOUR_NONE) && (uiVehicle < mcVehicles.NumVehicles()); uiVehicle++)
	{
		if ((mcVehicles.Get(uiVehicle)->uiOwnerKind == VO_Household) && (mcVehicles.Get(uiVehicle)->uiOwner == uiHousehold))
		{
			SellCarLeft(uiVehicle, uiHousehold);
		}
	}
	mcVehicles.Give(uiHousehold, uiInto);
}


//////////////////////////////////////////////////////////////////////////
//
// A taxi's nothing that a dealer has.  With nobody to have it it's left where it is, and is the city's.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SellCarLeft(uint16 uiVehicle, uint16 uiHousehold)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiPlace;
	uint16			uiDealer;
	uint16			uiNext;
	size			ui;

	psVehicle = mcVehicles.Get(uiVehicle);
	for (ui = 0; (ui < mcVehicles.NumSales()) && !mcVehicles.IsTaxi(psVehicle) && (mcDrives.GetState(uiVehicle) == DR_None); ui++)
	{
		uiDealer = mcVehicles.GetSale(ui)->uiDealer;
		uiPlace = mcVehicles.FindPlaceToSell(uiDealer);
		if (uiPlace != BEHAVIOUR_NONE)
		{
			mcVehicles.SetOwner(uiVehicle, VO_Dealer, uiDealer);
			mcVehicles.MoveTo(uiVehicle, uiPlace);
			return;
		}
	}
	uiNext = FindCarless(uiHousehold);
	if (uiNext != BEHAVIOUR_NONE)
	{
		mcVehicles.SetOwner(uiVehicle, VO_Household, uiNext);
		return;
	}
	mcVehicles.SetOwner(uiVehicle, VO_City, BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// The household nearest another that has no car, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindCarless(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SInt32Vec2	sFrom;
	uint16		uiBest;
	uint16		ui;
	int32		iNearest;
	int32		iFar;

	sFrom = GetDwellingCell(mpHouseholds->Get(uiHousehold)->uiDwelling);
	uiBest = BEHAVIOUR_NONE;
	iNearest = CAR_WANTED_FAR;
	for (ui = 0; ui < mpHouseholds->NumHouseholds(); ui++)
	{
		psHousehold = mpHouseholds->Get(ui);
		if ((ui == uiHousehold) || (psHousehold->uiPeople == 0) || (psHousehold->uiDwelling == BEHAVIOUR_NONE) || (mcVehicles.GetOf(ui) != BEHAVIOUR_NONE))
		{
			continue;
		}
		iFar = GetCellsApart(sFrom, GetDwellingCell(psHousehold->uiDwelling));
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Their clothes go with them, and they're nowhere that anybody could come to.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::HasGone(uint16 uiWho)
{
	EmptyHolder(GetPerson(uiWho)->uiWardrobe);
	EmptyHolder(GetPerson(uiWho)->uiWorn);
	*mauiBeds.Get(uiWho) = HOME_SPOTS_NONE;
	masNow.Get(uiWho)->Init();
	SetPlace(uiWho, MakeCellPlace(GetPlaceCell(GetPlace(uiWho)), CITY_PLACE_INSIDE));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::EmptyHolder(uint32 uiHolder)
{
	uint32	uiItem;

	for (uiItem = (uiHolder != ITEM_NONE) ? mpItems->GetFirstHeld(uiHolder) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = mpItems->GetFirstHeld(uiHolder))
	{
		mpItems->Remove(uiItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they were called, as somebody else has their number before long.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::NameDead(uint16 uiWho, SDead* psDead)
{
	psDead->uiGiven = GetGiven(uiWho);
	psDead->uiFamily = GetNamed(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// The number that their given name and their look come from.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::GetGiven(uint16 uiWho) { return *mauiGiven.Get(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// A name that nobody's had before, a look of their own, and clothes to go with it.  Those who come together have one family name, and of two
// who are grown one's nearly always a woman and the other a man.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::HasCome(uint16 uiWho, uint16 uiFirst)
{
	SPerson*	psPerson;
	SPersonWear	sWear;
	SPlace		sNowhere;
	EPersonAge	eAge;
	uint32		uiChance;
	bool		bWoman;

	psPerson = GetPerson(uiWho);
	*mauiGiven.Get(uiWho) += (uint32)NumWhos();
	uiChance = HashMix32(muiSeed * 7919 + GetGiven(uiWho));
	*mauiNamed.Get(uiWho) = (uiWho == uiFirst) ? (uint16)(HashMix32(uiChance) % NAMES_A_CITY) : GetNamed(uiFirst);
	eAge = GetAgeOfWear(GetCreature(uiWho)->uiAge);
	bWoman = (uiChance & 0x100) != 0;
	if ((uiWho != uiFirst) && (GetCreature(uiWho)->uiAge >= CAG_Grown) && !LikesOwnSex(uiWho))
	{
		bWoman = GetLook(uiFirst)->uiBuild != PB_Woman;
	}
	psPerson->uiColour = (uint8)(uiChance / 7 % PERSON_LIGHTS);
	MakePersonWear(&sWear, uiChance, eAge, bWoman);
	sWear.uiLight = psPerson->uiColour;
	*masLooks.Get(uiWho) = sWear;
	*mauiBeds.Get(uiWho) = HOME_SPOTS_NONE;
	if (GetCreature(uiWho)->uiAge == CAG_Baby)
	{
		return;
	}
	if (psPerson->uiWardrobe == ITEM_NONE)
	{
		sNowhere.Init(0, 0);
		psPerson->uiWardrobe = mpItems->AddHolder(sNowhere, HOLDER_WARDROBE, CLOTHES_ROOM);
		psPerson->uiWorn = mpItems->AddHolder(sNowhere, HOLDER_WORN, PS_Max);
	}
	FillWardrobe(&mpItems, psPerson->uiWardrobe, &sWear, GetGiven(uiWho), eAge, PDR_Street);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest platform's stairs, where the trains to other cities stop too.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindStation(uint16 uiWho, SPlace* psDest)
{
	CCityRides*	pcRides;
	SRideStop*	psStop;
	SInt32Vec2	sFrom;
	uint16		ui;
	uint8		uiFoot;
	int32		iNearest;
	int32		iFar;

	pcRides = msParts.pcRoutes->GetRides();
	if (pcRides == NULL)
	{
		return false;
	}
	sFrom = GetPlaceCell(GetPlace(uiWho));
	iNearest = INT32_MAX;
	for (ui = 0; ui < pcRides->NumStops(); ui++)
	{
		psStop = pcRides->GetStop(ui);
		for (uiFoot = 0; (psStop->uiPlatform != 0) && (uiFoot < psStop->uiFeet); uiFoot++)
		{
			iFar = GetCellsApart(sFrom, psStop->asFeet[uiFoot]);
			if (iFar < iNearest)
			{
				iNearest = iFar;
				*psDest = GetStreetPlace(psStop->asFeet[uiFoot]);
			}
		}
	}
	return iNearest != INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// By its door, where whatever nobody has a use for is put out.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindOutside(uint16 uiDwelling, SPlace* psDest)
{
	uint16	uiHome;
	uint16	uiDoor;

	uiHome = GetArea(uiDwelling)->uiHome;
	uiDoor = (uiHome != CITY_NONE) ? msParts.pcWays->GetRoomWay(msParts.pcCity->mcRooms.GetHome(uiHome)->uiFirstRoom)->uiDoor : (uint16)CITY_NONE;
	*psDest = GetStreetPlace((uiDoor != CITY_NONE) ? msParts.pcWays->GetDoor(uiDoor)->sOutside : GetDwellingCell(uiDwelling));
	return true;
}
