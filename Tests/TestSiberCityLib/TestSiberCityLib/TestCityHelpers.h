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
#ifndef __TEST_CITY_HELPERS_H__
#define __TEST_CITY_HELPERS_H__
#include <string.h>
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityFile.h"
#include "SiberCityLib/CityHomes.h"
#include "SiberCityLib/City.h"
#include "SiberCityLib/CityRoutes.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/CliffPatterns.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/IndoorWays.h"
#include "SiberCityLib/PictureStore.h"
#include "SiberCityLib/StreetBuilder.h"
#include "TestLib/Assert.h"


class CAreaMovers;


#define TEST_ANOTHER_ROAD	(12 * WALK_UNITS)	//As far over a road is another, on a bridge.
#define TEST_PICTURES		".." _FS_ ".." _FS_ ".." _FS_ "Pictures"	//The city's own, from where the tests are run.
#define TOWN_OF_EXTRACTORS	8		//The seed of a town of 192 game cells square, with galleys that have no wall for a fan.


struct STestCity
{
	CCity		cCity;
	CFootPaths	cPaths;
	CIndoorWays	cWays;
	CCityRoutes	cRoutes;
	CCityHomes	cHomes;
};


//For what's built by hand, step by step, where a CCity does all of it.
struct STestGround
{
	CCityLayout		cLayout;
	CPatternTable	cTable;
	CCityGrid		cGrid;
	CStreetBuilder	cStreets;
};


void	PlanTestCity(CCityLayout* pcLayout, uint32 uiSeed);

void	InitTestPaths(CFootPaths* pcPaths, CCity* pcCity);
void	InitTestCity(STestCity* psCity, uint32 uiSeed, int32 iWidth, int32 iDepth);
void	KillTestCity(STestCity* psCity);

void	InitTestGround(STestGround* psGround);
void	KillTestGround(STestGround* psGround);
void	FillTestGround(CCityGrid* pcGrid);
int32	CountCanalFaults(CCityLayout* pcLayout, CCityGrid* pcGrid, int32 iSkipped, int32* piColumns, int32* piWalls);

void	InitTestRows(SAreaRows* psRows, CCityArea* pcArea, uint32* puiColours, int32* piDepths);
void	DrawExpectedArea(CCityGrid* pcGrid, CPictureStore* pcStore, Ptr<CCityArea> pArea, CColourPicture* pcDest);
int32	CountDifferentPixels(Ptr<CCityArea> pArea, CColourPicture* pcExpected);
void	KeepColours(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiDest);
int32	CountChangedColours(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiBefore);
void	DrawMovers(Ptr<CCityArea> pArea, CAreaMovers* pcMovers, CCitySimulation* pcSimulation);

void	TickMinutes(CCitySimulation* pcSimulation, int32 iMinutes);
void	StopDriving(CCitySimulation* pcSimulation);
int64	CountMoney(CCityBehaviour* pcPeople);
void	ShowWholeCity(CCityBehaviour* pcPeople, CCity* pcCity);

bool	LoadBytes(CCityFile* pcFile, uint8* puiBytes, size uiBytes);

bool	IsUnderVehicle(SCityVehicle* psVehicle, int32 x, int32 y);
bool	IsUnderAny(CCityTraffic* pcTraffic, SInt32Vec3 sPlace, bool bMoving = false);
bool	DoVehiclesTouch(SCityVehicle* psFirst, SCityVehicle* psSecond);
int32	CountTouching(CCityTraffic* pcTraffic);
SInt32Vec2	FindBusyPlace(CCityTraffic* pcTraffic);
bool	IsPlaceInRoad(CCity* pcCity, uint16 uiPlace);
bool	IsPlaceOutside(CCity* pcCity, uint16 uiPlace);


//////////////////////////////////////////////////////////////////////////
//
// An array with something for each of so many people, spots or whatever,
// all the same to begin with.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void InitFilled(CArrayTemplate<M>* paDest, size uiNum, M tValue)
{
	size	ui;

	paDest->Init();
	for (ui = 0; ui < uiNum; ui++)
	{
		paDest->Add(&tValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a section of a city's file has so many of something, as they are in memory.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void AssertSection(CCityFile* pcFile, uint16 uiSection, const M* pasExpected, size uiExpected)
{
	const SCitySection*	psSection;

	psSection = pcFile->FindSection(uiSection);
	AssertSize(uiExpected, psSection->uiItems);
	AssertInt(0, psSection->uiOffset % CITY_SECTOR_BYTES);
	AssertTrue(memcmp(pasExpected, pcFile->GetItems(uiSection), uiExpected * sizeof(M)) == 0);
}


template<class M>
void AssertSection(CCityFile* pcFile, uint16 uiSection, CArrayTemplate<M>* pasExpected)
{
	AssertSection(pcFile, uiSection, pasExpected->GetData(), pasExpected->NumElements());
}


void ClearParked(CCity* pcCity, COwnedVehicles* pcVehicles);
void DigCave(CCityGrid* pcGrid, SInt32Vec3 sMiddle, SInt32Vec3 sReach, bool bBox);


#endif // __TEST_CITY_HELPERS_H__

