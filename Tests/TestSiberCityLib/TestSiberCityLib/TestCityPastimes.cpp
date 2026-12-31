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
#include "SiberCityLib/Props.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define PASTIMES_PEOPLE		2500
#define PASTIMES_MINUTES	(12 * 60)


//////////////////////////////////////////////////////////////////////////
//
// A chess table has two seats that face each other with the board between them, each got on to from its own side, or none.
//
//////////////////////////////////////////////////////////////////////////
static void TestChessTables(CCityBehaviour* pcPeople)
{
	SRoomSpot*	psSpot;
	SRoomSpot*	psAcross;
	uint32		uiSpot;
	uint16		uiOutdoors;
	int32		iTables;
	int32		iWrong;
	int32		iApart;

	uiOutdoors = pcPeople->GetParts()->pcHomes->GetOutdoors();
	iTables = 0;
	iWrong = 0;
	for (uiSpot = pcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayChess); uiSpot != HOME_SPOTS_NONE; uiSpot = pcPeople->GetParts()->pcHomes->FindTaskSpot(uiOutdoors, PTA_PlayChess, uiSpot))
	{
		psSpot = pcPeople->GetSpot(uiSpot);
		if (psSpot->uiPlace != 0)
		{
			continue;
		}
		iTables++;
		psAcross = pcPeople->GetSpot(uiSpot + 1);
		iApart = abs(psSpot->sBody.x - psAcross->sBody.x) + abs(psSpot->sBody.y - psAcross->sBody.y);
		iWrong += ((psSpot->uiProp == PR_ChessTable) && (psAcross->uiProp == PR_ChessTable) && (psAcross->uiPlace == 1) && (psAcross->uiTask == PTA_PlayChess)) ? 0 : 1;
		iWrong += (psSpot->uiBodyFacing == GetOppositeSide((ECitySide)psAcross->uiBodyFacing)) ? 0 : 1;
		iWrong += ((iApart >= 5 * WALK_UNITS) && (iApart <= 7 * WALK_UNITS)) ? 0 : 1;
		iWrong += psSpot->sPlace.Is(psAcross->sPlace) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(iTables), " chess tables", NULL);
	AssertTrue(iTables > 0);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who sit at one for long have somebody across from them, and come to know each other.
//
//////////////////////////////////////////////////////////////////////////
static void TestChess(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	uint16					uiWho;
	uint16					uiOther;
	int32					iMinute;
	int32					iPlayed;
	int32					iWaited;
	int32					iMixed;
	int32					iStrangers;
	int32					iWrong;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(9 * 60), (size)PASTIMES_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	TestChessTables(pcPeople);
	iPlayed = 0;
	iWaited = 0;
	iMixed = 0;
	iStrangers = 0;
	iWrong = 0;
	for (iMinute = 0; iMinute < PASTIMES_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if ((pcPeople->GetTaskOf(uiWho) != PTA_PlayChess) || (pcPeople->GetSteps()->Get(uiWho)->uiStep == 0))
			{
				continue;
			}
			if (pcPeople->GetSteps()->Get(uiWho)->uiStep == 1)
			{
				iWaited++;
				continue;
			}
			uiOther = pcPeople->GetPastimes()->GetOpponent(uiWho);
			iWrong += ((uiOther != BEHAVIOUR_NONE) && (pcPeople->GetPastimes()->GetOpponent(uiOther) == uiWho)) ? 0 : 1;
			iPlayed++;
			if ((uiOther != BEHAVIOUR_NONE) && (pcPeople->GetSteps()->Get(uiWho)->uiStep == 5))
			{
				iMixed++;
				iStrangers += (pcPeople->GetTies()->Find(uiWho, uiOther) == NULL) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2(IntToString(iPlayed), " minutes played at chess, ", IntToString(iWaited), " waited for somebody, ", IntToString(iStrangers), " of ", IntToString(iMixed), " after they'd met still strangers", NULL);
	AssertTrue(iPlayed > 60);
	AssertTrue(iPlayed > iWaited);
	AssertTrue(iWrong * 20 <= iPlayed);		//One goes before the other for a minute.
	AssertTrue(iMixed > 0);
	AssertTrue(iStrangers * 3 < iMixed);		//Some know as many as they can already, and like them more.
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityPastimes(void)
{
	CCity	cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 7, 160);
	TestChess(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

