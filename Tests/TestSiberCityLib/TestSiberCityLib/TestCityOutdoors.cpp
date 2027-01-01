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


#define OUTDOORS_PEOPLE		2000
#define OUTDOORS_MINUTES	(24 * 60)	//From noon, so with an afternoon and a morning in it.
#define OUTDOORS_REACH		(5 * WALK_UNITS)
#define OUTDOORS_DARK		(19 * 60)
#define OUTDOORS_LIGHT		(6 * 60)
#define OUTDOORS_PLAY_FROM	(9 * 60)
#define OUTDOORS_PLAY_UNTIL	(18 * 60 + 31)
#define OUTDOORS_PLAY_AGE	6


//////////////////////////////////////////////////////////////////////////
//
// Benches in yards, parks and streets are places to sit, two on most, that can be walked up to from the front.  Vending machines are
// places to stand and eat, and the slum has taps to wash at and toilets.
//
//////////////////////////////////////////////////////////////////////////
static void TestBenches(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityHomes*				pcHomes;
	CFootPaths*				pcPaths;
	SHomeArea*				psArea;
	SRoomSpot*				psSpot;
	SInt32Vec2				sFine;
	SInt32Vec2				sCell;
	SInt32Vec2				sStep;
	uint32					uiSpot;
	int32					iInYards;
	int32					iInStreets;
	int32					iMachines;
	int32					iPhones;
	int32					iTaps;
	int32					iToilets;
	int32					iCutOff;
	int32					iFar;
	int32					iBehind;
	int32					iOfferless;
	int32					iX;
	int32					iY;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, 10);
	pcHomes = pSimulation->GetHomes();
	pcPaths = pSimulation->GetPaths();
	psArea = pcHomes->GetArea(pcHomes->GetOutdoors());
	AssertInt(HA_Outdoors, psArea->uiArea);
	AssertInt((int32)pcHomes->NumAreas() - 1, pcHomes->GetOutdoors());
	iInYards = 0;
	iInStreets = 0;
	iMachines = 0;
	iPhones = 0;
	iTaps = 0;
	iToilets = 0;
	iCutOff = 0;
	iFar = 0;
	iBehind = 0;
	iOfferless = 0;
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		psSpot = pcHomes->GetSpot(uiSpot);
		sFine = GetPlaceFine(psSpot->sPlace);
		sCell = GetPlaceCell(psSpot->sPlace);
		if (GetPlaceStorey(psSpot->sPlace) > 0)
		{
			continue;	//A garden on a roof: TestCityPastimes.
		}
		iCutOff += pcPaths->GetRoom()->CanStand(sFine) ? 0 : 1;
		if (psSpot->uiAt == PAT_Phone)
		{
			iPhones++;
			continue;
		}
		if (psSpot->uiAt == PAT_Bins)
		{
			continue;	//TestCityBins.
		}
		iOfferless += ((psSpot->uiOffer != ITEM_NONE) && (pcHomes->GetSpotOfOffer(psSpot->uiOffer) == uiSpot)) ? 0 : 1;
		if (psSpot->bAtTable || (psSpot->uiTask == PTA_PlayOn) || (psSpot->uiTask == PTA_Garden))
		{
			continue;	//TestPicnicTables, and TestCityPastimes.
		}
		if (psSpot->uiTask == PTA_EatFromMachine)
		{
			iMachines++;
			continue;
		}
		if ((psSpot->uiTask == PTA_WashDressed) || (psSpot->uiTask == PTA_Toilet))
		{
			iTaps += (psSpot->uiTask == PTA_WashDressed) ? 1 : 0;
			iToilets += (psSpot->uiTask == PTA_Toilet) ? 1 : 0;
			continue;
		}
		iInYards += pcPaths->IsYard(sCell.x, sCell.y) ? 1 : 0;
		iInStreets += pcPaths->IsYard(sCell.x, sCell.y) ? 0 : 1;
		iX = sFine.x * WALK_UNITS + WALK_UNITS / 2 - psSpot->sBody.x;
		iY = sFine.y * WALK_UNITS + WALK_UNITS / 2 - psSpot->sBody.y;
		iFar += (abs(iX) + abs(iY) > OUTDOORS_REACH) ? 1 : 0;
		sStep = GetSideStep((ECitySide)psSpot->uiBodyFacing);
		iBehind += (iX * sStep.x + iY * sStep.y > 0) ? 0 : 1;
	}
	gcLogger.Info2(IntToString(iInYards), " places to sit in yards and parks and ", IntToString(iInStreets), " in the streets, and ", IntToString(iMachines), " vending machines", NULL);
	AssertTrue(iInYards > 100);
	AssertTrue(iInStreets > 10);
	AssertTrue(iMachines > 10);
	AssertTrue((iTaps > 0) && (iToilets > 0));
	AssertTrue(iPhones > 5);
	AssertInt(0, iCutOff);
	AssertInt(0, iFar);
	AssertInt(0, iBehind);
	AssertInt(0, iOfferless);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A picnic table has seats on both its sides.  Whoever's on one looks over the table at the other side, and got on to it from behind.
