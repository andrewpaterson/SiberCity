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
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityHomes.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityRoutes.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/IndoorWays.h"
#include "SiberCityLib/PictureStore.h"
#include "SiberCityLib/StreetBuilder.h"


struct STestCity
{
	CCityMaker	cMaker;
	CFootPaths	cPaths;
	CIndoorWays	cWays;
	CCityRoutes	cRoutes;
	CCityHomes	cHomes;
};


//For what's built by hand, step by step, where a CCityMaker does all of it.
struct STestGround
{
	CCityLayout		cLayout;
	CPatternTable	cTable;
	CCityGrid		cGrid;
	CStreetBuilder	cStreets;
};


void	PlanTestCity(CCityLayout* pcLayout, uint32 uiSeed);

void	InitTestPaths(CFootPaths* pcPaths, CCityMaker* pcMaker);
void	InitTestCity(STestCity* psCity, uint32 uiSeed, int32 iWidth, int32 iDepth);
void	KillTestCity(STestCity* psCity);

void	InitTestGround(STestGround* psGround);
void	KillTestGround(STestGround* psGround);
void	FillTestGround(CCityGrid* pcGrid);

void	DrawExpectedArea(CCityGrid* pcGrid, CPictureStore* pcStore, Ptr<CCityArea> pArea, CBoardPicture* pcDest, uint16 uiBehind);
int32	CountDifferentPixels(Ptr<CImage> pImage, CBoardPicture* pcExpected);
void	KeepColours(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiDest);
int32	CountChangedColours(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiBefore);

bool	IsUnderVehicle(SCityVehicle* psVehicle, int32 x, int32 y);
bool	DoVehiclesTouch(SCityVehicle* psFirst, SCityVehicle* psSecond);


#endif // __TEST_CITY_HELPERS_H__

