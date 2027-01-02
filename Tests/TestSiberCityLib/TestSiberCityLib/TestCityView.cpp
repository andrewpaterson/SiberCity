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
#include <stdlib.h>
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityChoice.h"
#include "SiberCityLib/CityClock.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CitySights.h"
#include "SiberCityLib/CityView.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_VIEW_TALL		1900	//Pixels: nearly as high as a tower's top is over its ground.
#define TEST_VIEW_WIDTH		160
#define TEST_VIEW_NEAR		20		//Game cells from the middle that someone who can't be seen may be.
#define TEST_VIEW_PEOPLE	300


//////////////////////////////////////////////////////////////////////////
//
// There are as many levels again as there were before a storey was looked down into, however many storeys were since, and they
// // can be changed by hand meanwhile.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityViewStoreys(CCityGrid* pcGrid)
{
	CCityView	cView;

	cView.Init(SInt32Vec2(10, 20), 15);
	AssertInt(15, cView.GetLevels());
	AssertInt(CITY_VIEW_NO_STOREY, cView.GetStorey());
	AssertFalse(cView.IsMoved());

	cView.ShowStorey(CITY_VIEW_NO_STOREY);
	AssertInt(15, cView.GetLevels());
	AssertFalse(cView.IsMoved());

	cView.ShowStorey(2);
	AssertInt(2 * LEVELS_IN_STOREY + 1, cView.GetLevels());
	AssertInt(2, cView.GetStorey());
	AssertTrue(cView.IsMoved());

	cView.ShowStorey(0);
	AssertInt(1, cView.GetLevels());
	cView.ShowStorey(CITY_VIEW_NO_STOREY);
	AssertInt(15, cView.GetLevels());
	AssertInt(CITY_VIEW_NO_STOREY, cView.GetStorey());

	//Whoever's followed stays on the same storey, so what's chosen by hand is kept until they leave it.
	cView.ShowStorey(1);
	cView.ChooseLevels(9, true);
	AssertInt(9, cView.GetLevels());
	AssertInt(1, cView.GetStorey());
	cView.ShowStorey(1);
	AssertInt(9, cView.GetLevels());
	cView.ShowStorey(CITY_VIEW_NO_STOREY);
	AssertInt(15, cView.GetLevels());

	//With nobody followed what's chosen by hand stays.
	cView.ShowStorey(1);
	cView.ChooseLevels(9, false);
	AssertInt(CITY_VIEW_NO_STOREY, cView.GetStorey());
	cView.ShowStorey(CITY_VIEW_NO_STOREY);
	AssertInt(9, cView.GetLevels());

	//They're over its building's ground until the view's moved.
	cView.ShowStorey(3, 24);
	AssertInt(24, cView.GetGround());
	cView.SetDrawn(pcGrid);
	cView.ShowStorey(3, 24);
	AssertFalse(cView.IsMoved());
	cView.ShowStorey(3, 32);
	AssertTrue(cView.IsMoved());
	cView.MoveTo(SInt32Vec2(11, 20), SInt32Vec2(0, 0));
	AssertInt(CITY_AREA_OWN_GROUND, cView.GetGround());
	cView.ShowStorey(CITY_VIEW_NO_STOREY, 32);
	AssertInt(CITY_AREA_OWN_GROUND, cView.GetGround());

	//Whole storeys at a time, looked down into, whichever way it's changed.
	cView.Init(SInt32Vec2(10, 20), 3);
	cView.ChooseLevels(cView.GetLevels() + 1, false);
	AssertInt(5, cView.GetLevels());
	cView.ChooseLevels(cView.GetLevels() - 1, false);
	AssertInt(3, cView.GetLevels());
	cView.ChooseLevels(CITY_VIEW_ALL_LEVELS - 1, false);
	AssertInt(CITY_VIEW_ALL_LEVELS, cView.GetLevels());
	cView.ChooseLevels(cView.GetLevels() - 1, false);
	AssertInt(CITY_VIEW_ALL_LEVELS - 2, cView.GetLevels());

	cView.ChooseLevels(0, false);
	AssertInt(-1, cView.GetLevels());
	cView.ChooseLevels(1, false);
	cView.ChooseLevels(CITY_VIEW_ALL_LEVELS + 7, false);
	AssertInt(CITY_VIEW_ALL_LEVELS, cView.GetLevels());
}


