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
#include "City.h"
#include "ShopTables.h"


#define SHELF_ROOM			40		//How many things a shop can have.
#define SHELF_IN_PAWNSHOP	10		//How many it has when it's been filled up.
#define SHELF_IN_REPAIRS	14
#define SHELF_IN_MARKET		24
#define SHELF_IN_TOYSHOP	20
#define SHELF_TRIES			6		//For each that's wanting.
#define SHELF_DEAR			1000	//Of what's worth more than this,
#define SHELF_DEAR_1_IN		8		//few are to be had.
#define FILLED_DAY			2		//Of the week,
#define FILLED_MINUTE		(6 * 60 + 30)
#define SHOWN_MINUTE		(4 * 60)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::Init(CPersonWorld* pcWorld)
{
	CPersonBelongings::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
	mauiShelves.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::Kill(void)
{
	mauiShelves.Kill();
	mpcPeople = NULL;
	CPersonBelongings::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBelongings::GetTerms(uint8 uiThing, SThingTerms* psDest)
{
	const SValuable*	psValuable;

	psValuable = GetValuable(uiThing);
	if (psValuable == NULL)
	{
		return false;
	}
	psDest->uiWorth = psValuable->uiWorth;
	psDest->uiSize = psValuable->uiSize;
	psDest->bOwn = psValuable->bOwn;
	psDest->uiWeapon = psValuable->uiWeapon;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBelongings::IsFor(uint16 uiWho, uint8 uiThing)
{
	const SValuable*	psValuable;

	psValuable = GetValuable(uiThing);
	if (psValuable->uiWeapon != WE_None)
	{
		return mpcPeople->HasHome(uiWho) && mpcPeople->GetWeapons()->IsFor(uiWho, uiThing);
	}
	if (IsToy(uiThing) && (!mpcPeople->HasHome(uiWho) || !mpcPeople->GetChildren()->IsChildIn(mpcPeople->GetPerson(uiWho)->uiHousehold)))
	{
		return false;
	}
	return mpcPeople->HasHome(uiWho) && (mpcPeople->GetHouseholds()->GetDwelling(mpcPeople->GetHouseholdOf(uiWho)->uiDwelling)->uiRung >= psValuable->uiRung) && IsLikedBy(uiThing, psValuable->bOwn ? uiWho : mpcPeople->GetPerson(uiWho)->uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBelongings::FindShelf(SPlace sPlace)
{
	uint16	uiShop;

	uiShop = mpcPeople->GetParts()->pcHomes->GetAreaAt(sPlace);
	return (uiShop != BEHAVIOUR_NONE) ? *mauiShelves.Get(uiShop) : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The room shows it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::Changed(uint16 uiHousehold)
{
	uint16	uiDwelling;

	uiDwelling = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling;
	if (uiDwelling != BEHAVIOUR_NONE)
	{
		mpcPeople->GetHomeThings()->Show(uiDwelling, Get(uiHousehold), mpcPeople->GetBrokenThings()->GetBrokenIn(uiHousehold));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The room shows that too.  A household may have had none.
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::HomeLeft(uint16 uiDwelling)
{
	if (uiDwelling != BEHAVIOUR_NONE)
	{
		mpcPeople->GetHomeThings()->Show(uiDwelling, 0, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every home, those that nobody lives in any more too, what's broken in the works, and counters that have been smashed.
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::Show(void)
{
	uint16	uiHousehold;
	uint16	ui;
	size	uiBroken;

	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumDwellings(); ui++)
	{
		uiHousehold = mpcPeople->GetHouseholds()->GetDwelling(ui)->uiHousehold;
		mpcPeople->GetHomeThings()->Show(ui, (uiHousehold != BEHAVIOUR_NONE) ? Get(uiHousehold) : (uint64)0, (uiHousehold != BEHAVIOUR_NONE) ? mpcPeople->GetBrokenThings()->GetBrokenIn(uiHousehold) : (uint64)0);
	}
	for (uiBroken = 0; uiBroken < mpcPeople->GetBrokenThings()->NumBroken(); uiBroken++)
	{
		if (mpcPeople->GetBrokenThings()->GetBroken(uiBroken)->uiItem == ITEM_NONE)
		{
			mpcPeople->GetHomeThings()->ShowMachine((size)mpcPeople->GetBrokenThings()->GetBroken(uiBroken)->uiMachine, true);
		}
	}
	mpcPeople->GetProtection()->ShowSmashed();
	ShowBins();
}


//////////////////////////////////////////////////////////////////////////
//
// A home's bin stands full once there's enough in it for somebody to want to take it out, till they do.
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::ShowBins(void)
{
	uint32	uiBin;
	uint16	uiHousehold;
	uint16	ui;

	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumDwellings(); ui++)
	{
		uiHousehold = mpcPeople->GetHouseholds()->GetDwelling(ui)->uiHousehold;
		uiBin = (uiHousehold != BEHAVIOUR_NONE) ? mpcPeople->GetHouseholds()->Get(uiHousehold)->uiBin : ITEM_NONE;
		mpcPeople->GetHomeThings()->ShowBins(ui, (uiBin != ITEM_NONE) && (mpcPeople->CountHeld(uiBin, PIT_Rubbish) >= BIN_FULL));
	}
}
bool CCityBelongings::IsBroken(uint32 uiItem) { return mpcPeople->GetBrokenThings()->IsBroken(uiItem); }
bool CCityBelongings::Mend(uint16 uiWho) { return mpcPeople->GetBrokenThings()->Mend(uiWho); }
bool CCityBelongings::MayGetHome(uint16 uiWho, uint8 uiThing, uint8 uiSize) { return mpcPeople->GetSent()->MayGetHome(uiWho, uiThing); }
bool CCityBelongings::TakeHome(uint16 uiWho, uint32 uiItem) { return mpcPeople->GetSent()->TakeHome(uiWho, uiItem); }


//////////////////////////////////////////////////////////////////////////
//
// What a shop sells of what people keep, a bit for each SOLD_...
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBelongings::GetSoldAt(uint16 uiShop)
{
	SHomeArea*	psArea;
	SCityHome*	psHome;
	uint8		uiSold;
	size		ui;

	psArea = mpcPeople->GetArea(uiShop);
	if ((psArea->uiArea != HA_Shop) || (psArea->uiHome == CITY_NONE) || ((psArea->uiServices & ((uint32)1 << SV_Goods)) == 0))
	{
		return 0;
	}
	uiSold = 0;
	psHome = mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(psArea->uiHome);
	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		uiSold |= GetSoldIn(mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(ui)->uiKind);
	}
	return uiSold;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a shop's of a kind that sells something they'd have, or that whoever they want a present for would.  Whoever only visits the city
// looks in any.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBelongings::MayHaveFor(uint16 uiWho, uint16 uiShop)
{
	uint64	uiHas;
	uint16	uiHousehold;
	uint16	uiFor;
	uint8	uiSold;
	uint8	uiThing;
	int32	iMost;

	uiHousehold = mpcPeople->GetPerson(uiWho)->uiHousehold;
	if ((uiHousehold == BEHAVIOUR_NONE) || !mpcPeople->HasHome(uiWho))
	{
		return true;
	}
	uiSold = GetSoldAt(uiShop);
	uiSold |= (((uiSold & SOLD_PAWN) != 0) && mpcPeople->GetCrimes()->IsFence(uiShop)) ? SOLD_CROOKED : 0;
	uiFor = mpcPeople->GetLending()->FindGiftFor(uiWho);
	iMost = GetToSpend(uiHousehold, uiFor != BEHAVIOUR_NONE);
	uiFor = (uiFor != BEHAVIOUR_NONE) ? uiFor : uiWho;
	uiHousehold = mpcPeople->GetPerson(uiFor)->uiHousehold;
	uiHas = GetOf(uiHousehold, ITEM_NO_OWNER) | GetOf(uiHousehold, uiFor);
	for (uiThing = 0; uiThing < VA_Num; uiThing++)
	{
		if (((GetValuable(uiThing)->uiSold & uiSold) != 0) && IsWanted(uiFor, uiThing, uiHas, iMost))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each shop's, by where they are, and each police station's.
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::FindShelves(void)
{
	SItemHolder*	psHolder;
	uint32			ui;
	uint32			uiNone;
	uint16			uiShop;

	uiNone = ITEM_NONE;
	mauiShelves.ReInit();
	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		mauiShelves.Add(&uiNone);
	}
	for (ui = 0; ui < mpcPeople->GetItems()->NumHolders(); ui++)
	{
		psHolder = mpcPeople->GetItems()->GetHolder(ui);
		if (psHolder->uiKind == HOLDER_SHELF)
		{
			uiShop = mpcPeople->GetParts()->pcHomes->GetAreaAt(psHolder->sPlace);
			if (uiShop != BEHAVIOUR_NONE)
			{
				*mauiShelves.Get(uiShop) = ui;
			}
		}
	}
	mpcPeople->GetLosing()->FindHolders();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::AddShelves(void)
{
	uint32	uiSpot;
	uint16	ui;

	for (ui = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		uiSpot = (GetSoldAt(ui) != 0) ? mpcPeople->GetParts()->pcHomes->FindTaskSpot(ui, PTA_BuyThing) : HOME_SPOTS_NONE;
		if (uiSpot != HOME_SPOTS_NONE)
		{
			mpcPeople->GetItems()->AddHolder(mpcPeople->GetSpot(uiSpot)->sPlace, HOLDER_SHELF, SHELF_ROOM);
		}
	}
	mpcPeople->GetLosing()->AddLostProperty();
	FindShelves();
}


//////////////////////////////////////////////////////////////////////////
//
// What's been sold since is made up with others, whatever there is: in every shop, or in those that have only a few left.
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::FillShelves(bool bShortOnly)
{
	uint16	ui;

	for (ui = 0; ui < mauiShelves.NumElements(); ui++)
	{
		if ((*mauiShelves.Get(ui) != ITEM_NONE) && (!bShortOnly || mpcPeople->GetRounds()->IsShortOfThings((uint16)ui)))
		{
			FillShelf(*mauiShelves.Get(ui), GetSoldAt(ui));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::FillShelf(uint32 uiShelf, uint8 uiSold)
{
	const SValuable*	psValuable;
	uint8				uiThing;
	int32				iWanting;
	int32				iTries;

	iWanting = ((uiSold & SOLD_MARKET) != 0) ? SHELF_IN_MARKET : (((uiSold & SOLD_REPAIR) != 0) ? SHELF_IN_REPAIRS : SHELF_IN_PAWNSHOP);
	iWanting = ((uiSold & SOLD_TOYS) != 0) ? SHELF_IN_TOYSHOP : iWanting;
	iWanting -= mpcPeople->CountHeld(uiShelf, PIT_Valuable);
	for (iTries = iWanting * SHELF_TRIES; (iTries > 0) && (iWanting > 0); iTries--)
	{
		uiThing = (uint8)(((uiSold & SOLD_TOYS) != 0) ? mpcPeople->Random(VA_Ball, VA_Bonsai - 1) : mpcPeople->Random(0, VA_PaperFan - 1));
		psValuable = GetValuable(uiThing);
		if (((psValuable->uiSold & uiSold) != 0) && ((psValuable->uiWorth <= SHELF_DEAR) || (mpcPeople->Random(1, SHELF_DEAR_1_IN) == 1)))
		{
			mpcPeople->GetItems()->AddHeld(PIT_Valuable, uiThing, uiShelf);
			iWanting--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shops' shelves fill up once a week if nobody brings them anything.  Where there are drivers that's only for a shop that none of them
// got to in time, as there's nowhere to park near it.  What was somebody's who has moved out is gone from there by the morning.
//
//////////////////////////////////////////////////////////////////////////
void CCityBelongings::Pass(void)
{
	if ((mpcPeople->GetDay() % DAYS_IN_WEEK == FILLED_DAY) && (mpcPeople->GetMinuteOfDay() == FILLED_MINUTE))
	{
		FillShelves((mpcPeople->GetDrives()->GetWays() != NULL) && mpcPeople->GetVehicles()->HasDrivers());
		mpcPeople->GetWeapons()->StockShops();
		mpcPeople->GetSent()->BringAll();
	}
	if (mpcPeople->GetMinuteOfDay() == SHOWN_MINUTE)
	{
		Show();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what they'd watch, listen to or sit at is still there and works, where it's theirs and not a building's.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBelongings::HasForFun(SOffer* psOffer, uint32 uiOffer)
{
	SHomeArea*	psArea;
	uint64		uiAny;
	uint8		uiThing;

	psArea = mpcPeople->GetArea(psOffer->uiArea);
	if ((psArea->uiArea != HA_Dwelling) || IsSleepersKind(psArea->uiKind))
	{
		return true;
	}
	switch (psOffer->uiTask)
	{
	case PTA_Television:
		uiAny = ((uint64)1 << VA_Television) | ((uint64)1 << VA_BigTelevision);
		break;
	case PTA_Terminal:
		uiAny = (uint64)1 << VA_Computer;
		break;
	case PTA_Music:
		uiThing = FindValuableOf(mpcPeople->GetSpot(mpcPeople->GetParts()->pcHomes->GetSpotOfOffer(uiOffer))->uiProp);
		uiAny = (uiThing != VALUABLE_NONE) ? (uint64)1 << uiThing : ~(uint64)0;
		break;
	default:
		return true;
	}
	return (mpcPeople->GetHomeThings()->GetWorking(psOffer->uiArea) & uiAny) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBelongings::FindShelfOf(uint16 uiShop) { return *mauiShelves.Get(uiShop); }
