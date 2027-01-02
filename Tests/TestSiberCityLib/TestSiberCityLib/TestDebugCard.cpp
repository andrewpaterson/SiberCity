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
#include "StandardLib/Objects.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/DebugCard.h"
#include "TestCityHelpers.h"


#define DEBUG_PEOPLE	1200
#define DEBUG_FROM		(12 * 60)
#define DEBUG_WIDTH		480
#define DEBUG_HEIGHT	360
#define DEBUG_EVERY		11		//Pixels from one that's pressed to the next.


//////////////////////////////////////////////////////////////////////////
//
// What a card's first line of that has, from uiFrom, or NULL.
//
//////////////////////////////////////////////////////////////////////////
static const char* FindValue(CDebugCard* pcCard, const char* szWhat, size uiFrom = 0)
{
	size	ui;

	for (ui = uiFrom; ui < pcCard->aszWhat.NumElements(); ui++)
	{
		if (pcCard->aszWhat.Get(ui)->Equals(szWhat))
		{
			return pcCard->aszValues.Get(ui)->Text();
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// False for no text at all.
//
//////////////////////////////////////////////////////////////////////////
static bool EndsWith(const char* szText, const char* szEnd)
{
	return (szText != NULL) && (strlen(szText) >= strlen(szEnd)) && (strcmp(szText + strlen(szText) - strlen(szEnd), szEnd) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the files on a card aren't there.  One that has none says so.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountMissing(CDebugCard* pcCard)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	size		ui;
	int32		iMissing;

	iMissing = 0;
	for (ui = 0; ui < pcCard->aszWhat.NumElements(); ui++)
	{
		if (pcCard->aszValues.Get(ui)->StartsWith("Pictures"))
		{
			szFile.Init(TEST_PICTURES);
			szFile.Append(pcCard->aszValues.Get(ui)->Text() + strlen("Pictures"));
			if (!cFileUtil.Exists(szFile.Text()))
			{
				gcLogger.Info2("There's no ", szFile.Text(), NULL);
				iMissing++;
			}
			szFile.Kill();
		}
	}
	return iMissing;
}


//////////////////////////////////////////////////////////////////////////
//
// Of nobody and nothing.
//
//////////////////////////////////////////////////////////////////////////
static void InitAsked(SDebugAsked* psAsked, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CAreaMovers* pcMovers)
{
	psAsked->pcArea = &pArea;
	psAsked->pcSimulation = pcSimulation;
	psAsked->pcMovers = pcMovers;
	psAsked->bPressed = false;
	psAsked->sPoint.Init(0, 0);
	psAsked->uiWho = BEHAVIOUR_NONE;
	psAsked->uiVehicle = BEHAVIOUR_NONE;
	psAsked->uiDriver = BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The fine cell that's told of at each pixel is of the kind that the city has there, and its files and those of the things are there.  Only a wall or the ground
// ends a card's things.
//
//////////////////////////////////////////////////////////////////////////
static void TestPressed(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CAreaMovers* pcMovers)
{
	CCityGrid*		pcGrid;
	CPictureStore*	pcStore;
	SAreaPicture*	psShown;
	CDebugCard		cCard;
	SDebugAsked		sAsked;
	SSeenCell		sSeen;
	CChars			szKind;
	const char*		szFine;
	int				x;
	int				y;
	int				z;
	int32			iProps;
	int32			iWalls;
	int32			iWrong;
	int32			iMissing;

	pcGrid = pcMovers->GetGrid();
	pcStore = pcMovers->GetStore();
	InitAsked(&sAsked, pArea, pcSimulation, pcMovers);
	sAsked.bPressed = true;
	cCard.Init();
	iProps = 0;
	iWalls = 0;
	iWrong = 0;
	iMissing = 0;
	for (sAsked.sPoint.y = 0; sAsked.sPoint.y < DEBUG_HEIGHT; sAsked.sPoint.y += DEBUG_EVERY)
	{
		for (sAsked.sPoint.x = 0; sAsked.sPoint.x < DEBUG_WIDTH; sAsked.sPoint.x += DEBUG_EVERY)
		{
			psShown = pArea->FindShownAt(sAsked.sPoint);
			if (psShown == NULL)
			{
				continue;
			}
			cCard.Make(&sAsked);
			iMissing += CountMissing(&cCard);
			if (pcStore->IsProp(psShown->uiPicture))
			{
				iProps++;
				iWrong += cCard.aszWhat.Get(0)->StartsWith("Prop ") && (FindValue(&cCard, "File") != NULL) ? 0 : 1;
				continue;
			}
			iWrong += EndsWith(FindValue(&cCard, "Under it"), "then bedrock") && EndsWith(FindValue(&cCard, "Water"), " m down") ? 0 : 1;
			if (!pcStore->FindSeenCell(&sSeen, psShown->uiPicture, SInt32Vec2(sAsked.sPoint.x - psShown->sPlace.x, sAsked.sPoint.y - psShown->sPlace.y)) || (sSeen.sCell.z < 0) || (pcGrid->GetSlope(psShown->uiX, psShown->uiY) != SLOPE_FLAT))
			{
				continue;
			}
			iWalls += sSeen.bTop ? 0 : 1;
			szFine = FindValue(&cCard, "Fine cell");
			szKind.Init(GetFineKind(sSeen.uiKind)->szWords);
			szKind.Append(" (")->Append((int32)sSeen.uiKind)->Append(")");
			if ((szFine == NULL) || (sscanf(szFine, "%d, %d, %d", &x, &y, &z) != 3) || (pcGrid->GetPatternKind(x, y, z) != sSeen.uiKind) || !szKind.Equals(FindValue(&cCard, "Kind")))
			{
				iWrong++;
			}
			szKind.Kill();
		}
	}
	gcLogger.Info2(IntToString(iProps), " things and ", IntToString(iWalls), " walls were pressed", NULL);
	AssertTrue(iProps > 20);
	AssertTrue(iWalls > 50);
	AssertInt(0, iWrong);
	AssertInt(0, iMissing);
	cCard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in the area is told of by their number, with how they're drawn and the files of it, and the way that whoever's walking has to go.
//
//////////////////////////////////////////////////////////////////////////
static void TestPeople(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CAreaMovers* pcMovers)
{
	CDebugCard		cCard;
	SDebugAsked		sAsked;
	SPersonShown	sShown;
	CChars			szText;
	CChars			szStart;
	int32			iShown;
	int32			iWalking;
	int32			iWrong;
	int32			iMissing;
	bool			bWay;

	InitAsked(&sAsked, pArea, pcSimulation, pcMovers);
	cCard.Init();
	iShown = 0;
	iWalking = 0;
	iWrong = 0;
	iMissing = 0;
	for (sAsked.uiWho = 0; sAsked.uiWho < pcSimulation->GetBehaviour()->NumWhos(); sAsked.uiWho++)
	{
		if (!pcSimulation->GetBehaviour()->GetPeopleShown()->GetShown(sAsked.uiWho, &sShown))
		{
			continue;
		}
		cCard.Make(&sAsked);
		szStart.Init("Person ");
		szStart.Append((int32)sAsked.uiWho)->Append(": ");
		szText.Init();
		cCard.AppendText(&szText);
		iShown++;
		iMissing += CountMissing(&cCard);
		iWrong += szText.StartsWith(szStart.Text()) && szText.Contains("\n  Pose: ") && szText.Contains("\n\nWhere and when\n") ? 0 : 1;
		iWrong += sShown.bBaby || ((FindValue(&cCard, "Frames") != NULL) && (FindValue(&cCard, "Head's file") != NULL)) ? 0 : 1;
		bWay = FindValue(&cCard, "Way") != NULL;
		iWalking += bWay ? 1 : 0;
		iWrong += (bWay == ((FindValue(&cCard, "Left") != NULL) && (FindValue(&cCard, "Stood still") != NULL) && (FindValue(&cCard, "Going to now") != NULL) && (FindValue(&cCard, "Part 1, now") != NULL))) ? 0 : 1;
		iWrong += (bWay && !pcSimulation->GetBehaviour()->GetWalkers()->IsWalking(sAsked.uiWho)) ? 1 : 0;
		if ((iShown == 1) || (bWay && (iWalking == 1)))
		{
			gcLogger.Info(szText.Text());
		}
		szText.Kill();
		szStart.Kill();
	}
	gcLogger.Info2(IntToString(iShown), " people are shown", NULL);
	AssertTrue(iShown > 20);
	AssertTrue(iWalking > 5);
	AssertInt(0, iWrong);
	AssertInt(0, iMissing);
	cCard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each that somebody has is told of, with its kind's sheet.
//
//////////////////////////////////////////////////////////////////////////
static void TestVehicles(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CAreaMovers* pcMovers)
{
	CDebugCard	cCard;
	SDebugAsked	sAsked;
	int32		iWrong;

	InitAsked(&sAsked, pArea, pcSimulation, pcMovers);
	cCard.Init();
	iWrong = 0;
	for (sAsked.uiVehicle = 0; sAsked.uiVehicle < pcSimulation->GetBehaviour()->GetVehicles()->NumVehicles(); sAsked.uiVehicle++)
	{
		cCard.Make(&sAsked);
		iWrong += cCard.aszWhat.Get(0)->StartsWith("Vehicle ") && (FindValue(&cCard, "File") != NULL) ? CountMissing(&cCard) : 1;
	}
	AssertTrue(sAsked.uiVehicle > 20);
	AssertInt(0, iWrong);
	cCard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing pressed there's only where and when, and what to start the program with to have it there again.
//
//////////////////////////////////////////////////////////////////////////
static void TestView(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CAreaMovers* pcMovers)
{
	CDebugCard	cCard;
	SDebugAsked	sAsked;

	InitAsked(&sAsked, pArea, pcSimulation, pcMovers);
	cCard.Init();
	cCard.Make(&sAsked);
	AssertString("Where and when", cCard.aszWhat.Get(0)->Text());
	AssertString("2", FindValue(&cCard, "City"));
	AssertString("day 1, 12:07, tick 210", FindValue(&cCard, "Time"));
	AssertString("SiberCity --seed 2 --time 12:00 --pass 7 --place 96,80,1", FindValue(&cCard, "Again"));
	AssertNull(FindValue(&cCard, "Pixel"));
	cCard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestDebugCard(void)
{
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	CCity					cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2, 192, 160);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, DEBUG_FROM, DEBUG_PEOPLE);
	TickMinutes(&pSimulation, 7);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	cMovers.Init(cCity.GetGrid(), &cStore, TEST_PICTURES);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, DEBUG_WIDTH, DEBUG_HEIGHT);
	pArea->Show(SInt32Vec2(96, 80), 1);
	DrawMovers(pArea, &cMovers, &pSimulation);

	TestView(pArea, &pSimulation, &cMovers);
	TestPressed(pArea, &pSimulation, &cMovers);
	pArea->Show(SInt32Vec2(60, 60), CITY_AREA_ALL_LEVELS);
	TestPressed(pArea, &pSimulation, &cMovers);
	TestPeople(pArea, &pSimulation, &cMovers);
	TestVehicles(pArea, &pSimulation, &cMovers);

	pArea = NULL;
	cMovers.Kill();
	cStore.Kill();
	pSimulation = NULL;
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

