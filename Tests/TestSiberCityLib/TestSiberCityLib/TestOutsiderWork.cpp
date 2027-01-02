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
#include "StandardLib/Objects.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/OutsiderWork.h"
#include "SiberCityLib/SubjectCard.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_WORK_PICTURES	".." _FS_ ".." _FS_ ".." _FS_ "Pictures"
#define TEST_WORK_WIDTH		320
#define TEST_WORK_HEIGHT	320
#define TEST_WORK_DAYS		70


//////////////////////////////////////////////////////////////////////////
//
// Cradles only on weekdays, everybody home at night, each of them away on some days, and some at each kind of work on most.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkHours(COutsiderWork* pcWork)
{
	int32	aiWork[OJ_Max];
	int32	aiDays[OJ_Max];
	int32	iNights;
	int32	iWeekends;
	int32	iDay;
	size	ui;
	uint8	uiKind;

	memset(aiWork, 0, sizeof(aiWork));
	memset(aiDays, 0, sizeof(aiDays));
	iNights = 0;
	iWeekends = 0;
	for (ui = 0; ui < pcWork->NumWork(); ui++)
	{
		uiKind = pcWork->Get(ui)->uiKind;
		aiWork[uiKind]++;
		for (iDay = 1; iDay <= TEST_WORK_DAYS; iDay++)
		{
			aiDays[uiKind] += pcWork->IsAtWork(ui, iDay, 12 * 60) ? 1 : 0;
			iNights += (pcWork->IsAtWork(ui, iDay, 3 * 60) || pcWork->IsAtWork(ui, iDay, 23 * 60)) ? 1 : 0;
			iWeekends += ((uiKind == OJ_Cradle) && (iDay % 7 >= 5) && pcWork->IsAtWork(ui, iDay, 12 * 60)) ? 1 : 0;
		}
	}
	AssertInt(0, iNights);
	AssertInt(0, iWeekends);
	for (uiKind = 0; uiKind < OJ_Max; uiKind++)
	{
		AssertTrue(aiWork[uiKind] >= 5);
		AssertTrue(aiDays[uiKind] > aiWork[uiKind] * TEST_WORK_DAYS / 2);
		AssertTrue(aiDays[uiKind] < aiWork[uiKind] * TEST_WORK_DAYS * 95 / 100);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Most cradles can move.  One's at the top as its day begins and ends, never jumps, gets to the bottom and no further, and stands still at each storey.
//
//////////////////////////////////////////////////////////////////////////
static void TestCradleRounds(COutsiderWork* pcWork)
{
	bool	bMoving;
	size	ui;
	int32	iMovable;
	int32	iCradles;
	int32	iDay;
	int32	iTick;
	int32	iDown;
	int32	iWas;
	int32	iMost;
	int32	iWrong;

	iMovable = 0;
	iCradles = 0;
	iWrong = 0;
	for (ui = 0; ui < pcWork->NumWork(); ui++)
	{
		if (pcWork->Get(ui)->uiKind != OJ_Cradle)
		{
			AssertInt(0, pcWork->Get(ui)->uiDown);
			continue;
		}
		iCradles++;
		iMovable += (pcWork->Get(ui)->uiDown > 0) ? 1 : 0;
		iDay = 1;
		while ((iDay < TEST_WORK_DAYS) && !pcWork->IsAtWork(ui, iDay, 12 * 60))
		{
			iDay++;
		}
		AssertTrue(iDay < TEST_WORK_DAYS);
		iWas = 0;
		iMost = 0;
		for (iTick = 6 * 60 * TICKS_IN_MINUTE; iTick < 18 * 60 * TICKS_IN_MINUTE; iTick++)
		{
			iDown = pcWork->GetDown(ui, iDay, iTick / TICKS_IN_MINUTE, iTick % TICKS_IN_MINUTE, &bMoving);
			iWrong += (abs(iDown - iWas) <= 2 * PATTERN_SIZE * WALK_UNITS / 40) ? 0 : 1;
			iWrong += (bMoving || (iDown % (2 * PATTERN_SIZE * WALK_UNITS) == 0)) ? 0 : 1;
			iMost = (iDown > iMost) ? iDown : iMost;
			iWas = iDown;
		}
		AssertInt(0, iWas);
		AssertInt(pcWork->Get(ui)->uiDown * 2 * PATTERN_SIZE * WALK_UNITS, iMost);
	}
	AssertInt(0, iWrong);
	AssertTrue(iMovable * 4 >= iCradles * 3);
}


//////////////////////////////////////////////////////////////////////////
//
// The first of a kind that can be seen into and is worked at.  A cradle that goes down once, so that all of it is in the area.
//
//////////////////////////////////////////////////////////////////////////
static size FindTestWork(COutsiderWork* pcWork, CWorkPictures* pcPictures, uint8 uiKind, int32 iDay, size uiFrom)
{
	size	ui;

	for (ui = uiFrom; ui < pcWork->NumWork(); ui++)
	{
		if ((pcWork->Get(ui)->uiKind == uiKind) && pcWork->IsAtWork(ui, iDay, 12 * 60) && pcPictures->IsSeenInto(uiKind, pcWork->Get(ui)->uiTurn) &&
			((uiKind == OJ_Cradle) ? (pcWork->Get(ui)->uiDown == 1) : (pcWork->Get(ui)->uiTurn < 2)))
		{
			return ui;
		}
	}
	return SIZE_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of the area, or as near to it as whole game cells go.  Where it is there.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 ShowTestWork(Ptr<CCityArea> pArea, SOutsiderWork* psWork)
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sCell;
	int32		iUp;

	sCell.Init(psWork->sPlace.x / TRAFFIC_CELL, psWork->sPlace.y / TRAFFIC_CELL);
	pArea->Show(sCell, CITY_LEVELS_MAX);
	sMiddle = GetMoverPlace(pArea, psWork->sPlace);
	iUp = (TEST_WORK_HEIGHT / 2 - sMiddle.y) / (2 * CELL_HALF_HEIGHT);
	pArea->Show(SInt32Vec2(sCell.x - iUp, sCell.y - iUp), CITY_LEVELS_MAX);
	return GetMoverPlace(pArea, psWork->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels round one whoever's at it is pressed at.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWorker(CAreaMovers* pcMovers, Ptr<CCityArea> pArea, SInt32Vec2 sMiddle, uint16 uiDriver)
{
	SInt32Vec2	sPoint;
	int32		iFound;

	iFound = 0;
	for (sPoint.y = sMiddle.y - 160; sPoint.y < sMiddle.y + 120; sPoint.y++)
	{
		for (sPoint.x = sMiddle.x - 60; sPoint.x < sMiddle.x + 100; sPoint.x++)
		{
			iFound += (pcMovers->GetSeen()->FindDriverAt(pArea, sPoint) == uiDriver) ? 1 : 0;
		}
	}
	return iFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of those that no building's in front of.  SIZE_MAX for none.
//
//////////////////////////////////////////////////////////////////////////
static size FindSeenWork(CAreaMovers* pcMovers, CWorkPictures* pcPictures, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, uint8 uiKind)
{
	COutsiderWork*	pcWork;
	SInt32Vec2		sMiddle;
	size			uiWork;
	int32			iDay;
	int32			iSeen;

	pcWork = pcSimulation->GetBehaviour()->GetOutsiders();
	iDay = pcSimulation->GetBehaviour()->GetDay();
	for (uiWork = FindTestWork(pcWork, pcPictures, uiKind, iDay, 0); uiWork != SIZE_MAX; uiWork = FindTestWork(pcWork, pcPictures, uiKind, iDay, uiWork + 1))
	{
		sMiddle = ShowTestWork(pArea, pcWork->Get(uiWork));
		DrawMovers(pArea, pcMovers, pcSimulation);
		iSeen = CountWorker(pcMovers, pArea, sMiddle, (uint16)(OUTSIDER_WORK_FIRST + uiWork));
		pArea->Draw();
		if (iSeen > 20)
		{
			return uiWork;
		}
	}
	return SIZE_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's at each kind of work is seen and pressed there by day, and has a card.  Nobody is at night, when only a cradle's drawn.  Once they're
// erased the area's as it was.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkDrawn(CCity* pcCity)
{
	static const char*		aszDoing[OJ_Max] = {"Washes the windows from this cradle", "Works this crane", "Looks after this barge"};
	Ptr<CCitySimulation>	pDay;
	Ptr<CCitySimulation>	pNight;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	CWorkPictures			cPictures;
	CArrayTemplate<uint32>	auiBefore;
	CArrayTemplate<uint32>	auiUnmarked;
	CSubjectCard			cCard;
	Ptr<CCityArea>			pArea;
	COutsiderWork*			pcWork;
	SOutsiderWork*			psWork;
	SInt32Vec2				sMiddle;
	uint16					uiDriver;
	uint8					uiKind;
	size					uiWork;

	pDay = OPMalloc<CCitySimulation>(pcCity, 12 * 60, 1);
	pNight = OPMalloc<CCitySimulation>(pcCity, 3 * 60, 1);
	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cMovers.Init(pcCity->GetGrid(), &cStore, TEST_WORK_PICTURES);
	cMovers.GetProps()->SetFlames(false);
	cPictures.Init(&cStore, pcCity->GetGrid()->GetPropTable());
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, TEST_WORK_WIDTH, TEST_WORK_HEIGHT);
	pcWork = pDay->GetBehaviour()->GetOutsiders();
	AssertSize(pcWork->NumWork(), pNight->GetBehaviour()->GetOutsiders()->NumWork());
	cCard.Init();
	for (uiKind = 0; uiKind < OJ_Max; uiKind++)
	{
		uiWork = FindSeenWork(&cMovers, &cPictures, pArea, &pDay, uiKind);
		AssertTrue(uiWork != SIZE_MAX);
		if (uiWork == SIZE_MAX)
		{
			continue;
		}
		psWork = pcWork->Get(uiWork);
		uiDriver = (uint16)(OUTSIDER_WORK_FIRST + uiWork);
		sMiddle = ShowTestWork(pArea, psWork);
		KeepColours(pArea->GetImage(), &auiBefore);

		DrawMovers(pArea, &cMovers, &pDay);
		AssertTrue(CountWorker(&cMovers, pArea, sMiddle, uiDriver) > 20);
		AssertSize(0, cMovers.NumWrong());
		KeepColours(pArea->GetImage(), &auiUnmarked);
		pArea->Draw();
		AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
		cMovers.GetSeen()->SetMarkedDriver(uiDriver);
		DrawMovers(pArea, &cMovers, &pDay);
		AssertTrue(CountChangedColours(pArea->GetImage(), &auiUnmarked) > 10);
		cMovers.GetSeen()->SetMarkedDriver(BEHAVIOUR_NONE);

		DrawMovers(pArea, &cMovers, &pNight);
		AssertInt(0, CountWorker(&cMovers, pArea, sMiddle, uiDriver));
		AssertTrue((uiKind != OJ_Cradle) || (CountChangedColours(pArea->GetImage(), &auiBefore) > 400));
		pArea->Draw();
		AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));

		cCard.MakeOutsider(pDay->GetBehaviour(), uiDriver);
		AssertFalse(cCard.szName.Empty());
		AssertString(aszDoing[uiKind], cCard.cDoing.szText.Text());
		AssertString("Lives outside the city", cCard.cOwner.szText.Text());
		cCard.MakeOutsider(pNight->GetBehaviour(), uiDriver);
		AssertString("Has gone home", cCard.cDoing.szText.Text());
		auiUnmarked.Kill();
		auiBefore.Kill();
	}
	cCard.Kill();
	gcObjects.EnableValidation();
	pArea = NULL;
	cPictures.Kill();
	cMovers.Kill();
	cStore.Kill();
	pNight = NULL;
	pDay = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestOutsiderWork(void)
{
	CCity			cCity;
	COutsiderWork	cWork;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2);
	cWork.Init();
	cWork.Make(cCity.GetGrid());
	TestWorkHours(&cWork);
	TestCradleRounds(&cWork);
	cWork.Kill();
	TestWorkDrawn(&cCity);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

