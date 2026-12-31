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
// What people send for to eat, from a shop or a stall that has a courier.  Whoever's hungry at home does, and so do some of those who could eat, there
// or at work, whom a courier with nothing else to bring goes to.  They pay when it comes: the shop its price, and the courier something on top.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityFoodOrders.h"
#include "Loads.h"
#include "CityPlaces.h"
#include "IndoorWays.h"
#include "HomeTables.h"
#include "ShopTables.h"


#define ORDER_CHANCE		80		//Of 100 hours that somebody's hungry in, how many they send for something in.
#define ORDER_KEEPS			60		//What a household has left once it has paid, at least.
#define ORDER_PEEKISH		205		//Hunger: whoever's no fuller than this could eat.
#define ORDER_LASTS			90		//Minutes until they give up on it, if nobody has set out with it yet,
#define ORDER_LONGEST		360		//or if somebody has.
#define ORDER_WARM			120		//And until they won't eat what has come.
#define ORDER_FAR			110		//Game cells from the shop, at most,
#define ORDER_NEAR			25		//and at least: they'd walk to anything nearer.
#define ORDER_ABOUT			20		//Game cells from home that whoever sent for it from there is still about, such as for a smoke.
#define ORDERS_A_ROUND		2		//That a shop sends one courier out with.
#define SENT_STRENGTH		120		//Of sitting down to it: they've paid for it, and it gets cold.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFoodOrders::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masOrders.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFoodOrders::Kill(void) { masOrders.Kill(); }
bool CCityFoodOrders::Write(CFileWriter* pcFile) { return masOrders.Write(pcFile); }
bool CCityFoodOrders::Read(CFileReader* pcFile) { return masOrders.Read(pcFile); }
void CCityFoodOrders::Remove(SFoodOrder* psOrder) { masOrders.RemoveAt((size)(psOrder - masOrders.Get(0))); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityFoodOrders::NumOrders(void) const { return masOrders.NumElements(); }
SFoodOrder* CCityFoodOrders::GetOrder(size ui) { return masOrders.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever has sent for something, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SFoodOrder* CCityFoodOrders::FindOrder(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masOrders.NumElements(); ui++)
	{
		if (masOrders.Get(ui)->uiWho == uiWho)
		{
			return masOrders.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What a courier has with them for whoever's nearest to where they are, so that they go from one to the next, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SFoodOrder* CCityFoodOrders::FindFoodWith(uint16 uiCourier)
{
	SFoodOrder*	psOrder;
	SFoodOrder*	psNearest;
	SInt32Vec2	sFrom;
	size		ui;
	int32		iFar;
	int32		iNearest;

	psNearest = NULL;
	iNearest = INT32_MAX;
	sFrom = GetPlaceCell(mpcPeople->GetPlace(uiCourier));
	for (ui = 0; ui < masOrders.NumElements(); ui++)
	{
		psOrder = masOrders.Get(ui);
		if ((psOrder->uiCourier != uiCourier) || psOrder->bBrought)
		{
			continue;
		}
		iFar = GetCellsApart(sFrom, GetPlaceCell(GetFoodPlace(psOrder->uiWho)));
		if (iFar < iNearest)
		{
			iNearest = iFar;
			psNearest = psOrder;
		}
	}
	return psNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's in until a courier has come.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFoodOrders::IsWaitingIn(uint16 uiWho)
{
	SFoodOrder*	psOrder;

	psOrder = FindOrder(uiWho);
	return (psOrder != NULL) && !psOrder->bBrought && psOrder->bHome;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has sent for something isn't bothered by being hungry until it has come and they've eaten it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFoodOrders::HasSentFromHome(uint16 uiWho)
{
	SFoodOrder*	psOrder;

	psOrder = FindOrder(uiWho);
	return (psOrder != NULL) && psOrder->bHome;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFoodOrders::GetFoodPrice(uint16 uiShop) { return GetServicePrice(((mpcPeople->GetArea(uiShop)->uiServices & (1u << SV_Eating)) != 0) ? (uint16)PTA_EatOut : (uint16)PTA_EatAtStall, uiShop); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd eat what a shop sends, and have the money for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFoodOrders::MayOrder(uint16 uiWho, uint16 uiShop)
{
	return (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] <= ORDER_PEEKISH) && (mpcPeople->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && (FindOrder(uiWho) == NULL) &&
		(mpcPeople->GetHouseholdOf(uiWho)->iMoney >= GetFoodPrice(uiShop) + COURIER_FEE + ORDER_KEEPS);
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever's hungry at home and will be in for long enough.  They'd do it once in an hour at most.
//
//////////////////////////////////////////////////////////////////////////
void CCityFoodOrders::SendForFood(uint16 uiWho)
{
	uint16	uiShop;

	if ((mpcPeople->GetCreature(uiWho)->uiAge < CAG_Teen) || (HashMix32(mpcPeople->GetSeed() * 263 + uiWho * 7919u + mpcPeople->GetMinuteOfAll() / 60) % 100 >= ORDER_CHANCE) || (mpcPeople->GetUrgency(uiWho, CN_Hunger) == 0) || !mpcPeople->GetInvites()->IsFreeToAsk(uiWho) || !mpcPeople->IsHome(uiWho) || (mpcPeople->GetVisitors()->Find(uiWho) != NULL) ||
		(mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiWho)) != mpcPeople->GetCreature(uiWho)->uiHome) || !mpcPeople->GetRounds()->WillStay(uiWho, true, COURIER_COMES))
	{
		return;
	}
	uiShop = FindFoodShop(uiWho);
	if (uiShop != BEHAVIOUR_NONE)
	{
		AddOrder(uiWho, uiShop, BEHAVIOUR_NONE, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever brings it the soonest, of those that they can pay and that have a courier in with nothing to bring to anybody else.  BEHAVIOUR_NONE
// if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFoodOrders::FindFoodShop(uint16 uiWho)
{
	SOwnedVehicle*	psVehicle;
	SInt32Vec2		sFrom;
	uint16			uiBest;
	uint16			ui;
	int32			iFar;
	int32			iMinutes;
	int32			iBest;

	if (mpcPeople->GetDrives()->GetWays() == NULL)
	{
		return BEHAVIOUR_NONE;
	}
	sFrom = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiWho));
	uiBest = BEHAVIOUR_NONE;
	iBest = COURIER_RIDE + 1;
	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = mpcPeople->GetVehicles()->Get(ui);
		if ((psVehicle->uiKind != VK_Scooter) || (psVehicle->uiOwnerKind != VO_Work) || !IsCourierIn(ui))
		{
			continue;
		}
		iFar = GetCellsApart(sFrom, mpcPeople->GetAreaCell(psVehicle->uiOwner));
		if ((iFar < ORDER_NEAR) || (iFar > ORDER_FAR) || (CountWaitingFor(psVehicle->uiOwner) >= ORDERS_A_ROUND) || !MayOrder(uiWho, psVehicle->uiOwner))
		{
			continue;
		}
		iMinutes = mpcPeople->GetDrives()->GetMinutesTo(ui, sFrom, COURIER_WALK);
		if (iMinutes < iBest)
		{
			iBest = iMinutes;
			uiBest = psVehicle->uiOwner;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of those who ride it is in at work, and for long enough yet to bring something.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFoodOrders::IsCourierIn(uint16 uiVehicle)
{
	uint16	uiCourier;
	int32	iShift;

	for (iShift = 0; iShift < VEHICLE_SHIFTS; iShift++)
	{
		uiCourier = mpcPeople->GetCrewOf(uiVehicle, iShift);
		if ((uiCourier != BEHAVIOUR_NONE) && (mpcPeople->GetTaskOf(uiCourier) == PTA_Deliver) && mpcPeople->GetWork()->IsDue(uiCourier, COURIER_MINUTES) && !mpcPeople->GetRounds()->IsAway(uiCourier) && (FindFoodWith(uiCourier) == NULL))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What a shop hasn't sent anybody with yet.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityFoodOrders::CountWaitingFor(uint16 uiShop)
{
	SFoodOrder*	psOrder;
	size		ui;
	int32		iWaiting;

	iWaiting = 0;
	for (ui = 0; ui < masOrders.NumElements(); ui++)
	{
		psOrder = masOrders.Get(ui);
		iWaiting += (!psOrder->bBrought && (psOrder->uiShop == uiShop) && (psOrder->uiCourier == BEHAVIOUR_NONE)) ? 1 : 0;
	}
	return iWaiting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFoodOrders::AddOrder(uint16 uiWho, uint16 uiShop, uint16 uiCourier, bool bHome)
{
	SFoodOrder	sOrder;

	memset(&sOrder, 0, sizeof(SFoodOrder));
	sOrder.uiWho = uiWho;
	sOrder.uiShop = uiShop;
	sOrder.uiCourier = uiCourier;
	sOrder.uiSince = mpcPeople->GetMinuteOfAll();
	sOrder.bHome = bHome;
	masOrders.Add(&sOrder);
}


//////////////////////////////////////////////////////////////////////////
//
// Whom a courier brings something to next, of those that they have something for.  Before they set out they take with them what's been sent for
// from their shop, but not for anybody who can't be driven to now.  BEHAVIOUR_NONE if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFoodOrders::TakeOrder(uint16 uiCourier)
{
	SFoodOrder*	psOrder;
	uint16		uiShop;
	size		ui;
	int32		iMeals;

	uiShop = mpcPeople->GetWork()->GetOf(uiCourier)->uiWorkplace;
	iMeals = 0;
	for (ui = 0; (ui < masOrders.NumElements()) && (iMeals < CountFitting(GetBulk(PIT_Food, FOOD_COOKED), LOAD_FOOD_BOX)) && !mpcPeople->GetRounds()->IsAway(uiCourier); ui++)
	{
		psOrder = masOrders.Get(ui);
		if (!psOrder->bBrought && (psOrder->uiShop == uiShop) && (psOrder->uiCourier == BEHAVIOUR_NONE) && (mpcPeople->GetDrives()->GetMinutesTo(mpcPeople->GetRounds()->GetVehicle(uiCourier), mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(GetFoodPlace(psOrder->uiWho)), COURIER_WALK) <= COURIER_RIDE))
		{
			psOrder->uiCourier = uiCourier;
			iMeals++;
		}
	}
	psOrder = FindFoodWith(uiCourier);
	return (psOrder != NULL) ? psOrder->uiWho : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where it's brought: home if they sent for it there, though they may have stepped out.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityFoodOrders::GetFoodPlace(uint16 uiWho)
{
	SFoodOrder*	psOrder;

	psOrder = FindOrder(uiWho);
	return ((psOrder != NULL) && psOrder->bHome && !mpcPeople->IsHome(uiWho)) ? mpcPeople->GetCreature(uiWho)->sHome : mpcPeople->GetPlace(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What a courier has with them for somebody who's in the same dwelling or firm, or else what they came with if whoever it's for has gone.  NULL if
// they've nothing.
//
//////////////////////////////////////////////////////////////////////////
SFoodOrder* CCityFoodOrders::FindFoodHere(uint16 uiCourier)
{
	SFoodOrder*	psOrder;
	size		ui;

	for (ui = 0; ui < masOrders.NumElements(); ui++)
	{
		psOrder = masOrders.Get(ui);
		if ((psOrder->uiCourier == uiCourier) && !psOrder->bBrought && IsInSameArea(psOrder->uiWho, uiCourier))
		{
			return psOrder;
		}
	}
	return FindFoodWith(uiCourier);
}


bool CCityFoodOrders::IsInSameArea(uint16 uiWho, uint16 uiOther) { return mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiWho)) == mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiOther)); }


//////////////////////////////////////////////////////////////////////////
//
// It's paid for if whoever sent for it is still there and up.  Those at home sit down to it, and those at work have it there and then.
//
//////////////////////////////////////////////////////////////////////////
void CCityFoodOrders::BringFood(uint16 uiCourier)
{
	SFoodOrder*	psOrder;
	uint16		uiWho;
	uint16		uiPrice;

	psOrder = FindFoodHere(uiCourier);
	if ((psOrder == NULL) || !mpcPeople->GetRounds()->IsAway(uiCourier))
	{
		return;
	}
	uiWho = psOrder->uiWho;
	uiPrice = GetFoodPrice(psOrder->uiShop);
	if (!mpcPeople->IsWell(uiWho) || mpcPeople->IsAsleep(uiWho) || !IsInSameArea(uiWho, uiCourier) || !mpcPeople->PayFor(uiWho, (uint16)(uiPrice + COURIER_FEE), MW_Person))
	{
		Remove(psOrder);
		return;
	}
	mpcPeople->GetMoney()->PayPlace(mpcPeople, psOrder->uiShop, uiPrice);
	mpcPeople->EarnCash(uiCourier, COURIER_FEE, MW_Person);
	if (!psOrder->bHome)
	{
		mpcPeople->Meet(uiWho, CN_Hunger, SENT_FILLS);
		Remove(psOrder);
		return;
	}
	psOrder->bBrought = true;
	psOrder->uiSince = mpcPeople->GetMinuteOfAll();
}


//////////////////////////////////////////////////////////////////////////
//
// What has come is eaten, before it's cold.
//
//////////////////////////////////////////////////////////////////////////
void CCityFoodOrders::FindSentMeal(uint16 uiWho, SWant* psWant)
{
	SFoodOrder*	psOrder;
	SWant		sWant;

	psOrder = FindOrder(uiWho);
	if ((psOrder != NULL) && psOrder->bBrought && mpcPeople->IsHome(uiWho) && !mpcPeople->IsAsleep(uiWho) && (psWant->sReason.uiLevel != BL_Reaction))
	{
		sWant.Init(PTA_EatSent, SENT_STRENGTH, ITEM_NONE, BL_Need, CN_Hunger, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFoodOrders::HasEaten(uint16 uiWho)
{
	SFoodOrder*	psOrder;

	psOrder = FindOrder(uiWho);
	if (psOrder != NULL)
	{
		Remove(psOrder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who've given up waiting, let it get cold or gone out are done with it, and somebody else brings what a courier who's stopped work had with them.
//
//////////////////////////////////////////////////////////////////////////
void CCityFoodOrders::NextMinute(void)
{
	SFoodOrder*	psOrder;
	uint32		uiMinutes;
	size		ui;
	bool		bOver;

	for (ui = masOrders.NumElements(); ui > 0; ui--)
	{
		psOrder = masOrders.Get(ui - 1);
		uiMinutes = mpcPeople->GetMinuteOfAll() - psOrder->uiSince;
		bOver = !mpcPeople->IsWell(psOrder->uiWho) || (uiMinutes > (uint32)(psOrder->bBrought ? ORDER_WARM : ((psOrder->uiCourier != BEHAVIOUR_NONE) ? ORDER_LONGEST : ORDER_LASTS)));
		bOver = bOver || (psOrder->bHome && !psOrder->bBrought && (psOrder->uiCourier == BEHAVIOUR_NONE) && (GetCellsApart(GetPlaceCell(mpcPeople->GetPlace(psOrder->uiWho)), GetPlaceCell(mpcPeople->GetCreature(psOrder->uiWho)->sHome)) > ORDER_ABOUT));
		if (bOver)
		{
			masOrders.RemoveAt(ui - 1);
			continue;
		}
		if ((psOrder->uiCourier != BEHAVIOUR_NONE) && !psOrder->bBrought && (mpcPeople->GetTaskOf(psOrder->uiCourier) != PTA_Deliver))
		{
			psOrder->uiCourier = BEHAVIOUR_NONE;
		}
	}
}

