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
// Which cars are stolen, where they're driven and left, and how whoever's they are have them back.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityCarThefts.h"
#include "CityMaker.h"
#include "CityPlaces.h"
#include "CityUnits.h"


#define CAR_CHANCE			96			//How much of which it is is chance, where 255 is how safe a street can be.
#define CAR_STARTS			80			//Of 100, how often they get it to go,
#define CAR_OPEN			15			//and how often it was left open.
#define RIDE_LEAST			70			//Game cells that it's driven, as the crow flies,
#define RIDE_MOST			240			//at most,
#define RIDE_TRIES			64			//and places that are looked at for it.
#define CAR_MISSED			60			//Minutes until whoever's it is finds it gone, at least,
#define CAR_MISSED_MORE		420			//and how much longer it can be.
#define CAR_FOUND			120			//The same until the police see it.
#define CAR_FOUND_MORE		960
#define CAR_TOWED			(3 * MINUTES_IN_DAY)	//That nobody has fetched it for.
#define CAR_TOWED_AT		(4 * 60)
#define CAR_TOWED_FAR		160			//Game cells from their home.
#define RUN_OVER_ONE_IN		25			//Minutes of a chase in which somebody is, if there's anybody that near.
#define RUN_OVER_NEAR		(TRAFFIC_CELL * 5 / 4)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStolenCars::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masCars.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStolenCars::Kill(void) { masCars.Kill(); }
bool CStolenCars::Write(CFileWriter* pcFile) { return masCars.Write(pcFile); }
bool CStolenCars::Read(CFileReader* pcFile) { return masCars.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// What becomes of a car that somebody's taken, or NULL if nobody has.
//
//////////////////////////////////////////////////////////////////////////
SStolenCar* CStolenCars::FindCar(uint16 uiVehicle)
{
	size	ui;

	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		if (masCars.Get(ui)->uiVehicle == uiVehicle)
		{
			return masCars.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CStolenCars::NumCars(void) const { return masCars.NumElements(); }
SStolenCar* CStolenCars::GetCar(size ui) { return masCars.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// What somebody has stolen and is driving, or is about to.  BEHAVIOUR_NONE if they haven't.
//
//////////////////////////////////////////////////////////////////////////
uint16 CStolenCars::GetCarTakenBy(uint16 uiWho)
{
	SCrime*	psCrime;

	if (mpcPeople->GetTaskOf(uiWho) == PTA_JobDrive)
	{
		return mpcPeople->GetJobs()->GetCarOf(uiWho, true);
	}
	psCrime = (mpcPeople->GetTaskOf(uiWho) == PTA_StealCar) ? mpcPeople->GetCrimes()->FindBy(uiWho) : NULL;
	return ((psCrime != NULL) && (psCrime->uiKind == CRM_CarTheft) && (psCrime->uiState == CRS_At) && (FindCar(psCrime->uiWhat) != NULL)) ? psCrime->uiWhat : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a household's own or a firm's van, that stands where it can be driven from with nobody about to go in it.  Not a
// visitor's, as they've no home here that it's brought back to.
//
//////////////////////////////////////////////////////////////////////////
bool CStolenCars::IsCarToSteal(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiFirst;

	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	if (((psVehicle->uiOwnerKind != VO_Household) && !mpcPeople->IsVanToSteal(uiVehicle)) || mpcPeople->GetVehicles()->IsTaxi(psVehicle) || mpcPeople->GetVehicles()->IsLent(psVehicle) || (mpcPeople->GetDrives()->GetState(uiVehicle) != DR_None) || !mpcPeople->GetDrives()->GetWays()->IsReached(psVehicle->uiPlace) || (FindCar(uiVehicle) != NULL))
	{
		return false;
	}
	if (mpcPeople->GetCrimes()->IsAt(CRM_CarTheft, uiVehicle))
	{
		return false;
	}
	uiFirst = mpcPeople->GetWhoseCar(uiVehicle);
	return (uiFirst != BEHAVIOUR_NONE) && (mpcPeople->GetVisitors()->Find(uiFirst) == NULL) && !mpcPeople->GetCrimes()->IsRobbedLately(uiFirst) && (mpcPeople->GetGrief()->GetSadness(uiFirst) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// One that's parked where a street doesn't feel safe, and one of those near who'd take it.
//
//////////////////////////////////////////////////////////////////////////
bool CStolenCars::FindCarTheft(SCrime* psDest)
{
	CArrayTemplate<uint16>	auiProne;
	SInt32Vec2				sCell;
	SPlace					sPlace;
	uint16					uiVehicle;
	uint16					uiBy;
	int32					iScore;
	int32					iBest;
	bool					bDark;
	bool					bVan;

	if (mpcPeople->GetDrives()->GetWays() == NULL)
	{
		return false;
	}
	bDark = mpcPeople->IsDark();
	auiProne.Init();
	mpcPeople->GetCrimes()->FindProne(&auiProne);
	iBest = INT32_MIN;
	for (uiVehicle = 0; uiVehicle < mpcPeople->GetVehicles()->NumVehicles(); uiVehicle++)
	{
		if (!IsCarToSteal(uiVehicle))
		{
			continue;
		}
		sCell = mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace)->sCell;
		iScore = (int32)(HashMix32(mpcPeople->GetMinuteOfAll() * 65599u + uiVehicle) % CAR_CHANCE) - mpcPeople->GetLayers()->GetSafety(sCell, bDark);
		if (iScore <= iBest)
		{
			continue;
		}
		sPlace = GetStreetPlace(sCell);
		uiBy = mpcPeople->GetCrimes()->FindShopThief(sPlace, &auiProne);
		bVan = mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwnerKind == VO_Work;
		if ((uiBy != BEHAVIOUR_NONE) && (bVan ? (mpcPeople->FindWorkshopPlace(uiBy, uiVehicle) != BEHAVIOUR_NONE) : (mpcPeople->GetPerson(uiBy)->uiHousehold != mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwner)))
		{
			iBest = iScore;
			psDest->uiWho = uiBy;
			psDest->uiWhat = uiVehicle;
			psDest->uiAgainst = mpcPeople->GetWhoseCar(uiVehicle);
			psDest->sPlace = sPlace;
		}
	}
	auiProne.Kill();
	return iBest != INT32_MIN;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere far enough off that it's worth the drive, with room for it, which the roads go to and home from again.  BEHAVIOUR_NONE if there isn't any.
//
//////////////////////////////////////////////////////////////////////////
uint16 CStolenCars::FindJoyRide(uint16 uiVehicle)
{
	SInt32Vec2	sFrom;
	uint16		uiPlace;
	uint32		uiChance;
	int32		iFar;
	int32		i;

	if (mpcPeople->GetVehicles()->NumOffRoads() == 0)
	{
		return BEHAVIOUR_NONE;
	}
	sFrom = mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace)->sCell;
	uiChance = mpcPeople->GetMinuteOfAll() * 131u + uiVehicle;
	for (i = 0; i < RIDE_TRIES; i++)
	{
		uiChance = HashMix32(uiChance + 1);
		uiPlace = (uint16)(uiChance % mpcPeople->GetVehicles()->NumOffRoads());
		if (!mpcPeople->GetVehicles()->IsFree(uiPlace) || !mpcPeople->GetDrives()->GetWays()->IsReached(uiPlace))
		{
			continue;
		}
		iFar = GetCellsApart(sFrom, mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(uiPlace)->sCell);
		if ((iFar >= RIDE_LEAST) && (iFar <= RIDE_MOST) && (mpcPeople->GetDrives()->GetWays()->GetRoutes()->GetTicks(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace, uiPlace) != INT32_MAX) && (mpcPeople->GetDrives()->GetWays()->GetRoutes()->GetTicks(uiPlace, mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace) != INT32_MAX))
		{
			return uiPlace;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Its door gives, or was left open.  It isn't theirs, but they drive it from now on.
//
//////////////////////////////////////////////////////////////////////////
uint8 CStolenCars::StartCar(SCrime* psCrime) { return StartCarTo(psCrime, BEHAVIOUR_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// To a place that's known already.  If that's BEHAVIOUR_NONE it's to a family's workshop for one of its people, or anywhere.
//
//////////////////////////////////////////////////////////////////////////
uint8 CStolenCars::StartCarTo(SCrime* psCrime, uint16 uiTo)
{
	SStolenCar	sCar;
	int32		iWay;

	if ((mpcPeople->GetDrives()->GetWays() == NULL) || (mpcPeople->GetDrives()->GetState(psCrime->uiWhat) != DR_None) || (FindCar(psCrime->uiWhat) != NULL))
	{
		return WI_None;
	}
	iWay = mpcPeople->Random(0, 99);
	sCar.uiGang = GANG_NONE;
	if (uiTo == BEHAVIOUR_NONE)
	{
		uiTo = mpcPeople->FindWorkshopPlace(psCrime->uiWho, psCrime->uiWhat);
		sCar.uiGang = (uiTo != BEHAVIOUR_NONE) ? mpcPeople->GetGangs()->GetOf(psCrime->uiWho) : (uint16)GANG_NONE;
	}
	sCar.uiTo = (iWay < CAR_STARTS) ? ((uiTo != BEHAVIOUR_NONE) ? uiTo : FindJoyRide(psCrime->uiWhat)) : (uint16)BEHAVIOUR_NONE;
	if (sCar.uiTo == BEHAVIOUR_NONE)
	{
		return WI_None;
	}
	sCar.uiVehicle = psCrime->uiWhat;
	sCar.uiBy = psCrime->uiWho;
	sCar.uiSince = mpcPeople->GetNow();
	sCar.uiState = SC_Taken;
	masCars.Add(&sCar);
	return (uint8)((iWay < CAR_OPEN) ? WI_Open : WI_Forced);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  Whoever's it is finds it gone some hours later, and tells the police.  They see it sooner or later where it was left, or as soon as
// they have whoever took it, and then it can be fetched.  If nobody can it's towed home by night, and a firm's van always is.  What a family has
// stolen isn't found unless whoever took it is caught: a van's emptied and left, and a car's sold.
//
//////////////////////////////////////////////////////////////////////////
void CStolenCars::NextMinute(void)
{
	SStolenCar*		psCar;
	uint16			uiFirst;
	uint16			uiAway;
	size			ui;
	bool			bVan;
	bool			bCaught;

	for (ui = masCars.NumElements(); ui > 0; ui--)
	{
		psCar = masCars.Get(ui - 1);
		uiFirst = mpcPeople->GetWhoseCar(psCar->uiVehicle);
		bVan = mpcPeople->GetVehicles()->Get(psCar->uiVehicle)->uiOwnerKind == VO_Work;
		bCaught = mpcPeople->GetCases()->FindOf(psCar->uiBy, CS_Caught) != NULL;
		if (uiFirst == BEHAVIOUR_NONE)
		{
			masCars.RemoveAt(ui - 1);
			continue;
		}
		uiAway = (uint16)(mpcPeople->GetNow() - psCar->uiSince);
		if ((psCar->uiState == SC_Taken) && ((uiAway >= CAR_MISSED + HashMix32(psCar->uiVehicle + (uint32)psCar->uiBy * 0x10000) % CAR_MISSED_MORE) || bCaught))
		{
			if (bVan && (psCar->uiGang != GANG_NONE) && !bCaught)
			{
				mpcPeople->EmptyVan(psCar);
				psCar->uiGang = GANG_NONE;
			}
			psCar->uiState = SC_Missed;
			psCar->uiSince = mpcPeople->GetNow();
			mpcPeople->GetCrimes()->AddRobbed(uiFirst, CRM_CarTheft);
		}
		else if ((psCar->uiState == SC_Missed) && (psCar->uiGang != GANG_NONE) && !bCaught)
		{
			if ((mpcPeople->GetMinuteOfDay() == CAR_TOWED_AT) && (mpcPeople->GetDrives()->GetState(psCar->uiVehicle) == DR_None) && mpcPeople->SellPainted(psCar))
			{
				masCars.RemoveAt(ui - 1);
			}
			else if (uiAway >= CAR_TOWED)
			{
				psCar->uiGang = GANG_NONE;		//Nobody would have it, so it's left.
			}
		}
		else if ((psCar->uiState == SC_Missed) && (mpcPeople->GetDrives()->GetState(psCar->uiVehicle) == DR_None) && ((uiAway >= CAR_FOUND + HashMix32(psCar->uiVehicle * 31u + psCar->uiBy) % CAR_FOUND_MORE) || bCaught))
		{
			psCar->uiState = SC_Found;
			psCar->uiSince = mpcPeople->GetNow();
		}
		else if ((psCar->uiState == SC_Found) && (bVan || (uiAway >= CAR_TOWED)) && (mpcPeople->GetMinuteOfDay() == CAR_TOWED_AT))
		{
			TowHome(psCar->uiVehicle, uiFirst);
			masCars.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To where there's room near where they live or to a van's own place, or it stays where it is.
//
//////////////////////////////////////////////////////////////////////////
void CStolenCars::TowHome(uint16 uiVehicle, uint16 uiWho)
{
	uint16	uiTo;

	if (mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwnerKind == VO_Work)
	{
		uiTo = mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwnPlace;
		uiTo = ((uiTo != BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->GetParked(uiTo) == BEHAVIOUR_NONE)) ? uiTo : (uint16)BEHAVIOUR_NONE;
	}
	else
	{
		uiTo = mpcPeople->HasHome(uiWho) ? mpcPeople->GetVehicles()->FindPlaceFor(uiVehicle, mpcPeople->GetHomeCell(uiWho), CAR_TOWED_FAR, false) : (uint16)BEHAVIOUR_NONE;
	}
	if ((uiTo != BEHAVIOUR_NONE) && (mpcPeople->GetDrives()->GetState(uiVehicle) == DR_None))
	{
		mpcPeople->GetCars()->Tow(uiVehicle, uiTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that's been found, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SStolenCar* CStolenCars::FindFoundCar(uint16 uiHousehold)
{
	SStolenCar*		psCar;
	SOwnedVehicle*	psVehicle;
	size			ui;

	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		psCar = masCars.Get(ui);
		psVehicle = mpcPeople->GetVehicles()->Get(psCar->uiVehicle);
		if ((psCar->uiState == SC_Found) && (psVehicle->uiOwnerKind == VO_Household) && (psVehicle->uiOwner == uiHousehold))
		{
			return psCar;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStolenCars::IsCarToFetch(uint16 uiHousehold) { return (mpcPeople->GetDrives()->GetWays() != NULL) && (FindFoundCar(uiHousehold) != NULL); }


//////////////////////////////////////////////////////////////////////////
//
// They're by it, and it's theirs to drive again.
//
//////////////////////////////////////////////////////////////////////////
bool CStolenCars::TakeCarBack(uint16 uiWho)
{
	SStolenCar*	psCar;

	psCar = FindFoundCar(mpcPeople->GetPerson(uiWho)->uiHousehold);
	if (psCar == NULL)
	{
		return false;
	}
	masCars.RemoveAt((size)(psCar - masCars.Get(0)));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a car that's been stolen is driven to, or where it was found.
//
//////////////////////////////////////////////////////////////////////////
bool CStolenCars::FindStolenAt(uint16 uiWho, uint8 uiAt, SStepAt* psAt)
{
	SStolenCar*	psCar;
	uint16		uiPlace;

	if (uiAt == PAT_JoyRide)
	{
		psCar = (GetCarTakenBy(uiWho) != BEHAVIOUR_NONE) ? FindCar(GetCarTakenBy(uiWho)) : NULL;
		uiPlace = (psCar != NULL) ? psCar->uiTo : (uint16)BEHAVIOUR_NONE;
	}
	else
	{
		psCar = FindFoundCar(mpcPeople->GetPerson(uiWho)->uiHousehold);
		uiPlace = (psCar != NULL) ? mpcPeople->GetVehicles()->Get(psCar->uiVehicle)->uiPlace : (uint16)BEHAVIOUR_NONE;
	}
	if ((uiPlace == BEHAVIOUR_NONE) || (mpcPeople->GetDrives()->GetWays() == NULL))
	{
		return false;
	}
	psAt->sPlace = GetStreetPlace(mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(uiPlace)->sCell);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody drives a stolen car with the police after them.
//
//////////////////////////////////////////////////////////////////////////
bool CStolenCars::IsDrivingAway(uint16 uiWho) { return (GetCarTakenBy(uiWho) != BEHAVIOUR_NONE) && (mpcPeople->GetCases()->FindOf(uiWho, CS_Sent) != NULL) && IsArrestTask(mpcPeople->GetTaskOf(mpcPeople->GetCases()->FindOf(uiWho, CS_Sent)->uiOfficer)); }


//////////////////////////////////////////////////////////////////////////
//
// Every tick.  Now and then, while the police are after one, somebody grown who walks beside the road is run over.
//
//////////////////////////////////////////////////////////////////////////
void CStolenCars::Tick(void)
{
	SStolenCar*		psCar;
	SCityVehicle*	psVehicle;
	SInt32Vec2		sFeet;
	uint16			uiTraffic;
	uint16			uiWho;
	size			ui;
	size			uiWalking;

	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		psCar = masCars.Get(ui);
		uiTraffic = (psCar->uiState == SC_Taken) ? mpcPeople->GetDrives()->GetTraffic(psCar->uiVehicle) : (uint16)CITY_NONE;
		if ((uiTraffic == CITY_NONE) || !IsDrivingAway(psCar->uiBy) || (HashMix32((uint32)psCar->uiVehicle * 0x10000 + mpcPeople->GetMinuteOfAll()) % RUN_OVER_ONE_IN != 0))
		{
			continue;
		}
		psVehicle = mpcPeople->GetParts()->pcTraffic->GetVehicle(uiTraffic);
		for (uiWalking = 0; (uiWalking < mpcPeople->GetWalkers()->NumWalking()) && (psVehicle->iSpeed > 0); uiWalking++)
		{
			uiWho = mpcPeople->GetWalkers()->GetWalking(uiWalking);
			sFeet.Init(mpcPeople->GetWalkers()->Get(uiWho)->sPlace.x, mpcPeople->GetWalkers()->Get(uiWho)->sPlace.y);
			if ((Greater(abs(sFeet.x - psVehicle->sPlace.x), abs(sFeet.y - psVehicle->sPlace.y)) <= RUN_OVER_NEAR) && (uiWho != psCar->uiBy) && mpcPeople->IsInStreet(uiWho) && mpcPeople->GetCrimes()->MayBeRobbed(uiWho) && mpcPeople->GetHurt()->CanGoDown(uiWho) && mpcPeople->GetHurt()->GoDown(uiWho, HB_Vehicle))
			{
				break;
			}
		}
	}
}
