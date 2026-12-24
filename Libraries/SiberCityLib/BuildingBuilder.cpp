/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BuildingBuilder.h"


#define BEACON_STOREYS		12
#define STEP_BAY			4	//Game cells along a wall that step back together.
#define STEP_STOREYS		3	//The least a tier has if its walls step back,
#define STEP_BOTTOM			2	//and how many of them never do.
#define SIGN_Z				4	//How high in a shop's upper level its sign is.
#define POST_EVERY			4	//Game cells, both ways.
#define SIGN_LOWEST			10	//Fine cells over the ground's bottom that a sign must be: a person and the ground.
#define STEP_TWICE_WIDTH	8	//A tier as wide steps back twice.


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
// The planner has every lot in turn, then blocks are stepped back.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::Init(CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	CBuildingPlanner	cPlanner;
	size				uiLot;

	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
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
	}
	mpcGrid->SetColumn(x, y, asLevels, iLevels);
	for (iLevel = 0; iLevel < iLevels; iLevel++)
	{
		if (GetFeatures(x, y, iLevel, &sFeatures) && GetBuildingProp(&sFeatures, &uiProp, &uiTurn))
		{
			PutThing(x, y, iLevel, uiProp, uiTurn);
		}
		else if ((sFeatures.uiPart == BP_Storey) && (sFeatures.uiUpper == 0) && (sFeatures.uiWalls == 0) && (sFeatures.uiThing == IT_None))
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
	mpcGrid->PutProp(x, y, iLevel, (uint16)(GetVehicleProp(GetVehicleKind(uiProp), uiColour) + (IsTail(uiProp) ? 1 : 0)), uiTurn);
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
// A sign over each shop's window that's lit, on its outside: in the game
// cell in front of the wall, as high up as the shop is whatever the
// ground there is at.  Where that's too low to walk under, or too high,
// there's none.  Once the ground is made.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::HangSigns(void)
{
	SBuildingFeatures	sFeatures;
	SCityProp*			psProps;
	SInt32Vec2			sStep;
	SInt32Vec3			sPlace;
	const SPropShape*	psShape;
	uint8				uiTurn;
	size				uiProps;
	int32				iHeight;
	int32				iRise;
	int32				x;
	int32				y;

	psShape = mpcGrid->GetPropTable()->Get(PR_Sign);
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (!GetFeatures(x, y, 0, &sFeatures) || (sFeatures.uiPart != BP_Storey) || (sFeatures.uiOpening != WO_Shop) || (sFeatures.uiFront != WF_Lit))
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
			iRise = (GetGroundRise(mpcGrid->GetSlope(sStep.x, sStep.y), (uint8)(sPlace.x * 2 + psShape->asSizes[uiTurn].x), (uint8)(sPlace.y * 2 + psShape->asSizes[uiTurn].y)) + 8) >> 4;
			iHeight = mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE + SIGN_Z - mpcGrid->GetGroundHeight(sStep.x, sStep.y) - iRise;
			uiProps = mpcGrid->GetProps(sStep.x, sStep.y, &psProps);
			if ((iHeight >= SIGN_LOWEST) && (iHeight <= PROP_HEIGHT_MASK) && (uiProps < 2))
			{
				sPlace.z = iHeight;
				mpcGrid->AddProp(sStep.x, sStep.y, mpcGrid->GetGroundLevel(sStep.x, sStep.y), sPlace, (uint16)(PR_Sign + GetChance(x, y, 800) % PROP_SIGNS), uiTurn);
			}
		}
	}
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
		if (iAlong == GetUnit(x, y)->iDoorAlong)
		{
			psDest->uiOpening = WO_Door;
		}
		else if ((eOpening != WO_Shutter) || IsWay(x, y))
		{
			psDest->uiOpening = (uint8)eOpening;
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
	if (psDest->uiWalls == 0)
	{
		psDest->uiThing = GetIndoorThing(x, y, iStorey);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a ground storey has on a side that isn't its front: a shop's window
// all along an arcade or a market's way through, and a door in the middle on an alley or a yard.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetBackOpening(int32 x, int32 y, SBuildingFeatures* psDest)
{
	SLayoutCell*	psNext;
	SLayoutLot*		psLot;
	SInt32Vec2		sStep;
	int32			iSide;
	bool			bMiddle;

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
			psDest->uiOpening = WO_Shop;
			psDest->uiSide = (uint8)iSide;
			return;
		}
		bMiddle = (sStep.x == 0) ? (x == (psLot->cRect.GetLeft() + psLot->cRect.GetRight()) / 2) : (y == (psLot->cRect.GetTop() + psLot->cRect.GetBottom()) / 2);
		if (bMiddle && ((psNext->uiGround == CG_Alley) || ((psNext->uiLot != CITY_NONE) && (mpcLayout->GetLots()->Get(psNext->uiLot)->eUse == LU_Yard))))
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
	if ((x == psUnit->sLift.x) && (y == psUnit->sLift.y))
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
// A parapet is where the building goes no higher beyond the cell.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetRoofFeatures(int32 x, int32 y, SBuildingFeatures* psDest)
{
	SLayoutLot*		psLot;
	SLotBuilding*	psBuilding;
	SInt32Vec2		sStep;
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

	iChance = GetChance(x, y, 300);
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	iAlong -= GetFrontLength(psLot) / 2;
	if (psDest->uiFront != 0)
	{
		if ((psDest->uiWalls & ((1 << CS_East) | (1 << CS_South))) != 0)
		{
			return;		//What stood here would be drawn over the wall in front of it.
		}
		psDest->uiThing = (iChance < 12) ? RT_AirConditioner : ((iChance < 20) ? RT_Vent : RT_None);
		return;
	}
	if (psDest->uiWalls == 0)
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
		else if (iChance < 12)
		{
			psDest->uiThing = (uint8)gasLotPlans[psLot->eUse].eRoof;
		}
		else if (iChance < 18)
		{
			psDest->uiThing = RT_AirConditioner;
		}
		else if (iChance < 20)
		{
			psDest->uiThing = RT_Dish;
		}
	}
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
	switch (psLot->eUse)
	{
	case LU_Vacant:
		psDest->uiThing = (iChance < 25) ? YT_Weeds : ((iChance < 35) ? YT_Rubbish : ((iChance < 37) ? YT_Drum : YT_None));
		return;
	case LU_Park:
		GetParkFeatures(x, y, psDest);
		return;
	case LU_CarPark:
		GetCarParkFeatures(x, y, psDest);
		return;
	case LU_Yard:
		GetSharedYardFeatures(x, y, psDest);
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
		if (psPlan->eYard == YK_Grass)
		{
			psDest->uiThing = (iChance < 15) ? YT_Tree : YT_None;
		}
		else
		{
			psDest->uiThing = (iChance < 8) ? YT_Rubbish : YT_None;
		}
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
		psDest->uiThing = (iChance < 4) ? YT_Tree : ((iChance < 9) ? YT_Weeds : ((iChance < 12) ? YT_Bench : ((iChance < 15) ? YT_Rubbish : YT_None)));
		break;
	case CD_LightIndustry:
	case CD_Industry:
		psDest->uiYard = YK_Tarmac;
		psDest->uiThing = (iChance < 5) ? YT_Rubbish : ((iChance < 9) ? YT_Drum : YT_None);
		break;
	default:
		psDest->uiYard = YK_Slab;
		psDest->uiThing = (iChance < 6) ? YT_Rubbish : ((iChance < 7) ? YT_Drum : YT_None);
		break;
	}
	psDest->uiSide = (psDest->uiThing == YT_Bench) ? (uint8)(GetChance(x, y, 412) & 3) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Two paths across it, with benches that face them, and trees.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingBuilder::GetParkFeatures(int32 x, int32 y, SBuildingFeatures* psDest)
{
	SLayoutLot*	psLot;
	int32		iX;
	int32		iY;

	psLot = GetLot(x, y);
	iX = x - (psLot->cRect.GetLeft() + psLot->cRect.GetWidth() / 2);
	iY = y - (psLot->cRect.GetTop() + psLot->cRect.GetHeight() / 2);
	if ((iX == 0) || (iY == 0))
	{
		psDest->uiYard = YK_Path;
	}
	else if ((iY == -1) && ((iX & 3) == 2))
	{
		psDest->uiThing = YT_Bench;
		psDest->uiSide = CS_South;
	}
	else if ((iX == -1) && ((iY & 3) == 2))
	{
		psDest->uiThing = YT_Bench;
		psDest->uiSide = CS_East;
	}
	else if (GetChance(x, y, 400) < 30)
	{
		psDest->uiThing = YT_Tree;
	}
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

