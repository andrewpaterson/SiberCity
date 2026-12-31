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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/ShopTables.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_CLINICS_CITY		512
#define TEST_CLINICS_PEOPLE		9000
#define TEST_CLINICS_VEHICLES	300
#define TEST_CLINICS_THREADS	4
#define TEST_CLINICS_NIGHT		(3 * 60)		//That they're looked at from midnight,
#define TEST_CLINICS_LOOKS		10				//every so many minutes,
#define TEST_CLINICS_DOWN		90				//and how long after somebody goes down beside one.


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest to a place, who isn't at work and can go down where they are.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindNearestTo(CCityBehaviour* pcPeople, SPlace sPlace)
{
	uint16	uiWho;
	uint16	uiFound;
	int32	iNearest;
	int32	iFar;

	uiFound = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if ((pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || pcPeople->IsGoing(uiWho) || pcPeople->GetWork()->IsDue(uiWho, 0) || !pcPeople->GetHurt()->CanGoDown(uiWho) || (GetPlaceStorey(pcPeople->GetPlace(uiWho)) == CITY_PLACE_INSIDE))
		{
			continue;
		}
		iFar = GetCellsApart(GetPlaceCell(pcPeople->GetPlace(uiWho)), GetPlaceCell(sPlace));
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiFound = uiWho;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// There's a clinic by the slums that's open at night, with two medics who have half of the week each.  One of them goes out to somebody who goes
// down beside it.
//
//////////////////////////////////////////////////////////////////////////
static void TestNightClinics(CCity* pcCity)
{
	CArrayTemplate<uint16>	auiPosts;
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityHomes*				pcHomes;
	SPost*					psPost;
	uint16					uiWho;
	uint16					uiPost;
	size					ui;
	size					uiAt;
	int32					iMinute;
	int32					iWrong;
	int32					iDue;
	int32					iOpen;
	int32					iDown;
	int32					iHelped;
	int32					iTogether;
	bool					bHelped;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 22 * 60, (size)TEST_CLINICS_PEOPLE, (size)TEST_CLINICS_VEHICLES, TEST_CLINICS_THREADS);
	pcPeople = pSimulation->GetBehaviour();
	pcHomes = pcPeople->GetParts()->pcHomes;
	auiPosts.Init();
	iWrong = 0;
	iTogether = 0;
	for (uiPost = 0; uiPost < pcPeople->GetWork()->Num(); uiPost++)
	{
		if (!pcPeople->IsNightMedics(uiPost))
		{
			continue;
		}
		psPost = pcPeople->GetWork()->Get(uiPost);
		iWrong += ((psPost->uiWho != BEHAVIOUR_NONE) && (pcHomes->GetAreaAt(psPost->sPlace) == psPost->uiWorkplace) && (pcHomes->GetArea(psPost->uiWorkplace)->uiArea == HA_Shop)) ? 0 : 1;
		for (ui = 0; ui < auiPosts.NumElements(); ui++)
		{
			iTogether += ((pcPeople->GetWork()->Get(*auiPosts.Get(ui))->uiWorkplace == psPost->uiWorkplace) && ((pcPeople->GetWork()->Get(*auiPosts.Get(ui))->sHours.uiDays & psPost->sHours.uiDays) == 0)) ? 1 : 0;
		}
		auiPosts.Add(&uiPost);
	}
	AssertTrue(auiPosts.NumElements() >= 2);
	AssertInt(0, iWrong);
	AssertInt((int)auiPosts.NumElements(), iTogether * 2);

	TickMinutes(&pSimulation, 2 * 60);
	iDue = 0;
	iOpen = 0;
	for (iMinute = 0; iMinute < TEST_CLINICS_NIGHT; iMinute += TEST_CLINICS_LOOKS)
	{
		TickMinutes(&pSimulation, TEST_CLINICS_LOOKS);
		for (ui = 0; ui < auiPosts.NumElements(); ui++)
		{
			psPost = pcPeople->GetWork()->Get(*auiPosts.Get(ui));
			if (psPost->uiWho == BEHAVIOUR_NONE)		//It's been given up since.
			{
				continue;
			}
			iDue += pcPeople->GetWork()->IsDue(psPost->uiWho, 0) ? 1 : 0;
			iOpen += (pcPeople->GetWork()->IsDue(psPost->uiWho, 0) && pcPeople->GetShops()->IsOpen(psPost->uiWorkplace, SV_Clinic)) ? 1 : 0;
		}
	}
	iDown = 0;
	iHelped = 0;
	for (ui = 0; ui < auiPosts.NumElements(); ui++)
	{
		psPost = pcPeople->GetWork()->Get(*auiPosts.Get(ui));
		if ((psPost->uiWho == BEHAVIOUR_NONE) || !pcPeople->GetWork()->IsDue(psPost->uiWho, 0))
		{
			continue;
		}
		uiWho = FindNearestTo(pcPeople, psPost->sPlace);
		AssertTrue(pcPeople->GetHurt()->GoDown(uiWho, HB_Fall));
		iDown++;
		bHelped = false;
		for (iMinute = 0; (iMinute < TEST_CLINICS_DOWN) && !bHelped; iMinute++)
		{
			TickMinutes(&pSimulation, 1);
			for (uiAt = 0; uiAt < pcPeople->GetHurt()->Num(); uiAt++)
			{
				bHelped = bHelped || ((pcPeople->GetHurt()->Get(uiAt)->uiWho == uiWho) && (pcPeople->GetHurt()->Get(uiAt)->uiState == HS_Kept) && (pcPeople->GetHurt()->Get(uiAt)->uiHelper == psPost->uiWho));
			}
		}
		iHelped += bHelped ? 1 : 0;
	}
	gcLogger.Info2(IntToString((int32)auiPosts.NumElements()), " medics are in clinics at night, which were open ", IntToString(iOpen), " of ", IntToString(iDue), " times; ", IntToString(iHelped), " of ", IntToString(iDown), " who went down by one were reached from there", NULL);
	AssertTrue(iDue > 0);
	AssertTrue(iOpen * 2 > iDue);
	AssertTrue(iHelped > 0);
	auiPosts.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityClinics(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 4, TEST_CLINICS_CITY, TEST_CLINICS_CITY);
	TestNightClinics(&cCity);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

