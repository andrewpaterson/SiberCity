/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PersonCard.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


//////////////////////////////////////////////////////////////////////////
//
// Every kind of work is for five days in seven, or six in a shop, some of it by night, and those in charge are paid more
// than those who aren't.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkTables(void)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;
	uint8				uiKind;
	uint8				uiDay;
	int32				iShift;
	int32				iDays;
	int32				iChance;
	int32				iNights;
	int32				iWrongDays;
	int32				iWeek;

	iNights = 0;
	iWrongDays = 0;
	for (uiKind = 0; uiKind < NumWorkKinds(); uiKind++)
	{
		psKind = GetWorkKind(uiKind);
		if (psKind->uiTask == PTA_DriveBus)
		{
			AssertInt(uiKind, FindDriverKind(HK_Depot, VK_Bus));
		}
		else if (psKind->uiDress == PDR_Enforcer)
		{
			AssertInt(uiKind, FindDriverKind(HK_Police, VK_ArmouredVan));
		}
		else if (IsStationTask(psKind->uiTask))
		{
			AssertInt(uiKind, FindWorkKindOf(psKind->uiTask));
		}
		else
		{
			AssertInt(uiKind, FindWorkKind(psKind->uiRoom, psKind->uiHome, psKind->uiProp));
		}
		AssertTrue(psKind->uiWageLeast < psKind->uiWageMost);
		AssertTrue((psKind->uiRank == 0) || (psKind->uiWageMost >= 180));
		AssertTrue(IsWorkTask(psKind->uiTask));
		iWeek = 0;
		for (iShift = 0; iShift < NumWorkShifts(psKind->uiShifts); iShift++)
		{
			for (iChance = 0; iChance < 20; iChance++)
			{
				MakeWorkHours(&sHours, psKind->uiShifts, iShift, (uint32)iChance * 77);
				iDays = 0;
				for (uiDay = 0; uiDay < DAYS_IN_WEEK; uiDay++)
				{
					iDays += (sHours.uiDays >> uiDay) & 1;
				}
				iWeek += iDays;
				iWrongDays += ((iDays == 5) || (psKind->uiShifts == WS_Round) || ((iDays == 6) && (psKind->uiShifts >= WS_Counter))) ? 0 : 1;
				iNights += (sHours.uiTo < sHours.uiFrom) ? 1 : 0;
				AssertTrue((sHours.uiFrom < MINUTES_IN_DAY) && (sHours.uiTo < MINUTES_IN_DAY));
			}
		}
		iWrongDays += ((psKind->uiShifts == WS_Round) && (iWeek != 2 * DAYS_IN_WEEK * 20)) ? 1 : 0;	//By day and by night, with nobody there on none.
	}
	AssertInt(0, iWrongDays);
	AssertTrue(iNights > 0);
	AssertInt(WORK_KIND_NONE, FindWorkKind(RK_Manager, HK_Firm, PR_SwivelChair));
	AssertInt(WORK_KIND_NONE, FindWorkKind(RK_Living, HK_FamilyFlat, PR_SwivelChair));
}


