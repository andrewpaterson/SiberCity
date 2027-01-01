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
#include "SiberCityLib/BuildingCrossings.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_STEPS_APART	37		//Game cells between the middles that are looked at.


//////////////////////////////////////////////////////////////////////////
//
// A storey more for each AREA_STEP behind the middle, and one fewer for each in front, with as many either side of it as behind.
//
//////////////////////////////////////////////////////////////////////////
static void TestStepsBack(void)
{
	int32	i;

	AssertInt(0, GetStepsBack(0));
	AssertInt(0, GetStepsBack(AREA_STEP / 2 - 1));
	AssertInt(1, GetStepsBack(AREA_STEP / 2));
	AssertInt(0, GetStepsBack(-AREA_STEP / 2));
	AssertInt(-1, GetStepsBack(-AREA_STEP / 2 - 1));
	for (i = -5 * AREA_STEP; i < 5 * AREA_STEP; i++)
	{
		AssertInt(GetStepsBack(i) + 1, GetStepsBack(i + AREA_STEP));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To the nearest storey, either way.
//
//////////////////////////////////////////////////////////////////////////
static void TestStoreysLower(void)
{
	AssertInt(0, GetStoreysLower(16, 16));
	AssertInt(0, GetStoreysLower(16, 9));
	AssertInt(1, GetStoreysLower(16, 8));
	AssertInt(2, GetStoreysLower(40, 8));
	AssertInt(0, GetStoreysLower(16, 23));
	AssertInt(-1, GetStoreysLower(16, 24));
}


//////////////////////////////////////////////////////////////////////////
//
// All of a building has as many, those further back no fewer than those in front, and what's in the middle has what was asked for.
// Nothing that's in front of the middle has more than that has.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrongLots(CCity* pcCity, CAreaSteps* pcSteps, SInt32Vec2 sMiddle)
{
	SCityLot*	psLot;
	size		ui;
	int32		iBack;
	int32		iSteps;
	int32		iWrong;
	int32		i;

	iWrong = (pcSteps->GetIndex(sMiddle.x, sMiddle.y) < pcCity->GetRecords()->NumLots()) && (pcSteps->Get(sMiddle.x, sMiddle.y) != 0) ? 1 : 0;
	for (ui = 0; ui < pcCity->GetRecords()->NumLots(); ui++)
	{
		psLot = pcCity->GetRecords()->GetLot(ui);
		if ((pcSteps->GetIndex(psLot->uiX, psLot->uiY) != ui) || (pcSteps->GetIndex(psLot->uiX + psLot->uiWidth - 1, psLot->uiY + psLot->uiDepth - 1) != ui))
		{
			continue;		//It's under a line.
		}
		iSteps = pcSteps->Get(psLot->uiX, psLot->uiY);
		iWrong += (iSteps != pcSteps->Get(psLot->uiX + psLot->uiWidth - 1, psLot->uiY + psLot->uiDepth - 1)) ? 1 : 0;
		iBack = sMiddle.x + sMiddle.y - (psLot->uiX + psLot->uiY + (psLot->uiWidth + psLot->uiDepth) / 2);
		iWrong += ((iSteps != 0) && (iSteps != GetStepsBack(iBack))) ? 1 : 0;
	}
	for (i = 1; i < 8; i++)
	{
		iWrong += ((pcSteps->GetIndex(sMiddle.x + i, sMiddle.y + i) < pcCity->GetRecords()->NumLots()) && (pcSteps->Get(sMiddle.x + i, sMiddle.y + i) > 0)) ? 1 : 0;
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Each is all there or all gone wherever the middle is: all of its own strip has the same but where the motorway goes over the
// railway, and what runs on it is shown there if it is at all.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrongLines(CCity* pcCity, Ptr<CCityArea> pArea, int32* piWhole, int32* piGone)
{
	CCityGrid*	pcGrid;
	SCityLine*	psLine;
	size		ui;
	int32		iTop;		//Fine cells: past the level that what runs on it is in.
	int32		iShown;
	int32		iCells;
	int32		iWrong;
	int32		x;
	int32		y;

	pcGrid = pcCity->GetGrid();
	iWrong = 0;
	for (ui = 0; ui < pcCity->GetRecords()->GetLines()->NumElements(); ui++)
	{
		psLine = pcCity->GetRecords()->GetLines()->Get(ui);
		if (psLine->uiKind == LK_Canal)
		{
			continue;
		}
		iTop = psLine->uiHeight + PATTERN_SIZE;
		iShown = 0;
		iCells = 0;
		for (y = psLine->uiY; y < psLine->uiY + psLine->uiDepth; y++)
		{
			for (x = psLine->uiX; x < psLine->uiX + psLine->uiWidth; x++)
			{
				iCells++;
				iShown += (pcGrid->GetGroundHeight(x, y) + pArea->GetLevelsAt(x, y) * PATTERN_SIZE >= iTop) ? 1 : 0;
			}
		}
		(*piWhole) += (iShown == iCells) ? 1 : 0;
		(*piGone) += (iShown < iCells) ? 1 : 0;
		//Where one goes over the other's shown for either.
		iWrong += ((iShown == iCells) || (iShown == 0) || (iShown <= 8 * 16)) ? 0 : 1;
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// A walkway's shown if both of its buildings are at its storey, and is cut off with the lower one.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrongCrossings(CCity* pcCity, CAreaSteps* pcSteps, SInt32Vec2 sMiddle)
{
	SRoomCrossing*	psCrossing;
	SInt32Vec2		sCell;
	size			ui;
	int32			iLower;
	int32			iWrong;
	int32			i;

	iWrong = 0;
	for (ui = 0; ui < pcCity->GetRooms()->NumCrossings(); ui++)
	{
		psCrossing = pcCity->GetRooms()->GetCrossing(ui);
		iLower = Lesser(pcSteps->Get(psCrossing->asEnds[0].x, psCrossing->asEnds[0].y), pcSteps->Get(psCrossing->asEnds[1].x, psCrossing->asEnds[1].y));
		sCell = GetCrossingCell(psCrossing, 1);
		if (pcSteps->GetIndex(sCell.x, sCell.y) == pcSteps->GetIndex(sMiddle.x, sMiddle.y))
		{
			iLower = 0;
		}
		for (i = 1; i < GetCrossingWidth(psCrossing); i++)
		{
			sCell = GetCrossingCell(psCrossing, i);
			iWrong += (pcSteps->Get(sCell.x, sCell.y) != iLower) ? 1 : 0;
		}
	}
	return iWrong;
}


/** Whether something hangs in the air over what's shown of the building it's on. **/
static int32 CountInTheAir(CCity* pcCity, Ptr<CCityArea> pArea, int32* piCut)
{
	CCityGrid*	pcGrid;
	SCityProp*	psProps;
	SInt32Vec2	sWall;
	size		uiProps;
	int32		iTop;
	int32		iWrong;
	int32		x;
	int32		y;

	pcGrid = pcCity->GetGrid();
	iWrong = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProps); uiProps > 0; uiProps--, psProps++)
			{
				sWall = GetBeside(x, y, (ECitySide)(psProps->uiPlace >> PROP_TURN_SHIFT));
				if (!IsOnWallFace(psProps->uiProp) || !pcGrid->IsInside(sWall.x, sWall.y) || (psProps->uiLevel >= pcGrid->GetGroundLevel(x, y) + pArea->GetLevelsAt(x, y)))
				{
					continue;
				}
				iTop = pcGrid->GetGroundHeight(sWall.x, sWall.y) + pArea->GetLevelsAt(sWall.x, sWall.y) * PATTERN_SIZE;
				if (pcGrid->GetPropPlace(x, y, psProps).z >= iTop)
				{
					(*piCut)++;
					iWrong += pArea->IsPropCut(x, y, psProps) ? 0 : 1;
				}
			}
		}
	}
	return iWrong;
}


/** Whether anything on the outside of a wall isn't shown when the storey it's on is, with more over it.  piBeside is for what's over all that's shown where it hangs. **/
static int32 CountMissing(CCity* pcCity, Ptr<CCityArea> pArea, int32* piBeside)
{
	CCityGrid*	pcGrid;
	SCityProp*	psProps;
	SInt32Vec2	sWall;
	SInt32Vec3	sPlace;
	size		uiProps;
	int32		iLevel;		//Of the wall's.
	int32		iWrong;
	int32		x;
	int32		y;
	bool		bBeside;

	pcGrid = pcCity->GetGrid();
	iWrong = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProps); uiProps > 0; uiProps--, psProps++)
			{
				sWall = GetBeside(x, y, (ECitySide)(psProps->uiPlace >> PROP_TURN_SHIFT));
				if (!IsOnWallFace(psProps->uiProp) || !pcGrid->IsInside(sWall.x, sWall.y) || (pcGrid->GetPattern(x, y, psProps->uiLevel).uiPattern != PATTERN_AIR))
				{
					continue;
				}
				sPlace = pcGrid->GetPropPlace(x, y, psProps);
				iLevel = (sPlace.z - pcGrid->GetBase(sWall.x, sWall.y)) >> PATTERN_SHIFT;
				if ((pcGrid->GetPattern(sWall.x, sWall.y, iLevel).uiPattern == PATTERN_AIR) || (sPlace.z < pcGrid->GetGroundHeight(sWall.x, sWall.y)) ||
					(iLevel >= pcGrid->GetGroundLevel(sWall.x, sWall.y) + pArea->GetLevelsAt(sWall.x, sWall.y) - 1))
				{
					continue;
				}
				bBeside = pArea->IsOnWallBeside(x, y, psProps);
				*piBeside += bBeside ? 1 : 0;
				iWrong += (!pArea->IsPropCut(x, y, psProps) && (bBeside || (psProps->uiLevel < pcGrid->GetGroundLevel(x, y) + pArea->GetLevelsAt(x, y)))) ? 0 : 1;
			}
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// A storey more is one more for every building, and never two, as long as what's in the middle stays on the same one.  What's under a line
// is a storey high, and goes with the line.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountPassedOver(CCity* pcCity, Ptr<CCityArea> pArea, CAreaSteps* pcSteps, SInt32Vec2 sMiddle, int32 iStorey)
{
	CArrayTemplate<int32>	aiBefore;
	SCityLot*				psLot;
	size					ui;
	int32					iLevels;
	int32					iShown;
	int32					iMore;
	int32					iWrong;

	InitFilled<int32>(&aiBefore, pcCity->GetRecords()->NumLots(), 0);
	iWrong = 0;
	for (iLevels = 1; iLevels < CITY_AREA_ALL_LEVELS; iLevels += LEVELS_IN_STOREY)
	{
		pArea->Choose(sMiddle, iLevels, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND, iStorey);
		for (ui = 0; ui < aiBefore.NumElements(); ui++)
		{
			psLot = pcCity->GetRecords()->GetLot(ui);
			iShown = pArea->GetLevelsAt(psLot->uiX, psLot->uiY);
			iMore = iShown - *aiBefore.Get(ui);
			iWrong += ((psLot->uiStoreys > 0) && (pcSteps->GetIndex(psLot->uiX, psLot->uiY) == ui) && (iLevels > 1) && (iMore != LEVELS_IN_STOREY) && ((iMore != 0) || (iShown != 1))) ? 1 : 0;
			*aiBefore.Get(ui) = iShown;
		}
	}
	aiBefore.Kill();
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Middles all over a whole city, which has a railway and a motorway, at heights from the ground floor up.
//
//////////////////////////////////////////////////////////////////////////
static void TestAreaStepsCity(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	CAreaSteps		cSteps;
	Ptr<CCityArea>	pArea;
	SInt32Vec2		sMiddle;
	int32			iMiddles;
	int32			iLevels;
	int32			iWrongLots;
	int32			iWrongLines;
	int32			iWrongCrossings;
	int32			iInTheAir;
	int32			iWhole;
	int32			iGone;
	int32			iCut;
	int32			iMissing;
	int32			iBeside;
	int32			iPassedOver;

	cCity.Init();
	MakeCity(&cCity, 1);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cSteps.Init();
	AssertTrue(cSteps.IsEmpty());
	cSteps.Make(cCity.GetGrid(), cCity.GetRecords(), cCity.GetRooms());
	AssertFalse(cSteps.IsEmpty());
	AssertTrue(cCity.GetRooms()->NumCrossings() > 0);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 64, 64);
	pArea->SetSteps(cCity.GetRecords(), cCity.GetRooms());
	iMiddles = 0;
	iWrongLots = 0;
	iWrongLines = 0;
	iWrongCrossings = 0;
	iInTheAir = 0;
	iWhole = 0;
	iGone = 0;
	iCut = 0;
	iMissing = 0;
	iBeside = 0;
	iPassedOver = 0;
	for (sMiddle.y = 5; sMiddle.y < cCity.GetGrid()->GetDepth(); sMiddle.y += TEST_STEPS_APART)
	{
		for (sMiddle.x = 3; sMiddle.x < cCity.GetGrid()->GetWidth(); sMiddle.x += TEST_STEPS_APART)
		{
			iLevels = 1 + (iMiddles % 5) * LEVELS_IN_STOREY;
			iMiddles++;
			cSteps.Find(sMiddle, iLevels, cCity.GetGrid()->GetGroundHeight(sMiddle.x, sMiddle.y));
			iWrongLots += CountWrongLots(&cCity, &cSteps, sMiddle);
			iWrongCrossings += CountWrongCrossings(&cCity, &cSteps, sMiddle);
			pArea->Show(sMiddle, iLevels);
			iWrongLines += CountWrongLines(&cCity, pArea, &iWhole, &iGone);
			iInTheAir += (iMiddles % 8 == 0) ? CountInTheAir(&cCity, pArea, &iCut) : 0;
			iMissing += (iMiddles % 8 == 0) ? CountMissing(&cCity, pArea, &iBeside) : 0;
			iPassedOver += (iMiddles % 32 == 0) ? CountPassedOver(&cCity, pArea, &cSteps, sMiddle, iMiddles / 32 % 4) : 0;
		}
	}
	gcLogger.Info2(IntToString(iMiddles), " middles: lines whole ", IntToString(iWhole), " times and gone ", IntToString(iGone), ", ", IntToString(iCut), " things over their walls, ", IntToString(iBeside), " where less is shown than of their walls", NULL);
	AssertInt(0, iWrongLots);
	AssertInt(0, iWrongLines);
	AssertInt(0, iWrongCrossings);
	AssertInt(0, iInTheAir);
	AssertInt(0, iMissing);
	AssertInt(0, iPassedOver);
	AssertTrue(iBeside > 0);
	AssertTrue(iWhole > 50);
	AssertTrue(iGone > 50);
	AssertTrue(iCut > 0);

	//All of the city's shown if all of its levels are.
	pArea->Show(SInt32Vec2(200, 200), CITY_AREA_ALL_LEVELS);
	AssertTrue(pArea->GetLevelsAt(300, 300) >= CITY_AREA_ALL_LEVELS);
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cSteps.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the area draws is what the whole city's pictures come to, as it is without steps (TestCityAreaDrawn): nothing that's
// shown is left out for being too far in front.
//
//////////////////////////////////////////////////////////////////////////
static void TestAreaStepsDrawn(void)
{
	static const int32	aaiPlaces[][3] = {{64, 48, 1}, {30, 60, 3}, {90, 20, 5}, {100, 70, 9}, {0, 0, 1}, {127, 95, 3}};
	CCity			cCity;
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	CColourPicture	cExpected;
	size			ui;

	cCity.Init();
	MakeCity(&cCity, 4, 128, 96, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 640, 480);
	pArea->SetSteps(cCity.GetRecords(), cCity.GetRooms());
	for (ui = 0; ui < sizeof(aaiPlaces) / sizeof(aaiPlaces[0]); ui++)
	{
		pArea->Show(SInt32Vec2(aaiPlaces[ui][0], aaiPlaces[ui][1]), aaiPlaces[ui][2]);
		DrawExpectedArea(cCity.GetGrid(), &cStore, pArea, &cExpected);
		AssertInt(0, CountDifferentPixels(pArea, &cExpected));
		cExpected.Kill();
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestAreaSteps(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestStepsBack();
	TestStoreysLower();
	TestAreaStepsDrawn();
	TestAreaStepsCity();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