//
//////////////////////////////////////////////////////////////////////////
static void TestPicnicTables(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityHomes*				pcHomes;
	SHomeArea*				psArea;
	SRoomSpot*				psSpot;
	SRoomSpot*				psOther;
	SInt32Vec2				sFine;
	SInt32Vec2				sStep;
	uint32					uiSpot;
	uint32					uiOther;
	int32					iSeats;
	int32					iAcross;	//With somebody else's seat over the table from them.
	int32					iWrong;
	int32					iX;
	int32					iY;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, 10);
	pcHomes = pSimulation->GetHomes();
	psArea = pcHomes->GetArea(pcHomes->GetOutdoors());
	iSeats = 0;
	iAcross = 0;
	iWrong = 0;
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		psSpot = pcHomes->GetSpot(uiSpot);
		if (psSpot->uiProp != PR_PicnicTable)
		{
			iWrong += (psSpot->bAtTable && (psSpot->uiProp != PR_ChessTable) && (psSpot->uiProp != PR_BarrelTable)) ? 1 : 0;		//TestCityPastimes, TestCitySeats.
			continue;
		}
		iSeats++;
		sFine = GetPlaceFine(psSpot->sPlace);
		sStep = GetSideStep((ECitySide)psSpot->uiBodyFacing);
		iWrong += ((psSpot->uiTask == PTA_SitOutside) && (psSpot->uiUse == SU_Sit) && psSpot->bAtTable && (psSpot->uiFacing == psSpot->uiBodyFacing)) ? 0 : 1;
		iWrong += ((sFine.x * WALK_UNITS + WALK_UNITS / 2 - psSpot->sBody.x) * sStep.x + (sFine.y * WALK_UNITS + WALK_UNITS / 2 - psSpot->sBody.y) * sStep.y < 0) ? 0 : 1;
		for (uiOther = psArea->uiFirstSpot; uiOther < psArea->uiFirstSpot + psArea->uiSpots; uiOther++)
		{
			psOther = pcHomes->GetSpot(uiOther);
			iX = psOther->sBody.x - psSpot->sBody.x;
			iY = psOther->sBody.y - psSpot->sBody.y;
			if ((psOther->uiProp == PR_PicnicTable) && (psOther->uiBodyFacing == GetOppositeSide((ECitySide)psSpot->uiBodyFacing)) && (abs(iX * sStep.y) + abs(iY * sStep.x) == 0) && (iX * sStep.x + iY * sStep.y > 4 * WALK_UNITS) && (iX * sStep.x + iY * sStep.y < 6 * WALK_UNITS))
			{
				iAcross++;
			}
		}
	}
	gcLogger.Info2(IntToString(iSeats), " seats at picnic tables, ", IntToString(iAcross), " with another across from them", NULL);
	AssertTrue(iSeats >= 8);
	AssertTrue(iAcross * 4 > iSeats * 3);		//A side that's against something has none.
	AssertInt(0, iWrong);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Over a day people sit on benches, and are seen to, and go for strolls, some with somebody, and none of them in what they wear at home or in
