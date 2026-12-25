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
#include "SiberCityLib/PersonReport.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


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

	iNights = 0;
	iWrongDays = 0;
	for (uiKind = 0; uiKind < NumWorkKinds(); uiKind++)
	{
		psKind = GetWorkKind(uiKind);
		AssertInt(uiKind, FindWorkKind(psKind->uiRoom, psKind->uiProp));
		AssertTrue(psKind->uiWageLeast < psKind->uiWageMost);
		AssertTrue((psKind->uiRank == 0) || (psKind->uiWageMost >= 180));
		AssertTrue(IsWorkTask(psKind->uiTask));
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
				iWrongDays += ((iDays == 5) || ((iDays == 6) && (psKind->uiShifts >= WS_Counter))) ? 0 : 1;
				iNights += (sHours.uiTo < sHours.uiFrom) ? 1 : 0;
				AssertTrue((sHours.uiFrom < MINUTES_IN_DAY) && (sHours.uiTo < MINUTES_IN_DAY));
			}
		}
	}
	AssertInt(0, iWrongDays);
	AssertTrue(iNights > 0);
	AssertInt(WORK_KIND_NONE, FindWorkKind(RK_Manager, PR_SwivelChair));
	AssertInt(WORK_KIND_NONE, FindWorkKind(RK_Living, PR_SwivelChair));
}


