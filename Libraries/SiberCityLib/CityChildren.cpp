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
// Small children who go somewhere with one of their parents: behind them on a scooter, or in the car.  They're taken to school and fetched from it, and
// come along to the shops.  Whoever drives waits for them, as neither sets out in the same moment as the other.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "ShopTables.h"


#define CHILD_LOOKS		20		//Ticks between looks at whether there's a child to come along.
#define CHILD_NEAR		40		//Game cells from what they'd go in, as they'd have to come back to it.
#define ALONG_RESTED	60		//Of 255: a child who's more tired than this stays at home.
#define ALONG_FILLS		180		//Hunger: what a meal out does for a child, as for anybody.
#define OUTING_FROM		(8 * 60)	//A parent with a small child, and something to go in.
#define OUTING_UNTIL	(17 * 60 + 30)	//It takes them an hour or more to get there.
#define OUTING_FREE		180		//Minutes until they're due anywhere.
#define OUTING_ONE_IN	2		//Of the half hours that they've nothing else to do in.
#define OUTING_STRENGTH	14		//A little more than a stroll by themselves.
#define OUTING_NEAR		45		//Game cells from home: they'd walk to anything nearer,
#define OUTING_FAR		120		//and it's at most this far.
#define OUTING_WALK		20		//The same on foot from where they park,
#define OUTING_FETCH	25		//and from home to what they go in.
#define OUTING_HUNGRY	150		//They eat out if they're no fuller than this,
#define OUTING_KEEPS	40		//and have this left when they've paid for two.
#define OUTING_TRIES	80		//Any places that they think of, for a park.
#define CHILD_STRENGTH		30		//Of playing with a child of theirs or putting it to bed.
#define BED_YOUNGER			9		//Years.
#define BED_LATE			12		//Minutes after which a child's asleep already.
#define CHILD_PLAY_ONE_IN	3		//Of the times that they've nothing to do.
#define PLAY_STRENGTH		12		//Of a child playing rather than sitting about.
#define CHILD_SITS_ONE_IN	3		//Of the times that a child would play.


