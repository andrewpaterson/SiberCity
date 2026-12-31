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
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityMaker.h"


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
// What becomes of a car that somebody's taken, or NULL if nobody has.
//
//////////////////////////////////////////////////////////////////////////
SStolenCar* CCityBehaviour::FindStolenCar(uint16 uiVehicle)
{
	size	ui;

	for (ui = 0; ui < masStolenCars.NumElements(); ui++)
	{
		if (masStolenCars.Get(ui)->uiVehicle == uiVehicle)
		{
			return masStolenCars.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumStolenCars(void) const { return masStolenCars.NumElements(); }
SStolenCar* CCityBehaviour::GetStolenCar(size ui) { return masStolenCars.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// What somebody has stolen and is driving, or is about to.  BEHAVIOUR_NONE if they haven't.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetCarTakenBy(uint16 uiWho)
{
	SCrime*	psCrime;

	if (GetTaskOf(uiWho) == PTA_JobDrive)
	{
		return GetJobCarOf(uiWho, true);
	}
	psCrime = (GetTaskOf(uiWho) == PTA_StealCar) ? FindCrimeBy(uiWho) : NULL;
	return ((psCrime != NULL) && (psCrime->uiKind == CRM_CarTheft) && (psCrime->uiState == CRS_At) && (FindStolenCar(psCrime->uiWhat) != NULL)) ? psCrime->uiWhat : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a household's own or a firm's van, that stands where it can be driven from with nobody about to go in it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCarToSteal(uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiFirst;
	size			ui;

	psVehicle = mcVehicles.Get(uiVehicle);
	if (((psVehicle->uiOwnerKind != VO_Household) && !IsVanToSteal(uiVehicle)) || mcVehicles.IsTaxi(psVehicle) || mcVehicles.IsLent(psVehicle) || (mcDrives.GetState(uiVehicle) != DR_None) || !mcDrives.GetWays()->IsReached(psVehicle->uiPlace) || (FindStolenCar(uiVehicle) != NULL))
	{
		return false;
	}
	for (ui = 0; ui < NumCrimes(); ui++)
	{
		if ((GetCrime(ui)->uiKind == CRM_CarTheft) && (GetCrime(ui)->uiWhat == uiVehicle))
		{
			return false;
		}
	}
	uiFirst = GetWhoseCar(uiVehicle);
	return (uiFirst != BEHAVIOUR_NONE) && !IsRobbedLately(uiFirst) && (GetSadness(uiFirst) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// One that's parked where a street doesn't feel safe, and one of those near who'd take it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindCarTheft(SCrime* psDest)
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

	if (mcDrives.GetWays() == NULL)
	{
		return false;
	}
	bDark = IsDark();
	auiProne.Init();
	FindProne(&auiProne);
	iBest = INT32_MIN;
	for (uiVehicle = 0; uiVehicle < mcVehicles.NumVehicles(); uiVehicle++)
	{
		if (!IsCarToSteal(uiVehicle))
		{
			continue;
		}
		sCell = mcDrives.GetWays()->GetFoot(mcVehicles.Get(uiVehicle)->uiPlace)->sCell;
		iScore = (int32)(HashMix32(GetMinuteOfAll() * 65599u + uiVehicle) % CAR_CHANCE) - mcLayers.GetSafety(sCell, bDark);
		if (iScore <= iBest)
		{
			continue;
		}
		sPlace = GetStreetPlace(sCell);
		uiBy = FindShopThief(sPlace, &auiProne);
		bVan = mcVehicles.Get(uiVehicle)->uiOwnerKind == VO_Work;
		if ((uiBy != BEHAVIOUR_NONE) && (bVan ? (FindWorkshopPlace(uiBy, uiVehicle) != BEHAVIOUR_NONE) : (GetPerson(uiBy)->uiHousehold != mcVehicles.Get(uiVehicle)->uiOwner)))
		{
			iBest = iScore;
			psDest->uiWho = uiBy;
			psDest->uiWhat = uiVehicle;
			psDest->uiAgainst = GetWhoseCar(uiVehicle);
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
uint16 CCityBehaviour::FindJoyRide(uint16 uiVehicle)
{
	SInt32Vec2	sFrom;
	uint16		uiPlace;
	uint32		uiChance;
	int32		iFar;
	int32		i;

	if (mcVehicles.NumOffRoads() == 0)
	{
		return BEHAVIOUR_NONE;
	}
	sFrom = mcDrives.GetWays()->GetFoot(mcVehicles.Get(uiVehicle)->uiPlace)->sCell;
	uiChance = GetMinuteOfAll() * 131u + uiVehicle;
	for (i = 0; i < RIDE_TRIES; i++)
	{
		uiChance = HashMix32(uiChance + 1);
		uiPlace = (uint16)(uiChance % mcVehicles.NumOffRoads());
		if (!mcVehicles.IsFree(uiPlace) || !mcDrives.GetWays()->IsReached(uiPlace))
		{
			continue;
		}
		iFar = GetCellsApart(sFrom, mcDrives.GetWays()->GetFoot(uiPlace)->sCell);
		if ((iFar >= RIDE_LEAST) && (iFar <= RIDE_MOST) && (mcDrives.GetWays()->GetTicks(mcVehicles.Get(uiVehicle)->uiPlace, uiPlace) != INT32_MAX) && (mcDrives.GetWays()->GetTicks(uiPlace, mcVehicles.Get(uiVehicle)->uiPlace) != INT32_MAX))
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
uint8 CCityBehaviour::StartCar(SCrime* psCrime) { return StartCarTo(psCrime, BEHAVIOUR_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// To a place that's known already.  If that's BEHAVIOUR_NONE it's to a family's workshop for one of its people, or anywhere.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::StartCarTo(SCrime* psCrime, uint16 uiTo)
{
	SStolenCar	sCar;
	int32		iWay;

	if ((mcDrives.GetWays() == NULL) || (mcDrives.GetState(psCrime->uiWhat) != DR_None) || (FindStolenCar(psCrime->uiWhat) != NULL))
	{
		return WI_None;
	}
	iWay = Random(0, 99);
	sCar.uiGang = GANG_NONE;
	if (uiTo == BEHAVIOUR_NONE)
	{
		uiTo = FindWorkshopPlace(psCrime->uiWho, psCrime->uiWhat);
		sCar.uiGang = (uiTo != BEHAVIOUR_NONE) ? GetGangOf(psCrime->uiWho) : (uint16)GANG_NONE;
	}
	sCar.uiTo = (iWay < CAR_STARTS) ? ((uiTo != BEHAVIOUR_NONE) ? uiTo : FindJoyRide(psCrime->uiWhat)) : (uint16)BEHAVIOUR_NONE;
	if (sCar.uiTo == BEHAVIOUR_NONE)
	{
		return WI_None;
	}
	sCar.uiVehicle = psCrime->uiWhat;
	sCar.uiBy = psCrime->uiWho;
	sCar.uiSince = muiNow;
	sCar.uiState = SC_Taken;
	masStolenCars.Add(&sCar);
	return (uint8)((iWay < CAR_OPEN) ? WI_Open : WI_Forced);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  Whoever's it is finds it gone some hours later, and tells the police.  They see it sooner or later where it was left, or as soon as
// they have whoever took it, and then it can be fetched.  If nobody can it's towed home by night, and a firm's van always is.  What a family has
// stolen isn't found unless whoever took it is caught: a van's emptied and left, and a car's sold.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassStolenCars(void)
{
	SStolenCar*		psCar;
	uint16			uiFirst;
	uint16			uiAway;
	size			ui;
	bool			bVan;
	bool			bCaught;

	if (muiMinute == CAR_TOWED_AT)
	{
		BringOrnaments();
	}
	if (muiMinute % 60 == 0)
	{
		ClearRoads();
	}
	for (ui = masStolenCars.NumElements(); ui > 0; ui--)
	{
		psCar = masStolenCars.Get(ui - 1);
		uiFirst = GetWhoseCar(psCar->uiVehicle);
		bVan = mcVehicles.Get(psCar->uiVehicle)->uiOwnerKind == VO_Work;
		bCaught = FindCaseOf(psCar->uiBy, CS_Caught) != NULL;
		if (uiFirst == BEHAVIOUR_NONE)
		{
			masStolenCars.RemoveAt(ui - 1);
			continue;
		}
		uiAway = (uint16)(muiNow - psCar->uiSince);
		if ((psCar->uiState == SC_Taken) && ((uiAway >= CAR_MISSED + HashMix32(psCar->uiVehicle + (uint32)psCar->uiBy * 0x10000) % CAR_MISSED_MORE) || bCaught))
		{
			if (bVan && (psCar->uiGang != GANG_NONE) && !bCaught)
			{
				EmptyVan(psCar);
				psCar->uiGang = GANG_NONE;
			}
			psCar->uiState = SC_Missed;
			psCar->uiSince = muiNow;
			AddRobbed(uiFirst, CRM_CarTheft);
		}
		else if ((psCar->uiState == SC_Missed) && (psCar->uiGang != GANG_NONE) && !bCaught)
		{
			if ((muiMinute == CAR_TOWED_AT) && (mcDrives.GetState(psCar->uiVehicle) == DR_None) && SellPainted(psCar))
			{
				masStolenCars.RemoveAt(ui - 1);
			}
			else if (uiAway >= CAR_TOWED)
			{
				psCar->uiGang = GANG_NONE;		//Nobody would have it, so it's left.
			}
		}
		else if ((psCar->uiState == SC_Missed) && (mcDrives.GetState(psCar->uiVehicle) == DR_None) && ((uiAway >= CAR_FOUND + HashMix32(psCar->uiVehicle * 31u + psCar->uiBy) % CAR_FOUND_MORE) || bCaught))
		{
			psCar->uiState = SC_Found;
			psCar->uiSince = muiNow;
		}
		else if ((psCar->uiState == SC_Found) && (bVan || (uiAway >= CAR_TOWED)) && (muiMinute == CAR_TOWED_AT))
		{
			TowHome(psCar->uiVehicle, uiFirst);
			masStolenCars.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To where there's room near where they live or to a van's own place, or it stays where it is.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TowHome(uint16 uiVehicle, uint16 uiWho)
{
	uint16	uiTo;

	if (mcVehicles.Get(uiVehicle)->uiOwnerKind == VO_Work)
	{
		uiTo = mcVehicles.Get(uiVehicle)->uiOwnPlace;
		uiTo = ((uiTo != BEHAVIOUR_NONE) && (mcVehicles.GetParked(uiTo) == BEHAVIOUR_NONE)) ? uiTo : (uint16)BEHAVIOUR_NONE;
	}
	else
	{
		uiTo = HasHome(uiWho) ? mcVehicles.FindPlaceFor(uiVehicle, GetHomeCell(uiWho), CAR_TOWED_FAR, false) : (uint16)BEHAVIOUR_NONE;
	}
	if ((uiTo != BEHAVIOUR_NONE) && (mcDrives.GetState(uiVehicle) == DR_None))
	{
		Tow(uiVehicle, uiTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a crew left standing in the road goes back to its own place within the hour, unless they're out on a call or somebody would see it go.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ClearRoads(void)
{
	SOwnedVehicle*	psVehicle;
	SParkingPlace*	psPlace;
	uint16			ui;

	for (ui = 0; ui < mcVehicles.NumVehicles(); ui++)
	{
		psVehicle = mcVehicles.Get(ui);
		psPlace = mcVehicles.GetPlace(psVehicle->uiPlace);
		if ((psPlace->uiKeptFor != PARKING_IN_ROAD) || (psVehicle->uiOwnPlace == BEHAVIOUR_NONE) || (mcVehicles.GetParked(psVehicle->uiOwnPlace) != BEHAVIOUR_NONE))
		{
			continue;
		}
		if ((mcDrives.GetState(ui) == DR_None) && !IsCrewOut(ui) && !IsForHurt(ui) && !mcWalkers.IsShown(MakeCellPlace(SInt32Vec2(psPlace->uiX, psPlace->uiY))))
		{
			Tow(ui, psVehicle->uiOwnPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody whose work it is to drive it is on a call.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCrewOut(uint16 uiVehicle)
{
	uint16	uiPost;
	uint16	uiWho;
	int32	i;

	for (i = 0; i < VEHICLE_SHIFTS; i++)
	{
		uiPost = mcVehicles.Get(uiVehicle)->auiPosts[i];
		uiWho = (uiPost != BEHAVIOUR_NONE) ? GetPost(uiPost)->uiWho : (uint16)BEHAVIOUR_NONE;
		if ((uiWho != BEHAVIOUR_NONE) && IsSent(uiWho))
		{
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
void CCityBehaviour::Tow(uint16 uiVehicle, uint16 uiTo)
{
	if (msParts.pcTraffic != NULL)
	{
		msParts.pcTraffic->TakeAway(mcVehicles.Get(uiVehicle)->uiPlace);
	}
	mcVehicles.MoveTo(uiVehicle, uiTo);
}


//////////////////////////////////////////////////////////////////////////
//
// One that's been found, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SStolenCar* CCityBehaviour::FindFoundCar(uint16 uiHousehold)
{
	SStolenCar*		psCar;
	SOwnedVehicle*	psVehicle;
	size			ui;

	for (ui = 0; ui < masStolenCars.NumElements(); ui++)
	{
		psCar = masStolenCars.Get(ui);
		psVehicle = mcVehicles.Get(psCar->uiVehicle);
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
bool CCityBehaviour::IsCarToFetch(uint16 uiHousehold) { return (mcDrives.GetWays() != NULL) && (FindFoundCar(uiHousehold) != NULL); }


//////////////////////////////////////////////////////////////////////////
//
// They're by it, and it's theirs to drive again.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::TakeCarBack(uint16 uiWho)
{
	SStolenCar*	psCar;

	psCar = FindFoundCar(GetPerson(uiWho)->uiHousehold);
	if (psCar == NULL)
	{
		return false;
	}
	masStolenCars.RemoveAt((size)(psCar - masStolenCars.Get(0)));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a car that's been stolen is driven to, or where it was found.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindStolenAt(uint16 uiWho, uint8 uiAt, SStepAt* psAt)
{
	SStolenCar*	psCar;
	uint16		uiPlace;

	if (uiAt == PAT_JoyRide)
	{
		psCar = (GetCarTakenBy(uiWho) != BEHAVIOUR_NONE) ? FindStolenCar(GetCarTakenBy(uiWho)) : NULL;
		uiPlace = (psCar != NULL) ? psCar->uiTo : (uint16)BEHAVIOUR_NONE;
	}
	else
	{
		psCar = FindFoundCar(GetPerson(uiWho)->uiHousehold);
		uiPlace = (psCar != NULL) ? mcVehicles.Get(psCar->uiVehicle)->uiPlace : (uint16)BEHAVIOUR_NONE;
	}
	if ((uiPlace == BEHAVIOUR_NONE) || (mcDrives.GetWays() == NULL))
	{
		return false;
	}
	psAt->sPlace = GetStreetPlace(mcDrives.GetWays()->GetFoot(uiPlace)->sCell);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody drives a stolen car with the police after them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsDrivingAway(uint16 uiWho) { return (GetCarTakenBy(uiWho) != BEHAVIOUR_NONE) && (FindCaseOf(uiWho, CS_Sent) != NULL) && IsArrestTask(GetTaskOf(FindCaseOf(uiWho, CS_Sent)->uiOfficer)); }


//////////////////////////////////////////////////////////////////////////
//
// Not in a car on the road, nor on a bus or a train between stops.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayBeCaught(uint16 uiWho) { return !mcWalkers.IsWalking(uiWho) || (!mcWalkers.IsAboard(uiWho) && !mcWalkers.IsInVehicle(uiWho)); }


//////////////////////////////////////////////////////////////////////////
//
// Every tick.  Now and then, while the police are after one, somebody grown who walks beside the road is run over.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassGetaways(void)
{
	SStolenCar*		psCar;
	SCityVehicle*	psVehicle;
	SInt32Vec2		sFeet;
	uint16			uiTraffic;
	uint16			uiWho;
	size			ui;
	size			uiWalking;

	for (ui = 0; ui < masStolenCars.NumElements(); ui++)
	{
		psCar = masStolenCars.Get(ui);
		uiTraffic = (psCar->uiState == SC_Taken) ? mcDrives.GetTraffic(psCar->uiVehicle) : (uint16)CITY_NONE;
		if ((uiTraffic == CITY_NONE) || !IsDrivingAway(psCar->uiBy) || (HashMix32((uint32)psCar->uiVehicle * 0x10000 + GetMinuteOfAll()) % RUN_OVER_ONE_IN != 0))
		{
			continue;
		}
		psVehicle = msParts.pcTraffic->GetVehicle(uiTraffic);
		for (uiWalking = 0; (uiWalking < mcWalkers.NumWalking()) && (psVehicle->iSpeed > 0); uiWalking++)
		{
			uiWho = mcWalkers.GetWalking(uiWalking);
			sFeet.Init(mcWalkers.Get(uiWho)->sPlace.x, mcWalkers.Get(uiWho)->sPlace.y);
			if ((Greater(abs(sFeet.x - psVehicle->sPlace.x), abs(sFeet.y - psVehicle->sPlace.y)) <= RUN_OVER_NEAR) && (uiWho != psCar->uiBy) && IsInStreet(uiWho) && MayBeRobbed(uiWho) && CanGoDown(uiWho) && GoDown(uiWho, HB_Vehicle))
			{
				break;
			}
		}
	}
}
