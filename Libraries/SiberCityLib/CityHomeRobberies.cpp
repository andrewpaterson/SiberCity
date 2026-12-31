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
// Which homes a gang robs while somebody's in, and who of them goes.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityMaker.h"
#include "CityPlaces.h"


#define CREW_LEAST			2
#define CREW_MOST_HOME		4
#define CREW_COMES			45		//Game cells that somebody comes from for it,
#define CREW_WALKS_MOST		70		//and minutes that they'd walk.
#define CREW_ARMED			10		//Game cells that each worse weapon makes up for.
#define ROB_WORTH_LEAST		50		//A home that isn't worth as much is left alone.
#define ROB_CASH			10		//What it's worth for each of these that they have,
#define ROB_CASH_MOST		150		//at most,
#define ROB_THING			12		//and for each of these that the dearest thing there is.
#define ROB_UNPAID			250		//What it's worth to them that somebody won't pay.
#define ROB_LUCK			80		//How much of which it is is chance.
#define UNPAID_TIMES		3		//That somebody has said no.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindJob(SJob* psDest) { return (psDest->uiKind == CRM_HomeRobbery) ? FindHomeRobbery(psDest) : FindBankJob(psDest); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever of a gang would and could be there soon, the best armed of the nearest first.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindCrew(uint8 uiGang, SPlace sBy, int32 iMost, int32 iComes, int32 iWalks, CArrayTemplate<uint16>* pauiDest)
{
	SInt32Vec2	sTo;
	uint16		uiWho;
	uint16		uiBest;
	int32		iFar;
	int32		iScore;
	int32		iBest;
	bool		bIn;
	size		ui;

	sTo = msParts.pcWays->GetStreetCell(sBy);
	do
	{
		uiBest = BEHAVIOUR_NONE;
		iBest = INT32_MIN;
		for (uiWho = 0; uiWho < NumWhos(); uiWho++)
		{
			if ((GetGangs()->GetOf(uiWho) != uiGang) || (GetProneness(uiWho) == 0) || IsOutOfReach(uiWho) || IsShutIn(uiWho))
			{
				continue;
			}
			iFar = GetCellsApart(GetWhereabouts(uiWho), sTo);
			iScore = (int32)GetWeapons()->Get(uiWho) * CREW_ARMED - iFar;
			bIn = false;
			for (ui = 0; ui < pauiDest->NumElements(); ui++)
			{
				bIn = bIn || (*pauiDest->Get(ui) == uiWho);
			}
			if (!bIn && (iFar <= iComes) && (iScore > iBest) && (GetDistance(uiWho, GetPlace(uiWho), sBy) <= iWalks))
			{
				iBest = iScore;
				uiBest = uiWho;
			}
		}
		if (uiBest != BEHAVIOUR_NONE)
		{
			pauiDest->Add(&uiBest);
		}
	}
	while ((uiBest != BEHAVIOUR_NONE) && ((int32)pauiDest->NumElements() < iMost));
}


//////////////////////////////////////////////////////////////////////////
//
// What a gang would get from it, or INT32_MIN where they'd leave it: where nobody grown's in, where somebody was robbed not long ago or is
// grieving, where many sleep in one room, and any of their own.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetWorthRobbing(uint16 uiDwelling, uint8 uiGang, uint8* puiWhy)
{
	SThingTerms	sTerms;
	SProtected*	psProtected;
	SHousehold*	psHousehold;
	uint32		uiItem;
	uint16		uiHousehold;
	uint16		uiWho;
	int32		iWorth;
	int32		iDearest;
	bool		bIn;
	size		ui;

	uiHousehold = mpHouseholds->GetDwelling(uiDwelling)->uiHousehold;
	if ((GetArea(uiDwelling)->uiHome == CITY_NONE) || (uiHousehold == BEHAVIOUR_NONE) || IsSleepersKind(GetArea(uiDwelling)->uiKind))
	{
		return INT32_MIN;
	}
	for (ui = 0; ui < NumCrewJobs(); ui++)
	{
		if ((GetCrewJob(ui)->uiKind == CRM_HomeRobbery) && (GetCrewJob(ui)->uiWhat == uiDwelling))
		{
			return INT32_MIN;
		}
	}
	psHousehold = mpHouseholds->Get(uiHousehold);
	bIn = false;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if (IsRobbedLately(uiWho) || IsAimedAt(uiWho) || (GetGrief()->GetSadness(uiWho) != 0) || (GetGangs()->GetOf(uiWho) != GANG_NONE) || (mcFamilies.FindFamilyOf(uiWho) != NULL) || IsDressOfLaw(GetPerson(uiWho)->uiDress))
		{
			return INT32_MIN;
		}
		bIn = bIn || ((GetCreature(uiWho)->uiAge >= CAG_Grown) && IsHome(uiWho));
	}
	iDearest = 0;
	for (uiItem = (psHousehold->uiThings != ITEM_NONE) ? mpItems->GetFirstHeld(psHousehold->uiThings) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		if (GetThingTerms(mpItems->GetState(uiItem), &sTerms) && (sTerms.uiSize <= TZ_Armful))
		{
			iDearest = Greater(iDearest, (int32)GetBelongings()->GetWorth(uiItem));
		}
	}
	iWorth = Lesser(psHousehold->iMoney / ROB_CASH, ROB_CASH_MOST);
	*puiWhy = (uint8)((iDearest / ROB_THING > iWorth) ? JW_Ornament : JW_Cash);
	iWorth += iDearest / ROB_THING;
	for (ui = 0; ui < mcProtection.NumShops(); ui++)
	{
		psProtected = mcProtection.GetShop(ui);
		if ((psProtected->uiRefused >= UNPAID_TIMES) && (GetGangs()->GetAt(msParts.pcHomes->GetShopDoor(psProtected->uiShop)) == uiGang) && IsSameOwner(GetOwnerOfArea(psProtected->uiShop), MakeOwner(OW_Person, psHousehold->uiFirst)))
		{
			iWorth += ROB_UNPAID;
			*puiWhy = JW_Unpaid;
		}
	}
	return (bIn && (iWorth >= ROB_WORTH_LEAST)) ? iWorth : INT32_MIN;
}


