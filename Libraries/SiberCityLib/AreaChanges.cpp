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
#include "AreaChanges.h"


//All in ticks, of 20 a second.
#define WINDOW_ROUND		1200	//The least time between a window that's used going on and going on again.
#define NEON_ROUND			300		//Between bouts of flickering.
#define NEON_BOUT			44
#define NEON_LETTER_TICKS	14		//For each part of a sign to come on after the one before it.
#define NEON_LETTER_ROUND	220
#define NEON_LETTER_BLINK	8		//At the end of a round it goes out and on again, for this long each, and
#define NEON_LETTER_BLINKS	32		//for this long in all.
#define SHOP_ROUND			400
#define SHOP_TICKS			9
#define BEACON_ROUND		36
#define BEACON_ON			12
#define SCREEN_TICKS		7
#define MOSS_TICKS			40
#define SHOW_BETWEEN		4		//Ticks that a big screen has none of its pictures.


//What's alike doesn't all behave alike: which of these sorts something is says whether it changes, and those below
//CHANGE_SORTS that no line speaks of never do.
#define CHANGE_SORTS		12
#define WINDOWS_USED		5		//Somebody's in and out of the first of them: the first for 2 tenths of the time and each after for one more.
#define SHOPS_FAILING		1		//The first has a tube that's going, and
#define SHOPS_SHOWING		5		//the others up to here have something on their screens.
#define FANS_TURNING		9
#define NEON_FLICKERING		5
#define NEON_LETTERED		8		//The parts of those from there to here come on one after another.


//////////////////////////////////////////////////////////////////////////
//
// A number that has nothing to do with it to look at, but is always the
// same one.
//
//////////////////////////////////////////////////////////////////////////
uint32 MixNumber(uint32 uiNumber)
{
	uiNumber ^= uiNumber >> 16;
	uiNumber *= 0x7feb352d;
	uiNumber ^= uiNumber >> 15;
	uiNumber *= 0x846ca68b;
	return uiNumber ^ (uiNumber >> 16);
}


