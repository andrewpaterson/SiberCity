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
#include <stdlib.h>
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


#define TEST_CITY_WIDTH		128
#define TEST_CITY_DEPTH		96
#define TEST_CITY_PEOPLE	600


//////////////////////////////////////////////////////////////////////////
//
// How many steps every game cell is from one of them, looking at all of
// them again and again until nothing changes.  -1 where none lead there.
//
//////////////////////////////////////////////////////////////////////////
void CountStepsFrom(CFootPaths* pcPaths, SInt32Vec2 sFrom, CArrayTemplate<int32>* paiSteps)
{
	SInt32Vec2	sStep;
	int32*		piSteps;
	int32*		piNext;
	int32		x;
	int32		y;
	int32		iSide;
	bool		bChanged;

	paiSteps->Init();
	paiSteps->AddNum(TEST_CITY_WIDTH * TEST_CITY_DEPTH);
	for (x = 0; x < TEST_CITY_WIDTH * TEST_CITY_DEPTH; x++)
	{
		*paiSteps->Get(x) = -1;
	}
	*paiSteps->Get(sFrom.y * TEST_CITY_WIDTH + sFrom.x) = 0;
	do
	{
		bChanged = false;
		for (y = 0; y < TEST_CITY_DEPTH; y++)
		{
			for (x = 0; x < TEST_CITY_WIDTH; x++)
			{
				piSteps = paiSteps->Get(y * TEST_CITY_WIDTH + x);
				for (iSide = 0; (*piSteps >= 0) && (iSide < CS_Max); iSide++)
				{
					sStep = GetSideStep((ECitySide)iSide);
					if (pcPaths->IsWalkable(x + sStep.x, y + sStep.y))
					{
						piNext = paiSteps->Get((y + sStep.y) * TEST_CITY_WIDTH + x + sStep.x);
						if ((*piNext < 0) || (*piNext > *piSteps + 1))
						{
							*piNext = *piSteps + 1;
							bChanged = true;
						}
					}
				}
			}
		}
	}
	while (bChanged);
}


