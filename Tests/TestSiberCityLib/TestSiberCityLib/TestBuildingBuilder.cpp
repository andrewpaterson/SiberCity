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
#include "BaseLib/IntegerHelper.h"
#include "SiberCityLib/GroundMaker.h"
#include "SiberCityLib/BuildingBuilder.h"
#include "SiberCityLib/BuildingFittings.h"
#include "SiberCityLib/BuildingLooks.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlanner.h"
#include "SiberCityLib/NeonDesigns.h"
#include "SiberCityLib/PropBoxes.h"
#include "SiberCityLib/StreetBuilder.h"
#include "SiberCityLib/TableRows.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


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
	pcLayout->GetLots()->Get(uiLot)->eKind = BK_Block;
	pcLayout->GetLots()->Get(uiLot)->iStoreys = 20;
	pcLayout->GetLots()->Get(uiLot)->eFront = CS_South;
	cRect.Init(20, 4, 32, 20);
	uiLot = pcLayout->AddLot(&cRect, 0);
	pcLayout->GetLots()->Get(uiLot)->eUse = LU_Shops;
	pcLayout->GetLots()->Get(uiLot)->eKind = BK_Block;
	pcLayout->GetLots()->Get(uiLot)->iStoreys = 2;
	pcLayout->GetLots()->Get(uiLot)->eFront = CS_South;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingTiers(void)
{
	STestGround			sGround;
	CBuildingPlan		cPlan;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SLotBuilding*		psBuilding;

	MakeTestLots(&sGround.cLayout);
	InitTestGround(&sGround);
	cPlan.Init(&sGround.cLayout, &sGround.cGrid);
	cPlan.Plan();
	cBuilder.Init(&cPlan, &sGround.cLayout, &sGround.cGrid);

	//A podium that fills the lot, a tower in from its edges but for the two that are seen, and a step near the top.
	psBuilding = cPlan.GetBuilding(0);
	AssertInt(3, psBuilding->iTiers);
	AssertInt(2, cPlan.GetStoreys(4, 4));
	AssertInt(2, cPlan.GetStoreys(6, 6));
	AssertInt(13, cPlan.GetStoreys(8, 8));
	AssertInt(20, cPlan.GetStoreys(14, 14));
	AssertInt(0, cPlan.GetStoreys(4, 3));
	AssertInt(41, cPlan.GetLevels(14, 14));
	AssertInt(1, psBuilding->iUnits);
	AssertBool(true, psBuilding->asUnits[0].bCore);
	AssertInt(20, cPlan.GetStoreys(psBuilding->asUnits[0].sStair.x, psBuilding->asUnits[0].sStair.y));

	//There's a glass lift up the corner that those two meet at, where the shop that's against it is no higher.
	AssertBool(true, psBuilding->asUnits[0].bGlass);
	AssertInt(19, psBuilding->asUnits[0].sGlass.x);
	AssertInt(19, psBuilding->asUnits[0].sGlass.y);
	cBuilder.GetFeatures(19, 19, 0, &sFeatures);
	AssertInt(BP_Lift, sFeatures.uiPart);
	AssertInt(CS_West, sFeatures.uiSide);
	AssertInt(1 << CS_South, sFeatures.uiWalls);
	cBuilder.GetFeatures(19, 19, 4, &sFeatures);
	AssertInt((1 << CS_South) | (1 << CS_East), sFeatures.uiWalls);
	AssertBool(false, cPlan.GetBuilding(1)->asUnits[0].bGlass);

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
	cBuilder.GetFeatures(8, 12, 3, &sFeatures);
	AssertInt(0, sFeatures.uiWalls);
	cBuilder.GetFeatures(8, 12, 4, &sFeatures);
	AssertInt(1 << CS_West, sFeatures.uiWalls);

	//The door is in the middle of the front, on the ground only.
	cBuilder.GetFeatures(12, 19, 0, &sFeatures);
	AssertInt(WO_DoubleDoor, sFeatures.uiOpening);
	AssertInt(WF_Lit, sFeatures.uiFront);
	AssertInt(CS_South, sFeatures.uiSide);
	cBuilder.GetFeatures(12, 19, 2, &sFeatures);
	AssertInt(WO_Window, sFeatures.uiOpening);
	cBuilder.GetFeatures(23, 19, 1, &sFeatures);
	AssertInt(WO_Shop, sFeatures.uiOpening);

	AssertBool(false, cBuilder.GetFeatures(10, 10, 41, &sFeatures));
	AssertBool(false, cBuilder.GetFeatures(0, 0, 0, &sFeatures));

	cBuilder.Kill();
	cPlan.Kill();
	KillTestGround(&sGround);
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
// How many places in a unit's flights a person couldn't stand: up the middle
// of them, a fine cell along and one up each time, then across the landing.
// Or all of them if they don't go up to the north or the west.
//
//////////////////////////////////////////////////////////////////////////
int32 CountStairFaults(CCityGrid* pcGrid, SBuildingUnit* psUnit)
{
	SInt32Vec2	sUp;
	SInt32Vec2	sFoot;
	int32		iStorey;
	int32		iStep;
	int32		iFailed;
	int32		i;
	int32		x;
	int32		y;
	int32		z;

	sUp = GetSideStep((ECitySide)((psUnit->eStairSide + 2) & 3));
	iFailed = ((sUp.x > 0) || (sUp.y > 0)) ? 1 : 0;
	for (i = 0; i < psUnit->iStairs * (psUnit->iStoreys - 1); i++)
	{
		iStorey = i / psUnit->iStairs;
		sFoot = GetStairFootOf(psUnit, i % psUnit->iStairs);
		for (iStep = -4; iStep < 20; iStep++)
		{
			//From the middle of the foot's first step, which is level with the floor.
			x = sFoot.x * PATTERN_SIZE + ((sUp.x != 0) ? PATTERN_SIZE - 1 - iStep : 4);
			y = sFoot.y * PATTERN_SIZE + ((sUp.y != 0) ? PATTERN_SIZE - 1 - iStep : 4);
			z = iStorey * 16 + FLOOR_SURFACE_Z + ((iStep < 0) ? 0 : ((iStep >= 16) ? 16 : iStep));
			iFailed += CanStand(pcGrid, x, y, z) ? 0 : 1;
		}
	}
	return iFailed;
}


//////////////////////////////////////////////////////////////////////////
//
// Behind the front of every building that's high and everybody's there are two double doors or three side by side, if the street's as high as
// it is, all into one lobby, and the stairs and the lifts are got to from there.
//
//////////////////////////////////////////////////////////////////////////
void TestLobbies(void)
{
	STestGround			sGround;
	CCityRooms			cRooms;
	CBuildingPlan		cPlan;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SBuildingUnit*		psUnit;
	SLayoutLot*			psLot;
	SInt32Vec2			sDoor;
	CInt32Rect			cCore;
	uint32				uiSeed;
	uint16				uiLobby;
	size				uiLot;
	int32				iLobbies;
	int32				aiDoors[4];		//Lobbies by how many doors they have.
	int32				iDoors;
	int32				iCells;
	int32				iWrong;
	int32				i;

	memset(aiDoors, 0, sizeof(aiDoors));
	iLobbies = 0;
	iCells = 0;
	iWrong = 0;
	for (uiSeed = 1; uiSeed <= 4; uiSeed++)
	{
		PlanTestCity(&sGround.cLayout, uiSeed);
		InitTestGround(&sGround);
		cRooms.Init(&sGround.cLayout);
		cPlan.Init(&sGround.cLayout, &sGround.cGrid, NULL, &cRooms);
		cPlan.Plan();
		cBuilder.Init(&cPlan, &sGround.cLayout, &sGround.cGrid);
		for (uiLot = 0; uiLot < sGround.cLayout.GetLots()->NumElements(); uiLot++)
		{
			if ((cPlan.GetBuilding(uiLot)->iUnits == 0) || !cPlan.HasLobby(uiLot, 0))
			{
				continue;
			}
			iLobbies++;
			psLot = sGround.cLayout.GetLots()->Get(uiLot);
			psUnit = &cPlan.GetBuilding(uiLot)->asUnits[0];
			sDoor = cPlan.GetWallPlace(psLot, psUnit->iDoorAlong);
			uiLobby = cRooms.GetRoomAt(sDoor.x, sDoor.y, 0);
			iWrong += (uiLobby != CITY_NONE) ? 0 : 1;
			iDoors = 0;
			for (i = -2; i <= 2; i++)
			{
				if (!IsDoorAlong(psUnit, psUnit->iDoorAlong + i))
				{
					continue;
				}
				iDoors++;
				sDoor = cPlan.GetWallPlace(psLot, psUnit->iDoorAlong + i);
				memset(&sFeatures, 0, sizeof(SBuildingFeatures));
				iWrong += (cBuilder.GetFeatures(sDoor.x, sDoor.y, 0, &sFeatures) && (sFeatures.uiOpening == WO_DoubleDoor) && (sFeatures.uiSide == psLot->eFront)) ? 0 : 1;
				iWrong += (cRooms.GetRoomAt(sDoor.x, sDoor.y, 0) == uiLobby) ? 0 : 1;
			}
			aiDoors[Lesser(iDoors, 3)]++;
			iCells += (uiLobby != CITY_NONE) ? cRooms.GetRoom(uiLobby)->uiCells : 0;

			//Where each stair and each lift is come to.
			cCore = GetCoreRect(psUnit);
			iWrong += ((psUnit->iLifts >= 2) && (psUnit->iStairs == ((psUnit->iCoreLong == UNIT_CORE_LONG) ? 2 : 1))) ? 0 : 1;
			for (i = 0; i < psUnit->iStairs; i++)
			{
				sDoor = GetBeside(GetStairFootOf(psUnit, i).x, GetStairFootOf(psUnit, i).y, psUnit->eStairSide);
				iWrong += ((cRooms.GetRoomAt(sDoor.x, sDoor.y, 0) == uiLobby) && cCore.ContainsPoint(sDoor.x, sDoor.y)) ? 0 : 1;
			}
			for (i = 0; i < psUnit->iLifts; i++)
			{
				sDoor = GetBeside(psUnit->asLifts[i].x, psUnit->asLifts[i].y, psUnit->eLiftSide);
				iWrong += ((cRooms.GetRoomAt(sDoor.x, sDoor.y, 0) == uiLobby) && cCore.ContainsPoint(sDoor.x, sDoor.y)) ? 0 : 1;
			}
		}
		cBuilder.Kill();
		cPlan.Kill();
		cRooms.Kill();
		KillTestGround(&sGround);
	}
	gcLogger.Info2(IntToString(iLobbies), " lobbies of ", IntToString(iCells / Greater(iLobbies, 1)), " game cells each: ", IntToString(aiDoors[1]), " with one door, ", IntToString(aiDoors[2]), " with two and ", IntToString(aiDoors[3]), " with three", NULL);
	AssertTrue(iLobbies > 20);
	AssertTrue(aiDoors[2] > 0);
	AssertTrue(aiDoors[3] > aiDoors[1]);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// A tower's and a shop's.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingStair(void)
{
	STestGround			sGround;
	CBuildingPlan		cPlan;
	CBuildingBuilder	cBuilder;
	int32				iLot;

	MakeTestLots(&sGround.cLayout);
	InitTestGround(&sGround);
	cPlan.Init(&sGround.cLayout, &sGround.cGrid);
	cPlan.Plan();
	cBuilder.Init(&cPlan, &sGround.cLayout, &sGround.cGrid);
	cBuilder.Build();

	for (iLot = 0; iLot < 2; iLot++)
	{
		AssertInt(0, CountStairFaults(&sGround.cGrid, &cPlan.GetBuilding(iLot)->asUnits[0]));
	}

	cBuilder.Kill();
	cPlan.Kill();
	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something that stands on the ground is near enough to an open
// cell to hold up what's over it.
//
//////////////////////////////////////////////////////////////////////////
bool IsHeldUp(CCityGrid* pcGrid, CBuildingPlan* pcPlan, CInt32Rect* pcLot, int32 x, int32 y)
{
	int32	iX;
	int32	iY;

	for (iY = Greater(y - 3, pcLot->GetTop()); iY <= Lesser(y + 3, pcLot->GetBottom() - 1); iY++)
	{
		for (iX = Greater(x - 3, pcLot->GetLeft()); iX <= Lesser(x + 3, pcLot->GetRight() - 1); iX++)
		{
			if (pcPlan->IsBuilt(iX, iY, 0) || (pcGrid->GetKind(iX * PATTERN_SIZE + 4, iY * PATTERN_SIZE + 4, 12) == FK_ConcreteColumn))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// For every building of a city: it's as high as its lot says; it's closed,
// walls or doors or glass at every edge and a slab over it; what's over an
// open ground storey is held up; and each of its units has one front door
// with a way to the pavement, and a stair to its top that can be climbed.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingsOfCity(void)
{
	STestGround			sGround;
	CBuildingPlan		cPlan;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SLayoutLot*			psLot;
	SLotBuilding*		psBuilding;
	SInt32Vec2			sStep;
	SInt32Vec2			sBack;
	size				uiLot;
	int32				aiDoors[BUILDING_UNITS];
	int32				aiKinds[BK_Max];
	int32				iStoreys;
	int32				iStorey;
	int32				iNoCore;
	int32				iNoClimb;
	int32				iWrongHeight;
	int32				iOpen;
	int32				iFloating;
	int32				iNoDoor;
	int32				iBlocked;
	int32				iBackDoors;
	int32				iAlong;
	int32				i;
	int32				x;
	int32				y;
	int32				z;

	PlanTestCity(&sGround.cLayout, 3);
	InitTestGround(&sGround);
	sGround.cStreets.Build();
	cPlan.Init(&sGround.cLayout, &sGround.cGrid);
	cPlan.Plan();
	cBuilder.Init(&cPlan, &sGround.cLayout, &sGround.cGrid);
	cBuilder.Build();

	memset(aiKinds, 0, sizeof(aiKinds));
	iNoCore = 0;
	iNoClimb = 0;
	iWrongHeight = 0;
	iOpen = 0;
	iFloating = 0;
	iNoDoor = 0;
	iBlocked = 0;
	iBackDoors = 0;
	for (uiLot = 0; uiLot < sGround.cLayout.GetLots()->NumElements(); uiLot++)
	{
		psLot = sGround.cLayout.GetLots()->Get(uiLot);
		psBuilding = cPlan.GetBuilding(uiLot);
		aiKinds[psBuilding->eKind]++;
		memset(aiDoors, 0, sizeof(aiDoors));
		iStoreys = 0;
		sStep = GetSideStep(psLot->eFront);
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				iStoreys = Greater(iStoreys, cPlan.GetStoreys(x, y));
				if (cPlan.GetStoreys(x, y) == 0)
				{
					continue;
				}
				iWrongHeight += (sGround.cGrid.GetLevels(x, y) == cPlan.GetStoreys(x, y) * LEVELS_IN_STOREY + 1) ? 0 : 1;

				//Through the west wall, or not a wall, all the way up; then the roof.
				for (iStorey = 0; iStorey < cPlan.GetStoreys(x, y); iStorey++)
				{
					if (cPlan.IsBuilt(x, y, iStorey) && !cPlan.IsBuilt(x - 1, y, iStorey))
					{
						for (z = Greater(iStorey * 16, 1); z < (iStorey + 1) * 16; z++)
						{
							iOpen += IsFineKindSolid(sGround.cGrid.GetKind(x * PATTERN_SIZE, y * PATTERN_SIZE + 3, z)) ? 0 : 1;
						}
					}
				}
				for (z = 0; (z < PATTERN_SIZE) && !IsFineKindSolid(sGround.cGrid.GetKind(x * PATTERN_SIZE + 3, y * PATTERN_SIZE + 3, cPlan.GetStoreys(x, y) * 16 + z)); z++)
				{
				}
				iOpen += (z < PATTERN_SIZE) ? 0 : 1;		//Its slab, or its top if it's saw-toothed.

				if (!cPlan.IsBuilt(x, y, 0))
				{
					iFloating += IsHeldUp(&sGround.cGrid, &cPlan, &psLot->cRect, x, y) ? 0 : 1;
					continue;
				}
				cBuilder.GetFeatures(x, y, 0, &sFeatures);
				if ((sFeatures.uiPart == BP_Storey) && IsDoorOpening(sFeatures.uiOpening) && (sFeatures.uiSide != psLot->eFront))
				{
					//One at the back or side, on an alley or a yard.
					sBack = GetSideStep((ECitySide)sFeatures.uiSide);
					iBackDoors++;
					iBlocked += cPlan.IsBuilt(x + sBack.x, y + sBack.y, 0) ? 1 : 0;
				}
				else if ((sFeatures.uiPart == BP_Storey) && IsDoorOpening(sFeatures.uiOpening))
				{
					aiDoors[cPlan.GetUnit(x, y) - psBuilding->asUnits]++;
					for (iAlong = 1; sGround.cLayout.GetGround(x + sStep.x * iAlong, y + sStep.y * iAlong) == CG_Lot; iAlong++)
					{
						iBlocked += CanStand(&sGround.cGrid, (x + sStep.x * iAlong) * PATTERN_SIZE + 4, (y + sStep.y * iAlong) * PATTERN_SIZE + 4, FLOOR_SURFACE_Z) ? 0 : 1;
					}
				}
			}
		}
		iWrongHeight += (iStoreys == psLot->iStoreys) ? 0 : 1;
		for (i = 0; i < psBuilding->iUnits; i++)
		{
			iNoDoor += (aiDoors[i] == ((psBuilding->eKind == BK_Shanty) ? 0 : 1 + psBuilding->asUnits[i].iDoorsBefore + psBuilding->asUnits[i].iDoorsAfter)) ? 0 : 1;	//Shacks have theirs by what they face.
			iNoCore += ((psBuilding->asUnits[i].iStoreys > 1) && !psBuilding->asUnits[i].bCore) ? 1 : 0;
			iNoClimb += psBuilding->asUnits[i].bCore ? CountStairFaults(&sGround.cGrid, &psBuilding->asUnits[i]) : 0;
		}
	}
	AssertInt(0, iWrongHeight);
	AssertInt(0, iOpen);
	AssertInt(0, iFloating);
	AssertInt(0, iNoCore);
	AssertInt(0, iNoClimb);
	AssertInt(0, iNoDoor);
	AssertInt(0, iBlocked);
	AssertTrue(iBackDoors > 100);
	AssertBool(true, sGround.cTable.NumPatterns() < 2500);
	for (i = BK_Block; i < BK_Max; i++)
	{
		AssertTrue(aiKinds[i] >= 3);
	}

	cBuilder.Kill();
	cPlan.Kill();
	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone can walk straight in from the middle of a game cell to
// a door in the wall at its iSide: nothing is in the way, and no step is
// more than two fine cells.
//
//////////////////////////////////////////////////////////////////////////
bool CanWalkIn(CCityGrid* pcGrid, SInt32Vec2 sOutside, ECitySide eSide, int32 iFloor)
{
	SInt32Vec2	sStep;
	int32		iFeet;
	int32		iUp;
	int32		i;
	int32		x;
	int32		y;
	int32		z;

	sStep = GetSideStep(eSide);
	x = sOutside.x * PATTERN_SIZE + PATTERN_SIZE / 2 - sStep.x * PATTERN_SIZE / 2 - ((sStep.x < 0) ? 1 : 0);
	y = sOutside.y * PATTERN_SIZE + PATTERN_SIZE / 2 - sStep.y * PATTERN_SIZE / 2 - ((sStep.y < 0) ? 1 : 0);
	iFeet = pcGrid->GetGroundHeight(sOutside.x, sOutside.y) + PROP_FOOT;
	for (i = 0; i < PATTERN_SIZE; i++)
	{
		iUp = 0;
		while (IsFineKindSolid(pcGrid->GetKind(x, y, iFeet + iUp)))
		{
			iUp++;
		}
		while ((iUp > -3) && !IsFineKindSolid(pcGrid->GetKind(x, y, iFeet + iUp - 1)))
		{
			iUp--;
		}
		if (Absolute(iUp) > 2)
		{
			return false;
		}
		iFeet += iUp;
		for (z = 0; z < 8; z++)
		{
			if (IsFineKindSolid(pcGrid->GetKind(x, y, iFeet + z)))
			{
				return false;
			}
		}
		x += sStep.x;
		y += sStep.y;
	}
	return Absolute(iFloor - iFeet) <= 2;
}


//////////////////////////////////////////////////////////////////////////
//
// Every unit of every building has a front door, and it and every other
// door has a way up to it from the ground outside its lot, by steps if
// that's far below.
//
//////////////////////////////////////////////////////////////////////////
void TestDoorsOnHills(uint32 uiSeed)
{
	STestGround			sGround;
	CGroundMaker		cGround;
	CBuildingPlan		cPlan;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SLayoutLot*			psLot;
	SInt32Vec2			sStep;
	SInt32Vec2			sOutside;
	size				uiLot;
	int32				iFront;
	int32				iDoors;
	int32				iBack;
	int32				iSteps;
	int32				iCutOff;
	int32				iDouble;
	int32				iBackDouble;
	int32				iWideSteps;
	int32				iShopDoors;		//Of shops with shop windows,
	int32				iShopGlass;		//and those of glass.
	int32				i;
	int32				x;
	int32				y;

	PlanTestCity(&sGround.cLayout, uiSeed);
	InitTestGround(&sGround);
	sGround.cStreets.Build();
	cGround.Init(&sGround.cLayout, &sGround.cStreets, &sGround.cGrid, uiSeed, CITY_RELIEF);
	cGround.Plan();
	cPlan.Init(&sGround.cLayout, &sGround.cGrid, &cGround);
	cPlan.Plan();
	cBuilder.Init(&cPlan, &sGround.cLayout, &sGround.cGrid);
	cBuilder.Build();
	cGround.Make();
	AssertSize(0, cBuilder.PutSteps());

	iFront = 0;
	iDoors = 0;
	iBack = 0;
	iSteps = 0;
	iDouble = 0;
	iBackDouble = 0;
	iWideSteps = 0;
	iCutOff = 0;
	iShopDoors = 0;
	iShopGlass = 0;
	for (uiLot = 0; uiLot < sGround.cLayout.GetLots()->NumElements(); uiLot++)
	{
		psLot = sGround.cLayout.GetLots()->Get(uiLot);
		for (i = 0; (i < cPlan.GetBuilding(uiLot)->iUnits) && (cPlan.GetBuilding(uiLot)->eKind != BK_Shanty); i++)
		{
			iDoors += 1 + cPlan.GetBuilding(uiLot)->asUnits[i].iDoorsBefore + cPlan.GetBuilding(uiLot)->asUnits[i].iDoorsAfter;
		}
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				if (!cBuilder.GetFeatures(x, y, 0, &sFeatures) || (sFeatures.uiPart != BP_Storey) || !IsDoorOpening(sFeatures.uiOpening))
				{
					continue;
				}
				iFront += (sFeatures.uiSide == psLot->eFront) ? 1 : 0;
				iBack += (sFeatures.uiSide != psLot->eFront) ? 1 : 0;
				iDouble += (sFeatures.uiOpening == WO_DoubleDoor) ? 1 : 0;
				if ((psLot->eUse == LU_Shops) && (cPlan.GetBuilding(uiLot)->eOpening == WO_Shop) && (sFeatures.uiSide == psLot->eFront) && (((1 << psLot->eFront) & SEEN_SIDES) != 0))
				{
					iShopDoors++;
					iShopGlass += ((sFeatures.uiOpening == WO_GlassDoor) || ((sFeatures.uiOpening == WO_DoubleDoor) && (sFeatures.uiFront == WF_Lit))) ? 1 : 0;
				}
				iBackDouble += ((sFeatures.uiOpening == WO_DoubleDoor) && (sFeatures.uiSide != psLot->eFront)) ? 1 : 0;
				sStep = GetSideStep((ECitySide)sFeatures.uiSide);
				sOutside.Init(x, y);
				while (sGround.cLayout.IsInside(sOutside.x, sOutside.y) && (sGround.cLayout.GetCell(sOutside.x, sOutside.y)->uiLot == uiLot))
				{
					sOutside.Init(sOutside.x + sStep.x, sOutside.y + sStep.y);
				}
				if (sGround.cLayout.IsInside(sOutside.x, sOutside.y) && (Absolute(sGround.cGrid.GetGroundHeight(x, y) - sGround.cGrid.GetGroundHeight(sOutside.x, sOutside.y)) > 2))
				{
					iSteps++;
					iWideSteps += (sFeatures.uiOpening == WO_DoubleDoor) ? 1 : 0;
					iCutOff += CanWalkIn(&sGround.cGrid, sOutside, GetOppositeSide((ECitySide)sFeatures.uiSide), sGround.cGrid.GetGroundHeight(x, y) + PROP_FOOT) ? 0 : 1;
				}
			}
		}
	}
	AssertInt(iDoors, iFront);
	AssertTrue(iDouble > 50);
	AssertTrue(iDouble < iFront * 2 / 3);
	AssertInt(0, iBackDouble);
	AssertTrue(iShopDoors > 20);
	AssertInt(iShopDoors, iShopGlass);
	AssertInt(0, iWideSteps);
	AssertTrue(iBack > 100);
	AssertTrue(iSteps > 10);
	AssertInt(0, iCutOff);

	cBuilder.Kill();
	cPlan.Kill();
	cGround.Kill();
	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
// One of each kind, on both sides of a street, and what makes each of them
// that kind.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingKinds(void)
{
	CCity				cCity;
	CBuildingPlan		cPlan;
	SLayoutLot*			psLot;
	SLotBuilding*		psBuilding;
	size				uiLot;
	int32				aiStoreys[CITY_LEVELS_MAX];
	int32				iHeights;
	int32				iOpen;
	int32				iEmpty;
	int32				iCells;
	int32				i;
	int32				x;
	int32				y;

	cCity.Init();
	MakeCityOfKinds(&cCity, 1);
	cPlan.Init(cCity.GetLayout(), cCity.GetGrid());
	cPlan.Plan();
	AssertTrue((BK_Max - 1) * 2 <= (int32)cCity.GetLayout()->GetLots()->NumElements());

	for (uiLot = 0; uiLot < (BK_Max - 1) * 2; uiLot++)
	{
		psLot = cCity.GetLayout()->GetLots()->Get(uiLot);
		psBuilding = cPlan.GetBuilding(uiLot);
		AssertInt((int32)uiLot / 2 + 1, psBuilding->eKind);

		memset(aiStoreys, 0, sizeof(aiStoreys));
		iOpen = 0;
		iEmpty = 0;
		iCells = 0;
		for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
		{
			for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
			{
				iCells++;
				aiStoreys[cPlan.GetStoreys(x, y)]++;
				iEmpty += (cPlan.GetStoreys(x, y) == 0) ? 1 : 0;
				iOpen += ((cPlan.GetStoreys(x, y) > 0) && !cPlan.IsBuilt(x, y, 0)) ? 1 : 0;
			}
		}
		iHeights = 0;
		for (i = 1; i < CITY_LEVELS_MAX; i++)
		{
			iHeights += (aiStoreys[i] > 0) ? 1 : 0;
		}

		AssertBool((psBuilding->eKind == BK_ShopRow) || (psBuilding->eKind == BK_HouseRow), psBuilding->iUnits > 1);
		iHeights -= psBuilding->asUnits[0].bRoofHead ? 1 : 0;
		AssertTrue(psLot->iStoreys <= (psBuilding->asUnits[0].bRoofHead ? 6 : 5));
		AssertTrue((psLot->eFront == CS_South) || (psLot->iStoreys <= 4));
		switch (psBuilding->eKind)
		{
		case BK_ShopRow:	AssertTrue(iHeights > 1);									break;
		case BK_Court:		AssertTrue(iEmpty > iCells / 5);							break;
		case BK_Terraces:	AssertInt(3, iHeights);										break;
		case BK_Capsules:	AssertTrue((iHeights > 1) && (iOpen > 0));					break;
		case BK_Stilts:		AssertTrue(iOpen > iCells * 3 / 4);							break;
		case BK_Corner:		AssertTrue((iHeights == 2) && (iOpen == 4));				break;
		case BK_MarketHall:	AssertInt(3 * psLot->cRect.GetHeight(), iOpen);				break;
		case BK_Grown:		AssertTrue(iHeights > 2);									break;
		case BK_Small:		AssertTrue(iEmpty > iCells / 3);							break;
		case BK_Shanty:		AssertTrue((iHeights == 1) && (iEmpty > iCells / 4));		break;
		default:			break;
		}
	}

	cPlan.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a building has a shack on its roof.
//
//////////////////////////////////////////////////////////////////////////
static bool HasRoofShack(CBuildingPlan* pcPlan, CInt32Rect* pcRect)
{
	int32	x;
	int32	y;

	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			if (pcPlan->GetCell(x, y)->uiShack != 0)
			{
				return true;
			}
		}
	}
	return false;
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
	STestGround			sGround;
	CBuildingPlan		cPlan;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SFinePattern		sPattern;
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
	int32				i;
	int32				x;
	int32				y;

	PlanTestCity(&sGround.cLayout, 3);
	InitTestGround(&sGround);
	cPlan.Init(&sGround.cLayout, &sGround.cGrid);
	cPlan.Plan();
	cBuilder.Init(&cPlan, &sGround.cLayout, &sGround.cGrid);

	iStepped = 0;
	iWalls = 0;
	iWrong = 0;
	for (uiLot = 0; uiLot < sGround.cLayout.GetLots()->NumElements(); uiLot++)
	{
		psBuilding = cPlan.GetBuilding(uiLot);
		if ((psBuilding->iTiers == 0) || HasRoofShack(&cPlan, &sGround.cLayout.GetLots()->Get(uiLot)->cRect))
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
				iStoreys = cPlan.GetStoreys(x, y);
				if (psBuilding->asUnits[0].bRoofHead && (iStoreys == iTop + 1))
				{
					continue;	//Where the stair comes out onto the roof, for a garden.
				}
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
		if (psBuilding->asUnits[0].bCore)
		{
			iTop += psBuilding->asUnits[0].bRoofHead ? 1 : 0;
			iWrong += (cPlan.GetStoreys(psBuilding->asUnits[0].sStair.x, psBuilding->asUnits[0].sStair.y) == iTop) ? 0 : 1;
			iWrong += ((psBuilding->asUnits[0].iStairs == 1) || (cPlan.GetStoreys(psBuilding->asUnits[0].sSecondStair.x, psBuilding->asUnits[0].sSecondStair.y) == iTop)) ? 0 : 1;
			for (i = 0; i < psBuilding->asUnits[0].iLifts; i++)
			{
				iWrong += (cPlan.GetStoreys(psBuilding->asUnits[0].asLifts[i].x, psBuilding->asUnits[0].asLifts[i].y) == iTop) ? 0 : 1;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iStepped > 100);
	AssertTrue(iWalls > 100);

	cBuilder.Kill();
	cPlan.Kill();
	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a piece of a run along a wall, whose pieces are from one prop to another, is in a game cell at a height.
//
//////////////////////////////////////////////////////////////////////////
static bool IsRunAt(CCity* pcCity, int32 x, int32 y, int32 z, uint16 uiFrom, uint16 uiTo)
{
	SCityProp*	psProp;
	size		uiNum;

	for (uiNum = pcCity->GetLayout()->IsInside(x, y) ? pcCity->GetGrid()->GetProps(x, y, &psProp) : 0; uiNum > 0; uiNum--, psProp++)
	{
		if ((psProp->uiProp >= uiFrom) && (psProp->uiProp <= uiTo) && (pcCity->GetGrid()->GetPropPlace(x, y, psProp).z == z))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing's where a piece round a corner would be, and it isn't over what another has built on.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCornerClear(CCity* pcCity, SInt32Vec3 sPlace)
{
	SLayoutCell*	psCell;
	SInt32Vec3		sFine;
	ELotUse			eUse;
	int32			i;

	psCell = pcCity->GetLayout()->GetCell(sPlace.x / PATTERN_SIZE, sPlace.y / PATTERN_SIZE);
	if (pcCity->GetLayout()->GetGround(sPlace.x / PATTERN_SIZE, sPlace.y / PATTERN_SIZE) == CG_Lot)
	{
		eUse = pcCity->GetLayout()->GetLots()->Get(psCell->uiLot)->eUse;
		if ((psCell->uiLot != pcCity->GetLayout()->GetCell(sPlace.x / PATTERN_SIZE - 1, sPlace.y / PATTERN_SIZE - 1)->uiLot) && (eUse != LU_Yard) && (eUse != LU_Park) && (eUse != LU_CarPark))
		{
			return false;
		}
	}
	for (i = 0; i < 3 * 3 * 2; i++)
	{
		sFine.Init(sPlace.x + i % 3, sPlace.y + i / 3 % 3, sPlace.z + i / 9);
		if ((pcCity->GetGrid()->GetPatternKind(sFine.x, sFine.y, sFine.z) != FK_Air) || (pcCity->GetGrid()->GetPropKind(sFine.x, sFine.y, sFine.z) != FK_Air))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A duct or pipes along a wall never have an open end: each goes on, round a corner or into the wall.  What's along two walls goes round the
// corner of them wherever there's room.
//
//////////////////////////////////////////////////////////////////////////
static void CheckRuns(CCity* pcCity)
{
	SCityProp*	psProp;
	SInt32Vec2	sStep;
	SInt32Vec3	sPlace;
	size		uiNum;
	uint16		uiFrom;		//The run's pieces.
	uint16		uiTo;
	uint16		uiOutside;
	int32		iTurn;
	int32		iEnds;		//Of ducts and pipes that are only cut off.
	int32		iShort;		//Runs that are no more than their ends.
	int32		iRound;		//Corners that a run goes round,
	int32		iBare;		//and that it could but doesn't.
	int32		x;
	int32		y;

	iEnds = 0;
	iShort = 0;
	iRound = 0;
	iBare = 0;
	for (y = 0; y < pcCity->GetLayout()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetLayout()->GetWidth(); x++)
		{
			for (uiNum = pcCity->GetGrid()->GetProps(x, y, &psProp); uiNum > 0; uiNum--, psProp++)
			{
				if ((psProp->uiProp != PR_WallDuct) && (psProp->uiProp != PR_WallLedge) && (psProp->uiProp != PR_WallCornice) && ((psProp->uiProp < PR_PipeRun) || (psProp->uiProp > PR_WallDuctEnd)))
				{
					continue;
				}
				sPlace = pcCity->GetGrid()->GetPropPlace(x, y, psProp);
				iTurn = GetPropTurn(psProp);
				sStep = (iTurn == CS_North) ? SInt32Vec2(1, 0) : SInt32Vec2(0, 1);
				if ((psProp->uiProp == PR_WallDuct) || (psProp->uiProp == PR_PipeRun))
				{
					uiFrom = (uint16)((psProp->uiProp == PR_PipeRun) ? PR_PipeRun : PR_WallDuctOutside);
					uiTo = (uint16)((psProp->uiProp == PR_PipeRun) ? PR_PipeRunEnd : PR_WallDuctEnd);
					iEnds += (IsRunAt(pcCity, x - sStep.x, y - sStep.y, sPlace.z, uiFrom, uiTo) || IsRunAt(pcCity, x - sStep.x, y - sStep.y, sPlace.z, psProp->uiProp, psProp->uiProp)) ? 0 : 1;
					iEnds += (IsRunAt(pcCity, x + sStep.x, y + sStep.y, sPlace.z, uiFrom, uiTo) || IsRunAt(pcCity, x + sStep.x, y + sStep.y, sPlace.z, psProp->uiProp, psProp->uiProp)) ? 0 : 1;
				}
				iShort += ((psProp->uiProp == PR_PipeRunEnd) && !IsRunAt(pcCity, x - sStep.x, y - sStep.y, sPlace.z, PR_PipeRun, PR_PipeRunOutside) && !IsRunAt(pcCity, x + sStep.x, y + sStep.y, sPlace.z, PR_PipeRun, PR_PipeRunOutside)) ? 1 : 0;

				//Its wall's corner, if it ends at one, is where the east wall's piece would be on the other side of it.
				if ((iTurn == CS_North) && ((psProp->uiProp == PR_WallCornice) || (psProp->uiProp == PR_WallLedge)))
				{
					uiOutside = (uint16)((psProp->uiProp == PR_WallCornice) ? PR_WallCorniceOutside : PR_WallLedgeOutside);
					if (IsRunAt(pcCity, x + 1, y - 1, sPlace.z, psProp->uiProp, psProp->uiProp) && !IsRunAt(pcCity, x + 1, y, sPlace.z, uiOutside, uiOutside) && IsCornerClear(pcCity, SInt32Vec3(sPlace.x + PATTERN_SIZE, sPlace.y, sPlace.z)))
					{
						iBare++;
					}
					iRound += IsRunAt(pcCity, x + 1, y, sPlace.z, uiOutside, uiOutside) ? 1 : 0;
				}
			}
		}
	}
	AssertInt(0, iEnds);
	AssertInt(0, iShort);
	AssertInt(0, iBare);
	AssertTrue(iRound > 100);
}


//////////////////////////////////////////////////////////////////////////
//
// What goes up a wall is there for every storey of it with none left out, and stands right on its foot if it has one.  A fire escape
// has a flight to the ground right under its lowest storey, or a ladder wherever that's far enough over the ground for one to clear people's
// heads, and there are no others.  Returns how many there are.
//
//////////////////////////////////////////////////////////////////////////
static int32 CheckWholeWalls(CCity* pcCity)
{
	SCityProp*	psProp;
	size		uiNum;
	uint16		uiProp;
	int32		aiPieces[CS_Max * 2];	//Fire escapes' and then what's over a foot, by the side their wall is on.
	int32		aiLowest[CS_Max * 2];
	int32		aiHighest[CS_Max * 2];
	int32		aiFeet[CS_Max];			//Their tops, or 0.
	int32		aiLadders[CS_Max];		//Their tops, or 0.
	int32		iEscapes;
	int32		iLadders;
	int32		iFlights;
	int32		iFound;
	bool		bRoom;
	int32		iGaps;
	int32		iUp;
	int32		i;
	int32		x;
	int32		y;

	iFound = 0;
	iGaps = 0;
	iEscapes = 0;
	iLadders = 0;
	iFlights = 0;
	for (y = 0; y < pcCity->GetLayout()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetLayout()->GetWidth(); x++)
		{
			memset(aiPieces, 0, sizeof(aiPieces));
			memset(aiFeet, 0, sizeof(aiFeet));
			memset(aiLadders, 0, sizeof(aiLadders));
			for (uiNum = pcCity->GetGrid()->GetProps(x, y, &psProp); uiNum > 0; uiNum--, psProp++)
			{
				uiProp = psProp->uiProp;
				i = psProp->uiPlace >> PROP_TURN_SHIFT;
				if ((uiProp == PR_ButtressFoot) || (uiProp == PR_WidePipeFoot))
				{
					aiFeet[i] = pcCity->GetGrid()->GetPropPlace(x, y, psProp).z + pcCity->GetGrid()->GetPropTable()->Get(uiProp)->iHeight;
				}
				if ((uiProp == PR_DropLadder) || (uiProp == PR_FireEscapeFoot))
				{
					iFlights += (uiProp == PR_FireEscapeFoot) ? 1 : 0;
					aiLadders[i] = pcCity->GetGrid()->GetPropPlace(x, y, psProp).z + pcCity->GetGrid()->GetPropTable()->Get(uiProp)->iHeight;
				}
				if ((uiProp != PR_FireEscape) && (uiProp != PR_FireEscapeTop) && (uiProp != PR_WallButtress) && (uiProp != PR_WidePipe) && (uiProp != PR_WarmPipe))
				{
					continue;
				}
				i += ((uiProp == PR_FireEscape) || (uiProp == PR_FireEscapeTop)) ? 0 : CS_Max;
				iUp = pcCity->GetGrid()->GetPropPlace(x, y, psProp).z;
				aiLowest[i] = (aiPieces[i] == 0) ? iUp : Lesser(aiLowest[i], iUp);
				aiHighest[i] = (aiPieces[i] == 0) ? iUp : Greater(aiHighest[i], iUp);
				aiPieces[i]++;
			}
			for (i = 0; i < CS_Max * 2; i++)
			{
				if (aiPieces[i] > 0)
				{
					iFound++;
					iGaps += (aiHighest[i] - aiLowest[i] == (aiPieces[i] - 1) * LEVELS_IN_STOREY * PATTERN_SIZE) ? 0 : 1;
				}
				iGaps += ((i >= CS_Max) && (aiPieces[i] > 0) && (aiFeet[i - CS_Max] != aiLowest[i])) ? 1 : 0;	//What has one storey is only its foot.
				if (i < CS_Max)
				{
					bRoom = (aiPieces[i] > 0) && (aiLowest[i] - pcCity->GetGrid()->GetPropTable()->Get(PR_DropLadder)->iHeight >= pcCity->GetGrid()->GetGroundHeight(x, y) + 10);
					iEscapes += (aiPieces[i] > 0) ? 1 : 0;
					iLadders += bRoom ? 1 : 0;
					iGaps += (aiLadders[i] == (bRoom ? aiLowest[i] : 0)) ? 0 : 1;
				}
			}
		}
	}
	AssertInt(0, iGaps);
	gcLogger.Info2(IntToString(iLadders), " of ", IntToString(iEscapes), " fire escapes have a ladder or a flight to the ground, and ", IntToString(iFlights), " of those a flight", NULL);
	AssertTrue(iFlights > 10);
	AssertTrue(iLadders > 100);
	AssertTrue(iLadders < iEscapes);
	return iFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A whole city's props, added to how many there are of each: none has a
// fine cell that's in the ground, a wall or another prop, a car's halves are
// each other's, and a sign or anything else that's hung has a wall at its back
// and room to walk under it.  A drop ladder has a platform over it instead.
//
//////////////////////////////////////////////////////////////////////////
void CheckCityProps(CCity* pcCity, int32* aiProps)
{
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
	int32				iInside;
	int32				iUnlinked;
	int32				iLoose;
	int32				iLow;
	int32				iBare;
	int32				iLit;
	int32				iBehind;
	uint16				uiBehind;
	int32				x;
	int32				y;
	int32				i;
	int32				j;
	int32				z;

	pcGrid = pcCity->GetGrid();
	pcProps = pcGrid->GetPropTable();
	iInside = 0;
	iUnlinked = 0;
	iLoose = 0;
	iLow = 0;
	iBare = 0;
	iLit = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			uiProps = pcGrid->GetProps(x, y, &psProp);
			for (ui = 0; ui < uiProps; ui++, psProp++)
			{
				psShape = pcProps->Get(psProp->uiProp);
				uiTurn = psProp->uiPlace >> PROP_TURN_SHIFT;
				sPlace = pcGrid->GetPropPlace(x, y, psProp);
				aiProps[psProp->uiProp] += (IsVehicle(psProp->uiProp) && ((psProp->uiState & PROP_GONE) == 0)) ? 0 : 1;		//Those that a car dealer shows are of any kind.
				for (z = 0; z < psShape->iHeight; z++)
				{
					for (j = 0; j < psShape->asSizes[uiTurn].y; j++)
					{
						for (i = 0; i < psShape->asSizes[uiTurn].x; i++)
						{
							if ((pcProps->GetKind(psProp->uiProp, uiTurn, i, j, z) != FK_Air) &&
								((pcGrid->GetPatternKind(sPlace.x + i, sPlace.y + j, sPlace.z + z) != FK_Air) || (!IsFlat(psProp->uiProp) && (pcGrid->GetPropKind(sPlace.x + i, sPlace.y + j, sPlace.z + z) != pcProps->GetKind(psProp->uiProp, uiTurn, i, j, z)))))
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
				else if (IsHung(psProp->uiProp))
				{
					sBack = GetSideStep((ECitySide)uiTurn);
					iBehind = 0;
					for (i = 0; i < ((sBack.x == 0) ? psShape->asSizes[uiTurn].x : psShape->asSizes[uiTurn].y); i++)
					{
						for (z = 0; z < psShape->iHeight; z++)
						{
							uiBehind = pcGrid->GetPatternKind(sPlace.x + ((sBack.x == 0) ? i : sBack.x), sPlace.y + ((sBack.y == 0) ? i : sBack.y), sPlace.z + z);
							iBehind += (uiBehind != FK_Air) ? 1 : 0;

							//Nobody pastes anything over a window with someone behind it.
							iLit += ((psProp->uiProp >= PR_Posters) && (psProp->uiProp <= PR_GraffitiTwo) && ((uiBehind == FK_LitGlassPane) || (uiBehind == FK_BlindLitGlassPane))) ? 1 : 0;
						}
					}
					if (psProp->uiProp == PR_FireEscapeFoot)
					{
						iBehind = 0;
						for (i = 0; i < psShape->asSizes[uiTurn].x * psShape->asSizes[uiTurn].y; i++)
						{
							iBehind += (pcGrid->GetPropKind(sPlace.x + i % psShape->asSizes[uiTurn].x, sPlace.y + i / psShape->asSizes[uiTurn].x, sPlace.z + psShape->iHeight) == FK_CatwalkGrating) ? 1 : 0;		//Its head's at that.
						}
					}
					if (psProp->uiProp == PR_DropLadder)
					{
						iBehind = (pcGrid->GetPropKind(sPlace.x + sBack.x, sPlace.y + sBack.y, sPlace.z + psShape->iHeight) == FK_CatwalkGrating) ? 1 : 0;		//It's in the hole in that.
						iLow += (sPlace.z < pcGrid->GetGroundHeight(x, y) + 10) ? 1 : 0;
					}
					if ((psProp->uiProp == PR_WallLedgeOutside) || (psProp->uiProp == PR_WallCorniceOutside) || (psProp->uiProp == PR_PipeRunOutside) || (psProp->uiProp == PR_WallDuctOutside))
					{
						iBehind = (pcGrid->GetPatternKind(sPlace.x - 1, sPlace.y - 1, sPlace.z) != FK_Air) ? 1 : 0;	//Only the wall's corner is.
					}
					if ((psProp->uiProp >= PR_NeonBowlPink + NE_Tube * NEON_COLOURS) && (psProp->uiProp < PR_NeonBowlPink + (NE_Tube + 1) * NEON_COLOURS))
					{
						for (i = 0; i < psShape->asSizes[uiTurn].x * psShape->asSizes[uiTurn].y; i++)
						{
							iBehind += (pcGrid->GetPatternKind(sPlace.x + i % psShape->asSizes[uiTurn].x, sPlace.y + i / psShape->asSizes[uiTurn].x, sPlace.z + psShape->iHeight) != FK_Air) ? 1 : 0;		//Or it hangs from a line's deck.
						}
					}
					iBare += (iBehind == 0) ? 1 : 0;
					iLow += ((psProp->uiProp != PR_LoadingDock) && (sPlace.z < pcGrid->GetGroundHeight(x, y) + ((IsBoxed(psProp->uiProp) || (psProp->uiProp == PR_FireEscapeFoot)) ? PROP_FOOT : 10))) ? 1 : 0;
				}
				else if (IsSign(psProp->uiProp))
				{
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
	AssertInt(0, iBare);
	AssertInt(0, iLit);
	AssertInt(0, iLow);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a bank in a game cell with steps, or a path, up to that side of it.
//
//////////////////////////////////////////////////////////////////////////
static bool HasStepsUp(CCityGrid* pcGrid, SInt32Vec2 sCell, ECitySide eUp)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = pcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsStepBank(psProp->uiProp) && (GetPropTurn(psProp) == eUp))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's across the top of a bank's steps, and where its foot and its top are both open to anybody they're walked up.  Nobody steps off the side of
// them.
//
//////////////////////////////////////////////////////////////////////////
static void CheckBankSteps(CCity* pcCity)
{
	static const uint16	auiEdges[] = {PR_ParkRailing, PR_ParkRailingCorner, PR_LowWall, PR_LowWallCorner, PR_BrokenWall, PR_GuardRail, PR_GuardRailCorner, PR_RazorFence, PR_RazorFenceCorner, PR_TornFence};
	CFootPaths			cPaths;
	CCityGrid*			pcGrid;
	SCityProp*			psProp;
	SInt32Vec2			sFoot;
	SInt32Vec2			sTop;
	SInt32Vec2			sBeside;
	size				uiProps;
	size				ui;
	int32				iSteps;
	int32				iAcross;
	int32				iOpen;		//With both their ends walked on.
	int32				iWalked;
	int32				iOff;
	int32				iSide;
	int32				x;
	int32				y;

	pcGrid = pcCity->GetGrid();
	InitTestPaths(&cPaths, pcCity);
	iSteps = 0;
	iAcross = 0;
	iOpen = 0;
	iWalked = 0;
	iOff = 0;
	for (y = 1; y < pcGrid->GetDepth() - 1; y++)
	{
		for (x = 1; x < pcGrid->GetWidth() - 1; x++)
		{
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				if (!HasStepsUp(pcGrid, SInt32Vec2(x, y), (ECitySide)iSide))
				{
					continue;
				}
				iSteps++;
				sTop = GetBeside(x, y, (ECitySide)iSide);
				sFoot = GetBeside(x, y, GetOppositeSide(iSide));
				for (uiProps = pcGrid->GetProps(sTop.x, sTop.y, &psProp); uiProps > 0; uiProps--, psProp++)
				{
					for (ui = 0; ui < NUM_ROWS(auiEdges); ui++)
					{
						iAcross += ((GetPlainProp(psProp->uiProp) == auiEdges[ui]) && (GetPropTurn(psProp) == GetOppositeSide(iSide))) ? 1 : 0;
					}
					iAcross += (IsHedge(psProp->uiProp) && (GetPropTurn(psProp) == GetOppositeSide(iSide))) ? 1 : 0;
				}
				if (cPaths.IsWalkable(x, y) && cPaths.IsWalkable(sTop.x, sTop.y) && cPaths.IsWalkable(sFoot.x, sFoot.y))
				{
					iOpen++;
					iWalked += (cPaths.CanStep(sFoot.x, sFoot.y, x, y) && cPaths.CanStep(x, y, sTop.x, sTop.y) && cPaths.CanStep(sTop.x, sTop.y, x, y)) ? 1 : 0;
				}
				sBeside = GetBeside(x, y, GetSideAfter(iSide));
				iOff += cPaths.CanStep(x, y, sBeside.x, sBeside.y) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2(IntToString(iSteps), " banks have steps, ", IntToString(iOpen), " of them open to anybody at both ends and ", IntToString(iWalked), " walked up", NULL);
	AssertTrue(iSteps > 100);
	AssertInt(0, iAcross);
	AssertInt(0, iOff);
	AssertTrue(iWalked > 20);
	AssertTrue(iWalked * 10 >= iOpen * 9);		//The rest are where the ground beyond isn't as high as the bank.
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A building stands in its lot against ground that's higher than its own only if there's no room for a gap, or at its front.  The pavement
// has a railing over whatever's lower, but for where it slopes.
//
//////////////////////////////////////////////////////////////////////////
void CheckGaps(CCity* pcCity)
{
	CArrayTemplate<uint8>	auiSunk;	//Of each lot.
	CCityLayout*			pcLayout;
	CCityGrid*				pcGrid;
	SLayoutLot*				psLot;
	SLayoutLot*				psNext;
	SInt32Vec2				sStep;
	SInt32Vec2				sNext;
	int32					iSide;
	int32					iRailed;
	int32					iBare;
	int32					iSunk;
	int32					iWide;
	int32					x;
	int32					y;
	bool					bWall;

	pcLayout = pcCity->GetLayout();
	pcGrid = pcCity->GetGrid();
	InitFilled(&auiSunk, pcLayout->GetLots()->NumElements(), (uint8)0);
	iRailed = 0;
	iBare = 0;
	iSunk = 0;
	for (y = 1; y < pcLayout->GetDepth() - 1; y++)
	{
		for (x = 1; x < pcLayout->GetWidth() - 1; x++)
		{
			psLot = pcLayout->GetLotAt(x, y);
			for (iSide = 0; (iSide < CS_Max) && (psLot != NULL) && !IsLineUse(psLot->eUse); iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				sNext.Init(x + sStep.x, y + sStep.y);
				psNext = pcLayout->GetLotAt(sNext.x, sNext.y);
				if ((psNext == psLot) || ((psNext != NULL) && IsLineUse(psNext->eUse)) || (pcGrid->GetGroundHeight(sNext.x, sNext.y) - pcGrid->GetGroundHeight(x, y) < GROUND_DROP) ||
					(pcGrid->GetPattern(sNext.x, sNext.y, pcGrid->GetGroundLevel(sNext.x, sNext.y) + 1).uiPattern != PATTERN_AIR))
				{
					continue;
				}
				if (pcGrid->GetPattern(x, y, pcGrid->GetGroundLevel(x, y) + 1).uiPattern == PATTERN_AIR)
				{
					if ((pcLayout->GetGround(sNext.x, sNext.y) == CG_Pavement) && (pcGrid->GetSlope(sNext.x, sNext.y) == SLOPE_FLAT) && !HasStepsUp(pcGrid, SInt32Vec2(x, y), (ECitySide)iSide))
					{
						iRailed += pcGrid->HasProps(sNext.x, sNext.y) ? 1 : 0;
						iBare += pcGrid->HasProps(sNext.x, sNext.y) ? 0 : 1;
					}
					continue;
				}
				bWall = pcGrid->HasSolid(x * PATTERN_SIZE + PATTERN_SIZE / 2 + ((sStep.x > 0) ? PATTERN_SIZE / 2 - 1 : sStep.x * PATTERN_SIZE / 2),
										 y * PATTERN_SIZE + PATTERN_SIZE / 2 + ((sStep.y > 0) ? PATTERN_SIZE / 2 - 1 : sStep.y * PATTERN_SIZE / 2), pcGrid->GetGroundHeight(x, y) + 2, 1);
				iWide = (sStep.x != 0) ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight();
				if (bWall && (iSide != psLot->eFront) && (iWide > BUILDING_NARROWEST) && (*auiSunk.Get(pcLayout->GetCell(x, y)->uiLot) == 0))
				{
					*auiSunk.Get(pcLayout->GetCell(x, y)->uiLot) = 1;
					iSunk++;
				}
			}
		}
	}
	AssertTrue(iSunk <= 3);
	AssertTrue(iRailed > 500);
	AssertTrue(iBare * 50 < iRailed);
	auiSunk.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two small cities', a whole one's with its canal and railway, and those of
// ones with every kind of building.  Between them they have some of nearly
// everything.
//
//////////////////////////////////////////////////////////////////////////
void TestPropsOfCity(void)
{
	CCity		cCity;
	int32		j;
	int32		aiProps[PR_Max];
	uint16		uiNose;
	int32		iSigns;
	int32		iNone;
	int32		iUsed;
	int32		iHung;
	int32		i;

	memset(aiProps, 0, sizeof(aiProps));
	for (i = 3; i <= 4; i++)
	{
		cCity.Init();
		MakeCity(&cCity, i, 256, 192);
		CheckCityProps(&cCity, aiProps);
		cCity.Kill();
	}
	cCity.Init();
	MakeCity(&cCity, 1);
	CheckCityProps(&cCity, aiProps);
	AssertTrue(CheckWholeWalls(&cCity) > 100);
	CheckGaps(&cCity);
	CheckBankSteps(&cCity);
	cCity.Kill();
	for (i = 1; i <= 3; i++)
	{
		cCity.Init();
		MakeCityOfKinds(&cCity, i);
		CheckCityProps(&cCity, aiProps);
		cCity.Kill();
	}

	iSigns = 0;
	for (i = PR_Sign; i < PR_Max; i++)
	{
		iSigns += aiProps[i];
	}
	AssertTrue(iSigns > 20);

	//Only a car marks each place to park, whatever comes to stand there.
	for (i = 0; i < VEHICLE_KINDS * VEHICLE_COLOURS; i++)
	{
		uiNose = GetVehicleProp((uint8)(i / VEHICLE_COLOURS), (uint8)(i % VEHICLE_COLOURS));
		AssertTrue((aiProps[uiNose] > 0) == (i == VK_Car));
		AssertInt(aiProps[uiNose], aiProps[GetOtherHalf(uiNose)]);
	}
	iHung = 0;
	for (i = 0; i < SCREEN_SHOWS; i++)
	{
		AssertInt(aiProps[PR_BigScreen + i * 2], aiProps[PR_BigScreen + i * 2 + 1]);
		iHung += aiProps[PR_BigScreen + i * 2];
	}
	AssertTrue(iHung > 2);
	for (i = PR_Gallery; i <= PR_LoadingDock; i++)
	{
		AssertTrue(aiProps[i] > 0);
	}
	for (i = PR_CablesAcross; i <= PR_Tank; i++)
	{
		AssertTrue(aiProps[i] > 0);
	}
	for (i = PR_Boxed; i < PR_NeonBowlPink; i++)
	{
		AssertTrue(aiProps[i] > 0);
	}
	for (i = 0; i < NE_Max; i++)
	{
		//Every design of neon is somewhere, in one of its colours.
		iHung = 0;
		for (j = 0; j < NEON_COLOURS; j++)
		{
			iHung += aiProps[PR_NeonBowlPink + i * NEON_COLOURS + j];
		}
		AssertTrue(iHung > 0);
	}
	AssertInt(PR_NeonBowlPink + NE_Max * NEON_COLOURS, PR_DeadBowl);

	//So is all that goes on a wall, in a room and in the slum, but for the lamp of a cell with someone in it.
	iNone = 0;
	for (i = PR_DeadBowl; i < PR_CellLampGreen; i++)
	{
		iNone += (((i < PR_PlaneLush) || (i >= PR_RugStripes)) && (aiProps[i] == 0)) ? 1 : 0;
	}
	AssertInt(1, iNone);
	AssertInt(0, aiProps[PR_CellLampRed]);

	//Most of the rest too.  No city has every kind of large tree in each size and health.
	iUsed = 0;
	for (i = 0; i < PR_Max; i++)
	{
		iUsed += (!IsLargeTree((uint16)i) && (aiProps[i] > 0)) ? 1 : 0;
	}
	AssertTrue(iUsed > (PR_Max - (PR_TreeStump - PR_PlaneLush)) * 3 / 4);
}


//////////////////////////////////////////////////////////////////////////
//
// No two buildings side by side, or across a street from each other, look
// alike, and there are walls of every sort.  A wall that isn't seen has
// nothing of its own.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingLooks(void)
{
	STestGround			sGround;
	CBuildingPlan		cPlan;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SBuildingUnit*		psUnit;
	SBuildingUnit*		psBeside;
	int32				aiFronts[WF_Max];
	int32				iAlike;
	int32				iAlikeColour;
	int32				iBeside;
	int32				iUnseen;
	int32				iWrongLook;
	int32				iFronts;
	int32				iStorey;
	int32				i;
	int32				x;
	int32				y;

	PlanTestCity(&sGround.cLayout, 3);
	InitTestGround(&sGround);
	cPlan.Init(&sGround.cLayout, &sGround.cGrid);
	cPlan.Plan();
	cBuilder.Init(&cPlan, &sGround.cLayout, &sGround.cGrid);

	memset(aiFronts, 0, sizeof(aiFronts));
	iAlike = 0;
	iAlikeColour = 0;
	iBeside = 0;
	iUnseen = 0;
	iWrongLook = 0;
	for (y = 0; y < sGround.cLayout.GetDepth() - 1; y++)
	{
		for (x = 0; x < sGround.cLayout.GetWidth() - 1; x++)
		{
			if (!cPlan.IsBuilt(x, y, 0))
			{
				continue;
			}
			psUnit = cPlan.GetUnit(x, y);
			psBeside = cPlan.IsBuilt(x + 1, y, 0) ? cPlan.GetUnit(x + 1, y) : psUnit;
			iWrongLook += ((psUnit->uiLook != LOOK_NONE) && (psUnit->uiLook < BUILDING_LOOKS)) ? 0 : 1;
			if (psBeside != psUnit)
			{
				iBeside++;
				iAlike += (psUnit->uiLook == psBeside->uiLook) ? 1 : 0;
				iAlikeColour += (GetLookTint(psUnit->uiLook) == GetLookTint(psBeside->uiLook)) ? 1 : 0;
			}
			for (iStorey = 0; iStorey < cPlan.GetStoreys(x, y); iStorey++)
			{
				if (!cBuilder.GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures) || (sFeatures.uiPart != BP_Storey))
				{
					continue;
				}
				if ((sFeatures.uiWalls & ~sFeatures.uiBlank & ((1 << CS_East) | (1 << CS_South))) == 0)
				{
					iUnseen += ((sFeatures.uiFront == WF_Dark) || IsShackStyle(sFeatures.uiStyle)) ? 0 : 1;	//A shack's only room is seen with its roof off.
				}
				else if (sFeatures.uiFront < WF_Max)
				{
					aiFronts[sFeatures.uiFront]++;
				}
			}
		}
	}
	AssertTrue(iBeside > 100);
	AssertInt(0, iWrongLook);
	AssertInt(0, iAlike);
	AssertTrue(iAlikeColour < iBeside / 10);
	AssertInt(0, iUnseen);
	iFronts = 0;
	for (i = 0; i < WF_Max; i++)
	{
		iFronts += (aiFronts[i] > 10) ? 1 : 0;
	}
	AssertInt(WF_Max, iFronts);

	cBuilder.Kill();
	cPlan.Kill();
	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
// A cell's lamp and the marks its prisoner makes are on a wall, not the bars, and mostly on one that isn't cut away.
//
//////////////////////////////////////////////////////////////////////////
static void TestCellsWalls(CCity* pcCity)
{
	const SPropShape*	psShape;
	SCityProp*			psProp;
	SInt32Vec3			sPlace;
	SInt32Vec2			sStep;
	size				uiProps;
	uint16				uiBehind;
	int32				iHung;
	int32				iLoose;
	int32				iNear;
	int32				x;
	int32				y;

	iHung = 0;
	iLoose = 0;
	iNear = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if ((psProp->uiProp != PR_CellLampGreen) && (psProp->uiProp != PR_TallyMarks))
				{
					continue;
				}
				iHung++;
				psShape = pcCity->GetGrid()->GetPropTable()->Get(psProp->uiProp);
				sPlace = pcCity->GetGrid()->GetPropPlace(x, y, psProp);
				sStep = GetSideStep((ECitySide)GetPropTurn(psProp));
				sPlace.x += (sStep.x > 0) ? psShape->asSizes[GetPropTurn(psProp)].x : Lesser(sStep.x, 0);
				sPlace.y += (sStep.y > 0) ? psShape->asSizes[GetPropTurn(psProp)].y : Lesser(sStep.y, 0);
				uiBehind = pcCity->GetGrid()->GetPatternKind(sPlace.x, sPlace.y, sPlace.z);
				iLoose += (!IsFineKindSolid(uiBehind) || (uiBehind == FK_CellBars)) ? 1 : 0;
				iNear += IsSeenSide((ECitySide)GetPropTurn(psProp)) ? 1 : 0;
			}
		}
	}
	AssertTrue(iHung > 40);
	AssertInt(0, iLoose);
	AssertTrue(iNear * 4 < iHung);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a wall between rooms meets another there's no gap between them, whichever game cell the corner's in.
//
//////////////////////////////////////////////////////////////////////////
static void TestWallCorners(CCity* pcCity)
{
	SRoomCell*	psNorth;
	SRoomCell*	psWest;
	int32		iStorey;
	int32		iCorners;
	int32		iGaps;
	int32		x;
	int32		y;
	int32		z;

	iCorners = 0;
	iGaps = 0;
	for (y = 1; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 1; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (iStorey = 0; pcCity->GetRooms()->GetCell(x, y, iStorey) != NULL; iStorey++)
			{
				psNorth = pcCity->GetRooms()->GetCell(x, y - 1, iStorey);
				psWest = pcCity->GetRooms()->GetCell(x - 1, y, iStorey);
				if ((pcCity->GetRooms()->GetCell(x, y, iStorey)->uiRoom == CITY_NONE) || (psNorth == NULL) || (psWest == NULL) || ((psNorth->uiWalls & (1 << CS_West)) == 0) || ((psWest->uiWalls & (1 << CS_North)) == 0))
				{
					continue;
				}
				iCorners++;
				z = pcCity->GetGrid()->GetGroundHeight(x, y) + iStorey * LEVELS_IN_STOREY * PATTERN_SIZE + PATTERN_SIZE / 2;
				iGaps += (pcCity->GetGrid()->GetPatternKind(x * PATTERN_SIZE, y * PATTERN_SIZE, z) == FK_Air) ? 1 : 0;
			}
		}
	}
	AssertTrue(iCorners > 1000);
	AssertInt(0, iGaps);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's glass in a wall that's seen from one side, whose next fine cell to the left, seen from there, is bare wall or nothing at all.  A wall that's
// all glass isn't a band: it has girders, and ends in a corner without one.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBareGlass(CCityGrid* pcGrid, int32 x, int32 y, int32 z, int32 iStepX, int32 iStepY, int32* piGlass)
{
	uint16	uiKind;
	int32	i;

	uiKind = pcGrid->GetPatternKind(x, y, z);
	if (((uiKind != FK_GlassPane) && (uiKind != FK_LitGlassPane) && (uiKind != FK_BlindLitGlassPane)) || (pcGrid->GetPatternKind(x + iStepX, y + iStepY, z) != FK_Air))
	{
		return false;
	}
	(*piGlass)++;
	uiKind = pcGrid->GetPatternKind(x - iStepY, y + iStepX, z);
	for (i = 1; i < PATTERN_SIZE; i++)
	{
		if ((pcGrid->GetPatternKind(x + iStepY * i, y - iStepX * i, z) == FK_SteelGirder) || (pcGrid->GetPatternKind(x - iStepX * i, y - iStepY * i, z) == FK_SteelGirder))	//Or it's seen from its end.
		{
			return false;
		}
	}
	return (uiKind == FK_Concrete) || (uiKind == FK_GlazedTile) || (uiKind == FK_RibbedConcrete) || (uiKind == FK_Air);
}


//////////////////////////////////////////////////////////////////////////
//
// A band of windows has a frame at both of its ends, in buildings and in the bridges between them.
//
//////////////////////////////////////////////////////////////////////////
static void TestBandsEnd(CCity* pcCity)
{
	CCityGrid*	pcGrid;
	int32		iGlass;
	int32		iBare;
	int32		iLevel;
	int32		x;
	int32		y;
	int32		z;
	int32		i;

	pcGrid = pcCity->GetGrid();
	iGlass = 0;
	iBare = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (iLevel = 0; iLevel < pcGrid->GetLevels(x, y); iLevel++)
			{
				z = pcGrid->GetBase(x, y) + iLevel * PATTERN_SIZE;
				for (i = 0; i < PATTERN_SIZE; i++)
				{
					iBare += IsBareGlass(pcGrid, x * PATTERN_SIZE + i, (y + 1) * PATTERN_SIZE - 1, z, 0, 1, &iGlass) ? 1 : 0;
					iBare += IsBareGlass(pcGrid, (x + 1) * PATTERN_SIZE - 1, y * PATTERN_SIZE + i, z, 1, 0, &iGlass) ? 1 : 0;
				}
			}
		}
	}
	AssertTrue(iGlass > 10000);
	AssertInt(0, iBare);
}


//////////////////////////////////////////////////////////////////////////
//
// Every cell of a police station has bars on a side.
//
//////////////////////////////////////////////////////////////////////////
void TestCellsHaveBars(void)
{
	CCity		cCity;
	SCityRoom*	psRoom;
	size		ui;
	int32		iCells;
	int32		iBarred;
	int32		iBars;
	int32		x;
	int32		y;
	int32		z;

	cCity.Init();
	MakeCity(&cCity, 1);
	iCells = 0;
	iBarred = 0;
	for (ui = 0; ui < cCity.GetRooms()->NumRooms(); ui++)
	{
		psRoom = cCity.GetRooms()->GetRoom(ui);
		if (psRoom->uiKind != RK_Cell)
		{
			continue;
		}
		iCells++;
		iBars = 0;
		z = cCity.GetGrid()->GetGroundHeight(psRoom->uiX, psRoom->uiY) + psRoom->uiStorey * LEVELS_IN_STOREY * PATTERN_SIZE + PATTERN_SIZE / 2;
		for (y = (psRoom->uiY - 1) * PATTERN_SIZE; y < (psRoom->uiY + psRoom->uiDepth + 1) * PATTERN_SIZE; y++)
		{
			for (x = (psRoom->uiX - 1) * PATTERN_SIZE; x < (psRoom->uiX + psRoom->uiWidth + 1) * PATTERN_SIZE; x++)
			{
				iBars += (cCity.GetGrid()->GetPatternKind(x, y, z) == FK_CellBars) ? 1 : 0;
			}
		}
		iBarred += (iBars >= PATTERN_SIZE / 2) ? 1 : 0;
	}
	AssertTrue(iCells >= 8);
	AssertInt(iCells, iBarred);
	TestCellsWalls(&cCity);
	TestWallCorners(&cCity);
	TestBandsEnd(&cCity);
	CheckRuns(&cCity);
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The chair that's put at a desk with it has its back away from that, whichever way round the desk is.
//
//////////////////////////////////////////////////////////////////////////
static void TestDesksChairs(void)
{
	STestGround			sGround;
	CBuildingPlan		cPlan;
	CBuildingBuilder	cBuilder;
	const SPropShape*	psShape;
	SCityProp*			psProps;
	SInt32Vec3			sDesk;
	SInt32Vec3			sChair;
	SInt32Vec2			sBack;
	uint8				uiTurn;
	size				uiProps;
	size				uiDesk;
	size				uiChair;
	int32				aiTried[CS_Max];
	int32				iFar;
	int32				iWrong;
	int32				x;
	int32				y;

	MakeTestLots(&sGround.cLayout);
	InitTestGround(&sGround);
	cPlan.Init(&sGround.cLayout, &sGround.cGrid);
	cPlan.Plan();
	cBuilder.Init(&cPlan, &sGround.cLayout, &sGround.cGrid);
	cBuilder.Build();

	memset(aiTried, 0, sizeof(aiTried));
	iWrong = 0;
	for (y = 0; y < sGround.cGrid.GetDepth(); y++)
	{
		for (x = 0; x < sGround.cGrid.GetWidth(); x++)
		{
			uiProps = sGround.cGrid.GetProps(x, y, &psProps);
			for (uiDesk = 0; uiDesk < uiProps; uiDesk++)
			{
				if ((psProps[uiDesk].uiProp != PR_Desk) && (psProps[uiDesk].uiProp != PR_TerminalDesk))
				{
					continue;
				}
				uiTurn = (uint8)(psProps[uiDesk].uiPlace >> PROP_TURN_SHIFT);
				psShape = sGround.cGrid.GetPropTable()->Get(psProps[uiDesk].uiProp);
				sDesk = sGround.cGrid.GetPropPlace(x, y, &psProps[uiDesk]);
				for (uiChair = 0; uiChair < uiProps; uiChair++)
				{
					if ((psProps[uiChair].uiProp == PR_SwivelChair) && (psProps[uiChair].uiLevel == psProps[uiDesk].uiLevel))
					{
						sChair = sGround.cGrid.GetPropPlace(x, y, &psProps[uiChair]);
						sBack = GetSideStep((ECitySide)(psProps[uiChair].uiPlace >> PROP_TURN_SHIFT));
						iFar = (sChair.x * 2 + 2 - sDesk.x * 2 - psShape->asSizes[uiTurn].x) * sBack.x + (sChair.y * 2 + 2 - sDesk.y * 2 - psShape->asSizes[uiTurn].y) * sBack.y;
						iWrong += (iFar > 0) ? 0 : 1;
						aiTried[uiTurn]++;
					}
				}
			}
		}
	}
	AssertTrue(aiTried[CS_North] > 20);
	AssertTrue(aiTried[CS_South] > 5);
	AssertInt(0, iWrong);

	cBuilder.Kill();
	cPlan.Kill();
	KillTestGround(&sGround);
}


//////////////////////////////////////////////////////////////////////////
//
// Every police station has its door on a street on a side that's seen, and blank wall over that.
//
//////////////////////////////////////////////////////////////////////////
void TestPoliceStations(void)
{
	STestGround			sGround;
	CBuildingPlan		cPlan;
	CBuildingBuilder	cBuilder;
	SBuildingFeatures	sFeatures;
	SLayoutLot*			psLot;
	SInt32Vec2			sDoor;
	SInt32Vec2			sAlong;
	uint32				uiSeed;
	size				uiLot;
	int32				iStations;
	int32				iUnseen;
	int32				iNotBlank;
	int32				i;

	iStations = 0;
	iUnseen = 0;
	iNotBlank = 0;
	for (uiSeed = 1; uiSeed <= 6; uiSeed++)
	{
		PlanTestCity(&sGround.cLayout, uiSeed);
		InitTestGround(&sGround);
		cPlan.Init(&sGround.cLayout, &sGround.cGrid);
		cPlan.Plan();
		cBuilder.Init(&cPlan, &sGround.cLayout, &sGround.cGrid);
		for (uiLot = 0; uiLot < sGround.cLayout.GetLots()->NumElements(); uiLot++)
		{
			psLot = sGround.cLayout.GetLots()->Get(uiLot);
			if (psLot->eUse != LU_Police)
			{
				continue;
			}
			iStations++;
			iUnseen += (IsSeenSide(psLot->eFront) && (psLot->eFrontRoad <= CG_Street)) ? 0 : 1;
			sDoor = cPlan.GetWallPlace(psLot, cPlan.GetBuilding(uiLot)->asUnits[0].iDoorAlong);
			sAlong = GetSideAlong(psLot->eFront);
			for (i = -1; i <= 1; i++)
			{
				memset(&sFeatures, 0, sizeof(SBuildingFeatures));
				iNotBlank += (cBuilder.GetFeatures(sDoor.x + sAlong.x * i, sDoor.y + sAlong.y * i, LEVELS_IN_STOREY, &sFeatures) && (sFeatures.uiFront == WF_Panel) && ((sFeatures.uiWalls & (1 << psLot->eFront)) != 0)) ? 0 : 1;
			}
		}
		cBuilder.Kill();
		cPlan.Kill();
		KillTestGround(&sGround);
	}
	AssertTrue(iStations >= 6);
	AssertInt(0, iUnseen);
	AssertInt(0, iNotBlank);
}


//////////////////////////////////////////////////////////////////////////
//
// Each has the law's star, in the storey over its door, and nothing else in the city has one.
//
//////////////////////////////////////////////////////////////////////////
void TestPoliceStars(void)
{
	CCity		cCity;
	SLayoutLot*	psLot;
	SCityProp*	psProps;
	SInt32Vec2	sStep;
	SInt32Vec2	sWall;
	SInt32Vec2	sFine;
	uint32		uiSeed;
	uint16		uiLot;
	size		uiProps;
	size		ui;
	int32		iStations;
	int32		iStars;
	int32		iOverDoors;
	int32		iHigh;
	int32		x;
	int32		y;

	iStations = 0;
	iStars = 0;
	iOverDoors = 0;
	for (uiSeed = 1; uiSeed <= 1; uiSeed++)
	{
		cCity.Init();
		MakeCity(&cCity, uiSeed);
		for (ui = 0; ui < cCity.GetLayout()->GetLots()->NumElements(); ui++)
		{
			iStations += (cCity.GetLayout()->GetLots()->Get(ui)->eUse == LU_Police) ? 1 : 0;
		}
		for (y = 0; y < cCity.GetGrid()->GetDepth(); y++)
		{
			for (x = 0; x < cCity.GetGrid()->GetWidth(); x++)
			{
				uiProps = cCity.GetGrid()->GetProps(x, y, &psProps);
				for (ui = 0; ui < uiProps; ui++)
				{
					if (psProps[ui].uiProp != PR_LawStar)
					{
						continue;
					}
					iStars++;
					sStep = GetSideStep((ECitySide)(psProps[ui].uiPlace >> PROP_TURN_SHIFT));		//To the wall it's on.
					sWall.Init(x + sStep.x, y + sStep.y);
					uiLot = cCity.GetLayout()->GetCell(sWall.x, sWall.y)->uiLot;
					psLot = (uiLot != CITY_NONE) ? cCity.GetLayout()->GetLots()->Get(uiLot) : NULL;
					sFine.Init(sWall.x * PATTERN_SIZE + ((sStep.x < 0) ? PATTERN_SIZE - 1 : PATTERN_SIZE / 2), sWall.y * PATTERN_SIZE + ((sStep.y < 0) ? PATTERN_SIZE - 1 : PATTERN_SIZE / 2));
					iHigh = cCity.GetGrid()->GetPropPlace(x, y, &psProps[ui]).z;
					iOverDoors += ((psLot != NULL) && (psLot->eUse == LU_Police) && (cCity.GetGrid()->GetKind(sFine.x, sFine.y, cCity.GetGrid()->GetStoreyHeight(sWall.x, sWall.y, 0) + PATTERN_SIZE / 2) == FK_Door) &&
								   (iHigh > cCity.GetGrid()->GetStoreyHeight(sWall.x, sWall.y, 1)) && (iHigh < cCity.GetGrid()->GetStoreyHeight(sWall.x, sWall.y, 2))) ? 1 : 0;
				}
			}
		}
		cCity.Kill();
	}
	AssertTrue(iStations >= 2);
	AssertInt(iStations, iStars);
	AssertInt(iStars, iOverDoors);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBuildingBuilder(void)
{
	BeginTests();

	TestBuildingTiers();
	TestLobbies();
	TestBuildingStair();
	TestBuildingSteps();
	TestBuildingsOfCity();
	TestDoorsOnHills(1);
	TestDoorsOnHills(2);
	TestDoorsOnHills(3);
	TestBuildingKinds();
	TestPropsOfCity();
	TestBuildingLooks();
	TestPoliceStations();
	TestPoliceStars();
	TestCellsHaveBars();
	TestDesksChairs();

	TestStatistics();
}

