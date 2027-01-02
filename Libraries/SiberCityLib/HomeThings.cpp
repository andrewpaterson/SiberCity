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
#include <stdlib.h>
#include "CityHomes.h"
#include "City.h"
#include "HomeThings.h"
#include "Props.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::Init(void)
{
	masThings.Init();
	mauiFirst.Init();
	mauiHas.Init();
	mauiBroken.Init();
	masBins.Init();
	mauiFirstBin.Init();
	masMachines.Init();
	masCounters.Init();
	mauiCounterAreas.Init();
	masWalls.Init();
	masChanged.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// All of it's there again, and works.
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		masThings.Get(ui)->psProp->uiState &= (uint8)~(PROP_GONE | PROP_BROKEN);
	}
	for (ui = 0; ui < masBins.NumElements(); ui++)
	{
		masBins.Get(ui)->psProp->uiState &= (uint8)~PROP_BROKEN;
	}
	for (ui = 0; ui < masMachines.NumElements(); ui++)
	{
		masMachines.Get(ui)->psProp->uiState &= (uint8)~PROP_BROKEN;
	}
	for (ui = 0; ui < masCounters.NumElements(); ui++)
	{
		masCounters.Get(ui)->psProp->uiState &= (uint8)~PROP_BROKEN;
	}
	masChanged.Kill();
	masWalls.Kill();
	mauiCounterAreas.Kill();
	masCounters.Kill();
	masMachines.Kill();
	mauiFirstBin.Kill();
	masBins.Kill();
	mauiBroken.Kill();
	mauiHas.Kill();
	mauiFirst.Kill();
	masThings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A place to sleep among others has nothing in it that's whoever sleeps there's, but for what they keep to themselves.
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::Make(CCity* pcCity, CCityHomes* pcHomes)
{
	SHomeArea*	psArea;
	uint64		uiHas;
	uint32		uiFirst;
	size		uiDwelling;
	size		ui;

	Kill();
	Init();
	uiHas = 0;
	for (uiDwelling = 0; uiDwelling < pcHomes->NumDwellings(); uiDwelling++)
	{
		uiFirst = (uint32)masThings.NumElements();
		mauiFirst.Add(&uiFirst);
		*mauiFirstBin.Add() = (uint32)masBins.NumElements();
		mauiHas.Add(&uiHas);
		mauiBroken.Add(&uiHas);
		psArea = pcHomes->GetArea(uiDwelling);
		if (!IsSleepersKind(psArea->uiKind))
		{
			AddHome(pcCity, psArea->uiHome, HT_Kept);
		}
	}
	uiFirst = (uint32)masThings.NumElements();
	mauiFirst.Add(&uiFirst);
	*mauiFirstBin.Add() = (uint32)masBins.NumElements();
	for (ui = pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		if ((psArea->uiHome != CITY_NONE) && ((psArea->uiArea == HA_Firm) || (psArea->uiKind == HK_Shrine)))
		{
			AddHome(pcCity, psArea->uiHome, (psArea->uiKind == HK_Shrine) ? HT_Walls : HT_Machines);
		}
		else if ((psArea->uiHome != CITY_NONE) && (psArea->uiArea == HA_Shop))
		{
			AddHome(pcCity, psArea->uiHome, HT_Counters);
			while (mauiCounterAreas.NumElements() < masCounters.NumElements())
			{
				*mauiCounterAreas.Add() = (uint16)ui;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::AddHome(CCity* pcCity, uint16 uiHome, EHomeThings eWhich)
{
	SCityHome*	psHome;
	size		ui;

	psHome = pcCity->GetRooms()->GetHome(uiHome);
	for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
	{
		AddRoom(pcCity, (uint16)ui, eWhich);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Either what's kept there, or the machines and counters there that look different once they're broken, or a shrine's wall of lights.
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::AddRoom(CCity* pcCity, uint16 uiRoom, EHomeThings eWhich)
{
	SHomeThing	sThing;
	SCityRoom*	psRoom;
	SRoomCell*	psCell;
	SCityProp*	psProp;
	size		uiProps;
	int32		iLevel;
	int32		x;
	int32		y;

	psRoom = pcCity->GetRooms()->GetRoom(uiRoom);
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			psCell = pcCity->GetRooms()->GetCell(x, y, psRoom->uiStorey);
			if ((psCell == NULL) || (psCell->uiRoom != uiRoom))
			{
				continue;
			}
			iLevel = pcCity->GetGrid()->GetStoreyLevel(x, y, psRoom->uiStorey);
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				sThing.psProp = psProp;
				sThing.sCell.Init(x, y);
				sThing.uiThing = (psProp->uiLevel == iLevel) ? FindValuableOf(GetPlainProp(psProp->uiProp)) : (uint8)VALUABLE_NONE;
				if ((eWhich == HT_Kept) && (sThing.uiThing != VALUABLE_NONE))
				{
					masThings.Add(&sThing);
				}
				else if ((eWhich == HT_Kept) && (psProp->uiLevel == iLevel) && (GetPlainProp(psProp->uiProp) == PR_RubbishBin))
				{
					masBins.Add(&sThing);
				}
				else if ((eWhich == HT_Machines) && (psProp->uiLevel == iLevel) && (sThing.uiThing == VALUABLE_NONE) && (GetBrokenProp(psProp->uiProp) != psProp->uiProp))
				{
					masMachines.Add(&sThing);
				}
				else if ((eWhich == HT_Counters) && (psProp->uiLevel == iLevel) && (GetSmashedProp(psProp->uiProp) != psProp->uiProp))
				{
					masCounters.Add(&sThing);
				}
				if ((eWhich == HT_Walls) && (GetPlainProp(psProp->uiProp) == PR_WallOfLights))
				{
					masWalls.Add(&sThing);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't among uiHas isn't there, whether it never was or has gone.
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::Show(uint16 uiDwelling, uint64 uiHas, uint64 uiBroken)
{
	SHomeThing*	psThing;
	uint64		uiBit;
	uint32		ui;

	*mauiHas.Get(uiDwelling) = uiHas;
	*mauiBroken.Get(uiDwelling) = uiBroken;
	for (ui = *mauiFirst.Get(uiDwelling); ui < *mauiFirst.Get((size)uiDwelling + 1); ui++)
	{
		psThing = masThings.Get((size)ui);
		uiBit = (uint64)1 << psThing->uiThing;
		SetState(psThing, (uint8)((((uiHas & uiBit) == 0) ? PROP_GONE : 0) | (((uiBroken & uiBit) != 0) ? PROP_BROKEN : 0)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::ShowBins(uint16 uiDwelling, bool bFull)
{
	uint32	ui;

	for (ui = *mauiFirstBin.Get(uiDwelling); ui < *mauiFirstBin.Get((size)uiDwelling + 1); ui++)
	{
		SetState(masBins.Get((size)ui), (uint8)(bFull ? PROP_BROKEN : 0));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's to be drawn again if it isn't as it was.
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::SetState(SHomeThing* psThing, uint8 uiState)
{
	uiState = (uint8)((psThing->psProp->uiState & ~(PROP_GONE | PROP_BROKEN)) | uiState);
	if (uiState != psThing->psProp->uiState)
	{
		psThing->psProp->uiState = uiState;
		SetChanged(psThing->sCell);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What stands there is to be drawn again.
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::SetChanged(SInt32Vec2 sCell)
{
	if (masChanged.NumElements() < THINGS_CHANGED_MOST)
	{
		masChanged.Add(&sCell);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What there is that works, a bit for each EValuable.
//
//////////////////////////////////////////////////////////////////////////
uint64 CHomeThings::GetWorking(uint16 uiDwelling) { return *mauiHas.Get(uiDwelling) & ~*mauiBroken.Get(uiDwelling); }
size CHomeThings::NumBins(uint16 uiDwelling) { return (size)(*mauiFirstBin.Get((size)uiDwelling + 1) - *mauiFirstBin.Get(uiDwelling)); }
SHomeThing* CHomeThings::GetBin(uint16 uiDwelling, size uiBin) { return masBins.Get((size)*mauiFirstBin.Get(uiDwelling) + uiBin); }
size CHomeThings::NumMachines(void) const { return masMachines.NumElements(); }
SHomeThing* CHomeThings::GetMachine(size uiMachine) { return masMachines.Get(uiMachine); }
size CHomeThings::NumCounters(void) const { return masCounters.NumElements(); }
SHomeThing* CHomeThings::GetCounter(size uiCounter) { return masCounters.Get(uiCounter); }
uint16 CHomeThings::GetCounterArea(size uiCounter) { return *mauiCounterAreas.Get(uiCounter); }
void CHomeThings::ShowCounter(size uiCounter, bool bSmashed) { SetState(masCounters.Get(uiCounter), (uint8)(bSmashed ? PROP_BROKEN : 0)); }
size CHomeThings::NumWalls(void) const { return masWalls.NumElements(); }
SHomeThing* CHomeThings::GetWall(size uiWall) { return masWalls.Get(uiWall); }
void CHomeThings::ShowMachine(size uiMachine, bool bBroken) { SetState(masMachines.Get(uiMachine), (uint8)(bBroken ? PROP_BROKEN : 0)); }
size CHomeThings::NumThings(uint16 uiDwelling) { return (size)(*mauiFirst.Get((size)uiDwelling + 1) - *mauiFirst.Get(uiDwelling)); }
SHomeThing* CHomeThings::GetThing(uint16 uiDwelling, size uiThing) { return masThings.Get((size)*mauiFirst.Get(uiDwelling) + uiThing); }


//////////////////////////////////////////////////////////////////////////
//
// Whether any have come or gone, since this was last asked, within iFar game cells of sMiddle, or in so many places that it isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CHomeThings::TakeChanges(SInt32Vec2 sMiddle, int32 iFar)
{
	SInt32Vec2*	psCell;
	size		ui;
	bool		bAny;

	bAny = masChanged.NumElements() >= THINGS_CHANGED_MOST;
	for (ui = 0; ui < masChanged.NumElements(); ui++)
	{
		psCell = masChanged.Get(ui);
		bAny |= (abs(psCell->x - sMiddle.x) <= iFar) && (abs(psCell->y - sMiddle.y) <= iFar);
	}
	masChanged.ReInit();
	return bAny;
}

