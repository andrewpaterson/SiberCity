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
#include "BaseLib/ArrayInt.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/PeopleShown.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_GRIEF_TOWN		256
#define TEST_GRIEF_PEOPLE	2000
#define TEST_GRIEF_THREADS	4
#define TEST_GRIEF_SEEN		12				//Game cells around where there's something to see.
#define TEST_GRIEF_DIE		9				//One of a couple with somebody else at home, each.
#define TEST_GRIEF_NEXT		37				//In the numbers of one and the next.
#define TEST_GRIEF_DAYS		11
#define TEST_GRIEF_LEAVE	2				//Minutes in which somebody who hears of it gets away from their work.
#define TEST_GRIEF_WAY		200				//Minutes from their work to their home and on to the wall that leave time to dress: they set out four hours before at most.
#define TEST_GRIEF_WALL		6				//Game cells to the nearest wall of lights that those at a farewell are, at most.


//What was seen of those who grieve, in minutes of them.
struct STestGrief
{
	int32	iMourning;
	int32	iHeld;
	int32	iHeldRight;		//Of those: with whoever holds them right beside them, facing them.
	int32	iFarewell;
	int32	iInBlack;
	int32	iInTime;		//Of iFarewell: by whoever had time to go home first,
	int32	iInTimeBlack;	//and in black of those.
	int32	iByWall;
	int32	iCandles;
	int32	iRemembering;
	int32	iLaying;
	int32	iFlowers;		//How often there were flowers on the ground.
	int32	iMeals;
	int32	iWorked;		//By whoever has stayed at home for a while.
};