//////////////////////////////////////////////////////////////////////////
//
// Ways are as short as they can be, every step is to the game cell beside
// the last and can be walked on, and there's none where there's none.
//
//////////////////////////////////////////////////////////////////////////
void TestFootPathsWays(void)
{
	static const int32			aaiFrom[][2] = {{0, 0}, {63, 40}, {127, 95}};
	CCityMaker					cMaker;
	CFootPaths					cPaths;
	CArrayTemplate<int32>		aiSteps;
	CArrayTemplate<SInt32Vec2>	asWay;
	SInt32Vec2					sFrom;
	SInt32Vec2					sTo;
	size						uiFrom;
	size						ui;
	int32						iSteps;
	int32						iWrong;
	int32						iWays;
	int32						iCell;

	cMaker.Init();
	cMaker.Make(4, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	cPaths.Init();
	cPaths.Make(&cMaker.mcLayout, &cMaker.mcGrid);
	asWay.Init();
	iWrong = 0;
	iWays = 0;
	AssertFalse(cPaths.IsWalkable(-1, 0));
	AssertFalse(cPaths.IsWalkable(0, TEST_CITY_DEPTH));
	for (uiFrom = 0; uiFrom < sizeof(aaiFrom) / sizeof(aaiFrom[0]); uiFrom++)
	{
		//The first that can be walked on from there.
		iCell = aaiFrom[uiFrom][1] * TEST_CITY_WIDTH + aaiFrom[uiFrom][0];
		for (; !cPaths.IsWalkable(iCell % TEST_CITY_WIDTH, iCell / TEST_CITY_WIDTH); iCell = (iCell + 1) % (TEST_CITY_WIDTH * TEST_CITY_DEPTH))
		{
		}
		sFrom.Init(iCell % TEST_CITY_WIDTH, iCell / TEST_CITY_WIDTH);
		CountStepsFrom(&cPaths, sFrom, &aiSteps);
		for (iCell = 0; iCell < TEST_CITY_WIDTH * TEST_CITY_DEPTH; iCell += 2)
		{
			sTo.Init(iCell % TEST_CITY_WIDTH, iCell / TEST_CITY_WIDTH);
			iSteps = *aiSteps.Get(iCell);
			if (cPaths.FindWay(&asWay, sFrom, sTo) != (iSteps >= 0))
			{
				iWrong++;
				continue;
			}
			if (iSteps >= 0)
			{
				iWays++;
				iWrong += (asWay.NumElements() != (size)iSteps + 1) ? 1 : 0;
				iWrong += ((asWay.Get(0)->x != sFrom.x) || (asWay.Get(0)->y != sFrom.y) || (asWay.Tail()->x != sTo.x) || (asWay.Tail()->y != sTo.y)) ? 1 : 0;
				for (ui = 1; ui < asWay.NumElements(); ui++)
				{
					iWrong += (abs(asWay.Get(ui)->x - asWay.Get(ui - 1)->x) + abs(asWay.Get(ui)->y - asWay.Get(ui - 1)->y) != 1) ? 1 : 0;
					iWrong += cPaths.IsWalkable(asWay.Get(ui)->x, asWay.Get(ui)->y) ? 0 : 1;
				}
			}
		}
		aiSteps.Kill();
	}
	AssertInt(0, iWrong);
	AssertTrue(iWays > 500);
	asWay.Kill();
	cPaths.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever someone keeps to, they step inside the game cell, on something
// and with nothing solid where they are.
//
//////////////////////////////////////////////////////////////////////////
void TestFootPathsSpots(void)
{
	CCityMaker	cMaker;
	CFootPaths	cPaths;
	SInt32Vec2	sCell;
	SInt32Vec2	sKeep;
	SInt32Vec3	sSpot;
	int32		iOutside;
	int32		iIn;
	int32		iFloating;
	int32		iMoved;
	int32		x;
	int32		y;
	int32		z;
	int32		iFeet;

	cMaker.Init();
	cMaker.Make(4, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	cPaths.Init();
	cPaths.Make(&cMaker.mcLayout, &cMaker.mcGrid);
	iOutside = 0;
	iIn = 0;
	iFloating = 0;
	iMoved = 0;
	for (sCell.y = 0; sCell.y < TEST_CITY_DEPTH; sCell.y++)
	{
		for (sCell.x = 0; sCell.x < TEST_CITY_WIDTH; sCell.x++)
		{
			if (!cPaths.IsWalkable(sCell.x, sCell.y))
			{
				continue;
			}
			sKeep.Init(2 + sCell.x % 4, 2 + sCell.y % 4);
			sSpot = cPaths.GetSpot(sCell, sKeep);
			x = sSpot.x / WALK_UNITS;
			y = sSpot.y / WALK_UNITS;
			iOutside += ((x / PATTERN_SIZE != sCell.x) || (y / PATTERN_SIZE != sCell.y)) ? 1 : 0;
			iMoved += ((x % PATTERN_SIZE != sKeep.x) || (y % PATTERN_SIZE != sKeep.y)) ? 1 : 0;
			iFeet = (sSpot.z + WALK_UNITS / 2) / WALK_UNITS;
			for (z = 1; z < PERSON_HEIGHT; z++)
			{
				iIn += IsFineKindSolid(cMaker.mcGrid.GetKind(x, y, iFeet + z)) ? 1 : 0;
			}
			iFloating += (IsFineKindSolid(cMaker.mcGrid.GetKind(x, y, iFeet - 1)) || IsFineKindSolid(cMaker.mcGrid.GetKind(x, y, iFeet - 2))) ? 0 : 1;
		}
	}
	AssertInt(0, iOutside);
	AssertInt(0, iIn);
	AssertInt(0, iFloating);
	AssertTrue(iMoved > 0);
	cPaths.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Through a whole day: everyone with work gets to it and home again, and
// those on their way are on what can be walked on, going no faster than
// they can.
//
//////////////////////////////////////////////////////////////////////////
void TestSimulationDay(void)
{
	CCityMaker					cMaker;
	CCitySimulation				cSimulation;
	CFootPaths					cPaths;
	CArrayTemplate<SInt32Vec3>	asBefore;
	CArrayTemplate<uint8>		auiWorked;
	SCityPerson*				psPerson;
	SInt32Vec3*					psBefore;
	size						ui;
	int32						iTick;
	int32						iWrong;
	int32						iWalking;
	int32						iWithout;

	cMaker.Init();
	cMaker.Make(4, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	cPaths.Init();
	cPaths.Make(&cMaker.mcLayout, &cMaker.mcGrid);
	cSimulation.Init();
	cSimulation.Make(&cMaker, 0, TEST_CITY_PEOPLE);
	AssertSize(TEST_CITY_PEOPLE, cSimulation.NumPeople());
	AssertSize(TEST_CITY_PEOPLE, cSimulation.NumDoing(PD_AtHome));

	asBefore.Init();
	asBefore.AddNum(TEST_CITY_PEOPLE);
	auiWorked.Init();
	auiWorked.AddNum(TEST_CITY_PEOPLE);
	auiWorked.Zero();
	iWrong = 0;
	iWalking = 0;
	for (iTick = 0; iTick < SIMULATION_MINUTES_IN_DAY * SIMULATION_TICKS_IN_MINUTE; iTick++)
	{
		for (ui = 0; ui < TEST_CITY_PEOPLE; ui++)
		{
			*asBefore.Get(ui) = cSimulation.GetPerson(ui)->sPlace;
		}
		cSimulation.Tick();
		for (ui = 0; ui < TEST_CITY_PEOPLE; ui++)
		{
			psPerson = cSimulation.GetPerson(ui);
			if (psPerson->uiDoing == PD_AtWork)
			{
				*auiWorked.Get(ui) = 1;
			}
			if ((psPerson->uiStep != 0) && !psPerson->asWay.IsEmpty())
			{
				psBefore = asBefore.Get(ui);
				iWalking++;
				iWrong += cPaths.IsWalkable(psPerson->sPlace.x / (PATTERN_SIZE * WALK_UNITS), psPerson->sPlace.y / (PATTERN_SIZE * WALK_UNITS)) ? 0 : 1;
				iWrong += ((psPerson->uiWalked > psPerson->uiPace) &&
						   ((abs(psPerson->sPlace.x - psBefore->x) > psPerson->uiPace) || (abs(psPerson->sPlace.y - psBefore->y) > psPerson->uiPace))) ? 1 : 0;
			}
		}
		iWrong += (cSimulation.NumDoing(PD_AtHome) + cSimulation.NumDoing(PD_ToWork) + cSimulation.NumDoing(PD_AtWork) + cSimulation.NumDoing(PD_ToHome) != TEST_CITY_PEOPLE) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertTrue(iWalking > TEST_CITY_PEOPLE * 100);
	AssertInt(2, cSimulation.GetDay());
	AssertInt(0, cSimulation.GetMinute());
	AssertSize(TEST_CITY_PEOPLE, cSimulation.NumDoing(PD_AtHome));
	iWithout = 0;
	for (ui = 0; ui < TEST_CITY_PEOPLE; ui++)
	{
		iWithout += ((cSimulation.GetPerson(ui)->uiWork != CITY_NONE) != (*auiWorked.Get(ui) != 0)) ? 1 : 0;
	}
	AssertInt(0, iWithout);

	auiWorked.Kill();
	asBefore.Kill();
	cSimulation.Kill();
	cPaths.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same city goes the same way, and one begun in the morning has
// people already on theirs.
//
//////////////////////////////////////////////////////////////////////////
void TestSimulationSame(void)
{
	CCityMaker		cMaker;
	CCitySimulation	acSimulations[2];
	SCityPerson*	psFirst;
	SCityPerson*	psSecond;
	CChars			szTime;
	size			ui;
	int32			i;
	int32			iDifferent;

	cMaker.Init();
	cMaker.Make(4, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	for (i = 0; i < 2; i++)
	{
		acSimulations[i].Init();
		acSimulations[i].Make(&cMaker, 8 * 60 + 5, TEST_CITY_PEOPLE);
	}
	szTime.Init();
	acSimulations[0].AppendTime(&szTime);
	AssertString("day 1, 08:05", szTime.Text());
	szTime.Kill();
	AssertTrue(acSimulations[0].NumDoing(PD_ToWork) > 0);

	for (i = 0; i < 1500; i++)
	{
		acSimulations[0].Tick();
		acSimulations[1].Tick();
	}
	iDifferent = 0;
	for (ui = 0; ui < TEST_CITY_PEOPLE; ui++)
	{
		psFirst = acSimulations[0].GetPerson(ui);
		psSecond = acSimulations[1].GetPerson(ui);
		iDifferent += ((psFirst->uiDoing != psSecond->uiDoing) || (psFirst->sPlace.x != psSecond->sPlace.x) || (psFirst->sPlace.y != psSecond->sPlace.y) || (psFirst->sPlace.z != psSecond->sPlace.z)) ? 1 : 0;
	}
	AssertInt(0, iDifferent);
	AssertInt(9 * 60 + 20, acSimulations[0].GetMinute());
	acSimulations[1].Kill();
	acSimulations[0].Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KeepColours(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiDest)
{
	CImageAccessor*	pcColour;
	uint32			uiColour;
	int32			x;
	int32			y;

	pauiDest->Init();
	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	for (y = 0; y < (int32)pImage->GetHeight(); y++)
	{
		for (x = 0; x < (int32)pImage->GetWidth(); x++)
		{
			uiColour = 0;
			pcColour->Get(x, y, &uiColour);
			pauiDest->Add(&uiColour);
		}
	}
	pcColour->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CountChangedColours(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiBefore)
{
	CArrayTemplate<uint32>	auiNow;
	size					ui;
	int32					iChanged;

	KeepColours(pImage, &auiNow);
	iChanged = 0;
	for (ui = 0; ui < auiNow.NumElements(); ui++)
	{
		iChanged += (*auiNow.Get(ui) != *pauiBefore->Get(ui)) ? 1 : 0;
	}
	auiNow.Kill();
	return iChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone on open ground is all drawn, someone in the middle of a
// building not at all as its walls are in front of them, and the area is
// afterwards as it was.  Someone whose way is empty isn't out.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaMovers(void)
{
	CCityMaker				cMaker;
	CPictureStore			cStore;
	CCitySimulation			cSimulation;
	CPeoplePictures			cPictures;
	CAreaMovers				cMovers;
	CFootPaths				cPaths;
	CArrayTemplate<uint32>	auiBefore;
	Ptr<CCityArea>			pArea;
	SCityPerson*			psPerson;
	SInt32Vec2				sCell;
	SInt32Vec2				sKeep;
	SInt32Vec2				sFeet;
	SLayoutLot*				psLot;
	size					ui;
	int32					iDrawn;
	int32					iChanged;
	int32					iWhole;
	int32					iInside;
	int32					iTried;

	cMaker.Init();
	cMaker.Make(4, TEST_CITY_WIDTH, TEST_CITY_DEPTH, 40);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	cPaths.Init();
	cPaths.Make(&cMaker.mcLayout, &cMaker.mcGrid);
	cSimulation.Init();
	cSimulation.Make(&cMaker, 0, 1, 0);
	psPerson = cSimulation.GetPerson(0);
	cPictures.Init(NULL);
	cMovers.Init(&cMaker.mcGrid, &cStore, NULL);
	cMovers.SetPlumes(false);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, 160, 160, BD_Max);
	sKeep.Init(4, 4);

	//Nobody's out.
	sCell.Init(64, 48);
	AssertTrue(pArea->Show(sCell, 40));
	KeepColours(pArea->GetImage(), &auiBefore);
	psPerson->sPlace.Init(64 * PATTERN_SIZE * WALK_UNITS, 48 * PATTERN_SIZE * WALK_UNITS, 0);
	cMovers.Draw(pArea->GetImage(), pArea, &cSimulation);
	AssertSize(0, cMovers.NumSeen());
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
	auiBefore.Kill();

	//Along the pavements, never more of them than there is, and often all of them.
	iDrawn = (int32)cPictures.Draw(&psPerson->sWear, PO_Walking, psPerson->uiFacing, 0)->cColours.NumDrawn();
	AssertTrue(iDrawn > 300);
	*psPerson->asWay.Add() = sCell;
	iWhole = 0;
	iTried = 0;
	for (sCell.y = 5; sCell.y < TEST_CITY_DEPTH - 5; sCell.y += 7)
	{
		for (sCell.x = 5; sCell.x < TEST_CITY_WIDTH - 5; sCell.x += 3)
		{
			if (cPaths.IsWalkable(sCell.x, sCell.y))
			{
				AssertTrue(pArea->Show(sCell, 40));
				KeepColours(pArea->GetImage(), &auiBefore);
				psPerson->sPlace = cPaths.GetSpot(sCell, sKeep);
				sFeet = GetMoverPlace(pArea, psPerson->sPlace);
				AssertTrue((abs(sFeet.x - 80) <= CELL_HALF_WIDTH) && (abs(sFeet.y - 80) <= 2 * CELL_HALF_HEIGHT));
				cMovers.Forget();
				cMovers.Draw(pArea->GetImage(), pArea, &cSimulation);
				AssertSize(1, cMovers.NumSeen());
				iChanged = CountChangedColours(pArea->GetImage(), &auiBefore);
				AssertTrue(iChanged <= iDrawn);
				iWhole += (iChanged > iDrawn * 9 / 10) ? 1 : 0;
				iTried++;
				cMovers.Erase(pArea->GetImage());
				AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
				auiBefore.Kill();
			}
		}
	}
	AssertTrue(iTried > 20);
	AssertTrue(iWhole > iTried / 4);

	//In the middle of the buildings.
	iInside = 0;
	for (ui = 0; ui < cMaker.mcLayout.GetLots()->NumElements(); ui++)
	{
		psLot = cMaker.mcLayout.GetLots()->Get(ui);
		sCell.Init((psLot->cRect.msTopLeft.x + psLot->cRect.msBottomRight.x) / 2, (psLot->cRect.msTopLeft.y + psLot->cRect.msBottomRight.y) / 2);
		if (cMaker.mcGrid.GetLevels(sCell.x, sCell.y) > cMaker.mcGrid.GetGroundLevel(sCell.x, sCell.y) + 6)
		{
			AssertTrue(pArea->Show(sCell, 40));
			KeepColours(pArea->GetImage(), &auiBefore);
			psPerson->sPlace.Init((sCell.x * PATTERN_SIZE + 4) * WALK_UNITS, (sCell.y * PATTERN_SIZE + 4) * WALK_UNITS, (cMaker.mcGrid.GetGroundHeight(sCell.x, sCell.y) + 2) * WALK_UNITS);
			cMovers.Forget();
			cMovers.Draw(pArea->GetImage(), pArea, &cSimulation);
			AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
			auiBefore.Kill();
			iInside++;
		}
	}
	AssertTrue(iInside > 3);

	pArea = NULL;
	cMovers.Kill();
	cPictures.Kill();
	cSimulation.Kill();
	cPaths.Kill();
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCitySimulation(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestFootPathsWays();
	TestFootPathsSpots();
	TestSimulationDay();
	TestSimulationSame();
	TestAreaMovers();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