//////////////////////////////////////////////////////////////////////////
//
// Every way down under the ground a storey at a time, and back up, by hand and for somebody.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityViewUnderGround(CCityGrid* pcGrid)
{
	CCityView	cView;
	CCityView	cSaved;
	SSavedView	sSaved;
	int32		iWrong;
	int32		i;

	cView.Init(SInt32Vec2(10, 20), 3);
	iWrong = 0;
	for (i = 1; i >= CITY_AREA_DEEPEST; i -= LEVELS_IN_STOREY)
	{
		cView.ChooseLevels(cView.GetLevels() - 1, false);
		iWrong += ((cView.GetLevels() == i) && (cView.IsUnderGround() == (i < 1))) ? 0 : 1;
	}
	AssertInt(0, iWrong);
	AssertInt(CITY_AREA_DEEPEST, cView.GetLevels());
	cView.ChooseLevels(cView.GetLevels() - 1, false);
	AssertInt(CITY_AREA_DEEPEST, cView.GetLevels());
	cView.SetDrawn(pcGrid);
	AssertInt(CITY_AREA_DEEPEST, cView.GetLevels());
	for (i = CITY_AREA_DEEPEST + LEVELS_IN_STOREY; i <= 3; i += LEVELS_IN_STOREY)
	{
		cView.ChooseLevels(cView.GetLevels() + 1, false);
		iWrong += (cView.GetLevels() == i) ? 0 : 1;
	}
	AssertInt(0, iWrong);

	//It stays down as it's moved, and is saved there.
	cView.ChooseLevels(-3, false);
	cView.MoveTo(SInt32Vec2(30, 20), SInt32Vec2(0, 0));
	AssertInt(-3, cView.GetLevels());
	cView.GetSaved(&sSaved);
	cSaved.Init(SInt32Vec2(0, 0), 1);
	cSaved.SetSaved(&sSaved);
	AssertInt(-3, cSaved.GetLevels());
	AssertTrue(cSaved.IsUnderGround());
	AssertInt(CITY_VIEW_NO_STOREY, cSaved.GetStorey());

	//It's the ground storey that it comes up to, and it's nowhere else if it was over the ground.
	cView.ComeUp();
	AssertInt(1, cView.GetLevels());
	AssertFalse(cView.IsUnderGround());
	cView.ChooseLevels(9, false);
	cView.ComeUp();
	AssertInt(9, cView.GetLevels());

	//Whoever's on a storey is gone to from down there, and it isn't gone back down once they've left it.
	cView.ChooseLevels(-5, false);
	cView.ShowStorey(2);
	AssertInt(2 * LEVELS_IN_STOREY + 1, cView.GetLevels());
	cView.ShowStorey(CITY_VIEW_NO_STOREY);
	AssertInt(1, cView.GetLevels());

	//A storey that's under the ground is one like any other.
	cView.ChooseLevels(9, false);
	cView.ShowStorey(-1, 24);
	AssertInt(-1, cView.GetLevels());
	AssertInt(-1, cView.GetStorey());
	AssertInt(24, cView.GetGround());
	AssertInt(0, cView.GetMiddleStorey());
	cView.SetDrawn(pcGrid);
	cView.ShowStorey(-1, 24);
	AssertFalse(cView.IsMoved());
	cView.ShowStorey(-2, 24);
	AssertInt(-3, cView.GetLevels());
	cView.ShowStorey(CITY_VIEW_NO_STOREY);
	AssertInt(9, cView.GetLevels());
	cView.ShowStorey(-1, 24);
	cView.ComeUp();
	AssertInt(9, cView.GetLevels());
	AssertInt(CITY_VIEW_NO_STOREY, cView.GetStorey());

	//Looked at by hand while somebody who's upstairs is followed, until they go to another storey.
	cView.ShowStorey(3);
	cView.ChooseLevels(-1, true);
	cView.SetDrawn(pcGrid);
	cView.ShowStorey(3);
	AssertInt(-1, cView.GetLevels());
	AssertFalse(cView.IsMoved());
	cView.ShowStorey(2);
	AssertInt(2 * LEVELS_IN_STOREY + 1, cView.GetLevels());

	//What's behind has a storey fewer first, one at a time.
	cView.Init(SInt32Vec2(10, 20), 15);
	cView.ShowStorey(2);
	cView.ChooseLevels(1, false);
	AssertInt(2, cView.GetMiddleStorey());
	cView.ChooseLevels(0, false);
	AssertInt(1, cView.GetMiddleStorey());
	AssertInt(1, cView.GetLevels());
	cView.ChooseLevels(0, false);
	AssertInt(0, cView.GetMiddleStorey());
	AssertInt(1, cView.GetLevels());
	cView.ChooseLevels(0, false);
	AssertInt(-1, cView.GetLevels());
}


