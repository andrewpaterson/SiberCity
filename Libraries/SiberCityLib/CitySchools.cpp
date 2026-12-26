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
// Where a city's young are by day: the desks of its schools, and the cots of its nurseries.  The rest of CCityBehaviour is in
// CityBehaviour.cpp and CityShopping.cpp.
//
//////////////////////////////////////////////////////////////////////////
#include "CityBehaviour.h"
#include "HomeTables.h"


#define NURSERY_SOONER		15		//Minutes that a baby's there before it's needed to be,
#define NURSERY_LATER		20		//and after the first who can fetch it has done with work.
#define NURSERY_AWAY_MOST	120		//The longest that whoever takes it on their way to work has for that.
#define NURSERY_LEAST		60


//////////////////////////////////////////////////////////////////////////
//
// The storeys of schools that have desks, and the schools that aren't gone into.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindSchools(CArrayTemplate<SCitySchool>* pasSchools)
{
	SHomeArea*	psArea;
	SCityLot*	psLot;
	SCitySchool	sSchool;
	size		ui;

	for (ui = msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		psArea = msParts.pcHomes->GetArea(ui);
		sSchool.uiLot = psArea->uiLot;
		sSchool.uiArea = (uint16)ui;
		sSchool.uiDesk = (psArea->uiKind == HK_School) ? msParts.pcHomes->FindSpot((uint16)ui, CPA_SchoolDesk) : HOME_SPOTS_NONE;
		if (sSchool.uiDesk != HOME_SPOTS_NONE)
		{
			pasSchools->Add(&sSchool);
		}
	}
	for (ui = 0; ui < msParts.pcCity->mcRecords.NumLots(); ui++)
	{
		psLot = msParts.pcCity->mcRecords.GetLot(ui);
		if ((psLot->uiUse == LU_School) && !IsGoneInto(ui) && msParts.pcPaths->IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			sSchool.uiLot = (uint16)ui;
			sSchool.uiArea = BEHAVIOUR_NONE;
			sSchool.uiDesk = HOME_SPOTS_NONE;
			pasSchools->Add(&sSchool);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A desk of their own at the nearest that has one, if they could walk to it.  The way is measured from their home already.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddSchool(uint16 uiWho, CArrayTemplate<SCitySchool>* pasSchools)
{
	const STimetableEntry*	psHours;
	SCitySchool*			psSchool;
	SCitySchool*			psBest;
	SCityLot*				psLot;
	SPlace					sPlace;
	uint16					uiPost;
	size					ui;
	int32					iFar;
	int32					iBest;

	psBest = NULL;
	iBest = WALK_TO_POST_MOST + 1;
	for (ui = 0; ui < pasSchools->NumElements(); ui++)
	{
		psSchool = pasSchools->Get(ui);
		psLot = msParts.pcCity->mcRecords.GetLot(psSchool->uiLot);
		iFar = msParts.pcPaths->GetMeasured(SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY));
		if ((iFar < iBest) && ((psSchool->uiArea == BEHAVIOUR_NONE) || (psSchool->uiDesk != HOME_SPOTS_NONE)))
		{
			iBest = iFar;
			psBest = psSchool;
		}
	}
	if (psBest == NULL)
	{
		return;
	}
	psHours = (GetCreature(uiWho)->uiAge == CAG_Child) ? &gsChildSchool : &gsTeenSchool;
	sPlace = (psBest->uiDesk != HOME_SPOTS_NONE) ? msParts.pcHomes->GetSpot(psBest->uiDesk)->sPlace : GetInsideOf(msParts.pcCity->mcRecords.GetLot(psBest->uiLot));
	uiPost = AddPostAt(sPlace, psHours, 0, PDR_Office, 0, psBest->uiDesk);
	if (psBest->uiArea != BEHAVIOUR_NONE)
	{
		GetPost(uiPost)->uiWorkplace = psBest->uiArea;
		psBest->uiDesk = msParts.pcHomes->FindSpot(psBest->uiArea, CPA_SchoolDesk, psBest->uiDesk);
	}
	GivePost(uiWho, uiPost);
}


//////////////////////////////////////////////////////////////////////////
//
// A post at each of the city's nurseries' cots, that no baby has yet.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddCots(void)
{
	STimetableEntry	sHours;
	uint32			uiSpot;
	size			ui;

	sHours = gsChildSchool;
	sHours.uiDays = 0;
	for (ui = msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		if (msParts.pcHomes->GetArea(ui)->uiKind != HK_School)
		{
			continue;
		}
		uiSpot = msParts.pcHomes->FindSpot((uint16)ui, CPA_NurseryCot);
		for (; uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot((uint16)ui, CPA_NurseryCot, uiSpot))
		{
			AddPostAt(msParts.pcHomes->GetSpot(uiSpot)->sPlace, &sHours, 0, PDR_Home, 0, uiSpot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// When all of a household who are grown are at work, with the time it takes to take a baby to a nursery first.  False if
// there's always somebody at home, or they work at night, or never all at once.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::GetHoursAlone(uint16 uiHousehold, STimetableEntry* psDest)
{
	SHousehold*	psHousehold;
	SPost*		psPost;
	uint16		uiWho;
	uint8		uiMember;
	int32		iFrom;
	int32		iTo;
	int32		iFar;

	psHousehold = mpHouseholds->Get(uiHousehold);
	*psDest = gsChildSchool;
	psDest->uiDays = DAYS_ALL;
	iFrom = 0;
	iTo = MINUTES_IN_DAY;
	for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
	{
		uiWho = (uint16)(psHousehold->uiFirst + uiMember);
		if (GetCreature(uiWho)->uiAge < CAG_Grown)
		{
			continue;
		}
		psPost = IsJob(uiWho) ? GetPost(GetPerson(uiWho)->uiPost) : NULL;
		if ((psPost == NULL) || (psPost->sHours.uiTo <= psPost->sHours.uiFrom))
		{
			return false;
		}
		iFar = GetDistance(uiWho, GetCreature(uiWho)->sHome, psPost->sPlace) + NURSERY_SOONER;
		iFrom = Greater(iFrom, (int32)psPost->sHours.uiFrom - Lesser(iFar, NURSERY_AWAY_MOST));
		iTo = Lesser(iTo, (int32)psPost->sHours.uiTo + NURSERY_LATER);
		psDest->uiDays &= psPost->sHours.uiDays;
	}
	psDest->uiFrom = (uint16)iFrom;
	psDest->uiTo = (uint16)Lesser(iTo, MINUTES_IN_DAY - 1);
	return (psDest->uiDays != 0) && (psDest->uiTo >= psDest->uiFrom + NURSERY_LEAST);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest cot at a nursery that no baby has, if it could be walked to: its post, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindCot(uint16 uiBaby)
{
	SPost*	psPost;
	uint32	uiSpot;
	uint16	uiPost;
	uint16	uiBest;
	uint16	uiDoor;
	int32	iFar;
	int32	iBest;

	uiBest = BEHAVIOUR_NONE;
	iBest = WALK_TO_POST_MOST + 1;
	msParts.pcPaths->Measure(GetHomeCell(uiBaby));
	for (uiPost = 0; uiPost < NumPosts(); uiPost++)
	{
		psPost = GetPost(uiPost);
		uiSpot = *mauiPostSpots.Get(uiPost);
		if ((psPost->uiWho != BEHAVIOUR_NONE) || (psPost->uiWage != 0) || (uiSpot == HOME_SPOTS_NONE) || (msParts.pcHomes->GetSpot(uiSpot)->uiAt != CPA_NurseryCot))
		{
			continue;
		}
		uiDoor = msParts.pcWays->GetDoorOf(psPost->sPlace);
		iFar = (uiDoor != CITY_NONE) ? (int32)msParts.pcPaths->GetMeasured(msParts.pcWays->GetDoor(uiDoor)->sOutside) : INT32_MAX;
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = uiPost;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// A household's baby has a cot at a nursery for as long as all of them work, in the hours that they do.  One that's there when
// that's no longer so is fetched first.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FitNursery(uint16 uiHousehold)
{
	STimetableEntry	sHours;
	SHousehold*		psHousehold;
	uint16			uiWho;
	uint8			uiMember;
	bool			bAlone;

	if (uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	psHousehold = mpHouseholds->Get(uiHousehold);
	for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
	{
		uiWho = (uint16)(psHousehold->uiFirst + uiMember);
		if (GetCreature(uiWho)->uiAge != CAG_Baby)
		{
			continue;
		}
		bAlone = GetHoursAlone(uiHousehold, &sHours);
		if (bAlone && (GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE))
		{
			GivePost(uiWho, FindCot(uiWho));
		}
		else if (!bAlone && !IsAtPost(uiWho) && (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE))
		{
			GivePost(uiWho, BEHAVIOUR_NONE);
		}
		if (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)
		{
			sHours.uiDays = (uint8)(bAlone ? sHours.uiDays : 0);
			GetPost(GetPerson(uiWho)->uiPost)->sHours = sHours;
		}
	}
}
