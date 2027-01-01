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
#include <string.h>
#include "SiberCityLib/CityPlanner.h"
#include "SiberCityLib/CityTraffic.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_PLANNER_SEEDS	12
#define TEST_REST_LEAST		28		//Game cells: what a slum leaves of the block that it's an end of.


//////////////////////////////////////////////////////////////////////////
//
// How many cells of road can be reached from the first without crossing
// anything but road.
//
//////////////////////////////////////////////////////////////////////////
int32 CountJoinedRoad(CCityLayout* pcLayout)
{
	CArrayTemplate<SInt32Vec2>	asWaiting;
	CArrayTemplate<uint8>		auiSeen;
	SInt32Vec2					sCell;
	SInt32Vec2					sNext;
	SInt32Vec2					sStep;
	uint8*						puiSeen;
	int32						iSide;
	int32						iCount;
	int32						i;

	asWaiting.Init();
	InitFilled(&auiSeen, (size)pcLayout->GetWidth() * pcLayout->GetDepth(), (uint8)0);

	for (i = 0; pcLayout->GetGround(i % pcLayout->GetWidth(), i / pcLayout->GetWidth()) == CG_Lot; i++);
	sCell.Init(i % pcLayout->GetWidth(), i / pcLayout->GetWidth());
	*auiSeen.Get(i) = 1;
	asWaiting.Push(&sCell);
	iCount = 0;
	while (asWaiting.Pop(&sCell))
	{
		iCount++;
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			sNext.Init(sCell.x + sStep.x, sCell.y + sStep.y);
			if (pcLayout->GetGround(sNext.x, sNext.y) < CG_Lot)
			{
				puiSeen = auiSeen.Get((size)sNext.y * pcLayout->GetWidth() + sNext.x);
				if (*puiSeen == 0)
				{
					*puiSeen = 1;
					asWaiting.Push(&sNext);
				}
			}
		}
	}
	auiSeen.Kill();
	asWaiting.Kill();
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityPlannerSameSeed(void)
{
	CCityLayout		cFirst;
	CCityLayout		cSecond;
	CCityLayout		cOther;
	size			uiSize;

	PlanTestCity(&cFirst, 3);
	PlanTestCity(&cSecond, 3);
	PlanTestCity(&cOther, 4);

	uiSize = (size)cFirst.GetWidth() * cFirst.GetDepth() * sizeof(SLayoutCell);
	AssertInt(0, memcmp(cFirst.GetCell(0, 0), cSecond.GetCell(0, 0), uiSize));
	AssertTrue(memcmp(cFirst.GetCell(0, 0), cOther.GetCell(0, 0), uiSize) != 0);
	AssertSize(cFirst.GetLots()->NumElements(), cSecond.GetLots()->NumElements());

	cOther.Kill();
	cSecond.Kill();
	cFirst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each kind of block and road is within its limits, but for a slum and what's left of the block that it's an end of, and all of the road
// is joined up.
//
//////////////////////////////////////////////////////////////////////////
void TestCityPlannerRoads(void)
{
	CCityLayout		cLayout;
	SCityLimits		sLimits;
	SLayoutBlock*	psBlock;
	SLayoutRoad*	psRoad;
	uint32			uiSeed;
	size			ui;
	int32			iRoadCells;
	int32			iAcross;
	int32			iSlums;
	int32			iShort;
	int32			iForBuses;
	int32			i;

	InitCityLimits(&sLimits);
	for (uiSeed = 0; uiSeed < TEST_PLANNER_SEEDS; uiSeed++)
	{
		PlanTestCity(&cLayout, uiSeed);
		iSlums = 0;
		iShort = 0;
		iForBuses = 0;
		for (ui = 0; ui < cLayout.GetBlocks()->NumElements(); ui++)
		{
			psBlock = cLayout.GetBlocks()->Get(ui);
			if (psBlock->eLine != LK_None)
			{
				continue;
			}
			AssertTrue((psBlock->cRect.GetWidth() <= sLimits.iBlockMax) && (psBlock->cRect.GetHeight() <= sLimits.iBlockMax));
			if (psBlock->eDistrict == CD_Slum)
			{
				iSlums++;
				continue;
			}
			iAcross = Lesser(psBlock->cRect.GetWidth(), psBlock->cRect.GetHeight());
			AssertTrue(iAcross >= TEST_REST_LEAST);
			iShort += (iAcross < sLimits.iBlockMin - 12) ? 1 : 0;
			iForBuses += ((iAcross >= sLimits.iBlockMin - 12) && (iAcross < sLimits.iBlockMin - 6)) ? 1 : 0;
		}
		AssertTrue((iSlums >= 1) && (iSlums <= 2));
		AssertTrue(iShort <= iSlums + 1);		//What a slum leaves, and in one city of twenty a block beside that.
		AssertTrue(iForBuses <= 3);				//Beside a street that's moved so that a bus has room before the next.
		for (ui = 0; ui < cLayout.GetRoads()->NumElements(); ui++)
		{
			psRoad = cLayout.GetRoads()->Get(ui);
			iAcross = psRoad->bAlongX ? psRoad->cRect.GetHeight() : psRoad->cRect.GetWidth();
			AssertTrue((iAcross == gasRoadKinds[psRoad->eKind].iWidth) || ((psRoad->eKind == CG_Alley) && (iAcross == 3)) || (psRoad->bArcade && (GetEnd(&psRoad->cRect, psRoad->bAlongX) - GetStart(&psRoad->cRect, psRoad->bAlongX) == 3)));		//The last is the paving by the canal where it comes in under a road to the docks.
			AssertBool(false, psRoad->bArcade && (psRoad->eKind != CG_Alley));
		}

		iRoadCells = 0;
		for (i = 0; i < cLayout.GetWidth() * cLayout.GetDepth(); i++)
		{
			iRoadCells += (cLayout.GetGround(i % cLayout.GetWidth(), i / cLayout.GetWidth()) != CG_Lot) ? 1 : 0;
		}
		AssertInt(iRoadCells, CountJoinedRoad(&cLayout));
		cLayout.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two streets that meet a road from opposite sides do it in line or some
// way apart: never overlapping, seldom near, and never with less room than
// a bus needs between their junctions.
//
//////////////////////////////////////////////////////////////////////////
void TestCityPlannerStreetsMeetInLine(void)
{
	CCityLayout		cLayout;
	SLayoutRoad*	psFirst;
	SLayoutRoad*	psSecond;
	uint32			uiSeed;
	size			ui;
	size			uj;
	int32			iGap;
	int32			iApart;
	int32			iMeetings;
	int32			iStaggered;
	int32			iOverlapping;
	int32			iNoBus;

	iMeetings = 0;
	iStaggered = 0;
	iOverlapping = 0;
	iNoBus = 0;
	for (uiSeed = 0; uiSeed < TEST_PLANNER_SEEDS; uiSeed++)
	{
		PlanTestCity(&cLayout, uiSeed);
		for (ui = 0; ui < cLayout.GetRoads()->NumElements(); ui++)
		{
			for (uj = 0; uj < cLayout.GetRoads()->NumElements(); uj++)
			{
				psFirst = cLayout.GetRoads()->Get(ui);
				psSecond = cLayout.GetRoads()->Get(uj);
				if ((psFirst->eKind != CG_Street) || (psSecond->eKind != CG_Street) || (psFirst->bAlongX != psSecond->bAlongX))
				{
					continue;
				}
				iGap = psFirst->bAlongX ? (psSecond->cRect.GetLeft() - psFirst->cRect.GetRight()) : (psSecond->cRect.GetTop() - psFirst->cRect.GetBottom());
				iApart = psFirst->bAlongX ? (psSecond->cRect.GetTop() - psFirst->cRect.GetTop()) : (psSecond->cRect.GetLeft() - psFirst->cRect.GetLeft());
				iApart = (iApart < 0) ? -iApart : iApart;
				if (((iGap == gasRoadKinds[CG_Street].iWidth) || (iGap == gasRoadKinds[CG_Arterial].iWidth)) && (iApart < 16))
				{
					iMeetings++;
					iStaggered += (iApart != 0) ? 1 : 0;
					iOverlapping += ((iApart != 0) && (iApart <= gasRoadKinds[CG_Street].iWidth)) ? 1 : 0;
					iNoBus += ((iApart > gasRoadKinds[CG_Street].iWidth) && ((iApart - gasRoadKinds[CG_Street].iWidth) * TRAFFIC_CELL < gasVehicleKinds[VK_Bus].iLength + TRAFFIC_CELL)) ? 1 : 0;
				}
			}
		}
		cLayout.Kill();
	}
	AssertTrue(iMeetings > 0);
	AssertInt(0, iNoBus);			//It'd wait for ever, and so would the others that give way to it.
	AssertInt(0, iOverlapping);		//Their junctions would be one over the other, and vehicles would be let into both.
	AssertTrue(iStaggered * 10 < iMeetings);
}


//////////////////////////////////////////////////////////////////////////
//
// The lots cover all the ground that isn't road and none's on another, each
// is big enough and each but a yard has a road at its front.
//
//////////////////////////////////////////////////////////////////////////
void TestCityPlannerLots(void)
{
	CCityLayout		cLayout;
	SLayoutLot*		psLot;
	uint32			uiSeed;
	size			ui;
	int32			i;
	int32			iWithout;
	int32			iSmall;
	int32			iLeast;
	int32			iUncovered;
	int32			iShared;
	int32			x;
	int32			y;
	SLayoutCell*	psCell;

	for (uiSeed = 0; uiSeed < TEST_PLANNER_SEEDS; uiSeed++)
	{
		PlanTestCity(&cLayout, uiSeed);
		iWithout = 0;
		iSmall = 0;
		iUncovered = 0;
		iShared = 0;
		for (ui = 0; ui < cLayout.GetLots()->NumElements(); ui++)
		{
			psLot = cLayout.GetLots()->Get(ui);
			for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
			{
				for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
				{
					iShared += (cLayout.GetCell(x, y)->uiLot == ui) ? 0 : 1;
				}
			}
			if (IsLineUse(psLot->eUse) && (psLot->eUse != LU_Arch))
			{
				continue;
			}
			iWithout += (psLot->eFrontRoad == CG_Max) ? 1 : 0;
			iLeast = (psLot->eUse == LU_Yard) ? 3 : ((psLot->eUse == LU_Arch) ? 4 : 10);
			if (cLayout.GetDistrictOf(psLot) == CD_Slum)
			{
				iLeast = (psLot->eUse == LU_Yard) ? 1 : 5;
			}
			iSmall += ((psLot->cRect.GetWidth() < iLeast) || (psLot->cRect.GetHeight() < iLeast)) ? 1 : 0;
			iWithout -= ((psLot->eUse == LU_Yard) && (psLot->eFrontRoad == CG_Max)) ? 1 : 0;
		}
		for (i = 0; i < cLayout.GetWidth() * cLayout.GetDepth(); i++)
		{
			psCell = cLayout.GetCell(i % cLayout.GetWidth(), i / cLayout.GetWidth());
			iUncovered += ((psCell->uiGround == CG_Lot) == (psCell->uiLot == CITY_NONE)) ? 1 : 0;
		}
		AssertInt(0, iWithout);
		AssertInt(0, iSmall);
		AssertInt(0, iUncovered);
		AssertInt(0, iShared);
		cLayout.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There are one to three areas of industry, or more where a slum has come between them, what's dense is at the back and
// what's light at the front, only a few buildings are tall, and most of the
// ground people use can be seen.
//
//////////////////////////////////////////////////////////////////////////
void TestCityPlannerDistricts(void)
{
	CCityLayout			cLayout;
	SLayoutBlock*		psBlock;
	SLayoutLot*			psLot;
	int32				aiDistricts[CD_Max];
	int32				aiDepths[CD_Max];
	int32				aiBlocks[CD_Max];
	int32				aiUses[LU_Max];
	uint32				uiSeed;
	size				ui;
	int32				i;
	int32				iTall;
	int32				iTallDepth;
	int32				iSeen;

	memset(aiDepths, 0, sizeof(aiDepths));
	memset(aiBlocks, 0, sizeof(aiBlocks));
	iSeen = 0;
	for (uiSeed = 0; uiSeed < TEST_PLANNER_SEEDS; uiSeed++)
	{
		PlanTestCity(&cLayout, uiSeed);
		memset(aiDistricts, 0, sizeof(aiDistricts));
		memset(aiUses, 0, sizeof(aiUses));
		for (ui = 0; ui < cLayout.GetDistricts()->NumElements(); ui++)
		{
			aiDistricts[cLayout.GetDistricts()->Get(ui)->eKind]++;
			AssertTrue(cLayout.GetDistricts()->Get(ui)->iLots > 0);
		}
		AssertTrue((aiDistricts[CD_Industry] >= 1) && (aiDistricts[CD_Industry] <= 3 + aiDistricts[CD_Slum]));
		for (ui = 0; ui < cLayout.GetBlocks()->NumElements(); ui++)
		{
			psBlock = cLayout.GetBlocks()->Get(ui);
			aiBlocks[psBlock->eDistrict]++;
			aiDepths[psBlock->eDistrict] += psBlock->cRect.GetLeft() + psBlock->cRect.GetTop();
		}

		iTall = 0;
		iTallDepth = 0;
		for (ui = 0; ui < cLayout.GetLots()->NumElements(); ui++)
		{
			psLot = cLayout.GetLots()->Get(ui);
			aiUses[psLot->eUse]++;
			AssertTrue(psLot->iStoreys <= 20);
			AssertBool((gasLotUseKinds[psLot->eUse].iStoreysMax > 0) || (psLot->eUse == LU_Arch), psLot->iStoreys > 0);
			if (psLot->iStoreys > 5)
			{
				iTall++;
				iTallDepth = Greater(iTallDepth, psLot->cRect.GetLeft() + psLot->cRect.GetTop());
			}
		}
		AssertTrue((iTall >= 1) && (iTall <= 6));
		AssertTrue(iTallDepth < (cLayout.GetWidth() + cLayout.GetDepth()) * 2 / 5);
		for (i = 0; i < LU_Max; i++)
		{
			AssertTrue(aiUses[i] >= gasLotUseKinds[i].iAtLeast);
		}
		iSeen += cLayout.GetSeenPercent();
		cLayout.Kill();
	}

	for (i = 0; i < CD_Max; i++)
	{
		AssertTrue(aiBlocks[i] > TEST_PLANNER_SEEDS);
	}
	AssertTrue(aiDepths[CD_DenseCommerce] / aiBlocks[CD_DenseCommerce] + 200 < aiDepths[CD_LightHousing] / aiBlocks[CD_LightHousing]);
	AssertTrue(aiDepths[CD_DenseHousing] / aiBlocks[CD_DenseHousing] + 100 < aiDepths[CD_LightHousing] / aiBlocks[CD_LightHousing]);
	AssertTrue(iSeen / TEST_PLANNER_SEEDS >= 50);
}


//////////////////////////////////////////////////////////////////////////
//
// A small city, with no room for an arterial, is planned all the same.
//
//////////////////////////////////////////////////////////////////////////
void TestCityPlannerSmall(void)
{
	CCityLayout		cLayout;
	CCityPlanner	cPlanner;
	CChars			szReport;

	cLayout.Init(144, 100);
	cPlanner.Init(&cLayout, 1);
	cPlanner.Plan();
	cPlanner.Kill();
	AssertInt(CG_Street, cLayout.GetRoads()->Get(0)->eKind);
	AssertTrue(cLayout.GetLots()->NumElements() > 8);

	szReport.Init();
	cLayout.Report(&szReport);
	AssertTrue(szReport.StartsWith("144 by 100 game cells: "));
	szReport.Kill();
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityPlanner(void)
{
	BeginTests();

	TestCityPlannerSameSeed();
	TestCityPlannerRoads();
	TestCityPlannerStreetsMeetInLine();
	TestCityPlannerLots();
	TestCityPlannerDistricts();
	TestCityPlannerSmall();

	TestStatistics();
}

