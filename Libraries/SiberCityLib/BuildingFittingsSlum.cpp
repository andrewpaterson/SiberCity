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
#include "BuildingFittings.h"
#include "CityChance.h"
#include "TableRows.h"


#define STACK_SIGN_UP		10	//Over a head, in the ground storey.
#define STACK_AWNING_UP		10
#define STACK_CAGE_UP		4	//Round a window, and
#define STACK_TINS_UP		3	//under one.
#define STACK_METERS_UP		2
#define STACK_COOLER_UP		2
#define STACK_LADDER		60	//Of 100 stacks.
#define STACK_DOOR_AWNING	70	//Of 100 doors, and
#define STACK_AWNING		16	//of the rest of the ground storey's cells.
#define SLUM_EVERY			5	//Game cells between the places something may cross one of its alleys.
#define SLUM_TRIES			(SLUM_EVERY * 2)	//Each place at both storeys.
#define SLUM_TRESTLES		40	//Of 100 of its walkways over the ground storey.


//Something a cell of a stack's wall may have over the ground storey.
struct SStackFitting
{
	uint16	uiProp;
	int32	iUp;	//In its storey.
	int32	iOf;	//Of 100 cells.
};


static const SStackFitting	gasStackFittings[] =
{
	{PR_ScrapBalcony,			0,					15},
	{PR_ScrapBalconyWashing,	0,					12},
	{PR_WindowCage,				STACK_CAGE_UP,		13},
	{PR_HerbTins,				STACK_TINS_UP,		13},
	{PR_MeterTangle,			STACK_METERS_UP,	9},
	{PR_WallCooler,				STACK_COOLER_UP,	6},
};


