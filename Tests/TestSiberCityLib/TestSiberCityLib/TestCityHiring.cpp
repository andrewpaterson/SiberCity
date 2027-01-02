/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/City.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/WorkTables.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define HIRING_PEOPLE		2000
#define HIRING_AT_ONE		2		//In a week, at one place,
#define HIRING_FAR_MOVED	120		//Along the streets from a home they move to, for whoever walks fastest.
#define HIRING_FAR			190		//and no more minutes from home than this.  It's 180, but for what's lost when it's kept as a part of what it was reckoned to be.


//////////////////////////////////////////////////////////////////////////
//
// The posts there are at a place among the first uiPosts: those that somebody has, or that nobody has if bEmpty.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountPostsAt(CCityBehaviour* pcPeople, uint16 uiArea, uint16 uiPosts, bool bEmpty)
{
	SPost*	psPost;
	uint16	ui;
	int32	iPosts;

	iPosts = 0;
	for (ui = 0; ui < uiPosts; ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		iPosts += ((psPost->uiWorkplace == uiArea) && (psPost->uiWage != 0) && ((psPost->uiWho == BEHAVIOUR_NONE) == bEmpty)) ? 1 : 0;
	}
	return iPosts;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody of a household, or uiWho by themselves if bAlone, has a post that they hadn't, and how far it is from uiHome.
//
//////////////////////////////////////////////////////////////////////////
static bool HasNewPost(CCityBehaviour* pcPeople, CArrayTemplate<uint16>* pauiPosts, uint16 uiWho, bool bAlone, uint16 uiHome, int32* piFar)
{
	const SCityParts*	psParts;
	SPlace				sHome;
	uint16				uiOther;

	pcPeople->FindDwellingPlace(uiHome, &sHome);
	for (uiOther = bAlone ? uiWho : pcPeople->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = bAlone ? (uint16)BEHAVIOUR_NONE : pcPeople->GetHouseholds()->GetNext(uiOther))
	{
		if ((pcPeople->GetPerson(uiOther)->uiPost != BEHAVIOUR_NONE) && (*pauiPosts->Get(uiOther) == BEHAVIOUR_NONE))
		{
			psParts = pcPeople->GetParts();
			psParts->pcPaths->GetMeasures()->Measure(psParts->pcWays->GetDoors()->GetStreetCell(pcPeople->GetWork()->Get(pcPeople->GetPerson(uiOther)->uiPost)->sPlace));
			*piFar = psParts->pcPaths->GetMeasures()->GetMeasured(psParts->pcWays->GetDoors()->GetStreetCell(sHome)) * PATTERN_SIZE * WALK_UNITS / (PACE_FASTEST * TICKS_IN_MINUTE);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody's household lives, or BEHAVIOUR_NONE for the dead, who are of none.  Everybody's day has run for over an hour before the
// city's first seen, and now and then somebody's been killed in it.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetDwellingOf(CCityBehaviour* pcPeople, uint16 uiWho) { return (pcPeople->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) ? pcPeople->GetHouseholdOf(uiWho)->uiDwelling : (uint16)BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// Some moved home for the work they have now, all of a household or one by themselves, and it isn't far from there.  Nobody else moved.
//
//////////////////////////////////////////////////////////////////////////
static void CheckMoved(CCityBehaviour* pcPeople, CArrayTemplate<uint16>* pauiPosts, CArrayTemplate<uint16>* pauiHomes)
{
	uint16	uiWho;
	uint16	uiHome;
	int32	iMoved;
	int32	iAlone;
	int32	iFarthest;
	int32	iFar;
	bool	bAlone;

	iMoved = 0;
	iAlone = 0;
	iFarthest = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		bAlone = pcPeople->GetCouples()->FindMove(uiWho) != NULL;
		uiHome = bAlone ? pcPeople->GetCouples()->GetMoveTo(uiWho) : GetDwellingOf(pcPeople, uiWho);
		if (uiHome == *pauiHomes->Get(uiWho))
		{
			continue;
		}
		iFar = 0;
		AssertTrue(HasNewPost(pcPeople, pauiPosts, uiWho, bAlone, uiHome, &iFar));
		iFarthest = (iFar > iFarthest) ? iFar : iFarthest;
		iMoved++;
		iAlone += bAlone ? 1 : 0;
	}
	gcLogger.Info2(IntToString(iMoved), " moved home for it, ", IntToString(iAlone), " of them alone, and the farthest has ", IntToString(iFarthest), " minutes to go from there", NULL);
	AssertTrue(iFarthest <= HIRING_FAR_MOVED);
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are taken on had no work before, live near enough, and are at a desk or machine of a firm that can pay and wasn't waiting for
// anybody.  When no corporation has any money by, nobody is.
//
//////////////////////////////////////////////////////////////////////////
static void TestHiredNear(CCityBehaviour* pcPeople)
{
	CArrayTemplate<uint16>	auiBefore;	//Whose post, by person,
	CArrayTemplate<uint16>	auiHomes;	//and where they lived.
	CArrayTemplate<int32>	aiMoney;
	SPost*					psPost;
	uint16					uiPosts;
	uint16					uiHired;
	uint16					uiHeld;
	uint16					ui;
	uint32					uiSpot;
	int32					iFarthest;

	uiPosts = (uint16)pcPeople->GetWork()->Num();
	auiBefore.Init();
	auiHomes.Init();
	for (ui = 0; ui < pcPeople->NumWhos(); ui++)
	{
		uiHeld = pcPeople->GetPerson(ui)->uiPost;
		auiBefore.Add(&uiHeld);
		uiHeld = GetDwellingOf(pcPeople, ui);
		auiHomes.Add(&uiHeld);
	}
	aiMoney.Init();
	for (ui = 0; ui < pcPeople->GetMoney()->NumCorporations(); ui++)
	{
		aiMoney.Add(&pcPeople->GetMoney()->GetCorporation(ui)->iMoney);
		pcPeople->GetMoney()->GetCorporation(ui)->iMoney = 0;
	}
	AssertInt(0, pcPeople->GetWork()->PassHiring());
	AssertInt(uiPosts, (int)pcPeople->GetWork()->Num());
	for (ui = 0; ui < pcPeople->GetMoney()->NumCorporations(); ui++)
	{
		pcPeople->GetMoney()->GetCorporation(ui)->iMoney = *aiMoney.Get(ui);
	}
	aiMoney.Kill();

	uiHired = pcPeople->GetWork()->PassHiring();
	gcLogger.Info2(IntToString((int)uiHired), " were taken on in a week, where there were ", IntToString((int)uiPosts), " posts", NULL);
	iFarthest = 0;
	AssertTrue(uiHired > 5);
	AssertInt(uiPosts + uiHired, (int)pcPeople->GetWork()->Num());
	for (ui = uiPosts; ui < pcPeople->GetWork()->Num(); ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		uiSpot = pcPeople->GetWork()->GetSpotOf(ui);
		AssertTrue(psPost->uiWho != BEHAVIOUR_NONE);
		AssertInt(ui, pcPeople->GetPerson(psPost->uiWho)->uiPost);
		AssertInt(BEHAVIOUR_NONE, *auiBefore.Get(psPost->uiWho));
		AssertInt(CAG_Grown, pcPeople->GetCreature(psPost->uiWho)->uiAge);
		AssertInt(0, CountPostsAt(pcPeople, psPost->uiWorkplace, uiPosts, true));
		AssertTrue(CountPostsAt(pcPeople, psPost->uiWorkplace, (uint16)pcPeople->GetWork()->Num(), false) - CountPostsAt(pcPeople, psPost->uiWorkplace, uiPosts, false) <= HIRING_AT_ONE);
		AssertTrue(psPost->sPlace.Is(pcPeople->GetSpot(uiSpot)->sPlace));
		iFarthest = Greater(iFarthest, (int32)pcPeople->GetWork()->GetWayToWork(psPost->uiWho, ui));
	}
	gcLogger.Info2("The farthest has ", IntToString(iFarthest), " minutes to go", NULL);
	AssertTrue(iFarthest <= HIRING_FAR);
	CheckMoved(pcPeople, &auiBefore, &auiHomes);
	auiHomes.Kill();
	auiBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The posts that stand empty are filled by some who live too far off to go there, and who move for it.  Nobody's taken for one that isn't empty.
//
//////////////////////////////////////////////////////////////////////////
static void TestFilledFromAfar(CCityBehaviour* pcPeople)
{
	CArrayTemplate<uint16>	auiPosts;	//By person,
	CArrayTemplate<uint16>	auiHomes;	//and where they lived.
	uint16					uiHeld;
	uint16					ui;
	bool					bEmpty;
	int32					iFilled;

	auiPosts.Init();
	auiHomes.Init();
	for (ui = 0; ui < pcPeople->NumWhos(); ui++)
	{
		uiHeld = pcPeople->GetPerson(ui)->uiPost;
		auiPosts.Add(&uiHeld);
		uiHeld = (pcPeople->GetCouples()->FindMove(ui) != NULL) ? pcPeople->GetCouples()->GetMoveTo(ui) : GetDwellingOf(pcPeople, ui);
		auiHomes.Add(&uiHeld);
	}
	iFilled = 0;
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		bEmpty = pcPeople->GetWork()->Get(ui)->uiWho == BEHAVIOUR_NONE;
		if (pcPeople->GetWork()->FillFromAfar(ui))
		{
			AssertTrue(bEmpty);
			AssertTrue(pcPeople->GetWork()->Get(ui)->uiWho != BEHAVIOUR_NONE);
			AssertInt(BEHAVIOUR_NONE, *auiPosts.Get(pcPeople->GetWork()->Get(ui)->uiWho));
			iFilled++;
		}
	}
	gcLogger.Info2(IntToString(iFilled), " posts that stood empty were filled from afar", NULL);
	AssertTrue(iFilled > 5);
	CheckMoved(pcPeople, &auiPosts, &auiHomes);
	auiHomes.Kill();
	auiPosts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// It keeps two weeks' wages in hand, and takes nobody on out of a loss, on a loan or when it's shut.
//
//////////////////////////////////////////////////////////////////////////
static void TestHiredByShop(CCityBehaviour* pcPeople)
{
	CArrayTemplate<int32>	aiCorporations;
	SPlaceBook*				psBook;
	uint16					uiShop;

	for (uiShop = (uint16)pcPeople->GetParts()->pcHomes->NumDwellings(); (uiShop < pcPeople->GetParts()->pcHomes->NumAreas()) && ((pcPeople->GetParts()->pcHomes->GetArea(uiShop)->uiArea != HA_Shop) || (pcPeople->GetOwning()->GetOfArea(uiShop).uiKind != OW_Person) || pcPeople->GetParts()->pcHomes->IsStall(uiShop)); uiShop++)
	{
	}
	AssertTrue(uiShop < pcPeople->GetParts()->pcHomes->NumAreas());
	if (uiShop == pcPeople->GetParts()->pcHomes->NumAreas())
	{
		return;
	}
	aiCorporations.Init();
	psBook = pcPeople->GetMoney()->GetPlace(uiShop);
	psBook->iTill = 5000;
	psBook->iLast = 4000;
	psBook->iLoan = 0;
	AssertInt(1500, pcPeople->GetWork()->GetToHireWith(uiShop, 1000, &aiCorporations));
	psBook->iLast = 400;
	AssertInt(400, pcPeople->GetWork()->GetToHireWith(uiShop, 1000, &aiCorporations));
	psBook->iLast = -10;
	AssertTrue(pcPeople->GetWork()->GetToHireWith(uiShop, 1000, &aiCorporations) <= 0);
	psBook->iLast = 4000;
	AssertTrue(pcPeople->GetWork()->GetToHireWith(uiShop, 2500, &aiCorporations) <= 0);
	psBook->iLoan = 1;
	AssertInt(0, pcPeople->GetWork()->GetToHireWith(uiShop, 1000, &aiCorporations));
	psBook->iLoan = 0;
	psBook->uiShut = 1;
	AssertInt(0, pcPeople->GetWork()->GetToHireWith(uiShop, 1000, &aiCorporations));
	psBook->uiShut = 0;
	aiCorporations.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where no more than one in ten is without work there are no more posts.
//
//////////////////////////////////////////////////////////////////////////
static void TestHiredEnough(void)
{
	Ptr<CCitySimulation>	pSimulation;
	STestCity				sCity;
	size					uiPosts;

	InitTestCity(&sCity, 22, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&sCity.cCity, 8 * 60, (size)HIRING_PEOPLE);
	uiPosts = pSimulation->GetBehaviour()->GetWork()->Num();
	AssertInt(0, pSimulation->GetBehaviour()->GetWork()->PassHiring());
	AssertInt((int)uiPosts, (int)pSimulation->GetBehaviour()->GetWork()->Num());
	pSimulation = NULL;
	KillTestCity(&sCity);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityHiring(void)
{
	Ptr<CCitySimulation>	pSimulation;
	STestCity				sCity;

	BeginTests();
	ObjectsInit();
	InitTestCity(&sCity, 25, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&sCity.cCity, 8 * 60, (size)HIRING_PEOPLE);
	TestHiredNear(pSimulation->GetBehaviour());
	TestFilledFromAfar(pSimulation->GetBehaviour());
	TestHiredByShop(pSimulation->GetBehaviour());
	pSimulation = NULL;
	KillTestCity(&sCity);
	TestHiredEnough();
	ObjectsKill(false);
	TestStatistics();
}
