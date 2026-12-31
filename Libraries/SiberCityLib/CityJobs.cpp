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
// What a gang goes to somebody's home for is in CityHomeRobberies.cpp.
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
//
//
//////////////////////////////////////////////////////////////////////////
void CCityJobs::Init(CPersonWorld* pcWorld)
{
	CPersonJobs::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the money is: in the vault, or behind the counter if there's no standing in that.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityJobs::FindInVault(uint16 uiBank)
{
	SCityHome*	psHome;
	SCityRoom*	psRoom;
	SPlace		sPlace;
	size		ui;
	int32		i;

	psHome = mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(mpcPeople->GetArea(uiBank)->uiHome);
	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		psRoom = mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(ui);
		for (i = 0; (i < (int32)psRoom->uiWidth * psRoom->uiDepth) && (psRoom->uiKind == RK_Vault); i++)
		{
			sPlace = MakeCellPlace(SInt32Vec2(psRoom->uiX + i % psRoom->uiWidth, psRoom->uiY + i / psRoom->uiWidth), psRoom->uiStorey);
			if ((mpcPeople->GetRoomAt(sPlace) == ui) && mpcPeople->GetStanding()->CanStand(sPlace))
			{
				return sPlace;
			}
		}
	}
	return mpcPeople->GetSpot(mpcPeople->GetArea(uiBank)->uiFirstSpot)->sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// A family's gang picks a bank that nobody else is after, and one of them goes to look at it for some days.
//
//////////////////////////////////////////////////////////////////////////
bool CCityJobs::FindBankJob(SJob* psDest)
{
	CArrayTemplate<uint16>	auiCrew;
	uint32					uiChance;
	uint16					uiBank;
	uint16					uiLeader;
	uint8					uiGang;
	size					ui;

	if (mpcPeople->GetGangs()->Num() == 0)
	{
		return false;
	}
	uiChance = HashMix32(mpcPeople->GetMinuteOfAll() * 6151u + 11);
	uiGang = (uint8)(uiChance % mpcPeople->GetGangs()->Num());
	uiLeader = mpcPeople->GetGangs()->Get(uiGang)->uiLeader;
	if (!mpcPeople->GetFeuds()->IsGangLeft(uiGang) || (mpcPeople->GetGangs()->Get(uiGang)->uiKind != GK_Owned) || (uiLeader == BEHAVIOUR_NONE) || (mpcPeople->GetPerson(uiLeader)->uiHousehold == BEHAVIOUR_NONE))
	{
		return false;
	}
	uiBank = mpcPeople->GetShops()->FindNear(mpcPeople->GetPerson(uiLeader)->uiHousehold, SV_Bank);
	if ((uiBank == BEHAVIOUR_NONE) || (mpcPeople->GetArea(uiBank)->uiHome == CITY_NONE))
	{
		return false;
	}
	for (ui = 0; ui < Num(); ui++)
	{
		if ((Get(ui)->uiKind == CRM_BankRobbery) && ((Get(ui)->uiWhat == uiBank) || (Get(ui)->uiGang == uiGang)))
		{
			return false;
		}
	}
	auiCrew.Init();
	FindCrew(uiGang, mpcPeople->GetBurglaries()->GetOutsideOf(uiBank), 1, BANK_COMES, BANK_WALKS_MOST, &auiCrew);
	psDest->Init(CRM_BankRobbery);
	psDest->uiState = JS_Watched;
	psDest->uiGang = uiGang;
	psDest->uiWhat = uiBank;
	psDest->uiDay = (uint16)(mpcPeople->GetDay() + BANK_WATCHED_LEAST + (uiChance >> 8) % (BANK_WATCHED_MOST - BANK_WATCHED_LEAST + 1));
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
uint16 CCityJobs::FindJobCar(uint16 uiDriver, SPlace sBy)
{
	uint16	uiTo;
	uint16	uiVehicle;
	uint16	uiFound;
	int32	iFar;
	int32	iNearest;

	uiFound = BEHAVIOUR_NONE;
	iNearest = BANK_CAR_FAR + 1;
	for (uiVehicle = 0; (uiVehicle < mpcPeople->GetVehicles()->NumVehicles()) && (mpcPeople->GetDrives()->GetWays() != NULL); uiVehicle++)
	{
		if (!mpcPeople->GetStolenCars()->IsCarToSteal(uiVehicle) || (mpcPeople->GetDrives()->GetSeats(uiVehicle) <= JOB_CAR_HOLDS))
		{
			continue;
		}
		iFar = GetCellsApart(mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace)->sCell, GetPlaceCell(mpcPeople->GetPlace(uiDriver)));
		if (iFar >= iNearest)
		{
			continue;
		}
		uiTo = mpcPeople->GetVehicles()->FindPlaceFor(uiVehicle, GetPlaceCell(sBy), BANK_CAR_WAITS, false);
		if ((uiTo != BEHAVIOUR_NONE) && (mpcPeople->GetDrives()->GetWays()->GetRoutes()->GetTicks(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace, uiTo) != INT32_MAX))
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
bool CCityJobs::FindJobCrew(SJob* psJob)
{
	static const uint8		auiParts[BANK_CREW_MOST] = { JP_Leads, JP_Covers, JP_Covers, JP_Drives, JP_LooksOut, JP_Covers };
	CArrayTemplate<uint16>	auiCrew;
	SPlace					sDoor;
	int32					i;
	bool					bFound;

	sDoor = mpcPeople->GetBurglaries()->GetOutsideOf(psJob->uiWhat);
	if (!mpcPeople->GetShops()->IsOpen(psJob->uiWhat, SV_Bank))
	{
		return false;
	}
	auiCrew.Init();
	FindCrew(psJob->uiGang, sDoor, BANK_CREW_LEAST + mpcPeople->Random(0, BANK_CREW_MOST - BANK_CREW_LEAST), BANK_COMES, BANK_WALKS_MOST, &auiCrew);
	bFound = (auiCrew.NumElements() >= BANK_CREW_LEAST) && (mpcPeople->GetWeapons()->Get(*auiCrew.Get(0)) >= WE_Pistol);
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
bool CCityJobs::IsOn(SJob* psJob) { return (psJob->uiKind == CRM_BankRobbery) ? mpcPeople->GetShops()->IsOpen(psJob->uiWhat, SV_Bank) : CPersonJobs::IsOn(psJob); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives has got it open, and brings it to the bank.  They get away on foot if it won't go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityJobs::StartCar(uint16 uiWho)
{
	SJob*	psJob;
	SCrime	sCrime;
	uint16	uiTo;

	psJob = FindOf(uiWho);
	if ((psJob == NULL) || (psJob->uiCar == BEHAVIOUR_NONE))
	{
		return psJob != NULL;
	}
	sCrime.Init(CRM_CarTheft);
	sCrime.uiWho = uiWho;
	sCrime.uiWhat = psJob->uiCar;
	uiTo = mpcPeople->GetVehicles()->FindPlaceFor(psJob->uiCar, GetPlaceCell(mpcPeople->GetBurglaries()->GetOutsideOf(psJob->uiWhat)), BANK_CAR_WAITS, false);
	if ((uiTo == BEHAVIOUR_NONE) || (mpcPeople->GetStolenCars()->StartCarTo(&sCrime, uiTo) == WI_None))		//It would go to a workshop if it weren't given a place.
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
uint16 CCityJobs::GetCarOf(uint16 uiWho, bool bDrives)
{
	SJob*		psJob;
	SJobHand*	psHand;

	psJob = FindOf(uiWho);
	if ((psJob == NULL) || (psJob->uiCar == BEHAVIOUR_NONE) || (mpcPeople->GetStolenCars()->FindCar(psJob->uiCar) == NULL))
	{
		return BEHAVIOUR_NONE;
	}
	psHand = psJob->Find(uiWho);
	if (bDrives)
	{
		return (psHand->uiPart == JP_Drives) ? psJob->uiCar : (uint16)BEHAVIOUR_NONE;
	}
	return ((psJob->uiState == JS_Away) && (psHand < &psJob->asHands[JOB_CAR_HOLDS]) && (mpcPeople->GetSteps()->Get(uiWho)->uiStep == JOB_STEP_BY_CAR + 1) && (mpcPeople->GetDrives()->GetState(psJob->uiCar) != DR_None)) ? psJob->uiCar : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives is at the wheel, or about to be.
//
//////////////////////////////////////////////////////////////////////////
bool CCityJobs::IsCarFor(SJob* psJob) { return (mpcPeople->GetDrives()->GetState(psJob->uiCar) == DR_Taken) || (mpcPeople->GetDrives()->GetState(psJob->uiCar) == DR_Driving); }


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's to get into a car with them hasn't set out for it yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityJobs::IsCrewComing(uint16 uiDriver)
{
	SJob*	psJob;
	uint16	uiWho;
	size	ui;

	psJob = (mpcPeople->GetTaskOf(uiDriver) == PTA_JobDrive) ? FindOf(uiDriver) : NULL;
	for (ui = 0; (psJob != NULL) && (ui < JOB_CAR_HOLDS); ui++)
	{
		uiWho = psJob->asHands[ui].uiWho;
		if ((uiWho != BEHAVIOUR_NONE) && (mpcPeople->GetTaskOf(uiWho) == PTA_Job) && (mpcPeople->GetSteps()->Get(uiWho)->uiStep == JOB_STEP_BY_CAR))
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
bool CCityJobs::FindForGetaway(uint16 uiWho, uint8 uiAt, SStepAt* psAt)
{
	SJob*		psJob;
	SStolenCar*	psCar;
	SJobHand*	psHand;
	uint16		uiPlace;
	bool		bCar;

	psJob = FindOf(uiWho);
	psHand = (psJob != NULL) ? psJob->Find(uiWho) : NULL;
	bCar = (psHand != NULL) && (psJob->uiCar != BEHAVIOUR_NONE) && (mpcPeople->GetDrives()->GetWays() != NULL) && ((psHand->uiPart == JP_Drives) || (psHand < &psJob->asHands[JOB_CAR_HOLDS]));
	psCar = bCar ? mpcPeople->GetStolenCars()->FindCar(psJob->uiCar) : NULL;
	bCar = bCar && ((psJob->uiState != JS_Away) || ((psCar != NULL) && (psJob->GetHand(JP_Drives) != BEHAVIOUR_NONE)));
	if ((uiAt == PAT_JobCar) && !bCar)
	{
		psAt->sPlace = mpcPeople->GetPlace(uiWho);
		return true;
	}
	if ((uiAt == PAT_GetAway) && (psJob != NULL) && (psJob->uiState != JS_Away) && (psCar == NULL))
	{
		psAt->sPlace = mpcPeople->GetBurglaries()->GetOutsideOf(psJob->uiWhat);
		return true;
	}
	if ((uiAt == PAT_GetAway) && !bCar)
	{
		return mpcPeople->FindAt(uiWho, CAT_Home, NULL, psAt);
	}
	uiPlace = (uiAt == PAT_JobCar) ? mpcPeople->GetVehicles()->Get(psJob->uiCar)->uiPlace : psCar->uiTo;
	psAt->sPlace = GetStreetPlace(mpcPeople->GetDrives()->GetWays()->GetFeet()->Get(uiPlace)->sCell);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody behind the counter presses the bell, and the police know of it at once.
//
//////////////////////////////////////////////////////////////////////////
void CCityJobs::GoesIn(SJob* psJob)
{
	size	ui;

	for (ui = 0; (ui < JOB_HANDS) && (psJob->uiKind == CRM_BankRobbery); ui++)
	{
		if (psJob->asHands[ui].uiWho != BEHAVIOUR_NONE)
		{
			mpcPeople->GetCases()->AddTold(psJob->asHands[ui].uiWho, BEHAVIOUR_NONE, CK_BankRobbery);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The car's driven somewhere else in the city from there.
//
//////////////////////////////////////////////////////////////////////////
void CCityJobs::IsAway(SJob* psJob)
{
	SStolenCar*	psCar;
	uint16		uiTo;

	psCar = (psJob->uiCar != BEHAVIOUR_NONE) ? mpcPeople->GetStolenCars()->FindCar(psJob->uiCar) : NULL;
	uiTo = (psCar != NULL) ? mpcPeople->GetStolenCars()->FindJoyRide(psJob->uiCar) : (uint16)BEHAVIOUR_NONE;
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
void CCityJobs::FindHeldUp(SJob* psJob, CArrayTemplate<uint16>* pauiDest)
{
	uint16	uiWho;
	uint16	uiRoom;

	if (psJob->uiKind != CRM_BankRobbery)
	{
		CPersonJobs::FindHeldUp(psJob, pauiDest);
		return;
	}
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (mpcPeople->GetWalkers()->IsWalking(uiWho) || !MayBeHeldUp(uiWho) || mpcPeople->GetWeapons()->IsOnDuty(uiWho))
		{
			continue;
		}
		uiRoom = mpcPeople->GetRoomAt(mpcPeople->GetPlace(uiWho));
		if ((uiRoom != CITY_NONE) && (mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(uiRoom)->uiHome == mpcPeople->GetArea(psJob->uiWhat)->uiHome))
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
void CCityJobs::TakeFor(SJob* psJob)
{
	int32	iMoney;

	if (psJob->uiKind != CRM_BankRobbery)
	{
		CPersonJobs::TakeFor(psJob);
		return;
	}
	iMoney = mpcPeople->Random(BANK_LOOT_LEAST, BANK_LOOT_MOST);
	mpcPeople->GetMoney()->PayPlace(mpcPeople, psJob->uiWhat, -iMoney);
	Share(psJob, iMoney);
	mpcPeople->GetCases()->TroubleAt(psJob->sPlace, CK_BankRobbery);
}