//////////////////////////////////////////////////////////////////////////
//
// The sign of a kind of shop, PR_Max if it has none of its own.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetStackSign(uint8 uiRoom)
{
	switch (uiRoom)
	{
	case RK_Bar:		return PR_SlumBarSign;
	case RK_PawnShop:	return PR_PawnSign;
	case RK_Clinic:		return PR_MedicSign;
	default:			return PR_Max;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lot's a stack.  What there's one of goes first.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitStack(void)
{
	int32	iStorey;
	int32	x;
	int32	y;

	HangStackSign();
	HangStackLadder();
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			for (iStorey = 0; iStorey < mpcPlan->GetStoreys(x, y); iStorey++)
			{
				FitStackWall(x, y, CS_South, iStorey);
				FitStackWall(x, y, CS_East, iStorey);
			}
			FitStackEaves(x, y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the front if that's a side that's seen, or else on whichever is: on the first cell of the shop's wall that has room for it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangStackSign(void)
{
	ECitySide	eSide;
	uint16		uiProp;
	int32		iPass;
	int32		x;
	int32		y;

	if (mpcPlan->GetRooms() == NULL)
	{
		return;
	}
	for (iPass = 0; iPass < 2; iPass++)
	{
		eSide = ((iPass == 0) == (mpsLot->eFront == CS_East)) ? CS_East : CS_South;
		for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
			{
				uiProp = GetStackSign(mpcPlan->GetRooms()->GetKind(x, y, 0));
				if ((uiProp != PR_Max) && mcHanger.IsWall(x, y, eSide, 0) && mcHanger.Hang(x, y, eSide, 0, STACK_SIGN_UP, uiProp))
				{
					return;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up the whole of one wall over the ground storey, in the first place that has room for all of it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangStackLadder(void)
{
	ECitySide	eSide;
	int32		iFirst;
	int32		iCells;
	int32		iAt;
	int32		i;
	int32		x;
	int32		y;

	if (GetLotChance(CH_StackLadder) >= STACK_LADDER)
	{
		return;
	}
	eSide = (GetLotChance(CH_StackLadderSide) < 50) ? CS_South : CS_East;
	iCells = mpsLot->cRect.GetWidth() * mpsLot->cRect.GetHeight();
	iFirst = GetLotChance(CH_StackLadderPlace) * iCells / 100;
	for (i = 0; i < iCells; i++)
	{
		iAt = (iFirst + i) % iCells;
		x = mpsLot->cRect.GetLeft() + iAt % mpsLot->cRect.GetWidth();
		y = mpsLot->cRect.GetTop() + iAt / mpsLot->cRect.GetWidth();
		if ((mpcPlan->GetStoreys(x, y) >= 2) && mcHanger.IsWallAbove(x, y, eSide) && mcHanger.HangStoreys(x, y, eSide, PR_Max, PR_WallLadder))
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever's been put up by whoever lives behind it: each cell has something of its own, or nothing.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitStackWall(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SWallCell	sWall;
	size		ui;
	int32		iChance;
	bool		bDoor;

	if (!mcWalls.FindWall(x, y, eSide, iStorey, &sWall))
	{
		return;
	}
	iChance = GetChance(x, y, CH_StackFitting + iStorey * CHANCE_SIDES + eSide);
	if (iStorey == 0)
	{
		bDoor = (sWall.sFeatures.uiSide == eSide) && (sWall.sFeatures.uiOpening != WO_Window) && (sWall.sFeatures.uiOpening != WO_Blank);
		if (iChance < (bDoor ? STACK_DOOR_AWNING : STACK_AWNING))
		{
			mcHanger.Hang(&sWall, STACK_AWNING_UP, (uint16)(((iChance & 1) == 0) ? PR_AwningTin : PR_AwningRags));
		}
		mcWalls.PasteWall(&sWall);
		return;
	}
	for (ui = 0; ui < NUM_ROWS(gasStackFittings); ui++)
	{
		if (iChance < gasStackFittings[ui].iOf)
		{
			if (IsBalcony(gasStackFittings[ui].uiProp))
			{
				HangBalcony(x, y, eSide, iStorey, gasStackFittings[ui].uiProp);
			}
			else
			{
				mcHanger.Hang(&sWall, gasStackFittings[ui].iUp, gasStackFittings[ui].uiProp);
			}
			break;
		}
		iChance -= gasStackFittings[ui].iOf;
	}
	mcWalls.LightWall(&sWall);
}


//////////////////////////////////////////////////////////////////////////
//
// The sheets of its roof go out past its walls all round, where there's nothing higher beside it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitStackEaves(int32 x, int32 y)
{
	SBuildingFeatures	sFeatures;
	int32				iStorey;
	int32				iHeight;
	int32				iSide;

	iStorey = mpcPlan->GetStoreys(x, y);
	if ((iStorey == 0) || !mpcBuildings->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures) || !IsSheetRoof(&sFeatures))
	{
		return;
	}
	iHeight = mpcGrid->GetStoreyHeight(x, y, iStorey) + 1;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((sFeatures.uiWalls & (1 << iSide)) == 0)
		{
			continue;
		}
		mcPlacer.PutPastWall(x, y, (ECitySide)iSide, iHeight, (uint16)((GetChance(x, y, CH_StackEaves + iSide) < 50) ? PR_RaggedEaves : PR_RaggedEavesTwo));
		if ((sFeatures.uiWalls & (1 << GetSideAfter(iSide))) != 0)
		{
			mcPlacer.PutPastCorner(x, y, (ECitySide)iSide, iHeight, PR_RaggedEavesCorner);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's an alley with the slum beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsSlumAlley(SLayoutRoad* psRoad)
{
	SInt32Vec2	sBeside;
	SLayoutLot*	psLot;

	if (psRoad->eKind != CG_Alley)
	{
		return false;
	}
	sBeside = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, GetLength(&psRoad->cRect, psRoad->bAlongX) / 2, -1);
	psLot = mpcLayout->IsInside(sBeside.x, sBeside.y) ? mpcLayout->GetLotAt(sBeside.x, sBeside.y) : NULL;
	return (psLot != NULL) && (mpcLayout->GetDistrictOf(psLot) == CD_Slum);
}


//////////////////////////////////////////////////////////////////////////
//
// Washing, cables and lamps over an alley, and walkways of scrap that nobody uses yet.  Those that lead from door to door come with
// the buildings, and nothing's put where one of them is.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::CrossSlum(size uiRoad)
{
	SLayoutRoad*	psRoad;
	SInt32Vec2		sFoot;
	int32			iLength;
	int32			iAlong;
	int32			iChance;
	int32			iStorey;
	int32			iPlace;
	int32			i;
	bool			bPut;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	iLength = GetLength(&psRoad->cRect, psRoad->bAlongX);
	for (iAlong = 1; iAlong < iLength - 1; iAlong += SLUM_EVERY)
	{
		iChance = GetChance((int32)uiRoad, iAlong, CH_OverRoad);
		bPut = false;
		for (i = 0; (i < SLUM_TRIES) && !bPut && (iChance < 90); i++)
		{
			iPlace = iAlong + i % SLUM_EVERY;
			iStorey = 1 + (iChance + i / SLUM_EVERY) % 2;
			if (iPlace >= iLength - 1)
			{
				continue;
			}
			if (iChance < 40)
			{
				bPut = CrossAt(psRoad, iPlace, iStorey, 6, PR_WashingAcross);
			}
			else if (iChance < 55)
			{
				bPut = CrossAt(psRoad, iPlace, 1, 4, PR_LampsAcross);
			}
			else
			{
				bPut = CrossAt(psRoad, iPlace, iStorey, 0, PR_ScrapWalkway, PR_ScrapWalkwayEnd);
				if (bPut && (iStorey == 1) && (GetChance((int32)uiRoad, iAlong, CH_SlumTrestle) < SLUM_TRESTLES))
				{
					sFoot = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iPlace, GetBreadth(&psRoad->cRect, psRoad->bAlongX) / 2);
					mcPlacer.Put(sFoot.x, sFoot.y, mpcGrid->GetGroundHeight(sFoot.x, sFoot.y) + PROP_FOOT, PR_WalkwayTrestle, (uint8)(psRoad->bAlongX ? CS_East : CS_North));
				}
			}
		}
	}
}

