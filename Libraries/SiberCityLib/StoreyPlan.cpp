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
#include "StoreyPlan.h"


#define REACH_FLATS			6		//Game cells a flat may be deep, a house's room, and a room of pods or bunks.
#define REACH_HOUSE			5
#define REACH_BEDS			4
#define REACH_OFFICES		5
#define REACH_BY_STAIR		3		//How deep the small rooms are where there's one big one.
#define REACH_SHOPS			7
#define REACH_CELLS			3		//A prison's, on the storeys that are all cells: each is small, and has a side on a corridor.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStoreyPlan::Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan, CCityRooms* pcRooms)
{
	mpcLayout = pcLayout;
	mpcPlan = pcPlan;
	mpcRooms = pcRooms;
	muiLot = 0;
	mpsLot = NULL;
	mpsBuilding = NULL;
	meDistrict = CD_Max;
	mpsUnit = NULL;
	miUnit = 0;
	miStorey = 0;
	mePlan = SP_Open;
	masRooms.Init();
	memset(mauiCells, 0, sizeof(mauiCells));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStoreyPlan::Kill(void)
{
	masRooms.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::IsHouse(void) { return mePlan == SP_House; }


//////////////////////////////////////////////////////////////////////////
//
// A storey with firms on it, or that has had.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::IsOffices(void) { return mePlan >= SP_OfficeGround; }


//////////////////////////////////////////////////////////////////////////
//
// One big room round the stair, that no corridors go through.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::IsWideOpen(void) { return mePlan >= SP_OpenOffice; }


//////////////////////////////////////////////////////////////////////////
//
// How many game cells from a way its rooms may go back.
//
//////////////////////////////////////////////////////////////////////////
int32 CStoreyPlan::GetReach(void)
{
	if (mePlan == SP_Prison)
	{
		return REACH_CELLS;
	}
	if (IsOffices())
	{
		return IsWideOpen() ? REACH_BY_STAIR : REACH_OFFICES;
	}
	if (IsShops())
	{
		return REACH_SHOPS;
	}
	return IsHouse() ? REACH_HOUSE : (((mePlan == SP_Pods) || (mePlan == SP_Dormitory)) ? REACH_BEDS : REACH_FLATS);
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell of the storey, by its place in the lot.
//
//////////////////////////////////////////////////////////////////////////
uint16 CStoreyPlan::Get(int32 x, int32 y)
{
	if ((x < 0) || (y < 0) || (x >= mpsLot->cRect.GetWidth()) || (y >= mpsLot->cRect.GetHeight()))
	{
		return PC_Outside;
	}
	return mauiCells[y * PLAN_SIDE + x];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStoreyPlan::Set(int32 x, int32 y, uint16 uiCell)
{
	mauiCells[y * PLAN_SIDE + x] = uiCell;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL outside the lot.
//
//////////////////////////////////////////////////////////////////////////
SBuiltCell* CStoreyPlan::GetBuilt(int32 x, int32 y)
{
	if ((x < 0) || (y < 0) || (x >= mpsLot->cRect.GetWidth()) || (y >= mpsLot->cRect.GetHeight()))
	{
		return NULL;
	}
	return mpcPlan->GetCell(x + mpsLot->cRect.GetLeft(), y + mpsLot->cRect.GetTop());
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell of the city's by its place in the lot, and what's written of one
// in the lot, at the storey being planned.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CStoreyPlan::GetInLot(SInt32Vec2 sCell) { return SInt32Vec2(sCell.x - mpsLot->cRect.GetLeft(), sCell.y - mpsLot->cRect.GetTop()); }
SRoomCell* CStoreyPlan::GetRoomCell(int32 x, int32 y) { return mpcRooms->GetCell(x + mpsLot->cRect.GetLeft(), y + mpsLot->cRect.GetTop(), miStorey); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the unit being planned has that storey there.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::IsBuilt(int32 x, int32 y, int32 iStorey)
{
	SBuiltCell*	psCell;

	psCell = GetBuilt(x, y);
	return (psCell != NULL) && (psCell->uiUnit == miUnit) && (iStorey >= psCell->uiLow) && (iStorey < psCell->uiStoreys);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's of the lot with nothing at the ground.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::IsOpenGround(int32 x, int32 y)
{
	SBuiltCell*	psCell;

	psCell = GetBuilt(x, y);
	return (psCell != NULL) && ((psCell->uiStoreys == 0) || (psCell->uiLow > 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's outside the storey there is of the same lot and can be
// stood on: a lower part's roof, or open ground.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::IsRoof(int32 x, int32 y)
{
	SBuiltCell*	psCell;

	if (miStorey == 0)
	{
		return IsOpenGround(x, y);
	}
	psCell = GetBuilt(x, y);
	return (psCell != NULL) && (psCell->uiStoreys == miStorey) && (psCell->uiUnit == miUnit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStoreyPlan::Load(void)
{
	SInt32Vec2	sUp;
	SInt32Vec2	sStair;
	SInt32Vec2	sLift;
	int32		i;
	int32		x;
	int32		y;

	masRooms.ReInit();
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			Set(x, y, IsBuilt(x, y, miStorey) ? PC_Free : PC_Outside);
		}
	}
	if (mpsUnit->bCore)
	{
		sUp = GetSideStep(GetOppositeSide(mpsUnit->eStairSide));
		for (i = 0; i < mpsUnit->iStairs; i++)
		{
			sStair = GetInLot(GetStairFootOf(mpsUnit, i));
			Set(sStair.x, sStair.y, PC_Core);
			Set(sStair.x + sUp.x, sStair.y + sUp.y, PC_Core);
		}
		for (i = 0; i < mpsUnit->iLifts; i++)
		{
			sLift = GetInLot(mpsUnit->asLifts[i]);
			Set(sLift.x, sLift.y, PC_Core);
		}
		if (mpsUnit->bGlass)
		{
			sLift = GetInLot(mpsUnit->sGlass);
			Set(sLift.x, sLift.y, IsBuilt(sLift.x, sLift.y, miStorey) ? PC_Core : PC_Outside);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell the unit's front door is in the wall of, from the lot's
// north west.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CStoreyPlan::GetFrontDoor(void)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sPlace;

	sStep = GetSideStep(GetOppositeSide(mpsLot->eFront));
	sPlace = GetInLot(GetLotPlace(mpsLot, mpsUnit->iDoorAlong, 0));
	while (IsOpenGround(sPlace.x, sPlace.y))
	{
		sPlace.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::HasLobby(void) { return mpcPlan->HasLobby(muiLot, miUnit); }


//////////////////////////////////////////////////////////////////////////
//
// Changes a place that's one thing, and all of the same that joins it, to
// another.  Returns how many there were, and whether any was beside a way.
//
//////////////////////////////////////////////////////////////////////////
int32 CStoreyPlan::Flood(int32 x, int32 y, uint16 uiFrom, uint16 uiTo, bool* pbBesideWay)
{
	int32		aiNext[PLAN_SIDE * PLAN_SIDE];
	SInt32Vec2	sStep;
	int32		iNext;
	int32		iLast;
	int32		iSide;
	bool		bWay;

	aiNext[0] = y * PLAN_SIDE + x;
	Set(x, y, uiTo);
	iLast = 1;
	bWay = false;
	for (iNext = 0; iNext < iLast; iNext++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			x = aiNext[iNext] % PLAN_SIDE + sStep.x;
			y = aiNext[iNext] / PLAN_SIDE + sStep.y;
			bWay = bWay || (Get(x, y) == PC_Way);
			if (Get(x, y) == uiFrom)
			{
				Set(x, y, uiTo);
				aiNext[iLast] = y * PLAN_SIDE + x;
				iLast++;
			}
		}
	}
	if (pbBesideWay != NULL)
	{
		*pbBesideWay = bWay;
	}
	return iLast;
}


//////////////////////////////////////////////////////////////////////////
//
// The next to cut rooms from: one beside the ways, or if there's no more of
// those one that's beside the stair for some of it.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::FindNextStrip(SPlanStrip* psDest, int32 iLeast) { return FindStrip(psDest, iLeast, GetReach(), false) || FindStrip(psDest, iLeast, GetReach(), true); }


//////////////////////////////////////////////////////////////////////////
//
// The strip with the most in it, beside a way and nowhere shallower than
// iLeast.  Its depth is no more than iMost, or half of what's between it
// and a way on the other side.  With bCore the stair may be some of what
// it's beside.  One narrower than a flat is only of use if it's to be
// shallow or a house's.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::FindStrip(SPlanStrip* psDest, int32 iLeast, int32 iMost, bool bCore)
{
	SPlanStrip	sStrip;
	SInt32Vec2	sWay;
	int32		iSide;
	int32		iDepth;
	int32		iStart;
	int32		iRow;
	int32		iRows;
	int32		iLong;
	int32		iNarrowest;
	int32		i;
	uint16		uiFront;
	bool		bWay;

	psDest->iCells = 0;
	psDest->iLength = 0;
	iNarrowest = (IsHouse() || (iLeast < STRIP_LEAST)) ? 1 : FLAT_NARROWEST;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStrip.sBack = GetSideStep((ECitySide)iSide);
		sStrip.sAlong.Init((sStrip.sBack.x == 0) ? 1 : 0, (sStrip.sBack.x == 0) ? 0 : 1);
		iRows = (sStrip.sBack.x == 0) ? mpsLot->cRect.GetHeight() : mpsLot->cRect.GetWidth();
		iLong = (sStrip.sBack.x == 0) ? mpsLot->cRect.GetWidth() : mpsLot->cRect.GetHeight();
		for (iRow = 0; iRow < iRows; iRow++)
		{
			sStrip.iLength = 0;
			sStrip.iCells = 0;
			iStart = 0;
			bWay = false;
			for (i = 0; i <= iLong; i++)
			{
				sWay.Init(sStrip.sAlong.x * i + sStrip.sAlong.y * iRow, sStrip.sAlong.y * i + sStrip.sAlong.x * iRow);
				iDepth = 0;
				uiFront = Get(sWay.x, sWay.y);
				if ((uiFront == PC_Way) || (bCore && (uiFront == PC_Core)))
				{
					while ((iDepth < 2 * iMost) && (Get(sWay.x + sStrip.sBack.x * (iDepth + 1), sWay.y + sStrip.sBack.y * (iDepth + 1)) == PC_Free))
					{
						iDepth++;
					}
					iDepth = (Get(sWay.x + sStrip.sBack.x * (iDepth + 1), sWay.y + sStrip.sBack.y * (iDepth + 1)) == PC_Way) ? (iDepth + 1) / 2 : iDepth;
					iDepth = Lesser(iDepth, iMost);
				}
				if (iDepth >= iLeast)
				{
					if (sStrip.iLength == 0)
					{
						iStart = i;
						sStrip.bWayFirst = uiFront == PC_Way;
						sStrip.bCore = false;
						bWay = false;
					}
					bWay = bWay || (uiFront == PC_Way);
					sStrip.bCore = sStrip.bCore || (uiFront == PC_Core);
					sStrip.aiDepths[sStrip.iLength] = iDepth;
					sStrip.iLength++;
					sStrip.iCells += iDepth;
				}
				else if (sStrip.iLength > 0)
				{
					if (bWay && (sStrip.iLength >= iNarrowest) && (sStrip.iCells > psDest->iCells))
					{
						sStrip.sFirst.Init(sStrip.sAlong.x * iStart + sStrip.sAlong.y * iRow, sStrip.sAlong.y * iStart + sStrip.sAlong.x * iRow);
						*psDest = sStrip;
					}
					sStrip.iLength = 0;
					sStrip.iCells = 0;
				}
			}
		}
	}
	return psDest->iCells > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How wide a room that's to be iWide is, along a strip from iFrom: all the way to
// its end if what's left after it would be too narrow, or if some of it is
// beside the stair.
//
//////////////////////////////////////////////////////////////////////////
int32 CStoreyPlan::FitWidth(const SPlanStrip* psStrip, int32 iFrom, int32 iWide, int32 iNarrowest)
{
	int32	iLeft;

	iLeft = psStrip->iLength - iFrom;
	return ((iLeft - iWide < iNarrowest) || psStrip->bCore) ? iLeft : iWide;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's only one game cell left along the strip.  It goes to the rooms
// beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::LeaveNarrow(SPlanStrip* psStrip, int32 iFrom)
{
	if (psStrip->iLength - iFrom >= 2)
	{
		return false;
	}
	FillRoom(psStrip, iFrom, psStrip->iLength, 0, PLAN_SIDE, PLAN_LEFT_OVER);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A room over some of the strip, from one place along it to before
// another, and from one back from the way to before another.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyPlan::FillRoom(SPlanStrip* psStrip, int32 iFrom, int32 iTo, int32 iBack, int32 iBackTo, uint16 uiRoom)
{
	int32	i;
	int32	iIn;

	for (i = iFrom; i < iTo; i++)
	{
		for (iIn = iBack; iIn < Lesser(iBackTo, psStrip->aiDepths[i]); iIn++)
		{
			Set(psStrip->sFirst.x + psStrip->sAlong.x * i + psStrip->sBack.x * (iIn + 1), psStrip->sFirst.y + psStrip->sAlong.y * i + psStrip->sBack.y * (iIn + 1), uiRoom);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The most that some of the strip is deep.
//
//////////////////////////////////////////////////////////////////////////
int32 CStoreyPlan::GetDepth(SPlanStrip* psStrip, int32 iFrom, int32 iWide)
{
	int32	iDepth;
	int32	i;

	iDepth = 0;
	for (i = iFrom; i < Lesser(iFrom + iWide, psStrip->iLength); i++)
	{
		iDepth = Greater(iDepth, psStrip->aiDepths[i]);
	}
	return iDepth;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns what its game cells are.
//
//////////////////////////////////////////////////////////////////////////
uint16 CStoreyPlan::AddRoom(ERoomKind eKind, uint16 uiHome)
{
	SPlanRoom*	psRoom;

	psRoom = masRooms.Add();
	psRoom->uiKind = (uint8)eKind;
	psRoom->uiHome = uiHome;
	psRoom->bReached = false;
	return (uint16)(PC_Room + masRooms.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A room straight after another, so that a home's are still together.  Those after it are each one further on, and so are their
// game cells.  Returns what its own are to be: it has none yet.
//
//////////////////////////////////////////////////////////////////////////
uint16 CStoreyPlan::AddRoomAfter(uint16 uiCell, const SPlanRoom* psRoom)
{
	SPlanRoom	sRoom;
	uint16		uiEnd;
	int32		x;
	int32		y;

	uiEnd = (uint16)(PC_Room + masRooms.NumElements());
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			if ((Get(x, y) > uiCell) && (Get(x, y) < uiEnd))
			{
				Set(x, y, (uint16)(Get(x, y) + 1));
			}
		}
	}
	sRoom = *psRoom;
	masRooms.InsertAt(&sRoom, uiCell - PC_Room + 1);
	return (uint16)(uiCell + 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CStoreyPlan::AddHome(EHomeKind eKind, int32 iBeds)
{
	SCityHome	sHome;

	memset(&sHome, 0, sizeof(SCityHome));
	sHome.uiLot = (uint16)muiLot;
	sHome.uiKind = (uint8)eKind;
	sHome.uiBeds = (uint8)iBeds;
	sHome.uiStorey = (uint8)miStorey;
	sHome.uiFirstRoom = CITY_NONE;
	return mpcRooms->AddHome(&sHome);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the storey has one of the kind so far.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::HasRoom(ERoomKind eKind)
{
	size	ui;

	for (ui = 0; ui < masRooms.NumElements(); ui++)
	{
		if (masRooms.Get(ui)->uiKind == eKind)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CStoreyPlan::CountCells(uint16 uiCell)
{
	int32	iCells;
	int32	x;
	int32	y;

	iCells = 0;
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			iCells += (Get(x, y) == uiCell) ? 1 : 0;
		}
	}
	return iCells;
}


//////////////////////////////////////////////////////////////////////////
//
// A room that's in pieces, as the building's edge isn't straight, keeps the
// largest, and one that's too small for what it is goes.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyPlan::KeepTogether(void)
{
	SInt32Vec2	sBest;
	uint16		uiCell;
	uint8		uiKind;
	int32		iCells;
	int32		iMost;
	int32		x;
	int32		y;

	for (uiCell = PC_Room; uiCell < PC_Room + masRooms.NumElements(); uiCell++)
	{
		//Each part of it's marked and the largest, or the first of those, is put back.
		iMost = 0;
		sBest.Init(0, 0);
		for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
			{
				if (Get(x, y) == uiCell)
				{
					iCells = Flood(x, y, uiCell, PLAN_ONE);
					if (iCells > iMost)
					{
						iMost = iCells;
						sBest.Init(x, y);
					}
				}
			}
		}
		uiKind = masRooms.Get(uiCell - PC_Room)->uiKind;
		if (iMost >= (((uiKind == RK_Bedroom) || (uiKind == RK_Living)) ? 3 : 1))
		{
			Flood(sBest.x, sBest.y, PLAN_ONE, uiCell);
		}
		ChangeAll(PLAN_ONE, PC_Free);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To whatever room has the most beside it, a layer at a time, or to a way if
// there's no room.  A room of pods only gets what nothing else is beside.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyPlan::GiveLeftOver(void)
{
	uint16		auiGiven[PLAN_SIDE * PLAN_SIDE];
	SInt32Vec2	sStep;
	uint16		uiBeside;
	int32		iSide;
	int32		iOther;
	int32		iCount;
	int32		iBest;
	int32		x;
	int32		y;
	bool		bGiven;
	bool		bToPods;

	bToPods = false;
	for (;;)
	{
		bGiven = false;
		memset(auiGiven, 0, sizeof(auiGiven));
		for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
			{
				iBest = 0;
				for (iSide = 0; (iSide < CS_Max) && ((Get(x, y) == PC_Free) || (Get(x, y) == PLAN_LEFT_OVER)); iSide++)
				{
					sStep = GetSideStep((ECitySide)iSide);
					uiBeside = Get(x + sStep.x, y + sStep.y);
					if ((uiBeside != PC_Way) && ((uiBeside < PC_Room) || (uiBeside >= PC_Room + masRooms.NumElements()) || (!bToPods && (masRooms.Get(uiBeside - PC_Room)->uiKind == RK_Pods))))
					{
						continue;
					}
					iCount = (uiBeside == PC_Way) ? 1 : 2;
					for (iOther = 0; (iOther < CS_Max) && (uiBeside != PC_Way); iOther++)
					{
						sStep = GetSideStep((ECitySide)iOther);
						iCount += (Get(x + sStep.x, y + sStep.y) == uiBeside) ? 2 : 0;
					}
					if (iCount > iBest)
					{
						iBest = iCount;
						auiGiven[y * PLAN_SIDE + x] = uiBeside;
						bGiven = true;
					}
				}
			}
		}
		for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
			{
				if (auiGiven[y * PLAN_SIDE + x] != 0)
				{
					Set(x, y, auiGiven[y * PLAN_SIDE + x]);
				}
			}
		}
		if (!bGiven && bToPods)
		{
			return;
		}
		bToPods = !bGiven;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's being planned: a lot and what's built on it, one of the units of that, and one of the unit's storeys.
//
//////////////////////////////////////////////////////////////////////////
void CStoreyPlan::SetLot(size uiLot)
{
	muiLot = uiLot;
	mpsLot = mpcLayout->GetLots()->Get(uiLot);
	mpsBuilding = mpcPlan->GetBuilding(uiLot);
	meDistrict = mpcLayout->GetDistrictOf(mpsLot);
}
void CStoreyPlan::SetUnit(int32 iUnit)
{
	miUnit = iUnit;
	mpsUnit = &mpsBuilding->asUnits[iUnit];
}
void CStoreyPlan::Start(int32 iStorey, EStoreyPlan ePlan)
{
	miStorey = iStorey;
	mePlan = ePlan;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CStoreyPlan::GetLotNumber(void) { return muiLot; }
SLayoutLot* CStoreyPlan::GetLot(void) { return mpsLot; }
SLotBuilding* CStoreyPlan::GetBuilding(void) { return mpsBuilding; }
ECityDistrict CStoreyPlan::GetDistrict(void) { return meDistrict; }
int32 CStoreyPlan::GetUnitNumber(void) { return miUnit; }
SBuildingUnit* CStoreyPlan::GetUnit(void) { return mpsUnit; }
int32 CStoreyPlan::GetNumber(void) { return miStorey; }
EStoreyPlan CStoreyPlan::GetPlan(void) { return mePlan; }
CArrayTemplate<SPlanRoom>* CStoreyPlan::GetRooms(void) { return &masRooms; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::IsShops(void) { return (mePlan == SP_Shop) || (mePlan == SP_Arcade); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStoreyPlan::ChangeAll(uint16 uiFrom, uint16 uiTo)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			if (Get(x, y) == uiFrom)
			{
				Set(x, y, uiTo);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where things are made, kept and mended, and what the city runs itself.
//
//////////////////////////////////////////////////////////////////////////
bool CStoreyPlan::IsWorks(void)
{
	switch (mpsLot->eUse)
	{
	case LU_School:
	case LU_Clinic:
	case LU_Police:
	case LU_Prison:
	case LU_Factory:
	case LU_Warehouse:
	case LU_PowerStation:
	case LU_Arch:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells of the unit there are on a storey.
//
//////////////////////////////////////////////////////////////////////////
int32 CStoreyPlan::CountBuilt(int32 iStorey)
{
	int32	iCells;
	int32	x;
	int32	y;

	iCells = 0;
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			iCells += IsBuilt(x, y, iStorey) ? 1 : 0;
		}
	}
	return iCells;
}