// bed.  Children play in the yards by daylight.  Nobody timid sets out once it's dark.
//
//////////////////////////////////////////////////////////////////////////
static void TestOut(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CStepQueue*				pcSteps;
	const STaskStep*		psStep;
	SDoing*					psDoing;
	SRoomSpot*				psSpot;
	CArrayTemplate<uint16>	auiTask;	//By person, a minute ago.
	SPersonShown			sShown;
	SInt32Vec2				sCell;
	uint16					uiWho;
	uint16					uiTask;
	uint16					uiMinute;
	int32					iMinute;
	int32					iSat;
	int32					iSatWrong;
	int32					iCafe;		//Of those who sat, at a table under an umbrella.
	int32					iChairs;	//Places at those.
	uint32					uiSpot;
	int32					iStrolls;
	int32					iAlong;
	int32					iThere;
	int32					iTimid;
	int32					iUndressed;
	int32					iDressed;
	int32					iPlays;
	int32					iPlaying;
	int32					iPlayWrong;
	int32					iPlayAside;		//A step out of the yard, as somebody else was too near.
	bool					bNew;
	bool					bDoes;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, OUTDOORS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcSteps = pcPeople->GetSteps();
	InitFilled(&auiTask, pcPeople->NumWhos(), (uint16)BEHAVIOUR_NONE);
	iSat = 0;
	iSatWrong = 0;
	iCafe = 0;
	iStrolls = 0;
	iAlong = 0;
	iThere = 0;
	iTimid = 0;
	iUndressed = 0;
	iDressed = 0;
	iPlays = 0;
	iPlaying = 0;
	iPlayWrong = 0;
	iPlayAside = 0;
	for (iMinute = 0; iMinute < OUTDOORS_MINUTES; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		uiMinute = pcPeople->GetMinuteOfDay();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psDoing = pcSteps->Get(uiWho);
			uiTask = psDoing->sWant.uiTask;
			bNew = uiTask != *auiTask.Get(uiWho);
			*auiTask.Get(uiWho) = uiTask;
			iDressed += (bNew && (uiTask == PTA_DressForStreet)) ? 1 : 0;
			if ((uiTask != PTA_SitOutside) && (uiTask != PTA_Stroll) && (uiTask != PTA_PlayOutside))
			{
				continue;
			}
			if (bNew && ((uiMinute > OUTDOORS_DARK) || (uiMinute < OUTDOORS_LIGHT)) && (GetScaleSide(pcPeople->GetCreature(uiWho)->uiScales, CSC_Bold) == SS_Second) && (psDoing->sWant.sReason.uiLevel != BL_Tie))
			{
				iTimid++;
			}
			psStep = pcSteps->GetStep(uiWho);
			bDoes = (psStep != NULL) && (psStep->uiAct == TA_Do) && !pcPeople->GetWalkers()->IsWalking(uiWho);
			sCell = GetPlaceCell(pcPeople->GetPlace(uiWho));
			iUndressed += ((uiTask != PTA_PlayOutside) && !IsDressForOut(pcPeople->GetPerson(uiWho)->uiDress)) ? 1 : 0;
			if (uiTask == PTA_SitOutside)
			{
				psSpot = pSimulation->GetHomes()->GetSpot(pSimulation->GetHomes()->GetSpotOfOffer(psDoing->sWant.uiOffer));
				if (bDoes && psSpot->sPlace.Is(pcPeople->GetPlace(uiWho)) && !pcPeople->GetTalks()->IsTalking(uiWho) && pcPeople->GetPeopleShown()->FindShown(uiWho, &sShown) && sShown.bOn)
				{
					iSat++;
					iCafe += (psSpot->uiProp == PR_CafeUmbrella) ? 1 : 0;
					iSatWrong += ((sShown.sPlace.x == psSpot->sBody.x) && (sShown.sPlace.y == psSpot->sBody.y) && (sShown.uiFacing == psSpot->uiBodyFacing)) ? 0 : 1;
				}
			}
			else if (uiTask == PTA_Stroll)
			{
				iStrolls += bNew ? 1 : 0;
				iAlong += (bNew && (psDoing->sWant.sReason.uiLevel == BL_Tie)) ? 1 : 0;
				iThere += bDoes ? 1 : 0;
			}
			else
			{
				iPlays += bNew ? 1 : 0;
				iPlaying += bDoes ? 1 : 0;
				iPlayAside += (bDoes && !pSimulation->GetPaths()->IsYard(sCell.x, sCell.y)) ? 1 : 0;
				iPlayWrong += (bNew && ((uiMinute < OUTDOORS_PLAY_FROM) || (uiMinute > OUTDOORS_PLAY_UNTIL))) ? 1 : 0;
				iPlayWrong += ((pcPeople->GetCreature(uiWho)->uiAge == CAG_Child) && (pcPeople->GetYears(uiWho) >= OUTDOORS_PLAY_AGE)) ? 0 : 1;
			}
		}
	}
	gcLogger.Info2(IntToString(iSat), " minutes sitting, ", IntToString(iCafe), " of them at a cafe's table and ", IntToString(iSatWrong), " of them out of place.  ", IntToString(iStrolls), " strolls, ", IntToString(iAlong), " of them with somebody, and ", IntToString(iTimid), " set out timid in the dark.  ", IntToString(iDressed), " dressed to go out, and ", IntToString(iUndressed), " minutes were undressed", NULL);
	gcLogger.Info2("Children went out to play ", IntToString(iPlays), " times for ", IntToString(iPlaying), " minutes, ", IntToString(iPlayAside), " of them a step out of the yard, and ", IntToString(iPlayWrong), " that shouldn't be", NULL);
	AssertTrue(iSat > 600);
	AssertInt(0, iSatWrong);
	iChairs = 0;
	for (uiSpot = 0; uiSpot < pSimulation->GetHomes()->NumSpots(); uiSpot++)
	{
		psSpot = pSimulation->GetHomes()->GetSpot(uiSpot);
		if (psSpot->uiProp == PR_CafeUmbrella)
		{
			iChairs++;
			AssertInt(PTA_SitOutside, psSpot->uiTask);
		}
	}
	gcLogger.Info2(IntToString(iChairs), " places at cafes' tables", NULL);
	AssertTrue(iChairs > 0);
	AssertTrue(iStrolls > 100);
	AssertInt(0, iUndressed);
	AssertTrue(iAlong > 0);
	AssertTrue(iThere > 300);
	AssertInt(0, iTimid);
	AssertTrue(iPlays > 5);
	AssertTrue(iPlaying > 30);
	AssertInt(0, iPlayWrong);
	AssertTrue(iPlayAside * 20 < iPlaying);
	auiTask.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityOutdoors(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 5, 192, 160);
	TestBenches(&cCity);
	TestPicnicTables(&cCity);
	TestOut(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