//////////////////////////////////////////////////////////////////////////
//
// Each firm has its own rooms' places to work, and its building's canteen, toilets and guard with the others there.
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

	iFirms = 0;
	iNoWork = 0;
	iWrong = 0;
	iOffered = 0;
	iTwice = 0;
	iBefore = 0;
	iBehind = 0;
	for (uiArea = (uint16)pcHomes->NumDwellings(); uiArea < pcHomes->NumAreas(); uiArea++)
	{
		psArea = pcHomes->GetArea(uiArea);
		if ((psArea->uiArea != HA_Staff) && (psArea->uiArea != HA_Firm))
		{
			continue;
		}
		iWrong += (pcHomes->GetArea(psArea->uiStaff)->uiArea == HA_Staff) ? 0 : 1;
		iWrong += (pcHomes->GetArea(psArea->uiShared)->uiArea == HA_Shared) ? 0 : 1;
		iWrong += ((pcHomes->GetArea(psArea->uiStaff)->uiLot == psArea->uiLot) && (pcHomes->GetArea(psArea->uiShared)->uiLot == psArea->uiLot)) ? 0 : 1;
		iWrong += ((psArea->uiArea != HA_Firm) || (pcHomes->FindTaskSpot(psArea->uiShared, PTA_Toilet) != HOME_SPOTS_NONE)) ? 0 : 1;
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
	AssertTrue(iBehind > 0);
	AssertInt(iBefore, iBehind);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has a place that someone else has at the same hours, and what they're paid is what that work pays.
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
	uint8					uiNone;
	int32					iOffices;
	int32					iHad;
	int32					iTwice;
	int32					iWrong;

	auiShifts.Init();
	uiNone = 0;
	for (uiSpot = 0; uiSpot < pcHomes->NumSpots(); uiSpot++)
	{
		auiShifts.Add(&uiNone);
	}
	iOffices = 0;
	iHad = 0;
	iTwice = 0;
	iWrong = 0;
	for (uiPost = 0; uiPost < pcPeople->NumPosts(); uiPost++)
	{
		psPost = pcPeople->GetPost(uiPost);
		psKind = pcPeople->GetWorkOf(uiPost);
		if (psKind == NULL)
		{
			continue;
		}
		iOffices++;
		iHad += (psPost->uiWho != BEHAVIOUR_NONE) ? 1 : 0;
		uiSpot = pcPeople->GetPostSpot(uiPost);
		psSpot = pcHomes->GetSpot(uiSpot);
		iWrong += ((psPost->uiWage >= psKind->uiWageLeast) && (psPost->uiWage <= psKind->uiWageMost) && (psPost->uiRank == psKind->uiRank) && (psPost->uiTask == psKind->uiTask)) ? 0 : 1;
		iWrong += (psPost->sPlace.Is(psSpot->sPlace) && (pcHomes->GetArea(psPost->uiWorkplace)->uiLot == pcPeople->GetLotOfPost(uiPost))) ? 0 : 1;
		iWrong += ((psPost->uiWho == BEHAVIOUR_NONE) || (pcPeople->GetPerson(psPost->uiWho)->uiPost == uiPost)) ? 0 : 1;
		uiShift = (uint8)((psPost->sHours.uiFrom >= 14 * 60) ? 2 : 1);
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
// On a Monday morning those who work in an office are at it: sitting on their own chairs, or up and about in the same
// building.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityAtWork(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityHomes*				pcHomes;
	SRoomSpot*				psSpot;
	SPersonShown			sShown;
	CChars					szText;
	uint32					uiOffice;
	uint16					uiPost;
	uint16					uiWho;
	int32					iDue;
	int32					iThere;
	int32					iSitting;
	int32					iOnChair;
	int32					iJobless;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 10 * 60 + 30, 20000, 0);
	pcPeople = pSimulation->GetBehaviour();
	pcHomes = pSimulation->GetHomes();
	CheckPosts(pcPeople, pcHomes);

	iDue = 0;
	iThere = 0;
	iSitting = 0;
	iOnChair = 0;
	iJobless = 0;
	uiOffice = ITEM_NONE;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiPost = pcPeople->GetPerson(uiWho)->uiPost;
		if ((uiPost == BEHAVIOUR_NONE) && (pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown))
		{
			iJobless++;
			uiOffice = (uiOffice == ITEM_NONE) ? pcPeople->FindWorkOffice(uiWho) : uiOffice;
		}
		if ((uiPost == BEHAVIOUR_NONE) || (pcPeople->GetWorkOf(uiPost) == NULL) || !pcPeople->IsDue(uiWho, 0))
		{
			continue;
		}
		iDue++;
		iThere += pSimulation->GetWays()->IsSameLot(pcPeople->GetPlace(uiWho), pcPeople->GetPost(uiPost)->sPlace) ? 1 : 0;
		psSpot = pcHomes->GetSpot(pcPeople->GetPostSpot(uiPost));
		if (pcPeople->IsAtPost(uiWho) && (psSpot->uiUse == SU_Sit) && pcPeople->GetShown(uiWho, &sShown) && (sShown.ePose == PO_SittingForward))
		{
			iSitting++;
			iOnChair += ((sShown.sPlace.x == psSpot->sBody.x) && (sShown.sPlace.y == psSpot->sBody.y) && (sShown.uiFacing == psSpot->uiBodyFacing)) ? 1 : 0;
			szText.Init();
			AppendPersonReport(&szText, pcPeople, pcPeople->GetParts(), uiWho);
			AssertTrue(strstr(szText.Text(), pcPeople->GetWorkOf(uiPost)->szName) != NULL);
			szText.Kill();
		}
	}
	AssertTrue(iDue > 60);
	AssertTrue(iThere * 10 > iDue * 7);
	AssertTrue(iSitting * 10 > iDue * 3);
	AssertInt(iSitting, iOnChair);
	AssertTrue(iJobless > 0);

	//They stay in the building when they've something to see to, or want a meal.
	for (i = 0; i < 90 * TICKS_IN_MINUTE; i++)
	{
		pSimulation->Tick();
	}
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
	CCityMaker	cMaker;
	CFootPaths	cPaths;
	CIndoorWays	cWays;
	CCityHomes	cHomes;

	BeginTests();
	ObjectsInit();

	cMaker.Init();
	cMaker.Make(2, 192, 160);
	cPaths.Init();
	cPaths.Make(&cMaker.mcLayout, &cMaker.mcGrid);
	cWays.Init();
	cWays.Make(&cMaker.mcGrid, &cMaker.mcRooms, &cPaths);
	cHomes.Init();
	cHomes.Make(&cMaker, &cWays, &cPaths);

	TestWorkTables();
	TestWorkplaces(&cHomes, &cWays, &cMaker.mcRooms);
	TestCityAtWork(&cMaker);

	cHomes.Kill();
	cWays.Kill();
	cPaths.Kill();
	cMaker.Kill();
	ObjectsKill(false);
	TestStatistics();
}

