/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BuildingBuilder.h"
#include "CityMaker.h"
#include "CityPlanner.h"
#include "StreetBuilder.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMaker::Init(void)
{
	mcLayout.Init(0, 0);
	mcPatterns.Init();
	mcGrid.Init(0, 0, &mcPatterns);
	mcPictures.Init();
	mcRoads.Init();
	mcRecords.Init();
	muiSeed = 0;
	miRelief = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityMaker::Kill(void)
{
	mcRecords.Kill();
	mcRoads.Kill();
	mcPictures.Kill();
	mcGrid.Kill();
	mcPatterns.Kill();
	mcLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In place of any city made before.  iWidth and iDepth are in game cells,
// and iRelief is as high as the ground may rise, in fine cells.
//
//////////////////////////////////////////////////////////////////////////
void CCityMaker::Make(uint32 uiSeed, int32 iWidth, int32 iDepth, int32 iRelief)
{
	CCityPlanner		cPlanner;
	CStreetBuilder		cStreets;
	CBuildingBuilder	cBuildings;
	CGroundMaker		cGround;

	Kill();
	mcLayout.Init(iWidth, iDepth);
	mcPatterns.Init();
	mcGrid.Init(iWidth, iDepth, &mcPatterns);
	mcPictures.Init();
	mcRoads.Init();
	mcRecords.Init();
	muiSeed = uiSeed;

	cPlanner.Init(&mcLayout, uiSeed);
	cPlanner.Plan();
	cPlanner.Kill();

	cStreets.Init(&mcLayout, &mcGrid);
	cStreets.Build();

	cBuildings.Init(&mcLayout, &mcGrid);
	cBuildings.Build();

	cGround.Init(&mcLayout, &cStreets, &mcGrid, uiSeed, iRelief);
	if (cGround.Plan())
	{
		cGround.Make();
	}
	miRelief = cGround.GetRelief();
	cBuildings.HangSigns();

	mcRoads.Make(&mcLayout);
	mcRecords.Make(&mcLayout, &cBuildings, &cGround, &mcRoads);
	cGround.Kill();
	cBuildings.Kill();
	cStreets.Kill();

	mcPictures.Gather(&mcGrid);
}

