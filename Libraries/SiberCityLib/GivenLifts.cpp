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
#include "GivenLifts.h"
#include "SavedItems.h"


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
#define LIFT_WARD_KEPT_TO	235		//The same for an ambulance, that nothing they need makes them get up from.
#define LIFT_MET			12		//As near as the two are when they've met.
#define LIFT_DUE			60		//Minutes that whoever drives a taxi has left to work.  An ambulance's go as long as they're there.
#define LIFT_BED_KEPT		30		//Minutes longer that a bed's kept for whoever an ambulance is called for.
#define LIFT_CALL			230		//How much somebody wants to call one for whom they live with,
#define LIFT_CALL_MOST		60		//and minutes that it may take.
#define LIFT_CARRIED		200		//How much whoever's on a stretcher wants to be: more than anything but what they're brought for.
#define LIFT_BROUGHT		255		//And how much whoever pushes it wants to.
#define LIFT_WAIT_MOST		360		//Minutes, and then they go by themselves.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CGivenLifts::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masLifts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CGivenLifts::Kill(void) { masLifts.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masLifts); }
bool CGivenLifts::Read(CFileReader* pcFile) { return ReadItems(pcFile, &masLifts, UINT16_MAX); }
void CGivenLifts::Make(void) { masLifts.ReInit(); }
void CGivenLifts::Add(SLift* psLift) { masLifts.Add(psLift); }
void CGivenLifts::Remove(SLift* psLift) { masLifts.RemoveAt((size)(psLift - masLifts.Get(0))); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CGivenLifts::NumLifts(void) { return masLifts.NumElements(); }
SLift* CGivenLifts::GetLift(size ui) { return masLifts.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever waits to be driven, and whoever's to drive them.  NULL if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
SLift* CGivenLifts::FindLiftOf(uint16 uiWho)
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
SLift* CGivenLifts::FindLiftFor(uint16 uiDriver)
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
SLift* CGivenLifts::FindLiftIn(uint16 uiVehicle)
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
// An ambulance is on its way to whoever's ill or hurt, or about to set off with them, or a police car to somebody who's wanted or hurt.  There's no hurry
// for the dead.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::IsCalledOut(uint16 uiVehicle, uint16 uiDriver)
{
	SLift*	psLift;

	psLift = FindLiftIn(uiVehicle);
	return ((psLift != NULL) && psLift->bWard && !mpcPeople->IsDead(psLift->uiWho)) || mpcPeople->IsHurryingTo(uiDriver);
}


//////////////////////////////////////////////////////////////////////////
//
// They've come for somebody with an ambulance, and have what they'll carry them on.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::HasStretcher(uint16 uiWho)
{
	SLift*	psLift;

	psLift = FindLiftFor(uiWho);
	return (psLift != NULL) && psLift->bWard && psLift->bDriven;
}


//////////////////////////////////////////////////////////////////////////
//
// Who pushes the stretcher that they're on, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGivenLifts::GetCarrierOf(uint16 uiWho)
{
	SLift*	psLift;

	psLift = (mpcPeople->GetTaskOf(uiWho) == PTA_BeCarried) ? FindLiftOf(uiWho) : NULL;
	return (psLift != NULL) ? psLift->uiDriver : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::IsAwaitingLift(uint16 uiWho)
{
	uint16	uiTask;

	uiTask = mpcPeople->GetTaskOf(uiWho);
	return (uiTask == PTA_AwaitLift) || IsAwaitingAmbulanceTask(uiTask) || (uiTask == PTA_LieHurt) || (uiTask == PTA_BeDead);
}


//////////////////////////////////////////////////////////////////////////
//
// What they're about to get into, BEHAVIOUR_NONE for most.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGivenLifts::GetLiftVehicle(uint16 uiWho)
{
	SLift*	psLift;

	if (mpcPeople->GetTaskOf(uiWho) == PTA_BeHeld)
	{
		return mpcPeople->GetCases()->GetHeldIn(uiWho);
	}
	if (mpcPeople->GetTaskOf(uiWho) == PTA_Job)
	{
		return mpcPeople->GetJobs()->GetCarOf(uiWho, false);
	}
	psLift = FindLiftOf(uiWho);
	return ((psLift != NULL) && psLift->bGoing) ? psLift->uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody else is out at work with it, so that whoever they live with can't have it.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::IsTaxiInUse(uint16 uiVehicle, uint16 uiWho)
{
	uint16	uiDriver;
	int32	iShift;

	for (iShift = 0; iShift < VEHICLE_SHIFTS; iShift++)
	{
		uiDriver = mpcPeople->GetCrewOf(uiVehicle, iShift);
		if ((uiDriver != BEHAVIOUR_NONE) && (uiDriver != uiWho) && (mpcPeople->GetTaskOf(uiDriver) == PTA_DriveTaxi))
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
bool CGivenLifts::FindWantedCell(uint16 uiWho, const SWant* psWant, SInt32Vec2* psDest)
{
	if (psWant->uiTask == CTA_GoHome)
	{
		*psDest = mpcPeople->GetHomeCell(uiWho);
		return true;
	}
	if (psWant->uiOffer == ITEM_NONE)
	{
		return false;
	}
	*psDest = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetOffers()->Get(psWant->uiOffer)->sPlace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of those who've no car, are by themselves and have the money for it take a taxi, if it's far and they'd be there about as soon.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::IsForTaxi(uint16 uiWho, const SWant* psWant, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	int32	iFar;
	int32	iOtherwise;

	iFar = GetCellsApart(sFrom, sTo);
	if ((iFar < LIFT_TAXI_NEAR) || (mpcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (mpcPeople->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (psWant->sReason.uiWho != BEHAVIOUR_NONE) ||
		(mpcPeople->GetVehicles()->GetOf(mpcPeople->GetPerson(uiWho)->uiHousehold) != BEHAVIOUR_NONE) || (mpcPeople->GetRounds()->GetVehicle(uiWho) != BEHAVIOUR_NONE) || (mpcPeople->GetAppointments()->Get(uiWho)->uiWith != BEHAVIOUR_NONE) ||
		(HashMix32(mpcPeople->GetSeed() * 251 + uiWho * 31 + mpcPeople->GetDay()) % 100 >= LIFT_TAXI_CHANCE) || (mpcPeople->GetHouseholdOf(uiWho)->iMoney < (LIFT_FARE_LEAST + iFar / LIFT_FARE_CELLS) * LIFT_FARES_SAVED))
	{
		return false;
	}
	iOtherwise = mpcPeople->GetWayTimes()->GetFarByAny(uiWho, sFrom, sTo, iFar * PATTERN_SIZE) * WALK_CELL_TICKS / PATTERN_SIZE;
	return 2 * LIFT_TICKS_ANY + iFar * LIFT_TICKS_CELL < iOtherwise + LIFT_COMFORT;
}


//////////////////////////////////////////////////////////////////////////
//
// They're at their post with what they drive beside them, with nobody to drive yet and long enough left to work.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::IsFreeForFare(uint16 uiDriver, uint16 uiVehicle, uint16 uiTask)
{
	SParkingPlace*	psPlace;

	if ((uiDriver == BEHAVIOUR_NONE) || (mpcPeople->GetTaskOf(uiDriver) != uiTask) || !mpcPeople->GetOnCall()->IsWaiting(uiDriver) || (mpcPeople->GetDrives()->GetDriver(uiVehicle) != BEHAVIOUR_NONE) || (FindLiftIn(uiVehicle) != NULL) || !mpcPeople->GetWork()->IsDue(uiDriver, (uint16)((uiTask == PTA_DriveAmbulance) ? 0 : LIFT_DUE)))
	{
		return false;
	}
	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	return GetCellsApart(SInt32Vec2(psPlace->uiX, psPlace->uiY), GetPlaceCell(mpcPeople->GetPlace(uiDriver))) <= LIFT_BY_VEHICLE * 2;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest who's free to drive somebody from a game cell of the streets.  BEHAVIOUR_NONE if there's none near enough.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGivenLifts::FindLiftBy(SInt32Vec2 sFrom, uint16 uiTask, int32 iFar)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiBest;
	uint16			uiPost;
	uint16			ui;
	int32			iShift;
	int32			iAway;

	uiBest = BEHAVIOUR_NONE;
	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = mpcPeople->GetVehicles()->Get(ui);
		for (iShift = 0; iShift < VEHICLE_SHIFTS; iShift++)
		{
			uiPost = psVehicle->auiPosts[iShift];
			if ((uiPost == BEHAVIOUR_NONE) || (mpcPeople->GetWork()->Get(uiPost)->uiTask != uiTask))
			{
				continue;
			}
			iAway = GetCellsApart(sFrom, mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetWork()->Get(uiPost)->sPlace));
			if ((iAway < iFar) && IsFreeForFare(mpcPeople->GetWork()->Get(uiPost)->uiWho, ui, uiTask))
			{
				iFar = iAway;
				uiBest = mpcPeople->GetWork()->Get(uiPost)->uiWho;
			}
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Where it can stop, near enough to somewhere to walk the rest: farther off for whoever's carried, as nobody else comes for them.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::FindLiftStop(uint16 uiVehicle, SInt32Vec2 sNear, SInt32Vec2* psDest, bool bFetched)
{
	uint16	uiPlace;

	uiPlace = bFetched ? mpcPeople->GetDrives()->FindPlaceForHurt(uiVehicle, sNear, DRIVE_FETCHED_WALK) : mpcPeople->GetVehicles()->FindPlaceFor(uiVehicle, sNear, LIFT_PARK_FAR, false);
	if (uiPlace == BEHAVIOUR_NONE)
	{
		return false;
	}
	*psDest = mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(uiPlace)->sCell;
	return bFetched || (mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(*psDest, sNear, LIFT_PARK_WALK) && mpcPeople->GetDrives()->CanBeDrivenTo(uiVehicle, *psDest, LIFT_PARK_WALK));
}


//////////////////////////////////////////////////////////////////////////
//
// They wait to be driven instead of going by themselves, if there's somebody to do it: an ambulance's driver for whoever's to lie in a
// ward, or a taxi's.  What they want is kept for when they're met.  Those who wait for one already go on with that.
//
//////////////////////////////////////////////////////////////////////////
void CGivenLifts::CallLift(uint16 uiWho, SWant* psWant)
{
	SLift		sLift;
	SLift*		psLift;
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	bool		bWard;

	memset(&sLift, 0, sizeof(SLift));
	if ((psWant->uiTask == BEHAVIOUR_NONE) || (mpcPeople->GetDrives()->GetWays() == NULL))
	{
		return;
	}
	psLift = FindLiftOf(uiWho);
	if (psLift != NULL)
	{
		if ((psWant->uiTask == psLift->sWant.uiTask) && IsAwaitingLift(uiWho))
		{
			psWant->Init();
		}
		return;
	}
	bWard = psWant->uiTask == PTA_LieInWard;
	if ((!bWard && (psWant->uiTask != CTA_GoHome) && (psWant->uiOffer == ITEM_NONE)) || mpcPeople->GetWalkers()->IsWalking(uiWho) || (!mpcPeople->GetSteps()->IsFree(uiWho) && !psWant->BreaksIn(&mpcPeople->GetSteps()->Get(uiWho)->sWant)) || !FindWantedCell(uiWho, psWant, &sTo))
	{
		return;
	}
	sFrom = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiWho));
	if (bWard ? (GetCellsApart(sFrom, sTo) < LIFT_WARD_FAR) : !IsForTaxi(uiWho, psWant, sFrom, sTo))
	{
		return;
	}
	sLift.uiDriver = FindLiftBy(sFrom, (uint16)(bWard ? PTA_DriveAmbulance : PTA_DriveTaxi), bWard ? LIFT_AMBULANCE_FAR : LIFT_TAXI_FAR);
	if ((sLift.uiDriver == BEHAVIOUR_NONE) || (sLift.uiDriver == uiWho))
	{
		return;
	}
	sLift.uiVehicle = mpcPeople->GetVehicles()->GetOfPost(mpcPeople->GetPerson(sLift.uiDriver)->uiPost);
	sLift.bFetched = bWard || (GetCellsApart(sFrom, GetPlaceCell(mpcPeople->GetPlace(sLift.uiDriver))) > LIFT_RANK_NEAR);
	if (!FindLiftStop(sLift.uiVehicle, sTo, &sLift.sMeet))
	{
		return;
	}
	if (!sLift.bFetched)
	{
		sLift.sMeet = GetPlaceCell(mpcPeople->GetPlace(sLift.uiDriver));
	}
	else if (!FindLiftStop(sLift.uiVehicle, sFrom, &sLift.sMeet))
	{
		return;
	}
	sLift.sMeet = bWard ? sFrom : sLift.sMeet;		//Whoever's that ill stays where they are.
	if (bWard)
	{
		mpcPeople->GetOffers()->Take(psWant->uiOffer, uiWho, mpcPeople->GetNow(), LIFT_BED_KEPT);
	}
	sLift.sWant = *psWant;
	sLift.uiSince = mpcPeople->GetMinuteOfAll();
	sLift.uiWho = uiWho;
	sLift.uiCaller = bWard ? FindCaller(uiWho) : (uint16)BEHAVIOUR_NONE;
	sLift.bWard = bWard;
	sLift.bDriven = false;
	sLift.bMet = false;
	sLift.bGoing = false;
	masLifts.Add(&sLift);
	psWant->uiTask = (uint16)(!bWard ? PTA_AwaitLift : ((sLift.uiCaller == uiWho) ? PTA_CallAndAwait : PTA_AwaitAmbulance));
	psWant->uiOffer = ITEM_NONE;
	psWant->uiStrength = (uint8)Greater(psWant->uiStrength, bWard ? LIFT_WARD_KEPT_TO : LIFT_KEPT_TO);
}


//////////////////////////////////////////////////////////////////////////
//
// Who runs to a telephone for somebody who's that ill: whoever's at home with them, up and well.  With nobody there they call for themselves, if
// there's a telephone where they are.  BEHAVIOUR_NONE if it's left to whoever's about.
//
//////////////////////////////////////////////////////////////////////////
uint16 CGivenLifts::FindCaller(uint16 uiWho)
{
	SWant	sCall;
	SStepAt	sPhone;
	uint16	uiArea;
	uint16	uiOther;

	uiArea = mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiWho));
	if (uiArea == BEHAVIOUR_NONE)
	{
		return BEHAVIOUR_NONE;
	}
	sCall.Init(PTA_CallAmbulance, LIFT_CALL, ITEM_NONE, BL_Reaction, PDU_Help, uiWho);
	for (uiOther = 0; mpcPeople->IsHome(uiWho) && (uiOther < mpcPeople->NumWhos()); uiOther++)
	{
		if ((uiOther != uiWho) && (mpcPeople->GetPerson(uiOther)->uiHousehold == mpcPeople->GetPerson(uiWho)->uiHousehold) && (mpcPeople->GetCreature(uiOther)->uiAge >= CAG_Child) && (mpcPeople->GetCreature(uiOther)->uiUnwell == 0) && mpcPeople->IsHome(uiOther) &&
			!mpcPeople->IsAsleep(uiOther) && !mpcPeople->GetWalkers()->IsWalking(uiOther) && mpcPeople->BeginNow(uiOther, &sCall))
		{
			return uiOther;
		}
	}
	return (mpcPeople->HasPhone(uiWho, uiArea, &sPhone) || mpcPeople->HasPhone(uiWho, mpcPeople->GetArea(uiArea)->uiShared, &sPhone)) ? uiWho : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives the ambulance hears of it.
//
//////////////////////////////////////////////////////////////////////////
void CGivenLifts::HasCalled(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masLifts.NumElements(); ui++)
	{
		if (masLifts.Get(ui)->uiCaller == uiWho)
		{
			masLifts.Get(ui)->uiCaller = BEHAVIOUR_NONE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's somebody for them to drive, and they've heard of it.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::IsCalledFor(uint16 uiDriver)
{
	SLift*	psLift;

	psLift = FindLiftFor(uiDriver);
	return (psLift != NULL) && (psLift->uiCaller == BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever drives the taxi, or where it's to stop for them if they're to be fetched.  Whoever waits for an ambulance lies in their own
// bed if they're at home, or else where they are.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::FindLiftPlace(uint16 uiWho, SStepAt* psAt)
{
	SLift*	psLift;
	SPlace	sPlace;
	uint32	uiBed;

	psLift = FindLiftOf(uiWho);
	if (psLift == NULL)
	{
		return false;
	}
	if (psLift->bWard)
	{
		uiBed = mpcPeople->IsHome(uiWho) ? mpcPeople->GetBed(uiWho) : HOME_SPOTS_NONE;
		psAt->sPlace = (uiBed != HOME_SPOTS_NONE) ? mpcPeople->GetSpot(uiBed)->sPlace : mpcPeople->GetPlace(uiWho);
		return true;
	}
	psAt->sPlace = psLift->bFetched ? GetStreetPlace(psLift->sMeet) : mpcPeople->GetPlace(psLift->uiDriver);
	if (mpcPeople->GetStanding()->FindFree(uiWho, psAt->sPlace, &sPlace) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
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
bool CGivenLifts::FindFare(uint16 uiWho, SStepAt* psAt)
{
	SLift*	psLift;
	SPlace	sPlace;

	psLift = FindLiftFor(uiWho);
	if (!IsCalledFor(uiWho))
	{
		return false;
	}
	psAt->sPlace = mpcPeople->GetPlace(uiWho);
	if (psLift->bFetched)
	{
		psAt->sPlace = psLift->bWard ? (mpcPeople->IsGoing(psLift->uiWho) ? mpcPeople->GetSteps()->Get(psLift->uiWho)->sPlace : mpcPeople->GetPlace(psLift->uiWho)) : GetStreetPlace(psLift->sMeet);
		if (mpcPeople->GetStanding()->FindFree(uiWho, psAt->sPlace, &sPlace) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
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
bool CGivenLifts::IsFareHere(uint16 uiDriver)
{
	SLift*	psLift;

	psLift = FindLiftFor(uiDriver);
	if ((psLift == NULL) || !IsAwaitingLift(psLift->uiWho))
	{
		return true;
	}
	return !mpcPeople->IsGoing(psLift->uiWho) && (GetCellsApart(GetPlaceCell(mpcPeople->GetPlace(uiDriver)), GetPlaceCell(mpcPeople->GetPlace(psLift->uiWho))) <= LIFT_MET);
}


//////////////////////////////////////////////////////////////////////////
//
// They've met.  An ambulance is driven back without whoever isn't there, and a taxi waits longer.  Whoever has somebody on a stretcher sees
// to nothing of their own until they've brought them.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::TakeFare(uint16 uiWho)
{
	SLift*	psLift;

	psLift = FindLiftFor(uiWho);
	if ((psLift == NULL) || !IsFareHere(uiWho) || (psLift->bWard && !LiftUp(psLift)))
	{
		return mpcPeople->GetTaskOf(uiWho) == PTA_DriveAmbulance;
	}
	psLift->bMet = true;
	if (psLift->bWard)
	{
		mpcPeople->GetSteps()->Get(uiWho)->sWant.uiStrength = LIFT_BROUGHT;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Onto the stretcher.  False if they aren't waiting any more.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::LiftUp(SLift* psLift)
{
	SWant	sCarried;

	if (!mpcPeople->IsWell(psLift->uiWho))
	{
		return IsAwaitingLift(psLift->uiWho) && mpcPeople->GetHurt()->PickUp(psLift->uiWho, psLift->uiDriver);
	}
	if (!IsAwaitingAmbulanceTask(mpcPeople->GetTaskOf(psLift->uiWho)))
	{
		return false;
	}
	sCarried.Init(PTA_BeCarried, LIFT_CARRIED, ITEM_NONE, BL_Reaction, PDU_Unwell, psLift->uiDriver);
	return mpcPeople->BeginNow(psLift->uiWho, &sCarried);
}


//////////////////////////////////////////////////////////////////////////
//
// Off the stretcher.  They go on with what they were brought for, or think again if somebody else has that by now.
//
//////////////////////////////////////////////////////////////////////////
void CGivenLifts::LayDown(SLift* psLift, SPlace sPlace)
{
	SWant	sStrong;

	if (mpcPeople->GetTaskOf(psLift->uiWho) != PTA_BeCarried)
	{
		return;
	}
	mpcPeople->SetPlace(psLift->uiWho, sPlace);
	if (!mpcPeople->IsWell(psLift->uiWho))
	{
		mpcPeople->GetSteps()->Drop(psLift->uiWho);		//They lie there until somebody else comes.
		return;
	}
	sStrong = psLift->sWant;
	sStrong.uiStrength = 255;
	sStrong.sReason.uiLevel = BL_Reaction;
	if (mpcPeople->GetSteps()->BreakIn(psLift->uiWho, &sStrong) && mpcPeople->GetOffers()->CanTake(psLift->sWant.uiOffer, psLift->uiWho, mpcPeople->GetNow()))
	{
		mpcPeople->Begin(psLift->uiWho, &psLift->sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where what they were brought for is.
//
//////////////////////////////////////////////////////////////////////////
void CGivenLifts::PutDownFare(uint16 uiWho)
{
	SLift*	psLift;
	SLift	sLift;

	psLift = FindLiftFor(uiWho);
	if ((psLift == NULL) || !psLift->bWard || !psLift->bMet)
	{
		return;
	}
	sLift = *psLift;
	Remove(psLift);
	if (mpcPeople->GetTaskOf(sLift.uiWho) != PTA_BeCarried)
	{
		return;
	}
	if (!mpcPeople->IsWell(sLift.uiWho))
	{
		mpcPeople->GetHurt()->PutDown(sLift.uiWho, &sLift.sWant);
		return;
	}
	LayDown(&sLift, mpcPeople->GetOffers()->CanTake(sLift.sWant.uiOffer, sLift.uiWho, mpcPeople->GetNow()) ? mpcPeople->GetOffers()->Get(sLift.sWant.uiOffer)->sPlace : mpcPeople->GetPlace(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's on it is wherever whoever pushes it is.  They're put down if that one gives up.  False once it's over.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::PassStretcher(SLift* psLift)
{
	if (mpcPeople->GetTaskOf(psLift->uiWho) != PTA_BeCarried)
	{
		return false;
	}
	if (mpcPeople->GetTaskOf(psLift->uiDriver) != PTA_DriveAmbulance)
	{
		LayDown(psLift, mpcPeople->GetPlace(psLift->uiDriver));
		return false;
	}
	mpcPeople->SetPlace(psLift->uiWho, mpcPeople->GetWalkers()->IsSeen(psLift->uiDriver) ? mpcPeople->GetWalkers()->GetPlace(psLift->uiDriver) : mpcPeople->GetPlace(psLift->uiDriver));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where it'd be parked, near where whoever's being driven wants to go.  A stretcher's brought right to the bed.  With nobody to bring an
// ambulance goes back where it belongs, and so it does with somebody who's died.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::FindFareTo(uint16 uiWho, SStepAt* psAt)
{
	SLift*		psLift;
	SInt32Vec2	sTo;
	SPlace		sPlace;

	psLift = FindLiftFor(uiWho);
	if ((mpcPeople->GetTaskOf(uiWho) == PTA_DriveAmbulance) && ((psLift == NULL) || !psLift->bMet || mpcPeople->IsDead(psLift->uiWho)))
	{
		psAt->sPlace = mpcPeople->GetWork()->GetOf(uiWho)->sPlace;
		return true;
	}
	if ((psLift == NULL) || !psLift->bMet || !FindWantedCell(psLift->uiWho, &psLift->sWant, &sTo))
	{
		return false;
	}
	if (psLift->bWard)
	{
		psAt->sPlace = mpcPeople->GetOffers()->Get(psLift->sWant.uiOffer)->sPlace;
		if (mpcPeople->GetStanding()->FindFree(uiWho, psAt->sPlace, &sPlace) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
		}
		return true;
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
bool CGivenLifts::GoWithoutLift(SLift* psLift)
{
	SWant	sStrong;

	if (!IsAwaitingLift(psLift->uiWho))
	{
		return false;
	}
	sStrong = psLift->sWant;
	sStrong.uiStrength = 255;
	sStrong.sReason.uiLevel = BL_Reaction;
	if ((psLift->sWant.uiOffer != ITEM_NONE) && !mpcPeople->GetOffers()->CanTake(psLift->sWant.uiOffer, psLift->uiWho, mpcPeople->GetNow()))
	{
		return false;
	}
	return mpcPeople->GetSteps()->BreakIn(psLift->uiWho, &sStrong) && mpcPeople->Begin(psLift->uiWho, &psLift->sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// False once there's no more to see to: they've gone, together or not.  Whoever's met sets out when what they're to go in is taken, so
// that they go to it as whoever drives does.  A taxi's paid when it leaves.  Whoever can't have what they wanted any more goes home,
// and doesn't stand there waiting for nobody.
//
//////////////////////////////////////////////////////////////////////////
bool CGivenLifts::PassLift(SLift* psLift)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	uint16		uiFare;
	bool		bTaken;

	bTaken = mpcPeople->GetDrives()->GetDriver(psLift->uiVehicle) == psLift->uiDriver;
	psLift->bDriven = psLift->bDriven || (bTaken && mpcPeople->GetDrives()->IsUnderWay(psLift->uiVehicle));
	if (psLift->bWard && (psLift->sWant.uiOffer != ITEM_NONE))
	{
		mpcPeople->GetOffers()->Keep(psLift->sWant.uiOffer, psLift->uiWho, mpcPeople->GetNow(), LIFT_BED_KEPT);
	}
	if ((psLift->uiCaller != BEHAVIOUR_NONE) && ((mpcPeople->GetMinuteOfAll() - psLift->uiSince > LIFT_CALL_MOST) || ((mpcPeople->GetTaskOf(psLift->uiCaller) != PTA_CallAmbulance) && (mpcPeople->GetMinuteOfAll() != psLift->uiSince) && (psLift->uiCaller != psLift->uiWho))))
	{
		psLift->uiCaller = BEHAVIOUR_NONE;		//Somebody else has by then.
	}
	if (psLift->bWard && psLift->bMet)
	{
		return PassStretcher(psLift);
	}
	if (psLift->bGoing)
	{
		if (!bTaken)
		{
			return false;
		}
		if (!mpcPeople->GetDrives()->IsUnderWay(psLift->uiVehicle))
		{
			return true;
		}
		if (mpcPeople->GetDrives()->IsRider(psLift->uiVehicle, psLift->uiWho) && (mpcPeople->GetTaskOf(psLift->uiDriver) == PTA_DriveTaxi) && FindWantedCell(psLift->uiWho, &psLift->sWant, &sTo))
		{
			sFrom = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetWork()->Get(mpcPeople->GetPerson(psLift->uiDriver)->uiPost)->sPlace);
			uiFare = (uint16)(LIFT_FARE_LEAST + GetCellsApart(sFrom, sTo) / LIFT_FARE_CELLS);
			if (mpcPeople->PayFor(psLift->uiWho, uiFare))
			{
				mpcPeople->EarnCash(psLift->uiDriver, uiFare);
			}
		}
		return false;
	}
	if (!IsAwaitingLift(psLift->uiWho))
	{
		return false;
	}
	if (((psLift->uiCaller == BEHAVIOUR_NONE) && !IsFareTask(mpcPeople->GetTaskOf(psLift->uiDriver))) || (mpcPeople->GetMinuteOfAll() - psLift->uiSince > LIFT_WAIT_MOST))
	{
		if (mpcPeople->IsWell(psLift->uiWho) && !GoWithoutLift(psLift))
		{
			mpcPeople->GetDoors()->TurnHome(psLift->uiWho);
		}
		return false;		//Another's sent to whoever's hurt.
	}
	if (psLift->bMet && bTaken)
	{
		psLift->bGoing = true;
		if (GoWithoutLift(psLift))
		{
			return true;
		}
		mpcPeople->GetDoors()->TurnHome(psLift->uiWho);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Before anything that's driven has its turn, so that whoever comes along is among those it waits for.
//
//////////////////////////////////////////////////////////////////////////
void CGivenLifts::NextMinute(void)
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