//////////////////////////////////////////////////////////////////////////
//
// The home that's worth the most to one of the gangs, from as far as its people come, and two to four of them for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindHomeRobbery(SJob* psDest)
{
	CArrayTemplate<uint16>	auiCrew;
	SPlace					sDoor;
	uint32					uiChance;
	uint16					uiDwelling;
	uint8					uiGang;
	uint8					uiWhy;
	int32					iScore;
	int32					iBest;
	int32					i;

	if (GetGangs()->Num() == 0)
	{
		return false;
	}
	uiChance = HashMix32(GetMinuteOfAll() * 8191u + 5);
	uiGang = (uint8)(uiChance % GetGangs()->Num());
	if (!GetFeuds()->IsGangLeft(uiGang) || (GetGangs()->Get(uiGang)->uiKind == GK_Family))
	{
		return false;
	}
	iBest = INT32_MIN;
	for (uiDwelling = 0; uiDwelling < msParts.pcHomes->NumDwellings(); uiDwelling++)
	{
		iScore = GetWorthRobbing(uiDwelling, uiGang, &uiWhy);
		if (iScore == INT32_MIN)
		{
			continue;
		}
		iScore += (int32)(HashMix32(uiChance + uiDwelling * 65599u) % ROB_LUCK);
		if (iScore <= iBest)
		{
			continue;
		}
		sDoor = GetOutsideOf(uiDwelling);
		auiCrew.Init();
		FindCrew(uiGang, sDoor, CREW_LEAST + (int32)((uiChance >> 8) % (CREW_MOST_HOME - CREW_LEAST + 1)), CREW_COMES, CREW_WALKS_MOST, &auiCrew);
		if (auiCrew.NumElements() >= CREW_LEAST)
		{
			iBest = iScore;
			psDest->Init(CRM_HomeRobbery);
			psDest->uiGang = uiGang;
			psDest->uiWhat = uiDwelling;
			psDest->uiWhy = uiWhy;
			psDest->uiAgainst = mpHouseholds->Get(mpHouseholds->GetDwelling(uiDwelling)->uiHousehold)->uiFirst;
			psDest->sPlace = FindWhereKept(uiDwelling);
			for (i = 0; i < (int32)auiCrew.NumElements(); i++)
			{
				psDest->Add(*auiCrew.Get(i), (uint8)((i == 0) ? JP_Leads : ((i == CREW_MOST_HOME - 1) ? JP_LooksOut : JP_Covers)));
			}
		}
		auiCrew.Kill();
	}
	return iBest != INT32_MIN;
}


//////////////////////////////////////////////////////////////////////////
//
// They force the door unless it's open, and a neighbour may hear it.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::OpenForJob(SJob* psJob)
{
	SCrime	sCrime;
	uint16	uiHears;
	uint8	uiHow;

	if (psJob->uiKind != CRM_HomeRobbery)
	{
		return WI_Open;
	}
	sCrime.Init(CRM_Burglary);
	sCrime.uiWho = psJob->GetHand(JP_Leads);
	sCrime.uiWith = psJob->GetHand(JP_Covers);
	sCrime.uiWhat = psJob->uiWhat;
	sCrime.uiAgainst = psJob->uiAgainst;
	uiHow = FindWayIn(&sCrime);
	if ((uiHow == WI_None) || (uiHow == WI_Forced))
	{
		uiHears = FindWhoHears(&sCrime);
		if (uiHears != BEHAVIOUR_NONE)
		{
			GetCases()->AddReport(sCrime.uiWho, sCrime.uiAgainst, CK_HomeRobbery, uiHears);
		}
	}
	return uiHow;
}


//////////////////////////////////////////////////////////////////////////
//
// Each somewhere of their own by the door, and then inside.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindForJob(uint16 uiWho, uint8 uiAt, SStepAt* psAt)
{
	SJob*	psJob;
	SPlace	sPlace;

	psJob = FindJobOf(uiWho);
	if (psJob == NULL)
	{
		return false;
	}
	if ((uiAt == PAT_JobCar) || (uiAt == PAT_GetAway))
	{
		return FindForGetaway(uiWho, uiAt, psAt);
	}
	psAt->sPlace = (uiAt == PAT_ByJob) ? GetOutsideOf(psJob->uiWhat) : psJob->sPlace;
	if (!mcStanding.Take(uiWho, psAt->sPlace) && mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace) && mcStanding.Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
	}
	return true;
}
