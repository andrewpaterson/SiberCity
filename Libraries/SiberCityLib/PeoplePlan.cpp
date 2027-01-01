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
#include "ProceduralLib/CreatureNeeds.h"
#include "HomeTables.h"
#include "PeoplePlan.h"


#define PEOPLE_TO_A_VISITOR	60		//Who live in the city.
#define PEOPLE_TO_A_DRIVER	50		//The same for those who come by car, if there are as many places outside the city for them.
#define VISITORS_OLD			20		//Of 100.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePlan::Init(void)
{
	mpcHomes = NULL;
	mcRandom.Init(0);
	masPeople.Init();
	masHouseholds.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePlan::Kill(void)
{
	masHouseholds.Kill();
	masPeople.Kill();
	mcRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No more people than uiMost: if there are homes for more, more of the homes are empty.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePlan::Make(CCityHomes* pcHomes, uint32 uiSeed, size uiMost)
{
	size	uiBeds;
	size	ui;
	int32	iLived;		//In 10000 homes.

	Kill();
	Init();
	mpcHomes = pcHomes;
	uiMost = (size)Lesser((int32)uiMost, BEHAVIOUR_NONE - 1);
	mcRandom.Kill();
	mcRandom.Init(uiSeed + 77);
	uiBeds = 0;
	for (ui = 0; ui < pcHomes->NumDwellings(); ui++)
	{
		uiBeds += (size)pcHomes->GetArea(ui)->uiBeds + pcHomes->GetArea(ui)->uiCots;
	}
	iLived = 100 * (100 - HOMES_EMPTY);
	iLived = (uiBeds > uiMost) ? (int32)((int64)iLived * (int64)uiMost / (int64)uiBeds) : iLived;
	for (ui = 0; ui < pcHomes->NumDwellings(); ui++)
	{
		uiBeds = (size)pcHomes->GetArea(ui)->uiBeds + pcHomes->GetArea(ui)->uiCots;
		if ((mcRandom.Next(0, 9999) < iLived) && (masPeople.NumElements() + uiBeds <= uiMost) && (!IsStudioForTwo(pcHomes->GetArea(ui)) || !IsLikely(&mcRandom, STUDIOS_EMPTY)))
		{
			AddHousehold((uint16)ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Some for so many who live there, each by themselves: first those who come by train, if there are any, and then those who come by car, one at
// most for each of uiOutside.  None for a handful of people.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePlan::AddVisitors(bool bTrains, size uiOutside)
{
	int32	iPeople;
	int32	iByTrain;
	int32	iByCar;
	int32	i;

	iPeople = (int32)NumPeople();
	iByTrain = bTrains ? Lesser(iPeople / PEOPLE_TO_A_VISITOR, BEHAVIOUR_NONE - 1 - iPeople) : 0;
	iByCar = Lesser(Lesser(iPeople / PEOPLE_TO_A_DRIVER, (int32)uiOutside), BEHAVIOUR_NONE - 1 - iPeople - iByTrain);
	for (i = 0; i < iByTrain + iByCar; i++)
	{
		AddVisitor(i >= iByTrain);
	}
}
void CPeoplePlan::AddVisitor(bool bByCar)
{
	SPlannedHousehold	sHousehold;
	bool				bWoman;

	memset(&sHousehold, 0, sizeof(SPlannedHousehold));
	sHousehold.uiDwelling = BEHAVIOUR_NONE;
	sHousehold.uiFirst = (uint16)NumPeople();
	sHousehold.bComesByCar = bByCar;
	bWoman = IsLikely(&mcRandom, 50);	//One at a time, as which of a line's calls is made first isn't settled.
	AddPerson(&sHousehold, (uint8)(IsLikely(&mcRandom, VISITORS_OLD) ? CAG_Old : CAG_Grown), bWoman);
	masHouseholds.Add(&sHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPeoplePlan::NumPeople(void) const { return masPeople.NumElements(); }
size CPeoplePlan::NumHouseholds(void) const { return masHouseholds.NumElements(); }
SPlannedPerson* CPeoplePlan::GetPerson(size uiPerson) { return masPeople.Get(uiPerson); }
SPlannedHousehold* CPeoplePlan::GetHousehold(size uiHousehold) { return masHouseholds.Get(uiHousehold); }
bool CPeoplePlan::IsStudioForTwo(SHomeArea* psArea) { return (psArea->uiKind == HK_Studio) && (psArea->uiBeds == 2) && (psArea->uiCots == 0); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePlan::AddPerson(SPlannedHousehold* psHousehold, uint8 uiAge, bool bWoman)
{
	SPlannedPerson*	psPerson;

	psPerson = masPeople.Add();
	psPerson->uiAge = uiAge;
	psPerson->bWoman = bWoman;
	switch (uiAge)
	{
	case CAG_Baby:	psPerson->uiYears = (uint8)mcRandom.Next(0, 2);		break;
	case CAG_Child:	psPerson->uiYears = (uint8)mcRandom.Next(5, 12);	break;
	case CAG_Teen:	psPerson->uiYears = (uint8)mcRandom.Next(13, 17);	break;
	case CAG_Grown:	psPerson->uiYears = (uint8)mcRandom.Next(19, 62);	break;
	default:		psPerson->uiYears = (uint8)mcRandom.Next(66, 88);	break;
	}
	psHousehold->uiPeople++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePlan::AddHousehold(uint16 uiDwelling)
{
	const SHomeTerms*	psTerms;
	SPlannedHousehold	sHousehold;
	SHomeArea*			psArea;
	int32				iRent;
	int32				i;
	bool				bWomanToo;

	psArea = mpcHomes->GetArea(uiDwelling);
	psTerms = &gasHomeTerms[psArea->uiKind];
	iRent = GetListedRent(psArea->uiKind, psArea->uiBeds);
	sHousehold.uiDwelling = uiDwelling;
	sHousehold.uiFirst = (uint16)masPeople.NumElements();
	sHousehold.uiPeople = 0;
	sHousehold.bPartners = false;
	sHousehold.bFlatmates = false;
	sHousehold.iMoney = psTerms->uiMoneyLeast + mcRandom.Next(0, iRent * psTerms->uiWeeksMoney);
	sHousehold.iMoney += mcRandom.Next(0, 60);
	if (((psArea->uiBeds == 1) && (psArea->uiCots == 0)) || (IsStudioForTwo(psArea) && IsLikely(&mcRandom, STUDIOS_LET_TO_ONE)))
	{
		bWomanToo = IsLikely(&mcRandom, 50);	//One at a time, as which of a line's calls is made first isn't settled.
		AddPerson(&sHousehold, (uint8)((!IsSleepersKind(psArea->uiKind) && (psArea->uiKind != HK_Caretaker) && IsLikely(&mcRandom, 14)) ? CAG_Old : CAG_Grown), bWomanToo);
	}
	else if ((psArea->uiKind == HK_SharedFlat) || ((psArea->uiKind == HK_Shack) && IsLikely(&mcRandom, 35)))
	{
		sHousehold.bFlatmates = true;
		for (i = 0; i < psArea->uiBeds; i++)
		{
			if ((i == 0) || IsLikely(&mcRandom, 93))
			{
				AddPerson(&sHousehold, CAG_Grown, IsLikely(&mcRandom, 50));
			}
		}
	}
	else
	{
		AddFamily(&sHousehold, psArea);
	}
	masHouseholds.Add(&sHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
// One or two who are grown, or a couple who are old, and those who'd be with them.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePlan::AddFamily(SPlannedHousehold* psHousehold, SHomeArea* psArea)
{
	int32	iBeds;
	bool	bWoman;
	bool	bWomanToo;

	iBeds = psArea->uiBeds;
	bWoman = IsLikely(&mcRandom, 50);
	if ((iBeds == 2) && (psArea->uiCots == 0) && IsLikely(&mcRandom, 22))
	{
		AddPerson(psHousehold, CAG_Old, bWoman);
		AddPerson(psHousehold, CAG_Old, !bWoman);
		psHousehold->bPartners = true;
		return;
	}
	AddPerson(psHousehold, CAG_Grown, bWoman);
	iBeds--;
	if ((iBeds > 0) && IsLikely(&mcRandom, 76))
	{
		AddPerson(psHousehold, CAG_Grown, IsLikely(&mcRandom, 8) ? bWoman : !bWoman);
		psHousehold->bPartners = true;
		iBeds--;
	}
	if ((iBeds > 1) && IsLikely(&mcRandom, 25))
	{
		AddPerson(psHousehold, CAG_Old, IsLikely(&mcRandom, 60));
		iBeds--;
	}
	for (; iBeds > 0; iBeds--)
	{
		if (IsLikely(&mcRandom, 90))
		{
			bWomanToo = IsLikely(&mcRandom, 50);
			AddPerson(psHousehold, (uint8)(IsLikely(&mcRandom, 62) ? CAG_Child : CAG_Teen), bWomanToo);
		}
	}
	if ((psArea->uiCots > 0) && IsLikely(&mcRandom, 85))
	{
		AddPerson(psHousehold, CAG_Baby, IsLikely(&mcRandom, 50));
	}
}
