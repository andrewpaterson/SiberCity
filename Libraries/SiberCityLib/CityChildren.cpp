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


#define CHILD_LOOKS		20		//Ticks between looks at whether there's a child to come along.
#define CHILD_NEAR		40		//Game cells from what they'd go in, as they'd have to come back to it.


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
			if ((GetCreature(uiChild)->uiAge == CAG_Child) && (GetCreature(uiChild)->uiLife == CLF_Well) && !mcDrives.IsRider(uiVehicle, uiChild))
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
			GetInvite(uiChild)->Init();
			Decide(uiChild);
			Follow(uiChild);
		}
		return;
	}
	if (!MayBring(uiVehicle, uiChild))
	{
		return;
	}
	if (!IsBroughtBy(uiDriver, uiChild) && ((IsSettingOutToShop(uiDriver) && !IsAnyBroughtBy(uiDriver)) || (IsFetched(uiDriver, uiChild) && !IsSameWay(uiChild, uiDriver))))
	{
		BringChild(uiDriver, uiChild);
		return;
	}
	if (!mcWalkers.IsWalking(uiChild))
	{
		return;
	}
	if (IsBroughtBy(uiDriver, uiChild) && IsDoneOut(uiDriver) && !IsSameWay(uiChild, uiDriver) && !mcWalkers.IsCrossing(uiChild))
	{
		mpSteps->Get(uiChild)->sPlace = GetCreature(uiChild)->sHome;		//It never got to the shop.
		TurnTo(uiVehicle, uiChild);
	}
	else if (IsSameWay(uiChild, uiDriver))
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

	if ((GetCreature(uiChild)->uiAge != CAG_Child) || (GetCreature(uiChild)->uiLife != CLF_Well) || mcDrives.IsRider(uiVehicle, uiChild) || !mcDrives.HasRoom(uiVehicle) || mcWalkers.IsAboard(uiChild))
	{
		return false;
	}
	psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace);
	return GetCellsApart(msParts.pcWays->GetStreetCell(GetPlace(uiChild)), SInt32Vec2(psPlace->uiX, psPlace->uiY)) <= CHILD_NEAR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsSettingOutToShop(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpSteps->GetStep(this, uiWho);
	return (GetTaskOf(uiWho) == PTA_Shop) && (psStep != NULL) && (psStep->uiAct == TA_Go) && (psStep->uiAt == PAT_Goods);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever shops has what they came for, or whoever fetches a child has it with them, so that they're on the way home.  Or they aren't at
// it any more.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsDoneOut(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpSteps->GetStep(this, uiWho);
	return ((GetTaskOf(uiWho) != PTA_Shop) && (GetTaskOf(uiWho) != PTA_Fetch)) || (psStep == NULL) || (psStep->uiAt == PAT_Larder) || (psStep->uiAt == CAT_Home) || (psStep->uiAct == PAC_Unpack) || (psStep->uiAct == PAC_Drop);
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
	return ((GetTaskOf(uiDriver) == PTA_Escort) && (GetThem(uiDriver) == uiChild) && (GetTaskOf(uiChild) == PTA_Study) && !IsAtPost(uiChild)) ||
		(IsFetched(uiDriver, uiChild) && mcWalkers.IsWalking(uiChild) && IsSameWay(uiChild, uiDriver));
}
bool CCityBehaviour::IsFetched(uint16 uiWho, uint16 uiChild) { return (GetTaskOf(uiWho) == PTA_Fetch) && (GetThem(uiWho) == uiChild) && IsDoneOut(uiWho) && !IsAtPost(uiChild); }
bool CCityBehaviour::IsBroughtBy(uint16 uiWho, uint16 uiChild) { return (GetInvite(uiChild)->uiTask == PTA_GoAlong) && (GetInvite(uiChild)->uiBy == uiWho); }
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
// Whether there's a child to wait for, who's on the way to it or is still to come.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWithChild(uint16 uiVehicle, uint16 uiDriver)
{
	uint16	uiChild;

	if (!IsChildrensDriver(uiVehicle, uiDriver))
	{
		return false;
	}
	for (uiChild = GetHouseholdOf(uiDriver)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		if ((GetCreature(uiChild)->uiAge == CAG_Child) && mcDrives.IsRider(uiVehicle, uiChild))
		{
			return true;
		}
	}
	return IsChildComing(uiVehicle, uiDriver);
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
		if ((GetCreature(uiChild)->uiAge == CAG_Child) && (IsBroughtBy(uiWho, uiChild) || (IsSettingOutToShop(uiWho) && IsHome(uiChild) && !IsAsleep(uiChild)) ||
			(mcWalkers.IsWalking(uiChild) && mcWalkers.IsWalking(uiWho) && (GetCellsApart(GetPlaceCell(GetPlace(uiChild)), GetPlaceCell(GetPlace(uiWho))) <= CHILD_NEAR) && IsSameWay(uiChild, uiWho))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A child who's been fetched comes home, and one at home with nothing on comes along to the shops.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::BringChild(uint16 uiWho, uint16 uiChild) { return (IsFetched(uiWho, uiChild) || (IsHome(uiChild) && IsFreeToAsk(uiChild) && !IsDueSoon(uiChild))) && Invite(uiWho, uiChild, PTA_GoAlong, BEHAVIOUR_NONE); }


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