//////////////////////////////////////////////////////////////////////////
//
// By where in the city something is, its level being from the ground.  Both levels of a storey have the same, as a
// window or a fan is on both.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetOwnNumber(uint16 uiX, uint16 uiY, uint16 uiLevel)
{
	return MixNumber(((uint32)uiX << 20) ^ ((uint32)uiY << 8) ^ (uint32)(uiLevel / LEVELS_IN_STOREY));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::Init(CCityGrid* pcGrid, CPictureStore* pcStore, CCityRooms* pcRooms)
{
	mpcRooms = pcRooms;
	mcPictures.Init(pcStore, pcGrid->GetPropTable());
	masChanges.Init();
	masLights.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::Kill(void)
{
	masLights.Kill();
	masChanges.Kill();
	mcPictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaChanges::NumChanges(void) const { return masChanges.NumElements(); }
SAreaChange* CAreaChanges::GetChange(size uiChange) { return masChanges.Get(uiChange); }
SChangingPicture* CAreaChanges::GetPicture(SAreaChange* psChange) { return mcPictures.Get(psChange->uiPicture); }		//Only until the next is asked for: there may be more of them then.


//////////////////////////////////////////////////////////////////////////
//
// All there are in the area, whose pictures have just been chosen.
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::Find(Ptr<CCityArea> pArea)
{
	SAreaPicture*		psShown;
	SChangingPicture*	psPicture;
	SRoomCell*			psCell;
	SAreaChange			sChange;
	size				ui;

	masChanges.ReInit();
	pArea->GetDrawer()->MakeFrames(&mcPictures);
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		psPicture = mcPictures.Get(psShown->uiWhole);
		if (psPicture == NULL)
		{
			continue;
		}
		sChange.uiPicture = psShown->uiWhole;
		sChange.uiShown = ui;
		sChange.uiX = psShown->uiX;
		sChange.uiY = psShown->uiY;
		psCell = ((psPicture->eChange == PC_Window) || (psPicture->eChange == PC_Shop)) ? mpcRooms->GetCell(psShown->uiX, psShown->uiY, psShown->uiLevel / LEVELS_IN_STOREY) : NULL;
		sChange.uiRoom = (psCell != NULL) ? psCell->uiRoom : CITY_NONE;
		sChange.uiOwn = GetOwnNumber(psShown->uiX, psShown->uiY, psShown->uiLevel);
		sChange.iFrame = -1;
		masChanges.Add(&sChange);
	}
	FindLights(pArea->GetGlow());
}


//////////////////////////////////////////////////////////////////////////
//
// The signs that light it.  Each changes as its picture does, as it has the same number of its own.
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::FindLights(CAreaGlow* pcGlow)
{
	SAreaLight*	psLight;
	SAreaChange	sChange;
	size		ui;

	masLights.ReInit();
	for (ui = 0; ui < pcGlow->NumLights(); ui++)
	{
		psLight = pcGlow->GetLight(ui);
		if (mcPictures.Get(psLight->uiPicture) != NULL)
		{
			sChange.uiPicture = psLight->uiPicture;
			sChange.uiShown = ui;
			sChange.uiX = psLight->uiX;
			sChange.uiY = psLight->uiY;
			sChange.uiRoom = CITY_NONE;
			sChange.uiOwn = GetOwnNumber(psLight->uiX, psLight->uiY, psLight->uiLevel);
			sChange.iFrame = -1;
			masLights.Add(&sChange);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far something is from the others like it, in ticks, and which of the sorts it is.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLate(uint32 uiOwn) { return (int32)((uiOwn >> 8) & 0xffff); }
static int32 GetSort(uint32 uiOwn) { return (int32)(uiOwn % CHANGE_SORTS); }


//////////////////////////////////////////////////////////////////////////
//
// One that nobody's known to be behind: it's used, or it never changes.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetWindowFrame(uint32 uiOwn, int32 iTick)
{
	int32	iRound;
	int32	iAt;

	iRound = WINDOW_ROUND + (int32)((uiOwn >> 4) % (3 * WINDOW_ROUND));
	iAt = (iTick + GetLate(uiOwn)) % iRound;
	return ((GetSort(uiOwn) < WINDOWS_USED) && (iAt < iRound * (2 + GetSort(uiOwn)) / 10)) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A shop that's lit.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetShopFrame(uint32 uiOwn, int32 iTick)
{
	int32	iAt;

	if (GetSort(uiOwn) < SHOPS_FAILING)
	{
		iAt = (iTick + GetLate(uiOwn)) % (SHOP_ROUND + (int32)((uiOwn >> 5) % SHOP_ROUND));
		return (iAt < NEON_BOUT) ? (int32)(MixNumber(uiOwn + (uint32)(iAt / 2)) & 1) * 2 : 0;
	}
	return ((GetSort(uiOwn) < SHOPS_SHOWING) && (MixNumber(uiOwn + (uint32)(iTick / SHOP_TICKS)) % 3 == 0)) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetNeonFrame(uint32 uiOwn, int32 iTick)
{
	int32	iAt;

	if (GetSort(uiOwn) < NEON_FLICKERING)
	{
		iAt = (iTick + GetLate(uiOwn)) % (NEON_ROUND + (int32)((uiOwn >> 5) % NEON_ROUND));
		return (iAt < NEON_BOUT) ? (int32)(MixNumber(uiOwn + (uint32)(iAt / 3)) & 1) : 0;
	}
	if (GetSort(uiOwn) < NEON_LETTERED)
	{
		iAt = (iTick + GetLate(uiOwn)) % NEON_LETTER_ROUND;
		if (iAt < NEON_LETTERS * NEON_LETTER_TICKS)
		{
			return 1 + iAt / NEON_LETTER_TICKS;
		}
		return ((iAt >= NEON_LETTER_ROUND - NEON_LETTER_BLINKS) && (((iAt / NEON_LETTER_BLINK) & 1) != 0)) ? 1 : 0;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Which frame it's on.  A window or a shop is lit by who's behind it.  What else is alike doesn't all behave alike: most signs
// never change.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::GetFrame(SAreaChange* psChange, CCitySimulation* pcSimulation, int32 iTick)
{
	ETrafficLight		eLight;
	SChangingPicture*	psPicture;
	uint32				uiOwn;
	int32				iAt;

	psPicture = GetPicture(psChange);
	uiOwn = psChange->uiOwn;
	switch (psPicture->eChange)
	{
	case PC_Window:
		if (psChange->uiRoom != CITY_NONE)
		{
			return (pcSimulation->GetBehaviour()->IsRoomLit(psChange->uiRoom) == psPicture->bDark) ? 1 : 0;
		}
		return psPicture->bDark ? 0 : GetWindowFrame(uiOwn, iTick);

	case PC_Shop:
		if ((psChange->uiRoom != CITY_NONE) ? !pcSimulation->GetBehaviour()->IsRoomLit(psChange->uiRoom) : psPicture->bDark)
		{
			return psPicture->iFrames - 1;
		}
		return GetShopFrame(uiOwn, iTick);

	case PC_Fan:
		return (GetSort(uiOwn) < FANS_TURNING) ? (iTick / (1 + GetSort(uiOwn) % 2) + GetLate(uiOwn)) % psPicture->iFrames : 0;

	case PC_Neon:
		return GetNeonFrame(uiOwn, iTick);

	case PC_Screen:
		return 1 + (iTick / SCREEN_TICKS + GetLate(uiOwn)) % SCREEN_FRAMES;

	case PC_Show:
		//Both its halves are alike.
		iAt = iTick + psPicture->iLate;
		return ((iAt % SHOW_TICKS) < SHOW_BETWEEN) ? SCREEN_SHOWS : (iAt / SHOW_TICKS) % SCREEN_SHOWS;

	case PC_Moss:
		return (iTick / MOSS_TICKS + GetLate(uiOwn)) % MOSS_FRAMES;

	case PC_Beacon:
		return ((iTick + GetLate(uiOwn)) % BEACON_ROUND < BEACON_ON) ? 0 : 1;

	case PC_TrafficLight:
		//What's seen of one is what those who are going north see.
		return pcSimulation->GetTraffic()->FindLight(psChange->uiX, psChange->uiY, CS_North, &eLight) ? 1 + eLight : 0;

	default:
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The frame of each of them that the area draws next, and is lit by.  Returns how many of them aren't as they were.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::Choose(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	SAreaChange*	psChange;
	size			ui;
	int32			iFrame;
	int32			iChanged;

	iChanged = 0;
	for (ui = 0; ui < masChanges.NumElements(); ui++)
	{
		psChange = masChanges.Get(ui);
		iFrame = GetFrame(psChange, pcSimulation, iTick);
		if (iFrame != psChange->iFrame)
		{
			psChange->iFrame = iFrame;
			pArea->GetDrawer()->GetLook(psChange->uiShown)->uiLook = (size)iFrame + 1;
			iChanged++;
		}
	}
	ChooseLights(pArea->GetGlow(), pcSimulation, iTick);
	return iChanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::ChooseLights(CAreaGlow* pcGlow, CCitySimulation* pcSimulation, int32 iTick)
{
	SAreaChange*	psChange;
	size			ui;
	int32			iFrame;

	for (ui = 0; ui < masLights.NumElements(); ui++)
	{
		psChange = masLights.Get(ui);
		iFrame = GetFrame(psChange, pcSimulation, iTick);
		if (iFrame != psChange->iFrame)
		{
			psChange->iFrame = iFrame;
			pcGlow->SetFrame(psChange->uiShown, iFrame, GetPicture(psChange));
		}
	}
}
