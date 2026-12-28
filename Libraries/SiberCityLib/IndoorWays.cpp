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
#include "IndoorWays.h"


#define AVOIDED_FAR		4		//Fine cells, each way, that a way round something keeps clear of it.
#define STAIR_STOREYS	2	//More than this and the lift's taken, if there is one.
#define STOREY_FAR		20	//Fine cells: how far a flight is to walk,
#define ROUND_FAR		32	//and it is round to the next.
#define LIFT_FAR		24	//How far going in the lift counts as, with the wait for it,
#define LIFT_FAR_STOREY	3	//and each storey that it goes by.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::Init(void)
{
	mpcGrid = NULL;
	mpcRooms = NULL;
	mpcPaths = NULL;
	masDoors.Init();
	masRooms.Init();
	mauiCoreDoors.Init();
	mauiOnStairs.Init();
	masLine.Init();
	mauiRoomsLeft.Init();
	mauiCoresLeft.Init();
	mcPatterns.Init(NULL);
	masFloors.Init();
	muiUses = 0;
	muiNoWay = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::Kill(void)
{
	ForgetFloors();
	mauiCoresLeft.Kill();
	mauiRoomsLeft.Kill();
	masLine.Kill();
	mauiOnStairs.Kill();
	mauiCoreDoors.Kill();
	masRooms.Kill();
	masDoors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::ForgetFloors(void)
{
	size	ui;

	for (ui = 0; ui < masFloors.NumElements(); ui++)
	{
		masFloors.Get(ui)->cFloor.Kill();
	}
	masFloors.Kill();
	mcPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// All three outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths)
{
	SRoomWay	sNone;
	uint16		uiNobody;
	size		ui;

	Kill();
	Init();
	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mpcPaths = pcPaths;
	mcPatterns.Init(pcGrid->GetPatterns());
	masFloors.AddNum(INDOOR_ROWS * INDOOR_BESIDE);
	for (ui = 0; ui < masFloors.NumElements(); ui++)
	{
		masFloors.Get(ui)->cFloor.Init(pcGrid, pcRooms, &mcPatterns);
		masFloors.Get(ui)->uiUsed = 0;
	}
	sNone.uiCore = CITY_NONE;
	sNone.uiDoor = CITY_NONE;
	for (ui = 0; ui < pcRooms->NumRooms(); ui++)
	{
		masRooms.Add(&sNone);
	}
	for (ui = 0; ui < pcRooms->NumLots(); ui++)
	{
		if (pcRooms->IsDivided(ui))
		{
			MakeLot(ui);
		}
	}
	uiNobody = 0;
	for (ui = 0; ui < mauiCoreDoors.NumElements(); ui++)
	{
		mauiOnStairs.Add(&uiNobody);
	}
	for (ui = 0; ui < masRooms.NumElements(); ui++)
	{
		muiNoWay += ((masRooms.Get(ui)->uiDoor == CITY_NONE) && (pcRooms->GetRoom(ui)->uiKind != RK_Core) && (pcRooms->GetRoom(ui)->uiKind != RK_Store)) ? 1 : 0;	//A store may be shut up.
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndoorWays::NumDoors(void) const { return masDoors.NumElements(); }
SStreetDoor* CIndoorWays::GetDoor(size uiDoor) { return masDoors.Get(uiDoor); }
SRoomWay* CIndoorWays::GetRoomWay(size uiRoom) { return masRooms.Get(uiRoom); }
uint16 CIndoorWays::GetHomeOf(uint16 uiRoom) { return mpcRooms->GetRoom(uiRoom)->uiHome; }
size CIndoorWays::NumCores(void) const { return mauiCoreDoors.NumElements(); }
SRoomCore* CIndoorWays::GetCore(size uiCore) { return mpcRooms->GetCore(uiCore); }
size CIndoorWays::NumNoWay(void) const { return muiNoWay; }


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE if it's in none, or outdoors.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetRoomAt(SPlace sPlace)
{
	SRoomCell*	psCell;
	SInt32Vec2	sCell;

	sCell = GetPlaceCell(sPlace);
	psCell = mpcRooms->GetCell(sCell.x, sCell.y, GetPlaceStorey(sPlace));
	return (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The door to the street of whoever's somewhere, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetDoorOf(SPlace sPlace)
{
	uint16	uiRoom;

	uiRoom = GetRoomAt(sPlace);
	return (uiRoom != CITY_NONE) ? masRooms.Get(uiRoom)->uiDoor : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell of the street by a place's door, or the place's own if it's out there already.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CIndoorWays::GetStreetCell(SPlace sPlace)
{
	uint16	uiDoor;

	uiDoor = GetDoorOf(sPlace);
	return (uiDoor != CITY_NONE) ? GetDoor(uiDoor)->sOutside : GetPlaceCell(sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE on a street, or for whoever's inside somewhere that can't be gone into.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetLotOf(SPlace sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetPlaceCell(sPlace);
	return (GetPlaceStorey(sPlace) != CITY_PLACE_INSIDE) ? mpcRooms->GetLotAt(sCell.x, sCell.y) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::IsSameLot(SPlace sOne, SPlace sOther)
{
	uint16	uiLot;

	uiLot = GetLotOf(sOne);
	return (uiLot != CITY_NONE) && (uiLot == GetLotOf(sOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one can be got to from the other, on the ground at least, without going out into the street: a building's shops may
// each have a door of their own and none between them.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::IsSamePart(SPlace sOne, SPlace sOther)
{
	uint16	uiOne;
	uint16	uiOther;

	uiOne = GetDoorOf(sOne);
	uiOther = GetDoorOf(sOther);
	return IsSameLot(sOne, sOther) && (uiOne != CITY_NONE) && (uiOther != CITY_NONE) && (GetDoor(uiOne)->uiPart == GetDoor(uiOther)->uiPart);
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody stands to go up it.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetStairFoot(const SRoomCore* psCore) { return GetBesideWall(psCore->sStair, psCore->eStairSide, 2); }


//////////////////////////////////////////////////////////////////////////
//
// Which door each room of the ground storey and each stair is got to from, the
// nearest of them that comes to it, and which stair the rooms over them are.
// None's through anybody else's rooms if there's another way.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::MakeLot(size uiLot)
{
	SLotRooms*	psLot;
	size		uiFirst;
	size		uiDoor;
	size		ui;
	uint16		uiNone;
	int32		iOthers;

	psLot = mpcRooms->GetLot(uiLot);
	uiNone = CITY_NONE;
	while (mauiCoreDoors.NumElements() < (size)psLot->uiFirstCore + psLot->uiCores)
	{
		mauiCoreDoors.Add(&uiNone);
	}
	uiFirst = masDoors.NumElements();
	AddDoors(uiLot, GetFloor(uiLot, 0));
	for (uiDoor = uiFirst; uiDoor < masDoors.NumElements(); uiDoor++)
	{
		FindPart(uiFirst, uiDoor, GetFloor(uiLot, 0));
	}
	for (iOthers = 0; iOthers < 2; iOthers++)
	{
		FindLeft(psLot, true);
		ReachFromDoors(uiLot, uiFirst, iOthers != 0);
	}
	for (iOthers = 0; iOthers < 2; iOthers++)
	{
		FindLeft(psLot, false);
		for (ui = 0; (ui < psLot->uiCores) && !mauiRoomsLeft.IsEmpty(); ui++)
		{
			ReachFromCore((uint16)(psLot->uiFirstCore + ui), iOthers != 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first of a lot's doors that can be walked to from another without going out.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::FindPart(size uiFirst, size uiDoor, CRoomFloor* pcFloor)
{
	size	ui;

	pcFloor->Reach(masDoors.Get(uiDoor)->sInside, true);
	masDoors.Get(uiDoor)->uiPart = (uint16)uiDoor;
	for (ui = uiFirst; ui < uiDoor; ui++)
	{
		if (pcFloor->IsReached(masDoors.Get(ui)->sInside))
		{
			masDoors.Get(uiDoor)->uiPart = masDoors.Get(ui)->uiPart;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ground storey's rooms and the stairs that there's no door for yet, or the rooms over them that there's no stair for.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::FindLeft(SLotRooms* psLot, bool bGround)
{
	size	ui;
	uint16	uiLeft;

	mauiRoomsLeft.ReInit();
	mauiCoresLeft.ReInit();
	for (ui = 0; ui < psLot->uiRooms; ui++)
	{
		uiLeft = (uint16)(psLot->uiFirstRoom + ui);
		if (((mpcRooms->GetRoom(uiLeft)->uiStorey == 0) == bGround) && ((bGround ? masRooms.Get(uiLeft)->uiDoor : masRooms.Get(uiLeft)->uiCore) == CITY_NONE))
		{
			mauiRoomsLeft.Add(&uiLeft);
		}
	}
	for (ui = 0; bGround && (ui < psLot->uiCores); ui++)
	{
		uiLeft = (uint16)(psLot->uiFirstCore + ui);
		if (*mauiCoreDoors.Get(uiLeft) == CITY_NONE)
		{
			mauiCoresLeft.Add(&uiLeft);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Finds the nearest door for each room and stair that's left, through other people's rooms too if bOthers.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::ReachFromDoors(size uiLot, size uiFirst, bool bOthers)
{
	CRoomFloor*	pcFloor;
	SRoomCore*	psCore;
	SCityRoom*	psRoom;
	size		uiDoor;
	size		ui;
	uint16		uiLeft;

	if (mauiRoomsLeft.IsEmpty() && mauiCoresLeft.IsEmpty())
	{
		return;
	}
	pcFloor = GetFloor(uiLot, 0);
	for (uiDoor = uiFirst; uiDoor < masDoors.NumElements(); uiDoor++)
	{
		pcFloor->Reach(masDoors.Get(uiDoor)->sInside, true, bOthers);
		for (ui = 0; ui < mauiCoresLeft.NumElements(); ui++)
		{
			uiLeft = *mauiCoresLeft.Get(ui);
			psCore = mpcRooms->GetCore(uiLeft);
			if (pcFloor->IsReached(GetStairFoot(psCore)))
			{
				KeepNearest(mauiCoreDoors.Get(uiLeft), (uint16)uiDoor, psCore->sStair);
			}
		}
		for (ui = 0; ui < mauiRoomsLeft.NumElements(); ui++)
		{
			uiLeft = *mauiRoomsLeft.Get(ui);
			psRoom = mpcRooms->GetRoom(uiLeft);
			if (pcFloor->IsRoomReached(uiLeft))
			{
				KeepNearest(&masRooms.Get(uiLeft)->uiDoor, (uint16)uiDoor, SInt32Vec2(psRoom->uiX + psRoom->uiWidth / 2, psRoom->uiY + psRoom->uiDepth / 2));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearer of two doors to a game cell.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::KeepNearest(uint16* puiDoor, uint16 uiDoor, SInt32Vec2 sCell)
{
	SInt32Vec2	sOld;
	SInt32Vec2	sNew;

	if (*puiDoor != CITY_NONE)
	{
		sOld = masDoors.Get(*puiDoor)->sOutside;
		sNew = masDoors.Get(uiDoor)->sOutside;
		if (GetCellsApart(sNew, sCell) >= GetCellsApart(sOld, sCell))
		{
			return;
		}
	}
	*puiDoor = uiDoor;
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever the lot's edge can be walked through to the street: a door in a wall, a
// gap in a fence, or the middle of a side that's open.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::AddDoors(size uiLot, CRoomFloor* pcFloor)
{
	SStreetDoor		sDoor;
	SInt32Vec2		sAlong;
	SInt32Vec2		sCell;
	SInt32Vec2		sStep;
	CInt32Rect*		pcRect;
	int32			iSide;
	int32			iOpen;
	int32			x;
	int32			y;

	pcRect = mpcRooms->GetRect(uiLot);
	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sAlong = GetSideAlong(iSide);
				if (IsWayOut(pcFloor, SInt32Vec2(x - sAlong.x, y - sAlong.y), (ECitySide)iSide))
				{
					continue;	//It's been seen from the first that's open.
				}
				iOpen = 0;
				while (IsWayOut(pcFloor, SInt32Vec2(x + sAlong.x * iOpen, y + sAlong.y * iOpen), (ECitySide)iSide))
				{
					iOpen++;
				}
				if (iOpen > 0)
				{
					sCell.Init(x + sAlong.x * (iOpen / 2), y + sAlong.y * (iOpen / 2));
					sStep = GetSideStep((ECitySide)iSide);
					sDoor.sInside = GetBesideWall(sCell, (ECitySide)iSide, -2);
					sDoor.sOutside.Init(sCell.x + sStep.x, sCell.y + sStep.y);
					sDoor.uiPart = CITY_NONE;
					masDoors.Add(&sDoor);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a side of a game cell is where someone can walk out of the lot.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::IsWayOut(CRoomFloor* pcFloor, SInt32Vec2 sCell, ECitySide eSide)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sOut;

	sStep = GetSideStep(eSide);
	sOut.Init(sCell.x + sStep.x, sCell.y + sStep.y);
	return mpcPaths->IsWalkable(sOut.x, sOut.y) && (mpcRooms->GetLotAt(sOut.x, sOut.y) != pcFloor->GetLot()) && mpcPaths->CanStep(sCell.x, sCell.y, sOut.x, sOut.y) &&
		pcFloor->IsFree(GetBesideWall(sCell, eSide, 0)) && pcFloor->IsFree(GetBesideWall(sCell, eSide, -1)) && pcFloor->CanStand(GetBesideWall(sCell, eSide, -2));
}


//////////////////////////////////////////////////////////////////////////
//
// Finds which of the rooms over the ground storey that are left are got to from a
// stair's head, or from the lift.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::ReachFromCore(uint16 uiCore, bool bOthers)
{
	SRoomCore*	psCore;
	SRoomWay*	psWay;
	CRoomFloor*	pcFloor;
	size		uiLot;
	size		ui;
	uint16		uiRoom;
	int32		iStorey;

	psCore = mpcRooms->GetCore(uiCore);
	uiLot = mpcRooms->GetLotAt(psCore->sStair.x, psCore->sStair.y);
	for (iStorey = 1; iStorey < psCore->iStoreys; iStorey++)
	{
		pcFloor = GetFloor(uiLot, iStorey);
		pcFloor->Reach(GetStairFoot(psCore), true, bOthers);
		for (ui = 0; ui < mauiRoomsLeft.NumElements(); ui++)
		{
			uiRoom = *mauiRoomsLeft.Get(ui);
			psWay = masRooms.Get(uiRoom);
			if ((mpcRooms->GetRoom(uiRoom)->uiStorey == iStorey) && (psWay->uiCore == CITY_NONE) && pcFloor->IsRoomReached(uiRoom))
			{
				psWay->uiCore = uiCore;
				psWay->uiDoor = *mauiCoreDoors.Get(uiCore);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of a side of a game cell, that many fine cells out from it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetBesideWall(SInt32Vec2 sCell, ECitySide eSide, int32 iOut)
{
	SInt32Vec2	sStep;
	int32		iX;
	int32		iY;

	GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &iX, &iY);
	sStep = GetSideStep(eSide);
	return SInt32Vec2(sCell.x * PATTERN_SIZE + iX + sStep.x * iOut, sCell.y * PATTERN_SIZE + iY + sStep.y * iOut);
}


//////////////////////////////////////////////////////////////////////////
//
// One that's loaded, or in place of whichever hasn't been used for longest.
//
//////////////////////////////////////////////////////////////////////////
CRoomFloor* CIndoorWays::GetFloor(size uiLot, int32 iStorey)
{
	SIndoorFloor*	psRow;
	SIndoorFloor*	psOldest;
	int32			i;

	muiUses++;
	psRow = masFloors.Get((size)(HashMix32((uint32)uiLot * CITY_LEVELS_MAX + (uint32)iStorey) % INDOOR_ROWS) * INDOOR_BESIDE);
	psOldest = psRow;
	for (i = 0; i < INDOOR_BESIDE; i++)
	{
		if ((psRow[i].uiUsed != 0) && (psRow[i].cFloor.GetLot() == uiLot) && (psRow[i].cFloor.GetStorey() == iStorey))
		{
			psRow[i].uiUsed = muiUses;
			return &psRow[i].cFloor;
		}
		psOldest = (psRow[i].uiUsed < psOldest->uiUsed) ? &psRow[i] : psOldest;
	}
	psOldest->uiUsed = muiUses;
	psOldest->cFloor.LoadStorey(uiLot, iStorey);
	return &psOldest->cFloor;
}


//////////////////////////////////////////////////////////////////////////
//
// The height of a floor's top, or of the ground, in WALK_UNITS over the city's
// lowest.
//
//////////////////////////////////////////////////////////////////////////
int32 CIndoorWays::GetFloorHeight(SInt32Vec2 sFine, int32 iStorey)
{
	SInt32Vec2	sCell;

	sCell.Init(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT);
	if ((iStorey == 0) && (mpcRooms->GetKind(sCell.x, sCell.y, 0) == RK_None))
	{
		return mpcPaths->GetSurface(sFine.x, sFine.y);
	}
	return (mpcGrid->GetStoreyHeight(sCell.x, sCell.y, iStorey) + PROP_FOOT) * WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::AddStep(CArrayTemplate<SIndoorStep>* pasDest, SInt32Vec2 sPlace, int32 iStorey, bool bLift, uint16 uiCore)
{
	SIndoorStep*	psStep;

	psStep = pasDest->Add();
	psStep->sPlace = sPlace;
	psStep->iStorey = (int16)iStorey;
	psStep->bLift = bLift;
	psStep->uiCore = uiCore;
}


//////////////////////////////////////////////////////////////////////////
//
// Over one storey.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::AddLine(CArrayTemplate<SIndoorStep>* pasDest, size uiLot, int32 iStorey, SInt32Vec2 sFrom, SInt32Vec2 sTo, const SIndoorShun* psShun)
{
	size	ui;
	int32	iAvoided;

	iAvoided = (GetPlaceStorey(psShun->sPlace) == iStorey) ? psShun->iFar : 0;
	if (!GetFloor(uiLot, iStorey)->FindWay(&masLine, sFrom, sTo, GetPlaceFine(psShun->sPlace), iAvoided))
	{
		return false;
	}
	for (ui = 0; ui < masLine.NumElements(); ui++)
	{
		AddStep(pasDest, *masLine.Get(ui), iStorey, false, CITY_NONE);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many people are on each stair, for those who'd take the lift instead.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::ClearStairs(void)
{
	size	ui;

	for (ui = 0; ui < mauiOnStairs.NumElements(); ui++)
	{
		*mauiOnStairs.Get(ui) = 0;
	}
}
void CIndoorWays::AddOnStair(uint16 uiCore) { (*mauiOnStairs.Get(uiCore))++; }


//////////////////////////////////////////////////////////////////////////
//
// Where somebody who's on a stair, or against something, first gets to or last leaves: the place itself for anybody else.
//
//////////////////////////////////////////////////////////////////////////
SPlace CIndoorWays::GetStandNear(size uiLot, SPlace sPlace)
{
	CRoomFloor*	pcFloor;
	SInt32Vec2	sStand;

	pcFloor = GetFloor(uiLot, GetPlaceStorey(sPlace));
	return (pcFloor->CanStand(GetPlaceFine(sPlace)) || !pcFloor->FindStand(GetPlaceFine(sPlace), &sStand)) ? sPlace : MakeCityPlace(sStand, GetPlaceStorey(sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// Between two places in one building, not counting the first of them.  False if
// there's no way.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::FindWay(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo)
{
	SIndoorShun	sShun;

	sShun.sPlace = sFrom;
	sShun.iFar = 0;
	sShun.bStair = false;
	return FindWayBy(pasDest, sFrom, sTo, &sShun);
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever stair or lift there is between their storeys, and failing that down one to the ground and up another, as between the
// bedrooms of two houses side by side.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::FindWayBy(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, const SIndoorShun* psShun)
{
	SInt32Vec2	sAt;
	uint16		uiLot;
	uint16		uiCore;
	int32		iStorey;
	int32		iTo;

	uiLot = GetLotOf(sFrom);
	pasDest->ReInit();
	if ((uiLot == CITY_NONE) || (uiLot != GetLotOf(sTo)))
	{
		return false;
	}
	iStorey = GetPlaceStorey(sFrom);
	iTo = GetPlaceStorey(sTo);
	sTo = GetStandNear(uiLot, sTo);
	uiCore = GetCoreOf((iStorey > iTo) ? sFrom : sTo);
	sAt = AddStart(pasDest, uiLot, sFrom);
	if (((iStorey == iTo) || AddCoreWay(pasDest, uiCore, iStorey, &sAt, iTo, psShun)) && AddLine(pasDest, uiLot, iTo, sAt, GetPlaceFine(sTo), psShun))
	{
		return true;
	}
	if ((iStorey <= 0) || (iTo <= 0) || (GetCoreOf(sFrom) == GetCoreOf(sTo)))
	{
		return false;
	}
	pasDest->ReInit();
	sAt = AddStart(pasDest, uiLot, sFrom);
	return AddCoreWay(pasDest, GetCoreOf(sFrom), iStorey, &sAt, 0, psShun) && AddCoreWay(pasDest, GetCoreOf(sTo), 0, &sAt, iTo, psShun) &&
		AddLine(pasDest, uiLot, iTo, sAt, GetPlaceFine(sTo), psShun);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's somewhere that nobody can stand goes to the nearest that they can first.  Where they are then.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CIndoorWays::AddStart(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiLot, SPlace sFrom)
{
	SInt32Vec2	sAt;

	sAt = GetPlaceFine(GetStandNear(uiLot, sFrom));
	if ((sAt.x != GetPlaceFine(sFrom).x) || (sAt.y != GetPlaceFine(sFrom).y))
	{
		AddStep(pasDest, sAt, GetPlaceStorey(sFrom), false, CITY_NONE);
	}
	return sAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The stair, and the lift if there is one, that whoever's there goes by, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetCoreOf(SPlace sPlace)
{
	uint16	uiRoom;

	uiRoom = GetRoomAt(sPlace);
	return (uiRoom != CITY_NONE) ? masRooms.Get(uiRoom)->uiCore : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// From one storey to another by the lift, if there's one that's worth it, or by the stair.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::AddCoreWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun)
{
	if (uiCore == CITY_NONE)
	{
		return false;
	}
	if (mpcRooms->GetCore(uiCore)->bLift && (psShun->bStair || (abs(iTo - iStorey) > STAIR_STOREYS) || (*mauiOnStairs.Get(uiCore) >= STAIR_BUSY)))
	{
		return AddLiftWay(pasDest, uiCore, iStorey, psAt, iTo, psShun);
	}
	return !psShun->bStair && AddStairWay(pasDest, uiCore, iStorey, psAt, iTo, psShun);
}


//////////////////////////////////////////////////////////////////////////
//
// To the lift from psAt, and out of it on another storey, which is where they are then.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::AddLiftWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun)
{
	SRoomCore*	psCore;
	SInt32Vec2	sLift;

	psCore = mpcRooms->GetCore(uiCore);
	sLift = GetBesideWall(psCore->sLift, psCore->eLiftSide, 2);
	if (!AddLine(pasDest, mpcRooms->GetLotAt(psCore->sStair.x, psCore->sStair.y), iStorey, *psAt, sLift, psShun))
	{
		return false;
	}
	AddStep(pasDest, sLift, iTo, true, uiCore);
	*psAt = sLift;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same by the stair, a flight at a time.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::AddStairWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun)
{
	SRoomCore*	psCore;
	ECitySide	eHeadSide;
	SInt32Vec2	sHeadCell;
	SInt32Vec2	sBefore;	//On the floor by its foot,
	SInt32Vec2	sFoot;		//its ends,
	SInt32Vec2	sHead;
	SInt32Vec2	sAfter;		//and on the floor by its head.
	uint16		uiLot;
	int32		iUp;

	psCore = mpcRooms->GetCore(uiCore);
	uiLot = mpcRooms->GetLotAt(psCore->sStair.x, psCore->sStair.y);
	eHeadSide = GetOppositeSide(psCore->eStairSide);
	sHeadCell = GetSideStep(eHeadSide);
	sHeadCell.Init(psCore->sStair.x + sHeadCell.x, psCore->sStair.y + sHeadCell.y);
	sBefore = GetStairFoot(psCore);
	sFoot = GetBesideWall(psCore->sStair, psCore->eStairSide, 0);
	sHead = GetBesideWall(sHeadCell, eHeadSide, 0);
	sAfter = GetBesideWall(sHeadCell, eHeadSide, 2);
	iUp = (iTo > iStorey) ? 1 : -1;
	while (iStorey != iTo)
	{
		if (!AddLine(pasDest, uiLot, iStorey, *psAt, (iUp > 0) ? sBefore : sAfter, psShun))
		{
			return false;
		}
		AddStep(pasDest, (iUp > 0) ? sFoot : sHead, iStorey, false, CITY_NONE);
		AddStep(pasDest, (iUp > 0) ? sHead : sFoot, iStorey + iUp, false, uiCore);
		*psAt = (iUp > 0) ? sAfter : sBefore;
		AddStep(pasDest, *psAt, iStorey + iUp, false, CITY_NONE);
		iStorey += iUp;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, but not past what's within AVOIDED_FAR of a place, or not by the stair if that's what's to be avoided.  False if
// there's no other way.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::FindWayRound(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, SPlace sAvoided, bool bStair)
{
	SIndoorShun	sShun;
	SInt32Vec2	sAt;
	SInt32Vec2	sBy;

	sAt = GetPlaceFine(sFrom);
	sBy = GetPlaceFine(sAvoided);
	sShun.sPlace = sAvoided;
	sShun.iFar = bStair ? 0 : Lesser(Greater(Greater(abs(sAt.x - sBy.x), abs(sAt.y - sBy.y)), 1), AVOIDED_FAR);	//They may be nearer already.
	sShun.bStair = bStair;
	return FindWayBy(pasDest, sFrom, sTo, &sShun);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for somebody there, in a room or out on a lot.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::CanStand(SPlace sPlace)
{
	uint16	uiLot;

	uiLot = GetLotOf(sPlace);
	return (uiLot != CITY_NONE) && GetFloor(uiLot, GetPlaceStorey(sPlace))->CanStand(GetPlaceFine(sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// About how far it is, in fine cells, without looking for the way.
//
//////////////////////////////////////////////////////////////////////////
int32 CIndoorWays::GetFar(SPlace sFrom, SPlace sTo)
{
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	int32		iFar;
	int32		iStoreys;

	sOne = GetPlaceFine(sFrom);
	sOther = GetPlaceFine(sTo);
	iFar = GetCellsApart(sOne, sOther);
	iStoreys = abs(GetPlaceStorey(sFrom) - GetPlaceStorey(sTo));
	return iFar + ((iStoreys > STAIR_STOREYS) ? LIFT_FAR + iStoreys * LIFT_FAR_STOREY : iStoreys * (STOREY_FAR + ROUND_FAR));
}


//////////////////////////////////////////////////////////////////////////
//
// On foot to a place, as a step of a way indoors.
//
//////////////////////////////////////////////////////////////////////////
SIndoorStep MakeFootStep(SPlace sPlace)
{
	SIndoorStep	sStep;

	sStep.sPlace = GetPlaceFine(sPlace);
	sStep.iStorey = (int16)GetPlaceStorey(sPlace);
	sStep.bLift = false;
	sStep.uiCore = CITY_NONE;
	return sStep;
}
