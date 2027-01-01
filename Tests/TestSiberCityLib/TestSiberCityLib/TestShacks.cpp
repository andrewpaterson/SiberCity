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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/BuildingPlan.h"
#include "SiberCityLib/FineKind.h"
#include "SiberCityLib/LineBuilder.h"
#include "SiberCityLib/PeoplePlan.h"
#include "SiberCityLib/Props.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define SHACKS_CITY		448		//Game cells, each way, so that there's a motorway.
#define SHACK_TOP			28		//Fine cells from the ground: over its aerial.
#define SHACK_ROOF_HIGHEST	8		//Fine cells over its ceiling that its roof's within.
#define SHACK_UNDER_DECK	40		//And under the motorway's deck, that's over three storeys.


//Where somebody has put one up.
enum EShackPlace
{
	SHP_Lot,		//On a vacant lot,
	SHP_Under,		//under the motorway,
	SHP_Roof,		//or on a roof.

	SHP_Max,
};


static const char* const	gaszShackPlaces[] = {"on vacant lots", "under the motorway", "on roofs"};


//////////////////////////////////////////////////////////////////////////
//
// Where a room is a shack of its own, or SHP_Max if it's a flat in a stack or no shack at all.
//
//////////////////////////////////////////////////////////////////////////
static EShackPlace GetShackPlace(STestCity* psCity, SCityRoom* psRoom)
{
	SLayoutLot*		psLot;

	psLot = psCity->cCity.GetLayout()->GetLots()->Get(psRoom->uiLot);
	if (psRoom->uiKind != RK_Shack)
	{
		return SHP_Max;
	}
	if (psRoom->uiStorey == 0)
	{
		return (psLot->eUse == LU_Vacant) ? SHP_Lot : ((psLot->eUse == LU_Undercroft) ? SHP_Under : SHP_Max);
	}
	return (psLot->eUse != LU_Stack) ? SHP_Roof : SHP_Max;
}


