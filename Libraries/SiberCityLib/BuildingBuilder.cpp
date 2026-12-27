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
#include <string.h>
#include "BaseLib/PointerRemapper.h"
#include "BuildingBuilder.h"
#include "OpenGround.h"
#include "LineBuilder.h"
#include "PropPlacer.h"


#define BEACON_STOREYS		12
#define STEP_BAY			4	//Game cells along a wall that step back together.
#define STEP_STOREYS		3	//The least a tier has if its walls step back,
#define STEP_BOTTOM			2	//and how many of them never do.
#define SIGN_Z				4	//How high in a shop's upper level its sign is.
#define SIGN_LOWEST			10	//Fine cells over the ground's bottom that a sign must be: a person and the ground.
#define STEP_TWICE_WIDTH	8	//A tier as wide steps back twice.
#define DOOR_STEP_HEIGHT	2	//Fine cells a door may be above or below the ground outside and have no steps,
#define PITCHED_STOREYS		4	//The most a building with a roof that isn't flat has.
#define DOOR_HIGHEST		9	//and above it with them.
#define DOOR_STEPS			1000	//More than any wall is long, so a door goes where it needs none if there's anywhere.
#define DOOR_CUT_OFF		2000


const SLotPlan	gasLotPlans[] =
{
	//Styles.		Front, side, back yards.	Fence.	Podium.	Front.		Indoors.						Roof.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Earth,		false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Vacant.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Grass,		false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Park.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Tarmac,		false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Car park.
	{{0, 1, 0, 1},	0, 0, 0,	YK_Slab,		false,	2,		WO_Window,	{IT_Desk, IT_Desk},				RT_AirConditioner},		//Offices.
	{{7, 7, 0, 7},	1, 0, 2,	YK_Slab,		true,	0,		WO_Window,	{IT_Mainframe, IT_TapeDrive},	RT_AirConditioner},		//Data hall.
	{{0, 5, 5, 2},	0, 0, 0,	YK_Slab,		false,	2,		WO_Shop,	{IT_Bunk, IT_Shelf},			RT_Vent},				//Hotel.
	{{2, 5, 0, 3},	0, 0, 0,	YK_Slab,		false,	0,		WO_Shop,	{IT_Shelf, IT_Crate},			RT_Vent},				//Shops.
	{{2, 3, 4, 4},	0, 0, 0,	YK_Grass,		false,	1,		WO_Window,	{IT_Bunk, IT_Shelf},			RT_Vent},				//Apartments.
	{{2, 4, 2, 4},	3, 1, 0,	YK_Slab,		true,	0,		WO_Window,	{IT_Desk, IT_Bench},			RT_Vent},				//School.
	{{5, 5, 5, 5},	2, 0, 0,	YK_Tarmac,		false,	0,		WO_Window,	{IT_Bunk, IT_Desk},				RT_Vent},				//Clinic.
	{{0, 0, 0, 0},	0, 0, 3,	YK_Tarmac,		true,	0,		WO_Window,	{IT_Desk, IT_Bench},			RT_Dish},				//Police.
	{{6, 3, 6, 6},	3, 1, 0,	YK_Slab,		true,	0,		WO_Shutter,	{IT_Machine, IT_Crate},			RT_Skylight},			//Factory.
	{{6, 4, 6, 4},	3, 0, 0,	YK_Slab,		true,	0,		WO_Shutter,	{IT_Crate, IT_Shelf},			RT_Skylight},			//Warehouse.
	{{7, 7, 7, 7},	2, 2, 2,	YK_Gravel,		true,	0,		WO_Shutter,	{IT_Machine, IT_Machine},		RT_Vent},				//Power station.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Slab,		false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Yard.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Water,			false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Canal.
	{{2, 10, 6, 11},	0, 0, 0,	YK_Slab,			false,	0,		WO_Shutter,	{IT_None, IT_None},				RT_None},				//Railway arch.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Tarmac,			false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Under the motorway.
	{{0, 0, 0, 0},	0, 0, 0,	YK_Tarmac,			false,	0,		WO_Window,	{IT_None, IT_None},				RT_None},				//Slip road.
};


