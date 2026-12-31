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
#include "BaseLib/IntegerHelper.h"
#include "BuildingFittings.h"
#include "CityChance.h"
#include "WallRuns.h"


#define DUCT_UP			11
#define PIPE_RUN_UP		9
#define CORNICE_UP		14		//At the very top of a storey.
#define SERVICES_LEAST	3		//Game cells of wall that a duct or pipes are worth hanging on.


struct SWallRun
{
	int32	iUp;		//From the bottom of the storey, in fine cells.
	uint16	uiProp;
	uint16	uiInside;	//Along both walls where the ground outside is in the corner of them, or PR_Max if one stops for the other,
	uint16	uiOutside;	//and round the corner that sticks out.
	uint16	uiEnd;		//Into the wall, or PR_Max if it only stops.
};


static const SWallRun	gasWallRuns[WR_Max] =
{
	{DUCT_UP,		PR_WallDuct,	PR_Max,					PR_WallDuctOutside,		PR_WallDuctEnd},
	{PIPE_RUN_UP,	PR_PipeRun,		PR_Max,					PR_PipeRunOutside,		PR_PipeRunEnd},
	{CORNICE_UP,	PR_WallCornice,	PR_WallCorniceInside,	PR_WallCorniceOutside,	PR_Max},
	{0,				PR_WallLedge,	PR_WallLedgeInside,		PR_WallLedgeOutside,	PR_Max},
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::Init(CBuildingFittings* pcFittings)
{
	mpcFittings = pcFittings;
	mpcPlan = pcFittings->GetPlan();
	mpcWalls = pcFittings->GetWalls();
	mpcHanger = pcFittings->GetHanger();
	maeCells[0].Init();
	maeCells[1].Init();
	meRun = WR_Duct;
	miStorey = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::Kill(void)
{
	maeCells[1].Kill();
	maeCells[0].Kill();
	mpcHanger = NULL;
	mpcWalls = NULL;
	mpcPlan = NULL;
	mpcFittings = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::HangServices(void)
{
	if (mpcFittings->IsIndustry())
	{
		HangRun(WR_Duct);
		HangRun(WR_Pipes);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::HangEdges(void)
{
	if (mpcFittings->GetLotChance(CH_TopEdge) < 46)
	{
		HangRun(WR_Cornice);
	}
	if (mpcFittings->GetLotChance(CH_Ledges) < 55)
	{
		HangRun(WR_Ledge);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The corners first, as each has the place of what would be on both walls, and then what's between them.
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::HangRun(EWallRun eRun)
{
	CInt32Rect*	pcRect;
	int32		iMost;
	int32		x;
	int32		y;

	meRun = eRun;
	pcRect = &mpcFittings->GetLot()->cRect;
	iMost = 0;
	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			iMost = Greater(iMost, mpcPlan->GetStoreys(x, y));
		}
	}

	for (miStorey = 0; miStorey < iMost; miStorey++)
	{
		FindCells();
		if (gasWallRuns[meRun].uiEnd != PR_Max)
		{
			for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
			{
				KeepLongest(CS_South, y);
			}
			for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
			{
				KeepLongest(CS_East, x);
			}
		}
		for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
		{
			for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
			{
				TurnInside(x, y);
			}
		}
		for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
		{
			for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
			{
				HangCell(x, y, CS_South);
				HangCell(x, y, CS_East);
				TurnOutside(x, y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a works has its pipes along there.
//
//////////////////////////////////////////////////////////////////////////
bool CWallRuns::IsWorksRun(const SWallCell* psWall)
{
	return mpcFittings->IsIndustry() && (mpcFittings->GetLotChance(CH_WorksLedge + psWall->eSide) < 50) && (psWall->iStorey == 1 + mpcFittings->GetLotChance(CH_WorksLedgeStorey) % 2) && (psWall->sFeatures.uiPart == BP_Storey);
}


//////////////////////////////////////////////////////////////////////////
//
// A works' duct is over its yard, and its pipes on any wall, instead of a ledge. A ledge is along the bottom of some storeys, and a cornice along
// the top one.
//
//////////////////////////////////////////////////////////////////////////
bool CWallRuns::IsWanted(const SWallCell* psWall)
{
	int32	iEvery;

	switch (meRun)
	{
	case WR_Duct:
		return (mpcFittings->GetLotChance(CH_WorksPipes + psWall->eSide) < 65) && (psWall->iStorey == mpcFittings->GetLotChance(CH_WorksPipesStorey + psWall->eSide) % 2) && (psWall->eBeside == CG_Lot) &&
			(mpcFittings->GetBuilding()->eOpening != WO_Shop);
	case WR_Pipes:
		return IsWorksRun(psWall);
	case WR_Cornice:
		return (psWall->sFeatures.uiPart == BP_Storey) && (psWall->iStorey > 0) && (psWall->iStorey == mpcPlan->GetStoreys(psWall->x, psWall->y) - 1);
	default:
		iEvery = 1 + mpcFittings->GetLotChance(CH_LedgesEvery) % 4;
		return (psWall->sFeatures.uiPart == BP_Storey) && (psWall->iStorey > 0) && (psWall->iStorey % iEvery == iEvery - 1) && (gasBuildingStyles[psWall->sFeatures.uiStyle].eWindow != WS_Curtain) && !IsWorksRun(psWall);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::FindCells(void)
{
	CInt32Rect*	pcRect;
	SWallCell	sWall;
	ECitySide	eSide;
	int32		iWall;
	int32		x;
	int32		y;

	pcRect = &mpcFittings->GetLot()->cRect;
	for (iWall = 0; iWall < 2; iWall++)
	{
		eSide = (iWall == 0) ? CS_South : CS_East;
		maeCells[iWall].Resize((size)(pcRect->GetWidth() * pcRect->GetHeight()));
		for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
		{
			for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
			{
				*GetCell(x, y, eSide) = RC_None;
				if (mpcWalls->FindWall(x, y, eSide, miStorey, &sWall) && IsWanted(&sWall))
				{
					*GetCell(x, y, eSide) = (uint8)(mpcHanger->CanHang(x, y, eSide, miStorey, gasWallRuns[meRun].iUp, gasWallRuns[meRun].uiProp) ? RC_Clear : RC_InWay);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of each wall along a line of the lot, only the longest stretch with nothing in its way, if it's long enough to be worth it.
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::KeepLongest(ECitySide eSide, int32 iLine)
{
	CInt32Rect*	pcRect;
	uint8*		peCell;
	bool		bAlongX;
	int32		iEnd;
	int32		iFrom;		//Of the wall, or -1,
	int32		iStretch;	//of the stretch,
	int32		iBest;		//and of the longest.
	int32		iLongest;
	int32		iAt;
	int32		i;

	pcRect = &mpcFittings->GetLot()->cRect;
	bAlongX = !IsAlongX(eSide);
	iEnd = bAlongX ? pcRect->GetRight() : pcRect->GetBottom();
	iFrom = -1;
	iStretch = 0;
	iBest = 0;
	iLongest = 0;
	for (iAt = bAlongX ? pcRect->GetLeft() : pcRect->GetTop(); iAt <= iEnd; iAt++)
	{
		peCell = (iAt < iEnd) ? GetCell(bAlongX ? iAt : iLine, bAlongX ? iLine : iAt, eSide) : NULL;
		if ((peCell != NULL) && (*peCell != RC_None))
		{
			if (iFrom < 0)
			{
				iFrom = iAt;
				iStretch = iAt;
				iLongest = SERVICES_LEAST - 1;
				iBest = iEnd;
			}
			iStretch = (*peCell == RC_Clear) ? iStretch : (iAt + 1);
			if (iAt + 1 - iStretch > iLongest)
			{
				iLongest = iAt + 1 - iStretch;
				iBest = iStretch;
			}
			continue;
		}
		for (i = iFrom; (iFrom >= 0) && (i < iAt); i++)
		{
			if ((i < iBest) || (i >= iBest + iLongest))
			{
				*GetCell(bAlongX ? i : iLine, bAlongX ? iLine : i, eSide) = RC_InWay;
			}
		}
		iFrom = -1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the corner of two walls, x and y being the game cell to the north of it, that has the south one. Only one of the two can be there if
// there's no piece for both.
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::TurnInside(int32 x, int32 y)
{
	if (!IsRun(x, y, CS_South) || !IsRun(x - 1, y + 1, CS_East))
	{
		return;
	}
	if ((gasWallRuns[meRun].uiInside != PR_Max) && mpcHanger->Hang(x, y, CS_South, miStorey, gasWallRuns[meRun].iUp, gasWallRuns[meRun].uiInside))
	{
		*GetCell(x, y, CS_South) = RC_Hung;
		*GetCell(x - 1, y + 1, CS_East) = RC_Hung;
	}
	else
	{
		*GetCell(x - 1, y + 1, CS_East) = RC_InWay;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::TurnOutside(int32 x, int32 y)
{
	if (IsJoined(x, y))
	{
		mpcHanger->HangOutside(x, y, miStorey, gasWallRuns[meRun].iUp, gasWallRuns[meRun].uiOutside);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallRuns::HangCell(int32 x, int32 y, ECitySide eSide)
{
	const SWallRun*	psRun;
	SInt32Vec2		sStep;
	bool			bEnd;

	if (*GetCell(x, y, eSide) != RC_Clear)
	{
		return;
	}
	psRun = &gasWallRuns[meRun];
	sStep = (eSide == CS_South) ? SInt32Vec2(1, 0) : SInt32Vec2(0, 1);
	bEnd = !IsRun(x - sStep.x, y - sStep.y, eSide) || (!IsRun(x + sStep.x, y + sStep.y, eSide) && !IsJoined(x, y));
	if (!bEnd || (psRun->uiEnd == PR_Max) || !mpcHanger->Hang(x, y, eSide, miStorey, psRun->iUp, psRun->uiEnd))
	{
		mpcHanger->Hang(x, y, eSide, miStorey, psRun->iUp, psRun->uiProp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CWallRuns::IsRun(int32 x, int32 y, ECitySide eSide)
{
	CInt32Rect*	pcRect;

	pcRect = &mpcFittings->GetLot()->cRect;
	return (x >= pcRect->GetLeft()) && (x < pcRect->GetRight()) && (y >= pcRect->GetTop()) && (y < pcRect->GetBottom()) && (*GetCell(x, y, eSide) >= RC_Clear);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it goes round the corner of a game cell, both of whose walls have it.
//
//////////////////////////////////////////////////////////////////////////
bool CWallRuns::IsJoined(int32 x, int32 y)
{
	return IsRun(x, y, CS_South) && IsRun(x, y, CS_East) && mpcHanger->CanHangOutside(x, y, miStorey, gasWallRuns[meRun].iUp, gasWallRuns[meRun].uiOutside);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8* CWallRuns::GetCell(int32 x, int32 y, ECitySide eSide)
{
	CInt32Rect*	pcRect;

	pcRect = &mpcFittings->GetLot()->cRect;
	return maeCells[(eSide == CS_South) ? 0 : 1].Get((size)((y - pcRect->GetTop()) * pcRect->GetWidth() + x - pcRect->GetLeft()));
}

