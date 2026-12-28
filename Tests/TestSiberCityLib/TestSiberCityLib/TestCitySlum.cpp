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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/Props.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"


#define SLUM_STOREYS_MOST	5
#define SLUM_LOT_WIDEST		7		//Game cells.
#define SLUM_PEOPLE			600
#define SLUM_BEDS_TOILET	40		//At most, for each toilet.


//What was counted in a city's slums and out of them.
struct STestSlum
{
	int32	iBlocks;
	int32	iStacks;
	int32	iBeds;
	int32	iAllBeds;
	int32	iTaps;
	int32	iToilets;
	int32	iStalls;
	int32	iWrong;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsInSlum(CCityMaker* pcMaker, size uiLot)
{
	SLayoutLot*	psLot;

	psLot = pcMaker->mcLayout.GetLots()->Get(uiLot);
	return pcMaker->mcLayout.GetBlocks()->Get(psLot->uiBlock)->eDistrict == CD_Slum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void CountSlumProps(CCityMaker* pcMaker, STestSlum* psDest)
{
	SCityProp*	psProp;
	size		uiProps;
	uint16		uiLot;
	int32		x;
	int32		y;

	for (y = 0; y < pcMaker->mcLayout.GetDepth(); y++)
	{
		for (x = 0; x < pcMaker->mcLayout.GetWidth(); x++)
		{
			uiLot = pcMaker->mcLayout.GetCell(x, y)->uiLot;
			for (uiProps = pcMaker->mcGrid.GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				if ((psProp->uiProp == PR_AlleyTap) || (psProp->uiProp == PR_AlleyToilet))
				{
					psDest->iTaps += (psProp->uiProp == PR_AlleyTap) ? 1 : 0;
					psDest->iToilets += (psProp->uiProp == PR_AlleyToilet) ? 1 : 0;
					psDest->iWrong += ((uiLot != CITY_NONE) && IsInSlum(pcMaker, uiLot)) ? 0 : 1;
				}
				psProp++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Stacks are only in the slum and there's nothing else to live in there.  They're small and low, by a road or an alley, and every home in
// one is free and has no lock.
//
//////////////////////////////////////////////////////////////////////////
static void CountSlum(uint32 uiSeed, int32 iSize, STestSlum* psDest)
{
	CCityMaker		cMaker;
	SLayoutLot*		psLot;
	SCityHome*		psHome;
	size			ui;

	memset(psDest, 0, sizeof(STestSlum));
	cMaker.Init();
	cMaker.Make(uiSeed, iSize, iSize);
	for (ui = 0; ui < cMaker.mcLayout.GetBlocks()->NumElements(); ui++)
	{
		psDest->iBlocks += (cMaker.mcLayout.GetBlocks()->Get(ui)->eDistrict == CD_Slum) ? 1 : 0;
	}
	for (ui = 0; ui < cMaker.mcLayout.GetLots()->NumElements(); ui++)
	{
		psLot = cMaker.mcLayout.GetLots()->Get(ui);
		psDest->iWrong += ((psLot->eUse == LU_Stack) && !IsInSlum(&cMaker, ui)) ? 1 : 0;
		psDest->iWrong += (IsInSlum(&cMaker, ui) && (psLot->eUse != LU_Stack) && (psLot->eUse != LU_Yard)) ? 1 : 0;
		if (psLot->eUse == LU_Stack)
		{
			psDest->iStacks++;
			psDest->iWrong += ((psLot->iStoreys >= 2) && (psLot->iStoreys <= SLUM_STOREYS_MOST)) ? 0 : 1;
			psDest->iWrong += (Greater(psLot->cRect.GetWidth(), psLot->cRect.GetHeight()) <= SLUM_LOT_WIDEST) ? 0 : 1;
			psDest->iWrong += (psLot->eFrontRoad <= CG_Alley) ? 0 : 1;
		}
	}
	for (ui = 0; ui < cMaker.mcRooms.NumHomes(); ui++)
	{
		psHome = cMaker.mcRooms.GetHome(ui);
		psDest->iAllBeds += psHome->uiBeds;
		if (cMaker.mcLayout.GetLots()->Get(psHome->uiLot)->eUse == LU_Stack)
		{
			psDest->iBeds += psHome->uiBeds;
			psDest->iWrong += ((psHome->uiBeds > 0) && (psHome->uiKind != HK_Shack)) ? 1 : 0;
		}
	}
	CountSlumProps(&cMaker, psDest);
	cMaker.Kill();
	gcLogger.Info2("City ", IntToString((int32)uiSeed), ": ", IntToString(psDest->iBlocks), " slums of ", IntToString(psDest->iStacks), " stacks with ", IntToString(psDest->iBeds), " of ", IntToString(psDest->iAllBeds), " beds, ",
		IntToString(psDest->iTaps), " taps and ", IntToString(psDest->iToilets), " toilets", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Every city has one, and a big one has two.  About one bed in ten of them all is there.
//
//////////////////////////////////////////////////////////////////////////
static void TestSlumPlaces(void)
{
	STestSlum	sSlum;
	uint32		uiSeed;
	int32		iBeds;
	int32		iAllBeds;

	iBeds = 0;
	iAllBeds = 0;
	for (uiSeed = 1; uiSeed <= 4; uiSeed++)
	{
		CountSlum(uiSeed, 256, &sSlum);
		AssertInt(1, sSlum.iBlocks);
		AssertInt(0, sSlum.iWrong);
		AssertTrue(sSlum.iTaps > 0);
		AssertTrue(sSlum.iToilets * SLUM_BEDS_TOILET > sSlum.iBeds);
	}
	for (uiSeed = 3; uiSeed <= 4; uiSeed++)
	{
		CountSlum(uiSeed, 448, &sSlum);
		AssertInt(2, sSlum.iBlocks);
		AssertInt(0, sSlum.iWrong);
		AssertTrue(sSlum.iToilets * SLUM_BEDS_TOILET > sSlum.iBeds);
		iBeds += sSlum.iBeds;
		iAllBeds += sSlum.iAllBeds;
	}
	AssertTrue(iBeds * 100 > iAllBeds * 6);
	AssertTrue(iBeds * 100 < iAllBeds * 15);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever lives there goes to the toilets and washes at the taps that everybody shares, and few are ever badly in need of one.  They pay no
// rent.
//
//////////////////////////////////////////////////////////////////////////
static void TestSlumLife(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityMaker				cMaker;
	SHomeArea*				psArea;
	SDoing*					psDoing;
	uint16					uiWho;
	int32					iMinute;
	int32					iThere;
	int32					iBadly;
	int32					iToilet;
	int32					iTap;
	int32					iRent;
	bool					bOut;

	cMaker.Init();
	cMaker.Make(4, 192, 160);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 6 * 60, (size)SLUM_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	iThere = 0;
	iBadly = 0;
	iToilet = 0;
	iTap = 0;
	iRent = 0;
	for (iMinute = 0; iMinute < 18 * 60; iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psArea = (pcPeople->GetHouseholdOf(uiWho)->uiDwelling != BEHAVIOUR_NONE) ? pcPeople->GetParts()->pcHomes->GetArea(pcPeople->GetHouseholdOf(uiWho)->uiDwelling) : NULL;
			if ((psArea == NULL) || (cMaker.mcLayout.GetLots()->Get(psArea->uiLot)->eUse != LU_Stack))
			{
				continue;
			}
			iThere++;
			iBadly += (pcPeople->GetCreature(uiWho)->auiLevels[CN_Toilet] == 0) ? 1 : 0;
			iRent += (iMinute == 0) ? pcPeople->GetHouseholds()->GetDwelling(pcPeople->GetHouseholdOf(uiWho)->uiDwelling)->uiRent : 0;
			psDoing = pcPeople->GetSteps()->Get(uiWho);
			bOut = (psDoing->sWant.uiOffer != ITEM_NONE) && (pcPeople->GetOffers()->Get(psDoing->sWant.uiOffer)->uiArea == pcPeople->GetParts()->pcHomes->GetOutdoors());
			iToilet += (bOut && (psDoing->sWant.uiTask == PTA_Toilet)) ? 1 : 0;
			iTap += (bOut && (psDoing->sWant.uiTask == PTA_WashDressed)) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iThere / iMinute), " people live in the slum.  They were at its toilets or on the way for ", IntToString(iToilet), " minutes and at its taps for ", IntToString(iTap), ", and in bad need for ", IntToString(iBadly), NULL);
	AssertTrue(iThere > 40 * iMinute);
	AssertTrue(iToilet > 100);
	AssertTrue(iTap > 20);
	AssertTrue(iBadly * 10 < iThere);
	AssertInt(0, iRent);
	pSimulation = NULL;
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCitySlum(void)
{
	BeginTests();
	ObjectsInit();

	TestSlumPlaces();
	TestSlumLife();

	ObjectsKill(false);
	TestStatistics();
}

