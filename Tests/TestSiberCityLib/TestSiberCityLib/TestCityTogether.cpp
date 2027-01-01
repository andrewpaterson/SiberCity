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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TOGETHER_PEOPLE		2000
#define TOGETHER_MINUTES	150
#define TOGETHER_APART		(2 * WALK_UNITS)	//As far as this and they aren't side by side,
#define TOGETHER_LOST		(4 * TRAFFIC_CELL)	//and as this and one's been left behind.
#define TOGETHER_JUMP		(4 * WALK_UNITS)
#define TOGETHER_SLIDE		5					//Moved in a tick by more than whoever waits creeps.


//////////////////////////////////////////////////////////////////////////
//
// In the morning those who live together or like each other, and are going to the same place, walk there side by side: nobody's left
// behind or taken anywhere else, and they all get there.  Nobody who's moving is drawn standing.
//
//////////////////////////////////////////////////////////////////////////
static void TestWalkingTogether(CCity* pcCity)
{
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CCityWalkers*				pcWalkers;
	CArrayTemplate<uint16>		auiWith;	//By person, whom they were beside a tick ago, or BEHAVIOUR_NONE.
	CArrayTemplate<uint8>		auiHas;		//1 if they've ever been beside somebody, and 2 once they've got there.
	CArrayTemplate<uint8>		auiSeen;	//Whether they were, a tick ago.
	CArrayTemplate<uint32>		auiWalked;	//How far they'd gone, a tick ago,
	CArrayTemplate<uint8>		auiSlid;	//and whether they were drawn standing as they went.
	CArrayTemplate<uint16>		auiElsewhere;	//For how many ticks they've been beside somebody who's going to somewhere else.
	CArrayTemplate<SInt32Vec3>	asWas;
	SPersonShown				sShown;
	SCityWalker*				psWalker;
	SCityWalker*				psWith;
	uint16						uiWho;
	int32						iTick;
	int32						iFar;
	int32						iBeside;
	int32						iApart;
	int32						iLost;
	int32						iElsewhere;
	int32						iStrangers;
	int32						iJumps;
	int32						iStood;		//Ticks that they're said to have stood while they walked.
	int32						iPairs;
	int32						iWithChild;
	int32						iThere;
	int32						iSlides;
	int32						iUnlisted;
	size						ui;
	bool						bSlides;
	bool						bElsewhere;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 7 * 60, TOGETHER_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	ShowWholeCity(pcPeople, pcCity);
	InitFilled(&auiWith, pcPeople->NumWhos(), (uint16)BEHAVIOUR_NONE);
	InitFilled(&auiHas, pcPeople->NumWhos(), (uint8)0);
	InitFilled(&auiSeen, pcPeople->NumWhos(), (uint8)0);
	InitFilled(&auiSlid, pcPeople->NumWhos(), (uint8)0);
	InitFilled(&auiElsewhere, pcPeople->NumWhos(), (uint16)0);
	InitFilled(&asWas, pcPeople->NumWhos(), SInt32Vec3(0, 0, 0));
	auiWalked.Init();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		auiWalked.Add(&pcWalkers->Get(uiWho)->uiWalked);
	}
	iBeside = 0;
	iApart = 0;
	iLost = 0;
	iElsewhere = 0;
	iStrangers = 0;
	iJumps = 0;
	iStood = 0;
	iPairs = 0;
	iWithChild = 0;
	iSlides = 0;
	iUnlisted = 0;
	for (iTick = 0; iTick < TOGETHER_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psWalker = pcWalkers->Get(uiWho);
			//For a tick they may be, as they stop.
			bSlides = pcWalkers->IsSeen(uiWho) && (psWalker->uiWalked >= *auiWalked.Get(uiWho) + TOGETHER_SLIDE) && pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) && (sShown.ePose < PO_Walking);
			iSlides += (bSlides && (*auiSlid.Get(uiWho) != 0)) ? 1 : 0;
			*auiSlid.Get(uiWho) = bSlides ? 1 : 0;
			*auiWalked.Get(uiWho) = psWalker->uiWalked;
			if (!pcWalkers->IsWalking(uiWho) && (*auiHas.Get(uiWho) == 1))
			{
				*auiHas.Get(uiWho) = 2;
			}
			for (ui = 0; pcWalkers->GetCompany()->IsBeside(uiWho) && (ui < pcWalkers->GetCompany()->NumAtSides()) && (pcWalkers->GetCompany()->GetAtSide(ui) != uiWho); ui++)
			{
			}
			iUnlisted += (pcWalkers->GetCompany()->IsBeside(uiWho) && (ui == pcWalkers->GetCompany()->NumAtSides())) ? 1 : 0;
			if (!pcWalkers->GetCompany()->IsBeside(uiWho) || (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_Arrest) || (pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_ArrestIdly))
			{
				*auiWith.Get(uiWho) = BEHAVIOUR_NONE;
				*auiElsewhere.Get(uiWho) = 0;
				continue;
			}
			psWith = pcWalkers->Get(psWalker->uiBeside);
			if (*auiWith.Get(uiWho) != psWalker->uiBeside)
			{
				iPairs++;
				iWithChild += ((pcPeople->GetCreature(uiWho)->uiAge == CAG_Child) != (pcPeople->GetCreature(psWalker->uiBeside)->uiAge == CAG_Child)) ? 1 : 0;
				iStrangers += (((pcPeople->GetGangs()->GetCrewOf(uiWho) == NULL) || (pcPeople->GetGangs()->GetCrewOf(uiWho) != pcPeople->GetGangs()->GetCrewOf(psWalker->uiBeside))) && (pcPeople->GetPerson(uiWho)->uiHousehold != pcPeople->GetPerson(psWalker->uiBeside)->uiHousehold) && (pcPeople->GetTies()->GetFeeling(uiWho, psWalker->uiBeside) < TIE_LIKED) &&
					(pcPeople->GetTies()->GetFeeling(psWalker->uiBeside, uiWho) < TIE_LIKED)) ? 1 : 0;
				*auiHas.Get(uiWho) = 1;
			}
			else if (pcWalkers->IsSeen(uiWho) && (psWith->uiLeg == WK_Street) && (*auiSeen.Get(uiWho) != 0))
			{
				iFar = GetWalkFar(psWalker->sPlace, psWith->sPlace);
				iBeside++;
				iApart += (iFar > TOGETHER_APART) ? 1 : 0;
				iLost += (iFar > TOGETHER_LOST) ? 1 : 0;
				iJumps += (GetWalkFar(psWalker->sPlace, *asWas.Get(uiWho)) > TOGETHER_JUMP) ? 1 : 0;
				iStood += ((GetWalkFar(psWalker->sPlace, *asWas.Get(uiWho)) > 0) && (psWalker->uiStood > 0)) ? 1 : 0;
			}
			//One who thinks better of it is still there until it's next asked who walks with whom, TOGETHER_TICKS later at most.
			bElsewhere = pcWalkers->IsWalking(psWalker->uiBeside) && !pSimulation->GetWays()->IsSameLot(psWalker->sGoal, psWith->sGoal) &&
				(abs(GetPlaceCell(psWalker->sGoal).x - GetPlaceCell(psWith->sGoal).x) + abs(GetPlaceCell(psWalker->sGoal).y - GetPlaceCell(psWith->sGoal).y) > 8);
			*auiElsewhere.Get(uiWho) = bElsewhere ? (uint16)(*auiElsewhere.Get(uiWho) + 1) : (uint16)0;
			iElsewhere += (*auiElsewhere.Get(uiWho) > TOGETHER_TICKS) ? 1 : 0;
			*auiSeen.Get(uiWho) = pcWalkers->IsSeen(uiWho) ? 1 : 0;
			*auiWith.Get(uiWho) = psWalker->uiBeside;
			*asWas.Get(uiWho) = psWalker->sPlace;
		}
	}
	iThere = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iThere += (*auiHas.Get(uiWho) == 2) ? 1 : 0;
		*auiHas.Get(uiWho) = (*auiHas.Get(uiWho) != 0) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(iPairs), " pairs walked together, ", IntToString(iWithChild), " of them a child with somebody older, for ", IntToString(iBeside), " ticks, ", IntToString(iApart), " of them not side by side; ",
		IntToString(iLost), " lost, ", IntToString(iElsewhere), " to somewhere else, ", IntToString(iStrangers), " strangers and ", IntToString(iJumps), " jumps.  ", IntToString(iThere), " have got there.  Moved on standing: ", IntToString(iSlides), NULL);
	AssertTrue(iPairs > 50);
	AssertTrue(iWithChild > 5);
	AssertTrue(iApart * 8 < iBeside);
	AssertInt(0, iLost);
	AssertInt(0, iElsewhere);
	AssertInt(0, iStrangers);
	AssertInt(0, iJumps);
	AssertInt(0, iStood);
	AssertInt(0, iSlides);
	AssertInt(0, iUnlisted);
	AssertTrue(iThere * 5 > iPairs * 2);
	auiElsewhere.Kill();
	asWas.Kill();
	auiSlid.Kill();
	auiWalked.Kill();
	auiSeen.Kill();
	auiHas.Kill();
	auiWith.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityTogether(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 17, 192, 160);
	TestWalkingTogether(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

