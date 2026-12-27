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
#include <stdlib.h>
#include "BuildingCrossings.h"
#include "CityChance.h"
#include "PropPlacer.h"


#define CROSSING_ENDS			2	//Game cells at the ends of an alley that nothing crosses,
#define CROSSING_STREET_ENDS	8	//and of a street.
#define CROSSING_CHANCE			80	//Of 100: how many of the places there could be one over an alley have it, and
#define CROSSING_STREET_CHANCE	40	//over a street.
#define CROSSING_APART			7	//The least between two over one alley, and
#define CROSSING_STREET_APART	24	//one street.
#define CROSSING_STEP			2	//Fine cells that a walkway goes up from one game cell of it to the next at most, and
#define CROSSING_BRIDGE_STEP	1	//a bridge.
#define CROSSING_STOREYS		3	//The highest storey that has any.


//////////////////////////////////////////////////////////////////////////
//
// All of them outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::Init(CCityLayout* pcLayout, CArrayTemplate<SBuiltCell>* pasCells, CArrayTemplate<SLotBuilding>* pasBuildings, CGroundMaker* pcGround, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpasCells = pasCells;
	mpasBuildings = pasBuildings;
	mpcGround = pcGround;
	mpcGrid = pcGrid;
	masPicked.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::Kill(void)
{
	masPicked.Kill();
	mpcGrid = NULL;
	mpcGround = NULL;
	mpasBuildings = NULL;
	mpasCells = NULL;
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
		PickOver(uiRoad);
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
// An alley has walkways and now and then a bridge that's closed in, and here and there a street has one of those.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingCrossings::PickOver(size uiRoad)
{
	SLayoutRoad*	psRoad;
	bool			bAlley;
	bool			bPicked;
	int32			iLength;
	int32			iAlong;
	int32			iEnds;
	int32			iChance;
	int32			iStorey;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	bAlley = psRoad->eKind == CG_Alley;
	if (!bAlley && (psRoad->eKind != CG_Street))
	{
		return;
	}
	iLength = GetLength(&psRoad->cRect, psRoad->bAlongX);
	iEnds = bAlley ? CROSSING_ENDS : CROSSING_STREET_ENDS;
	for (iAlong = iEnds; iAlong < iLength - iEnds; iAlong++)
	{
		iChance = GetChance((int32)uiRoad, iAlong, CH_Crossing);
		bPicked = false;
		for (iStorey = 1 + iChance % 2; (iStorey <= CROSSING_STOREYS) && !bPicked && (iChance < (bAlley ? CROSSING_CHANCE : CROSSING_STREET_CHANCE)); iStorey++)
		{
			bPicked = PickAt(psRoad, iAlong, iStorey, (uint16)((bAlley && (iChance % 10 != 0)) ? PR_Walkway : PR_CoveredBridge));
		}
		iAlong += bPicked ? (bAlley ? CROSSING_APART : CROSSING_STREET_APART) - 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If both sides of the road have a wall there that high, of buildings with stairs, it's no steeper than it's to be, and nothing
// in the road's as high as that.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingCrossings::PickAt(SLayoutRoad* psRoad, int32 iAlong, int32 iStorey, uint16 uiProp)
{
	SRoomCrossing	sCrossing;
	int32			iWide;

	iWide = GetBreadth(&psRoad->cRect, psRoad->bAlongX);
	sCrossing.asEnds[0] = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iAlong, -1);
	sCrossing.asEnds[1] = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iAlong, iWide);
	sCrossing.uiProp = uiProp;
	sCrossing.uiSide = (uint8)GetSideOver(psRoad->bAlongX, true);
	sCrossing.uiStorey = (uint8)iStorey;
	if (!IsEnd(sCrossing.asEnds[0], iStorey) || !IsEnd(sCrossing.asEnds[1], iStorey) ||
		(abs(GetGround(sCrossing.asEnds[0]) - GetGround(sCrossing.asEnds[1])) > ((uiProp == PR_Walkway) ? CROSSING_STEP : CROSSING_BRIDGE_STEP) * (iWide + 1)))
	{
		return false;
	}
	if (!IsOverAll(&sCrossing))
	{
		return false;
	}
	masPicked.Add(&sCrossing);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it goes over the lamps and the lights that stand on the pavements.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingCrossings::IsOverAll(const SRoomCrossing* psCrossing)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sStep;
	SCityProp*	psProp;
	size		uiProps;
	int32		iFloor;
	int32		i;

	iFloor = Lesser(GetGround(psCrossing->asEnds[0]), GetGround(psCrossing->asEnds[1])) + psCrossing->uiStorey * LEVELS_IN_STOREY * PATTERN_SIZE;
	sStep = GetSideStep((ECitySide)psCrossing->uiSide);
	for (i = 1; i < GetCrossingWidth(psCrossing); i++)
	{
		sCell.Init(psCrossing->asEnds[0].x + sStep.x * i, psCrossing->asEnds[0].y + sStep.y * i);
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
	psBuilding = mpasBuildings->Get(uiLot);
	psCell = mpasCells->Get(mpcLayout->GetCellIndex(sCell.x, sCell.y));
	return (psCell->uiLow <= iStorey) && (psCell->uiStoreys > iStorey) && (psBuilding->iUnits > 0) && psBuilding->asUnits[psCell->uiUnit].bCore &&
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
// Game cells from one end to the other, the second end counted.
//
//////////////////////////////////////////////////////////////////////////
int32 GetCrossingWidth(const SRoomCrossing* psCrossing)
{
	return psCrossing->asEnds[1].x - psCrossing->asEnds[0].x + psCrossing->asEnds[1].y - psCrossing->asEnds[0].y;
}


//////////////////////////////////////////////////////////////////////////
//
// The top of its floor in fine cells, that many game cells on from the first end, whose own is 0.  Between buildings
// that aren't as high as each other it goes up in steps.
//
//////////////////////////////////////////////////////////////////////////
int32 GetCrossingFloor(CCityGrid* pcGrid, const SRoomCrossing* psCrossing, int32 iAcross)
{
	int32	iFirst;
	int32	iUp;
	int32	iWide;

	iFirst = pcGrid->GetGroundHeight(psCrossing->asEnds[0].x, psCrossing->asEnds[0].y);
	iUp = pcGrid->GetGroundHeight(psCrossing->asEnds[1].x, psCrossing->asEnds[1].y) - iFirst;
	iWide = GetCrossingWidth(psCrossing);
	iFirst += (iUp >= 0) ? (iUp * iAcross * 2 + iWide) / (iWide * 2) : -((-iUp * iAcross * 2 + iWide) / (iWide * 2));
	return iFirst + psCrossing->uiStorey * LEVELS_IN_STOREY * PATTERN_SIZE + PROP_FOOT;
}


//////////////////////////////////////////////////////////////////////////
//
// The walkways and bridges themselves, once the ground has its heights and before anything else is hung in the way.
// Returns how many of their parts there wasn't room for.
//
//////////////////////////////////////////////////////////////////////////
size PutCrossings(CCityGrid* pcGrid, CCityRooms* pcRooms)
{
	CPropPlacer		cPlacer;
	SRoomCrossing*	psCrossing;
	SInt32Vec2		sPlace;
	SInt32Vec2		sStep;
	size			uiBlocked;
	size			ui;
	int32			iHeight;
	int32			i;

	uiBlocked = 0;
	cPlacer.Init(pcGrid);
	for (ui = 0; ui < pcRooms->NumCrossings(); ui++)
	{
		psCrossing = pcRooms->GetCrossing(ui);
		sStep = GetSideStep((ECitySide)psCrossing->uiSide);
		for (i = 1; i < GetCrossingWidth(psCrossing); i++)
		{
			//A walkway's floor is all there is under anyone's feet.  A bridge is closed in, and its floor is inside it.
			sPlace.Init(psCrossing->asEnds[0].x + sStep.x * i, psCrossing->asEnds[0].y + sStep.y * i);
			iHeight = GetCrossingFloor(pcGrid, psCrossing, i) - ((psCrossing->uiProp == PR_Walkway) ? 1 : PROP_FOOT);
			uiBlocked += cPlacer.Put(sPlace.x, sPlace.y, iHeight, psCrossing->uiProp, (uint8)((sStep.x == 0) ? CS_East : CS_North)) ? 0 : 1;
		}
	}
	cPlacer.Kill();
	return uiBlocked;
}

