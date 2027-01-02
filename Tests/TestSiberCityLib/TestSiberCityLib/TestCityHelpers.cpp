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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlanner.h"
#include "SiberCityLib/LineBuilder.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/AreaMovers.h"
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
// What's on one level of a prop, the pixels of what's higher than all that
// is shown over it as well.  If nothing's over it it's whole, but for a fire
// escape's flight.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawExpectedProp(CCityGrid* pcGrid, CPictureStore* pcStore, Ptr<CCityArea> pArea, CColourPicture* pcDest, int32 x, int32 y, int32 z, SCityProp* psProp, SInt32Vec2 sNorth)
{
	CDepthPicture*	pcPieces;
	CColourPicture*	pcPicture;
	SInt32Vec2		sPlace;
	size			uiPicture;
	int32			iHigh;		//The highest level with something in it that any of it's on.
	int32			iTop;
	int32			iPiece;
	int32			i;
	int32			j;
	bool			bFlight;	//Its wall's cut off low, and what's over its railing with that.

	iTop = psProp->uiLevel * PATTERN_SIZE + (psProp->uiHeight & PROP_HEIGHT_MASK) + pcGrid->GetPropTable()->Get(psProp->uiProp)->iHeight - 1;
	iHigh = psProp->uiLevel;
	for (i = psProp->uiLevel + 1; (i <= iTop / PATTERN_SIZE) && (i < pcGrid->GetGroundLevel(x, y) + pArea->GetLevelsAt(x, y)) && (i < pcGrid->GetLevels(x, y)); i++)
	{
		iHigh = (pcGrid->GetPattern(x, y, i).uiPattern != PATTERN_AIR) ? i : iHigh;
	}
	if ((z < psProp->uiLevel) || (z > iHigh))
	{
		return false;
	}
	if (pArea->IsPropCut(x, y, psProp))
	{
		return z == psProp->uiLevel;
	}
	bFlight = pArea->IsFlightCut(x, y, psProp);
	if (bFlight && (z != psProp->uiLevel))
	{
		return false;
	}
	pcStore->FindProp(x, y, psProp, &uiPicture, &sPlace);
	pcPicture = pcStore->GetColours(uiPicture);
	if (!bFlight && (iHigh == psProp->uiLevel))
	{
		pcDest->Draw(pcPicture, sNorth.x + sPlace.x, sNorth.y + sPlace.y);
		return true;
	}
	pcPieces = pcStore->GetPropPictures()->GetPieces(pcStore->GetPropPictures()->FindSplit(uiPicture - pcStore->NumPatternPictures(), (uint8)(bFlight ? PATTERN_SIZE - FIRE_ESCAPE_RAIL : (psProp->uiHeight & PROP_HEIGHT_MASK))));
	for (j = 0; j < pcPicture->GetHeight(); j++)
	{
		for (i = 0; i < pcPicture->GetWidth(); i++)
		{
			iPiece = psProp->uiLevel + pcPieces->Get(i, j) - 1;
			if ((pcPieces->Get(i, j) != 0) && ((iPiece == z) || (!bFlight && (z == iHigh) && (iPiece > z))))
			{
				pcDest->Set(sNorth.x + sPlace.x + i, sNorth.y + sPlace.y + j, pcPicture->Get(i, j));
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// All of an area's rows, over colours and depths of its size.
//
//////////////////////////////////////////////////////////////////////////
void InitTestRows(SAreaRows* psRows, CCityArea* pcArea, uint32* puiColours, int32* piDepths)
{
	psRows->puiColours = puiColours;
	psRows->piDepths = piDepths;
	psRows->piMoved = NULL;
	psRows->iWidth = pcArea->GetWidth();
	psRows->iTop = 0;
	psRows->iEnd = pcArea->GetHeight();
	psRows->bBlueFirst = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The same area made by drawing the store's pictures one on another,
// every column of the city in turn.
//
//////////////////////////////////////////////////////////////////////////
void DrawExpectedArea(CCityGrid* pcGrid, CPictureStore* pcStore, Ptr<CCityArea> pArea, CColourPicture* pcDest)
{
	SInt32Vec2	sNorth;
	SInt32Vec2	sPlace;
	SInt32Vec2	sOver;
	size		uiPicture;
	size		uiPart;
	size		uiProps;
	SCityProp*	psProp;
	bool		bThing;
	bool		bCell;
	bool		bCut;
	bool		bOver;		//There's more over it that isn't shown, but for the walls on the far sides.
	int32		x;
	int32		y;
	int32		z;

	pcDest->Init((int32)pArea->GetImage()->GetWidth(), (int32)pArea->GetImage()->GetHeight());
	pcDest->Fill(COLOUR_BLACK);
	sNorth = pArea->GetPlace(0, 0, 0);
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (z = 0; z < pcGrid->GetGroundLevel(x, y) + pArea->GetLevelsAt(x, y); z++)
			{
				//A room that's looked down into has its walls cut low, and those that are near go over what's in it.
				bCell = (z < pcGrid->GetLevels(x, y)) && pcStore->FindShownCell(x, y, z, &uiPicture, &sPlace);
				bCut = bCell && ((pArea->GetLevelsAt(x, y) & 1) == 1) && (z == pcGrid->GetGroundLevel(x, y) + pArea->GetLevelsAt(x, y) - 1) && (z + 1 < pcGrid->GetLevels(x, y)) && (pcGrid->GetPattern(x, y, z + 1).uiPattern != PATTERN_AIR);
				uiPart = uiPicture;
				bOver = bCut;
				bCut = bCut && pcStore->FindPart(&uiPart, RP_Cut);
				if (bCell)
				{
					pcDest->Draw(pcStore->GetColours(bCut ? uiPart : uiPicture), sNorth.x + sPlace.x, sNorth.y + sPlace.y);
				}
				uiPart = 0;
				if (bCell && bOver && !pArea->IsUnderSlope(x, y) && pcStore->FindShownCell(x, y, z + 1, &uiPart, &sOver) && (pcStore->FindPart(&uiPart, RP_Flight) || pcStore->FindPart(&uiPart, RP_Far)))
				{
					pcDest->Draw(pcStore->GetColours(uiPart), sNorth.x + sOver.x, sNorth.y + sOver.y);
				}

				bThing = false;
				for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
				{
					bThing |= ((psProp->uiState & PROP_GONE) == 0) && DrawExpectedProp(pcGrid, pcStore, pArea, pcDest, x, y, z, psProp, sNorth);
					psProp++;
				}
				if (bCell && bThing && pcStore->FindPart(&uiPicture, bCut ? RP_CutFront : RP_Front))
				{
					pcDest->Draw(pcStore->GetColours(uiPicture), sNorth.x + sPlace.x, sNorth.y + sPlace.y);
				}

				//Its doors aren't cut low with them.
				if (bCell && bOver && !pArea->IsUnderSlope(x, y) && pcStore->FindShownCell(x, y, z + 1, &uiPart, &sOver) && pcStore->FindPart(&uiPart, RP_NearDoors))
				{
					pcDest->Draw(pcStore->GetColours(uiPart), sNorth.x + sOver.x, sNorth.y + sOver.y);
				}
			}

			//What's on a wall that's shown is, though nothing else so high is there.
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (((psProp->uiState & PROP_GONE) == 0) && pArea->IsOnWallBeside(x, y, psProp))
				{
					DrawExpectedProp(pcGrid, pcStore, pArea, pcDest, x, y, psProp->uiLevel, psProp, sNorth);
				}
			}

			//The last step of a flight's in the storey over the highest that's shown.
			z = pcGrid->GetGroundLevel(x, y) + ((pArea->GetLevelsAt(x, y) + 1) & ~1);
			if ((pArea->GetLevelsAt(x, y) > 0) && (z < pcGrid->GetLevels(x, y)) && pcStore->FindShownCell(x, y, z, &uiPart, &sOver) && pcStore->FindPart(&uiPart, RP_Landing))
			{
				pcDest->Draw(pcStore->GetColours(uiPart), sNorth.x + sOver.x, sNorth.y + sOver.y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of an area's pixels aren't a picture's, lit as the area is.
//
//////////////////////////////////////////////////////////////////////////
int32 CountDifferentPixels(Ptr<CCityArea> pArea, CColourPicture* pcExpected)
{
	CImageAccessor*	pcColour;
	uint8*			puiColour;
	ARGB32			sColour;
	int32			iWrong;
	int32			x;
	int32			y;

	iWrong = 0;
	pcColour = CreateColourAccessor(pArea->GetImage());
	for (y = 0; y < pcExpected->GetHeight(); y++)
	{
		for (x = 0; x < pcExpected->GetWidth(); x++)
		{
			puiColour = (uint8*)pcColour->Get(x, y);
			sColour = pcExpected->Get(x, y);
			pArea->GetGlow()->Light(x, y, &sColour);
			iWrong += ((puiColour[0] != (sColour & 0xff)) || (puiColour[1] != ((sColour >> 8) & 0xff)) || (puiColour[2] != ((sColour >> 16) & 0xff))) ? 1 : 0;
		}
	}
	pcColour->Kill();
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// An image's pixels, to compare it with later.  The array's initialised here, so it's killed before it's kept in again.
//
//////////////////////////////////////////////////////////////////////////
void KeepColours(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiDest)
{
	CImageAccessor*	pcColour;
	uint32			uiColour;
	int32			x;
	int32			y;

	pauiDest->Init();
	pcColour = CreateColourAccessor(pImage);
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
// The area with whoever and whatever goes about in it now.
//
//////////////////////////////////////////////////////////////////////////
void DrawMovers(Ptr<CCityArea> pArea, CAreaMovers* pcMovers, CCitySimulation* pcSimulation)
{
	pcMovers->Find(pArea, pcSimulation, pcSimulation->GetTicks());
	pArea->Draw(pcMovers);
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
// Nobody takes their car any more, and those who had have parked.
//
//////////////////////////////////////////////////////////////////////////
void StopDriving(CCitySimulation* pcSimulation)
{
	pcSimulation->GetBehaviour()->GetDrives()->SetAllowed(false);
	while (pcSimulation->GetBehaviour()->GetDrives()->NumTaken() > 0)
	{
		pcSimulation->Tick();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All that everybody and every business has, but for what's come from outside the city.
//
//////////////////////////////////////////////////////////////////////////
int64 CountMoney(CCityBehaviour* pcPeople)
{
	SCityPurse*	psCity;
	uint16		ui;
	int64		iMoney;

	psCity = pcPeople->GetMoney()->GetCity();
	iMoney = (int64)pcPeople->GetMoney()->GetInBusiness() + psCity->iToAway - psCity->iFromAway;
	for (ui = 0; ui < pcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		iMoney += pcPeople->GetHouseholds()->Get(ui)->iMoney;
	}
	for (ui = 0; ui < pcPeople->GetGangs()->Num(); ui++)
	{
		iMoney += pcPeople->GetGangs()->Get(ui)->iMoney;
	}
	return iMoney;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody in it's seen, wherever they are.
//
//////////////////////////////////////////////////////////////////////////
void ShowWholeCity(CCityBehaviour* pcPeople, CCity* pcCity)
{
	pcPeople->SetShown(SInt32Vec2(pcCity->GetLayout()->GetWidth() / 2, pcCity->GetLayout()->GetDepth() / 2), pcCity->GetLayout()->GetWidth());
}


//////////////////////////////////////////////////////////////////////////
//
// How far its nose and its sides are from the middle of what a vehicle covers, its nose and tail a little short of where they are.
//
//////////////////////////////////////////////////////////////////////////
static float GetHalfLong(SCityVehicle* psVehicle) { return (float)(gasVehicleKinds[psVehicle->uiKind].iLong * WALK_UNITS * 9 / 20); }
static float GetHalfWide(SCityVehicle* psVehicle) { return (float)(gasVehicleKinds[psVehicle->uiKind].iWide * WALK_UNITS / 2); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is on the road that a vehicle covers.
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
	return (fabsf(fForward) < GetHalfLong(psVehicle)) && (fabsf(fAside) < GetHalfWide(psVehicle));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any vehicle's over a place.
//
//////////////////////////////////////////////////////////////////////////
bool IsUnderAny(CCityTraffic* pcTraffic, SInt32Vec3 sPlace, bool bMoving)
{
	SCityVehicle*	psVehicle;
	size			ui;

	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if (pcTraffic->IsAbout(psVehicle) && (!bMoving || (psVehicle->iSpeed != 0)) && (abs(psVehicle->sPlace.z - sPlace.z) < TEST_ANOTHER_ROAD) && IsUnderVehicle(psVehicle, sPlace.x, sPlace.y))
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
			x = psFirst->sPlace.x + (int32)((float)iForward * sinf(fAngle) * GetHalfLong(psFirst) + (float)iAside * cosf(fAngle) * GetHalfWide(psFirst));
			y = psFirst->sPlace.y + (int32)(-(float)iForward * cosf(fAngle) * GetHalfLong(psFirst) + (float)iAside * sinf(fAngle) * GetHalfWide(psFirst));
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
// Whether it's anywhere but standing in its place: what's parked at a kerb is close
// by what passes it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOutOfPlace(CCityTraffic* pcTraffic, SCityVehicle* psVehicle) { return pcTraffic->IsAbout(psVehicle) && !(psVehicle->bOffRoad && (psVehicle->iSpeed == 0) && (psVehicle->uiLane == CITY_NONE)); }


//////////////////////////////////////////////////////////////////////////
//
// Whether only an ambulance stops there, in the road.
//
//////////////////////////////////////////////////////////////////////////
bool IsPlaceInRoad(CCity* pcCity, uint16 uiPlace) { return pcCity->GetGrid()->GetParking()->Get(uiPlace)->uiKeptFor == PARKING_IN_ROAD; }
bool IsPlaceOutside(CCity* pcCity, uint16 uiPlace) { return pcCity->GetGrid()->GetParking()->Get(uiPlace)->uiKeptFor == PARKING_OUTSIDE; }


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
		for (uiOther = ui + 1; IsOutOfPlace(pcTraffic, psVehicle) && (uiOther < pcTraffic->NumVehicles()); uiOther++)
		{
			psOther = pcTraffic->GetVehicle(uiOther);
			if (IsOutOfPlace(pcTraffic, psOther) && (abs(psOther->sPlace.z - psVehicle->sPlace.z) < TEST_ANOTHER_ROAD) && (GetWalkFar(psOther->sPlace, psVehicle->sPlace) < 3 * TRAFFIC_CELL))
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
void InitTestPaths(CFootPaths* pcPaths, CCity* pcCity)
{
	pcPaths->Init();
	pcPaths->Make(pcCity->GetLayout(), pcCity->GetGrid());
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
	psCity->cCity.Init();
	MakeCity(&psCity->cCity, uiSeed, iWidth, iDepth);
	AssertTrue(psCity->cCity.GetMade()->bRoadsGood);
	AssertTrue(psCity->cCity.GetMade()->bNumbersFit);
	InitTestPaths(&psCity->cPaths, &psCity->cCity);
	psCity->cWays.Init();
	psCity->cWays.Make(psCity->cCity.GetGrid(), psCity->cCity.GetRooms(), &psCity->cPaths);
	psCity->cRoutes.Init();
	psCity->cRoutes.Make(psCity->cCity.GetGrid(), psCity->cCity.GetRooms(), &psCity->cPaths, &psCity->cWays);
	psCity->cHomes.Init();
	psCity->cHomes.Make(&psCity->cCity, &psCity->cWays, &psCity->cPaths);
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
	psCity->cCity.Kill();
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


//////////////////////////////////////////////////////////////////////////
//
// So that only what drives is drawn.
//
//////////////////////////////////////////////////////////////////////////
void ClearParked(CCity* pcCity, COwnedVehicles* pcVehicles)
{
	pcVehicles->Kill();
	pcVehicles->Init();
	pcVehicles->SetGrid(pcCity->GetGrid());
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell that the most vehicles are going along near.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 FindBusyPlace(CCityTraffic* pcTraffic)
{
	SCityVehicle*	psVehicle;
	SCityVehicle*	psOther;
	SInt32Vec2		sBusy;
	size			ui;
	size			uj;
	int32			iNear;
	int32			iMost;

	sBusy.Init(0, 0);
	iMost = 0;
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		iNear = 0;
		for (uj = 0; pcTraffic->IsAbout(psVehicle) && (uj < pcTraffic->NumVehicles()); uj++)
		{
			psOther = pcTraffic->GetVehicle(uj);
			iNear += (pcTraffic->IsAbout(psOther) && (psOther->iSpeed > TRAFFIC_STREET_SPEED / 2) && (abs(psOther->sPlace.x - psVehicle->sPlace.x) < 10 * TRAFFIC_CELL) &&
				(abs(psOther->sPlace.y - psVehicle->sPlace.y) < 10 * TRAFFIC_CELL)) ? 1 : 0;
		}
		if (iNear > iMost)
		{
			iMost = iNear;
			sBusy.Init(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL);
		}
	}
	AssertTrue(iMost > 0);
	return sBusy;
}


//////////////////////////////////////////////////////////////////////////
//
// How many fine cells of the canal aren't what they should be: its water from the top to its bed, the concrete under that, and the wall beside it from its
// quay to as far down as the bed goes.  Under a bridge it's the same.  The first iSkipped from the top of the water aren't looked at.
//
//////////////////////////////////////////////////////////////////////////
int32 CountCanalFaults(CCityLayout* pcLayout, CCityGrid* pcGrid, int32 iSkipped, int32* piColumns, int32* piWalls)
{
	SInt32Vec2	sBeside;
	SInt32Vec2	sWall;
	SInt32Vec2	sStep;
	int32		iTop;		//The highest of its water.
	int32		iBottom;	//The lowest of its bed.
	int32		iFaults;
	int32		iSide;
	int32		x;
	int32		y;
	int32		z;
	int32		i;

	iTop = GetLineHeight(LK_Canal) + CANAL_SURFACE - 1;
	iBottom = GetLineHeight(LK_Canal) - CANAL_UNDER * PATTERN_SIZE;
	iFaults = 0;
	*piColumns = 0;
	*piWalls = 0;
	for (y = 0; y < pcLayout->GetDepth(); y++)
	{
		for (x = 0; x < pcLayout->GetWidth(); x++)
		{
			if (!IsCanalWater(pcLayout, x, y) && ((pcLayout->GetCell(x, y)->uiMarks & LAYOUT_WATER) == 0))
			{
				continue;
			}
			for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
			{
				for (z = iTop - iSkipped; z >= iBottom; z--)
				{
					iFaults += (pcGrid->GetPatternKind(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE, z) == ((z > iTop - CANAL_DEEP) ? FK_Water : FK_SunkConcrete)) ? 0 : 1;
				}
				iFaults += IsNaturalKind(pcGrid->GetPatternKind(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE, iBottom - 1)) ? 0 : 1;
				(*piColumns)++;
			}
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				sBeside.Init(x + sStep.x, y + sStep.y);
				if (!pcLayout->IsInside(sBeside.x, sBeside.y) || IsCanalWater(pcLayout, sBeside.x, sBeside.y) || ((pcLayout->GetCell(sBeside.x, sBeside.y)->uiMarks & LAYOUT_WATER) != 0))
				{
					continue;
				}
				for (i = 0; i < PATTERN_SIZE; i++)
				{
					//The fine cells of it that are against the water.
					sWall.Init(sBeside.x * PATTERN_SIZE + ((sStep.x == 0) ? i : ((sStep.x > 0) ? 0 : PATTERN_SIZE - 1)),
						sBeside.y * PATTERN_SIZE + ((sStep.y == 0) ? i : ((sStep.y > 0) ? 0 : PATTERN_SIZE - 1)));
					for (z = iBottom; z < pcGrid->GetGroundHeight(sBeside.x, sBeside.y); z++)
					{
						iFaults += (IsFineKindSolid(pcGrid->GetPatternKind(sWall.x, sWall.y, z)) && !IsNaturalKind(pcGrid->GetPatternKind(sWall.x, sWall.y, z))) ? 0 : 1;
					}
				}
				(*piWalls)++;
			}
		}
	}
	return iFaults;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a fine place is in a cave: a box of that reach each way from its middle, or an egg of it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInCave(SInt32Vec3 sMiddle, SInt32Vec3 sReach, bool bBox, int32 x, int32 y, int32 z)
{
	float32	fX;
	float32	fY;
	float32	fZ;

	fX = (x + 0.5f - sMiddle.x) / sReach.x;
	fY = (y + 0.5f - sMiddle.y) / sReach.y;
	fZ = (z + 0.5f - sMiddle.z) / sReach.z;
	return bBox ? ((fabsf(fX) < 1.0f) && (fabsf(fY) < 1.0f) && (fabsf(fZ) < 1.0f)) : (fX * fX + fY * fY + fZ * fZ < 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// Digs a cave, in fine cells, under columns that have nothing under them: each that it's in or beside gets the ground there as levels of its
// own, from the top down to a level under the cave's, with the cave's air in them.
//
//////////////////////////////////////////////////////////////////////////
void DigCave(CCityGrid* pcGrid, SInt32Vec3 sMiddle, SInt32Vec3 sReach, bool bBox)
{
	SFinePattern	sPattern;
	STurnedPattern	asLevels[GROUND_LEVELS_MOST];
	int32			iLevels;
	int32			iLevel;
	int32			iBottom;
	int32			x;
	int32			y;
	int32			i;
	int32			iFineX;
	int32			iFineY;
	int32			iFineZ;

	for (y = (sMiddle.y - sReach.y) / PATTERN_SIZE - 1; y <= (sMiddle.y + sReach.y - 1) / PATTERN_SIZE + 1; y++)
	{
		for (x = (sMiddle.x - sReach.x) / PATTERN_SIZE - 1; x <= (sMiddle.x + sReach.x - 1) / PATTERN_SIZE + 1; x++)
		{
			iLevels = Lesser((pcGrid->GetBase(x, y) - (sMiddle.z - sReach.z) + PATTERN_SIZE - 1) / PATTERN_SIZE + 1, GROUND_LEVELS_MOST);
			iBottom = pcGrid->GetBase(x, y) - iLevels * PATTERN_SIZE;
			for (iLevel = 0; iLevel < iLevels; iLevel++)
			{
				for (i = 0; i < PATTERN_CELLS; i++)
				{
					iFineX = x * PATTERN_SIZE + i % PATTERN_SIZE;
					iFineY = y * PATTERN_SIZE + i / PATTERN_SIZE % PATTERN_SIZE;
					iFineZ = iBottom + iLevel * PATTERN_SIZE + i / (PATTERN_SIZE * PATTERN_SIZE);
					sPattern.auiKinds[i] = IsInCave(sMiddle, sReach, bBox, iFineX, iFineY, iFineZ) ? (uint16)FK_Air : pcGrid->GetPatternKind(iFineX, iFineY, iFineZ);
				}
				asLevels[iLevel] = pcGrid->GetPatterns()->Add(&sPattern);
			}
			pcGrid->SetFoundation(x, y, iLevels, asLevels);
		}
	}
}

