/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "Props.h"
#include "RoomHeats.h"
#include "TableRows.h"
#include "SavedItems.h"


#define HEAT_SPOT_FAR		(2 * PATTERN_SIZE)		//Fine cells from what somebody uses to where they stand.


//A person gives off about a hundred watts, which is 0.12.  What heats a room warms its walls as well, so it's as if there were four times as much air.
static const SHeatKind	gasHeatKinds[] =
{
	{PR_Furnace,			false,	30.0f,	0.02f},
	{PR_Boiler,				false,	6.0f,	0.0f},
	{PR_FireDrum,			false,	5.0f,	0.4f},
	{PR_Mainframe,			false,	4.0f,	0.0f},
	{PR_StockPots,			false,	2.0f,	0.03f},
	{PR_WokRange,			true,	12.0f,	0.5f},
	{PR_WeldingBench,		true,	6.0f,	0.2f},
	{PR_Cooker,				true,	3.0f,	0.08f},
	{PR_Kitchenette,		true,	2.0f,	0.06f},
	{PR_HotPlate,			true,	1.5f,	0.06f},
};


//////////////////////////////////////////////////////////////////////////
//
// NULL for what gives off none.
//
//////////////////////////////////////////////////////////////////////////
const SHeatKind* GetHeatKind(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasHeatKinds); ui++)
	{
		if (gasHeatKinds[ui].uiProp == uiProp)
		{
			return &gasHeatKinds[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomHeats::Init(void) { masSources.Init(); }
void CRoomHeats::Kill(void) { masSources.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// Which are lit.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomHeats::Write(CFileWriter* pcFile)
{
	size	ui;

	for (ui = 0; ui < masSources.NumElements(); ui++)
	{
		ReturnOnFalse(pcFile->WriteBool(masSources.Get(ui)->bOn));
	}
	return true;
}
bool CRoomHeats::Read(CFileReader* pcFile)
{
	size	ui;

	for (ui = 0; ui < masSources.NumElements(); ui++)
	{
		ReturnOnFalse(pcFile->ReadBool(&masSources.Get(ui)->bOn));
	}
	return true;
}
size CRoomHeats::NumSources(void) const { return masSources.NumElements(); }
SHeatSource* CRoomHeats::Get(size uiSource) { return masSources.Get(uiSource); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomHeats::Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CCityHomes* pcHomes, CRoomAir* pcAir)
{
	int32	x;
	int32	y;

	masSources.ReInit();
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			AddAt(pcGrid, pcRooms, pcAir, x, y);
		}
	}
	FindSpots(pcHomes, pcAir);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomHeats::AddAt(CCityGrid* pcGrid, CCityRooms* pcRooms, CRoomAir* pcAir, int32 x, int32 y)
{
	SHeatSource			sSource;
	SCityProp*			psProp;
	SRoomCell*			psCell;
	const SHeatKind*	psKind;
	size				uiProps;
	int32				iLevel;

	for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		psKind = GetHeatKind(psProp->uiProp);
		iLevel = psProp->uiLevel - pcGrid->GetGroundLevel(x, y);
		psCell = ((psKind != NULL) && (iLevel >= 0)) ? pcRooms->GetCell(x, y, iLevel / LEVELS_IN_STOREY) : NULL;
		if ((psCell == NULL) || (psCell->uiRoom == CITY_NONE))
		{
			continue;
		}
		sSource.psKind = psKind;
		sSource.uiCell = pcAir->Find(psCell->uiRoom, x, y);
		sSource.uiX = (uint16)x;
		sSource.uiY = (uint16)y;
		sSource.uiLevel = (uint16)iLevel;
		sSource.uiProp = psProp->uiProp;
		sSource.uiSpot = HOME_SPOTS_NONE;
		sSource.bOn = !psKind->bManned;
		masSources.Add(&sSource);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest in its room that such a thing's used from.
//
//////////////////////////////////////////////////////////////////////////
void CRoomHeats::FindSpots(CCityHomes* pcHomes, CRoomAir* pcAir)
{
	CArrayTemplate<int32>	aiFars;
	SHeatSource*			psSource;
	SRoomSpot*				psSpot;
	SInt32Vec2				sFine;
	uint32					uiSource;
	uint32					uiSpot;
	int32					iFar;
	int32					x;
	int32					y;

	aiFars.Init();
	for (uiSource = 0; uiSource < masSources.NumElements(); uiSource++)
	{
		*aiFars.Add() = HEAT_SPOT_FAR;
	}
	for (uiSpot = 0; uiSpot < pcHomes->NumSpots(); uiSpot++)
	{
		psSpot = pcHomes->GetSpot(uiSpot);
		if ((GetHeatKind(psSpot->uiProp) == NULL) || !GetHeatKind(psSpot->uiProp)->bManned)
		{
			continue;
		}
		sFine = GetPlaceFine(psSpot->sPlace);
		for (y = (sFine.y >> PATTERN_SHIFT) - 2; y <= (sFine.y >> PATTERN_SHIFT) + 2; y++)
		{
			for (x = (sFine.x >> PATTERN_SHIFT) - 2; x <= (sFine.x >> PATTERN_SHIFT) + 2; x++)
			{
				uiSource = ((x >= 0) && (y >= 0)) ? Find((uint16)x, (uint16)y, psSpot->uiProp, UINT16_MAX) : HEAT_SOURCE_NONE;
				for (; (uiSource < masSources.NumElements()) && (masSources.Get(uiSource)->uiX == x) && (masSources.Get(uiSource)->uiY == y); uiSource++)
				{
					psSource = masSources.Get(uiSource);
					iFar = abs(x * PATTERN_SIZE + PATTERN_SIZE / 2 - sFine.x) + abs(y * PATTERN_SIZE + PATTERN_SIZE / 2 - sFine.y);
					if ((psSource->uiProp == psSpot->uiProp) && (pcAir->GetCell(psSource->uiCell)->uiRoom == psSpot->uiRoom) && (iFar < *aiFars.Get(uiSource)))
					{
						*aiFars.Get(uiSource) = iFar;
						psSource->uiSpot = uiSpot;
					}
				}
			}
		}
	}
	aiFars.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Such a thing in a game cell, or the first if its level's UINT16_MAX.  HEAT_SOURCE_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CRoomHeats::Find(uint16 uiX, uint16 uiY, uint16 uiProp, uint16 uiLevel)
{
	SHeatSource*	psSource;
	size			uiFirst;
	size			uiEnd;
	size			uiMiddle;

	uiFirst = 0;
	uiEnd = masSources.NumElements();
	while (uiFirst < uiEnd)
	{
		uiMiddle = (uiFirst + uiEnd) / 2;
		psSource = masSources.Get(uiMiddle);
		if ((psSource->uiY < uiY) || ((psSource->uiY == uiY) && (psSource->uiX < uiX)))
		{
			uiFirst = uiMiddle + 1;
		}
		else
		{
			uiEnd = uiMiddle;
		}
	}
	for (; uiFirst < masSources.NumElements(); uiFirst++)
	{
		psSource = masSources.Get(uiFirst);
		if ((psSource->uiX != uiX) || (psSource->uiY != uiY))
		{
			break;
		}
		if ((psSource->uiProp == uiProp) && ((uiLevel == UINT16_MAX) || (psSource->uiLevel == uiLevel)))
		{
			return (uint32)uiFirst;
		}
	}
	return HEAT_SOURCE_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomHeats::Pass(CRoomAir* pcAir, size uiFrom, size uiEnd)
{
	SHeatSource*	psSource;
	size			ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psSource = masSources.Get(ui);
		if (psSource->bOn)
		{
			pcAir->AddHeat(psSource->uiCell, psSource->psKind->fHeat);
			pcAir->AddSmoke(psSource->uiCell, psSource->psKind->fSmoke);
		}
	}
}

