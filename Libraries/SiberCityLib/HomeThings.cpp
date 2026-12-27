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
#include "CityMaker.h"
#include "HomeThings.h"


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
	masChanged.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// All of it's there again.
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		masThings.Get(ui)->psProp->uiState &= (uint8)~PROP_GONE;
	}
	masChanged.Kill();
	mauiHas.Kill();
	mauiFirst.Kill();
	masThings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A place to sleep among others has nothing in it that's whoever sleeps there's, but for what they keep to themselves.
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::Make(CCityMaker* pcCity, CCityHomes* pcHomes)
{
	SHomeArea*	psArea;
	SCityHome*	psHome;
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
		mauiHas.Add(&uiHas);
		psArea = pcHomes->GetArea(uiDwelling);
		if (IsSleepersKind(psArea->uiKind))
		{
			continue;
		}
		psHome = pcCity->mcRooms.GetHome(psArea->uiHome);
		for (ui = psHome->uiFirstRoom; ui < (size)psHome->uiFirstRoom + psHome->uiRooms; ui++)
		{
			AddRoom(pcCity, (uint16)ui);
		}
	}
	uiFirst = (uint32)masThings.NumElements();
	mauiFirst.Add(&uiFirst);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CHomeThings::AddRoom(CCityMaker* pcCity, uint16 uiRoom)
{
	SHomeThing	sThing;
	SCityRoom*	psRoom;
	SRoomCell*	psCell;
	SCityProp*	psProp;
	size		uiProps;
	int32		iLevel;
	int32		x;
	int32		y;

	psRoom = pcCity->mcRooms.GetRoom(uiRoom);
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			psCell = pcCity->mcRooms.GetCell(x, y, psRoom->uiStorey);
			if ((psCell == NULL) || (psCell->uiRoom != uiRoom))
			{
				continue;
			}
			iLevel = pcCity->mcGrid.GetStoreyLevel(x, y, psRoom->uiStorey);
			for (uiProps = pcCity->mcGrid.GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				sThing.uiThing = (psProp->uiLevel == iLevel) ? FindValuableOf(GetPlainProp(psProp->uiProp)) : (uint8)VALUABLE_NONE;
				if (sThing.uiThing != VALUABLE_NONE)
				{
					sThing.psProp = psProp;
					sThing.sCell.Init(x, y);
					masThings.Add(&sThing);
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
void CHomeThings::Show(uint16 uiDwelling, uint64 uiHas)
{
	SHomeThing*	psThing;
	uint8		uiState;
	uint32		ui;

	*mauiHas.Get(uiDwelling) = uiHas;
	for (ui = *mauiFirst.Get(uiDwelling); ui < *mauiFirst.Get((size)uiDwelling + 1); ui++)
	{
		psThing = masThings.Get((size)ui);
		uiState = (uint8)((psThing->psProp->uiState & ~PROP_GONE) | (((uiHas & ((uint64)1 << psThing->uiThing)) == 0) ? PROP_GONE : 0));
		if (uiState != psThing->psProp->uiState)
		{
			psThing->psProp->uiState = uiState;
			if (masChanged.NumElements() < THINGS_CHANGED_MOST)
			{
				masChanged.Add(&psThing->sCell);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CHomeThings::GetHas(uint16 uiDwelling) { return *mauiHas.Get(uiDwelling); }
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

