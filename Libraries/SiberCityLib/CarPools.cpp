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
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "CarPools.h"
#include "CityBehaviour.h"
#include "CityUnits.h"
#include "CityWalkers.h"
#include "DriveWays.h"
#include "SavedItems.h"


#define POOLS_MINUTE	180		//Of the day, that it's found who goes with whom.
#define POOL_LOOKS		10		//Ticks between looks at who's on their way to a car.
#define POOL_FAR		60		//Game cells from home to work at least.
#define POOL_HOMES		60		//And between their homes at most, or between where two are going.
#define POOL_CAR_HOME	45		//How far from home the car may stand that's to be driven to work.
#define POOL_CAR_NEAR	80		//And from whoever would go out to it.
#define POOL_AT_HOME	30		//From their door that somebody's going home, to any room of a big building.
#define POOL_HOURS		30		//Minutes between when their hours begin, or end.
#define POOL_EARLY		240		//Minutes before they begin that somebody'd come along.
#define POOL_LATE		30		//Minutes before they end that whoever drives waits for them.
#define POOL_STRENGTH	200		//Of going out to the car.
#define POOL_HOMEWARD	60		//Minutes after their hours end that whoever drives takes the rest straight home.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCarPools::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masPools.Init();
	muiMade = UINT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCarPools::Kill(void)
{
	masPools.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItem(pcFile, &muiMade));
	return WriteItems(pcFile, &masPools);
}
bool CCarPools::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadItem(pcFile, &muiMade));
	return ReadItems(pcFile, &masPools, mpcPeople->NumWhos());
}


