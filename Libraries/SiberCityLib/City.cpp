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
#include <stddef.h>
#include <string.h>
#include "BaseLib/FNVHash.h"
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
	memset(&msRecipe, 0, sizeof(SCityRecipe));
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
	memset(&msRecipe, 0, sizeof(SCityRecipe));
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
void CCity::SetRecipe(const SCityRecipe* psRecipe) { msRecipe = *psRecipe; }
const SCityRecipe* CCity::GetRecipe(void) { return &msRecipe; }


//////////////////////////////////////////////////////////////////////////
//
// The items of an array whose struct has no gaps in it, and how many there are.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
static uint32 HashItems(CArrayTemplate<M>* pasItems, uint32 uiHash)
{
	uint32	uiItems;

	uiItems = (uint32)pasItems->NumElements();
	uiHash = FNVHash32(&uiItems, sizeof(uint32), uiHash);
	return FNVHash32(pasItems->GetData(), (lsize)pasItems->NumElements() * sizeof(M), uiHash);
}


//////////////////////////////////////////////////////////////////////////
//
// Of what a simulation goes by, so that one that was saved can tell whether this is the city that it was in.  What a
// simulation writes in the city isn't in it: whether a prop's gone or broken, and the state of its rooms and homes.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCity::GetHash(void)
{
	SCityRegion*	psRegion;
	SCityRoom*		psRoom;
	SCityHome*		psHome;
	SCityWindow*	psWindow;
	SCityFan*		psFan;
	SCityProp		sProp;
	uint32			uiHash;
	uint32			uiCount;
	size			ui;
	size			uiProp;

	uiHash = FNV_HASH32_START;
	for (ui = 0; ui < mcGrid.NumRegions(); ui++)
	{
		psRegion = mcGrid.GetRegion(ui);
		uiHash = FNVHash32(&psRegion->sColumns, sizeof(SCityRegionColumns), uiHash);
		uiHash = HashItems(&psRegion->asRuns, uiHash);
		for (uiProp = 0; uiProp < psRegion->asProps.NumElements(); uiProp++)
		{
			sProp = *psRegion->asProps.Get(uiProp);
			sProp.uiState &= (uint8)~(PROP_GONE | PROP_BROKEN);
			uiHash = FNVHash32(&sProp, sizeof(SCityProp), uiHash);
		}
	}
	for (ui = 0; ui < mcRooms.NumRooms(); ui++)
	{
		psRoom = mcRooms.GetRoom(ui);
		uiHash = FNVHash32(psRoom, offsetof(SCityRoom, uiState), uiHash);
	}
	for (ui = 0; ui < mcRooms.NumHomes(); ui++)
	{
		psHome = mcRooms.GetHome(ui);
		uiHash = FNVHash32(psHome, offsetof(SCityHome, uiPeople), uiHash);
	}
	for (ui = 0; ui < mcWindows.NumWindows(); ui++)
	{
		psWindow = mcWindows.Get(ui);
		uiHash = FNVHash32(psWindow, offsetof(SCityWindow, uiPad), uiHash);
	}
	for (ui = 0; ui < mcFans.NumFans(); ui++)
	{
		psFan = mcFans.Get(ui);
		uiHash = FNVHash32(psFan, offsetof(SCityFan, uiPad), uiHash);
	}
	uiCount = (uint32)mcRooms.NumCores();
	uiHash = FNVHash32(&uiCount, sizeof(uint32), uiHash);
	uiHash = HashItems(mcGrid.GetParking(), uiHash);
	uiHash = HashItems(mcRoads.GetNodes(), uiHash);
	uiHash = HashItems(mcRoads.GetEdges(), uiHash);
	uiHash = HashItems(mcBuses.GetStops(), uiHash);
	uiHash = HashItems(mcBuses.GetLines(), uiHash);
	return HashItems(mcBuses.GetWays(), uiHash);
}
