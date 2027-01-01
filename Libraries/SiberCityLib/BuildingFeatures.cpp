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
#include "BuildingPlan.h"
#include "BuildingFeatures.h"
#include "CityChance.h"
#include "LotPlans.h"
#include "OpenGround.h"
#include "ParkingPlaces.h"
#include "TableRows.h"


#define SHACK_STEEP_MOST	3		//Game cells across a shack, the way its roof goes down, before that's less steep.
#define SHACK_WINDOWS		55		//In how many of 100 game cells a shack has a window.
#define DOUBLE_DOOR_STOREYS	4	//A block of flats as high as this has a double door,
#define DOUBLE_DOOR_WIDE	5	//and a shop with no shop window as many game cells across.


#define BEACON_STOREYS	12
#define PITCHED_STOREYS	4									//The most a building with a roof that isn't flat has.
#define CAR_PARK_BAY	2									//as long.
#define CAR_PARK_BACKS	1									//Between the backs of two rows, to walk along.
#define CAR_PARK_SECOND	(CAR_PARK_LANE + CAR_PARK_BAY + CAR_PARK_BACKS)	//Where the second row begins, from the front of its lane.
#define CAR_PARK_ROWS	(CAR_PARK_SECOND + CAR_PARK_BAY)
#define ODD_EACH		14									//Of 100 units, how many have each of the odd pieces of wall there may be,
#define BOTTOM_EACH		15									//and of those along the bottom.  The rest have none.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFeatures::Init(CBuildingPlan* pcPlan, CCityLayout* pcLayout, CCityRooms* pcRooms)
{
	mpcPlan = pcPlan;
	mpcLayout = pcLayout;
	mpcRooms = pcRooms;
	mpcOpen = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFeatures::SetOpenGround(COpenGround* pcOpen) { mpcOpen = pcOpen; }


//////////////////////////////////////////////////////////////////////////
//
// False where there's only air, or no lot.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFeatures::Get(int32 x, int32 y, int32 iLevel, SBuildingFeatures* psDest)
{
	int32	iStoreys;

	memset(psDest, 0, sizeof(SBuildingFeatures));
	if ((mpcLayout->GetLotAt(x, y) == NULL) || (iLevel >= mpcPlan->GetLevels(x, y)))
	{
		return false;
	}

	iStoreys = mpcPlan->GetStoreys(x, y);
	if ((iLevel == 0) && !mpcPlan->IsBuilt(x, y, 0))
	{
		GetYard(x, y, psDest);
		return true;
	}
	if (iLevel < mpcPlan->GetCell(x, y)->uiLow * LEVELS_IN_STOREY)
	{
		psDest->uiPart = BP_Post;
		return mpcPlan->IsPost(x, y);
	}

	psDest->uiStyle = mpcPlan->GetStyle(x, y, Lesser(iLevel / LEVELS_IN_STOREY, iStoreys - 1));
	if (iLevel == iStoreys * LEVELS_IN_STOREY)
	{
		GetRoof(x, y, psDest);
		return true;
	}
	psDest->uiUpper = (uint8)(iLevel % LEVELS_IN_STOREY);
	if (!GetCore(x, y, iLevel / LEVELS_IN_STOREY, psDest))
	{
		GetStorey(x, y, iLevel / LEVELS_IN_STOREY, psDest);
	}
	else
	{
		GetRoom(x, y, iLevel / LEVELS_IN_STOREY, psDest);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A wall is where the next cell isn't the same building's, and it's blank
// where another building is against it this high up.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFeatures::GetStorey(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest)
{
	SLotBuilding*	psBuilding;
	SLayoutLot*		psLot;
	SInt32Vec2		sBeside;
	int32			iSide;
	int32			iMask;
	int32			iAlong;
	int32			iBack;
	bool			bRooms;

	psLot = mpcLayout->GetLotAt(x, y);
	psBuilding = mpcPlan->GetBuildingAt(x, y);
	psDest->uiPart = BP_Storey;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iMask = 1 << iSide;
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		if (!mpcPlan->IsBuilt(sBeside.x, sBeside.y, iStorey))
		{
			psDest->uiWalls |= iMask;
		}
		else if (!mpcPlan->IsSameUnit(x, y, sBeside.x, sBeside.y))
		{
			psDest->uiWalls |= iMask;
			psDest->uiBlank |= iMask;
		}
	}

	iMask = 1 << psLot->eFront;
	if ((iStorey == 0) && ((psDest->uiWalls & iMask) != 0) && ((psDest->uiBlank & iMask) == 0) && mpcPlan->IsAtFront(x, y))
	{
		GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
		if (IsDoorAlong(mpcPlan->GetUnit(x, y), iAlong) && (psBuilding->eKind != BK_Shanty))
		{
			psDest->uiOpening = (uint8)(HasDoubleDoor(x, y) ? WO_DoubleDoor : (HasGlassDoor(x, y) ? WO_GlassDoor : WO_Door));
		}
		else if (((psBuilding->eOpening != WO_Shutter) || mpcPlan->IsWay(x, y)) && !IsShackStyle(psDest->uiStyle))
		{
			psDest->uiOpening = (uint8)psBuilding->eOpening;
		}
		if ((psDest->uiOpening == WO_Shop) && (mpcPlan->GetDrop(x, y, psLot->eFront) < -DOOR_STEP_HEIGHT))
		{
			psDest->uiOpening = WO_Window;	//The pavement is part of the way up it.
		}
		psDest->uiSide = (psDest->uiOpening != WO_Window) ? (uint8)psLot->eFront : 0;
	}
	if ((iStorey == 0) && (psDest->uiOpening == WO_Window))
	{
		GetBackOpening(x, y, psDest);
	}

	bRooms = GetRoom(x, y, iStorey, psDest);
	if (psDest->uiWalls != psDest->uiBlank)
	{
		if (bRooms)
		{
			psDest->uiFront = GetRoomFront(x, y, iStorey, psDest->uiWalls & ~psDest->uiBlank);
		}
		else if (psDest->uiOpening == WO_Shop)
		{
			psDest->uiFront = (GetChance(x, y, CH_Front + iStorey) < 50) ? WF_Lit : WF_Dark;	//Half a street's shops are open.
		}
		else
		{
			psDest->uiFront = GetWallFront(x, y, iStorey);
		}
	}
	else if (!bRooms && (psDest->uiWalls == 0))
	{
		psDest->uiThing = GetIndoorThing(x, y, iStorey);
	}
	psDest->uiFront = GetLaidFront(x, y, iStorey, psDest);
	if (psDest->uiOpening == WO_DoubleDoor)
	{
		psDest->uiFront = (uint8)(((psLot->eUse == LU_Police) || (psLot->eUse == LU_DataHall) || (psLot->eUse == LU_PowerStation) || (((1 << psLot->eFront) & SEEN_SIDES) == 0)) ? WF_Dark : WF_Lit);		//Steel, or glass.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a building's way in at the front is a double door: where many go in and out, and a shop's that has shop windows or is wide.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFeatures::HasDoubleDoor(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sAlong;
	int32		iDrop;
	int32		iWide;
	int32		iBy;
	int32		i;

	psLot = mpcLayout->GetLotAt(x, y);
	iDrop = mpcPlan->GetDrop(x, y, psLot->eFront);
	if (Absolute(iDrop) > DOOR_STEP_HEIGHT)
	{
		return false;	//Steps are as wide as a single one.
	}
	switch (psLot->eUse)
	{
	case LU_Offices:
	case LU_DataHall:
	case LU_Hotel:
	case LU_School:
	case LU_Clinic:
	case LU_Police:
	case LU_PowerStation:
		return true;
	case LU_Apartments:
		return mpcPlan->GetUnit(x, y)->iStoreys >= DOUBLE_DOOR_STOREYS;
	case LU_Shops:
		if (mpcPlan->GetBuildingAt(x, y)->eOpening == WO_Shop)
		{
			return true;
		}
		sAlong = GetSideAlong(psLot->eFront);
		iWide = 1;
		for (iBy = -1; iBy <= 1; iBy += 2)
		{
			for (i = 1; (i < DOUBLE_DOOR_WIDE) && mpcPlan->IsBuilt(x + sAlong.x * i * iBy, y + sAlong.y * i * iBy, 0) && mpcPlan->IsSameUnit(x, y, x + sAlong.x * i * iBy, y + sAlong.y * i * iBy); i++)
			{
				iWide++;
			}
		}
		return iWide >= DOUBLE_DOOR_WIDE;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a single door at the front is of glass: a shop's that has shop windows and steps up to it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFeatures::HasGlassDoor(int32 x, int32 y)
{
	SLayoutLot*	psLot;

	psLot = mpcLayout->GetLotAt(x, y);
	return (psLot->eUse == LU_Shops) && (mpcPlan->GetBuildingAt(x, y)->eOpening == WO_Shop) && (((1 << psLot->eFront) & SEEN_SIDES) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The sides with a door that's between a vault and somewhere else, whichever of them this is.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingFeatures::GetVaultDoors(int32 x, int32 y, int32 iStorey, SRoomCell* psCell)
{
	SRoomCell*	psNext;
	SInt32Vec2	sStep;
	int32		iSide;
	uint8		uiSides;
	bool		bVault;

	uiSides = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psCell->uiDoors & (1 << (iSide + ROOM_DOOR_SHIFT))) != 0)
		{
			sStep = GetSideStep((ECitySide)iSide);
			psNext = mpcRooms->GetCell(x + sStep.x, y + sStep.y, iStorey);
			bVault = (mpcRooms->GetRoom(psCell->uiRoom)->uiKind == RK_Vault) || ((psNext != NULL) && (psNext->uiRoom != CITY_NONE) && (mpcRooms->GetRoom(psNext->uiRoom)->uiKind == RK_Vault));
			uiSides |= bVault ? (1 << iSide) : 0;
		}
	}
	return uiSides;
}


//////////////////////////////////////////////////////////////////////////
//
// The walls between rooms, the floor of this one and a door onto a roof.
// False if the storey isn't divided.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFeatures::GetRoom(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest)
{
	const SRoomKind*	psKind;
	SRoomCell*			psCell;
	bool				bBars;
	int32				iSide;

	psCell = (mpcRooms != NULL) ? mpcRooms->GetCell(x, y, iStorey) : NULL;
	if ((psCell == NULL) || (psCell->uiRoom == CITY_NONE))
	{
		return false;
	}
	psKind = &gasRoomKinds[mpcRooms->GetRoom(psCell->uiRoom)->uiKind];
	psDest->uiInside = (uint8)(psCell->uiWalls | ((psCell->uiDoors & ROOM_WAYS_MASK) << BUILDING_WAY_SHIFT));
	psDest->uiInsideDoor = (uint8)((psCell->uiDoors >> ROOM_DOOR_SHIFT) | (GetVaultDoors(x, y, iStorey, psCell) << BUILDING_VAULT_SHIFT));
	psDest->uiFinish = (psCell->uiWalls != 0) ? psKind->uiFinish : (uint8)0;
	psDest->uiBars = GetBars(x, y, iStorey, psCell);
	if (HasWallCorner(x, y, iStorey, psCell, &bBars))
	{
		psDest->uiInside |= BUILDING_CORNER;
		psDest->uiFinish = psKind->uiFinish;
		psDest->uiBars |= bBars ? BUILDING_CORNER : 0;
	}
	psDest->uiFloor = (psDest->uiPart == BP_Storey) ? ((psDest->uiUpper == 0) ? psKind->uiFloor : (uint8)0) : psDest->uiFloor;	//A stair's is what's round it.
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
uint8 CBuildingFeatures::GetBars(int32 x, int32 y, int32 iStorey, SRoomCell* psCell)
{
	SRoomCell*	psBeside;
	SInt32Vec2	sBeside;
	uint8		uiHere;
	uint8		uiThere;
	uint8		uiBars;
	int32		iSide;

	uiBars = 0;
	uiHere = mpcRooms->GetRoom(psCell->uiRoom)->uiKind;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		psBeside = ((psCell->uiWalls & (1 << iSide)) != 0) ? mpcRooms->GetCell(sBeside.x, sBeside.y, iStorey) : NULL;
		uiThere = ((psBeside != NULL) && (psBeside->uiRoom != CITY_NONE)) ? mpcRooms->GetRoom(psBeside->uiRoom)->uiKind : (uint8)RK_None;
		if ((IsCellKind(uiHere) && IsWatchedFrom(uiThere)) || (IsCellKind(uiThere) && IsWatchedFrom(uiHere)))
		{
			uiBars |= (uint8)(1 << iSide);
		}
	}
	return uiBars;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the west wall of the game cell to its north and the north wall of the one to its west meet at its corner, and it has neither
// itself: the fine cell that they'd meet in is its own.  It's of bars if they both are.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFeatures::HasWallCorner(int32 x, int32 y, int32 iStorey, SRoomCell* psCell, bool* pbBars)
{
	SRoomCell*	psNorth;
	SRoomCell*	psWest;

	*pbBars = false;
	psNorth = mpcRooms->GetCell(x, y - 1, iStorey);
	psWest = mpcRooms->GetCell(x - 1, y, iStorey);
	if ((psCell->uiWalls != 0) || (psNorth == NULL) || (psWest == NULL) || (psNorth->uiRoom == CITY_NONE) || (psWest->uiRoom == CITY_NONE) ||
		((psNorth->uiWalls & (1 << CS_West)) == 0) || ((psWest->uiWalls & (1 << CS_North)) == 0))
	{
		return false;
	}
	*pbBars = ((GetBars(x, y - 1, iStorey, psNorth) & (1 << CS_West)) != 0) && ((GetBars(x - 1, y, iStorey, psWest) & (1 << CS_North)) != 0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// One goes up the whole of a wall, whatever's behind each storey of it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFeatures::HasWallPipe(int32 x, int32 y) { return GetChance(x, y, CH_BlankFront) < 9; }


//////////////////////////////////////////////////////////////////////////
//
// All of a room's windows are lit or not.  A bathroom has a fan here and
// there, and the night's outside those that are only seen from inside.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingFeatures::GetRoomFront(int32 x, int32 y, int32 iStorey, uint8 uiWalls)
{
	uint16	uiRoom;
	int32	iChance;

	if ((uiWalls & SEEN_SIDES) == 0)
	{
		return WF_Dark;
	}
	if (HasWallPipe(x, y))
	{
		return WF_Pipe;
	}
	uiRoom = mpcRooms->GetCell(x, y, iStorey)->uiRoom;
	if (!gasRoomKinds[mpcRooms->GetRoom(uiRoom)->uiKind].bWindows)
	{
		return (GetChance(x, y, CH_Front + iStorey) < 40) ? WF_Fan : WF_Dark;
	}
	iChance = GetChance(uiRoom, iStorey, CH_RoomFront);
	return (iChance < 25) ? WF_Lit : ((iChance < 42) ? WF_Blind : WF_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
// What a ground storey has on a side that isn't its front: a shop's window
// all along an arcade or a market's way through, and one door on each alley
// or yard.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFeatures::GetBackOpening(int32 x, int32 y, SBuildingFeatures* psDest)
{
	SLayoutCell*	psNext;
	SLayoutLot*		psLot;
	SInt32Vec2		sBeside;
	int32			iSide;

	psLot = mpcLayout->GetLotAt(x, y);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		psNext = mpcLayout->GetCell(sBeside.x, sBeside.y);
		if ((iSide == psLot->eFront) || ((psDest->uiWalls & (1 << iSide)) == 0) || ((psDest->uiBlank & (1 << iSide)) != 0) || (psNext == NULL))
		{
			continue;
		}
		if (!IsShackStyle(psDest->uiStyle) && (((psNext->uiGround == CG_Alley) && mpcLayout->GetRoads()->Get(psNext->uiRoad)->bArcade) ||
			((mpcLayout->GetLotAt(sBeside.x, sBeside.y) == psLot) && (mpcPlan->GetBuilding(psNext->uiLot)->eKind == BK_MarketHall))))
		{
			if (mpcPlan->GetDrop(x, y, (ECitySide)iSide) < -DOOR_STEP_HEIGHT)
			{
				continue;
			}
			psDest->uiOpening = WO_Shop;
			psDest->uiSide = (uint8)iSide;
			return;
		}
		if ((mpcLayout->GetLotAt(sBeside.x, sBeside.y) != psLot) && mpcPlan->HasBackDoor(x, y, (ECitySide)iSide))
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
// up the whole of a wall.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingFeatures::GetWallFront(int32 x, int32 y, int32 iStorey)
{
	int32	iChance;

	if (HasWallPipe(x, y))
	{
		return WF_Pipe;
	}
	iChance = GetChance(x, y, CH_Front + iStorey);
	if (iChance < 10)
	{
		return WF_Fan;
	}
	if ((iChance < 85) && (GetChance(x / 3, y / 3, CH_FrontPatch + iStorey) < 45))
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
void CBuildingFeatures::GetWallLayout(int32 x, int32 y, SWallLayout* psDest)
{
	static const uint8	auiHomes[] = {WF_Tall, WF_Tall, WF_Cables, WF_Pipe, WF_Panel, WF_Vents};
	static const uint8	auiWorks[] = {WF_Vents, WF_Cables, WF_Pipe, WF_Vents, WF_Panel, WF_Hatch};
	static const uint8	auiOthers[] = {WF_Panel, WF_Vents, WF_Tall, WF_Cables, WF_Pipe, WF_Panel};
	static const uint8	auiTops[] = {WF_Dark, WF_Dark, WF_Vents, WF_Small, WF_Panel};
	static const uint8	auiBottoms[] = {WF_Dark, WF_Dark, WF_Small, WF_Vents, WF_Panel, WF_Small};
	static_assert((NUM_ROWS(auiWorks) == NUM_ROWS(auiHomes)) && (NUM_ROWS(auiOthers) == NUM_ROWS(auiHomes)), "One of them is picked by the same chance.");
	SLayoutLot*			psLot;
	EWindowShape		eShape;
	const uint8*		puiOdd;
	int32				iAt;
	int32				iUp;
	int32				iChance;

	psLot = mpcLayout->GetLotAt(x, y);
	iAt = psLot->cRect.GetLeft() * 8 + mpcPlan->GetCell(x, y)->uiUnit;
	iUp = psLot->cRect.GetTop();
	eShape = gasBuildingStyles[mpcPlan->GetCell(x, y)->uiStyle].eWindow;
	memset(psDest, 0, sizeof(SWallLayout));
	psDest->bWarm = GetChance(iAt, iUp, CH_WallWarm) < 40;
	psDest->bGarage = GetChance(iAt, iUp, CH_WallGarage) < 50;
	if (eShape == WS_Curtain)
	{
		return;
	}
	puiOdd = IsLivedIn(psLot->eUse) ? auiHomes : ((gasLotPlans[psLot->eUse].eFront == WO_Shutter) ? auiWorks : auiOthers);
	psDest->iBay = 3 + GetChance(iAt, iUp, CH_WallBay) % 4;
	psDest->iFirst = GetChance(iAt, iUp, CH_WallFirst) % psDest->iBay;
	iChance = GetChance(iAt, iUp, CH_WallOdd);
	psDest->uiOdd = (iChance < (int32)NUM_ROWS(auiHomes) * ODD_EACH) ? puiOdd[iChance / ODD_EACH] : (uint8)WF_Dark;
	psDest->uiTop = auiTops[GetChance(iAt, iUp, CH_WallTop) * (int32)NUM_ROWS(auiTops) / 100];
	iChance = GetChance(iAt, iUp, CH_WallBottom);
	psDest->uiBottom = (iChance < (int32)NUM_ROWS(auiBottoms) * BOTTOM_EACH) ? auiBottoms[iChance / BOTTOM_EACH] : (uint8)WF_Dark;
	iChance = GetChance(iAt, iUp, CH_WallWindow);
	psDest->uiWindow = (uint8)((iChance < 45) ? WF_Dark : ((iChance < 72) ? WF_Pair : ((iChance < 84) ? WF_Small : WF_Dark)));
	psDest->uiOther = (uint8)((GetChance(iAt, iUp, CH_WallOther) < 25) ? (uint8)((psDest->uiWindow == WF_Dark) ? WF_Pair : WF_Dark) : psDest->uiWindow);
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
// A shack has a small window in some of its walls, and only sheet in the others.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingFeatures::GetShackFront(int32 x, int32 y, int32 iStorey, bool bLit)
{
	if (GetChance(x, y, CH_ShackWindow + iStorey) >= SHACK_WINDOWS)
	{
		return WF_Panel;
	}
	return (uint8)(bLit ? WF_SmallLit : WF_Small);
}


//////////////////////////////////////////////////////////////////////////
//
// What a wall that can be seen shows, from what it would if every building's
// were laid out alike: its light, or a fan or a pipe there by chance.  What
// can't be seen is all dark, as it needs no patterns of its own.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingFeatures::GetLaidFront(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psFeatures)
{
	SWallLayout	sLayout;
	SLayoutLot*	psLot;
	uint8		uiSeen;
	uint8		uiPiece;
	int32		iColumn;
	int32		iChance;
	bool		bLit;

	if (IsShackStyle(psFeatures->uiStyle))
	{
		return GetShackFront(x, y, iStorey, IsLitFront(psFeatures->uiFront));
	}
	uiSeen = psFeatures->uiWalls & ~psFeatures->uiBlank & SEEN_SIDES;
	if (uiSeen == 0)
	{
		return WF_Dark;
	}
	if (mpcPlan->IsForStar(x, y, iStorey))
	{
		return WF_Panel;
	}
	bLit = IsLitFront(psFeatures->uiFront);
	GetWallLayout(x, y, &sLayout);
	if ((psFeatures->uiOpening == WO_Shop) || (psFeatures->uiOpening == WO_Shutter))
	{
		return (uint8)((psFeatures->uiOpening == WO_Shutter) ? (sLayout.bGarage ? WF_Garage : WF_Dark) : (bLit ? (sLayout.bWarm ? WF_Blind : WF_Lit) : WF_Dark));
	}
	if ((psFeatures->uiFront == WF_Fan) && !CanHaveFan(&gasBuildingStyles[psFeatures->uiStyle]))
	{
		return WF_Dark;
	}
	if ((psFeatures->uiFront == WF_Fan) || (psFeatures->uiFront == WF_Pipe) || (sLayout.iBay == 0))
	{
		return psFeatures->uiFront;
	}

	psLot = mpcLayout->GetLotAt(x, y);
	iColumn = (((uiSeen & (1 << CS_South)) != 0) ? x - psLot->cRect.GetLeft() : y - psLot->cRect.GetTop()) % sLayout.iBay;
	iChance = GetChance(x, y, CH_LaidHatch + iStorey);
	uiPiece = (((iColumn - sLayout.iFirst) & 1) != 0) ? sLayout.uiOther : sLayout.uiWindow;
	if ((iStorey == mpcPlan->GetStoreys(x, y) - 1) && (iStorey >= 2) && (sLayout.uiTop != WF_Dark))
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
	else if (!bLit && (iChance < 7))
	{
		uiPiece = (iChance < 3) ? WF_Hatch : WF_Boarded;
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
uint8 CBuildingFeatures::GetIndoorThing(int32 x, int32 y, int32 iStorey)
{
	SLayoutLot*	psLot;
	int32		iX;
	int32		iY;
	int32		iChance;

	psLot = mpcLayout->GetLotAt(x, y);
	iX = x - psLot->cRect.GetLeft();
	iY = y - psLot->cRect.GetTop();
	if (((iY & 1) == 0) || mpcPlan->IsNearCore(x, y))
	{
		return IT_None;
	}
	if (((iX & 3) == 3) && ((iY & 3) == 3))
	{
		return IT_Column;
	}
	iChance = GetChance(x, y, CH_IndoorThing + iStorey);
	return (iChance < 70) ? gasLotPlans[psLot->eUse].auiIndoor[(iChance < 45) ? 0 : 1] : (uint8)IT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// False if the cell isn't of a stair or a lift.  There's no flight up from
// the top storey, only the hole that the one below comes up in.  What's
// under the flight on the ground is the floor that's round it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFeatures::GetCore(int32 x, int32 y, int32 iStorey, SBuildingFeatures* psDest)
{
	SBuildingUnit*	psUnit;
	SRoomCell*		psBeside;
	SInt32Vec2		sStep;
	uint8			uiStyle;
	int32			iStair;
	bool			bHead;
	bool			bTop;

	psUnit = mpcPlan->GetUnit(x, y);
	if (!psUnit->bCore)
	{
		return false;
	}
	uiStyle = psDest->uiStyle;
	psDest->uiStyle = 0;
	psDest->uiBottom = (iStorey == 0) ? 1 : 0;
	bTop = iStorey == mpcPlan->GetStoreys(x, y) - 1;
	sStep = GetSideStep(GetOppositeSide(psUnit->eStairSide));
	iStair = FindStairAt(psUnit, x, y, &bHead);
	if (FindLiftAt(psUnit, x, y) != -1)
	{
		psDest->uiPart = BP_Lift;
		psDest->uiSide = (uint8)psUnit->eLiftSide;
		psDest->uiFront = (uint8)(IsGoodsUse(mpcLayout->GetLotAt(x, y)->eUse) ? LIFT_GOODS : 0);
	}
	else if (psUnit->bGlass && (x == psUnit->sGlass.x) && (y == psUnit->sGlass.y))
	{
		psDest->uiPart = BP_Lift;
		psDest->uiSide = (uint8)psUnit->eGlassSide;
		psDest->uiWalls = (uint8)((mpcPlan->IsBuilt(x + 1, y, iStorey) ? 0 : (1 << CS_East)) | (mpcPlan->IsBuilt(x, y + 1, iStorey) ? 0 : (1 << CS_South)));
	}
	else if ((iStair != -1) && !bHead)
	{
		psDest->uiPart = bTop ? BP_StairWell : BP_StairFoot;
		psDest->uiSide = (uint8)psUnit->eStairSide;
		psDest->uiThing = (uint8)GetStairKind(x, y);
	}
	else if (iStair != -1)
	{
		psDest->uiPart = bTop ? BP_StairTop : BP_StairHead;
		psDest->uiSide = (uint8)psUnit->eStairSide;
		psDest->uiThing = (uint8)GetStairKind(x, y);
		if ((iStorey == 0) && (psDest->uiUpper == 0))
		{
			psBeside = (mpcRooms != NULL) ? mpcRooms->GetCell(x + sStep.x, y + sStep.y, iStorey) : NULL;
			psDest->uiFloor = ((psBeside != NULL) && (psBeside->uiRoom != CITY_NONE)) ? gasRoomKinds[mpcRooms->GetRoom(psBeside->uiRoom)->uiKind].uiFloor : (uint8)IL_Style;
			psDest->uiStyle = (psDest->uiFloor == IL_Style) ? uiStyle : (uint8)0;
		}
	}
	else
	{
		psDest->uiStyle = uiStyle;
		psDest->uiBottom = 0;
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Steel where things are made, kept and sold and in the slum's stacks, and
// concrete where people live and work.
//
//////////////////////////////////////////////////////////////////////////
EStairKind CBuildingFeatures::GetStairKind(int32 x, int32 y)
{
	switch (mpcLayout->GetLotAt(x, y)->eUse)
	{
	case LU_Factory:
	case LU_Warehouse:
	case LU_PowerStation:
	case LU_DataHall:
	case LU_Prison:
	case LU_Shops:
	case LU_Stack:
		return SK_Steel;
	default:
		return SK_Concrete;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// RT_None for a flat one.  They're on low buildings, on as many of those of each use as gasLotPlans has it (iPitched).
//
//////////////////////////////////////////////////////////////////////////
ERoofThing CBuildingFeatures::GetPitchedRoof(int32 x, int32 y)
{
	SBuildingUnit*	psUnit;
	SLayoutLot*		psLot;
	int32			iLeft;
	int32			iTop;

	psLot = mpcLayout->GetLotAt(x, y);
	psUnit = mpcPlan->GetUnit(x, y);
	iLeft = psLot->cRect.GetLeft();
	iTop = psLot->cRect.GetTop();
	if (psUnit->bRoofHead || (psUnit->iStoreys > PITCHED_STOREYS) || (mpcPlan->GetStoreys(x, y) != psUnit->iStoreys) || (GetChance(iLeft, iTop, CH_PitchedRoof) >= gasLotPlans[psLot->eUse].iPitched))
	{
		return RT_None;
	}
	return (GetChance(iLeft, iTop, CH_GlassRoof) < gasLotPlans[psLot->eUse].iGlass) ? RT_Glass : RT_Sheet;
}


//////////////////////////////////////////////////////////////////////////
//
// All of a shack's goes down to one side of it, more often one that's seen, and across the shorter way if it's wide.  One that no room's been made of has
// each game cell to itself.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFeatures::GetShackRoof(int32 x, int32 y, int32 iStoreys, SBuildingFeatures* psDest)
{
	static const uint8	auiFalls[] = {CS_South, CS_East, CS_South, CS_East, CS_South, CS_East, CS_North, CS_West};
	SCityRoom*			psRoom;
	CInt32Rect			cShack;
	uint16				uiRoom;
	int32				iAcross;

	uiRoom = (mpcRooms != NULL) ? mpcRooms->GetRoomAt(x, y, iStoreys - 1) : CITY_NONE;
	cShack.Init(x, y, x + 1, y + 1);
	if (uiRoom != CITY_NONE)
	{
		psRoom = mpcRooms->GetRoom(uiRoom);
		cShack.Init(psRoom->uiX, psRoom->uiY, psRoom->uiX + psRoom->uiWidth, psRoom->uiY + psRoom->uiDepth);
	}
	psDest->uiSide = auiFalls[GetChance(cShack.GetLeft(), cShack.GetTop(), CH_ShackRoof) % NUM_ROWS(auiFalls)];
	iAcross = IsAlongX((ECitySide)psDest->uiSide) ? cShack.GetWidth() : cShack.GetHeight();
	if (iAcross > SHACK_STEEP_MOST)
	{
		if (Lesser(cShack.GetWidth(), cShack.GetHeight()) < iAcross)
		{
			psDest->uiSide = (uint8)GetSideAfter(psDest->uiSide);
			iAcross = Lesser(cShack.GetWidth(), cShack.GetHeight());
		}
	}
	psDest->uiThing = (uint8)((iAcross > SHACK_STEEP_MOST) ? RT_WideShack : RT_Shack);
	switch (psDest->uiSide)
	{
	case CS_North:	psDest->uiYard = (uint8)(y - cShack.GetTop());			break;
	case CS_East:	psDest->uiYard = (uint8)(cShack.GetRight() - 1 - x);	break;
	case CS_South:	psDest->uiYard = (uint8)(cShack.GetBottom() - 1 - y);	break;
	default:		psDest->uiYard = (uint8)(x - cShack.GetLeft());			break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A parapet is where the building goes no higher beyond the cell.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFeatures::GetRoof(int32 x, int32 y, SBuildingFeatures* psDest)
{
	SLayoutLot*		psLot;
	SLotBuilding*	psBuilding;
	SBuildingUnit*	psUnit;
	SInt32Vec2		sBeside;
	SInt32Vec2		sCorner;
	int32			iSide;
	int32			iStoreys;
	int32			iChance;
	int32			iAlong;
	int32			iBack;

	psLot = mpcLayout->GetLotAt(x, y);
	psBuilding = mpcPlan->GetBuildingAt(x, y);
	psUnit = mpcPlan->GetUnit(x, y);
	iStoreys = mpcPlan->GetStoreys(x, y);
	psDest->uiPart = BP_Roof;
	psDest->uiFront = ((iStoreys < psUnit->iStoreys - (psUnit->bRoofHead ? 1 : 0)) && ((psBuilding->eKind == BK_Block) || (psBuilding->eKind == BK_Terraces) || (psBuilding->eKind == BK_Court))) ? ROOF_TERRACE : 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		if (!mpcPlan->IsSameUnit(x, y, sBeside.x, sBeside.y) || (mpcPlan->GetStoreys(sBeside.x, sBeside.y) < iStoreys))
		{
			psDest->uiWalls |= 1 << iSide;
		}
	}

	if (IsShackStyle(psDest->uiStyle))
	{
		GetShackRoof(x, y, iStoreys, psDest);
		return;
	}
	if (psDest->uiStyle == BS_WorksPanels)
	{
		psDest->uiThing = (((x - psLot->cRect.GetLeft()) & 1) == 0) ? RT_SawLow : RT_SawHigh;
		for (iSide = 0; (iSide < CS_Max) && (psDest->uiThing == RT_SawHigh); iSide++)
		{
			sBeside = GetBeside(x, y, (ECitySide)iSide);
			if (iSide == CS_East)
			{
				continue;		//Its glass.
			}
			if (((psDest->uiWalls & (1 << iSide)) != 0) || (mpcPlan->GetStoreys(sBeside.x, sBeside.y) != iStoreys) || (mpcPlan->GetStyle(sBeside.x, sBeside.y, iStoreys - 1) != BS_WorksPanels))
			{
				psDest->uiBlank |= 1 << iSide;
			}
		}
		psDest->uiWalls = 0;
		return;
	}

	psDest->uiThing = (uint8)GetPitchedRoof(x, y);
	if (psDest->uiThing != RT_None)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sBeside = GetBeside(x, y, (ECitySide)iSide);
			sCorner = GetBeside(sBeside.x, sBeside.y, GetSideAfter(iSide));
			if (((psDest->uiWalls & ((1 << iSide) | (1 << GetSideAfter(iSide)))) == 0) && (mpcPlan->GetStoreys(sCorner.x, sCorner.y) < iStoreys))
			{
				psDest->uiInside |= 1 << iSide;
			}
		}
		return;
	}

	if (mpcPlan->IsBeforeRoofDoor(x, y, iStoreys))
	{
		return;		//Whoever comes out steps there.
	}
	iChance = GetChance(x, y, CH_RoofThing);
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	iAlong -= GetLotLength(psLot) / 2;
	if (psDest->uiFront != 0)
	{
		if ((psDest->uiWalls & SEEN_SIDES) != 0)
		{
			return;		//What stood here would be drawn over the wall in front of it.
		}
		psDest->uiThing = (iChance < 5) ? RT_AirConditioner : ((iChance < 10) ? RT_Vent : RT_None);
		return;
	}
	if ((psDest->uiWalls == 0) && (psLot->eUse != LU_Arch))	//The railway's over that.
	{
		if ((psLot->eUse == LU_Shops) && (psBuilding->eKind == BK_Block) && (iBack == 1) && (iAlong >= -2) && (iAlong < 2) && (GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_ShopHatch) < 50))
		{
			psDest->uiThing = RT_Billboard;
			psDest->uiSide = (uint8)psLot->eFront;
		}
		else if ((iStoreys >= BEACON_STOREYS) && psUnit->bCore && (x == GetStairCorner(psUnit).x) && (y == GetStairCorner(psUnit).y))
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
bool CBuildingFeatures::HasOpenThing(int32 x, int32 y)
{
	return (mpcOpen != NULL) && ((mpcOpen->GetCell(x, y)->uiThing != OT_None) || (mpcOpen->GetCell(x, y)->uiHeight != GROUND_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// The ground of a lot that isn't built on.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFeatures::GetYard(int32 x, int32 y, SBuildingFeatures* psDest)
{
	const SLotPlan*	psPlan;
	SLayoutLot*		psLot;
	int32			iChance;

	psLot = mpcLayout->GetLotAt(x, y);
	psPlan = &gasLotPlans[psLot->eUse];
	iChance = GetChance(x, y, CH_YardThing);
	psDest->uiPart = BP_Yard;
	psDest->uiYard = (uint8)psPlan->eYard;
	if ((mpcOpen != NULL) && (mpcOpen->GetCell(x, y)->uiYard != YARD_AS_LOT))
	{
		psDest->uiYard = mpcOpen->GetCell(x, y)->uiYard;
	}
	switch (psLot->eUse)
	{
	case LU_Vacant:
		psDest->uiThing = ((iChance >= 20) || HasOpenThing(x, y) || mpcPlan->IsWay(x, y) || mpcPlan->IsBeforeDoor(x, y)) ? (uint8)YT_None : ((iChance < 18) ? (uint8)YT_Weeds : (uint8)YT_Rubbish);
		return;
	case LU_Park:
		return;
	case LU_CarPark:
		GetCarPark(x, y, psDest);
		return;
	case LU_Yard:
		GetSharedYard(x, y, psDest);
		return;
	case LU_Canal:
	case LU_Slip:
	case LU_Prison:		//Nothing's left lying about in it, nor where its wall's to be.
		return;
	default:
		break;
	}

	psDest->uiWalls = GetFences(x, y);
	if (mpcPlan->IsPost(x, y))
	{
		psDest->uiYard = YK_Slab;
		psDest->uiThing = YT_Post;
		return;
	}
	if (mpcPlan->GetCell(x, y)->uiLow > 0)
	{
		psDest->uiYard = YK_Slab;
		psDest->uiThing = ((iChance < 4) && !mpcPlan->IsWay(x, y)) ? YT_Rubbish : (((iChance < 6) && !mpcPlan->IsWay(x, y)) ? YT_Drum : YT_None);
		return;
	}
	if (mpcPlan->IsWay(x, y))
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
// it are by its district.  People walk through it, so most is clear.  Where
// it's paved, weeds only come up in a few places that are broken.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFeatures::GetSharedYard(int32 x, int32 y, SBuildingFeatures* psDest)
{
	ECityDistrict	eDistrict;
	int32			iChance;

	eDistrict = mpcLayout->GetDistrictOf(mpcLayout->GetLotAt(x, y));
	iChance = GetChance(x, y, CH_SharedYardThing);
	switch (eDistrict)
	{
	case CD_DenseHousing:
	case CD_LightHousing:
		psDest->uiYard = (GetChance(mpcLayout->GetLotAt(x, y)->cRect.GetLeft(), mpcLayout->GetLotAt(x, y)->cRect.GetTop(), CH_SharedYardSlab) < 50) ? YK_Slab : YK_Earth;
		psDest->uiThing = (iChance < ((psDest->uiYard == YK_Slab) ? 3 : 9)) ? YT_Weeds : (((iChance >= 9) && (iChance < 11)) ? YT_Bench : ((iChance == 11) ? YT_Rubbish : YT_None));
		break;
	case CD_Slum:
		psDest->uiYard = YK_Earth;
		psDest->uiThing = (iChance < 5) ? YT_Weeds : ((iChance < 10) ? YT_Rubbish : ((iChance < 12) ? YT_Drum : YT_None));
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
	psDest->uiThing = (mpcPlan->IsBeforeDoor(x, y) || HasOpenThing(x, y)) ? (uint8)YT_None : psDest->uiThing;
	psDest->uiSide = (psDest->uiThing == YT_Bench) ? (uint8)(GetChance(x, y, CH_BenchTurn) & 3) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Back from the front, two cells of lane then two rows of bays, each two cells long with a cell to walk along between their backs, again
// and again.  The lanes meet at both ends.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFeatures::GetCarPark(int32 x, int32 y, SBuildingFeatures* psDest)
{
	SLayoutLot*	psLot;
	ECitySide	eBack;
	ECitySide	eAlong;
	int32		iAlong;
	int32		iBack;
	int32		iRow;
	int32		iAcross;

	psLot = mpcLayout->GetLotAt(x, y);
	eBack = GetOppositeSide(psLot->eFront);
	GetPlaceInLot(psLot, x, y, &iAlong, &iBack);
	//Past the second row there has to be another lane.
	iRow = iBack % CAR_PARK_ROWS;
	if ((iRow < CAR_PARK_LANE) || ((iRow >= CAR_PARK_LANE + CAR_PARK_BAY) && (iRow < CAR_PARK_SECOND)) || (iAlong < CAR_PARK_LANE) || (iAlong >= GetLotLength(psLot) - CAR_PARK_LANE) || (iBack - iRow + ((iRow < CAR_PARK_LANE + CAR_PARK_BAY) ? CAR_PARK_LANE + CAR_PARK_BAY : CAR_PARK_ROWS + CAR_PARK_LANE) > GetLotDepth(psLot)))
	{
		return;
	}

	//Two bays to three game cells, the second of them half in the third, and a line painted before it and after it.
	iAcross = (iAlong - CAR_PARK_LANE) % PARKING_BAY_CELLS;
	eAlong = IsAlongX(psLot->eFront) ? CS_South : CS_East;
	psDest->uiBlank = (uint8)((iAcross == 1) ? (1 << GetOppositeSide(eAlong)) : ((iAcross == 2) ? (1 << eAlong) : 0));
	if ((iAcross == 2) || ((iAcross == 1) && (iAlong + 1 >= GetLotLength(psLot) - CAR_PARK_LANE)))
	{
		psDest->uiThing = YT_BayLine;
	}
	else if ((iRow == CAR_PARK_LANE) || (iRow == CAR_PARK_ROWS - 1))
	{
		psDest->uiThing = YT_CarNose;
		psDest->uiSide = (uint8)((iRow == CAR_PARK_LANE) ? psLot->eFront : eBack);
	}
	else
	{
		psDest->uiThing = YT_CarTail;
		psDest->uiSide = (uint8)((iRow == CAR_PARK_SECOND) ? psLot->eFront : eBack);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the lot's edge, but not where a building stands against it, the
// way in is, or the next lot's fence already is.  The police drive out by the front.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBuildingFeatures::GetFences(int32 x, int32 y)
{
	SLayoutLot*	psLot;
	SLayoutLot*	psNext;
	SInt32Vec2	sBeside;
	int32		iSide;
	uint8		uiFences;

	psLot = mpcLayout->GetLotAt(x, y);
	if (!gasLotPlans[psLot->eUse].bFence)
	{
		return 0;
	}
	uiFences = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		psNext = mpcLayout->GetLotAt(sBeside.x, sBeside.y);
		if ((psNext == psLot) || (mpcPlan->GetStoreys(sBeside.x, sBeside.y) > 0) || ((iSide == psLot->eFront) && ((psLot->eUse == LU_Police) || mpcPlan->IsWay(x, y))))
		{
			continue;
		}
		if ((psNext != NULL) && gasLotPlans[psNext->eUse].bFence && IsSeenSide(iSide))
		{
			continue;
		}
		uiFences |= 1 << iSide;
	}
	return uiFences;
}