//////////////////////////////////////////////////////////////////////////
//
// What the steps are from stays on its storey whatever's chosen by hand, and comes down to the ground as the view's moved.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityViewMiddle(CCityGrid* pcGrid, CPictureStore* pcStore)
{
	Ptr<CCityArea>	pArea;
	CCityView		cView;
	int32			i;

	pArea = OTMalloc<CCityArea>(pcGrid, pcStore, TEST_VIEW_WIDTH, TEST_VIEW_WIDTH);
	cView.Init(SInt32Vec2(40, 40), 1);
	for (i = 0; i < 4; i++)
	{
		cView.ChooseLevels(cView.GetLevels() + 1, false);
		AssertInt(0, cView.GetMiddleStorey());
	}
	cView.ShowStorey(3);
	AssertInt(3, cView.GetMiddleStorey());
	cView.ChooseLevels(cView.GetLevels() + 1, false);
	AssertInt(9, cView.GetLevels());
	AssertInt(3, cView.GetMiddleStorey());

	//Five game cells are a storey, however few at a time.
	cView.MoveBy(pArea, 1, 1);
	cView.MoveBy(pArea, 1, 1);
	AssertInt(3, cView.GetMiddleStorey());
	cView.MoveBy(pArea, 1, 1);
	AssertInt(2, cView.GetMiddleStorey());
	cView.MoveBy(pArea, -30, -30);
	AssertInt(0, cView.GetMiddleStorey());

	//Once there's only a ground floor what's behind comes down too, but not behind someone who's followed: it's under the ground next.
	cView.ShowStorey(CITY_VIEW_NO_STOREY);
	cView.ShowStorey(2);
	cView.ChooseLevels(1, false);
	cView.SetDrawn(pcGrid);
	cView.ChooseLevels(0, true);
	AssertInt(2, cView.GetMiddleStorey());
	AssertInt(-1, cView.GetLevels());
	cView.ChooseLevels(1, true);
	cView.SetDrawn(pcGrid);
	cView.ChooseLevels(0, false);
	AssertInt(1, cView.GetMiddleStorey());
	AssertInt(1, cView.GetLevels());
	AssertTrue(cView.IsMoved());
	cView.ChooseLevels(0, false);
	cView.ChooseLevels(0, false);
	AssertInt(0, cView.GetMiddleStorey());

	//Whoever's followed is gone back to.
	cView.ShowStorey(4);
	cView.MoveBy(pArea, 50, 50);
	AssertInt(0, cView.GetMiddleStorey());
	cView.ShowStorey(4);
	AssertInt(4, cView.GetMiddleStorey());
	cView.ShowStorey(CITY_VIEW_NO_STOREY);
	AssertInt(0, cView.GetMiddleStorey());
}