//////////////////////////////////////////////////////////////////////////
//
// Those with something of theirs that they've taken, or drive.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassChildren(void)
{
	uint16	uiVehicle;
	uint16	uiDriver;
	uint16	uiChild;
	size	ui;

	if (muiTicks % CHILD_LOOKS != 0)
	{
		return;
	}
	for (ui = 0; ui < mcDrives.NumTaken(); ui++)
	{
		uiVehicle = mcDrives.GetTakenVehicle(ui);
		uiDriver = mcDrives.GetDriver(uiVehicle);
		if (!IsChildrensDriver(uiVehicle, uiDriver))
		{
			continue;
		}
		for (uiChild = GetHouseholdOf(uiDriver)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
		{
			if ((GetCreature(uiChild)->uiAge == CAG_Child) && IsWell(uiChild) && !mcDrives.IsRider(uiVehicle, uiChild))
			{
				PassChildOf(uiVehicle, uiDriver, uiChild);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A child of theirs who isn't on it.  Until it sets off, one's asked along to the shops, and those who go the same way come to it.  Whoever's been left
// behind doesn't follow on foot.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassChildOf(uint16 uiVehicle, uint16 uiDriver, uint16 uiChild)
{
	if (mcDrives.GetState(uiVehicle) != DR_Taken)
	{
		if ((mcDrives.GetState(uiVehicle) == DR_Driving) && IsBroughtBy(uiDriver, uiChild) && !IsDoneOut(uiDriver) && !mcWalkers.IsAboard(uiChild) && !mcWalkers.IsCrossing(uiChild))
		{
			mcInvites.Get(uiChild)->Init();
			Decide(uiChild);
			Follow(uiChild);
		}
		return;
	}
	if (!MayBring(uiVehicle, uiChild))
	{
		return;
	}
	if (!IsBroughtBy(uiDriver, uiChild) && ((IsSettingOut(uiDriver) && !IsAnyBroughtBy(uiDriver)) || (IsFetched(uiDriver, uiChild) && !mcTogether.IsSameWay(uiChild, uiDriver))))
	{
		BringChild(uiDriver, uiChild);
		return;
	}
	if (!mcWalkers.IsWalking(uiChild))
	{
		return;
	}
	if (IsBroughtBy(uiDriver, uiChild) && IsDoneOut(uiDriver) && !mcTogether.IsSameWay(uiChild, uiDriver) && !mcWalkers.IsCrossing(uiChild))
	{
		mcSteps.Get(uiChild)->sPlace = GetCreature(uiChild)->sHome;		//It never got to the shop.
		TurnTo(uiVehicle, uiChild);
	}
	else if (mcTogether.IsSameWay(uiChild, uiDriver))
	{
		TurnTo(uiVehicle, uiChild);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's one of a household that drives something of theirs, and not for their work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsChildrensDriver(uint16 uiVehicle, uint16 uiDriver)
{
	return (uiDriver != BEHAVIOUR_NONE) && (mcVehicles.Get(uiVehicle)->uiOwnerKind == VO_Household) && (GetCreature(uiDriver)->uiAge >= CAG_Grown) && (GetPerson(uiDriver)->uiHousehold != BEHAVIOUR_NONE) &&
		(mcVehicles.Get(uiVehicle)->uiOwner == GetPerson(uiDriver)->uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a child of theirs could still get to a vehicle that there's room in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayBring(uint16 uiVehicle, uint16 uiChild)
{
	SParkingPlace*	psPlace;

	if ((GetCreature(uiChild)->uiAge != CAG_Child) || !IsWell(uiChild) || mcDrives.IsRider(uiVehicle, uiChild) || !mcDrives.HasRoom(uiVehicle) || mcWalkers.IsAboard(uiChild))
	{
		return false;
	}
	psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace);
	return GetCellsApart(msParts.pcWays->GetStreetCell(GetPlace(uiChild)), SInt32Vec2(psPlace->uiX, psPlace->uiY)) <= CHILD_NEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// What a parent may have a small child along for, and what the child's at meanwhile.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsTaskWithChild(uint16 uiTask) { return (uiTask == PTA_Shop) || (uiTask == PTA_Fetch) || IsTaskOut(uiTask); }
bool CCityBehaviour::IsTaskOut(uint16 uiTask) { return (uiTask == PTA_Stroll) || IsMealOut(uiTask) || (uiTask == PTA_Visit); }
bool CCityBehaviour::IsMealOut(uint16 uiTask) { return (uiTask == PTA_EatOut) || (uiTask == PTA_EatAtStall); }
bool CCityBehaviour::IsAlongTask(uint16 uiTask) { return (uiTask == PTA_GoAlong) || (uiTask == PTA_SitAlong); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they've just set about going to a shop, to a park or for a walk, to eat out or to see a friend.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsSettingOut(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mcSteps.GetStep(uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Go))
	{
		return false;
	}
	if (GetTaskOf(uiWho) == PTA_Shop)
	{
		return psStep->uiAt == PAT_Goods;
	}
	return IsTaskOut(GetTaskOf(uiWho)) && (mcSteps.Get(uiWho)->uiStep == 0) && !mcWalkers.Get(uiWho)->bJogs;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever shops has what they came for, whoever fetches a child has it with them or whoever's out for a walk has been there, so that they're
// on the way home.  Or they aren't at it any more.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsDoneOut(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mcSteps.GetStep(uiWho);
	return !IsTaskWithChild(GetTaskOf(uiWho)) || (psStep == NULL) || (psStep->uiAt == PAT_Larder) || (psStep->uiAt == CAT_Home) || (psStep->uiAct == PAC_Unpack) || (psStep->uiAct == PAC_Drop);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a child's on its way to school with whoever takes it, or has been asked along by them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsChildSettingOut(uint16 uiDriver, uint16 uiChild)
{
	if (IsBroughtBy(uiDriver, uiChild))
	{
		return true;
	}
	return ((GetTaskOf(uiDriver) == PTA_Escort) && (GetThem(uiDriver) == uiChild) && (GetTaskOf(uiChild) == PTA_Study) && !GetWork()->IsAtPost(uiChild)) ||
		(IsFetched(uiDriver, uiChild) && mcWalkers.IsWalking(uiChild) && mcTogether.IsSameWay(uiChild, uiDriver));
}
bool CCityBehaviour::IsFetched(uint16 uiWho, uint16 uiChild) { return (GetTaskOf(uiWho) == PTA_Fetch) && (GetThem(uiWho) == uiChild) && IsDoneOut(uiWho) && !GetWork()->IsAtPost(uiChild); }
bool CCityBehaviour::IsBroughtBy(uint16 uiWho, uint16 uiChild) { return IsAlongTask(mcInvites.Get(uiChild)->uiTask) && (mcInvites.Get(uiChild)->uiBy == uiWho); }
bool CCityBehaviour::IsAnyBroughtBy(uint16 uiWho)
{
	uint16	uiChild;

	for (uiChild = GetHouseholdOf(uiWho)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		if (IsBroughtBy(uiWho, uiChild))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever drives waits for a child who hasn't come to it yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsChildComing(uint16 uiVehicle, uint16 uiDriver)
{
	uint16	uiChild;

	if (!IsChildrensDriver(uiVehicle, uiDriver))
	{
		return false;
	}
	for (uiChild = GetHouseholdOf(uiDriver)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		if (MayBring(uiVehicle, uiChild) && IsChildSettingOut(uiDriver, uiChild))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's setting out has a small child to take somewhere or to fetch, or one at home who could come along.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasChildToBring(uint16 uiWho)
{
	uint16	uiChild;

	if ((GetCreature(uiWho)->uiAge < CAG_Grown) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE))
	{
		return false;
	}
	if ((GetTaskOf(uiWho) == PTA_Escort) || (GetTaskOf(uiWho) == PTA_Fetch))
	{
		return true;
	}
	for (uiChild = GetHouseholdOf(uiWho)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		if ((GetCreature(uiChild)->uiAge == CAG_Child) && (IsBroughtBy(uiWho, uiChild) || (IsSettingOut(uiWho) && IsHome(uiChild) && !IsAsleep(uiChild)) ||
			(mcWalkers.IsWalking(uiChild) && mcWalkers.IsWalking(uiWho) && (GetCellsApart(GetPlaceCell(GetPlace(uiChild)), GetPlaceCell(GetPlace(uiWho))) <= CHILD_NEAR) && mcTogether.IsSameWay(uiChild, uiWho))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A child who's been fetched comes home, and one at home with nothing on, who isn't tired, comes along to wherever they're going.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayComeAlong(uint16 uiChild)
{
	return (GetCreature(uiChild)->uiAge == CAG_Child) && IsHome(uiChild) && mcInvites.IsFreeToAsk(uiChild) && !IsDueSoon(uiChild) && !IsNight(uiChild) && (GetCreature(uiChild)->auiLevels[CN_Tiredness] >= ALONG_RESTED);
}
bool CCityBehaviour::BringChild(uint16 uiWho, uint16 uiChild)
{
	bool	bSits;

	bSits = IsMealOut(GetTaskOf(uiWho)) || (GetTaskOf(uiWho) == PTA_Visit);
	return (IsFetched(uiWho, uiChild) || MayComeAlong(uiChild)) && mcInvites.Add(uiWho, uiChild, (uint16)(bSits ? PTA_SitAlong : PTA_GoAlong), BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// As it sits down it has something to eat too, if that's what they came for, and whoever it lives with pays.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SatAlong(uint16 uiWho)
{
	uint32	uiOffer;
	uint16	uiThem;
	uint16	uiShop;

	CPersonWorld::SatAlong(uiWho);
	uiThem = GetThem(uiWho);
	uiOffer = ((uiThem != BEHAVIOUR_NONE) && IsMealOut(GetTaskOf(uiThem))) ? mcSteps.Get(uiThem)->sWant.uiOffer : ITEM_NONE;
	uiShop = (uiOffer != ITEM_NONE) ? mpOffers->Get(uiOffer)->uiArea : (uint16)BEHAVIOUR_NONE;
	if ((uiShop != BEHAVIOUR_NONE) && PayFor(uiWho, mcFoodOrders.GetFoodPrice(uiShop), MW_Shops))
	{
		Meet(uiWho, CN_Hunger, ALONG_FILLS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a parent at home could go out in with a small child who's there too and has nothing on, or BEHAVIOUR_NONE.  The scooter, if there's a car
// too.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsTakingOut(uint16 uiWho) { return IsTaskOut(GetTaskOf(uiWho)) && IsSettingOut(uiWho) && HasChildToBring(uiWho); }
uint16 CCityBehaviour::FindOutingVehicle(uint16 uiWho)
{
	uint16	uiVehicle;
	uint16	uiFound;
	uint16	uiChild;
	int32	i;

	if ((GetCreature(uiWho)->uiAge != CAG_Grown) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || !IsHome(uiWho) || (mcDrives.GetWays() == NULL))
	{
		return BEHAVIOUR_NONE;
	}
	for (uiChild = GetHouseholdOf(uiWho)->uiFirst; (uiChild != BEHAVIOUR_NONE) && !MayComeAlong(uiChild); uiChild = mpHouseholds->GetNext(uiChild))
	{
	}
	uiFound = BEHAVIOUR_NONE;
	for (i = 0; (i < HOUSEHOLD_VEHICLES) && (uiChild != BEHAVIOUR_NONE); i++)
	{
		uiVehicle = mcVehicles.GetOneOf(GetPerson(uiWho)->uiHousehold, i);
		if ((uiVehicle != BEHAVIOUR_NONE) && (mcDrives.GetState(uiVehicle) == DR_None) && mcDrives.MayDrive(uiWho, uiVehicle) && mcDrives.MayRide(uiWho, uiVehicle) && !mcGivenLifts.IsTaxiInUse(uiVehicle, uiWho) && (mcStolenCars.FindCar(uiVehicle) == NULL) &&
			(GetCellsApart(GetHomeCell(uiWho), mcDrives.GetWays()->GetFoot(mcVehicles.Get(uiVehicle)->uiPlace)->sCell) <= OUTING_FETCH))
		{
			uiFound = ((uiFound == BEHAVIOUR_NONE) || (mcVehicles.Get(uiVehicle)->uiKind == VK_Scooter)) ? uiVehicle : uiFound;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd as soon take a child out as go on with that: they've nothing on, or only a pastime at home.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsPastime(uint16 uiTask)
{
	return IsTaskAtRest(uiTask) || (uiTask == PTA_Television) || (uiTask == PTA_Read) || (uiTask == PTA_Music) || (uiTask == PTA_Terminal) || (uiTask == PTA_PlayWith);
}


//////////////////////////////////////////////////////////////////////////
//
// Now and then they take a small child further than they'd walk: out to eat if they're hungry, or else to a friend of theirs who's at home or to a
// park, which FindStroll finds for them.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindOuting(uint16 uiWho, SWant* psWant)
{
	uint16	uiVehicle;
	uint8	uiStrength;
	bool	bMeal;

	bMeal = psWant->uiTask == PTA_EatAtHome;
	if ((!bMeal && !IsPastime(psWant->uiTask)) || (GetCreature(uiWho)->uiUnwell != 0) || (muiMinute < OUTING_FROM) || (muiMinute >= OUTING_UNTIL) || IsNight(uiWho) || mcFoodOrders.IsWaitingIn(uiWho) || GetWork()->IsDue(uiWho, OUTING_FREE) || GetWork()->IsDue(uiWho, OUTING_FREE / 2) ||
		!IsMindedToGoOut(uiWho, OUTING_ONE_IN))
	{
		return;
	}
	uiVehicle = FindOutingVehicle(uiWho);
	if (uiVehicle == BEHAVIOUR_NONE)
	{
		return;
	}
	uiStrength = (uint8)Greater(psWant->uiStrength, OUTING_STRENGTH);
	if (!FindFarMeal(uiWho, uiVehicle, psWant) && !bMeal && !FindFarFriend(uiWho, uiVehicle, psWant))
	{
		psWant->Init(PTA_Stroll, OUTING_STRENGTH, ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
	}
	psWant->uiStrength = uiStrength;
	DressFirst(uiWho, psWant);
}
bool CCityBehaviour::IsOutingTo(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sTo)
{
	int32	iFar;

	iFar = GetCellsApart(GetHomeCell(uiWho), sTo);
	return (iFar >= OUTING_NEAR) && (iFar <= OUTING_FAR) && mcDrives.HasPlaceNear(uiVehicle, sTo, OUTING_WALK);
}


//////////////////////////////////////////////////////////////////////////
//
// Any of the restaurants and stalls that are open, from one of its own on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindFarMeal(uint16 uiWho, uint16 uiVehicle, SWant* psWant)
{
	uint32	uiOffer;
	uint16	uiShop;
	uint16	uiShops;
	uint16	uiArea;
	uint16	ui;
	bool	bStall;

	if (GetCreature(uiWho)->auiLevels[CN_Hunger] > OUTING_HUNGRY)
	{
		return false;
	}
	uiShops = (uint16)(msParts.pcHomes->NumAreas() - msParts.pcHomes->NumDwellings());
	uiShop = (uint16)(HashMix32(uiWho + (uint32)muiDay * 6007) % Greater((int32)uiShops, 1));
	for (ui = 0; ui < uiShops; ui++)
	{
		uiShop = (uint16)((uiShop + 1) % uiShops);
		uiArea = (uint16)(uiShop + msParts.pcHomes->NumDwellings());
		bStall = (uiArea >= msParts.pcHomes->GetFirstStall()) && (uiArea < msParts.pcHomes->GetOutdoors());
		if (!mcShops.IsOpen(uiArea, (uint8)(bStall ? SV_Stall : SV_Eating)) || !IsOutingTo(uiWho, uiVehicle, msParts.pcHomes->GetShopDoor(uiArea)))
		{
			continue;
		}
		uiOffer = mcShops.FindOfferIn(uiWho, uiArea, (uint8)(bStall ? SV_Stall : SV_Eating), (uint16)(bStall ? BEHAVIOUR_NONE : PTA_EatOut));
		if ((uiOffer != ITEM_NONE) && MayTake(uiWho, uiOffer) && (GetHouseholdOf(uiWho)->iMoney >= 2 * (int32)GetPrice(uiOffer) + OUTING_KEEPS))
		{
			psWant->Init((uint16)(bStall ? PTA_EatAtStall : PTA_EatOut), OUTING_STRENGTH, uiOffer, BL_Need, CN_Hunger, BEHAVIOUR_NONE);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindFarFriend(uint16 uiWho, uint16 uiVehicle, SWant* psWant)
{
	uint16	uiOther;
	uint8	ui;

	for (ui = 0; ui < TIES_EACH; ui++)
	{
		uiOther = GetLiked(uiWho, ui, TIE_LIKED);
		if ((uiOther != BEHAVIOUR_NONE) && (GetPerson(uiOther)->uiHousehold != GetPerson(uiWho)->uiHousehold) && IsHome(uiOther) && !IsAsleep(uiOther) && !GetWork()->IsDue(uiOther, OUTING_FREE) && IsOutingTo(uiWho, uiVehicle, GetHomeCell(uiOther)))
		{
			psWant->Init(PTA_Visit, OUTING_STRENGTH, ITEM_NONE, BL_Need, CN_Company, uiOther);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A park or a yard that's further than they'd walk.  False if they've no child to take or nothing to go in, or there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindFarPark(uint16 uiWho, SStepAt* psAt)
{
	SInt32Vec2	sCell;
	uint16		uiVehicle;
	int32		i;

	uiVehicle = FindOutingVehicle(uiWho);
	for (i = 0; (i < OUTING_TRIES) && (uiVehicle != BEHAVIOUR_NONE); i++)
	{
		sCell = GetAnyNear(GetHomeCell(uiWho), OUTING_FAR);
		if (msParts.pcPaths->IsYard(sCell.x, sCell.y) && msParts.pcPaths->IsWalkable(sCell.x, sCell.y) && IsOutingTo(uiWho, uiVehicle, sCell) && FindOutdoorPlace(uiWho, sCell, psAt))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody on foot goes to what they're to be driven in instead, if it's still where it was.  False if they can't turn round where they are.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::TurnTo(uint16 uiVehicle, uint16 uiWho)
{
	if ((mcDrives.GetState(uiVehicle) != DR_Taken) || mcDrives.IsRider(uiVehicle, uiWho) || !mcWalkers.IsWalking(uiWho) || mcWalkers.IsCrossing(uiWho) || mcWalkers.IsAboard(uiWho))
	{
		return false;
	}
	SetPlace(uiWho, mcWalkers.GetPlace(uiWho));
	mcWalkers.Stop(uiWho);
	Follow(uiWho);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A parent with nothing to do plays with a child of theirs who's playing, or puts one to bed who's just gone.  A child plays, with a
// brother or sister who does already if there's one.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindFamily(uint16 uiWho, SWant* psWant)
{
	SHousehold*	psHousehold;
	SDoing*		psDoing;
	uint16		uiChild;
	uint16		uiTask;
	bool		bChild;

	if ((GetCreature(uiWho)->uiAge == CAG_Teen) || !IsHome(uiWho) || !IsTaskAtRest(psWant->uiTask))
	{
		return;
	}
	bChild = GetCreature(uiWho)->uiAge == CAG_Child;
	if (bChild && (Random(1, CHILD_SITS_ONE_IN) == 1))
	{
		return;
	}
	psHousehold = GetHouseholdOf(uiWho);
	for (uiChild = psHousehold->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		if ((uiChild == uiWho) || (GetCreature(uiChild)->uiAge != CAG_Child) || !IsHome(uiChild) || mcSteps.IsFree(uiChild) || mcWalkers.IsWalking(uiChild) || (!bChild && IsSeenTo(uiWho, uiChild)) || mcWaiting.IsPastJam(uiWho, GetPlace(uiChild)))
		{
			continue;
		}
		psDoing = mcSteps.Get(uiChild);
		uiTask = BEHAVIOUR_NONE;
		if ((psDoing->sWant.uiTask == PTA_PlayOnFloor) && (bChild || (Random(1, CHILD_PLAY_ONE_IN) == 1)))
		{
			uiTask = PTA_PlayWith;
		}
		else if (!bChild && (psDoing->sWant.uiTask == PTA_GoToBed) && IsAsleep(uiChild) && (GetYears(uiChild) < BED_YOUNGER) && ((uint16)(muiNow - psDoing->uiBegan) <= BED_LATE))
		{
			uiTask = PTA_SeeToBed;
		}
		if (uiTask != BEHAVIOUR_NONE)
		{
			psWant->Init(uiTask, bChild ? PLAY_STRENGTH : CHILD_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, uiChild);
			return;
		}
	}
	if (bChild)
	{
		FindPlay(uiWho, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the floor at home, if there's somewhere that nobody has.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindPlay(uint16 uiWho, SWant* psWant)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint16		uiHome;

	uiHome = GetCreature(uiWho)->uiHome;
	for (uiSpot = msParts.pcHomes->FindTaskSpot(uiHome, PTA_PlayOnFloor); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindTaskSpot(uiHome, PTA_PlayOnFloor, uiSpot))
	{
		psSpot = GetSpot(uiSpot);
		if (mpOffers->CanTake(psSpot->uiOffer, uiWho, muiNow) && MayTake(uiWho, psSpot->uiOffer))
		{
			psWant->Init(PTA_PlayOnFloor, PLAY_STRENGTH, psSpot->uiOffer, BL_Task, 0, BEHAVIOUR_NONE);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another of the household plays with a child or puts it to bed already.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsSeenTo(uint16 uiWho, uint16 uiChild)
{
	SHousehold*	psHousehold;
	SDoing*		psDoing;
	uint16		uiOther;

	psHousehold = GetHouseholdOf(uiChild);
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		psDoing = mcSteps.Get(uiOther);
		if ((uiOther != uiWho) && ((psDoing->sWant.uiTask == PTA_PlayWith) || (psDoing->sWant.uiTask == PTA_SeeToBed)) && (psDoing->sWant.sReason.uiWho == uiChild))
		{
			return true;
		}
	}
	return false;
}
