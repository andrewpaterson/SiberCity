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
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityPlaces.h"
#include "HomeTables.h"
#include "WorkTables.h"


#define MOVED_TRIES			4		//People without work who are asked for each place.
#define MOVED_FAR			120		//Minutes on foot from there that they'd live, at most.


//////////////////////////////////////////////////////////////////////////
//
// Each post that has stood empty looks further off for somebody once a week, at a minute of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCityWork::PassEmpty(void)
{
	uint32	uiPost;

	for (uiPost = (uint32)(mpcPeople->GetDay() % DAYS_IN_WEEK) * MINUTES_IN_DAY + mpcPeople->GetMinuteOfDay(); uiPost < Num(); uiPost += DAYS_IN_WEEK * MINUTES_IN_DAY)
	{
		FillFromAfar((uint16)uiPost);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By somebody without work who moves home for it.  False if it isn't empty or paid for, if whoever's over others there comes up from below, or
// if nobody can.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::FillFromAfar(uint16 uiPost)
{
	CArrayTemplate<uint16>	auiJobless;
	CArrayTemplate<uint16>	auiHomes;
	SPlaceToWork			sWork;
	SPost*					psPost;
	bool					bFilled;

	psPost = Get(uiPost);
	if ((psPost->uiWho != BEHAVIOUR_NONE) || (psPost->uiWage == 0) || (psPost->uiRank != 0))
	{
		return false;
	}
	memset(&sWork, 0, sizeof(SPlaceToWork));
	sWork.uiPost = uiPost;
	auiJobless.Init();
	auiHomes.Init();
	FindJobless(&auiJobless);
	FindHomesToLet(&auiHomes);
	bFilled = MoveToWork(&sWork, &auiJobless, &auiHomes, NULL);
	auiHomes.Kill();
	auiJobless.Kill();
	return bFilled;
}


//////////////////////////////////////////////////////////////////////////
//
// Those without work who live too far from any of the openings go to live near some, until iMost of them are filled.  It says how many were.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::PassMovingToWork(CArrayTemplate<uint16>* pauiJobless, CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasOpenings, int32 iMost)
{
	CArrayTemplate<uint16>	auiHomes;
	SPlaceToWork			sWork;
	uint16					uiHired;
	size					ui;

	auiHomes.Init();
	FindHomesToLet(&auiHomes);
	sWork.uiPost = BEHAVIOUR_NONE;
	uiHired = 0;
	while (((int32)uiHired < iMost) && !pasOpenings->IsEmpty())
	{
		ui = HashMix32(mpcPeople->GetSeed() * 3 + mpcPeople->GetDay() + (uint32)pasOpenings->NumElements()) % pasOpenings->NumElements();
		sWork.sOpening = *pasOpenings->Get(ui);
		pasOpenings->RemoveAt(ui);
		uiHired = (uint16)(uiHired + (MoveToWork(&sWork, pauiJobless, &auiHomes, paiCorporations) ? 1 : 0));
	}
	auiHomes.Kill();
	return uiHired;
}


//////////////////////////////////////////////////////////////////////////
//
// Those that nobody lives in and that aren't let by the bed, whatever they cost.
//
//////////////////////////////////////////////////////////////////////////
void CCityWork::FindHomesToLet(CArrayTemplate<uint16>* pauiDest)
{
	uint16	ui;

	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumDwellings(); ui++)
	{
		if (mpcPeople->GetHomes()->IsToLet(ui, 1, INT32_MAX) && !mpcPeople->IsLetByBed(ui))
		{
			pauiDest->Add(&ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Some of them are asked, until there's one who could work there and for whom there's a home near it.  All of their household moves at once, as
// those do who can't pay their rent, or they go with a bag in the days after.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::MoveToWork(SPlaceToWork* psWork, CArrayTemplate<uint16>* pauiJobless, CArrayTemplate<uint16>* pauiHomes, CArrayTemplate<int32>* paiCorporations)
{
	SPlace	sWork;
	uint32	uiChance;
	uint16	uiWho;
	uint16	uiDwelling;
	size	uiAt;
	size	uiHome;
	int32	iWages;
	int32	i;
	bool	bPost;
	bool	bAll;

	if (pauiJobless->IsEmpty() || pauiHomes->IsEmpty())
	{
		return false;
	}
	bPost = psWork->uiPost != BEHAVIOUR_NONE;
	sWork = bPost ? Get(psWork->uiPost)->sPlace : mpcPeople->GetSpot(psWork->sOpening.uiSpot)->sPlace;
	iWages = (int32)(bPost ? Get(psWork->uiPost)->uiWage : GetWorkKind(psWork->sOpening.uiKind)->uiWageLeast) * WORK_DAYS;
	mpcPeople->GetParts()->pcPaths->GetMeasures()->Measure(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(sWork));
	uiChance = HashMix32(mpcPeople->GetSeed() * 7 + sWork.uiHigh * 65599u + sWork.uiLow + mpcPeople->GetDay() * 31u);
	for (i = 0; i < Lesser(MOVED_TRIES, (int32)pauiJobless->NumElements()); i++)
	{
		uiAt = (uiChance + (uint32)i) % pauiJobless->NumElements();
		uiWho = *pauiJobless->Get(uiAt);
		if (!MayMoveForWork(uiWho, &bAll) || (bPost ? !MayTake(uiWho, psWork->uiPost) : !IsOpeningFor(uiWho, &psWork->sOpening, paiCorporations)))
		{
			continue;
		}
		uiHome = FindHomeBy(uiWho, bAll, sWork, iWages, pauiHomes);
		if (uiHome == pauiHomes->NumElements())
		{
			continue;
		}
		uiDwelling = *pauiHomes->Get(uiHome);
		if (!bAll)
		{
			mpcPeople->GetCouples()->AddMove(uiWho, BEHAVIOUR_NONE, uiDwelling);
		}
		else if (!mpcPeople->GetHomes()->MoveTo(mpcPeople->GetPerson(uiWho)->uiHousehold, uiDwelling))
		{
			continue;
		}
		pauiHomes->RemoveAt(uiHome);
		pauiJobless->RemoveAt(uiAt);
		if (bPost)
		{
			Give(uiWho, psWork->uiPost);
		}
		else
		{
			TakeOnAt(uiWho, &psWork->sOpening, paiCorporations);
		}
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who lives alone goes there with a bag, and so does whoever would leave nobody behind who needs them.  Otherwise it's all of their
// household at once, if nobody in it works.  Nobody goes in the middle of something at home or at the work that they've just lost.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::MayMoveForWork(uint16 uiWho, bool* pbAll)
{
	SHousehold*	psHousehold;
	uint16		uiOther;
	uint16		uiPartner;

	psHousehold = mpcPeople->GetHouseholdOf(uiWho);
	uiPartner = mpcPeople->GetCouples()->GetPartner(uiWho);
	*pbAll = !mpcPeople->IsLetByBed(psHousehold->uiDwelling) && ((psHousehold->uiPeople > 1) || (psHousehold->uiWeeksOwed != 0));
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcPeople->GetHouseholds()->GetNext(uiOther))
	{
		if (mpcPeople->GetCouples()->FindMove(uiOther) != NULL)
		{
			return false;
		}
		*pbAll = *pbAll && !IsJob(uiOther) && !IsBusyAtHome(uiOther);
	}
	if (mpcPeople->GetCouples()->IsPromised(psHousehold->uiDwelling) || IsWorkTask(mpcPeople->GetTaskOf(uiWho)) || (mpcPeople->GetTaskOf(uiWho) == PTA_EatLunch))
	{
		return false;
	}
	return *pbAll || ((psHousehold->uiWeeksOwed == 0) && ((uiPartner == BEHAVIOUR_NONE) || (mpcPeople->GetPerson(uiPartner)->uiHousehold != mpcPeople->GetPerson(uiWho)->uiHousehold)) && (mpcPeople->GetCouples()->CountMovers(uiWho) == 1));
}


//////////////////////////////////////////////////////////////////////////
//
// With anything in the building that they live in, but for their bed.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::IsBusyAtHome(uint16 uiWho)
{
	uint32	uiOffer;

	uiOffer = mpcPeople->GetSteps()->Get(uiWho)->sWant.uiOffer;
	return !mpcPeople->IsAsleep(uiWho) && !mpcPeople->GetSteps()->IsFree(uiWho) && (uiOffer != ITEM_NONE) && (mpcPeople->GetArea(mpcPeople->GetOffers()->Get(uiOffer)->uiArea)->uiLot == mpcPeople->GetArea(mpcPeople->GetHouseholdOf(uiWho)->uiDwelling)->uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of pauiHomes is the nearest to sWork, where the paths were last measured from, with a bed for each of them and a rent that iWages a
// week pays.  As many as there are if there's none.  Nobody goes to a free one who isn't in one now.
//
//////////////////////////////////////////////////////////////////////////
size CCityWork::FindHomeBy(uint16 uiWho, bool bAll, SPlace sWork, int32 iWages, CArrayTemplate<uint16>* pauiHomes)
{
	SDwelling*	psDwelling;
	SPlace		sHome;
	uint16		uiFar;
	uint16		uiLeast;
	uint8		uiPeople;
	size		uiBest;
	size		ui;
	int32		iFarThere;
	bool		bFree;

	uiPeople = bAll ? mpcPeople->GetHouseholdOf(uiWho)->uiPeople : (uint8)1;
	bFree = mpcPeople->GetHomes()->GetDwellingOf(uiWho)->uiRung == 0;
	iFarThere = mpcPeople->GetWayTimes()->GetFarToDoor(sWork);
	uiBest = pauiHomes->NumElements();
	uiLeast = MOVED_FAR + 1;
	for (ui = 0; ui < pauiHomes->NumElements(); ui++)
	{
		psDwelling = mpcPeople->GetHouseholds()->GetDwelling(*pauiHomes->Get(ui));
		if ((!bFree && (psDwelling->uiRung == 0)) || (psDwelling->uiBeds < uiPeople) || ((int32)psDwelling->uiRent > iWages * RENT_OF_WAGES / 100) || !mpcPeople->FindDwellingPlace(*pauiHomes->Get(ui), &sHome))
		{
			continue;
		}
		uiFar = mpcPeople->GetWayTimes()->GetMeasured(uiWho, sHome, iFarThere);
		if (uiFar < uiLeast)
		{
			uiBest = ui;
			uiLeast = uiFar;
		}
	}
	return uiBest;
}