//////////////////////////////////////////////////////////////////////////
//
// There are some in all three places, each is a home that can be got into from the street, and somebody lives in nearly all of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestShacksLivedIn(STestCity* psCity)
{
	CPeoplePlan				cPeople;
	CArrayTemplate<uint8>	auiPeople;		//By dwelling.
	SCityRoom*				psRoom;
	EShackPlace				ePlace;
	uint16					uiArea;
	size					ui;
	int32					aiShacks[SHP_Max];
	int32					aiReached[SHP_Max];
	int32					aiLivedIn[SHP_Max];
	int32					iNobodys;
	int32					i;

	cPeople.Init();
	cPeople.Make(&psCity->cHomes, 1, 1000000);
	InitFilled(&auiPeople, psCity->cHomes.NumDwellings(), (uint8)0);
	for (ui = 0; ui < cPeople.NumHouseholds(); ui++)
	{
		if (cPeople.GetHousehold(ui)->uiDwelling < auiPeople.NumElements())
		{
			*auiPeople.Get(cPeople.GetHousehold(ui)->uiDwelling) = cPeople.GetHousehold(ui)->uiPeople;
		}
	}

	memset(aiShacks, 0, sizeof(aiShacks));
	memset(aiReached, 0, sizeof(aiReached));
	memset(aiLivedIn, 0, sizeof(aiLivedIn));
	iNobodys = 0;
	for (ui = 0; ui < psCity->cCity.GetRooms()->NumRooms(); ui++)
	{
		psRoom = psCity->cCity.GetRooms()->GetRoom(ui);
		ePlace = GetShackPlace(psCity, psRoom);
		if (ePlace == SHP_Max)
		{
			continue;
		}
		aiShacks[ePlace]++;
		if (psRoom->uiHome == CITY_NONE)
		{
			iNobodys++;
			continue;
		}
		uiArea = psCity->cHomes.GetAreaOf(psRoom->uiHome);
		if (uiArea < auiPeople.NumElements())
		{
			aiReached[ePlace]++;
			aiLivedIn[ePlace] += (*auiPeople.Get(uiArea) > 0) ? 1 : 0;
		}
	}
	AssertInt(0, iNobodys);
	for (i = 0; i < SHP_Max; i++)
	{
		gcLogger.Info2(IntToString(aiShacks[i]), " shacks ", gaszShackPlaces[i], ": ", IntToString(aiReached[i]), " can be got into, and somebody lives in ", IntToString(aiLivedIn[i]), NULL);
		AssertTrue(aiShacks[i] >= 10);
		AssertTrue(aiReached[i] * 20 >= aiShacks[i] * 19);
		AssertTrue(aiLivedIn[i] * 10 >= aiReached[i] * 8);
	}
	auiPeople.Kill();
	cPeople.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those under the motorway leave its piers alone and have air over them, and most of all shacks have a stove's pipe or an aerial on their roof.
//
//////////////////////////////////////////////////////////////////////////
static void TestShacksFit(STestCity* psCity)
{
	CCityGrid*	pcGrid;
	CCityRooms*	pcRooms;
	SCityProp*	psProp;
	uint8		uiRoomKind;
	size		uiProps;
	int32		iPiers;
	int32		iTouching;
	int32		iShackCells;
	int32		iTops;
	int32		x;
	int32		y;
	int32		z;

	pcGrid = psCity->cCity.GetGrid();
	pcRooms = psCity->cCity.GetRooms();
	iPiers = 0;
	iTouching = 0;
	iShackCells = 0;
	iTops = 0;
	for (y = 0; y < psCity->cCity.GetLayout()->GetDepth(); y++)
	{
		for (x = 0; x < psCity->cCity.GetLayout()->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				iTops += ((psProp->uiProp == PR_ShackStovePipe) || (psProp->uiProp == PR_ShackAerial)) ? 1 : 0;
				psProp++;
			}
			uiRoomKind = (psCity->cCity.GetLayout()->GetLotAt(x, y) != NULL) ? pcRooms->GetKind(x, y, 0) : (uint8)RK_None;
			if ((uiRoomKind != RK_Shack) || (psCity->cCity.GetLayout()->GetLotAt(x, y)->eUse != LU_Undercroft))
			{
				continue;
			}
			iShackCells++;
			iPiers += IsMotorwayPier(psCity->cCity.GetLayout(), x, y) ? 1 : 0;
			for (z = SHACK_TOP; z < SHACK_UNDER_DECK; z++)
			{
				iTouching += (pcGrid->GetKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, pcGrid->GetStoreyHeight(x, y, 0) + z) != FK_Air) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iPiers);
	AssertInt(0, iTouching);
	AssertTrue(iShackCells >= 40);
	AssertTrue(iTops >= 40);
}


//////////////////////////////////////////////////////////////////////////
//
// Fine cells from a shack's ceiling to over its roof there, or 0 if it has none.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetShackTop(CCityGrid* pcGrid, int32 xFine, int32 yFine, int32 iCeiling)
{
	int32	z;

	for (z = SHACK_ROOF_HIGHEST; z > 0; z--)
	{
		if (IsShackRoof(pcGrid->GetKind(xFine, yFine, iCeiling + z - 1)))
		{
			return z;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's what a shack's put up with: sheets, a small window in a frame, or a plain door.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOfShack(uint16 uiKind)
{
	return IsShackSheet(uiKind) || (uiKind == FK_WindowFrame) || (uiKind == FK_GlassPane) || (uiKind == FK_LitGlassPane) || (uiKind == FK_SteelGirder) || (uiKind == FK_Door);
}


//////////////////////////////////////////////////////////////////////////
//
// A shack of any of the three places has one roof, of sheets, that goes down all one way with nothing of its walls going up past it, and its
// walls are of sheets too.
//
//////////////////////////////////////////////////////////////////////////
static void TestShacksSheets(STestCity* psCity)
{
	CCityGrid*	pcGrid;
	CCityRooms*	pcRooms;
	SCityRoom*	psRoom;
	SInt32Vec2	sBeside;
	size		ui;
	int32		aiShacks[SHP_Max];
	int32		aiFalls[CS_Max];
	int32		iCeiling;
	int32		iFalls;			//A bit for each side that any of it steps down to.
	int32		iDown;
	int32		iTop;
	int32		iFlat;
	int32		iTurned;
	int32		iBroken;
	int32		iParapets;
	int32		iOdd;
	int32		iSide;
	int32		iAlong;
	int32		x;
	int32		y;
	int32		z;
	int32		xFine;
	int32		yFine;

	pcGrid = psCity->cCity.GetGrid();
	pcRooms = psCity->cCity.GetRooms();
	memset(aiShacks, 0, sizeof(aiShacks));
	memset(aiFalls, 0, sizeof(aiFalls));
	iFlat = 0;
	iTurned = 0;
	iBroken = 0;
	iParapets = 0;
	iOdd = 0;
	for (ui = 0; ui < pcRooms->NumRooms(); ui++)
	{
		psRoom = pcRooms->GetRoom(ui);
		if ((GetShackPlace(psCity, psRoom) == SHP_Max) || (Greater(psRoom->uiWidth, psRoom->uiDepth) > SHACK_LARGEST))
		{
			continue;
		}
		aiShacks[GetShackPlace(psCity, psRoom)]++;
		iFalls = 0;
		for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
		{
			for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
			{
				if (pcRooms->GetRoomAt(x, y, psRoom->uiStorey) != ui)
				{
					continue;
				}
				iCeiling = pcGrid->GetStoreyHeight(x, y, psRoom->uiStorey + 1);
				for (iAlong = 0; iAlong < PATTERN_SIZE * PATTERN_SIZE; iAlong++)
				{
					xFine = x * PATTERN_SIZE + iAlong % PATTERN_SIZE;
					yFine = y * PATTERN_SIZE + iAlong / PATTERN_SIZE;
					iTop = GetShackTop(pcGrid, xFine, yFine, iCeiling);
					iFlat += (iTop == 0) ? 1 : 0;
					iParapets += IsShackSheet(pcGrid->GetKind(xFine, yFine, iCeiling + iTop)) ? 1 : 0;
					for (iSide = 0; iSide < CS_Max; iSide++)
					{
						sBeside = GetBeside(xFine, yFine, (ECitySide)iSide);
						if ((sBeside.x >= 0) && (sBeside.y >= 0) && (pcRooms->GetRoomAt(sBeside.x / PATTERN_SIZE, sBeside.y / PATTERN_SIZE, psRoom->uiStorey) == ui))
						{
							iDown = iTop - GetShackTop(pcGrid, sBeside.x, sBeside.y, iCeiling);
							iFalls |= (iDown > 0) ? (1 << iSide) : 0;
							iBroken += (iDown > 1) ? 1 : 0;
						}
					}
				}
				for (iSide = 0; iSide < CS_Max; iSide++)
				{
					sBeside = GetBeside(x, y, (ECitySide)iSide);
					for (iAlong = 0; (iAlong < PATTERN_SIZE) && (pcRooms->GetRoomAt(sBeside.x, sBeside.y, psRoom->uiStorey) != ui); iAlong++)
					{
						xFine = x * PATTERN_SIZE + (IsAlongX((ECitySide)iSide) ? ((iSide == CS_East) ? PATTERN_SIZE - 1 : 0) : iAlong);
						yFine = y * PATTERN_SIZE + (IsAlongX((ECitySide)iSide) ? iAlong : ((iSide == CS_South) ? PATTERN_SIZE - 1 : 0));
						for (z = pcGrid->GetStoreyHeight(x, y, psRoom->uiStorey) + 1; z < iCeiling; z++)
						{
							iOdd += IsOfShack(pcGrid->GetKind(xFine, yFine, z)) ? 0 : 1;
						}
					}
				}
			}
		}
		iTurned += ((iFalls == 0) || ((iFalls & (iFalls - 1)) != 0)) ? 1 : 0;
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			aiFalls[iSide] += ((iFalls & (1 << iSide)) != 0) ? 1 : 0;
		}
	}
	AssertInt(0, iFlat);
	AssertInt(0, iTurned);
	AssertInt(0, iBroken);
	AssertInt(0, iParapets);
	AssertInt(0, iOdd);
	AssertTrue((aiShacks[SHP_Lot] >= 10) && (aiShacks[SHP_Under] >= 10) && (aiShacks[SHP_Roof] >= 10));
	AssertTrue((aiFalls[CS_North] > 0) && (aiFalls[CS_East] > 0) && (aiFalls[CS_South] > 0) && (aiFalls[CS_West] > 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing of a building there for some way down: no lower step of the same roof.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOpenDown(CCityGrid* pcGrid, int32 x, int32 y, int32 iTop)
{
	int32	z;

	for (z = iTop; z > iTop - SHACK_ROOF_HIGHEST; z--)
	{
		if (pcGrid->GetPatternKind(x, y, z) != FK_Air)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The roofs of shacks and of stacks go out past their walls and round their corners, by two fine cells or more, unless something else is in the way.
//
//////////////////////////////////////////////////////////////////////////
static void TestEaves(STestCity* psCity)
{
	CCityGrid*	pcGrid;
	SInt32Vec2	sFine;
	SInt32Vec2	sOut;
	uint16		uiKind;
	int32		aiEdges[2];		//Of sheets and of tins.
	int32		aiCovered[2];
	int32		aiCorners[2];
	int32		aiRound[2];
	int32		iCells;
	int32		iTins;
	int32		iTop;
	int32		iSide;
	int32		x;
	int32		y;
	int32		z;
	bool		bOpen;
	bool		bOpenNext;

	pcGrid = psCity->cCity.GetGrid();
	memset(aiEdges, 0, sizeof(aiEdges));
	memset(aiCovered, 0, sizeof(aiCovered));
	memset(aiCorners, 0, sizeof(aiCorners));
	memset(aiRound, 0, sizeof(aiRound));
	iCells = pcGrid->GetWidth();
	for (y = 1; y < pcGrid->GetDepth() - 1; y++)
	{
		for (x = 1; x < iCells - 1; x++)
		{
			iTop = pcGrid->GetGroundHeight(x, y) + pcGrid->GetLevels(x, y) * PATTERN_SIZE;
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				//The fine cell in the corner between that side and the next.
				sFine.Init(x * PATTERN_SIZE + (((iSide == CS_North) || (iSide == CS_East)) ? PATTERN_SIZE - 1 : 0), y * PATTERN_SIZE + (((iSide == CS_East) || (iSide == CS_South)) ? PATTERN_SIZE - 1 : 0));
				for (z = iTop; (z > iTop - PATTERN_SIZE) && (pcGrid->GetPatternKind(sFine.x, sFine.y, z) == FK_Air); z--)
				{
				}
				uiKind = pcGrid->GetPatternKind(sFine.x, sFine.y, z);
				if ((uiKind != FK_ShackRoof) && (uiKind != FK_ShackRoofAcross) && (uiKind != FK_TinRoof))
				{
					continue;
				}
				iTins = (uiKind == FK_TinRoof) ? 1 : 0;
				sOut = GetSideStep((ECitySide)iSide);
				bOpen = IsOpenDown(pcGrid, sFine.x + sOut.x, sFine.y + sOut.y, z);
				aiEdges[iTins] += bOpen ? 1 : 0;
				aiCovered[iTins] += (bOpen && (pcGrid->GetKind(sFine.x + sOut.x * 2, sFine.y + sOut.y * 2, z) != FK_Air)) ? 1 : 0;
				sOut = GetSideStep(GetSideAfter(iSide));
				bOpenNext = IsOpenDown(pcGrid, sFine.x + sOut.x, sFine.y + sOut.y, z);
				if (bOpen && bOpenNext)
				{
					sOut.Init(sOut.x + GetSideStep((ECitySide)iSide).x, sOut.y + GetSideStep((ECitySide)iSide).y);
					aiCorners[iTins]++;
					aiRound[iTins] += (pcGrid->GetKind(sFine.x + sOut.x * 2, sFine.y + sOut.y * 2, z) != FK_Air) ? 1 : 0;
				}
			}
		}
	}
	for (iTins = 0; iTins < 2; iTins++)
	{
		gcLogger.Info2((iTins == 0) ? "Shacks: " : "Stacks: ", IntToString(aiCovered[iTins]), " of ", IntToString(aiEdges[iTins]), " edges have eaves and ", IntToString(aiRound[iTins]), " of ", IntToString(aiCorners[iTins]), " corners", NULL);
		AssertTrue(aiEdges[iTins] > 100);
		AssertTrue(aiCorners[iTins] > 50);
		AssertTrue(aiCovered[iTins] * 100 >= aiEdges[iTins] * 95);
		AssertTrue(aiRound[iTins] * 100 >= aiCorners[iTins] * 90);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestShacks(void)
{
	STestCity	sCity;

	BeginTests();
	ObjectsInit();

	InitTestCity(&sCity, 1, SHACKS_CITY, SHACKS_CITY);
	TestShacksLivedIn(&sCity);
	TestShacksFit(&sCity);
	TestShacksSheets(&sCity);
	TestEaves(&sCity);
	KillTestCity(&sCity);

	ObjectsKill(false);
	TestStatistics();
}