//////////////////////////////////////////////////////////////////////////
//
// It's only to be drawn again if it isn't there already, and never further out than the city's edge.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityViewMoves(CCityGrid* pcGrid)
{
	CCityView	cView;
	CCityView	cSaved;
	SSavedView	sView;
	SSavedView	sAgain;

	cView.Init(SInt32Vec2(10, 20), 15);
	cView.MoveTo(SInt32Vec2(10, 20), SInt32Vec2(0, 0));
	cView.SetLevels(15);
	AssertFalse(cView.IsMoved());
	cView.MoveTo(SInt32Vec2(10, 20), SInt32Vec2(0, 1));
	AssertTrue(cView.IsMoved());
	cView.SetDrawn(pcGrid);
	AssertFalse(cView.IsMoved());
	AssertInt(1, cView.GetOffset().y);

	cView.MoveTo(SInt32Vec2(-20, 25), SInt32Vec2(0, 1));
	AssertTrue(cView.IsMoved());
	AssertInt(-20, cView.GetMiddle().x);
	cView.SetDrawn(pcGrid);
	AssertInt(0, cView.GetMiddle().x);
	AssertInt(25, cView.GetMiddle().y);
	cView.MoveTo(SInt32Vec2(10000, 10000), SInt32Vec2(0, 1));
	cView.SetDrawn(pcGrid);
	AssertInt(pcGrid->GetWidth() - 1, cView.GetMiddle().x);
	AssertInt(pcGrid->GetDepth() - 1, cView.GetMiddle().y);

	cView.SetLevels(CITY_VIEW_ALL_LEVELS + 7);
	cView.SetDrawn(pcGrid);
	AssertInt(CITY_VIEW_ALL_LEVELS, cView.GetLevels());
	cView.SetMoved();
	AssertTrue(cView.IsMoved());

	//What's saved of it is all of it.
	memset(&sView, 0, sizeof(SSavedView));
	memset(&sAgain, 0, sizeof(SSavedView));
	cView.ShowStorey(3, 7, SInt32Vec2(40, 50));
	cView.GetSaved(&sView);
	cSaved.Init(SInt32Vec2(0, 0), 1);
	cSaved.SetSaved(&sView);
	AssertTrue(cSaved.IsMoved());
	AssertInt(3, cSaved.GetStorey());
	AssertInt(7, cSaved.GetGround());
	AssertInt(40, cSaved.GetOpened().x);
	AssertInt(cView.GetMiddle().y, cSaved.GetMiddle().y);
	AssertInt(cView.GetLevels(), cSaved.GetLevels());
	cSaved.GetSaved(&sAgain);
	AssertInt(0, memcmp(&sView, &sAgain, sizeof(SSavedView)));
}


//////////////////////////////////////////////////////////////////////////
//
// A tower's top by the city's far edges can be brought into the middle, as far up as the levels that are shown, and there's nowhere else that the
// view goes past the city.  What's moved up comes back down the same way, and comes down by itself with the levels.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityViewOver(CCity* pcCity, CPictureStore* pcStore)
{
	static const int32	aaiFrom[][2] = {{0, 0}, {3, 1}, {0, 70}, {80, 0}, {5, 40}};
	Ptr<CCityArea>		pArea;
	CCityView			cView;
	CCityView			cBefore;
	SInt32Vec2			sPlace;
	size				ui;

	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, TEST_VIEW_WIDTH, TEST_VIEW_WIDTH);
	for (ui = 0; ui < sizeof(aaiFrom) / sizeof(aaiFrom[0]); ui++)
	{
		//Where the top of a building there would be comes down by what it's moved up.
		cView.Init(SInt32Vec2(aaiFrom[ui][0], aaiFrom[ui][1]), CITY_VIEW_ALL_LEVELS);
		cBefore = cView;
		cView.MoveFrom(pArea, &cBefore, SInt32Vec2(0, -TEST_VIEW_TALL));
		AssertTrue(cView.IsMoved());
		cView.SetDrawn(pcCity->GetGrid());
		pArea->Choose(cView.GetMiddle(), cView.GetLevels(), cView.GetOffset(), cView.GetGround());
		sPlace = pArea->GetPlace(aaiFrom[ui][0], aaiFrom[ui][1], pcCity->GetGrid()->GetGroundHeight(aaiFrom[ui][0], aaiFrom[ui][1]));
		AssertTrue(abs(sPlace.y - TEST_VIEW_WIDTH / 2 - TEST_VIEW_TALL) <= LEVEL_HEIGHT);
		AssertTrue(abs(sPlace.x + CELL_HALF_WIDTH - TEST_VIEW_WIDTH / 2) <= CELL_HALF_WIDTH);

		cBefore = cView;
		cView.MoveFrom(pArea, &cBefore, SInt32Vec2(0, TEST_VIEW_TALL));
		AssertTrue((abs(cView.GetMiddle().x - aaiFrom[ui][0]) <= 1) && (abs(cView.GetMiddle().y - aaiFrom[ui][1]) <= 1));

		//No further up than the highest building would go, and no further than is shown.
		cView.MoveFrom(pArea, &cView, SInt32Vec2(0, -20000));
		AssertTrue((cView.GetOffset().y >= -(CITY_VIEW_ALL_LEVELS * LEVEL_HEIGHT)) && (cView.GetOffset().y < -TEST_VIEW_TALL / 2));
		cView.SetLevels(5);
		cView.KeepOver(pArea);
		AssertTrue((cView.GetOffset().y >= -5 * LEVEL_HEIGHT - CELL_HALF_HEIGHT) && (cView.GetOffset().y < 0));
		cView.SetLevels(1);
		cView.KeepOver(pArea);
		AssertTrue(abs(cView.GetOffset().y) <= LEVEL_HEIGHT);
	}

	//Not with only the ground's level, nor past the near edges or the corners at the sides.
	cView.Init(SInt32Vec2(0, 0), 1);
	cView.MoveFrom(pArea, &cView, SInt32Vec2(0, -TEST_VIEW_TALL));
	AssertTrue(abs(cView.GetOffset().y) <= LEVEL_HEIGHT);
	cView.Init(SInt32Vec2(pcCity->GetGrid()->GetWidth() - 1, pcCity->GetGrid()->GetDepth() - 1), CITY_VIEW_ALL_LEVELS);
	cView.MoveFrom(pArea, &cView, SInt32Vec2(0, TEST_VIEW_TALL));
	AssertTrue(abs(cView.GetOffset().y) <= LEVEL_HEIGHT);
	cView.Init(SInt32Vec2(0, pcCity->GetGrid()->GetDepth() - 1), CITY_VIEW_ALL_LEVELS);
	cView.MoveFrom(pArea, &cView, SInt32Vec2(-TEST_VIEW_TALL, 0));
	AssertTrue(abs(cView.GetOffset().x) <= 2 * CELL_HALF_WIDTH);
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
}


