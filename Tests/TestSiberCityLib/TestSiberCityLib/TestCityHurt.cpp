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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/CityFileWriter.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/PeopleShown.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_HURT_FOLDER	"Output/Hurt"
#define TEST_HURT_FILE		"Output/Hurt/City.sct"
#define TEST_HURT_PEOPLE	9000
#define TEST_HURT_VEHICLES	300
#define TEST_HURT_THREADS	4
#define TEST_HURT_EACH		45				//Minutes from one going down to the next,
#define TEST_HURT_DOWN		(18 * 60)		//for so long,
#define TEST_HURT_AFTER		(40 * 60)		//and how long there is for the last of them to be healed.
#define TEST_HURT_APART		3761			//In the numbers of one and the next.
#define TEST_HURT_STREET	4				//Game cells.
#define TEST_HURT_TOWN		256
#define TEST_HURT_FEW		3000
#define TEST_HURT_AT_ONCE	12
#define TEST_HURT_SHOWN		480
#define TEST_HURT_FALLS		8
#define TEST_HURT_PICTURE	4				//Ticks that each picture of somebody going down is there for.


//By person, how far it's gone.
#define TEST_HURT_FELL		1
#define TEST_HURT_REACHED	2				//By somebody who keeps them alive.
#define TEST_HURT_HEALING	4
#define TEST_HURT_COVERED	8
#define TEST_HURT_DIED		16
#define TEST_HURT_SLUM		32
#define TEST_HURT_WELL		64				//Healed.  Somebody may be hurt again by themselves later.

#define TEST_HURT_WAYS		7

static const uint8	gauiHurtBy[TEST_HURT_WAYS] = { HB_Illness, HB_Fall, HB_Machine, HB_Vehicle, HB_Beaten, HB_Stabbed, HB_Shot };


//What was seen of all of them.
struct STestHurts
{
	int32	iFell;
	int32	iInSlum;		//Of those.
	int32	iReached;
	int32	iMinutes;		//From going down to being reached, all together.
	int32	iHealed;
	int32	iDied;
	int32	iDiedInSlum;
	int32	iCovered;
	int32	iWrongHurt;		//Somebody's down who's doing something else, or isn't carried by whoever's to carry them.
	int32	iWrongGone;		//Somebody who isn't there is still somewhere.
	int32	iWrongHomes;
	int32	iWrongPosts;
	int32	iWrongVehicles;
};


