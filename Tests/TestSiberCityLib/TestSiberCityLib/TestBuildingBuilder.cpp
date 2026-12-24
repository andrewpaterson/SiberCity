/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "SiberCityLib/BuildingBuilder.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlanner.h"
#include "SiberCityLib/StreetBuilder.h"
#include "TestLib/Assert.h"


void MakeTestCity(CCityLayout* pcLayout, uint32 uiSeed);


//////////////////////////////////////////////////////////////////////////
//
// Two lots side by side on the north of a street: a 20 storey tower to the
// west and a 2 storey shop.
//
//////////////////////////////////////////////////////////////////////////
void MakeTestLots(CCityLayout* pcLayout)
{
	CInt32Rect		cRect;
	SLayoutBlock	sBlock;
	uint16			uiLot;

	pcLayout->Init(48, 32);
	cRect.Init(0, 20, 48, 26);
	pcLayout->AddRoad(CG_Street, true, &cRect);
	memset(&sBlock, 0, sizeof(SLayoutBlock));
	sBlock.cRect.Init(0, 0, 48, 20);
	sBlock.eDistrict = CD_DenseCommerce;
	pcLayout->GetBlocks()->Add(&sBlock);

	cRect.Init(4, 4, 20, 20);
	uiLot = pcLayout->AddLot(&cRect, 0);
	pcLayout->GetLots()->Get(uiLot)->eUse = LU_Offices;
	pcLayout->GetLots()->Get(uiLot)->iStoreys = 20;
	pcLayout->GetLots()->Get(uiLot)->eFront = CS_South;
	cRect.Init(20, 4, 32, 20);
	uiLot = pcLayout->AddLot(&cRect, 0);
	pcLayout->GetLots()->Get(uiLot)->eUse = LU_Shops;
	pcLayout->GetLots()->Get(uiLot)->iStoreys = 2;
	pcLayout->GetLots()->Get(uiLot)->eFront = CS_South;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingTiers(void)
{
	CCityLayout			cLayout;
	CCityGrid			cGrid;
	CPatternTable		cTable;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SLotBuilding*		psBuilding;

	MakeTestLots(&cLayout);
	cTable.Init();
	cGrid.Init(48, 32, &cTable);
	cBuilder.Init(&cLayout, &cGrid);

	//A podium that fills the lot, a tower in from its edge, and a step near the top.
	psBuilding = cBuilder.GetBuilding(0);
	AssertInt(3, psBuilding->iTiers);
	AssertInt(2, cBuilder.GetStoreys(4, 4));
	AssertInt(13, cBuilder.GetStoreys(6, 6));
	AssertInt(20, cBuilder.GetStoreys(10, 10));
	AssertInt(0, cBuilder.GetStoreys(4, 3));
	AssertInt(41, cBuilder.GetLevels(10, 10));
	AssertBool(true, psBuilding->bCore);
	AssertInt(20, cBuilder.GetStoreys(psBuilding->sStair.x, psBuilding->sStair.y));

	//Where the shop stands against the podium neither has windows; the podium's other walls do.
	AssertBool(true, cBuilder.GetFeatures(19, 10, 0, &sFeatures));
	AssertInt(BP_Storey, sFeatures.uiPart);
	AssertInt(1 << CS_East, sFeatures.uiWalls);
	AssertInt(1 << CS_East, sFeatures.uiBlank);
	AssertInt(0, sFeatures.uiFront);
	cBuilder.GetFeatures(20, 10, 3, &sFeatures);
	AssertInt(1 << CS_West, sFeatures.uiBlank);
	AssertInt(1, sFeatures.uiUpper);
	cBuilder.GetFeatures(4, 4, 0, &sFeatures);
	AssertInt((1 << CS_North) | (1 << CS_West), sFeatures.uiWalls);
	AssertInt(0, sFeatures.uiBlank);

	//The podium's roof has no parapet towards the tower, which has a wall there.
	cBuilder.GetFeatures(5, 10, 4, &sFeatures);
	AssertInt(BP_Roof, sFeatures.uiPart);
	AssertInt(0, sFeatures.uiWalls);
	cBuilder.GetFeatures(4, 10, 4, &sFeatures);
	AssertInt(1 << CS_West, sFeatures.uiWalls);
	cBuilder.GetFeatures(6, 10, 3, &sFeatures);
	AssertInt(0, sFeatures.uiWalls);
	cBuilder.GetFeatures(6, 10, 4, &sFeatures);
	AssertInt(1 << CS_West, sFeatures.uiWalls);

	//The door is in the middle of the front, on the ground only.
	cBuilder.GetFeatures(12, 19, 0, &sFeatures);
	AssertInt(WO_Door, sFeatures.uiOpening);
	AssertInt(CS_South, sFeatures.uiSide);
	cBuilder.GetFeatures(12, 19, 2, &sFeatures);
	AssertInt(WO_Window, sFeatures.uiOpening);
	cBuilder.GetFeatures(23, 19, 1, &sFeatures);
	AssertInt(WO_Shop, sFeatures.uiOpening);

	AssertBool(false, cBuilder.GetFeatures(10, 10, 41, &sFeatures));
	AssertBool(false, cBuilder.GetFeatures(0, 0, 0, &sFeatures));

	cBuilder.Kill();
	cGrid.Kill();
	cTable.Kill();
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a person could stand with their feet over the fine cell: it's
// solid, and there's nothing for the height of one above it.
//
//////////////////////////////////////////////////////////////////////////
bool CanStand(CCityGrid* pcGrid, int32 x, int32 y, int32 z)
{
	int32	i;

	if (!IsFineKindSolid(pcGrid->GetKind(x, y, z)))
	{
		return false;
	}
	for (i = 1; i <= 8; i++)
	{
		if (IsFineKindSolid(pcGrid->GetKind(x, y, z + i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Up the middle of the flights, a fine cell along and one up each time,
// then across the landing.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingStair(void)
{
	CCityLayout			cLayout;
	CCityGrid			cGrid;
	CPatternTable		cTable;
	CBuildingBuilder	cBuilder;
	SLotBuilding*		psBuilding;
	SInt32Vec2			sUp;
	int32				iLot;
	int32				iStorey;
	int32				iStep;
	int32				iStoreys;
	int32				x;
	int32				y;
	int32				z;
	int32				iFailed;

	MakeTestLots(&cLayout);
	cTable.Init();
	cGrid.Init(48, 32, &cTable);
	cBuilder.Init(&cLayout, &cGrid);
	cBuilder.Build();

	for (iLot = 0; iLot < 2; iLot++)
	{
		psBuilding = cBuilder.GetBuilding(iLot);
		sUp = GetSideStep((ECitySide)((psBuilding->eStairSide + 2) & 3));
		iStoreys = cBuilder.GetStoreys(psBuilding->sStair.x, psBuilding->sStair.y);
		iFailed = 0;
		for (iStorey = 0; iStorey < iStoreys - 1; iStorey++)
		{
			for (iStep = -4; iStep < 20; iStep++)
			{
				//From the middle of the foot's first step.
				x = psBuilding->sStair.x * PATTERN_SIZE + ((sUp.x != 0) ? iStep : 4);
				y = psBuilding->sStair.y * PATTERN_SIZE + ((sUp.y != 0) ? iStep : 4);
				z = iStorey * 16 + FLOOR_SURFACE_Z + ((iStep < 0) ? 0 : ((iStep >= 16) ? 16 : iStep + 1));
				iFailed += CanStand(&cGrid, x, y, z) ? 0 : 1;
			}
		}
		AssertInt(0, iFailed);
	}

	cBuilder.Kill();
	cGrid.Kill();
	cTable.Kill();
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// For every building of a city: it's as high as its lot says, it's closed
// (walls or doors or glass at every edge, a slab over it), and its door
// has a way to the pavement.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingsOfCity(void)
{
	CCityLayout			cLayout;
	CCityGrid			cGrid;
	CPatternTable		cTable;
	CStreetBuilder		cStreets;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SLayoutLot*			psLot;
	SLotBuilding*		psBuilding;
	SInt32Vec2			sStep;
	SInt32Vec2			sBack;
	size				uiLot;
	int32				iStoreys;
	int32				iNoCore;
	int32				iWrongHeight;
	int32				iOpen;
	int32				iNoDoor;
	int32				iBlocked;
	int32				iBackDoors;
	int32				iDoors;
	int32				iAlong;
	int32				x;
	int32				y;
	int32				z;

	MakeTestCity(&cLayout, 3);
	cTable.Init();
	cGrid.Init(cLayout.GetWidth(), cLayout.GetDepth(), &cTable);
	cStreets.Init(&cLayout, &cGrid);
	cStreets.Build();
	cBuilder.Init(&cLayout, &cGrid);
	cBuilder.Build();

	iNoCore = 0;
	iWrongHeight = 0;
	iOpen = 0;
	iNoDoor = 0;
	iBlocked = 0;
	iBackDoors = 0;
	for (uiLot = 0; uiLot < cLayout.GetLots()->NumElements(); uiLot++)
	{
		psLot = cLayout.GetLots()->Get(uiLot);
		psBuilding = cBuilder.GetBuilding(uiLot);
		iStoreys = 0;
		iDoors = 0;
		sStep = GetSideStep(psLot->eFront);
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				iStoreys = Greater(iStoreys, cBuilder.GetStoreys(x, y));
				if (cBuilder.GetStoreys(x, y) == 0)
				{
					continue;
				}
				iWrongHeight += (cGrid.GetLevels(x, y) == cBuilder.GetStoreys(x, y) * LEVELS_IN_STOREY + 1) ? 0 : 1;

				//Through the west wall, or not a wall, all the way up; then the roof.
				if (cBuilder.GetStoreys(x - 1, y) == 0)
				{
					for (z = 1; z < cBuilder.GetStoreys(x, y) * 16; z++)
					{
						iOpen += IsFineKindSolid(cGrid.GetKind(x * PATTERN_SIZE, y * PATTERN_SIZE + 3, z)) ? 0 : 1;
					}
				}
				iOpen += IsFineKindSolid(cGrid.GetKind(x * PATTERN_SIZE + 3, y * PATTERN_SIZE + 3, cBuilder.GetStoreys(x, y) * 16)) ? 0 : 1;

				cBuilder.GetFeatures(x, y, 0, &sFeatures);
				if ((sFeatures.uiPart == BP_Storey) && (sFeatures.uiOpening == WO_Door) && (sFeatures.uiSide != psLot->eFront))
				{
					//One at the back or side, on an alley or a yard.
					sBack = GetSideStep((ECitySide)sFeatures.uiSide);
					iBackDoors++;
					iBlocked += (cBuilder.GetStoreys(x + sBack.x, y + sBack.y) == 0) ? 0 : 1;
				}
				else if ((sFeatures.uiPart == BP_Storey) && (sFeatures.uiOpening == WO_Door))
				{
					iDoors++;
					for (iAlong = 1; cLayout.GetGround(x + sStep.x * iAlong, y + sStep.y * iAlong) == CG_Lot; iAlong++)
					{
						iBlocked += CanStand(&cGrid, (x + sStep.x * iAlong) * PATTERN_SIZE + 4, (y + sStep.y * iAlong) * PATTERN_SIZE + 4, FLOOR_SURFACE_Z) ? 0 : 1;
					}
				}
			}
		}
		iWrongHeight += (iStoreys == psLot->iStoreys) ? 0 : 1;
		iNoCore += ((iStoreys > 1) && !psBuilding->bCore) ? 1 : 0;
		iNoDoor += (iDoors == ((iStoreys > 0) ? 1 : 0)) ? 0 : 1;
	}
	AssertInt(0, iWrongHeight);
	AssertInt(0, iOpen);
	AssertInt(0, iNoCore);
	AssertInt(0, iNoDoor);
	AssertInt(0, iBlocked);
	AssertTrue(iBackDoors > 100);
	AssertBool(true, cTable.NumPatterns() < 1500);

	cBuilder.Kill();
	cStreets.Kill();
	cGrid.Kill();
	cTable.Kill();
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The outsides of a city's buildings step back: only of the highest tier,
// never next to another building or through the stair, and each step has a
// terrace with a fence that can be seen through.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingSteps(void)
{
	CCityLayout			cLayout;
	CCityGrid			cGrid;
	CPatternTable		cTable;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SFinePattern		sPattern;
	SLayoutLot*			psLot;
	SLotBuilding*		psBuilding;
	CInt32Rect*			pcTier;
	SInt32Vec2			sNext;
	size				uiLot;
	int32				iBelow;
	int32				iTop;
	int32				iStoreys;
	int32				iStepped;
	int32				iWalls;
	int32				iWrong;
	int32				iSide;
	int32				x;
	int32				y;

	MakeTestCity(&cLayout, 3);
	cTable.Init();
	cGrid.Init(cLayout.GetWidth(), cLayout.GetDepth(), &cTable);
	cBuilder.Init(&cLayout, &cGrid);

	iStepped = 0;
	iWalls = 0;
	iWrong = 0;
	for (uiLot = 0; uiLot < cLayout.GetLots()->NumElements(); uiLot++)
	{
		psLot = cLayout.GetLots()->Get(uiLot);
		psBuilding = cBuilder.GetBuilding(uiLot);
		if (psBuilding->iTiers == 0)
		{
			continue;
		}
		pcTier = &psBuilding->acTiers[psBuilding->iTiers - 1];
		iTop = psBuilding->aiStoreys[psBuilding->iTiers - 1];
		iBelow = (psBuilding->iTiers > 1) ? psBuilding->aiStoreys[psBuilding->iTiers - 2] : 0;
		for (y = pcTier->GetTop(); y < pcTier->GetBottom(); y++)
		{
			for (x = pcTier->GetLeft(); x < pcTier->GetRight(); x++)
			{
				iStoreys = cBuilder.GetStoreys(x, y);
				cBuilder.GetFeatures(x, y, iStoreys * LEVELS_IN_STOREY, &sFeatures);
				iWrong += ((sFeatures.uiPart == BP_Roof) && ((sFeatures.uiFront != 0) == (iStoreys < iTop))) ? 0 : 1;
				if (iStoreys == iTop)
				{
					continue;
				}
				iStepped++;
				iWrong += (iStoreys >= iBelow + 2) ? 0 : 1;
				iWrong += ((x < pcTier->GetLeft() + 2) || (x >= pcTier->GetRight() - 2) || (y < pcTier->GetTop() + 2) || (y >= pcTier->GetBottom() - 2)) ? 0 : 1;

				//The fence along an outer edge, and no wall where it's seen through.
				MakeBuildingPattern(&sFeatures, &sPattern);
				for (iSide = 0; iSide < CS_Max; iSide++)
				{
					sNext = GetSideStep((ECitySide)iSide);
					if ((sFeatures.uiWalls & (1 << iSide)) != 0)
					{
						iWalls++;
						iWrong += (sPattern.auiKinds[GetFineIndex((sNext.x == 0) ? 4 : ((sNext.x > 0) ? 7 : 0), (sNext.y == 0) ? 4 : ((sNext.y > 0) ? 7 : 0), 5)] == FK_ChainLinkFence) ? 0 : 1;
					}
				}
			}
		}
		if (psBuilding->bCore)
		{
			iWrong += (cBuilder.GetStoreys(psBuilding->sStair.x, psBuilding->sStair.y) == iTop) ? 0 : 1;
			iWrong += (cBuilder.GetStoreys(psBuilding->sLift.x, psBuilding->sLift.y) == iTop) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iStepped > 100);
	AssertTrue(iWalls > 100);

	cBuilder.Kill();
	cGrid.Kill();
	cTable.Kill();
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A whole city's props: none has a fine cell that's in the ground, a wall or
// another prop, a car's halves are each other's, a sign has a wall at its
// back and room to walk under it, and the things of a storey aren't by the
// walls they'd be drawn over.
//
//////////////////////////////////////////////////////////////////////////
void TestPropsOfCity(void)
{
	CCityMaker			cMaker;
	CCityGrid*			pcGrid;
	CPropTable*			pcProps;
	SCityProp*			psProp;
	SCityProp*			psOther;
	const SPropShape*	psShape;
	SInt32Vec2			sStep;
	SInt32Vec2			sBack;
	SInt32Vec3			sPlace;
	size				uiProps;
	size				uiOthers;
	size				ui;
	size				uiOther;
	uint8				uiTurn;
	uint8				uiSide;
	int32				aiProps[PR_Max];
	int32				iInside;
	int32				iUnlinked;
	int32				iLoose;
	int32				iLow;
	int32				iSigns;
	int32				iUsed;
	int32				x;
	int32				y;
	int32				i;
	int32				j;
	int32				z;

	cMaker.Init();
	cMaker.Make(3, 256, 192);
	pcGrid = &cMaker.mcGrid;
	pcProps = pcGrid->GetPropTable();
	memset(aiProps, 0, sizeof(aiProps));
	iInside = 0;
	iUnlinked = 0;
	iLoose = 0;
	iLow = 0;
	iSigns = 0;
	for (y = 0; y < 192; y++)
	{
		for (x = 0; x < 256; x++)
		{
			uiProps = pcGrid->GetProps(x, y, &psProp);
			for (ui = 0; ui < uiProps; ui++, psProp++)
			{
				psShape = pcProps->Get(psProp->uiProp);
				uiTurn = psProp->uiPlace >> PROP_TURN_SHIFT;
				sPlace = pcGrid->GetPropPlace(x, y, psProp);
				aiProps[psProp->uiProp]++;
				for (z = 0; z < psShape->iHeight; z++)
				{
					for (j = 0; j < psShape->asSizes[uiTurn].y; j++)
					{
						for (i = 0; i < psShape->asSizes[uiTurn].x; i++)
						{
							if ((pcProps->GetKind(psProp->uiProp, uiTurn, i, j, z) != FK_Air) &&
								((pcGrid->GetPatternKind(sPlace.x + i, sPlace.y + j, sPlace.z + z) != FK_Air) || (pcGrid->GetPropKind(sPlace.x + i, sPlace.y + j, sPlace.z + z) != pcProps->GetKind(psProp->uiProp, uiTurn, i, j, z))))
							{
								iInside++;
							}
						}
					}
				}

				if (IsVehicle(psProp->uiProp))
				{
					uiSide = psProp->uiHeight >> PROP_LINK_SHIFT;
					sStep = GetSideStep((ECitySide)uiSide);
					uiOthers = pcGrid->GetProps(x + sStep.x, y + sStep.y, &psOther);
					for (uiOther = 0; uiOther < uiOthers; uiOther++)
					{
						if ((psOther[uiOther].uiProp == GetOtherHalf(psProp->uiProp)) && ((psOther[uiOther].uiHeight >> PROP_LINK_SHIFT) == ((uiSide + 2) & 3)))
						{
							break;
						}
					}
					iUnlinked += (((psProp->uiHeight & PROP_HEIGHT_LINKED) == 0) || (uiOther == uiOthers)) ? 1 : 0;
				}
				else if (psProp->uiProp >= PR_Sign)
				{
					iSigns++;
					sBack = GetSideStep((ECitySide)uiTurn);
					for (i = 0; i < psShape->asSizes[uiTurn].x * psShape->asSizes[uiTurn].y; i++)
					{
						iLoose += (pcGrid->GetPatternKind(sPlace.x + ((sBack.x == 0) ? i : sBack.x), sPlace.y + ((sBack.y == 0) ? i : sBack.y), sPlace.z) == FK_Air) ? 1 : 0;
					}
					iLow += (pcGrid->GetPatternKind(sPlace.x, sPlace.y, sPlace.z - 8) == FK_Air) ? 0 : 1;
				}
			}
		}
	}
	AssertInt(0, iInside);
	AssertInt(0, iUnlinked);
	AssertInt(0, iLoose);
	AssertInt(0, iLow);
	AssertTrue(iSigns > 20);
	for (i = PR_CarNose; i <= PR_TruckNose; i += 2)
	{
		AssertTrue(aiProps[i] > 0);
		AssertInt(aiProps[i], aiProps[GetOtherHalf((uint16)i)]);
	}
	iUsed = 0;
	for (i = 0; i < PR_Max; i++)
	{
		iUsed += (aiProps[i] > 0) ? 1 : 0;
	}
	AssertTrue(iUsed > PR_Max * 3 / 4);
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingBuilder(void)
{
	BeginTests();

	TestBuildingTiers();
	TestBuildingStair();
	TestBuildingSteps();
	TestBuildingsOfCity();
	TestPropsOfCity();

	TestStatistics();
}

