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
#include <math.h>
#include <stdlib.h>
#include "SiberCityLib/CityPlanner.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"


//////////////////////////////////////////////////////////////////////////
//
// A whole city, planned and not built.
//
//////////////////////////////////////////////////////////////////////////
void PlanTestCity(CCityLayout* pcLayout, uint32 uiSeed)
{
	CCityPlanner	cPlanner;

	pcLayout->Init(CITY_CELLS_IN_KILOMETRE, CITY_CELLS_IN_KILOMETRE);
	cPlanner.Init(pcLayout, uiSeed);
	cPlanner.Plan();
	cPlanner.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Level concrete everywhere.
//
//////////////////////////////////////////////////////////////////////////
void FillTestGround(CCityGrid* pcGrid)
{
	SFinePattern	sPattern;
	STurnedPattern	sGround;
	int32			x;
	int32			y;

	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 2, FK_Concrete);
	sGround = pcGrid->GetPatterns()->Add(&sPattern);
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			pcGrid->SetColumn(x, y, &sGround, 1);
			pcGrid->SetGround(x, y, 10, SLOPE_FLAT);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same area made by drawing the store's pictures one on another,
// every column of the city in turn.
//
//////////////////////////////////////////////////////////////////////////
void DrawExpectedArea(CCityGrid* pcGrid, CPictureStore* pcStore, Ptr<CCityArea> pArea, CBoardPicture* pcDest, uint16 uiBehind)
{
	SInt32Vec2	sNorth;
	SInt32Vec2	sPlace;
	SInt32Vec2	sProp;
	size		uiPicture;
	size		uiPart;
	size		uiProps;
	SCityProp*	psProp;
	bool		bThing;
	bool		bCell;
	bool		bCut;
	int32		x;
	int32		y;
	int32		z;

	pcDest->Init((int32)pArea->GetImage()->GetWidth(), (int32)pArea->GetImage()->GetHeight());
	pcDest->Fill(uiBehind);
	sNorth = pArea->GetPlace(0, 0, 0);
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (z = 0; z < pcGrid->GetGroundLevel(x, y) + pArea->GetLevels(); z++)
			{
				//A room that's looked down into has its walls cut low, and those that are near go over what's in it.
				bCell = (z < pcGrid->GetLevels(x, y)) && pcStore->FindShownCell(x, y, z, &uiPicture, &sPlace);
				bCut = bCell && ((pArea->GetLevels() & 1) == 1) && (z == pcGrid->GetGroundLevel(x, y) + pArea->GetLevels() - 1) && (z + 1 < pcGrid->GetLevels(x, y)) && (pcGrid->GetPattern(x, y, z + 1).uiPattern != PATTERN_AIR);
				uiPart = uiPicture;
				bCut = bCut && pcStore->FindPart(&uiPart, RP_Cut);
				if (bCell)
				{
					pcDest->Draw(pcStore->Get(bCut ? uiPart : uiPicture), sNorth.x + sPlace.x, sNorth.y + sPlace.y);
				}

				bThing = false;
				for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
				{
					if (psProp->uiLevel == z)
					{
						bThing = true;
						if (!pArea->IsPropCut(x, y, psProp))
						{
							pcStore->FindProp(x, y, psProp, &uiPart, &sProp);
							pcDest->Draw(pcStore->Get(uiPart), sNorth.x + sProp.x, sNorth.y + sProp.y);
						}
					}
					psProp++;
				}
				if (bCell && bThing && pcStore->FindPart(&uiPicture, bCut ? RP_CutFront : RP_Front))
				{
					pcDest->Draw(pcStore->Get(uiPicture), sNorth.x + sPlace.x, sNorth.y + sPlace.y);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of an image's pixels aren't a board's picture's.
//
//////////////////////////////////////////////////////////////////////////
int32 CountDifferentPixels(Ptr<CImage> pImage, CBoardPicture* pcExpected)
{
	CImageAccessor*	pcColour;
	uint8*			puiColour;
	ARGB32			sColour;
	int32			iWrong;
	int32			x;
	int32			y;

	iWrong = 0;
	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	for (y = 0; y < pcExpected->GetHeight(); y++)
	{
		for (x = 0; x < pcExpected->GetWidth(); x++)
		{
			puiColour = (uint8*)pcColour->Get(x, y);
			sColour = GetBoardColour((uint8)pcExpected->Get(x, y));
			iWrong += ((puiColour[0] != (sColour & 0xff)) || (puiColour[1] != ((sColour >> 8) & 0xff)) || (puiColour[2] != ((sColour >> 16) & 0xff))) ? 1 : 0;
		}
	}
	pcColour->Kill();
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// An image's pixels, to compare it with later.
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
// How many have changed since they were kept.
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
//
//////////////////////////////////////////////////////////////////////////
void TickMinutes(CCitySimulation* pcSimulation, int32 iMinutes)
{
	int32	i;

	for (i = 0; i < iMinutes * TICKS_IN_MINUTE; i++)
	{
		pcSimulation->Tick();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody in it's seen, wherever they are.
//
//////////////////////////////////////////////////////////////////////////
void ShowWholeCity(CCityBehaviour* pcPeople, CCityMaker* pcMaker)
{
	pcPeople->SetShown(SInt32Vec2(pcMaker->mcLayout.GetWidth() / 2, pcMaker->mcLayout.GetDepth() / 2), pcMaker->mcLayout.GetWidth());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is on the road that a vehicle covers, its nose and tail
// a little short of the room it takes.
//
//////////////////////////////////////////////////////////////////////////
bool IsUnderVehicle(SCityVehicle* psVehicle, int32 x, int32 y)
{
	float	fAngle;
	float	fForward;
	float	fAside;
	float	fX;
	float	fY;

	fAngle = (float)psVehicle->uiHeading * 6.2831853f / (float)VEHICLE_HEADINGS;
	fX = (float)(x - psVehicle->sPlace.x);
	fY = (float)(y - psVehicle->sPlace.y);
	fForward = fX * sinf(fAngle) - fY * cosf(fAngle);
	fAside = fX * cosf(fAngle) + fY * sinf(fAngle);
	return (fabsf(fForward) < (float)(TRAFFIC_CELL * 9 / 10)) && (fabsf(fAside) < (float)(TRAFFIC_CELL / 2));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any vehicle's over a place.
//
//////////////////////////////////////////////////////////////////////////
bool IsUnderAny(CCityTraffic* pcTraffic, SInt32Vec3 sPlace)
{
	SCityVehicle*	psVehicle;
	size			ui;

	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if ((psVehicle->uiLane != CITY_NONE) && (abs(psVehicle->sPlace.z - sPlace.z) < TEST_ANOTHER_ROAD) && IsUnderVehicle(psVehicle, sPlace.x, sPlace.y))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two cover any of the same road: a corner, a side's middle or the
// middle of one is under the other.
//
//////////////////////////////////////////////////////////////////////////
bool DoVehiclesTouch(SCityVehicle* psFirst, SCityVehicle* psSecond)
{
	float	fAngle;
	int32	iForward;
	int32	iAside;
	int32	x;
	int32	y;

	fAngle = (float)psFirst->uiHeading * 6.2831853f / (float)VEHICLE_HEADINGS;
	for (iForward = -1; iForward <= 1; iForward++)
	{
		for (iAside = -1; iAside <= 1; iAside++)
		{
			x = psFirst->sPlace.x + (int32)((float)iForward * sinf(fAngle) * TRAFFIC_CELL * 0.9f + (float)iAside * cosf(fAngle) * TRAFFIC_CELL * 0.5f);
			y = psFirst->sPlace.y + (int32)(-(float)iForward * cosf(fAngle) * TRAFFIC_CELL * 0.9f + (float)iAside * sinf(fAngle) * TRAFFIC_CELL * 0.5f);
			if (IsUnderVehicle(psSecond, x, y))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How many vehicles, two and two, are on the same road.
//
//////////////////////////////////////////////////////////////////////////
int32 CountTouching(CCityTraffic* pcTraffic)
{
	SCityVehicle*	psVehicle;
	SCityVehicle*	psOther;
	size			ui;
	size			uiOther;
	int32			iTouching;

	iTouching = 0;
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		for (uiOther = ui + 1; (psVehicle->uiLane != CITY_NONE) && (uiOther < pcTraffic->NumVehicles()); uiOther++)
		{
			psOther = pcTraffic->GetVehicle(uiOther);
			if ((psOther->uiLane != CITY_NONE) && (abs(psOther->sPlace.z - psVehicle->sPlace.z) < TEST_ANOTHER_ROAD) && (GetWalkFar(psOther->sPlace, psVehicle->sPlace) < 3 * TRAFFIC_CELL))
			{
				iTouching += (DoVehiclesTouch(psVehicle, psOther) || DoVehiclesTouch(psOther, psVehicle)) ? 1 : 0;
			}
		}
	}
	return iTouching;
}


//////////////////////////////////////////////////////////////////////////
//
// The ways that a simulation walks: what isn't joined to the rest is no part
// of them.
//
//////////////////////////////////////////////////////////////////////////
void InitTestPaths(CFootPaths* pcPaths, CCityMaker* pcMaker)
{
	pcPaths->Init();
	pcPaths->Make(&pcMaker->mcLayout, &pcMaker->mcGrid);
	pcPaths->DropCutOff();
}


//////////////////////////////////////////////////////////////////////////
//
// A city and all the ways in it, as a simulation has them, but for traffic
// and what goes by it.
//
//////////////////////////////////////////////////////////////////////////
void InitTestCity(STestCity* psCity, uint32 uiSeed, int32 iWidth, int32 iDepth)
{
	psCity->cMaker.Init();
	psCity->cMaker.Make(uiSeed, iWidth, iDepth);
	InitTestPaths(&psCity->cPaths, &psCity->cMaker);
	psCity->cWays.Init();
	psCity->cWays.Make(&psCity->cMaker.mcGrid, &psCity->cMaker.mcRooms, &psCity->cPaths);
	psCity->cRoutes.Init();
	psCity->cRoutes.Make(&psCity->cMaker.mcGrid, &psCity->cMaker.mcRooms, &psCity->cPaths, &psCity->cWays);
	psCity->cHomes.Init();
	psCity->cHomes.Make(&psCity->cMaker, &psCity->cWays, &psCity->cPaths);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillTestCity(STestCity* psCity)
{
	psCity->cHomes.Kill();
	psCity->cRoutes.Kill();
	psCity->cWays.Kill();
	psCity->cPaths.Kill();
	psCity->cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a city's built on, once its layout's been made.  Nothing of it is built.
//
//////////////////////////////////////////////////////////////////////////
void InitTestGround(STestGround* psGround)
{
	psGround->cTable.Init();
	psGround->cGrid.Init(psGround->cLayout.GetWidth(), psGround->cLayout.GetDepth(), &psGround->cTable);
	psGround->cStreets.Init(&psGround->cLayout, &psGround->cGrid);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillTestGround(STestGround* psGround)
{
	psGround->cStreets.Kill();
	psGround->cGrid.Kill();
	psGround->cTable.Kill();
	psGround->cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// False if what's in memory isn't a city's file.
//
//////////////////////////////////////////////////////////////////////////
bool LoadBytes(CCityFile* pcFile, uint8* puiBytes, size uiBytes)
{
	CFileBasic	cFile;
	bool		bResult;

	cFile.Init(MemoryFile(puiBytes, (filePos)uiBytes));
	bResult = pcFile->Load(&cFile);
	cFile.Kill();
	return bResult;
}
