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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/Valuables.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_ARMS_TOWN		256
#define TEST_ARMS_PEOPLE	3000
#define TEST_ARMS_THREADS	4
#define TEST_ARMS_AFRAID	120		//People who were robbed.
#define TEST_ARMS_MONEY		4000
#define TEST_ARMS_DAYS		5


//What there is of weapons.
struct STestArms
{
	int32	aiOf[WE_Num];		//How many people have each as the worst they have.
	int32	iSmuggled;
	int32	iWrong;				//Whoever oughtn't to have one.
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void CountArms(CCityBehaviour* pcPeople, STestArms* psArms)
{
	uint32	uiItem;
	uint16	uiWho;
	uint8	uiDress;

	memset(psArms, 0, sizeof(STestArms));
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiItem = pcPeople->FindWeapon(uiWho);
		psArms->aiOf[pcPeople->GetWeapon(uiWho)]++;
		if (uiItem == ITEM_NONE)
		{
			continue;
		}
		uiDress = (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? pcPeople->GetPost(pcPeople->GetPerson(uiWho)->uiPost)->uiDress : (uint8)PDR_Street;
		psArms->iWrong += ((pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown) && (uiDress != PDR_Medical) && (uiDress != PDR_StreetMedic) && (uiDress != PDR_Police)) ? 0 : 1;
		psArms->iSmuggled += IsSmuggled(pcPeople->GetItems()->GetState(uiItem)) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Most have nothing, most of the rest something without a trigger, and hardly anybody a heavy gun.  No child and no medic has one.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoIsArmed(CCityBehaviour* pcPeople)
{
	STestArms	sArms;
	int32		iArmed;

	CountArms(pcPeople, &sArms);
	iArmed = sArms.aiOf[WE_Pipe] + sArms.aiOf[WE_Knife] + sArms.aiOf[WE_Pistol] + sArms.aiOf[WE_Shotgun] + sArms.aiOf[WE_Automatic];
	gcLogger.Info2("Of ", IntToString(TEST_ARMS_PEOPLE), " people ", IntToString(sArms.aiOf[WE_Pipe]), " have a pipe, ", IntToString(sArms.aiOf[WE_Knife]), " a knife, ", IntToString(sArms.aiOf[WE_Pistol]), " a pistol, ", IntToString(sArms.aiOf[WE_Shotgun]), " a shotgun and ", IntToString(sArms.aiOf[WE_Automatic]), " an automatic, and ", IntToString(sArms.iSmuggled), " of those were smuggled", NULL);
	AssertInt(0, sArms.iWrong);
	AssertTrue((iArmed * 100 > TEST_ARMS_PEOPLE * 3) && (iArmed * 100 < TEST_ARMS_PEOPLE * 15));
	AssertTrue(sArms.aiOf[WE_Pipe] + sArms.aiOf[WE_Knife] > sArms.aiOf[WE_Pistol] + sArms.aiOf[WE_Shotgun] + sArms.aiOf[WE_Automatic]);
	AssertTrue((sArms.aiOf[WE_Pistol] > 0) && (sArms.aiOf[WE_Pistol] > sArms.aiOf[WE_Shotgun]));
	AssertTrue((sArms.aiOf[WE_Shotgun] + sArms.aiOf[WE_Automatic]) * 100 < TEST_ARMS_PEOPLE);
	AssertTrue(sArms.iSmuggled > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Smuggled ones are only to be had where they buy what was stolen.
//
//////////////////////////////////////////////////////////////////////////
static void TestArmsForSale(CCityBehaviour* pcPeople, CCityHomes* pcHomes)
{
	uint32	uiItem;
	uint16	uiShop;
	int32	iSold;
	int32	iSmuggled;

	iSold = 0;
	iSmuggled = 0;
	for (uiShop = (uint16)pcHomes->NumDwellings(); uiShop < pcHomes->NumAreas(); uiShop++)
	{
		if (pcPeople->GetShelf(uiShop) == ITEM_NONE)
		{
			continue;
		}
		for (uiItem = pcPeople->GetItems()->GetFirstHeld(pcPeople->GetShelf(uiShop)); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetNext(uiItem))
		{
			iSold += (pcPeople->GetWeaponKind(uiItem) != WE_None) ? 1 : 0;
			if (IsSmuggled(pcPeople->GetItems()->GetState(uiItem)))
			{
				AssertTrue(pcPeople->IsFence(uiShop));
				iSmuggled++;
			}
		}
	}
	AssertTrue(iSold > 0);
	AssertTrue(iSmuggled <= iSold);
}


//////////////////////////////////////////////////////////////////////////
//
// Some of those who've been robbed get themselves something, and it's theirs.
//
//////////////////////////////////////////////////////////////////////////
static void TestAfraid(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*	pcPeople;
	STestArms		sBefore;
	STestArms		sAfter;
	uint16			uiWho;
	int32			iAfraid;

	pcPeople = pSimulation->GetBehaviour();
	CountArms(pcPeople, &sBefore);
	iAfraid = 0;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iAfraid < TEST_ARMS_AFRAID); uiWho++)
	{
		if (pcPeople->GetWeaponWanted(uiWho) != VALUABLE_NONE)
		{
			continue;
		}
		pcPeople->AddRobbed(uiWho, CRM_Mugging);
		if (pcPeople->GetWeaponWanted(uiWho) != VALUABLE_NONE)
		{
			AssertTrue(pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown);
			pcPeople->GetHouseholdOf(uiWho)->iMoney += TEST_ARMS_MONEY;
			iAfraid++;
		}
	}
	AssertInt(TEST_ARMS_AFRAID, iAfraid);
	TickMinutes(&pSimulation, TEST_ARMS_DAYS * MINUTES_IN_DAY);
	CountArms(pcPeople, &sAfter);
	gcLogger.Info2("Of ", IntToString(iAfraid), " people who were robbed and would have one ", IntToString(sBefore.aiOf[WE_None] - sAfter.aiOf[WE_None]), " got themselves something in ", IntToString(TEST_ARMS_DAYS), " days", NULL);
	AssertInt(0, sAfter.iWrong);
	AssertTrue(sAfter.aiOf[WE_None] < sBefore.aiOf[WE_None]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityWeapons(void)
{
	CCityMaker				cMaker;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cMaker.Init();
	cMaker.Make(4, TEST_ARMS_TOWN, TEST_ARMS_TOWN);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 9 * 60, (size)TEST_ARMS_PEOPLE, (size)0, TEST_ARMS_THREADS);
	TestWhoIsArmed(pSimulation->GetBehaviour());
	TestArmsForSale(pSimulation->GetBehaviour(), pSimulation->GetHomes());
	TestAfraid(pSimulation);
	pSimulation = NULL;
	ORoot()->RemoveAll();
	cMaker.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