/** The area as it's looked at now. **/
static void ShowView(CCityView* pcView, CCityGrid* pcGrid, Ptr<CCityArea> pArea)
{
	pcView->SetDrawn(pcGrid);
	pArea->SetOpened(pcView->GetOpened());
	pArea->Show(pcView->GetMiddle(), pcView->GetLevels(), pcView->GetOffset(), pcView->GetGround(), pcView->GetMiddleStorey());
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever can be seen is in the middle of the area, on the storey they're on if they're in a room, and wherever anyone else is
// // is near it.  High up by the city's northern edges that's past the city, and the view comes back from there.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityViewPeople(CCity* pcCity, CPictureStore* pcStore)
{
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CCityBehaviour*			pcPeople;
	CCityView				cView;
	SPersonShown			sPerson;
	SInt32Vec2				sPlace;
	SInt32Vec2				sCell;
	SInt32Vec2				sMiddle;
	int32					iWho;
	int32					iStep;
	int32					iIndoors;
	int32					iOutside;
	int32					iHidden;
	int32					iEdge;
	int32					iOff;
	int32					iWrongStorey;
	int32					iFar;
	int32					iAway;
	int32					iUnseen;
	int32					iWrongEdge;
	bool					bEdge;
	SInt32Vec2				sOffset;
	CCityView				cBack;
	CCityView				cPressed;
	SInt32Vec3				sWhere;
	int32					iWrongPressed;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60);
	//Every object is checked each time one is added in a debug build, which is too slow for an area's pictures, so they're
	//checked once at the end.
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, TEST_VIEW_WIDTH, TEST_VIEW_WIDTH);
	pArea->SetSteps(pcCity->GetRecords(), pcCity->GetRooms());
	pcPeople = pSimulation->GetBehaviour();
	cView.Init(SInt32Vec2(pcCity->GetGrid()->GetWidth() / 2, pcCity->GetGrid()->GetDepth() / 2), CITY_VIEW_ALL_LEVELS);
	ShowView(&cView, pcCity->GetGrid(), pArea);
	iStep = Greater(1, (int32)pcPeople->NumWhos() / TEST_VIEW_PEOPLE);  //From all over the city.
	iIndoors = 0;
	iOutside = 0;
	iHidden = 0;
	iEdge = 0;
	iOff = 0;
	iUnseen = 0;
	iWrongEdge = 0;
	iWrongStorey = 0;
	iWrongPressed = 0;
	iFar = 0;
	iAway = 0;
	for (iWho = 0; iWho < (int32)pcPeople->NumWhos(); iWho += iStep)
	{
		cView.GoToPerson(&pSimulation, pArea, (uint16)iWho, false, false);
		ShowView(&cView, pcCity->GetGrid(), pArea);
		//Whoever's pressed has the same storey shown, and the view stays where it is.
		cPressed.Init(SInt32Vec2(5, 7), CITY_VIEW_ALL_LEVELS);
		if (cPressed.ShowStoreyOf(&pSimulation, (uint16)iWho, false, &sWhere))
		{
			iWrongPressed += ((cPressed.GetStorey() == cView.GetStorey()) && (cPressed.GetLevels() == cView.GetLevels())) ? 0 : 1;
			iWrongPressed += (cPressed.IsMoved() == (cPressed.GetStorey() != CITY_VIEW_NO_STOREY)) ? 0 : 1;
		}
		iWrongPressed += ((cPressed.GetMiddle().x == 5) && (cPressed.GetMiddle().y == 7)) ? 0 : 1;
		if (pcPeople->GetPeopleShown()->GetShown((uint16)iWho, &sPerson))
		{
			sPlace = GetMoverPlace(pArea, sPerson.sPlace);
			iOff += ((abs(sPlace.x - TEST_VIEW_WIDTH / 2) > 1) || (abs(sPlace.y - TEST_VIEW_WIDTH / 2) > 1)) ? 1 : 0;
			iUnseen += (pArea->GetDepths()->Get(TEST_VIEW_WIDTH / 2, TEST_VIEW_WIDTH / 2) == 0) ? 1 : 0;
			sOffset = cView.GetOffset();
			cBack = cView;
			cBack.ComeBack();
			bEdge = (cBack.GetOffset().x != sOffset.x) || (cBack.GetOffset().y != sOffset.y);
			iEdge += bEdge ? 1 : 0;
			iWrongEdge += (bEdge == cBack.IsMoved()) ? 0 : 1;
			iWrongEdge += (!bEdge || (cBack.GetMiddle().x == 0) || (cBack.GetMiddle().y == 0)) ? 0 : 1;
			sPlace.Init(sPerson.sPlace.x / WALK_UNITS, sPerson.sPlace.y / WALK_UNITS);
			if (pSimulation->GetWays()->GetRoomAt(MakeCityPlace(sPlace, sPerson.iStorey)) != CITY_NONE)
			{
				iIndoors++;
				iWrongStorey += ((cView.GetStorey() == sPerson.iStorey) && (cView.GetLevels() == sPerson.iStorey * LEVELS_IN_STOREY + 1)) ? 0 : 1;
				//Theirs is the one that's open, however high the ground behind it is, and not one that they're drawn over from a bed by its wall.
				iWrongStorey += (pArea->GetLevelsAt(sPlace.x >> PATTERN_SHIFT, sPlace.y >> PATTERN_SHIFT) == sPerson.iStorey * LEVELS_IN_STOREY + 1) ? 0 : 1;
				iAway += (pcCity->GetGrid()->GetGroundHeight(cView.GetMiddle().x, cView.GetMiddle().y) != cView.GetGround()) ? 1 : 0;
			}
			else
			{
				iOutside++;
				iWrongStorey += ((cView.GetStorey() == CITY_VIEW_NO_STOREY) && (cView.GetLevels() == CITY_VIEW_ALL_LEVELS)) ? 0 : 1;
				cView.GoToPerson(&pSimulation, pArea, (uint16)iWho, false, true);  //With no building in the way.
				iWrongStorey += (cView.GetStorey() == (sPerson.bRaised ? CITY_VIEW_NO_STOREY : sPerson.iStorey)) ? 0 : 1;
			}
		}
		else
		{
			iHidden++;
			sMiddle = cView.GetMiddle();
			sCell = GetPlaceCell(pcPeople->GetWalkers()->IsWalking((uint16)iWho) ? pcPeople->GetWalkers()->GetPlace((uint16)iWho) : pcPeople->GetPlace((uint16)iWho));
			iFar += ((abs(sCell.x - sMiddle.x) > TEST_VIEW_NEAR) || (abs(sCell.y - sMiddle.y) > TEST_VIEW_NEAR)) ? 1 : 0;
			cView.ChooseLevels(-3, false);  //It comes up for them.
			cView.GoToPerson(&pSimulation, pArea, (uint16)iWho, true, false);
			iWrongStorey += (cView.GetLevels() == 1) ? 0 : 1;
			cView.ChooseLevels(CITY_VIEW_ALL_LEVELS, false);
			iFar += ((cView.GetMiddle().x == sCell.x) && (cView.GetMiddle().y == sCell.y)) ? 0 : 1;
		}
	}
	gcLogger.Info2("Looked at ", IntToString(iIndoors), " in rooms, ", IntToString(iOutside), " outside and ", IntToString(iHidden), " who can't be seen, with ", IntToString(iEdge), " past the edge", NULL);
	AssertTrue(iIndoors > 0);
	AssertTrue(iOutside > 0);
	AssertTrue(iEdge > 0);
	AssertInt(0, iOff);
	AssertInt(0, iUnseen);
	AssertInt(0, iWrongEdge);
	AssertInt(0, iWrongStorey);
	AssertInt(0, iWrongPressed);
	AssertInt(0, iFar);
	AssertTrue(iAway > 0);

	//A room's storey is looked down into, and a building that isn't gone into is shown whole.
	cView.ShowStorey(CITY_VIEW_NO_STOREY);
	iWho = 0;
	while ((iWho < (int32)pcPeople->NumWhos()) && (!pcPeople->GetPeopleShown()->GetShown((uint16)iWho, &sPerson) || (pSimulation->GetWays()->GetRoomAt(pcPeople->GetPlace((uint16)iWho)) == CITY_NONE)))
	{
		iWho++;
	}
	AssertTrue(iWho < (int32)pcPeople->NumWhos());
	cView.GoToPlace(&pSimulation, pArea, pcPeople->GetPlace((uint16)iWho));
	AssertInt(GetPlaceStorey(pcPeople->GetPlace((uint16)iWho)), cView.GetStorey());
	cView.GoToPlace(&pSimulation, pArea, GetInsideOf(pcCity->GetRecords()->GetLot(0)));
	AssertInt(CITY_VIEW_NO_STOREY, cView.GetStorey());
	AssertInt(CITY_VIEW_ALL_LEVELS, cView.GetLevels());
	AssertInt(0, cView.GetOffset().x);
	cView.ChooseLevels(-1, false);
	cView.GoToPlace(&pSimulation, pArea, GetInsideOf(pcCity->GetRecords()->GetLot(0)));
	AssertInt(1, cView.GetLevels());

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
}