//////////////////////////////////////////////////////////////////////////
//
// Each firm has its own rooms' places to work, and its building's canteen, toilets and guard with the others there, but
// for one in an arch of the railway's.
// Nobody else is offered a seat that's worked at, and somebody can get behind each counter.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkplaces(CCityHomes* pcHomes, CIndoorWays* pcWays, CCityRooms* pcRooms)
{
	SHomeArea*	psArea;
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint32		ui;
	uint16		uiArea;
	int32		iFirms;
	int32		iNoWork;
	int32		iWrong;
	int32		iOffered;
	int32		iTwice;
	int32		iBefore;
	int32		iBehind;
	int32		iNoToilet;

	iFirms = 0;
	iNoWork = 0;
	iWrong = 0;
	iOffered = 0;
	iTwice = 0;
	iBefore = 0;
	iBehind = 0;
	iNoToilet = 0;
	for (uiArea = (uint16)pcHomes->NumDwellings(); uiArea < pcHomes->NumAreas(); uiArea++)
	{
		psArea = pcHomes->GetArea(uiArea);
		if ((psArea->uiArea != HA_Staff) && (psArea->uiArea != HA_Firm))
		{
			continue;
		}
		if (psArea->uiShared == BEHAVIOUR_NONE)
		{
			iWrong += ((psArea->uiKind == HK_Workshop) || (psArea->uiKind == HK_Depot)) ? 0 : 1;	//Under an arch, and all there is there.
		}
		else
		{
			iWrong += (pcHomes->GetArea(psArea->uiStaff)->uiArea == HA_Staff) ? 0 : 1;
			iWrong += (pcHomes->GetArea(psArea->uiShared)->uiArea == HA_Shared) ? 0 : 1;
			iWrong += ((pcHomes->GetArea(psArea->uiStaff)->uiLot == psArea->uiLot) && (pcHomes->GetArea(psArea->uiShared)->uiLot == psArea->uiLot)) ? 0 : 1;
			if ((psArea->uiArea == HA_Firm) && (pcHomes->FindTaskSpot(psArea->uiShared, PTA_Toilet) == HOME_SPOTS_NONE))
			{
				iWrong += (psArea->uiKind < HK_Factory) ? 1 : 0;
				iNoToilet++;	//The smallest of the works have none.
			}
		}
		if (psArea->uiArea == HA_Firm)
		{
			iFirms++;
			iWrong += IsFirmKind(pcRooms->GetHome(psArea->uiHome)->uiKind) ? 0 : 1;
			iNoWork += (pcHomes->FindSpot(uiArea, PAT_Post) == HOME_SPOTS_NONE) ? 1 : 0;
		}
		for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
		{
			psSpot = pcHomes->GetSpot(uiSpot);
			iWrong += (pcWays->GetRoomAt(psSpot->sPlace) == psSpot->uiRoom) ? 0 : 1;
			iWrong += (pcRooms->GetRoom(psSpot->uiRoom)->uiHome == psArea->uiHome) ? 0 : 1;
			iBefore += ((psSpot->uiProp == PR_ServingCounter) && (psSpot->uiUse == SU_Stand)) ? 1 : 0;
			iBehind += ((psSpot->uiProp == PR_ServingCounter) && (psSpot->uiUse == SU_Behind)) ? 1 : 0;
			if (psSpot->uiAt != PAT_Post)
			{
				continue;
			}
			iWrong += (pcHomes->GetWorkKindOf(uiSpot) != WORK_KIND_NONE) ? 0 : 1;
			iOffered += (psSpot->uiTask != BEHAVIOUR_NONE) ? 1 : 0;
			for (ui = psArea->uiFirstSpot; ui < uiSpot; ui++)
			{
				iTwice += ((pcHomes->GetSpot(ui)->uiUse == SU_Sit) && (pcHomes->GetSpot(ui)->sBody.x == psSpot->sBody.x) && (pcHomes->GetSpot(ui)->sBody.y == psSpot->sBody.y)) ? 1 : 0;
			}
		}
	}
	AssertTrue(iFirms > 5);
	AssertInt(0, iWrong);
	AssertInt(0, iOffered);
	AssertInt(0, iTwice);
	AssertTrue(iNoWork * 10 <= iFirms);
	AssertTrue(iNoToilet * 10 <= iFirms);
	AssertTrue(iBehind > 0);
	AssertTrue((iBehind <= iBefore) && (iBehind * 10 >= iBefore * 6));	//The smallest have room behind for only one.
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has a place that someone else has at the same hours, by day, in the evening or on either half of the week's nights, and what they're paid is what that work pays.
//
//////////////////////////////////////////////////////////////////////////
static void CheckPosts(CCityBehaviour* pcPeople, CCityHomes* pcHomes)
{
	const SWorkKind*		psKind;
	CArrayTemplate<uint8>	auiShifts;
	SRoomSpot*				psSpot;
	SPost*					psPost;
	uint32					uiSpot;
	uint16					uiPost;
	uint8					uiShift;
	int32					iOffices;
	int32					iHad;
	int32					iTwice;
	int32					iWrong;

	InitFilled(&auiShifts, pcHomes->NumSpots(), (uint8)0);
	iOffices = 0;
	iHad = 0;
	iTwice = 0;
	iWrong = 0;
	for (uiPost = 0; uiPost < pcPeople->GetWork()->Num(); uiPost++)
	{
		psPost = pcPeople->GetWork()->Get(uiPost);
		psKind = pcPeople->GetWorkOf(uiPost);
		if ((psKind == NULL) || (pcPeople->GetWork()->GetSpotOf(uiPost) == HOME_SPOTS_NONE))
		{
			continue;		//Or in the street, by a telephone.
		}
		iOffices++;
		iHad += (psPost->uiWho != BEHAVIOUR_NONE) ? 1 : 0;
		uiSpot = pcPeople->GetWork()->GetSpotOf(uiPost);
		psSpot = pcHomes->GetSpot(uiSpot);
		iWrong += ((psPost->uiWage >= psKind->uiWageLeast) && (psPost->uiWage <= psKind->uiWageMost) && (psPost->uiRank == psKind->uiRank) && (psPost->uiTask == psKind->uiTask)) ? 0 : 1;
		iWrong += (psPost->sPlace.Is(psSpot->sPlace) && (pcHomes->GetArea(psPost->uiWorkplace)->uiLot == pcPeople->GetLotOfPost(uiPost))) ? 0 : 1;
		iWrong += ((psPost->uiWho == BEHAVIOUR_NONE) || (pcPeople->GetPerson(psPost->uiWho)->uiPost == uiPost)) ? 0 : 1;
		uiShift = (uint8)(pcPeople->IsNightMedics(uiPost) ? (((psPost->sHours.uiDays & 1) != 0) ? 4 : 8) : ((psPost->sHours.uiFrom >= 14 * 60) ? 2 : 1));
		iTwice += ((*auiShifts.Get((size)uiSpot) & uiShift) != 0) ? 1 : 0;
		*auiShifts.Get((size)uiSpot) |= uiShift;
	}
	auiShifts.Kill();
	AssertTrue(iOffices > 100);
	AssertTrue(iHad * 10 > iOffices * 6);
	AssertInt(0, iTwice);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Each child who goes to a school has a desk there that nobody else has, and each baby that goes to a nursery has a cot and
// nobody at home by day.  Those who work for the police and in a hospital wear what's worn there.
//
//////////////////////////////////////////////////////////////////////////
static void CheckYoung(CCityBehaviour* pcPeople, CCityHomes* pcHomes)
{
	CArrayTemplate<uint8>	auiTaken;
	const SWorkKind*		psKind;
	SHousehold*				psHousehold;
	uint32					uiSpot;
	uint16					uiWho;
	uint16					uiPost;
	uint8					uiAge;
	uint16					uiOther;
	int32					iDesks;
	int32					iWrong;
	int32					iUniforms;

	InitFilled(&auiTaken, pcHomes->NumSpots(), (uint8)0);
	iDesks = 0;
	iWrong = 0;
	iUniforms = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiAge = pcPeople->GetCreature(uiWho)->uiAge;
		uiPost = pcPeople->GetPerson(uiWho)->uiPost;
		uiSpot = (uiPost != BEHAVIOUR_NONE) ? pcPeople->GetWork()->GetSpotOf(uiPost) : HOME_SPOTS_NONE;
		if (uiSpot == HOME_SPOTS_NONE)
		{
			continue;
		}
		if (uiAge >= CAG_Grown)
		{
			psKind = pcPeople->GetWorkOf(uiPost);
			if ((psKind->uiDress == PDR_Police) || (psKind->uiDress == PDR_Medical))
			{
				iUniforms++;
				iWrong += (pcPeople->GetWork()->Get(uiPost)->uiDress == psKind->uiDress) ? 0 : 1;
				iWrong += ((pcPeople->GetPerson(uiWho)->uiDress != PDR_Police) || (pcPeople->GetLook(uiWho)->auiStyles[PS_Top] == WT_Armour)) ? 0 : 1;
			}
			continue;
		}
		iWrong += (*auiTaken.Get((size)uiSpot) == 0) ? 0 : 1;
		*auiTaken.Get((size)uiSpot) = 1;
		iWrong += ((pcPeople->GetWork()->Get(uiPost)->uiWage == 0) && (pcPeople->GetWorkOf(uiPost) == NULL)) ? 0 : 1;
		iWrong += (pcHomes->GetSpot(uiSpot)->uiAt == ((uiAge == CAG_Baby) ? CPA_NurseryCot : CPA_SchoolDesk)) ? 0 : 1;
		if (uiAge != CAG_Baby)
		{
			iDesks++;
			iWrong += (pcHomes->GetArea(pcPeople->GetWork()->Get(uiPost)->uiWorkplace)->uiKind == HK_School) ? 0 : 1;
			continue;
		}
		psHousehold = pcPeople->GetHouseholds()->Get(pcPeople->GetPerson(uiWho)->uiHousehold);
		for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
		{
			uiPost = pcPeople->GetPerson(uiOther)->uiPost;
			iWrong += ((pcPeople->GetCreature(uiOther)->uiAge < CAG_Grown) || ((uiPost != BEHAVIOUR_NONE) && (pcPeople->GetWork()->Get(uiPost)->uiWage != 0))) ? 0 : 1;
		}
	}
	auiTaken.Kill();
	AssertTrue(iDesks > 10);
	AssertTrue(iUniforms > 5);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// On a Monday morning those who work in an office are at it: sitting on their own chairs, or up and about in the same
// building.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityAtWork(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityHomes*				pcHomes;
	SRoomSpot*				psSpot;
	SPersonShown			sShown;
	CPersonCard				cCard;
	CChars					szName;
	uint32					uiOffice;
	uint16					uiPost;
	uint16					uiWho;
	int32					iDue;
	int32					iThere;
	int32					iSitting;
	int32					iOnChair;
	int32					iJobless;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 10 * 60 + 30, 20000, 0);
	pcPeople = pSimulation->GetBehaviour();
	pcHomes = pSimulation->GetHomes();
	CheckPosts(pcPeople, pcHomes);
	CheckYoung(pcPeople, pcHomes);

	iDue = 0;
	iThere = 0;
	iSitting = 0;
	cCard.Init();
	iOnChair = 0;
	iJobless = 0;
	uiOffice = ITEM_NONE;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiPost = pcPeople->GetPerson(uiWho)->uiPost;
		if ((uiPost == BEHAVIOUR_NONE) && (pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown))
		{
			iJobless++;
			uiOffice = (uiOffice == ITEM_NONE) ? pcPeople->GetWork()->FindOffice(uiWho) : uiOffice;
		}
		if ((uiPost == BEHAVIOUR_NONE) || (pcPeople->GetWorkOf(uiPost) == NULL) || !pcPeople->GetWork()->IsDue(uiWho, 0))
		{
			continue;
		}
		iDue++;
		iThere += pSimulation->GetWays()->IsSameLot(pcPeople->GetPlace(uiWho), pcPeople->GetWork()->Get(uiPost)->sPlace) ? 1 : 0;
		if (pcPeople->GetWork()->GetSpotOf(uiPost) == HOME_SPOTS_NONE)
		{
			continue;		//In the street.
		}
		psSpot = pcHomes->GetSpot(pcPeople->GetWork()->GetSpotOf(uiPost));
		if (pcPeople->GetWork()->IsAtPost(uiWho) && (psSpot->uiUse == SU_Sit) && pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) &&
			((sShown.ePose == PO_SittingForward) || (sShown.ePose == PO_SittingTypingRight) || (sShown.ePose == PO_SittingTypingLeft)))
		{
			iSitting++;
			iOnChair += ((sShown.sPlace.x == psSpot->sBody.x) && (sShown.sPlace.y == psSpot->sBody.y) && (sShown.uiFacing == psSpot->uiBodyFacing)) ? 1 : 0;
			szName.Init();
			AppendWithoutArticle(&szName, pcPeople->GetWorkOf(uiPost)->szName);
			cCard.Make(pcPeople, uiWho);
			AssertTrue(cCard.cJob.szText.StartsWith(szName.Text()) || (pcPeople->GetGangs()->GetOf(uiWho) != GANG_NONE));
			szName.Kill();
		}
	}
	cCard.Kill();
	AssertTrue(iDue > 60);
	AssertTrue(iThere * 10 > iDue * 7);
	AssertTrue(iSitting * 10 > iDue * 3);
	AssertInt(iSitting, iOnChair);
	AssertTrue(iJobless > 0);

	//They stay in the building when they've something to see to, or want a meal.
	TickMinutes(&pSimulation, 90);
	CheckPosts(pcPeople, pcHomes);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityWork(void)
{
	STestCity	sCity;

	BeginTests();
	ObjectsInit();

	InitTestCity(&sCity, 2, 192, 160);

	TestWorkTables();
	TestWorkplaces(&sCity.cHomes, &sCity.cWays, sCity.cCity.GetRooms());
	TestCityAtWork(&sCity.cCity);

	KillTestCity(&sCity);
	ObjectsKill(false);
	TestStatistics();
}