//////////////////////////////////////////////////////////////////////////
//
// 0 to 99, always the same for the same place and iWhat, so that anything
// can be asked about any cell in any order.
//
//////////////////////////////////////////////////////////////////////////
int32 GetChance(int32 x, int32 y, int32 iWhat)
{
	uint32	ui;

	ui = (uint32)x * 0x9e3779b1u ^ (uint32)y * 0x85ebca77u ^ (uint32)iWhat * 0xc2b2ae3du;
	ui ^= ui >> 15;
	ui *= 0x2c1b3c6du;
	ui ^= ui >> 12;
	ui *= 0x297a2d39u;
	ui ^= ui >> 15;
	return (int32)(ui % 100);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of uiCount weights iChance falls to, each uiStride bytes after the
// one before it, so that they may be a field of a table's rows.  iChance may
// be anything from 0 up.  uiCount if they're all 0.
//
//////////////////////////////////////////////////////////////////////////
size PickWeighted(const int32* piWeight, size uiStride, size uiCount, int32 iChance)
{
	const int32*	pi;
	size			ui;
	int32			iAll;

	iAll = 0;
	pi = piWeight;
	for (ui = 0; ui < uiCount; ui++)
	{
		iAll += *pi;
		pi = (const int32*)RemapSinglePointer(pi, uiStride);
	}
	if (iAll == 0)
	{
		return uiCount;
	}
	iChance %= iAll;
	pi = piWeight;
	for (ui = 0; iChance >= *pi; ui++)
	{
		iChance -= *pi;
		pi = (const int32*)RemapSinglePointer(pi, uiStride);
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ECitySide GetOppositeSide(ECitySide eSide)
{
	return (ECitySide)((eSide + 2) & 3);
}


//////////////////////////////////////////////////////////////////////////
//
// Moves a side of the rectangle in, if what's left is wide enough.
//
//////////////////////////////////////////////////////////////////////////
void MoveSideIn(CInt32Rect* pcRect, ECitySide eSide, int32 iCells)
{
	int32	iWide;

	iWide = ((eSide == CS_North) || (eSide == CS_South)) ? pcRect->GetHeight() : pcRect->GetWidth();
	if (iWide - iCells < BUILDING_NARROWEST)
	{
		return;
	}
	switch (eSide)
	{
	case CS_North:	pcRect->msTopLeft.y += iCells;		break;
	case CS_East:	pcRect->msBottomRight.x -= iCells;	break;
	case CS_South:	pcRect->msBottomRight.y -= iCells;	break;
	default:		pcRect->msTopLeft.x += iCells;		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsInRect(CInt32Rect* pcRect, int32 x, int32 y)
{
	return (x >= pcRect->GetLeft()) && (x < pcRect->GetRight()) && (y >= pcRect->GetTop()) && (y < pcRect->GetBottom());
}


//////////////////////////////////////////////////////////////////////////
//
// How far along the lot's front the cell is, and how far back from it.
//
//////////////////////////////////////////////////////////////////////////
void GetPlaceInLot(SLayoutLot* psLot, int32 x, int32 y, int32* piAlong, int32* piBack)
{
	CInt32Rect*	pcRect;

	pcRect = &psLot->cRect;
	switch (psLot->eFront)
	{
	case CS_North:	*piAlong = x - pcRect->GetLeft();	*piBack = y - pcRect->GetTop();			break;
	case CS_East:	*piAlong = y - pcRect->GetTop();	*piBack = pcRect->GetRight() - 1 - x;	break;
	case CS_South:	*piAlong = x - pcRect->GetLeft();	*piBack = pcRect->GetBottom() - 1 - y;	break;
	default:		*piAlong = y - pcRect->GetTop();	*piBack = x - pcRect->GetLeft();		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetFrontLength(SLayoutLot* psLot)
{
	return ((psLot->eFront == CS_North) || (psLot->eFront == CS_South)) ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight();
}


//////////////////////////////////////////////////////////////////////////
//
// The planner has every lot in turn, then blocks are stepped back.  The
// ground is needed until it's killed, and so are the rooms, which are there
// already but have nothing in them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::Init(CCityLayout* pcLayout, CCityGrid* pcGrid, CGroundMaker* pcGround, CCityRooms* pcRooms)
{
	CBuildingPlanner	cPlanner;
	CRoomPlanner		cRoomPlanner;
	CBuildingCrossings	cCrossings;
	size				uiLot;

	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
	mpcGround = pcGround;
	mpcRooms = pcRooms;
	mpcOpen = NULL;
	muiRoomsCutOff = 0;
	masBuildings.Init();
	masCells.Init();
	mcMade.Init();
	if (mpcLayout->GetLots()->NumElements() > 0)
	{
		masBuildings.AddNum(mpcLayout->GetLots()->NumElements());
	}
	if (mpcLayout->GetWidth() * mpcLayout->GetDepth() > 0)
	{
		masCells.AddNum((size)mpcLayout->GetWidth() * mpcLayout->GetDepth());
		memset(masCells.GetData(), 0, masCells.NumElements() * sizeof(SBuiltCell));
	}

	cPlanner.Init(pcLayout, &masCells, &masBuildings);
	for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
	{
		cPlanner.Plan(uiLot);
	}
	cPlanner.Kill();
	for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
	{
		StepBuilding(uiLot);
	}
	for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
	{
		PlaceDoors(uiLot);
	}
	if (mpcRooms != NULL)
	{
		cCrossings.Init(pcLayout, &masCells, &masBuildings, mpcGround);
		cCrossings.Pick();
		cRoomPlanner.Init(pcLayout, &masCells, mpcRooms, &cCrossings);
		for (uiLot = 0; uiLot < masBuildings.NumElements(); uiLot++)
		{
			cRoomPlanner.Plan(uiLot, masBuildings.Get(uiLot));
		}
		muiRoomsCutOff = cRoomPlanner.NumCutOff();
		cRoomPlanner.Kill();
		cCrossings.OpenWalls(mpcRooms);
		cCrossings.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A building's doors, once every building is there.  If the pavement is too
// high for one of its front doors the lot is raised.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::PlaceDoors(size uiLot)
{
	SLotBuilding*	psBuilding;
	SLayoutLot*		psLot;
	SInt32Vec2		sPlace;
	int32			iLowest;
	int32			iSide;
	int32			i;

	psBuilding = masBuildings.Get(uiLot);
	psLot = mpcLayout->GetLots()->Get(uiLot);
	iLowest = -DOOR_STEP_HEIGHT;
	for (i = 0; i < psBuilding->iUnits; i++)
	{
		sPlace = GetWallPlace(psLot, FindUnitDoor(uiLot, i));
		iLowest = (GetLot(sPlace.x, sPlace.y) == psLot) ? Lesser(iLowest, GetDrop(sPlace.x, sPlace.y, psLot->eFront)) : iLowest;
	}
	if (iLowest < -DOOR_STEP_HEIGHT)
	{
		mpcGround->RaiseLot(uiLot, -DOOR_STEP_HEIGHT - iLowest);
	}
	for (i = 0; i < psBuilding->iUnits; i++)
	{
		psBuilding->asUnits[i].iDoorAlong = FindUnitDoor(uiLot, i);
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		psBuilding->aiBackDoors[iSide] = ((psBuilding->iUnits > 0) && (psBuilding->eKind != BK_Shanty) && (iSide != psLot->eFront)) ? FindBackDoor(uiLot, (ECitySide)iSide) : -1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far along the lot's front a unit's door is: where it was planned, or
// the nearest place to that in the unit's own wall that's easier to get to.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::FindUnitDoor(size uiLot, int32 iUnit)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sPlace;
	int32		iPlanned;
	int32		iAlong;
	int32		iBest;
	int32		iBestCost;
	int32		iCost;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	iPlanned = masBuildings.Get(uiLot)->asUnits[iUnit].iDoorAlong;
	iBest = iPlanned;
	iBestCost = INT32_MAX;
	for (iAlong = 0; iAlong < GetFrontLength(psLot); iAlong++)
	{
		sPlace = GetWallPlace(psLot, iAlong);
		if ((GetLot(sPlace.x, sPlace.y) == psLot) && (GetCell(sPlace.x, sPlace.y)->uiUnit == iUnit))
		{
			iCost = GetDoorCost(sPlace.x, sPlace.y, psLot->eFront) + Absolute(iAlong - iPlanned);
			if (iCost < iBestCost)
			{
				iBest = iAlong;
				iBestCost = iCost;
			}
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The first game cell back from the lot's front that's built on at the
// ground, or one outside the lot if there's none.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CBuildingBuilder::GetWallPlace(SLayoutLot* psLot, int32 iAlong)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sPlace;

	sStep = GetSideStep(GetOppositeSide(psLot->eFront));
	sPlace.x = (sStep.x == 0) ? psLot->cRect.GetLeft() + iAlong : ((sStep.x > 0) ? psLot->cRect.GetLeft() : psLot->cRect.GetRight() - 1);
	sPlace.y = (sStep.y == 0) ? psLot->cRect.GetTop() + iAlong : ((sStep.y > 0) ? psLot->cRect.GetTop() : psLot->cRect.GetBottom() - 1);
	while ((GetLot(sPlace.x, sPlace.y) == psLot) && !IsBuilt(sPlace.x, sPlace.y, 0))
	{
		sPlace.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the door in a side that isn't the front is, or -1: the nearest to
// its middle of the easiest to get to, on an alley or a yard.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::FindBackDoor(size uiLot, ECitySide eSide)
{
	SBuildingFeatures	sFeatures;
	SLayoutLot*			psLot;
	SLayoutLot*			psNext;
	SInt32Vec2			sStep;
	SInt32Vec2			sPlace;
	int32				iFrom;
	int32				iLength;
	int32				iAlong;
	int32				iBest;
	int32				iBestCost;
	int32				iCost;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	sStep = GetSideStep(eSide);
	iFrom = (sStep.x == 0) ? psLot->cRect.GetLeft() : psLot->cRect.GetTop();
	iLength = (sStep.x == 0) ? psLot->cRect.GetWidth() : psLot->cRect.GetHeight();
	iBest = -1;
	iBestCost = DOOR_CUT_OFF;
	for (iAlong = 0; iAlong < iLength; iAlong++)
	{
		sPlace.x = (sStep.x == 0) ? iFrom + iAlong : ((sStep.x > 0) ? psLot->cRect.GetRight() - 1 : psLot->cRect.GetLeft());
		sPlace.y = (sStep.y == 0) ? iFrom + iAlong : ((sStep.y > 0) ? psLot->cRect.GetBottom() - 1 : psLot->cRect.GetTop());
		if (!IsBuilt(sPlace.x, sPlace.y, 0) || GetCoreFeatures(sPlace.x, sPlace.y, 0, &sFeatures))
		{
			continue;
		}
		psNext = GetLot(sPlace.x + sStep.x, sPlace.y + sStep.y);
		if ((mpcLayout->GetGround(sPlace.x + sStep.x, sPlace.y + sStep.y) == CG_Alley) || ((psNext != NULL) && (psNext->eUse == LU_Yard)))
		{
			iCost = GetDoorCost(sPlace.x, sPlace.y, eSide) + Absolute(iAlong - iLength / 2);
			if (iCost < iBestCost)
			{
				iBest = iFrom + iAlong;
				iBestCost = iCost;
			}
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Of a door in that side of a game cell: 0 if the ground outside is within
// a step of it, DOOR_STEPS if there's room for steps, or DOOR_CUT_OFF.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::GetDoorCost(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sOutside;
	SCityProp*	psProp;
	int32		iDrop;

	iDrop = GetDrop(x, y, eSide);
	if (Absolute(iDrop) <= DOOR_STEP_HEIGHT)
	{
		return 0;
	}
	sOutside = GetOutside(x, y, eSide);
	return ((iDrop > 0) && (iDrop <= DOOR_HIGHEST) && mpcGround->IsLevel(sOutside.x, sOutside.y) && (mpcGrid->GetProps(sOutside.x, sOutside.y, &psProp) == 0)) ? DOOR_STEPS : DOOR_CUT_OFF;
}


//////////////////////////////////////////////////////////////////////////
//
// How far the lot is above the ground outside it, in fine cells, straight
// out from that side of a game cell.  0 at the city's edge.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::GetDrop(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sOutside;

	sOutside = GetOutside(x, y, eSide);
	if ((mpcGround == NULL) || !mpcLayout->IsInside(sOutside.x, sOutside.y))
	{
		return 0;
	}
	return mpcGround->GetHeight(x, y) - mpcGround->GetHeight(sOutside.x, sOutside.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The first game cell that way that isn't the lot's.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CBuildingBuilder::GetOutside(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sOutside;
	SLayoutLot*	psLot;

	sStep = GetSideStep(eSide);
	sOutside.Init(x, y);
	psLot = GetLot(x, y);
	while (mpcLayout->IsInside(sOutside.x, sOutside.y) && (GetLot(sOutside.x, sOutside.y) == psLot))
	{
		sOutside.Init(sOutside.x + sStep.x, sOutside.y + sStep.y);
	}
	return sOutside;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another lot's back door opens on to it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsBeforeDoor(int32 x, int32 y)
{
	SInt32Vec2	sStep;
	int32		iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if (IsBuilt(x + sStep.x, y + sStep.y, 0) &&
			(masBuildings.Get(mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiLot)->aiBackDoors[GetOppositeSide((ECitySide)iSide)] == ((sStep.x == 0) ? x : y)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Lowers the outer cells of the highest tier, once every building is
// there.  Its middle, where the stair and the lift are, stays as it is.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::StepBuilding(size uiLot)
{
	SLotBuilding*	psBuilding;
	CInt32Rect*		pcTier;
	SBuiltCell*		psCell;
	int32			iStoreys;
	int32			iDown;
	int32			iSide;
	int32			x;
	int32			y;

	psBuilding = masBuildings.Get(uiLot);
	if ((psBuilding->iTiers == 0) || (gasBuildingStyles[GetCell(psBuilding->acTiers[0].GetLeft(), psBuilding->acTiers[0].GetTop())->uiStyle].eWindow == WS_Slot))
	{
		return;
	}
	iStoreys = psBuilding->aiStoreys[psBuilding->iTiers - 1] - ((psBuilding->iTiers > 1) ? psBuilding->aiStoreys[psBuilding->iTiers - 2] : 0);
	if (iStoreys < STEP_STOREYS)
	{
		return;
	}

	pcTier = &psBuilding->acTiers[psBuilding->iTiers - 1];
	for (y = pcTier->GetTop(); y < pcTier->GetBottom(); y++)
	{
		for (x = pcTier->GetLeft(); x < pcTier->GetRight(); x++)
		{
			iDown = 0;
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				iDown = Greater(iDown, GetStepDown(psBuilding, x, y, (ECitySide)iSide, iStoreys));
			}
			psCell = GetCell(x, y);
			psCell->uiStoreys = (uint8)(psCell->uiStoreys - iDown);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many storeys lower one side of the tier makes a cell: 1, 3 and 2 by
// turns along it, more on a high one, and 2 less in the row behind.  0 if
// it's further in, or another building is against that side.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::GetStepDown(SLotBuilding* psBuilding, int32 x, int32 y, ECitySide eSide, int32 iStoreys)
{
	CInt32Rect*	pcTier;
	SInt32Vec2	sStep;
	SInt32Vec2	sNext;
	int32		iIn;
	int32		iAlong;
	int32		iWide;
	int32		iDown;

	pcTier = &psBuilding->acTiers[psBuilding->iTiers - 1];
	switch (eSide)
	{
	case CS_North:	iIn = y - pcTier->GetTop();				break;
	case CS_East:	iIn = pcTier->GetRight() - 1 - x;		break;
	case CS_South:	iIn = pcTier->GetBottom() - 1 - y;		break;
	default:		iIn = x - pcTier->GetLeft();			break;
	}
	iAlong = ((eSide == CS_North) || (eSide == CS_South)) ? x - pcTier->GetLeft() : y - pcTier->GetTop();
	iWide = ((eSide == CS_North) || (eSide == CS_South)) ? pcTier->GetHeight() : pcTier->GetWidth();
	if ((iWide < BUILDING_NARROWEST) || (iIn >= ((iWide >= STEP_TWICE_WIDTH) ? 2 : 1)))
	{
		return 0;
	}
	sStep = GetSideStep(eSide);
	sNext.Init(x + sStep.x * (iIn + 1), y + sStep.y * (iIn + 1));
	if ((GetLot(sNext.x, sNext.y) != GetLot(x, y)) && (GetStoreys(sNext.x, sNext.y) > 0))
	{
		return 0;
	}

	iDown = 1 + (iAlong / STEP_BAY * 2 + GetChance(pcTier->GetLeft(), pcTier->GetTop(), 500 + eSide)) % 3;
	iDown = Greater(0, iDown - iIn * 2) * Greater(1, iStoreys / 5);
	return Lesser(iDown, iStoreys - STEP_BOTTOM);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::Kill(void)
{
	mcMade.Kill();
	masCells.Kill();
	masBuildings.Kill();
	mpcRooms = NULL;
	mpcGround = NULL;
	mpcGrid = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLotBuilding* CBuildingBuilder::GetBuilding(size uiLot)
{
	return masBuildings.Get(uiLot);
}


//////////////////////////////////////////////////////////////////////////
//
// The rooms, and how many homes or everybody's rooms couldn't be got to.
//
//////////////////////////////////////////////////////////////////////////
CCityRooms* CBuildingBuilder::GetRooms(void) { return mpcRooms; }
size CBuildingBuilder::NumRoomsCutOff(void) const { return muiRoomsCutOff; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLayoutLot* CBuildingBuilder::GetLot(int32 x, int32 y)
{
	SLayoutCell*	psCell;

	psCell = mpcLayout->GetCell(x, y);
	return ((psCell != NULL) && (psCell->uiLot != CITY_NONE)) ? mpcLayout->GetLots()->Get(psCell->uiLot) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SBuiltCell* CBuildingBuilder::GetCell(int32 x, int32 y)
{
	return masCells.Get((size)y * mpcLayout->GetWidth() + x);
}


//////////////////////////////////////////////////////////////////////////
//
// Of a cell something is built on.
//
//////////////////////////////////////////////////////////////////////////
SBuildingUnit* CBuildingBuilder::GetUnit(int32 x, int32 y)
{
	return &masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot)->asUnits[GetCell(x, y)->uiUnit];
}


//////////////////////////////////////////////////////////////////////////
//
// 0 where nothing is built, and outside the city.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::GetStoreys(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) ? GetCell(x, y)->uiStoreys : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the storeys are there: not those left open at the ground.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::GetFloors(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) ? GetCell(x, y)->uiStoreys - GetCell(x, y)->uiLow : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsBuilt(int32 x, int32 y, int32 iStorey)
{
	return mpcLayout->IsInside(x, y) && (iStorey >= GetCell(x, y)->uiLow) && (iStorey < GetCell(x, y)->uiStoreys);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's no wall between two cells that are both built.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsSameUnit(int32 x, int32 y, int32 iOtherX, int32 iOtherY)
{
	return (GetLot(x, y) == GetLot(iOtherX, iOtherY)) && (GetCell(x, y)->uiUnit == GetCell(iOtherX, iOtherY)->uiUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing on the lot is at the ground between the cell and the
// street.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsAtFront(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;

	psLot = GetLot(x, y);
	if (psLot == NULL)
	{
		return false;
	}
	sStep = GetSideStep(psLot->eFront);
	for (;;)
	{
		x += sStep.x;
		y += sStep.y;
		if (GetLot(x, y) != psLot)
		{
			return true;
		}
		if (IsBuilt(x, y, 0))
		{
			return false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something holds up what's over an open cell: at its corners and
// in rows between, but never in a way to a door.  Capsules need none.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsPost(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;
	int32		iAlong;
	int32		iBack;
	int32		iSide;
	int32		iEdges;

	if ((GetCell(x, y)->uiLow == 0) || (masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot)->eKind == BK_Capsules) || IsWay(x, y))
	{
		return false;
	}
	psLot = GetLot(x, y);
	iEdges = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if ((GetLot(x + sStep.x, y + sStep.y) != psLot) || (GetStoreys(x + sStep.x, y + sStep.y) == 0))
		{
			iEdges |= 1 << iSide;
		}
	}
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	return ((iEdges & 5) != 0 && (iEdges & 10) != 0) || ((Absolute(iAlong - GetUnit(x, y)->iDoorAlong) % POST_EVERY == POST_EVERY / 2) && (iBack % POST_EVERY == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// A roof is a level, over its storeys'.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingBuilder::GetLevels(int32 x, int32 y)
{
	int32	iStoreys;

	iStoreys = GetStoreys(x, y);
	return iStoreys * LEVELS_IN_STOREY + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Before Build.  It outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::SetOpenGround(COpenGround* pcOpen) { mpcOpen = pcOpen; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::Build(void)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (mpcLayout->GetCell(x, y)->uiLot != CITY_NONE)
			{
				BuildColumn(x, y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its building's look, if any of its outside walls can be seen.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetLook(int32 x, int32 y, SBuildingFeatures* psFeatures)
{
	if (((psFeatures->uiPart != BP_Storey) && (psFeatures->uiPart != BP_Roof)) || ((psFeatures->uiWalls & ((1 << CS_East) | (1 << CS_South))) == 0))
	{
		return LOOK_NONE;
	}
	return GetUnit(x, y)->uiLook;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::BuildColumn(int32 x, int32 y)
{
	STurnedPattern		asLevels[CITY_LEVELS_MAX];
	SBuildingFeatures	sFeatures;
	SFinePattern		sPattern;
	STurnedPattern*		psMade;
	uint16				uiProp;
	uint8				uiTurn;
	int32				iLevels;
	int32				iLevel;
	bool				bAdded;

	iLevels = GetLevels(x, y);
	memset(asLevels, 0, iLevels * sizeof(STurnedPattern));
	for (iLevel = 0; iLevel < iLevels; iLevel++)
	{
		if (!GetFeatures(x, y, iLevel, &sFeatures))
		{
			continue;	//Air.
		}
		psMade = mcMade.FindOrAdd(&sFeatures, &bAdded);
		if (bAdded)
		{
			MakeBuildingPattern(&sFeatures, &sPattern);
			*psMade = mpcGrid->GetPatterns()->Add(&sPattern);
		}
		asLevels[iLevel] = *psMade;
		asLevels[iLevel].uiLook = GetLook(x, y, &sFeatures);
	}
	mpcGrid->SetColumn(x, y, asLevels, iLevels);
	for (iLevel = 0; iLevel < iLevels; iLevel++)
	{
		if (GetFeatures(x, y, iLevel, &sFeatures) && GetBuildingProp(&sFeatures, &uiProp, &uiTurn) && !IsMotorwayPier(mpcLayout, x, y))
		{
			PutThing(x, y, iLevel, uiProp, uiTurn);
		}
		else if ((sFeatures.uiPart == BP_Storey) && (sFeatures.uiUpper == 0) && (sFeatures.uiWalls == 0) && (sFeatures.uiThing == IT_None) && ((mpcRooms == NULL) || (mpcRooms->GetKind(x, y, iLevel / LEVELS_IN_STOREY) == RK_None)))
		{
			PutLooseChair(x, y, iLevel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A vehicle's halves each know which way the other is.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::PutThing(int32 x, int32 y, int32 iLevel, uint16 uiProp, uint8 uiTurn)
{
	SInt32Vec2	sNose;
	uint8		uiColour;

	if (uiProp == PR_TerminalDesk)
	{
		PutDesk(x, y, iLevel);
		return;
	}
	if (!IsVehicle(uiProp))
	{
		mpcGrid->PutProp(x, y, iLevel, uiProp, uiTurn);
		return;
	}

	//Its nose's place picks its colour.  Few taxis stand parked.
	sNose = GetSideStep(GetOppositeSide((ECitySide)uiTurn));
	sNose.Init(x + (IsTail(uiProp) ? sNose.x : 0), y + (IsTail(uiProp) ? sNose.y : 0));
	uiColour = PickVehicleColour(GetVehicleKind(uiProp), GetChance(sNose.x, sNose.y, 850) * 3 / 4);
	mpcGrid->PutProp(x, y, iLevel, GetVehicleInColour(uiProp, uiColour), uiTurn);
	mpcGrid->LinkProp(x, y, GetOppositeSide((ECitySide)uiTurn));
}


//////////////////////////////////////////////////////////////////////////
//
// A desk and its chair, some with a mug, some without a terminal and some
// the other way round.  The chair isn't always where it should be.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::PutDesk(int32 x, int32 y, int32 iLevel)
{
	const SPropShape*	psChair;
	SInt32Vec3			sPlace;
	int32				iChance;
	uint8				uiTurn;

	iChance = GetChance(x, y, 600 + iLevel);
	uiTurn = (iChance % 4 == 3) ? CS_South : CS_North;
	mpcGrid->PutProp(x, y, iLevel, (iChance < 80) ? PR_TerminalDesk : PR_Desk, uiTurn);

	psChair = mpcGrid->GetPropTable()->Get(PR_SwivelChair);
	sPlace.Init(psChair->asHomes[uiTurn].x + ((iChance % 5 == 1) ? 2 : ((iChance % 5 == 2) ? -2 : 0)), psChair->asHomes[uiTurn].y, psChair->iHomeHeight);
	mpcGrid->AddProp(x, y, iLevel, sPlace, PR_SwivelChair, uiTurn);
	if (iChance % 3 == 0)
	{
		sPlace.Init((uiTurn == CS_North) ? 2 : 5, (uiTurn == CS_North) ? 3 : 4, 5);
		mpcGrid->AddProp(x, y, iLevel, sPlace, PR_Mug, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One here and there where there are desks, in the rows that things are in,
// turned any way.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::PutLooseChair(int32 x, int32 y, int32 iLevel)
{
	SLayoutLot*	psLot;
	SInt32Vec3	sPlace;
	int32		iChance;

	psLot = GetLot(x, y);
	iChance = GetChance(x, y, 600 + iLevel);
	if ((iChance < 25) && (((y - psLot->cRect.GetTop()) & 1) != 0) && !IsNearCore(x, y) && ((gasLotPlans[psLot->eUse].auiIndoor[0] == IT_Desk) || (gasLotPlans[psLot->eUse].auiIndoor[1] == IT_Desk)))
	{
		sPlace.Init(1 + iChance % 5, 1 + (iChance / 5) % 5, mpcGrid->GetPropTable()->Get(PR_SwivelChair)->iHomeHeight);
		mpcGrid->AddProp(x, y, iLevel, sPlace, PR_SwivelChair, (uint8)(iChance & 3));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before every door that's too high to step up to, down to the ground
// outside its lot.  Once the ground is made.  Returns how many doors are
// still cut off, as there wasn't room for them.
//
//////////////////////////////////////////////////////////////////////////
size CBuildingBuilder::PutSteps(void)
{
	static const uint16	auiSteps[] = {PR_StepsTwo, PR_StepsFour, PR_StepsSix, PR_StepsEight};
	SBuildingFeatures	sFeatures;
	CPropPlacer			cPlacer;
	SInt32Vec2			sOutside;
	size				uiCutOff;
	int32				iDrop;
	int32				x;
	int32				y;

	cPlacer.Init(mpcGrid);
	uiCutOff = 0;
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (!GetFeatures(x, y, 0, &sFeatures) || (sFeatures.uiPart != BP_Storey) || (sFeatures.uiOpening != WO_Door) || (masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot)->eKind == BK_Shanty))
			{
				continue;
			}
			iDrop = GetDrop(x, y, (ECitySide)sFeatures.uiSide);
			if (Absolute(iDrop) > DOOR_STEP_HEIGHT)
			{
				sOutside = GetOutside(x, y, (ECitySide)sFeatures.uiSide);
				if ((iDrop < 0) || (iDrop > DOOR_HIGHEST) ||
					!cPlacer.Put(sOutside.x, sOutside.y, mpcGrid->GetGroundHeight(sOutside.x, sOutside.y) + PROP_FOOT, auiSteps[iDrop / 2 - 1], (uint8)GetOppositeSide((ECitySide)sFeatures.uiSide)))
				{
					uiCutOff++;
				}
			}
		}
	}
	cPlacer.Kill();
	return uiCutOff;
}


//////////////////////////////////////////////////////////////////////////
//
// A sign over each shop's window that's lit, on its outside: in the game
// cell in front of the wall, as high up as the shop is whatever the
// ground there is at.  Where that's too low to walk under, or too high, or
// something's there, there's none.  Once the ground is made.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::HangSigns(void)
{
	SBuildingFeatures	sFeatures;
	SCityProp*			psProps;
	SInt32Vec2			sStep;
	SInt32Vec3			sPlace;
	const SPropShape*	psShape;
	CPropPlacer			cPlacer;
	uint8				uiTurn;
	size				uiProps;
	int32				iHeight;
	int32				iRise;
	int32				x;
	int32				y;

	cPlacer.Init(mpcGrid);
	psShape = mpcGrid->GetPropTable()->Get(PR_Sign);
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (!GetFeatures(x, y, 0, &sFeatures) || (sFeatures.uiPart != BP_Storey) || (sFeatures.uiOpening != WO_Shop) || !IsLitFront(sFeatures.uiFront))
			{
				continue;
			}
			sStep = GetSideStep((ECitySide)sFeatures.uiSide);
			sStep.Init(x + sStep.x, y + sStep.y);
			if (!mpcLayout->IsInside(sStep.x, sStep.y))
			{
				continue;
			}
			uiTurn = (uint8)GetOppositeSide((ECitySide)sFeatures.uiSide);
			sPlace.Init(psShape->asHomes[uiTurn].x, psShape->asHomes[uiTurn].y, 0);
			iRise = GetRiseUnder(mpcGrid->GetSlope(sStep.x, sStep.y), psShape->asHomes[uiTurn], psShape->asSizes[uiTurn]);
			iHeight = mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE + SIGN_Z - mpcGrid->GetGroundHeight(sStep.x, sStep.y) - iRise;
			uiProps = mpcGrid->GetProps(sStep.x, sStep.y, &psProps);
			if ((iHeight >= SIGN_LOWEST) && (iHeight <= PROP_HEIGHT_MASK) && (uiProps < 2) && cPlacer.CanPut(sStep.x, sStep.y, mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE + SIGN_Z, PR_Sign, uiTurn))
			{
				sPlace.z = iHeight;
				mpcGrid->AddProp(sStep.x, sStep.y, mpcGrid->GetGroundLevel(sStep.x, sStep.y), sPlace, (uint16)(PR_Sign + GetChance(x, y, 800) % PROP_SIGNS), uiTurn);
			}
		}
	}
	cPlacer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// False where there's only air, or no lot.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::GetFeatures(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest)
{
	int32	iStoreys;

	memset(psDest, 0, sizeof(SBuildingFeatures));
	if ((GetLot(x, y) == NULL) || (iLevel >= GetLevels(x, y)))
	{
		return false;
	}

	iStoreys = GetStoreys(x, y);
	if ((iLevel == 0) && !IsBuilt(x, y, 0))
	{
		GetYardFeatures(x, y, psDest);
		return true;
	}
	if (iLevel < GetCell(x, y)->uiLow * LEVELS_IN_STOREY)
	{
		psDest->uiPart = BP_Post;
		return IsPost(x, y);
	}

	psDest->uiStyle = GetCell(x, y)->uiStyle;
	if (iLevel == iStoreys * LEVELS_IN_STOREY)
	{
		GetRoofFeatures(x, y, psDest);
		return true;
	}
	psDest->uiUpper = (uint8)(iLevel % LEVELS_IN_STOREY);
	if (!GetCoreFeatures(x, y, iLevel / LEVELS_IN_STOREY, psDest))
	{
		GetStoreyFeatures(x, y, iLevel / LEVELS_IN_STOREY, psDest);
	}
	else
	{
		GetRoomFeatures(x, y, iLevel / LEVELS_IN_STOREY, psDest);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A wall is where the next cell isn't the same building's, and it's blank
// where another building is against it this high up.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetStoreyFeatures(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;
	EWallOpening	eOpening;
	int32		iSide;
	int32		iMask;
	int32		iAlong;
	int32		iBack;

	psLot = GetLot(x, y);
	psDest->uiPart = BP_Storey;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iMask = 1 << iSide;
		sStep = GetSideStep((ECitySide)iSide);
		if (!IsBuilt(x + sStep.x, y + sStep.y, iStorey))
		{
			psDest->uiWalls |= iMask;
		}
		else if (!IsSameUnit(x, y, x + sStep.x, y + sStep.y))
		{
			psDest->uiWalls |= iMask;
			psDest->uiBlank |= iMask;
		}
	}

	iMask = 1 << psLot->eFront;
	if ((iStorey == 0) && ((psDest->uiWalls & iMask) != 0) && ((psDest->uiBlank & iMask) == 0) && IsAtFront(x, y))
	{
		GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
		eOpening = masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot)->eOpening;
		if ((iAlong == GetUnit(x, y)->iDoorAlong) && (masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot)->eKind != BK_Shanty))
		{
			psDest->uiOpening = WO_Door;
		}
		else if ((eOpening != WO_Shutter) || IsWay(x, y))
		{
			psDest->uiOpening = (uint8)eOpening;
		}
		if ((psDest->uiOpening == WO_Shop) && (GetDrop(x, y, psLot->eFront) < -DOOR_STEP_HEIGHT))
		{
			psDest->uiOpening = WO_Window;	//The pavement is part of the way up it.
		}
		psDest->uiSide = (psDest->uiOpening != WO_Window) ? (uint8)psLot->eFront : 0;
	}
	if ((iStorey == 0) && (psDest->uiOpening == WO_Window))
	{
		GetBackOpening(x, y, psDest);
	}

	if (psDest->uiWalls != psDest->uiBlank)
	{
		psDest->uiFront = GetWallFront(x, y, iStorey, psDest->uiOpening == WO_Shop);
	}
	if (GetRoomFeatures(x, y, iStorey, psDest))
	{
		psDest->uiFront = (psDest->uiWalls != psDest->uiBlank) ? GetRoomFront(x, y, iStorey, psDest->uiWalls & ~psDest->uiBlank) : 0;
	}
	else if (psDest->uiWalls == 0)
	{
		psDest->uiThing = GetIndoorThing(x, y, iStorey);
	}
	psDest->uiFront = GetLaidFront(x, y, iStorey, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The walls between rooms, the floor of this one and a door onto a roof.
// False if the storey isn't divided.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::GetRoomFeatures(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest)
{
	const SRoomKind*	psKind;
	SRoomCell*			psCell;
	int32				iSide;

	psCell = (mpcRooms != NULL) ? mpcRooms->GetCell(x, y, iStorey) : NULL;
	if ((psCell == NULL) || (psCell->uiRoom == CITY_NONE))
	{
		return false;
	}
	psKind = &gasRoomKinds[mpcRooms->GetRoom(psCell->uiRoom)->uiKind];
	psDest->uiInside = (uint8)(psCell->uiWalls | ((psCell->uiDoors & 0x0f) << BUILDING_WAY_SHIFT));
	psDest->uiInsideDoor = (uint8)(psCell->uiDoors >> ROOM_DOOR_SHIFT);
	psDest->uiFinish = (psCell->uiWalls != 0) ? psKind->uiFinish : (uint8)0;
	psDest->uiBars = GetBars(x, y, iStorey, psCell);
	psDest->uiFloor = ((psDest->uiPart == BP_Storey) && (psDest->uiUpper == 0)) ? psKind->uiFloor : (uint8)0;
	for (iSide = 0; (iSide < CS_Max) && (psDest->uiPart == BP_Storey) && (psDest->uiOpening == WO_Window); iSide++)
	{
		if ((psCell->uiRoofDoors & (1 << iSide)) != 0)
		{
			psDest->uiOpening = WO_Door;
			psDest->uiSide = (uint8)iSide;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A passage on the ground's storey is part of the lobby.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWatchedFrom(uint8 uiKind) { return (uiKind == RK_Lobby) || (uiKind == RK_Corridor) || (uiKind == RK_ChargeRoom); }


//////////////////////////////////////////////////////////////////////////
//
// The sides of it with a wall that's between a cell and where it's watched from.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetBars(int32 x, int32 y, int32 iStorey, SRoomCell* psCell)
{
	SRoomCell*	psBeside;
	SInt32Vec2	sStep;
	uint8		uiHere;
	uint8		uiThere;
	uint8		uiBars;
	int32		iSide;

	uiBars = 0;
	uiHere = mpcRooms->GetRoom(psCell->uiRoom)->uiKind;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		psBeside = ((psCell->uiWalls & (1 << iSide)) != 0) ? mpcRooms->GetCell(x + sStep.x, y + sStep.y, iStorey) : NULL;
		uiThere = ((psBeside != NULL) && (psBeside->uiRoom != CITY_NONE)) ? mpcRooms->GetRoom(psBeside->uiRoom)->uiKind : (uint8)RK_None;
		if (((uiHere == RK_Cell) && IsWatchedFrom(uiThere)) || ((uiThere == RK_Cell) && IsWatchedFrom(uiHere)))
		{
			uiBars |= (uint8)(1 << iSide);
		}
	}
	return uiBars;
}


//////////////////////////////////////////////////////////////////////////
//
// All of a room's windows are lit or not.  A bathroom has a fan here and
// there, and the night's outside those that are only seen from inside.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetRoomFront(int32 x, int32 y, int32 iStorey, uint8 uiWalls)
{
	uint16	uiRoom;
	int32	iChance;

	if ((uiWalls & ((1 << CS_East) | (1 << CS_South))) == 0)
	{
		return WF_Dark;
	}
	if (GetChance(x, y, 90) < 9)
	{
		return WF_Pipe;
	}
	uiRoom = mpcRooms->GetCell(x, y, iStorey)->uiRoom;
	if (!gasRoomKinds[mpcRooms->GetRoom(uiRoom)->uiKind].bWindows)
	{
		return (GetChance(x, y, 100 + iStorey) < 40) ? WF_Fan : WF_Dark;
	}
	iChance = GetChance(uiRoom, iStorey, 120);
	return (iChance < 25) ? WF_Lit : ((iChance < 42) ? WF_Blind : WF_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
// What a ground storey has on a side that isn't its front: a shop's window
// all along an arcade or a market's way through, and one door on each alley
// or yard.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetBackOpening(int32 x, int32 y, SBuildingFeatures* psDest)
{
	SLayoutCell*	psNext;
	SLayoutLot*		psLot;
	SInt32Vec2		sStep;
	int32			iSide;

	psLot = GetLot(x, y);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		psNext = mpcLayout->GetCell(x + sStep.x, y + sStep.y);
		if ((iSide == psLot->eFront) || ((psDest->uiWalls & (1 << iSide)) == 0) || ((psDest->uiBlank & (1 << iSide)) != 0) || (psNext == NULL))
		{
			continue;
		}
		if (((psNext->uiGround == CG_Alley) && mpcLayout->GetRoads()->Get(psNext->uiRoad)->bArcade) || ((GetLot(x + sStep.x, y + sStep.y) == psLot) && (masBuildings.Get(psNext->uiLot)->eKind == BK_MarketHall)))
		{
			if (GetDrop(x, y, (ECitySide)iSide) < -DOOR_STEP_HEIGHT)
			{
				continue;
			}
			psDest->uiOpening = WO_Shop;
			psDest->uiSide = (uint8)iSide;
			return;
		}
		if ((GetLot(x + sStep.x, y + sStep.y) != psLot) && (masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot)->aiBackDoors[iSide] == ((sStep.x == 0) ? x : y)))
		{
			psDest->uiOpening = WO_Door;
			psDest->uiSide = (uint8)iSide;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lit windows are together, about a third of all there are, and a pipe goes
// up the whole of a wall.  Half a street's shops are open.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetWallFront(int32 x, int32 y, int32 iStorey, bool bShop)
{
	int32	iChance;

	if (!bShop && (GetChance(x, y, 90) < 9))
	{
		return WF_Pipe;
	}
	iChance = GetChance(x, y, 100 + iStorey);
	if (bShop)
	{
		return (iChance < 50) ? WF_Lit : WF_Dark;
	}
	if (iChance < 10)
	{
		return WF_Fan;
	}
	if ((iChance < 85) && (GetChance(x / 3, y / 3, 700 + iStorey) < 45))
	{
		return (iChance < 50) ? WF_Lit : WF_Blind;
	}
	return WF_Dark;
}


//////////////////////////////////////////////////////////////////////////
//
// How a unit's outside walls are laid out, by its place alone.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetWallLayout(int32 x, int32 y, SWallLayout* psDest)
{
	static const uint8	auiHomes[] = {WF_Tall, WF_Tall, WF_Cables, WF_Pipe, WF_Panel, WF_Vents};
	static const uint8	auiWorks[] = {WF_Vents, WF_Cables, WF_Pipe, WF_Vents, WF_Panel, WF_Hatch};
	static const uint8	auiOthers[] = {WF_Panel, WF_Vents, WF_Tall, WF_Cables, WF_Pipe, WF_Panel};
	static const uint8	auiTops[] = {WF_Dark, WF_Dark, WF_Vents, WF_Small, WF_Panel};
	static const uint8	auiBottoms[] = {WF_Dark, WF_Dark, WF_Small, WF_Vents, WF_Panel, WF_Small};
	SLayoutLot*			psLot;
	EWindowShape		eShape;
	const uint8*		puiOdd;
	int32				iAt;
	int32				iUp;
	int32				iChance;

	psLot = GetLot(x, y);
	iAt = psLot->cRect.GetLeft() * 8 + GetCell(x, y)->uiUnit;
	iUp = psLot->cRect.GetTop();
	eShape = gasBuildingStyles[GetCell(x, y)->uiStyle].eWindow;
	memset(psDest, 0, sizeof(SWallLayout));
	psDest->bWarm = GetChance(iAt, iUp, 1400) < 40;
	psDest->bGarage = GetChance(iAt, iUp, 1401) < 50;
	if (eShape == WS_Curtain)
	{
		return;
	}
	puiOdd = ((psLot->eUse == LU_Apartments) || (psLot->eUse == LU_Hotel)) ? auiHomes : ((gasLotPlans[psLot->eUse].eFront == WO_Shutter) ? auiWorks : auiOthers);
	psDest->iBay = 3 + GetChance(iAt, iUp, 1402) % 4;
	psDest->iFirst = GetChance(iAt, iUp, 1403) % psDest->iBay;
	iChance = GetChance(iAt, iUp, 1404);
	psDest->uiOdd = (iChance < 84) ? puiOdd[iChance / 14] : (uint8)WF_Dark;
	psDest->uiTop = auiTops[GetChance(iAt, iUp, 1405) / 20];
	iChance = GetChance(iAt, iUp, 1406);
	psDest->uiBottom = (iChance < 90) ? auiBottoms[iChance / 15] : (uint8)WF_Dark;
	iChance = GetChance(iAt, iUp, 1407);
	psDest->uiWindow = (uint8)((iChance < 45) ? WF_Dark : ((iChance < 72) ? WF_Pair : ((iChance < 84) ? WF_Small : WF_Dark)));
	psDest->uiOther = (uint8)((GetChance(iAt, iUp, 1408) < 25) ? ((psDest->uiWindow == WF_Dark) ? WF_Pair : WF_Dark) : psDest->uiWindow);
	if (eShape == WS_Slot)
	{
		psDest->uiWindow = WF_Dark;		//One high up along the wall, whatever else there is.
		psDest->uiOther = WF_Dark;
		psDest->uiOdd = (psDest->uiOdd == WF_Tall) ? (uint8)WF_Vents : psDest->uiOdd;
		psDest->uiTop = WF_Dark;
		psDest->uiBottom = (psDest->uiBottom == WF_Small) ? (uint8)WF_Vents : psDest->uiBottom;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a wall that can be seen shows, from what it would if every building's
// were laid out alike: its light, or a fan or a pipe there by chance.  What
// can't be seen is all dark, as it needs no patterns of its own.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetLaidFront(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psFeatures)
{
	SWallLayout	sLayout;
	SLayoutLot*	psLot;
	uint8		uiSeen;
	uint8		uiPiece;
	int32		iColumn;
	bool		bLit;

	uiSeen = psFeatures->uiWalls & ~psFeatures->uiBlank & ((1 << CS_East) | (1 << CS_South));
	if (uiSeen == 0)
	{
		return WF_Dark;
	}
	GetWallLayout(x, y, &sLayout);
	bLit = IsLitFront(psFeatures->uiFront);
	if ((psFeatures->uiOpening == WO_Shop) || (psFeatures->uiOpening == WO_Shutter))
	{
		return (uint8)((psFeatures->uiOpening == WO_Shutter) ? (sLayout.bGarage ? WF_Garage : WF_Dark) : (bLit ? (sLayout.bWarm ? WF_Blind : WF_Lit) : WF_Dark));
	}
	if ((psFeatures->uiFront == WF_Fan) || (psFeatures->uiFront == WF_Pipe) || (sLayout.iBay == 0))
	{
		return psFeatures->uiFront;
	}

	psLot = GetLot(x, y);
	iColumn = (((uiSeen & (1 << CS_South)) != 0) ? x - psLot->cRect.GetLeft() : y - psLot->cRect.GetTop()) % sLayout.iBay;
	uiPiece = (((iColumn - sLayout.iFirst) & 1) != 0) ? sLayout.uiOther : sLayout.uiWindow;
	if ((iStorey == GetStoreys(x, y) - 1) && (iStorey >= 2) && (sLayout.uiTop != WF_Dark))
	{
		uiPiece = sLayout.uiTop;
	}
	else if ((iStorey == 0) && (sLayout.uiBottom != WF_Dark))
	{
		uiPiece = sLayout.uiBottom;
	}
	else if ((iColumn == sLayout.iFirst) && (sLayout.uiOdd != WF_Dark))
	{
		uiPiece = sLayout.uiOdd;
	}
	else if (!bLit && (GetChance(x, y, 1500 + iStorey) < 7))
	{
		uiPiece = (GetChance(x, y, 1500 + iStorey) < 3) ? WF_Hatch : WF_Boarded;
	}

	switch (uiPiece)
	{
	case WF_Dark:	return psFeatures->uiFront;
	case WF_Small:	return (uint8)(bLit ? WF_SmallLit : WF_Small);
	case WF_Pair:	return (uint8)(bLit ? WF_PairLit : WF_Pair);
	case WF_Tall:	return (uint8)(bLit ? WF_TallLit : WF_Tall);
	default:		return uiPiece;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Things stand in every second row, so there's always a way between them,
// and clear of the stair and the lift.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetIndoorThing(int32 x, int32 y, int32 iStorey)
{
	SLayoutLot*	psLot;
	int32		iX;
	int32		iY;
	int32		iChance;

	psLot = GetLot(x, y);
	iX = x - psLot->cRect.GetLeft();
	iY = y - psLot->cRect.GetTop();
	if (((iY & 1) == 0) || IsNearCore(x, y))
	{
		return IT_None;
	}
	if (((iX & 3) == 3) && ((iY & 3) == 3))
	{
		return IT_Column;
	}
	iChance = GetChance(x, y, 200 + iStorey);
	return (iChance < 70) ? gasLotPlans[psLot->eUse].auiIndoor[(iChance < 45) ? 0 : 1] : IT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// False if the cell isn't of a stair or a lift.  There's no flight up from
// the top storey, only the hole that the one below comes up in.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::GetCoreFeatures(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest)
{
	SBuildingUnit*	psUnit;
	SInt32Vec2		sStep;
	bool			bTop;

	psUnit = GetUnit(x, y);
	if (!psUnit->bCore)
	{
		return false;
	}
	bTop = iStorey == GetStoreys(x, y) - 1;
	sStep = GetSideStep(GetOppositeSide(psUnit->eStairSide));
	if (psUnit->bLift && (x == psUnit->sLift.x) && (y == psUnit->sLift.y))
	{
		psDest->uiPart = BP_Lift;
		psDest->uiSide = (uint8)psUnit->eLiftSide;
	}
	else if ((x == psUnit->sStair.x) && (y == psUnit->sStair.y))
	{
		psDest->uiPart = bTop ? BP_StairWell : BP_StairFoot;
		psDest->uiSide = (uint8)psUnit->eStairSide;
	}
	else if ((x == psUnit->sStair.x + sStep.x) && (y == psUnit->sStair.y + sStep.y))
	{
		psDest->uiPart = (bTop && (psDest->uiUpper != 0)) ? BP_StairWell : BP_StairHead;
		psDest->uiSide = (uint8)psUnit->eStairSide;
	}
	else
	{
		return false;
	}
	psDest->uiStyle = 0;
	psDest->uiBottom = (iStorey == 0) ? 1 : 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// RT_None for a flat one.  They're on low buildings, never where people go or by the railway.
//
//////////////////////////////////////////////////////////////////////////
ERoofThing CBuildingBuilder::GetPitchedRoof(int32 x, int32 y)
{
	//How many in a hundred of each use have one, and of those how many of glass.
	static const int32	aaiChances[LU_Max][2] = {{0, 0}, {0, 0}, {0, 0}, {10, 80}, {0, 0}, {0, 0}, {34, 45}, {24, 15}, {46, 30}, {16, 40}, {0, 0}, {30, 20}, {46, 15}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}};
	SLayoutLot*			psLot;
	int32				iLeft;
	int32				iTop;

	psLot = GetLot(x, y);
	iLeft = psLot->cRect.GetLeft();
	iTop = psLot->cRect.GetTop();
	if ((GetUnit(x, y)->iStoreys > PITCHED_STOREYS) || (GetStoreys(x, y) != GetUnit(x, y)->iStoreys) || (GetChance(iLeft, iTop, 310) >= aaiChances[psLot->eUse][0]))
	{
		return RT_None;
	}
	if (GetChance(iLeft, iTop, 311) >= aaiChances[psLot->eUse][1])
	{
		return RT_Sheet;
	}
	//The light's on under some of it.
	return ((GetChance(iLeft, iTop, 312) < 70) && (GetChance(x, y, 313) < 26)) ? RT_LitGlass : RT_Glass;
}


//////////////////////////////////////////////////////////////////////////
//
// A parapet is where the building goes no higher beyond the cell.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetRoofFeatures(int32 x, int32 y, SBuildingFeatures* psDest)
{
	SLayoutLot*		psLot;
	SLotBuilding*	psBuilding;
	SInt32Vec2		sStep;
	SInt32Vec2		sNext;
	int32			iSide;
	int32			iStoreys;
	int32			iChance;
	int32			iAlong;
	int32			iBack;

	psLot = GetLot(x, y);
	psBuilding = masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot);
	iStoreys = GetStoreys(x, y);
	psDest->uiPart = BP_Roof;
	psDest->uiFront = ((iStoreys < GetUnit(x, y)->iStoreys) && ((psBuilding->eKind == BK_Block) || (psBuilding->eKind == BK_Terraces) || (psBuilding->eKind == BK_Court))) ? 1 : 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if ((GetLot(x + sStep.x, y + sStep.y) != psLot) || !IsSameUnit(x, y, x + sStep.x, y + sStep.y) || (GetStoreys(x + sStep.x, y + sStep.y) < iStoreys))
		{
			psDest->uiWalls |= 1 << iSide;
		}
	}

	if (psDest->uiStyle == BS_WorksPanels)
	{
		psDest->uiThing = (((x - psLot->cRect.GetLeft()) & 1) == 0) ? RT_SawLow : RT_SawHigh;
		psDest->uiWalls = 0;
		return;
	}

	psDest->uiThing = (uint8)GetPitchedRoof(x, y);
	if (psDest->uiThing != RT_None)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			sNext = GetSideStep((ECitySide)((iSide + 1) & 3));
			if (((psDest->uiWalls & ((1 << iSide) | (1 << ((iSide + 1) & 3)))) == 0) && (GetStoreys(x + sStep.x + sNext.x, y + sStep.y + sNext.y) < iStoreys))
			{
				psDest->uiInside |= 1 << iSide;
			}
		}
		return;
	}

	iChance = GetChance(x, y, 300);
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	iAlong -= GetFrontLength(psLot) / 2;
	if (psDest->uiFront != 0)
	{
		if ((psDest->uiWalls & ((1 << CS_East) | (1 << CS_South))) != 0)
		{
			return;		//What stood here would be drawn over the wall in front of it.
		}
		psDest->uiThing = (iChance < 5) ? RT_AirConditioner : ((iChance < 10) ? RT_Vent : RT_None);
		return;
	}
	if ((psDest->uiWalls == 0) && (psLot->eUse != LU_Arch))	//The railway's over that.
	{
		if ((psLot->eUse == LU_Shops) && (psBuilding->eKind == BK_Block) && (iBack == 1) && (iAlong >= -2) && (iAlong < 2) && (GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), 2) < 50))
		{
			psDest->uiThing = RT_Billboard;
			psDest->uiSide = (uint8)psLot->eFront;
		}
		else if ((iStoreys >= BEACON_STOREYS) && GetUnit(x, y)->bCore && (x == GetUnit(x, y)->sStair.x) && (y == GetUnit(x, y)->sStair.y))
		{
			psDest->uiThing = RT_Antenna;
		}
		else if (iChance < 4)
		{
			psDest->uiThing = (uint8)gasLotPlans[psLot->eUse].eRoof;
		}
		else if (iChance < 7)
		{
			psDest->uiThing = RT_AirConditioner;
		}
		else if (iChance < 8)
		{
			psDest->uiThing = RT_Dish;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether COpenGround has something for there, or a terrace.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::HasOpenThing(int32 x, int32 y)
{
	return (mpcOpen != NULL) && ((mpcOpen->GetCell(x, y)->uiThing != OT_None) || (mpcOpen->GetCell(x, y)->uiHeight != GROUND_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// The ground of a lot that isn't built on.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetYardFeatures(int32 x, int32 y, SBuildingFeatures* psDest)
{
	const SLotPlan*	psPlan;
	SLayoutLot*		psLot;
	int32			iChance;

	psLot = GetLot(x, y);
	psPlan = &gasLotPlans[psLot->eUse];
	iChance = GetChance(x, y, 400);
	psDest->uiPart = BP_Yard;
	psDest->uiYard = (uint8)psPlan->eYard;
	if ((mpcOpen != NULL) && (mpcOpen->GetCell(x, y)->uiYard != YARD_AS_LOT))
	{
		psDest->uiYard = mpcOpen->GetCell(x, y)->uiYard;
	}
	switch (psLot->eUse)
	{
	case LU_Vacant:
		psDest->uiThing = ((iChance >= 20) || HasOpenThing(x, y)) ? (uint8)YT_None : ((iChance < 18) ? (uint8)YT_Weeds : (uint8)YT_Rubbish);
		return;
	case LU_Park:
		return;
	case LU_CarPark:
		GetCarParkFeatures(x, y, psDest);
		return;
	case LU_Yard:
		GetSharedYardFeatures(x, y, psDest);
		return;
	case LU_Canal:
	case LU_Slip:
		return;
	default:
		break;
	}

	psDest->uiWalls = GetFences(x, y);
	if (IsPost(x, y))
	{
		psDest->uiYard = YK_Slab;
		psDest->uiThing = YT_Post;
		return;
	}
	if (GetCell(x, y)->uiLow > 0)
	{
		psDest->uiYard = YK_Slab;
		psDest->uiThing = ((iChance < 4) && !IsWay(x, y)) ? YT_Rubbish : (((iChance < 6) && !IsWay(x, y)) ? YT_Drum : YT_None);
		return;
	}
	if (IsWay(x, y))
	{
		psDest->uiYard = (psPlan->eFront == WO_Shutter) ? YK_Slab : YK_Path;
	}
	else if (psDest->uiWalls == 0)
	{
		psDest->uiThing = ((iChance < 2) && (psPlan->eYard != YK_Grass)) ? YT_Rubbish : YT_None;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A yard the buildings round it share: its ground and what's left lying in
// it are by its district.  People walk through it, so most is clear.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetSharedYardFeatures(int32 x, int32 y, SBuildingFeatures* psDest)
{
	ECityDistrict	eDistrict;
	int32			iChance;

	eDistrict = mpcLayout->GetBlocks()->Get(GetLot(x, y)->uiBlock)->eDistrict;
	iChance = GetChance(x, y, 410);
	switch (eDistrict)
	{
	case CD_DenseHousing:
	case CD_LightHousing:
		psDest->uiYard = (GetChance(GetLot(x, y)->cRect.GetLeft(), GetLot(x, y)->cRect.GetTop(), 411) < 50) ? YK_Slab : YK_Earth;
		psDest->uiThing = (iChance < 9) ? YT_Weeds : ((iChance < 11) ? YT_Bench : ((iChance < 12) ? YT_Rubbish : YT_None));
		break;
	case CD_LightIndustry:
	case CD_Industry:
		psDest->uiYard = YK_Tarmac;
		psDest->uiThing = (iChance < 2) ? YT_Rubbish : ((iChance < 3) ? YT_Drum : YT_None);
		break;
	default:
		psDest->uiYard = YK_Slab;
		psDest->uiThing = (iChance < 2) ? YT_Rubbish : YT_None;
		break;
	}
	psDest->uiThing = (IsBeforeDoor(x, y) || HasOpenThing(x, y)) ? (uint8)YT_None : psDest->uiThing;
	psDest->uiSide = (psDest->uiThing == YT_Bench) ? (uint8)(GetChance(x, y, 412) & 3) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Back from the front, two cells of lane then two rows of bays, each two
// cells long and one wide, again and again.  The lanes meet at both ends.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetCarParkFeatures(int32 x, int32 y, SBuildingFeatures* psDest)
{
	SLayoutLot*	psLot;
	ECitySide	eBack;
	int32		iAlong;
	int32		iBack;
	int32		iDeep;
	int32		iRow;
	int32		iChance;
	int32		iKind;
	bool		bCar;

	psLot = GetLot(x, y);
	eBack = GetOppositeSide(psLot->eFront);
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	iDeep = ((psLot->eFront == CS_North) || (psLot->eFront == CS_South)) ? psLot->cRect.GetHeight() : psLot->cRect.GetWidth();
	iRow = iBack % 6;
	if ((iRow < 2) || (iAlong < 2) || (iAlong >= GetFrontLength(psLot) - 2) || (iBack - iRow + ((iRow < 4) ? 4 : 8) > iDeep))
	{
		return;
	}

	bCar = GetChance(iAlong + psLot->cRect.GetLeft(), iBack / 2 + psLot->cRect.GetTop(), 500) < 60;
	iChance = GetChance(iAlong + psLot->cRect.GetLeft(), iBack / 2 + psLot->cRect.GetTop(), 501);
	iKind = (iChance < 25) ? 0 : ((iChance < 65) ? 1 : ((iChance < 87) ? 2 : 3));
	if (!bCar)
	{
		psDest->uiThing = YT_BayLine;
		psDest->uiSide = (uint8)((psLot->eFront + 1) & 3);
	}
	else if ((iRow == 2) || (iRow == 5))
	{
		psDest->uiThing = (uint8)(YT_CarNose + iKind * 2);
		psDest->uiSide = (uint8)((iRow == 2) ? psLot->eFront : eBack);
	}
	else
	{
		psDest->uiThing = (uint8)(YT_CarTail + iKind * 2);
		psDest->uiSide = (uint8)((iRow == 4) ? psLot->eFront : eBack);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the lot's edge, but not where a building stands against it, the
// way in is, or the next lot's fence already is.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingBuilder::GetFences(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SLayoutLot*	psNext;
	SInt32Vec2	sStep;
	int32		iSide;
	uint8		uiFences;

	psLot = GetLot(x, y);
	if (!gasLotPlans[psLot->eUse].bFence)
	{
		return 0;
	}
	uiFences = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		psNext = GetLot(x + sStep.x, y + sStep.y);
		if ((psNext == psLot) || (GetStoreys(x + sStep.x, y + sStep.y) > 0) || ((iSide == psLot->eFront) && IsWay(x, y)))
		{
			continue;
		}
		if ((psNext != NULL) && gasLotPlans[psNext->eUse].bFence && ((iSide == CS_South) || (iSide == CS_East)))
		{
			continue;
		}
		uiFences |= 1 << iSide;
	}
	return uiFences;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsNearCore(int32 x, int32 y)
{
	SBuildingUnit*	psUnit;
	CInt32Rect		cRect;

	psUnit = GetUnit(x, y);
	if (!psUnit->bCore)
	{
		return false;
	}
	cRect.Init(psUnit->sStair.x - 1, psUnit->sStair.y - 1, psUnit->sStair.x + 3, psUnit->sStair.y + 3);
	return IsInRect(&cRect, x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's open ground in line with a door that's behind it, or with
// doors lorries use.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingBuilder::IsWay(int32 x, int32 y)
{
	SLotBuilding*	psBuilding;
	SLayoutLot*		psLot;
	SInt32Vec2		sStep;
	int32			iAlong;
	int32			iBack;
	int32			iFromDoor;

	psLot = GetLot(x, y);
	psBuilding = masBuildings.Get(mpcLayout->GetCell(x, y)->uiLot);
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	if (!IsAtFront(x, y))
	{
		return false;
	}

	//Beyond the ends of the building there's no wall for a door to be in.
	sStep = GetSideStep(GetOppositeSide(psLot->eFront));
	while (!IsBuilt(x, y, 0))
	{
		x += sStep.x;
		y += sStep.y;
		if (GetLot(x, y) != psLot)
		{
			return false;
		}
	}
	iFromDoor = Absolute(iAlong - GetUnit(x, y)->iDoorAlong);
	return (iFromDoor == 0) || ((psBuilding->eOpening == WO_Shutter) && (iFromDoor > 1) && ((iAlong % 5) > 1));
}

