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
#include <string.h>
#include "BuildingCrossings.h"
#include "CityChance.h"
#include "CityPlaces.h"


#define CROSSING_ENDS			2	//Game cells at the ends of an alley that nothing crosses,
#define CROSSING_STREET_ENDS	8	//and of a street.
#define CROSSING_SAVES			8	//Game cells that one has to spare whoever goes over it.
#define CROSSING_APART			24	//The least between two.
#define CROSSING_BRIDGES		50	//Of 100: how many are closed in, where the ground suits that.
#define CROSSING_STEP			2	//Fine cells that a walkway goes up from one game cell of it to the next at most, and that a bridge's doors are over or under it.
#define CROSSING_STOREYS		3	//The highest storey that has any.

#define WALKWAY_RAILING			4	//Fine cells high.
#define WALKWAY_LEVELS			4	//More than its cells are ever in, over a slope.


//////////////////////////////////////////////////////////////////////////
//
// All of them outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan, CGroundMaker* pcGround, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcPlan = pcPlan;
	mpcGround = pcGround;
	mpcGrid = pcGrid;
	mcDetours.Init(pcLayout, pcPlan);
	masChoices.Init();
	masPicked.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::Kill(void)
{
	masPicked.Kill();
	masChoices.Kill();
	mcDetours.Kill();
	mpcGrid = NULL;
	mpcGround = NULL;
	mpcPlan = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::Pick(void)
{
	size	uiRoad;

	for (uiRoad = 0; uiRoad < mpcLayout->GetRoads()->NumElements(); uiRoad++)
	{
		FindOver(uiRoad);
	}
	while (!masChoices.IsEmpty())
	{
		PickBest();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CBuildingCrossings::NumPicked(void) const { return masPicked.NumElements(); }
SRoomCrossing* CBuildingCrossings::GetPicked(size uiCrossing) { return masPicked.Get(uiCrossing); }
int32 CBuildingCrossings::GetGround(SInt32Vec2 sCell) { return (mpcGround != NULL) ? mpcGround->GetHeight(sCell.x, sCell.y) : 0; }


//////////////////////////////////////////////////////////////////////////
//
// The one that spares the most of those that are left.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::PickBest(void)
{
	SRoomCrossing	sBest;
	size			uiBest;
	size			ui;

	uiBest = 0;
	for (ui = 1; ui < masChoices.NumElements(); ui++)
	{
		uiBest = (masChoices.Get(ui)->iSaved > masChoices.Get(uiBest)->iSaved) ? ui : uiBest;
	}
	sBest = masChoices.Get(uiBest)->sCrossing;
	masPicked.Add(&sBest);
	DropNear(&sBest);
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves out that one and all that are too near it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::DropNear(const SRoomCrossing* psCrossing)
{
	size	ui;

	for (ui = masChoices.NumElements(); ui > 0; ui--)
	{
		if (GetCellsApart(masChoices.Get(ui - 1)->sCrossing.asEnds[0], psCrossing->asEnds[0]) < CROSSING_APART)
		{
			masChoices.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everywhere along a road that there could be one that's worth it, at the lowest storey that suits it.  Where the ground's too uneven for a bridge there's
// a walkway.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::FindOver(size uiRoad)
{
	SLayoutRoad*	psRoad;
	bool			bFound;
	bool			bBridge;
	int32			iLength;
	int32			iAlong;
	int32			iEnds;
	int32			iStorey;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	iLength = GetLength(&psRoad->cRect, psRoad->bAlongX);
	iEnds = (psRoad->eKind == CG_Alley) ? CROSSING_ENDS : CROSSING_STREET_ENDS;
	for (iAlong = iEnds; iAlong < iLength - iEnds; iAlong++)
	{
		bBridge = GetChance((int32)uiRoad, iAlong / CROSSING_APART, CH_Crossing) < CROSSING_BRIDGES;
		bFound = false;
		for (iStorey = 1; (iStorey <= CROSSING_STOREYS) && !bFound; iStorey++)
		{
			bFound = (bBridge && FindAt(psRoad, iAlong, iStorey, CX_Bridge)) || FindAt(psRoad, iAlong, iStorey, CX_Walkway);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If both sides of the road have a wall there that high, of buildings with stairs, the ground suits it, and nothing in the road's as high as that.  Whether
// they do: it's one of the choices if it spares anybody enough.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingCrossings::FindAt(SLayoutRoad* psRoad, int32 iAlong, int32 iStorey, ECrossingKind eKind)
{
	SCrossingChoice	sChoice;
	SRoomCrossing*	psCrossing;
	int32			iWide;

	iWide = GetBreadth(&psRoad->cRect, psRoad->bAlongX);
	psCrossing = &sChoice.sCrossing;
	psCrossing->asEnds[0] = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iAlong, -1);
	psCrossing->asEnds[1] = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iAlong, iWide);
	psCrossing->uiKind = (uint16)eKind;
	psCrossing->uiSide = (uint8)GetSideOver(psRoad->bAlongX, true);
	psCrossing->uiStorey = (uint8)iStorey;
	if (!IsEnd(psCrossing->asEnds[0], iStorey) || !IsEnd(psCrossing->asEnds[1], iStorey) || !IsEvenEnough(psCrossing) || !IsOverAll(psCrossing))
	{
		return false;
	}
	sChoice.iSaved = mcDetours.GetSaved(psCrossing);
	if (sChoice.iSaved >= CROSSING_SAVES)
	{
		masChoices.Add(&sChoice);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A walkway goes up or down from door to door.  A bridge's walls are a storey's, so the road has to be as high all the way over, and
// the buildings no more than a step from that.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingCrossings::IsEvenEnough(const SRoomCrossing* psCrossing)
{
	SInt32Vec2	sCell;
	int32		iRoad;
	int32		i;

	if (psCrossing->uiKind == CX_Walkway)
	{
		return Absolute(GetGround(psCrossing->asEnds[0]) - GetGround(psCrossing->asEnds[1])) <= CROSSING_STEP * GetCrossingWidth(psCrossing);
	}
	iRoad = GetGround(GetCrossingCell(psCrossing, 1));
	for (i = 1; i < GetCrossingWidth(psCrossing); i++)
	{
		sCell = GetCrossingCell(psCrossing, i);
		if ((GetGround(sCell) != iRoad) || ((mpcGround != NULL) && !mpcGround->IsLevel(sCell.x, sCell.y)))
		{
			return false;
		}
	}
	return (Absolute(GetGround(psCrossing->asEnds[0]) - iRoad) <= CROSSING_STEP) && (Absolute(GetGround(psCrossing->asEnds[1]) - iRoad) <= CROSSING_STEP);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it goes over the lamps and the lights that stand on the pavements.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingCrossings::IsOverAll(const SRoomCrossing* psCrossing)
{
	SInt32Vec2	sCell;
	SCityProp*	psProp;
	size		uiProps;
	int32		iFloor;
	int32		i;

	iFloor = Lesser(GetGround(psCrossing->asEnds[0]), GetGround(psCrossing->asEnds[1])) + psCrossing->uiStorey * LEVELS_IN_STOREY * PATTERN_SIZE;
	for (i = 1; i < GetCrossingWidth(psCrossing); i++)
	{
		sCell = GetCrossingCell(psCrossing, i);
		for (uiProps = mpcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--)
		{
			if (GetGround(sCell) + PROP_FOOT + mpcGrid->GetPropTable()->Get(psProp->uiProp)->iHeight > iFloor)
			{
				return false;
			}
			psProp++;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Rows of houses and shops, and shacks, have no corridor that's everybody's.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingCrossings::IsEnd(SInt32Vec2 sCell, int32 iStorey)
{
	SBuiltCell*		psCell;
	SLotBuilding*	psBuilding;
	uint16			uiLot;

	uiLot = mpcLayout->IsInside(sCell.x, sCell.y) ? mpcLayout->GetCell(sCell.x, sCell.y)->uiLot : (uint16)CITY_NONE;
	if (uiLot == CITY_NONE)
	{
		return false;
	}
	psBuilding = mpcPlan->GetBuilding(uiLot);
	psCell = mpcPlan->GetCell(sCell.x, sCell.y);
	return IsPassedThrough(mpcLayout->GetLots()->Get(uiLot)->eUse) && (psCell->uiLow <= iStorey) && (psCell->uiStoreys > iStorey) && (psBuilding->iUnits > 0) && psBuilding->asUnits[psCell->uiUnit].bCore &&
		(psBuilding->eKind != BK_HouseRow) && (psBuilding->eKind != BK_ShopRow) && (psBuilding->eKind != BK_Small) && (psBuilding->eKind != BK_Shanty);
}


//////////////////////////////////////////////////////////////////////////
//
// Doors at both ends of those that everybody can get to, now that the rooms are known.  Those are the city's crossings.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::OpenWalls(CCityRooms* pcRooms)
{
	SRoomCrossing*	psCrossing;
	size			ui;
	int32			iEnd;
	bool			bOpen;

	for (ui = 0; ui < masPicked.NumElements(); ui++)
	{
		psCrossing = masPicked.Get(ui);
		bOpen = true;
		for (iEnd = 0; iEnd < 2; iEnd++)
		{
			bOpen = bOpen && IsEverybodys(pcRooms->GetKind(psCrossing->asEnds[iEnd].x, psCrossing->asEnds[iEnd].y, psCrossing->uiStorey));
		}
		if (bOpen)
		{
			pcRooms->GetCell(psCrossing->asEnds[0].x, psCrossing->asEnds[0].y, psCrossing->uiStorey)->uiRoofDoors |= 1 << psCrossing->uiSide;
			pcRooms->GetCell(psCrossing->asEnds[1].x, psCrossing->asEnds[1].y, psCrossing->uiStorey)->uiRoofDoors |= 1 << GetOppositeSide((ECitySide)psCrossing->uiSide);
			pcRooms->AddCrossing(psCrossing);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anyone may walk through a room of a kind: it's nobody's home and nobody's own office.
//
//////////////////////////////////////////////////////////////////////////
bool IsEverybodys(uint8 uiRoomKind)
{
	switch (uiRoomKind)
	{
	case RK_Corridor:
	case RK_Lobby:
	case RK_Reception:
	case RK_Passage:
	case RK_Common:
	case RK_Canteen:
	case RK_Market:
	case RK_OpenOffice:
	case RK_Terminals:
	case RK_Squat:
	case RK_FactoryFloor:
	case RK_Assembly:
	case RK_Warehouse:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool IsPassedThrough(ELotUse eUse) { return (eUse != LU_School) && (eUse != LU_Police) && (eUse != LU_Prison) && (eUse != LU_PowerStation); }


//////////////////////////////////////////////////////////////////////////
//
// Game cells from one end to the other, the second end counted.
//
//////////////////////////////////////////////////////////////////////////
int32 GetCrossingWidth(const SRoomCrossing* psCrossing)
{
	return psCrossing->asEnds[1].x - psCrossing->asEnds[0].x + psCrossing->asEnds[1].y - psCrossing->asEnds[0].y;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell that many on from the first end, whose own is 0.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetCrossingCell(const SRoomCrossing* psCrossing, int32 iAcross)
{
	SInt32Vec2	sStep;

	sStep = GetSideStep((ECitySide)psCrossing->uiSide);
	return SInt32Vec2(psCrossing->asEnds[0].x + sStep.x * iAcross, psCrossing->asEnds[0].y + sStep.y * iAcross);
}


//////////////////////////////////////////////////////////////////////////
//
// The top of its floor in fine cells, that many game cells on from the
// first end, whose own is 0.  A walkway goes evenly from one end's to the
// other's.  A bridge's is a storey's of the road's, with a step at a door
// that's a little higher or lower.
//
//////////////////////////////////////////////////////////////////////////
int32 GetCrossingFloor(CCityGrid* pcGrid, const SRoomCrossing* psCrossing, int32 iAcross)
{
	SInt32Vec2	sCell;
	int32		iFirst;
	int32		iUp;
	int32		iWide;

	if (psCrossing->uiKind == CX_Bridge)
	{
		sCell = GetCrossingCell(psCrossing, iAcross);
		return pcGrid->GetStoreyHeight(sCell.x, sCell.y, psCrossing->uiStorey) + PROP_FOOT;
	}
	iFirst = pcGrid->GetStoreyHeight(psCrossing->asEnds[0].x, psCrossing->asEnds[0].y, psCrossing->uiStorey);
	iUp = pcGrid->GetStoreyHeight(psCrossing->asEnds[1].x, psCrossing->asEnds[1].y, psCrossing->uiStorey) - iFirst;
	iWide = GetCrossingWidth(psCrossing);
	iFirst += (iUp >= 0) ? (iUp * iAcross * 2 + iWide) / (iWide * 2) : -((-iUp * iAcross * 2 + iWide) / (iWide * 2));
	return iFirst + PROP_FOOT;
}


//////////////////////////////////////////////////////////////////////////
//
// What there is of a walkway in one of a game cell's fine cells, that many
// up from the bottom of its grating: that, a post, a rail or air.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetWalkwayKind(int32 iAlong, int32 iOver, int32 iUp)
{
	if ((iOver == 0) || (iUp < 0) || (iUp > WALKWAY_RAILING))
	{
		return FK_Air;
	}
	if (iUp == 0)
	{
		return FK_CatwalkGrating;
	}
	return (((iOver == 1) || (iOver == PATTERN_SIZE - 1)) && ((iAlong == 0) || (iUp == WALKWAY_RAILING))) ? FK_Railing : FK_Air;
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell of a walkway, at the height it is there, in whichever levels
// that comes to.  Returns whether there was room for it.
//
//////////////////////////////////////////////////////////////////////////
static bool PutWalkwayCell(CCityGrid* pcGrid, const SRoomCrossing* psCrossing, SInt32Vec2 sCell, int32 iFloor)
{
	SFinePattern	asPatterns[WALKWAY_LEVELS];
	bool			abAny[WALKWAY_LEVELS];
	uint16			uiKind;
	bool			bAlongX;
	int32			iFirst;		//Of the levels.
	int32			iUnder;		//The bottom of the grating over the column's.
	int32			iAt;
	int32			x;
	int32			y;
	int32			i;

	for (i = 0; i < WALKWAY_LEVELS; i++)
	{
		ClearPattern(&asPatterns[i]);
		abAny[i] = false;
	}
	bAlongX = GetSideStep((ECitySide)psCrossing->uiSide).x != 0;
	iUnder = iFloor - 1 - pcGrid->GetBase(sCell.x, sCell.y);
	iFirst = (iUnder >> PATTERN_SHIFT) - 1;
	for (y = 0; y < PATTERN_SIZE; y++)
	{
		for (x = 0; x < PATTERN_SIZE; x++)
		{
			iAt = iUnder - GetRiseUnder(pcGrid->GetSlope(sCell.x, sCell.y), SInt32Vec2(x, y), SInt32Vec2(1, 1)) - iFirst * PATTERN_SIZE;
			for (i = 0; i <= WALKWAY_RAILING; i++)
			{
				uiKind = GetWalkwayKind(bAlongX ? x : y, bAlongX ? y : x, i);
				if (uiKind != FK_Air)
				{
					asPatterns[(iAt + i) >> PATTERN_SHIFT].auiKinds[GetFineIndex(x, y, (iAt + i) & (PATTERN_SIZE - 1))] = uiKind;
					abAny[(iAt + i) >> PATTERN_SHIFT] = true;
				}
			}
		}
	}
	for (i = 0; i < WALKWAY_LEVELS; i++)
	{
		if (abAny[i] && (pcGrid->GetPattern(sCell.x, sCell.y, iFirst + i).uiPattern != PATTERN_AIR))
		{
			return false;
		}
	}
	for (i = 0; i < WALKWAY_LEVELS; i++)
	{
		if (abAny[i])
		{
			pcGrid->SetPattern(sCell.x, sCell.y, iFirst + i, pcGrid->GetPatterns()->Add(&asPatterns[i]));
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell of a bridge, as if it were one of its building's: a storey
// with walls along its sides, and a flat roof.  Returns whether there was
// room for it.
//
//////////////////////////////////////////////////////////////////////////
static bool PutBridgeCell(CCityGrid* pcGrid, CBuildingBuilder* pcBuildings, const SRoomCrossing* psCrossing, SInt32Vec2 sCell)
{
	SBuildingFeatures	sFeatures;
	SBuildingFeatures	sEnd;
	SFinePattern		sPattern;
	STurnedPattern		sMade;
	SInt32Vec2			sBeside;
	uint8				uiBandEnds;
	int32				iFirst;		//Of the levels.
	int32				iSide;
	int32				i;

	iFirst = pcGrid->GetStoreyLevel(sCell.x, sCell.y, psCrossing->uiStorey);
	if (pcGrid->GetLevels(sCell.x, sCell.y) > iFirst)
	{
		return false;
	}
	pcBuildings->GetFeatures(psCrossing->asEnds[0].x, psCrossing->asEnds[0].y, psCrossing->uiStorey * LEVELS_IN_STOREY, &sEnd);
	uiBandEnds = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)GetSideAfter(iSide));
		for (i = 0; i < 2; i++)
		{
			uiBandEnds |= ((sBeside.x == psCrossing->asEnds[i].x) && (sBeside.y == psCrossing->asEnds[i].y)) ? (1 << iSide) : 0;
		}
	}
	for (i = 0; i <= LEVELS_IN_STOREY; i++)
	{
		memset(&sFeatures, 0, sizeof(SBuildingFeatures));
		sFeatures.uiPart = (i < LEVELS_IN_STOREY) ? BP_Storey : BP_Roof;
		sFeatures.uiStyle = sEnd.uiStyle;
		sFeatures.uiUpper = (uint8)((i == 1) ? 1 : 0);
		sFeatures.uiWalls = (uint8)((i < LEVELS_IN_STOREY) ? (1 << GetSideAfter(psCrossing->uiSide)) | (1 << GetSideBefore(psCrossing->uiSide)) : 0);
		sFeatures.uiOpening = WO_Window;
		sFeatures.uiFront = (uint8)((i < LEVELS_IN_STOREY) ? WF_Lit : 0);
		sFeatures.uiFloor = IL_Tread;
		sFeatures.uiBandEnds = uiBandEnds;
		MakeBuildingPattern(&sFeatures, &sPattern);
		sMade = pcGrid->GetPatterns()->Add(&sPattern);
		sMade.uiLook = pcBuildings->GetPlan()->GetUnit(psCrossing->asEnds[0].x, psCrossing->asEnds[0].y)->uiLook;
		pcGrid->SetPattern(sCell.x, sCell.y, iFirst + i, sMade);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The walkways and bridges themselves, once the ground has its heights and
// before anything else is hung in the way.  They're patterns, as rooms
// are, so that they're cut and looked down into with the storey they're
// on.  Returns how many of their parts there wasn't room for.
//
//////////////////////////////////////////////////////////////////////////
size PutCrossings(CCityGrid* pcGrid, CCityRooms* pcRooms, CBuildingBuilder* pcBuildings)
{
	SRoomCrossing*	psCrossing;
	SInt32Vec2		sCell;
	size			uiBlocked;
	size			ui;
	int32			i;
	bool			bPut;

	uiBlocked = 0;
	for (ui = 0; ui < pcRooms->NumCrossings(); ui++)
	{
		psCrossing = pcRooms->GetCrossing(ui);
		for (i = 1; i < GetCrossingWidth(psCrossing); i++)
		{
			sCell = GetCrossingCell(psCrossing, i);
			bPut = (psCrossing->uiKind == CX_Bridge) ? PutBridgeCell(pcGrid, pcBuildings, psCrossing, sCell) : PutWalkwayCell(pcGrid, psCrossing, sCell, GetCrossingFloor(pcGrid, psCrossing, i));
			uiBlocked += bPut ? 0 : 1;
		}
	}
	return uiBlocked;
}

