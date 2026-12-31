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
#include "CityNumbers.h"
#include "BuildingFittings.h"
#include "CityChance.h"
#include "CityFans.h"
#include "PanePictures.h"
#include "WindowOpening.h"


#define BARS_BY_ESCAPE	60		//Of 100 floors of a home that a fire escape goes past, how many have bars,
#define BARS_HIGH		3		//how many that nothing goes past do,
#define BARS_SHOP		35		//and shops' fronts,
#define BARS_RICH_SHOP	85		//where there's more to steal.


//Of 100 homes' floors at the ground, how many have burglar bars in each kind of district.
static const int32	gaiGroundBars[CD_Max] = {25, 45, 60, 50, 45, 25, 45};


//////////////////////////////////////////////////////////////////////////
//
// Of 100 floors with a window like it, how many have burglar bars for it.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingFittings::GetBarsChance(const SCityWindow* psWindow, uint8 uiRoomKind)
{
	switch (psWindow->uiGlazing)
	{
	case GZ_Shop:
		return ((uiRoomKind == RK_PawnShop) || (uiRoomKind == RK_Pharmacy) || (uiRoomKind == RK_Bank)) ? BARS_RICH_SHOP : BARS_SHOP;
	case GZ_Office:
		return 0;		//It's all glass.
	default:
		if ((psWindow->uiFlags & WINDOW_LOW) != 0)
		{
			return gaiGroundBars[mpcLayout->GetDistrictOf(mpcLayout->GetLotAt(psWindow->uiX, psWindow->uiY))];
		}
		return ((psWindow->uiFlags & WINDOW_BY_ESCAPE) != 0) ? BARS_BY_ESCAPE : BARS_HIGH;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsByFireEscape(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SCityProp*	psProp;
	SInt32Vec2	sBeside;
	size		uiProps;
	int32		iHeight;

	sBeside = GetBeside(x, y, eSide);
	if (!mpcLayout->IsInside(sBeside.x, sBeside.y))
	{
		return false;
	}
	iHeight = mpcGrid->GetStoreyHeight(x, y, iStorey);
	for (uiProps = mpcGrid->GetProps(sBeside.x, sBeside.y, &psProp); uiProps > 0; uiProps--)
	{
		if (((psProp->uiProp == PR_FireEscape) || (psProp->uiProp == PR_FireEscapeTop)) && (GetPropTurn(psProp) == GetOppositeSide(eSide)) && (abs(mpcGrid->GetPropPlace(sBeside.x, sBeside.y, psProp).z - iHeight) < STOREY_HEIGHT / 2))
		{
			return true;
		}
		psProp++;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's added for a wall that has none.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::AddWindow(CCityWindows* pcDest, uint16 uiRoom, uint8 uiRoomKind, SInt32Vec3 sPlace, ECitySide eSide)
{
	SGlazing		sGlazing;
	SWindowOpening	sOpening;
	SCityWindow		sWindow;

	mcHanger.GetGlass(sPlace.x, sPlace.y, eSide, sPlace.z * LEVELS_IN_STOREY + 1, &sGlazing);
	if (sGlazing.uiBoxes == 0)
	{
		mcHanger.GetGlass(sPlace.x, sPlace.y, eSide, sPlace.z * LEVELS_IN_STOREY, &sGlazing);
	}
	if (sGlazing.uiBoxes == 0)
	{
		return;
	}
	sWindow.uiX = (uint16)sPlace.x;
	sWindow.uiY = (uint16)sPlace.y;
	sWindow.uiRoom = uiRoom;
	sWindow.uiStorey = (uint8)sPlace.z;
	sWindow.uiSide = (uint8)eSide;
	sWindow.uiGlazing = (uint8)sGlazing.eGlazing;
	sWindow.uiPad = 0;
	FindOpening(&sOpening, &sGlazing, GetSidePanes(GetPanesNumber(sWindow.uiX, sWindow.uiY, (uint16)(sPlace.z * LEVELS_IN_STOREY)), eSide));
	sWindow.uiOpens = (uint8)(IsCellKind(uiRoomKind) ? WN_Shut : sOpening.eOpens);
	if (sWindow.uiOpens == WN_Shut)
	{
		sOpening.Init();
	}
	sWindow.sOpen = sOpening.GetOpen();
	sWindow.uiFlags = (uint8)((IsByFireEscape(sPlace.x, sPlace.y, eSide, sPlace.z) ? WINDOW_BY_ESCAPE : 0) | ((sPlace.z == 0) ? WINDOW_LOW : 0));
	pcDest->Add(&sWindow);
}


//////////////////////////////////////////////////////////////////////////
//
// Bars are put on every window of a home's or a shop's floor, or on none of them: a floor with one window that a burglar gets to has them
// as often as that window would.  What a building's units share is one unit.  A cell always has them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::BarWindows(CCityRooms* pcRooms, CCityWindows* pcWindows)
{
	CArrayTemplate<int32>	aiChances;		//By unit, each home and then what each lot's share, and storey.
	SCityWindow*			psWindow;
	SCityRoom*				psRoom;
	int32*					piChance;
	size					uiUnit;
	size					ui;
	int32					iPass;

	aiChances.Init();
	aiChances.AddNum((pcRooms->NumHomes() + pcRooms->NumLots()) * CHANCE_STOREYS);
	aiChances.Zero();
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (ui = 0; ui < pcWindows->NumWindows(); ui++)
		{
			psWindow = pcWindows->Get(ui);
			psRoom = pcRooms->GetRoom(psWindow->uiRoom);
			uiUnit = (psRoom->uiHome != CITY_NONE) ? psRoom->uiHome : (pcRooms->NumHomes() + mpcLayout->GetCell(psWindow->uiX, psWindow->uiY)->uiLot);
			piChance = aiChances.Get(uiUnit * CHANCE_STOREYS + psWindow->uiStorey);
			if (iPass == 0)
			{
				*piChance = Greater(*piChance, GetBarsChance(psWindow, psRoom->uiKind));
			}
			else if (IsCellKind(psRoom->uiKind) || ((psWindow->uiGlazing != GZ_Office) && (GetChance((int32)uiUnit, psWindow->uiStorey, CH_WindowBars) < *piChance)))
			{
				psWindow->uiFlags |= WINDOW_BARRED;
			}
		}
	}
	aiChances.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every room's, on every side of it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FindWindows(CCityRooms* pcRooms, CCityWindows* pcDest)
{
	SRoomCell*	psCell;
	size		ui;
	int32		iSide;
	int32		iStorey;
	int32		x;
	int32		y;

	for (ui = 0; ui < pcRooms->NumLots(); ui++)
	{
		if (!pcRooms->IsDivided(ui))
		{
			continue;
		}
		mpsLot = mpcLayout->GetLots()->Get(ui);
		mpsBuilding = mpcPlan->GetBuilding(ui);
		for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
			{
				for (iStorey = 0; iStorey < mpcPlan->GetStoreys(x, y); iStorey++)
				{
					psCell = pcRooms->GetCell(x, y, iStorey);
					for (iSide = 0; (iSide < CS_Max) && (psCell != NULL) && (psCell->uiRoom != CITY_NONE); iSide++)
					{
						AddWindow(pcDest, psCell->uiRoom, pcRooms->GetRoom(psCell->uiRoom)->uiKind, SInt32Vec3(x, y, iStorey), (ECitySide)iSide);
					}
				}
			}
		}
	}
	pcDest->Finish(pcRooms->NumRooms());
	BarWindows(pcRooms, pcDest);
}