//////////////////////////////////////////////////////////////////////////
//
// Who drives them, and whom somebody drives: one after another until BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCarPools::GetDriverOf(uint16 uiWho) { return (uiWho < masPools.NumElements()) ? masPools.Get(uiWho)->uiDriver : (uint16)BEHAVIOUR_NONE; }
uint16 CCarPools::GetFirstWith(uint16 uiDriver) { return (NumWith(uiDriver) > 0) ? masPools.Get(uiDriver)->uiNext : (uint16)BEHAVIOUR_NONE; }
uint16 CCarPools::GetNextWith(uint16 uiWho) { return masPools.Get(uiWho)->uiNext; }
int32 CCarPools::NumWith(uint16 uiDriver) { return (uiDriver < masPools.NumElements()) ? masPools.Get(uiDriver)->uiWith : 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're grown up and work far enough from home, and have a car for it or nothing to drive at all.
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::MayBeWith(uint16 uiWho, bool bDrives)
{
	uint16	uiHousehold;

	uiHousehold = mpcPeople->GetPerson(uiWho)->uiHousehold;
	return (mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown) && mpcPeople->IsWell(uiWho) && mpcPeople->HasHome(uiWho) && (mpcPeople->GetLotOfJob(uiWho) != CITY_NONE) && ((GetCarOf(uiWho) != BEHAVIOUR_NONE) == bDrives) &&
		(bDrives || (mpcPeople->GetVehicles()->NumOf(uiHousehold) == 0)) && (GetCellsApart(mpcPeople->GetHomeCell(uiWho), GetPlaceCell(mpcPeople->GetWork()->GetOf(uiWho)->sPlace)) >= POOL_FAR);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever has a car goes to work in it: they're at work and so is the car, or they'd find it worth the trouble from home.
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::DoesDrive(uint16 uiDriver)
{
	SPlace	sPost;

	sPost = mpcPeople->GetWork()->GetOf(uiDriver)->sPlace;
	if (mpcPeople->GetWork()->IsAtPost(uiDriver))
	{
		return IsCarBy(uiDriver, GetPlaceCell(sPost), POOL_CAR_NEAR);
	}
	return mpcPeople->GetDrives()->WouldDrive(uiDriver, GetCarOf(uiDriver), mpcPeople->GetHomeCell(uiDriver), mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(sPost));
}


//////////////////////////////////////////////////////////////////////////
//
// The one of a household who'd drive its car to work: it's only there for one of them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCarPools::FindDriverIn(uint16 uiHousehold)
{
	uint16	uiWho;

	for (uiWho = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; (uiWho != BEHAVIOUR_NONE) && (!MayBeWith(uiWho, true) || !DoesDrive(uiWho)); uiWho = mpcPeople->GetHouseholds()->GetNext(uiWho))
	{
	}
	return uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::IsSameShift(uint16 uiWho, uint16 uiOther)
{
	STimetableEntry*	psHours;
	STimetableEntry*	psOther;

	psHours = &mpcPeople->GetWork()->GetOf(uiWho)->sHours;
	psOther = &mpcPeople->GetWork()->GetOf(uiOther)->sHours;
	return (psHours->uiDays == psOther->uiDays) && (abs((int32)psHours->uiFrom - psOther->uiFrom) <= POOL_HOURS) && (abs((int32)psHours->uiTo - psOther->uiTo) <= POOL_HOURS);
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody with nothing to drive goes with the nearest to them of those who drive to the same building for the same hours, as long as there are seats.
//
//////////////////////////////////////////////////////////////////////////
void CCarPools::MakePools(void)
{
	CArrayTemplate<uint16>	auiFirst;
	CArrayTemplate<uint16>	auiNext;
	SCarPool				sPool;
	uint16					uiLot;
	uint16					uiWho;
	uint16					uiDriver;
	uint16					uiBest;
	uint16					ui;
	int32					iFar;
	int32					iNearest;

	sPool.uiDriver = BEHAVIOUR_NONE;
	sPool.uiNext = BEHAVIOUR_NONE;
	sPool.uiWith = 0;
	sPool.uiSpare = 0;
	masPools.ReInit();
	auiFirst.Init();
	auiNext.Init();
	uiDriver = BEHAVIOUR_NONE;
	for (ui = 0; ui < mpcPeople->GetParts()->pcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		auiFirst.Add(&uiDriver);
	}
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		masPools.Add(&sPool);
		auiNext.Add(&uiDriver);
	}
	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		uiDriver = (mpcPeople->GetVehicles()->NumOf(ui) > 0) ? FindDriverIn(ui) : (uint16)BEHAVIOUR_NONE;
		if (uiDriver != BEHAVIOUR_NONE)
		{
			uiLot = mpcPeople->GetLotOfJob(uiDriver);
			*auiNext.Get(uiDriver) = *auiFirst.Get(uiLot);
			*auiFirst.Get(uiLot) = uiDriver;
		}
	}
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (!MayBeWith(uiWho, false))
		{
			continue;
		}
		uiBest = BEHAVIOUR_NONE;
		iNearest = POOL_HOMES + 1;
		for (uiDriver = *auiFirst.Get(mpcPeople->GetLotOfJob(uiWho)); uiDriver != BEHAVIOUR_NONE; uiDriver = *auiNext.Get(uiDriver))
		{
			iFar = GetCellsApart(mpcPeople->GetHomeCell(uiWho), mpcPeople->GetHomeCell(uiDriver));
			if ((iFar < iNearest) && (NumWith(uiDriver) < POOL_MOST) && IsSameShift(uiWho, uiDriver))
			{
				iNearest = iFar;
				uiBest = uiDriver;
			}
		}
		if (uiBest != BEHAVIOUR_NONE)
		{
			masPools.Get(uiWho)->uiDriver = uiBest;
			masPools.Get(uiWho)->uiNext = GetFirstWith(uiBest);
			masPools.Get(uiBest)->uiNext = uiWho;
			masPools.Get(uiBest)->uiWith++;
		}
	}
	auiNext.Kill();
	auiFirst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever they go with still has a car and they both still work there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCarPools::GetCarOf(uint16 uiDriver) { return (mpcPeople->GetPerson(uiDriver)->uiHousehold != BEHAVIOUR_NONE) ? mpcPeople->GetVehicles()->GetCarOf(mpcPeople->GetPerson(uiDriver)->uiHousehold) : (uint16)BEHAVIOUR_NONE; }
bool CCarPools::IsStillWith(uint16 uiWho)
{
	uint16	uiDriver;

	uiDriver = GetDriverOf(uiWho);
	return (uiDriver != BEHAVIOUR_NONE) && mpcPeople->IsWell(uiDriver) && mpcPeople->IsWell(uiWho) && (mpcPeople->GetLotOfJob(uiWho) != CITY_NONE) && (mpcPeople->GetLotOfJob(uiWho) == mpcPeople->GetLotOfJob(uiDriver)) && (GetCarOf(uiDriver) != BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're on their way, or about to set out, to somewhere near where whoever drives them is going.
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::IsSameWay(uint16 uiWho, uint16 uiOther)
{
	if ((GetDriverOf(uiWho) != uiOther) || !IsStillWith(uiWho))
	{
		return false;
	}
	return GetCellsApart(GetPlaceCell(mpcPeople->GetWalkers()->Get(uiWho)->sGoal), GetPlaceCell(mpcPeople->GetWalkers()->Get(uiOther)->sGoal)) <= POOL_HOMES;
}


//////////////////////////////////////////////////////////////////////////
//
// The car of whoever drives them, from when that's taken until it sets off, if it's going their way.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCarPools::GetCarFor(uint16 uiWho)
{
	uint16	uiDriver;
	uint16	uiVehicle;

	uiDriver = GetDriverOf(uiWho);
	uiVehicle = (uiDriver != BEHAVIOUR_NONE) ? GetCarOf(uiDriver) : (uint16)BEHAVIOUR_NONE;
	return ((uiVehicle != BEHAVIOUR_NONE) && (mpcPeople->GetDrives()->GetState(uiVehicle) == DR_Taken) && (mpcPeople->GetDrives()->GetDriver(uiVehicle) == uiDriver) && IsSameWay(uiWho, uiDriver)) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever drives them to work will today, and hasn't yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::IsExpected(uint16 uiWho)
{
	uint16	uiDriver;
	uint16	uiVehicle;
	uint16	uiUntil;

	uiDriver = GetDriverOf(uiWho);
	if (!IsStillWith(uiWho) || !mpcPeople->IsHome(uiDriver) || (mpcPeople->GetCreature(uiDriver)->uiUnwell != 0) || mpcPeople->GetGrief()->StaysHome(uiDriver))
	{
		return false;
	}
	uiVehicle = GetCarOf(uiDriver);
	uiUntil = (uint16)((mpcPeople->GetWork()->GetOf(uiWho)->sHours.uiFrom + MINUTES_IN_DAY - mpcPeople->GetMinuteOfDay()) % MINUTES_IN_DAY);
	return !mpcPeople->GetDrives()->IsUnderWay(uiVehicle) && (mpcPeople->GetStolenCars()->FindCar(uiVehicle) == NULL) && IsCarBy(uiDriver, mpcPeople->GetHomeCell(uiDriver), POOL_CAR_HOME) &&
		mpcPeople->GetWork()->IsDue(uiDriver, (uint16)(uiUntil + POOL_HOURS));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::IsByCar(uint16 uiWho, uint16 uiVehicle)
{
	SParkingPlace*	psPlace;

	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(uiVehicle)->uiPlace);
	return GetCellsApart(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiWho)), SInt32Vec2(psPlace->uiX, psPlace->uiY)) <= POOL_CAR_NEAR;
}
bool CCarPools::IsCarBy(uint16 uiDriver, SInt32Vec2 sCell, int32 iFar)
{
	SParkingPlace*	psPlace;

	psPlace = mpcPeople->GetVehicles()->GetPlace(mpcPeople->GetVehicles()->Get(GetCarOf(uiDriver))->uiPlace);
	return GetCellsApart(sCell, SInt32Vec2(psPlace->uiX, psPlace->uiY)) <= iFar;
}
bool CCarPools::IsToWork(uint16 uiDriver) { return mpcPeople->GetWalkers()->Get(uiDriver)->sGoal.Is(mpcPeople->GetWork()->GetOf(uiDriver)->sPlace); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're going to work or home in the car that they drive others in, so that it's worth more to them than to get there.
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::IsForOthers(uint16 uiDriver, uint16 uiVehicle)
{
	return (NumWith(uiDriver) > 0) && (mpcPeople->GetLotOfJob(uiDriver) != CITY_NONE) && (GetCarOf(uiDriver) == uiVehicle) && (IsToWork(uiDriver) || (GetCellsApart(GetPlaceCell(mpcPeople->GetWalkers()->Get(uiDriver)->sGoal), mpcPeople->GetHomeCell(uiDriver)) <= POOL_AT_HOME));
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd go along for now, in the car that waits for them or that they're in: their work, or to be at home.  BEHAVIOUR_NONE if it isn't for them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCarPools::GetCalledTo(uint16 uiWho)
{
	uint16	uiDriver;
	uint16	uiVehicle;
	bool	bToWork;

	uiDriver = GetDriverOf(uiWho);
	if (!IsStillWith(uiWho))
	{
		return BEHAVIOUR_NONE;
	}
	uiVehicle = GetCarOf(uiDriver);
	if (!mpcPeople->GetDrives()->HasRiders(uiVehicle) || (mpcPeople->GetDrives()->GetDriver(uiVehicle) != uiDriver))
	{
		return BEHAVIOUR_NONE;
	}
	bToWork = IsToWork(uiDriver);
	if (!bToWork && (GetCellsApart(GetPlaceCell(mpcPeople->GetWalkers()->Get(uiDriver)->sGoal), mpcPeople->GetHomeCell(uiWho)) > POOL_HOMES))
	{
		return BEHAVIOUR_NONE;
	}
	if (!mpcPeople->GetDrives()->IsRider(uiVehicle, uiWho) && ((mpcPeople->GetDrives()->GetState(uiVehicle) != DR_Taken) || !mpcPeople->GetDrives()->HasRoom(uiVehicle) || !IsByCar(uiWho, uiVehicle)))
	{
		return BEHAVIOUR_NONE;
	}
	if (mpcPeople->IsAsleep(uiWho) || (mpcPeople->GetCreature(uiWho)->uiUnwell != 0))
	{
		return BEHAVIOUR_NONE;
	}
	if (bToWork)
	{
		return (mpcPeople->GetWork()->IsDue(uiWho, POOL_EARLY) && !mpcPeople->GetWork()->IsAtPost(uiWho)) ? mpcPeople->GetWork()->GetOf(uiWho)->uiTask : (uint16)BEHAVIOUR_NONE;
	}
	return (!mpcPeople->GetWork()->IsDue(uiWho, 0) && !mpcPeople->IsHome(uiWho)) ? (uint16)PTA_DressForHome : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever drives has just done for the day, with the car by where they work.
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::IsToTakeHome(uint16 uiDriver)
{
	SPost*	psPost;
	int32	iSince;

	if (!mpcPeople->IsWell(uiDriver) || (mpcPeople->GetLotOfJob(uiDriver) == CITY_NONE) || (GetCarOf(uiDriver) == BEHAVIOUR_NONE) || mpcPeople->IsHome(uiDriver) || mpcPeople->IsAsleep(uiDriver) || mpcPeople->GetWork()->IsDue(uiDriver, 0))
	{
		return false;
	}
	psPost = mpcPeople->GetWork()->GetOf(uiDriver);
	iSince = (mpcPeople->GetMinuteOfDay() - psPost->sHours.uiTo + MINUTES_IN_DAY) % MINUTES_IN_DAY;
	return (iSince < POOL_HOMEWARD) && (mpcPeople->GetDrives()->HasRiders(GetCarOf(uiDriver)) || IsCarBy(uiDriver, GetPlaceCell(psPost->sPlace), POOL_CAR_NEAR));
}


//////////////////////////////////////////////////////////////////////////
//
// They go out to the car when somebody they go with has taken it, and whoever drives goes home with the rest before they do anything else.
//
//////////////////////////////////////////////////////////////////////////
void CCarPools::FindWant(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint16	uiTask;

	if (((GetDriverOf(uiWho) == BEHAVIOUR_NONE) && (NumWith(uiWho) == 0)) || (psWant->sReason.uiLevel == BL_Reaction))
	{
		return;
	}
	uiTask = (NumWith(uiWho) > 0) ? (IsToTakeHome(uiWho) ? (uint16)PTA_DressForHome : (uint16)BEHAVIOUR_NONE) : GetCalledTo(uiWho);
	if (uiTask != BEHAVIOUR_NONE)
	{
		sWant.Init(uiTask, POOL_STRENGTH, ITEM_NONE, BL_Duty, PDU_Work, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
		mpcPeople->DressFirst(uiWho, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever drives waits for one of those they have with them, who may still be at work for a few minutes.
//
//////////////////////////////////////////////////////////////////////////
bool CCarPools::IsComing(uint16 uiVehicle, uint16 uiDriver)
{
	uint16	uiWho;

	for (uiWho = GetFirstWith(uiDriver); uiWho != BEHAVIOUR_NONE; uiWho = GetNextWith(uiWho))
	{
		if ((uiVehicle != GetCarOf(uiDriver)) || mpcPeople->GetDrives()->IsRider(uiVehicle, uiWho))
		{
			continue;
		}
		if (GetCalledTo(uiWho) != BEHAVIOUR_NONE)
		{
			return true;
		}
		if (IsStillWith(uiWho) && !IsToWork(uiDriver) && mpcPeople->GetDrives()->HasRoom(uiVehicle) && mpcPeople->GetWork()->IsAtPost(uiWho) && IsByCar(uiWho, uiVehicle) && mpcPeople->GetWork()->IsDue(uiWho, 0) && !mpcPeople->GetWork()->IsDue(uiWho, POOL_LATE) &&
			(GetCellsApart(GetPlaceCell(mpcPeople->GetWalkers()->Get(uiDriver)->sGoal), mpcPeople->GetHomeCell(uiWho)) <= POOL_HOMES))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are on their way already, some other way, turn to the car.
//
//////////////////////////////////////////////////////////////////////////
void CCarPools::PassCar(uint16 uiVehicle, uint16 uiDriver)
{
	uint16	uiWho;

	for (uiWho = GetFirstWith(uiDriver); uiWho != BEHAVIOUR_NONE; uiWho = GetNextWith(uiWho))
	{
		if ((GetCarFor(uiWho) == uiVehicle) && mpcPeople->GetDrives()->HasRoom(uiVehicle) && IsByCar(uiWho, uiVehicle))
		{
			mpcPeople->GetChildren()->TurnTo(uiVehicle, uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCarPools::Pass(void)
{
	uint16	uiVehicle;
	uint16	uiDriver;
	uint32	uiDay;
	size	ui;

	uiDay = (uint32)mpcPeople->GetDay() + ((mpcPeople->GetMinuteOfDay() >= POOLS_MINUTE) ? 1 : 0);
	if (muiMade != uiDay)
	{
		MakePools();
		muiMade = uiDay;
	}
	if (mpcPeople->GetTicks() % POOL_LOOKS != 0)
	{
		return;
	}
	for (ui = 0; ui < mpcPeople->GetDrives()->NumTaken(); ui++)
	{
		uiVehicle = mpcPeople->GetDrives()->GetTakenVehicle(ui);
		uiDriver = mpcPeople->GetDrives()->GetDriver(uiVehicle);
		if ((mpcPeople->GetDrives()->GetState(uiVehicle) == DR_Taken) && (uiDriver != BEHAVIOUR_NONE) && (NumWith(uiDriver) > 0))
		{
			PassCar(uiVehicle, uiDriver);
		}
	}
}

