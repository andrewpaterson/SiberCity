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
#include "CityTraffic.h"
#include "DriveWays.h"


#define LIFT_WARD_FAR		40		//Game cells to a ward that whoever's that ill can walk.
#define LIFT_AMBULANCE_FAR	160		//That one comes from,
#define LIFT_TAXI_FAR		160		//and that a taxi does,
#define LIFT_RANK_NEAR		20		//unless its rank's so near that they walk there.
#define LIFT_TAXI_NEAR		100		//That nobody takes one for.
#define LIFT_TAXI_CHANCE	60		//Out of 100 who'd get there sooner by one.
#define LIFT_FARE_LEAST		3		//What it costs,
#define LIFT_FARE_CELLS		20		//and one more for each so many game cells.
#define LIFT_FARES_SAVED	8		//They've as much as so many of them.
#define LIFT_TICKS_ANY		1500	//As a drive takes, however far it is, with the wait for it,
#define LIFT_TICKS_CELL		6		//and for each game cell.
#define LIFT_BY_VEHICLE		20		//Game cells from who drives it that it's parked.
#define LIFT_PARK_FAR		70		//From where they are, or are going, that it stops for them,
#define LIFT_PARK_WALK		100		//and as far as they walk for that.
#define LIFT_COMFORT		1500	//Ticks later than any other way that they'd still sooner be driven.
#define LIFT_KEPT_TO		170		//How much whoever's called for one wants to wait for it: they'd leave it for little else.
#define LIFT_BESIDE			12		//As near as the two are when they've met.
#define LIFT_DUE			60		//Minutes that whoever drives a taxi has left to work.  An ambulance's go as long as they're there.
#define LIFT_WAIT_MOST		360		//Minutes, and then they go by themselves.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumLifts(void) { return masLifts.NumElements(); }
SLift* CCityBehaviour::GetLift(size ui) { return masLifts.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever waits to be driven, and whoever's to drive them.  NULL if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
SLift* CCityBehaviour::FindLiftOf(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masLifts.NumElements(); ui++)
	{
		if (masLifts.Get(ui)->uiWho == uiWho)
		{
			return masLifts.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SLift* CCityBehaviour::FindLiftFor(uint16 uiDriver)
{
	size	ui;

	for (ui = 0; ui < masLifts.NumElements(); ui++)
	{
		if (masLifts.Get(ui)->uiDriver == uiDriver)
		{
			return masLifts.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's driven in it.  Those who drive it by day and by night may both be at work.
//
//////////////////////////////////////////////////////////////////////////
SLift* CCityBehaviour::FindLiftIn(uint16 uiVehicle)
{
	size	ui;

	for (ui = 0; ui < masLifts.NumElements(); ui++)
	{
		if (masLifts.Get(ui)->uiVehicle == uiVehicle)
		{
			return masLifts.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What they're about to get into, BEHAVIOUR_NONE for most.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetLiftVehicle(uint16 uiWho)
{
	SLift*	psLift;

	psLift = FindLiftOf(uiWho);
	return ((psLift != NULL) && psLift->bGoing) ? psLift->uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody else is out at work with it, so that whoever they live with can't have it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsTaxiInUse(uint16 uiVehicle, uint16 uiWho)
{
	uint16	uiPost;
	uint16	uiDriver;
	int32	iShift;

	for (iShift = 0; iShift < VEHICLE_SHIFTS; iShift++)
	{
		uiPost = mcVehicles.Get(uiVehicle)->auiPosts[iShift];
		uiDriver = (uiPost != BEHAVIOUR_NONE) ? GetPost(uiPost)->uiWho : (uint16)BEHAVIOUR_NONE;
		if ((uiDriver != BEHAVIOUR_NONE) && (uiDriver != uiWho) && (GetTaskOf(uiDriver) == PTA_DriveTaxi))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell of the streets by where they'd go for what they want.  False for what's done anywhere.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindWantedCell(uint16 uiWho, const SWant* psWant, SInt32Vec2* psDest)
{
	if (psWant->uiTask == CTA_GoHome)
	{
		*psDest = GetHomeCell(uiWho);
		return true;
	}
	if (psWant->uiOffer == ITEM_NONE)
	{
		return false;
	}
	*psDest = msParts.pcWays->GetStreetCell(mpOffers->Get(psWant->uiOffer)->sPlace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of those who've no car, are by themselves and have the money for it take a taxi, if it's far and they'd be there about as soon.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsForTaxi(uint16 uiWho, const SWant* psWant, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	int32	iFar;
	int32	iOtherwise;

	iFar = GetCellsApart(sFrom, sTo);
	if ((iFar < LIFT_TAXI_NEAR) || (GetCreature(uiWho)->uiAge != CAG_Grown) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (psWant->sReason.uiWho != BEHAVIOUR_NONE) ||
		(mcVehicles.GetOf(GetPerson(uiWho)->uiHousehold) != BEHAVIOUR_NONE) || (GetWorkVehicle(uiWho) != BEHAVIOUR_NONE) || (GetAppointment(uiWho)->uiWith != BEHAVIOUR_NONE) ||
		(HashMix32(muiSeed * 251 + uiWho * 31 + muiDay) % 100 >= LIFT_TAXI_CHANCE) || (GetHouseholdOf(uiWho)->iMoney < (LIFT_FARE_LEAST + iFar / LIFT_FARE_CELLS) * LIFT_FARES_SAVED))
	{
		return false;
	}
	iOtherwise = GetFarByAny(uiWho, sFrom, sTo, iFar * PATTERN_SIZE) * WALK_CELL_TICKS / PATTERN_SIZE;
	return 2 * LIFT_TICKS_ANY + iFar * LIFT_TICKS_CELL < iOtherwise + LIFT_COMFORT;
}


//////////////////////////////////////////////////////////////////////////
//
// They're at their post with what they drive beside them, with nobody to drive yet and long enough left to work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsFreeForFare(uint16 uiDriver, uint16 uiVehicle, uint16 uiTask)
{
	SParkingPlace*	psPlace;

	if ((uiDriver == BEHAVIOUR_NONE) || (GetTaskOf(uiDriver) != uiTask) || IsGoing(uiDriver) || !IsAtPost(uiDriver) || (mcDrives.GetDriver(uiVehicle) != BEHAVIOUR_NONE) || (FindLiftIn(uiVehicle) != NULL) || !IsDue(uiDriver, (uint16)((uiTask == PTA_DriveAmbulance) ? 0 : LIFT_DUE)))
	{
		return false;
	}
	psPlace = mcVehicles.GetPlace(mcVehicles.Get(uiVehicle)->uiPlace);
	return GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(GetPlace(uiDriver))) <= LIFT_BY_VEHICLE * 2;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest who's free to drive somebody from a game cell of the streets.  BEHAVIOUR_NONE if there's none near enough.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindLiftBy(SInt32Vec2 sFrom, uint16 uiTask, int32 iFar)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiBest;
	uint16			uiPost;
	uint16			ui;
	int32			iShift;
	int32			iAway;

	uiBest = BEHAVIOUR_NONE;
	for (ui = 0; ui < mcVehicles.NumVehicles(); ui++)
	{
		psVehicle = mcVehicles.Get(ui);
		for (iShift = 0; iShift < VEHICLE_SHIFTS; iShift++)
		{
			uiPost = psVehicle->auiPosts[iShift];
			if ((uiPost == BEHAVIOUR_NONE) || (GetPost(uiPost)->uiTask != uiTask))
			{
				continue;
			}
			iAway = GetCellsApart(sFrom, msParts.pcWays->GetStreetCell(GetPost(uiPost)->sPlace));
			if ((iAway < iFar) && IsFreeForFare(GetPost(uiPost)->uiWho, ui, uiTask))
			{
				iFar = iAway;
				uiBest = GetPost(uiPost)->uiWho;
			}
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Where it can stop, near enough to somewhere to walk the rest.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindLiftStop(uint16 uiVehicle, SInt32Vec2 sNear, SInt32Vec2* psDest)
{
	uint16	uiPlace;

	uiPlace = mcVehicles.FindPlaceFor(uiVehicle, sNear, LIFT_PARK_FAR, false);
	if (uiPlace == BEHAVIOUR_NONE)
	{
		return false;
	}
	*psDest = mcDrives.GetWays()->GetFoot(uiPlace)->sCell;
	return msParts.pcPaths->IsWithin(*psDest, sNear, LIFT_PARK_WALK) && mcDrives.CanBeDrivenTo(uiVehicle, *psDest, LIFT_PARK_WALK);
}


//////////////////////////////////////////////////////////////////////////
//
// They wait to be driven instead of going by themselves, if there's somebody to do it: an ambulance's driver for whoever's to lie in a
// ward, or a taxi's.  What they want is kept for when they're met.  Those who wait for one already go on with that.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::CallLift(uint16 uiWho, SWant* psWant)
{
	SLift		sLift;
	SLift*		psLift;
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	bool		bWard;

	if ((psWant->uiTask == BEHAVIOUR_NONE) || (mcDrives.GetWays() == NULL))
	{
		return;
	}
	psLift = FindLiftOf(uiWho);
	if (psLift != NULL)
	{
		if ((psWant->uiTask == psLift->sWant.uiTask) && (GetTaskOf(uiWho) == PTA_AwaitLift))
		{
			psWant->Init();
		}
		return;
	}
	bWard = psWant->uiTask == PTA_LieInWard;
	if ((!bWard && (psWant->uiTask != CTA_GoHome) && (psWant->uiOffer == ITEM_NONE)) || mcWalkers.IsWalking(uiWho) || (!mpSteps->IsFree(uiWho) && !psWant->BreaksIn(&mpSteps->Get(uiWho)->sWant)) || !FindWantedCell(uiWho, psWant, &sTo))
	{
		return;
	}
	sFrom = msParts.pcWays->GetStreetCell(GetPlace(uiWho));
	if (bWard ? (GetCellsApart(sFrom, sTo) < LIFT_WARD_FAR) : !IsForTaxi(uiWho, psWant, sFrom, sTo))
	{
		return;
	}
	sLift.uiDriver = FindLiftBy(sFrom, (uint16)(bWard ? PTA_DriveAmbulance : PTA_DriveTaxi), bWard ? LIFT_AMBULANCE_FAR : LIFT_TAXI_FAR);
	if ((sLift.uiDriver == BEHAVIOUR_NONE) || (sLift.uiDriver == uiWho))
	{
		return;
	}
	sLift.uiVehicle = mcVehicles.GetOfPost(GetPerson(sLift.uiDriver)->uiPost);
	sLift.bFetched = bWard || (GetCellsApart(sFrom, GetPlaceCell(GetPlace(sLift.uiDriver))) > LIFT_RANK_NEAR);
	if (!FindLiftStop(sLift.uiVehicle, sTo, &sLift.sMeet))
	{
		return;
	}
	if (!sLift.bFetched)
	{
		sLift.sMeet = GetPlaceCell(GetPlace(sLift.uiDriver));
	}
	else if (!FindLiftStop(sLift.uiVehicle, sFrom, &sLift.sMeet))
	{
		return;
	}
	sLift.sMeet = bWard ? sFrom : sLift.sMeet;		//Whoever's that ill only goes down to the street.
	sLift.sWant = *psWant;
	sLift.uiSince = GetMinuteOfAll();
	sLift.uiWho = uiWho;
	sLift.bMet = false;
	sLift.bGoing = false;
	masLifts.Add(&sLift);
	psWant->uiTask = PTA_AwaitLift;
	psWant->uiOffer = ITEM_NONE;
	psWant->uiStrength = (uint8)Greater(psWant->uiStrength, LIFT_KEPT_TO);
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever drives the taxi, or where it's to stop for them if they're to be fetched.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindLiftPlace(uint16 uiWho, SStepAt* psAt)
{
	SLift*	psLift;
	SPlace	sPlace;

	psLift = FindLiftOf(uiWho);
	if (psLift == NULL)
	{
		return false;
	}
	psAt->sPlace = psLift->bFetched ? GetStreetPlace(psLift->sMeet) : GetPlace(psLift->uiDriver);
	if (mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace) && mcStanding.Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside whoever's to be fetched.  Those who come to them are waited for.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindFare(uint16 uiWho, SStepAt* psAt)
{
	SLift*	psLift;
	SPlace	sPlace;

	psLift = FindLiftFor(uiWho);
	if (psLift == NULL)
	{
		return false;
	}
	psAt->sPlace = GetPlace(uiWho);
	if (psLift->bFetched)
	{
		psAt->sPlace = GetStreetPlace(psLift->sMeet);
		if (mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace) && mcStanding.Take(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's to be driven is beside them, or isn't coming any more.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsFareHere(uint16 uiDriver)
{
	SLift*	psLift;

	psLift = FindLiftFor(uiDriver);
	if ((psLift == NULL) || (GetTaskOf(psLift->uiWho) != PTA_AwaitLift))
	{
		return true;
	}
	return !IsGoing(psLift->uiWho) && (GetCellsApart(GetPlaceCell(GetPlace(uiDriver)), GetPlaceCell(GetPlace(psLift->uiWho))) <= LIFT_BESIDE);
}


//////////////////////////////////////////////////////////////////////////
//
// They've met.  An ambulance goes back without whoever isn't there, and a taxi waits longer.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::TakeFare(uint16 uiWho)
{
	if ((FindLiftFor(uiWho) == NULL) || !IsFareHere(uiWho))
	{
		return false;
	}
	FindLiftFor(uiWho)->bMet = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where it'd be parked, near where whoever's being driven wants to go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindFareTo(uint16 uiWho, SStepAt* psAt)
{
	SLift*		psLift;
	SInt32Vec2	sTo;

	psLift = FindLiftFor(uiWho);
	if ((psLift == NULL) || !psLift->bMet || !FindWantedCell(psLift->uiWho, &psLift->sWant, &sTo))
	{
		return false;
	}
	if (!FindLiftStop(psLift->uiVehicle, sTo, &sTo))
	{
		return false;
	}
	psAt->sPlace = GetStreetPlace(sTo);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// They go for what they wanted.  False if they don't any more, or can't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::GoWithoutLift(SLift* psLift)
{
	SWant	sStrong;

	if (GetTaskOf(psLift->uiWho) != PTA_AwaitLift)
	{
		return false;
	}
	sStrong = psLift->sWant;
	sStrong.uiStrength = 255;
	sStrong.sReason.uiLevel = BL_Reaction;
	if ((psLift->sWant.uiOffer != ITEM_NONE) && !mpOffers->CanTake(psLift->sWant.uiOffer, psLift->uiWho, muiNow))
	{
		return false;
	}
	return mpSteps->BreakIn(this, psLift->uiWho, &sStrong) && Begin(psLift->uiWho, &psLift->sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// False once there's no more to see to: they've gone, together or not.  Whoever's met sets out when what they're to go in is taken, so
// that they go to it as whoever drives does.  A taxi's paid when it leaves.  Whoever can't have what they wanted any more goes home,
// and doesn't stand there waiting for nobody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::PassLift(SLift* psLift)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	uint16		uiFare;
	bool		bTaken;

	bTaken = mcDrives.GetDriver(psLift->uiVehicle) == psLift->uiDriver;
	if (psLift->bGoing)
	{
		if (!bTaken)
		{
			return false;
		}
		if (!mcDrives.IsUnderWay(psLift->uiVehicle))
		{
			return true;
		}
		if (mcDrives.IsRider(psLift->uiVehicle, psLift->uiWho) && (GetTaskOf(psLift->uiDriver) == PTA_DriveTaxi) && FindWantedCell(psLift->uiWho, &psLift->sWant, &sTo))
		{
			sFrom = msParts.pcWays->GetStreetCell(GetPost(GetPerson(psLift->uiDriver)->uiPost)->sPlace);
			uiFare = (uint16)(LIFT_FARE_LEAST + GetCellsApart(sFrom, sTo) / LIFT_FARE_CELLS);
			if (PayFor(psLift->uiWho, uiFare))
			{
				EarnCash(psLift->uiDriver, uiFare);
			}
		}
		return false;
	}
	if (GetTaskOf(psLift->uiWho) != PTA_AwaitLift)
	{
		return false;
	}
	if (!IsFareTask(GetTaskOf(psLift->uiDriver)) || (GetMinuteOfAll() - psLift->uiSince > LIFT_WAIT_MOST))
	{
		if (!GoWithoutLift(psLift))
		{
			TurnHome(psLift->uiWho);
		}
		return false;
	}
	if (psLift->bMet && bTaken)
	{
		psLift->bGoing = true;
		if (GoWithoutLift(psLift))
		{
			return true;
		}
		TurnHome(psLift->uiWho);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Before anything that's driven has its turn, so that whoever comes along is among those it waits for.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassLifts(void)
{
	size	ui;

	for (ui = masLifts.NumElements(); ui > 0; ui--)
	{
		if (!PassLift(masLifts.Get(ui - 1)))
		{
			masLifts.RemoveAt(ui - 1);
		}
	}
}