//////////////////////////////////////////////////////////////////////////
//
// A city goes on by the window's time and its speed, and by one tick at a time if it's steady.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityClock(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityClock				cClock;
	int32					iFrom;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, TEST_VIEW_PEOPLE);
	iFrom = pSimulation->GetTicks();
	cClock.Init();
	AssertInt(1, cClock.GetSpeed());
	AssertInt(CITY_CLOCK_TICK, cClock.GetWait(false));
	AssertTrue(cClock.GetWait(true) < CITY_CLOCK_TICK);
	AssertFalse(cClock.IsDrawingDue());

	//Half way to the next tick, and then there.
	AssertFalse(cClock.Pass(&pSimulation, CITY_CLOCK_TICK / 2 + 1));
	AssertInt(iFrom, pSimulation->GetTicks());
	AssertTrue((cClock.GetPart() > 0.5f) && (cClock.GetPart() < 0.6f));
	AssertTrue(cClock.IsDrawingDue());
	cClock.SetDrawn();
	AssertFalse(cClock.IsDrawingDue());
	AssertTrue(cClock.Pass(&pSimulation, CITY_CLOCK_TICK / 2 + 1));
	AssertInt(iFrom + 1, pSimulation->GetTicks());
	AssertLong(CITY_CLOCK_TICK / 2 * 2 + 2, cClock.GetAnimated());

	//Twice as fast, what moves is found every other tick.
	cClock.Init();
	cClock.ChangeSpeed(1);
	AssertInt(2, cClock.GetSpeed());
	AssertFalse(cClock.Pass(&pSimulation, CITY_CLOCK_TICK / 2 + 1));
	AssertInt(iFrom + 2, pSimulation->GetTicks());
	AssertTrue(cClock.Pass(&pSimulation, CITY_CLOCK_TICK / 2 + 1));
	AssertInt(iFrom + 3, pSimulation->GetTicks());

	//No faster or slower than there is.
	cClock.ChangeSpeed(-100);
	AssertInt(1, cClock.GetSpeed());
	cClock.ChangeSpeed(100);
	iFrom = cClock.GetSpeed();
	cClock.ChangeSpeed(1);
	AssertInt(iFrom, cClock.GetSpeed());
	cClock.ChooseSpeed(2);
	AssertInt(2, cClock.GetChosenSpeed());
	AssertInt(3, cClock.GetSpeed());

	cClock.Init();
	cClock.SetSteady(true);
	iFrom = pSimulation->GetTicks();
	AssertTrue(cClock.Pass(&pSimulation, 10000));
	AssertInt(iFrom + 1, pSimulation->GetTicks());
	AssertTrue(cClock.GetPart() == 1.0f);

	AssertFalse(cClock.IsStopped());
	cClock.StopOrGo();
	AssertTrue(cClock.IsStopped());
	cClock.StopOrGo();
	AssertFalse(cClock.IsStopped());
}


