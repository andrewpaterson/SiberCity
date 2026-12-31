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
#include "SiberCityLib/CityMaker.h"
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
#define TEST_WALL_THICK		60		//Game cells of building between two at most.
#define TEST_WALL_TRIES		200
#define TEST_SHOTS			30
#define TEST_SHOT_FAR		7		//Game cells.
#define TEST_MARK_DAYS		5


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
		uiItem = pcPeople->GetWeapons()->Find(uiWho);
		psArms->aiOf[pcPeople->GetWeapons()->Get(uiWho)]++;
		if (uiItem == ITEM_NONE)
		{
			continue;
		}
		uiDress = (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->uiDress : (uint8)PDR_Street;
		psArms->iWrong += ((pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown) && (uiDress != PDR_Medical) && (uiDress != PDR_StreetMedic) && !IsDressOfLaw(uiDress)) ? 0 : 1;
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
		if (pcPeople->GetBelongings()->FindShelfOf(uiShop) == ITEM_NONE)
		{
			continue;
		}
		for (uiItem = pcPeople->GetItems()->GetFirstHeld(pcPeople->GetBelongings()->FindShelfOf(uiShop)); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetNext(uiItem))
		{
			iSold += (pcPeople->GetWeapons()->GetKind(uiItem) != WE_None) ? 1 : 0;
			if (IsSmuggled(pcPeople->GetItems()->GetState(uiItem)))
			{
				AssertTrue(pcPeople->GetCrimes()->IsFence(uiShop));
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
	STestArms		sAfter;
	uint16			auiAfraid[TEST_ARMS_AFRAID];
	uint16			uiWho;
	int32			iAfraid;
	int32			iArmed;
	int32			i;

	pcPeople = pSimulation->GetBehaviour();
	iAfraid = 0;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iAfraid < TEST_ARMS_AFRAID); uiWho++)
	{
		if (pcPeople->GetWeapons()->GetWanted(uiWho) != VALUABLE_NONE)
		{
			continue;
		}
		pcPeople->GetCrimes()->AddRobbed(uiWho, CRM_Mugging);
		if (pcPeople->GetWeapons()->GetWanted(uiWho) != VALUABLE_NONE)
		{
			AssertTrue(pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown);
			pcPeople->GetHouseholdOf(uiWho)->iMoney += TEST_ARMS_MONEY;
			auiAfraid[iAfraid] = uiWho;
			iAfraid++;
		}
	}
	AssertInt(TEST_ARMS_AFRAID, iAfraid);
	TickMinutes(&pSimulation, TEST_ARMS_DAYS * MINUTES_IN_DAY);
	CountArms(pcPeople, &sAfter);
	iArmed = 0;
	for (i = 0; i < iAfraid; i++)
	{
		iArmed += (pcPeople->GetWeapons()->Get(auiAfraid[i]) != WE_None) ? 1 : 0;
	}
	gcLogger.Info2("Of ", IntToString(iAfraid), " people who were robbed and would have one ", IntToString(iArmed), " got themselves something in ", IntToString(TEST_ARMS_DAYS), " days", NULL);
	AssertTrue(sAfter.iWrong <= 1);		//Somebody who has one may have been taken on by the police since.
	AssertTrue(iArmed > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody shoots through a building, and out in the street there's mostly nothing in the way.
//
//////////////////////////////////////////////////////////////////////////
static void TestShotsStopped(CCity* pcCity, CCityBehaviour* pcPeople)
{
	SInt32Vec2	sCell;
	SPlace		asWere[2];
	int32		iThrough;
	int32		iWalls;
	int32		iOpen;
	int32		iClear;
	int32		iThick;

	asWere[0] = pcPeople->GetPlace(0);
	asWere[1] = pcPeople->GetPlace(1);
	iThrough = 0;
	iWalls = 0;
	iOpen = 0;
	iClear = 0;
	for (sCell.y = 1; sCell.y < TEST_ARMS_TOWN - 1; sCell.y++)
	{
		for (sCell.x = 1; sCell.x < TEST_ARMS_TOWN - TEST_WALL_THICK - 2; sCell.x++)
		{
			if (pcCity->GetLayout()->GetGround(sCell.x, sCell.y) != CG_Pavement)
			{
				continue;
			}
			for (iThick = 0; (iThick <= TEST_WALL_THICK) && (pcCity->GetLayout()->GetGround(sCell.x + 1 + iThick, sCell.y) == CG_Lot); iThick++)
			{
			}
			if ((iThick >= 3) && (pcCity->GetLayout()->GetGround(sCell.x + 1 + iThick, sCell.y) == CG_Pavement) && (iWalls < TEST_WALL_TRIES))
			{
				pcPeople->SetPlace(0, GetStreetPlace(sCell));
				pcPeople->SetPlace(1, GetStreetPlace(SInt32Vec2(sCell.x + 1 + iThick, sCell.y)));
				iThrough += pcPeople->GetWeapons()->IsShotClear(0, 1) ? 1 : 0;
				iWalls++;
			}
			else if ((iThick == 0) && (pcCity->GetLayout()->GetGround(sCell.x + 1, sCell.y) == CG_Pavement) && (pcCity->GetLayout()->GetGround(sCell.x + 2, sCell.y) == CG_Pavement) && (iOpen < TEST_WALL_TRIES))
			{
				pcPeople->SetPlace(0, GetStreetPlace(sCell));
				pcPeople->SetPlace(1, GetStreetPlace(SInt32Vec2(sCell.x + 2, sCell.y)));
				iClear += pcPeople->GetWeapons()->IsShotClear(0, 1) ? 1 : 0;
				iOpen++;
			}
		}
	}
	pcPeople->SetPlace(0, asWere[0]);
	pcPeople->SetPlace(1, asWere[1]);
	gcLogger.Info2("Of ", IntToString(iWalls), " with a lot between them ", IntToString(iThrough), " could shoot each other, and of ", IntToString(iOpen), " on a pavement ", IntToString(iClear), NULL);
	AssertTrue((iWalls > 5) && (iOpen == TEST_WALL_TRIES));
	AssertTrue(iThrough * 2 < iWalls);		//Over a yard or a car park they could.
	AssertTrue(iClear * 10 > iOpen * 7);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody out of doors with an automatic, and somebody near them.  False if there's nobody yet.
//
//////////////////////////////////////////////////////////////////////////
static bool FindShooter(CCityBehaviour* pcPeople, uint16* puiWho, uint16* puiAt)
{
	uint16	uiWho;
	uint16	uiAt;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->IsInStreet(uiWho) || !pcPeople->HasHome(uiWho) || !pcPeople->GetWeapons()->MayBeAttacked(uiWho) || (pcPeople->GetWeapons()->Get(uiWho) != WE_None) || pcPeople->GetCases()->IsLockedUp(uiWho) || IsDressOfLaw(pcPeople->GetPerson(uiWho)->uiDress))
		{
			continue;
		}
		for (uiAt = 0; uiAt < pcPeople->NumWhos(); uiAt++)
		{
			if ((uiAt != uiWho) && pcPeople->IsInStreet(uiAt) && pcPeople->HasHome(uiAt) && pcPeople->GetWeapons()->MayBeAttacked(uiAt) && (pcPeople->GetWeapons()->GetShotFar(uiWho, uiAt) <= TEST_SHOT_FAR) && pcPeople->GetWeapons()->IsShotClear(uiWho, uiAt))
			{
				*puiWho = uiWho;
				*puiAt = uiAt;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// No child and no medic is ever shot, whoever else is.  Others run or get down, and the marks are there for some days.
//
//////////////////////////////////////////////////////////////////////////
static void TestShotsInStreets(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*	pcPeople;
	uint16			uiWho;
	uint16			uiAt;
	uint16			ui;
	size			uiHurt;
	size			uiBefore;
	int32			iShot;
	int32			iWrong;
	int32			iFrightened;
	int32			iShots;
	int32			iMarks;

	pcPeople = pSimulation->GetBehaviour();
	iShot = 0;
	iWrong = 0;
	iFrightened = 0;
	iMarks = 0;
	for (iShots = 0; iShots < TEST_SHOTS; iShots++)
	{
		for (ui = 0; (ui < 60) && !FindShooter(pcPeople, &uiWho, &uiAt); ui++)
		{
			TickMinutes(&pSimulation, 1);
		}
		if (ui == 60)
		{
			break;
		}
		AssertTrue(pcPeople->GetBelongings()->Add(pcPeople->GetPerson(uiWho)->uiHousehold, VA_Automatic, uiWho));
		uiBefore = pcPeople->GetHurt()->Num();
		AssertTrue(pcPeople->GetShots()->FindBy(uiWho) == NULL);
		pcPeople->GetWeapons()->Shoot(uiWho, uiAt);
		AssertTrue(pcPeople->GetShots()->FindBy(uiWho) != NULL);
		AssertInt(uiAt, pcPeople->GetShots()->FindBy(uiWho)->uiAt);
		AssertInt(WE_Automatic, pcPeople->GetShots()->FindBy(uiWho)->uiWeapon);
		AssertInt(0, (int32)(pcPeople->GetTicks() - pcPeople->GetShots()->FindBy(uiWho)->uiTick));
		AssertInt(WE_Automatic, pcPeople->GetWeapons()->GetInHand(uiWho));
		AssertTrue(pcPeople->GetPeopleShown()->IsFlashing(uiWho));
		for (ui = 0; ui < pcPeople->NumWhos(); ui++)
		{
			iFrightened += ((pcPeople->GetTaskOf(ui) == PTA_GetDown) || (pcPeople->GetTaskOf(ui) == CTA_Leave)) ? 1 : 0;
		}
		for (uiHurt = uiBefore; uiHurt < pcPeople->GetHurt()->Num(); uiHurt++)
		{
			ui = pcPeople->GetHurt()->Get(uiHurt)->uiWho;
			if (pcPeople->GetHurt()->Get(uiHurt)->uiBy == HB_Shot)
			{
				iWrong += ((pcPeople->GetCreature(ui)->uiAge < CAG_Grown) || (pcPeople->GetPerson(ui)->uiDress == PDR_Medical) || (pcPeople->GetPerson(ui)->uiDress == PDR_StreetMedic)) ? 1 : 0;
				iShot++;
			}
		}
		iMarks = Greater(iMarks, (int32)pcPeople->GetShots()->NumMarks());
		TickMinutes(&pSimulation, 20);
		AssertTrue((pcPeople->GetShots()->FindBy(uiWho) != NULL) || !pcPeople->GetPeopleShown()->IsFlashing(uiWho));
		for (uiHurt = 0; uiHurt < pcPeople->GetShots()->NumFired(); uiHurt++)
		{
			AssertTrue(pcPeople->GetTicks() - pcPeople->GetShots()->GetFired(uiHurt)->uiTick <= SIMULATION_TICKS_IN_SECOND);
		}
	}
	gcLogger.Info2("Of ", IntToString(iShots), " who shot at somebody in the street ", IntToString(iShot), " were hit in all, ", IntToString(iFrightened), " ran or got down, and there were ", IntToString(iMarks), " marks of it", NULL);
	AssertTrue(iShots > TEST_SHOTS / 2);
	AssertInt(0, iWrong);
	AssertTrue(iShot > iShots / 2);
	AssertTrue(iFrightened > iShots * 3);
	AssertTrue(iMarks > iShots);
	TickMinutes(&pSimulation, (TEST_MARK_DAYS + 1) * MINUTES_IN_DAY);
	for (uiHurt = 0; uiHurt < pcPeople->GetShots()->NumMarks(); uiHurt++)
	{
		AssertTrue((uint16)(pcPeople->GetDay() - pcPeople->GetShots()->GetMark(uiHurt)->uiDay) < TEST_MARK_DAYS);
	}
	AssertTrue((int32)pcPeople->GetShots()->NumMarks() < iMarks / 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityWeapons(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 4, TEST_ARMS_TOWN, TEST_ARMS_TOWN);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 9 * 60, (size)TEST_ARMS_PEOPLE, (size)0, TEST_ARMS_THREADS);
	TestWhoIsArmed(pSimulation->GetBehaviour());
	TestArmsForSale(pSimulation->GetBehaviour(), pSimulation->GetHomes());
	TestShotsStopped(&cCity, pSimulation->GetBehaviour());
	TestAfraid(pSimulation);
	TestShotsInStreets(pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
