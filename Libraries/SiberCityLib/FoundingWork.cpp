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
#include "CityFounding.h"
#include "FoundingWork.h"
#include "HomeTables.h"
#include "ServiceHours.h"
#include "ShopTables.h"
#include <stdlib.h>


#define WARDERS_A_SHIFT		2
#define WAGE_AMISS			2	//How much further off work seems for each of a day's wage that it's out by, in eighths of a game cell.
#define SHOPS_FIRST			4	//How many times nearer a shop with nobody in it seems than it is.
#define WAGE_LEAST			60	//Where a lot isn't gone into and has a post that nobody has.
#define WAGE_MOST			130
#define POSTS_TO_VACANCY	25	//How many there are to each that nobody has, to begin with.
#define WAY_MINUTES_MOST	180	//From door to door, to work, for those who have some to begin with.
#define SWAP_FROM			30		//Game cells to work that somebody would like to be less.
#define SWAP_SAVES			400		//The least that two have to save between them, in the squares of their ways: one long way is worse than two short ones.
#define SWAP_TRIES			4000	//About the most others that somebody asks.
#define SWAP_ROUNDS			3
#define SWAP_FAR_MOST		10000	//Its square's still small enough to add up.
#define SWAP_WAGES_OF_10	3		//How much of the better wage one of them can be short of it.
#define NIGHT_ASKED			20		//How many of those who live nearest to night work are asked to do it instead of what they do by day.
#define LATE_RIDE_MOST		120		//Minutes for a ride that work leaves which begins early or ends late.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::Init(CCityFounding* pcFounding)
{
	mpcFounding = pcFounding;
	mpcPeople = pcFounding->GetPeople();
	maiRides.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::Kill(void)
{
	maiRides.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether those who work in a lot do it in its rooms, and not somewhere inside that nobody sees.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingWork::IsGoneInto(size uiLot)
{
	switch (mpcPeople->GetLot(uiLot)->uiUse)
	{
	case LU_Offices:
	case LU_DataHall:
	case LU_Shops:
		return true;
	case LU_Factory:
	case LU_Warehouse:
	case LU_PowerStation:
	case LU_Police:
	case LU_Clinic:
	case LU_School:
	case LU_Arch:
		return mpcPeople->GetParts()->pcHomes->IsWorkLot(uiLot);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every desk, counter and machine that someone works at where the rooms are gone into, and so many places in each lot that
// isn't gone into.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::FindWorkplaces(CArrayTemplate<SCityWork>* pasWork)
{
	CArrayTemplate<uint16>	auiPosts;	//In an area, by kind.
	SHomeArea*				psArea;
	SCityLot*				psLot;
	SCityWork				sWork;
	uint32					uiSpot;
	uint8					uiKind;
	size					ui;

	sWork.uiSpot = HOME_SPOTS_NONE;
	sWork.uiShift = 0;
	sWork.uiFilled = 0;
	sWork.uiLast = BEHAVIOUR_NONE;
	for (ui = 0; ui < mpcPeople->GetParts()->pcCity->GetRecords()->NumLots(); ui++)
	{
		psLot = mpcPeople->GetLot(ui);
		if ((psLot->uiJobs > 0) && !IsGoneInto(ui) && mpcPeople->GetParts()->pcPaths->IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			sWork.uiLot = (uint16)ui;
			sWork.uiArea = BEHAVIOUR_NONE;
			sWork.uiKind = WORK_KIND_NONE;
			sWork.uiPlaces = psLot->uiJobs;
			pasWork->Add(&sWork);
		}
	}
	auiPosts.Init();
	auiPosts.AddNum(NumWorkKinds());
	for (ui = mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		if ((psArea->uiArea != HA_Staff) && (psArea->uiArea != HA_Firm) && (psArea->uiArea != HA_Shop))
		{
			continue;
		}
		auiPosts.Zero();
		for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
		{
			uiKind = mpcPeople->GetParts()->pcHomes->GetWorkKindOf(uiSpot);
			if (uiKind != WORK_KIND_NONE)
			{
				(*auiPosts.Get(uiKind))++;
			}
		}
		for (uiKind = 0; uiKind < NumWorkKinds(); uiKind++)
		{
			sWork.uiLot = psArea->uiLot;
			sWork.uiArea = (uint16)ui;
			sWork.uiKind = uiKind;
			sWork.uiPlaces = (uint16)(*auiPosts.Get(uiKind) * NumWorkShifts(GetWorkKind(uiKind)->uiShifts));
			if (sWork.uiPlaces > 0)
			{
				pasWork->Add(&sWork);
			}
		}
	}
	auiPosts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The storeys of schools that have desks, and the schools that aren't gone into.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::FindSchools(CArrayTemplate<SCitySchool>* pasSchools)
{
	SHomeArea*	psArea;
	SCityLot*	psLot;
	SCitySchool	sSchool;
	size		ui;

	for (ui = mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		sSchool.uiLot = psArea->uiLot;
		sSchool.uiArea = (uint16)ui;
		sSchool.uiDesk = (psArea->uiKind == HK_School) ? mpcPeople->GetParts()->pcHomes->FindSpot((uint16)ui, CPA_SchoolDesk) : HOME_SPOTS_NONE;
		if (sSchool.uiDesk != HOME_SPOTS_NONE)
		{
			pasSchools->Add(&sSchool);
		}
	}
	for (ui = 0; ui < mpcPeople->GetParts()->pcCity->GetRecords()->NumLots(); ui++)
	{
		psLot = mpcPeople->GetLot(ui);
		if ((psLot->uiUse == LU_School) && !IsGoneInto(ui) && mpcPeople->GetParts()->pcPaths->IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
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
// The next there is at a place of work, at uiWage or as near it as that work pays.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingWork::AddPostIn(SCityWork* psWork, uint16 uiWage)
{
	const SWorkKind*	psKind;
	SHomeArea*			psArea;
	STimetableEntry		sHours;
	SCityLot*			psLot;
	uint16				uiPost;
	uint8				uiDress;
	int16				iSooner;
	int32				iShift;

	psWork->uiPlaces--;
	psWork->uiFilled++;
	if (psWork->uiKind == WORK_KIND_NONE)
	{
		psLot = mpcPeople->GetLot(psWork->uiLot);
		uiDress = GetPostDress(psLot->uiUse);
		sHours.uiFrom = (uint16)((uiDress == PDR_Office) ? 8 * 60 + 15 * mpcPeople->Random(0, 7) : ((uiDress == PDR_Work) ? 6 * 60 + 30 + 15 * mpcPeople->Random(0, 8) : 8 * 60 + 15 * mpcPeople->Random(0, 11)));
		sHours.uiTo = (uint16)(sHours.uiFrom + 8 * 60 + 15 * mpcPeople->Random(0, 6));
		sHours.uiDays = 0x1f;
		if (uiDress != PDR_Office)
		{
			iSooner = mpcPeople->Random(0, DAYS_IN_WEEK - 1);
			sHours.uiDays = (uint8)(((0x1f << iSooner) | (0x1f >> (DAYS_IN_WEEK - iSooner))) & DAYS_ALL);
		}
		sHours.uiWhat = 0;
		sHours.uiStrength = 0;
		sHours.uiChance = TIMETABLE_CERTAIN;
		sHours.uiVary = 5;
		return mpcPeople->GetWork()->AddAt(GetInsideOf(psLot), &sHours, uiWage, uiDress, 0, HOME_SPOTS_NONE);
	}

	psKind = GetWorkKind(psWork->uiKind);
	if (psWork->uiShift == 0)
	{
		psArea = mpcPeople->GetArea(psWork->uiArea);
		psWork->uiSpot = (psWork->uiSpot == HOME_SPOTS_NONE) ? psArea->uiFirstSpot : psWork->uiSpot + 1;
		while (mpcPeople->GetParts()->pcHomes->GetWorkKindOf(psWork->uiSpot) != psWork->uiKind)
		{
			psWork->uiSpot++;
		}
	}
	iShift = (psKind->uiShifts == WS_Stall) ? (mpcPeople->GetArea(psWork->uiArea)->bLate ? 1 : 0) : psWork->uiShift;
	MakeWorkHours(&sHours, psKind->uiShifts, iShift, HashMix32(mpcPeople->GetSeed() * 149 + psWork->uiSpot * 2 + psWork->uiShift));
	psWork->uiShift = (uint8)((psWork->uiShift + 1) % NumWorkShifts(psKind->uiShifts));
	uiWage = (uint16)Lesser(Greater(uiWage, psKind->uiWageLeast), psKind->uiWageMost);
	uiPost = mpcPeople->GetWork()->AddAt(mpcPeople->GetSpot(psWork->uiSpot)->sPlace, &sHours, uiWage, psKind->uiDress, psKind->uiRank, psWork->uiSpot);
	mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = psWork->uiArea;
	mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
	return uiPost;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a shop's, and there's an hour that nobody's there who should be.  A prison's to have two warders at every hour, and one of
// each of the others.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingWork::IsShortOfStaff(SCityWork* psWork)
{
	if (IsPrisonWork(psWork))
	{
		return (psWork->uiPlaces > 0) && (psWork->uiFilled < NumWorkShifts(GetWorkKind(psWork->uiKind)->uiShifts) * ((GetWorkKind(psWork->uiKind)->uiDress == PDR_Warder) ? WARDERS_A_SHIFT : 1));
	}
	return (psWork->uiPlaces > 0) && (psWork->uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetArea(psWork->uiArea)->uiArea == HA_Shop) && (psWork->uiFilled < NumWorkShifts(GetWorkKind(psWork->uiKind)->uiShifts));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's what a constable or whoever's at the charge desk does.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingWork::IsPoliceWork(SCityWork* psWork)
{
	return (psWork->uiKind != WORK_KIND_NONE) && (GetWorkKind(psWork->uiKind)->uiDress == PDR_Police);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's in the city's prison.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingWork::IsPrisonWork(SCityWork* psWork) { return (psWork->uiKind != WORK_KIND_NONE) && (GetWorkKind(psWork->uiKind)->uiHome == HK_Prison); }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's at one of the few banks and car dealers that a city has.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingWork::IsRareWork(SCityWork* psWork)
{
	uint8	uiOpens;

	uiOpens = (psWork->uiKind != WORK_KIND_NONE) ? GetWorkKind(psWork->uiKind)->uiOpens : (uint8)SV_None;
	return (uiOpens == SV_Bank) || (uiOpens == SV_Cars);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's at a food stall in the street.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingWork::IsStallWork(SCityWork* psWork) { return (psWork->uiArea != BEHAVIOUR_NONE) && mpcPeople->GetParts()->pcHomes->IsStall(psWork->uiArea); }


//////////////////////////////////////////////////////////////////////////
//
// How long the ride is from somebody's front door to each workplace, if that isn't known already.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::FindRides(SInt32Vec2 sHome, CArrayTemplate<SCityWork>* pasWork)
{
	SCityLot*	psLot;
	size		ui;

	if ((maiRides.NumElements() == pasWork->NumElements()) && (msRidesFrom.x == sHome.x) && (msRidesFrom.y == sHome.y))
	{
		return;
	}
	msRidesFrom = sHome;
	maiRides.ReInit();
	maiRides.AddNum(pasWork->NumElements());
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psLot = mpcPeople->GetLot(pasWork->Get(ui)->uiLot);
		*maiRides.Get(ui) = mpcPeople->GetWayTimes()->GetRideTicks(sHome, SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At about the nearest place of work that has room for one more and pays what those who live where they do have.  A shop that
// would be shut without them comes before others.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingWork::AddWork(uint16 uiWho, CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SWorkmates>* pasWorkmates, uint8 uiHomeKind)
{
	const SWorkKind*	psKind;
	SCityWork*			psWork;
	SCityLot*			psLot;
	SWorkmates			sWorkmates;
	SPlace				sDoor;
	SInt32Vec2			sHome;
	uint16				uiWage;
	size				uiBest;
	size				ui;
	int32				iFar;
	int32				iAmiss;
	int32				iBest;

	sDoor = mpcPeople->GetSpots()->GetOutside(uiWho);
	uiWage = (uint16)mpcPeople->Random((int16)gasHomeTerms[uiHomeKind].uiWageLeast, (int16)gasHomeTerms[uiHomeKind].uiWageMost);
	mpcPeople->GetWayTimes()->SetFromHome(uiWho);
	sHome = mpcPeople->GetHomeCell(uiWho);
	FindRides(sHome, pasWork);
	uiBest = 0;
	iBest = INT32_MAX;
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		if (psWork->uiPlaces == 0)
		{
			continue;
		}
		psLot = mpcPeople->GetLot(psWork->uiLot);
		mpcPeople->GetWayTimes()->SetRideMost(GetRideMostIn(psWork));
		iFar = mpcPeople->GetWayTimes()->GetFarFromHome(uiWho, sHome, SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY), *maiRides.Get(ui)) * (WORK_NEARER + (int32)(HashMix32(uiWho * 1000u + (uint32)ui) & 7));
		if (iFar > WAY_TO_POST_MOST * WORK_NEARER)
		{
			continue;
		}
		if (psWork->uiKind != WORK_KIND_NONE)
		{
			psKind = GetWorkKind(psWork->uiKind);
			iAmiss = Greater(Greater((int32)psKind->uiWageLeast - uiWage, (int32)uiWage - psKind->uiWageMost), 0);
			iFar += iAmiss * WAGE_AMISS;
			iFar = (IsShortOfStaff(psWork) && !IsStallWork(psWork)) ? iFar / SHOPS_FIRST : iFar;
		}
		if ((iFar < iBest) && (mpcPeople->GetDistance(uiWho, sDoor, GetInsideOf(psLot)) <= WAY_MINUTES_MOST))
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	mpcPeople->GetWayTimes()->EndFromHome();
	if (iBest == INT32_MAX)
	{
		return false;
	}
	psWork = pasWork->Get(uiBest);
	sWorkmates.uiPost = AddPostIn(psWork, uiWage);
	sWorkmates.uiBefore = psWork->uiLast;
	mpcPeople->GetWork()->Give(uiWho, sWorkmates.uiPost);
	if (sWorkmates.uiBefore != BEHAVIOUR_NONE)
	{
		pasWorkmates->Add(&sWorkmates);
	}
	psWork->uiLast = sWorkmates.uiPost;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A desk of their own at the nearest that has one, if they could get to it on foot or by bus.  The way is measured from their home already.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::AddSchool(uint16 uiWho, CArrayTemplate<SCitySchool>* pasSchools)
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
	iBest = WAY_TO_POST_MOST + 1;
	for (ui = 0; ui < pasSchools->NumElements(); ui++)
	{
		psSchool = pasSchools->Get(ui);
		if ((psSchool->uiArea != BEHAVIOUR_NONE) && (psSchool->uiDesk == HOME_SPOTS_NONE))
		{
			continue;	//Every desk's somebody's.
		}
		psLot = mpcPeople->GetLot(psSchool->uiLot);
		iFar = mpcPeople->GetWayTimes()->GetFarFromHome(uiWho, SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY));
		if (iFar < iBest)
		{
			iBest = iFar;
			psBest = psSchool;
		}
	}
	if (psBest == NULL)
	{
		return;
	}
	psHours = (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child) ? &gsChildSchool : &gsTeenSchool;
	sPlace = (psBest->uiDesk != HOME_SPOTS_NONE) ? mpcPeople->GetSpot(psBest->uiDesk)->sPlace : GetInsideOf(mpcPeople->GetLot(psBest->uiLot));
	uiPost = mpcPeople->GetWork()->AddAt(sPlace, psHours, 0, PDR_Office, 0, psBest->uiDesk);
	if (psBest->uiArea != BEHAVIOUR_NONE)
	{
		mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = psBest->uiArea;
		psBest->uiDesk = mpcPeople->GetParts()->pcHomes->FindSpot(psBest->uiArea, CPA_SchoolDesk, psBest->uiDesk);
	}
	mpcPeople->GetWork()->Give(uiWho, uiPost);
}


//////////////////////////////////////////////////////////////////////////
//
// How many minutes' ride whoever gets the next post there could live from it, for its hours.  One that isn't in any room is worked by day.
//
//////////////////////////////////////////////////////////////////////////
int32 CFoundingWork::GetRideMostIn(SCityWork* psWork)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;

	if (psWork->uiKind == WORK_KIND_NONE)
	{
		return MINUTES_IN_DAY;
	}
	psKind = GetWorkKind(psWork->uiKind);
	MakeWorkHours(&sHours, psKind->uiShifts, (psKind->uiShifts == WS_Stall) ? (mpcPeople->GetArea(psWork->uiArea)->bLate ? 1 : 0) : psWork->uiShift, 0);
	return GetRideMost(&sHours);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of them has the least far to go to work at sDoor, or as many as there are if it's too far for all of them.
//
//////////////////////////////////////////////////////////////////////////
size CFoundingWork::FindNearestFree(CArrayTemplate<SJobless>* pasFree, SInt32Vec2 sDoor, int32 iRideMost)
{
	SJobless*	psFree;
	size		uiBest;
	size		ui;
	int32		iFar;
	int32		iRide;
	int32		iBest;

	iBest = INT32_MAX;
	uiBest = 0;
	for (ui = 0; ui < pasFree->NumElements(); ui++)
	{
		psFree = pasFree->Get(ui);
		iRide = mpcPeople->GetWayTimes()->GetRideTicks(sDoor, psFree->sHome);
		iFar = mpcPeople->GetWayTimes()->GetFarOrRide(psFree->uiWho, GetCellsApart(psFree->sHome, sDoor) * PATTERN_SIZE, (iRide <= iRideMost * TICKS_IN_MINUTE) ? iRide : INT32_MAX) / PATTERN_SIZE;
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return (iBest <= WAY_TO_POST_MOST) ? uiBest : pasFree->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CFoundingWork::GetDoorOf(uint16 uiLot) { return SInt32Vec2(mpcPeople->GetLot(uiLot)->uiDoorX, mpcPeople->GetLot(uiLot)->uiDoorY); }


//////////////////////////////////////////////////////////////////////////
//
// Those who get a place there are taken out of pasFree.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::FillShop(SCityWork* psWork, CArrayTemplate<SJobless>* pasFree)
{
	const SWorkKind*	psKind;
	size				uiBest;

	while (IsShortOfStaff(psWork) && !pasFree->IsEmpty())
	{
		uiBest = FindNearestFree(pasFree, GetDoorOf(psWork->uiLot), GetRideMostIn(psWork));
		if (uiBest == pasFree->NumElements())
		{
			return;
		}
		psKind = GetWorkKind(psWork->uiKind);
		mpcPeople->GetWork()->Give(pasFree->Get(uiBest)->uiWho, AddPostIn(psWork, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost)));
		pasFree->RemoveAt(uiBest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are grown and have no work.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::FindJobless(CArrayTemplate<SJobless>* pasFree)
{
	SJobless	sFree;
	uint16		uiWho;

	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if ((mpcPeople->GetCreature(uiWho)->uiAge == CAG_Grown) && (mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) && (mpcPeople->GetGangs()->GetOf(uiWho) == GANG_NONE) && mpcPeople->HasHome(uiWho))
		{
			sFree.uiWho = uiWho;
			sFree.sHome = mpcPeople->GetHomeCell(uiWho);
			pasFree->Add(&sFree);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A shop that nobody was found for among those who live near has whoever's nearest and has no work.  The police, the prison,
// the banks and the car dealers come first, as there are fewer of those than there are shops, and the stalls in the street last.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::FillShops(CArrayTemplate<SCityWork>* pasWork)
{
	CArrayTemplate<SJobless>	asFree;
	SCityWork*					psWork;
	size						ui;
	int32						i;

	asFree.Init();
	FindJobless(&asFree);
	for (i = 0; i < 3; i++)
	{
		for (ui = 0; ui < pasWork->NumElements(); ui++)
		{
			psWork = pasWork->Get(ui);
			if (i == ((IsPoliceWork(psWork) || IsRareWork(psWork) || IsPrisonWork(psWork)) ? 0 : (IsStallWork(psWork) ? 2 : 1)))
			{
				FillShop(psWork, &asFree);
			}
		}
	}
	asFree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in charge of a firm that has people comes up from below, and a few of the desks that are left want
// someone.  The rest are only desks.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::AddVacancies(CArrayTemplate<SCityWork>* pasWork)
{
	const SWorkKind*	psKind;
	SCityWork*			psWork;
	size				ui;
	int32				iLeft;
	int32				iWanted;

	iLeft = 0;
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		if ((psWork->uiKind == WORK_KIND_NONE) || (GetWorkKind(psWork->uiKind)->uiRank == 0))
		{
			iLeft += psWork->uiPlaces;
			continue;
		}
		psKind = GetWorkKind(psWork->uiKind);
		while (psWork->uiPlaces > 0)
		{
			mpcPeople->GetWork()->Fill(AddPostIn(psWork, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)((psKind->uiWageLeast + psKind->uiWageMost) / 2))));
		}
	}
	iWanted = (int32)mpcPeople->GetWork()->Num() / POSTS_TO_VACANCY;
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		for (; psWork->uiPlaces > 0; iLeft--)
		{
			if ((int32)(HashMix32(mpcPeople->GetSeed() * 151 + (uint32)iLeft) % (uint32)iLeft) >= iWanted)
			{
				psWork->uiPlaces--;
				continue;
			}
			iWanted--;
			psKind = (psWork->uiKind != WORK_KIND_NONE) ? GetWorkKind(psWork->uiKind) : NULL;
			AddPostIn(psWork, (psKind != NULL) ? (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost) : (uint16)mpcPeople->Random(WAGE_LEAST, WAGE_MOST));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to work for most who are grown, and a school for those who aren't, if there's one they could walk to.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::AddPosts(CPeoplePlan* pcPlan)
{
	CArrayTemplate<SCityWork>	asWork;
	CArrayTemplate<SCitySchool>	asSchools;
	CArrayTemplate<SWorkmates>	asWorkmates;
	CArrayTemplate<SInt32Vec2>	asHomes;	//By household.
	CArrayTemplate<SJobless>	asSeekers;	//Those who looked for work and found none.
	SPlannedHousehold*			psHousehold;
	SJobless					sSeeker;
	SInt32Vec2					sHome;
	uint16						uiWho;
	uint8						uiAge;
	uint8						uiKind;
	uint8						uiMember;
	size						ui;
	bool						bYoung;
	bool						bBaby;

	asWork.Init();
	FindWorkplaces(&asWork);
	asSchools.Init();
	FindSchools(&asSchools);
	asWorkmates.Init();
	asSeekers.Init();
	asHomes.Init();
	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		sHome = mpcPeople->GetHomeCell(pcPlan->GetHousehold(ui)->uiFirst);
		asHomes.Add(&sHome);
	}

	mpcFounding->GetServices()->AddMedics(pcPlan);
	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			continue;
		}
		uiKind = mpcPeople->GetArea(psHousehold->uiDwelling)->uiKind;
		bYoung = false;
		bBaby = false;
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			bYoung = bYoung || (mpcPeople->GetCreature((uint16)(psHousehold->uiFirst + uiMember))->uiAge <= CAG_Child);
			bBaby = bBaby || (mpcPeople->GetCreature((uint16)(psHousehold->uiFirst + uiMember))->uiAge == CAG_Baby);
		}
		mpcPeople->GetParts()->pcPaths->GetMeasures()->Measure(&asHomes, ui);
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			uiWho = (uint16)(psHousehold->uiFirst + uiMember);
			uiAge = mpcPeople->GetCreature(uiWho)->uiAge;
			if (uiAge == CAG_Grown)
			{
				if (bYoung && (uiMember == 1) && ((mpcPeople->Random(0, 99) < 55) || bBaby))
				{
					continue;	//They look after whoever's small.
				}
				if ((mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) && (mpcPeople->GetGangs()->GetOf(uiWho) == GANG_NONE) && (mpcPeople->Random(0, 99) >= gasHomeTerms[uiKind].uiJobless) && !AddWork(uiWho, &asWork, &asWorkmates, uiKind))
				{
					sSeeker.uiWho = uiWho;
					sSeeker.sHome = *asHomes.Get(ui);
					asSeekers.Add(&sSeeker);
				}
			}
			else if ((uiAge == CAG_Child) || (uiAge == CAG_Teen))
			{
				AddSchool(uiWho, &asSchools);
			}
		}
	}
	FillNightWork(&asWork, &asSeekers);
	FillShops(&asWork);
	mpcFounding->GetServices()->AddDrivers();
	mpcFounding->GetServices()->AddBusDrivers();
	mpcFounding->GetServices()->AddStationStaff();
	ShareOutWork();
	AddWorkmates(&asWorkmates);
	AddVacancies(&asWork);		//Whoever's moved up leaves a post empty.
	mpcFounding->GetServices()->AddParkKeepers();
	mpcFounding->GetServices()->AddCots();
	mpcFounding->GetServices()->AddTaxis();
	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		mpcPeople->FitNursery((uint16)ui);
	}
	asHomes.Kill();
	asSeekers.Kill();
	asWorkmates.Kill();
	asSchools.Kill();
	asWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody's found the nearest work that was left, so those who came last live far from theirs.  Two whose work pays about the
// same swap, if that makes their ways to it shorter between them.  The police only do with each other.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::ShareOutWork(void)
{
	SWorkWays				sWays;
	CArrayTemplate<uint16>	auiWorkers;
	uint16					uiWho;
	uint16					uiOther;
	uint16					uiColumn;
	uint16					uiMost;
	size					uiEvery;
	size					ui;
	int32					iRound;

	auiWorkers.Init();
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (mpcPeople->GetWork()->IsJob(uiWho))
		{
			auiWorkers.Add(&uiWho);
		}
	}
	MeasureWays(&sWays, &auiWorkers);
	uiEvery = auiWorkers.NumElements() / SWAP_TRIES + 1;
	for (iRound = 0; iRound < SWAP_ROUNDS; iRound++)
	{
		for (ui = 0; ui < auiWorkers.NumElements(); ui++)
		{
			uiWho = *auiWorkers.Get(ui);
			if (sWays.Get(uiWho, uiWho) < SWAP_FROM)
			{
				continue;
			}
			uiOther = FindSwap(uiWho, &auiWorkers, &sWays, (ui + (size)iRound) % uiEvery, uiEvery);
			if (uiOther != BEHAVIOUR_NONE)
			{
				SwapPosts(uiWho, uiOther);
				uiColumn = *sWays.auiWork.Get(uiWho);
				*sWays.auiWork.Get(uiWho) = *sWays.auiWork.Get(uiOther);
				*sWays.auiWork.Get(uiOther) = uiColumn;
				uiMost = *sWays.auiMost.Get(uiWho);
				*sWays.auiMost.Get(uiWho) = *sWays.auiMost.Get(uiOther);
				*sWays.auiMost.Get(uiOther) = uiMost;
			}
		}
	}
	sWays.Kill();
	auiWorkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// On foot or by bus, from each door that any of them live behind to each that any of them work behind.  What there is of the way
// indoors is the same whoever they swap with.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::MeasureWays(SWorkWays* psDest, CArrayTemplate<uint16>* pauiWorkers)
{
	CArrayTemplate<SInt32Vec2>	asHomes;
	CArrayTemplate<SInt32Vec2>	asWork;
	uint16						uiWho;
	uint16						uiFar;
	size						ui;
	size						uiTo;
	int32						iRide;

	psDest->Init(mpcPeople->NumWhos());
	asHomes.Init();
	asWork.Init();
	for (ui = 0; ui < pauiWorkers->NumElements(); ui++)
	{
		uiWho = *pauiWorkers->Get(ui);
		*psDest->auiHome.Get(uiWho) = AddCellOnce(&asHomes, mpcPeople->GetHomeCell(uiWho));
		*psDest->auiWork.Get(uiWho) = AddCellOnce(&asWork, mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetWork()->GetOf(uiWho)->sPlace));
		*psDest->auiMost.Get(uiWho) = (uint16)(GetRideMost(&mpcPeople->GetWork()->GetOf(uiWho)->sHours) * TICKS_IN_MINUTE / WALK_CELL_TICKS);
	}
	psDest->uiAcross = asWork.NumElements();
	for (ui = 0; ui < asHomes.NumElements(); ui++)
	{
		mpcPeople->GetParts()->pcPaths->GetMeasures()->Measure(&asHomes, ui);
		for (uiTo = 0; uiTo < asWork.NumElements(); uiTo++)
		{
			uiFar = (uint16)Lesser((int32)mpcPeople->GetParts()->pcPaths->GetMeasures()->GetMeasured(*asWork.Get(uiTo)), SWAP_FAR_MOST);
			psDest->auiFar.Add(&uiFar);
			iRide = mpcPeople->GetWayTimes()->GetRideTicks(*asHomes.Get(ui), *asWork.Get(uiTo));
			uiFar = (uint16)((iRide != INT32_MAX) ? Lesser(iRide / WALK_CELL_TICKS, SWAP_FAR_MOST) : SWAP_FAR_MOST);
			psDest->auiRide.Add(&uiFar);
		}
	}
	asWork.Kill();
	asHomes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its number among them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingWork::AddCellOnce(CArrayTemplate<SInt32Vec2>* pasCells, SInt32Vec2 sCell)
{
	size	ui;

	for (ui = 0; ui < pasCells->NumElements(); ui++)
	{
		if ((pasCells->Get(ui)->x == sCell.x) && (pasCells->Get(ui)->y == sCell.y))
		{
			return (uint16)ui;
		}
	}
	pasCells->Add(&sCell);
	return (uint16)ui;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever it saves the most to swap with, of every so many of them.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingWork::FindSwap(uint16 uiWho, CArrayTemplate<uint16>* pauiWorkers, SWorkWays* psWays, size uiFirst, size uiEvery)
{
	SPost*	psPost;
	SPost*	psOthers;
	uint16	uiOther;
	uint16	uiBest;
	size	ui;
	int32	iWage;
	int32	iOthersWage;
	int32	iSaves;
	int32	iMost;

	psPost = mpcPeople->GetWork()->GetOf(uiWho);
	iWage = psPost->uiWage;
	uiBest = BEHAVIOUR_NONE;
	iMost = SWAP_SAVES - 1;
	for (ui = uiFirst; ui < pauiWorkers->NumElements(); ui += uiEvery)
	{
		uiOther = *pauiWorkers->Get(ui);
		iSaves = psWays->GetSquared(uiWho, uiWho) + psWays->GetSquared(uiOther, uiOther) - psWays->GetSquared(uiWho, uiOther) - psWays->GetSquared(uiOther, uiWho);
		if (iSaves <= iMost)
		{
			continue;
		}
		psOthers = mpcPeople->GetWork()->GetOf(uiOther);
		iOthersWage = psOthers->uiWage;
		if ((IsDressOfLaw(psPost->uiDress) == IsDressOfLaw(psOthers->uiDress)) && (abs(iWage - iOthersWage) * 10 <= Greater(iWage, iOthersWage) * SWAP_WAGES_OF_10) &&
			mpcPeople->GetWork()->MayTake(uiWho, mpcPeople->GetPerson(uiOther)->uiPost) && mpcPeople->GetWork()->MayTake(uiOther, mpcPeople->GetPerson(uiWho)->uiPost))
		{
			iMost = iSaves;
			uiBest = uiOther;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::SwapPosts(uint16 uiWho, uint16 uiOther)
{
	uint16	uiPost;
	uint16	uiOthers;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	uiOthers = mpcPeople->GetPerson(uiOther)->uiPost;
	mpcPeople->GetWork()->CPersonWork::Give(uiOther, BEHAVIOUR_NONE);
	mpcPeople->GetWork()->CPersonWork::Give(uiWho, uiOthers);
	mpcPeople->GetWork()->CPersonWork::Give(uiOther, uiPost);
}


//////////////////////////////////////////////////////////////////////////
//
// Each knows one other who works where they do.  Whoever has moved up since then has left their post empty.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::AddWorkmates(CArrayTemplate<SWorkmates>* pasWorkmates)
{
	SWorkmates*	psWorkmates;
	uint16		uiWho;
	uint16		uiOther;
	size		ui;

	for (ui = 0; ui < pasWorkmates->NumElements(); ui++)
	{
		psWorkmates = pasWorkmates->Get(ui);
		uiWho = mpcPeople->GetWork()->Get(psWorkmates->uiPost)->uiWho;
		uiOther = mpcPeople->GetWork()->Get(psWorkmates->uiBefore)->uiWho;
		mpcFounding->GetHouseholds()->AddTie(uiWho, uiOther, PTI_Workmate, -20, 45, CTR_TimeTogether);
		mpcFounding->GetHouseholds()->AddTie(uiOther, uiWho, PTI_Workmate, -20, 45, CTR_TimeTogether);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's no bus or train to work whose hours begin or end at night, so that's for those who live near it.  Most of them will have found something by
// day, and whoever looks after them can't get there, nor to whatever else is wanted at the same place once that's filled.  So somebody who lives near it
// does it, and whoever found no work has theirs.  Then the same for work that begins so early or ends so late that there's little time for a ride.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::FillNightWork(CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SJobless>* pasSeekers)
{
	FillHardWork(pasWork, pasSeekers, 0);
	FillHardWork(pasWork, pasSeekers, LATE_RIDE_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
// Work whose hours leave no more than iRideMost minutes for a ride, and what's wanted at the same place after it.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::FillHardWork(CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SJobless>* pasSeekers, int32 iRideMost)
{
	SCityWork*	psWork;
	size		ui;
	bool		bFilled;

	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		bFilled = (psWork->uiKind != WORK_KIND_NONE) && (GetRideMostIn(psWork) <= iRideMost);
		while (bFilled && (psWork->uiPlaces > 0) && !pasSeekers->IsEmpty())
		{
			mpcPeople->GetParts()->pcPaths->GetMeasures()->Measure(GetDoorOf(psWork->uiLot));
			bFilled = FillPlace(psWork, pasSeekers) || ((GetRideMostIn(psWork) <= iRideMost) && FillByAnother(psWork, pasSeekers, iRideMost));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever of them's nearest, who's taken out of pasSeekers.  False if none of them can get there.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingWork::FillPlace(SCityWork* psWork, CArrayTemplate<SJobless>* pasSeekers)
{
	const SWorkKind*	psKind;
	uint16				uiWho;
	size				uiSeeker;

	uiSeeker = FindNearestSeeker(pasSeekers, GetDoorOf(psWork->uiLot), GetRideMostIn(psWork));
	if (uiSeeker == pasSeekers->NumElements())
	{
		return false;
	}
	psKind = GetWorkKind(psWork->uiKind);
	uiWho = pasSeekers->Get(uiSeeker)->uiWho;
	pasSeekers->RemoveAt(uiSeeker);
	mpcPeople->GetWork()->Give(uiWho, AddPostIn(psWork, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost)));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same as FindNearestFree by the way that they'd really go, which has been measured from sWork.
//
//////////////////////////////////////////////////////////////////////////
size CFoundingWork::FindNearestSeeker(CArrayTemplate<SJobless>* pasSeekers, SInt32Vec2 sWork, int32 iRideMost)
{
	SJobless*	psSeeker;
	size		uiBest;
	size		ui;
	int32		iRide;
	int32		iFar;
	int32		iBest;

	uiBest = pasSeekers->NumElements();
	iBest = WAY_TO_POST_MOST + 1;
	for (ui = 0; ui < pasSeekers->NumElements(); ui++)
	{
		psSeeker = pasSeekers->Get(ui);
		iRide = (iRideMost > 0) ? mpcPeople->GetWayTimes()->GetRideTicks(psSeeker->sHome, sWork) : INT32_MAX;
		iFar = Lesser((int32)mpcPeople->GetParts()->pcPaths->GetMeasures()->GetMeasured(psSeeker->sHome), WAY_TO_POST_MOST + 1);
		iFar = (iRide <= iRideMost * TICKS_IN_MINUTE) ? Lesser(iFar, iRide / WALK_CELL_TICKS) : iFar;
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// By somebody who lives near and whose own work leaves more than iRideMost minutes for a ride, if one of pasSeekers can get to that.
//
//////////////////////////////////////////////////////////////////////////
bool CFoundingWork::FillByAnother(SCityWork* psWork, CArrayTemplate<SJobless>* pasSeekers, int32 iRideMost)
{
	CArrayTemplate<uint16>	auiAsked;
	SInt32Vec2				sWork;
	uint16					uiWho;
	uint16					uiPost;
	uint16					uiOther;
	size					uiSeeker;
	size					ui;
	bool					bFilled;

	auiAsked.Init();
	FindDayWorkers(psWork, iRideMost, &auiAsked);
	bFilled = false;
	for (ui = 0; !bFilled && (ui < auiAsked.NumElements()); ui++)
	{
		uiWho = *auiAsked.Get(ui);
		uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
		sWork = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetWork()->Get(uiPost)->sPlace);
		mpcPeople->GetParts()->pcPaths->GetMeasures()->Measure(sWork);
		uiSeeker = FindNearestSeeker(pasSeekers, sWork, GetRideMost(&mpcPeople->GetWork()->Get(uiPost)->sHours));
		if (uiSeeker < pasSeekers->NumElements())
		{
			uiOther = pasSeekers->Get(uiSeeker)->uiWho;
			pasSeekers->RemoveAt(uiSeeker);
			mpcPeople->GetWork()->Give(uiWho, AddPostIn(psWork, mpcPeople->GetWork()->Get(uiPost)->uiWage));
			mpcPeople->GetWork()->Give(uiOther, uiPost);
			bFilled = true;
		}
	}
	auiAsked.Kill();
	return bFilled;
}


//////////////////////////////////////////////////////////////////////////
//
// The NIGHT_ASKED who live nearest, the nearest first, of those who earn about what's paid there.  The police and medics keep their own work.  The ways
// have been measured from there.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingWork::FindDayWorkers(SCityWork* psWork, int32 iRideMost, CArrayTemplate<uint16>* pauiDest)
{
	const SWorkKind*		psKind;
	CArrayTemplate<int32>	aiFar;		//By how many of them there are so far.
	SPost*					psPost;
	uint16					uiWho;
	size					ui;
	int32					iFar;
	int32					iWage;

	psKind = GetWorkKind(psWork->uiKind);
	aiFar.Init();
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (!mpcPeople->GetWork()->IsJob(uiWho))
		{
			continue;
		}
		iFar = (int32)mpcPeople->GetParts()->pcPaths->GetMeasures()->GetMeasured(mpcPeople->GetHomeCell(uiWho));
		psPost = mpcPeople->GetWork()->GetOf(uiWho);
		iWage = Lesser(Greater((int32)psPost->uiWage, (int32)psKind->uiWageLeast), (int32)psKind->uiWageMost);
		if ((iFar < 0) || (iFar > WAY_TO_POST_MOST) || IsDressOfLaw(psPost->uiDress) || (psPost->uiDress == PDR_Medical) || (psPost->uiDress == PDR_StreetMedic) || (GetRideMost(&psPost->sHours) <= iRideMost) ||
			(abs(iWage - psPost->uiWage) * 10 > Greater(iWage, (int32)psPost->uiWage) * SWAP_WAGES_OF_10))
		{
			continue;
		}
		for (ui = aiFar.NumElements(); (ui > 0) && (*aiFar.Get(ui - 1) > iFar); ui--)
		{
		}
		if (ui < NIGHT_ASKED)
		{
			aiFar.InsertAt(&iFar, ui);
			pauiDest->InsertAt(&uiWho, ui);
		}
		if (aiFar.NumElements() > NIGHT_ASKED)
		{
			aiFar.RemoveTail();
			pauiDest->RemoveTail();
		}
	}
	aiFar.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SWorkWays::Init(size uiWhos)
{
	auiHome.Init();
	auiHome.AddNum(uiWhos);
	auiWork.Init();
	auiWork.AddNum(uiWhos);
	auiMost.Init();
	auiMost.AddNum(uiWhos);
	auiFar.Init();
	auiRide.Init();
	uiAcross = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SWorkWays::Kill(void)
{
	auiRide.Kill();
	auiFar.Kill();
	auiMost.Kill();
	auiWork.Kill();
	auiHome.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From where one of them lives to where another works, who may be the same one.  Rides are as many game cells as could be walked in the same time.
//
//////////////////////////////////////////////////////////////////////////
int32 SWorkWays::Get(uint16 uiWho, uint16 uiWorks)
{
	size	uiAt;
	uint16	uiFar;
	uint16	uiRide;

	uiAt = *auiHome.Get(uiWho) * uiAcross + *auiWork.Get(uiWorks);
	uiFar = *auiFar.Get(uiAt);
	uiRide = *auiRide.Get(uiAt);
	return ((uiRide < uiFar) && (uiRide <= *auiMost.Get(uiWorks))) ? uiRide : uiFar;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 SWorkWays::GetSquared(uint16 uiWho, uint16 uiWorks)
{
	int32	iFar;

	iFar = Get(uiWho, uiWorks);
	return iFar * iFar;
}

