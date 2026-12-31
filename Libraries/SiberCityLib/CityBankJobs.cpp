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
// Robbing a bank: which one a family's gang would, who goes, the car they get away in, the bell and what they get.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "City.h"
#include "CityPlaces.h"
#include "ShopTables.h"


#define BANK_WATCHED_LEAST	2		//Days that one of them looks on for.
#define BANK_WATCHED_MOST	4
#define BANK_CREW_LEAST		4
#define BANK_CREW_MOST		6
#define BANK_COMES			110		//Game cells that they come from for it,
#define BANK_WALKS_MOST		180		//and minutes that they'd walk.
#define BANK_CAR_FAR		90		//Game cells from whoever drives that they'd find a car,
#define BANK_CAR_WAITS		90		//and from the bank's door that it waits: there's seldom parking nearer.
#define BANK_LOOT_LEAST		4000
#define BANK_LOOT_MOST		11000


//////////////////////////////////////////////////////////////////////////
//
// Where the money is: in the vault, or behind the counter if there's no standing in that.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::FindInVault(uint16 uiBank)
{
	SCityHome*	psHome;
	SCityRoom*	psRoom;
	SPlace		sPlace;
	size		ui;
	int32		i;

	psHome = msParts.pcCity->GetRooms()->GetHome(GetArea(uiBank)->uiHome);
	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		psRoom = msParts.pcCity->GetRooms()->GetRoom(ui);
		for (i = 0; (i < (int32)psRoom->uiWidth * psRoom->uiDepth) && (psRoom->uiKind == RK_Vault); i++)
		{
			sPlace = MakeCellPlace(SInt32Vec2(psRoom->uiX + i % psRoom->uiWidth, psRoom->uiY + i / psRoom->uiWidth), psRoom->uiStorey);
			if ((GetRoomAt(sPlace) == ui) && mcStanding.CanStand(sPlace))
			{
				return sPlace;
			}
		}
	}
	return GetSpot(GetArea(uiBank)->uiFirstSpot)->sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// A family's gang picks a bank that nobody else is after, and one of them goes to look at it for some days.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindBankJob(SJob* psDest)
{
	CArrayTemplate<uint16>	auiCrew;
	uint32					uiChance;
	uint16					uiBank;
	uint16					uiLeader;
	uint8					uiGang;
	size					ui;

	if (GetGangs()->Num() == 0)
	{
		return false;
	}
	uiChance = HashMix32(GetMinuteOfAll() * 6151u + 11);
	uiGang = (uint8)(uiChance % GetGangs()->Num());
	uiLeader = GetGangs()->Get(uiGang)->uiLeader;
	if (!GetFeuds()->IsGangLeft(uiGang) || (GetGangs()->Get(uiGang)->uiKind != GK_Owned) || (uiLeader == BEHAVIOUR_NONE) || (GetPerson(uiLeader)->uiHousehold == BEHAVIOUR_NONE))
	{
		return false;
	}
	uiBank = FindShopNear(GetPerson(uiLeader)->uiHousehold, SV_Bank);
	if ((uiBank == BEHAVIOUR_NONE) || (GetArea(uiBank)->uiHome == CITY_NONE))
	{
		return false;
	}
	for (ui = 0; ui < NumCrewJobs(); ui++)
	{
		if ((GetCrewJob(ui)->uiKind == CRM_BankRobbery) && ((GetCrewJob(ui)->uiWhat == uiBank) || (GetCrewJob(ui)->uiGang == uiGang)))
		{
			return false;
		}
	}
	auiCrew.Init();
	FindCrew(uiGang, GetOutsideOf(uiBank), 1, BANK_COMES, BANK_WALKS_MOST, &auiCrew);
	psDest->Init(CRM_BankRobbery);
	psDest->uiState = JS_Watched;
	psDest->uiGang = uiGang;
	psDest->uiWhat = uiBank;
	psDest->uiDay = (uint16)(muiDay + BANK_WATCHED_LEAST + (uiChance >> 8) % (BANK_WATCHED_MOST - BANK_WATCHED_LEAST + 1));
	psDest->sPlace = FindInVault(uiBank);
	if (auiCrew.NumElements() > 0)
	{
		psDest->Add(*auiCrew.Get(0), JP_LooksOut);
	}
	auiCrew.Kill();
	return psDest->NumHands() > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's that's parked near whoever is to drive, can be brought to the bank and has room for those who get away in it, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindJobCar(uint16 uiDriver, SPlace sBy)
{
	uint16	uiTo;
	uint16	uiVehicle;
	uint16	uiFound;
	int32	iFar;
	int32	iNearest;

	uiFound = BEHAVIOUR_NONE;
	iNearest = BANK_CAR_FAR + 1;
	for (uiVehicle = 0; (uiVehicle < mcVehicles.NumVehicles()) && (mcDrives.GetWays() != NULL); uiVehicle++)
	{
		if (!mcStolenCars.IsCarToSteal(uiVehicle) || (mcDrives.GetSeats(uiVehicle) <= JOB_CAR_HOLDS))
		{
			continue;
		}
		iFar = GetCellsApart(mcDrives.GetWays()->GetFoot(mcVehicles.Get(uiVehicle)->uiPlace)->sCell, GetPlaceCell(GetPlace(uiDriver)));
		if (iFar >= iNearest)
		{
			continue;
		}
		uiTo = mcVehicles.FindPlaceFor(uiVehicle, GetPlaceCell(sBy), BANK_CAR_WAITS, false);
		if ((uiTo != BEHAVIOUR_NONE) && (mcDrives.GetWays()->GetTicks(mcVehicles.Get(uiVehicle)->uiPlace, uiTo) != INT32_MAX))
		{
			iNearest = iFar;
			uiFound = uiVehicle;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The best armed goes in first, and three get away in the car with whoever drives it.  Those over that go home by themselves.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindJobCrew(SJob* psJob)
{
	static const uint8		auiParts[BANK_CREW_MOST] = { JP_Leads, JP_Covers, JP_Covers, JP_Drives, JP_LooksOut, JP_Covers };
	CArrayTemplate<uint16>	auiCrew;
	SPlace					sDoor;
	int32					i;
	bool					bFound;

	sDoor = GetOutsideOf(psJob->uiWhat);
	if (!IsOpen(psJob->uiWhat, SV_Bank))
	{
		return false;
	}
	auiCrew.Init();
	FindCrew(psJob->uiGang, sDoor, BANK_CREW_LEAST + Random(0, BANK_CREW_MOST - BANK_CREW_LEAST), BANK_COMES, BANK_WALKS_MOST, &auiCrew);
	bFound = (auiCrew.NumElements() >= BANK_CREW_LEAST) && (GetWeapons()->Get(*auiCrew.Get(0)) >= WE_Pistol);
	for (i = 0; (i < (int32)auiCrew.NumElements()) && bFound; i++)
	{
		psJob->Add(*auiCrew.Get(i), auiParts[i]);
	}
	psJob->uiCar = bFound ? FindJobCar(psJob->GetHand(JP_Drives), sDoor) : (uint16)BEHAVIOUR_NONE;
	auiCrew.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsJobOn(SJob* psJob) { return (psJob->uiKind == CRM_BankRobbery) ? IsOpen(psJob->uiWhat, SV_Bank) : CPersonWorld::IsJobOn(psJob); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives has got it open, and brings it to the bank.  They get away on foot if it won't go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::StartJobCar(uint16 uiWho)
{
	SJob*	psJob;
	SCrime	sCrime;
	uint16	uiTo;

	psJob = FindJobOf(uiWho);
	if ((psJob == NULL) || (psJob->uiCar == BEHAVIOUR_NONE))
	{
		return psJob != NULL;
	}
	sCrime.Init(CRM_CarTheft);
	sCrime.uiWho = uiWho;
	sCrime.uiWhat = psJob->uiCar;
	uiTo = mcVehicles.FindPlaceFor(psJob->uiCar, GetPlaceCell(GetOutsideOf(psJob->uiWhat)), BANK_CAR_WAITS, false);
	if ((uiTo == BEHAVIOUR_NONE) || (mcStolenCars.StartCarTo(&sCrime, uiTo) == WI_None))		//It would go to a workshop if it weren't given a place.
	{
		psJob->uiCar = BEHAVIOUR_NONE;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The car that whoever drives has, or that the rest get into once it's done.  BEHAVIOUR_NONE for anybody else.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetJobCarOf(uint16 uiWho, bool bDrives)
{
	SJob*		psJob;
	SJobHand*	psHand;

	psJob = FindJobOf(uiWho);
	if ((psJob == NULL) || (psJob->uiCar == BEHAVIOUR_NONE) || (mcStolenCars.FindCar(psJob->uiCar) == NULL))
	{
		return BEHAVIOUR_NONE;
	}
	psHand = psJob->Find(uiWho);
	if (bDrives)
	{
		return (psHand->uiPart == JP_Drives) ? psJob->uiCar : (uint16)BEHAVIOUR_NONE;
	}
	return ((psJob->uiState == JS_Away) && (psHand < &psJob->asHands[JOB_CAR_HOLDS]) && (mpSteps->Get(uiWho)->uiStep == JOB_STEP_BY_CAR + 1) && (mcDrives.GetState(psJob->uiCar) != DR_None)) ? psJob->uiCar : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives is at the wheel, or about to be.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCarForJob(SJob* psJob) { return (mcDrives.GetState(psJob->uiCar) == DR_Taken) || (mcDrives.GetState(psJob->uiCar) == DR_Driving); }


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's to get into a car with them hasn't set out for it yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCrewComing(uint16 uiDriver)
{
	SJob*	psJob;
	uint16	uiWho;
	size	ui;

	psJob = (GetTaskOf(uiDriver) == PTA_JobDrive) ? FindJobOf(uiDriver) : NULL;
	for (ui = 0; (psJob != NULL) && (ui < JOB_CAR_HOLDS); ui++)
	{
		uiWho = psJob->asHands[ui].uiWho;
		if ((uiWho != BEHAVIOUR_NONE) && (GetTaskOf(uiWho) == PTA_Job) && (mpSteps->Get(uiWho)->uiStep == JOB_STEP_BY_CAR))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// By the car, then where it's driven, or home for whoever isn't in one.  Without one whoever drives only waits by the bank.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindForGetaway(uint16 uiWho, uint8 uiAt, SStepAt* psAt)
{
	SJob*		psJob;
	SStolenCar*	psCar;
	SJobHand*	psHand;
	uint16		uiPlace;
	bool		bCar;

	psJob = FindJobOf(uiWho);
	psHand = (psJob != NULL) ? psJob->Find(uiWho) : NULL;
	bCar = (psHand != NULL) && (psJob->uiCar != BEHAVIOUR_NONE) && (mcDrives.GetWays() != NULL) && ((psHand->uiPart == JP_Drives) || (psHand < &psJob->asHands[JOB_CAR_HOLDS]));
	psCar = bCar ? mcStolenCars.FindCar(psJob->uiCar) : NULL;
	bCar = bCar && ((psJob->uiState != JS_Away) || ((psCar != NULL) && (psJob->GetHand(JP_Drives) != BEHAVIOUR_NONE)));
	if ((uiAt == PAT_JobCar) && !bCar)
	{
		psAt->sPlace = GetPlace(uiWho);
		return true;
	}
	if ((uiAt == PAT_GetAway) && (psJob != NULL) && (psJob->uiState != JS_Away) && (psCar == NULL))
	{
		psAt->sPlace = GetOutsideOf(psJob->uiWhat);
		return true;
	}
	if ((uiAt == PAT_GetAway) && !bCar)
	{
		return FindAt(uiWho, CAT_Home, NULL, psAt);
	}
	uiPlace = (uiAt == PAT_JobCar) ? mcVehicles.Get(psJob->uiCar)->uiPlace : psCar->uiTo;
	psAt->sPlace = GetStreetPlace(mcDrives.GetWays()->GetFoot(uiPlace)->sCell);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody behind the counter presses the bell, and the police know of it at once.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::JobGoesIn(SJob* psJob)
{
	size	ui;

	for (ui = 0; (ui < JOB_HANDS) && (psJob->uiKind == CRM_BankRobbery); ui++)
	{
		if (psJob->asHands[ui].uiWho != BEHAVIOUR_NONE)
		{
			GetCases()->AddTold(psJob->asHands[ui].uiWho, BEHAVIOUR_NONE, CK_BankRobbery);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The car's driven somewhere else in the city from there.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::JobIsAway(SJob* psJob)
{
	SStolenCar*	psCar;
	uint16		uiTo;

	psCar = (psJob->uiCar != BEHAVIOUR_NONE) ? mcStolenCars.FindCar(psJob->uiCar) : NULL;
	uiTo = (psCar != NULL) ? mcStolenCars.FindJoyRide(psJob->uiCar) : (uint16)BEHAVIOUR_NONE;
	if (uiTo != BEHAVIOUR_NONE)
	{
		psCar->uiTo = uiTo;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody grown who's in the bank.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindHeldUp(SJob* psJob, CArrayTemplate<uint16>* pauiDest)
{
	uint16	uiWho;
	uint16	uiRoom;

	if (psJob->uiKind != CRM_BankRobbery)
	{
		CPersonWorld::FindHeldUp(psJob, pauiDest);
		return;
	}
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (mcWalkers.IsWalking(uiWho) || !MayBeHeldUp(uiWho) || GetWeapons()->IsOnDuty(uiWho))
		{
			continue;
		}
		uiRoom = GetRoomAt(GetPlace(uiWho));
		if ((uiRoom != CITY_NONE) && (msParts.pcCity->GetRooms()->GetRoom(uiRoom)->uiHome == GetArea(psJob->uiWhat)->uiHome))
		{
			pauiDest->Add(&uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's in the vault is whoever's the bank is, and nobody's savings.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TakeForJob(SJob* psJob)
{
	int32	iMoney;

	if (psJob->uiKind != CRM_BankRobbery)
	{
		CPersonWorld::TakeForJob(psJob);
		return;
	}
	iMoney = Random(BANK_LOOT_LEAST, BANK_LOOT_MOST);
	mcMoney.PayPlace(this, psJob->uiWhat, -iMoney);
	ShareJob(psJob, iMoney);
	GetCases()->TroubleAt(psJob->sPlace, CK_BankRobbery);
}
