/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "City.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCity::Init(void)
{
	mcLayout.Init(0, 0);
	InitParts();
	muiSeed = 0;
	miRelief = 0;
	memset(&msMade, 0, sizeof(SCityMade));
	msMade.bNumbersFit = true;
	msMade.bRoadsGood = true;
}


//////////////////////////////////////////////////////////////////////////
//
// All but the layout, which says how large they are and what lots there are.
//
//////////////////////////////////////////////////////////////////////////
void CCity::InitParts(void)
{
	mcPatterns.Init();
	mcGrid.Init(mcLayout.GetWidth(), mcLayout.GetDepth(), &mcPatterns);
	mcPictures.Init();
	mcRoads.Init();
	mcBuses.Init();
	mcRooms.Init(&mcLayout);
	mcWindows.Init();
	mcFans.Init();
	mcRecords.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCity::Kill(void)
{
	mcRecords.Kill();
	mcFans.Kill();
	mcWindows.Kill();
	mcRooms.Kill();
	mcBuses.Kill();
	mcRoads.Kill();
	mcPictures.Kill();
	mcGrid.Kill();
	mcPatterns.Kill();
	mcLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In place of any city there was.
//
//////////////////////////////////////////////////////////////////////////
void CCity::Clear(int32 iWidth, int32 iDepth)
{
	Kill();
	mcLayout.Init(iWidth, iDepth);
}


//////////////////////////////////////////////////////////////////////////
//
// Its layout is planned, and the rest can be made from that.
//
//////////////////////////////////////////////////////////////////////////
void CCity::Begin(uint32 uiSeed)
{
	InitParts();
	muiSeed = uiSeed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCity::SetRelief(int32 iRelief) { miRelief = iRelief; }
CCityLayout* CCity::GetLayout(void) { return &mcLayout; }
CPatternTable* CCity::GetPatterns(void) { return &mcPatterns; }
CCityGrid* CCity::GetGrid(void) { return &mcGrid; }
CPictureList* CCity::GetPictures(void) { return &mcPictures; }
CRoadGraph* CCity::GetRoads(void) { return &mcRoads; }
CBusLines* CCity::GetBuses(void) { return &mcBuses; }
CCityRooms* CCity::GetRooms(void) { return &mcRooms; }
CCityWindows* CCity::GetWindows(void) { return &mcWindows; }
CCityFans* CCity::GetFans(void) { return &mcFans; }
CCityRecords* CCity::GetRecords(void) { return &mcRecords; }
uint32 CCity::GetSeed(void) { return muiSeed; }
int32 CCity::GetRelief(void) { return miRelief; }
SCityMade* CCity::GetMade(void) { return &msMade; }

