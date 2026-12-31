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
#include <math.h>
#include <stdlib.h>
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_ORDER_TRIES	3000
#define TEST_ORDER_WIDTH	400
#define TEST_ORDER_HEIGHT	300


//Everything that moves, and how it would have been drawn by its middles only.
class CTestMovers : public CAreaMovers
{
public:
	size	NumWrongByMiddles(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CTestMovers::NumWrongByMiddles(void)
{
	size	uiWrong;
	size	uiFirst;
	size	ui;

	uiWrong = 0;
	for (uiFirst = 0; uiFirst < masFound.NumElements(); uiFirst++)
	{
		for (ui = uiFirst + 1; ui < masFound.NumElements(); ui++)
		{
			uiWrong += IsBehind(masFound.Get(ui), masFound.Get(uiFirst)) ? 1 : 0;
		}
	}
	return uiWrong;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SMoverBox MakeVehicleBox(int32 x, int32 y, uint8 uiHeading, EVehicleKind eKind)
{
	SMoverBox	sBox;

	sBox.Init(SInt32Vec3(x * WALK_UNITS / 2, y * WALK_UNITS / 2, 0), uiHeading, gasVehicleKinds[eKind].iLong, gasVehicleKinds[eKind].iWide, gasVehicleKinds[eKind].iHigh);
	return sBox;
}


//////////////////////////////////////////////////////////////////////////
//
// A bus that drives by what's parked is behind that on the near side of it
// and in front of that on the far side, wherever along it it is and though
// they brush by each other.  Places are in halves of a fine cell.  Where
// they're nearly past each other only their corners meet, and it's no matter.
//
//////////////////////////////////////////////////////////////////////////
static void TestBesideEachOther(void)
{
	SMoverBox	sBus;
	SMoverBox	sBox;
	int32		iKind;
	int32		iWrong;
	int32		iAlong;
	bool		bBack;

	iWrong = 0;
	for (iKind = VK_Car; iKind <= VK_RubbishTruck; iKind++)
	{
		for (iAlong = -38; iAlong <= 38; iAlong++)
		{
			for (bBack = false; ; bBack = true)
			{
				sBus = MakeVehicleBox(iAlong, 0, bBack ? 9 : 3, VK_Bus);
				sBox = MakeVehicleBox(0, 15, 3, (EVehicleKind)iKind);
				iWrong += ((CompareMoverBoxes(&sBus, &sBox) < 0) && (CompareMoverBoxes(&sBox, &sBus) > 0)) ? 0 : 1;
				sBox = MakeVehicleBox(0, -15, 9, (EVehicleKind)iKind);
				iWrong += ((CompareMoverBoxes(&sBus, &sBox) > 0) && (CompareMoverBoxes(&sBox, &sBus) < 0)) ? 0 : 1;

				//And along the other streets.
				sBus = MakeVehicleBox(0, iAlong, bBack ? 0 : 6, VK_Bus);
				sBox = MakeVehicleBox(15, 0, 6, (EVehicleKind)iKind);
				iWrong += (CompareMoverBoxes(&sBus, &sBox) < 0) ? 0 : 1;
				sBox = MakeVehicleBox(-15, 0, 0, (EVehicleKind)iKind);
				iWrong += (CompareMoverBoxes(&sBus, &sBox) > 0) ? 0 : 1;
				if (bBack)
				{
					break;
				}
			}
		}
	}
	AssertInt(0, iWrong);

	//One behind another in their lane.
	sBus = MakeVehicleBox(0, 0, 3, VK_Bus);
	sBox = MakeVehicleBox(45, 0, 3, VK_Car);
	AssertInt(-1, CompareMoverBoxes(&sBus, &sBox));
	sBox = MakeVehicleBox(-45, 0, 3, VK_Car);
	AssertInt(1, CompareMoverBoxes(&sBus, &sBox));

	//Somebody by its side, past its middle either way, and up on a walkway over it.
	sBox.Init(SInt32Vec3(-9 * WALK_UNITS, 6 * WALK_UNITS, 0), WALK_UNITS, 8 * WALK_UNITS);
	AssertInt(-1, CompareMoverBoxes(&sBus, &sBox));
	sBox.Init(SInt32Vec3(9 * WALK_UNITS, -6 * WALK_UNITS, 0), WALK_UNITS, 8 * WALK_UNITS);
	AssertInt(1, CompareMoverBoxes(&sBus, &sBox));
	sBox.Init(SInt32Vec3(-2 * WALK_UNITS, -2 * WALK_UNITS, 17 * WALK_UNITS), WALK_UNITS, 8 * WALK_UNITS);
	AssertInt(-1, CompareMoverBoxes(&sBus, &sBox));

	//Ahead of it, but on its far side too: neither hides any of the other.
	sBox = MakeVehicleBox(60, -30, 3, VK_Car);
	AssertInt(0, CompareMoverBoxes(&sBus, &sBox));
	AssertInt(0, CompareMoverBoxes(&sBox, &sBus));

	//An open door's box is its vehicle's, a unit higher, so it's drawn after it whichever was found first.
	sBox = sBus;
	AssertInt(0, CompareMoverBoxes(&sBox, &sBus));
	sBox.sPlace.z++;
	AssertInt(1, CompareMoverBoxes(&sBox, &sBus));
	AssertInt(-1, CompareMoverBoxes(&sBus, &sBox));
}


/** Where a line of sight goes into a box and out of it, from a place on the ground: how far south and east of that, and up by fUp for each. **/
static bool FindInBox(const SMoverBox* psBox, double fX, double fY, double fUp, double* pfIn, double* pfOut)
{
	double	afFrom[3];
	double	afStep[3];
	double	afLow[3];
	double	afHigh[3];
	double	fForwardX;
	double	fForwardY;
	int32	i;

	fForwardX = psBox->sForward.x / (double)MOVER_FORWARD_ONE;
	fForwardY = psBox->sForward.y / (double)MOVER_FORWARD_ONE;
	fX -= psBox->sPlace.x;
	fY -= psBox->sPlace.y;
	afFrom[0] = fX * fForwardX + fY * fForwardY;
	afFrom[1] = fX * fForwardY - fY * fForwardX;
	afFrom[2] = -psBox->sPlace.z;
	afStep[0] = fForwardX + fForwardY;
	afStep[1] = fForwardY - fForwardX;
	afStep[2] = fUp;
	afHigh[0] = psBox->iHalfLong;
	afHigh[1] = psBox->iHalfWide;
	afHigh[2] = psBox->iHigh;
	*pfIn = -1e9;
	*pfOut = 1e9;
	for (i = 0; i < 3; i++)
	{
		afLow[i] = (i < 2) ? -afHigh[i] : 0;
		*pfIn = fmax(*pfIn, fmin((afLow[i] - afFrom[i]) / afStep[i], (afHigh[i] - afFrom[i]) / afStep[i]));
		*pfOut = fmin(*pfOut, fmax((afLow[i] - afFrom[i]) / afStep[i], (afHigh[i] - afFrom[i]) / afStep[i]));
	}
	return *pfIn < *pfOut;
}


//////////////////////////////////////////////////////////////////////////
//
// Vehicles anywhere near each other, turned any way, against which of them
// lines of sight come to first.
//
//////////////////////////////////////////////////////////////////////////
static void TestAgainstSight(void)
{
	SMoverBox	asBoxes[2];
	double		afIn[2];
	double		afOut[2];
	double		fX;
	double		fY;
	int32		iTry;
	int32		iFirst;
	int32		iOther;
	int32		iInside;
	int32		iOrder;
	int32		iHidden;
	int32		iWrong;
	int32		i;

	srand(7);
	iHidden = 0;
	iWrong = 0;
	for (iTry = 0; iTry < TEST_ORDER_TRIES; iTry++)
	{
		for (i = 0; i < 2; i++)
		{
			asBoxes[i] = MakeVehicleBox(rand() % 80, rand() % 80, (uint8)(rand() % VEHICLE_HEADINGS), (EVehicleKind)(rand() % (VK_RubbishTruck + 1)));
			asBoxes[i].sPlace.z = (rand() % 6 == 0) ? 16 * WALK_UNITS : 0;
		}
		iFirst = 0;
		iOther = 0;
		iInside = 0;
		for (i = 0; i < 1600; i++)
		{
			fX = (-40 + (i % 40) * 3) * WALK_UNITS / 1.5;
			fY = (-40 + (i / 40) * 3) * WALK_UNITS / 1.5;
			if (FindInBox(&asBoxes[0], fX, fY, 2.0 * CELL_HALF_HEIGHT / (PATTERN_SIZE * FINE_HEIGHT), &afIn[0], &afOut[0]) && FindInBox(&asBoxes[1], fX, fY, 2.0 * CELL_HALF_HEIGHT / (PATTERN_SIZE * FINE_HEIGHT), &afIn[1], &afOut[1]))
			{
				iFirst += (afIn[0] >= afOut[1]) ? 1 : 0;
				iOther += (afIn[1] >= afOut[0]) ? 1 : 0;
				iInside += ((afIn[0] < afOut[1]) && (afIn[1] < afOut[0])) ? 1 : 0;
			}
		}
		if ((iInside > 0) || (iFirst + iOther == 0))
		{
			continue;  //One's in the other, or neither hides any of the other.
		}
		iHidden++;
		iOrder = CompareMoverBoxes(&asBoxes[0], &asBoxes[1]);
		iWrong += ((iOrder > 0) == (iFirst > 0)) && (iOrder != 0) ? 0 : 1;
	}
	gcLogger.Info2("Of ", IntToString(iHidden), " pairs that hide some of each other ", IntToString(iWrong), " are the wrong way round", NULL);
	AssertTrue(iHidden > 200);
	AssertInt(0, iWrong);
}


/** Whether something's parked by the side of a vehicle. **/
static bool IsByParked(SCityVehicle* psVehicle, COwnedVehicles* pcParked)
{
	SInt32Vec3	sMiddle;
	size		ui;

	for (ui = 0; ui < pcParked->NumVehicles(); ui++)
	{
		sMiddle = pcParked->GetMiddle(pcParked->Get(ui));
		if (!pcParked->IsDriven(ui) && (abs(sMiddle.x - psVehicle->sPlace.x) < 2 * TRAFFIC_CELL) && (abs(sMiddle.y - psVehicle->sPlace.y) < 2 * TRAFFIC_CELL))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels show something that moves, once an area's been drawn with them.  Their depths are those that it's drawn at: as near as what
// stays in its place, or nearer.  Those behind them are kept, and no other's changed, whether one thread draws it or eight.
//
//////////////////////////////////////////////////////////////////////////
static int32 CheckMoverDepths(CCityArea* pcOne, CCityArea* pcMany, CAreaMovers* pcMovers)
{
	CArrayTemplate<int32>	aiMoved;
	CAreaDepths*			pcDepths;
	size					uiPixels;
	int32					iMoved;
	int32					iFarther;
	int32					iUnlike;
	int32					x;
	int32					y;

	pcDepths = pcOne->GetDepths();
	uiPixels = (size)pcOne->GetWidth() * pcOne->GetHeight();
	pcMany->Draw(pcMovers);
	AssertInt(0, memcmp(pcDepths->GetRow(0), pcMany->GetDepths()->GetRow(0), uiPixels * sizeof(int32)));
	AssertInt(0, memcmp(pcDepths->GetOtherRow(0), pcMany->GetDepths()->GetOtherRow(0), uiPixels * sizeof(int32)));

	aiMoved.Init();
	aiMoved.Resize(uiPixels);
	memcpy(aiMoved.GetData(), pcDepths->GetRow(0), uiPixels * sizeof(int32));
	pcMany->Draw();
	iMoved = 0;
	iFarther = 0;
	iUnlike = 0;
	for (y = 0; y < pcOne->GetHeight(); y++)
	{
		for (x = 0; x < pcOne->GetWidth(); x++)
		{
			iMoved += (pcDepths->GetOtherRow(y)[x] >= 0) ? 1 : 0;
			iFarther += (aiMoved.GetData()[(size)y * pcOne->GetWidth() + x] < pcDepths->GetStill(x, y)) ? 1 : 0;
			iUnlike += (Greater(0, pcMany->GetDepths()->Get(x, y)) != Greater(0, pcDepths->GetStill(x, y))) ? 1 : 0;
		}
	}
	AssertInt(0, iFarther);
	AssertInt(0, iUnlike);
	aiMoved.Kill();
	return iMoved;
}


//////////////////////////////////////////////////////////////////////////
//
// In a city's streets in the morning, wherever something drives by what's
// parked, whatever's behind something is drawn before it.
//
//////////////////////////////////////////////////////////////////////////
static void TestOrderInCity(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	CCityThreads			cThreads;
	Ptr<CCityArea>			pArea;
	Ptr<CCityArea>			pMany;
	CTestMovers				cMovers;
	SCityVehicle*			psVehicle;
	size					uiSeen;
	size					uiWrong;
	size					uiByMiddles;
	size					ui;
	int32					iLooks;
	int32					iMoved;
	int32					i;

	cCity.Init();
	MakeCity(&cCity, 3, 288, 256);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 8 * 60);
	cMovers.Init(cCity.GetGrid(), &cStore, NULL);
	cThreads.Init(8);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_ORDER_WIDTH, TEST_ORDER_HEIGHT);
	pMany = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_ORDER_WIDTH, TEST_ORDER_HEIGHT, &cThreads);
	iMoved = 0;
	uiSeen = 0;
	uiWrong = 0;
	uiByMiddles = 0;
	iLooks = 0;
	for (i = 0; i < 60; i++)
	{
		for (ui = 0; ui < 10; ui++)
		{
			pSimulation->Tick();
		}
		for (ui = 0; ui < pSimulation->GetTraffic()->NumVehicles(); ui++)
		{
			psVehicle = pSimulation->GetTraffic()->GetVehicle(ui);
			if (!pSimulation->GetTraffic()->IsAbout(psVehicle) || !IsByParked(psVehicle, pSimulation->GetBehaviour()->GetVehicles()))
			{
				continue;
			}
			pArea->Show(SInt32Vec2(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL), 1);
			DrawMovers(pArea, &cMovers, &pSimulation);
			if (iLooks % 8 == 0)
			{
				pMany->Show(SInt32Vec2(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL), 1);
				iMoved += CheckMoverDepths(&pArea, &pMany, &cMovers);
			}
			iLooks++;
			uiSeen += cMovers.GetSeen()->Num();
			uiWrong += cMovers.NumWrong();
			uiByMiddles += cMovers.NumWrongByMiddles();
		}
	}
	gcLogger.Info2("In ", IntToString(iLooks), " looks at ", SizeToString(uiSeen), " things ", SizeToString(uiWrong), " pairs are the wrong way round, and by their middles ", SizeToString(uiByMiddles), NULL);
	AssertTrue(uiSeen > 200);
	AssertTrue(iMoved > 2000);
	AssertTrue(uiByMiddles > 10);
	AssertTrue(uiWrong * 50 < uiByMiddles);  //Those that are each behind the next all the way round.
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pMany = NULL;
	pArea = NULL;
	cThreads.Kill();
	cMovers.Kill();
	pSimulation = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMoverOrder(void)
{
	BeginTests();
	ObjectsInit();

	TestBesideEachOther();
	TestAgainstSight();
	TestOrderInCity();

	ObjectsKill(false);
	TestStatistics();
}

