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
#include "CityChildren.h"
#include "ShopTables.h"


#define CHILD_LOOKS			20				//Ticks between looks at whether there's a child to come along.
#define CHILD_NEAR			40				//Game cells from what they'd go in, as they'd have to come back to it.
#define ALONG_RESTED		60				//Of 255: a child who's more tired than this stays at home.
#define ALONG_FILLS			180				//Hunger: what a meal out does for a child, as for anybody.
#define OUTING_FROM			(8 * 60)		//A parent with a small child, and something to go in.
#define OUTING_UNTIL		(17 * 60 + 30)	//It takes them an hour or more to get there.
#define OUTING_FREE			180				//Minutes until they're due anywhere.
#define OUTING_ONE_IN		2				//Of the half hours that they've nothing else to do in.
#define OUTING_STRENGTH		14				//A little more than a stroll by themselves.
#define OUTING_NEAR			45				//Game cells from home: they'd walk to anything nearer,
#define OUTING_FAR			120				//and it's at most this far.
#define OUTING_WALK			20				//The same on foot from where they park,
#define OUTING_FETCH		25				//and from home to what they go in.
#define OUTING_HUNGRY		150				//They eat out if they're no fuller than this,
#define OUTING_KEEPS		40				//and have this left when they've paid for two.
#define OUTING_TRIES		80				//Any places that they think of, for a park.
#define CHILD_STRENGTH		30				//Of playing with a child of theirs or putting it to bed.
#define BED_YOUNGER			9				//Years.
#define BED_LATE			12				//Minutes after which a child's asleep already.
#define CHILD_PLAY_ONE_IN	3				//Of the times that they've nothing to do.
#define PLAY_STRENGTH		12				//Of a child playing rather than sitting about.
#define CHILD_SITS_ONE_IN	3				//Of the times that a child would play.
#define ALONE_YOUNGER		9				//Years: a child who's younger keeps off by themselves.
#define TOYS_BY				577u			//Mixes a household with the day, for which toy it is.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityChildren::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Those with something of theirs that they've taken, or drive.
//
//////////////////////////////////////////////////////////////////////////
void CCityChildren::Pass(void)
{
	uint16	uiVehicle;
	uint16	uiDriver;
	uint16	uiChild;
	size	ui;

	if (mpcPeople->GetTicks() % CHILD_LOOKS != 0)
	{
		return;
	}
	for (ui = 0; ui < mpcPeople->GetDrives()->NumTaken(); ui++)
	{
		uiVehicle = mpcPeople->GetDrives()->GetTakenVehicle(ui);
		uiDriver = mpcPeople->GetDrives()->GetDriver(uiVehicle);
		if (!IsChildrensDriver(uiVehicle, uiDriver))
		{
			continue;
		}
		for (uiChild = mpcPeople->GetHouseholdOf(uiDriver)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcPeople->GetHouseholds()->GetNext(uiChild))
		{
			if ((mpcPeople->GetCreature(uiChild)->uiAge == CAG_Child) && mpcPeople->IsWell(uiChild) && !mpcPeople->GetDrives()->IsRider(uiVehicle, uiChild))
			{
				PassOf(uiVehicle, uiDriver, uiChild);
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
void CCityChildren::PassOf(uint16 uiVehicle, uint16 uiDriver, uint16 uiChild)
{
	if (mpcPeople->GetDrives()->GetState(uiVehicle) != DR_Taken)
	{
		if ((mpcPeople->GetDrives()->GetState(uiVehicle) == DR_Driving) && IsBroughtBy(uiDriver, uiChild) && !IsDoneOut(uiDriver) && !mpcPeople->GetWalkers()->IsAboard(uiChild) && !mpcPeople->GetWalkers()->IsCrossing(uiChild))
		{
			mpcPeople->GetInvites()->Get(uiChild)->Init();
			mpcPeople->Decide(uiChild);
			mpcPeople->Follow(uiChild);
		}
		return;
	}
	if (!MayBring(uiVehicle, uiChild))
	{
		return;
	}
	if (!IsBroughtBy(uiDriver, uiChild) && ((IsSettingOut(uiDriver) && !IsAnyBroughtBy(uiDriver)) || (IsFetched(uiDriver, uiChild) && !mpcPeople->GetTogether()->IsSameWay(uiChild, uiDriver))))
	{
		Bring(uiDriver, uiChild);
		return;
	}
	if (!mpcPeople->GetWalkers()->IsWalking(uiChild))
	{
		return;
	}
	if (IsBroughtBy(uiDriver, uiChild) && IsDoneOut(uiDriver) && !mpcPeople->GetTogether()->IsSameWay(uiChild, uiDriver) && !mpcPeople->GetWalkers()->IsCrossing(uiChild))
	{
		mpcPeople->GetSteps()->Get(uiChild)->sPlace = mpcPeople->GetCreature(uiChild)->sHome;		//It never got to the shop.
		TurnTo(uiVehicle, uiChild);
	}
	else if (mpcPeople->GetTogether()->IsSameWay(uiChild, uiDriver))
	{
		TurnTo(uiVehicle, uiChild);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's one of a household that drives something of theirs, and not for their work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::IsChildrensDriver(uint16 uiVehicle, uint16 uiDriver)
{
	return (uiDriver != BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwnerKind == VO_Household) && (mpcPeople->GetCreature(uiDriver)->uiAge >= CAG_Grown) && (mpcPeople->GetPerson(uiDriver)->uiHousehold != BEHAVIOUR_NONE) &&
		(mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwner == mpcPeople->GetPerson(uiDriver)->uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a child of theirs could still get to a vehicle that there's room in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::MayBring(uint16 uiVehicle, uint16 uiChild)
{
	SParkingPlace*	psPlace;

	if ((mpcPeople->GetCreature(uiChild)->uiAge != CAG_Child) || !mpcPeople->IsWell(uiChild) || mpcPeople->GetDrives()->IsRider(uiVehicle, uiChild) || !mpcPeople->GetDrives()->HasRoom(uiVehicle) || mpcPeople->GetWalkers()->IsAboard(uiChild))
	{
		return false;
	}
	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	return GetCellsApart(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiChild)), SInt32Vec2(psPlace->uiX, psPlace->uiY)) <= CHILD_NEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// What a parent may have a small child along for, and what the child's at meanwhile.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::IsTaskWithChild(uint16 uiTask) { return (uiTask == PTA_Shop) || (uiTask == PTA_Fetch) || IsTaskOut(uiTask); }
bool CCityChildren::IsTaskOut(uint16 uiTask) { return (uiTask == PTA_Stroll) || IsMealOut(uiTask) || (uiTask == PTA_Visit); }
bool CCityChildren::IsMealOut(uint16 uiTask) { return (uiTask == PTA_EatOut) || (uiTask == PTA_EatAtStall); }
bool CCityChildren::IsAlongTask(uint16 uiTask) { return (uiTask == PTA_GoAlong) || (uiTask == PTA_SitAlong); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they've just set about going to a shop, to a park or for a walk, to eat out or to see a friend.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::IsSettingOut(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Go))
	{
		return false;
	}
	if (mpcPeople->GetTaskOf(uiWho) == PTA_Shop)
	{
		return mpcPeople->GetSteps()->Get(uiWho)->uiStep == 0;
	}
	return IsTaskOut(mpcPeople->GetTaskOf(uiWho)) && (mpcPeople->GetSteps()->Get(uiWho)->uiStep == 0) && !mpcPeople->GetWalkers()->Get(uiWho)->bJogs;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever shops has what they came for, whoever fetches a child has it with them or whoever's out for a walk has been there, so that they're
// on the way home.  Or they aren't at it any more.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::IsDoneOut(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	return !IsTaskWithChild(mpcPeople->GetTaskOf(uiWho)) || (psStep == NULL) || (psStep->uiAt == PAT_Larder) || (psStep->uiAt == CAT_Home) || (psStep->uiAct == PAC_Unpack) || (psStep->uiAct == PAC_Drop);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a child's on its way to school with whoever takes it, or has been asked along by them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::IsChildSettingOut(uint16 uiDriver, uint16 uiChild)
{
	if (IsBroughtBy(uiDriver, uiChild))
	{
		return true;
	}
	return ((mpcPeople->GetTaskOf(uiDriver) == PTA_Escort) && (mpcPeople->GetThem(uiDriver) == uiChild) && (mpcPeople->GetTaskOf(uiChild) == PTA_Study) && !mpcPeople->GetWork()->IsAtPost(uiChild)) ||
		(IsFetched(uiDriver, uiChild) && mpcPeople->GetWalkers()->IsWalking(uiChild) && mpcPeople->GetTogether()->IsSameWay(uiChild, uiDriver));
}
bool CCityChildren::IsFetched(uint16 uiWho, uint16 uiChild) { return (mpcPeople->GetTaskOf(uiWho) == PTA_Fetch) && (mpcPeople->GetThem(uiWho) == uiChild) && IsDoneOut(uiWho) && !mpcPeople->GetWork()->IsAtPost(uiChild); }
bool CCityChildren::IsBroughtBy(uint16 uiWho, uint16 uiChild) { return IsAlongTask(mpcPeople->GetInvites()->Get(uiChild)->uiTask) && (mpcPeople->GetInvites()->Get(uiChild)->uiBy == uiWho); }
bool CCityChildren::IsAnyBroughtBy(uint16 uiWho)
{
	uint16	uiChild;

	for (uiChild = mpcPeople->GetHouseholdOf(uiWho)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcPeople->GetHouseholds()->GetNext(uiChild))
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
bool CCityChildren::IsComing(uint16 uiVehicle, uint16 uiDriver)
{
	uint16	uiChild;

	if (!IsChildrensDriver(uiVehicle, uiDriver))
	{
		return false;
	}
	for (uiChild = mpcPeople->GetHouseholdOf(uiDriver)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcPeople->GetHouseholds()->GetNext(uiChild))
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
bool CCityChildren::HasToBring(uint16 uiWho)
{
	uint16	uiChild;

	if ((mpcPeople->GetCreature(uiWho)->uiAge < CAG_Grown) || (mpcPeople->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE))
	{
		return false;
	}
	if ((mpcPeople->GetTaskOf(uiWho) == PTA_Escort) || (mpcPeople->GetTaskOf(uiWho) == PTA_Fetch))
	{
		return true;
	}
	for (uiChild = mpcPeople->GetHouseholdOf(uiWho)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcPeople->GetHouseholds()->GetNext(uiChild))
	{
		if ((mpcPeople->GetCreature(uiChild)->uiAge == CAG_Child) && (IsBroughtBy(uiWho, uiChild) || (IsSettingOut(uiWho) && mpcPeople->IsHome(uiChild) && !mpcPeople->IsAsleep(uiChild)) ||
			(mpcPeople->GetWalkers()->IsWalking(uiChild) && mpcPeople->GetWalkers()->IsWalking(uiWho) && (GetCellsApart(GetPlaceCell(mpcPeople->GetPlace(uiChild)), GetPlaceCell(mpcPeople->GetPlace(uiWho))) <= CHILD_NEAR) && mpcPeople->GetTogether()->IsSameWay(uiChild, uiWho))))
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
bool CCityChildren::MayComeAlong(uint16 uiChild)
{
	return (mpcPeople->GetCreature(uiChild)->uiAge == CAG_Child) && mpcPeople->IsHome(uiChild) && mpcPeople->GetInvites()->IsFreeToAsk(uiChild) && !mpcPeople->IsDueSoon(uiChild) && !mpcPeople->IsNight(uiChild) && (mpcPeople->GetCreature(uiChild)->auiLevels[CN_Tiredness] >= ALONG_RESTED);
}
bool CCityChildren::Bring(uint16 uiWho, uint16 uiChild)
{
	bool	bSits;

	bSits = IsMealOut(mpcPeople->GetTaskOf(uiWho)) || (mpcPeople->GetTaskOf(uiWho) == PTA_Visit);
	return (IsFetched(uiWho, uiChild) || MayComeAlong(uiChild)) && mpcPeople->GetInvites()->Add(uiWho, uiChild, (uint16)(bSits ? PTA_SitAlong : PTA_GoAlong), BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// As it sits down it has something to eat too, if that's what they came for, and whoever it lives with pays.
//
//////////////////////////////////////////////////////////////////////////
void CCityChildren::SatAlong(uint16 uiWho)
{
	uint32	uiOffer;
	uint16	uiThem;
	uint16	uiShop;

	uiThem = mpcPeople->GetThem(uiWho);
	uiOffer = ((uiThem != BEHAVIOUR_NONE) && IsMealOut(mpcPeople->GetTaskOf(uiThem))) ? mpcPeople->GetSteps()->Get(uiThem)->sWant.uiOffer : ITEM_NONE;
	uiShop = (uiOffer != ITEM_NONE) ? mpcPeople->GetOffers()->Get(uiOffer)->uiArea : (uint16)BEHAVIOUR_NONE;
	if ((uiShop != BEHAVIOUR_NONE) && mpcPeople->PayFor(uiWho, mpcPeople->GetFoodOrders()->GetFoodPrice(uiShop), MW_Shops))
	{
		mpcPeople->Meet(uiWho, CN_Hunger, ALONG_FILLS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a parent at home could go out in with a small child who's there too and has nothing on, or BEHAVIOUR_NONE.  The scooter, if there's a car
// too.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::IsTakingOut(uint16 uiWho) { return IsTaskOut(mpcPeople->GetTaskOf(uiWho)) && IsSettingOut(uiWho) && HasToBring(uiWho); }
uint16 CCityChildren::FindOutingVehicle(uint16 uiWho)
{
	uint16	uiVehicle;
	uint16	uiFound;
	uint16	uiChild;
	int32	i;

	if ((mpcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (mpcPeople->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || !mpcPeople->IsHome(uiWho) || (mpcPeople->GetDrives()->GetWays() == NULL))
	{
		return BEHAVIOUR_NONE;
	}
	for (uiChild = mpcPeople->GetHouseholdOf(uiWho)->uiFirst; (uiChild != BEHAVIOUR_NONE) && !MayComeAlong(uiChild); uiChild = mpcPeople->GetHouseholds()->GetNext(uiChild))
	{
	}
	uiFound = BEHAVIOUR_NONE;
	for (i = 0; (i < HOUSEHOLD_VEHICLES) && (uiChild != BEHAVIOUR_NONE); i++)
	{
		uiVehicle = mpcPeople->GetVehicles()->GetOneOf(mpcPeople->GetPerson(uiWho)->uiHousehold, i);
		if ((uiVehicle != BEHAVIOUR_NONE) && (mpcPeople->GetDrives()->GetState(uiVehicle) == DR_None) && mpcPeople->GetDrives()->MayDrive(uiWho, uiVehicle) && mpcPeople->GetDrives()->MayRide(uiWho, uiVehicle) && !mpcPeople->GetGivenLifts()->IsTaxiInUse(uiVehicle, uiWho) && (mpcPeople->GetStolenCars()->FindCar(uiVehicle) == NULL) &&
			(GetCellsApart(mpcPeople->GetHomeCell(uiWho), mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace)->sCell) <= OUTING_FETCH))
		{
			uiFound = ((uiFound == BEHAVIOUR_NONE) || (mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind == VK_Scooter)) ? uiVehicle : uiFound;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd as soon take a child out as go on with that: they've nothing on, or only a pastime at home.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::IsPastime(uint16 uiTask)
{
	return IsTaskAtRest(uiTask) || (uiTask == PTA_Television) || (uiTask == PTA_Read) || (uiTask == PTA_Music) || (uiTask == PTA_Terminal) || (uiTask == PTA_PlayWith);
}


//////////////////////////////////////////////////////////////////////////
//
// Now and then they take a small child further than they'd walk: out to eat if they're hungry, or else to a friend of theirs who's at home or to a
// park, which FindStroll finds for them.
//
//////////////////////////////////////////////////////////////////////////
void CCityChildren::FindOuting(uint16 uiWho, SWant* psWant)
{
	uint16	uiVehicle;
	uint8	uiStrength;
	bool	bMeal;

	bMeal = psWant->uiTask == PTA_EatAtHome;
	if ((!bMeal && !IsPastime(psWant->uiTask)) || (mpcPeople->GetCreature(uiWho)->uiUnwell != 0) || (mpcPeople->GetMinuteOfDay() < OUTING_FROM) || (mpcPeople->GetMinuteOfDay() >= OUTING_UNTIL) || mpcPeople->IsNight(uiWho) || mpcPeople->GetFoodOrders()->IsWaitingIn(uiWho) || mpcPeople->GetWork()->IsDue(uiWho, OUTING_FREE) || mpcPeople->GetWork()->IsDue(uiWho, OUTING_FREE / 2) ||
		!mpcPeople->GetOutdoors()->IsMindedToGoOut(uiWho, OUTING_ONE_IN))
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
	mpcPeople->DressFirst(uiWho, psWant);
}
bool CCityChildren::IsOutingTo(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sTo)
{
	int32	iFar;

	iFar = GetCellsApart(mpcPeople->GetHomeCell(uiWho), sTo);
	return (iFar >= OUTING_NEAR) && (iFar <= OUTING_FAR) && mpcPeople->GetDrives()->HasPlaceNear(uiVehicle, sTo, OUTING_WALK);
}


//////////////////////////////////////////////////////////////////////////
//
// Any of the restaurants and stalls that are open, from one of its own on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::FindFarMeal(uint16 uiWho, uint16 uiVehicle, SWant* psWant)
{
	uint32	uiOffer;
	uint16	uiShop;
	uint16	uiShops;
	uint16	uiArea;
	uint16	ui;
	bool	bStall;

	if (mpcPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] > OUTING_HUNGRY)
	{
		return false;
	}
	uiShops = (uint16)(mpcPeople->GetParts()->pcHomes->NumAreas() - mpcPeople->GetParts()->pcHomes->NumDwellings());
	uiShop = (uint16)(HashMix32(uiWho + (uint32)mpcPeople->GetDay() * 6007) % Greater((int32)uiShops, 1));
	for (ui = 0; ui < uiShops; ui++)
	{
		uiShop = (uint16)((uiShop + 1) % uiShops);
		uiArea = (uint16)(uiShop + mpcPeople->GetParts()->pcHomes->NumDwellings());
		bStall = (uiArea >= mpcPeople->GetParts()->pcHomes->GetFirstStall()) && (uiArea < mpcPeople->GetParts()->pcHomes->GetOutdoors());
		if (!mpcPeople->GetShops()->IsOpen(uiArea, (uint8)(bStall ? SV_Stall : SV_Eating)) || !IsOutingTo(uiWho, uiVehicle, mpcPeople->GetParts()->pcHomes->GetShopDoor(uiArea)))
		{
			continue;
		}
		uiOffer = mpcPeople->GetShops()->FindOfferIn(uiWho, uiArea, (uint8)(bStall ? SV_Stall : SV_Eating), (uint16)(bStall ? BEHAVIOUR_NONE : PTA_EatOut));
		if ((uiOffer != ITEM_NONE) && mpcPeople->MayTake(uiWho, uiOffer) && (mpcPeople->GetHouseholdOf(uiWho)->iMoney >= 2 * (int32)mpcPeople->GetPrice(uiOffer) + OUTING_KEEPS))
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
bool CCityChildren::FindFarFriend(uint16 uiWho, uint16 uiVehicle, SWant* psWant)
{
	uint16	uiOther;
	uint8	ui;

	for (ui = 0; ui < TIES_EACH; ui++)
	{
		uiOther = mpcPeople->GetLiked(uiWho, ui, TIE_LIKED);
		if ((uiOther != BEHAVIOUR_NONE) && (mpcPeople->GetPerson(uiOther)->uiHousehold != mpcPeople->GetPerson(uiWho)->uiHousehold) && mpcPeople->IsHome(uiOther) && !mpcPeople->IsAsleep(uiOther) && !mpcPeople->GetWork()->IsDue(uiOther, OUTING_FREE) && IsOutingTo(uiWho, uiVehicle, mpcPeople->GetHomeCell(uiOther)))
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
bool CCityChildren::FindFarPark(uint16 uiWho, SStepAt* psAt)
{
	SInt32Vec2	sCell;
	uint16		uiVehicle;
	int32		i;

	uiVehicle = FindOutingVehicle(uiWho);
	for (i = 0; (i < OUTING_TRIES) && (uiVehicle != BEHAVIOUR_NONE); i++)
	{
		sCell = mpcPeople->GetOutdoors()->GetAnyNear(mpcPeople->GetHomeCell(uiWho), OUTING_FAR);
		if (mpcPeople->GetParts()->pcPaths->IsYard(sCell.x, sCell.y) && mpcPeople->GetParts()->pcPaths->IsWalkable(sCell.x, sCell.y) && IsOutingTo(uiWho, uiVehicle, sCell) && mpcPeople->GetOutdoors()->FindPlace(uiWho, sCell, psAt))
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
bool CCityChildren::TurnTo(uint16 uiVehicle, uint16 uiWho)
{
	if ((mpcPeople->GetDrives()->GetState(uiVehicle) != DR_Taken) || mpcPeople->GetDrives()->IsRider(uiVehicle, uiWho) || !mpcPeople->GetWalkers()->IsWalking(uiWho) || mpcPeople->GetWalkers()->IsCrossing(uiWho) || mpcPeople->GetWalkers()->IsAboard(uiWho))
	{
		return false;
	}
	mpcPeople->SetPlace(uiWho, mpcPeople->GetWalkers()->GetPlace(uiWho));
	mpcPeople->GetWalkers()->Stop(uiWho);
	mpcPeople->Follow(uiWho);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A parent with nothing to do plays with a child of theirs who's playing, or puts one to bed who's just gone.  A child plays, with a
// brother or sister who does already if there's one.
//
//////////////////////////////////////////////////////////////////////////
void CCityChildren::FindFamily(uint16 uiWho, SWant* psWant)
{
	SHousehold*	psHousehold;
	SDoing*		psDoing;
	uint16		uiChild;
	uint16		uiTask;
	bool		bChild;

	if ((mpcPeople->GetCreature(uiWho)->uiAge == CAG_Teen) || !mpcPeople->IsHome(uiWho) || !IsTaskAtRest(psWant->uiTask))
	{
		return;
	}
	bChild = mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child;
	if (bChild && (mpcPeople->Random(1, CHILD_SITS_ONE_IN) == 1))
	{
		return;
	}
	psHousehold = mpcPeople->GetHouseholdOf(uiWho);
	for (uiChild = psHousehold->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcPeople->GetHouseholds()->GetNext(uiChild))
	{
		if ((uiChild == uiWho) || (mpcPeople->GetCreature(uiChild)->uiAge != CAG_Child) || !mpcPeople->IsHome(uiChild) || mpcPeople->GetSteps()->IsFree(uiChild) || mpcPeople->GetWalkers()->IsWalking(uiChild) || (!bChild && IsSeenTo(uiWho, uiChild)) || mpcPeople->GetWaiting()->IsPastJam(uiWho, mpcPeople->GetPlace(uiChild)))
		{
			continue;
		}
		psDoing = mpcPeople->GetSteps()->Get(uiChild);
		uiTask = BEHAVIOUR_NONE;
		if ((psDoing->sWant.uiTask == PTA_PlayOnFloor) && (bChild || (mpcPeople->Random(1, CHILD_PLAY_ONE_IN) == 1)))
		{
			uiTask = PTA_PlayWith;
		}
		else if (!bChild && (psDoing->sWant.uiTask == PTA_GoToBed) && mpcPeople->IsAsleep(uiChild) && (mpcPeople->GetYears(uiChild) < BED_YOUNGER) && ((uint16)(mpcPeople->GetNow() - psDoing->uiBegan) <= BED_LATE))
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
void CCityChildren::FindPlay(uint16 uiWho, SWant* psWant)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint16		uiHome;

	uiHome = mpcPeople->GetCreature(uiWho)->uiHome;
	for (uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiHome, PTA_PlayOnFloor); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(uiHome, PTA_PlayOnFloor, uiSpot))
	{
		psSpot = mpcPeople->GetSpot(uiSpot);
		if (mpcPeople->GetOffers()->CanTake(psSpot->uiOffer, uiWho, mpcPeople->GetNow()) && mpcPeople->MayTake(uiWho, psSpot->uiOffer))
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
bool CCityChildren::IsSeenTo(uint16 uiWho, uint16 uiChild)
{
	SHousehold*	psHousehold;
	SDoing*		psDoing;
	uint16		uiOther;

	psHousehold = mpcPeople->GetHouseholdOf(uiChild);
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcPeople->GetHouseholds()->GetNext(uiOther))
	{
		psDoing = mpcPeople->GetSteps()->Get(uiOther);
		if ((uiOther != uiWho) && ((psDoing->sWant.uiTask == PTA_PlayWith) || (psDoing->sWant.uiTask == PTA_SeeToBed)) && (psDoing->sWant.sReason.uiWho == uiChild))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're a young child, carry a baby or have a child beside them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::HasAlong(uint16 uiWho)
{
	uint16	uiOther;
	size	ui;

	if ((mpcPeople->GetTended(uiWho) != BEHAVIOUR_NONE) || (mpcPeople->GetYears(uiWho) < ALONE_YOUNGER))
	{
		return true;
	}
	for (ui = 0; ui < mpcPeople->GetWalkers()->GetCompany()->NumAtSides(); ui++)
	{
		uiOther = mpcPeople->GetWalkers()->GetCompany()->GetAtSide(ui);
		if (mpcPeople->GetWalkers()->GetCompany()->IsBeside(uiOther) && (mpcPeople->GetWalkers()->Get(uiOther)->uiBeside == uiWho) && (mpcPeople->GetCreature(uiOther)->uiAge == CAG_Child))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a household plays with toys.
//
//////////////////////////////////////////////////////////////////////////
bool CCityChildren::IsChildIn(uint16 uiHousehold)
{
	uint16	uiWho;

	for (uiWho = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcPeople->GetHouseholds()->GetNext(uiWho))
	{
		if (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What a child who's playing on the floor has in its hands, an EValuable: another toy each day, and never one that a brother or a sister has.
// VALUABLE_NONE if they aren't playing or there's none for them.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityChildren::FindToy(uint16 uiWho)
{
	const STaskStep*	psStep;
	uint64				uiHas;
	uint16				uiHousehold;
	uint16				uiOther;
	uint8				auiToys[VA_Bonsai - VA_Ball];
	uint8				uiThing;
	int32				iToys;
	int32				iBefore;

	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	uiHousehold = mpcPeople->GetPerson(uiWho)->uiHousehold;
	if ((mpcPeople->GetTaskOf(uiWho) != PTA_PlayOnFloor) || (psStep == NULL) || (psStep->uiAct != TA_Do) || (uiHousehold == BEHAVIOUR_NONE))
	{
		return VALUABLE_NONE;
	}
	uiHas = mpcPeople->GetBelongings()->Get(uiHousehold);
	iToys = 0;
	for (uiThing = VA_Ball; uiThing < VA_Bonsai; uiThing++)
	{
		if ((uiHas & ((uint64)1 << uiThing)) != 0)
		{
			auiToys[iToys] = uiThing;
			iToys++;
		}
	}
	iBefore = 0;
	for (uiOther = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; (uiOther != uiWho) && (uiOther != BEHAVIOUR_NONE); uiOther = mpcPeople->GetHouseholds()->GetNext(uiOther))
	{
		iBefore += (mpcPeople->GetCreature(uiOther)->uiAge == CAG_Child) ? 1 : 0;
	}
	return (iBefore < iToys) ? auiToys[(HashMix32(uiHousehold * TOYS_BY + (uint32)mpcPeople->GetDay()) + iBefore) % iToys] : (uint8)VALUABLE_NONE;
}

