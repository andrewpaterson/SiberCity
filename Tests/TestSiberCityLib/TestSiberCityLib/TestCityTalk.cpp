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


#define TALKS_PEOPLE	2000
#define TALKS_MINUTES	120
#define TALKS_STREET	(TRAFFIC_CELL * 9 / 16)	//WALK_UNITS between two who've stopped for each other in the street, who may be made to stand aside until it's next looked at.
#define TALKS_LONGEST	700					//Ticks.


//////////////////////////////////////////////////////////////////////////
//
// In the evening people who like each other talk: some stop for it on their way and go on afterwards, and others talk where they
// sit or stand.  The two always talk to each other, are near and awake, and look at each other if they've stopped in the street.
//
//////////////////////////////////////////////////////////////////////////
static void TestTalking(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	STalk*					psTalk;
	CArrayTemplate<uint8>	auiWas;		//By person, a tick ago: 1 if they were talking in the street, and 2 if they were where they were.
	SPersonShown			sShown;
	SInt32Vec3				sFrom;
	SInt32Vec3				sTo;
	uint16					uiWho;
	uint16					uiOther;
	uint8					uiBefore;
	uint8					uiSide;
	int32					iTick;
	int32					iStreet;
	int32					iBeside;
	int32					iAlone;
	int32					iFar;
	int32					iLong;
	int32					iWrong;
	int32					iAway;
	int32					iHeld;
	int32					iStuck;
	int32					iLiked;
	int32					iOver;		//Of those in the street,
	int32					iWentOn;	//and those of them who were on their way again then.
	bool					bTalks;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 19 * 60, TALKS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	ShowWholeCity(pcPeople, pcCity);
	InitFilled(&auiWas, pcPeople->NumWhos(), (uint8)0);
	iStreet = 0;
	iBeside = 0;
	iAlone = 0;
	iFar = 0;
	iLong = 0;
	iWrong = 0;
	iAway = 0;
	iHeld = 0;
	iStuck = 0;
	iLiked = 0;
	iOver = 0;
	iWentOn = 0;
	for (iTick = 0; iTick < TALKS_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psTalk = pcPeople->GetTalks()->Get(uiWho);
			bTalks = pcPeople->GetTalks()->IsTalking(uiWho);
			uiBefore = *auiWas.Get(uiWho);
			*auiWas.Get(uiWho) = (uint8)(!bTalks ? 0 : (psTalk->bStreet ? 1 : 2));
			if ((uiBefore == 1) && (*auiWas.Get(uiWho) != 1))
			{
				iStuck += (pcWalkers->IsStill(uiWho) && (pcPeople->GetOnlookers()->Get(uiWho)->uiDoes == OL_Nothing)) ? 1 : 0;
				iOver++;
				iWentOn += pcWalkers->IsWalking(uiWho) ? 1 : 0;
			}
			if (!bTalks)
			{
				continue;
			}
			uiOther = psTalk->uiWith;
			iAlone += ((pcPeople->GetTalks()->Get(uiOther)->uiWith == uiWho) && (uiOther != uiWho)) ? 0 : 1;
			iWrong += (pcPeople->IsAsleep(uiWho) || (pcPeople->GetCreature(uiWho)->uiAge == CAG_Baby)) ? 1 : 0;
			iLong += (psTalk->uiUntil - psTalk->uiFrom > TALKS_LONGEST) ? 1 : 0;
			if (!psTalk->bStreet)
			{
				iFar += (GetPlaceStorey(pcPeople->GetPlace(uiWho)) != GetPlaceStorey(pcPeople->GetPlace(uiOther))) ? 1 : 0;
				iBeside += (uiBefore != 2) ? 1 : 0;
				iLiked += ((uiBefore != 2) && (pcPeople->GetTies()->GetFeeling(uiWho, uiOther) >= TIE_LIKED)) ? 1 : 0;
				continue;
			}
			sFrom = pcWalkers->Get(uiWho)->sPlace;
			sTo = pcWalkers->Get(uiOther)->sPlace;
			iFar += (GetPassFar(sFrom, sTo) > TALKS_STREET) ? 1 : 0;
			iHeld += pcWalkers->IsStill(uiWho) ? 0 : 1;
			if (uiBefore == 1)
			{
				continue;
			}
			iStreet++;
			iLiked += (pcPeople->GetTies()->GetFeeling(uiWho, uiOther) >= TIE_LIKED) ? 1 : 0;
			if (pcPeople->GetPeopleShown()->FindShown(uiWho, &sShown))
			{
				uiSide = (uint8)((abs(sTo.x - sFrom.x) > abs(sTo.y - sFrom.y)) ? ((sTo.x > sFrom.x) ? CS_East : CS_West) : ((sTo.y > sFrom.y) ? CS_South : CS_North));
				iAway += (sShown.uiFacing == uiSide) ? 0 : 1;
			}
		}
	}
	gcLogger.Info2(IntToString(iStreet / 2), " talks on the way and ", IntToString(iBeside / 2), " where they were, ", IntToString(iLiked), " of whom like the other; ticks: ", IntToString(iAlone), " alone, ", IntToString(iFar), " too far off, ",
		IntToString(iLong), " too long, ", IntToString(iWrong), " asleep or a baby, ", IntToString(iHeld), " not standing still.  ", NULL);
	gcLogger.Info2(IntToString(iAway), " look away; ", IntToString(iWentOn), " of ", IntToString(iOver), " went on afterwards and ", IntToString(iStuck), " still stand there", NULL);
	AssertTrue(iStreet > 10);
	AssertTrue(iBeside > 60);
	AssertInt(0, iAlone);
	AssertInt(0, iFar);
	AssertInt(0, iLong);
	AssertInt(0, iWrong);
	AssertTrue(iHeld <= iStreet);		//It takes a tick or two until they notice that the other's gone.
	AssertInt(0, iAway);
	AssertInt(0, iStuck);
	AssertTrue(iLiked * 4 >= (iStreet + iBeside) * 3);
	AssertTrue(iOver > 20);
	AssertTrue(iWentOn * 10 >= iOver * 8);
	auiWas.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityTalk(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2, 192, 160);
	TestTalking(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

