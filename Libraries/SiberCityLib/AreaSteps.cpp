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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "AreaSteps.h"
#include "BuildingCrossings.h"
#include "Guide.h"


#define STEPS_ALL	1024		//More storeys than anything has, and more than the furthest building has for being that far back.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::Init(void)
{
	mpcGrid = NULL;
	masSteps.Init();
	mauiCells.Init();
	muiLots = 0;
	muiLines = 0;
	muiOver = CITY_NONE;
	miMostInFront = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::Kill(void)
{
	mauiCells.Kill();
	masSteps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What there is in the city, which is always the same.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::Make(CCityGrid* pcGrid, CCityRecords* pcRecords, CCityRooms* pcRooms)
{
	mpcGrid = pcGrid;
	masSteps.ReInit();
	mauiCells.ReInit();
	mauiCells.AddNum((size)pcGrid->GetWidth() * pcGrid->GetDepth());
	memset(mauiCells.GetData(), 0xff, mauiCells.NumElements() * sizeof(uint16));		//CITY_NONE.
	AddLots(pcRecords);
	AddLines(pcRecords);
	AddCrossings(pcRooms);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SAreaStep* CAreaSteps::Add(uint16* puiIndex)
{
	SAreaStep*	psStep;

	*puiIndex = (uint16)masSteps.NumElements();
	psStep = masSteps.Add();
	memset(psStep, 0, sizeof(SAreaStep));
	return psStep;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::Mark(int32 iX, int32 iY, int32 iWidth, int32 iDepth, uint16 uiIndex)
{
	int32	x;
	int32	y;

	for (y = Greater(0, iY); y < Lesser(iY + iDepth, mpcGrid->GetDepth()); y++)
	{
		for (x = Greater(0, iX); x < Lesser(iX + iWidth, mpcGrid->GetWidth()); x++)
		{
			*mauiCells.Get((size)y * mpcGrid->GetWidth() + x) = uiIndex;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::AddLots(CCityRecords* pcRecords)
{
	SCityLot*	psLot;
	SAreaStep*	psStep;
	uint16		uiIndex;
	size		ui;

	muiLots = pcRecords->NumLots();
	for (ui = 0; ui < muiLots; ui++)
	{
		psLot = pcRecords->GetLot(ui);
		psStep = Add(&uiIndex);
		psStep->iNear = psLot->uiX + psLot->uiY + (psLot->uiWidth + psLot->uiDepth) / 2;
		psStep->iNearest = psLot->uiX + psLot->uiY + psLot->uiWidth + psLot->uiDepth;
		Mark(psLot->uiX, psLot->uiY, psLot->uiWidth, psLot->uiDepth, uiIndex);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that go over the streets, with all that's under them.  The motorway's slip roads are its own, and where it goes over the
// railway is both's.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::AddLines(CCityRecords* pcRecords)
{
	SCityLine*	psLine;
	SCityLot*	psLot;
	size		auiLines[LK_Max];
	uint16		auiSteps[LK_Max];
	size		ui;
	int32		x;
	int32		y;

	auiSteps[LK_Railway] = CITY_NONE;
	auiSteps[LK_Motorway] = CITY_NONE;
	for (ui = 0; ui < pcRecords->GetLines()->NumElements(); ui++)
	{
		psLine = pcRecords->GetLines()->Get(ui);
		if ((psLine->uiKind == LK_Railway) || (psLine->uiKind == LK_Motorway))
		{
			auiLines[psLine->uiKind] = ui;
			auiSteps[psLine->uiKind] = AddLine(psLine);
		}
	}
	muiLines = masSteps.NumElements() - muiLots;
	for (ui = 0; (auiSteps[LK_Motorway] != CITY_NONE) && (ui < muiLots); ui++)
	{
		psLot = pcRecords->GetLot(ui);
		if (psLot->uiUse == LU_Slip)
		{
			Mark(psLot->uiX, psLot->uiY, psLot->uiWidth, psLot->uiDepth, auiSteps[LK_Motorway]);
		}
	}
	muiOver = CITY_NONE;
	if ((auiSteps[LK_Railway] == CITY_NONE) || (auiSteps[LK_Motorway] == CITY_NONE))
	{
		return;
	}
	Add(&muiOver);
	masSteps.Get(muiOver)->auiOf[0] = auiSteps[LK_Railway];
	masSteps.Get(muiOver)->auiOf[1] = auiSteps[LK_Motorway];
	psLine = pcRecords->GetLines()->Get(auiLines[LK_Railway]);
	for (y = psLine->uiY; y < psLine->uiY + psLine->uiDepth; y++)
	{
		for (x = psLine->uiX; x < psLine->uiX + psLine->uiWidth; x++)
		{
			if (IsIn(pcRecords->GetLines()->Get(auiLines[LK_Motorway]), x, y))
			{
				Mark(x, y, 1, 1, muiOver);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CAreaSteps::IsIn(const SCityLine* psLine, int32 x, int32 y)
{
	return (x >= psLine->uiX) && (x < psLine->uiX + psLine->uiWidth) && (y >= psLine->uiY) && (y < psLine->uiY + psLine->uiDepth);
}


//////////////////////////////////////////////////////////////////////////
//
// Its strip's ground is all as high, but for where the canal is.
//
//////////////////////////////////////////////////////////////////////////
uint16 CAreaSteps::AddLine(const SCityLine* psLine)
{
	SAreaStep*	psStep;
	uint16		uiIndex;
	int32		x;
	int32		y;

	psStep = Add(&uiIndex);
	psStep->bAlongX = psLine->uiAlongX != 0;
	psStep->iFrom = psStep->bAlongX ? psLine->uiY : psLine->uiX;
	psStep->iTo = psStep->iFrom + (psStep->bAlongX ? psLine->uiDepth : psLine->uiWidth);
	psStep->iHeight = psLine->uiHeight;
	for (y = psLine->uiY; y < psLine->uiY + psLine->uiDepth; y++)
	{
		for (x = psLine->uiX; x < psLine->uiX + psLine->uiWidth; x++)
		{
			psStep->iGround = mpcGrid->IsInside(x, y) ? Greater(psStep->iGround, mpcGrid->GetGroundHeight(x, y)) : psStep->iGround;
		}
	}
	Mark(psLine->uiX, psLine->uiY, psLine->uiWidth, psLine->uiDepth, uiIndex);
	return uiIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// Over a street, or over a yard that's a lot of its own.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::AddCrossings(CCityRooms* pcRooms)
{
	SRoomCrossing*	psCrossing;
	SAreaStep*		psStep;
	SInt32Vec2		sCell;
	uint16			uiIndex;
	size			ui;
	int32			i;

	for (ui = 0; ui < pcRooms->NumCrossings(); ui++)
	{
		psCrossing = pcRooms->GetCrossing(ui);
		psStep = Add(&uiIndex);
		for (i = 0; i < 2; i++)
		{
			psStep->auiOf[i] = GetIndex(psCrossing->asEnds[i].x, psCrossing->asEnds[i].y);
		}
		for (i = 1; i < GetCrossingWidth(psCrossing); i++)
		{
			sCell = GetCrossingCell(psCrossing, i);
			if ((GetIndex(sCell.x, sCell.y) < muiLots) || (GetIndex(sCell.x, sCell.y) == CITY_NONE))
			{
				Mark(sCell.x, sCell.y, 1, 1, uiIndex);
			}
		}
	}
}


bool CAreaSteps::IsEmpty(void) const { return masSteps.IsEmpty(); }
int32 CAreaSteps::GetMostInFront(void) const { return miMostInFront; }
uint16 CAreaSteps::GetIndex(int32 x, int32 y) { return mpcGrid->IsInside(x, y) ? *mauiCells.Get((size)y * mpcGrid->GetWidth() + x) : (uint16)CITY_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// How many storeys more what's that far behind the middle has, or fewer if it's in front.
//
//////////////////////////////////////////////////////////////////////////
int32 GetStepsBack(int32 iBack)
{
	iBack += AREA_STEP / 2;
	return (iBack >= 0) ? iBack / AREA_STEP : -((AREA_STEP - 1 - iBack) / AREA_STEP);
}


//////////////////////////////////////////////////////////////////////////
//
// For the game cell that's seen in the middle of the area, with iLevels shown over ground that's iGround high.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::Find(SInt32Vec2 sMiddle, int32 iLevels, int32 iGround)
{
	SAreaStep*	psStep;
	uint16		uiMiddle;
	size		ui;
	int32		i;

	uiMiddle = GetIndex(sMiddle.x, sMiddle.y);
	for (ui = 0; ui < muiLots; ui++)
	{
		psStep = masSteps.Get(ui);
		psStep->iSteps = (ui == uiMiddle) ? 0 : GetStepsBack(sMiddle.x + sMiddle.y - psStep->iNear);
	}
	LowerInFront(sMiddle, iLevels);
	miMostInFront = 0;
	for (ui = 0; ui < muiLots; ui++)
	{
		psStep = masSteps.Get(ui);
		miMostInFront = (psStep->iNearest > sMiddle.x + sMiddle.y) ? Greater(miMostInFront, psStep->iSteps) : miMostInFront;
	}
	FindLines(sMiddle, iLevels, iGround);
	for (ui = muiLots + muiLines + ((muiOver != CITY_NONE) ? 1 : 0); ui < masSteps.NumElements(); ui++)
	{
		psStep = masSteps.Get(ui);
		psStep->iSteps = STEPS_ALL;
		for (i = 0; i < 2; i++)
		{
			psStep->iSteps = (psStep->auiOf[i] != CITY_NONE) ? Lesser(psStep->iSteps, masSteps.Get(psStep->auiOf[i])->iSteps) : psStep->iSteps;
		}
		psStep->iSteps = (ui == uiMiddle) ? 0 : psStep->iSteps;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many storeys lower ground is than the ground the levels are over, to the nearest, or fewer than 0 if it's higher.
//
//////////////////////////////////////////////////////////////////////////
int32 GetStoreysLower(int32 iGround, int32 iThere)
{
	int32	iStorey;
	int32	iStoreys;

	iStorey = LEVELS_IN_STOREY * PATTERN_SIZE;
	iStoreys = (abs(iGround - iThere) + iStorey / 2) / iStorey;
	return (iThere <= iGround) ? iStoreys : -iStoreys;
}


//////////////////////////////////////////////////////////////////////////
//
// Behind the middle they're all there, and in front or over it only if they're no higher than what's shown there.  How far back
// one is goes by where it crosses the area up or down from the middle.  When only the railway's there, where the motorway goes
// over it is cut off between them.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::FindLines(SInt32Vec2 sMiddle, int32 iLevels, int32 iGround)
{
	SAreaStep*	psStep;
	size		ui;
	int32		iAt;
	int32		iShown;		//Levels, over its own ground,
	int32		iNeeded;	//and how many it takes for what runs on it to be shown.
	int32		iSteps;

	for (ui = muiLots; ui < muiLots + muiLines; ui++)
	{
		psStep = masSteps.Get(ui);
		iAt = psStep->bAlongX ? sMiddle.y : sMiddle.x;
		iShown = iLevels + GetStoreysLower(iGround, psStep->iGround) * LEVELS_IN_STOREY;
		iNeeded = (psStep->iHeight - psStep->iGround) / PATTERN_SIZE + 1;
		if (((iAt >= psStep->iFrom) && (iAt < psStep->iTo)) || (ui == GetIndex(sMiddle.x, sMiddle.y)))
		{
			iSteps = Greater(0, (iNeeded - iShown + LEVELS_IN_STOREY - 1) / LEVELS_IN_STOREY);
			psStep->iSteps = (iGround + iLevels * PATTERN_SIZE >= psStep->iHeight + PATTERN_SIZE) ? iSteps : -STEPS_ALL;
			continue;
		}
		iSteps = GetStepsBack(2 * iAt - psStep->iFrom - psStep->iTo);
		psStep->iSteps = ((iAt >= psStep->iTo) || (iShown + iSteps * LEVELS_IN_STOREY >= iNeeded)) ? STEPS_ALL : -STEPS_ALL;
	}
	if (muiOver != CITY_NONE)
	{
		psStep = masSteps.Get(masSteps.Get(muiOver)->auiOf[0]);
		iShown = iLevels + GetStoreysLower(iGround, psStep->iGround) * LEVELS_IN_STOREY;
		iNeeded = (psStep->iHeight - psStep->iGround) / PATTERN_SIZE + 1;
		iSteps = (iNeeded >= iShown) ? (iNeeded - iShown + LEVELS_IN_STOREY - 1) / LEVELS_IN_STOREY : -((iShown - iNeeded) / LEVELS_IN_STOREY);
		iSteps = (psStep->iSteps > -STEPS_ALL) ? iSteps : -STEPS_ALL;
		masSteps.Get(muiOver)->iSteps = Greater(iSteps, masSteps.Get(masSteps.Get(muiOver)->auiOf[1])->iSteps);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A big building's middle can be further back than the middle of the area when some of it's in front of that, and would hide it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSteps::LowerInFront(SInt32Vec2 sMiddle, int32 iLevels)
{
	SAreaStep*	psStep;
	uint16		uiIndex;
	int32		i;

	for (i = 1; i <= (iLevels + 2 * LEVELS_IN_STOREY) * LEVEL_HEIGHT / (2 * CELL_HALF_HEIGHT) + 1; i++)
	{
		uiIndex = GetIndex(sMiddle.x + i, sMiddle.y + i);
		if (uiIndex < muiLots)
		{
			psStep = masSteps.Get(uiIndex);
			psStep->iSteps = Lesser(psStep->iSteps, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaSteps::Get(int32 x, int32 y)
{
	SInt32Vec2	sBeside;
	uint16		uiIndex;
	int32		iSide;
	int32		iMost;

	uiIndex = GetIndex(x, y);
	if (uiIndex != CITY_NONE)
	{
		return masSteps.Get(uiIndex)->iSteps;
	}
	iMost = -STEPS_ALL;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		uiIndex = GetIndex(sBeside.x, sBeside.y);
		iMost = (uiIndex < muiLots) ? Greater(iMost, masSteps.Get(uiIndex)->iSteps) : iMost;
	}
	return (iMost == -STEPS_ALL) ? 0 : iMost;
}

