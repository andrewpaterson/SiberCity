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
#include "ServiceHours.h"
#include "WorkTables.h"


#define JOBLESS_ONE_IN		10		//Of those who could work.  Nobody's taken on at a new post while there are no more than that without.
#define HIRED_ONE_IN		15		//Posts there are to each that's added in a week, at most.
#define WEEKS_IN_HAND		2		//Weeks of what they pay out that whoever takes people on keeps back, and that a new post is reckoned to cost.
#define HIRED_AT_ONE		2		//In a week, at one firm or shop.
#define HIRED_CELLS			140		//Game cells from their home to it,
#define HIRED_FAR			180		//and minutes, as for any other post (CPersonWork::Find).


//////////////////////////////////////////////////////////////////////////
//
// Those who own a firm or a shop and have money put by take people on at the desks and machines that nobody works at, until few are
// without work.  It's after the books are closed, so what each of them has is known.  Those who live too far from any of it may move to where
// it is.  It says how many new posts there are.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::PassHiring(void)
{
	CArrayTemplate<uint16>		auiJobless;
	CArrayTemplate<uint16>		auiFar;				//Those of them who live near none of it.
	CArrayTemplate<SOpening>	asOpenings;
	CArrayTemplate<int32>		aiCorporations;		//What each can pay more a week.
	size						uiWorkers;
	size						ui;
	uint16						uiWho;
	uint16						uiHired;
	int32						iMost;
	int32						iSpare;

	auiJobless.Init();
	auiFar.Init();
	asOpenings.Init();
	aiCorporations.Init();
	uiHired = 0;
	uiWorkers = FindJobless(&auiJobless);
	iMost = Lesser((int32)auiJobless.NumElements() - (int32)(uiWorkers / JOBLESS_ONE_IN), (int32)Num() / HIRED_ONE_IN + 1);
	if (iMost > 0)
	{
		for (ui = 0; ui < mpcPeople->GetMoney()->NumCorporations(); ui++)
		{
			iSpare = GetCorporationsSpare((uint16)ui);
			aiCorporations.Add(&iSpare);
		}
		FindOpenings(&aiCorporations, &asOpenings);
	}
	while (((int32)uiHired < iMost) && !auiJobless.IsEmpty() && !asOpenings.IsEmpty())
	{
		ui = HashMix32(mpcPeople->GetSeed() + mpcPeople->GetDay() + (uint32)auiJobless.NumElements()) % auiJobless.NumElements();
		uiWho = *auiJobless.Get(ui);
		auiJobless.RemoveAt(ui);
		if (TakeOnNear(uiWho, &aiCorporations, &asOpenings))
		{
			uiHired++;
		}
		else
		{
			auiFar.Add(&uiWho);
		}
	}
	for (ui = 0; ui < auiJobless.NumElements(); ui++)
	{
		auiFar.Add(auiJobless.Get(ui));
	}
	uiHired = (uint16)(uiHired + PassMovingToWork(&auiFar, &aiCorporations, &asOpenings, iMost - uiHired));
	aiCorporations.Kill();
	asOpenings.Kill();
	auiFar.Kill();
	auiJobless.Kill();
	return uiHired;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody who could work and has none.  It says how many could, whether or not they do.
//
//////////////////////////////////////////////////////////////////////////
size CCityWork::FindJobless(CArrayTemplate<uint16>* pauiDest)
{
	size	uiWorkers;
	uint16	uiWho;

	uiWorkers = 0;
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (mpcPeople->IsGone(uiWho) || (mpcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || !mpcPeople->IsWell(uiWho) || !mpcPeople->HasHome(uiWho) || (mpcPeople->GetGangs()->GetOf(uiWho) != GANG_NONE) || mpcPeople->GetPrison()->IsIn(uiWho) || IsNeededAtHome(uiWho))
		{
			continue;
		}
		uiWorkers++;
		if ((mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) && (mpcPeople->GetCreature(uiWho)->uiUnwell == 0))
		{
			pauiDest->Add(&uiWho);
		}
	}
	return uiWorkers;
}


//////////////////////////////////////////////////////////////////////////
//
// What a corporation could pay more a week and still have some in hand.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWork::GetCorporationsSpare(uint16 uiCorporation)
{
	SCorporationBook*	psBook;

	psBook = mpcPeople->GetMoney()->GetCorporation(uiCorporation);
	return (psBook->iMoney - psBook->iLastCosts * WEEKS_IN_HAND) / WEEKS_IN_HAND;
}


//////////////////////////////////////////////////////////////////////////
//
// How much more a week a place that pays iWages now can pay, where paiCorporations is what's left of what each corporation can.  A shop has to have made that much
// last week, as its customers are the same however many serve them.  A works or an office sells whatever's made there.  The city has its
// own to look after.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWork::GetToHireWith(uint16 uiArea, int32 iWages, CArrayTemplate<int32>* paiCorporations)
{
	SPlaceBook*	psBook;
	SOwner		sOwner;
	int32		iSpare;

	psBook = mpcPeople->GetMoney()->GetPlace(uiArea);
	sOwner = mpcPeople->GetOwning()->GetOfArea(uiArea);
	if ((psBook == NULL) || (psBook->uiShut != 0) || (psBook->iLoan > 0) || mpcPeople->GetParts()->pcHomes->IsStall(uiArea))
	{
		return 0;
	}
	if (sOwner.uiKind == OW_Corporation)
	{
		iSpare = *paiCorporations->Get(sOwner.uiWhich);
	}
	else if ((sOwner.uiKind == OW_Person) || (sOwner.uiKind == OW_Household))
	{
		iSpare = (psBook->iTill - iWages * WEEKS_IN_HAND) / WEEKS_IN_HAND;
	}
	else
	{
		return 0;
	}
	return (mpcPeople->GetArea(uiArea)->uiArea == HA_Shop) ? Lesser(iSpare, psBook->iLast) : iSpare;
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody could be taken on: the desks, counters and machines that have fewer people than shifts, at places that aren't waiting for
// somebody already and that have the money.
//
//////////////////////////////////////////////////////////////////////////
void CCityWork::FindOpenings(CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasDest)
{
	CArrayTemplate<uint8>	auiPosts;		//By spot,
	CArrayTemplate<uint8>	abEmpty;		//by area,
	CArrayTemplate<int32>	aiWages;		//and a week, by area.
	SPost*					psPost;
	uint32					uiSpot;
	uint16					uiPost;
	uint16					uiArea;

	auiPosts.Init();
	auiPosts.AddNum(mpcPeople->GetParts()->pcHomes->NumSpots());
	auiPosts.Zero();
	abEmpty.Init();
	abEmpty.AddNum(mpcPeople->GetParts()->pcHomes->NumAreas());
	abEmpty.Zero();
	aiWages.Init();
	aiWages.AddNum(mpcPeople->GetParts()->pcHomes->NumAreas());
	aiWages.Zero();
	for (uiPost = 0; uiPost < Num(); uiPost++)
	{
		psPost = Get(uiPost);
		uiSpot = GetSpotOf(uiPost);
		if (uiSpot != HOME_SPOTS_NONE)
		{
			(*auiPosts.Get((size)uiSpot))++;
		}
		if ((psPost->uiWage == 0) || ((size)psPost->uiWorkplace >= abEmpty.NumElements()))
		{
			continue;
		}
		if (psPost->uiWho == BEHAVIOUR_NONE)
		{
			*abEmpty.Get(psPost->uiWorkplace) = 1;
		}
		else
		{
			*aiWages.Get(psPost->uiWorkplace) += (int32)psPost->uiWage * WORK_DAYS;
		}
	}
	for (uiArea = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); uiArea < mpcPeople->GetParts()->pcHomes->NumAreas(); uiArea++)
	{
		if (((mpcPeople->GetArea(uiArea)->uiArea == HA_Firm) || (mpcPeople->GetArea(uiArea)->uiArea == HA_Shop)) && (*abEmpty.Get(uiArea) == 0))
		{
			FindOpeningsIn(uiArea, *aiWages.Get(uiArea), &auiPosts, paiCorporations, pasDest);
		}
	}
	aiWages.Kill();
	abEmpty.Kill();
	auiPosts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No more than its owner can pay, though a corporation may be asked for the same money at many places until it's taken somebody on.
// Whoever's in charge comes up from below, and officers and warders are the city's.
//
//////////////////////////////////////////////////////////////////////////
void CCityWork::FindOpeningsIn(uint16 uiArea, int32 iWages, CArrayTemplate<uint8>* pauiPosts, CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasDest)
{
	const SWorkKind*	psKind;
	SHomeArea*			psArea;
	SOpening			sOpening;
	uint32				uiSpot;
	int32				iSpare;
	int32				iPay;
	int32				iLeft;

	psArea = mpcPeople->GetArea(uiArea);
	iSpare = GetToHireWith(uiArea, iWages, paiCorporations);
	iLeft = HIRED_AT_ONE;
	sOpening.uiArea = uiArea;
	sOpening.sDoor.Init(mpcPeople->GetLot(psArea->uiLot)->uiDoorX, mpcPeople->GetLot(psArea->uiLot)->uiDoorY);
	for (uiSpot = psArea->uiFirstSpot; (iLeft > 0) && (iSpare > 0) && (uiSpot < psArea->uiFirstSpot + psArea->uiSpots); uiSpot++)
	{
		sOpening.uiKind = mpcPeople->GetParts()->pcHomes->GetWorkKindOf(uiSpot);
		if (sOpening.uiKind == WORK_KIND_NONE)
		{
			continue;
		}
		psKind = GetWorkKind(sOpening.uiKind);
		sOpening.uiShift = *pauiPosts->Get((size)uiSpot);
		iPay = (int32)psKind->uiWageMost * WORK_DAYS;
		if ((psKind->uiRank != 0) || (psKind->uiDress == PDR_Police) || (psKind->uiHome == HK_Prison) || ((int32)sOpening.uiShift >= (int32)NumWorkShifts(psKind->uiShifts)) || (iSpare < iPay))
		{
			continue;
		}
		sOpening.uiSpot = uiSpot;
		pasDest->Add(&sOpening);
		iSpare -= iPay;
		iLeft--;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they could work there, and how many minutes it is from their home by when it's worked.  BEHAVIOUR_NONE if they couldn't, if
// it's too far, or if the corporation that has it has taken on as many as it can pay.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWork::GetWayToOpening(uint16 uiWho, SOpening* psOpening, CArrayTemplate<int32>* paiCorporations)
{
	STimetableEntry	sHours;
	uint16			uiFar;

	if ((GetCellsApart(mpcPeople->GetHomeCell(uiWho), psOpening->sDoor) > HIRED_CELLS) || !IsOpeningFor(uiWho, psOpening, paiCorporations))
	{
		return BEHAVIOUR_NONE;
	}
	MakeOpeningHours(&sHours, psOpening);
	mpcPeople->GetWayTimes()->SetRideMost(&sHours);
	uiFar = mpcPeople->GetDistance(uiWho, mpcPeople->GetCreature(uiWho)->sHome, mpcPeople->GetSpot(psOpening->uiSpot)->sPlace);
	mpcPeople->GetWayTimes()->EndRideMost();
	return (uiFar <= HIRED_FAR) ? uiFar : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they could work there and the corporation that has it hasn't taken on as many as it can pay, wherever they live.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::IsOpeningFor(uint16 uiWho, SOpening* psOpening, CArrayTemplate<int32>* paiCorporations)
{
	const SWorkKind*	psKind;
	SOwner				sOwner;

	psKind = GetWorkKind(psOpening->uiKind);
	sOwner = mpcPeople->GetOwning()->GetOfArea(psOpening->uiArea);
	return ((mpcPeople->GetWeapons()->Get(uiWho) == WE_None) || !IsUnarmed(psKind->uiDress)) &&
		((sOwner.uiKind != OW_Corporation) || (*paiCorporations->Get(sOwner.uiWhich) >= (int32)psKind->uiWageMost * WORK_DAYS));
}


//////////////////////////////////////////////////////////////////////////
//
// Always the same for one shift at one place.
//
//////////////////////////////////////////////////////////////////////////
void CCityWork::MakeOpeningHours(STimetableEntry* psDest, SOpening* psOpening)
{
	MakeWorkHours(psDest, GetWorkKind(psOpening->uiKind)->uiShifts, psOpening->uiShift, HashMix32(mpcPeople->GetSeed() * 149 + psOpening->uiSpot * 2 + psOpening->uiShift));
}


//////////////////////////////////////////////////////////////////////////
//
// At the nearest of them, which isn't one any more.  False if there's none for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWork::TakeOnNear(uint16 uiWho, CArrayTemplate<int32>* paiCorporations, CArrayTemplate<SOpening>* pasOpenings)
{
	uint16	uiFar;
	uint16	uiNearest;
	size	uiBest;
	size	ui;

	uiBest = 0;
	uiNearest = BEHAVIOUR_NONE;
	for (ui = 0; ui < pasOpenings->NumElements(); ui++)
	{
		uiFar = GetWayToOpening(uiWho, pasOpenings->Get(ui), paiCorporations);
		if (uiFar < uiNearest)
		{
			uiNearest = uiFar;
			uiBest = ui;
		}
	}
	if (uiNearest != BEHAVIOUR_NONE)
	{
		mpcPeople->GetWayTimes()->SetFromHome(uiWho);		//It can be much further than it's reckoned to be.
		uiNearest = GetWayToOpening(uiWho, pasOpenings->Get(uiBest), paiCorporations);
		mpcPeople->GetWayTimes()->EndFromHome();
	}
	if (uiNearest == BEHAVIOUR_NONE)
	{
		return false;
	}
	TakeOnAt(uiWho, pasOpenings->Get(uiBest), paiCorporations);
	pasOpenings->RemoveAt(uiBest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// At a new post there, which is theirs.
//
//////////////////////////////////////////////////////////////////////////
void CCityWork::TakeOnAt(uint16 uiWho, SOpening* psOpening, CArrayTemplate<int32>* paiCorporations)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;
	SOwner				sOwner;
	uint16				uiPost;

	psKind = GetWorkKind(psOpening->uiKind);
	sOwner = mpcPeople->GetOwning()->GetOfArea(psOpening->uiArea);
	if (sOwner.uiKind == OW_Corporation)
	{
		*paiCorporations->Get(sOwner.uiWhich) -= (int32)psKind->uiWageMost * WORK_DAYS;
	}
	MakeOpeningHours(&sHours, psOpening);
	uiPost = AddAt(mpcPeople->GetSpot(psOpening->uiSpot)->sPlace, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, psOpening->uiSpot);
	Get(uiPost)->uiWorkplace = psOpening->uiArea;
	Get(uiPost)->uiTask = (uint8)psKind->uiTask;
	Give(uiWho, uiPost);
}
