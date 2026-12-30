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
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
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
size CCityBehaviour::NumFoodOrders(void) const { return masFoodOrders.NumElements(); }
SFoodOrder* CCityBehaviour::GetFoodOrder(size ui) { return masFoodOrders.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever has sent for something, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SFoodOrder* CCityBehaviour::FindFoodOrder(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masFoodOrders.NumElements(); ui++)
	{
		if (masFoodOrders.Get(ui)->uiWho == uiWho)
		{
			return masFoodOrders.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What a courier has with them for somebody, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SFoodOrder* CCityBehaviour::FindFoodWith(uint16 uiCourier)
{
	size	ui;

	for (ui = 0; ui < masFoodOrders.NumElements(); ui++)
	{
		if ((masFoodOrders.Get(ui)->uiCourier == uiCourier) && !masFoodOrders.Get(ui)->bBrought)
		{
			return masFoodOrders.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's in until a courier has come.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWaitingIn(uint16 uiWho)
{
	SFoodOrder*	psOrder;

	psOrder = FindFoodOrder(uiWho);
	return (psOrder != NULL) && !psOrder->bBrought && psOrder->bHome;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has sent for something isn't bothered by being hungry until it has come and they've eaten it.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetUrgency(uint16 uiWho, uint8 uiNeed) 
{
	SFoodOrder*	psOrder;

	psOrder = (uiNeed == CN_Hunger) ? FindFoodOrder(uiWho) : NULL;
	return ((psOrder != NULL) && psOrder->bHome) ? (uint8)0 : CPersonWorld::GetUrgency(uiWho, uiNeed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetFoodPrice(uint16 uiShop) { return GetServicePrice(((GetArea(uiShop)->uiServices & (1u << SV_Eating)) != 0) ? (uint16)PTA_EatOut : (uint16)PTA_EatAtStall, uiShop); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd eat what a shop sends, and have the money for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayOrder(uint16 uiWho, uint16 uiShop)
{
	return (GetCreature(uiWho)->auiLevels[CN_Hunger] <= ORDER_PEEKISH) && (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && (FindFoodOrder(uiWho) == NULL) &&
		(GetHouseholdOf(uiWho)->iMoney >= GetFoodPrice(uiShop) + COURIER_FEE + ORDER_KEEPS);
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever's hungry at home and will be in for long enough.  They'd do it once in an hour at most.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SendForFood(uint16 uiWho)
{
	uint16	uiShop;

	if ((GetCreature(uiWho)->uiAge < CAG_Teen) || (HashMix32(muiSeed * 263 + uiWho * 7919u + GetMinuteOfAll() / 60) % 100 >= ORDER_CHANCE) || (GetUrgency(uiWho, CN_Hunger) == 0) || !IsFreeToAsk(uiWho) || !IsHome(uiWho) || (mcVisitors.Find(uiWho) != NULL) ||
		(msParts.pcHomes->GetAreaAt(GetPlace(uiWho)) != GetCreature(uiWho)->uiHome) || !WillStay(uiWho, true, COURIER_COMES))
	{
		return;
	}
	uiShop = FindFoodShop(uiWho);
	if (uiShop != BEHAVIOUR_NONE)
	{
		AddFoodOrder(uiWho, uiShop, BEHAVIOUR_NONE, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever brings it the soonest, of those that they can pay and that have a courier in with nothing to bring to anybody else.  BEHAVIOUR_NONE
// if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindFoodShop(uint16 uiWho)
{
	SOwnedVehicle*	psVehicle;
	SInt32Vec2		sFrom;
	uint16			uiBest;
	uint16			ui;
	int32			iFar;
	int32			iMinutes;
	int32			iBest;

	if (mcDrives.GetWays() == NULL)
	{
		return BEHAVIOUR_NONE;
	}
	sFrom = msParts.pcWays->GetStreetCell(GetPlace(uiWho));
	uiBest = BEHAVIOUR_NONE;
	iBest = COURIER_RIDE + 1;
	for (ui = 0; ui < mcVehicles.NumVehicles(); ui++)
	{
		psVehicle = mcVehicles.Get(ui);
		if ((psVehicle->uiKind != VK_Scooter) || (psVehicle->uiOwnerKind != VO_Work) || !IsCourierIn(ui))
		{
			continue;
		}
		iFar = GetCellsApart(sFrom, GetAreaCell(psVehicle->uiOwner));
		if ((iFar < ORDER_NEAR) || (iFar > ORDER_FAR) || (CountWaitingFor(psVehicle->uiOwner) >= ORDERS_A_ROUND) || !MayOrder(uiWho, psVehicle->uiOwner))
		{
			continue;
		}
		iMinutes = mcDrives.GetMinutesTo(ui, sFrom, COURIER_WALK);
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
bool CCityBehaviour::IsCourierIn(uint16 uiVehicle)
{
	uint16	uiPost;
	uint16	uiCourier;
	int32	iShift;

	for (iShift = 0; iShift < VEHICLE_SHIFTS; iShift++)
	{
		uiPost = mcVehicles.Get(uiVehicle)->auiPosts[iShift];
		uiCourier = (uiPost != BEHAVIOUR_NONE) ? GetPost(uiPost)->uiWho : (uint16)BEHAVIOUR_NONE;
		if ((uiCourier != BEHAVIOUR_NONE) && (GetTaskOf(uiCourier) == PTA_Deliver) && IsDue(uiCourier, COURIER_MINUTES) && !IsAwayFromPost(uiCourier) && (FindFoodWith(uiCourier) == NULL))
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
int32 CCityBehaviour::CountWaitingFor(uint16 uiShop)
{
	SFoodOrder*	psOrder;
	size		ui;
	int32		iWaiting;

	iWaiting = 0;
	for (ui = 0; ui < masFoodOrders.NumElements(); ui++)
	{
		psOrder = masFoodOrders.Get(ui);
		iWaiting += (!psOrder->bBrought && (psOrder->uiShop == uiShop) && (psOrder->uiCourier == BEHAVIOUR_NONE)) ? 1 : 0;
	}
	return iWaiting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddFoodOrder(uint16 uiWho, uint16 uiShop, uint16 uiCourier, bool bHome)
{
	SFoodOrder	sOrder;

	memset(&sOrder, 0, sizeof(SFoodOrder));
	sOrder.uiWho = uiWho;
	sOrder.uiShop = uiShop;
	sOrder.uiCourier = uiCourier;
	sOrder.uiSince = GetMinuteOfAll();
	sOrder.bHome = bHome;
	masFoodOrders.Add(&sOrder);
}


//////////////////////////////////////////////////////////////////////////
//
// Whom a courier brings something to next, of those that they have something for.  Before they set out they take with them what's been sent for
// from their shop, but not for anybody who can't be driven to now.  BEHAVIOUR_NONE if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::TakeFoodOrder(uint16 uiCourier)
{
	SFoodOrder*	psOrder;
	uint16		uiShop;
	size		ui;

	uiShop = GetPost(GetPerson(uiCourier)->uiPost)->uiWorkplace;
	for (ui = 0; (ui < masFoodOrders.NumElements()) && !IsAwayFromPost(uiCourier); ui++)
	{
		psOrder = masFoodOrders.Get(ui);
		if (!psOrder->bBrought && (psOrder->uiShop == uiShop) && (psOrder->uiCourier == BEHAVIOUR_NONE) && (mcDrives.GetMinutesTo(GetWorkVehicle(uiCourier), msParts.pcWays->GetStreetCell(GetFoodPlace(psOrder->uiWho)), COURIER_WALK) <= COURIER_RIDE))
		{
			psOrder->uiCourier = uiCourier;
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
SPlace CCityBehaviour::GetFoodPlace(uint16 uiWho)
{
	SFoodOrder*	psOrder;

	psOrder = FindFoodOrder(uiWho);
	return ((psOrder != NULL) && psOrder->bHome && !IsHome(uiWho)) ? GetCreature(uiWho)->sHome : GetPlace(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What a courier has with them for somebody who's in the same dwelling or firm, or else what they came with if whoever it's for has gone.  NULL if
// they've nothing.
//
//////////////////////////////////////////////////////////////////////////
SFoodOrder* CCityBehaviour::FindFoodHere(uint16 uiCourier)
{
	SFoodOrder*	psOrder;
	size		ui;

	for (ui = 0; ui < masFoodOrders.NumElements(); ui++)
	{
		psOrder = masFoodOrders.Get(ui);
		if ((psOrder->uiCourier == uiCourier) && !psOrder->bBrought && IsInSameArea(psOrder->uiWho, uiCourier))
		{
			return psOrder;
		}
	}
	return FindFoodWith(uiCourier);
}


bool CCityBehaviour::IsInSameArea(uint16 uiWho, uint16 uiOther) { return msParts.pcHomes->GetAreaAt(GetPlace(uiWho)) == msParts.pcHomes->GetAreaAt(GetPlace(uiOther)); }


//////////////////////////////////////////////////////////////////////////
//
// It's paid for if whoever sent for it is still there and up.  Those at home sit down to it, and those at work have it there and then.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::BringFood(uint16 uiCourier)
{
	SFoodOrder*	psOrder;
	uint16		uiWho;
	uint16		uiPrice;

	psOrder = FindFoodHere(uiCourier);
	if ((psOrder == NULL) || !IsAwayFromPost(uiCourier))
	{
		return;
	}
	uiWho = psOrder->uiWho;
	uiPrice = GetFoodPrice(psOrder->uiShop);
	if ((GetCreature(uiWho)->uiLife != CLF_Well) || IsAsleep(uiWho) || !IsInSameArea(uiWho, uiCourier) || !PayFor(uiWho, (uint16)(uiPrice + COURIER_FEE), MW_Person))
	{
		masFoodOrders.RemoveAt((size)(psOrder - masFoodOrders.Get(0)));
		return;
	}
	mcMoney.PayPlace(this, psOrder->uiShop, uiPrice);
	EarnCash(uiCourier, COURIER_FEE, MW_Person);
	if (!psOrder->bHome)
	{
		Meet(uiWho, CN_Hunger, SENT_FILLS);
		masFoodOrders.RemoveAt((size)(psOrder - masFoodOrders.Get(0)));
		return;
	}
	psOrder->bBrought = true;
	psOrder->uiSince = GetMinuteOfAll();
}


//////////////////////////////////////////////////////////////////////////
//
// What has come is eaten, before it's cold.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindSentMeal(uint16 uiWho, SWant* psWant)
{
	SFoodOrder*	psOrder;
	SWant		sWant;

	psOrder = FindFoodOrder(uiWho);
	if ((psOrder != NULL) && psOrder->bBrought && IsHome(uiWho) && !IsAsleep(uiWho) && (psWant->sReason.uiLevel != BL_Reaction))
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
void CCityBehaviour::EatSent(uint16 uiWho)
{
	SFoodOrder*	psOrder;

	CPersonWorld::EatSent(uiWho);
	psOrder = FindFoodOrder(uiWho);
	if (psOrder != NULL)
	{
		masFoodOrders.RemoveAt((size)(psOrder - masFoodOrders.Get(0)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who've given up waiting, let it get cold or gone out are done with it, and somebody else brings what a courier who's stopped work had with them.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassFoodOrders(void)
{
	SFoodOrder*	psOrder;
	uint32		uiMinutes;
	size		ui;
	bool		bOver;

	for (ui = masFoodOrders.NumElements(); ui > 0; ui--)
	{
		psOrder = masFoodOrders.Get(ui - 1);
		uiMinutes = GetMinuteOfAll() - psOrder->uiSince;
		bOver = (GetCreature(psOrder->uiWho)->uiLife != CLF_Well) || (uiMinutes > (uint32)(psOrder->bBrought ? ORDER_WARM : ((psOrder->uiCourier != BEHAVIOUR_NONE) ? ORDER_LONGEST : ORDER_LASTS)));
		bOver = bOver || (psOrder->bHome && !psOrder->bBrought && (psOrder->uiCourier == BEHAVIOUR_NONE) && (GetCellsApart(GetPlaceCell(GetPlace(psOrder->uiWho)), GetPlaceCell(GetCreature(psOrder->uiWho)->sHome)) > ORDER_ABOUT));
		if (bOver)
		{
			masFoodOrders.RemoveAt(ui - 1);
			continue;
		}
		if ((psOrder->uiCourier != BEHAVIOUR_NONE) && !psOrder->bBrought && (GetTaskOf(psOrder->uiCourier) != PTA_Deliver))
		{
			psOrder->uiCourier = BEHAVIOUR_NONE;
		}
	}
}