//////////////////////////////////////////////////////////////////////////
//
// Whether something's been seen of somebody now and hadn't been before.
//
//////////////////////////////////////////////////////////////////////////
static bool IsFirst(uint8* puiSeen, bool bNow, uint8 uiFlag)
{
	if (!bNow || ((*puiSeen & uiFlag) != 0))
	{
		return false;
	}
	*puiSeen |= uiFlag;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void LookAtHurts(CCityBehaviour* pcPeople, CArrayTemplate<uint8>* pauiSeen, CArrayTemplate<uint32>* pauiDown, STestHurts* psSeen)
{
	SHurt*	psHurt;
	uint8*	puiSeen;
	uint16	uiTask;
	size	ui;

	for (ui = 0; ui < pcPeople->GetHurt()->Num(); ui++)
	{
		psHurt = pcPeople->GetHurt()->Get(ui);
		if (psHurt->uiState == HS_Gone)
		{
			continue;
		}
		puiSeen = pauiSeen->Get(psHurt->uiWho);
		uiTask = pcPeople->GetTaskOf(psHurt->uiWho);
		psSeen->iWrongHurt += ((psHurt->uiState <= HS_Healing) && (pcPeople->GetCreature(psHurt->uiWho)->uiLife != CLF_Hurt)) ? 1 : 0;
		psSeen->iWrongHurt += (((psHurt->uiState == HS_Down) || (psHurt->uiState == HS_Kept)) && (uiTask != PTA_LieHurt) && (uiTask != PTA_BeCarried)) ? 1 : 0;	//Picked up since the minute began.
		psSeen->iWrongHurt += ((psHurt->uiState == HS_Carried) && (uiTask == PTA_BeCarried) && (pcPeople->GetGivenLifts()->GetCarrierOf(psHurt->uiWho) == BEHAVIOUR_NONE)) ? 1 : 0;
		if ((*puiSeen & TEST_HURT_FELL) == 0)
		{
			continue;	//By themselves, as anybody may.
		}
		if (IsFirst(puiSeen, psHurt->uiState == HS_Kept, TEST_HURT_REACHED))
		{
			psSeen->iReached++;
			psSeen->iMinutes += (int32)(pcPeople->GetTicks() - *pauiDown->Get(psHurt->uiWho)) / TICKS_IN_MINUTE;
		}
		psSeen->iHealed += IsFirst(puiSeen, psHurt->uiState == HS_Healing, TEST_HURT_HEALING) ? 1 : 0;
		psSeen->iCovered += IsFirst(puiSeen, pcPeople->GetHurt()->IsCovered(psHurt->uiWho), TEST_HURT_COVERED) ? 1 : 0;
		if (IsFirst(puiSeen, psHurt->uiState == HS_Dead, TEST_HURT_DIED))
		{
			psSeen->iDied++;
			psSeen->iDiedInSlum += ((*puiSeen & TEST_HURT_SLUM) != 0) ? 1 : 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's gone has no home, work or place in the city, and nobody has work that somebody else has.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtGone(CCityBehaviour* pcPeople, STestHurts* psSeen)
{
	SPerson*	psPerson;
	uint16		uiWho;
	uint16		ui;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		psPerson = pcPeople->GetPerson(uiWho);
		if (pcPeople->GetCreature(uiWho)->uiLife < CLF_Leaving)
		{
			psSeen->iWrongHomes += (pcPeople->HasHome(uiWho) || (pcPeople->GetVisitors()->Find(uiWho) != NULL)) ? 0 : 1;
			continue;
		}
		psSeen->iWrongGone += (pcPeople->HasHome(uiWho) || (psPerson->uiPost != BEHAVIOUR_NONE) || (pcPeople->GetCouples()->GetPartner(uiWho) != BEHAVIOUR_NONE)) ? 1 : 0;
		if (pcPeople->IsGone(uiWho))
		{
			psSeen->iWrongGone += (pcPeople->GetWalkers()->IsWalking(uiWho) || !pcPeople->GetSteps()->IsFree(uiWho) || (GetPlaceStorey(pcPeople->GetPlace(uiWho)) != CITY_PLACE_INSIDE)) ? 1 : 0;
		}
	}
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		uiWho = pcPeople->GetWork()->Get(ui)->uiWho;
		psSeen->iWrongPosts += ((uiWho != BEHAVIOUR_NONE) && (pcPeople->GetPerson(uiWho)->uiPost != ui)) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that somebody had is somebody's who's there.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtHomes(CCityBehaviour* pcPeople, STestHurts* psSeen)
{
	CHouseholds*	pcHouseholds;
	SHousehold*		psHousehold;
	SOwnedVehicle*	psVehicle;
	SLift*			psLift;
	uint16			uiWho;
	size			ui;
	int32			iPeople;
	bool			bVisits;

	pcHouseholds = pcPeople->GetHouseholds();
	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		psHousehold = pcHouseholds->Get((uint16)ui);
		iPeople = 0;
		bVisits = (psHousehold->uiFirst != BEHAVIOUR_NONE) && (pcPeople->GetVisitors()->Find(psHousehold->uiFirst) != NULL);
		for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = pcHouseholds->GetNext(uiWho))
		{
			iPeople++;
			psSeen->iWrongHomes += (pcPeople->GetPerson(uiWho)->uiHousehold == ui) ? 0 : 1;
		}
		psSeen->iWrongHomes += ((iPeople == psHousehold->uiPeople) && (((iPeople > 0) && !bVisits) == (psHousehold->uiDwelling != BEHAVIOUR_NONE))) ? 0 : 1;
	}
	for (ui = 0; ui < pcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = pcPeople->GetVehicles()->Get((uint16)ui);
		psSeen->iWrongVehicles += ((psVehicle->uiOwnerKind == VO_Household) && (pcHouseholds->Get(psVehicle->uiOwner)->uiPeople == 0)) ? 1 : 0;
	}
	for (ui = 0; ui < pcPeople->GetGivenLifts()->NumLifts(); ui++)
	{
		psLift = pcPeople->GetGivenLifts()->GetLift(ui);
		psSeen->iWrongVehicles += (pcPeople->IsGone(psLift->uiWho) || pcPeople->IsGone(psLift->uiDriver)) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The next in turn who can go down.  Nobody young is hurt by anybody.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GoDownNext(CCityBehaviour* pcPeople, uint32* puiNext, uint8 uiBy)
{
	uint16	uiWho;
	int32	i;

	for (i = 0; i < 100; i++)
	{
		uiWho = (uint16)(*puiNext % pcPeople->NumWhos());
		*puiNext += TEST_HURT_APART;
		if (((uiBy < HB_Beaten) || (pcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown)) && pcPeople->GetHurt()->GoDown(uiWho, uiBy))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// In a slum block or the streets by it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInSlum(CCity* pcCity, SInt32Vec2 sCell)
{
	SLayoutBlock*	psBlock;
	size			ui;

	for (ui = 0; ui < pcCity->GetLayout()->GetBlocks()->NumElements(); ui++)
	{
		psBlock = pcCity->GetLayout()->GetBlocks()->Get(ui);
		if ((psBlock->eDistrict == CD_Slum) && (sCell.x >= psBlock->cRect.GetLeft() - TEST_HURT_STREET) && (sCell.x < psBlock->cRect.GetRight() + TEST_HURT_STREET) &&
			(sCell.y >= psBlock->cRect.GetTop() - TEST_HURT_STREET) && (sCell.y < psBlock->cRect.GetBottom() + TEST_HURT_STREET))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// After some days nearly all who were medics in the streets still are, as they live near enough.
//
//////////////////////////////////////////////////////////////////////////
static void TestMedics(CCityBehaviour* pcPeople)
{
	SPost*	psPost;
	uint16	ui;
	int32	iPosts;
	int32	iEmpty;

	iPosts = 0;
	iEmpty = 0;
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		if (psPost->uiTask == PTA_StandReady)
		{
			iPosts++;
			iEmpty += (psPost->uiWho == BEHAVIOUR_NONE) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iEmpty), " of ", IntToString(iPosts), " posts for medics in the streets are empty", NULL);
	AssertTrue(iPosts > 0);
	AssertTrue(iEmpty * 12 <= iPosts);
}


//////////////////////////////////////////////////////////////////////////
//
// Far more go down than ever do by themselves.  Nearly all those outside the slums are reached and healed, and whatever the others
// leave goes to somebody.  It can all be saved as it is.
//
//////////////////////////////////////////////////////////////////////////
static void TestHurts(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityFile				cFile;
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint8>	auiSeen;	//TEST_HURT_..., by person.
	CArrayTemplate<uint32>	auiDown;	//The tick they went down at, by person.
	STestHurts				sSeen;
	uint8					uiBy;
	uint32					uiNext;
	uint16					uiWho;
	int32					iMinute;
	int32					iWell;
	int64					iMoney;
	bool					bSlum;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, (uint16)(8 * 60), (size)TEST_HURT_PEOPLE, (size)TEST_HURT_VEHICLES, (uint16)TEST_HURT_THREADS);
	pcPeople = pSimulation->GetBehaviour();
	memset(&sSeen, 0, sizeof(STestHurts));
	InitFilled(&auiSeen, pcPeople->NumWhos(), (uint8)0);
	InitFilled(&auiDown, pcPeople->NumWhos(), (uint32)0);
	iMoney = CountMoney(pcPeople);
	uiNext = 11;
	for (iMinute = 0; iMinute < TEST_HURT_DOWN + TEST_HURT_AFTER; iMinute++)
	{
		if ((iMinute < TEST_HURT_DOWN) && (iMinute % TEST_HURT_EACH == 0))
		{
			uiBy = gauiHurtBy[iMinute / TEST_HURT_EACH % TEST_HURT_WAYS];
			uiWho = GoDownNext(pcPeople, &uiNext, uiBy);
			AssertTrue(uiWho != BEHAVIOUR_NONE);
			bSlum = IsInSlum(pcCity, GetPlaceCell(pcPeople->GetPlace(uiWho)));
			*auiSeen.Get(uiWho) = (uint8)(TEST_HURT_FELL | (bSlum ? TEST_HURT_SLUM : 0));
			*auiDown.Get(uiWho) = (uint32)pcPeople->GetTicks();
			sSeen.iFell++;
			sSeen.iInSlum += bSlum ? 1 : 0;
		}
		TickMinutes(&pSimulation, 1);
		LookAtHurts(pcPeople, &auiSeen, &auiDown, &sSeen);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (((*auiSeen.Get(uiWho) & TEST_HURT_HEALING) != 0) && (pcPeople->GetCreature(uiWho)->uiLife == CLF_Well))
			{
				*auiSeen.Get(uiWho) |= TEST_HURT_WELL;
			}
		}
		if (iMinute % 15 == 0)
		{
			LookAtGone(pcPeople, &sSeen);
			LookAtHomes(pcPeople, &sSeen);
		}
	}
	iWell = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iWell += ((*auiSeen.Get(uiWho) & TEST_HURT_WELL) != 0) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(sSeen.iFell), " went down, ", IntToString(sSeen.iInSlum), " of them in the slums; ", IntToString(sSeen.iReached), " were reached in ", IntToString(sSeen.iMinutes / Greater(sSeen.iReached, 1)), " minutes, ",
		IntToString(sSeen.iHealed), " got to be healed, ", IntToString(iWell), " got well, ", IntToString(sSeen.iDied), " died, ", IntToString(sSeen.iDiedInSlum), " of them in the slums; ", IntToString(sSeen.iCovered), " were covered", NULL);
	AssertInt(0, sSeen.iWrongHurt);
	AssertInt(0, sSeen.iWrongGone);
	AssertInt(0, sSeen.iWrongHomes);
	AssertInt(0, sSeen.iWrongPosts);
	AssertInt(0, sSeen.iWrongVehicles);
	AssertTrue((sSeen.iDied - sSeen.iDiedInSlum) * 10 <= sSeen.iFell - sSeen.iInSlum);
	AssertTrue(sSeen.iHealed * 10 >= (sSeen.iFell - sSeen.iDied) * 9);
	AssertInt(sSeen.iHealed, iWell);
	AssertTrue(CountMoney(pcPeople) == iMoney);
	TestMedics(pcPeople);

	AssertTrue(WriteCity(pcCity, pcPeople, TEST_HURT_FILE));
	cFile.Init();
	AssertTrue(cFile.Load(TEST_HURT_FILE));
	cFile.Kill();
	auiDown.Kill();
	auiSeen.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something of a kind is on the ground on somebody's storey, within a game cell of them.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBeside(CCityBehaviour* pcPeople, uint16 uiWho, uint16 uiProp)
{
	SPropShown*	psProp;
	SInt32Vec2	sCell;
	size		ui;

	sCell = GetPlaceCell(pcPeople->GetPlace(uiWho));
	for (ui = 0; ui < pcPeople->GetPeopleShown()->NumFallen(); ui++)
	{
		psProp = pcPeople->GetPeopleShown()->GetFallen(ui);
		if ((psProp->uiProp == uiProp) && (psProp->iStorey == GetPlaceStorey(pcPeople->GetPlace(uiWho))) && (GetCellsApart(sCell, SInt32Vec2(psProp->sPlace.x / TRAFFIC_CELL, psProp->sPlace.y / TRAFFIC_CELL)) <= 1))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's down lies there, in their blood if it's from a fall, with nobody standing on them.  Once they've died and been covered only the
// sheet's drawn.
//
//////////////////////////////////////////////////////////////////////////
static void TestShown(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SPersonShown			sShown;
	SHurt*					psHurt;
	uint32					uiNext;
	size					ui;
	int32					iMinute;
	int32					iLying;
	int32					iBlood;
	int32					iCovered;
	int32					iWrong;
	bool					bDown;
	bool					bBlood;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, (size)TEST_HURT_FEW);
	pcPeople = pSimulation->GetBehaviour();
	uiNext = 5;
	for (iMinute = 0; iMinute < TEST_HURT_AT_ONCE; iMinute++)
	{
		AssertTrue(GoDownNext(pcPeople, &uiNext, HB_Fall) != BEHAVIOUR_NONE);
	}
	pcPeople->GetHurt()->Get(0)->uiUntil -= MINUTES_IN_DAY;		//Nobody could be with them in time.
	iLying = 0;
	iBlood = 0;
	iCovered = 0;
	iWrong = 0;
	for (iMinute = 0; iMinute < TEST_HURT_SHOWN; iMinute++)
	{
		pcPeople->SetShown(SInt32Vec2(TEST_HURT_TOWN / 2, TEST_HURT_TOWN / 2), TEST_HURT_TOWN);
		TickMinutes(&pSimulation, 1);
		pcPeople->GetPeopleShown()->FindFallen();
		for (ui = 0; ui < pcPeople->GetHurt()->Num(); ui++)
		{
			psHurt = pcPeople->GetHurt()->Get(ui);
			if (((psHurt->uiState > HS_Kept) && (psHurt->uiState != HS_Dead)) || (pcPeople->GetGivenLifts()->GetCarrierOf(psHurt->uiWho) != BEHAVIOUR_NONE))
			{
				continue;
			}
			if (pcPeople->GetHurt()->IsCovered(psHurt->uiWho))
			{
				iCovered++;
				iWrong += (pcPeople->GetPeopleShown()->FindShown(psHurt->uiWho, &sShown) || !IsBeside(pcPeople, psHurt->uiWho, PR_CoveredBody)) ? 1 : 0;
				continue;
			}
			if (!pcPeople->GetPeopleShown()->FindShown(psHurt->uiWho, &sShown))
			{
				continue;		//Inside something that isn't seen into.
			}
			iLying++;
			bDown = ((psHurt->uiState == HS_Kept) || sShown.bOn) ? (sShown.ePose == PO_Lying) : ((sShown.ePose >= PO_FallingHit) && (sShown.ePose <= PO_Fallen));		//Turned over once they're kept, or on a bed.
			iWrong += (bDown && (sShown.eCarried == TH_None)) ? 0 : 1;
			bBlood = IsBeside(pcPeople, psHurt->uiWho, PR_BloodPatch) || IsBeside(pcPeople, psHurt->uiWho, PR_LongBloodPatch) || IsBeside(pcPeople, psHurt->uiWho, PR_BloodSpots);
			iBlood += (bBlood && (psHurt->uiBy == HB_Fall)) ? 1 : 0;
			iWrong += ((psHurt->uiHelper != BEHAVIOUR_NONE) && !pcPeople->IsGoing(psHurt->uiHelper) && (GetCellsApart(GetPlaceFine(pcPeople->GetPlace(psHurt->uiHelper)), GetPlaceFine(pcPeople->GetPlace(psHurt->uiWho))) == 0)) ? 1 : 0;
		}
	}
	gcLogger.Info2("Seen lying ", IntToString(iLying), " times, ", IntToString(iBlood), " of them in blood, and covered ", IntToString(iCovered), NULL);
	AssertTrue(iLying > 100);
	AssertTrue(iBlood * 10 >= iLying * 8);
	AssertTrue(iCovered > 0);
	AssertInt(0, iWrong);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's seen to go down is hit, kneels, is on their hands and lies there, in turn, facing one way throughout.
//
//////////////////////////////////////////////////////////////////////////
static void TestFalls(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SPersonShown			sShown;
	uint32					uiNext;
	uint16					uiWho;
	int32					iTick;
	int32					iPose;
	int32					iFell;
	int32					iWrong;
	int32					i;
	uint8					uiFacing;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, (size)TEST_HURT_FEW);
	pcPeople = pSimulation->GetBehaviour();
	pcPeople->SetShown(SInt32Vec2(TEST_HURT_TOWN / 2, TEST_HURT_TOWN / 2), TEST_HURT_TOWN);
	TickMinutes(&pSimulation, 1);
	uiNext = 5;
	iFell = 0;
	iWrong = 0;
	for (i = 0; (i < 100) && (iFell < TEST_HURT_FALLS); i++)
	{
		uiWho = GoDownNext(pcPeople, &uiNext, HB_Fall);
		AssertTrue(uiWho != BEHAVIOUR_NONE);
		if ((pcPeople->GetHurt()->FindFall(uiWho) == NULL) || !pcPeople->GetPeopleShown()->FindShown(uiWho, &sShown) || sShown.bOn)
		{
			continue;		//Nobody saw it, or they were by their bed and are on it.
		}
		iFell++;
		uiFacing = pcPeople->GetHurt()->FindFall(uiWho)->uiFacing;
		for (iTick = 0; iTick < 6 * TEST_HURT_PICTURE; iTick++)
		{
			iPose = PO_FallingHit + iTick / TEST_HURT_PICTURE;
			iPose = (iPose > PO_Fallen) ? PO_Fallen : iPose;
			iWrong += (pcPeople->GetPeopleShown()->FindShown(uiWho, &sShown) && (sShown.ePose == iPose) && (sShown.uiFacing == uiFacing)) ? 0 : 1;
			pSimulation->Tick();
		}
	}
	AssertInt(TEST_HURT_FALLS, iFell);
	AssertInt(0, iWrong);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityHurt(void)
{
	CCity		cCity;
	CFileUtil	cFileUtil;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	cFileUtil.RemoveDir(TEST_HURT_FOLDER);
	AssertTrue(cFileUtil.TouchDir(TEST_HURT_FOLDER));

	cCity.Init();
	MakeCity(&cCity, 5, 512, 512);		//Where there are ambulances enough for all of them: in some a third have to wait longer.
	TestHurts(&cCity);
	cCity.Kill();

	cCity.Init();
	MakeCity(&cCity, 7, TEST_HURT_TOWN, TEST_HURT_TOWN);
	TestShown(&cCity);
	TestFalls(&cCity);
	cCity.Kill();

	cFileUtil.RemoveDir(TEST_HURT_FOLDER);
	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
