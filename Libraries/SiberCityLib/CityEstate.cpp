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
#define DEAD_BUILD_SHIFT	30	//Over the number of a dead person's given name is what build they were, and one: none's there for whoever died before it was.
#define DEAD_GIVEN_MASK	((1u << DEAD_BUILD_SHIFT) - 1)
#define CAR_WANTED_FAR	200		//Game cells from a home that nobody lives in any more, that somebody has its car from.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityEstate::Init(CPersonWorld* pcWorld)
{
	CPersonEstate::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
// What only the city knows about them: whom they were to meet, who asked them along and whom they'd asked.
//
//////////////////////////////////////////////////////////////////////////
void CCityEstate::ForgetPlans(uint16 uiWho)
{
	uint16	uiOther;

	mpcPeople->GetAppointments()->Get(uiWho)->Init();
	mpcPeople->GetInvites()->Get(uiWho)->Init();
	for (uiOther = 0; uiOther < mpcPeople->NumWhos(); uiOther++)
	{
		if (mpcPeople->GetAppointments()->Get(uiOther)->uiWith == uiWho)
		{
			mpcPeople->GetAppointments()->Get(uiOther)->Init();
		}
		if ((mpcPeople->GetInvites()->Get(uiOther)->uiTask != BEHAVIOUR_NONE) && (mpcPeople->GetInvites()->Get(uiOther)->uiBy == uiWho))
		{
			mpcPeople->GetInvites()->Get(uiOther)->Init();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they owned by themselves is uiHeir's, or for BEHAVIOUR_NONE goes as it does when a business fails: a shop's shut until somebody takes
// it, and a building's the city's.
//
//////////////////////////////////////////////////////////////////////////
void CCityEstate::HasLeft(uint16 uiWho, uint16 uiHeir)
{
	uint16	ui;

	ForgetPlans(uiWho);
	mpcPeople->GetCodes()->Forget(uiWho);
	mpcPeople->GetWork()->Lose(uiWho);		//So that whoever has their shop can stand behind its counter.
	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		if (IsSameOwner(mpcPeople->GetOwners()->GetOfArea(ui), MakeOwner(OW_Person, uiWho)))
		{
			LeavePlace(ui, uiHeir);
		}
	}
	for (ui = 0; ui < mpcPeople->GetOwners()->NumLots(); ui++)
	{
		if (IsSameOwner(mpcPeople->GetOwners()->GetOfLot(ui), MakeOwner(OW_Person, uiWho)))
		{
			mpcPeople->GetOwners()->SetOfLot(ui, (uiHeir != BEHAVIOUR_NONE) ? MakeOwner(OW_Person, uiHeir) : MakeOwner(OW_City));
		}
	}
	for (ui = mpcPeople->GetOwners()->FindCorporationOf(uiWho); ui != CORPORATION_NONE; ui = mpcPeople->GetOwners()->FindCorporationOf(uiWho))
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
void CCityEstate::LeavePlace(uint16 uiArea, uint16 uiHeir)
{
	uint16	uiPost;

	if (uiHeir == BEHAVIOUR_NONE)
	{
		if (mpcPeople->GetMoney()->GetPlace(uiArea) != NULL)
		{
			mpcPeople->GetBusinesses()->Shut(uiArea);
			return;
		}
		mpcPeople->GetOwners()->SetOfArea(uiArea, MakeOwner(OW_Lot));
		return;
	}
	mpcPeople->GetOwners()->SetOfArea(uiArea, MakeOwner(OW_Person, uiHeir));
	uiPost = BEHAVIOUR_NONE;
	if ((mpcPeople->GetPerson(uiHeir)->uiPost == BEHAVIOUR_NONE) && (mpcPeople->GetGangs()->GetOf(uiHeir) == GANG_NONE) && (mpcPeople->GetCreature(uiHeir)->uiAge == CAG_Grown) && mpcPeople->IsWell(uiHeir))
	{
		uiPost = mpcPeople->GetBusinesses()->FindPostOfOwner(uiArea);
	}
	if (uiPost != BEHAVIOUR_NONE)
	{
		mpcPeople->GetWork()->Give(uiHeir, uiPost);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With nobody to have it it's sold to another, or if it's the last there is, somebody else with money has it.  A boss's is whoever's who comes
// after them.  False if there's nobody at all.
//
//////////////////////////////////////////////////////////////////////////
bool CCityEstate::LeaveCorporation(uint16 uiCorporation, uint16 uiWho, uint16 uiHeir)
{
	uint16	uiBoss;

	uiBoss = mpcPeople->GetFamilies()->FindNextBoss(uiWho);
	uiHeir = (uiBoss != BEHAVIOUR_NONE) ? uiBoss : uiHeir;
	if (uiHeir == BEHAVIOUR_NONE)
	{
		mpcPeople->GetBusinesses()->SellCorporation(uiCorporation);
		if (mpcPeople->GetOwners()->GetCorporation(uiCorporation)->uiFailed != 0)
		{
			return true;
		}
		uiHeir = mpcPeople->GetOwners()->FindNextOwner(mpcPeople, uiWho);
	}
	mpcPeople->GetOwners()->GetCorporation(uiCorporation)->uiOwner = uiHeir;
	return uiHeir != BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// uiInto has their car, or for BEHAVIOUR_NONE a dealer does who has room for it, or else somebody near who has none.  What was lent to them
// goes back.
//
//////////////////////////////////////////////////////////////////////////
void CCityEstate::HouseholdEmptied(uint16 uiHousehold, uint16 uiInto)
{
	uint16	uiVehicle;

	for (uiVehicle = 0; (uiInto == BEHAVIOUR_NONE) && (uiVehicle < mpcPeople->GetVehicles()->NumVehicles()); uiVehicle++)
	{
		if ((mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwnerKind == VO_Household) && (mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwner == uiHousehold))
		{
			SellCarLeft(uiVehicle, uiHousehold);
		}
	}
	mpcPeople->GetVehicles()->Give(uiHousehold, uiInto);
}


//////////////////////////////////////////////////////////////////////////
//
// A taxi's nothing that a dealer has.  With nobody to have it it's left where it is, and is the city's.
//
//////////////////////////////////////////////////////////////////////////
void CCityEstate::SellCarLeft(uint16 uiVehicle, uint16 uiHousehold)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiPlace;
	uint16			uiDealer;
	uint16			uiNext;
	size			ui;

	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	for (ui = 0; (ui < mpcPeople->GetVehicles()->GetSales()->NumSales()) && !mpcPeople->GetVehicles()->IsTaxi(psVehicle) && (mpcPeople->GetDrives()->GetState(uiVehicle) == DR_None); ui++)
	{
		uiDealer = mpcPeople->GetVehicles()->GetSales()->Get(ui)->uiDealer;
		uiPlace = mpcPeople->GetVehicles()->GetSales()->FindPlace(uiDealer, psVehicle->uiKind);
		if (uiPlace != BEHAVIOUR_NONE)
		{
			mpcPeople->GetVehicles()->SetOwner(uiVehicle, VO_Dealer, uiDealer);
			mpcPeople->GetCars()->Tow(uiVehicle, uiPlace);
			return;
		}
	}
	uiNext = FindCarless(uiHousehold);
	if (uiNext != BEHAVIOUR_NONE)
	{
		mpcPeople->GetVehicles()->SetOwner(uiVehicle, VO_Household, uiNext);
		return;
	}
	mpcPeople->GetVehicles()->SetOwner(uiVehicle, VO_City, BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// The household nearest another that has no car, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityEstate::FindCarless(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SInt32Vec2	sFrom;
	uint16		uiBest;
	uint16		ui;
	int32		iNearest;
	int32		iFar;

	sFrom = mpcPeople->GetDwellingCell(mpcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling);
	uiBest = BEHAVIOUR_NONE;
	iNearest = CAR_WANTED_FAR;
	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		psHousehold = mpcPeople->GetHouseholds()->Get(ui);
		if ((ui == uiHousehold) || (psHousehold->uiPeople == 0) || (psHousehold->uiDwelling == BEHAVIOUR_NONE) || (mpcPeople->GetVehicles()->GetOf(ui) != BEHAVIOUR_NONE))
		{
			continue;
		}
		iFar = GetCellsApart(sFrom, mpcPeople->GetDwellingCell(psHousehold->uiDwelling));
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
void CCityEstate::HasGone(uint16 uiWho)
{
	EmptyHolder(mpcPeople->GetPerson(uiWho)->uiWardrobe);
	EmptyHolder(mpcPeople->GetPerson(uiWho)->uiWorn);
	mpcPeople->GetRecord(uiWho)->uiBed = HOME_SPOTS_NONE;
	mpcPeople->GetPersonNow(uiWho)->Init();
	mpcPeople->SetPlace(uiWho, MakeCellPlace(GetPlaceCell(mpcPeople->GetPlace(uiWho)), CITY_PLACE_INSIDE));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityEstate::EmptyHolder(uint32 uiHolder)
{
	uint32	uiItem;

	for (uiItem = (uiHolder != ITEM_NONE) ? mpcPeople->GetItems()->GetFirstHeld(uiHolder) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = mpcPeople->GetItems()->GetFirstHeld(uiHolder))
	{
		mpcPeople->GetItems()->Remove(uiItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they were called, as somebody else has their number before long.  A man's name isn't a woman's, so it's with what they were.
//
//////////////////////////////////////////////////////////////////////////
void CCityEstate::NameDead(uint16 uiWho, SDead* psDead)
{
	psDead->uiGiven = (GetGiven(uiWho) & DEAD_GIVEN_MASK) | ((uint32)(mpcPeople->GetLook(uiWho)->uiBuild + 1) << DEAD_BUILD_SHIFT);
	psDead->uiFamily = mpcPeople->GetNamed(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 GetGivenOfDead(const SDead* psDead) { return psDead->uiGiven & DEAD_GIVEN_MASK; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 GetBuildOfDead(const SDead* psDead)
{
	uint32	uiBuild;

	uiBuild = psDead->uiGiven >> DEAD_BUILD_SHIFT;
	return (uint8)((uiBuild == 0) ? PB_Max : uiBuild - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The number that their given name and their look come from.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityEstate::GetGiven(uint16 uiWho) { return mpcPeople->GetRecord(uiWho)->uiGiven; }


//////////////////////////////////////////////////////////////////////////
//
// A name that nobody's had before, a look of their own, and clothes to go with it.  Those who come together have one family name, and of two
// who are grown one's nearly always a woman and the other a man.
//
//////////////////////////////////////////////////////////////////////////
void CCityEstate::HasCome(uint16 uiWho, uint16 uiFirst)
{
	SPerson*	psPerson;
	SPersonWear	sWear;
	SPlace		sNowhere;
	EPersonAge	eAge;
	uint32		uiGiven;
	uint32		uiChance;
	bool		bWoman;

	psPerson = mpcPeople->GetPerson(uiWho);
	uiGiven = GetGiven(uiWho) + (uint32)mpcPeople->NumWhos();
	uiChance = HashMix32(mpcPeople->GetSeed() * 7919 + uiGiven);
	eAge = GetAgeOfWear(mpcPeople->GetCreature(uiWho)->uiAge);
	bWoman = (uiChance & 0x100) != 0;
	if ((uiWho != uiFirst) && (mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown) && !mpcPeople->LikesOwnSex(uiWho))
	{
		bWoman = mpcPeople->GetLook(uiFirst)->uiBuild != PB_Woman;
	}
	psPerson->uiColour = (uint8)(uiChance / 7 % PERSON_LIGHTS);
	MakePersonWear(&sWear, uiChance, eAge, bWoman);
	sWear.uiLight = psPerson->uiColour;
	mpcPeople->GetRecord(uiWho)->Init(uiGiven, (uiWho == uiFirst) ? (uint16)(HashMix32(uiChance) % NAMES_A_CITY) : mpcPeople->GetNamed(uiFirst), &sWear);
	if (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Baby)
	{
		return;
	}
	if (psPerson->uiWardrobe == ITEM_NONE)
	{
		sNowhere.Init(0, 0);
		psPerson->uiWardrobe = mpcPeople->GetItems()->AddHolder(sNowhere, HOLDER_WARDROBE, CLOTHES_ROOM);
		psPerson->uiWorn = mpcPeople->GetItems()->AddHolder(sNowhere, HOLDER_WORN, PS_Max);
	}
	FillWardrobe(mpcPeople->GetItems(), psPerson->uiWardrobe, &sWear, GetGiven(uiWho), eAge, PDR_Street);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest platform's stairs, where the trains to other cities stop too.  For whoever's here for the day by car it's where that is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityEstate::FindStation(uint16 uiWho, SPlace* psDest)
{
	SInt32Vec2	sFoot;

	if (mpcPeople->GetVisitors()->FindCarHome(uiWho, psDest))
	{
		return true;
	}
	if ((mpcPeople->GetParts()->pcRoutes == NULL) || (mpcPeople->GetParts()->pcRoutes->GetRides() == NULL) || (mpcPeople->GetParts()->pcRoutes->GetRides()->GetStops()->FindPlatformNear(GetPlaceCell(mpcPeople->GetPlace(uiWho)), &sFoot) == CITY_NONE))
	{
		return false;
	}
	*psDest = GetStreetPlace(sFoot);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By its door, where whatever nobody has a use for is put out.
//
//////////////////////////////////////////////////////////////////////////
bool CCityEstate::FindOutside(uint16 uiDwelling, SPlace* psDest)
{
	uint16	uiHome;
	uint16	uiDoor;

	uiHome = mpcPeople->GetArea(uiDwelling)->uiHome;
	uiDoor = (uiHome != CITY_NONE) ? mpcPeople->GetParts()->pcWays->GetDoors()->GetRoomWay(mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiHome)->uiFirstRoom)->uiDoor : (uint16)CITY_NONE;
	*psDest = GetStreetPlace((uiDoor != CITY_NONE) ? mpcPeople->GetParts()->pcWays->GetDoors()->Get(uiDoor)->sOutside : mpcPeople->GetDwellingCell(uiDwelling));
	return true;
}