//////////////////////////////////////////////////////////////////////////
//
// Only one thing's chosen at a time, and whoever's followed can be somebody else.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityChoice(CCity* pcCity, CPictureStore* pcStore)
{
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CAreaMovers				cMovers;
	CCityChoice				cChoice;
	SCitySight				sSight;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, TEST_VIEW_PEOPLE);
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, TEST_VIEW_WIDTH, TEST_VIEW_WIDTH);
	pArea->Choose(SInt32Vec2(90, 80), CITY_VIEW_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	cMovers.Init(pcCity->GetGrid(), pcStore, NULL);
	cMovers.Find(pArea, &pSimulation, 0);
	cChoice.Init(&cMovers);
	AssertFalse(cChoice.IsAny());
	AssertFalse(cChoice.IsFollowing());

	cChoice.Choose(3);
	AssertTrue(cChoice.IsAny());
	AssertInt(3, cChoice.GetWho());
	cChoice.Follow(4);
	AssertInt(3, cChoice.GetWho());
	AssertInt(4, cChoice.GetFollowed());

	cChoice.ChooseVehicle(0);
	AssertTrue(cChoice.IsAny());
	AssertInt(BEHAVIOUR_NONE, cChoice.GetWho());
	AssertInt(4, cChoice.GetFollowed());
	cChoice.Choose(BEHAVIOUR_NONE);
	AssertFalse(cChoice.IsAny());

	//Off the area there's nobody and nothing.
	cChoice.Choose(3);
	cChoice.ChooseAt(pArea, pSimulation->GetBehaviour(), SInt32Vec2(-100, -100));
	AssertInt(BEHAVIOUR_NONE, cChoice.GetWho());

	memset(&sSight, 0, sizeof(sSight));
	sSight.uiKind = SG_Dancing;
	AssertFalse(cChoice.IsAtSight());
	cChoice.SetSight(&sSight);
	AssertTrue(cChoice.IsAtSight());
	cChoice.Follow(BEHAVIOUR_NONE);
	AssertFalse(cChoice.IsAtSight());
	AssertFalse(cChoice.IsFollowing());

	cChoice.Kill();
	pArea = NULL;
	cMovers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityView(void)
{
	CCity			cCity;
	CPictureStore	cStore;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2, 192, 160);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);

	TestCityViewStoreys(cCity.GetGrid());
	TestCityViewUnderGround(cCity.GetGrid());
	TestCityViewMiddle(cCity.GetGrid(), &cStore);
	TestCityViewMoves(cCity.GetGrid());
	TestCityViewOver(&cCity, &cStore);
	TestCityViewPeople(&cCity, &cStore);
	TestCityClock(&cCity);
	TestCityChoice(&cCity, &cStore);

	cStore.Kill();
	cCity.Kill();
	ObjectsKill(false);
	TestStatistics();
}