//////////////////////////////////////////////////////////////////////////
//
// Somebody grown who lives with their partner and one more dies, at once.  Who, or BEHAVIOUR_NONE if there's nobody more.
//
//////////////////////////////////////////////////////////////////////////
static uint16 DieNext(CCityBehaviour* pcPeople, uint16* puiNext)
{
	uint16	uiWho;

	for (; *puiNext < pcPeople->NumWhos(); (*puiNext)++)
	{
		uiWho = *puiNext;
		if ((pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown) && (pcPeople->GetCouples()->GetPartner(uiWho) != BEHAVIOUR_NONE) && pcPeople->HasHome(uiWho) &&
			(pcPeople->GetHouseholds()->Get(pcPeople->GetPerson(uiWho)->uiHousehold)->uiPeople > 2) && pcPeople->GetHurt()->GoDown(uiWho, HB_Illness))
		{
			pcPeople->GetHurt()->Find(uiWho)->uiUntil = pcPeople->GetNow();
			*puiNext = (uint16)(uiWho + TEST_GRIEF_NEXT);
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two are as they're drawn to be when one holds the other: straight beside each other and face to face.
//
//////////////////////////////////////////////////////////////////////////
static bool IsHeldRight(CCityBehaviour* pcPeople, uint16 uiWho, uint16 uiHolder)
{
	SPersonShown	asShown[2];
	int32			x;
	int32			y;

	if (!pcPeople->GetPeopleShown()->FindShown(uiWho, &asShown[0]) || !pcPeople->GetPeopleShown()->FindShown(uiHolder, &asShown[1]))
	{
		return false;
	}
	x = abs(asShown[0].sPlace.x - asShown[1].sPlace.x);
	y = abs(asShown[0].sPlace.y - asShown[1].sPlace.y);
	return (Lesser(x, y) == 0) && (Greater(x, y) == 2 * WALK_UNITS) && (asShown[0].uiFacing == GetOppositeSide((ECitySide)asShown[1].uiFacing)) && (asShown[0].ePose == asShown[1].ePose);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFarToWall(CCityBehaviour* pcPeople, uint16 uiWho)
{
	SPlace	sWall;
	size	ui;
	int32	iFar;
	int32	iNearest;

	iNearest = INT32_MAX;
	for (ui = 0; ui < pcPeople->GetEstate()->NumDead(); ui++)
	{
		if (pcPeople->GetGrief()->FindRest(uiWho, pcPeople->GetEstate()->GetDead(ui), &sWall))
		{
			iFar = GetCellsApart(GetPlaceCell(sWall), GetPlaceCell(pcPeople->GetPlace(uiWho)));
			iNearest = Lesser(iNearest, iFar);
		}
	}
	return iNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's at a farewell could have been home before it to dress, if they were at work or at home when it was time to.
//
//////////////////////////////////////////////////////////////////////////
static bool HadTimeToDress(CCityBehaviour* pcPeople, uint16 uiWho)
{
	SPlace	sHome;
	uint16	uiPost;
	int32	iWay;

	sHome = pcPeople->GetCreature(uiWho)->sHome;
	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	iWay = pcPeople->GetDistance(uiWho, sHome, pcPeople->GetPlace(uiWho));
	iWay += (uiPost != BEHAVIOUR_NONE) ? pcPeople->GetDistance(uiWho, pcPeople->GetWork()->Get(uiPost)->sPlace, sHome) : 0;
	return iWay <= TEST_GRIEF_WAY;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void LookAtFarewell(CCityBehaviour* pcPeople, uint16 uiWho, STestGrief* psSeen)
{
	SPersonShown	sShown;
	SPropShown		sCandle;
	bool			bInBlack;
	bool			bInTime;

	bInBlack = pcPeople->GetPerson(uiWho)->uiDress == PDR_Mourning;
	bInTime = HadTimeToDress(pcPeople, uiWho);
	psSeen->iFarewell++;
	psSeen->iInBlack += bInBlack ? 1 : 0;
	psSeen->iInTime += bInTime ? 1 : 0;
	psSeen->iInTimeBlack += (bInTime && bInBlack) ? 1 : 0;
	psSeen->iByWall += (GetFarToWall(pcPeople, uiWho) <= TEST_GRIEF_WALL) ? 1 : 0;
	psSeen->iCandles += (pcPeople->GetPeopleShown()->FindShown(uiWho, &sShown) && pcPeople->GetPeopleShown()->FindBag(uiWho, &sShown, &sCandle) && (sCandle.uiProp == PR_GroundCandles)) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void LookAtGrief(CCityBehaviour* pcPeople, STestGrief* psSeen, CArrayInt* paiHome)
{
	uint16	uiWho;
	uint16	uiTask;
	size	ui;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		paiHome->SetValue(uiWho, pcPeople->GetGrief()->StaysHome(uiWho) ? paiHome->GetValue(uiWho) + 1 : 0);
		psSeen->iWorked += ((paiHome->GetValue(uiWho) > TEST_GRIEF_LEAVE) && pcPeople->GetWork()->IsWorking(uiWho) && (pcPeople->GetTaskOf(uiWho) != PTA_Deliver)) ? 1 : 0;		//Whoever's out with a van brings it back first.
		uiTask = pcPeople->GetTaskOf(uiWho);
		if (uiTask == PTA_BeComforted)
		{
			psSeen->iHeld++;
			psSeen->iHeldRight += IsHeldRight(pcPeople, uiWho, pcPeople->GetThem(uiWho)) ? 1 : 0;
		}
		psSeen->iLaying += (uiTask == PTA_LayFlowers) ? 1 : 0;
		psSeen->iMeals += (uiTask == PTA_BringMeal) ? 1 : 0;
		if (!pcPeople->IsGoing(uiWho))
		{
			psSeen->iMourning += (uiTask == PTA_Mourn) ? 1 : 0;
			psSeen->iRemembering += (uiTask == PTA_Remember) ? 1 : 0;
			if (uiTask == PTA_Farewell)
			{
				LookAtFarewell(pcPeople, uiWho, psSeen);
			}
		}
	}
	pcPeople->GetPeopleShown()->FindFallen();
	for (ui = 0; ui < pcPeople->GetPeopleShown()->NumFallen(); ui++)
	{
		psSeen->iFlowers += (pcPeople->GetPeopleShown()->GetFallen(ui)->uiProp == PR_Flowers) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody's held, or else at a farewell, or else nowhere much.
//
//////////////////////////////////////////////////////////////////////////
static void ShowGrief(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	uint16	uiSeen;

	uiSeen = BEHAVIOUR_NONE;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && ((uiSeen == BEHAVIOUR_NONE) || (pcPeople->GetTaskOf(uiSeen) != PTA_BeComforted)); uiWho++)
	{
		uiSeen = ((pcPeople->GetTaskOf(uiWho) == PTA_BeComforted) || ((pcPeople->GetTaskOf(uiWho) == PTA_Farewell) && !pcPeople->IsGoing(uiWho))) ? uiWho : uiSeen;
	}
	pcPeople->SetShown((uiSeen != BEHAVIOUR_NONE) ? GetPlaceCell(pcPeople->GetPlace(uiSeen)) : SInt32Vec2(0, 0), TEST_GRIEF_SEEN);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are left come to whoever died, are held, say farewell at the wall of lights and lay flowers, and don't go to work for some days.
//
//////////////////////////////////////////////////////////////////////////
static void TestGrief(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	STestGrief				sSeen;
	CArrayInt				aiHome;
	uint16					uiNext;
	int32					iSorrows;
	int32					iMinute;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 18 * 60, (size)TEST_GRIEF_PEOPLE, (size)0, TEST_GRIEF_THREADS);
	pcPeople = pSimulation->GetBehaviour();
	uiNext = 0;
	for (i = 0; i < TEST_GRIEF_DIE; i++)
	{
		AssertTrue(DieNext(pcPeople, &uiNext) != BEHAVIOUR_NONE);
	}
	memset(&sSeen, 0, sizeof(STestGrief));
	aiHome.Init();
	for (i = 0; i < pcPeople->NumWhos(); i++)
	{
		aiHome.Add(0);
	}
	iSorrows = 0;
	for (iMinute = 0; iMinute < TEST_GRIEF_DAYS * MINUTES_IN_DAY; iMinute++)
	{
		ShowGrief(pcPeople);
		TickMinutes(&pSimulation, 1);
		LookAtGrief(pcPeople, &sSeen, &aiHome);
		iSorrows = Greater(iSorrows, (int32)pcPeople->GetGrief()->Num());
	}
	gcLogger.Info2(IntToString(iSorrows), " grieved for ", IntToString((int32)pcPeople->GetEstate()->NumDead()), " who died: ", IntToString(sSeen.iMourning), " minutes with them, held for ", IntToString(sSeen.iHeld), ", ",
		IntToString(sSeen.iHeldRight), " of those face to face", NULL);
	gcLogger.Info2("At a farewell for ", IntToString(sSeen.iFarewell), ", ", IntToString(sSeen.iInBlack), " of them in black, ", IntToString(sSeen.iInTimeBlack), " of the ", IntToString(sSeen.iInTime), " who had time to dress, ",
		IntToString(sSeen.iByWall), " by the wall and ", IntToString(sSeen.iCandles), " with a candle, ",
		IntToString(sSeen.iRemembering), " there after that", NULL);
	gcLogger.Info2(IntToString(sSeen.iLaying), " minutes of bringing flowers, which were seen ", IntToString(sSeen.iFlowers), " times, and ", IntToString(sSeen.iMeals), " of bringing a meal", NULL);
	AssertTrue(iSorrows >= TEST_GRIEF_DIE * 3);
	AssertTrue(sSeen.iMourning > TEST_GRIEF_DIE * 60);
	AssertTrue(sSeen.iHeld > TEST_GRIEF_DIE * 16);
	AssertTrue(sSeen.iHeldRight * 4 >= sSeen.iHeld * 3);		//They let go of each other in the last minute.
	AssertTrue(sSeen.iFarewell > TEST_GRIEF_DIE * 30);
	AssertTrue(sSeen.iInTime > TEST_GRIEF_DIE * 5);
	AssertTrue(sSeen.iInTimeBlack * 4 >= sSeen.iInTime * 3);	//Somebody may be far from both their home and their work when it's time.
	AssertInt(sSeen.iFarewell, sSeen.iByWall);
	AssertTrue(sSeen.iCandles * 10 >= sSeen.iFarewell * 9);
	AssertTrue(sSeen.iRemembering > 0);
	AssertTrue(sSeen.iLaying > 0);
	AssertTrue(sSeen.iFlowers > 0);
	AssertTrue(sSeen.iMeals > 0);
	AssertInt(0, sSeen.iWorked);
	aiHome.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityGrief(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 8, TEST_GRIEF_TOWN, TEST_GRIEF_TOWN);		//Some there live near enough to the wall of lights to go home first.
	TestGrief(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

